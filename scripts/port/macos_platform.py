"""The macOS platform check (MAC-003): what a bundled macOS game does with its folders, run on a
built game.

  macos_platform.py bundle EXECUTABLE FOLDER
      Makes a stand-in bundle, FOLDER/Iron Sights.app, with EXECUTABLE under Contents/MacOS and
      the four default files under Contents/Resources, until MAC-004's packager makes real ones.

  macos_platform.py check EXECUTABLE --rom ROM --work FOLDER
  macos_platform.py check EXECUTABLE --no-rom --work FOLDER
  macos_platform.py check --bundle APP [--in-place] --rom ROM --work FOLDER
      With a real bundle (MAC-004 Task 6) each case runs a copy of it made in its folder, as one
      dragged to Applications is, and case (c), the bare executable, is left out; with --in-place
      the bundle runs where it is (on a read-only image) and only cases (a) and (d) run. After a
      case's runs the bundle must hold the paths it started with and still verify.
      Runs every case, or with --no-rom (which wins over --rom) only the cases that need no ROM,
      each in its own folder under FOLDER, made afresh; --cases a,h runs only those. The last line is
      `macos_platform: OK (N checks)`; otherwise a `macos_platform: FAIL` line names each failed
      case and the exit status is 1. A check that cannot start says `macos_platform: refused:` why
      and exits 2, running nothing: a --cases selection that leaves no case to run (--cases f
      --no-rom), or an executable otool cannot read.

Each case starts the game hidden (lp64_play_run's video variables, which keep a macOS window off
the screen and the process out of the Dock, and GE_NOMSGBOX=1, so no message box opens either),
with a HOME and GE_ICON_CACHE_DIR inside its folder whose names have a space, and never touches the
player's own folder. While a video build's run lives, lsappinfo (read-only) is asked what its
processes are, every 0.2 s: a run listed as a Foreground app, which has a Dock icon, fails its
case, and so does a run that played and was never listed (a watch that saw nothing) or whose
lsappinfo could not be asked. A headless build, which links no SDL2 (otool -L), is not watched. With the ROM a run plays 300 frames in all: GE_STAGE_AFTER's default two
seconds of the title, then Dam. Without it the game stops at the no-ROM exit, status 3, after
making its folder and copying the bundle's default files. A headless build runs the --no-rom
cases the same way (CI, which has no ROM and no display). Case (e) runs without the ROM even when
the check has one; case (f), the settings check a headless build does not make, needs the ROM and
a video build; case (g) needs the ROM, so that the game plays, and asks nothing of any host but
its own server on 127.0.0.1 (http_fixture.py); cases (h) to (j), the weapon icon worker's, need
the ROM and a video build; case (k), a midas.ini written on Windows, needs the ROM and a video
build; cases (l) and (m), a player's folder the game cannot make or cannot name, run without the
ROM even when the check has one; case (n), the icon worker's sound, needs the ROM and a video
build. Run output can name the ROM's data: it stays in the work folder, under build/ and out of
Git.

The cases, and how each reads the game's log, are in macos_platform_cases.py; a later task adds
one there and appends its entry to CASES. Cases (h) to (j) need the strict tier's worker code and
are in macos_platform_strict_cases.py, which came to main with macos/strict: without that file
the check runs the other ten. Case (n), the worker's sound, is there with them. Cases (k) to (m) are in macos_platform_settings_cases.py, which
keeps macos_platform_cases.py under its length.
"""
import argparse
from dataclasses import dataclass
import os
from pathlib import Path
import shutil
import subprocess
import sys
import time
from typing import Callable

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lp64_play_run  # noqa: E402  (beside this file)
import macos_platform_cases as platform_cases  # noqa: E402
import macos_platform_settings_cases as settings_cases  # noqa: E402
from macos_platform_cases import LAUNCH_LINE, make_bundle  # noqa: E402

FRAMES = 300
NO_ROM_STATUS = 3
NO_ROM_TIMEOUT_SECONDS = 60
# What keeps a run off the owner's screen: no case may leave one of them out.
HIDDEN_VARIABLES = ('SDL_VIDEODRIVER', 'GE_WINDOW_HIDDEN', 'SDL_MAC_BACKGROUND_APP', 'GE_NOMSGBOX')
WATCH_SECONDS = 0.2
FRAME_LIMIT_LINE = 'frame limit reached: frames='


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


@dataclass(frozen=True)
class Run:
    """One run of the game: its exit status (None when it was killed at its limit), its log, the
    application types lsappinfo listed for its processes while it lived, and why lsappinfo could
    not be asked, when it could not."""
    status: int | None
    log: str
    types: frozenset[str] = frozenset()
    maybe_watch_error: str | None = None


