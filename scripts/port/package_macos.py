"""The macOS package: Iron Sights.app from an allow-list, signed ad hoc; no player data is swept in.

MAC-004 (scripts/port/macos_mac_004.md, Task 4), beside package_linux.py. It packages the release
tree macos_build.py makes and nothing else:

    python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/dist

It refuses a folder that already holds a bundle, and a tree that is not a release tree: a test
build (package_linux.py's refusals by cache option), a game that is not arm64 alone, a
build-info.json that does not name aarch64, a tree without macos-build.json, an SDL2 that is not
the one that file records (Homebrew's is refused), or a minos that is not the deployment target.
It also refuses a tree with the in-game updater, until UPD-008, or an updater test build.
The bundle holds exactly package_macos_checks.bundle_sources(); the game, the Sentry SDK and its
helper are stripped of their debug maps (their dSYMs stay in the tree), the game and SDL2 are
pointed at the bundled SDL2, and the inner code (SIGNED_INNER) and then the bundle are signed.
Nothing touches the bundle after that. The SDK and helper (MAC-005 Task 3) must be the ones
macos-build.json records.

With --identity (or MACOS_SIGNING_IDENTITY), MAC-006 (scripts/port/macos_mac_006.md, Task 1), the
inner code, the bundle and then the image are signed with that keychain identity instead, with the
hardened runtime (code only), a secure timestamp and no entitlements. It must be a Developer ID
Application certificate, unless --development allows an Apple Development one for a local test.
With --notarize as well (Task 2, decision 2), the signed app is notarized and stapled, the image is
made from the stapled app, then signed, notarized and stapled, before its sums are written
(notarize_macos.py; --keychain-profile NAME, or the MACOS_NOTARY_* variables).

Then (Task 5) it writes Iron-Sights-macos-arm64.dmg, holding the app, a link to /Applications and
START-HERE.txt, with SHA256SUMS-macos-arm64.txt, macos-arm64-build-info.json and
macos-arm64-build-inputs.json beside it, checks the image attached read-only, and prints its path.
Before the image, from the same finished app, it writes Iron-Sights-macos-arm64-update.tar.gz for
the in-game updater (UPD-005 Task 5, package_macos_archive.py); the sums list both, and the check
holds the archive to the image's app and the sums to both files.

    python3 scripts/port/package_macos.py check IMAGE --rom ROM --work FOLDER   (--no-rom for CI)

checks the package as a player gets it (Task 6): see package_macos_checks.package_check.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
from typing import NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
from macos_build import deployment_target  # noqa: E402  (beside this file)
from package_linux import (TRUE, UNSHIPPABLE_OPTIONS, cache_options,  # noqa: E402
                           holds_update_test_switch, option_is_on, refuse_comparison_build)
import package_identity  # noqa: E402  (beside this file)
import package_macos_checks as checks  # noqa: E402
import notarize_macos  # noqa: E402  (beside this file)

STEP_SECONDS = 300
# hdiutil create of a 7.6 MB bundle takes about 4 s; past this it has hung.
IMAGE_SECONDS = 600
BUILD_INFO_NAME = "macos-arm64-build-info.json"
IDENTITY_LINE = re.compile(r'^\s*\d+\) ([0-9A-F]{40}) "(.+)"$', re.MULTILINE)
# Words only the updater's code holds (port_update_ui.c), so a game with them has the updater.
UPDATER_MARK = b"; this copy cannot update itself"
KINDS = (("Developer ID Application:", "developer-id"), ("Apple Development:", "development"))


class Identity(NamedTuple):
    """A keychain signing identity: its certificate's SHA-1 and its kind (developer-id or development)."""
    sha1: str
    kind: str


