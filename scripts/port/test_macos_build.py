"""ROM-free tests for the macOS release build's arguments and its pins (MAC-004 Task 1, MAC-005 Task 1)."""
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
        # Assert: the oldest macOS an Apple Silicon Mac runs (MAC-006 decision 1)
        self.assertEqual(target, "11.0")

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
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "11.0"))
        # Assert
        for expected in ("-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0",
                         "-DSDL_SHARED=ON", "-DSDL_STATIC=OFF", "-DSDL_TESTS=OFF",
                         "-DSDL_TEST_LIBRARY=OFF", "-DSDL_EXAMPLES=OFF"):
            self.assertIn(expected, arguments)

    def test_sdl_fails_on_an_unguarded_call_newer_than_the_target(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "11.0"))
        # Assert
        for language in ("C", "OBJC"):
            flags = next(a for a in arguments if a.startswith(f"-DCMAKE_{language}_FLAGS="))
            self.assertIn("-Werror=unguarded-availability", flags.split())

    def test_sdl_install_name_is_the_absolute_prefix(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "11.0"))
        # Assert
        self.assertIn("-DCMAKE_INSTALL_NAME_DIR=/PREFIX/lib", arguments)

    def test_sdl_source_paths_are_mapped(self):
        # Arrange / Act
        arguments = strings(macos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, "11.0"))
        # Assert
        self.assertIn("-DCMAKE_C_FLAGS=-ffile-prefix-map=/SOURCE/= " + macos_build.AVAILABILITY, arguments)


class GameArguments(unittest.TestCase):
    def test_the_game_is_a_64_bit_video_release_tree_without_asset_copies(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "11.0"))
        # Assert
        for expected in ("-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", "-DGE_ROMDATA_FALLBACK=OFF",
                         "-DGE_RETROACHIEVEMENTS=ON",  # RA-005 (FORK-136): the release has the client
                         "-DGE_MAC_UPDATER=ON",  # UPD-008 (FORK-095): and the in-game updater
                         "-DSDL3_MACOS_ROOT=/PREFIX", "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"):
            self.assertIn(expected, arguments)

    def test_the_game_is_never_a_test_build(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "11.0"))
        # Assert
        self.assertFalse([a for a in arguments if any(name in a for name in (
            "GE_COMPARE", "GE_SANITIZE", "GE_HEADLESS", "GE_POSE_LAB", "GE_RUMBLE_LAB",
            "GE_LP64_ORACLE", "GE_RA_TEST", "GE_RA_STUDY", "GE_UPDATE_TEST"))])

    def test_the_game_macro_paths_are_mapped_for_c_and_cxx(self):
        # Arrange
        flag = f"-fmacro-prefix-map={macos_build.ROOT}/="
        # Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "11.0"))
        # Assert
        self.assertIn("-DCMAKE_C_FLAGS=" + flag, arguments)
        self.assertIn("-DCMAKE_CXX_FLAGS=" + flag, arguments)

    def test_the_game_debug_paths_stay_absolute_for_source_context(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "11.0"))
        # Assert
        self.assertFalse([a for a in arguments if "-ffile-prefix-map" in a])


