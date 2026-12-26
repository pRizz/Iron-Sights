#!/usr/bin/env python3
"""Keep a builder's Apple TV at `main`'s tip (FORK-123, "The daily update"; tvos.md, "Updating on a schedule").

    python3 scripts/port/tvos_update.py run --rom ROM --device UDID [--checkout DIR]
    python3 scripts/port/tvos_update.py schedule --rom ROM --device UDID [--checkout DIR] [--at HH:MM]
                                                 [--days mon,fri]
    python3 scripts/port/tvos_update.py unschedule
    python3 scripts/port/tvos_update.py status [--checkout DIR]

`run` asks the remote for `main`'s tip. When that commit is the one it last installed and the
Apple TV still reports that build, it does nothing. Otherwise it moves its own checkout (a linked worktree
beside the repository, never the builder's working tree) to the tip, builds the app there with
tvos_build.py and installs it over the earlier copy, whose saves stay. It skips, to try at its
next run, when the remote or the Apple TV does not answer, and when Iron Sights is running on an
Apple TV that is awake: an install ends the game. An install wakes a sleeping Apple TV, and
nothing on the Mac can sleep it again (tvos.md). A failed build or install exits 1 and posts a
notification. The record of what was installed is the checkout's build/tvos/update/installed.json,
with the commit and its build number. The Apple TV reports the build number of the app it has
(its CFBundleVersion, stamped by tvos_build.py's `app`), so a build installed by hand is seen and
replaced; the number alone is not the test, since a branch can reach the same commit count.

`schedule` writes a launchd agent that runs `run` from the checkout's own copy of this file at
--at (04:00 unless given), on --days or every day, in the Mac's time zone, under `caffeinate` so
the Mac stays awake for it. launchd, not cron: a
cron job has no login keychain to sign with, and launchd runs a job the Mac slept through when it
next wakes. The job's lines go to ~/Library/Logs/Iron Sights/tvos-update.log and a build's output
to the checkout's build/tvos/update/last-build.log.
"""
import argparse
import datetime
import fcntl
import json
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tvos_device  # noqa: E402  (beside this file)

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = "scripts/port/tvos_update.py"
REMOTE, BRANCH = "origin", "main"
LABEL = "io.github.prizz.iron-sights.tvos-update"
AGENT = Path.home() / "Library/LaunchAgents" / f"{LABEL}.plist"
LOG = Path.home() / "Library/Logs/Iron Sights/tvos-update.log"
LOCK = Path(tempfile.gettempdir()) / f"{LABEL}.lock"
STATE = "build/tvos/update"
OWNER_ID = "io.github.prizz.iron-sights"
BUNDLE_ID_VARIABLE = "GE_TVOS_BUNDLE_ID"   # tvos_build.py's
GAME = "/IronSights.app/IronSights"
TREE = "build/tvos/video-device"
# The Mac may have just woken with its network still coming up.
REMOTE_TRIES, REMOTE_WAIT_SECONDS, GIT_SECONDS = 4, 15, 120
# Generous: a first build compiles everything, and the job may share the Mac with its owner.
STEP_SECONDS = {"sdl": 1800, "configure": 600, "build": 5400, "app": 600, "install": 900}
JOB_TOOLS = ("python3", "git", "cmake", "ninja", "xcrun")
SYSTEM_PATH = ("/usr/bin", "/bin", "/usr/sbin", "/sbin")


class Skip(Exception):
    """Nothing can be done at this run; the next one tries again."""


class Failure(Exception):
    """The update failed and needs the builder."""


def say(message: str) -> None:
    """Print MESSAGE with the time, since the job's log gathers many days."""
    print(f"{datetime.datetime.now():%Y-%m-%d %H:%M:%S} {message}", flush=True)


def git(folder: Path, *arguments, timeout: float = GIT_SECONDS) -> str:
    """Run git in FOLDER and return its output, raising on a non-zero exit or after TIMEOUT."""
    return subprocess.run(["git", "-C", str(folder), *(str(argument) for argument in arguments)], check=True,
                          capture_output=True, text=True, timeout=timeout).stdout


