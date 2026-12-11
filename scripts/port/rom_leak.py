"""Fail a package that carries a ROM (TV-005 Task 1; the Apple TV plan's verification 6).

A ROM is a file of a GoldenEye cartridge's size (12 MiB: the US, European and Japanese releases
alike, whatever its byte order or name) or one whose SHA-1 is a region's record (ge007.*.sha1 at
the repository's root). The scan opens what the workflow ships, recursively: folders (an .app is
one), zip, tar (plain or compressed), disk images (hdiutil, macOS only) and type-2 AppImages
(unsquashfs at the payload after the ELF runtime). A file that looks like an archive it cannot
open fails the scan, naming it, so a new package format cannot pass unseen; so does a missing
path, and a scan that found no files.

    python3 scripts/port/rom_leak.py scan PATH...

prints `OK: no ROM in N files` and exits 0, else each leak and each package it could not open,
and exits 1. tvos_build.py refuses an app through scan; CI scans each player package before the
upload.
"""
import argparse
from dataclasses import dataclass, field
import hashlib
import mmap
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[2]
ROM_BYTES = 12 * 1024 * 1024
ROM_SHA1_FILES = tuple(ROOT / f"ge007.{region}.sha1" for region in "uej")
MAX_DEPTH = 6
CHUNK = 1 << 20
HEAD = 512
TIMEOUT = 300
TAR_NAMES = (".tar", ".tar.gz", ".tgz", ".tar.bz2", ".tbz2", ".tar.xz", ".txz")
COMPRESSED_MAGIC = (b"\x1f\x8b", b"BZh", b"\xfd7zXZ\x00")
UNOPENED_NAMES = (".7z", ".rar", ".zst", ".iso", ".msi", ".cab", ".deb", ".rpm", ".pkg", ".flatpak",
                  ".snap", ".squashfs", ".lz", ".lzma", ".jar", ".apk", ".ipa")
UNOPENED_MAGIC = (b"7z\xbc\xaf\x27\x1c", b"Rar!", b"\x28\xb5\x2f\xfd", b"hsqs", b"MSCF", b"!<arch>")


@dataclass
class ScanResult:
    """What a scan saw: the files hashed, those that are a ROM, and what it could not open."""
    files: int = 0
    leaks: list = field(default_factory=list)
    unopened: list = field(default_factory=list)

    @property
    def ok(self) -> bool:
        return self.files > 0 and not self.leaks and not self.unopened


def rom_hashes() -> set:
    """The SHA-1 of each region's ROM, from the repository's ge007.*.sha1 records."""
    return {path.read_text(encoding="utf-8").split()[0] for path in ROM_SHA1_FILES}


def is_rom(size: int, sha1: str, hashes: set) -> bool:
    """A cartridge's size, or a region's SHA-1."""
    return size == ROM_BYTES or sha1 in hashes


def rom_sized_files(folder: Path) -> list:
    """Every file under FOLDER of a ROM's size, sorted."""
    return sorted(path for path in folder.rglob("*") if path.is_file() and not path.is_symlink()
                  and path.stat().st_size == ROM_BYTES)


def kind(name: str, head: bytes):
    """How to open a file named NAME starting with HEAD: an archive kind, "unknown", or None."""
    lower = name.lower()
    if lower.endswith(".dmg"):
        return "dmg"
    if lower.endswith(".appimage") or (head[:4] == b"\x7fELF" and head[8:11] == b"AI\x02"):
        return "appimage"
    if head[:4] in (b"PK\x03\x04", b"PK\x05\x06") or lower.endswith(".zip"):
        return "zip"
    if lower.endswith(TAR_NAMES) or head[257:262] == b"ustar" or head.startswith(COMPRESSED_MAGIC):
        return "tar"
    if lower.endswith(UNOPENED_NAMES) or head.startswith(UNOPENED_MAGIC):
        return "unknown"
    return None


def squashfs_offset(path: Path) -> int:
    """Where an AppImage's squashfs payload starts: the first `hsqs` after its ELF runtime."""
    with path.open("rb") as stream, mmap.mmap(stream.fileno(), 0, access=mmap.ACCESS_READ) as data:
        if data[4] == 2:
            shoff, = struct.unpack_from("<Q", data, 0x28)
            entsize, count = struct.unpack_from("<HH", data, 0x3A)
        else:
            shoff, = struct.unpack_from("<I", data, 0x20)
            entsize, count = struct.unpack_from("<HH", data, 0x2E)
        offset = data.find(b"hsqs", max(shoff + entsize * count, 52))
    if offset < 0:
        raise ValueError("no squashfs payload")
    return offset


