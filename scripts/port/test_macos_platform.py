"""ROM-free tests for macos_platform.py: its reading of a game's log, the cases it picks and its
closing lines, on fake logs (no game is started)."""
import importlib.util
from pathlib import Path
import tempfile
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


class RootOf(unittest.TestCase):
    def test_root_line_names_the_folder(self):
        # Act
        root = platform.root_of('ge007 pc port: booting\n' + MADE + NAMED + PLAYED)

        # Assert
        self.assertEqual(root, ROOT)

    def test_a_cwd_root_names_none(self):
        # Act
        root = platform.root_of('ge: root: (cwd)\n')

        # Assert
        self.assertIsNone(root)

    def test_the_made_line_is_not_the_root(self):
        # Act
        root = platform.root_of(MADE)

        # Assert
        self.assertIsNone(root)


class MadePaths(unittest.TestCase):
    def test_made_line_names_the_folder(self):
        # Act
        paths = platform.made_paths(MADE + NAMED)

        # Assert
        self.assertEqual(paths, [ROOT])

    def test_no_made_line_names_nothing(self):
        # Act
        paths = platform.made_paths(NAMED + PLAYED)

        # Assert
        self.assertEqual(paths, [])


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


class RootProblems(unittest.TestCase):
    def test_the_root_made_once_passes(self):
        # Act
        problems = platform.root_problems(MADE + NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, [])

    def test_another_root_is_named(self):
        # Act
        problems = platform.root_problems('ge: root: /Applications/Iron Sights.app/Contents/MacOS/\n',
                                          Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, [f"root '/Applications/Iron Sights.app/Contents/MacOS/', expected '{ROOT}'"])

    def test_a_made_line_on_a_second_run_fails(self):
        # Act
        problems = platform.root_problems(MADE + NAMED, Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, ['1 "ge: root: made" line(s), expected 0'])

    def test_a_missing_made_line_fails(self):
        # Act
        problems = platform.root_problems(NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, ['0 "ge: root: made" line(s), expected 1'])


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


class Bundle(unittest.TestCase):
    def test_the_stand_in_bundle_holds_the_game_and_the_defaults(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas platform ') as temporary:
            folder = Path(temporary)
            game = folder/'IronSights'
            game.write_bytes(b'stand-in')

            # Act
            target = platform.make_bundle(game, folder/'out')

            # Assert
            resources = folder/'out/Iron Sights.app/Contents/Resources'
            self.assertEqual(target, folder/'out/Iron Sights.app/Contents/MacOS/IronSights')
            self.assertEqual(target.read_bytes(), b'stand-in')
            self.assertEqual(sorted(str(path.relative_to(resources)) for path in resources.rglob('*.txt')),
                             ['Data/shaders_base.txt', 'gamecontrollerdb.txt', 'gamecontrollerdefault.txt',
                              'midas_ini_help.txt'])


if __name__ == '__main__':
    unittest.main()
