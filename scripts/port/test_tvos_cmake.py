"""Configure-only tests for the tvOS toolchain file, cmake/tvos.cmake (TV-001 Task 1).

Each case configures the checkout into a temporary folder, builds nothing, and reads what CMake
generated: the compile flags and the game's output file in build.ninja. The tvOS cases need Xcode's
tvOS SDKs; the macOS case shows a configure without the toolchain file is unchanged. Off macOS
every case is skipped.

    python3 scripts/port/test_tvos_cmake.py
"""
from pathlib import Path
import platform
import re
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
TOOLCHAIN = ROOT / "cmake" / "tvos.cmake"
CONFIGURE_SECONDS = 120
ON_MAC = platform.system() == "Darwin" and shutil.which("cmake") is not None and shutil.which("ninja") is not None
HEADLESS = ("-DCMAKE_BUILD_TYPE=Debug", "-DGE_POINTER_BITS=64", "-DGE_HEADLESS=ON")


def configure(folder: Path, *arguments: str) -> subprocess.CompletedProcess:
    """Configures the checkout into FOLDER with ARGUMENTS; returns the finished process."""
    return subprocess.run(["cmake", "-S", str(ROOT), "-B", str(folder), "-G", "Ninja", *arguments],
                          capture_output=True, text=True, timeout=CONFIGURE_SECONDS)


def game_flags(folder: Path) -> str:
    """The first C compile's FLAGS line in FOLDER's build.ninja."""
    match = re.search(r"^\s*FLAGS = (.*)$", (folder / "build.ninja").read_text(), re.MULTILINE)
    if match is None:
        raise AssertionError(f"no FLAGS line in {folder / 'build.ninja'}")
    return match.group(1)


def sysroot(flags: str) -> str:
    match = re.search(r"-isysroot (\S+)", flags)
    if match is None:
        raise AssertionError(f"no -isysroot in: {flags}")
    return match.group(1)


def game_file(folder: Path) -> str:
    """The game's linked file, relative to FOLDER, as build.ninja names it."""
    match = re.search(r"^\s*TARGET_FILE = (\S*IronSights\S*)$", (folder / "build.ninja").read_text(),
                      re.MULTILINE)
    if match is None:
        raise AssertionError(f"no game TARGET_FILE in {folder / 'build.ninja'}")
    return match.group(1)


@unittest.skipUnless(ON_MAC, "not macOS, or no cmake and ninja")
class TvosToolchain(unittest.TestCase):
    def setUp(self):
        self.folder = Path(tempfile.mkdtemp(prefix="midas-tvos-cmake-"))
        self.addCleanup(shutil.rmtree, self.folder, ignore_errors=True)

    def configured(self, *arguments: str) -> Path:
        done = configure(self.folder, *arguments)
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)
        return self.folder

    def test_the_default_is_the_simulator_at_tvos_17_without_a_bundle(self):
        # Arrange / Act
        folder = self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", *HEADLESS)
        flags = game_flags(folder)
        # Assert
        self.assertIn("AppleTVSimulator.platform", sysroot(flags))
        self.assertIn("-mtvos-simulator-version-min=17.0", flags)
        self.assertEqual(game_file(folder), "IronSights")

    def test_the_device_sdk_builds_for_the_apple_tv_at_tvos_17(self):
        # Arrange / Act
        folder = self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DGE_TVOS_SDK=appletvos", *HEADLESS)
        flags = game_flags(folder)
        # Assert
        self.assertIn("AppleTVOS.platform", sysroot(flags))
        self.assertIn("-mtvos-version-min=17.0", flags)
        self.assertEqual(game_file(folder), "IronSights")

    def test_another_sdk_name_is_refused(self):
        # Arrange / Act
        done = configure(self.folder, f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DGE_TVOS_SDK=macosx", *HEADLESS)
        # Assert
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("GE_TVOS_SDK", done.stderr)

    def test_the_video_build_is_refused_until_tv_002(self):
        # Arrange / Act
        done = configure(self.folder, f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DCMAKE_BUILD_TYPE=Debug",
                         "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON")
        # Assert
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("TV-002", done.stderr)

    def test_a_configure_without_the_toolchain_file_is_still_macos_11(self):
        # Arrange / Act
        folder = self.configured(*HEADLESS)
        flags = game_flags(folder)
        # Assert
        # CMake 3 names the macOS SDK; CMake 4 names none and leaves the compiler's default, macOS.
        maybe_sysroot = re.search(r"-isysroot (\S+)", flags)
        if maybe_sysroot is not None:
            self.assertIn("MacOSX.platform", maybe_sysroot.group(1))
        self.assertNotIn("AppleTV", flags)
        self.assertIn("-mmacosx-version-min=11.0", flags)
        self.assertEqual(game_file(folder), "IronSights")


if __name__ == "__main__":
    unittest.main()