def resolve_identity(wanted: str, listing: str, development: bool) -> Identity:
    """The one identity in `security find-identity -v -p codesigning`'s LISTING whose SHA-1 is WANTED
    or whose name holds it. Only a Developer ID Application certificate signs a download; an Apple
    Development one is taken only with DEVELOPMENT (a local test). Raises otherwise."""
    found = IDENTITY_LINE.findall(listing)
    # One certificate can be listed twice (the login keychain and the data protection keychain
    # Xcode also writes to, measured with the owner's Developer ID): it is one identity.
    matches = sorted({(sha1, name) for sha1, name in found if wanted.upper() == sha1 or wanted in name})
    if not matches:
        raise ValueError(f"no signing identity in the keychain matches {wanted!r}")
    if len(matches) > 1:
        raise ValueError(f"{wanted!r} matches several signing identities: give the certificate's SHA-1")
    sha1, name = matches[0]
    kind = next((kind for prefix, kind in KINDS if name.startswith(prefix)), None)
    if kind == "developer-id" or (kind == "development" and development):
        return Identity(sha1, kind)
    raise ValueError(f"{sha1} is not a Developer ID Application certificate"
                     " (--development takes an Apple Development one, for a local test only)")


def codesign_args(path: Path, maybe_identity: Identity | None, maybe_identifier: str | None = None) -> list:
    """The signature of one piece of code: ad hoc as MAC-004 made it, or the identity's with the
    hardened runtime and a secure timestamp. No entitlements: the bundle needs none (MAC-006)."""
    identifier = ["--identifier", maybe_identifier] if maybe_identifier else []
    if maybe_identity is None:
        return ["codesign", "--force", "--sign", "-", "--timestamp=none", *identifier, path]
    return ["codesign", "--force", "--sign", maybe_identity.sha1, "--options", "runtime", "--timestamp",
            *identifier, path]


def image_codesign_args(image: Path, identity: Identity) -> list:
    """The image's own signature, which Gatekeeper reads before it opens the image."""
    return ["codesign", "--force", "--sign", identity.sha1, "--timestamp", image]


def signature_record(maybe_identity: Identity | None, maybe_team: str | None) -> dict:
    """How the package was signed, for its build inputs: the kind, the team and the certificate's
    SHA-1, never the certificate's name."""
    if maybe_identity is None:
        return {"signature": "adhoc"}
    return {"signature": maybe_identity.kind, "team_id": maybe_team, "certificate_sha1": maybe_identity.sha1}


def run(*args) -> None:
    """One packaging step, failing on a non-zero status."""
    subprocess.run([str(arg) for arg in args], check=True, timeout=STEP_SECONDS)


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def minos(path: Path) -> list:
    """The minimum macOS versions PATH's load commands name."""
    return checks.MINOS.findall(checks.output("otool", "-l", path).stdout)


def refuse_unshippable_tree(build: Path, target: str) -> Path:
    """Raise when BUILD is not a macOS release tree for TARGET; return its SDL2 library."""
    refuse_comparison_build(build)
    options = cache_options(build)
    for option, kind in UNSHIPPABLE_OPTIONS:
        if options.get(option, "OFF").upper() in TRUE:
            raise ValueError(f"{build} is {kind} ({option}=ON): it is never shipped")
    if options.get("GE_VIDEO", "OFF").upper() not in TRUE:
        raise ValueError(f"{build} is a build without video (GE_VIDEO=OFF): it is never shipped")
    game = build / checks.EXECUTABLE
    archs = checks.output("lipo", "-archs", game).stdout.split()
    if archs != ["arm64"]:
        raise ValueError(f"{game} holds {archs}, not arm64 alone")
    info = build / "generated/build-info.json"
    named = json.loads(info.read_text()).get("architecture") if info.is_file() else None
    if named != "aarch64":
        raise ValueError(f"{info} names architecture {named!r}, not aarch64")
    record_path = build / "macos-build.json"
    if not record_path.is_file():
        raise ValueError(f"{build} has no macos-build.json: build it with macos_build.py")
    record = json.loads(record_path.read_text())
    library = Path(checks.ROOT / record["sdl_prefix"] / "lib" / checks.LIBRARY)
    linked = [line.strip().split(" (")[0] for line in checks.output("otool", "-L", game).stdout.splitlines()[1:]]
    if str(library) not in linked:
        raise ValueError(f"{game} does not link the pinned SDL2 {library} (it links {linked})")
    if not library.is_file() or sha256(library) != record["sdl_library_sha256"]:
        raise ValueError(f"{library} is not the SDL2 macos-build.json records")
    for name, digest in record.get("sentry_sha256", {}).items():
        if not (build / name).is_file() or sha256(build / name) != digest:
            raise ValueError(f"{build / name} is not the Sentry file macos-build.json records")
    if set(record.get("sentry_sha256", {})) != {checks.SENTRY_LIBRARY, checks.HELPER}:
        raise ValueError(f"{record_path} records no Sentry SDK: build it with macos_build.py")
    for path in (game, library, build / checks.SENTRY_LIBRARY, build / checks.HELPER):
        if minos(path) != [target]:
            raise ValueError(f"{path} is built for {minos(path)}, not macOS {target}")
    return library


