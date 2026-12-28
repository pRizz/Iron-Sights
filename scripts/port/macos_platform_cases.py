"""The macOS platform check's cases (MAC-003): what each case of macos_platform.py does with the
game and how it reads the game's log, kept apart from the runner and its command line.

A case is a function of a macos_platform.Context returning its problems (none when it passed); it
is registered by appending one entry to macos_platform.CASES. The weapon icon cases, which need the
strict tier's worker, are in macos_platform_strict_cases.py and registered through strict_cases.
"""
from collections.abc import Iterator
from contextlib import contextmanager
from dataclasses import dataclass, field, replace
import importlib
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
from package_linux import cache_options, option_is_on  # noqa: E402  (beside this file)
from package_macos import UPDATER_MARK, updates_itself  # noqa: E402  (beside this file)

if TYPE_CHECKING:
    from macos_platform import Context

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
BUNDLE_NAME = 'Iron Sights.app'
EXECUTABLE_NAME = 'IronSights'
# The files the package carries for a first run (scripts/port/linux/AppRun's rule): the
# repository's copy of each, and its path under the root (and so under Contents/Resources).
DEFAULT_FILES = (('tools/gamecontrollerdb.txt', 'gamecontrollerdb.txt'),
                 ('tools/gamecontrollerdefault.txt', 'gamecontrollerdefault.txt'),
                 ('tools/midas_ini_help.txt', 'midas_ini_help.txt'),
                 ('tools/shaders_base.txt', 'Data/shaders_base.txt'))
PLAYER_FOLDER = Path('Library/Application Support/Iron Sights')

ROOT_LINE = re.compile(r'^ge: root: (/.*)$', re.MULTILINE)
MADE_LINE = re.compile(r'^ge: root: made (.*)$', re.MULTILINE)
COPIED_LINE = re.compile(r'^ge: root: (\d+) default file\(s\) copied$', re.MULTILINE)
LAUNCH_LINE = 'ge: GE_STAGE direct launch:'
DRAG_SENTENCE = 'drag one onto the game'
UNWRITABLE_LINE = 'ge: midas.ini: the game folder is not writable'
SHADER_HITCH = re.compile(r'^ge: hitch: .* shaders \d+ \(.*$', re.MULTILINE)
# Every line of the in-game updater (port_update_startup.c's portUpdateAppNote). A macOS tree has
# the updater only with GE_MAC_UPDATER on, as the release tree has it: any other logs none, whatever
# midas.ini asks, and one with it, unless it updates_itself, says once that it cannot.
UPDATER_LINE = re.compile(r'^ge: update: .*$', re.MULTILINE)
CANNOT_UPDATE = 'this copy cannot update itself'
AUTOMATIC_UPDATES_INI = '[updates]\nmode=automatic\n'
FIXTURE_START_SECONDS = 10
# lsappinfo list's line for a process checked in with the window server, and the type it gives.
APP_TYPE = re.compile(r'\bpid = (\d+) .*?\btype="([^"]+)"')
FOREGROUND = 'Foreground'
FOREGROUND_PROBLEM = ('lsappinfo listed a process of the run as Foreground: it had a Dock icon and could take '
                      'the keys')
NEVER_LISTED_PROBLEM = ('the lsappinfo watch never listed the game, which played with video: the watch saw '
                        'nothing, so it could not have seen a Dock icon either')
STRICT_MODULE = 'macos_platform_strict_cases'


def root_of(log: str) -> str | None:
    """The data root a run's LOG names (`ge: root: /path/`), or None when it names none."""
    found = ROOT_LINE.findall(log)
    return found[-1] if found else None


def made_paths(log: str) -> list[str]:
    """The folders a run's LOG says the game made for its root (`ge: root: made /path/`)."""
    return MADE_LINE.findall(log)


