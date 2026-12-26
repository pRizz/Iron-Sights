"""What package_macos.py's bundle must be, and the checks that say what is wrong with one.

MAC-004 (scripts/port/macos_mac_004.md, Task 4). The bundle holds exactly the files of
bundle_sources(); its two Mach-O files are arm64 alone, built for the deployment target, carry no
LC_RPATH and link only the system and the bundled SDL2; its Info.plist is info_plist()'s; its
icon and defaults are the repository's bytes; and its signature verifies: ad hoc, or since MAC-006
(scripts/port/macos_mac_006.md, Task 1) one team's throughout, with the hardened runtime and a
secure timestamp, the image signed by the same team. Since MAC-005
(scripts/port/macos_mac_005.md, Task 3) it also holds the crash reporter: the SDK in Frameworks
and its helper beside the game, four Mach-O files in all, none keeping a debug map. The parsing
functions take the tools' text, so the tests need no Mac; bundle_problems() runs the tools.
Since UPD-005 (scripts/port/self_update_upd_005.md, Task 5) the update archive beside the image
must hold the image's app and nothing else (its form is package_macos_archive.py's), and the sums
file must list the image and the archive.
"""
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import notarize_macos  # noqa: E402  (beside this file)
import package_identity  # noqa: E402
from package_macos_archive import (ARCHIVE_NAME, BUNDLE_NAME, bundle_files, content_problems,  # noqa: E402
                                   read_update_archive, update_archive_bytes, write_bundle)

ROOT = Path(__file__).resolve().parents[2]
IDENTIFIER = "io.github.prizz.iron-sights"
EXECUTABLE = "IronSights"
LIBRARY = "libSDL2-2.0.0.dylib"
INSTALL_NAME = f"@executable_path/../Frameworks/{LIBRARY}"
SENTRY_LIBRARY = "libsentry.dylib"
SENTRY_INSTALL_NAME = f"@executable_path/../Frameworks/{SENTRY_LIBRARY}"
HELPER = "sentry-crash"
# The flavor the bundle's package.txt names (UPD-005), and where it is under Contents/.
FLAVOR = "macos-arm64-app"
PACKAGE_TXT = f"Resources/{package_identity.NAME}"
# The bundle's inner code, signed in this order before the bundle itself.
SIGNED_INNER = (f"Frameworks/{LIBRARY}", f"Frameworks/{SENTRY_LIBRARY}", f"MacOS/{HELPER}")
SYSTEM_PREFIXES = ("/usr/lib/", "/System/Library/")
SIGNATURE = "_CodeSignature/CodeResources"
# The package's defaults, as macos_platform_cases.DEFAULT_FILES and port_macos.h name them: the
# repository's file and its path under Contents/Resources.
DEFAULT_FILES = (("tools/gamecontrollerdb.txt", "gamecontrollerdb.txt"),
                 ("tools/gamecontrollerdefault.txt", "gamecontrollerdefault.txt"),
                 ("tools/midas_ini_help.txt", "midas_ini_help.txt"),
                 ("tools/shaders_base.txt", "Data/shaders_base.txt"))
# The notices, as the Linux packages name them: the repository's file and its name in Resources.
NOTICES = (("LICENSE", "LICENSE.txt"),
           ("port/fast3d/third_party/save-backup-LICENSE.txt", "Save-Transfer-LICENSE.txt"),
           ("port/fast3d/open_assets/LICENSE", "Open-Assets-LICENSE.txt"),
           # rcheevos (MIT, FORK-136), in every package: package_windows.py says why
           ("port/third_party/rcheevos/LICENSE", "rcheevos-LICENSE.txt"))
ICON = ("port/mac/IronSights.icns", "IronSights.icns")
VOLUME_NAME = "Iron Sights"
IMAGE_NAME = "Iron-Sights-macos-arm64.dmg"
SUMS_NAME = "SHA256SUMS-macos-arm64.txt"
BUILD_INPUTS_NAME = "macos-arm64-build-inputs.json"
NOTE_SOURCE, NOTE_NAME = "scripts/port/macos/START-HERE.txt", "START-HERE.txt"
# What the image holds at its root: the app, a link to /Applications to drag it onto, the note.
IMAGE_ENTRIES = {BUNDLE_NAME: None, "Applications": "/Applications", NOTE_NAME: None}
DETACH_SECONDS = 60
USAGE = "Iron Sights reads the ROM file its settings name when that file is in this folder."
IDENTIFIER_FORM = re.compile(r"^[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+$")
MINOS = re.compile(r"^\s*minos (\S+)$", re.MULTILINE)