@dataclass
class Context:
    """What a case is given: the game, the ROM (None for a --no-rom check), its own folder, and
    whether the game is a video build (platform_cases.is_video_build), whose runs are watched."""
    executable: Path
    maybe_rom: Path | None
    folder: Path
    runs: int = 0
    video: bool = True
    # A real bundle (MAC-004 Task 6), copied into the case's folder, or run where it is (in_place).
    maybe_bundle: Path | None = None
    in_place: bool = False

    def run(self, program: Path, home: Path, extra: dict[str, str] | None = None,
            without: tuple[str, ...] = ()) -> Run:
        """Runs PROGRAM hidden, from the case's folder, with HOME and EXTRA and without the
        variables named in WITHOUT, and keeps its log there as run-N.log. While it lives, a video
        build's processes (the game and any icon worker) are sampled with lsappinfo every
        WATCH_SECONDS."""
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
        watch = platform_cases.Watch(program, self.video)
        deadline = time.monotonic() + timeout
        with log_path.open('w', encoding='utf-8') as log:
            game = subprocess.Popen([str(program)], cwd=self.folder, env=env, stdout=log,
                                    stderr=subprocess.STDOUT)
        try:
            while game.poll() is None and time.monotonic() < deadline:
                watch.sample()
                time.sleep(WATCH_SECONDS)
            status = game.poll()
        finally:
            if game.poll() is None:
                game.kill()
            game.wait()
        return Run(status, log_path.read_text(encoding='utf-8', errors='replace'), frozenset(watch.types),
                   watch.maybe_error)

    def checked(self, run: Run) -> list[str]:
        """RUN's own problems: none when it ended as expected and its watch passed
        (platform_cases.watch_problems; it played when it reached its frame limit)."""
        problem = run_problem(run.status, run.log, self.maybe_rom is not None)
        played = self.maybe_rom is not None and FRAME_LIMIT_LINE in run.log
        return (([] if problem is None else [problem])
                + platform_cases.watch_problems(run.types, run.maybe_watch_error, self.video, played))


@dataclass(frozen=True)
class Case:
    """A check: its NAME (a letter), what it shows, its function, and whether it runs, as far as
    it can, without the ROM."""
    name: str
    title: str
    check: Callable[[Context], list[str]]
    without_rom: bool


CASES = (
    Case('a', 'the player\'s folder', platform_cases.case_player_folder, without_rom=True),
    Case('b', 'GE_DATA_ROOT not yet made', platform_cases.case_data_root, without_rom=True),
    Case('c', 'the bare executable', platform_cases.case_bare_executable, without_rom=True),
    Case('d', 'the first run\'s defaults', platform_cases.case_first_run_defaults, without_rom=True),
    Case('e', 'the no-ROM message', platform_cases.case_no_rom_message, without_rom=True),
    Case('f', 'an unwritable folder', platform_cases.case_unwritable_folder, without_rom=False),
    Case('g', 'nothing downloads unasked', platform_cases.case_nothing_downloads_unasked, without_rom=False),
) + tuple(Case(*entry) for entry in platform_cases.strict_cases()) + (Case(*settings_cases.CASE),) + tuple(
    Case(*entry) for entry in settings_cases.FOLDER_CASES)
# By letter: a module's cases need not be next to one another ((n) is with the worker's (h) to (j)).
CASES = tuple(sorted(CASES, key=lambda case: case.name))


def selected(cases: tuple[Case, ...], with_rom: bool, maybe_names: tuple[str, ...] | None = None) -> list[Case]:
    """The CASES a check runs: every one with the ROM, else those that run without it; only those
    named in MAYBE_NAMES when it is given."""
    return [case for case in cases
            if (with_rom or case.without_rom) and (maybe_names is None or case.name in maybe_names)]


# A real bundle has no bare executable; one on a read-only image runs the cases that read only.
BUNDLE_SKIPPED = ('c',)
IN_PLACE_CASES = ('a', 'd')


def bundle_cases(cases: list[Case], in_place: bool) -> list[Case]:
    """The CASES a check of a real bundle runs: all but BUNDLE_SKIPPED, only IN_PLACE_CASES in place."""
    return [case for case in cases
            if case.name not in BUNDLE_SKIPPED and (not in_place or case.name in IN_PLACE_CASES)]


def bundle_files(app: Path) -> list[str]:
    """Every path in the bundle APP, relative to it."""
    return sorted(str(path.relative_to(app)) for path in app.rglob('*'))


def path_changes(before: list[str], after: list[str]) -> list[str]:
    """Each path AFTER holds that BEFORE did not, and each it lost."""
    return ([f'the bundle gained {path}' for path in after if path not in before]
            + [f'the bundle lost {path}' for path in before if path not in after])


