"""The macOS platform check's cases (MAC-003): what each case of macos_platform.py does with the
game and how it reads the game's log, kept apart from the runner and its command line.

A case is a function of a macos_platform.Context returning its problems (none when it passed); it
is registered by appending one entry to macos_platform.CASES.
"""
from collections.abc import Iterator
from contextlib import contextmanager
from dataclasses import replace
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time
from typing import TYPE_CHECKING

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)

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
# Every line of the in-game updater (port_update_startup.c's portUpdateAppNote). CMakeLists.txt
# builds the updater for Windows and Linux only (NOT APPLE), so a macOS run logs none: the
# updater is off whatever midas.ini asks, though the downloads' transport now works there.
UPDATER_LINE = re.compile(r'^ge: update: .*$', re.MULTILINE)
AUTOMATIC_UPDATES_INI = '[updates]\nmode=automatic\n'
FIXTURE_START_SECONDS = 10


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


def base_shader_count() -> int:
    """How many shaders the package's list carries (two hexadecimal fields a line)."""
    return len((ROOT/'tools/shaders_base.txt').read_text(encoding='ascii').split()) // 2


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


def make_bundle(executable: Path, folder: Path) -> Path:
    """Makes FOLDER/Iron Sights.app around a copy of EXECUTABLE, with the default files in its
    resources, and returns the copy's path inside it."""
    contents = folder/BUNDLE_NAME/'Contents'
    target = contents/'MacOS'/EXECUTABLE_NAME
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(executable, target)
    for source, name in DEFAULT_FILES:
        resource = contents/'Resources'/name
        resource.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT/source, resource)
    return target


def case_player_folder(context: 'Context') -> list[str]:
    """(a) The stand-in bundle keeps its data in the player's folder under a HOME with a space and
    non-ASCII letters, made once; with the ROM, midas.ini and Data/Saves are written there."""
    program = make_bundle(context.executable, context.folder)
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
    program = make_bundle(context.executable, context.folder)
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
    program = make_bundle(context.executable, context.folder)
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
    program = make_bundle(no_rom.executable, no_rom.folder)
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
    program = make_bundle(context.executable, context.folder)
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


def download_problems(log: str, requests: list[str]) -> list[str]:
    """What is wrong with a run that should have asked no download and run no updater, when its
    LOG is the game's and REQUESTS the paths the local fixture was asked for: no updater line may
    be logged, and nothing may have been asked."""
    problems = [f'the updater ran: {line}' for line in UPDATER_LINE.findall(log)]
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
        server.terminate()
        server.wait(timeout=FIXTURE_START_SECONDS)


def case_nothing_downloads_unasked(context: 'Context') -> list[str]:
    """(g) The stand-in bundle with automatic updates in its midas.ini and both packs' addresses
    naming the local fixture asks the fixture for nothing, since no pack is fetched before the
    player consents (this midas.ini records no consent), and logs no updater line: macOS builds
    no updater, so automatic updates ask nothing either."""
    program = make_bundle(context.executable, context.folder)
    home = context.folder/'home g'
    root = home/PLAYER_FOLDER
    root.mkdir(parents=True)
    (root/'midas.ini').write_text(lp64_play_run.WINDOWED_INI + AUTOMATIC_UPDATES_INI, encoding='ascii')
    with fixture(context.folder) as (base, requests):
        run = context.run(program, home, {'GE_FONTPACK_BASE_URL': base, 'GE_HDPACK_BASE_URL': base})
        asked = requests.read_text(encoding='utf-8').split()
    return context.checked(run) + download_problems(run.log, asked)
