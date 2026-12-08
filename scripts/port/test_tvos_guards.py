"""The tvOS guards in the game's sources are written so that they test what they say (TV-002 Task 2).

TARGET_OS_TV and TARGET_OS_OSX come from <TargetConditionals.h>, which defines both on every
Apple platform, as 0 or 1. A file that tests one without that header tests an undefined name,
which is 0, so its tvOS branch is never compiled and its macOS branch is compiled on tvOS; and
`#ifdef TARGET_OS_TV` is true on macOS too. So every file under port/ and src/ that names either
includes the header (directly, or through port_tvos.h) before the first use, and tests it with
#if, never #ifdef, #ifndef or defined().
"""
from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
SOURCE_DIRECTORIES = ("port", "src", "include")
SUFFIXES = {".c", ".cpp", ".h", ".hpp", ".inl", ".m"}
NAME = re.compile(r"\bTARGET_OS_(?:TV|OSX)\b")
HEADER = re.compile(r'^\s*#\s*include\s*[<"](?:TargetConditionals\.h|port_tvos\.h)[>"]', re.MULTILINE)
WRONG_TEST = re.compile(r"^\s*#\s*(?:ifdef|ifndef)\s+TARGET_OS_(?:TV|OSX)\b|defined\s*\(?\s*TARGET_OS_(?:TV|OSX)\b",
                        re.MULTILINE)


def sources(root: Path = ROOT):
    """Every C, C++ and Objective-C file under the game's source directories."""
    for directory in SOURCE_DIRECTORIES:
        for path in sorted((root / directory).rglob("*")):
            if path.suffix in SUFFIXES and path.is_file():
                yield path


def problems(path: Path, text: str) -> list:
    """What is wrong with TEXT's tvOS guards, one line a problem."""
    uses = [match.start() for match in NAME.finditer(text)]
    if not uses:
        return []
    found = []
    header = HEADER.search(text)
    if header is None or header.start() > uses[0]:
        line = text.count("\n", 0, uses[0]) + 1
        found.append(f"{path}:{line}: TARGET_OS_ named before <TargetConditionals.h> is included")
    for match in WRONG_TEST.finditer(text):
        line = text.count("\n", 0, match.start()) + 1
        found.append(f"{path}:{line}: test TARGET_OS_ with #if; it is always defined on Apple platforms")
    return found


class Guards(unittest.TestCase):
    def test_every_guard_has_its_header_and_tests_the_value(self):
        # Arrange
        found = []
        # Act
        for path in sources():
            text = path.read_text(encoding="utf-8", errors="replace")
            found += problems(path.relative_to(ROOT), text)
        # Assert
        self.assertEqual(found, [])

    def test_a_guard_before_its_header_is_found(self):
        # Arrange
        text = "#if TARGET_OS_TV\n#endif\n#include <TargetConditionals.h>\n"
        # Act / Assert
        self.assertEqual(len(problems(Path("x.c"), text)), 1)

    def test_a_guard_without_a_header_is_found(self):
        # Arrange / Act / Assert
        self.assertEqual(len(problems(Path("x.c"), "#if defined(__APPLE__) && TARGET_OS_OSX\n#endif\n")), 1)

    def test_ifdef_and_defined_are_found(self):
        # Arrange
        text = "#include <TargetConditionals.h>\n#ifdef TARGET_OS_TV\n#endif\n#if defined(TARGET_OS_OSX)\n#endif\n"
        # Act / Assert
        self.assertEqual(len(problems(Path("x.c"), text)), 2)

    def test_the_written_form_passes(self):
        # Arrange
        text = "#ifdef __APPLE__\n#include <TargetConditionals.h>\n#endif\n#if defined(__APPLE__) && TARGET_OS_TV\n#endif\n"
        # Act / Assert
        self.assertEqual(problems(Path("x.c"), text), [])


if __name__ == "__main__":
    unittest.main()
