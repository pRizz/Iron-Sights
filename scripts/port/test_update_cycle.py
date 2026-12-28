"""ROM-free checks of update_cycle_checks.py (FORK-095, UPD-004): layouts and verdicts."""
import contextlib
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest import mock
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_identity  # noqa: E402
import package_macos_archive as archive_form  # noqa: E402
import update_cycle  # noqa: E402
import update_cycle_checks as checks  # noqa: E402
import update_cycle_macos as mac  # noqa: E402

ROM = b"not a rom" * 10
TAG = "build-500.1-0123456789ab"


def files(flavor, build):
    names = {"IronSights": b"exe %d" % build, checks.EDITED: b"controls\n", "Data/README.txt": b"readme\n",
             "build-info.json": json.dumps({"build_number": build}).encode(),
             package_identity.NAME: package_identity.text(flavor)}
    names[package_identity.SUMS] = package_identity.sums(names).encode()
    return names


def zip_of(entries, top=""):
    out = io.BytesIO()
    with zipfile.ZipFile(out, "w") as archive:
        for name, data in entries.items():
            archive.writestr(top + name, data)
    return out.getvalue()


def tar_of(entries, top):
    out = io.BytesIO()
    with tarfile.open(fileobj=out, mode="w:gz") as archive:
        for name, data in entries.items():
            info = tarfile.TarInfo(top + name)
            info.size = len(data)
            archive.addfile(info, io.BytesIO(data))
    return out.getvalue()


def install(game, entries):
    """What a confirmed install leaves: the new package's files."""
    for name, data in entries.items():
        (game / name).parent.mkdir(parents=True, exist_ok=True)
        (game / name).write_bytes(data)


MAC = "macos-arm64-app"


def app_files(build):
    """A release's app as package_macos_archive takes it: path to (bytes, executable)."""
    return {"Contents/MacOS/IronSights": (b"exe %d" % build, True),
            "Contents/Resources/build-info.json": (json.dumps({"build_number": build}).encode(), False),
            "Contents/Resources/gamecontrollerdefault.txt": (b"controls\n", False)}


def completed(status=0, out=""):
    return subprocess.CompletedProcess([], status, out, "")


AUTOMATIC_LOG = (f"1 build 100: looking for a build to install at launch\n"
                 f"2 build 100: installed (installed: {TAG})\n3 build 100: restarted into the installed build\n"
                 f"4 build 101: start 1 of build 101 after its install\n"
                 f"5 build 101: build 101 reached the legal screen; the previous build's files are removed\n")
NOTIFY_LOG = ("1 build 100: checking for a newer build at launch\n"
              "2 build 100: available (a newer build is available: 101)\n")


