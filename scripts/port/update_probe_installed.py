"""The update probe (update_probe.py, UPD-005 Task 3) as an installed app: its copies in the two
Applications folders, the move into one (UPD-007 Task 1), the quarantined disk image the owner installs
one from, and the system's own account of what the probe did.

The game is installed beside it. Only a direct child of an Applications folder whose name begins as
the probe's does is looked at, and only one with the probe's identifier is ever moved or removed.
"""
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
import time
from typing import Callable, NamedTuple
from xml.parsers.expat import ExpatError

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import update_probe_core as core  # noqa: E402
import update_probe_screen as screen  # noqa: E402
from update_probe_reading import Row, Seen, accepted, answer, held_of, said_by  # noqa: E402

APPLICATIONS = (Path("/Applications"), Path.home() / "Applications")
QUARANTINE = "com.apple.quarantine"
# log show of a few minutes takes seconds; past this it has hung.
LOG_SECONDS = 120
# How long the old copy shows in the Dock before it moves, long enough for watch to read its record.
OLD_DOCK_SECONDS = 3
TCC = 'subsystem == "com.apple.TCC"'


def sandbox_predicate(executable: str, name: str) -> str:
    """What `log show` is asked for the kernel's entries about an app."""
    return f'sender == "Sandbox" AND (eventMessage CONTAINS "{executable}" OR eventMessage CONTAINS "{name}")'


def denied_pattern(executable: str, name: str) -> re.Pattern:
    """A denial names the process it refused. Spotlight's and Siri's own, on a file of the app's, are not its."""
    return re.compile(rf"\b{executable}\(\d+\) deny|rejected approval request from ({executable}|{name})\b")


# The kernel's side of the guard on installed apps, kTCCServiceSystemPolicyAppBundles.
SANDBOX = sandbox_predicate(core.EXECUTABLE, core.NAME)
ENTRY = re.compile(r"\d{4}-\d\d-\d\d \d\d:\d\d:\d\d")
MESSAGE = re.compile(r"msgID=[\d.]+")
# tccd's authValue is 0 for a refusal, 1 for not decided and 2 for allowed
AGAINST = re.compile(r"authValue=[013]\b|denied|prompt", re.IGNORECASE)
DENIED = denied_pattern(core.EXECUTABLE, core.NAME)
# The Dock's own, about the bundle whose icon it is to show; seen once in UPD-007 Task 1's first run.
DOCK_TURNED_DOWN = re.compile(r"rejected approval request from Dock for kTCCServiceSystemPolicyAppBundles"
                              rf" .*{core.NAME}.*would require prompt")
# syspolicyd's query whether the app is a developer tool. It was seen at 12 of the 14 launches in Task 3's
# log, one outside the Applications folders and with no swap among them, so it is not about the swap. The two
# without it came straight after another launch from the same path.
LAUNCH_QUERY = re.compile(r"service=kTCCServiceDeveloperTool, preflight=yes")
# What an app leaves by showing in the Dock, inside an Applications folder or not, Apple's own among them
# (UPD-007 Task 1): three preflight queries, which never prompt, answered 1 for not decided, and a request
# to show a disclosure "if needed", with the check whether it is and a note that names the app.
DOCK_QUERY = re.compile(r"service=kTCCServiceListenEvent, preflight=yes, query=1\b")
UNKNOWN = re.compile(r"authValue=1\b")
DISCLOSURE, DISCLOSURE_CHECK = "TCCAccessLaunchDisclosurePromptIfNeeded", "TCCAccessCheckIfDisclosurePromptIsNeeded"


def disclosure_note(identifier: str) -> re.Pattern:
    return re.compile(rf"#ManagedTCCDefaults showing the prompt for {re.escape(identifier)}$")


def process_pattern(identifier: str) -> re.Pattern:
    return re.compile(rf"identifier={re.escape(identifier)}, pid=(\d+)")


DISCLOSURE_NOTE = disclosure_note(core.IDENTIFIER)
FUNCTION = re.compile(r"\bfunction=(TCC\w+)")
SENDER = re.compile(r"\bsender_pid=(\d+)")
# log show's fourth column after the date, the activity a request and what it leads to share; 0x0 is none
ACTIVITY = re.compile(r"^\S+ \S+\s+0x\w+\s+\w+\s+(0x\w*[1-9a-f]\w*)\s")


