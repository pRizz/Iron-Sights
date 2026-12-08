"""ROM-free tests for macos_platform.py: how it judges a run, the environment it gives one, the
cases it picks and its closing lines, on fake logs (no game is started). The cases' own tests are
in test_macos_platform_cases.py."""
import contextlib
import importlib.util
import io
from pathlib import Path
import tempfile
import unittest
from unittest import mock

spec = importlib.util.spec_from_file_location('macos_platform', Path(__file__).with_name('macos_platform.py'))
platform = importlib.util.module_from_spec(spec)
spec.loader.exec_module(platform)

ROOT = '/Users/me/home é テスト/Library/Application Support/Iron Sights/'
MADE = f'ge: root: made {ROOT}\n'
NAMED = f'ge: root: {ROOT}\n'
PLAYED = ('ge: wrote default midas.ini\nge: GE_STAGE direct launch: levelid=33 diff=0\n'
          'ge: frame limit reached: frames=300 gfxtasks=290\n')
NO_ROM = 'ge: romdata: NO ROM - tried argv[1], --rom-file, GE_ROM\n'


def case(name: str, without_rom: bool):
    return platform.Case(name, f'case {name}', lambda context: [], without_rom)


class RunProblem(unittest.TestCase):
    def test_a_run_to_the_frame_limit_passes(self):
        # Act and assert
        self.assertIsNone(platform.run_problem(0, NAMED + PLAYED, with_rom=True))

    def test_a_run_that_never_reached_dam_fails(self):
        # Act
        problem = platform.run_problem(0, NAMED + 'ge: frame limit reached: frames=300 gfxtasks=290\n',
                                       with_rom=True)

        # Assert
        self.assertEqual(problem, 'no line: ge: GE_STAGE direct launch:')

    def test_a_run_short_of_the_frame_limit_fails(self):
        # Act
        problem = platform.run_problem(0, NAMED + 'ge: GE_STAGE direct launch: levelid=33 diff=0\n',
                                       with_rom=True)

        # Assert
        self.assertEqual(problem, 'no line: frame limit reached: frames=300')

    def test_a_failed_run_names_its_status(self):
        # Act
        problem = platform.run_problem(139, NAMED, with_rom=True)

        # Assert
        self.assertEqual(problem, 'exit status 139, expected 0')

    def test_a_killed_run_timed_out(self):
        # Act
        problem = platform.run_problem(None, NAMED, with_rom=False)

        # Assert
        self.assertEqual(problem, 'timed out')

    def test_the_no_rom_exit_passes_without_the_rom(self):
        # Act and assert
        self.assertIsNone(platform.run_problem(3, MADE + NAMED + NO_ROM, with_rom=False))

    def test_a_played_run_without_the_rom_fails(self):
        # Act
        problem = platform.run_problem(0, NAMED + PLAYED, with_rom=False)

        # Assert
        self.assertEqual(problem, 'exit status 0, expected 3')


class RunEnvironment(unittest.TestCase):
    def environment(self, without: tuple[str, ...]) -> dict[str, str]:
        video = platform.lp64_play_run.host_video_variables('darwin')
        return platform.run_environment({'PATH': '/bin', 'GE_ROM': '/old.z64'}, video, {'HOME': '/h'},
                                        without)

    def test_a_run_is_hidden_and_shows_no_box(self):
        # Act
        env = self.environment(())

        # Assert
        self.assertEqual((env['GE_WINDOW_HIDDEN'], env['SDL_MAC_BACKGROUND_APP'], env['GE_NOMSGBOX']),
                         ('1', '1', '1'))

    def test_the_callers_game_variables_are_dropped(self):
        # Act
        env = self.environment(())

        # Assert
        self.assertNotIn('GE_ROM', env)

    def test_a_left_out_variable_is_dropped_and_the_run_stays_hidden(self):
        # Act
        env = self.environment(('GE_WINDOW',))

        # Assert
        self.assertNotIn('GE_WINDOW', env)
        self.assertEqual((env['GE_WINDOW_HIDDEN'], env['SDL_MAC_BACKGROUND_APP'], env['GE_NOMSGBOX'],
                          env['SDL_VIDEODRIVER']), ('1', '1', '1', 'cocoa'))

    def test_a_hidden_variable_cannot_be_left_out(self):
        # Act and assert
        with self.assertRaises(ValueError):
            self.environment(('GE_NOMSGBOX',))


