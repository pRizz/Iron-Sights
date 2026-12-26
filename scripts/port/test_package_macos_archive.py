"""Tests for the Mac's update archive (UPD-005 Task 5), beside test_package_macos.py.

ROM-free and without Mac tools, so CI's tests job runs them on Linux too.
"""
import gzip
import io
from pathlib import Path
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parent))
import notarize_macos  # noqa: E402  (beside this file)
import package_identity  # noqa: E402
import package_macos as packager  # noqa: E402
import package_macos_checks as checks  # noqa: E402

FILES = {"Contents/Info.plist": (b"p", False), "Contents/MacOS/IronSights": (b"x", True)}


def regular(name: str) -> tarfile.TarInfo:
    """An empty regular file's entry."""
    return tarfile.TarInfo(name)


def link(name: str) -> tarfile.TarInfo:
    """A symbolic link's entry."""
    member = tarfile.TarInfo(name)
    member.type, member.linkname = tarfile.SYMTYPE, "Contents"
    return member


def archive_of(*members: tarfile.TarInfo) -> bytes:
    """A gzip'd tar of MEMBERS alone."""
    stream = io.BytesIO()
    with tarfile.open(fileobj=stream, mode="w:gz") as archive:
        for member in members:
            archive.addfile(member)
    return stream.getvalue()


def members_of(data: bytes) -> dict:
    """The entries of the archive DATA, by name."""
    with tarfile.open(fileobj=io.BytesIO(data)) as archive:
        return {member.name: member for member in archive}


def write_app(folder: Path, files: dict) -> Path:
    """Write FILES as a bundle in FOLDER and return its path."""
    app = folder / checks.BUNDLE_NAME
    for name, (data, executable) in files.items():
        path = app / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.chmod(0o755 if executable else 0o644)
    return app


class ArchiveForm(unittest.TestCase):
    def test_the_archive_has_one_top_folder_the_bundle(self):
        # Act
        names = members_of(checks.update_archive_bytes(FILES))

        # Assert
        self.assertTrue(all(n == "Iron Sights.app" or n.startswith("Iron Sights.app/") for n in names))

    def test_the_same_files_give_the_same_bytes(self):
        # Arrange
        reordered = dict(reversed(FILES.items()))

        # Act and assert
        self.assertEqual(checks.update_archive_bytes(FILES), checks.update_archive_bytes(reordered))

    def test_the_gzip_header_has_no_time_and_no_name(self):
        # Act
        header = checks.update_archive_bytes(FILES)[:10]

        # Assert: flags 0, time 0, level 9
        self.assertEqual(header[:9], b"\x1f\x8b\x08\x00\x00\x00\x00\x00\x02")

    def test_modes_owners_and_times_are_fixed(self):
        # Act
        members = members_of(checks.update_archive_bytes(FILES))

        # Assert
        game = members["Iron Sights.app/Contents/MacOS/IronSights"]
        self.assertEqual((game.mode, members["Iron Sights.app/Contents/Info.plist"].mode), (0o755, 0o644))
        self.assertEqual({(m.uid, m.gid, m.uname, m.gname, m.mtime) for m in members.values()}, {(0, 0, "", "", 0)})

    def test_only_a_name_past_100_bytes_gets_a_pax_header(self):
        # Arrange
        long_name = "Contents/Resources/" + "n" * 110 + ".txt"

        # Act
        short = gzip.decompress(checks.update_archive_bytes(FILES))
        long = gzip.decompress(checks.update_archive_bytes({**FILES, long_name: (b"l", False)}))

        # Assert
        self.assertEqual((short.count(b"PaxHeader"), long.count(b"PaxHeader")), (0, 1))