def valid_identifier(identifier: str) -> bool:
    """True for a reverse-domain bundle identifier: letters, digits and hyphens, in at least two
    parts joined by periods (Apple's form; no space or underscore)."""
    return IDENTIFIER_FORM.match(identifier) is not None


def bundle_sources(build: Path) -> dict:
    """The bundle's files under Contents/ and where each comes from: a path to copy, or None for
    what the packager writes (Info.plist, build-inputs.json, package.txt) and codesign writes."""
    resources = {f"Resources/{name}": ROOT / source for source, name in DEFAULT_FILES + NOTICES + (ICON,)}
    resources.update({"Resources/SDL2-LICENSE.txt": build / "SDL2-LICENSE.txt",
                      "Resources/build-info.json": build / "generated/build-info.json",
                      "Resources/build-inputs.json": None,
                      PACKAGE_TXT: None,
                      "Resources/Sentry-LICENSE.txt": build / "Sentry-LICENSE.txt",
                      "Resources/sentry-build.json": None})
    return {"Info.plist": None, f"MacOS/{EXECUTABLE}": build / EXECUTABLE,
            f"MacOS/{HELPER}": build / HELPER, f"Frameworks/{LIBRARY}": None,
            f"Frameworks/{SENTRY_LIBRARY}": build / SENTRY_LIBRARY, **resources, SIGNATURE: None}


def sentry_build_info(record: dict, digests: dict) -> dict:
    """The bundle's sentry-build.json, as the Linux packages write theirs: the pinned SDK the release
    tree's RECORD names, and the bundled files' SHA-256 values (DIGESTS), taken after stripping."""
    return dict(sdk_version=record["sentry_version"], sdk_commit=record["sentry_commit"],
                architecture="aarch64", backend=record["sentry_backend"], sha256=digests)


def info_plist(build_info: dict, target: str, identifier: str = IDENTIFIER) -> dict:
    """The bundle's Info.plist for a tree whose build-info.json is BUILD_INFO, built for TARGET.
    It has no LSUIElement: the app belongs in the Dock, and a hidden run keeps itself out."""
    if not valid_identifier(identifier):
        raise ValueError(f"{identifier!r} is not a bundle identifier")
    version = str(build_info["build_number"])
    return {"CFBundleIdentifier": identifier, "CFBundleExecutable": EXECUTABLE,
            "CFBundleName": "Iron Sights", "CFBundleDisplayName": "Iron Sights",
            "CFBundlePackageType": "APPL", "CFBundleInfoDictionaryVersion": "6.0",
            "CFBundleDevelopmentRegion": "en", "CFBundleShortVersionString": version,
            "CFBundleVersion": version, "CFBundleIconFile": "IronSights",
            "LSMinimumSystemVersion": target,
            "LSApplicationCategoryType": "public.app-category.action-games",
            "NSHighResolutionCapable": True, "NSPrincipalClass": "NSApplication",
            "NSDesktopFolderUsageDescription": USAGE, "NSDocumentsFolderUsageDescription": USAGE,
            "NSDownloadsFolderUsageDescription": USAGE}


def file_list_problems(found: set, expected: set) -> list:
    """What differs between the files FOUND in a bundle and the EXPECTED list, each by name."""
    return ([f"a file no list names: {path}" for path in sorted(found - expected)]
            + [f"a file is missing: {path}" for path in sorted(expected - found)])


def link_problems(name: str, otool_l: str, own_id: str = "", allowed: tuple = (INSTALL_NAME,)) -> list:
    """What is wrong with what NAME links, from `otool -L` text: anything but the system's
    libraries and the ALLOWED bundled ones (SDL2 by default). A library's own install name
    (OWN_ID) is its first line."""
    problems = []
    for line in otool_l.splitlines()[1:]:
        path = line.strip().split(" (")[0]
        if path and path != own_id and path not in allowed and not path.startswith(SYSTEM_PREFIXES):
            problems.append(f"{name} links {path}")
    return problems


