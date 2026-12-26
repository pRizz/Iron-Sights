"""ROM-free tests for worktree_build.py (FORK-102): option mirroring, when a
tree is configured or built from clean, the container line and the install
plan. No Docker or game is run."""
import importlib.util
from pathlib import Path
import subprocess
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location('worktree_build', HERE/'worktree_build.py')
wb = importlib.util.module_from_spec(spec)
spec.loader.exec_module(wb)

MAIN_CACHE = """# This is the CMakeCache file.
//Choose the type of build
CMAKE_BUILD_TYPE:STRING=Debug
CMAKE_TOOLCHAIN_FILE:FILEPATH=/home/dev/project/cmake/mingw-i686.cmake
CMAKE_C_COMPILER:FILEPATH=/usr/bin/i686-w64-mingw32-gcc
GE_VIDEO:BOOL=ON
GE_ROMDATA_FALLBACK:BOOL=OFF
SDL2_MINGW_ROOT:PATH=/home/dev/sdl2-mingw/SDL2-2.30.11/i686-w64-mingw32
MIDAS_SENTRY_INCLUDE_DIR:PATH=/home/dev/project/build_win/sentry-runtime/include
MIDAS_SENTRY_DSN:STRING=
CMAKE_HOME_DIRECTORY:INTERNAL=/home/dev/project
"""


class OptionTests(unittest.TestCase):
    def test_the_main_trees_options_are_mirrored_with_its_paths_moved_to_the_mount(self):
        # Act
        options = wb.mirrored_options(wb.parse_cache(MAIN_CACHE))
        # Assert
        self.assertEqual(options['MIDAS_SENTRY_INCLUDE_DIR'], '/home/dev/main-build/sentry-runtime/include')
        self.assertEqual(options['CMAKE_TOOLCHAIN_FILE'], '/home/dev/project/cmake/mingw-i686.cmake')
        self.assertEqual(options['GE_ROMDATA_FALLBACK'], 'OFF')
        self.assertEqual(options['MIDAS_SENTRY_DSN'], '')
        self.assertNotIn('CMAKE_C_COMPILER', options)
        self.assertNotIn('CMAKE_HOME_DIRECTORY', options)

    def test_a_tree_is_configured_when_it_has_no_cache_or_other_values(self):
        options = wb.mirrored_options(wb.parse_cache(MAIN_CACHE))
        self.assertTrue(wb.needs_configure(options, None))
        self.assertFalse(wb.needs_configure(options, dict(options, CMAKE_C_COMPILER='x')))
        self.assertTrue(wb.needs_configure(options, dict(options, MIDAS_SENTRY_INCLUDE_DIR='')))

    def test_an_optional_switch_is_as_the_releases_have_it_unless_this_build_names_it(self):
        options = wb.mirrored_options(wb.parse_cache(MAIN_CACHE))
        plain = wb.with_defines(options, [])
        asked = wb.with_defines(options, ['GE_RA_TEST=ON'])
        without = wb.with_defines(options, ['GE_RETROACHIEVEMENTS=OFF'])
        # RA-005: the releases have the client, and neither the test nor the study switch
        self.assertEqual((plain['GE_RETROACHIEVEMENTS'], plain['GE_RA_TEST'], plain['GE_RA_STUDY']),
                         ('ON', 'OFF', 'OFF'))
        self.assertEqual((asked['GE_RETROACHIEVEMENTS'], asked['GE_RA_TEST'], asked['GE_RA_STUDY']),
                         ('ON', 'ON', 'OFF'))
        self.assertEqual([without[name] for name in wb.OPTIONAL], ['OFF'] * len(wb.OPTIONAL))
        self.assertEqual({key: asked[key] for key in options}, options)
        # the build after one that named a switch configures again, back to the releases' values
        self.assertTrue(wb.needs_configure(plain, dict(asked)))
        self.assertFalse(wb.needs_configure(plain, dict(plain)))
        for bad in ('GE_VIDEO=OFF', 'GE_RETROACHIEVEMENTS', 'GE_RETROACHIEVEMENTS='):
            with self.assertRaises(ValueError):
                wb.with_defines(options, [bad])

    def test_a_tree_built_from_another_or_an_unrecorded_checkout_is_built_from_clean(self):
        root = Path('C:/repo/.claude/worktrees/a')
        self.assertFalse(wb.needs_clean(False, None, root))
        self.assertFalse(wb.needs_clean(True, str(root), root))
        self.assertTrue(wb.needs_clean(True, None, root))
        self.assertTrue(wb.needs_clean(True, 'C:/repo', root))

    def test_the_container_line_quotes_values_and_cleans_only_when_asked(self):
        # Act
        line = wb.container_command({'CMAKE_C_FLAGS': '-O1 -g', 'GE_VIDEO': 'ON'}, True, False)
        quiet = wb.container_command({}, False, True)
        # Assert
        self.assertIn("'-DCMAKE_C_FLAGS=-O1 -g' -DGE_VIDEO=ON", line)
        self.assertNotIn('--clean-first', line)
        self.assertNotIn('cmake -S', quiet)
        self.assertIn('--clean-first', quiet)
        self.assertTrue(quiet.endswith('> build_win/build.log 2>&1'))

    def test_docker_mounts_the_main_tree_read_only_and_passes_the_identity(self):
        args = wb.docker_args(Path('C:/w'), Path('C:/m/build_win'), {'MIDAS_HOST_DIRTY': '0'}, 'true')
        self.assertIn('C:/m/build_win:/home/dev/main-build:ro', args)
        self.assertIn('MIDAS_HOST_DIRTY=0', args)
        self.assertNotIn('C:/m/build_win:/home/dev/main-build:ro', wb.docker_args(Path('C:/w'), None, {}, 'true'))