class ArchiveReading(unittest.TestCase):
    def test_reading_gives_back_what_was_written(self):
        # Arrange
        long_name = "Contents/Resources/" + "n" * 110 + ".txt"
        files = {**FILES, long_name: (b"l", False)}

        # Act and assert
        self.assertEqual(checks.read_update_archive(checks.update_archive_bytes(files)), files)

    def test_a_link_an_outside_name_and_an_attribute_record_are_refused(self):
        for member in (link("Iron Sights.app/l"), regular("Other.app/f"), regular("Iron Sights.app/../f"),
                       regular("Iron Sights.app//f"), regular("Iron Sights.app"),
                       regular("Iron Sights.app/Contents/._Info.plist")):
            with self.subTest(member.name), self.assertRaises(ValueError):
                checks.read_update_archive(archive_of(member))

    def test_a_file_listed_twice_is_refused(self):
        # Arrange
        data = archive_of(regular("Iron Sights.app/f"), regular("Iron Sights.app/f"))

        # Act and assert
        with self.assertRaisesRegex(ValueError, "twice"):
            checks.read_update_archive(data)

    def test_a_damaged_archive_is_refused(self):
        # Arrange
        data = checks.update_archive_bytes(FILES)

        # Act and assert
        for damaged in (b"junk", data[:len(data) // 2]):
            with self.subTest(damaged[:4]), self.assertRaises(ValueError):
                checks.read_update_archive(damaged)


class ArchiveOfABundle(unittest.TestCase):
    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)

    def test_the_archive_holds_the_bundles_files_and_executable_bits(self):
        # Arrange
        app = write_app(self.folder, FILES)

        # Act
        archive = packager.make_update_archive(app, self.folder)

        # Assert
        self.assertEqual(archive.name, checks.ARCHIVE_NAME)
        self.assertEqual(checks.read_update_archive(archive.read_bytes()), FILES)

    def test_a_link_in_the_bundle_is_refused(self):
        # Arrange
        app = write_app(self.folder, FILES)
        (app / "Contents/Current").symlink_to("MacOS")

        # Act and assert
        with self.assertRaisesRegex(ValueError, "Contents/Current"):
            packager.make_update_archive(app, self.folder)

    def test_finders_own_files_in_the_bundle_are_refused(self):
        for name in (".DS_Store", "._Info.plist"):
            with self.subTest(name):
                # Arrange
                app = write_app(self.folder / name.strip("._"), {**FILES, f"Contents/{name}": (b"", False)})

                # Act and assert
                with self.assertRaisesRegex(ValueError, name):
                    packager.make_update_archive(app, self.folder)


class ArchiveCheck(unittest.TestCase):
    """archive_problems with the Mac tools' answers given."""

    def setUp(self):
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.folder = Path(folder.name)
        self.app = write_app(self.folder / "app", FILES)
        self.ran = []

    def problems(self, archived: dict, notarized: bool = False, failing: str = "") -> list:
        """archive_problems of an archive of ARCHIVED against self.app; the tool FAILING fails."""
        archive = self.folder / checks.ARCHIVE_NAME
        archive.write_bytes(checks.update_archive_bytes(archived))

        def tool(*args) -> subprocess.CompletedProcess:
            name = args[1] if args[0] == "xcrun" else args[0]
            self.ran.append(name)
            accepted = f"{args[-1]}: accepted\n{notarize_macos.NOTARIZED}\n"
            return subprocess.CompletedProcess(args, 1 if name == failing else 0, "", accepted)

        with mock.patch.object(checks, "output", tool):
            return checks.archive_problems(archive, self.app, self.folder / "work", notarized)

    def test_an_archive_of_the_app_has_no_problem_and_leaves_no_copy(self):
        # Act
        problems = self.problems(FILES)

        # Assert
        self.assertEqual(problems, [])
        self.assertEqual(list((self.folder / "work").iterdir()), [])

    def test_a_changed_a_missing_and_an_extra_file_and_a_lost_bit_are_named(self):
        # Arrange
        cases = (({**FILES, "Contents/Info.plist": (b"q", False)}, "Contents/Info.plist"),
                 ({"Contents/Info.plist": (b"p", False)}, "Contents/MacOS/IronSights"),
                 ({**FILES, "Contents/extra": (b"", False)}, "Contents/extra"),
                 ({**FILES, "Contents/MacOS/IronSights": (b"x", False)}, "executable"))
        for archived, named in cases:
            with self.subTest(named):
                # Act
                problems = self.problems(archived)

                # Assert
                self.assertEqual(len(problems), 1)
                self.assertIn(named, problems[0])

    def test_a_broken_seal_is_named(self):
        # Act
        problems = self.problems(FILES, failing="codesign")

        # Assert
        self.assertEqual(len(problems), 1)
        self.assertIn("codesign", problems[0])

    def test_the_ticket_and_gatekeeper_are_asked_only_of_a_notarized_one(self):
        # Act
        self.problems(FILES)
        ad_hoc, self.ran = self.ran, []
        self.problems(FILES, notarized=True)

        # Assert
        self.assertEqual(ad_hoc, ["codesign"])
        self.assertEqual(self.ran, ["codesign", "stapler", "spctl"])

    def test_a_missing_ticket_and_a_refusal_by_gatekeeper_are_named(self):
        for tool in ("stapler", "spctl"):
            with self.subTest(tool):
                # Act
                problems = self.problems(FILES, notarized=True, failing=tool)

                # Assert
                self.assertEqual(len(problems), 1)
                self.assertIn(tool, problems[0])

    def test_a_missing_archive_is_named(self):
        # Arrange
        image = self.folder / checks.IMAGE_NAME
        (self.folder / checks.BUILD_INPUTS_NAME).write_text('{"notarized": false}')

        # Act
        problems = checks.archive_beside_problems(image, self.app, self.folder / "work")

        # Assert
        self.assertEqual(problems, [f"no {checks.ARCHIVE_NAME} beside the image"])


class ReleaseFiles(unittest.TestCase):
    def test_the_sums_file_lists_the_image_and_the_archive(self):
        # Arrange
        with tempfile.TemporaryDirectory() as folder:
            image, archive = Path(folder) / checks.IMAGE_NAME, Path(folder) / checks.ARCHIVE_NAME
            image.write_bytes(b"i")
            archive.write_bytes(b"a")

            # Act
            text = packager.sums_text([image, archive])

        # Assert
        self.assertEqual([line.split("  ")[1] for line in text.splitlines()],
                         [checks.IMAGE_NAME, checks.ARCHIVE_NAME])

    def test_the_names_are_the_ones_the_flavor_updates_from(self):
        # Act
        names = package_identity.PENDING[checks.FLAVOR]

        # Assert
        self.assertEqual((checks.ARCHIVE_NAME, checks.SUMS_NAME, packager.BUILD_INFO_NAME), names)


if __name__ == "__main__":
    unittest.main()
