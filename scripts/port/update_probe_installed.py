"""The update probe (update_probe.py, UPD-005 Task 3) as an installed app: its copies in the two
Applications folders, the quarantined disk image the owner installs one from, and the system's own
account of what the probe did.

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
from typing import NamedTuple
from xml.parsers.expat import ExpatError

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_macos  # noqa: E402  (beside this file)
import update_probe_core as core  # noqa: E402
from update_probe_reading import Row, accepted, answer  # noqa: E402

APPLICATIONS = (Path("/Applications"), Path.home() / "Applications")
QUARANTINE = "com.apple.quarantine"
# log show of a few minutes takes seconds; past this it has hung.
LOG_SECONDS = 120
TCC = 'subsystem == "com.apple.TCC"'
# The kernel's side of the guard on installed apps, kTCCServiceSystemPolicyAppBundles.
SANDBOX = (f'sender == "Sandbox" AND (eventMessage CONTAINS "{core.EXECUTABLE}"'
           f' OR eventMessage CONTAINS "{core.NAME}")')
ENTRY = re.compile(r"\d{4}-\d\d-\d\d \d\d:\d\d:\d\d")
MESSAGE = re.compile(r"msgID=[\d.]+")
# tccd's authValue is 0 for a refusal, 1 for not decided and 2 for allowed
AGAINST = re.compile(r"authValue=[013]\b|denied|prompting", re.IGNORECASE)
# A denial names the process it refused. Spotlight's and Siri's own, on a file of the probe's, are not its.
DENIED = re.compile(rf"\b{core.EXECUTABLE}\(\d+\) deny")
# syspolicyd's query whether the app is a developer tool. It was seen at 12 of the 14 launches in Task 3's
# log, one outside the Applications folders and with no swap among them, so it is not about the swap. The two
# without it came straight after another launch from the same path.
LAUNCH_QUERY = re.compile(r"service=kTCCServiceDeveloperTool, preflight=yes")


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


def account_of(text: str, since: str = "", every: bool = False) -> Account:
    """The entries of `log show`'s TEXT from the time SINCE on. A request's result names no app, so an
    entry is about the probe when it names it or shares a msgID with one that does; EVERY entry is when
    the log was asked for nothing else."""
    entries: list[str] = []
    for line in text.splitlines():
        if ENTRY.match(line):
            entries.append(line)
        elif entries:
            entries[-1] += f"\n{line}"
    entries = [entry for entry in entries if entry >= since]
    if every:
        return Account(len(entries), entries)
    named = [entry for entry in entries if core.IDENTIFIER in entry or core.NAME in entry]
    messages = {message for entry in named for message in MESSAGE.findall(entry)}
    return Account(len(entries), [entry for entry in entries
                                  if entry in named or messages.intersection(MESSAGE.findall(entry))])


def log_shown(last: str, predicate: str) -> str:
    """What `log show` gives for PREDICATE in the LAST minutes or hours (3m, 2h)."""
    try:
        shown = subprocess.run(["log", "show", "--last", last, "--predicate", predicate], capture_output=True,
                               text=True, timeout=LOG_SECONDS)
    except subprocess.TimeoutExpired as error:
        raise core.ProbeFailed(f"log show --last {last} had not ended after {LOG_SECONDS} s") from error
    if shown.returncode != 0:
        raise core.ProbeFailed(f"log show --last {last} refused (exit {shown.returncode}): {shown.stderr.strip()}")
    return shown.stdout


def system_account(last: str, since: str = "") -> tuple[Account, Account]:
    """What the privacy system and the kernel's Sandbox logged; print what is about the probe."""
    tcc = account_of(log_shown(last, TCC), since)
    # every entry of this one is about the probe, by its predicate
    sandbox = account_of(log_shown(last, SANDBOX), since, every=True)
    for name, account in (("TCC", tcc), ("Sandbox", sandbox)):
        print(f"the {name} log: {account.total} entries, {len(account.about)} about the probe")
        for entry in account.about:
            print(f"  {entry}")
    return tcc, sandbox


def tcc_row(account: Account) -> Row:
    """The privacy system's ACCOUNT as a case's row. A log with no entry about the probe, however many
    others it holds, says nothing of the swap, and so is no pass."""
    launches = {message for entry in account.about if LAUNCH_QUERY.search(entry) for message in MESSAGE.findall(entry)}
    against = [entry for entry in account.about
               if AGAINST.search(entry) and not launches.intersection(MESSAGE.findall(entry))]
    return Row("the system's log (TCC)", "-",
               f"{account.total} entries, {len(account.about)} about the probe: {len(launches)} launch queries"
               f" (DeveloperTool, preflight), {len(against)} refusals or questions besides",
               "no refusal and no question", bool(account.about) and not against)


def sandbox_row(account: Account) -> Row:
    """The kernel's ACCOUNT as a case's row. 12 of the 14 launches in Task 3's log left entries, each of
    this case's among them, so a log with none says nothing, and is no pass."""
    denials = [entry for entry in account.about if DENIED.search(entry)]
    return Row("the system's log (Sandbox)", "-",
               f"{account.total} entries about the probe, {len(denials)} denials to it", "no denial",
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


def applications(folders: core.Folders) -> list[str]:
    """v1 swaps itself in each Applications folder. The first that goes against the design ends it."""
    for root in folders.applications:
        if not root.is_dir():
            raise core.ProbeFailed(f"{root} is not there")
        if (root / core.BUNDLE_NAME).exists():
            raise core.ProbeFailed(f"{root / core.BUNDLE_NAME} is there already: run update_probe.py clean first")
    for root in folders.applications:
        problems = core.concluded(swap_installed(root, folders))
        if problems:
            return problems
    return []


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