def root_problems(log: str, expected_root: Path, made: int) -> list[str]:
    """What is wrong with LOG's root lines when the root should be EXPECTED_ROOT and the game
    should have logged MADE `ge: root: made` lines for it."""
    problems = []
    expected = f'{expected_root}/'
    root = root_of(log)
    if root != expected:
        problems.append(f'root {root!r}, expected {expected!r}')
    paths = made_paths(log)
    if len(paths) != made:
        problems.append(f'{len(paths)} "ge: root: made" line(s), expected {made}')
    elif made and paths[0] != expected:
        problems.append(f'made {paths[0]!r}, expected {expected!r}')
    return problems


def copied_count(log: str) -> int | None:
    """How many default files a run's LOG says the game copied into its root, or None when it
    says nothing of them."""
    found = COPIED_LINE.findall(log)
    return int(found[-1]) if found else None


def shader_hitches(log: str) -> list[str]:
    """The `ge: hitch:` lines of a run's LOG, after Dam's launch, that name shaders compiled
    during play: what the shader list the defaults carry prevents."""
    launched = log.find(LAUNCH_LINE)
    return [] if launched < 0 else SHADER_HITCH.findall(log, launched)


TEX_BORDER = 1 << 16  # SHADER_OPT_TEX_BORDER in port/fast3d/gfx_cc.h


def base_shader_count(shaders: Path = ROOT/'tools/shaders_base.txt') -> int:
    """How many shaders of SHADERS, by default the package's list, a Mac loads (two hexadecimal
    fields a line). The Apple TV's grown-glyph programs (FORK-123) are in the shared list and
    every other build skips them (`gfx_shader_prewarm_load`)."""
    fields = shaders.read_text(encoding='ascii').split()
    return sum(not int(options, 16) & TEX_BORDER for options in fields[1::2])


def defaults_problems(log: str, copied: int, played: bool) -> list[str]:
    """What is wrong with LOG's default files when the game should have copied COPIED of them
    and, for a run that PLAYED Dam, read the controller mappings and the shader list and compiled
    no shader during Dam's play."""
    problems = []
    count = copied_count(log)
    if count != copied:
        problems.append(f'{count} default file(s) copied, expected {copied}')
    if not played:
        return problems
    shaders = f'ge: shaders: {base_shader_count()} from shaders_base.txt'
    problems += [f'no line: {line}' for line in ('mappings from gamecontrollerdb.txt', shaders)
                 if line not in log]
    return problems + [f'Dam compiled shaders during play: {line}' for line in shader_hitches(log)]


def no_rom_message_problems(log: str, data: Path) -> list[str]:
    """What is wrong with the no-ROM message in a run's LOG when it should name DATA, the folder
    the ROM goes in, on a line of its own, and not offer to take a ROM dragged onto the game, which
    a Mac cannot do (MAC-004 may give the bundle a way)."""
    problems = []
    if str(data) not in log.splitlines():
        problems.append(f'the message does not name {data}')
    if DRAG_SENTENCE in log:
        problems.append('the message offers to take a ROM dragged onto the game')
    return problems


def unwritable_problems(log: str, root: Path) -> list[str]:
    """What is wrong with a run's LOG when the game should have found ROOT, its folder,
    unwritable and named it in brackets at the end of the line."""
    lines = [line for line in log.splitlines() if line.startswith(UNWRITABLE_LINE)]
    if not lines:
        return [f'no line: {UNWRITABLE_LINE}']
    expected = f'({root}/)'
    return [] if lines[-1].endswith(expected) else [f'the line does not name {root}/']


def app_types(listing: str) -> dict[int, str]:
    """Each process's application type in LISTING, `lsappinfo list`'s output: Foreground for an
    app with a Dock icon that can take the keys, UIElement or BackgroundOnly otherwise. A process
    that never checked in with the window server (a headless build) is not listed."""
    return {int(pid): kind for pid, kind in APP_TYPE.findall(listing)}


