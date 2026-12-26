"""Tests for the macOS bundle's package.txt (UPD-005 Task 4), beside test_package_macos.py.

ROM-free and without Mac tools, so CI's tests job runs them on Linux too.
"""
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import package_identity  # noqa: E402  (beside this file)
import package_macos_checks as checks  # noqa: E402


class PackageText(unittest.TestCase):
    def problems(self, data: bytes) -> list:
        """package_text_problems of a Contents folder whose package.txt holds DATA."""
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / checks.PACKAGE_TXT
            path.parent.mkdir(parents=True)
            path.write_bytes(data)
            return checks.package_text_problems(Path(folder))

    def test_the_bundle_names_its_flavor(self):
        # Act
        sources = checks.bundle_sources(Path("b"))

        # Assert
        self.assertIsNone(sources[checks.PACKAGE_TXT])
        self.assertEqual(checks.FLAVOR, "macos-arm64-app")

    def test_the_bundles_own_text_has_no_problem(self):
        # Arrange
        data = package_identity.text(checks.FLAVOR)

        # Act
        problems = self.problems(data)

        # Assert
        self.assertEqual(problems, [])

    def test_another_flavors_text_is_named(self):
        # Arrange
        data = package_identity.text("linux-x86_64-tar")

        # Act
        problems = self.problems(data)

        # Assert
        self.assertEqual(len(problems), 1)
        self.assertIn(checks.PACKAGE_TXT, problems[0])


if __name__ == "__main__":
    unittest.main()
