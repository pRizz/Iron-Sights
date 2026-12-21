"""Tests for tvos_device.py and the device runs in tvos_build.py (TV-004 Task 2)."""
import importlib.util
import json
from pathlib import Path
import plistlib
import subprocess
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent


def load(name):
    """The module NAME beside this file."""
    spec = importlib.util.spec_from_file_location(name, HERE / f"{name}.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


tvos_build = load("tvos_build")
tvos_device = tvos_build.tvos_device
DEVICE = "00008110-0019259021D9A01E"
OWNER = "io.github.prizz.iron-sights"
CHECK = OWNER + ".check"


def apps_json(*bundle_ids):
    """`devicectl device info apps --json-output` text listing BUNDLE_IDS."""
    return json.dumps({"info": {"outcome": "success"}, "result": {
        "apps": [{"bundleIdentifier": bundle_id, "bundleVersion": "1137", "name": "Iron Sights", "removable": True}
                 for bundle_id in bundle_ids], "deviceIdentifier": DEVICE}})


class FakeDevicectl:
    """A stand-in for subprocess.run and Popen: records each command and its DEVICECTL_CHILD_
    variables, writes `info apps` JSON listing what is installed, and keeps installs."""

    def __init__(self, installed=(), running=False, processes=(), backlight="activeOn"):
        self.commands, self.children, self.installed = [], [], set(installed)
        self.running = running   # the app runs until SIGINT, rather than ending at once
        self.processes, self.backlight = processes, backlight

    def run(self, args, **kwargs):
        args = [str(arg) for arg in args]
        self.commands.append(args)
        if "info" in args and "apps" in args:
            Path(args[args.index("--json-output") + 1]).write_text(apps_json(*sorted(self.installed)))
        elif "info" in args and "processes" in args:
            Path(args[args.index("--json-output") + 1]).write_text(json.dumps({"result": {
                "runningProcesses": [{"executable": path, "processIdentifier": 1} for path in self.processes]}}))
        elif "info" in args and "displays" in args:
            # The owner's Apple TV 4K, 2026-12-21: its one display says "off" awake and asleep.
            Path(args[args.index("--json-output") + 1]).write_text(json.dumps({"result": {
                "backlightState": self.backlight, "displays": [{"name": "TVOut", "backlightState": "off"}]}}))
        elif "install" in args:
            info = plistlib.loads((Path(args[-1]) / "Info.plist").read_bytes())
            self.installed.add(info["CFBundleIdentifier"])
        elif "uninstall" in args:
            self.installed.discard(args[-1])
        elif "copy" in args and "from" in args:
            Path(args[args.index("--destination") + 1]).write_text("log")
        elif "screenshot" in args:
            Path(args[args.index("--destination") + 1]).write_bytes(b"png")
        return subprocess.CompletedProcess(args, 0, stdout="", stderr="")

    def popen(self, args, env=None, **kwargs):
        self.run(args)
        self.children.append({key: value for key, value in (env or {}).items()
                              if key.startswith(tvos_device.CHILD_PREFIX)})
        process = mock.Mock()
        state = {"ended": not self.running}
        process.poll.side_effect = lambda: 0 if state["ended"] else None
        process.send_signal.side_effect = lambda signal: state.update(ended=True)
        process.wait.return_value = 0
        process.returncode = 0
        return process


def write_check_app(folder, bundle_id=CHECK):
    """A stand-in signed app with BUNDLE_ID."""
    app = Path(folder) / "IronSights.app"
    app.mkdir()
    (app / "Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": bundle_id}))
    (app / "IronSights").write_text("game")
    return app


