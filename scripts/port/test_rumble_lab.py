"""ROM-free tests for rumble_lab.py (FORK-129): the lab tree's options, the
run folder and its settings, and the game's environment. No game is run."""
import importlib.util
from pathlib import Path
import sys
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
spec = importlib.util.spec_from_file_location('rumble_lab', HERE/'rumble_lab.py')
lab = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lab)

VIDEO_CACHE = {
    'CMAKE_BUILD_TYPE': 'Debug',
    'CMAKE_C_COMPILER': '/usr/bin/cc',
    'GE_POINTER_BITS': '64',
    'GE_VIDEO': 'ON',
    'GE_POSE_LAB': 'OFF',
    'SDL3_MACOS_ROOT': '/work/build/mac/deps/sdl',
    'MIDAS_SENTRY_DSN': 'https://key@example.invalid/1',
}


class OptionTests(unittest.TestCase):
    def test_lab_options_from_video_cache(self):
        # Act
        options = lab.lab_options(VIDEO_CACHE)
        # Assert
        self.assertEqual(options['GE_RUMBLE_LAB'], 'ON')
        self.assertEqual(options['GE_POINTER_BITS'], '64')
        self.assertEqual(options['GE_VIDEO'], 'ON')
        self.assertEqual(options['CMAKE_BUILD_TYPE'], 'Debug')
        self.assertEqual(options['SDL3_MACOS_ROOT'], '/work/build/mac/deps/sdl')
        self.assertNotIn('CMAKE_C_COMPILER', options)
        self.assertNotIn('MIDAS_SENTRY_DSN', options)

    def test_a_lab_never_has_the_retroachievements_client(self):
        # Arrange (RA-005: a video tree may have the client, which CMakeLists.txt refuses a lab)
        cache = dict(VIDEO_CACHE, GE_RETROACHIEVEMENTS='ON', GE_RA_TEST='ON')
        # Act
        options = lab.lab_options(cache)
        # Assert
        self.assertEqual([options[name] for name in ('GE_RETROACHIEVEMENTS', 'GE_RA_TEST', 'GE_RA_STUDY')],
                         ['OFF'] * 3)

    def test_refuses_pose_lab_cache(self):
        # Arrange
        cache = dict(VIDEO_CACHE, GE_POSE_LAB='ON')
        # Act / Assert
        with self.assertRaisesRegex(ValueError, 'Pose Lab'):
            lab.lab_options(cache)

    def test_configure_builds_only_the_labs_tree(self):
        # Act
        line = [str(a) for a in lab.configure_command({'GE_RUMBLE_LAB': 'ON'})]
        # Assert
        self.assertIn(str(lab.ROOT/lab.TREE), line)
        self.assertIn('-DGE_RUMBLE_LAB=ON', line)
        self.assertNotIn(str(lab.ROOT/'build/mac/video'), line)


class RunTests(unittest.TestCase):
    def test_run_folder_is_the_labs(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            home = Path(folder)/'Iron Sights'
            run = Path(folder)/'run'
            (home/'Data/Saves').mkdir(parents=True)
            (home/'midas.ini').write_text('[input]\nrumble=0\n')
            (home/'Data/Saves/slot.sav').write_bytes(b'save')
            # Act
            lab.prepare_run(run, home, refresh=False)
            (run/'Data/Saves/slot.sav').write_bytes(b'changed in the lab')
            # Assert: the player's own files are untouched.
            self.assertEqual((home/'midas.ini').read_text(), '[input]\nrumble=0\n')
            self.assertEqual((home/'Data/Saves/slot.sav').read_bytes(), b'save')
            self.assertTrue((run/'midas.ini').is_file())

    def test_a_second_run_keeps_the_labs_copy(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            home = Path(folder)/'Iron Sights'
            run = Path(folder)/'run'
            home.mkdir()
            (home/'midas.ini').write_text('[input]\n')
            lab.prepare_run(run, home, refresh=False)
            (run/'midas.ini').write_text((run/'midas.ini').read_text()+'mouse_sens_x=2\n')
            # Act
            lab.prepare_run(run, home, refresh=False)
            # Assert
            self.assertIn('mouse_sens_x=2', (run/'midas.ini').read_text())

    def test_settings_copy_sets_lab_keys(self):
        # Arrange
        text = '[display]\nrender_thread=1\nvsync=1\n[input]\nrumble=0\np1_view=kbm\n'
        # Act
        out = lab.lab_settings(text)
        # Assert
        self.assertIn('render_thread=0', out)
        self.assertNotIn('render_thread=1', out)
        self.assertIn('vsync=1', out)
        self.assertIn('rumble=1', out)
        self.assertIn('p1_view=pad', out)
        self.assertIn('reload_feel=1', out)
        self.assertIn('p1_hybrid=0', out)
        self.assertIn('mouse=0', out)
        self.assertEqual(out.count('[input]'), 1)

    def test_settings_add_missing_sections(self):
        # Act
        out = lab.lab_settings('')
        # Assert
        self.assertIn('[display]\nrender_thread=0', out)
        self.assertIn('[input]', out)

    def test_environment_points_the_game_at_the_lab(self):
        # Arrange
        base = {'PATH': 'p', 'GE_FRAMES': '5'}
        # Act
        env = lab.lab_environment(base, Path('rom.z64'), Path('run'))
        # Assert
        self.assertEqual(env['PATH'], 'p')
        self.assertNotIn('GE_FRAMES', env)
        self.assertEqual(env['GE_RUMBLE_LAB'], '1')
        self.assertEqual(env['GE_DATA_ROOT'], str(Path('run').resolve()))
        self.assertEqual(env['GE_ROM'], 'rom.z64')


class SelftestTests(unittest.TestCase):
    def test_selftest_runs_hidden_in_play_and_silent(self):
        # Act
        env = lab.selftest_environment({'PATH': 'p'}, Path('rom.z64'), Path('st'))
        # Assert
        self.assertEqual(env['GE_RUMBLE_LAB'], '1')
        self.assertEqual(env['GE_RUMBLE_LAB_SELFTEST'], '1')
        self.assertEqual(env['GE_WINDOW_HIDDEN'], '1')
        self.assertEqual(env['SDL_AUDIODRIVER'], 'dummy')
        self.assertIn('GE_STAGE', env)

    def test_selftest_settings_mute_the_music(self):
        # Act
        out = lab.selftest_settings()
        # Assert
        self.assertIn('music_volume=0', out)
        self.assertIn('render_thread=0', out)

    def test_selftest_verdict_reads_the_log(self):
        # Assert
        self.assertEqual(lab.selftest_verdict('x\nge: rumble-lab: selftest PASS\n'), 'PASS')
        self.assertEqual(lab.selftest_verdict('ge: rumble-lab: selftest FAIL\n'), 'FAIL')
        self.assertIsNone(lab.selftest_verdict('nothing'))


if __name__ == '__main__':
    unittest.main()
