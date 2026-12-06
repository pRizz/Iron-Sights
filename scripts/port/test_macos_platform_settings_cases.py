"""ROM-free tests for macos_platform_settings_cases.py: the Windows midas.ini case (k) writes and
how it reads the game's log, on fake logs (no game is started)."""
import importlib.util
from pathlib import Path
import sys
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


if __name__ == '__main__':
    unittest.main()