def helper_processes(games: set[int], listing: str) -> list[int]:
    """The ids in LISTING, `ps -axww -o pid=,command=`'s output, of crash reporter helpers started
    by a process in GAMES (MAC-005). The SDK starts its helper with the bare name and the game's
    pid as the first argument (`sentry-crash 70110 ...`, measured), not with its path, so it is
    known by that argument, which stays when the game has ended."""
    pids = []
    for line in listing.splitlines():
        pid, _, command = line.strip().partition(' ')
        words = command.split()
        if len(words) > 1 and Path(words[0]).name == 'sentry-crash' and words[1].isdigit() \
                and int(words[1]) in games:
            pids.append(int(pid))
    return pids


def own_processes(program: Path, listing: str) -> list[int]:
    """The ids in LISTING, `ps -axww -o pid=,command=`'s output, of the processes running
    PROGRAM: the game and its icon worker, which runs the same file, and the crash reporter's
    helper either started (MAC-005), which must stay out of the Dock as well."""
    prefix = f'{program} '
    games = []
    for line in listing.splitlines():
        pid, _, command = line.strip().partition(' ')
        if f'{command.strip()} '.startswith(prefix):
            games.append(int(pid))
    return games + helper_processes(set(games), listing)


def processes_of(program: Path) -> list[int]:
    """The ids of the processes running PROGRAM now."""
    listing = subprocess.run(['ps', '-axww', '-o', 'pid=,command='], capture_output=True, text=True,
                             check=True, timeout=10).stdout
    return own_processes(program, listing)


def listed_types(pids: list[int]) -> set[str]:
    """The application types lsappinfo (which only reads) lists now for the processes PIDS."""
    if not pids:
        return set()
    listing = subprocess.run(['lsappinfo', 'list'], capture_output=True, text=True, check=True,
                             timeout=10).stdout
    types = app_types(listing)
    return {types[pid] for pid in pids if pid in types}


def foreground_problems(types: set[str] | frozenset[str]) -> list[str]:
    """What is wrong with a run whose processes lsappinfo listed with TYPES: a hidden run must
    never be a Foreground app, which has a Dock icon on the owner's screen."""
    return [FOREGROUND_PROBLEM] if FOREGROUND in types else []


def links_sdl(otool_listing: str) -> bool:
    """Whether OTOOL_LISTING, `otool -L EXECUTABLE`'s output, names SDL2. CMakeLists.txt links
    libSDL2 into a video build only; a headless build has no SDL, so it never makes a window or
    checks in with the window server, and lsappinfo has nothing of it to list."""
    return 'libSDL2' in otool_listing


class Refusal(Exception):
    """A check that cannot start; its message says why. macos_platform prints it and exits 2."""


def is_video_build(executable: Path) -> bool:
    """Whether EXECUTABLE is a video build (links_sdl), read from the file without running it.
    Raises Refusal when otool cannot be run, fails or does not answer within 30 s: a check that
    does not know whether to watch its runs does not start."""
    try:
        listing = subprocess.run(['otool', '-L', str(executable)], capture_output=True, text=True, check=True,
                                 timeout=30).stdout
    except (OSError, subprocess.SubprocessError) as error:
        raise Refusal(f'otool -L could not read {executable}, so whether it is a video build is not known: '
                      f'{error}') from error
    return links_sdl(listing)


def watch_problems(types: frozenset[str], maybe_error: str | None, video: bool, played: bool) -> list[str]:
    """What is wrong with a run whose watch listed TYPES, or failed with MAYBE_ERROR. Any
    Foreground listing fails. A VIDEO build's run that PLAYED (reached its frame limit) must
    have been listed at least once, so that a watch that matches nothing (a changed lsappinfo
    format) fails instead of passing in silence; a run that stopped before its window existed
    (no ROM, killed early) and a headless build are not required to be listed."""
    if maybe_error is not None:
        return [maybe_error]
    if video and played and not types:
        return [NEVER_LISTED_PROBLEM]
    return foreground_problems(types)


