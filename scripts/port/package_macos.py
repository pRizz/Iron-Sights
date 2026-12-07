"""The macOS package: Iron Sights.app from an allow-list, signed ad hoc; no player data is swept in.

MAC-004 (scripts/port/macos_mac_004.md, Task 4), beside package_linux.py. It packages the release
tree macos_build.py makes and nothing else:

    python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/dist

It refuses a folder that already holds a bundle, and a tree that is not a release tree: a test
build (package_linux.py's refusals by cache option), a game that is not arm64 alone, a
build-info.json that does not name aarch64, a tree without macos-build.json, an SDL2 that is not
the one that file records (Homebrew's is refused), or a minos that is not the deployment target.
The bundle holds exactly package_macos_checks.bundle_sources(); the game, the Sentry SDK and its
helper are stripped of their debug maps (their dSYMs stay in the tree), the game and SDL2 are
pointed at the bundled SDL2, and the inner code (SIGNED_INNER) and then the bundle are signed.
Nothing touches the bundle after that. The SDK and helper (MAC-005 Task 3) must be the ones
macos-build.json records.

Then (Task 5) it writes Iron-Sights-macos-arm64.dmg, holding the app, a link to /Applications and
START-HERE.txt, with SHA256SUMS-macos-arm64.txt, macos-arm64-build-info.json and
macos-arm64-build-inputs.json beside it, checks the image attached read-only, and prints its path.

    python3 scripts/port/package_macos.py check IMAGE --rom ROM --work FOLDER   (--no-rom for CI)

checks the package as a player gets it (Task 6): see package_macos_checks.package_check.
"""
import argparse
import hashlib
import json
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
from macos_build import deployment_target  # noqa: E402  (beside this file)
from package_linux import TRUE, UNSHIPPABLE_OPTIONS, cache_options, refuse_comparison_build  # noqa: E402
import package_macos_checks as checks  # noqa: E402

STEP_SECONDS = 300
# hdiutil create of a 7.6 MB bundle takes about 4 s; past this it has hung.
IMAGE_SECONDS = 600
BUILD_INFO_NAME = "macos-arm64-build-info.json"
BUILD_INPUTS_NAME = "macos-arm64-build-inputs.json"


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


def copy(source: Path, target: Path) -> None:
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(source, target)


def build_inputs(build: Path, library: Path) -> dict:
    """What the bundle was made from: the release tree's record and the bundled library's hash
    before the packager changed it."""
    return dict(schema=1, identifier=checks.IDENTIFIER, packager="scripts/port/package_macos.py",
                release_tree=json.loads((build / "macos-build.json").read_text()),
                sdl_library_sha256=sha256(library))


def make_bundle(build: Path, output: Path) -> Path:
    """Make OUTPUT/Iron Sights.app from the release tree BUILD and return its path."""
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
    for relative in checks.SIGNED_INNER:
        run("codesign", "--force", "--sign", "-", "--timestamp=none", contents / relative)
    # The reporter's record names the files as shipped: stripped and signed. It is a resource, so
    # it is written before the bundle's own signature seals it.
    record = json.loads((build / "macos-build.json").read_text())
    reporting = checks.sentry_build_info(record, {path.name: sha256(path) for path in reporter})
    (contents / "Resources/sentry-build.json").write_text(json.dumps(reporting, indent=2) + "\n")
    run("codesign", "--force", "--sign", "-", "--timestamp=none", "--identifier", checks.IDENTIFIER, app)
    return app


def hdiutil_create_args(folder: Path, image: Path) -> list:
    """The one command that writes the image from FOLDER. Never makehybrid: its image gives every
    file a com.apple.FinderInfo attribute, and codesign then refuses the bundle (measured)."""
    return ["hdiutil", "create", "-volname", checks.VOLUME_NAME, "-srcfolder", folder, "-fs", "HFS+",
            "-format", "UDZO", "-imagekey", "zlib-level=9", "-ov", image]


def sums_text(paths: list) -> str:
    """The SHA256SUMS file's text for PATHS, as sha256sum writes it."""
    return "".join(f"{sha256(path)}  {path.name}\n" for path in paths)


def image_inputs(app: Path) -> dict:
    """The image's record: what the bundle was made from, how it was signed, the image's form."""
    inputs = json.loads((app / "Contents/Resources/build-inputs.json").read_text())
    return dict(inputs, signature="adhoc", image=dict(format="UDZO", filesystem="HFS+", zlib_level=9))


def make_image(app: Path, output: Path) -> Path:
    """Write OUTPUT's image of APP, beside the link to /Applications and the note, with its sums
    and records; return the image's path."""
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
    copy(app / "Contents/Resources/build-info.json", output / BUILD_INFO_NAME)
    (output / BUILD_INPUTS_NAME).write_text(json.dumps(image_inputs(app), indent=2) + "\n")
    (output / checks.SUMS_NAME).write_text(sums_text([image]))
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


def main(argv=None) -> int:
    argv = sys.argv[1:] if argv is None else argv
    if argv[:1] == ["check"]:
        return check_main(argv[1:])
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args(argv)
    if sys.platform != "darwin":
        parser.error("the macOS package is made on a Mac")
    output = args.output.resolve()
    app = make_bundle(args.build.resolve(), output)
    problems = checks.bundle_problems(app, deployment_target())
    if not problems:
        image = make_image(app, output)
        problems = checks.image_problems(image, output / "image check", deployment_target())
    for problem in problems:
        print(f"package_macos: {problem}", file=sys.stderr)
    if problems:
        return 1
    print(image)
    return 0


if __name__ == "__main__":
    sys.exit(main())
