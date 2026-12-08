"""ROM-free tests for macos_platform_settings_cases.py: the Windows midas.ini case (k) writes and
how it and the player's folder cases (l) and (m) read the game's log, on fake logs (no game is
started)."""
import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
spec = importlib.util.spec_from_file_location('macos_platform_settings_cases',
                                              Path(__file__).with_name('macos_platform_settings_cases.py'))
settings = importlib.util.module_from_spec(spec)
spec.loader.exec_module(settings)

DATA_ROM = Path('/Users/me/case k/home k/Library/Application Support/Iron Sights/Data/ge.z64')
REFUSED = 'ge: romdata: C:\\Games\\ge.z64: cannot open (midas.ini [data] rom=)\n'
FOUND = f'ge: romdata: ROM = {DATA_ROM} (./Data scan) 12582912 bytes, z64 order\n'
CONFIG = ('ge: video: config: maxfps=120 vsync=1 (swap interval 1) tickhz=60 limiter=120 fullscreen=0 '
          'msaa=4 low_res=480 filtering=bilinear render_thread=-1\n')
GOOD = REFUSED + FOUND + CONFIG


class OtherPlatformIni(unittest.TestCase):
    def test_every_line_ends_in_crlf(self):
        # Act
        text = settings.other_platform_ini()

        # Assert
        self.assertEqual(text.count('\n'), text.count('\r\n'))
        self.assertTrue(text.endswith('\r\n'))

    def test_it_binds_alt_and_the_windows_key(self):
        # Act
        lines = settings.other_platform_ini().split('\r\n')

        # Assert
        self.assertIn('l=Left Alt,Left Windows', lines)

    def test_it_binds_a_control_the_macs_way(self):
        # Act
        lines = settings.other_platform_ini().split('\r\n')

        # Assert
        self.assertIn('a=Left Option,Right Command', lines)

    def test_it_names_a_windows_rom_under_data(self):
        # Act
        lines = settings.other_platform_ini().split('\r\n')

        # Assert
        self.assertEqual(lines[lines.index('[data]') + 1], 'rom=C:\\Games\\ge.z64')

    def test_it_keeps_the_window_off_fullscreen(self):
        # Act
        lines = settings.other_platform_ini().split('\r\n')

        # Assert
        self.assertIn('fullscreen=windowed', lines)

    def test_the_display_values_are_not_the_defaults(self):
        # Act
        lines = settings.other_platform_ini().split('\r\n')

        # Assert
        self.assertTrue({'msaa=4', 'low_res=480', 'filtering=bilinear'} <= set(lines))


class SettingsProblems(unittest.TestCase):
    def test_a_run_that_read_everything_passes(self):
        # Act and assert
        self.assertEqual(settings.settings_problems(GOOD, DATA_ROM), [])

    def test_an_unknown_key_name_fails(self):
        # Arrange
        log = GOOD + 'ge: midas.ini: unknown key name "Left Windows" for l\n'

        # Act
        problems = settings.settings_problems(log, DATA_ROM)

        # Assert
        self.assertEqual(problems, ['a key name was not read: ge: midas.ini: unknown key name "Left Windows" for l'])

    def test_a_display_value_left_at_its_default_fails(self):
        # Arrange
        log = REFUSED + FOUND + CONFIG.replace('msaa=4', 'msaa=2')

        # Act
        problems = settings.settings_problems(log, DATA_ROM)

        # Assert
        self.assertEqual(problems, ['the config line has no msaa=4'])

    def test_a_run_without_the_config_line_fails(self):
        # Act
        problems = settings.settings_problems(REFUSED + FOUND, DATA_ROM)

        # Assert
        self.assertEqual(problems, ['no line: ge: video: config:'])

    def test_a_run_that_did_not_refuse_the_windows_path_fails(self):
        # Act
        problems = settings.settings_problems(FOUND + CONFIG, DATA_ROM)

        # Assert
        self.assertEqual(problems, [f'no line: {settings.ROM_REFUSED}'])

    def test_a_rom_found_elsewhere_fails(self):
        # Arrange
        log = REFUSED + 'ge: romdata: ROM = /rom.z64 (GE_ROM) 12582912 bytes, z64 order\n' + CONFIG

        # Act
        problems = settings.settings_problems(log, DATA_ROM)

        # Assert
        self.assertEqual(problems, [f'the ROM was not found in the Data folder as {DATA_ROM} (found: none)'])