@dataclass
class Watch:
    """lsappinfo's view of the processes running PROGRAM, sampled while a run lives. A headless
    build (VIDEO false) is never asked about. A failing ps or lsappinfo stops the sampling and
    becomes the run's problem, not the check's traceback. Sampling every few tenths of a second
    can miss a process that lives less than that."""
    program: Path
    video: bool
    types: set[str] = field(default_factory=set)
    maybe_error: str | None = None

    def sample(self) -> None:
        """Adds the types lsappinfo lists now for the processes running PROGRAM."""
        if not self.video or self.maybe_error is not None:
            return
        try:
            self.types |= listed_types(processes_of(self.program))
        except (OSError, subprocess.SubprocessError) as error:
            self.maybe_error = f'lsappinfo could not be asked: {error}'

    def problems(self, played: bool) -> list[str]:
        """watch_problems for what this watch saw, for a run that PLAYED or not."""
        return watch_problems(frozenset(self.types), self.maybe_error, self.video, played)


def make_bundle(executable: Path, folder: Path) -> Path:
    """Makes FOLDER/Iron Sights.app around a copy of EXECUTABLE, with the default files in its
    resources, and returns the copy's path inside it. The bundle has no Info.plist, on purpose: it
    stands for a real bundle without LSUIElement, which macOS makes a Foreground app unless the
    game keeps itself out of the Dock (portMacStayOutOfDock, under SDL_MAC_BACKGROUND_APP)."""
    contents = folder/BUNDLE_NAME/'Contents'
    target = contents/'MacOS'/EXECUTABLE_NAME
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(executable, target)
    for source, name in DEFAULT_FILES:
        resource = contents/'Resources'/name
        resource.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT/source, resource)
    return target


def place_bundle(context: 'Context') -> Path:
    """The program a case runs, inside a bundle: a stand-in made around the check's executable in
    the case's folder, or, given a real bundle (MAC-004 Task 6), the copy of it the check made in
    the case's folder, or with in_place the bundle where it is, on a read-only image."""
    if context.maybe_bundle is None:
        return make_bundle(context.executable, context.folder)
    if context.in_place:
        return context.maybe_bundle/'Contents'/'MacOS'/EXECUTABLE_NAME
    return context.folder/BUNDLE_NAME/'Contents'/'MacOS'/EXECUTABLE_NAME


def case_player_folder(context: 'Context') -> list[str]:
    """(a) The stand-in bundle keeps its data in the player's folder under a HOME with a space and
    non-ASCII letters, made once; with the ROM, midas.ini and Data/Saves are written there."""
    program = place_bundle(context)
    home = context.folder/'home é テスト'
    home.mkdir()
    root = home/PLAYER_FOLDER
    first = context.run(program, home)
    problems = context.checked(first) + root_problems(first.log, root, made=1)
    if not root.is_dir():
        problems.append(f'no folder {root}')
    if context.maybe_rom is not None:
        problems += [f'no {name} in the root' for name in ('midas.ini', 'Data/Saves')
                     if not (root/name).exists()]
    second = context.run(program, home)
    problems += [f'second run: {problem}'
                 for problem in context.checked(second) + root_problems(second.log, root, made=0)]
    return problems


def case_data_root(context: 'Context') -> list[str]:
    """(b) The stand-in bundle with GE_DATA_ROOT naming a folder not yet made: that folder is the
    root, and the game makes it."""
    program = place_bundle(context)
    home = context.folder/'home b'
    home.mkdir()
    root = context.folder/'data root'/'Iron Sights'
    run = context.run(program, home, {'GE_DATA_ROOT': str(root)})
    problems = context.checked(run) + root_problems(run.log, root, made=1)
    if not root.is_dir():
        problems.append(f'no folder {root}')
    if (home/PLAYER_FOLDER).exists():
        problems.append('the player\'s folder was made under HOME')
    return problems