def identifier(app: Path) -> str | None:
    """APP's CFBundleIdentifier, None when it cannot be read."""
    try:
        return plistlib.loads((app / "Contents/Info.plist").read_bytes()).get("CFBundleIdentifier")
    except (OSError, ValueError, AttributeError, ExpatError):
        return None


def is_probe(app: Path) -> bool:
    return not app.is_symlink() and app.is_dir() and identifier(app) == core.IDENTIFIER


def named_as_the_probe(roots: tuple[Path, ...]) -> list[Path]:
    """The direct children of ROOTS whose names begin with the probe's; the game's name does not."""
    return sorted(child for root in roots if root.is_dir() for child in root.iterdir()
                  if child.name.startswith(core.NAME))


def probe_copies(roots: tuple[Path, ...]) -> list[Path]:
    return [app for app in named_as_the_probe(roots) if is_probe(app)]


def strangers(roots: tuple[Path, ...]) -> list[Path]:
    """What has the probe's name and is not, or cannot be shown to be, the probe."""
    return [app for app in named_as_the_probe(roots) if not is_probe(app)]


def refuse_overlap(folders: core.Folders) -> None:
    """The build and work folders are searched to any depth, so neither may hold or be in an
    Applications folder."""
    for folder in (folders.build, folders.work):
        for root in folders.applications:
            if folder.is_relative_to(root) or root.is_relative_to(folder):
                raise core.ProbeFailed(f"{folder} overlaps {root}, where other apps are: give another folder")


def remove_copy(app: Path, folders: core.Folders) -> None:
    """Remove the probe's copy APP from an Applications folder. It leaves in one rename: a refusal
    partway through a removal could leave a bundle with no identifier to know it by."""
    if not is_probe(app):
        raise core.ProbeFailed(f"{app} is not the probe: it is left alone")
    away = folders.work / "removed"
    if away.exists():
        shutil.rmtree(away)
    away.mkdir(parents=True)
    try:
        os.rename(app, away / app.name)
    except OSError as error:
        raise core.ProbeFailed(f"{app} could not be moved away and is still there: {error}") from error
    shutil.rmtree(away)


class Account(NamedTuple):
    """One of the system's logs: how many entries, and those about the probe."""
    total: int
    about: list[str]


def account_of(text: str, since: str = "", every: bool = False, identifier: str = core.IDENTIFIER,
               names: tuple = (core.NAME,)) -> Account:
    """The entries of `log show`'s TEXT from the time SINCE on. A request's result names no app, so an
    entry is about the app with IDENTIFIER (the probe, unless told otherwise) when it holds that or one of
    NAMES, was sent by its process, shares a msgID with one of those, or belongs to the activity of a
    disclosure; EVERY entry is when the log was asked for nothing else."""
    entries: list[str] = []
    for line in text.splitlines():
        if ENTRY.match(line):
            entries.append(line)
        elif entries:
            entries[-1] += f"\n{line}"
    entries = [entry for entry in entries if entry >= since]
    if every:
        return Account(len(entries), entries)
    named = [entry for entry in entries if any(word in entry for word in (identifier, *names))]
    processes = {pid for entry in named for pid in process_pattern(identifier).findall(entry)}
    named += [entry for entry in entries if processes.intersection(SENDER.findall(entry))]
    messages = {message for entry in named for message in MESSAGE.findall(entry)}
    note = disclosure_note(identifier)
    activities = {activity for entry in named if DISCLOSURE in entry or note.search(entry)
                  for activity in ACTIVITY.findall(entry)}
    return Account(len(entries), [entry for entry in entries
                                  if entry in named or messages.intersection(MESSAGE.findall(entry))
                                  or activities.intersection(ACTIVITY.findall(entry))])


def log_shown(last: str, predicate: str, *options: str) -> str:
    """What `log show` gives for PREDICATE in the LAST minutes or hours (3m, 2h)."""
    try:
        shown = subprocess.run(["log", "show", *options, "--last", last, "--predicate", predicate], capture_output=True,
                               text=True, timeout=LOG_SECONDS)
    except subprocess.TimeoutExpired as error:
        raise core.ProbeFailed(f"log show --last {last} had not ended after {LOG_SECONDS} s") from error
    if shown.returncode != 0:
        raise core.ProbeFailed(f"log show --last {last} refused (exit {shown.returncode}): {shown.stderr.strip()}")
    return shown.stdout


