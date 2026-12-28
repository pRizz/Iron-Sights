"""Layouts and verdicts for update_cycle.py (FORK-095, UPD-004): no network, no processes.

A case is one released package installed in CASE/game with a player's data beside it (or, for
an AppImage, in CASE/xdg/iron-sights, its XDG data folder, and for the Mac's app, alone in
CASE/game, in CASE/data): a ROM, a save, a texture pack, a font pack, a midas.ini with a changed
setting and the case's mode, and, outside an AppImage, a controller file the player edited.
CASE/before.json records what the checks compare with.
"""
import hashlib
import io
import json
from pathlib import Path
import re
import tarfile
import zipfile

import package_identity
import package_macos_archive as app_archive

PLAYER_FILES = {
    "Data/Saves/cycle-check.txt": b"a file the game never writes stands for the saves\n",
    "Data/TexturePacks/cycle-pack/README.txt": b"a texture pack the player copied in\n",
    "Data/FontPacks/gepd/cycle-check.txt": b"the Enhanced fonts' folder\n",
}
ROM = "Data/baserom.u.z64"
EDITED = "gamecontrollerdefault.txt"
EDIT_MARK = b"\n# a line the player added (update_cycle.py)\n"
MODES = ("automatic", "notify")
FLAVORS = tuple(package_identity.FLAVORS)
# A released Mac app's note when it moves itself, which a case's app must never do.
MOVING = "moving to "
RESULTS = "not eligible|not due|up to date|failed|installed|available|cancelled|blocked"
RESULT = re.compile(rf"^\d+ build \d+: ({RESULTS}) \(", re.M)


def kind(flavor):
    """zip, tar, appimage, deck or app: how the flavor is unpacked and started. ValueError for a
    flavor that is unknown or that this tool has no way to start."""
    if flavor not in package_identity.FLAVORS:
        raise ValueError(f"unknown package flavor {flavor!r}")
    if flavor.endswith("-appimage"):
        return "appimage"
    if flavor.startswith("steamdeck-"):
        return "deck"
    if flavor.endswith("-tar"):
        return "tar"
    if flavor.startswith("windows-") and flavor.endswith("-zip"):
        return "zip"
    if flavor.startswith("macos-") and flavor.endswith("-app"):
        return "app"
    raise ValueError(f"update_cycle.py cannot start the flavor {flavor} yet")


def app_path(case):
    """Where a Mac case's app is, alone in a folder of its own."""
    return case / "game" / app_archive.BUNDLE_NAME


def data_root(case, flavor):
    """Where the player's Data and midas.ini live for FLAVOR."""
    return case / {"appimage": "xdg/iron-sights", "app": "data"}.get(kind(flavor), "game")


def sha256(data):
    return hashlib.sha256(data).hexdigest()


def file_sha(path):
    return sha256(path.read_bytes()) if path.is_file() else None


def ini_text(mode):
    return f"[display]\nfullscreen=windowed\n[updates]\nmode={mode}\n"


def _strip_top(names):
    """The package's top folder ("" when its entries do not share one)."""
    tops = {name.split("/", 1)[0] for name in names}
    if len(tops) == 1 and all("/" in name for name in names):
        return next(iter(tops)) + "/"
    return ""


def unpack(name, data, dest):
    """Writes package NAME's files (DATA) under DEST without its top folder; refuses links."""
    files = {}
    if name.endswith(".AppImage"):
        files[name] = data
    elif name.endswith(".zip"):
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            files = {info.filename: archive.read(info) for info in archive.infolist() if not info.is_dir()}
    elif name.endswith(".tar.gz"):
        with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as archive:
            for member in archive.getmembers():
                if member.issym() or member.islnk():
                    raise ValueError(f"{name} holds a link: {member.name}")
                if member.isfile():
                    files[member.name] = archive.extractfile(member).read()
    else:
        raise ValueError(f"unknown package {name}")
    top = _strip_top(list(files))
    for path, content in files.items():
        target = dest / path[len(top):]
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(content)