def default_checkout(repo: Path = ROOT) -> Path:
    """The update's own checkout: beside the main checkout of REPO, which may be a linked worktree."""
    main = Path(git(repo, "rev-parse", "--path-format=absolute", "--git-common-dir").strip()).parent
    return main.with_name(main.name + "-tv-update")


def remote_tip(folder: Path) -> str:
    """The commit at the remote branch's tip, asked from FOLDER; Skip when the remote stays silent."""
    for attempt in range(REMOTE_TRIES):
        try:
            fields = git(folder, "ls-remote", REMOTE, f"refs/heads/{BRANCH}").split()
        except (subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
            reason = (getattr(error, "stderr", None) or str(error)).strip().splitlines()[-1]
            if attempt + 1 < REMOTE_TRIES:
                time.sleep(REMOTE_WAIT_SECONDS)
            continue
        if not fields:
            raise Failure(f"{REMOTE} has no branch {BRANCH}")
        return fields[0]
    raise Skip(f"{REMOTE} did not answer in {REMOTE_TRIES} tries: {reason}")


def read_record(checkout: Path):
    """What the last successful run installed, or None."""
    path = checkout / STATE / "installed.json"
    return json.loads(path.read_text(encoding="utf-8")) if path.is_file() else None


def write_record(checkout: Path, commit: str, build: str, device: str) -> None:
    """Record that COMMIT, whose app reports BUILD, is now on DEVICE."""
    folder = checkout / STATE
    folder.mkdir(parents=True, exist_ok=True)
    record = {"commit": commit, "build": build, "device": device,
              "installed": datetime.datetime.now().astimezone().isoformat(timespec="seconds")}
    (folder / "installed.json").write_text(json.dumps(record, indent=2) + "\n", encoding="utf-8")


def is_current(tip: str, maybe_record, device: str) -> bool:
    """Whether the record says TIP is what DEVICE has."""
    return maybe_record is not None and (maybe_record["commit"], maybe_record["device"]) == (tip, device)


def bundle_id() -> str:
    """The owner's app's identifier, as tvos_build.py's `app` chooses it."""
    return os.environ.get(BUNDLE_ID_VARIABLE) or OWNER_ID


def still_has(device: str, record: dict) -> bool:
    """Whether DEVICE still reports the build in RECORD, rather than no app or one installed by
    hand since; Skip when it does not answer, the record being current."""
    if "build" not in record:   # a record from before the app carried its build number
        return False
    try:
        return tvos_device.build_of(device, bundle_id()) == record["build"]
    except tvos_device.DeviceError as error:
        raise Skip(f"up to date by the record; the Apple TV was not asked ({error})") from error


def built(checkout: Path) -> str:
    """The build number the app just made in CHECKOUT carries (tvos_build.py's build_version)."""
    info = json.loads((checkout / TREE / "generated/build-info.json").read_text(encoding="utf-8"))
    return str(info["build_number"])


def refuse_in_use(device: str) -> None:
    """Skip when DEVICE does not answer, or is awake with Iron Sights running: the process list
    cannot tell a game in play from one left in the background, so an awake Apple TV with the game
    open counts as in use, and a sleeping one does not."""
    try:
        in_use = tvos_device.screen_on(device) and any(
            executable.endswith(GAME) for executable in tvos_device.running(device))
    except tvos_device.DeviceError as error:
        raise Skip(f"the Apple TV did not answer ({error})") from error
    if in_use:
        raise Skip("Iron Sights is open on the Apple TV and its screen is on: not installing over a game")


def sync(repo: Path, checkout: Path, tip: str) -> None:
    """Put CHECKOUT at TIP, making it from REPO as a linked worktree when it does not exist."""
    if not checkout.exists():
        git(repo, "fetch", REMOTE, BRANCH)
        git(repo, "worktree", "add", "--detach", checkout, tip)
        return
    changes = git(checkout, "status", "--porcelain").strip()
    if changes:
        raise Failure(f"{checkout} has local changes, which an update would lose or build in:\n{changes}")
    git(checkout, "fetch", REMOTE, BRANCH)
    git(checkout, "checkout", "--detach", tip)


def build_steps(device: str) -> tuple:
    """The guide's Build section (tvos.md) for the Apple TV DEVICE, each step with its command."""
    tool = [sys.executable, "scripts/port/tvos_build.py"]
    return (("sdl", [*tool, "sdl", "--sdk", "appletvos"]),
            ("configure", ["cmake", "-S", ".", "-B", TREE, "-G", "Ninja", "-DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake",
                           "-DGE_TVOS_SDK=appletvos", "-DCMAKE_BUILD_TYPE=Debug", "-DGE_POINTER_BITS=64",
                           "-DGE_VIDEO=ON",
                           # The owner's Apple TV has RetroAchievements since RA-TV was marked done
                           # (2026-12-26, FORK-136), as the Windows, Linux and macOS releases
                           # have since RA-005.
                           "-DGE_RETROACHIEVEMENTS=ON"]),
            ("build", ["cmake", "--build", TREE]),
            ("app", [*tool, "app", "--sdk", "appletvos", "--device", device]))


def install_step(rom: Path, device: str) -> tuple:
    """The guide's install for ROM and DEVICE."""
    return ("install", [sys.executable, "scripts/port/tvos_build.py", "install", "--rom", str(rom),
                        "--device", device])


def run_step(checkout: Path, step: tuple, log: Path) -> None:
    """Run STEP in CHECKOUT with its output added to LOG, raising Failure with the log's end."""
    name, command = step
    with log.open("a", encoding="utf-8") as output:
        output.write(f"\n== {name}: {' '.join(command)}\n")
        output.flush()
        try:
            status = subprocess.run(command, cwd=checkout, stdout=output, stderr=subprocess.STDOUT,
                                    timeout=STEP_SECONDS[name]).returncode
        except subprocess.TimeoutExpired:
            status = f"no end in {STEP_SECONDS[name]} s"
    if status != 0:
        tail = "\n".join(log.read_text(encoding="utf-8", errors="replace").splitlines()[-15:])
        raise Failure(f"{name} failed ({status}); {log} ends:\n{tail}")


def update(rom: Path, device: str, checkout: Path, repo: Path = ROOT) -> str:
    """Bring DEVICE to the remote tip through CHECKOUT and return what was done, in a line."""
    if not rom.is_file():
        raise Failure(f"no ROM at {rom}")
    tip = remote_tip(checkout if checkout.exists() else repo)
    record = read_record(checkout) if checkout.exists() else None
    if is_current(tip, record, device) and still_has(device, record):
        return f"up to date: {tip[:9]} (build {record['build']}) is on the Apple TV"
    refuse_in_use(device)
    sync(repo, checkout, tip)
    log = checkout / STATE / "last-build.log"
    log.parent.mkdir(parents=True, exist_ok=True)
    log.write_text(f"{tip}\n", encoding="utf-8")
    for step in build_steps(device):
        run_step(checkout, step, log)
    refuse_in_use(device)   # again: the build took minutes
    run_step(checkout, install_step(rom, device), log)
    build = built(checkout)
    try:
        reported = tvos_device.build_of(device, bundle_id())
    except tvos_device.DeviceError as error:
        raise Failure(f"the install ended well, but the Apple TV did not say what it has ({error})") from error
    if reported != build:
        raise Failure(f"the Apple TV reports build {reported} after an install of build {build}")
    write_record(checkout, tip, build, device)
    return f"installed {tip[:9]} (build {build}) on {device}"


def notify(message: str) -> None:
    """Post MESSAGE as a notification; say so when it could not be posted."""
    script = f"display notification {json.dumps(message)} with title \"Iron Sights on Apple TV\""
    try:
        subprocess.run(["osascript", "-e", script], check=True, capture_output=True, timeout=20)
    except (OSError, subprocess.SubprocessError) as error:
        say(f"the notification could not be posted: {error}")


def run(rom: Path, device: str, checkout: Path) -> int:
    """One run of the job: 0 when the Apple TV is current, was updated or the run was skipped."""
    with LOCK.open("w") as lock:
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
        except BlockingIOError:
            say("skipped: another update is running")
            return 0
        try:
            done = update(rom, device, checkout)
        except Skip as skip:
            say(f"skipped: {skip}")
            return 0
        except (Failure, subprocess.CalledProcessError, subprocess.TimeoutExpired) as error:
            detail = getattr(error, "stderr", None) or ""
            say(f"FAILED: {error}{': ' + detail.strip() if detail else ''}")
            notify(f"The update failed: {str(error).splitlines()[0]}")
            return 1
    say(done)
    if done.startswith("installed"):
        notify(done)
    return 0


def parse_time(text: str) -> tuple:
    """HH:MM as (hour, minute)."""
    hour, _, minute = text.partition(":")
    if not (hour.isdigit() and minute.isdigit() and int(hour) < 24 and int(minute) < 60):
        raise argparse.ArgumentTypeError(f"{text!r} is not a time as HH:MM")
    return int(hour), int(minute)


DAYS = ("sun", "mon", "tue", "wed", "thu", "fri", "sat")   # launchd's Weekday: 0 is Sunday


def parse_days(text: str) -> tuple:
    """Day names, comma-separated (mon,fri), as launchd's weekday numbers, in order."""
    names = [name.strip().lower()[:3] for name in text.split(",")]
    if not all(name in DAYS for name in names):
        raise argparse.ArgumentTypeError(f"{text!r} is not a list of days such as mon,fri")
    return tuple(sorted({DAYS.index(name) for name in names}))


def when_text(at: tuple, days: tuple) -> str:
    """AT and DAYS in words, for the schedule's and the status's line."""
    return f"{'daily' if not days else ', '.join(DAYS[day] for day in days)} at {at[0]:02d}:{at[1]:02d}"


def job_path(which=shutil.which) -> str:
    """A PATH for the job, which launchd starts with none of the shell's: where each tool is now."""
    folders = []
    for tool in JOB_TOOLS:
        found = which(tool)
        if found is None:
            raise Failure(f"{tool} is not on PATH, and the job needs it")
        folders.append(str(Path(found).parent))
    return os.pathsep.join(dict.fromkeys([*folders, *SYSTEM_PATH]))


def agent(rom: Path, device: str, checkout: Path, at: tuple, path: str, python: str, days: tuple = ()) -> dict:
    """The launchd agent that runs CHECKOUT's own copy of this file at AT, the Mac's local time,
    on each of DAYS or every day."""
    time_of_day = {"Hour": at[0], "Minute": at[1]}
    environment = {"PATH": path}
    if os.environ.get(BUNDLE_ID_VARIABLE):
        environment[BUNDLE_ID_VARIABLE] = os.environ[BUNDLE_ID_VARIABLE]
    return {"Label": LABEL,
            "ProgramArguments": ["/usr/bin/caffeinate", "-i", python, str(checkout / SCRIPT), "run",
                                 "--rom", str(rom), "--device", device, "--checkout", str(checkout)],
            "StartCalendarInterval": [{"Weekday": day, **time_of_day} for day in days] or time_of_day,
            "WorkingDirectory": str(checkout),
            "EnvironmentVariables": environment,
            "StandardOutPath": str(LOG), "StandardErrorPath": str(LOG)}


def launchctl(*arguments) -> subprocess.CompletedProcess:
    """Run launchctl and return its result, for the caller to judge."""
    return subprocess.run(["launchctl", *arguments], capture_output=True, text=True, timeout=60)


def domain() -> str:
    """This user's launchd domain."""
    return f"gui/{os.getuid()}"


def unload() -> bool:
    """Remove the agent from launchd when it is loaded; whether it was."""
    if launchctl("print", f"{domain()}/{LABEL}").returncode != 0:
        return False
    result = launchctl("bootout", f"{domain()}/{LABEL}")
    if result.returncode != 0:
        raise Failure(f"launchctl bootout failed: {result.stderr.strip()}")
    return True


def schedule(rom: Path, device: str, checkout: Path, at: tuple, days: tuple = ()) -> int:
    """Make the checkout when it is missing, write the agent and load it."""
    rom, checkout = rom.resolve(), checkout.resolve()
    if not rom.is_file():
        raise Failure(f"no ROM at {rom}")
    if not (checkout / SCRIPT).is_file():   # no checkout yet, or one from before this tool
        sync(ROOT, checkout, remote_tip(ROOT))
    if not (checkout / SCRIPT).is_file():
        raise Failure(f"{checkout} has no {SCRIPT}: {REMOTE}/{BRANCH} must hold it before the job can run it")
    python = shutil.which("python3") or sys.executable
    LOG.parent.mkdir(parents=True, exist_ok=True)
    AGENT.parent.mkdir(parents=True, exist_ok=True)
    unload()
    AGENT.write_bytes(plistlib.dumps(agent(rom, device, checkout, at, job_path(), python, days)))
    result = launchctl("bootstrap", domain(), str(AGENT))
    if result.returncode != 0:
        raise Failure(f"launchctl bootstrap failed: {result.stderr.strip()}")
    print(f"scheduled {LABEL} {when_text(at, days)}\n  agent    {AGENT}\n  checkout {checkout}\n"
          f"  log      {LOG}")
    return 0


def unschedule() -> int:
    """Unload the agent and delete its file; the checkout and the log stay."""
    was_loaded = unload()
    AGENT.unlink(missing_ok=True)
    print(f"{'unscheduled' if was_loaded else 'was not scheduled:'} {LABEL}; the checkout and {LOG} are left")
    return 0


def status(checkout: Path) -> int:
    """Print the schedule, the record and the remote's tip."""
    if AGENT.is_file():
        when = plistlib.loads(AGENT.read_bytes())["StartCalendarInterval"]
        times = when if isinstance(when, list) else [when]
        days = tuple(time["Weekday"] for time in times if "Weekday" in time)
        loaded = launchctl("print", f"{domain()}/{LABEL}").returncode == 0
        print(f"scheduled {when_text((times[0]['Hour'], times[0]['Minute']), days)} "
              f"({'loaded' if loaded else 'NOT loaded'})")
    else:
        print("not scheduled")
    record = read_record(checkout) if checkout.exists() else None
    print(f"checkout  {checkout}{'' if checkout.exists() else ' (not made yet)'}")
    print(f"installed {record['commit'][:9]} (build {record.get('build', '?')}) on {record['device']} "
          f"at {record['installed']}" if record else "installed nothing yet")
    try:
        print(f"{REMOTE}/{BRANCH} {remote_tip(checkout if checkout.exists() else ROOT)[:9]}")
    except Skip as skip:
        print(f"{REMOTE}/{BRANCH} unknown: {skip}")
    return 0


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    sub = parser.add_subparsers(dest="command", required=True)
    commands = {name: sub.add_parser(name, help=what) for name, what in (
        ("run", "update the Apple TV now if main has moved"),
        ("schedule", "run `run` on a schedule from a launchd agent"))}
    for command in commands.values():
        command.add_argument("--rom", type=Path, required=True)
        command.add_argument("--device", required=True, help="the Apple TV's UDID")
        command.add_argument("--checkout", type=Path, help="default: beside the repository, named -tv-update")
    commands["schedule"].add_argument("--at", type=parse_time, default=(4, 0), metavar="HH:MM",
                                      help="the Mac's local time; default: 04:00")
    commands["schedule"].add_argument("--days", type=parse_days, default=(), metavar="mon,fri",
                                      help="default: every day")
    sub.add_parser("unschedule", help="remove the launchd agent")
    sub.add_parser("status", help="the schedule, what is installed and main's tip").add_argument(
        "--checkout", type=Path)
    arguments = parser.parse_args(argv)
    try:
        if arguments.command == "unschedule":
            return unschedule()
        checkout = arguments.checkout or default_checkout()
        if arguments.command == "run":
            return run(arguments.rom, arguments.device, checkout)
        if arguments.command == "schedule":
            return schedule(arguments.rom, arguments.device, checkout, arguments.at, arguments.days)
        return status(checkout)
    except Failure as failure:
        print(f"tvos_update.py: {failure}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
