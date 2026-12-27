"""What every case of the update probe (update_probe.py, UPD-005) is made of: the probe's names, its
commands and report, a copy of a build, and a start through Launch Services.
"""
from concurrent.futures import Future, ThreadPoolExecutor
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
import notarize_macos  # noqa: E402  (beside this file)
import package_macos  # noqa: E402
from update_probe_reading import NO_ANSWER, Row, Seen, app_info, disagreements, table  # noqa: E402

NAME = "Iron Sights Update Probe"
BUNDLE_NAME = f"{NAME}.app"
IMAGE_NAME = f"{NAME}.dmg"
IDENTIFIER = "io.github.prizz.iron-sights.update-probe"
EXECUTABLE = "UpdateProbe"
SUPPORT = Path.home() / "Library/Application Support" / NAME
# A launch takes about a second; past this the probe, or Launch Services, has hung.
RUN_SECONDS = 60
# How long a moved app shows in the Dock.
DOCK_SECONDS = 8
# The bundle path may hold spaces, so self= runs to " verb=".
REPORT_LINE = re.compile(r"version=(?P<version>\d+) pid=(?P<pid>\d+) self=(?P<self>.*) verb=(?P<verb>\S+)"
                         r" result=(?P<result>\S+) ms=(?P<ms>\d+)")


class ProbeFailed(Exception):
    """A step of the probe did not do what the runner needs of it."""


class Folders(NamedTuple):
    """Where the two builds are, and where the cases lay out their copies."""
    build: Path
    work: Path
    # The Applications folders a case or clean may use. None unless given, so that no test meets the real ones.
    applications: tuple[Path, ...] = ()


def command_text(commands: list[tuple]) -> str:
    """command.txt's text: one command a line, its fields separated by tabs."""
    for field in (str(field) for command in commands for field in command):
        if "\t" in field or "\n" in field:
            raise ValueError(f"{field!r} holds a tab or a line break, which separate commands")
    return "".join("\t".join(str(field) for field in command) + "\n" for command in commands)


def parse_report(text: str) -> list[dict]:
    """report.txt's lines, each as its fields; raises on a line that is not the probe's."""
    lines = []
    for line in text.splitlines():
        match = REPORT_LINE.fullmatch(line)
        if match is None:
            raise ValueError(f"not a line of the probe's report: {line!r}")
        lines.append(match.groupdict())
    return lines


def open_args(app: Path) -> list:
    """The one way a case starts the probe. Launch Services makes the probe answer for itself: one
    run from a shell would have the terminal's permissions. -g leaves the front app in front, -n
    starts a new process and -W waits for it to exit."""
    return ["/usr/bin/open", "-g", "-n", "-W", str(app)]


def copy_build(version: int, folders: Folders, app: Path) -> None:
    """Copy VERSION's build to APP, where nothing may be yet."""
    source = folders.build / f"v{version}" / BUNDLE_NAME
    if not source.is_dir():
        raise ProbeFailed(f"{source} is not there: run update_probe.py build first")
    if app.exists():
        raise ProbeFailed(f"{app} is there already")
    package_macos.run("ditto", source, app)


def lay_out(version: int, folders: Folders, folder: str) -> Path:
    """Copy VERSION's build into the work folder's FOLDER, in place of an earlier copy."""
    app = empty_place(folders, folder)
    copy_build(version, folders, app)
    return app


def report_text() -> str:
    """What the probe has reported since the case began, empty when nothing."""
    report = SUPPORT / "report.txt"
    return report.read_text(encoding="utf-8") if report.exists() else ""


def start(app: Path, commands: list[tuple]) -> list[dict]:
    """Start APP with COMMANDS (none: it reports launched), wait for it to exit and return the
    lines it added to the report."""
    SUPPORT.mkdir(parents=True, exist_ok=True)
    command = SUPPORT / "command.txt"
    command.unlink(missing_ok=True)
    if commands:
        command.write_text(command_text(commands), encoding="utf-8")
    before = len(report_text())
    try:
        opened = subprocess.run(open_args(app), capture_output=True, text=True, timeout=RUN_SECONDS)
    except subprocess.TimeoutExpired as error:
        raise ProbeFailed(f"{app} had not exited after {RUN_SECONDS} s and may still be running; its report"
                          f" so far: {report_text()[before:]!r}") from error
    if opened.returncode != 0:
        raise ProbeFailed(f"open could not start {app} (exit {opened.returncode}): {opened.stderr.strip()}")
    return parse_report(report_text()[before:])


