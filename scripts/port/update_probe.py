"""Measure what macOS lets an app do to itself, with a small probe app that is never the game.

UPD-005 (scripts/port/self_update_upd_005.md), before the Mac's in-game updater is built. The probe
(macos/update_probe.c) is Iron Sights Update Probe.app, with its own identifier and its own folder
in Application Support; nothing here reads, moves or writes an installed Iron Sights.app or the
player's folder.

    python3 scripts/port/update_probe.py build [--identity NAME [--notarize --keychain-profile NAME]]
    python3 scripts/port/update_probe.py run CASE [--applications]
    python3 scripts/port/update_probe.py report
    python3 scripts/port/update_probe.py clean [--all] [--check]

build writes v1 and v2 of the probe under --output (build/mac/update-probe), signed ad hoc with no
identity. run lays a case out under --work (its work folder), leaves the probe its commands in
command.txt, starts it through Launch Services in the background and prints what it wrote to
report.txt; it fails when that is not what the case expects. The cases: launched (the plumbing), home
(the bundle swapped), unwritable (both swaps in a folder that refuses writes), verify (the signature
check on seven copies and on the game's size) and moved-start (a moved app started both ways; it
shows a Dock icon twice). Measure with the notarized builds: an ad hoc one is not what a player has.
verify also needs the game's app, packaged ad hoc and never started:

    python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/update-probe/game

Two cases are about an installed app (update_probe_installed.py). applications swaps the probe in
/Applications and in ~/Applications; a case that writes there is refused without --applications, which
says that the owner's leave was given. quarantine-image makes a disk image marked as a download and
prints the steps the owner takes with it; report --last 1h then gives what came of them.

report prints the last run's lines. clean removes every copy, image and folder of the probe but the
two builds, which later cases use; --all removes those too. In an Applications folder it takes only a
bundle with the probe's identifier, and fails on one that has the probe's name and not that. --check
removes nothing and fails while anything the same clean would remove is left.
"""
import argparse
from concurrent.futures import Future, ThreadPoolExecutor
from pathlib import Path
import plistlib
import shutil
import stat
import sys
import time
from typing import Callable, NamedTuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
from macos_build import deployment_target  # noqa: E402  (beside this file)
import notarize_macos  # noqa: E402
import package_macos  # noqa: E402
import update_probe_core as core  # noqa: E402
from update_probe_core import (BUNDLE_NAME, EXECUTABLE, IDENTIFIER, IMAGE_NAME, NAME,  # noqa: E402
                               RUN_SECONDS, SOUND, Folders, ProbeFailed, concluded, empty_place, lay_out,
                               opened_again, parse_report, report_text, short, start, system_verdict)
import update_probe_installed as installed  # noqa: E402
from update_probe_reading import (NO_ANSWER, Row, Seen, accepted, answer, app_info,  # noqa: E402
                                  read_only, refused)

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "scripts/port/macos/update_probe.c"
VERSIONS = (1, 2)
OUTPUT = ROOT / "build/mac/update-probe"
DOCK_SECONDS = 8
GAME_CHECKS = 5


def info_plist(version: int, target: str) -> dict:
    """The probe's Info.plist. LSUIElement keeps it out of the Dock until its dock command."""
    return dict(CFBundleIdentifier=IDENTIFIER, CFBundleName=NAME, CFBundleExecutable=EXECUTABLE,
                CFBundlePackageType="APPL", CFBundleShortVersionString=str(version), CFBundleVersion=str(version),
                LSMinimumSystemVersion=target, LSUIElement=True)


def compile_args(version: int, target: str, executable: Path) -> list:
    """The command that compiles VERSION of the probe for arm64 and macOS TARGET."""
    return ["clang", "-arch", "arm64", f"-mmacosx-version-min={target}", "-std=c11", "-O2", "-Wall", "-Wextra",
            "-Werror", "-Werror=unguarded-availability", f"-DPROBE_VERSION={version}", SOURCE, "-o", executable,
            "-framework", "Security", "-framework", "CoreFoundation", "-framework", "AppKit", "-lobjc"]


