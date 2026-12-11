"""Tests for rom_leak.py (TV-005 Task 1): a package carrying a ROM fails the scan.

Each test builds its package in a temporary folder and passes a stand-in ROM hash, so no ROM is
needed. The disk image test runs on macOS only, the AppImage test only where squashfs-tools is.

    python3 scripts/port/test_rom_leak.py
"""
import hashlib
import io
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import unittest
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rom_leak  # noqa: E402

FAKE_ROM = b"fake rom"
HASHES = {hashlib.sha1(FAKE_ROM).hexdigest()}


def write(path: Path, data: bytes) -> Path:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data)
    return path


def zip_bytes(members: dict) -> bytes:
    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w") as archive:
        for name, data in members.items():
            archive.writestr(name, data)
    return buffer.getvalue()


def tar_bytes(members: dict, mode: str = "w") -> bytes:
    buffer = io.BytesIO()
    with tarfile.open(fileobj=buffer, mode=mode) as archive:
        for name, data in members.items():
            info = tarfile.TarInfo(name)
            info.size = len(data)
            archive.addfile(info, io.BytesIO(data))
    return buffer.getvalue()


def elf_stub() -> bytes:
    """A 64-bit ELF header with the type-2 AppImage magic and no section table."""
    header = bytearray(64)
    header[0:4] = b"\x7fELF"
    header[4] = 2
    header[8:11] = b"AI\x02"
    struct.pack_into("<QHH", header, 0x28, 0, 64, 0)
    return bytes(header)


