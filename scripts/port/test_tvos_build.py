"""ROM-free tests for tvos_build.py: SDL2 for tvOS with the scene patch (TV-002 Task 1)."""
import hashlib
import importlib.util
import io
from pathlib import Path
import subprocess
import tarfile
import tempfile
import unittest

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("tvos_build", HERE / "tvos_build.py")
tvos_build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tvos_build)

SOURCE, BUILD, PREFIX = (Path("/" + name) for name in ("SOURCE", "BUILD", "PREFIX"))
PATCHED_FILE = "src/video/uikit/SDL_uikitwindow.m"


def strings(arguments):
    """Return the arguments as run() hands them to the process."""
    return [str(argument) for argument in arguments]


def pinned_archive():
    """The pinned SDL2 archive if a build has fetched it here, else None."""
    for path in tvos_build.archive_candidates(tvos_build.ROOT / "build/tvos/deps"):
        if path.exists() and tvos_build.sha256(path) == tvos_build.SDL_SHA256:
            return path
    return None


def write_archive(path, files):
    """Write a .tar.gz at PATH holding FILES ({name: text}) under SDL2-<version>/."""
    with tarfile.open(path, "w:gz") as stream:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(f"SDL2-{tvos_build.SDL_VERSION}/{name}")
            info.size = len(data)
            stream.addfile(info, io.BytesIO(data))


class Pins(unittest.TestCase):
    def test_sdl_is_the_macos_build_pin(self):
        # Arrange
        macos = importlib.util.module_from_spec(
            importlib.util.spec_from_file_location("macos_build", HERE / "macos_build.py"))
        macos.__spec__.loader.exec_module(macos)
        # Act / Assert
        self.assertEqual((tvos_build.SDL_VERSION, tvos_build.SDL_SHA256),
                         (macos.SDL_VERSION, macos.SDL_SHA256))

    def test_the_target_is_read_from_the_toolchain_file(self):
        # Arrange / Act
        target = tvos_build.deployment_target()
        # Assert: the Apple TV plan's decision 7
        self.assertEqual(target, "17.0")

    def test_a_toolchain_file_without_the_line_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            toolchain = Path(folder) / "tvos.cmake"
            toolchain.write_text("set(CMAKE_SYSTEM_NAME tvOS)\n")
            # Act / Assert
            with self.assertRaises(ValueError):
                tvos_build.deployment_target(toolchain)


class SdlArguments(unittest.TestCase):
    def arguments(self, sdk="appletvsimulator"):
        return strings(tvos_build.sdl_configure_args(SOURCE, BUILD, PREFIX, sdk, "17.0"))

    def test_sdl_is_a_static_tvos_library_at_the_target(self):
        # Arrange / Act
        arguments = self.arguments()
        # Assert
        for expected in ("-DCMAKE_SYSTEM_NAME=tvOS", "-DCMAKE_OSX_SYSROOT=appletvsimulator",
                         "-DCMAKE_OSX_ARCHITECTURES=arm64", "-DCMAKE_OSX_DEPLOYMENT_TARGET=17.0",
                         "-DSDL_STATIC=ON", "-DSDL_SHARED=OFF", "-DSDL_TESTS=OFF",
                         "-DCMAKE_INSTALL_PREFIX=/PREFIX"):
            self.assertIn(expected, arguments)

    def test_the_device_sdk_is_passed_through(self):
        # Arrange / Act
        arguments = self.arguments("appletvos")
        # Assert
        self.assertIn("-DCMAKE_OSX_SYSROOT=appletvos", arguments)

    def test_an_unknown_sdk_is_refused(self):
        # Arrange / Act / Assert
        with self.assertRaises(ValueError):
            self.arguments("iphoneos")

    def test_source_paths_are_mapped_and_availability_is_checked(self):
        # Arrange / Act
        arguments = self.arguments()
        # Assert
        for language in ("C", "OBJC"):
            setting = next(a for a in arguments if a.startswith(f"-DCMAKE_{language}_FLAGS="))
            flags = setting.split("=", 1)[1].split()
            self.assertIn("-ffile-prefix-map=/SOURCE/=", flags)
            self.assertIn("-Werror=unguarded-availability", flags)

    def test_each_sdk_has_its_own_prefix(self):
        # Arrange / Act
        prefixes = {tvos_build.sdl_prefix(Path("/w"), sdk) for sdk in tvos_build.SDKS}
        # Assert
        self.assertEqual(prefixes, {Path("/w/appletvsimulator"), Path("/w/appletvos")})


class Unpack(unittest.TestCase):
    def test_an_archive_with_another_hash_is_refused_before_unpacking(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            archive, destination = Path(folder) / "sdl.tar.gz", Path(folder) / "source"
            write_archive(archive, {"README.txt": "not SDL"})
            # Act / Assert
            with self.assertRaises(ValueError):
                tvos_build.unpack(archive, destination)
            self.assertFalse(destination.exists())

    def test_the_pinned_archive_unpacks_and_takes_the_patch_whole(self):
        # Arrange
        archive = pinned_archive()
        if archive is None:
            self.skipTest("the pinned SDL2 archive has not been fetched here")
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "source"
            # Act
            tvos_build.unpack(archive, source)
            tvos_build.apply_patch(source)
            # Assert
            text = (source / PATCHED_FILE).read_text()
            self.assertIn("uiwindow.windowScene = (UIWindowScene *)scene;", text)
            self.assertIn("apple_tv_tv_002.md", text)


class Patch(unittest.TestCase):
    def test_a_source_the_patch_does_not_fit_is_refused_unchanged(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder)
            target = source / PATCHED_FILE
            target.parent.mkdir(parents=True)
            target.write_text("int nothing_like_the_pinned_file;\n")
            # Act / Assert
            with self.assertRaises(subprocess.CalledProcessError):
                tvos_build.apply_patch(source)
            self.assertEqual(target.read_text(), "int nothing_like_the_pinned_file;\n")
            self.assertEqual(sorted(p.name for p in target.parent.iterdir()), ["SDL_uikitwindow.m"])

    def test_the_patch_names_this_plan_and_one_file(self):
        # Arrange / Act
        text = tvos_build.SCENE_PATCH.read_text()
        # Assert
        self.assertEqual(text.count("+++ "), 1)
        self.assertIn(f"+++ b/{PATCHED_FILE}", text)
        self.assertIn("apple_tv_tv_002.md", text)


class Record(unittest.TestCase):
    def test_a_prefix_is_reused_only_when_its_inputs_match(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            prefix = Path(folder)
            wanted = tvos_build.record("appletvsimulator", "17.0")
            (prefix / "lib").mkdir()
            for name in tvos_build.LIBRARIES:
                (prefix / "lib" / name).write_bytes(b"!<arch>\n")
            # Act
            before = tvos_build.is_current(prefix, wanted)
            tvos_build.write_record(prefix, wanted)
            after = tvos_build.is_current(prefix, wanted)
            other = tvos_build.is_current(prefix, tvos_build.record("appletvos", "17.0"))
            # Assert
            self.assertEqual((before, after, other), (False, True, False))

    def test_the_record_holds_the_archive_and_patch_hashes(self):
        # Arrange / Act
        wanted = tvos_build.record("appletvos", "17.0")
        # Assert
        patch_digest = hashlib.sha256(tvos_build.SCENE_PATCH.read_bytes()).hexdigest()
        self.assertEqual(wanted, {"sdl": tvos_build.SDL_VERSION, "sdl_sha256": tvos_build.SDL_SHA256,
                                  "patch_sha256": patch_digest, "sdk": "appletvos", "target": "17.0"})


if __name__ == "__main__":
    unittest.main()