def load_command_problems(name: str, otool_load: str, target: str) -> list:
    """What is wrong with NAME's load commands, from `otool -l` text: an LC_RPATH, or a minos
    other than TARGET."""
    problems = [f"{name} has an LC_RPATH"] if "cmd LC_RPATH" in otool_load else []
    found = MINOS.findall(otool_load)
    if found != [target]:
        problems.append(f"{name} is built for {found or 'no macOS'}, not {target}")
    return problems


def reporter_record_problems(info: dict, found: dict) -> list:
    """What differs between sentry-build.json's INFO and the bundled reporter files' SHA-256
    values (FOUND), each by name."""
    return [f"Resources/sentry-build.json does not match the bundled {name}"
            for name in sorted(set(info.get("sha256", {})) | set(found))
            if info.get("sha256", {}).get(name) != found.get(name)]


def debug_map_problems(name: str, nm_ap: str) -> list:
    """A debug map left in NAME, from `nm -ap` text: its OSO entries name object files of the
    build tree, under the builder's home, which `strings -a` does not show (MAC-005 Task 1)."""
    count = sum(1 for line in nm_ap.splitlines() if " OSO " in line)
    return [f"{name} keeps a debug map of {count} object files"] if count else []


def plist_problems(found: dict, expected: dict) -> list:
    """What differs between a bundle's Info.plist and EXPECTED, key by key."""
    return [f"Info.plist {key}: {found.get(key)!r}, expected {expected.get(key)!r}"
            for key in sorted(set(found) | set(expected)) if found.get(key) != expected.get(key)]


STAPLED_TICKET = "CodeResources"
FLAGS = re.compile(r"\bflags=0x[0-9a-f]+\(([^)]*)\)")


def signature_form(codesign_display: str) -> str | None:
    """How a file is signed, from `codesign -dv` text: "adhoc", its Team ID, or None if unsigned."""
    lines = codesign_display.splitlines()
    if "Signature=adhoc" in lines:
        return "adhoc"
    teams = [line.split("=", 1)[1] for line in lines if line.startswith("TeamIdentifier=")]
    return teams[0] if teams and teams[0] != "not set" else None


def signature_problems(codesign_display: str, maybe_identifier: str | None = IDENTIFIER,
                       maybe_team: str | None = None, runtime: bool = True) -> list:
    """What is wrong with a signature, from `codesign -dv` text. Without MAYBE_TEAM it must be ad
    hoc; with one (MAC-006 Task 1) it must be that team's, with a secure timestamp and, for code
    (RUNTIME), the hardened runtime. MAYBE_IDENTIFIER, when given, is the signature's identifier."""
    lines = codesign_display.splitlines()
    if maybe_team is None:
        problems = [] if "Signature=adhoc" in lines else ["the signature is not ad hoc"]
    elif f"TeamIdentifier={maybe_team}" not in lines:
        problems = [f"the signature is not by team {maybe_team}"]
    else:
        flags = [flag for match in FLAGS.finditer(codesign_display) for flag in match[1].split(",")]
        problems = [] if not runtime or "runtime" in flags else ["the signature has no hardened runtime"]
        if not any(line.startswith("Timestamp=") for line in lines):
            problems.append("the signature has no secure timestamp")
    if maybe_identifier is not None and f"Identifier={maybe_identifier}" not in lines:
        problems.append(f"the signature is not for {maybe_identifier}")
    return problems


def output(*args) -> subprocess.CompletedProcess:
    """One query of a macOS tool, its output and errors together, never raising on its status."""
    return subprocess.run([str(arg) for arg in args], capture_output=True, text=True, timeout=120)


def files_under(folder: Path) -> set:
    """Every file under FOLDER, by its path relative to it."""
    return {path.relative_to(folder).as_posix() for path in folder.rglob("*") if path.is_file()}