class Layout(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.case = Path(self.temp.name) / "case"

    def tearDown(self):
        self.temp.cleanup()

    def test_kinds(self):
        self.assertEqual(checks.kind("windows-x64-zip"), "zip")
        self.assertEqual(checks.kind("linux-i686-tar"), "tar")
        self.assertEqual(checks.kind("linux-x86_64-appimage"), "appimage")
        self.assertEqual(checks.kind("steamdeck-i686"), "deck")
        self.assertEqual(checks.kind(MAC), "app")
        with self.assertRaises(ValueError):
            checks.kind("macos-app")

    def test_tarball_loses_its_top_folder_and_gets_player_data(self):
        data = tar_of(files("linux-i686-tar", 100), "Iron-Sights-linux-i686/")
        before = checks.lay_out(self.case, "linux-i686-tar", "automatic", "x.tar.gz", data, ROM, 100)
        game = self.case / "game"
        self.assertTrue((game / "IronSights").is_file())
        self.assertEqual((game / checks.ROM).read_bytes(), ROM)
        self.assertIn("mode=automatic", (game / "midas.ini").read_text())
        self.assertTrue((game / checks.EDITED).read_bytes().endswith(checks.EDIT_MARK))
        self.assertEqual(before["build"], 100)
        self.assertEqual(json.loads((self.case / "before.json").read_text()), before)

    def test_appimage_data_goes_to_its_xdg_folder(self):
        checks.lay_out(self.case, "linux-x86_64-appimage", "notify", "a.AppImage", b"image", ROM, 100)
        self.assertEqual((self.case / "game/a.AppImage").read_bytes(), b"image")
        self.assertTrue((self.case / "xdg/iron-sights" / checks.ROM).is_file())
        self.assertFalse((self.case / "game/Data").exists())

    def test_tar_links_are_refused(self):
        out = io.BytesIO()
        with tarfile.open(fileobj=out, mode="w:gz") as archive:
            link = tarfile.TarInfo("top/lib/libx.so")
            link.type, link.linkname = tarfile.SYMTYPE, "libx.so.1"
            archive.addfile(link)
        with self.assertRaises(ValueError):
            checks.unpack("p.tar.gz", out.getvalue(), self.case)


class Verdicts(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.case = Path(self.temp.name) / "case"

    def tearDown(self):
        self.temp.cleanup()

    def zip_case(self, mode):
        return checks.lay_out(self.case, "windows-x86-zip", mode, "w.zip", zip_of(files("windows-x86-zip", 100)),
                              ROM, 100)

    def test_finished(self):
        self.assertFalse(checks.finished(AUTOMATIC_LOG.splitlines(True)[1], "automatic"))
        self.assertTrue(checks.finished(AUTOMATIC_LOG, "automatic"))
        self.assertTrue(checks.finished("1 build 100: failed (no network)\n", "automatic"))
        self.assertTrue(checks.finished(NOTIFY_LOG, "notify"))
        self.assertFalse(checks.finished("", "notify"))

    def test_automatic_install_passes(self):
        before = self.zip_case("automatic")
        game = self.case / "game"
        edited = (game / checks.EDITED).read_bytes()
        install(game, files("windows-x86-zip", 101))
        (game / (checks.EDITED + ".edited")).write_bytes(edited)
        results = checks.verdict(self.case, before, AUTOMATIC_LOG)
        self.assertTrue(all(results.values()), results)

    def test_automatic_catches_a_left_old_file_and_changed_save(self):
        before = self.zip_case("automatic")
        game = self.case / "game"
        install(game, files("windows-x86-zip", 101))
        (game / "IronSights.old").write_bytes(b"old")
        (game / "Data/Saves/cycle-check.txt").write_bytes(b"lost")
        results = checks.verdict(self.case, before, AUTOMATIC_LOG)
        self.assertFalse(results["no .old file is left"])
        self.assertFalse(results["player data is unchanged (ROM, save, packs)"])
        self.assertFalse(results["the edited file was kept as .edited"])

    def test_automatic_without_install_fails(self):
        before = self.zip_case("automatic")
        results = checks.verdict(self.case, before, "1 build 100: failed (no network)\n")
        self.assertFalse(results["the launch installed a newer release"])
        self.assertFalse(results["the program files are the new package's"])

    def test_notify_passes_and_catches_an_install(self):
        before = self.zip_case("notify")
        self.assertTrue(all(checks.verdict(self.case, before, NOTIFY_LOG).values()))
        install(self.case / "game", files("windows-x86-zip", 101))
        self.assertFalse(checks.verdict(self.case, before, NOTIFY_LOG)["nothing was installed"])

    def test_appimage_automatic_compares_the_image(self):
        before = checks.lay_out(self.case, "linux-i686-appimage", "automatic", "a.AppImage", b"old", ROM, 100)
        (self.case / "game/a.AppImage").write_bytes(b"new")
        new_sha = checks.sha256(b"new")
        self.assertTrue(all(checks.verdict(self.case, before, AUTOMATIC_LOG, new_sha).values()))
        self.assertFalse(checks.verdict(self.case, before, AUTOMATIC_LOG, checks.sha256(b"other"))[
            "the AppImage is the new release's"])


class Tool(unittest.TestCase):
    def test_listed_sha_and_commands(self):
        sums = b"aa" * 32 + b"  Iron-Sights-linux-i686.tar.gz\n" + b"bb" * 32 + b" *x.AppImage\n"
        self.assertEqual(update_cycle.listed_sha(sums, "Iron-Sights-linux-i686.tar.gz"), "aa" * 32)
        self.assertIsNone(update_cycle.listed_sha(sums, "missing.zip"))
        self.assertIn("exec sh run.sh", update_cycle.linux_command("steamdeck-x86_64", "p.zip"))
        self.assertIn("./a.AppImage", update_cycle.linux_command("linux-i686-appimage", "a.AppImage"))

    def test_every_default_flavor_is_laid_out_and_started(self):
        for flavor in update_cycle.selected_flavors(None):
            with self.subTest(flavor), tempfile.TemporaryDirectory() as folder:
                # Arrange
                package, entries = package_identity.FLAVORS[flavor][0], files(flavor, 100)
                app = checks.kind(flavor) == "app"
                data = (archive_form.update_archive_bytes(app_files(100)) if app
                        else b"image" if package.endswith(".AppImage") else zip_of(entries) if package.endswith(".zip")
                        else tar_of(entries, "top/"))
                # Act
                before = checks.lay_out(Path(folder) / "case", flavor, "automatic", package, data, ROM, 100)
                started = app or flavor.startswith("windows-") or update_cycle.linux_command(flavor, package)
                # Assert
                self.assertEqual(before["flavor"], flavor)
                self.assertTrue(started)

    def test_the_default_on_a_mac_is_every_flavor(self):
        with mock.patch.object(sys, "platform", "darwin"):
            self.assertEqual(set(update_cycle.selected_flavors(None)), set(package_identity.FLAVORS))

    def test_the_default_elsewhere_leaves_the_macs_flavor_out(self):
        for platform in ("win32", "linux"):
            with self.subTest(platform), mock.patch.object(sys, "platform", platform):
                self.assertEqual(set(package_identity.FLAVORS) - set(update_cycle.selected_flavors(None)), {MAC})

    def test_selected_refuses_unknown_names(self):
        self.assertEqual(update_cycle.selected(None, checks.MODES, "mode"), list(checks.MODES))
        with self.assertRaises(SystemExit):
            update_cycle.selected("automatic,sometimes", checks.MODES, "mode")


@unittest.skipIf(os.name == "nt", "Windows has no executable bit or pwd, and runs no Mac case")
class MacCase(unittest.TestCase):
    """A Mac case laid out from release 100, with no Mac tool run."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.work = Path(temporary.name).resolve()
        self.case = self.work / "cases" / f"{MAC}-automatic"
        self.app = self.case / "game/Iron Sights.app"

    def lay_out(self, mode="automatic"):
        data = archive_form.update_archive_bytes(app_files(100))
        return checks.lay_out(self.case, MAC, mode, "m.tar.gz", data, ROM, 100)

    def install(self, build):
        for name, (data, _) in app_files(build).items():
            (self.app / name).write_bytes(data)

    def verdict(self, before, log, new=101, signed=True):
        return checks.verdict(self.case, before, log, maybe_new_files=app_files(new), signed=signed)


class MacLayout(MacCase):
    def test_the_app_is_in_a_folder_of_its_own_and_the_data_beside_it(self):
        # Act
        before = self.lay_out()

        # Assert
        self.assertEqual([path.name for path in (self.case / "game").iterdir()], ["Iron Sights.app"])
        self.assertEqual((self.case / "data" / checks.ROM).read_bytes(), ROM)
        self.assertIn("mode=automatic", (self.case / "data/midas.ini").read_text())
        self.assertTrue((self.case / "data" / checks.EDITED).read_bytes().endswith(checks.EDIT_MARK))
        self.assertEqual(before["build"], 100)

    def test_the_games_executable_bit_is_kept(self):
        # Act
        self.lay_out()

        # Assert
        self.assertTrue(os.access(self.app / "Contents/MacOS/IronSights", os.X_OK))

    def test_the_app_holds_exactly_the_releases_files(self):
        # Act
        self.lay_out()

        # Assert
        self.assertEqual(archive_form.bundle_files(self.app).keys(), app_files(100).keys())


class MacVerdicts(MacCase):
    def failed(self, results):
        return [name for name, ok in results.items() if not ok]

    def test_an_automatic_install_passes(self):
        before = self.lay_out()
        self.install(101)
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), [])

    def test_an_app_that_is_not_the_new_releases_fails(self):
        before = self.lay_out()
        self.install(101)
        (self.app / "Contents/MacOS/IronSights").write_bytes(b"something else")
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), ["the app is the new release's"])

    def test_a_broken_signature_fails(self):
        before = self.lay_out()
        self.install(101)
        results = self.verdict(before, AUTOMATIC_LOG, signed=False)
        self.assertEqual(self.failed(results), ["the app's signature is valid"])

    def test_a_changed_controller_file_fails(self):
        before = self.lay_out()
        self.install(101)
        (self.case / "data" / checks.EDITED).write_bytes(b"replaced")
        self.assertEqual(self.failed(self.verdict(before, AUTOMATIC_LOG)), ["the edited file is untouched"])

    def test_notify_passes(self):
        before = self.lay_out("notify")
        self.assertEqual(self.failed(self.verdict(before, NOTIFY_LOG)), [])

    def test_notify_catches_an_install(self):
        before = self.lay_out("notify")
        self.install(101)
        self.assertIn("nothing was installed", self.failed(self.verdict(before, NOTIFY_LOG)))

    def test_a_move_ends_the_wait_and_fails(self):
        before = self.lay_out()
        self.install(101)
        log = AUTOMATIC_LOG + "6 build 100: moving to /Applications/Iron Sights.app without asking\n"
        self.assertTrue(checks.finished("1 build 100: moving to /x without asking\n", "automatic"))
        self.assertIn("the app did not move", self.failed(self.verdict(before, log)))


class MacStart(MacCase):
    def tools(self, verify=0, attributes=""):
        """subprocess.run standing in for codesign, xattr and ps."""
        def run(command, **_):
            name = Path(str(command[0])).name
            return completed(verify) if name == "codesign" else completed(0, attributes if name == "xattr" else "")
        return mock.patch.object(mac.subprocess, "run", side_effect=run)

    def refusal(self, **tools):
        self.lay_out()
        with mock.patch.object(sys, "platform", "darwin"), self.tools(**tools):
            return mac.refusal(self.case)

    def test_a_sound_case_is_not_refused(self):
        self.assertIsNone(self.refusal())

    def test_a_quarantined_app_is_refused(self):
        self.assertIn("quarantine", self.refusal(attributes="x: com.apple.quarantine: 0081;\n"))

    def test_an_app_whose_signature_does_not_verify_is_refused(self):
        self.assertIn("codesign", self.refusal(verify=1))

    def test_an_app_the_updater_could_not_replace_is_refused(self):
        with mock.patch.object(mac.os, "access", return_value=False):
            self.assertIn("could move itself", self.refusal())

    def test_a_case_inside_a_folder_of_the_owners_is_refused(self):
        for folder in mac.owners_folders():
            with self.subTest(str(folder)), mock.patch.object(sys, "platform", "darwin"):
                self.assertIn(str(folder), mac.refusal(folder / "update-cycle/cases/x"))

    def test_another_system_is_refused(self):
        with mock.patch.object(sys, "platform", "linux"):
            self.assertIn("on a Mac", mac.refusal(self.case))

    def test_a_refused_case_starts_nothing(self):
        before = self.lay_out()
        with mock.patch.object(mac, "refusal", return_value="it is quarantined"), \
                mock.patch.object(mac.subprocess, "Popen", side_effect=AssertionError("it started")), \
                self.assertRaisesRegex(SystemExit, "not started: it is quarantined"):
            update_cycle.start_case(self.case, before, "image")

    def test_the_games_environment_has_no_test_switch_and_its_own_folders(self):
        inherited = {"GE_FRAMES": "1", "GE_NOUPDATE": "1", "GE_UPDATE_TEST_DOWNLOADS": "x", "HOME": "/Users/x",
                     "GE_DATA_ROOT": "/elsewhere", "PATH": "/bin"}

        env = mac.environment(inherited, self.case)

        self.assertEqual([name for name in env if name == "GE_FRAMES" or name == "GE_NOUPDATE"
                          or name.startswith("GE_UPDATE_TEST")], [])
        self.assertEqual(env["GE_DATA_ROOT"], str(self.case / "data"))
        self.assertEqual(env["HOME"], str(self.case / "home"))
        self.assertEqual((env["GE_WINDOW_HIDDEN"], env["SDL_MAC_BACKGROUND_APP"], env["PATH"]), ("1", "1", "/bin"))


class Game:
    """A Popen standing in for the game: at its start it writes LOG and, after an install, build 101."""

    def __init__(self, case_test, log):
        self.case_test, self.log, self.killed, self.commands = case_test, log, False, []

    def __call__(self, command, **_):
        self.commands.append(command)
        updates = self.case_test.case / "data/Data/Updates"
        updates.mkdir(parents=True, exist_ok=True)
        (updates / "log.txt").write_text(self.log)
        if "installed (installed:" in self.log:
            self.case_test.install(101)
        return self

    def poll(self):
        return -9 if self.killed else None

    def kill(self):
        self.killed = True

    def wait(self, timeout=None):
        return -9


class MacRun(MacCase):
    def run_case(self, log, timeout=60):
        """update_cycle.run_case with the download, the game and the Mac's tools stood in for."""
        self.lay_out()
        self.slept, game, printed = [], Game(self, log), io.StringIO()
        release = archive_form.update_archive_bytes(app_files(101))
        with mock.patch.object(sys, "platform", "darwin"), \
                mock.patch.object(update_cycle, "package_of", return_value=("m.tar.gz", release)) as fetched, \
                mock.patch.object(mac.subprocess, "Popen", game), \
                mock.patch.object(mac.subprocess, "run", return_value=completed()), \
                mock.patch.object(update_cycle.time, "sleep", self.slept.append), contextlib.redirect_stdout(printed):
            record = update_cycle.run_case(self.work, self.case, "image", timeout)
        return record, game, fetched, printed.getvalue()

    def test_an_update_in_place_passes_and_the_game_is_ended(self):
        record, game, fetched, _ = self.run_case(AUTOMATIC_LOG)

        self.assertEqual([name for name, ok in record["checks"].items() if not ok], [])
        self.assertEqual(game.commands, [[str(self.app / "Contents/MacOS/IronSights")]])
        self.assertTrue(game.killed)
        self.assertEqual(fetched.call_args.args[1:], (TAG, MAC))

    def test_a_move_ends_the_game_with_no_grace(self):
        self.run_case("1 build 100: moving to /Applications/Iron Sights.app without asking\n")

        self.assertEqual(self.slept, [])

    def test_a_finished_run_waits_for_the_confirmations_deletions(self):
        self.run_case(AUTOMATIC_LOG)

        self.assertEqual(self.slept, [2])

    def test_the_deadline_fails_the_case_and_names_the_last_line(self):
        record, game, _, printed = self.run_case("1 build 100: looking for a build to install at launch\n",
                                                 timeout=0)

        self.assertFalse(record["checks"]["the run ended within its deadline"])
        self.assertIn("0 s passed waiting for the updater to finish (automatic); its log's last line: "
                      "1 build 100: looking for a build", printed)
        self.assertTrue(game.killed)


if __name__ == "__main__":
    unittest.main()
