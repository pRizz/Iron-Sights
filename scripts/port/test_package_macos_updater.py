"""Tests for what the Mac's tools say of a build with the in-game updater (UPD-006 Task 5).

ROM-free and without Mac tools, so CI's tests job runs them on Linux too, beside
test_package_macos.py.
"""
import contextlib
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import macos_build  # noqa: E402  (beside this file)
import macos_platform_cases as cases  # noqa: E402
import package_identity  # noqa: E402
import package_macos  # noqa: E402
import package_macos_checks as checks  # noqa: E402

LOCAL_LINE = "ge: update: a local build never updates; this copy cannot update itself"


class Folder(unittest.TestCase):
    """A test with a folder of its own, self.folder."""

    def setUp(self):
        temporary = tempfile.TemporaryDirectory(prefix="mac updater ")
        self.addCleanup(temporary.cleanup)
        self.folder = Path(temporary.name)


def packager(arguments: list) -> tuple:
    """package_macos.main's exit status and errors for ARGUMENTS, as on a Mac without an identity."""
    errors = io.StringIO()
    environment = {name: value for name, value in os.environ.items() if name != "MACOS_SIGNING_IDENTITY"}
    with mock.patch.object(sys, "platform", "darwin"), mock.patch.dict(os.environ, environment, clear=True), \
            contextlib.redirect_stderr(errors), contextlib.redirect_stdout(io.StringIO()):
        status = package_macos.main([str(argument) for argument in arguments])
    return status, errors.getvalue()


class UpdaterTrees(Folder):
    def refusal(self, cache: str) -> tuple:
        """The packager's status and errors for a tree whose CMake cache holds CACHE."""
        (self.folder / "CMakeCache.txt").write_text(cache)
        with mock.patch.object(package_macos, "make_bundle", side_effect=AssertionError("it made a bundle")):
            return packager(["--build", self.folder, "--output", self.folder / "dist"])

    def test_a_release_tree_with_the_updater_is_packed(self):
        # Arrange: as macos_build.py configures and builds it
        (self.folder / "CMakeCache.txt").write_text("GE_VIDEO:BOOL=ON\nGE_MAC_UPDATER:BOOL=ON\nGE_UPDATE_TEST:BOOL=OFF\n")
        (self.folder / checks.EXECUTABLE).write_bytes(b"\0%s" + package_macos.UPDATER_MARK + b"\0")
        stop = ValueError("make_bundle was asked")

        # Act
        with mock.patch.object(package_macos, "make_bundle", side_effect=stop):
            status, errors = packager(["--build", self.folder, "--output", self.folder / "dist"])

        # Assert
        self.assertEqual((status, errors), (1, f"package_macos: {stop}\n"))

    def test_an_updater_test_build_is_refused(self):
        # Act
        status, errors = self.refusal("GE_VIDEO:BOOL=ON\nGE_UPDATE_TEST:BOOL=ON\n")

        # Assert
        self.assertEqual(status, 1)
        self.assertEqual(errors, f"package_macos: {self.folder.resolve()} is an updater test build "
                                 "(GE_UPDATE_TEST=ON): it is never shipped\n")

    def test_any_value_cmake_takes_for_true_is_refused(self):
        # CMake compares NOTFOUND with regard to case, so the small form is on (measured)
        for value in ("2", "on", "Yes", "anything", "notfound", "x-notfound"):
            with self.subTest(value):
                # Act
                status, errors = self.refusal(f"GE_UPDATE_TEST:BOOL={value}\n")

                # Assert
                self.assertEqual(status, 1)
                self.assertIn(f"(GE_UPDATE_TEST={value})", errors)

    def test_a_value_cmake_takes_for_false_is_not_refused(self):
        for value in ("OFF", "off", "0", "No", "FALSE", "n", "IGNORE", "NOTFOUND", "X-NOTFOUND", ""):
            with self.subTest(value):
                # Arrange
                (self.folder / "CMakeCache.txt").write_text(f"GE_UPDATE_TEST:BOOL={value}\n")

                # Act and assert: it returns
                package_macos.refuse_update_test_tree(self.folder)

    def test_a_tree_without_the_option_is_not_refused(self):
        # Arrange
        (self.folder / "CMakeCache.txt").write_text("GE_VIDEO:BOOL=ON\n")
        (self.folder / checks.EXECUTABLE).write_bytes(b"a game without it")

        # Act and assert: it returns
        package_macos.refuse_update_test_tree(self.folder)

    def test_a_game_holding_a_test_switch_is_refused_whatever_the_cache_says(self):
        # Arrange: a release's updater is in it too
        (self.folder / checks.EXECUTABLE).write_bytes(package_macos.UPDATER_MARK + b"\0GE_UPDATE_TEST_DOWNLOADS\0")

        # Act
        status, errors = self.refusal("GE_MAC_UPDATER:BOOL=ON\nGE_UPDATE_TEST:BOOL=OFF\n")

        # Assert
        self.assertEqual(status, 1)
        self.assertEqual(errors, f"package_macos: {self.folder.resolve() / checks.EXECUTABLE} is an updater"
                                 " test build, whatever the tree's cache says: it is never shipped\n")

    def test_a_game_that_cannot_be_read_is_refused(self):
        # Arrange
        (self.folder / checks.EXECUTABLE).write_bytes(b"a game")
        denied = PermissionError(13, "Permission denied")

        # Act
        with mock.patch.object(Path, "read_bytes", side_effect=denied):
            status, errors = self.refusal("GE_VIDEO:BOOL=ON\n")

        # Assert
        self.assertEqual(status, 1)
        self.assertEqual(errors, f"package_macos: {self.folder.resolve() / checks.EXECUTABLE} cannot be read,"
                                 " so it may be an updater test build: Permission denied\n")

    def test_the_game_is_read_once(self):
        # Arrange
        (self.folder / checks.EXECUTABLE).write_bytes(b"a game")

        # Act
        with mock.patch.object(Path, "read_bytes", return_value=b"a game") as read:
            package_macos.refuse_update_test_tree(self.folder)

        # Assert
        self.assertEqual(read.call_count, 1)

    def test_the_mark_is_in_the_updaters_source_and_no_other(self):
        # Act
        holders = [path.name for folder in ("port", "src") for path in (checks.ROOT / folder).rglob("*.c*")
                   if path.is_file() and package_macos.UPDATER_MARK in path.read_bytes()]

        # Assert
        self.assertEqual(holders, ["port_update_ui.c"])

    def test_the_bundles_own_refusals_leave_a_test_build_to_the_command_line(self):
        # Arrange: the end-to-end run packages a test build with make_bundle
        (self.folder / "CMakeCache.txt").write_text(
            "GE_VIDEO:BOOL=ON\nGE_MAC_UPDATER:BOOL=ON\nGE_UPDATE_TEST:BOOL=ON\n")
        lipo = subprocess.CompletedProcess([], 0, "arm64\n", "")

        # Act
        with mock.patch.object(checks, "output", return_value=lipo), self.assertRaises(ValueError) as caught:
            package_macos.refuse_unshippable_tree(self.folder, "26.0")

        # Assert: it got as far as the tree's missing files
        self.assertIn("names architecture None", str(caught.exception))