class CheckoutTests(unittest.TestCase):
    def test_a_linked_worktree_finds_its_main_checkout_and_reads_its_identity(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            main = Path(folder)/'main'
            main.mkdir()
            run = lambda *args: subprocess.run(['git', '-C', str(main), *args], check=True, capture_output=True)
            run('init', '--initial-branch=main')
            run('config', 'user.name', 'Worktree test')
            run('config', 'user.email', 'test@example.invalid')
            (main/'a.c').write_text('int a;\n')
            run('add', 'a.c')
            run('-c', 'core.hooksPath=/dev/null', 'commit', '-m', 'fixture')
            run('worktree', 'add', '-b', 'side', str(Path(folder)/'side'))
            side = Path(folder)/'side'
            # Act
            identity = wb.host_identity(side)
            # Assert
            self.assertEqual(wb.main_checkout(side).resolve(), main.resolve())
            self.assertEqual(wb.main_checkout(main).resolve(), main.resolve())
            self.assertEqual(identity['MIDAS_HOST_BRANCH'], 'side')
            self.assertEqual(identity['MIDAS_HOST_BUILD_NUMBER'], '1')
            self.assertEqual(identity['MIDAS_HOST_DIRTY'], '0')
            (side/'a.c').write_text('changed\n')
            self.assertEqual(wb.host_identity(side)['MIDAS_HOST_DIRTY'], '1')


class InstallTests(unittest.TestCase):
    def test_only_built_files_that_differ_are_installed_and_player_files_are_never_touched(self):
        with tempfile.TemporaryDirectory() as folder:
            # Arrange
            source, destination = Path(folder)/'tree', Path(folder)/'main'
            for name, data in (('IronSights.exe', b'new'), ('SDL2.dll', b'same'), ('Data/shaders_base.txt', b'x')):
                (source/name).parent.mkdir(parents=True, exist_ok=True)
                (source/name).write_bytes(data)
            (source/'midas.ini').write_bytes(b'tree settings')
            destination.mkdir()
            (destination/'IronSights.exe').write_bytes(b'old')
            (destination/'SDL2.dll').write_bytes(b'same')
            (destination/'midas.ini').write_bytes(b'player settings')
            # Act
            plan = wb.install_plan(source, destination)
            wb.install(source, destination, plan)
            # Assert
            self.assertEqual(plan, ['IronSights.exe', 'Data/shaders_base.txt'])
            self.assertEqual((destination/'IronSights.exe').read_bytes(), b'new')
            self.assertEqual((destination/'midas.ini').read_bytes(), b'player settings')
            self.assertEqual(wb.install_plan(source, destination), [])


if __name__ == '__main__':
    unittest.main()