def build_version(version: int, output: Path, maybe_identity: package_macos.Identity | None) -> Path:
    """Make OUTPUT/vVERSION's bundle, in place of an earlier one, signed; return its path."""
    target = deployment_target()
    app = output / f"v{version}" / BUNDLE_NAME
    if app.exists():
        shutil.rmtree(app)
    contents = app / "Contents"
    for folder in ("MacOS", "Resources"):
        (contents / folder).mkdir(parents=True)
    package_macos.run(*compile_args(version, target, contents / "MacOS" / EXECUTABLE))
    (contents / "Info.plist").write_bytes(plistlib.dumps(info_plist(version, target)))
    (contents / "Resources/marker.txt").write_text(f"update probe version {version}\n")
    package_macos.run(*package_macos.codesign_args(app, maybe_identity, IDENTIFIER))
    package_macos.run("codesign", "--verify", "--deep", "--strict", app)
    return app


def build(output: Path, maybe_identity: package_macos.Identity | None, maybe_notarize) -> None:
    """Make both versions under OUTPUT, notarized by MAYBE_NOTARIZE(path, kind) when given."""
    for version in VERSIONS:
        app = build_version(version, output, maybe_identity)
        problems = maybe_notarize(app, "app") if maybe_notarize is not None else []
        if problems:
            raise ProbeFailed("\n".join(problems))
        print(app)


def launched(folders: Folders) -> list[str]:
    """The plumbing: v1 starts through Launch Services from its own path and reports."""
    app = lay_out(1, folders, "launched")
    found = [(line["version"], line["self"], line["verb"], line["result"]) for line in start(app, [])]
    expected = [("1", str(app), "launched", "ok")]
    return [] if found == expected else [f"the report holds {found}, not {expected}"]


def home(folders: Folders) -> list[str]:
    """v1 swaps its whole bundle for v2 in a folder the player can write to."""
    app, staged = lay_out(1, folders, "home"), lay_out(2, folders, "home/staged")
    kept = empty_place(folders, "home/kept")
    said = answer(start(app, [("swap-bundle", staged, kept)]), "swap-bundle")
    now, before = system_verdict(app), system_verdict(kept)
    return concluded([
        Row("swap-bundle, then the app at v1's path", said.result, now, f"ok; {SOUND}",
            accepted(said) and now == SOUND),
        Row("the bundle it kept (v1)", "-", before, SOUND, before == SOUND),
        opened_again(app, folders, "2"),
    ])


def owner(path: Path) -> str:
    return f"{path.owner()}:{path.group()} {stat.S_IMODE(path.stat().st_mode):o}"


def unwritable(folders: Folders) -> list[str]:
    """Both swaps by a v1 whose folder refuses writes and whose own bundle is the player's."""
    app, staged = lay_out(1, folders, "unwritable/locked"), lay_out(2, folders, "unwritable/staged")
    kept = empty_place(folders, "unwritable/kept")
    kept_contents = empty_place(folders, "unwritable/kept-contents") / "Contents"
    kept_contents.parent.mkdir()
    with read_only(app.parent):
        owners = f"folder {owner(app.parent)}; app {owner(app)}"
        bundle = answer(start(app, [("swap-bundle", staged, kept)]), "swap-bundle")
        after_bundle = system_verdict(app)
        contents = answer(start(app, [("swap-contents", staged, kept_contents)]), "swap-contents")
        after_contents = system_verdict(app)
        # a contents swap that was refused has to leave v1 there
        again = opened_again(app, folders, "2" if accepted(contents) else "1")
    return concluded([
        Row("who owns the folder and the app", "-", owners, "-", None),
        Row("swap-bundle", bundle.result, after_bundle, "errno:13:EACCES", bundle.result == "errno:13:EACCES"),
        Row("swap-contents", contents.result, after_contents, "open: is it a way in?",
            False if contents == NO_ANSWER else None),
        again,
    ])


