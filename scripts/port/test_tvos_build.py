"""ROM-free tests for tvos_build.py: SDL3 for tvOS with the Menu patch (TV-002 Task 1, UPS-004), the app
and its run in the simulator (Task 7), the ROM staged into a copy of the app for a run
(TV-003 Task 2), and the check that the store brings the saves back after a purge (Task 4)."""
import contextlib
import hashlib
import importlib.util
import io
import json
from pathlib import Path
import plistlib
import signal
import subprocess
import tarfile
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("tvos_build", HERE / "tvos_build.py")
tvos_build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tvos_build)

SOURCE, BUILD, PREFIX = (Path("/" + name) for name in ("SOURCE", "BUILD", "PREFIX"))
VIEW_FILE = "src/video/uikit/SDL_uikitview.m"


def strings(arguments):
    """Return the arguments as run() hands them to the process."""
    return [str(argument) for argument in arguments]


def pinned_archive():
    """The pinned SDL3 archive if a build has fetched it here, else None."""
    for path in tvos_build.archive_candidates(tvos_build.ROOT / "build/tvos/deps"):
        if path.exists() and tvos_build.sha256(path) == tvos_build.SDL_SHA256:
            return path
    return None


def write_archive(path, files):
    """Write a .tar.gz at PATH holding FILES ({name: text}) under SDL3-<version>/."""
    with tarfile.open(path, "w:gz") as stream:
        for name, text in files.items():
            data = text.encode()
            info = tarfile.TarInfo(f"SDL3-{tvos_build.SDL_VERSION}/{name}")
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
                         "-DSDL_TEST_LIBRARY=OFF", "-DSDL_EXAMPLES=OFF",
                         "-DCMAKE_INSTALL_PREFIX=/PREFIX"):
            self.assertIn(expected, arguments)

    def test_opengl_es_is_compiled_in_by_the_two_definitions(self):
        # Arrange / Act (UPS-000's T6: SDL3's CMake build leaves it out on tvOS and has no option)
        arguments = self.arguments()
        # Assert
        for language in ("C", "OBJC"):
            setting = next(a for a in arguments if a.startswith(f"-DCMAKE_{language}_FLAGS="))
            flags = setting.split("=", 1)[1].split()
            self.assertIn("-DSDL_VIDEO_OPENGL_ES=1", flags)
            self.assertIn("-DSDL_VIDEO_OPENGL_ES2=1", flags)
        self.assertFalse(any(a.startswith("-DSDL_OPENGLES") for a in arguments))

    def test_there_is_one_library_and_no_main_library(self):
        # Arrange / Act / Assert (SDL3/SDL_main.h supplies the entry point)
        self.assertEqual(tvos_build.LIBRARIES, ("libSDL3.a",))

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

    def test_the_pinned_archive_takes_the_menu_patch_whole(self):
        # Arrange
        archive = pinned_archive()
        if archive is None:
            self.skipTest("the pinned SDL3 archive has not been fetched here")
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "source"
            # Act
            tvos_build.unpack(archive, source)
            tvos_build.apply_patch(source)
            # Assert
            text = (source / VIEW_FILE).read_text()
            self.assertEqual(text.count("SDL_MenuEndsInUIKit(presses)"), 2)
            self.assertIn("SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, false) && SDL_HasMenuPress", text)
            self.assertIn("apple_tv_tv_003.md", text)

    def test_the_pinned_archive_has_scene_support_of_its_own(self):
        # Arrange (UPS-000's T2 and T3: why the window and message box hunks of SDL2's patch are gone)
        archive = pinned_archive()
        if archive is None:
            self.skipTest("the pinned SDL3 archive has not been fetched here")
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "source"
            # Act
            tvos_build.unpack(archive, source)
            # Assert
            for name in ("SDL_uikitwindow.m", "SDL_uikitmessagebox.m"):
                text = (source / "src/video/uikit" / name).read_text()
                self.assertIn("UIKit_GetActiveWindowScene()", text)
                self.assertIn("initWithWindowScene:scene", text)