def player_hashes(root):
    return {path: file_sha(root / path) for path in (ROM, *PLAYER_FILES)}


def app_files(case):
    """The installed app's files as its archive holds them, or None when it is not a sound bundle."""
    try:
        return app_archive.bundle_files(app_path(case))
    except (OSError, ValueError):
        return None


def files_sha(files):
    """One digest of an app's FILES: every path, its bytes and whether it is executable."""
    if files is None:
        return None
    lines = (f"{sha256(data)} {int(executable)} {name}\n" for name, (data, executable) in sorted(files.items()))
    return sha256("".join(lines).encode())


def old_build(case, flavor=None):
    """The installed build number, from the package's build-info.json (None in an AppImage)."""
    top = app_path(case) / "Contents/Resources" if flavor and kind(flavor) == "app" else case / "game"
    info = top / "build-info.json"
    return json.loads(info.read_text(encoding="utf-8"))["build_number"] if info.is_file() else None


def lay_out(case, flavor, mode, package, data, rom, build):
    """Installs package (its name, DATA) in CASE as FLAVOR released as BUILD; returns before.json's record."""
    if mode not in MODES:
        raise ValueError(f"unknown mode {mode!r}")
    game, root = case / "game", data_root(case, flavor)
    if kind(flavor) == "app":
        app_archive.write_bundle(app_archive.read_update_archive(data), app_path(case))
    else:
        unpack(package, data, game)
    (root / "Data").mkdir(parents=True, exist_ok=True)
    (root / ROM).write_bytes(rom)
    for path, content in PLAYER_FILES.items():
        (root / path).parent.mkdir(parents=True, exist_ok=True)
        (root / path).write_bytes(content)
    (root / "midas.ini").write_text(ini_text(mode), encoding="utf-8", newline="\n")
    before = {"flavor": flavor, "mode": mode, "package": package, "build": build,
              "player": player_hashes(root), "package_sha": sha256(data)}
    if kind(flavor) == "app":
        # The player's copy is beside the data: the game copies its own there only when missing.
        edited = root / EDITED
        edited.write_bytes((app_path(case) / "Contents/Resources" / EDITED).read_bytes() + EDIT_MARK)
        before["edited"] = file_sha(edited)
        before["app_sha"] = files_sha(app_files(case))
    elif kind(flavor) != "appimage":
        edited = game / EDITED
        edited.write_bytes(edited.read_bytes() + EDIT_MARK)
        before["edited"] = file_sha(edited)
    (case / "before.json").write_text(json.dumps(before, indent=1) + "\n", encoding="utf-8")
    return before


def finished(log, mode):
    """Whether the run in LOG (Data/Updates/log.txt) has nothing more to do."""
    ends = ("reached the legal screen", "cannot restart", "cannot update itself", MOVING)
    if any(end in log for end in ends):
        return True
    results = RESULT.findall(log)
    return bool(results) if mode == "notify" else any(result != "installed" for result in results)


def installed_tag(log):
    match = re.search(r"installed \(installed: (build-[0-9.]+-[0-9a-f]{12})\)", log)
    return match.group(1) if match else None


def moved_to(log):
    """The app a Mac case's game said it was moving to, or None."""
    match = re.search(r"moving to (.+) without asking$", log, re.M)
    return match.group(1) if match else None


def new_build(log):
    match = re.search(r"start 1 of build (\d+) after its install", log)
    return int(match.group(1)) if match else None


def listed_mismatches(game):
    """The files SHA256SUMS.txt lists whose bytes differ from it (or that are missing)."""
    sums = game / package_identity.SUMS
    if not sums.is_file():
        return ["SHA256SUMS.txt"]
    wrong = []
    for line in sums.read_text(encoding="utf-8").splitlines():
        digest, _, path = line.partition("  ")
        if file_sha(game / path) != digest:
            wrong.append(path)
    return wrong


