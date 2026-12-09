#!/usr/bin/env python3
"""Run the headless game's harnesses in the tvOS simulator (TV-001, scripts/port/apple_tv_tv_001.md).

`run [--device NAME_OR_UDID] -- COMMAND...` picks a tvOS simulator (by default the newest runtime's
newest Apple TV 4K), boots it if it is shut down and waits until it has booted, runs COMMAND with
IRONSIGHTS_TVOS_SIMULATOR set to the device's UDID, and shuts the device down afterwards only if it
booted it, also after a failure or Ctrl-C. The exit status is COMMAND's.

A harness that starts the game goes through three functions, which do nothing while the variable is
unset:

- `launch(child)` gives the argv: `xcrun simctl spawn UDID CHILD`, refusing an executable not built
  for the tvOS simulator, so a harness never passes by running the host's build.
- `environment(env, cwd)` gives the environment: simctl passes the child only `SIMCTL_CHILD_`
  variables, so every variable the harness set or changed goes under that prefix, its relative paths
  made absolute (the child starts in the device's data folder, not in CWD); the host's display
  variables (its SDL video driver, the macOS window's hiding) are left out, as the simulator has UIKit,
  and the game sees no controller (CHILD_DEFAULTS), as a host's tool run has none.
- `status(code, text)` turns simctl's 128 + n for a signal back into -n, as a host run reports it.
- `run_child(child, cwd=, env=, ...)` is `subprocess.run` through `launch` and `environment`, with
  `end` after it; a harness that reads the child's output as it comes uses the three itself.
- `where()` names the simulator for a harness's report.
- `end(child)`, called after every run, ends a copy of CHILD still running in the simulator. simctl
  passes SIGTERM and SIGINT to the child, but after a SIGKILL (a timeout's, a watchdog's) the child
  kept running about two times in five when this was measured, adopted by the simulator's launchd.

    python3 scripts/port/tvos_sim.py run -- python3 scripts/port/lp64_boot.py --rom "$ROM" \\
        --expect-run --frames 600 build/tvos/headless/IronSights
"""
import argparse
import functools
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
import time
from typing import Mapping, Optional

VARIABLE = 'IRONSIGHTS_TVOS_SIMULATOR'
CHILD_PREFIX = 'SIMCTL_CHILD_'
SIMULATOR_PLATFORM = 'TVOSSIMULATOR'
BOOT_SECONDS = 180
SIMCTL_SECONDS = 120
END_SECONDS = 10
TVOS_RUNTIME = re.compile(r'\.tvOS-(\d+)-(\d+)$')
APPLE_TV_4K = re.compile(r'^Apple TV 4K \((\d+)\w* generation\)$')
SIGNAL_LINE = re.compile(r'^Child process terminated with signal (\d+)', re.MULTILINE)
# The host's display, which the tools set for a run with video (lp64_play_run.host_video_variables):
# its SDL video driver and the macOS window's hiding. In the simulator SDL has UIKit alone and the
# game fills the screen, so none of them is passed (TV-002 Task 5).
HOST_DISPLAY_VARIABLES = ('SDL_VIDEODRIVER', 'GE_WINDOW_HIDDEN', 'SDL_MAC_BACKGROUND_APP')
# What every child gets unless the harness sets it: SDL's game controller driver off. The simulator
# gives the game a controller ('Gamepad', not marked a Siri Remote, so SDL_TV_REMOTE_AS_JOYSTICK
# leaves it), and the game's prompts then name its buttons, where a host's tool run has none
# (TV-002 Task 6: a watch page's picture differed from Linux's).
CHILD_DEFAULTS = {'SDL_JOYSTICK_MFI': '0'}


class SimulatorError(Exception):
    """The simulator could not be picked, booted or used."""


def simctl(*arguments: str, timeout: float = SIMCTL_SECONDS) -> subprocess.CompletedProcess:
    """Runs `xcrun simctl ARGUMENTS` and returns it finished, its output as text."""
    return subprocess.run(['xcrun', 'simctl', *arguments], capture_output=True, text=True, timeout=timeout)


def checked_simctl(*arguments: str, timeout: float = SIMCTL_SECONDS) -> subprocess.CompletedProcess:
    done = simctl(*arguments, timeout=timeout)
    if done.returncode != 0:
        raise SimulatorError(f'simctl {" ".join(arguments)} failed ({done.returncode}): {done.stderr.strip()}')
    return done


