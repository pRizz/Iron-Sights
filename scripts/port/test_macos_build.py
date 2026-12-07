"""ROM-free tests for the macOS release build's arguments and its pins (MAC-004 Task 1)."""
import contextlib
import importlib.util
import io
from pathlib import Path
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("macos_build", HERE / "macos_build.py")
macos_build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(macos_build)

SOURCE, BUILD, PREFIX, OUTPUT = (Path("/" + name) for name in ("SOURCE", "BUILD", "PREFIX", "OUTPUT"))


def strings(arguments):
    """Return the arguments as run() hands them to the process."""
    return [str(argument) for argument in arguments]


class DeploymentTarget(unittest.TestCase):
    def test_the_target_is_read_from_cmakelists(self):
        # Arrange / Act
        target = macos_build.deployment_target()
        # Assert
        self.assertEqual(target, "26.0")

    def test_a_cmakelists_without_the_line_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            cmakelists = Path(folder) / "CMakeLists.txt"
            cmakelists.write_text("project(x C)\n")
            # Act / Assert
            with self.assertRaises(ValueError):
                macos_build.deployment_target(cmakelists)


class SdlArguments(unittest.TestCase):
    def test_sdl_is_a_shared_arm64_library_at_the_target(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "26.0"))
        # Assert
        for expected in ("-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=26.0",
                         "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF", "-DSDL_TESTS=OFF"):
            self.assertIn(expected, arguments)

    def test_sdl_install_name_is_the_absolute_prefix(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "26.0"))
        # Assert
        self.assertIn("-DCMAKE_INSTALL_NAME_DIR=/PREFIX/lib", arguments)

    def test_sdl_source_paths_are_mapped(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "26.0"))
        # Assert
        self.assertIn("-DCMAKE_C_FLAGS=-ffile-prefix-map=/SOURCE/=", arguments)


class GameArguments(unittest.TestCase):
    def test_the_game_is_a_64_bit_video_release_tree_without_asset_copies(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "26.0"))
        # Assert
        for expected in ("-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", "-DGE_ROMDATA_FALLBACK=OFF",
                         "-DSDL2_MACOS_ROOT=/PREFIX", "-DCMAKE_OSX_DEPLOYMENT_TARGET=26.0"):
            self.assertIn(expected, arguments)

    def test_the_game_is_never_a_test_build(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "26.0"))
        # Assert
        self.assertFalse([a for a in arguments if any(name in a for name in (
            "GE_COMPARE", "GE_SANITIZE", "GE_HEADLESS", "GE_POSE_LAB", "GE_LP64_ORACLE"))])

    def test_the_game_source_paths_are_mapped_for_c_and_cxx(self):
        # Arrange
        flag = f"-ffile-prefix-map={macos_build.ROOT}/="
        # Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "26.0"))
        # Assert
        self.assertIn("-DCMAKE_C_FLAGS=" + flag, arguments)
        self.assertIn("-DCMAKE_CXX_FLAGS=" + flag, arguments)


class Pins(unittest.TestCase):
    def test_sdl_is_the_version_the_macos_checks_ran_with(self):
        # Arrange / Act / Assert
        self.assertEqual(macos_build.SDL_VERSION, "2.32.10")
        self.assertIn(macos_build.SDL_VERSION, macos_build.SDL_URL)

    def test_a_changed_archive_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder, \
                mock.patch.object(macos_build, "download", wraps=macos_build.download), \
                mock.patch("linux_build.fetch", return_value=b"not the archive"):
            # Act / Assert
            with self.assertRaises(ValueError):
                macos_build.download(macos_build.SDL_URL, macos_build.SDL_SHA256, Path(folder) / "sdl.tar.gz")


class CommandLine(unittest.TestCase):
    def test_an_unknown_option_is_refused(self):
        # Arrange
        with contextlib.redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as caught:
            # Act
            macos_build.main(["--bogus"])
        # Assert
        self.assertEqual(caught.exception.code, 2)


if __name__ == "__main__":
    unittest.main()