def append_to_marker(app: Path) -> None:
    with (app / "Contents/Resources/marker.txt").open("a") as marker:
        marker.write("changed\n")


def sign_again(app: Path, maybe_identity: package_macos.Identity | None) -> None:
    """Replace APP's signature, with no timestamp asked of Apple's server."""
    args = package_macos.codesign_args(app, maybe_identity, IDENTIFIER)
    package_macos.run(*("--timestamp=none" if arg == "--timestamp" else arg for arg in args))


def sign_for_development(app: Path) -> None:
    listing = package_macos.checks.output("security", "find-identity", "-v", "-p", "codesigning").stdout
    sign_again(app, package_macos.resolve_identity("Apple Development:", listing, development=True))


# What is done to each copy of v2 before v1 checks it; only the first is to be accepted.
COPIES: dict[str, Callable[[Path], object]] = {
    "as built": lambda app: None,
    "marker.txt changed": append_to_marker,
    "a file added in Contents/Resources": lambda app: (app / "Contents/Resources/added.txt").write_text("added\n"),
    "marker.txt removed": lambda app: (app / "Contents/Resources/marker.txt").unlink(),
    "a file added in the bundle's root": lambda app: (app / "added.txt").write_text("added\n"),
    "signed again ad hoc": lambda app: sign_again(app, None),
    "signed again with the Apple Development identity": sign_for_development,
}


def verify(folders: Folders) -> list[str]:
    """v1 checks seven copies of v2 against its own requirement, then the game's seal for the time."""
    game = folders.build / "game" / package_macos.checks.BUNDLE_NAME
    if not game.is_dir():
        raise ProbeFailed(f"{game} is not there: package the game there first, as this file's opening says")
    app = lay_out(1, folders, "verify/checker")
    rows = []
    for number, (name, alter) in enumerate(COPIES.items()):
        copy = lay_out(2, folders, f"verify/{number}")
        alter(copy)
        said = answer(start(app, [("verify", copy)]), "verify")
        right = accepted(said) if number == 0 else refused(said)
        rows.append(Row(name, f"{said.result}, {said.ms} ms", system_verdict(copy),
                        "ok" if number == 0 else "a refusal", right))
    # a start for each: the game's check runs once in a process
    for number in range(GAME_CHECKS):
        said = answer(start(app, [("verify", game, "any")]), "verify")
        rows.append(Row(f"the game's app, seal alone, {number + 1}", f"{said.result}, {said.ms} ms", "-", "ok",
                        accepted(said)))
    return concluded(rows)


def watch(first: Future) -> list[Seen]:
    """Each different record Launch Services held of a probe, until FIRST is done and none runs."""
    seen = []
    deadline = time.monotonic() + RUN_SECONDS
    while time.monotonic() < deadline:
        ended = first.done()  # asked before the processes: the copy it started is then among them
        pids = package_macos.checks.output("pgrep", "-x", EXECUTABLE).stdout.split()
        records = [app_info(package_macos.checks.output("lsappinfo", "info", "-app", pid).stdout) for pid in pids]
        seen += [record for record in records if record is not None and record not in seen]
        if ended and not pids:
            return seen
        time.sleep(0.05)
    raise ProbeFailed(f"a probe still ran after {RUN_SECONDS} s; Launch Services held {seen}")


