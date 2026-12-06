"""ROM-free tests for macos_platform.py: how it judges a run, the environment it gives one, the
cases it picks and its closing lines, on fake logs (no game is started). The cases' own tests are
in test_macos_platform_cases.py."""
import importlib.util
from pathlib import Path
import unittest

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

    def test_the_cases_have_distinct_names(self):
        # Act
        names = [each.name for each in platform.CASES]

        # Assert
        self.assertEqual(len(names), len(set(names)))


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
