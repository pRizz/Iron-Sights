#!/usr/bin/env python3
"""The tvOS game without a ROM stops by name in the simulator (TV-005 Task 2).

As macos_no_rom.sh does on the Mac: with GE_ROM unset, GE_NOINPUT=1 and GE_NOMSGBOX=1 (and crash
reports sent nowhere), the game must log `ge: romdata: NO ROM` and stop, not crash or wait.

- HEADLESS, the headless simulator build, is copied into an empty folder (it would otherwise make
  its Data folder beside the build) and spawned there; it must exit 3.
- APP, an app from `tvos_build.py app --sdk appletvsimulator`, is installed, launched with
  `simctl launch --console-pty` (which does not pass the app's exit status on), and must log the
  line and end within LAUNCH_SECONDS. It is terminated and uninstalled afterwards, a failure too.

    python3 scripts/port/tvos_no_rom.py build/tvos/headless/IronSights [build/tvos/app/IronSights.app]
        [--device NAME_OR_UDID]

It boots the simulator if it is shut down, and shuts down one it booted. Each check prints
`OK: stopped without a ROM (...)`; a failure prints FAIL and the exit status is 1. CI runs it on
the macOS runner, which has no ROM.
"""
import argparse
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import tvos_build  # noqa: E402
import tvos_sim  # noqa: E402

NO_ROM_LINE = "ge: romdata: NO ROM"
EXIT_NO_ROM = 3
LAUNCH_SECONDS = 90
CHILD_ENV = {"GE_NOINPUT": "1", "GE_NOMSGBOX": "1", "GE_SENTRY_DSN": "http://key@127.0.0.1:9/1"}


class NoRomError(Exception):
    """The game did not stop by name without a ROM."""


def child_env() -> dict:
    """The host's variables without GE_ROM, with CHILD_ENV."""
    env = {key: value for key, value in os.environ.items() if key != "GE_ROM"}
    env.update(CHILD_ENV)
    return env


def judge(what: str, code, text: str) -> str:
    """The OK line for WHAT, or NoRomError naming why its run (status CODE, output TEXT) failed."""
    if code is not None and code < 0:
        raise NoRomError(f"{what} crashed with signal {-code}:\n{text}")
    if NO_ROM_LINE not in text:
        raise NoRomError(f"{what}'s log lacks '{NO_ROM_LINE}':\n{text}")
    if code is not None and code != EXIT_NO_ROM:
        raise NoRomError(f"{what} exited {code}, expected {EXIT_NO_ROM}:\n{text}")
    return f"OK: stopped without a ROM ({what})"


def check_headless(executable: Path) -> str:
    """Spawns a copy of EXECUTABLE in an empty folder with no ROM; its OK line, or NoRomError."""
    with tempfile.TemporaryDirectory(prefix="midas no-rom ") as work:
        copy = Path(work) / "IronSights"
        shutil.copy2(executable, copy)
        try:
            done = tvos_sim.run_child(copy, cwd=Path(work), env=child_env(), capture_output=True, text=True,
                                      timeout=LAUNCH_SECONDS)
        except subprocess.TimeoutExpired as error:
            raise NoRomError(f"{executable} did not stop within {LAUNCH_SECONDS} s") from error
    text = done.stdout + done.stderr
    return judge(f"{executable}, {tvos_sim.where()}", tvos_sim.status(done.returncode, text), text)


def check_app(app: Path) -> str:
    """Installs APP, launches it with no ROM and uninstalls it, a failure too; its OK line, or NoRomError."""
    udid = os.environ[tvos_sim.VARIABLE]
    bundle_id = plistlib.loads((app / "Info.plist").read_bytes())["CFBundleIdentifier"]
    try:
        # Inside the try: an install that timed out may still finish (tvos_build.installed).
        tvos_sim.checked_simctl("install", udid, str(app))
        line = launch(app, udid, bundle_id)
    except BaseException:
        tvos_build.end_app(udid, bundle_id)
        raise
    # The app has normally ended already, when terminate fails; the uninstall must succeed, and is
    # waited for, since a shutdown straight after it brought the app back (tvos_build.wait_uninstalled).
    tvos_sim.simctl("terminate", udid, bundle_id)
    tvos_sim.checked_simctl("uninstall", udid, bundle_id)
    tvos_build.wait_uninstalled(udid, bundle_id)
    return line


def launch(app: Path, udid: str, bundle_id: str) -> str:
    """Launches the installed BUNDLE_ID with no ROM; its OK line, or NoRomError."""
    try:
        done = subprocess.run(["xcrun", "simctl", "launch", "--console-pty", "--terminate-running-process",
                               udid, bundle_id], env=tvos_sim.environment(child_env()), capture_output=True,
                              text=True, timeout=LAUNCH_SECONDS)
    except subprocess.TimeoutExpired as error:
        raise NoRomError(f"{bundle_id} did not stop within {LAUNCH_SECONDS} s") from error
    text = done.stdout + done.stderr
    if done.returncode != 0:
        raise NoRomError(f"simctl launch {bundle_id} failed ({done.returncode}):\n{text}")
    return judge(f"{app}, {tvos_sim.where()}", None, text)


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("headless", type=Path, help="the headless simulator build")
    parser.add_argument("app", type=Path, nargs="?", help="an app built for the simulator")
    parser.add_argument("--device", help="the simulator's name or UDID (default: the newest Apple TV 4K)")
    args = parser.parse_args(argv)
    try:
        with tvos_sim.Booted(args.device) as udid:
            os.environ[tvos_sim.VARIABLE] = udid
            print(check_headless(args.headless), flush=True)
            if args.app is not None:
                print(check_app(args.app), flush=True)
    except (NoRomError, tvos_sim.SimulatorError, OSError, subprocess.SubprocessError) as error:
        print(f"FAIL: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