class Scanner:
    def __init__(self, hashes: set):
        self.hashes = hashes
        self.result = ScanResult()

    def path(self, path: Path) -> None:
        if not path.exists():
            self.result.unopened.append(f"{path}: missing")
        elif path.is_dir():
            before = self.result.files
            self.folder(path, f"{path}/", 0, follow_links=True)
            if self.result.files == before:
                self.result.unopened.append(f"{path}: held no files")
        else:
            self.file(path, str(path), 0)

    def folder(self, root: Path, prefix: str, depth: int, follow_links: bool = False) -> None:
        """Scan the files under ROOT. A link is skipped inside a package, whose upload carries the
        link itself; in a folder given to the scan (FOLLOW_LINKS), whose upload follows links, a link
        out of ROOT is scanned as its target file, and one to a folder out of ROOT is not opened."""
        inside = root.resolve()
        for child in sorted(root.rglob("*")):
            label = prefix + child.relative_to(root).as_posix()
            if not child.is_symlink():
                if child.is_file():
                    self.file(child, label, depth)
                continue
            target = child.resolve()
            if not follow_links or target.is_relative_to(inside):
                continue
            if target.is_file():
                self.file(target, label, depth)
            elif target.exists():
                self.result.unopened.append(f"{label}: links to a folder outside the scan")
            else:
                self.result.unopened.append(f"{label}: links to nothing")

    def file(self, path: Path, label: str, depth: int) -> None:
        with path.open("rb") as stream:
            self.consume(stream, label, path.name, depth, path)

    def consume(self, stream, label: str, name: str, depth: int, maybe_path: Path = None) -> None:
        """Hash STREAM as LABEL, or open it as an archive (from a temporary copy if it has no path)."""
        head = stream.read(HEAD)
        archive = kind(name, head)
        if archive is None:
            digest, size = hashlib.sha1(head), len(head)
            for chunk in iter(lambda: stream.read(CHUNK), b""):
                digest.update(chunk)
                size += len(chunk)
            self.result.files += 1
            if is_rom(size, digest.hexdigest(), self.hashes):
                self.result.leaks.append(label)
            return
        if maybe_path is not None:
            self.archive(archive, maybe_path, label, depth)
            return
        with tempfile.TemporaryDirectory() as work:
            copy = Path(work) / Path(name).name
            with copy.open("wb") as out:
                out.write(head)
                shutil.copyfileobj(stream, out, CHUNK)
            self.archive(archive, copy, label, depth)

    def archive(self, archive: str, path: Path, label: str, depth: int) -> None:
        if depth >= MAX_DEPTH or archive == "unknown":
            self.result.unopened.append(f"{label}: cannot look inside ({archive}, depth {depth})")
            return
        before = self.result.files + len(self.result.leaks) + len(self.result.unopened)
        try:
            getattr(self, archive)(path, label, depth + 1)
            if self.result.files + len(self.result.leaks) + len(self.result.unopened) == before:
                self.result.unopened.append(f"{label}: opened as {archive} but held no files")
        except (OSError, ValueError, EOFError, zipfile.BadZipFile, tarfile.TarError,
                subprocess.SubprocessError) as error:
            self.result.unopened.append(f"{label}: cannot open as {archive} ({error})")

    def zip(self, path: Path, label: str, depth: int) -> None:
        with zipfile.ZipFile(path) as package:
            for info in package.infolist():
                if not info.is_dir():
                    with package.open(info) as member:
                        self.consume(member, f"{label}!{info.filename}", info.filename, depth)

    def tar(self, path: Path, label: str, depth: int) -> None:
        with tarfile.open(path, "r:*") as package:
            for info in package:
                if info.isfile():
                    self.consume(package.extractfile(info), f"{label}!{info.name}", info.name, depth)

    def dmg(self, path: Path, label: str, depth: int) -> None:
        if sys.platform != "darwin":
            raise ValueError("hdiutil is macOS's")
        with tempfile.TemporaryDirectory() as mount:
            subprocess.run(["hdiutil", "attach", "-readonly", "-nobrowse", "-noautoopen", "-mountpoint", mount,
                            str(path)], check=True, stdout=subprocess.DEVNULL, timeout=TIMEOUT)
            try:
                self.folder(Path(mount), f"{label}!", depth)
            finally:
                subprocess.run(["hdiutil", "detach", "-force", mount], check=True, stdout=subprocess.DEVNULL,
                               timeout=TIMEOUT)

    def appimage(self, path: Path, label: str, depth: int) -> None:
        if shutil.which("unsquashfs") is None:
            raise ValueError("unsquashfs (squashfs-tools) is not installed")
        with tempfile.TemporaryDirectory() as work:
            out = Path(work) / "payload"
            subprocess.run(["unsquashfs", "-o", str(squashfs_offset(path)), "-d", str(out), "-no-xattrs",
                            str(path)], check=True, stdout=subprocess.DEVNULL, timeout=TIMEOUT)
            self.folder(out, f"{label}!", depth)


def scan(paths: list, hashes: set = None) -> ScanResult:
    """Scan each of PATHS (files, folders or packages) for a ROM; HASHES defaults to the records'."""
    scanner = Scanner(rom_hashes() if hashes is None else hashes)
    for path in paths:
        scanner.path(Path(path))
    return scanner.result


def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("scan", help="scan files, folders and packages").add_argument("paths", nargs="+", type=Path)
    args = parser.parse_args(argv)
    result = scan(args.paths)
    for leak in result.leaks:
        print(f"ROM: {leak}", file=sys.stderr)
    for unopened in result.unopened:
        print(f"NOT SCANNED: {unopened}", file=sys.stderr)
    if result.files == 0:
        print("FAIL: no files scanned", file=sys.stderr)
    if result.ok:
        print(f"OK: no ROM in {result.files} files")
        return 0
    return 1


if __name__ == "__main__":
    sys.exit(main())