class ScanTests(unittest.TestCase):
    def setUp(self):
        self.folder = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, self.folder)

    def scan(self, *paths):
        return rom_leak.scan([Path(path) for path in paths], hashes=HASHES)

    def test_rom_sized_file_fails_whatever_its_name(self):
        # Arrange
        write(self.folder / "x.bin", bytes(rom_leak.ROM_BYTES))
        # Act
        result = self.scan(self.folder)
        # Assert
        self.assertEqual(result.leaks, [str(self.folder / "x.bin")])

    def test_rom_hash_fails_at_any_size(self):
        # Arrange
        write(self.folder / "Data/a.z64", FAKE_ROM)
        # Act
        result = self.scan(self.folder)
        # Assert
        self.assertEqual(result.leaks, [str(self.folder / "Data/a.z64")])

    def test_clean_folder_passes(self):
        # Arrange
        for name in ("a.txt", "b/c.bin", "b/d/e.json"):
            write(self.folder / name, name.encode())
        # Act
        result = self.scan(self.folder)
        # Assert
        self.assertEqual((result.files, result.leaks, result.unopened, result.ok), (3, [], [], True))

    def test_zip_is_opened(self):
        # Arrange
        package = write(self.folder / "pkg.zip", zip_bytes({"Data/a.z64": FAKE_ROM, "readme.txt": b"hi"}))
        # Act
        result = self.scan(package)
        # Assert
        self.assertEqual(result.leaks, [f"{package}!Data/a.z64"])

    def test_zip_inside_tar_is_opened(self):
        # Arrange
        inner = zip_bytes({"Data/a.z64": FAKE_ROM})
        package = write(self.folder / "pkg.tar", tar_bytes({"game/deck.zip": inner}))
        # Act
        result = self.scan(package)
        # Assert
        self.assertEqual(result.leaks, [f"{package}!game/deck.zip!Data/a.z64"])

    def test_tar_gz_is_opened(self):
        # Arrange
        package = write(self.folder / "pkg.tar.gz", tar_bytes({"game/rom.z64": FAKE_ROM}, "w:gz"))
        # Act
        result = self.scan(package)
        # Assert
        self.assertEqual(result.leaks, [f"{package}!game/rom.z64"])

    def test_unknown_archive_fails(self):
        # Arrange
        package = write(self.folder / "pkg.7z", b"7z\xbc\xaf\x27\x1c" + bytes(32))
        # Act
        result = self.scan(package)
        code = rom_leak.main(["scan", str(package)])
        # Assert
        self.assertEqual((len(result.unopened), str(package) in result.unopened[0], code), (1, True, 1))

    def test_missing_path_fails(self):
        # Arrange
        write(self.folder / "a.txt", b"a")
        # Act
        result = self.scan(self.folder, self.folder / "absent")
        # Assert
        self.assertFalse(result.ok)

    def test_empty_scan_fails(self):
        # Arrange
        (self.folder / "empty").mkdir()
        # Act
        result = self.scan(self.folder / "empty")
        code = rom_leak.main(["scan", str(self.folder / "empty")])
        # Assert
        self.assertEqual((result.files, result.ok, code), (0, False, 1))

    def test_clean_scan_exits_zero(self):
        # Arrange
        write(self.folder / "a.txt", b"a")
        # Act
        code = rom_leak.main(["scan", str(self.folder)])
        # Assert
        self.assertEqual(code, 0)

    def test_is_rom_by_size_or_hash(self):
        # Arrange / Act / Assert
        self.assertEqual([rom_leak.is_rom(rom_leak.ROM_BYTES, "0", HASHES), rom_leak.is_rom(8, next(iter(HASHES)), HASHES),
                          rom_leak.is_rom(8, "0", HASHES)], [True, True, False])

    def test_the_rom_hashes_are_the_three_regions_records(self):
        # Arrange / Act
        hashes = rom_leak.rom_hashes()
        # Assert
        self.assertEqual(len(hashes), 3)

    def test_an_archive_holding_no_files_fails_beside_other_files(self):
        # Arrange
        write(self.folder / "empty.zip", zip_bytes({}))
        write(self.folder / "notes.txt", b"notes")
        # Act
        result = self.scan(self.folder)
        # Assert
        self.assertEqual(result.unopened, [f"{self.folder}/empty.zip: opened as zip but held no files"])

    def test_a_folder_holding_no_files_fails_beside_other_files(self):
        # Arrange
        (self.folder / "empty").mkdir()
        notes = write(self.folder / "notes.txt", b"notes")
        # Act
        result = self.scan(self.folder / "empty", notes)
        # Assert
        self.assertEqual(result.unopened, [f"{self.folder / 'empty'}: held no files"])

    def test_a_link_to_a_rom_outside_the_folder_fails(self):
        # Arrange
        rom = write(self.folder / "elsewhere/game.z64", FAKE_ROM)
        dist = self.folder / "dist"
        dist.mkdir()
        (dist / "game.bin").symlink_to(rom)
        # Act
        result = self.scan(dist)
        # Assert
        self.assertEqual(result.leaks, [f"{dist}/game.bin"])

    def test_a_link_to_a_folder_outside_is_not_opened(self):
        # Arrange
        write(self.folder / "elsewhere/notes.txt", b"notes")
        dist = self.folder / "dist"
        write(dist / "readme.txt", b"readme")
        (dist / "more").symlink_to(self.folder / "elsewhere")
        # Act
        result = self.scan(dist)
        # Assert
        self.assertEqual(result.unopened, [f"{dist}/more: links to a folder outside the scan"])

    def test_a_link_inside_the_folder_is_scanned_once(self):
        # Arrange
        dist = self.folder / "dist"
        write(dist / "a.txt", b"a")
        (dist / "b.txt").symlink_to(dist / "a.txt")
        # Act
        result = self.scan(dist)
        # Assert
        self.assertEqual((result.files, result.ok), (1, True))

    @unittest.skipUnless(sys.platform == "darwin", "hdiutil is macOS's")
    def test_dmg_is_opened(self):
        # Arrange
        source = self.folder / "src"
        write(source / "Iron Sights.app/Contents/Resources/Data/a.z64", FAKE_ROM)
        image = self.folder / "pkg.dmg"
        subprocess.run(["hdiutil", "create", "-quiet", "-srcfolder", str(source), "-format", "UDZO", str(image)],
                       check=True, timeout=120)
        # Act
        result = self.scan(image)
        # Assert
        self.assertEqual(result.leaks, [f"{image}!Iron Sights.app/Contents/Resources/Data/a.z64"])

    @unittest.skipUnless(shutil.which("mksquashfs") and shutil.which("unsquashfs"), "needs squashfs-tools")
    def test_appimage_payload_is_opened(self):
        # Arrange
        source = self.folder / "AppDir"
        write(source / "usr/share/Data/a.z64", FAKE_ROM)
        payload = self.folder / "payload.squashfs"
        subprocess.run(["mksquashfs", str(source), str(payload), "-noappend", "-quiet"], check=True, timeout=120)
        appimage = write(self.folder / "Iron-Sights.AppImage", elf_stub() + payload.read_bytes())
        # Act
        result = self.scan(appimage)
        # Assert
        self.assertEqual(result.leaks, [f"{appimage}!usr/share/Data/a.z64"])


if __name__ == "__main__":
    unittest.main()