class SentryArguments(unittest.TestCase):
    def test_the_sdk_is_the_shared_native_backend_at_the_target(self):
        # Arrange / Act
        arguments = strings(macos_build.sentry_configure_args(SOURCE, BUILD, "11.0"))
        # Assert
        for expected in ("-DSENTRY_BACKEND=native", "-DSENTRY_BUILD_SHARED_LIBS=ON",
                         "-DSENTRY_LINK_CURL=OFF", "-DSENTRY_BUILD_TESTS=OFF",
                         "-DSENTRY_BUILD_EXAMPLES=OFF", "-DCMAKE_OSX_ARCHITECTURES=arm64",
                         "-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0"):
            self.assertIn(expected, arguments)

    def test_the_sdk_fails_on_an_unguarded_call_newer_than_the_target(self):
        # Arrange / Act
        arguments = strings(macos_build.sentry_configure_args(SOURCE, BUILD, "11.0"))
        # Assert
        for language in ("C", "CXX"):
            flags = next(a for a in arguments if a.startswith(f"-DCMAKE_{language}_FLAGS="))
            self.assertIn("-Werror=unguarded-availability", flags.split())

    def test_the_sdk_carries_no_linux_run_path(self):
        # Arrange / Act
        arguments = strings(macos_build.sentry_configure_args(SOURCE, BUILD, "11.0"))
        # Assert
        self.assertFalse([a for a in arguments if "$ORIGIN" in a or "RPATH" in a])

    def test_the_sdk_maps_only_macro_paths(self):
        # Arrange / Act
        arguments = strings(macos_build.sentry_configure_args(SOURCE, BUILD, "11.0"))
        # Assert
        self.assertIn("-DCMAKE_C_FLAGS=-fmacro-prefix-map=/SOURCE/= " + macos_build.AVAILABILITY, arguments)
        self.assertFalse([a for a in arguments if "-ffile-prefix-map" in a])

    def test_the_game_is_configured_against_the_sdk_header(self):
        # Arrange / Act
        arguments = strings(macos_build.game_configure_args(OUTPUT, PREFIX, "11.0"))
        # Assert
        self.assertIn("-DMIDAS_SENTRY_INCLUDE_DIR=/OUTPUT/include", arguments)


class SentryInstallName(unittest.TestCase):
    def test_the_bundle_name_is_accepted(self):
        # Arrange
        listing = "libsentry.dylib:\n\t@executable_path/../Frameworks/libsentry.dylib (compatibility version 0.0.0)\n"
        # Act / Assert
        self.assertEqual(macos_build.install_name(listing), macos_build.SENTRY_INSTALL_NAME)

    def test_an_rpath_name_is_refused(self):
        # Arrange
        listing = "libsentry.dylib:\n\t@rpath/libsentry.dylib (compatibility version 0.0.0)\n"
        # Act / Assert
        with self.assertRaises(ValueError):
            macos_build.install_name(listing)


class SentryRecord(unittest.TestCase):
    def test_the_record_names_the_pinned_sdk_and_its_files(self):
        # Arrange
        digests = {name: "0" * 64 for name in macos_build.SENTRY_FILES}
        # Act
        fields = macos_build.sentry_record(digests)
        # Assert
        self.assertEqual(fields["sentry_version"], macos_build.CONFIG["sdk_version"])
        self.assertEqual(fields["sentry_commit"], macos_build.CONFIG["sdk_commit"])
        self.assertEqual(fields["sentry_backend"], "native")
        self.assertEqual(set(fields["sentry_sha256"]), {"libsentry.dylib", "sentry-crash"})


class Pins(unittest.TestCase):
    def test_sdl_is_the_version_upstream_pins(self):
        # Arrange / Act / Assert (FORK-148, UPS-004: 3.4.18, the archive the Linux build pins too)
        import linux_build
        self.assertEqual(macos_build.SDL_VERSION, "3.4.18")
        self.assertEqual((macos_build.SDL_VERSION, macos_build.SDL_SHA256),
                         (linux_build.SDL_VERSION, linux_build.SDL_SHA256))
        self.assertIn(f"SDL3-{macos_build.SDL_VERSION}.tar.gz", macos_build.SDL_URL)
        self.assertEqual(macos_build.SDL_LIBRARY, "libSDL3.0.dylib")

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

    def test_sdl_only_builds_the_library_and_no_game(self):
        # Arrange (UPS-004: what a development tree needs, since no tree takes Homebrew's SDL)
        with mock.patch.object(macos_build.sys, "platform", "darwin"), \
                mock.patch.object(macos_build, "sdl", return_value=(Path("/S"), Path("/P"))) as sdl, \
                mock.patch.object(macos_build, "build") as build, \
                contextlib.redirect_stdout(io.StringIO()) as out:
            # Act
            macos_build.main(["--sdl-only", "--work", "/W"])
        # Assert
        self.assertEqual(sdl.call_count, 1)
        build.assert_not_called()
        self.assertEqual(out.getvalue().strip(), str(Path("/P")))


if __name__ == "__main__":
    unittest.main()