class Defines(unittest.TestCase):
    def test_each_define_is_on_the_games_configure_line(self):
        # Act
        arguments = macos_build.game_configure_args(Path("/o"), Path("/p"), "26.0",
                                                    ["GE_MAC_UPDATER=ON", "GE_UPDATE_TEST=ON"])

        # Assert
        self.assertEqual(arguments[-2:], ["-DGE_MAC_UPDATER=ON", "-DGE_UPDATE_TEST=ON"])

    def test_without_a_define_the_line_has_the_updater_and_no_test_switch(self):
        # Act
        arguments = macos_build.game_configure_args(Path("/o"), Path("/p"), "26.0")

        # Assert
        self.assertEqual([argument for argument in arguments if "UPDATE" in str(argument)], ["-DGE_MAC_UPDATER=ON"])

    def record(self, *defines) -> dict:
        """macos-build.json's content for DEFINES, with the tools and the library stood in for."""
        with mock.patch.object(macos_build, "output_of", return_value="1"), \
                mock.patch.object(macos_build, "sha256", return_value="0"):
            return macos_build.record(Path("/p"), "26.0", *defines)

    def test_the_record_lists_the_defines(self):
        # Act and assert
        self.assertEqual(self.record(["GE_MAC_UPDATER=ON"])["defines"], ["GE_MAC_UPDATER=ON"])

    def test_the_record_of_a_plain_build_lists_none(self):
        # Act and assert
        self.assertEqual(self.record()["defines"], [])

    def test_the_command_line_gives_the_build_each_define(self):
        # Act
        with mock.patch.object(sys, "platform", "darwin"), mock.patch.object(macos_build, "build") as build:
            macos_build.main(["--define", "GE_MAC_UPDATER=ON", "--define", "GE_UPDATE_TEST=ON"])

        # Assert
        self.assertEqual(build.call_args.args[2], ["GE_MAC_UPDATER=ON", "GE_UPDATE_TEST=ON"])

    def test_a_define_without_a_name_or_a_value_is_refused(self):
        # Act and assert
        for define in ("GE_MAC_UPDATER", "=ON", "GE_MAC_UPDATER=", "-DGE_MAC_UPDATER=ON"):
            with self.subTest(define), mock.patch.object(macos_build, "build"), \
                    contextlib.redirect_stderr(io.StringIO()) as errors, self.assertRaises(SystemExit) as caught:
                macos_build.main([f"--define={define}"])
            self.assertEqual(caught.exception.code, 2)
            self.assertIn("NAME=VALUE", errors.getvalue())


