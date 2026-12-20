"""The macOS platform check's weapon icon cases (MAC-003 Task 6): the game prepares its weapon
icons with the background worker process the Linux builds use. They need the worker's code under
port/fast3d/, the strict tier, so they live on the branch macos/strict with it until that branch
lands; macos_platform_cases.strict_cases registers them when this file is there.

Each case runs a stand-in bundle hidden, with GE_ICON_CACHE_DIR in the case's folder (a name with
a space), and needs the ROM: the worker renders the weapons from it. A worker is found by its
executable's path, the bundle's copy in the case's folder, so a case sees and stops only the
processes of its own run, never another copy of the game.

Case (n) is the worker's sound (FORK-019): the worker is a second game playing Dam behind the
first one's startup screens, and must open no sound device. It starts the game as the worker
with SDL told to write its sound to a file (SDL's disk driver), so a game that opens what the
environment names is caught by the file, and no run of the case can be heard.

Case (o) is HDR Output (MAC-007, FORK-082): the window's back buffer is a float one, the game
asks AppKit for the window's extended range and reads the screen's headroom, and the renderer's
remembered GL state still matches the driver's with the pass at swap in each frame. The window is
hidden, so nothing is shown brighter than white: that is the owner's to look at. Case (p) is the
same game with no HDR setting saved: HDR Output starts on in a new install (FORK-082, 2026-12-20).
"""
from pathlib import Path
import os
import re
import signal
import subprocess
import sys
import time
import zlib
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
from macos_platform_cases import (LAUNCH_LINE, PLAYER_FOLDER, ROOT, Watch, place_bundle,  # noqa: E402
                                  processes_of)

if TYPE_CHECKING:
    from macos_platform import Context

CACHE_FORMAT = ROOT/'port/include/port_icon_cache_format.h'
CACHE_VERSION = re.compile(r'^#define PORT_ICON_CACHE_VERSION (\d+)$', re.MULTILINE)
REUSED_LINE = 'ge: icons: reusing validated cache'
# The worker's own log, which the game keeps beside the cache after a preparation (FORK-019).
KEPT_LOG = 'last-preparation.log'
READY_LINE = 'ge: icons: background preparation ready'
BACKGROUND_FRAMES = 1200
KILLED_FRAMES = 3000
POLL_SECONDS = 0.2
WORKER_START_SECONDS = 60
GONE_SECONDS = 1
OPENED_DRIVER = re.compile(r"^ge: audio: opened the default device on driver '([^']*)'", re.MULTILINE)
# HDR Brightness at half way, so the pass at swap runs its scaled copy (a hidden window's screen
# keeps a little headroom, and the scale is that headroom to the power of the share).
HDR_INI = 'hdr_output=1\nhdr_brightness=50\n'
# What a game with HDR Output on logs (gfx_hdr.inl, gfx_sdl2.cpp), in the order it logs them.
HDR_LINES = ("HDR Output: the window's back buffer is float",
             "HDR Output: the window's extended range is on")
HDR_HEADROOM = re.compile(r'^HDR Output: screen headroom (?:available|none), [0-9.]+ times white now,'
                          r' [0-9.]+ at most$', re.MULTILINE)
HDR_REFUSALS = ('HDR Output: unavailable', 'no context with a float back buffer', 'ge: glshadow: MISMATCH')


def cache_version(header: str) -> int:
    """The cache format's version, PORT_ICON_CACHE_VERSION, in HEADER's text."""
    found = CACHE_VERSION.search(header)
    if found is None:
        raise ValueError('no PORT_ICON_CACHE_VERSION')
    return int(found.group(1))


def cache_name(version: int, rom: bytes) -> str:
    """The cache file's name for a cache of VERSION from ROM, as weapon_cache.cpp names it: the
    ROM's fingerprint is the CRC-32 of its image (romdata.c)."""
    return f'weapon-icons-v{version}-{zlib.crc32(rom):08x}.cache'


def stop_all(program: Path) -> None:
    """Kills every process still running PROGRAM, so that no case leaves one behind."""
    for pid in processes_of(program):
        try:
            os.kill(pid, signal.SIGKILL)
        except ProcessLookupError:
            pass


def start(context: 'Context', program: Path, home: Path, frames: int) -> tuple[subprocess.Popen, Path]:
    """Starts PROGRAM hidden with HOME, the case's icon cache, the ROM and a background
    preparation, playing Dam for FRAMES frames, and returns the process and its log's path."""
    # Lazily: macos_platform imports this file through macos_platform_cases.
    from macos_platform import run_environment
    icons = context.folder/'icon cache'
    icons.mkdir(exist_ok=True)
    fixed = {'HOME': str(home), 'GE_ICON_CACHE_DIR': str(icons), 'GE_FRAMES': str(frames), 'GE_SEED': '1',
             'GE_ROM': str(context.maybe_rom), 'GE_STAGE': 'dam', 'GE_ICON_CACHE_BACKGROUND': '1'}
    env = run_environment(dict(os.environ), lp64_play_run.VIDEO_VARIABLES, fixed)
    log_path = context.folder/f'run-{frames}.log'
    with log_path.open('w', encoding='utf-8') as log:
        game = subprocess.Popen([str(program)], cwd=context.folder, env=env, stdout=log,
                                stderr=subprocess.STDOUT)
    return game, log_path