def watch(first: Future) -> list[Seen]:
    """Each record Launch Services held of a probe, whenever it differs from that process's last one,
    until FIRST is done and none runs."""
    seen: list[Seen] = []
    latest: dict[str, Seen] = {}
    deadline = time.monotonic() + RUN_SECONDS
    while time.monotonic() < deadline:
        ended = first.done()  # asked before the processes: the copy it started is then among them
        pids = package_macos.checks.output("pgrep", "-x", EXECUTABLE).stdout.split()
        for pid in pids:
            record = app_info(package_macos.checks.output("lsappinfo", "info", "-app", pid).stdout)
            if record is not None and record != latest.get(pid):
                latest[pid] = record
                seen.append(record)
        if ended and not pids:
            return seen
        time.sleep(0.05)
    raise ProbeFailed(f"a probe still ran after {RUN_SECONDS} s; Launch Services held {seen}")


def start_watched(app: Path, commands: list[tuple]) -> tuple[list[dict], list[Seen]]:
    """Start APP with COMMANDS, one of which starts another copy; return the lines both added to the
    report and what Launch Services held of them meanwhile."""
    before = len(report_text())
    with ThreadPoolExecutor(max_workers=1) as pool:
        first = pool.submit(start, app, commands)
        seen = watch(first)
        first.result()
    return parse_report(report_text()[before:]), seen


def concluded(rows: list[Row]) -> list[str]:
    """Print a case's table and return its problems."""
    print(table(rows))
    return disagreements(rows)


def short(text: str, folders: Folders) -> str:
    """TEXT with the probe's paths from its own folders on, as a table has room for."""
    for folder in (folders.work, folders.build):
        text = text.replace(f"{folder}/", "")
    return text


SOUND = "codesign: accepted; spctl: accepted, notarized"


def system_verdict(app: Path) -> str:
    """What codesign and Gatekeeper say of APP; SOUND when both take it."""
    seal = package_macos.checks.output("codesign", "--verify", "--deep", "--strict", app)
    gate = package_macos.checks.output("spctl", "-a", "-t", "exec", "-vv", app)
    words = {"codesign": "accepted", "spctl": "accepted, notarized"}
    if seal.returncode != 0:
        words["codesign"] = f"exit {seal.returncode}, {' / '.join(seal.stderr.strip().splitlines())}"
    if notarize_macos.spctl_problems(gate.returncode, gate.stdout + gate.stderr, app):
        words["spctl"] = f"exit {gate.returncode}, {' / '.join((gate.stdout + gate.stderr).strip().splitlines())}"
    return "; ".join(f"{tool}: {said}" for tool, said in words.items()).replace(f"{app}: ", "")


def empty_place(folders: Folders, folder: str) -> Path:
    """Where a bundle is to be moved in the work folder's FOLDER, with nothing there."""
    app = folders.work / folder / BUNDLE_NAME
    if app.exists():
        shutil.rmtree(app)
    app.parent.mkdir(parents=True, exist_ok=True)
    return app


def opened_again(app: Path, folders: Folders, version: str) -> Row:
    """Open APP once more: VERSION has to answer from its path. Silence, or an app that does not
    start, is a failure even where the design leaves the swap's own answer open."""
    try:
        lines = start(app, [])
    except ProbeFailed as error:
        found, right = str(error), False
    else:
        found = "; ".join(f"version={line['version']} self={line['self']}" for line in lines) or NO_ANSWER.result
        right = [(line["version"], line["self"]) for line in lines] == [(version, str(app))]
    return Row("the app opened again", short(found, folders), "-", f"version {version} at the same path", right)
