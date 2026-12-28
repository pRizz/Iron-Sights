"""Tests for the four commands of update_translocated_macos.py (FORK-095, UPD-008 Task 1), with every
Mac service stood in for: what each calls, where its files go, and what it refuses.

They sign nothing, mount nothing, send nothing and start no game, so CI's tests job runs them on Linux.
"""
import contextlib
import io
from pathlib import Path
import shutil
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_e2e_macos_checks as checks  # noqa: E402  (beside this file)
import update_translocated_macos as tool  # noqa: E402

REAL_WORK_PROBLEM = checks.work_problem


class Commands(unittest.TestCase):
    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.root = Path(temporary.name).resolve()
        self.work, self.build, self.rom = self.root / "work", self.root / "build", self.root / "rom.z64"
        self.build.mkdir()
        self.rom.write_bytes(b"rom")
        (self.build / tool.package.EXECUTABLE).write_bytes(b"..GE_UPDATE_TEST_APPS\0..")
        self.out = io.StringIO()
        self.enterContext(contextlib.redirect_stdout(self.out))
        for target, name, value in ((tool.checks, "work_problem", lambda *_: None),
                                    (tool, "running_games", lambda work: {}),
                                    (tool.os.path, "ismount", lambda path: False),
                                    (tool, "is_test_game", lambda app: True),
                                    (tool, "gatekeeper", lambda app: "accepted")):
            self.enterContext(mock.patch.object(target, name, value))

    def args(self, *arguments: str):
        parsed = tool.parser().parse_args([*arguments, "--work", str(self.work)])
        parsed.work = parsed.work.resolve()
        return parsed

    def test_prepare_without_notarize_asks_for_no_timestamp_and_sends_nothing(self):
        # Arrange
        taken = []

        def make_apps(run, timestamp=False):
            taken.append(timestamp)
            run.app, run.new_app = run.work / "app a", run.work / "app b"
            for name in ("app a", "app b", "app b ad hoc", "releases"):
                (run.work / name).mkdir()

        def image(app, output, identity=None, notarize=None):
            taken.append((identity, notarize))
            (output / "image.dmg").write_bytes(b"image")
            return output / "image.dmg"

        def pack(app, output):
            (output / tool.package.ARCHIVE_NAME).write_bytes(b"archive")
            return output / tool.package.ARCHIVE_NAME

        # Act
        with mock.patch.object(tool.e2e.Run, "make_apps", make_apps), \
                mock.patch.object(tool, "find_identity", return_value="identity"), \
                mock.patch.object(tool.package_macos, "make_image", image), \
                mock.patch.object(tool.package_macos, "make_update_archive", pack), \
                mock.patch.object(tool.package_macos, "run"), \
                mock.patch.object(tool.installed, "quarantine_of", return_value="0083"), \
                mock.patch.object(tool.package_macos, "notarizer") as notarizer:
            tool.prepare(self.args("prepare", "--build", str(self.build), "--rom", str(self.rom), "--identity", "x"))

        # Assert
        self.assertEqual(taken, [False, (None, None)])
        notarizer.assert_not_called()
        self.assertEqual({path.name for path in self.work.iterdir()},
                         {"app a", "app b", "dist", "release", tool.MARKER, tool.IMAGE_NAME})
        self.assertIn("sent to Apple: nothing", self.out.getvalue())

    def test_prepare_leaves_apps_that_may_have_been_sent(self):
        (self.work / "app b").mkdir(parents=True)

        with self.assertRaises(tool.Stop):
            tool.prepare(self.args("prepare", "--build", str(self.build), "--rom", str(self.rom), "--identity", "x"))

        self.assertTrue((self.work / "app b").is_dir())

    def test_after_a_failed_send_prepare_names_the_command_and_what_is_asked_again(self):
        # Arrange: what a refused image leaves, with build 200's app notarized already
        for name in tool.APPS:
            (self.work / name).mkdir(parents=True)

        # Act
        with self.assertRaises(tool.Stop) as caught:
            tool.prepare(self.args("prepare", "--build", str(self.build), "--rom", str(self.rom), "--identity", "x",
                                   "--notarize", "--keychain-profile", "p"))

        # Assert
        said = str(caught.exception)
        self.assertIn("cannot be used again", said)
        self.assertIn("update_translocated_macos.py clean --all", said)
        self.assertIn("asks Apple to notarize build 200's app again", said)

    def test_the_help_of_start_says_that_macos_may_ask_apple(self):
        printed = io.StringIO()

        with contextlib.redirect_stdout(printed), self.assertRaises(SystemExit):
            tool.parser().parse_args(["start", "--help"])

        self.assertIn("macOS itself may ask Apple about the app", " ".join(printed.getvalue().split()))

    def test_prepare_refuses_a_tree_that_is_not_a_test_build_before_anything_is_signed(self):
        (self.build / tool.package.EXECUTABLE).write_bytes(b"a release")

        with mock.patch.object(tool.e2e.Run, "make_apps") as make_apps, \
                mock.patch.object(tool, "find_identity") as find_identity, self.assertRaises(tool.Stop) as caught:
            tool.prepare(self.args("prepare", "--build", str(self.build), "--rom", str(self.rom), "--identity", "x",
                                   "--notarize", "--keychain-profile", "p"))

        self.assertIn("not a test build", str(caught.exception))
        make_apps.assert_not_called()
        find_identity.assert_not_called()

    def test_prepare_refuses_the_other_tools_work_folder(self):
        self.work = checks.ROOT / "build/mac/update-translocated-test-of-the-mark"
        self.addCleanup(shutil.rmtree, self.work, True)
        self.work.mkdir(parents=True)
        (self.work / checks.MARKER).write_text("update_e2e_macos.py's")
        with mock.patch.object(tool.checks, "work_problem", REAL_WORK_PROBLEM), \
                self.assertRaises(tool.Stop) as caught:
            tool.prepare(self.args("prepare", "--build", str(self.build), "--rom", str(self.rom), "--identity", "x"))

        self.assertIn("this tool did not make", str(caught.exception))

    def started(self) -> list:
        """`start` with the launch and the watch stood in for; the `open` calls it made."""
        (self.work / "release").mkdir(parents=True)
        (self.work / "release" / tool.package.ARCHIVE_NAME).write_bytes(b"archive")
        opened = []
        with mock.patch.object(tool.subprocess, "run", lambda arguments, **_: opened.append(arguments)), \
                mock.patch.object(tool, "watch"):
            tool.start(self.args("start", "--rom", str(self.rom)))
        return opened

    def test_start_opens_the_image_app_with_a_fresh_data_root_that_installs_by_itself(self):
        opened = self.started()

        self.assertEqual(opened[0][-1], str(tool.IMAGE_APP))
        layout = checks.Layout(self.work)
        self.assertIn("mode=automatic", (layout.data / "midas.ini").read_text())
        self.assertIn(f"GE_DATA_ROOT={layout.data}", opened[0])

    def test_again_opens_the_same_environment_and_marks_the_time(self):
        # Arrange
        first = self.started()[0]
        again = []

        # Act
        with mock.patch.object(tool.subprocess, "run", lambda arguments, **_: again.append(arguments)), \
                mock.patch.object(tool, "feed_answers", return_value=True):
            tool.start(self.args("start", "--rom", str(self.rom), "--again"))

        # Assert
        variables = [value for value in first if "=" in value]
        self.assertEqual([value for value in again[0] if "=" in value], variables)
        self.assertTrue((checks.Layout(self.work).run / "again.txt").is_file())

    def test_due_makes_the_next_check_due_and_keeps_the_rest_of_the_state(self):
        # Arrange
        self.started()
        state = checks.Layout(self.work).updates / "state.txt"
        state.parent.mkdir(parents=True)
        state.write_text("schema=1\nlast_check=1798000000\nnewest=200\n")

        # Act
        with mock.patch.object(tool.subprocess, "run"), mock.patch.object(tool, "feed_answers", return_value=True):
            tool.start(self.args("start", "--rom", str(self.rom), "--again", "--due"))

        # Assert
        self.assertEqual(state.read_text(), "schema=1\nlast_check=0\nnewest=200\n")

    def test_due_stops_when_the_state_holds_no_time_of_a_check(self):
        # Arrange
        self.started()
        state = checks.Layout(self.work).updates / "state.txt"
        state.parent.mkdir(parents=True)
        state.write_text("schema=1\n")

        # Act
        with mock.patch.object(tool.subprocess, "run") as run, \
                mock.patch.object(tool, "feed_answers", return_value=True), self.assertRaises(tool.Stop):
            tool.start(self.args("start", "--rom", str(self.rom), "--again", "--due"))

        # Assert
        run.assert_not_called()

    def test_again_after_the_feed_has_ended_opens_nothing(self):
        self.started()

        with mock.patch.object(tool.subprocess, "run") as run, \
                mock.patch.object(tool, "feed_answers", return_value=False), self.assertRaises(tool.Stop):
            tool.start(self.args("start", "--rom", str(self.rom), "--again"))

        run.assert_not_called()

    def test_read_prints_the_log_and_the_rows_and_writes_nothing(self):
        # Arrange
        self.started()
        layout = checks.Layout(self.work)
        layout.updates.mkdir(parents=True)
        (layout.updates / "log.txt").write_text("1000 build 1300: signature check: 12 ms\n")
        before = sorted(self.work.rglob("*"))

        # Act
        with mock.patch.object(tool.installed, "log_shown", return_value=""):
            tool.read(self.args("read"))

        # Assert
        said = self.out.getvalue()
        self.assertIn("signature time: met", said)
        self.assertIn("system log: unread", said)
        self.assertEqual(sorted(self.work.rglob("*")), before)


if __name__ == "__main__":
    unittest.main()
