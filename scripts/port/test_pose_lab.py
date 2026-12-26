"""ROM-free tests for pose_lab.py (FORK-113): the lab tree's options, the
container line, the game's environment and the picture converter. No Docker
or game is run."""
import importlib.util
from pathlib import Path
import struct
import sys
import unittest
import zlib

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
spec = importlib.util.spec_from_file_location('pose_lab', HERE/'pose_lab.py')
lab = importlib.util.module_from_spec(spec)
spec.loader.exec_module(lab)

MAIN_CACHE = {
    'CMAKE_BUILD_TYPE': 'Debug',
    'CMAKE_TOOLCHAIN_FILE': '/home/dev/project/cmake/mingw-i686.cmake',
    'CMAKE_C_COMPILER': '/usr/bin/i686-w64-mingw32-gcc',
    'GE_VIDEO': 'ON',
    'GE_COMPARE': 'OFF',
    'SDL2_MINGW_ROOT': '/home/dev/sdl2-mingw/SDL2-2.30.11/i686-w64-mingw32',
    'MIDAS_SENTRY_INCLUDE_DIR': '/home/dev/project/build_win/sentry-runtime/include',
    'MIDAS_SENTRY_DSN': 'https://key@example.invalid/1',
}


def bmp(width, height, rows):
    """A bottom-up 24-bit BMP whose ROWS are top-down lists of (r, g, b)."""
    stride = (width*3+3) & ~3
    body = b''
    for row in reversed(rows):
        line = b''.join(bytes((b, g, r)) for r, g, b in row)
        body += line+b'\0'*(stride-len(line))
    header = b'BM'+struct.pack('<IHHI', 54+len(body), 0, 0, 54)
    header += struct.pack('<IiiHHIIiiII', 40, width, height, 1, 24, 0, len(body), 0, 0, 0, 0)
    return header+body


class OptionTests(unittest.TestCase):
    def test_the_lab_tree_takes_the_main_trees_options_with_the_lab_on(self):
        # Act
        options = lab.lab_options(MAIN_CACHE)
        # Assert
        self.assertEqual(options['GE_POSE_LAB'], 'ON')
        self.assertEqual(options['GE_VIDEO'], 'ON')
        self.assertEqual(options['CMAKE_BUILD_TYPE'], 'Debug')
        self.assertEqual(options['SDL2_MINGW_ROOT'], MAIN_CACHE['SDL2_MINGW_ROOT'])
        self.assertNotIn('CMAKE_C_COMPILER', options)

    def test_a_lab_never_has_the_retroachievements_client(self):
        # Arrange (RA-005: a main tree may have the client, which CMakeLists.txt refuses a lab)
        cache = dict(MAIN_CACHE, GE_RETROACHIEVEMENTS='ON', GE_RA_STUDY='ON')
        # Act
        options = lab.lab_options(cache)
        # Assert
        self.assertEqual([options[name] for name in ('GE_RETROACHIEVEMENTS', 'GE_RA_TEST', 'GE_RA_STUDY')],
                         ['OFF'] * 3)

    def test_a_lab_never_reports_to_sentry(self):
        # Act
        options = lab.lab_options(MAIN_CACHE)
        # Assert
        self.assertNotIn('MIDAS_SENTRY_DSN', options)
        self.assertNotIn('MIDAS_SENTRY_INCLUDE_DIR', options)

    def test_the_container_builds_only_the_labs_own_tree(self):
        # Act
        configured = lab.container_command({'GE_POSE_LAB': 'ON', 'GE_VIDEO': 'ON'}, True)
        rebuilt = lab.container_command({'GE_POSE_LAB': 'ON'}, False)
        # Assert
        self.assertIn('cmake -S . -B build_win/pose-lab -DGE_POSE_LAB=ON -DGE_VIDEO=ON', configured)
        self.assertIn('cmake --build build_win/pose-lab ', configured)
        self.assertNotIn('cmake -S', rebuilt)
        self.assertNotIn('--build build_win ', configured)
        self.assertTrue(configured.endswith('> build_win/pose-lab/build.log 2>&1'))


class EnvironmentTests(unittest.TestCase):
    def test_a_run_starts_the_lab_silent_without_inherited_game_variables(self):
        # Arrange
        base = {'PATH': 'p', 'GE_HAND_GALLERY': '1', 'GE_FRAMES': '5'}
        # Act
        env = lab.lab_environment(base, Path('rom.z64'), Path('run'))
        # Assert
        self.assertEqual(env['PATH'], 'p')
        self.assertNotIn('GE_HAND_GALLERY', env)
        self.assertNotIn('GE_FRAMES', env)
        self.assertEqual(env['GE_POSE_LAB'], '1')
        self.assertEqual(env['GE_NOINPUT'], '1')
        self.assertEqual(env['SDL_AUDIODRIVER'], 'dummy')
        self.assertEqual(env['GE_POSE_LAB_FILE'], 'pose-lab-export.json')

    def test_the_settings_keep_the_panel_on_the_gl_thread(self):
        # Assert
        self.assertIn('render_thread=0', lab.SETTINGS)
        self.assertIn('fullscreen=window', lab.SETTINGS)
        self.assertIn('music_volume=0', lab.SETTINGS)


class PictureTests(unittest.TestCase):
    def test_a_bmp_becomes_a_png_with_the_same_pixels(self):
        # Arrange: 3 by 2, so each BMP row carries padding
        rows = [[(255, 0, 0), (0, 255, 0), (0, 0, 255)], [(1, 2, 3), (4, 5, 6), (7, 8, 9)]]
        # Act
        png = lab.bmp_to_png(bmp(3, 2, rows))
        # Assert
        self.assertEqual(png[:8], b'\x89PNG\r\n\x1a\n')
        self.assertEqual(struct.unpack('>II', png[16:24]), (3, 2))
        length = struct.unpack('>I', png[33:37])[0]
        raw = zlib.decompress(png[41:41+length])
        expected = b''.join(b'\0'+b''.join(bytes(pixel) for pixel in row) for row in rows)
        self.assertEqual(raw, expected)

    def test_what_is_not_a_24_bit_bmp_is_refused(self):
        # Act, Assert
        with self.assertRaises(ValueError):
            lab.bmp_to_png(b'not a picture')
        with self.assertRaises(ValueError):
            lab.bmp_to_png(bmp(3, 2, [[(0, 0, 0)]*3]*2)[:60])


if __name__ == '__main__':
    unittest.main()
