"""The macOS platform check (MAC-003): what a bundled macOS game does with its folders, run on a
built game.

  macos_platform.py bundle EXECUTABLE FOLDER
      Makes a stand-in bundle, FOLDER/Iron Sights.app, with EXECUTABLE under Contents/MacOS and
      the four default files under Contents/Resources, until MAC-004's packager makes real ones.

  macos_platform.py check EXECUTABLE --rom ROM --work FOLDER
  macos_platform.py check EXECUTABLE --no-rom --work FOLDER
      Runs every case, or with --no-rom (which wins over --rom) only the cases that need no ROM,
      each in its own folder under FOLDER, made afresh. The last line is
      `macos_platform: OK (N checks)`; otherwise a `macos_platform: FAIL` line names each failed
      case and the exit status is 1.

Each case starts the game hidden (lp64_play_run's video variables, which keep a macOS window off
the screen and the process out of the Dock, and GE_NOMSGBOX=1, so no message box opens either),
with a HOME and GE_ICON_CACHE_DIR inside its folder whose names have a space, and never touches the
player's own folder. With the ROM a run plays 300 frames in all: GE_STAGE_AFTER's default two
seconds of the title, then Dam. Without it the game stops at the no-ROM exit, status 3, after
making its folder and copying the bundle's default files. A headless build runs the --no-rom
cases the same way (CI, which has no ROM and no display). Case (e) runs without the ROM even when
the check has one; case (f), the settings check a headless build does not make, needs the ROM and
a video build. Run output can name the ROM's data: it stays in the work folder, under build/ and
out of Git.

A later task adds a case by appending one entry to CASES.
"""
import argparse
from dataclasses import dataclass, replace
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from typing import Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)

ROOT = Path(__file__).resolve().parents[2]
BUNDLE_NAME = 'Iron Sights.app'
EXECUTABLE_NAME = 'IronSights'
# The files the package carries for a first run (scripts/port/linux/AppRun's rule): the
# repository's copy of each, and its path under the root (and so under Contents/Resources).
DEFAULT_FILES = (('tools/gamecontrollerdb.txt', 'gamecontrollerdb.txt'),
                 ('tools/gamecontrollerdefault.txt', 'gamecontrollerdefault.txt'),
                 ('tools/midas_ini_help.txt', 'midas_ini_help.txt'),
                 ('tools/shaders_base.txt', 'Data/shaders_base.txt'))
PLAYER_FOLDER = Path('Library/Application Support/Iron Sights')
FRAMES = 300
NO_ROM_STATUS = 3
NO_ROM_TIMEOUT_SECONDS = 60

ROOT_LINE = re.compile(r'^ge: root: (/.*)$', re.MULTILINE)
MADE_LINE = re.compile(r'^ge: root: made (.*)$', re.MULTILINE)
COPIED_LINE = re.compile(r'^ge: root: (\d+) default file\(s\) copied$', re.MULTILINE)
LAUNCH_LINE = 'ge: GE_STAGE direct launch:'
DRAG_SENTENCE = 'drag one onto the game'
UNWRITABLE_LINE = 'ge: midas.ini: the game folder is not writable'
# What keeps a run off the owner's screen: no case may leave one of them out.
HIDDEN_VARIABLES = ('SDL_VIDEODRIVER', 'GE_WINDOW_HIDDEN', 'SDL_MAC_BACKGROUND_APP', 'GE_NOMSGBOX')
SHADER_HITCH = re.compile(r'^ge: hitch: .* shaders \d+ \(.*$', re.MULTILINE)


def root_of(log: str) -> str | None:
    """The data root a run's LOG names (`ge: root: /path/`), or None when it names none."""
    found = ROOT_LINE.findall(log)
    return found[-1] if found else None


def made_paths(log: str) -> list[str]:
    """The folders a run's LOG says the game made for its root (`ge: root: made /path/`)."""
    return MADE_LINE.findall(log)


def run_problem(status: int | None, log: str, with_rom: bool) -> str | None:
    """Why a run that ended with STATUS (None: killed at its limit) and wrote LOG did not end as a
    case expects, or None when it did: with the ROM, status 0 at the frame limit, having launched
    Dam; without it, the no-ROM exit."""
    if status is None:
        return 'timed out'
    if with_rom:
        if status != 0:
            return f'exit status {status}, expected 0'
        if LAUNCH_LINE not in log:
            return f'no line: {LAUNCH_LINE}'
        if f'frame limit reached: frames={FRAMES}' not in log:
            return f'no line: frame limit reached: frames={FRAMES}'
        return None
    if status != NO_ROM_STATUS:
        return f'exit status {status}, expected {NO_ROM_STATUS}'
    if 'ge: romdata: NO ROM' not in log:
        return 'no line: ge: romdata: NO ROM'
    return None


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


def run_environment(inherited: dict[str, str], video: dict[str, str], fixed: dict[str, str],
                    without: tuple[str, ...] = ()) -> dict[str, str]:
    """A run's environment: INHERITED without its game variables, the VIDEO variables that keep
    a window hidden, GE_NOMSGBOX=1 and FIXED, less the names in WITHOUT. Raises ValueError when
    WITHOUT names a variable that keeps the run off the screen."""
    shown = [name for name in without if name in HIDDEN_VARIABLES]
    if shown:
        raise ValueError(f'a run cannot leave out {", ".join(shown)}')
    env = {key: value for key, value in inherited.items() if not key.startswith('GE_')}
    env.update(video)
    env.update(GE_NOMSGBOX='1')
    env.update(fixed)
    for name in without:
        env.pop(name, None)
    return env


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