def refuse_updater_tree(build: Path) -> None:
    """Raise when BUILD has the in-game updater, or takes a test's releases (UPD-006), by its cache
    or by the game itself, which a cache changed since does not describe. The command line asks
    this, not make_bundle, which the updater's end-to-end run calls for a test build."""
    options = cache_options(build)
    if option_is_on(options, "GE_UPDATE_TEST"):
        raise ValueError(f"{build} is an updater test build (GE_UPDATE_TEST={options['GE_UPDATE_TEST']}):"
                         " it is never shipped")
    if option_is_on(options, "GE_MAC_UPDATER"):
        raise ValueError(f"{build} is a build with the in-game updater (GE_MAC_UPDATER={options['GE_MAC_UPDATER']}):"
                         " it is not shipped before UPD-008")
    game = build / checks.EXECUTABLE
    try:
        marked = game.is_file() and UPDATER_MARK in game.read_bytes()
    except OSError as error:
        raise ValueError(f"{game} cannot be read, so it may hold the in-game updater: {error.strerror}") from error
    if marked:
        raise ValueError(f"{game} holds the in-game updater, whatever the tree's cache says:"
                         " it is not shipped before UPD-008")
    try:
        held = game.is_file() and holds_update_test_switch(game)
    except OSError as error:
        raise ValueError(f"{game} cannot be read, so it may be an updater test build: {error.strerror}") from error
    if held:
        raise ValueError(f"{game} is an updater test build, whatever the tree's cache says: it is never shipped")


def copy(source: Path, target: Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)


def build_inputs(build: Path, library: Path) -> dict:
    """What the bundle was made from: the release tree's record and the bundled library's hash
    before the packager changed it."""
    return dict(schema=1, identifier=checks.IDENTIFIER, packager="scripts/port/package_macos.py",
                release_tree=json.loads((build / "macos-build.json").read_text()),
                sdl_library_sha256=sha256(library))


def make_bundle(build: Path, output: Path, maybe_identity: Identity | None = None) -> Path:
    """Make OUTPUT/Iron Sights.app from the release tree BUILD, signed ad hoc or by MAYBE_IDENTITY,
    and return its path."""
    target = deployment_target()
    library = refuse_unshippable_tree(build, target)
    app = output / checks.BUNDLE_NAME
    if app.exists():
        raise ValueError(f"{app} exists: use a fresh packaging folder")
    contents = app / "Contents"
    for relative, source in checks.bundle_sources(build).items():
        if source is not None:
            copy(source, contents / relative)
    copy(library, contents / "Frameworks" / checks.LIBRARY)
    game, bundled = contents / "MacOS" / checks.EXECUTABLE, contents / "Frameworks" / checks.LIBRARY
    reporter = (contents / "Frameworks" / checks.SENTRY_LIBRARY, contents / "MacOS" / checks.HELPER)
    for path in (game, *reporter):
        run("strip", "-S", path)
    run("install_name_tool", "-id", checks.INSTALL_NAME, bundled)
    run("install_name_tool", "-change", library, checks.INSTALL_NAME, game)
    build_info = json.loads((build / "generated/build-info.json").read_text())
    (contents / "Info.plist").write_bytes(plistlib.dumps(checks.info_plist(build_info, target)))
    (contents / "Resources/build-inputs.json").write_text(json.dumps(build_inputs(build, library), indent=2) + "\n")
    (contents / checks.PACKAGE_TXT).write_bytes(package_identity.text(checks.FLAVOR))
    for relative in checks.SIGNED_INNER:
        run(*codesign_args(contents / relative, maybe_identity))
    # The reporter's record names the files as shipped: stripped and signed. It is a resource, so
    # it is written before the bundle's own signature seals it.
    record = json.loads((build / "macos-build.json").read_text())
    reporting = checks.sentry_build_info(record, {path.name: sha256(path) for path in reporter})
    (contents / "Resources/sentry-build.json").write_text(json.dumps(reporting, indent=2) + "\n")
    run(*codesign_args(app, maybe_identity, checks.IDENTIFIER))
    return app