def mach_o_problems(contents: Path, target: str) -> list:
    """The four Mach-O files' architecture, load commands, links, strings and debug maps. The game
    may link the bundled SDL2; the SDK and its helper link only the system."""
    problems = []
    for relative, own_id, allowed in ((f"MacOS/{EXECUTABLE}", "", (INSTALL_NAME,)),
                                      (f"Frameworks/{LIBRARY}", INSTALL_NAME, ()),
                                      (f"Frameworks/{SENTRY_LIBRARY}", SENTRY_INSTALL_NAME, ()),
                                      (f"MacOS/{HELPER}", "", ())):
        path = contents / relative
        if not path.is_file():
            continue
        archs = output("lipo", "-archs", path).stdout.split()
        if archs != ["arm64"]:
            problems.append(f"{relative} holds {archs}, not arm64 alone")
        problems += load_command_problems(relative, output("otool", "-l", path).stdout, target)
        problems += link_problems(relative, output("otool", "-L", path).stdout, own_id, allowed)
        problems += debug_map_problems(relative, output("nm", "-ap", path).stdout)
        text = output("strings", "-a", path).stdout
        problems += [f"{relative} names {word}" for word in ("/Users/", str(ROOT)) if word in text]
    return problems


def package_text_problems(contents: Path) -> list:
    """What is wrong with the package.txt under CONTENTS: bytes that are not FLAVOR's. A missing
    one is the file list's to name."""
    package = contents / PACKAGE_TXT
    if not package.is_file() or package.read_bytes() == package_identity.text(FLAVOR):
        return []
    return [f"{PACKAGE_TXT} does not name {FLAVOR} as the packager writes it"]


def bundle_problems(app: Path, target: str) -> list:
    """Everything wrong with the bundle APP for TARGET, each by name; empty for a good one."""
    contents = app / "Contents"
    found = files_under(contents)
    # stapler keeps a notarized app's ticket in Contents/CodeResources (MAC-006 Task 2); only a
    # team-signed bundle can have one, and stapler validate checks it, so it is no stray file.
    if STAPLED_TICKET in found and bundle_team(app) is not None:
        found.discard(STAPLED_TICKET)
    problems = file_list_problems(found, set(bundle_sources(Path())))
    problems += mach_o_problems(contents, target)
    plist = contents / "Info.plist"
    lint = output("plutil", "-lint", plist)
    if lint.returncode != 0:
        problems.append(f"plutil: {lint.stdout.strip()}")
    else:
        build_info = json.loads((contents / "Resources/build-info.json").read_text())
        problems += plist_problems(plistlib.loads(plist.read_bytes()), info_plist(build_info, target))
    for source, name in DEFAULT_FILES + (ICON,):
        copy = contents / "Resources" / name
        if copy.is_file() and copy.read_bytes() != (ROOT / source).read_bytes():
            problems.append(f"Resources/{name} differs from {source}")
    problems += package_text_problems(contents)
    record = contents / "Resources/sentry-build.json"
    if record.is_file():
        found = {path.name: hashlib.sha256(path.read_bytes()).hexdigest()
                 for path in (contents / "Frameworks" / SENTRY_LIBRARY, contents / "MacOS" / HELPER) if path.is_file()}
        problems += reporter_record_problems(json.loads(record.read_text()), found)
    for relative in SIGNED_INNER:
        inner = output("codesign", "--verify", "--strict", contents / relative)
        if inner.returncode != 0:
            problems.append(f"codesign --verify {relative}: {inner.stderr.strip().splitlines()[:1]}")
    verify = output("codesign", "--verify", "--deep", "--strict", app)
    if verify.returncode != 0:
        lines = [line for line in verify.stderr.splitlines() if line.strip()]
        problems.append("codesign --verify --deep --strict: " + " / ".join(lines[:3]))
    problems += signature_kind_problems(app)
    return problems


def bundle_team(app: Path) -> str | None:
    """The Team ID the bundle APP is signed by, or None for an ad hoc or unsigned one."""
    form = signature_form(output("codesign", "-dv", app).stderr)
    return None if form in (None, "adhoc") else form