class Devicectl(unittest.TestCase):
    def test_launch_passes_child_variables(self):
        # Arrange
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder, \
             mock.patch.object(tvos_device.subprocess, "run", fake.run), \
             mock.patch.object(tvos_device.subprocess, "Popen", fake.popen):
            # Act
            tvos_device.launch(DEVICE, CHECK, {"GE_FRAMES": "600"}, Path(folder) / "console.log", 0)
        # Assert
        launch = fake.commands[0]
        self.assertEqual((fake.children[0]["DEVICECTL_CHILD_GE_FRAMES"], launch[-1], "--console" in launch,
                          "--terminate-existing" in launch), ("600", CHECK, True, True))

    def test_activate_brings_a_running_app_forward(self):
        # Arrange
        fake = FakeDevicectl()
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            tvos_device.activate(DEVICE, CHECK)
        # Assert: a running copy is brought back, not ended and started again
        command = [str(part) for part in fake.commands[0]]
        self.assertEqual(command[-1], CHECK)
        self.assertIn("launch", command)
        self.assertNotIn("--terminate-existing", command)
        self.assertNotIn("--console", command)

    def test_the_installed_build_is_the_apps_bundle_version(self):
        # Arrange
        fake = FakeDevicectl(installed=(OWNER,))
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            builds = (tvos_device.build_of(DEVICE, OWNER), tvos_device.build_of(DEVICE, CHECK))
        # Assert
        self.assertEqual(builds, ("1137", None))

    def test_running_lists_the_executables(self):
        # Arrange
        game = "file:///private/var/containers/Bundle/Application/C899/IronSights.app/IronSights"
        fake = FakeDevicectl(processes=("file:///sbin/launchd", game))
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            executables = tvos_device.running(DEVICE)
        # Assert
        self.assertEqual(executables, ["file:///sbin/launchd", game])

    def test_screen_is_on_while_awake(self):
        # Arrange
        fake = FakeDevicectl(backlight="activeOn")
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            awake = tvos_device.screen_on(DEVICE)
        # Assert
        self.assertTrue(awake)

    def test_screen_is_off_while_asleep(self):
        # Arrange
        fake = FakeDevicectl(backlight="off")
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            awake = tvos_device.screen_on(DEVICE)
        # Assert
        self.assertFalse(awake)

    def asleep_launch(self, folder, before_end):
        """Launches through a devicectl that refuses at once, as on an Apple TV that is asleep."""
        def popen(args, stdout=None, **kwargs):
            stdout.write('ERROR: The application failed to launch.\n  "Transaction failed. (System is asleep'
                         ' - foreground app launch forbidden)"\n')
            process = mock.Mock(returncode=1)
            process.poll.return_value = 1
            process.wait.return_value = 1
            return process
        with mock.patch.object(tvos_device.subprocess, "Popen", popen):
            tvos_device.launch(DEVICE, CHECK, {}, Path(folder) / "console.log", 60, before_end=before_end)

    def test_launch_refused_names_the_sleeping_apple_tv(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            # Act / Assert
            with self.assertRaisesRegex(tvos_device.DeviceError, "asleep.*remote"):
                self.asleep_launch(folder, None)

    def test_launch_refused_takes_no_screenshot(self):
        # Arrange
        before_end = mock.Mock()
        with tempfile.TemporaryDirectory() as folder:
            # Act
            with self.assertRaises(tvos_device.DeviceError):
                self.asleep_launch(folder, before_end)
        # Assert
        before_end.assert_not_called()

    def test_launch_takes_no_screenshot_after_the_app_ended(self):
        # Arrange: the app ends itself (GE_FRAMES), leaving the owner's Home screen in view
        fake, before_end = FakeDevicectl(), mock.Mock()
        with tempfile.TemporaryDirectory() as folder, \
             mock.patch.object(tvos_device.subprocess, "run", fake.run), \
             mock.patch.object(tvos_device.subprocess, "Popen", fake.popen):
            # Act
            tvos_device.launch(DEVICE, CHECK, {}, Path(folder) / "console.log", 60, before_end=before_end)
        # Assert
        before_end.assert_not_called()

    def test_devicectl_timeout_names_call(self):
        # Arrange
        expired = subprocess.TimeoutExpired(["xcrun", "devicectl"], 120)
        with mock.patch.object(tvos_device.subprocess, "run", side_effect=expired):
            # Act / Assert
            with self.assertRaisesRegex(tvos_device.DeviceError, f"uninstall.*{DEVICE}"):
                tvos_device.uninstall(DEVICE, CHECK)

    def test_devicectl_failure_names_call(self):
        # Arrange
        failed = subprocess.CompletedProcess([], 1, stdout="", stderr="ERROR: The device is locked.")
        with mock.patch.object(tvos_device.subprocess, "run", return_value=failed):
            # Act / Assert
            with self.assertRaisesRegex(tvos_device.DeviceError, "install.*locked"):
                tvos_device.install(DEVICE, Path("/nowhere/IronSights.app"))

    def test_remove_check_app_names_the_rom_when_devicectl_fails(self):
        # Arrange: the uninstall is refused
        fake = FakeDevicectl(installed={CHECK})

        def run(args, **kwargs):
            if "uninstall" in [str(arg) for arg in args]:
                return subprocess.CompletedProcess(args, 1, stdout="", stderr="ERROR: The device is locked.")
            return fake.run(args, **kwargs)
        with mock.patch.object(tvos_device.subprocess, "run", run):
            # Act / Assert
            with self.assertRaisesRegex(tvos_device.DeviceError, "may still be installed.*ROM.*locked"):
                tvos_device.remove_check_app(DEVICE, CHECK)

    def test_installed_parses_apps(self):
        # Arrange
        fake = FakeDevicectl(installed={OWNER, CHECK})
        with mock.patch.object(tvos_device.subprocess, "run", fake.run):
            # Act
            found = tvos_device.installed(DEVICE)
        # Assert
        self.assertEqual(found, {OWNER, CHECK})


class DeviceRun(unittest.TestCase):
    def run_once(self, folder, fake, bundle_id=CHECK, launch=None, push=(), env=None):
        app, rom = write_check_app(folder, bundle_id), Path(folder) / "rom.z64"
        rom.write_bytes(b"rom")
        patches = [mock.patch.object(tvos_device.subprocess, "run", fake.run),
                   mock.patch.object(tvos_device.subprocess, "Popen", fake.popen),
                   mock.patch.object(tvos_build, "run"), mock.patch.object(tvos_build.tvos_sign, "run"),
                   mock.patch.object(tvos_build, "STAGE", Path(folder) / "stage")]
        if launch is not None:
            patches.append(mock.patch.object(tvos_device, "launch", launch))
        for patch in patches:
            patch.start()
        try:
            return tvos_build.device_run(app, rom, DEVICE, 0, env or {}, folder=Path(folder) / "device",
                                         push=push)
        finally:
            for patch in patches:
                patch.stop()

    def test_runs_never_touch_owner_copy(self):
        # Arrange
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder:
            # Act
            self.run_once(folder, fake)
        # Assert
        self.assertFalse([command for command in fake.commands if OWNER in command])
        self.assertTrue([command for command in fake.commands if CHECK in command])

    def test_device_run_refuses_the_owners_app(self):
        # Arrange
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder:
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "check app"):
                self.run_once(folder, fake, bundle_id=OWNER)
        self.assertEqual(fake.commands, [])

    def test_check_app_uninstalled_after_failed_launch(self):
        # Arrange
        fake = FakeDevicectl()
        failing = mock.Mock(side_effect=tvos_device.DeviceError("launch failed"))
        with tempfile.TemporaryDirectory() as folder:
            # Act
            with self.assertRaises(tvos_device.DeviceError):
                self.run_once(folder, fake, launch=failing)
        # Assert
        self.assertEqual((fake.installed, [c[-1] for c in fake.commands if "uninstall" in c]), (set(), [CHECK]))

    def test_device_run_fetches_the_log_and_the_screenshot(self):
        # Arrange
        fake = FakeDevicectl(running=True)
        with tempfile.TemporaryDirectory() as folder:
            # Act
            out = self.run_once(folder, fake)
            # Assert
            self.assertEqual(sorted(path.name for path in out.iterdir()), ["console.log", "device.log", "shot.png"])

    def test_device_run_logs_to_a_file_and_sends_no_crash_report(self):
        # Arrange
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder:
            # Act
            self.run_once(folder, fake)
        # Assert
        child = fake.children[0]
        self.assertEqual((child["DEVICECTL_CHILD_GE_TVOS_LOG"], child["DEVICECTL_CHILD_GE_SENTRY_DSN"]),
                         ("device.log", tvos_build.SENTRY_OFF))

    def test_device_run_keeps_other_files_in_its_folder(self):
        # Arrange: a folder that holds something else too
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder:
            (Path(folder) / "device").mkdir()
            (Path(folder) / "device/CMakeCache.txt").write_text("a build tree")
            # Act
            out = self.run_once(folder, fake)
            # Assert
            self.assertTrue((out / "CMakeCache.txt").is_file())

    def test_device_run_pushes_files_into_the_root_before_launch(self):
        # Arrange: a route file, as a drawn case replays (TV-004 Task 4)
        fake = FakeDevicectl()
        with tempfile.TemporaryDirectory() as folder:
            route = Path(folder) / "stage-dam.route"
            route.write_text("0 0 0 0\n")
            # Act
            self.run_once(folder, fake, push=(route,))
        # Assert
        copy = next(command for command in fake.commands if "copy" in command and "to" in command)
        self.assertEqual(copy[copy.index("--destination") + 1], f"{tvos_build.CACHES_ROOT}/stage-dam.route")
        launched = next(i for i, command in enumerate(fake.commands) if "launch" in command)
        self.assertLess(fake.commands.index(copy), launched)

    def launched_env(self, env):
        seen = {}
        def launch(device, bundle_id, child, console, seconds, before_end=None):
            seen.update(child)
            return 0
        with tempfile.TemporaryDirectory() as folder:
            self.run_once(folder, FakeDevicectl(), launch=launch, env=env)
        return seen

    def test_device_run_hides_the_remote_from_a_replayed_route(self):
        # Act: a drawn case replays its route; the Siri Remote would take player 1 (TV-004 Task 4)
        seen = self.launched_env({"GE_INPUTPLAY": "stage.route"})
        # Assert
        self.assertEqual(seen.get("SDL_JOYSTICK_MFI"), "0")

    def test_device_run_keeps_the_remote_without_a_route(self):
        # Act
        seen = self.launched_env({})
        # Assert
        self.assertNotIn("SDL_JOYSTICK_MFI", seen)

    def test_device_run_lets_a_route_run_keep_the_remote(self):
        # Act
        seen = self.launched_env({"GE_INPUTPLAY": "stage.route", "SDL_JOYSTICK_MFI": "1"})
        # Assert
        self.assertEqual(seen.get("SDL_JOYSTICK_MFI"), "1")

    def test_device_run_folder_is_not_a_build_tree(self):
        # Act / Assert: build/tvos/device is TV-001's headless tree for the Apple TV
        self.assertNotEqual(tvos_build.DEVICE_RUN, tvos_build.ROOT / "build/tvos/device")


class Install(unittest.TestCase):
    def test_install_keeps_owner_data(self):
        # Arrange: the owner's copy is installed already, with its saves
        fake = FakeDevicectl(installed={OWNER})
        with tempfile.TemporaryDirectory() as folder:
            app, rom = write_check_app(folder, OWNER), Path(folder) / "rom.z64"
            rom.write_bytes(b"rom")
            with mock.patch.object(tvos_device.subprocess, "run", fake.run), \
                 mock.patch.object(tvos_build, "run"), mock.patch.object(tvos_build.tvos_sign, "run"), \
                 mock.patch.object(tvos_build, "STAGE", Path(folder) / "stage"):
                # Act
                tvos_build.install(app, rom, DEVICE)
            # Assert
            self.assertEqual(([c for c in fake.commands if "uninstall" in c], fake.installed,
                              list((Path(folder) / "stage").iterdir())), ([], {OWNER}, []))

    def test_install_refuses_the_check_app(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            app, rom = write_check_app(folder, CHECK), Path(folder) / "rom.z64"
            rom.write_bytes(b"rom")
            # Act / Assert
            with self.assertRaisesRegex(ValueError, "owner"):
                tvos_build.install(app, rom, DEVICE)


if __name__ == "__main__":
    unittest.main()