def hdiutil_create_args(folder: Path, image: Path) -> list:
    """The one command that writes the image from FOLDER. Never makehybrid: its image gives every
    file a com.apple.FinderInfo attribute, and codesign then refuses the bundle (measured)."""
    return ["hdiutil", "create", "-volname", checks.VOLUME_NAME, "-srcfolder", folder, "-fs", "HFS+",
            "-format", "UDZO", "-imagekey", "zlib-level=9", "-ov", image]


def sums_text(paths: list) -> str:
    """The SHA256SUMS file's text for PATHS, as sha256sum writes it."""
    return "".join(f"{sha256(path)}  {path.name}\n" for path in paths)


def image_inputs(app: Path, maybe_identity: Identity | None = None) -> dict:
    """The image's record: what the bundle was made from, how it was signed, the image's form."""
    inputs = json.loads((app / "Contents/Resources/build-inputs.json").read_text())
    return dict(inputs, **signature_record(maybe_identity, checks.bundle_team(app) if maybe_identity else None),
                image=dict(format="UDZO", filesystem="HFS+", zlib_level=9))


class NotarizationFailed(Exception):
    """Apple's notary service, stapler or Gatekeeper refused a submission; holds their problems."""


def make_update_archive(app: Path, output: Path) -> Path:
    """Write OUTPUT's update archive of the finished bundle APP and return its path. Raises
    ValueError for a link in the bundle, or a file macOS left there."""
    archive = output / checks.ARCHIVE_NAME
    archive.write_bytes(checks.update_archive_bytes(checks.bundle_files(app)))
    return archive


def make_image(app: Path, output: Path, maybe_identity: Identity | None = None, maybe_notarize=None,
               also_listed: tuple = ()) -> Path:
    """Write OUTPUT's image of APP, beside the link to /Applications and the note, signed by
    MAYBE_IDENTITY when given and notarized by MAYBE_NOTARIZE(path, kind) when given, with its
    records and the sums of it and of the files ALSO_LISTED; return the image's path."""
    staging = output / "image staging"
    if staging.exists():
        shutil.rmtree(staging)
    staging.mkdir(parents=True)
    run("ditto", app, staging / checks.BUNDLE_NAME)
    (staging / "Applications").symlink_to("/Applications")
    copy(checks.ROOT / checks.NOTE_SOURCE, staging / checks.NOTE_NAME)
    image = output / checks.IMAGE_NAME
    print(f"package_macos: writing {image.name}; hdiutil mounts a volume named "
          f"{checks.VOLUME_NAME!r}, unlisted, for a few seconds", flush=True)
    subprocess.run([str(arg) for arg in hdiutil_create_args(staging, image)], check=True, timeout=IMAGE_SECONDS,
                   stdout=subprocess.DEVNULL)
    shutil.rmtree(staging)
    if maybe_identity is not None:
        run(*image_codesign_args(image, maybe_identity))
    if maybe_notarize is not None:
        problems = maybe_notarize(image, "image")
        if problems:
            raise NotarizationFailed(problems)
    copy(app / "Contents/Resources/build-info.json", output / BUILD_INFO_NAME)
    inputs = dict(image_inputs(app, maybe_identity), notarized=maybe_notarize is not None)
    (output / checks.BUILD_INPUTS_NAME).write_text(json.dumps(inputs, indent=2) + "\n")
    (output / checks.SUMS_NAME).write_text(sums_text([image, *also_listed]))
    return image