def signature_kind_problems(app: Path) -> list:
    """The bundle's signature and its inner code's: all ad hoc, or all one team's with the hardened
    runtime and a secure timestamp (MAC-006 Task 1). Mixing them is refused: the hardened runtime
    will not load code of another team (MAC-005)."""
    display = output("codesign", "-dv", app).stderr
    if signature_form(display) is None:
        return ["the bundle is not signed"]
    maybe_team = bundle_team(app)
    problems = signature_problems(display, IDENTIFIER, maybe_team)
    for relative in SIGNED_INNER:
        inner = output("codesign", "-dv", app / "Contents" / relative).stderr
        problems += [f"{relative}: {problem}" for problem in signature_problems(inner, None, maybe_team)]
    return problems


def image_entries(folder: Path) -> dict:
    """The entries at FOLDER's root: each name, with a link's target or None."""
    return {path.name: (str(path.readlink()) if path.is_symlink() else None) for path in folder.iterdir()}


def entry_problems(found: dict) -> list:
    """What differs between an image's root entries and IMAGE_ENTRIES, each by name."""
    problems = [f"the image holds {name}, which no list names" for name in sorted(set(found) - set(IMAGE_ENTRIES))]
    problems += [f"the image has no {name}" for name in sorted(set(IMAGE_ENTRIES) - set(found))]
    return problems + [f"{name} links {found[name]}, not {target}" for name, target in IMAGE_ENTRIES.items()
                       if name in found and found[name] != target]


def detach(mount: Path) -> list:
    """Detach the image at MOUNT within DETACH_SECONDS, forcing it the second time; a problem
    naming the mount point if it is still attached."""
    for extra in ([], ["-force"]):
        try:
            if output("hdiutil", "detach", mount, *extra).returncode == 0:
                return []
        except subprocess.TimeoutExpired:
            pass
    return [f"the image is still attached at {mount}: detach it with hdiutil detach -force"]


def archive_problems(archive: Path, app: Path, work: Path, notarized: bool) -> list:
    """Everything wrong with the update archive ARCHIVE of the bundle APP: it must hold APP's files,
    bytes and executable bits, and what it unpacks to, under WORK, must keep APP's seal and, when
    NOTARIZED, its ticket and Gatekeeper's acceptance. The unpacked copy is always removed."""
    try:
        files = read_update_archive(archive.read_bytes())
        problems = content_problems(files, bundle_files(app))
    except ValueError as error:
        return [str(error)]
    if problems:
        return problems
    folder = work / "update archive"
    if folder.exists():
        shutil.rmtree(folder)
    unpacked = folder / BUNDLE_NAME
    try:
        write_bundle(files, unpacked)
        verify = output("codesign", "--verify", "--deep", "--strict", unpacked)
        if verify.returncode != 0:
            problems.append(f"codesign --verify --deep --strict: {verify.stderr.strip()}")
        if notarized:
            ticket = output(*notarize_macos.validate_args(unpacked))
            if ticket.returncode != 0:
                problems.append(f"stapler validate: {(ticket.stdout + ticket.stderr).strip()}")
            verdict = output(*notarize_macos.spctl_args(unpacked, "app"))
            problems += notarize_macos.spctl_problems(verdict.returncode, verdict.stdout + verdict.stderr, unpacked)
    finally:
        shutil.rmtree(folder)
    return problems


def sums_problems(sums: Path) -> list:
    """What is wrong with the checksum file SUMS: the image and the update archive beside it must
    each have a line, as shasum writes one, with that file's own SHA-256. `shasum -c` passes a
    sums file that lacks a line, and an updater refuses an archive that has none."""
    lines = [line.partition("  ") for line in sums.read_text().splitlines()]
    problems = []
    for name in (IMAGE_NAME, ARCHIVE_NAME):
        listed = [digest for digest, _, listed_name in lines if listed_name == name]
        if not sums.with_name(name).is_file():
            problems.append(f"no {name} beside it")
            continue
        actual = hashlib.sha256(sums.with_name(name).read_bytes()).hexdigest()
        if not listed:
            problems.append(f"no line for {name}")
        problems += [f"{name} is listed as {digest}, but its SHA-256 is {actual}"
                     for digest in listed if digest != actual]
    return problems


