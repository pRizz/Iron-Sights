"""ROM-free tests for macos_platform_strict_cases.py: how the weapon icon cases name the cache,
and judge a background preparation, on fake text (no game is
started)."""
import importlib.util
from pathlib import Path
import sys
import unittest
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
spec = importlib.util.spec_from_file_location('macos_platform_strict_cases',
                                              Path(__file__).with_name('macos_platform_strict_cases.py'))
cases = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cases)

PLAYED = ('ge: GE_STAGE direct launch: levelid=33 diff=0\n'
          'ge: icons: background preparation ready\n'
          'ge: frame limit reached: frames=1200 gfxtasks=1190\n')


class CacheVersion(unittest.TestCase):
    def test_the_define_gives_the_version(self):
        # Act
        version = cases.cache_version('#define PORT_ICON_IMAGES 30\n#define PORT_ICON_CACHE_VERSION 9\n')

        # Assert
        self.assertEqual(version, 9)

    def test_a_header_without_it_raises(self):
        # Act and assert
        with self.assertRaises(ValueError):
            cases.cache_version('#define PORT_ICON_IMAGES 30\n')


class CacheName(unittest.TestCase):
    def test_the_name_carries_the_version_and_the_roms_crc(self):
        # Arrange
        rom = b'a stand-in ROM image'

        # Act
        name = cases.cache_name(9, rom)

        # Assert
        self.assertEqual(name, f'weapon-icons-v9-{zlib.crc32(rom):08x}.cache')


class BackgroundProblems(unittest.TestCase):
    def test_a_ready_preparation_by_a_worker_passes(self):
        # Act
        problems = cases.background_problems(0, PLAYED, 1)

        # Assert
        self.assertEqual(problems, [])

    def test_no_worker_fails(self):
        # Arrange
        log = PLAYED + 'ge: icons: Weapon names (native preparation available on Windows and Linux)\n'

        # Act
        problems = cases.background_problems(0, log, 0)

        # Assert
        self.assertEqual(problems, ["no worker was seen; the run said: ['ge: icons: background preparation ready', "
                                    "'ge: icons: Weapon names (native preparation available on Windows and Linux)']"])

    def test_a_preparation_that_never_got_ready_fails(self):
        # Arrange
        log = PLAYED.replace('ge: icons: background preparation ready\n', '')

        # Act
        problems = cases.background_problems(0, log, 1)

        # Assert
        self.assertEqual(problems, ['no line: ge: icons: background preparation ready'])


if __name__ == '__main__':
    unittest.main()
