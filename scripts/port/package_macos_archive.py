"""The form of the Mac's update archive: the finished app as a .tar.gz, written and read back.

UPD-005 Task 5 (scripts/port/self_update_upd_005.md). A disk image cannot be opened by the in-game
updater's own readers, so the release also carries the same signed app in the form
port/src/port_update_archive.c reads. The form is fixed, so the same bundle gives the same bytes:
one entry a folder and then the files, each in sorted order, with fixed modes, owners and times.
Nothing here runs a tool or needs a Mac: update_fixture.py makes the game's test archive with it on
Linux. package_macos_checks.py, which passes these names on, holds the check that does.
"""
import gzip
import io
from pathlib import Path, PurePosixPath
import tarfile
import zlib

BUNDLE_NAME = "Iron Sights.app"
ARCHIVE_NAME = "Iron-Sights-macos-arm64-update.tar.gz"
# What Finder leaves in a folder it has shown, and how a file's attributes are kept beside it on a
# disk that has none. Neither is ever the packager's, and either would break the app's seal.
FINDER_FILE, ATTRIBUTE_PREFIX = ".DS_Store", "._"


def archive_entry(name: str, kind: bytes, mode: int) -> tarfile.TarInfo:
    """An entry whose owner, group and time are TarInfo's own zeros and empty names."""
    entry = tarfile.TarInfo(f"{BUNDLE_NAME}/{name}" if name else BUNDLE_NAME)
    entry.type, entry.mode = kind, mode
    return entry


def update_archive_bytes(files: dict) -> bytes:
    """The update archive of FILES, a path under the bundle to (data, executable). The same input
    gives the same bytes; a pax header is written only for a name past 100 bytes."""
    folders = {str(parent) for name in files for parent in PurePosixPath(name).parents} - {"."}
    stream = io.BytesIO()
    # GzipFile, not gzip.compress, whose header differs between Python versions.
    with gzip.GzipFile(filename="", mode="wb", compresslevel=9, fileobj=stream, mtime=0) as packed:
        with tarfile.open(fileobj=packed, mode="w", format=tarfile.PAX_FORMAT) as archive:
            for folder in ["", *sorted(folders)]:
                archive.addfile(archive_entry(folder, tarfile.DIRTYPE, 0o755))
            for name, (data, executable) in sorted(files.items()):
                entry = archive_entry(name, tarfile.REGTYPE, 0o755 if executable else 0o644)
                entry.size = len(data)
                archive.addfile(entry, io.BytesIO(data))
    return stream.getvalue()


def refuse_member(member: tarfile.TarInfo) -> None:
    """Raise ValueError unless MEMBER is a folder or regular file safely inside the bundle."""
    if member.type not in (tarfile.DIRTYPE, tarfile.REGTYPE, tarfile.AREGTYPE):
        raise ValueError(f"the archive's {member.name!r} is not a folder or a regular file")
    parts = member.name.split("/")
    if parts[0] != BUNDLE_NAME or (len(parts) == 1 and not member.isdir()):
        raise ValueError(f"the archive's {member.name!r} is outside {BUNDLE_NAME}/")
    if any(part in ("", ".", "..") for part in parts):
        raise ValueError(f"the archive's {member.name!r} is not a plain path")
    if parts[-1].startswith(ATTRIBUTE_PREFIX):
        raise ValueError(f"the archive's {member.name!r} is an attribute record")


def read_update_archive(data: bytes) -> dict:
    """The files of the update archive DATA, as update_archive_bytes takes them. Raises ValueError
    for a damaged archive, an entry refuse_member refuses or a file listed twice."""
    files = {}
    try:
        with tarfile.open(fileobj=io.BytesIO(gzip.decompress(data)), mode="r:") as archive:
            for member in archive:
                refuse_member(member)
                if member.isdir():
                    continue
                name = member.name.removeprefix(BUNDLE_NAME + "/")
                if name in files:
                    raise ValueError(f"the archive lists {name!r} twice")
                files[name] = (archive.extractfile(member).read(), bool(member.mode & 0o111))
    except (tarfile.TarError, zlib.error, EOFError, OSError) as error:
        raise ValueError(f"the archive cannot be read: {error}") from error
    return files


def bundle_files(app: Path) -> dict:
    """The files of the bundle APP, as update_archive_bytes takes them. Raises ValueError for a
    link or a special file anywhere in it, and for a file Finder or a copy left there."""
    if app.is_symlink() or not app.is_dir():
        raise ValueError(f"{app} is not a bundle's folder")
    files = {}
    for path in sorted(app.rglob("*")):
        name = path.relative_to(app).as_posix()
        if path.is_symlink() or not (path.is_dir() or path.is_file()):
            raise ValueError(f"{app.name} holds {name}, which is not a folder or a regular file")
        if path.name == FINDER_FILE or path.name.startswith(ATTRIBUTE_PREFIX):
            raise ValueError(f"{app.name} holds {name}, which macOS left there: package a clean bundle")
        if path.is_file():
            files[name] = (path.read_bytes(), bool(path.stat().st_mode & 0o111))
    return files


def write_bundle(files: dict, app: Path) -> None:
    """Write FILES, as read_update_archive gives them, as the bundle APP, which must not exist."""
    app.mkdir(parents=True)
    for name, (data, executable) in files.items():
        path = app / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        path.chmod(0o755 if executable else 0o644)


def content_problems(found: dict, expected: dict) -> list:
    """What differs between an archive's files FOUND and the app's, EXPECTED, each by name."""
    problems = [f"it holds {name}, which the app does not" for name in sorted(set(found) - set(expected))]
    problems += [f"it has no {name}" for name in sorted(set(expected) - set(found))]
    for name in sorted(set(found) & set(expected)):
        (data, executable), (app_data, app_executable) = found[name], expected[name]
        if data != app_data:
            problems.append(f"its {name} differs from the app's")
        if executable != app_executable:
            problems.append(f"its {name} is {'' if executable else 'not '}executable, unlike the app's")
    return problems