class Messages(Folder):
    def test_a_renamed_image_is_named(self):
        # Arrange
        (self.folder / checks.ARCHIVE_NAME).write_bytes(b"archive")
        (self.folder / "renamed.dmg").write_bytes(b"image")
        sums = self.folder / checks.SUMS_NAME
        sums.write_text(package_macos.sums_text([self.folder / checks.ARCHIVE_NAME]))

        # Act
        problems = checks.sums_problems(sums)

        # Assert
        self.assertEqual(problems, [f"no {checks.IMAGE_NAME} beside it"])

    def test_a_failure_to_make_the_archive_is_a_message(self):
        for failure in (ValueError("Iron Sights.app holds .DS_Store"), OSError("no space left")):
            # Act
            with self.subTest(failure), mock.patch.object(package_macos, "make_bundle", return_value=self.folder), \
                    mock.patch.object(checks, "bundle_problems", return_value=[]), \
                    mock.patch.object(package_macos, "make_update_archive", side_effect=failure), \
                    mock.patch.object(package_macos, "make_image", side_effect=AssertionError("it made an image")):
                status, errors = packager(["--build", self.folder, "--output", self.folder / "dist"])

            # Assert
            self.assertEqual((status, errors), (1, f"package_macos: {checks.ARCHIVE_NAME}: {failure}\n"))

    def test_a_sound_archive_goes_on_to_the_image(self):
        # Arrange
        archive = self.folder / checks.ARCHIVE_NAME

        # Act
        with mock.patch.object(package_macos, "make_bundle", return_value=self.folder), \
                mock.patch.object(checks, "bundle_problems", return_value=[]), \
                mock.patch.object(package_macos, "make_update_archive", return_value=archive), \
                mock.patch.object(package_macos, "make_image") as make_image, \
                mock.patch.object(checks, "image_problems", return_value=[]):
            status, errors = packager(["--build", self.folder, "--output", self.folder / "dist"])

        # Assert
        self.assertEqual((status, errors), (0, ""))
        self.assertEqual(make_image.call_args.kwargs["also_listed"], (archive,))

    def test_a_bundle_naming_another_flavor_is_a_finding(self):
        # Arrange
        package = self.folder / "Contents" / checks.PACKAGE_TXT
        package.parent.mkdir(parents=True)
        package.write_bytes(package_identity.text("linux-x86_64-tar"))
        failed = subprocess.CompletedProcess([], 1, "", "no tool")

        # Act
        with mock.patch.object(checks, "output", return_value=failed):
            problems = checks.bundle_problems(self.folder, "26.0")

        # Assert
        self.assertIn(f"{checks.PACKAGE_TXT} does not name {checks.FLAVOR} as the packager writes it", problems)