def archive_beside_problems(image: Path, app: Path, work: Path) -> list:
    """What is wrong with the update archive beside IMAGE, whose app is APP, and with the sums file
    that lists the two. The build inputs beside them say whether the package was notarized."""
    archive, inputs, sums = (image.with_name(name) for name in (ARCHIVE_NAME, BUILD_INPUTS_NAME, SUMS_NAME))
    missing = [f"no {path.name} beside the image" for path in (archive, inputs, sums) if not path.is_file()]
    if missing:
        return missing
    notarized = json.loads(inputs.read_text())["notarized"]
    return ([f"{SUMS_NAME}: {problem}" for problem in sums_problems(sums)]
            + [f"{ARCHIVE_NAME}: {problem}" for problem in archive_problems(archive, app, work, notarized)])


def image_problems(image: Path, work: Path, target: str) -> list:
    """Everything wrong with the disk image IMAGE for TARGET: it must verify, attach read-only,
    hold IMAGE_ENTRIES, its app must pass bundle_problems where it is, on the image, the update
    archive beside it must hold that app, and the sums must list both. It is attached under WORK,
    unlisted, and detached in every case."""
    verify = output("hdiutil", "verify", image)
    if verify.returncode != 0:
        return [f"hdiutil verify: {verify.stderr.strip() or verify.stdout.strip()}"]
    mount = work / "image"
    mount.mkdir(parents=True, exist_ok=True)
    attach = output("hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint", mount, image)
    if attach.returncode != 0:
        return [f"hdiutil attach: {attach.stderr.strip()}"]
    try:
        problems = entry_problems(image_entries(mount))
        if (mount / BUNDLE_NAME).is_dir():
            problems += [f"on the image: {problem}" for problem in bundle_problems(mount / BUNDLE_NAME, target)]
            maybe_team = bundle_team(mount / BUNDLE_NAME)
            if maybe_team is not None:
                image_display = output("codesign", "-dv", image).stderr
                problems += [f"the image: {problem}"
                             for problem in signature_problems(image_display, None, maybe_team, runtime=False)]
            problems += archive_beside_problems(image, mount / BUNDLE_NAME, work)
        note = mount / NOTE_NAME
        if note.is_file() and note.read_bytes() != (ROOT / NOTE_SOURCE).read_bytes():
            problems.append(f"{NOTE_NAME} differs from {NOTE_SOURCE}")
    finally:
        problems_on_detach = detach(mount)
    if not problems_on_detach:
        mount.rmdir()
    return problems + problems_on_detach


# What a run of the real bundle could leave in the real home (MAC-004 Task 6): the identifier's
# defaults domain, its preferences file and its saved window state.
HOME_TRACES = (Path("Library/Preferences") / f"{IDENTIFIER}.plist",
               Path("Library/Saved Application State") / f"{IDENTIFIER}.savedState")
CHECK_SECONDS = 3600
SCRIPTS = Path(__file__).resolve().parent
# What keeps a run off the screen: the runners' variables must hold them all.
HIDDEN_VARIABLES = ("SDL_VIDEODRIVER", "GE_WINDOW_HIDDEN", "SDL_MAC_BACKGROUND_APP")


def home_traces(home: Path, domains: str) -> set:
    """What of the identifier the real HOME holds, given `defaults domains`' text DOMAINS."""
    found = {str(trace) for trace in HOME_TRACES if (home / trace).exists()}
    if IDENTIFIER in [name.strip() for name in domains.split(",")]:
        found.add(f"the defaults domain {IDENTIFIER}")
    return found


def home_problems(before: set, after: set) -> list:
    """Each trace of the identifier that a check's runs added to the real home."""
    return [f"the real home gained {trace}" for trace in sorted(after - before)]


def hidden_problems(variables: dict) -> list:
    """Why a check whose runs get VARIABLES would show something: a hiding variable missing."""
    return [f"the runs' variables lack {name}" for name in HIDDEN_VARIABLES if name not in variables]


