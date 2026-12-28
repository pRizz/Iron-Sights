"""The Mac leg of update_cycle.py (FORK-095, UPD-008): how a released app is checked and started.

Release N's app runs from a folder of its own in the tool's work folder, with a HOME and a data
root there too, so the run reads and writes nothing of the owner's. A released app moves itself
into an Applications folder only when it cannot replace itself where it is, so refusal() starts
nothing that could not: the app updates in place. A case runs once, since a run can leave the
mark that makes the next one move.
"""
import contextlib
import os
from pathlib import Path
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_cycle_checks as checks  # noqa: E402  (beside this file)

TOOL_SECONDS = 120
KILL_SECONDS = 30
QUARANTINE = "com.apple.quarantine"


def owners_folders():
    """The folders no case may lie in: both Applications folders, the player's data and, by the
    system's record rather than HOME, wherever a download lands."""
    if os.name == "nt":  # no pwd there, and no run of a Mac case
        home = Path.home()
    else:
        import pwd
        home = Path(pwd.getpwuid(os.getuid()).pw_dir)
    return (Path("/Applications"), home / "Applications", home / "Library/Application Support/Iron Sights",
            home / "Downloads")


def inside(path, folder):
    """Whether PATH is FOLDER or lies in it, on a disk that ignores case."""
    path, folder = str(path).casefold(), str(folder).casefold()
    return path == folder or path.startswith(folder + "/")


def folder_refusal(folder):
    """Why no case may lie in FOLDER, or None. Links are followed, and a folder that goes by two
    names (/Applications, also reached on the data volume) is known by its file."""
    real = Path(folder).resolve()
    if any(part.casefold().endswith(".app") for part in real.parts):
        return f"{real} lies inside an app"
    for owned in owners_folders():
        if inside(real, owned.resolve()) or (owned.is_dir() and any(
                path.is_dir() and os.path.samefile(path, owned) for path in (real, *real.parents))):
            return f"{real} lies in {owned}"
    return None


def output(*command):
    return subprocess.run([str(part) for part in command], capture_output=True, text=True, timeout=TOOL_SECONDS)


def signature_valid(app):
    return output("codesign", "--verify", "--deep", "--strict", app).returncode == 0


def refusal(case):
    """Why CASE must not be started, or None. Each answer is a way the run could leave its folder,
    or an app that is not as its release signed it."""
    if sys.platform != "darwin":
        return "the Mac's app runs only on a Mac: name the other flavors with --flavors"
    case = Path(case).resolve()
    why = folder_refusal(case)
    if why:
        return f"{why}: give another --work"
    app, data = checks.app_path(case), case / "data"
    if not app.is_dir() or not data.is_dir():
        return "it is not prepared"
    if (data / "Data/Updates").exists():
        return "it has already run: prepare it again"
    if "/AppTranslocation/" in str(app.resolve()):
        return "macOS has translocated its app"
    # -l lists what there is and ends 0 with nothing to list: any other status is no answer.
    attributes = output("xattr", "-lr", app)
    if attributes.returncode != 0:
        return (f"xattr could not ask (status {attributes.returncode}: {attributes.stderr.strip()}) "
                "whether its app is quarantined")
    if QUARANTINE in attributes.stdout:
        return f"its app carries {QUARANTINE}, so macOS may translocate it"
    if not (os.access(app.parent, os.W_OK | os.X_OK) and os.access(app, os.W_OK)
            and app.stat().st_dev == data.stat().st_dev):
        return ("its app cannot be replaced where it is (not writable, or on another disk than its data), "
                "so it could move itself into an Applications folder")
    if not signature_valid(app):
        return "codesign --verify --deep --strict refuses its app"
    return None


def environment(inherited, case):
    """A player's run with no test switch: a hidden window, no sound, no keyboard or mouse, no crash
    report, and every folder the game writes under CASE. GE_FRAMES and GE_NOUPDATE go with every
    other game variable INHERITED holds, so the updater checks at launch as it does for a player."""
    # Here, not at the top: the other legs run on Windows and need none of the Mac's harness.
    import lp64_play_run  # noqa: E402
    import macos_platform  # noqa: E402
    fixed = {"HOME": str(case / "home"), "GE_DATA_ROOT": str(case / "data"),
             "GE_ICON_CACHE_DIR": str(case / "icon cache"), "GE_CRASH_REPORTING": "0"}
    return macos_platform.run_environment(inherited, lp64_play_run.host_video_variables("darwin"), fixed)


def end_processes(folder):
    """Kills what the game left running from FOLDER (its icon worker)."""
    listing = output("ps", "-axww", "-o", "pid=,comm=")
    if listing.returncode != 0:
        raise RuntimeError(f"ps could not list what is left running (status {listing.returncode}: "
                           f"{listing.stderr.strip()})")
    for line in listing.stdout.splitlines():
        number, _, program = line.strip().partition(" ")
        if inside(program.strip(), folder):
            print(f"killing a process the game left (process {number})")
            with contextlib.suppress(ProcessLookupError):  # it ended since the listing
                os.kill(int(number), 9)


def start(case):
    """Starts CASE's app, never through `open`; returns a function that stops it and one that says
    whether it may still run. The updater's restart is an exec, so the process stays this one."""
    case = Path(case).resolve()
    reason = refusal(case)
    if reason:
        raise SystemExit(f"{case.name}: not started: {reason}")
    (case / "home").mkdir(exist_ok=True)
    with open(case / "run.log", "wb") as out:
        game = subprocess.Popen([str(checks.app_path(case) / "Contents/MacOS/IronSights")], cwd=case,
                                env=environment(dict(os.environ), case), stdin=subprocess.DEVNULL,
                                stdout=out, stderr=subprocess.STDOUT)

    def stop():
        if game.poll() is None:
            game.kill()
        game.wait(timeout=KILL_SECONDS)
        end_processes(case)

    return stop, lambda: game.poll() is None