def case_bare_executable(context: 'Context') -> list[str]:
    """(c) The executable outside a bundle, in a folder with a space: the root is beside it, as
    before, and nothing is made under HOME."""
    folder = context.folder/'game folder'
    folder.mkdir()
    program = folder/EXECUTABLE_NAME
    shutil.copy2(context.executable, program)
    home = context.folder/'home c'
    home.mkdir()
    run = context.run(program, home)
    problems = context.checked(run) + root_problems(run.log, folder, made=0)
    if (home/PLAYER_FOLDER).exists():
        problems.append('the player\'s folder was made under HOME')
    return problems


def case_first_run_defaults(context: 'Context') -> list[str]:
    """(d) The stand-in bundle's first run copies the four default files into the player's folder,
    with the package's bytes, and with the ROM reads the controller mappings and the shader list
    before Dam compiles a shader during play; its second run copies none."""
    program = place_bundle(context)
    home = context.folder/'home d'
    home.mkdir()
    root = home/PLAYER_FOLDER
    resources = program.parents[1]/'Resources'
    played = context.maybe_rom is not None
    first = context.run(program, home)
    problems = context.checked(first) + defaults_problems(first.log, 4, played)
    problems += [f'{name} in the root is not the package\'s' for _, name in DEFAULT_FILES
                 if not (root/name).is_file() or (root/name).read_bytes() != (resources/name).read_bytes()]
    second = context.run(program, home)
    problems += [f'second run: {problem}'
                 for problem in context.checked(second) + defaults_problems(second.log, 0, played=False)]
    return problems


def case_no_rom_message(context: 'Context') -> list[str]:
    """(e) The stand-in bundle with no ROM, even when the check has one, stops with the no-ROM
    exit having made the player's Data folder, and its message names that folder and offers no
    dragged ROM. A headless build writes the same message and shows no box."""
    no_rom = replace(context, maybe_rom=None)
    program = place_bundle(no_rom)
    home = no_rom.folder/'home e'
    home.mkdir()
    data = home/PLAYER_FOLDER/'Data'
    run = no_rom.run(program, home)
    problems = no_rom.checked(run) + no_rom_message_problems(run.log, data)
    if not data.is_dir():
        problems.append(f'no folder {data}')
    return problems


def case_unwritable_folder(context: 'Context') -> list[str]:
    """(f) The stand-in bundle whose player's folder and midas.ini are read-only says so in its
    log and plays. The run leaves GE_WINDOW out, which would skip the game's check, and stays
    hidden; its midas.ini, written before the folder is locked, keeps the window off fullscreen."""
    program = place_bundle(context)
    home = context.folder/'home f'
    root = home/PLAYER_FOLDER
    root.mkdir(parents=True)
    ini = root/'midas.ini'
    ini.write_text(lp64_play_run.WINDOWED_INI, encoding='ascii')
    ini.chmod(0o444)
    root.chmod(0o555)
    try:
        run = context.run(program, home, without=('GE_WINDOW',))
    finally:
        # so that the next check can delete the case's folder
        root.chmod(0o755)
        ini.chmod(0o644)
    return context.checked(run) + unwritable_problems(run.log, root)


def has_updater(executable: Path) -> bool:
    """Whether EXECUTABLE has the in-game updater: in a build tree by the CMake cache beside it
    and CMakeLists.txt's rule (GE_MAC_UPDATER_BUILT); a packaged app's game has no cache beside
    it, so by the packager's mark in its bytes."""
    if not (executable.parent / 'CMakeCache.txt').is_file():
        return executable.is_file() and UPDATER_MARK in executable.read_bytes()
    options = cache_options(executable.parent)
    return (option_is_on(options, 'GE_MAC_UPDATER') and option_is_on(options, 'GE_VIDEO')
            and not option_is_on(options, 'GE_COMPARE'))