def step(label: str, args: list, log: Path, env: dict | None = None) -> list:
    """Run one of the check's tools, its output in LOG; its problem when it fails, naming the log
    and its last line."""
    log.parent.mkdir(parents=True, exist_ok=True)
    print(f"package_macos: {label}...", flush=True)
    with log.open("w", encoding="utf-8") as stream:
        try:
            status = subprocess.run([str(arg) for arg in args], stdout=stream, stderr=subprocess.STDOUT,
                                    env=env, timeout=CHECK_SECONDS).returncode
        except subprocess.TimeoutExpired:
            return [f"{label}: timed out after {CHECK_SECONDS} s (log: {log})"]
    lines = log.read_text(encoding="utf-8", errors="replace").splitlines()
    last = lines[-1] if lines else "(no output)"
    print(f"package_macos: {label}: {last}", flush=True)
    return [] if status == 0 else [f"{label}: exit {status}: {last} (log: {log})"]


def platform_args(app: Path, maybe_rom: Path | None, work: Path, in_place: bool) -> list:
    """The platform check of the bundle APP, in place or on copies."""
    rom = ["--no-rom"] if maybe_rom is None else ["--rom", maybe_rom]
    return [sys.executable, SCRIPTS / "macos_platform.py", "check", "--bundle", app,
            *(["--in-place"] if in_place else []), *rom, "--work", work]


def mission_args(app: Path, rom: Path, work: Path) -> list:
    """The 20 missions, hidden, with pictures, run from the bundle APP where it is."""
    return [sys.executable, SCRIPTS / "audit_buffers.py", "--mission-smoke", app / "Contents/MacOS" / EXECUTABLE,
            "--rom", rom, "--video", "--in-place", "--frames", "1800", "--jobs", "4",
            "--output", work / "missions/missions.json"]


def package_check(image: Path, maybe_rom: Path | None, work: Path, target: str) -> int:
    """The package check (verification 11): the image, then from the image attached read-only the
    platform cases in place and the 20 missions, then the bundle copied out and the platform cases
    on copies of it, then the real home's traces of the identifier. Prints each result and ends
    `package_macos: OK (N checks)` or a FAIL line for each failure."""
    import lp64_play_run  # noqa: E402  (beside this file; it needs the path set by its caller)
    refused = hidden_problems(lp64_play_run.VIDEO_VARIABLES)
    if refused:
        print(f"package_macos: refused: {refused[0]}", file=sys.stderr)
        return 2
    work.mkdir(parents=True, exist_ok=True)
    home = Path.home()
    before = home_traces(home, output("defaults", "domains").stdout)
    results = [("the image", image_problems(image, work / "image check", target))]
    mount = work / "image"
    mount.mkdir(exist_ok=True)
    attach = output("hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint", mount, image)
    if attach.returncode != 0:
        results.append(("attaching the image", [attach.stderr.strip()]))
    else:
        copy = work / "copied out" / BUNDLE_NAME
        try:
            app = mount / BUNDLE_NAME
            results.append(("the platform cases on the image", step(
                "the platform cases on the image", platform_args(app, maybe_rom, work / "platform on the image", True),
                work / "logs/platform on the image.log")))
            if maybe_rom is not None:
                players = work / "home of a player"
                players.mkdir(exist_ok=True)
                results.append(("the 20 missions from the image", step(
                    "the 20 missions from the image", mission_args(app, maybe_rom, work),
                    work / "logs/missions.log", dict(os.environ, TMPDIR=str(players)))))
            if copy.parent.exists():
                subprocess.run(["rm", "-rf", str(copy.parent)], check=True, timeout=120)
            copy.parent.mkdir(parents=True)
            subprocess.run(["ditto", str(app), str(copy)], check=True, timeout=120)
        finally:
            results.append(("detaching the image", detach(mount)))
        results.append(("the platform cases on a copy", step(
            "the platform cases on a copy", platform_args(copy, maybe_rom, work / "platform on a copy", False),
            work / "logs/platform on a copy.log")))
    after = home_traces(home, output("defaults", "domains").stdout)
    results.append(("the real home left alone", home_problems(before, after)))
    failed = [(label, problems) for label, problems in results if problems]
    for label, problems in failed:
        for problem in problems:
            print(f"package_macos: FAIL {label}: {problem}")
    if failed:
        return 1
    print(f"package_macos: OK ({len(results)} checks)")
    return 0