class Selected(unittest.TestCase):
    def test_every_case_runs_with_the_rom(self):
        # Arrange
        cases = (case('a', True), case('c', False))

        # Act
        names = [chosen.name for chosen in platform.selected(cases, with_rom=True)]

        # Assert
        self.assertEqual(names, ['a', 'c'])

    def test_only_rom_free_cases_run_without_it(self):
        # Arrange
        cases = (case('a', True), case('c', False))

        # Act
        names = [chosen.name for chosen in platform.selected(cases, with_rom=False)]

        # Assert
        self.assertEqual(names, ['a'])

    def test_named_cases_run_alone(self):
        # Arrange
        cases = (case('a', True), case('c', False))

        # Act
        names = [chosen.name for chosen in platform.selected(cases, with_rom=True, maybe_names=('c',))]

        # Assert
        self.assertEqual(names, ['c'])

    def test_the_cases_have_distinct_names(self):
        # Act
        names = [each.name for each in platform.CASES]

        # Assert
        self.assertEqual(len(names), len(set(names)))


class Checked(unittest.TestCase):
    def test_a_run_listed_as_foreground_fails(self):
        # Arrange
        context = platform.Context(Path('/g/IronSights'), Path('/rom.z64'), Path('/case a'), video=True)

        # Act
        problems = context.checked(platform.Run(0, NAMED + PLAYED, frozenset({'Foreground'})))

        # Assert
        self.assertEqual(problems, [platform.platform_cases.FOREGROUND_PROBLEM])

    def test_a_played_video_run_never_listed_fails(self):
        # Arrange
        context = platform.Context(Path('/g/IronSights'), Path('/rom.z64'), Path('/case a'), video=True)

        # Act
        problems = context.checked(platform.Run(0, NAMED + PLAYED))

        # Assert
        self.assertEqual(problems, [platform.platform_cases.NEVER_LISTED_PROBLEM])

    def test_a_headless_run_never_listed_passes(self):
        # Arrange
        context = platform.Context(Path('/g/IronSights'), Path('/rom.z64'), Path('/case a'), video=False)

        # Act
        problems = context.checked(platform.Run(0, NAMED + PLAYED))

        # Assert
        self.assertEqual(problems, [])

    def test_a_watch_error_fails_the_run(self):
        # Arrange
        context = platform.Context(Path('/g/IronSights'), Path('/rom.z64'), Path('/case a'), video=True)

        # Act
        problems = context.checked(platform.Run(0, NAMED + PLAYED, frozenset({'UIElement'}),
                                                'lsappinfo could not be asked: gone'))

        # Assert
        self.assertEqual(problems, ['lsappinfo could not be asked: gone'])


class UnknownCases(unittest.TestCase):
    def test_a_letter_that_names_no_case_is_named(self):
        # Arrange
        cases = (case('a', True), case('c', False))

        # Act and assert
        self.assertEqual(platform.unknown_cases(('a', 'z'), cases), ['z'])