def download_problems(log: str, requests: list[str], updater: bool = False) -> list[str]:
    """What is wrong with a run that should have asked no download, when its LOG is the game's and
    REQUESTS the paths the local fixture was asked for: nothing may have been asked, and no updater
    line may be logged, or with UPDATER only the one that says this copy cannot update itself."""
    lines = UPDATER_LINE.findall(log)
    if not updater:
        problems = [f'the updater ran: {line}' for line in lines]
    elif len(lines) == 1 and lines[0].endswith(CANNOT_UPDATE):
        problems = []
    else:
        problems = [f'the updater logged {lines}, expected one line ending {CANNOT_UPDATE!r}']
    return problems + [f'the fixture was asked for {path}' for path in requests]


@contextmanager
def fixture(folder: Path) -> Iterator[tuple[str, Path]]:
    """Runs http_fixture.py on 127.0.0.1 for a with block, its files in FOLDER, and yields its
    base URL and the file that lists the paths it is asked for. The server is stopped on leaving
    the block, however it is left."""
    port_file = folder/'fixture port'
    requests = folder/'fixture requests.log'
    server = subprocess.Popen([sys.executable, str(HERE/'http_fixture.py'), str(port_file),
                               '--log', str(requests)])
    try:
        deadline = time.monotonic() + FIXTURE_START_SECONDS
        while not port_file.is_file():
            if server.poll() is not None:
                raise RuntimeError(f'the fixture exited with status {server.returncode} before listening')
            if time.monotonic() > deadline:
                raise RuntimeError(f'the fixture wrote no port within {FIXTURE_START_SECONDS} s')
            time.sleep(0.1)
        yield f'http://127.0.0.1:{port_file.read_text(encoding="ascii").strip()}', requests
    finally:
        stop_server(server, FIXTURE_START_SECONDS)


def stop_server(server: subprocess.Popen, seconds: float) -> None:
    """Stops SERVER: SIGTERM, then SIGKILL when it has not exited within SECONDS, so that a server
    stuck on its way out is not left running and does not hide the error that ended its block."""
    server.terminate()
    try:
        server.wait(timeout=seconds)
    except subprocess.TimeoutExpired:
        server.kill()
        server.wait()


def case_nothing_downloads_unasked(context: 'Context') -> list[str]:
    """(g) The stand-in bundle with automatic updates in its midas.ini and both packs' addresses
    naming the local fixture asks the fixture for nothing, since no pack is fetched before the
    player consents (this midas.ini records no consent). Automatic updates ask nothing either: a
    default tree has no updater and logs no line of it. A local build with it logs only that this
    copy cannot update itself; that line is the evidence there, since GE_FRAMES stops every launch's
    check and the updater is not pointed at the fixture. A released app logs nothing."""
    program = place_bundle(context)
    home = context.folder/'home g'
    root = home/PLAYER_FOLDER
    root.mkdir(parents=True)
    (root/'midas.ini').write_text(lp64_play_run.WINDOWED_INI + AUTOMATIC_UPDATES_INI, encoding='ascii')
    with fixture(context.folder) as (base, requests):
        run = context.run(program, home, {'GE_FONTPACK_BASE_URL': base, 'GE_HDPACK_BASE_URL': base})
        asked = requests.read_text(encoding='utf-8').split()
    owes_line = has_updater(context.executable) and not updates_itself(context.executable)
    return context.checked(run) + download_problems(run.log, asked, owes_line)


def strict_cases(module_name: str = STRICT_MODULE) -> tuple:
    """The CASES entries (name, title, function, without_rom) of MODULE_NAME, the cases that need
    the strict tier's code, or none when that module is not there. They live on the branch
    macos/strict, with the code they test, until that branch lands; an error inside the module
    is raised, not taken for its absence."""
    try:
        module = importlib.import_module(module_name)
    except ModuleNotFoundError as error:
        if error.name != module_name:
            raise
        return ()
    return tuple(module.CASES)
