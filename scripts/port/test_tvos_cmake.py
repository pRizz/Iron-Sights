"""Configure-only tests for the tvOS toolchain file, cmake/tvos.cmake (TV-001 Task 1), and the
tvOS video build's configuration (TV-002 Task 2).

Each case configures the checkout into a temporary folder, builds nothing, and reads what CMake
generated: the compile flags and the game's output file in build.ninja. The tvOS cases need Xcode's
tvOS SDKs; the macOS case shows a configure without the toolchain file is unchanged. Off macOS
every case is skipped.

    python3 scripts/port/test_tvos_cmake.py
"""
from pathlib import Path
import platform
import plistlib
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


def game_defines(folder: Path) -> str:
    """The first C compile's DEFINES line in FOLDER's build.ninja."""
    match = re.search(r"^\s*DEFINES = (.*)$", (folder / "build.ninja").read_text(), re.MULTILINE)
    if match is None:
        raise AssertionError(f"no DEFINES line in {folder / 'build.ninja'}")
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

    def fake_sdl(self) -> Path:
        """A prefix shaped like tvos_build.py's, holding empty files: enough to configure."""
        prefix = Path(tempfile.mkdtemp(prefix="midas-tvos-sdl-"))
        self.addCleanup(shutil.rmtree, prefix, ignore_errors=True)
        (prefix / "include" / "SDL3").mkdir(parents=True)
        (prefix / "lib").mkdir()
        (prefix / "lib" / "libSDL3.a").write_bytes(b"")
        return prefix

    def test_the_video_build_without_its_sdl_is_refused_naming_the_tool(self):
        # Arrange
        empty = Path(tempfile.mkdtemp(prefix="midas-tvos-nosdl-"))
        self.addCleanup(shutil.rmtree, empty, ignore_errors=True)
        # Act
        done = configure(self.folder, f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DCMAKE_BUILD_TYPE=Debug",
                         "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", f"-DSDL3_TVOS_ROOT={empty}")
        # Assert
        self.assertNotEqual(done.returncode, 0)
        # CMake wraps its messages, so the words are compared without the line breaks.
        self.assertIn("tvos_build.py sdl --sdk appletvsimulator", " ".join(done.stderr.split()))

    def test_the_video_build_links_sdl3_static_with_uikit_and_no_appkit_panel(self):
        # Arrange
        prefix = self.fake_sdl()
        # Act
        folder = self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DCMAKE_BUILD_TYPE=Debug",
                                 "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", f"-DSDL3_TVOS_ROOT={prefix}")
        ninja = (folder / "build.ninja").read_text()
        # Assert
        self.assertIn(f"{prefix}/lib/libSDL3.a", ninja)
        self.assertNotIn("libSDL2", ninja)
        self.assertNotIn("SDL3main", ninja)
        self.assertIn("-framework UIKit", ninja)
        self.assertIn("-framework OpenGLES", ninja)
        self.assertNotIn("libSDL3.dylib", ninja)
        self.assertNotIn("port_macos_panel.c", ninja)

    def video_tree(self, *arguments: str) -> Path:
        return self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DCMAKE_BUILD_TYPE=Debug",
                               "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", f"-DSDL3_TVOS_ROOT={self.fake_sdl()}",
                               *arguments)

    def test_the_video_build_embeds_its_info_plist_for_a_bare_run(self):
        # Arrange / Act
        folder = self.video_tree()
        info = plistlib.loads((folder / "tvos" / "Info.plist").read_bytes())
        ninja = (folder / "build.ninja").read_text()
        # Assert
        self.assertEqual(info["MinimumOSVersion"], "17.0")
        self.assertEqual(info["CFBundleIdentifier"], "io.github.prizz.iron-sights")
        self.assertEqual(info["CFBundleExecutable"], "IronSights")
        self.assertEqual(info["CFBundleSupportedPlatforms"], ["AppleTVSimulator"])
        self.assertEqual(info["UIDeviceFamily"], [3])
        self.assertTrue(info["UIApplicationSupportsIndirectInputEvents"])
        scenes = info["UIApplicationSceneManifest"]["UISceneConfigurations"]["UIWindowSceneSessionRoleApplication"]
        self.assertEqual([scene["UISceneDelegateClassName"] for scene in scenes], ["SDLUIKitSceneDelegate"])
        # CMake spells LINKER:-sectcreate,... as one -Xlinker for each word.
        embedded = re.search(r"-Xlinker -sectcreate -Xlinker __TEXT -Xlinker __info_plist -Xlinker (\S+)", ninja)
        self.assertIsNotNone(embedded)
        self.assertEqual(Path(embedded.group(1)).resolve(), (folder / "tvos" / "Info.plist").resolve())
        self.assertIn("port/src/port_tvos.m", ninja)

    def test_a_bare_run_takes_sdls_delegate_without_scenes(self):
        # Arrange: UPS-004 (FORK-148). SDL3 starts the game's main when a scene connects, and the
        # bare executable a tool spawns in the simulator is given none, so port_tvos.m's category
        # gives SDL_RunApp no scene delegate's name for a process whose bundle is no .app. The
        # embedded Info.plist above has the scene manifest either way, so it cannot be the test.
        source = (ROOT / "port" / "src" / "port_tvos.m").read_text()
        # Act
        category = re.search(r"@implementation SDLUIKitSceneDelegate \(IronSightsBareRun\)(.*?)@end", source, re.S)
        # Assert
        self.assertIsNotNone(category)
        self.assertIn("+ (NSString *)getSceneDelegateClassName", category.group(1))
        self.assertRegex(category.group(1), r'hasSuffix:@"\.app"\]\) \{\s*return nil;')
        self.assertIn('return @"SDLUIKitSceneDelegate";', category.group(1))

    def test_the_bundle_identifier_and_platform_follow_the_configuration(self):
        # Arrange / Act
        folder = self.video_tree("-DGE_TVOS_SDK=appletvos", "-DGE_TVOS_BUNDLE_ID=org.example.sights")
        info = plistlib.loads((folder / "tvos" / "Info.plist").read_bytes())
        # Assert
        self.assertEqual(info["CFBundleIdentifier"], "org.example.sights")
        self.assertEqual(info["CFBundleSupportedPlatforms"], ["AppleTVOS"])

    def test_the_headless_build_has_no_app_parts(self):
        # Arrange / Act
        folder = self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", *HEADLESS)
        ninja = (folder / "build.ninja").read_text()
        # Assert
        self.assertNotIn("__info_plist", ninja)
        self.assertNotIn("port_tvos.m", ninja)

    def test_every_tvos_tree_defines_ge_tvos(self):
        # Arrange / Act
        folder = self.configured(f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", *HEADLESS)
        # Assert
        self.assertIn("-DGE_TVOS=1", game_defines(folder))

    def test_a_macos_tree_does_not_define_ge_tvos(self):
        # Arrange / Act
        folder = self.configured(*HEADLESS)
        # Assert
        self.assertNotIn("GE_TVOS", game_defines(folder))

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

    def test_a_macos_video_tree_takes_retroachievements(self):
        # Arrange / Act (RA-MAC: the client is built for a Mac)
        done = configure(self.folder, "-DCMAKE_BUILD_TYPE=Debug", "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON",
                         "-DGE_RETROACHIEVEMENTS=ON")
        # Assert
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_a_tvos_video_tree_takes_retroachievements(self):
        # Arrange / Act (RA-TV: the Apple TV's request code can POST, so the client is built for it)
        done = configure(self.folder, f"-DCMAKE_TOOLCHAIN_FILE={TOOLCHAIN}", "-DCMAKE_BUILD_TYPE=Debug",
                         "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON", f"-DSDL3_TVOS_ROOT={self.fake_sdl()}",
                         "-DGE_RETROACHIEVEMENTS=ON")
        # Assert
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr)

    def test_a_comparison_tree_still_refuses_retroachievements(self):
        # Arrange / Act (the refusal that was the Apple TV's too is still there for the rest)
        done = configure(self.folder, "-DCMAKE_BUILD_TYPE=Debug", "-DGE_POINTER_BITS=64", "-DGE_VIDEO=ON",
                         "-DGE_COMPARE=ON", "-DGE_RETROACHIEVEMENTS=ON")
        # Assert
        self.assertNotEqual(done.returncode, 0)
        self.assertIn("never a comparison build", " ".join(done.stderr.split()))


if __name__ == "__main__":
    unittest.main()