class Patch(unittest.TestCase):
    def test_a_source_the_patch_does_not_fit_is_refused_unchanged(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder)
            target = source / VIEW_FILE
            target.parent.mkdir(parents=True)
            target.write_text("int nothing_like_the_pinned_file;\n")
            # Act / Assert
            with self.assertRaises(subprocess.CalledProcessError):
                tvos_build.apply_patch(source)
            self.assertEqual(target.read_text(), "int nothing_like_the_pinned_file;\n")
            self.assertEqual(sorted(p.name for p in target.parent.iterdir()), ["SDL_uikitview.m"])

    def test_the_patch_names_its_plan_and_one_file(self):
        # Arrange / Act (UPS-004's decision 10: the Menu hunk alone, written again for SDL3)
        text = tvos_build.MENU_PATCH.read_text()
        # Assert
        self.assertEqual(tvos_build.MENU_PATCH.name, "sdl3-menu.patch")
        self.assertEqual(text.count("+++ "), 1)
        self.assertIn(f"+++ b/{VIEW_FILE}", text)
        self.assertIn("apple_tv_tv_003.md", text)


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
        patch_digest = hashlib.sha256(tvos_build.MENU_PATCH.read_bytes()).hexdigest()
        self.assertEqual(wanted, {"sdl": tvos_build.SDL_VERSION, "sdl_sha256": tvos_build.SDL_SHA256,
                                  "patch_sha256": patch_digest, "defines": tvos_build.GLES_DEFINES,
                                  "sdk": "appletvos", "target": "17.0"})


def write_tree(folder, extra=None):
    """A stand-in video tree in FOLDER: the game, the files beside it and its Info.plist."""
    tree = Path(folder) / "tree"
    for name in tvos_build.BUNDLE_FILES:
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_text(name)
    (tree / "tvos").mkdir()
    (tree / "tvos/Info.plist").write_bytes(plistlib.dumps(
        {"CFBundleIdentifier": "io.github.prizz.iron-sights", "CFBundleExecutable": "IronSights"}))
    for name, data in (extra or {}).items():
        (tree / name).parent.mkdir(parents=True, exist_ok=True)
        (tree / name).write_bytes(data)
    return tree


def fake_steps(calls):
    """A stand-in for run(): records each step, and as actool writes Assets.car and its partial
    Info.plist."""
    def step(*args):
        args = [str(arg) for arg in args]
        calls.append(args[0] if args[0] != "xcrun" else args[1])
        if args[:2] == ["xcrun", "actool"]:
            compiled = Path(args[args.index("--compile") + 1])
            (compiled / "Assets.car").write_bytes(b"car")
            partial = Path(args[args.index("--output-partial-info-plist") + 1])
            partial.write_bytes(plistlib.dumps({"CFBundleIcons": {"CFBundlePrimaryIcon": "App Icon"},
                                                "TVTopShelfImage": {"TVTopShelfPrimaryImage": "Top Shelf"}}))
    return step