class PlatformCase(Folder):
    def test_the_tree_beside_the_executable_says_whether_it_has_the_updater(self):
        video, updater = "GE_VIDEO:BOOL=ON\n", "GE_MAC_UPDATER:BOOL=ON\n"
        for cache, expected in ((video + updater, True), (video + "GE_MAC_UPDATER:BOOL=2\n", True),
                                (video + "GE_MAC_UPDATER:BOOL=OFF\n", False), (video, False),
                                ("GE_VIDEO:BOOL=OFF\n" + updater, False),
                                (video + updater + "GE_COMPARE:BOOL=ON\n", False)):
            with self.subTest(cache):
                # Arrange
                (self.folder / "CMakeCache.txt").write_text(cache)

                # Act and assert
                self.assertIs(cases.has_updater(self.folder / "IronSights"), expected)

    def test_an_executable_with_no_cache_beside_it_has_none(self):
        # Act and assert
        self.assertIs(cases.has_updater(self.folder / "IronSights"), False)

    def packaged_game(self, data: bytes) -> Path:
        """An app's executable holding DATA, with no CMake cache beside it."""
        game = self.folder / checks.BUNDLE_NAME / "Contents/MacOS" / checks.EXECUTABLE
        game.parent.mkdir(parents=True)
        game.write_bytes(data)
        return game

    def test_a_packaged_app_holding_the_updaters_mark_has_it(self):
        # Arrange
        game = self.packaged_game(b"\0%s" + package_macos.UPDATER_MARK + b"\0")

        # Act and assert
        self.assertIs(cases.has_updater(game), True)

    def test_a_packaged_app_without_the_mark_has_none(self):
        # Arrange
        game = self.packaged_game(b"a released game")

        # Act and assert
        self.assertIs(cases.has_updater(game), False)

    def test_a_build_trees_cache_answers_over_the_games_bytes(self):
        # Arrange: a tree whose cache says no, beside a game that still holds the mark
        (self.folder / "CMakeCache.txt").write_text("GE_VIDEO:BOOL=ON\nGE_MAC_UPDATER:BOOL=OFF\n")
        (self.folder / "IronSights").write_bytes(package_macos.UPDATER_MARK)

        # Act and assert
        self.assertIs(cases.has_updater(self.folder / "IronSights"), False)

    def stamped_app(self, ci: bool, dirty: bool) -> Path:
        """A packaged app's game with the updater, whose build-info.json says CI and DIRTY."""
        game = self.packaged_game(package_macos.UPDATER_MARK)
        info = game.parents[1] / "Resources/build-info.json"
        info.parent.mkdir()
        info.write_text(json.dumps({"ci": ci, "dirty": dirty}))
        return game

    def test_a_packaged_app_updates_itself_only_from_a_clean_ci_build(self):
        for ci, dirty, expected in ((True, False, True), (True, True, False), (False, False, False)):
            with self.subTest(ci=ci, dirty=dirty):
                # Arrange
                game = self.stamped_app(ci, dirty)

                # Act and assert
                self.assertIs(package_macos.updates_itself(game), expected)
                shutil.rmtree(self.folder / checks.BUNDLE_NAME)

    def test_a_build_tree_does_not_update_itself(self):
        # Arrange: one with the updater and a clean CI stamp, which is in its generated folder and in no app
        (self.folder / "CMakeCache.txt").write_text("GE_VIDEO:BOOL=ON\nGE_MAC_UPDATER:BOOL=ON\n")
        (self.folder / "generated").mkdir()
        (self.folder / "generated/build-info.json").write_text(json.dumps({"ci": True, "dirty": False}))

        # Act and assert
        self.assertIs(package_macos.updates_itself(self.folder / "IronSights"), False)

    def nothing_unasked(self, ci: bool, log: str) -> list:
        """Case (g)'s problems with a packaged app stamped CI, whose run logs LOG."""
        game = self.stamped_app(ci, dirty=False)
        context = mock.Mock(folder=self.folder, executable=game)
        context.run.return_value = mock.Mock(log=log)
        context.checked.return_value = []
        requests = self.folder / "requests"
        requests.write_text("")
        served = contextlib.nullcontext(("http://127.0.0.1:1", requests))
        with mock.patch.object(cases, "place_bundle", return_value=game), \
                mock.patch.object(cases, "fixture", return_value=served):
            return cases.case_nothing_downloads_unasked(context)

    def test_a_released_apps_silence_passes(self):
        # Act and assert: it can update itself, so it has nothing to say in a run that never checks
        self.assertEqual(self.nothing_unasked(ci=True, log="booting\n"), [])

    def test_a_released_app_that_checks_fails(self):
        # Arrange
        line = "ge: update: checking for a newer build at launch"

        # Act and assert
        self.assertEqual(self.nothing_unasked(ci=True, log=f"{line}\n"), [f"the updater ran: {line}"])

    def test_a_local_app_still_owes_its_line(self):
        # Act and assert
        self.assertEqual(self.nothing_unasked(ci=False, log=f"{LOCAL_LINE}\n"), [])

    def test_an_updater_trees_one_line_passes(self):
        # Act and assert
        self.assertEqual(cases.download_problems(f"booting\n{LOCAL_LINE}\n", [], updater=True), [])

    def test_an_updater_trees_silence_a_second_line_and_another_line_fail(self):
        for lines in ([], [LOCAL_LINE, LOCAL_LINE], ["ge: update: checking for a newer build at launch"]):
            with self.subTest(lines):
                # Act
                problems = cases.download_problems("\n".join(lines) + "\n", [], updater=True)

                # Assert
                self.assertEqual(problems, [f"the updater logged {lines}, expected one line ending "
                                            "'this copy cannot update itself'"])

    def test_an_updater_trees_request_is_named(self):
        # Act and assert
        self.assertEqual(cases.download_problems(f"{LOCAL_LINE}\n", ["/latest"], updater=True),
                         ["the fixture was asked for /latest"])


if __name__ == "__main__":
    unittest.main()