class Case(unittest.TestCase):
    def test_the_case_is_k_and_needs_the_rom(self):
        # Act
        name, _, _, without_rom = settings.CASE

        # Assert
        self.assertEqual((name, without_rom), ('k', False))


ROOT = Path('/Users/me/case l/home l é/Library/Application Support/Iron Sights')
UNMADE = f'ge: root: could not make {ROOT}/: Not a directory\n'
UNNAMED = ("ge: root: could not name the player's folder (the system gave no Application Support folder, "
           "or the path is too long)\n")
STOPPED = 'ge: root: not playing from inside the application\n'


class RefusedProblems(unittest.TestCase):
    def test_a_run_that_stops_with_status_4_passes(self):
        # Act and assert
        self.assertEqual(settings.refused_problems(4, UNMADE + STOPPED), [])

    def test_a_run_that_played_on_fails(self):
        # Act
        problems = settings.refused_problems(0, UNMADE + f'ge: root: {ROOT}/\n')

        # Assert
        self.assertEqual(problems, ['exit status 0, expected 4', f'no line: {STOPPED.strip()}',
                                    f'the game used {ROOT}/ as its root'])

    def test_a_run_that_timed_out_fails(self):
        # Act
        problems = settings.refused_problems(None, STOPPED)

        # Assert
        self.assertEqual(problems, ['timed out'])


class UnmadeProblems(unittest.TestCase):
    def test_a_run_that_names_the_folder_it_could_not_make_passes(self):
        # Act and assert
        self.assertEqual(settings.unmade_problems(UNMADE + STOPPED, ROOT), [])

    def test_a_run_that_does_not_say_so_fails(self):
        # Act
        problems = settings.unmade_problems(STOPPED, ROOT)

        # Assert
        self.assertEqual(problems, [f'no line: ge: root: could not make {ROOT}/: Not a directory'])

    def test_a_run_that_says_it_made_a_folder_fails(self):
        # Arrange
        log = UNMADE + 'ge: root: made /Users/me/elsewhere/\n'

        # Act
        problems = settings.unmade_problems(log, ROOT)

        # Assert
        self.assertEqual(problems, ['the game says it made /Users/me/elsewhere/'])


class UnnamedProblems(unittest.TestCase):
    def test_a_run_that_names_the_cause_passes(self):
        # Act and assert
        self.assertEqual(settings.unnamed_problems(UNNAMED + STOPPED), [])

    def test_a_run_that_does_not_say_so_fails(self):
        # Act
        problems = settings.unnamed_problems(STOPPED)

        # Assert
        self.assertEqual(problems, ["no line: ge: root: could not name the player's folder (...)"])

    def test_the_old_line_that_played_on_from_the_bundle_fails(self):
        # Arrange
        log = UNNAMED.replace(')\n', '); using /Users/me/Iron Sights.app/Contents/MacOS/\n')

        # Act
        problems = settings.unnamed_problems(log)

        # Assert
        self.assertEqual(problems, ["no line: ge: root: could not name the player's folder (...)"])


class BundleFiles(unittest.TestCase):
    def test_the_bundles_paths_are_listed_relative_to_it(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            program = Path(folder)/'Iron Sights.app'/'Contents'/'MacOS'/'IronSights'
            program.parent.mkdir(parents=True)
            program.write_text('')

            # Act
            files = settings.bundle_files(program)

        # Assert
        self.assertEqual(files, ['Contents', 'Contents/MacOS', 'Contents/MacOS/IronSights'])


class FolderCases(unittest.TestCase):
    def test_the_cases_are_l_and_m_and_need_no_rom(self):
        # Act
        entries = [(name, without_rom) for name, _, _, without_rom in settings.FOLDER_CASES]

        # Assert
        self.assertEqual(entries, [('l', True), ('m', True)])

    def test_the_long_home_does_not_fit_the_root(self):
        # Arrange: main.c's sPortRootDir is 1024 bytes, one kept for the NUL
        home = Path('/').joinpath(*[settings.LONG_HOME_PART] * settings.LONG_HOME_PARTS)

        # Act
        length = len(str(home/settings.PLAYER_FOLDER)) + 1

        # Assert
        self.assertGreaterEqual(length, 1023)


if __name__ == '__main__':
    unittest.main()