def workers_of(game: subprocess.Popen, program: Path) -> list[int]:
    """The ids of the workers GAME, running PROGRAM, has now."""
    return [pid for pid in processes_of(program) if pid != game.pid]


def case_icons_prepared_in_foreground(context: 'Context') -> list[str]:
    """(h) With GE_ICON_CACHE_FORCE=1 the stand-in bundle prepares its icons before it plays: the
    cache file of the ROM's name is there after the run with the worker's log kept beside it, and
    the next run reuses the cache."""
    program = place_bundle(context)
    home = context.folder/'home h'
    home.mkdir()
    name = cache_name(cache_version(CACHE_FORMAT.read_text(encoding='ascii')), context.maybe_rom.read_bytes())
    try:
        first = context.run(program, home, {'GE_ICON_CACHE_FORCE': '1'})
        problems = context.checked(first)
        if not (context.folder/'icon cache'/name).is_file():
            problems.append(f'no cache file {name}; the run said: {icon_lines(first.log)}')
        kept = context.folder/'icon cache'/KEPT_LOG
        problems += kept_log_problems(kept.read_text(encoding='utf-8', errors='replace') if kept.is_file() else None)
        second = context.run(program, home)
    finally:
        stop_all(program)
    problems += [f'second run: {problem}' for problem in context.checked(second)]
    if REUSED_LINE not in second.log:
        problems.append(f'second run: no line: {REUSED_LINE}')
    return problems


def kept_log_problems(maybe_log: str | None) -> list[str]:
    """What is wrong with the worker's kept log, whose text is MAYBE_LOG (None: there is no such
    file): it must be there and show the worker launching Dam."""
    if maybe_log is None:
        return [f'no {KEPT_LOG} beside the cache']
    if LAUNCH_LINE not in maybe_log:
        return [f'{KEPT_LOG} has no line: {LAUNCH_LINE}']
    return []


def icon_lines(log: str) -> list[str]:
    """LOG's `ge: icons:` lines, to say what a run did instead."""
    return [line for line in log.splitlines() if line.startswith('ge: icons:')]


def background_problems(status: int | None, log: str, workers_seen: int) -> list[str]:
    """What is wrong with a background preparation that ended with STATUS (None: it timed out),
    wrote LOG and showed WORKERS_SEEN workers."""
    problems = []
    if status != 0:
        problems.append('timed out' if status is None else f'exit status {status}, expected 0')
    for line in (LAUNCH_LINE, f'frame limit reached: frames={BACKGROUND_FRAMES}', READY_LINE):
        if line not in log:
            problems.append(f'no line: {line}')
    if not workers_seen:
        problems.append(f'no worker was seen; the run said: {icon_lines(log)}')
    return problems


def case_icons_in_background(context: 'Context') -> list[str]:
    """(i) With GE_ICON_CACHE_BACKGROUND=1 the stand-in bundle prepares its icons with a worker
    while it plays 1,200 frames and logs the preparation ready; lsappinfo, sampled while they
    live, lists the game and never lists it or its worker as a Foreground app."""
    program = place_bundle(context)
    home = context.folder/'home i'
    home.mkdir()
    seen: set[int] = set()
    watch = Watch(program, context.video)
    deadline = time.monotonic() + lp64_play_run.timeout_seconds(BACKGROUND_FRAMES)
    game, log_path = start(context, program, home, BACKGROUND_FRAMES)
    try:
        while game.poll() is None and time.monotonic() < deadline:
            processes = processes_of(program)
            seen.update(pid for pid in processes if pid != game.pid)
            watch.sample()
            time.sleep(POLL_SECONDS)
        status = game.poll()
    finally:
        if game.poll() is None:
            game.kill()
        game.wait()
        stop_all(program)
    log = log_path.read_text(encoding='utf-8', errors='replace')
    played = f'frame limit reached: frames={BACKGROUND_FRAMES}' in log
    return background_problems(status, log, len(seen)) + watch.problems(played)