def changed_bundle_problems(app: Path, before: list[str]) -> list[str]:
    """What a case's runs did to the bundle APP whose paths were BEFORE: a path added or removed,
    and a seal that no longer verifies (codesign --verify --deep --strict)."""
    problems = path_changes(before, bundle_files(app))
    verify = subprocess.run(['codesign', '--verify', '--deep', '--strict', str(app)], capture_output=True,
                            text=True, timeout=120)
    if verify.returncode != 0:
        problems.append('the bundle no longer verifies: ' + ' / '.join(verify.stderr.split('\n')[:2]).strip(' /'))
    return problems


def run_case(case: Case, context: Context) -> list[str]:
    """CASE's problems with CONTEXT; given a real bundle, the copy (or the bundle in place) must
    end with the paths it started with and still verify."""
    if context.maybe_bundle is None:
        return case.check(context)
    app = context.maybe_bundle
    if not context.in_place:
        app = context.folder/platform_cases.BUNDLE_NAME
        subprocess.run(['ditto', str(context.maybe_bundle), str(app)], check=True, timeout=120)
    before = bundle_files(app)
    return case.check(context) + changed_bundle_problems(app, before)


def unknown_cases(names: tuple[str, ...], cases: tuple[Case, ...]) -> list[str]:
    """The NAMES that name none of CASES."""
    known = {case.name for case in cases}
    return [name for name in names if name not in known]


def summary(results: list[tuple[Case, list[str]]]) -> tuple[list[str], int]:
    """The closing lines and exit status of a check whose RESULTS pair each case with its
    problems."""
    failed = [(case, problems) for case, problems in results if problems]
    if not failed:
        return [f'macos_platform: OK ({len(results)} checks)'], 0
    return [f'macos_platform: FAIL ({case.name}) {case.title}: {problems[0]}'
            for case, problems in failed], 1


def check(executable: Path, maybe_rom: Path | None, work: Path, maybe_names: tuple[str, ...] | None = None,
          maybe_bundle: Path | None = None, in_place: bool = False) -> int:
    """Runs the selected cases, each in WORK/case-NAME made afresh, and prints the result; given a
    real bundle (MAYBE_BUNDLE, whose game is EXECUTABLE), the cases bundle_cases keeps. Raises
    platform_cases.Refusal, running nothing, when the selection leaves no case to run or when
    whether EXECUTABLE is a video build cannot be read."""
    chosen = selected(CASES, maybe_rom is not None, maybe_names)
    if maybe_bundle is not None:
        chosen = bundle_cases(chosen, in_place)
    if not chosen:
        why = 'without the ROM' if maybe_bundle is None else 'with this bundle'
        raise platform_cases.Refusal(f'--cases {",".join(maybe_names or ())} leaves no case to run {why}')
    executable = executable.resolve(strict=True)
    work = work.resolve()
    video = platform_cases.is_video_build(executable)
    results = []
    for case in chosen:
        folder = work/f'case {case.name}'
        if folder.exists():
            shutil.rmtree(folder)
        folder.mkdir(parents=True)
        problems = run_case(case, Context(executable, maybe_rom, folder, video=video, maybe_bundle=maybe_bundle,
                                          in_place=in_place))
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
    run.add_argument('executable', type=Path, nargs='?')
    run.add_argument('--bundle', type=Path, help='a real bundle in place of a stand-in made around EXECUTABLE')
    run.add_argument('--in-place', action='store_true',
                     help='with --bundle: run it where it is (on a read-only image), cases (a) and (d) only')
    run.add_argument('--rom', type=Path)
    run.add_argument('--no-rom', action='store_true', help='only the cases that need no ROM')
    run.add_argument('--work', type=Path, required=True)
    run.add_argument('--cases', help='only these cases, by letter, comma-separated (a,h)')
    args = parser.parse_args(argv)
    if args.command == 'bundle':
        print(make_bundle(args.executable, args.folder))
        return 0
    if not args.no_rom and args.rom is None:
        parser.error('check needs --rom ROM or --no-rom')
    if (args.executable is None) == (args.bundle is None):
        parser.error('check needs EXECUTABLE or --bundle APP, not both')
    if args.in_place and args.bundle is None:
        parser.error('--in-place needs --bundle')
    maybe_bundle = args.bundle.resolve(strict=True) if args.bundle is not None else None
    executable = args.executable if maybe_bundle is None else maybe_bundle/'Contents/MacOS'/platform_cases.EXECUTABLE_NAME
    maybe_rom = None if args.no_rom else args.rom.resolve(strict=True)
    maybe_names = tuple(args.cases.split(',')) if args.cases else None
    if maybe_names is not None and unknown_cases(maybe_names, CASES):
        parser.error(f'--cases names no case {", ".join(unknown_cases(maybe_names, CASES))}')
    try:
        return check(executable, maybe_rom, args.work, maybe_names, maybe_bundle, args.in_place)
    except platform_cases.Refusal as refusal:
        print(f'macos_platform: refused: {refusal}', file=sys.stderr)
        return 2


if __name__ == '__main__':
    sys.exit(main())