def check_main(argv: list) -> int:
    """package_macos.py check IMAGE --rom ROM --work FOLDER (or --no-rom): the package check."""
    parser = argparse.ArgumentParser(prog="package_macos.py check", description=checks.package_check.__doc__)
    parser.add_argument("image", type=Path)
    parser.add_argument("--rom", type=Path)
    parser.add_argument("--no-rom", action="store_true", help="the structure, the image and the no-ROM cases (CI)")
    parser.add_argument("--work", type=Path, required=True)
    args = parser.parse_args(argv)
    if not args.no_rom and args.rom is None:
        parser.error("check needs --rom ROM or --no-rom")
    if sys.platform != "darwin":
        parser.error("the macOS package is checked on a Mac")
    maybe_rom = None if args.no_rom else args.rom.resolve(strict=True)
    return checks.package_check(args.image.resolve(strict=True), maybe_rom, args.work.resolve(), deployment_target())


def notarizer(credentials: list, minutes: int):
    """notarize(path, kind) with CREDENTIALS, waiting up to MINUTES for each submission."""
    return lambda path, kind: notarize_macos.notarize(path, kind, credentials, minutes)


def signing_options(args) -> tuple:
    """The identity and the notarizer the command line asks for, each None when it asks for none;
    raises ValueError on a combination that cannot sign a download."""
    if args.development and not args.identity:
        raise ValueError("--development needs --identity")
    if args.notarize and (not args.identity or args.development):
        raise ValueError("--notarize needs a Developer ID --identity")
    maybe_identity = None
    if args.identity:
        listing = checks.output("security", "find-identity", "-v", "-p", "codesigning").stdout
        maybe_identity = resolve_identity(args.identity, listing, args.development)
    maybe_notarize = None
    if args.notarize:
        credentials = notarize_macos.credential_args(args.keychain_profile, os.environ)
        maybe_notarize = notarizer(credentials, args.notary_timeout_minutes)
    return maybe_identity, maybe_notarize


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv[:1] == ["check"]:
        return check_main(argv[1:])
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--identity", default=os.environ.get("MACOS_SIGNING_IDENTITY") or None,
                        help="a keychain signing identity, by SHA-1 or name (default: ad hoc)")
    parser.add_argument("--development", action="store_true",
                        help="take an Apple Development identity: a local test, never a download")
    parser.add_argument("--notarize", action="store_true", help="notarize and staple the app and the image")
    parser.add_argument("--keychain-profile", help="the notarytool profile (else the MACOS_NOTARY_* variables)")
    parser.add_argument("--notary-timeout-minutes", type=int, default=notarize_macos.TIMEOUT_MINUTES)
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("the macOS package is made on a Mac")
    try:
        maybe_identity, maybe_notarize = signing_options(args)
    except ValueError as error:
        parser.error(str(error))
    build, output = args.build.resolve(), args.output.resolve()
    try:
        refuse_updater_tree(build)
        app = make_bundle(build, output, maybe_identity)
    except ValueError as refusal:
        print(f"package_macos: {refusal}", file=sys.stderr)
        return 1
    problems = checks.bundle_problems(app, deployment_target())
    if not problems and maybe_notarize is not None:
        problems = maybe_notarize(app, "app")
    if not problems:
        try:
            archive = make_update_archive(app, output)
        except (ValueError, OSError) as error:
            problems = [f"{checks.ARCHIVE_NAME}: {error}"]
    if not problems:
        try:
            image = make_image(app, output, maybe_identity, maybe_notarize, also_listed=(archive,))
        except NotarizationFailed as failure:
            problems = list(failure.args[0])
    if not problems:
        problems = checks.image_problems(image, output / "image check", deployment_target())
    for problem in problems:
        print(f"package_macos: {problem}", file=sys.stderr)
    if problems:
        return 1
    print(image)
    return 0


if __name__ == "__main__":
    sys.exit(main())
