"""Tests of notarize_macos.py's argument lists and its reading of notarytool's and spctl's text.

MAC-006 Task 2. None runs notarytool or needs a Mac: the tools' text is given as Apple's tools
print it.

    python3 scripts/port/test_notarize_macos.py
"""
import json
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import notarize_macos  # noqa: E402  (beside this file)

APP = Path("/dist/Iron Sights.app")
IMAGE = Path("/dist/Iron-Sights-macos-arm64.dmg")


def key_environment(folder: str) -> dict:
    key = Path(folder) / "AuthKey.p8"
    key.write_text("not a key\n")
    return {"MACOS_NOTARY_KEY_ID": "KEYID12345", "MACOS_NOTARY_ISSUER_ID": "issuer-uuid",
            "MACOS_NOTARY_KEY_PATH": str(key)}


class Credentials(unittest.TestCase):
    def test_a_keychain_profile_is_passed_by_name(self):
        # Arrange / Act
        arguments = notarize_macos.credential_args("iron-sights", {})
        # Assert
        self.assertEqual(arguments, ["--keychain-profile", "iron-sights"])

    def test_an_api_key_is_passed_by_its_three_variables(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            environment = key_environment(folder)
            # Act
            arguments = notarize_macos.credential_args(None, environment)
            # Assert
            self.assertEqual(arguments, ["--key", environment["MACOS_NOTARY_KEY_PATH"],
                                         "--key-id", "KEYID12345", "--issuer", "issuer-uuid"])

    def test_no_credential_is_refused(self):
        # Arrange / Act / Assert
        with self.assertRaisesRegex(ValueError, "no notary credential"):
            notarize_macos.credential_args(None, {})

    def test_an_incomplete_key_is_refused_naming_only_what_is_missing(self):
        # Arrange
        environment = {"MACOS_NOTARY_KEY_ID": "KEYID12345"}
        # Act
        with self.assertRaises(ValueError) as caught:
            notarize_macos.credential_args(None, environment)
        # Assert
        message = str(caught.exception)
        self.assertIn("MACOS_NOTARY_ISSUER_ID", message)
        self.assertNotIn("KEYID12345", message)

    def test_a_key_path_naming_no_file_is_refused(self):
        # Arrange
        environment = {"MACOS_NOTARY_KEY_ID": "K", "MACOS_NOTARY_ISSUER_ID": "I",
                       "MACOS_NOTARY_KEY_PATH": "/nonexistent/AuthKey.p8"}
        # Act / Assert
        with self.assertRaisesRegex(ValueError, "names no file"):
            notarize_macos.credential_args(None, environment)

    def test_a_printed_command_hides_every_credential_value(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            environment = key_environment(folder)
            credentials = notarize_macos.credential_args(None, environment)
            # Act
            line = notarize_macos.shown(notarize_macos.submit_args(IMAGE, credentials, 30), credentials)
            # Assert
            for value in environment.values():
                self.assertNotIn(value, line)
            self.assertIn("--key-id (hidden)", line)


class Commands(unittest.TestCase):
    def test_the_app_is_archived_with_its_parent_folder(self):
        # Arrange / Act
        arguments = notarize_macos.zip_args(APP, Path("/tmp/Iron Sights.zip"))
        # Assert
        self.assertEqual(arguments[:4], ["ditto", "-c", "-k", "--keepParent"])

    def test_a_submission_waits_with_a_limit_and_answers_in_json(self):
        # Arrange / Act
        arguments = notarize_macos.submit_args(IMAGE, ["--keychain-profile", "p"], 30)
        # Assert
        self.assertEqual(arguments[:4], ["xcrun", "notarytool", "submit", IMAGE])
        for flag in ("--wait", "--output-format"):
            self.assertIn(flag, arguments)
        self.assertEqual(arguments[arguments.index("--timeout") + 1], "30m")

    def test_an_app_is_assessed_for_running(self):
        # Arrange / Act
        arguments = notarize_macos.spctl_args(APP, "app")
        # Assert
        self.assertEqual(arguments[arguments.index("--type") + 1], "execute")

    def test_an_image_is_assessed_for_opening_by_its_own_signature(self):
        # Arrange / Act
        arguments = notarize_macos.spctl_args(IMAGE, "image")
        # Assert
        self.assertEqual(arguments[arguments.index("--type") + 1], "open")
        self.assertEqual(arguments[arguments.index("--context") + 1], "context:primary-signature")


class Submissions(unittest.TestCase):
    def test_an_accepted_submission_is_read(self):
        # Arrange
        stdout = json.dumps({"id": "2efe2717-52ef-43a5-96dc-0797e4ca1041",
                             "message": "Processing complete", "status": "Accepted"})
        # Act
        result = notarize_macos.submission(stdout)
        # Assert
        self.assertEqual(result, ("2efe2717-52ef-43a5-96dc-0797e4ca1041", "Accepted"))

    def test_an_invalid_submission_is_read(self):
        # Arrange
        stdout = "Conducting pre-submission checks...\n" + json.dumps(
            {"id": "abc", "message": "Processing complete", "status": "Invalid"})
        # Act
        result = notarize_macos.submission(stdout)
        # Assert
        self.assertEqual(result, ("abc", "Invalid"))

    def test_a_wait_that_timed_out_has_no_final_status(self):
        # Arrange
        stdout = json.dumps({"id": "abc", "message": "Timeout", "status": "In Progress"})
        # Act
        result = notarize_macos.submission(stdout)
        # Assert
        self.assertEqual(result, ("abc", "In Progress"))

    def test_no_result_at_all_gives_neither(self):
        # Arrange / Act
        result = notarize_macos.submission("Error: HTTP status code: 401. Unauthenticated.\n")
        # Assert
        self.assertEqual(result, (None, None))

    def test_the_log_lists_each_issue(self):
        # Arrange
        log = json.dumps({"status": "Invalid", "statusSummary": "Archive contains critical validation errors",
                          "issues": [{"severity": "error", "path": "Iron Sights.zip/Iron Sights.app/Contents/MacOS/sentry-crash",
                                      "message": "The executable does not have the hardened runtime enabled."}]},
                         indent=2)
        # Act
        lines = notarize_macos.log_issues(log)
        # Assert
        self.assertEqual(lines, ["error: Iron Sights.zip/Iron Sights.app/Contents/MacOS/sentry-crash: "
                                 "The executable does not have the hardened runtime enabled."])

    def test_a_log_without_issues_gives_its_summary(self):
        # Arrange
        log = json.dumps({"status": "Rejected", "statusSummary": "Team is not yet configured", "issues": None})
        # Act
        lines = notarize_macos.log_issues(log)
        # Assert
        self.assertEqual(lines, ["status 'Rejected': Team is not yet configured"])


class Gatekeeper(unittest.TestCase):
    def test_a_notarized_verdict_is_accepted(self):
        # Arrange
        text = ("/dist/Iron Sights.app: accepted\nsource=Notarized Developer ID\n"
                "origin=Developer ID Application: Example (2QYZ88DN8A)\n")
        # Act
        problems = notarize_macos.spctl_problems(0, text, APP)
        # Assert
        self.assertEqual(problems, [])

    def test_a_developer_id_without_a_ticket_is_refused(self):
        # Arrange
        text = "/dist/Iron Sights.app: accepted\nsource=Developer ID\n"
        # Act
        problems = notarize_macos.spctl_problems(0, text, APP)
        # Assert
        self.assertEqual(len(problems), 1)

    def test_a_rejection_is_refused(self):
        # Arrange
        text = "/dist/Iron Sights.app: rejected\norigin=Apple Development: Example (MS7EC4PWRX)\n"
        # Act
        problems = notarize_macos.spctl_problems(3, text, APP)
        # Assert
        self.assertIn("rejected", problems[0])


if __name__ == "__main__":
    unittest.main()