class App(unittest.TestCase):
    def make(self, folder, extra=None, bundle_id=None):
        calls = []
        with mock.patch.object(tvos_build, "run", fake_steps(calls)):
            app = tvos_build.app(write_tree(folder, extra), "appletvsimulator", bundle_id, Path(folder) / "app")
        return app, calls

    def test_the_bundle_holds_the_game_its_files_and_the_compiled_catalog(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            # Act
            app, _ = self.make(folder)
            # Assert
            self.assertEqual(tvos_build.bundle_files(app),
                             sorted([*tvos_build.BUNDLE_FILES, "Assets.car", "Info.plist"]))

    def test_the_catalog_is_compiled_then_the_bundle_signed(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            # Act
            _, calls = self.make(folder)
            # Assert
            self.assertEqual(calls, ["actool", "codesign"])

    def test_the_info_plist_takes_the_catalog_keys_and_the_bundle_id_asked_for(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            # Act
            app, _ = self.make(folder, bundle_id="org.example.sights")
            info = plistlib.loads((app / "Info.plist").read_bytes())
            # Assert
            self.assertEqual((info["CFBundleIdentifier"], info["CFBundleExecutable"], "TVTopShelfImage" in info),
                             ("org.example.sights", "IronSights", True))

    def test_the_app_carries_the_trees_build_number(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            extra = {"generated/build-info.json": json.dumps({"build_number": 1137}).encode()}
            # Act
            app, _ = self.make(folder, extra)
            info = plistlib.loads((app / "Info.plist").read_bytes())
            # Assert
            self.assertEqual(info["CFBundleVersion"], "1137")

    def test_a_tree_without_a_build_number_keeps_version_1(self):
        # Arrange: a shallow clone counts 0 commits
        with tempfile.TemporaryDirectory() as folder:
            extra = {"generated/build-info.json": json.dumps({"build_number": 0}).encode()}
            # Act
            app, _ = self.make(folder, extra)
            info = plistlib.loads((app / "Info.plist").read_bytes())
            # Assert
            self.assertEqual(info["CFBundleVersion"], "1")

    def test_a_rom_sized_file_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            extra = {"Data/shaders_base.txt": bytes(tvos_build.ROM_BYTES)}
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "ROM"):
                self.make(folder, extra)

    def test_a_file_with_a_rom_hash_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            data = b"not a rom"
            with mock.patch.object(tvos_build, "rom_hashes", return_value={hashlib.sha1(data).hexdigest()}):
                # Act / Assert
                with self.assertRaisesRegex(ValueError, "ROM"):
                    self.make(folder, {"midas_ini_help.txt": data})

    def test_the_rom_hashes_are_the_three_regions_records(self):
        # Arrange / Act
        hashes = tvos_build.rom_hashes()
        # Assert: the US ROM's, as README.md gives it
        self.assertEqual(len(hashes), 3)
        self.assertIn("abe01e4aeb033b6c0836819f549c791b26cfde83", hashes)


def write_app(folder):
    """A stand-in IronSights.app in FOLDER with its Info.plist and game."""
    app = Path(folder) / "IronSights.app"
    app.mkdir()
    (app / "Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": "io.example.app"}))
    (app / "IronSights").write_text("game")
    return app


class Stage(unittest.TestCase):
    def test_staged_copy_holds_the_rom_and_is_signed(self):
        # Arrange
        calls = []
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            rom.write_bytes(b"rom bytes")
            with mock.patch.object(tvos_build, "run", fake_steps(calls)):
                # Act
                with tvos_build.stage(app, rom, base) as copy:
                    # Assert
                    self.assertEqual((copy / "Data/rom.z64").read_bytes(), b"rom bytes")
                    self.assertEqual((copy / "IronSights").read_text(), "game")
                    self.assertEqual(copy.parent.parent, base)
            self.assertEqual(calls, ["codesign"])
            self.assertFalse((app / "Data/rom.z64").exists())

    def test_staged_copy_removed_after_use(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            rom.write_bytes(b"rom")
            with mock.patch.object(tvos_build, "run"):
                # Act
                with tvos_build.stage(app, rom, base):
                    pass
            # Assert
            self.assertEqual(list(base.iterdir()), [])

    def test_staged_copy_removed_after_failure(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            rom.write_bytes(b"rom")
            with mock.patch.object(tvos_build, "run"):
                # Act
                with self.assertRaises(RuntimeError):
                    with tvos_build.stage(app, rom, base):
                        raise RuntimeError("install failed")
            # Assert
            self.assertEqual(list(base.iterdir()), [])

    def test_stale_staged_copies_are_swept(self):
        # Arrange: a run killed before its cleanup left a copy with its ROM
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            rom.write_bytes(b"rom")
            (base / "app-old/IronSights.app/Data").mkdir(parents=True)
            (base / "app-old/IronSights.app/Data/rom.z64").write_bytes(b"old rom")
            with mock.patch.object(tvos_build, "run"):
                # Act
                with tvos_build.stage(app, rom, base) as copy:
                    # Assert
                    self.assertEqual([path.name for path in base.iterdir()], [copy.parent.name])

    def test_a_staged_copy_that_cannot_be_removed_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app, rom, base = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "stage"
            rom.write_bytes(b"rom")
            with mock.patch.object(tvos_build, "run"), \
                 mock.patch.object(tvos_build.shutil, "rmtree"):
                # Act / Assert
                with self.assertRaisesRegex(ValueError, "staged copy"):
                    with tvos_build.stage(app, rom, base):
                        pass

    def test_a_term_signal_unwinds_the_cleanup(self):
        # Act / Assert: SystemExit runs every finally and context exit on its way out
        with self.assertRaises(SystemExit):
            tvos_build.on_term(signal.SIGTERM, None)

    def test_rom_sized_files_are_found(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "a/b").mkdir(parents=True)
            (Path(folder) / "a/b/rom.z64").write_bytes(bytes(tvos_build.ROM_BYTES))
            (Path(folder) / "a/small").write_bytes(b"x")
            # Act / Assert
            self.assertEqual(tvos_build.rom_sized_files(Path(folder)), [Path(folder) / "a/b/rom.z64"])


class Run(unittest.TestCase):
    def run_app(self, failing=None, left=None):
        calls = []
        self.installed = None

        def simctl(*arguments, env=None):
            calls.append(arguments[0])
            if arguments[0] in (failing, "get_app_container"):
                raise tvos_build.tvos_sim.SimulatorError(f"{arguments[0]} failed")
            if arguments[0] == "launch":
                self.env = env
            if arguments[0] == "install":
                self.installed = Path(arguments[2])
                self.installed_rom = (self.installed / "Data/rom.z64").exists()

        booted = mock.MagicMock()
        booted.return_value.__enter__.return_value = "UDID"
        self.error = None
        with tempfile.TemporaryDirectory() as folder:
            app, rom, data = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "data"
            rom.write_bytes(b"rom")
            data.mkdir()
            if left:
                (data / "rom.z64").write_bytes(bytes(tvos_build.ROM_BYTES))
            with mock.patch.object(tvos_build, "app_simctl", simctl), \
                 mock.patch.object(tvos_build, "run"), \
                 mock.patch.object(tvos_build, "STAGE", Path(folder) / "stage"), \
                 mock.patch.object(tvos_build, "device_data", lambda udid: data), \
                 mock.patch.object(tvos_build.tvos_sim, "Booted", booted), \
                 mock.patch.object(tvos_build.time, "sleep"):
                try:
                    tvos_build.run_app(app, rom, 1, None, Path(folder) / "run")
                except (tvos_build.tvos_sim.SimulatorError, ValueError) as error:
                    self.error = error
            self.app = app
            self.stage_left = list((Path(folder) / "stage").iterdir())
        return calls

    def test_the_app_is_installed_launched_shot_terminated_its_home_shot_and_uninstalled(self):
        # Arrange / Act
        calls = self.run_app()
        # Assert
        self.assertEqual(calls, ["install", "launch", "io", "terminate", "io", "uninstall", "get_app_container"])

    def test_a_run_fails_while_the_app_stays_installed(self):
        # Arrange
        with mock.patch.object(tvos_build, "app_simctl"), mock.patch.object(tvos_build.time, "sleep"):
            # Act / Assert: get_app_container keeps answering
            with self.assertRaisesRegex(tvos_build.tvos_sim.SimulatorError, "still installed"):
                tvos_build.wait_uninstalled("UDID", "io.example.app", 3)

    def test_the_app_is_uninstalled_after_a_failure(self):
        # Arrange / Act
        calls = self.run_app(failing="launch")
        # Assert: and waited for, so a shutdown cannot bring it back (TV-002 Task 7)
        self.assertEqual(calls[-2:], ["uninstall", "get_app_container"])
        self.assertEqual(self.stage_left, [])

    def test_run_installs_the_staged_copy_without_ge_rom(self):
        # Arrange / Act
        self.run_app()
        # Assert
        self.assertNotEqual(self.installed, self.app)
        self.assertTrue(self.installed_rom)
        self.assertEqual(self.stage_left, [])
        self.assertNotIn("SIMCTL_CHILD_GE_ROM", self.env)
        self.assertNotIn("SIMCTL_CHILD_GE_DATA_ROOT", self.env)
        self.assertEqual(self.env["SIMCTL_CHILD_GE_SENTRY_DSN"], tvos_build.SENTRY_OFF)

    def test_a_failed_install_ends_the_app(self):
        # Arrange / Act: CoreSimulator may finish an install simctl gave up on
        calls = self.run_app(failing="install")
        # Assert
        self.assertEqual(calls, ["install", "terminate", "uninstall", "get_app_container"])
        self.assertEqual(self.stage_left, [])

    def test_a_failed_run_reports_a_rom_left(self):
        # Arrange
        err = io.StringIO()
        # Act
        with contextlib.redirect_stderr(err):
            self.run_app(failing="launch", left=True)
        # Assert: the launch's error stays the one raised
        self.assertIn("a file of a ROM's size is left", err.getvalue())
        self.assertRegex(str(self.error), "launch failed")

    def test_run_fails_when_a_rom_sized_file_is_left(self):
        # Arrange / Act
        self.run_app(left=True)
        # Assert
        self.assertRegex(str(self.error), "ROM")


class CheckStorage(unittest.TestCase):
    def check(self, restored_text=tvos_build.MARKER_TEXT, console="ge: store: restored 3, pushed 0, 900 bytes\n",
              failing=None):
        calls = []
        state = {"launches": 0, "uninstalled": False}
        self.caches_at_second_launch = None
        self.error = None
        booted = mock.MagicMock()
        booted.return_value.__enter__.return_value = "UDID"

        def simctl(*arguments, env=None, timeout=None):
            calls.append(arguments[0])
            if arguments[0] == failing:
                raise tvos_build.tvos_sim.SimulatorError(f"{arguments[0]} failed")
            if arguments[0] == "get_app_container":
                if state["uninstalled"]:
                    raise tvos_build.tvos_sim.SimulatorError("no container")
                return str(data)
            if arguments[0] == "uninstall":
                state["uninstalled"] = True
            if arguments[0] == "launch":
                self.env = env
                state["launches"] += 1
                if state["launches"] == 2:
                    self.caches_at_second_launch = (data / "Library/Caches").exists()
                    marker = data / tvos_build.CACHES_ROOT / tvos_build.MARKER
                    marker.parent.mkdir(parents=True, exist_ok=True)
                    marker.write_text(restored_text)
                    return console
            return ""

        with tempfile.TemporaryDirectory() as folder:
            app, rom, data = write_app(folder), Path(folder) / "rom.z64", Path(folder) / "data"
            rom.write_bytes(b"rom")
            data.mkdir()
            with mock.patch.object(tvos_build, "app_simctl", simctl), \
                 mock.patch.object(tvos_build, "run"), \
                 mock.patch.object(tvos_build, "STAGE", Path(folder) / "stage"), \
                 mock.patch.object(tvos_build, "device_data", lambda udid: Path(folder) / "device"), \
                 mock.patch.object(tvos_build.tvos_sim, "Booted", booted), \
                 mock.patch.object(tvos_build.time, "sleep"):
                try:
                    self.restored = tvos_build.check_storage(app, rom, None)
                except (tvos_build.tvos_sim.SimulatorError, ValueError) as error:
                    self.error = error
        return calls

    def test_check_storage_order(self):
        # Arrange / Act
        calls = self.check()
        # Assert
        self.assertIsNone(self.error)
        self.assertEqual(calls, ["install", "get_app_container", "launch", "launch", "uninstall",
                                 "get_app_container"])
        self.assertFalse(self.caches_at_second_launch)
        self.assertEqual(self.restored, 3)
        self.assertEqual(self.env["SIMCTL_CHILD_GE_FRAMES"], str(tvos_build.CHECK_FRAMES))

    def test_check_storage_fails_when_marker_differs(self):
        # Arrange / Act
        self.check(restored_text="something else")
        # Assert
        self.assertRegex(str(self.error), "marker")

    def test_check_storage_fails_without_a_restore(self):
        # Arrange / Act
        self.check(console="ge: store: restored 0, pushed 1, 40 bytes\n")
        # Assert
        self.assertRegex(str(self.error), "restored")

    def test_check_storage_uninstalls_after_failure(self):
        # Arrange / Act
        calls = self.check(failing="launch")
        # Assert
        self.assertIsNotNone(self.error)
        self.assertEqual(calls[-2:], ["uninstall", "get_app_container"])


if __name__ == "__main__":
    unittest.main()
