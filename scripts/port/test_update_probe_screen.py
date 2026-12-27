"""Tests for the update probe's window watch (UPD-007 Task 1): how the helper's listing is read and what
of it fails a case. The helper itself needs a Mac's window server, so its output is given here as text,
with made-up owners.

They start nothing and need no Mac, so CI's tests job runs them on Linux.
"""
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import update_probe_core as core  # noqa: E402  (beside this file)
import update_probe_screen as screen  # noqa: E402

BEFORE = ["Dock", "Window Server", "Window Server", "Made Up Editor"]


def listing(*samples: list[str]) -> str:
    """The helper's output for SAMPLES, each the owners of its windows, 100 ms apart from 1000 on."""
    text = ""
    for number, owners in enumerate(samples):
        text += f"sample\t{1000 + 100 * number}\n" + "".join(f"window\t7\t25\t{owner}\n" for owner in owners)
    return text


class ScreenRow(unittest.TestCase):
    """The probe starts at 1050, between the first sample and the second."""

    def row(self, *samples: list[str]) -> core.Row:
        return screen.screen_row(screen.parse_samples(listing(*samples)), 1050)

    def test_no_change_agrees(self):
        # Act and assert
        self.assertIs(self.row(BEFORE, BEFORE).agrees, True)

    def test_an_owner_that_gains_a_window_is_a_failure(self):
        # Act and assert
        self.assertIs(self.row(BEFORE, BEFORE + ["Made Up Editor"]).agrees, False)

    def test_a_new_owner_is_a_failure(self):
        # Act and assert
        self.assertIs(self.row(BEFORE, BEFORE + ["UserNotificationCenter"]).agrees, False)

    def test_a_window_that_was_gone_again_is_a_failure(self):
        # Act and assert
        self.assertIs(self.row(BEFORE, BEFORE + ["tccd"], BEFORE).agrees, False)

    def test_a_window_that_closes_is_no_failure(self):
        # Act and assert
        self.assertIs(self.row(BEFORE, BEFORE[:-1]).agrees, True)

    def test_the_probe_the_dock_and_the_window_server_may_gain(self):
        for owner in (core.NAME, core.EXECUTABLE, "Dock", "Window Server"):
            with self.subTest(owner=owner):
                # Act and assert
                self.assertIs(self.row(BEFORE, BEFORE + [owner]).agrees, True)

    def test_what_those_three_had_is_reported(self):
        # Act
        said = self.row(BEFORE, BEFORE + ["Dock", core.NAME]).system

        # Assert
        self.assertIn("the probe 0 before, 1 at most; the Dock 1 before, 2 at most;"
                      " the Window Server 2 before, 2 at most", said)

    def test_the_row_does_not_name_an_application(self):
        # Act
        said = self.row(BEFORE, BEFORE + ["Made Up Editor"]).system

        # Assert
        self.assertEqual(("Made Up" in said, "another application" in said), (False, True))

    def test_the_row_names_a_system_owner(self):
        # Act and assert
        self.assertIn("UserNotificationCenter", self.row(BEFORE, BEFORE + ["UserNotificationCenter"]).system)

    def test_no_sample_before_or_after_the_start_is_a_failure(self):
        for text, started in (("", 1050), (listing(BEFORE), 1050), (listing(BEFORE), 900)):
            with self.subTest(started=started, empty=not text):
                # Act and assert
                self.assertIs(screen.screen_row(screen.parse_samples(text), started).agrees, False)


class Reading(unittest.TestCase):
    def test_a_line_that_is_not_the_helpers_is_refused(self):
        # Act and assert
        with self.assertRaises(core.ProbeFailed):
            screen.parse_samples("sample\t1\nother\n")

    def test_a_gain_is_told_with_its_layer_and_time(self):
        # Arrange
        samples = screen.parse_samples(listing(BEFORE, BEFORE, BEFORE + ["tccd"]))

        # Act
        gains = screen.gains(samples, 1050)

        # Assert
        self.assertEqual(gains, [screen.Gain("tccd", 0, 1, (25,), 1200)])


if __name__ == "__main__":
    unittest.main()
