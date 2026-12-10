"""check-storage --device: the store's check on the owner's Apple TV (TV-004 Task 5,
scripts/port/tvos_device_storage.py through tvos_build.check_storage_device)."""
import contextlib
import importlib.util
from pathlib import Path
import plistlib
import tempfile
import unittest
from unittest import mock

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("tvos_build", HERE / "tvos_build.py")
tvos_build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(tvos_build)


def write_app(folder, bundle_id):
    """A stand-in IronSights.app in FOLDER with BUNDLE_ID."""
    app = Path(folder) / "IronSights.app"
    app.mkdir()
    (app / "Info.plist").write_bytes(plistlib.dumps({"CFBundleIdentifier": bundle_id}))
    (app / "IronSights").write_text("game")
    return app


TV_UDID = "00008110-0019259021D9A01E"
CHECK_ID = "io.example.app.check"
STORE_LOG = ("ge: store: restored 0, pushed 1, 300 bytes\n"
             "ge: store: restored 1, pushed 0, 310 bytes\n"
             "ge: store: the root was emptied; restored 2 files\n")


class CheckStorageDevice(unittest.TestCase):
    """TV-004 Task 5: check-storage --device runs the check app on the Apple TV."""

    def check(self, bundle_id=CHECK_ID, log=STORE_LOG, marker=None, failing=None):
        self.calls, self.envs, self.error, self.restored = [], [], None, None
        installed = set()

        def record(name, bundle, *rest):
            self.calls.append((name, bundle, *rest))
            if name == failing:
                raise tvos_build.tvos_device.DeviceError(f"{name} failed")

        def launch(device, bundle, env, console, seconds, before_end=None):
            record("launch", bundle)
            self.envs.append(dict(env))
            if before_end is not None:
                before_end()
            return 0

        def copy_from(device, bundle, source, destination):
            record("copy_from", bundle, source)
            text = (marker or tvos_build.MARKER_TEXT) if source.endswith(tvos_build.MARKER) else log
            Path(destination).write_text(text)

        fakes = {
            "install": lambda device, staged: installed.add(bundle_id),
            "uninstall": lambda device, bundle: (record("uninstall", bundle), installed.discard(bundle)),
            "installed": lambda device: set(installed),
            "launch": launch,
            "activate": lambda device, bundle: record("activate", bundle),
            "copy_to": lambda device, bundle, source, destination: record("copy_to", bundle, destination),
            "copy_from": copy_from,
        }
        with tempfile.TemporaryDirectory() as folder:
            app, rom = write_app(folder, bundle_id), Path(folder) / "rom.z64"
            rom.write_bytes(b"rom")
            patches = [mock.patch.object(tvos_build.tvos_device, name, fake) for name, fake in fakes.items()]
            patches += [mock.patch.object(tvos_build, "run"), mock.patch.object(tvos_build.tvos_sign, "run"),
                        mock.patch.object(tvos_build, "STAGE", Path(folder) / "stage"),
                        mock.patch.object(tvos_build.tvos_device_storage.time, "sleep")]
            with contextlib.ExitStack() as stack:
                for patch in patches:
                    stack.enter_context(patch)
                try:
                    self.restored = tvos_build.check_storage_device(app, rom, TV_UDID, Path(folder) / "run")
                except (tvos_build.tvos_device.DeviceError, ValueError) as error:
                    self.error = error

    def test_check_storage_on_device_uses_check_app(self):
        # Act
        self.check()
        check_calls = list(self.calls)
        self.check(bundle_id="io.example.app")
        # Assert: every call names the check app or Settings; the owner's app is refused untouched
        self.assertTrue({call[1] for call in check_calls} <= {CHECK_ID, tvos_build.tvos_device_storage.SETTINGS})
        self.assertIn(("uninstall", CHECK_ID), check_calls)
        self.assertRegex(str(self.error), "check app")
        self.assertEqual(self.calls, [])

    def test_check_storage_on_device_purges_at_start_then_on_resume(self):
        # Act
        self.check()
        # Assert
        self.assertIsNone(self.error)
        self.assertEqual([env.get("GE_TVOS_PURGE") for env in self.envs], [None, None, "start", "resume"])
        self.assertNotIn("GE_FRAMES", self.envs[3])
        self.assertEqual(self.restored, [1, 2])
        tail = [call[:2] for call in self.calls if call[0] in ("launch", "activate")][-3:]
        self.assertEqual(tail, [("launch", CHECK_ID), ("activate", tvos_build.tvos_device_storage.SETTINGS),
                                ("activate", CHECK_ID)])

    def test_check_storage_on_device_pushes_the_marker_after_the_first_run(self):
        # Act
        self.check()
        # Assert
        names = [call[0] for call in self.calls]
        copy = next(call for call in self.calls if call[0] == "copy_to")
        self.assertEqual(copy[2], f"{tvos_build.CACHES_ROOT}/{tvos_build.MARKER}")
        self.assertEqual(names.index("copy_to"), names.index("launch") + 1)

    def test_check_storage_on_device_fails_without_the_resume_restore(self):
        # Act
        self.check(log="ge: store: restored 1, pushed 0, 310 bytes\n")
        # Assert
        self.assertRegex(str(self.error), "resum")

    def test_check_storage_on_device_fails_when_the_marker_differs(self):
        # Act
        self.check(marker="something else")
        # Assert
        self.assertRegex(str(self.error), "marker")

    def test_check_storage_on_device_fails_on_the_limit_warning(self):
        # Act
        self.check(log=STORE_LOG + "ge: store: the system warned at its limit (900000 bytes stored)\n")
        # Assert
        self.assertRegex(str(self.error), "limit")

    def test_check_storage_on_device_uninstalls_after_failure(self):
        # Act
        self.check(failing="launch")
        # Assert
        self.assertIsNotNone(self.error)
        self.assertEqual(self.calls[-1], ("uninstall", CHECK_ID))

    def test_check_storage_device_form_picks_the_apple_tv(self):
        # Act / Assert: an Apple TV's UDID, not a simulator's or its name
        self.assertTrue(tvos_build.is_apple_tv(TV_UDID))
        self.assertFalse(tvos_build.is_apple_tv("89A12043-235B-4FF2-A342-D7934416321A"))
        self.assertFalse(tvos_build.is_apple_tv("Apple TV 4K (3rd generation)"))



if __name__ == "__main__":
    unittest.main()