def system_account(last: str, since: str = "") -> tuple[Account, Account]:
    """What the privacy system and the kernel's Sandbox logged; print what is about the probe."""
    tcc = account_of(log_shown(last, TCC), since)
    # The predicate leaves only entries about the probe, so every one counts. The Dock's refused
    # requests are logged at the info level.
    sandbox = account_of(log_shown(last, SANDBOX, "--info"), since, every=True)
    for name, account in (("TCC", tcc), ("Sandbox", sandbox)):
        print(f"the {name} log: {account.total} entries, {len(account.about)} about the probe")
        for entry in account.about:
            print(f"  {entry}")
    return tcc, sandbox


class Counted(NamedTuple):
    """The entries of the privacy system's log about the probe, by what they are."""
    launches: int
    docks: int
    requests: int
    checks: int
    notes: int
    against: list[str]


def counted(about: list[str]) -> Counted:
    """Sort ABOUT into what a launch and a Dock icon are known to leave, and what goes against a case.
    A process keeps its message numbers over an execv, so an answer belongs to the last query of its number."""
    queries: list[list[str]] = []  # each the entry that asks, then those that answer
    asked: dict[str, list[str]] = {}
    against: list[str] = []
    requests = checks = notes = 0
    for entry in about:
        message, function = MESSAGE.search(entry), FUNCTION.search(entry)
        if "AUTHREQ_CTX" in entry and message:
            asked[message[0]] = [entry]
            queries.append(asked[message[0]])
        elif "AUTHREQ_RESULT" in entry and message and message[0] in asked:
            asked[message[0]].append(entry)
        elif function and function[1] in (DISCLOSURE, DISCLOSURE_CHECK):
            requests += "REQUEST: " in entry and function[1] == DISCLOSURE
            checks += "REQUEST: " in entry and function[1] == DISCLOSURE_CHECK
        elif DISCLOSURE_NOTE.search(entry):
            notes += 1
        elif AGAINST.search(entry) or (function and function[1] != "TCCAccessRequest"):
            against.append(entry)
    launches = [query for query in queries if LAUNCH_QUERY.search(query[0])]
    docks = [query for query in queries if DOCK_QUERY.search(query[0])
             and len(query) == 2 and UNKNOWN.search(query[1])]
    against += [query[0] for query in queries if query not in launches and query not in docks]
    return Counted(len(launches), len(docks), requests, checks, notes, against)


def tcc_row(account: Account, watched: bool = False) -> Row:
    """The privacy system's ACCOUNT as a case's row. A log with no entry about the probe, however many
    others it holds, says nothing of the swap, and so is no pass. The log does not say what a disclosure
    request came to, so one is a pass only when the screen was WATCHED."""
    found = counted(account.about)
    disclosures = found.requests + found.checks + found.notes
    said = f"{found.launches} launch queries (DeveloperTool, preflight)"
    if found.docks:
        said += f", {found.docks} Dock queries (ListenEvent, preflight, answered unknown)"
    if disclosures:
        said += (f", {found.requests} disclosure requests ({found.checks} checks, {found.notes} notes of managed"
                 f" defaults){'' if watched else ' with the screen not watched'}")
    return Row("the system's log (TCC)", "-",
               f"{account.total} entries, {len(account.about)} about the probe: {said};"
               f" {len(found.against)} refusals or questions besides", "no refusal and no question",
               bool(account.about) and not found.against and (watched or not disclosures))


def sandbox_row(account: Account) -> Row:
    """The kernel's ACCOUNT as a case's row. 12 of the 14 launches in Task 3's log left entries, each of
    this case's among them, so a log with none says nothing, and is no pass."""
    denials = [entry for entry in account.about if DENIED.search(entry)]
    docks = [entry for entry in account.about if DOCK_TURNED_DOWN.search(entry)]
    said = f", {len(docks)} requests by the Dock turned down without a prompt" if docks else ""
    return Row("the system's log (Sandbox)", "-",
               f"{account.total} entries about the probe, {len(denials)} denials to it{said}", "no denial",
               account.total > 0 and not denials)


def quarantine_value(now: int) -> str:
    """The com.apple.quarantine value a browser gives a file downloaded at NOW (seconds)."""
    return f"0083;{now:08x};Safari;"


def quarantine_args(path: Path, now: int) -> list:
    """The command that marks PATH as a browser's download at NOW."""
    return ["xattr", "-w", QUARANTINE, quarantine_value(now), path]