class Refused(unittest.TestCase):
    def run_main(self, argv: list[str]) -> tuple[int, str]:
        errors = io.StringIO()
        with contextlib.redirect_stderr(errors):
            status = platform.main(argv)
        return status, errors.getvalue()

    def test_a_selection_that_leaves_no_case_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            game = Path(folder)/'IronSights'
            game.write_bytes(b'')

            # Act
            status, errors = self.run_main(['check', str(game), '--no-rom', '--cases', 'f',
                                            '--work', str(Path(folder)/'work')])

        # Assert
        self.assertEqual((status, errors),
                         (2, 'macos_platform: refused: --cases f leaves no case to run without the ROM\n'))

    def test_a_refused_check_makes_no_work_folder(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            game = Path(folder)/'IronSights'
            game.write_bytes(b'')

            # Act
            self.run_main(['check', str(game), '--no-rom', '--cases', 'f', '--work', str(Path(folder)/'work')])

            # Assert
            self.assertFalse((Path(folder)/'work').exists())

    def test_an_executable_otool_cannot_read_is_refused(self):
        # Arrange
        refusal = platform.platform_cases.Refusal('otool -L could not read /g/IronSights')
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch.object(platform.platform_cases, 'is_video_build', side_effect=refusal):
            game = Path(folder)/'IronSights'
            game.write_bytes(b'')

            # Act
            status, errors = self.run_main(['check', str(game), '--no-rom', '--cases', 'a',
                                            '--work', str(Path(folder)/'work')])

        # Assert
        self.assertEqual((status, errors), (2, 'macos_platform: refused: otool -L could not read /g/IronSights\n'))


class Bundle(unittest.TestCase):
    """A real bundle (MAC-004 Task 6) in place of the stand-in."""
    CASES = [case(name, True) for name in 'abcdefg']

    def test_a_bundle_leaves_out_the_bare_executable(self):
        # Act
        names = [c.name for c in platform.bundle_cases(self.CASES, in_place=False)]

        # Assert
        self.assertEqual(names, list('abdefg'))

    def test_a_bundle_in_place_runs_only_the_cases_that_read(self):
        # Act
        names = [c.name for c in platform.bundle_cases(self.CASES, in_place=True)]

        # Assert
        self.assertEqual(names, ['a', 'd'])

    def test_an_unchanged_bundle_has_no_path_changes(self):
        # Arrange
        paths = ['Contents', 'Contents/Info.plist']

        # Act and assert
        self.assertEqual(platform.path_changes(paths, list(paths)), [])

    def test_a_gained_and_a_lost_path_are_named(self):
        # Act
        problems = platform.path_changes(['Contents', 'Contents/Info.plist'], ['Contents', 'Contents/midas.ini'])

        # Assert
        self.assertEqual(problems, ['the bundle gained Contents/midas.ini', 'the bundle lost Contents/Info.plist'])

    def test_the_bundles_paths_are_listed_relative_to_it(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app = Path(folder)/'Iron Sights.app'
            (app/'Contents/MacOS').mkdir(parents=True)
            (app/'Contents/MacOS/IronSights').write_text('')

            # Act
            paths = platform.bundle_files(app)

        # Assert
        self.assertEqual(paths, ['Contents', 'Contents/MacOS', 'Contents/MacOS/IronSights'])

    def test_a_case_runs_the_copy_in_its_folder_or_the_bundle_in_place(self):
        # Arrange
        app, folder = Path('/image/Iron Sights.app'), Path('/work/case a')
        copied = platform.Context(Path('/x'), None, folder, maybe_bundle=app)
        in_place = platform.Context(Path('/x'), None, folder, maybe_bundle=app, in_place=True)

        # Act and assert
        self.assertEqual(platform.platform_cases.place_bundle(copied), folder/'Iron Sights.app/Contents/MacOS/IronSights')
        self.assertEqual(platform.platform_cases.place_bundle(in_place), app/'Contents/MacOS/IronSights')

    def test_without_a_bundle_a_case_makes_a_stand_in(self):
        # Arrange
        context = platform.Context(Path('/x/IronSights'), None, Path('/work/case a'))

        # Act
        with mock.patch.object(platform.platform_cases, 'make_bundle', return_value=Path('/made')) as made:
            program = platform.platform_cases.place_bundle(context)

        # Assert
        self.assertEqual(program, Path('/made'))
        made.assert_called_once_with(Path('/x/IronSights'), Path('/work/case a'))

    def run_main(self, argv):
        with contextlib.redirect_stderr(io.StringIO()) as errors, self.assertRaises(SystemExit) as stop:
            platform.main(argv)
        return stop.exception.code, errors.getvalue()

    def test_an_executable_and_a_bundle_together_are_refused(self):
        # Act
        status, errors = self.run_main(['check', 'game', '--bundle', 'x.app', '--no-rom', '--work', 'w'])

        # Assert
        self.assertEqual(status, 2)
        self.assertIn('EXECUTABLE or --bundle APP, not both', errors)

    def test_in_place_without_a_bundle_is_refused(self):
        # Act
        status, errors = self.run_main(['check', 'game', '--in-place', '--no-rom', '--work', 'w'])

        # Assert
        self.assertEqual(status, 2)
        self.assertIn('--in-place needs --bundle', errors)


class Summary(unittest.TestCase):
    def test_all_passed_counts_the_checks(self):
        # Act
        lines, status = platform.summary([(case('a', True), []), (case('b', True), [])])

        # Assert
        self.assertEqual((lines, status), (['macos_platform: OK (2 checks)'], 0))

    def test_a_failed_case_is_named(self):
        # Act
        lines, status = platform.summary([(case('a', True), []), (case('b', True), ['timed out'])])

        # Assert
        self.assertEqual((lines, status), (['macos_platform: FAIL (b) case b: timed out'], 1))


if __name__ == '__main__':
    unittest.main()