def _common(case, before, log):
    root = data_root(case, before["flavor"])
    ini = (root / "midas.ini").read_text(encoding="utf-8") if (root / "midas.ini").is_file() else ""
    return root, {
        "player data is unchanged (ROM, save, packs)": player_hashes(root) == before["player"],
        "midas.ini keeps its settings": f"mode={before['mode']}" in ini and "fullscreen=windowed" in ini,
        "no swap journal is left": not (root / "Data/Updates/journal.txt").exists(),
    }


def _found_newer(before, log):
    found = re.search(r"available \(a newer build is available: (\d+)\)", log)
    return found is not None and (before["build"] is None or int(found.group(1)) > before["build"])


def _app_checks(case, before, log, maybe_new_files, signed):
    """The Mac case's own checks. MAYBE_NEW_FILES: the installed release's app; SIGNED: whether
    codesign accepts the app now on disk."""
    files = app_files(case)
    checks = {
        "the app's signature is valid": signed,
        "the app did not move": MOVING not in log,
        "only the app is in its folder": [path.name for path in (case / "game").iterdir()]
        == [app_archive.BUNDLE_NAME],
        "the edited file is untouched": file_sha(data_root(case, before["flavor"]) / EDITED) == before["edited"],
    }
    if before["mode"] == "notify":
        checks["the launch's check found a newer build"] = _found_newer(before, log)
        checks["nothing was installed"] = files_sha(files) == before["app_sha"]
        checks["the game did not restart"] = "restart" not in log
        return checks
    build = new_build(log)
    checks["the launch installed a newer release"] = installed_tag(log) is not None
    checks["the new build confirmed at the legal screen"] = (
        build is not None and f"build {build} reached the legal screen" in log)
    checks["no .old file is left"] = not any((case / "game").rglob("*.old"))
    checks["the staging folder is gone"] = not any((case / "data/Data/Updates").glob("build-*"))
    checks["the new build is newer"] = build is not None and build > before["build"]
    checks["the app is the new release's"] = (maybe_new_files is not None and files == maybe_new_files
                                              and old_build(case, before["flavor"]) == build)
    return checks


def verdict(case, before, log, new_package_sha=None, maybe_new_files=None, signed=False):
    """Named checks for a finished case. NEW_PACKAGE_SHA: the installed release's AppImage hash;
    MAYBE_NEW_FILES and SIGNED are the Mac app's (_app_checks)."""
    root, checks = _common(case, before, log)
    if kind(before["flavor"]) == "app":
        return dict(checks, **_app_checks(case, before, log, maybe_new_files, signed))
    game, appimage = case / "game", kind(before["flavor"]) == "appimage"
    current = file_sha(game / before["package"]) if appimage else None
    if before["mode"] == "notify":
        checks["the launch's check found a newer build"] = _found_newer(before, log)
        checks["nothing was installed"] = (current == before["package_sha"] if appimage
                                           else old_build(case) == before["build"])
        checks["the game did not restart"] = "restart" not in log
        if not appimage:
            checks["the edited file is untouched"] = file_sha(game / EDITED) == before["edited"]
        return checks
    build = new_build(log)
    checks["the launch installed a newer release"] = installed_tag(log) is not None
    checks["the new build confirmed at the legal screen"] = (
        build is not None and f"build {build} reached the legal screen" in log)
    checks["no .old file is left"] = not any(game.rglob("*.old"))
    checks["the staging folder is gone"] = not any((root / "Data/Updates").glob("build-*"))
    checks["the new build is newer"] = build is not None and build > before["build"]
    if appimage:
        checks["the AppImage is the new release's"] = current is not None and current == new_package_sha
    else:
        checks["the program files are the new package's"] = (old_build(case) == build
                                                             and not listed_mismatches(game))
        checks["the edited file was kept as .edited"] = file_sha(game / (EDITED + ".edited")) == before["edited"]
    return checks