@dataclass(frozen=True)
class Run:
    """One run of the game: its exit status (None when it was killed at its limit) and log."""
    status: int | None
    log: str


@dataclass
class Context:
    """What a case is given: the game, the ROM (None for a --no-rom check) and its own folder."""
    executable: Path
    maybe_rom: Path | None
    folder: Path
    runs: int = 0

    def run(self, program: Path, home: Path, extra: dict[str, str] | None = None,
            without: tuple[str, ...] = ()) -> Run:
        """Runs PROGRAM hidden, from the case's folder, with HOME and EXTRA and without the
        variables named in WITHOUT, and keeps its log there as run-N.log."""
        self.runs += 1
        icons = self.folder/'icon cache'
        icons.mkdir(exist_ok=True)
        fixed = {'HOME': str(home), 'GE_ICON_CACHE_DIR': str(icons), 'GE_FRAMES': str(FRAMES),
                 'GE_SEED': '1'}
        if self.maybe_rom is None:
            timeout = NO_ROM_TIMEOUT_SECONDS
        else:
            # Dam after GE_STAGE_AFTER's default two seconds of the title, whose first save
            # check writes Data/Saves (a launch at once skips it and writes no save).
            fixed.update(GE_ROM=str(self.maybe_rom), GE_STAGE='dam')
            timeout = lp64_play_run.timeout_seconds(FRAMES)
        fixed.update(extra or {})
        env = run_environment(dict(os.environ), lp64_play_run.VIDEO_VARIABLES, fixed, without)
        log_path = self.folder/f'run-{self.runs}.log'
        status = None
        with log_path.open('w', encoding='utf-8') as log:
            try:
                status = subprocess.run([str(program)], cwd=self.folder, env=env, stdout=log,
                                        stderr=subprocess.STDOUT, timeout=timeout).returncode
            except subprocess.TimeoutExpired:
                pass
        return Run(status, log_path.read_text(encoding='utf-8', errors='replace'))

    def checked(self, run: Run) -> list[str]:
        """RUN's own problem as a list (empty when it ended as expected)."""
        problem = run_problem(run.status, run.log, self.maybe_rom is not None)
        return [] if problem is None else [problem]


def case_player_folder(context: Context) -> list[str]:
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


def case_data_root(context: Context) -> list[str]:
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


def case_bare_executable(context: Context) -> list[str]:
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


def case_first_run_defaults(context: Context) -> list[str]:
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


def case_no_rom_message(context: Context) -> list[str]:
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


def case_unwritable_folder(context: Context) -> list[str]:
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


@dataclass(frozen=True)
class Case:
    """A check: its NAME (a letter), what it shows, its function, and whether it runs, as far as
    it can, without the ROM."""
    name: str
    title: str
    check: Callable[[Context], list[str]]
    without_rom: bool


CASES = (
    Case('a', 'the player\'s folder', case_player_folder, without_rom=True),
    Case('b', 'GE_DATA_ROOT not yet made', case_data_root, without_rom=True),
    Case('c', 'the bare executable', case_bare_executable, without_rom=True),
    Case('d', 'the first run\'s defaults', case_first_run_defaults, without_rom=True),
    Case('e', 'the no-ROM message', case_no_rom_message, without_rom=True),
    Case('f', 'an unwritable folder', case_unwritable_folder, without_rom=False),
)


def selected(cases: tuple[Case, ...], with_rom: bool) -> list[Case]:
    """The CASES a check runs: every one with the ROM, else those that run without it."""
    return [case for case in cases if with_rom or case.without_rom]


def summary(results: list[tuple[Case, list[str]]]) -> tuple[list[str], int]:
    """The closing lines and exit status of a check whose RESULTS pair each case with its
    problems."""
    failed = [(case, problems) for case, problems in results if problems]
    if not failed:
        return [f'macos_platform: OK ({len(results)} checks)'], 0
    return [f'macos_platform: FAIL ({case.name}) {case.title}: {problems[0]}'
            for case, problems in failed], 1


def check(executable: Path, maybe_rom: Path | None, work: Path) -> int:
    """Runs the selected cases, each in WORK/case-NAME made afresh, and prints the result."""
    executable = executable.resolve(strict=True)
    work = work.resolve()
    results = []
    for case in selected(CASES, maybe_rom is not None):
        folder = work/f'case {case.name}'
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)
        problems = case.check(Context(executable, maybe_rom, folder))
        verdict = 'PASS' if not problems else 'FAIL'
        print(f'({case.name}) {case.title}: {verdict}', flush=True)
        for problem in problems:
            print(f'    {problem}', flush=True)
        results.append((case, problems))
    lines, status = summary(results)
    print('\n'.join(lines))
    return status


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    commands = parser.add_subparsers(dest='command', required=True)
    bundle = commands.add_parser('bundle', help='make a stand-in bundle')
    bundle.add_argument('executable', type=Path)
    bundle.add_argument('folder', type=Path)
    run = commands.add_parser('check', help='run the platform cases')
    run.add_argument('executable', type=Path)
    run.add_argument('--rom', type=Path)
    run.add_argument('--no-rom', action='store_true', help='only the cases that need no ROM')
    run.add_argument('--work', type=Path, required=True)
    args = parser.parse_args(argv)
    if args.command == 'bundle':
        print(make_bundle(args.executable, args.folder))
        return 0
    if not args.no_rom and args.rom is None:
        parser.error('check needs --rom ROM or --no-rom')
    maybe_rom = None if args.no_rom else args.rom.resolve(strict=True)
    return check(args.executable, maybe_rom, args.work)


if __name__ == '__main__':
    sys.exit(main())
