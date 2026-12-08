"""Tests of test_sentry_macos.py's parsing and refusals, on any host (MAC-005 Task 5)."""
import gzip
import json
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_sentry_macos as smoke  # noqa: E402

GAME = "/Volumes/x/Iron Sights.app/Contents/MacOS/IronSights"
UUID = "29bec379-aa92-3210-8414-a5c99b5b5897"


def envelope(event: dict, gzipped: bool = False) -> bytes:
    body = b"\n".join([b'{"dsn":"x"}', b'{"type":"event","length":1}', json.dumps(event).encode(), b""])
    return gzip.compress(body) if gzipped else body


def event_with(frames: list, image_addr: str = "0x1000", size: int = 0x1000) -> dict:
    return {"debug_meta": {"images": [
                {"code_file": "/usr/lib/libSystem.B.dylib", "debug_id": "0", "image_addr": "0x9000", "image_size": 16},
                {"code_file": GAME, "debug_id": UUID, "image_addr": image_addr, "image_size": size}]},
            "exception": {"values": [{"stacktrace": {"frames": [{"instruction_addr": f} for f in frames]}}]}}


class DwarfUuid(unittest.TestCase):
    def test_the_arm64_uuid_is_read_in_lower_case(self):
        # Arrange
        text = "UUID: 29BEC379-AA92-3210-8414-A5C99B5B5897 (arm64) /tree/symbols/IronSights.dSYM/x\n"
        # Act
        found = smoke.dwarf_uuid(text)
        # Assert
        self.assertEqual(found, UUID)

    def test_output_without_an_arm64_uuid_is_refused(self):
        # Arrange
        text = "UUID: 29BEC379-AA92-3210-8414-A5C99B5B5897 (x86_64) /tree/x\n"
        # Act / Assert
        with self.assertRaises(ValueError):
            smoke.dwarf_uuid(text)


class EnvelopeEvent(unittest.TestCase):
    def test_the_event_item_is_read(self):
        # Arrange
        body = envelope({"level": "fatal"})
        # Act
        event = smoke.envelope_event(body)
        # Assert
        self.assertEqual(event, {"level": "fatal"})

    def test_a_gzipped_envelope_is_read(self):
        # Arrange
        body = envelope({"level": "fatal"}, gzipped=True)
        # Act
        event = smoke.envelope_event(body)
        # Assert
        self.assertEqual(event, {"level": "fatal"})

    def test_an_envelope_without_an_event_is_refused(self):
        # Arrange
        body = b'{"dsn":"x"}\n{"type":"session"}\n{}\n'
        # Act / Assert
        with self.assertRaises(ValueError):
            smoke.envelope_event(body)


class GameImage(unittest.TestCase):
    def test_a_frame_inside_the_game_image_passes(self):
        # Arrange
        event = event_with(["0x9004", "0x1800"])
        # Act
        image = smoke.game_image(event, UUID)
        # Assert
        self.assertEqual(image["code_file"], GAME)

    def test_frames_only_outside_the_game_image_fail(self):
        # Arrange
        event = event_with(["0x9004", "0x2000"])
        # Act / Assert
        with self.assertRaises(AssertionError):
            smoke.game_image(event, UUID)

    def test_a_debug_id_other_than_the_dsyms_fails(self):
        # Arrange
        event = event_with(["0x1800"])
        changed = UUID[:-2] + "98"
        # Act / Assert
        with self.assertRaises(AssertionError):
            smoke.game_image(event, changed)


class Cases(unittest.TestCase):
    def test_there_are_nine_cases_with_linuxs_names_and_the_image(self):
        # Arrange / Act
        names = [case.name for case in smoke.CASES]
        # Assert
        self.assertEqual(names, ["enabled", "healthy", "optout", "toggle-off", "override-off", "missing-sdk",
                                 "symlink-cache", "offline-retry", "image"])

    def test_three_cases_upload_once(self):
        # Arrange / Act
        uploading = {case.name for case in smoke.CASES if case.uploads}
        # Assert
        self.assertEqual(uploading, {"enabled", "offline-retry", "image"})

    def test_three_cases_exit_zero(self):
        # Arrange / Act
        clean = {case.name for case in smoke.CASES if case.exits_zero}
        # Assert
        self.assertEqual(clean, {"healthy", "missing-sdk", "symlink-cache"})

    def test_only_the_image_case_runs_from_the_image(self):
        # Arrange / Act
        in_place = {case.name for case in smoke.CASES if case.from_image}
        # Assert
        self.assertEqual(in_place, {"image"})


class Environment(unittest.TestCase):
    def test_a_run_reports_to_the_loopback_receiver_with_reporting_allowed(self):
        # Arrange
        inherited = {"PATH": "/usr/bin", "GE_NOINPUT": "1", "GE_SENTRY_DSN": "https://real@sentry.io/1"}
        # Act
        env = smoke.case_environment(inherited, 5000, Path("/w/home of a player"))
        # Assert
        self.assertEqual(env["GE_SENTRY_DSN"], "http://public@127.0.0.1:5000/1")
        self.assertEqual(env["GE_SENTRY_ENVIRONMENT"], "macos-ci-smoke")
        self.assertNotIn("GE_NOINPUT", env)
        self.assertEqual(env["HOME"], "/w/home of a player")
        self.assertEqual(env["GE_WINDOW_HIDDEN"], "1")

    def test_an_environment_without_the_loopback_dsn_is_refused(self):
        # Arrange
        env = {"HOME": "/w/home"}
        # Act
        problems = smoke.dsn_problems(env)
        # Assert
        self.assertTrue(problems)

    def test_a_dsn_off_the_machine_is_refused(self):
        # Arrange
        env = {"GE_SENTRY_DSN": "https://key@o1.ingest.us.sentry.io/2"}
        # Act
        problems = smoke.dsn_problems(env)
        # Assert
        self.assertTrue(problems)

    def test_the_loopback_dsn_passes(self):
        # Arrange
        env = {"GE_SENTRY_DSN": "http://public@127.0.0.1:5000/1"}
        # Act
        problems = smoke.dsn_problems(env)
        # Assert
        self.assertEqual(problems, [])


class Helpers(unittest.TestCase):
    def test_the_helper_the_run_started_is_found_while_it_runs(self):
        # Arrange: before its arguments are readable ps shows only its name
        listing = (" 9 1 /w/a copy/Iron Sights.app/Contents/MacOS/IronSights --test-crash-reporting\n"
                   " 10 9 (sentry-crash)\n"
                   " 11 8 (sentry-crash)\n")
        # Act
        pids = smoke.helper_processes(9, listing)
        # Assert
        self.assertEqual(pids, [10])

    def test_a_helper_left_after_the_game_is_found_by_its_argument(self):
        # Arrange: the SDK starts it bare, with the game's pid first; launchd adopts it
        listing = (" 10 1 sentry-crash 9 20b195300 5 8 4\n"
                   " 11 1 sentry-crash 99 20b195300 5 8 4\n")
        # Act
        pids = smoke.helper_processes(9, listing)
        # Assert
        self.assertEqual(pids, [10])

if __name__ == "__main__":
    unittest.main()
