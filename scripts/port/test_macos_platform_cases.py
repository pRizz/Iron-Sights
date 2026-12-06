"""ROM-free tests for macos_platform_cases.py: how the platform check's cases read a game's log,
the stand-in bundle and the local fixture the download case runs, on fake logs (no game is
started)."""
import importlib.util
from pathlib import Path
import tempfile
import unittest
import urllib.request

spec = importlib.util.spec_from_file_location('macos_platform_cases',
                                              Path(__file__).with_name('macos_platform_cases.py'))
cases = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cases)

ROOT = '/Users/me/home é テスト/Library/Application Support/Iron Sights/'
MADE = f'ge: root: made {ROOT}\n'
NAMED = f'ge: root: {ROOT}\n'
PLAYED = ('ge: wrote default midas.ini\nge: GE_STAGE direct launch: levelid=33 diff=0\n'
          'ge: frame limit reached: frames=300 gfxtasks=290\n')
NO_ROM = 'ge: romdata: NO ROM - tried argv[1], --rom-file, GE_ROM\n'


class RootOf(unittest.TestCase):
    def test_root_line_names_the_folder(self):
        # Act
        root = cases.root_of('ge007 pc port: booting\n' + MADE + NAMED + PLAYED)

        # Assert
        self.assertEqual(root, ROOT)

    def test_a_cwd_root_names_none(self):
        # Act
        root = cases.root_of('ge: root: (cwd)\n')

        # Assert
        self.assertIsNone(root)

    def test_the_made_line_is_not_the_root(self):
        # Act
        root = cases.root_of(MADE)

        # Assert
        self.assertIsNone(root)


class MadePaths(unittest.TestCase):
    def test_made_line_names_the_folder(self):
        # Act
        paths = cases.made_paths(MADE + NAMED)

        # Assert
        self.assertEqual(paths, [ROOT])

    def test_no_made_line_names_nothing(self):
        # Act
        paths = cases.made_paths(NAMED + PLAYED)

        # Assert
        self.assertEqual(paths, [])


class RootProblems(unittest.TestCase):
    def test_the_root_made_once_passes(self):
        # Act
        problems = cases.root_problems(MADE + NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, [])

    def test_another_root_is_named(self):
        # Act
        problems = cases.root_problems('ge: root: /Applications/Iron Sights.app/Contents/MacOS/\n',
                                          Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, [f"root '/Applications/Iron Sights.app/Contents/MacOS/', expected '{ROOT}'"])

    def test_a_made_line_on_a_second_run_fails(self):
        # Act
        problems = cases.root_problems(MADE + NAMED, Path(ROOT), made=0)

        # Assert
        self.assertEqual(problems, ['1 "ge: root: made" line(s), expected 0'])

    def test_a_missing_made_line_fails(self):
        # Act
        problems = cases.root_problems(NAMED, Path(ROOT), made=1)

        # Assert
        self.assertEqual(problems, ['0 "ge: root: made" line(s), expected 1'])


LAUNCHED = 'ge: GE_STAGE direct launch: levelid=33 diff=0\n'


SHADER_HITCH = ('ge: hitch: 99.1 ms frame (stage 33, tick60, render thread on) | render: gl 1.0 swap 1.0 lim 0.0 '
                'idle 0.0 | sim: longest 1.0 ms, pacer 0.0 ms, 1 tick(s) | draws 90 | shaders 18 (20.6 ms)\n')


OTHER_HITCH = ('ge: hitch: 40.2 ms frame (stage 33, tick60, render thread on) | render: gl 1.0 swap 1.0 lim 0.0 '
               'idle 0.0 | sim: longest 1.0 ms, pacer 0.0 ms, 1 tick(s) | draws 90 | tex 3 (9.1 ms)\n')


def seeded(copied: int) -> str:
    return (f'ge: root: {copied} default file(s) copied\n'
            'ge: input: 183 mappings from gamecontrollerdb.txt\n'
            f'ge: shaders: {cases.base_shader_count()} from shaders_base.txt + 0 from shaders.txt, '
            'compiling them ahead of use\n')


class CopiedCount(unittest.TestCase):
    def test_the_copied_line_gives_the_count(self):
        # Act and assert
        self.assertEqual(cases.copied_count(NAMED + seeded(4)), 4)

    def test_no_copied_line_gives_none(self):
        # Act and assert
        self.assertIsNone(cases.copied_count(NAMED + PLAYED))


class ShaderHitches(unittest.TestCase):
    def test_a_shader_hitch_in_dam_is_named(self):
        # Act
        hitches = cases.shader_hitches(NAMED + LAUNCHED + OTHER_HITCH + SHADER_HITCH)

        # Assert
        self.assertEqual(hitches, [SHADER_HITCH.rstrip('\n')])

    def test_a_shader_hitch_on_the_title_is_not_dams(self):
        # Act
        hitches = cases.shader_hitches(NAMED + SHADER_HITCH + LAUNCHED + OTHER_HITCH)

        # Assert
        self.assertEqual(hitches, [])