def start_moved(how: str, folders: Folders) -> Row:
    """v1 places v2 in another folder and starts it HOW; v2 shows in the Dock for a while."""
    app = lay_out(1, folders, f"moved-start/{how}/from")
    staged = lay_out(2, folders, f"moved-start/{how}/staged")
    moved = empty_place(folders, f"moved-start/{how}/to")
    before = len(report_text())
    with ThreadPoolExecutor(max_workers=1) as pool:
        first = pool.submit(start, app, [("place", staged, moved), ("start", how, moved), ("dock", DOCK_SECONDS)])
        seen = watch(first)
        first.result()
    lines = parse_report(report_text()[before:])
    said = "; ".join(f"version={line['version']} pid={line['pid']} {line['verb']} {line['result']}" for line in lines)
    held = ", then ".join(f"pid {record.pid} {record.type} version {record.version} at {record.bundle}"
                          for record in seen)
    # "ok" to start says only that execv or open did not fail: the copy itself has to answer
    answered = accepted(answer(lines, "dock", version="2"))
    in_dock = [record.bundle for record in seen if record.type == "Foreground"]
    return Row(f"place, start {how}, dock {DOCK_SECONDS}", said or NO_ANSWER.result,
               short(held, folders) or "Launch Services held no record",
               "version 2 answers, and its Dock icon is the app at the new place",
               answered and in_dock == [str(moved)])


def moved_start(folders: Folders) -> list[str]:
    """How a moved app is started so that the Dock and the system know it by its new place."""
    print(f"a Dock icon named {NAME} shows for {DOCK_SECONDS} s, twice", file=sys.stderr)
    return concluded([start_moved(how, folders) for how in ("exec", "open")])


class Case(NamedTuple):
    """A case: it lays its folders out, starts the probe and returns what went against expectation.
    One that writes to an Applications folder says so."""
    measure: Callable[[Folders], list[str]]
    applications: bool


CASES = {
    "launched": Case(launched, applications=False),
    "home": Case(home, applications=False),
    "unwritable": Case(unwritable, applications=False),
    "verify": Case(verify, applications=False),
    "moved-start": Case(moved_start, applications=False),
    "applications": Case(installed.applications, applications=True),
    # the owner installs from the image; the case itself writes to no Applications folder
    "quarantine-image": Case(installed.quarantine_image, applications=False),
}


def run_case(name: str, folders: Folders, applications: bool) -> list[str]:
    """Run one case on a fresh report, print the report, and return the case's problems. A case that
    writes to an Applications folder is refused, before anything starts, without APPLICATIONS."""
    case = CASES[name]
    if case.applications and not applications:
        raise ProbeFailed(f"{name} writes to an Applications folder: give --applications, which says"
                          " that the owner's leave was given")
    (core.SUPPORT / "report.txt").unlink(missing_ok=True)
    try:
        return case.measure(folders)
    finally:
        print(report_text(), end="")


def renamed_copies(folder: Path) -> list[Path]:
    """The probe's bundles under FOLDER that a swap or a move gave another name, and the Contents a
    contents swap kept, found by their executable."""
    copies = set()
    for executable in folder.rglob(f"MacOS/{EXECUTABLE}"):
        if BUNDLE_NAME in executable.parts:
            continue
        contents = executable.parents[1]
        in_bundle = contents.name == "Contents" and contents.parent != folder
        copies.add(contents.parent if in_bundle else contents)
    return sorted(copies)


def empty_folders(folders: Folders) -> list[Path]:
    """The empty folders in the work folder: a case's, or a bundle's whose Contents were moved out.
    Only in a work folder inside the build folder, where every folder is this tool's."""
    if not folders.work.is_relative_to(folders.build):
        return []
    return sorted(path for path in folders.work.rglob("*")
                  if path.is_dir() and not path.is_symlink() and not any(path.iterdir()))


def places(folders: Folders, builds: bool) -> list[Path]:
    """Everywhere something of the probe's may be: the one table clean and its check share. The two
    builds are in it only with BUILDS, since a notarized one costs a submission to make again."""
    return [
        *sorted(folders.work.rglob(BUNDLE_NAME)),
        *renamed_copies(folders.work),
        *empty_folders(folders),
        folders.build / IMAGE_NAME,
        core.SUPPORT,
        *installed.probe_copies(folders.applications),
        *(folders.build / f"v{version}" / BUNDLE_NAME for version in VERSIONS if builds),
    ]


def left(folders: Folders, builds: bool = False) -> list[Path]:
    """The places that hold something now, each once."""
    return [path for path in dict.fromkeys(places(folders, builds)) if path.exists()]