def case_worker_ends_with_game(context: 'Context') -> list[str]:
    """(j) The stand-in bundle killed with SIGKILL while its worker runs leaves no process of its
    own a second later: the worker ends with its game. Until the kill, lsappinfo is sampled as in
    (i); a killed game did not play, so it need not have been listed."""
    program = place_bundle(context)
    home = context.folder/'home j'
    home.mkdir()
    watch = Watch(program, context.video)
    deadline = time.monotonic() + WORKER_START_SECONDS
    game, log_path = start(context, program, home, KILLED_FRAMES)
    try:
        while not workers_of(game, program):
            watch.sample()
            if game.poll() is not None or time.monotonic() > deadline:
                log = log_path.read_text(encoding='utf-8', errors='replace')
                return [f'no worker was seen; the run said: {icon_lines(log)}'] + watch.problems(played=False)
            time.sleep(POLL_SECONDS)
        watch.sample()
        game.kill()
        game.wait()
        time.sleep(GONE_SECONDS)
        left = processes_of(program)
    finally:
        if game.poll() is None:
            game.kill()
        game.wait()
        stop_all(program)
    problems = [f'{len(left)} process(es) of the run left a second after the game: {left}'] if left else []
    return problems + watch.problems(played=False)


def worker_sound_problems(log: str, sound_file_made: bool) -> list[str]:
    """What is wrong with the sound of a game started as the icon worker while SDL was told to
    write sound to a file: LOG must show the dummy driver opened and no other, and
    SOUND_FILE_MADE must be false."""
    drivers = OPENED_DRIVER.findall(log)
    problems = []
    if drivers != ['dummy']:
        problems.append(f'the worker opened the sound driver(s) {drivers}, expected only dummy')
    if sound_file_made:
        problems.append('the worker wrote sound to the file the environment named')
    return problems


def case_worker_opens_no_sound_device(context: 'Context') -> list[str]:
    """(n) The stand-in bundle started as the icon worker (GE_ICON_WORKER=1, a root of its own)
    plays Dam with SDL's dummy sound driver, whatever the environment names: here SDL's disk
    driver and a file in the case's folder, which must not appear."""
    program = place_bundle(context)
    home = context.folder/'home n'
    home.mkdir()
    sound = context.folder/'sound n.raw'
    try:
        run = context.run(program, home, {'GE_ICON_WORKER': '1', 'GE_DATA_ROOT': str(context.folder/'root n'),
                                          'SDL_AUDIODRIVER': 'disk', 'SDL_DISKAUDIOFILE': str(sound)})
    finally:
        stop_all(program)
    return context.checked(run) + worker_sound_problems(run.log, sound.exists())


def hdr_problems(log: str) -> list[str]:
    """What is wrong with the LOG of a game started with HDR Output on: it must say the window's
    back buffer is float, that the window's extended range was turned on and what headroom the
    screen has, and must not say HDR Output is unavailable or that the remembered GL state
    differs from the driver's."""
    problems = [f'no line: {line}' for line in HDR_LINES if line not in log]
    if HDR_HEADROOM.search(log) is None:
        problems.append('no line giving the screen\'s headroom')
    problems += [f'the log says: {line}' for line in log.splitlines()
                 if any(refusal in line for refusal in HDR_REFUSALS)]
    return problems


def hdr_run_problems(context: 'Context', home_name: str, hdr_ini: str, without: tuple[str, ...] = ()) -> list[str]:
    """The stand-in bundle plays Dam from HOME_NAME with HDR_INI after the windowed settings in its
    midas.ini and without the variables in WITHOUT, and must run HDR Output: GE_HDR_FORCE=1 runs it
    whatever the host's screen can show, and GE_GLSHADOW_CHECK=1 compares the remembered GL state with
    the driver's at every query."""
    program = place_bundle(context)
    home = context.folder/home_name
    root = home/PLAYER_FOLDER
    root.mkdir(parents=True)
    (root/'midas.ini').write_text(lp64_play_run.WINDOWED_INI + hdr_ini, encoding='ascii')
    try:
        run = context.run(program, home, {'GE_HDR_FORCE': '1', 'GE_GLSHADOW_CHECK': '1'}, without)
    finally:
        stop_all(program)
    return context.checked(run) + hdr_problems(run.log)


def case_hdr_output_starts(context: 'Context') -> list[str]:
    """(o) With hdr_output=1 and hdr_brightness=50 saved, the game runs HDR Output."""
    return hdr_run_problems(context, 'home o', HDR_INI)


def case_hdr_output_starts_by_default(context: 'Context') -> list[str]:
    """(p) With no HDR setting saved, as in a new install, the game runs HDR Output. It runs without
    GE_WINDOW, as a player's game does: that variable marks a capture run, which starts with HDR Output
    off whatever the default (portGraphicsCaptureDefaults)."""
    return hdr_run_problems(context, 'home p', '', without=('GE_WINDOW',))


# Registered by macos_platform_cases.strict_cases: (name, title, function, without_rom).
CASES = (
    ('h', 'icons prepared in the foreground', case_icons_prepared_in_foreground, False),
    ('i', 'icons prepared in the background', case_icons_in_background, False),
    ('j', 'the worker ends with its game', case_worker_ends_with_game, False),
    ('n', 'the icon worker opens no sound device', case_worker_opens_no_sound_device, False),
    ('o', 'HDR Output starts', case_hdr_output_starts, False),
    ('p', 'HDR Output starts by default', case_hdr_output_starts_by_default, False),
)