def pick_device(listing: Mapping, wanted: Optional[str]) -> dict:
    """The device in `simctl list -j devices available`'s LISTING named WANTED (a name or a UDID), or by
    default the newest tvOS runtime's newest Apple TV 4K at its own resolution."""
    runtimes = sorted(((tuple(int(part) for part in match.groups()), devices)
                       for runtime, devices in listing.get('devices', {}).items()
                       if (match := TVOS_RUNTIME.search(runtime))), key=lambda item: item[0], reverse=True)
    if not any(devices for _, devices in runtimes):
        raise SimulatorError('no tvOS simulator is available: install the tvOS simulator runtime in Xcode')
    if wanted is not None:
        for _, devices in runtimes:
            for device in devices:
                if wanted in (device['name'], device['udid']):
                    return device
        raise SimulatorError(f'no available tvOS simulator is named {wanted!r}')
    for _, devices in runtimes:
        fours = [(int(match.group(1)), device) for device in devices
                 if (match := APPLE_TV_4K.match(device['name']))]
        if fours:
            return max(fours, key=lambda item: item[0])[1]
    raise SimulatorError('no Apple TV 4K simulator is available: name one with --device')


def device_state(wanted: Optional[str]) -> dict:
    """The picked device as `simctl list` describes it now."""
    return pick_device(json.loads(checked_simctl('list', '-j', 'devices', 'available').stdout), wanted)


class Booted:
    """A context giving a booted simulator's UDID; it shuts the device down on leaving only if it booted
    it, so a simulator the owner has running is left running."""

    def __init__(self, wanted: Optional[str]):
        self.wanted = wanted
        self.udid = ''
        self.booted_here = False

    def __enter__(self) -> str:
        device = device_state(self.wanted)
        self.udid = device['udid']
        if device['state'] == 'Shutdown':
            checked_simctl('boot', self.udid)
            self.booted_here = True
        try:
            checked_simctl('bootstatus', self.udid, '-b', timeout=BOOT_SECONDS)
        except subprocess.TimeoutExpired as error:
            self.shut_down_quietly()
            raise SimulatorError(f'{device["name"]} ({self.udid}) did not boot in {BOOT_SECONDS} s') from error
        except BaseException:
            self.shut_down_quietly()
            raise
        return self.udid

    def __exit__(self, kind, value, traceback) -> None:
        if not self.booted_here:
            return
        if kind is not None:
            self.shut_down_quietly()
            return
        checked_simctl('shutdown', self.udid)

    def shut_down_quietly(self) -> None:
        """Shuts down what this context booted while another error is on its way out; a failure here is
        printed, so that error stays the one reported."""
        if not self.booted_here:
            return
        try:
            done = simctl('shutdown', self.udid)
            failure = done.stderr.strip() if done.returncode else ''
        except (OSError, subprocess.SubprocessError) as error:
            failure = str(error)
        if failure:
            print(f'tvos_sim: could not shut down {self.udid}: {failure}', file=sys.stderr)


@functools.lru_cache(maxsize=None)
def build_platform(path: Path, stamp: float) -> str:
    """The build platform in PATH's LC_BUILD_VERSION (TVOSSIMULATOR, MACOS, ...), read with vtool; STAMP,
    the file's change time, keys the cache so a rebuilt file is read again."""
    done = subprocess.run(['vtool', '-show-build', str(path)], capture_output=True, text=True,
                          timeout=SIMCTL_SECONDS)
    match = re.search(r'^\s*platform (\S+)', done.stdout, re.MULTILINE)
    if done.returncode != 0 or match is None:
        raise SimulatorError(f'vtool cannot read the build platform of {path}: {done.stderr.strip()}')
    return match.group(1)


def launch(child: Path) -> list[str]:
    """The argv that starts CHILD: on the host, or in the simulator IRONSIGHTS_TVOS_SIMULATOR names."""
    udid = os.environ.get(VARIABLE)
    if not udid:
        return [str(child)]
    resolved = child.resolve()
    found = build_platform(resolved, resolved.stat().st_mtime)
    if found != SIMULATOR_PLATFORM:
        raise SimulatorError(f'{child} is built for {found}, not the tvOS simulator ({SIMULATOR_PLATFORM})')
    return ['xcrun', 'simctl', 'spawn', udid, str(resolved)]