def quarantine_of(path: Path) -> str:
    """PATH's quarantine value, or "none"."""
    read = package_macos.checks.output("xattr", "-p", QUARANTINE, path)
    if read.returncode == 0:
        return read.stdout.strip()
    if "No such xattr" in read.stderr:
        return "none"
    raise core.ProbeFailed(f"xattr could not read {path} (exit {read.returncode}): {read.stderr.strip()}")


def stage(folders: core.Folders) -> tuple[Path, Path]:
    """Put v2 in the probe's own folder, as the updater would; return it and where v1 is to be kept."""
    staged, kept = (core.SUPPORT / name / core.BUNDLE_NAME for name in ("staged", "kept"))
    for app in (staged, kept):
        if app.parent.exists():
            shutil.rmtree(app.parent)
        app.parent.mkdir(parents=True)
    core.copy_build(2, folders, staged)
    return staged, kept


def swap_installed(root: Path, folders: core.Folders) -> list[Row]:
    """v1, copied into ROOT, swaps itself there for v2; the copy is removed again."""
    app = root / core.BUNDLE_NAME
    began = time.strftime("%Y-%m-%d %H:%M:%S")
    core.copy_build(1, folders, app)
    staged, kept = stage(folders)
    before = quarantine_of(app)
    said = answer(core.start(app, [("swap-bundle", staged, kept)]), "swap-bundle")
    now = core.system_verdict(app)
    after = quarantine_of(app)
    again = core.opened_again(app, folders, "2")
    tcc, sandbox = system_account("3m", began)
    remove_copy(app, folders)
    return [
        Row(f"swap-bundle in {root}, then the app at v1's path", f"{said.result}, {said.ms} ms", now,
            f"ok; {core.SOUND}", accepted(said) and now == core.SOUND),
        Row(f"{QUARANTINE} of the app", "-", f"{before} before the swap, {after} after", "-", None),
        again,
        tcc_row(tcc),
        sandbox_row(sandbox),
    ]


def in_each_folder(measure: Callable[[Path, core.Folders], list[Row]], folders: core.Folders) -> list[str]:
    """MEASURE each Applications folder in turn, when no probe is in any. The first that goes against the
    design ends it."""
    for root in folders.applications:
        if not root.is_dir():
            raise core.ProbeFailed(f"{root} is not there")
        if (root / core.BUNDLE_NAME).exists():
            raise core.ProbeFailed(f"{root / core.BUNDLE_NAME} is there already: run update_probe.py clean first")
    for root in folders.applications:
        problems = core.concluded(measure(root, folders))
        if problems:
            return problems
    return []


def applications(folders: core.Folders) -> list[str]:
    """v1 swaps itself in each Applications folder."""
    return in_each_folder(swap_installed, folders)


def moved_row(app: Path, placed: Path, lines: list[dict], seen: list[Seen], folders: core.Folders) -> Row:
    """The move from APP to PLACED as a case's row. v1's own record in the Dock comes first, since that is
    what the case is about; from then on only version 2 at the new place may be known, and in the Dock."""
    old = Seen(seen[0].pid, str(app), "Foreground", "1") if seen else None
    # a record at the old place after version 2's first is a Dock that went back, wherever it ended
    moved = next((at for at, record in enumerate(seen) if record.version == "2"), len(seen))
    known = (all((record.version, record.bundle) == ("1", str(app)) for record in seen[:moved])
             and all((record.version, record.bundle) == ("2", str(placed)) for record in seen[moved:]))
    ends = bool(seen) and (seen[-1].version, seen[-1].type) == ("2", "Foreground")
    answered = any(line["self"] == str(placed) and line["result"] == "ok" for line in lines
                   if (line["version"], line["verb"]) == ("2", "dock"))
    done = all(accepted(answer(lines, verb)) for verb in ("dock", "place", "start"))
    return Row(f"dock {OLD_DOCK_SECONDS}, place in {placed.parent}, start exec, dock {core.DOCK_SECONDS}",
               said_by(lines), core.short(held_of(seen), folders),
               "each ok; version 2 answers from the new place, and its Dock icon is the app there",
               done and answered and known and ends and old in seen)