def clean(folders: Folders, builds: bool = False) -> list[Path]:
    """Remove what is left in every place; return what that was. It looks again after each pass,
    since a folder can be empty only once what it held is gone."""
    removed = []
    while found := left(folders, builds):
        for path in found:
            if not path.exists():
                continue  # it was inside one already removed
            if path.parent in folders.applications:
                installed.remove_copy(path, folders)
            elif path.is_dir() and not path.is_symlink():
                shutil.rmtree(path)
            else:
                path.unlink()
            removed.append(path)
    return removed


def clean_main(folders: Folders, check: bool, builds: bool) -> int:
    """clean, or with CHECK only its check; 1 while anything in its scope is left."""
    for path in [] if check else clean(folders, builds):
        print(f"removed {path}")
    remaining = left(folders, builds)
    for path in remaining:
        print(f"update_probe: left: {path}", file=sys.stderr)
    others = installed.strangers(folders.applications)
    for path in others:
        print(f"update_probe: left alone, not the probe by its identifier: {path}", file=sys.stderr)
    for path in left(folders, builds=True):
        if path not in remaining:
            print(f"kept, a build (clean --all removes it): {path}")
    return 1 if remaining or others else 0


def parser() -> argparse.ArgumentParser:
    """The command line."""
    top = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    verbs = top.add_subparsers(dest="verb", required=True)
    builder = verbs.add_parser("build", help="make v1 and v2 of the probe")
    builder.add_argument("--output", type=Path, default=OUTPUT)
    builder.add_argument("--identity", help="a Developer ID identity, by SHA-1 or name (default: ad hoc)")
    builder.add_argument("--notarize", action="store_true", help="notarize and staple both versions")
    builder.add_argument("--keychain-profile", help="the notarytool profile (else the MACOS_NOTARY_* variables)")
    builder.add_argument("--notary-timeout-minutes", type=int, default=notarize_macos.TIMEOUT_MINUTES)
    # package_macos.signing_options reads it; the probe is never signed for development.
    builder.set_defaults(development=False)
    runner = verbs.add_parser("run", help="run one case")
    runner.add_argument("case", choices=sorted(CASES))
    runner.add_argument("--applications", action="store_true",
                        help="the owner's leave was given for a case that writes to an Applications folder")
    cleaner = verbs.add_parser("clean", help="remove the cases' copies, the image and the probe's folder")
    cleaner.add_argument("--check", action="store_true", help="remove nothing; fail while any of them is left")
    cleaner.add_argument("--all", action="store_true", help="the two builds too")
    for verb in (runner, cleaner):
        verb.add_argument("--build", type=Path, default=OUTPUT, help="the folder build wrote")
        verb.add_argument("--work", type=Path, default=OUTPUT / "work", help="the cases' folder")
    reporter = verbs.add_parser("report", help="print the last run's report")
    reporter.add_argument("--last", metavar="TIME", help="and the installed copies' state and what the system logged"
                          " of the probe's permissions in that time (3m, 2h)")
    return top


def main(argv=None) -> int:
    top = parser()
    args = top.parse_args(argv)
    if sys.platform != "darwin":
        top.error("the update probe runs on a Mac")
    try:
        if args.verb == "report":
            print(report_text(), end="")
            if args.last:
                installed.report_installed(Folders(OUTPUT, OUTPUT / "work", installed.APPLICATIONS), args.last)
            return 0
        if args.verb == "build":
            build(args.output.resolve(), *package_macos.signing_options(args))
            return 0
        folders = Folders(args.build.resolve(), args.work.resolve(), installed.APPLICATIONS)
        installed.refuse_overlap(folders)
        if args.verb == "clean":
            return clean_main(folders, args.check, args.all)
        problems = run_case(args.case, folders, args.applications)
    except (ProbeFailed, ValueError) as error:
        problems = [str(error)]
    for problem in problems:
        print(f"update_probe: {problem}", file=sys.stderr)
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