def environment(env: dict[str, str], cwd: Optional[Path] = None) -> dict[str, str]:
    """ENV for the child, as a harness would pass it to a host run whose working folder is CWD (by
    default the current one). In the simulator: the host's variables, without stale SIMCTL_CHILD_ ones,
    plus SIMCTL_CHILD_NAME for each variable ENV sets or changes against the host's, except the host's
    display (HOST_DISPLAY_VARIABLES), and for each of CHILD_DEFAULTS that ENV does not set; a value
    naming a file or folder relative to CWD is made absolute."""
    if not os.environ.get(VARIABLE):
        return env
    base = Path(cwd) if cwd is not None else Path.cwd()
    result = {key: value for key, value in os.environ.items() if not key.startswith(CHILD_PREFIX)}
    result.update({CHILD_PREFIX + key: value for key, value in CHILD_DEFAULTS.items()})
    for key, value in env.items():
        if key.startswith(CHILD_PREFIX) or key in HOST_DISPLAY_VARIABLES or os.environ.get(key) == value:
            continue
        if value and not os.path.isabs(value) and (base/value).exists():
            value = str((base/value).resolve())
        result[CHILD_PREFIX + key] = value
    return result


def process_listing() -> str:
    """Every process's id and command line, from ps: the simulator's processes are the host's."""
    return subprocess.run(['ps', '-axo', 'pid=,command='], capture_output=True, text=True, check=True,
                          timeout=SIMCTL_SECONDS).stdout


def matching_pids(listing: str, path: str) -> list[int]:
    """The ids in ps's LISTING of processes running the executable at PATH, whatever their arguments;
    the simctl that spawned one names PATH only as an argument and is not matched."""
    found = []
    for line in listing.splitlines():
        pid, _, command = line.strip().partition(' ')
        if command == path or command.startswith(path + ' '):
            found.append(int(pid))
    return found


def end(child: Path) -> None:
    """Ends any copy of CHILD still running in the simulator, waiting until it has gone (END_SECONDS at
    most). Nothing happens while IRONSIGHTS_TVOS_SIMULATOR is unset."""
    if not os.environ.get(VARIABLE):
        return
    path = str(child.resolve())
    deadline = time.monotonic() + END_SECONDS
    while pids := matching_pids(process_listing(), path):
        if time.monotonic() > deadline:
            raise SimulatorError(f'{path} still runs in the simulator after {END_SECONDS} s (pids {pids})')
        for pid in pids:
            try:
                os.kill(pid, signal.SIGKILL)
            except ProcessLookupError:
                pass
        time.sleep(0.1)


def status(code: Optional[int], text: str) -> Optional[int]:
    """CODE as a host run would report it: simctl gives a signal n as 128 + n with a line of its own in
    TEXT, which becomes -n. Any other status, and None for a timeout, pass through."""
    if code is None or code <= 128:
        return code
    if any(int(number) == code - 128 for number in SIGNAL_LINE.findall(text)):
        return 128 - code
    return code


def run_child(child: Path, *, cwd: Path, env: dict[str, str], **options) -> subprocess.CompletedProcess:
    """subprocess.run of CHILD from CWD with ENV and OPTIONS, in the simulator when the variable is set,
    ending a copy left there afterwards, a timeout's included. Pass the status through status() with
    the run's output."""
    try:
        return subprocess.run(launch(child), cwd=cwd, env=environment(env, cwd), **options)
    finally:
        end(child)


def where() -> str:
    """'tvOS simulator UDID' while IRONSIGHTS_TVOS_SIMULATOR is set, else ''."""
    udid = os.environ.get(VARIABLE)
    return f'tvOS simulator {udid}' if udid else ''


def announce() -> None:
    """Prints where a harness's children run, when that is the simulator."""
    if where():
        print(f'Running each child in the {where()}', flush=True)


def run(command: list[str], wanted: Optional[str]) -> int:
    """Runs COMMAND with a booted simulator named in its environment; returns its status."""
    with Booted(wanted) as udid:
        print(f'tvos_sim: running in the tvOS simulator {udid}', file=sys.stderr, flush=True)
        try:
            return subprocess.run(command, env=dict(os.environ, **{VARIABLE: udid})).returncode
        except OSError as error:
            print(f'tvos_sim: cannot run {command[0]}: {error}', file=sys.stderr)
            return 127


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = parser.add_subparsers(dest='action', required=True)
    runner = sub.add_parser('run', help='Run a command with a booted tvOS simulator')
    runner.add_argument('--device', help='a simulator name or UDID (default: the newest Apple TV 4K)')
    runner.add_argument('command', nargs=argparse.REMAINDER, help='after --')
    options = parser.parse_args(argv)
    command = options.command[1:] if options.command[:1] == ['--'] else options.command
    if not command:
        parser.error('run needs a command after --')
    try:
        return run(command, options.device)
    except SimulatorError as error:
        print(f'tvos_sim: {error}', file=sys.stderr)
        return 2
    except KeyboardInterrupt:
        return 130


if __name__ == '__main__':
    sys.exit(main())
