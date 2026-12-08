"""Tests of macos_ci_keychain.sh (MAC-006 Task 4) with a stand-in `security`, so no keychain is
touched and they run on Linux too: the refusals, what reaches $GITHUB_ENV, that no secret is
printed, and that cleanup restores the search list and can run twice.

    python3 scripts/port/test_macos_ci_keychain.py
"""
import base64
import os
from pathlib import Path
import stat
import subprocess
import tempfile
import unittest

SCRIPT = Path(__file__).resolve().parent / "macos_ci_keychain.sh"
LOGIN = "/Users/runner/Library/Keychains/login.keychain-db"
DEVELOPER_ID = '  1) 653FB3DE6430FF38ACF8445B8B512BA7F7EFC0CF "Developer ID Application: Example (2QYZ88DN8A)"\n'
DEVELOPMENT = '  1) DC1949407BEC7D0839A959ECC81D470906A8D8DF "Apple Development: Example (MS7EC4PWRX)"\n'
P12_BYTES = b"not really a p12 \x00\x01"
P12_PASSWORD = "p12-password-that-must-not-print"
NOTARY_KEY = "-----BEGIN PRIVATE KEY-----\nMIGTAgEAsecretkeybody\n-----END PRIVATE KEY-----"
STUB = """#!/usr/bin/env bash
printf '%s\\n' "$*" >> "$STUB_LOG"
case "$1" in
  list-keychains)
    if [[ "${4:-}" == "-s" ]]; then shift 4; printf '%s\\n' "$@" > "$STUB_SEARCH"
    else while read -r line; do printf '    "%s"\\n' "$line"; done < "$STUB_SEARCH"; fi ;;
  create-keychain) touch "${@: -1}" ;;
  delete-keychain) rm -f "$2" ;;
  find-identity) cat "$STUB_IDENTITIES"; printf '     N valid identities found\\n' ;;
  import) [[ "${STUB_IMPORT_FAILS:-0}" != 1 ]] ;;
esac
"""


class Runner:
    """A fake runner: RUNNER_TEMP, GITHUB_ENV, a stand-in security and its records."""

    def __init__(self, folder: str, identities: str = DEVELOPER_ID):
        self.root = Path(folder)
        self.temp = self.root / "runner temp"
        self.temp.mkdir()
        self.github_env = self.root / "github_env"
        self.github_env.write_text("")
        stub_bin = self.root / "bin"
        stub_bin.mkdir()
        (stub_bin / "security").write_text(STUB)
        (stub_bin / "security").chmod(0o755)
        self.log = self.root / "security.log"
        self.search = self.root / "search"
        self.search.write_text(LOGIN + "\n")
        self.identities = self.root / "identities"
        self.identities.write_text(identities)
        self.env = dict(os.environ, PATH=f"{stub_bin}{os.pathsep}{os.environ['PATH']}",
                        RUNNER_TEMP=str(self.temp), GITHUB_ENV=str(self.github_env),
                        STUB_LOG=str(self.log), STUB_SEARCH=str(self.search),
                        STUB_IDENTITIES=str(self.identities),
                        MACOS_DEVELOPER_ID_P12=base64.b64encode(P12_BYTES).decode(),
                        MACOS_DEVELOPER_ID_P12_PASSWORD=P12_PASSWORD, MACOS_NOTARY_KEY=NOTARY_KEY)

    def run(self, command: str, **overrides) -> subprocess.CompletedProcess:
        env = dict(self.env, **overrides)
        return subprocess.run(["bash", str(SCRIPT), command], env=env, capture_output=True, text=True, timeout=60)

    @property
    def folder(self) -> Path:
        return self.temp / "iron-sights-signing"


class Refusals(unittest.TestCase):
    def test_a_missing_secret_is_named_and_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            result = runner.run("import", MACOS_NOTARY_KEY="")
            # Assert
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("MACOS_NOTARY_KEY is not set", result.stderr)

    def test_an_unknown_command_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            result = runner.run("export")
            # Assert
            self.assertNotEqual(result.returncode, 0)

    def test_a_development_identity_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder, DEVELOPMENT)
            # Act
            result = runner.run("import")
            # Assert
            self.assertNotEqual(result.returncode, 0)
            self.assertIn("not one Developer ID Application identity", result.stderr)

    def test_two_identities_are_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder, DEVELOPER_ID + DEVELOPMENT.replace("1)", "2)"))
            # Act
            result = runner.run("import")
            # Assert
            self.assertNotEqual(result.returncode, 0)
            self.assertEqual(runner.github_env.read_text(), "")

    def test_a_wrong_password_is_named(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            result = runner.run("import", STUB_IMPORT_FAILS="1")
            # Assert
            self.assertIn("check MACOS_DEVELOPER_ID_P12_PASSWORD", result.stderr)

    def test_a_second_import_is_refused(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            runner.run("import")
            # Act
            result = runner.run("import")
            # Assert
            self.assertIn("run cleanup first", result.stderr)


class Import(unittest.TestCase):
    def test_the_identity_and_key_path_reach_github_env(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            result = runner.run("import")
            # Assert
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(runner.github_env.read_text().splitlines(), [
                "MACOS_SIGNING_IDENTITY=653FB3DE6430FF38ACF8445B8B512BA7F7EFC0CF",
                f"MACOS_NOTARY_KEY_PATH={runner.folder / 'AuthKey.p8'}"])

    def test_the_key_file_is_the_secret_readable_by_its_owner_alone(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            runner.run("import")
            # Assert
            key = runner.folder / "AuthKey.p8"
            self.assertEqual(key.read_text(), NOTARY_KEY + "\n")
            self.assertEqual(stat.S_IMODE(key.stat().st_mode), 0o600)

    def test_the_decoded_certificate_is_not_left_behind(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            runner.run("import")
            # Assert
            self.assertFalse((runner.folder / "developer-id.p12").exists())

    def test_no_secret_is_printed(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            result = runner.run("import")
            # Assert
            printed = result.stdout + result.stderr
            for secret in (P12_PASSWORD, "secretkeybody", runner.env["MACOS_DEVELOPER_ID_P12"]):
                self.assertNotIn(secret, printed)

    def test_the_keychain_comes_first_in_the_search_list(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            runner.run("import")
            # Assert
            self.assertEqual(runner.search.read_text().splitlines(),
                             [str(runner.folder / "signing.keychain-db"), LOGIN])

    def test_codesign_alone_may_use_the_key(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            # Act
            runner.run("import")
            # Assert
            imports = [line for line in runner.log.read_text().splitlines() if line.startswith("import ")]
            self.assertEqual(len(imports), 1)
            self.assertTrue(imports[0].endswith("-T /usr/bin/codesign"))


class Cleanup(unittest.TestCase):
    def test_cleanup_restores_the_search_list_and_removes_everything(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            runner.run("import")
            # Act
            result = runner.run("cleanup")
            # Assert
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(runner.search.read_text().splitlines(), [LOGIN])
            self.assertFalse(runner.folder.exists())

    def test_cleanup_twice_and_without_an_import_succeeds(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            runner = Runner(folder)
            runner.run("import")
            runner.run("cleanup")
            # Act
            result = runner.run("cleanup")
            # Assert
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(runner.search.read_text().splitlines(), [LOGIN])


if __name__ == "__main__":
    unittest.main()