def move_into(root: Path, folders: core.Folders) -> list[Row]:
    """v1, outside ROOT and in the Dock, places v2 in ROOT and becomes it; the copy is removed again."""
    placed = root / core.BUNDLE_NAME
    began = time.strftime("%Y-%m-%d %H:%M:%S")
    app = core.lay_out(1, folders, "move-in")
    staged, _ = stage(folders)
    print(f"a Dock icon named {core.NAME} shows for about {OLD_DOCK_SECONDS + core.DOCK_SECONDS} s",
          file=sys.stderr)
    with screen.watching(folders):
        started = time.time_ns() // 1_000_000
        lines, seen = core.start_watched(app, [("dock", OLD_DOCK_SECONDS), ("place", staged, placed),
                                               ("start", "exec", placed), ("dock", core.DOCK_SECONDS)])
    samples = screen.samples_of(folders)
    screen.print_gains(samples, started)
    now = core.system_verdict(placed)
    tcc, sandbox = system_account("3m", began)
    if placed.exists():  # not when macOS refused to place it
        remove_copy(placed, folders)
    return [
        moved_row(app, placed, lines, seen, folders),
        Row(f"the app placed in {root}", "-", now, core.SOUND, now == core.SOUND),
        screen.screen_row(samples, started),
        tcc_row(tcc, screen.watched(samples, started)),
        sandbox_row(sandbox),
    ]


def move_in(folders: core.Folders) -> list[str]:
    """A copy outside the Applications folders moves into each, as the game's move offer would."""
    return in_each_folder(move_into, folders)


def image_args(folder: Path, image: Path) -> list:
    """The packager's command for a disk image, with a volume that is not named as the game's."""
    args = package_macos.hdiutil_create_args(folder, image)
    args[args.index("-volname") + 1] = core.NAME
    return args


def write_image(folders: core.Folders) -> Path:
    """The disk image of v1 and a link to /Applications, marked as a browser's download."""
    image, holds = folders.build / core.IMAGE_NAME, folders.work / "image"
    if holds.exists():
        shutil.rmtree(holds)
    holds.mkdir(parents=True)
    try:
        core.copy_build(1, folders, holds / core.BUNDLE_NAME)
        (holds / "Applications").symlink_to("/Applications")
        subprocess.run([str(arg) for arg in image_args(holds, image)], check=True,
                       timeout=package_macos.IMAGE_SECONDS)
    except subprocess.TimeoutExpired as error:
        raise core.ProbeFailed(f"hdiutil had not written {image} after {package_macos.IMAGE_SECONDS} s") from error
    finally:
        shutil.rmtree(holds)
    package_macos.run(*quarantine_args(image, int(time.time())))
    return image


def owner_steps(image: Path) -> str:
    """What the owner does at the Mac, since only a person answers Gatekeeper."""
    return f"""\
The probe has no window and no Dock icon. When it runs, nothing appears on the
screen: that is how it is made, and does not mean that it failed.

1. In Finder, choose Go > Go to Folder, paste this path, press Return, and
   double-click the disk image it shows:
   {image}
2. In the window that opens, drag "{core.NAME}" onto Applications.
3. Eject the disk image "{core.NAME}".
4. In Finder's Applications folder, open "{core.NAME}" and
   click Open on macOS's question. Nothing appears after that.
5. Wait about ten seconds, then open it from Applications a second time. Note
   whether macOS asked anything that time.

Please tell the session: what macOS asked in step 4, word for word if you can,
and how many times; whether it asked anything in step 5; and any other question,
warning or notification at any step. If macOS refuses a step, stop there and say
what it said. Leave the probe where it is: the session removes it."""


def quarantine_image(folders: core.Folders) -> list[str]:
    """Make everything ready for the owner to install a downloaded v1 and open it: it then swaps
    itself for v2. Nothing is started here, and nothing is written to an Applications folder."""
    installed = named_as_the_probe(folders.applications)
    if installed:
        raise core.ProbeFailed(f"{installed[0]} is there already: run update_probe.py clean first")
    image = write_image(folders)
    staged, kept = stage(folders)
    (core.SUPPORT / "command.txt").write_text(core.command_text([("swap-bundle", staged, kept)]), encoding="utf-8")
    print(f"{QUARANTINE} of the image: {quarantine_of(image)}\n")
    print(owner_steps(image))
    return []


def report_installed(folders: core.Folders, last: str) -> None:
    """The installed copies' quarantine values and the system's account of the LAST minutes or hours."""
    for app in probe_copies(folders.applications):
        print(f"{app}: {QUARANTINE}: {quarantine_of(app)}; {core.system_verdict(app)}")
    system_account(last)