class DefaultsProblems(unittest.TestCase):
    def test_a_seeded_run_passes(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4) + LAUNCHED + OTHER_HITCH, copied=4, played=True)

        # Assert
        self.assertEqual(problems, [])

    def test_another_count_fails(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4), copied=0, played=False)

        # Assert
        self.assertEqual(problems, ['4 default file(s) copied, expected 0'])

    def test_a_run_without_the_shader_list_fails(self):
        # Act
        problems = cases.defaults_problems(
            NAMED + 'ge: root: 4 default file(s) copied\nge: input: 183 mappings from gamecontrollerdb.txt\n',
            copied=4, played=True)

        # Assert
        self.assertEqual(problems, [f'no line: ge: shaders: {cases.base_shader_count()} from shaders_base.txt'])

    def test_a_shader_hitch_in_dam_fails(self):
        # Act
        problems = cases.defaults_problems(NAMED + seeded(4) + LAUNCHED + SHADER_HITCH, copied=4, played=True)

        # Assert
        self.assertEqual(problems, ['Dam compiled shaders during play: ' + SHADER_HITCH.rstrip('\n')])

    def test_an_unplayed_run_needs_only_the_count(self):
        # Act
        problems = cases.defaults_problems(NAMED + 'ge: root: 4 default file(s) copied\n' + NO_ROM, copied=4,
                                              played=False)

        # Assert
        self.assertEqual(problems, [])


class BaseShaderCount(unittest.TestCase):
    def test_the_list_has_one_shader_a_line(self):
        # Arrange
        lines = (cases.ROOT/'tools/shaders_base.txt').read_text(encoding='ascii').split()

        # Act and assert
        self.assertEqual(cases.base_shader_count(), len(lines) // 2)


DATA = '/Users/me/home e/Library/Application Support/Iron Sights/Data'


class NoRomMessageProblems(unittest.TestCase):
    def test_a_message_naming_the_folder_passes(self):
        # Arrange
        log = NO_ROM + f'ge: romdata: No GoldenEye 007 ROM found.\n\nLooked in:\n{DATA}\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, [])

    def test_a_message_naming_another_folder_fails(self):
        # Arrange
        log = NO_ROM + f'ge: romdata: No GoldenEye 007 ROM found.\n\nLooked in:\n{DATA}/Saves\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, [f'the message does not name {DATA}'])

    def test_a_message_offering_to_take_a_dragged_rom_fails(self):
        # Arrange
        log = NO_ROM + f'Looked in:\n{DATA}\n\nYou can also drag one onto the game.\n'

        # Act
        problems = cases.no_rom_message_problems(log, Path(DATA))

        # Assert
        self.assertEqual(problems, ['the message offers to take a ROM dragged onto the game'])


class UnwritableProblems(unittest.TestCase):
    def test_the_not_writable_line_naming_the_root_passes(self):
        # Arrange
        log = NAMED + ('ge: midas.ini: the game folder is not writable, settings will not be saved '
                       f'({ROOT})\n')

        # Act and assert
        self.assertEqual(cases.unwritable_problems(log, Path(ROOT)), [])

    def test_a_run_without_it_fails(self):
        # Act
        problems = cases.unwritable_problems(NAMED + PLAYED, Path(ROOT))

        # Assert
        self.assertEqual(problems, ['no line: ge: midas.ini: the game folder is not writable'])

    def test_a_line_that_does_not_name_the_root_fails(self):
        # Arrange
        log = NAMED + 'ge: midas.ini: the game folder is not writable, settings will not be saved\n'

        # Act
        problems = cases.unwritable_problems(log, Path(ROOT))

        # Assert
        self.assertEqual(problems, [f'the line does not name {ROOT}'])


class Bundle(unittest.TestCase):
    def test_the_stand_in_bundle_holds_the_game_and_the_defaults(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas platform ') as temporary:
            folder = Path(temporary)
            game = folder/'IronSights'
            game.write_bytes(b'stand-in')

            # Act
            target = cases.make_bundle(game, folder/'out')

            # Assert
            resources = folder/'out/Iron Sights.app/Contents/Resources'
            self.assertEqual(target, folder/'out/Iron Sights.app/Contents/MacOS/IronSights')
            self.assertEqual(target.read_bytes(), b'stand-in')
            self.assertEqual(sorted(str(path.relative_to(resources)) for path in resources.rglob('*.txt')),
                             ['Data/shaders_base.txt', 'gamecontrollerdb.txt', 'gamecontrollerdefault.txt',
                              'midas_ini_help.txt'])


class DownloadProblems(unittest.TestCase):
    def test_a_run_with_no_updater_line_and_no_request_passes(self):
        # Act
        problems = cases.download_problems(PLAYED, [])

        # Assert
        self.assertEqual(problems, [])

    def test_an_updater_line_fails(self):
        # Arrange
        log = PLAYED + 'ge: update: a local build never updates; this copy cannot update itself\n'

        # Act
        problems = cases.download_problems(log, [])

        # Assert
        self.assertEqual(problems,
                         ['the updater ran: ge: update: a local build never updates; this copy cannot update itself'])

    def test_each_request_is_named(self):
        # Act
        problems = cases.download_problems(PLAYED, ['/GoldenEye.htc'])

        # Assert
        self.assertEqual(problems, ['the fixture was asked for /GoldenEye.htc'])


class Fixture(unittest.TestCase):
    def test_a_request_is_answered_and_listed(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas fixture ') as temporary:
            with cases.fixture(Path(temporary)) as (base, requests):
                opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

                # Act
                with opener.open(f'{base}/ok', timeout=10) as answer:
                    body = answer.read()
                listed = requests.read_text(encoding='utf-8').split()

        # Assert
        self.assertEqual((body, listed), (b'Iron Sights fixture body\n', ['/ok']))

    def test_the_server_is_stopped_on_leaving(self):
        # Arrange
        with tempfile.TemporaryDirectory(prefix='midas fixture ') as temporary:
            with cases.fixture(Path(temporary)) as (base, _):
                pass
            opener = urllib.request.build_opener(urllib.request.ProxyHandler({}))

            # Act and assert
            with self.assertRaises(OSError):
                opener.open(f'{base}/ok', timeout=10)


if __name__ == '__main__':
    unittest.main()
