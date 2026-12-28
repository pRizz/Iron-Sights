"""The cases of update_e2e_macos.py for the move of an app that cannot replace itself (FORK-095, UPD-007
Task 8); that tool runs them. In all but the last, build 100 runs from a disk image attached read-only at
WORK/run dir/image, and the folders a move may use are WORK/run dir/places/first and second, never a real
Applications folder:

    move           without asking: build 200 is placed in `first`, started and confirmed, and tells the player
                   so; its next start does not
    notify-move    in Notify: the launch finds build 200, holds nothing and moves nothing; at the next one the
                   page's button moves the app
    move-replace   `first` holds build 100: it is replaced, and kept until the legal screen
    move-start     `first` holds build 200: it is started, and nothing is downloaded
    move-foreign   `first` holds another signer's app: it is left alone, and `second` takes the new one
    move-rollback  the placed app never reaches the legal screen: its third start takes it away again
    press-install  an app that can replace itself, in Notify: the page's Install updates it in place

The page's presses are the test build's own switch; no input device gives one, unless the tool is run with
--by-hand, which leaves the switch out for the person at the Mac. With --visible --by-hand the third start
of `move-rollback` also shows its message box, which no other run does, and waits for the person's click. In
`notify-move`'s first launch GE_AUTOBTN taps B while the check runs, which does nothing: a held screen
would skip.
"""
import contextlib
from pathlib import Path

import package_macos
import package_macos_archive as archive
import package_macos_checks as package
import update_e2e_macos_checks as checks
import update_e2e_macos_move_checks as verdicts

VOLUME_NAME = "Iron Sights update check"
SLOW_ANSWER_SECONDS = 3
# B (0x4000), tapped from the 30th to the 150th reading of the pad: half a second to 2.5 s into the run.
TAP_B = "0x4000,30,150,1"
BOX_SECONDS = 120  # how long the person at the Mac has to answer move-rollback's box


def mount_point(work: Path) -> Path:
    return verdicts.MoveLayout(work).mount


def image_of(run) -> Path:
    """The image of build 100's app, made once a run of the tool."""
    image = run.work / "build 100.dmg"
    if not image.exists():
        folder = run.work / "image folder"
        package_macos.run("ditto", run.app, folder / archive.BUNDLE_NAME)
        made = package.output("hdiutil", "create", "-volname", VOLUME_NAME, "-srcfolder", folder, "-fs", "HFS+",
                              "-format", "UDZO", image)
        if made.returncode != 0:
            raise ValueError(f"hdiutil create: {made.stderr.strip()}")
    return image


@contextlib.contextmanager
def on_an_image(run, maybe_first: Path | None = None, mode: str = "automatic"):
    """The folders of a case with Updates on MODE, with the image attached; MAYBE_FIRST is copied into `first`."""
    image, before = image_of(run), run.layout
    run.layout = layout = verdicts.MoveLayout(run.work)
    try:
        run.new_run(mode)
        first = layout.destinations[0]
        first.parent.mkdir(parents=True)
        if maybe_first is not None:
            package_macos.run("ditto", maybe_first, first)
        layout.mount.mkdir()
        try:
            attached = package.output("hdiutil", "attach", "-nobrowse", "-readonly", "-noautoopen", "-mountpoint",
                                      layout.mount, image)
            if attached.returncode != 0:
                raise ValueError(f"hdiutil attach: {attached.stderr.strip()}")
            yield layout
        finally:
            if layout.mount.is_mount():
                problems = package.detach(layout.mount)
                if problems:
                    raise ValueError(problems[0])
    finally:
        run.layout = before


def for_person(run, extra: dict | None) -> dict | None:
    """EXTRA as it is, or in a run --by-hand without its switches, after a line that says what to do."""
    if not run.by_hand:
        return extra
    extra, maybe_todo = verdicts.by_hand(extra)
    if maybe_todo is not None:
        print(f"BY HAND, this launch: {maybe_todo}", flush=True)
    return extra


def files_at(app: Path) -> dict:
    return archive.bundle_files(app) if app.is_dir() else {}


def play(run, downloads: str, extra: dict | None = None, keep_look: bool = False, arguments: tuple = (),
         **options) -> verdicts.Moved:
    """One run with ARGUMENTS, and what it left. With KEEP_LOOK the kept app is read whole as the new build counts its first
    start, and from then on each poll of the log sees whether it and the journal are there."""
    layout, seen, polls = run.layout, [], []
    program = layout.updates / checks.TAG / "previous" / checks.PROGRAM

    def look() -> None:
        there = program.is_file(), (layout.updates / "journal.txt").is_file()  # in this order: kept_until_confirmed
        if there not in polls[-1:]:
            polls.append(there)
        if not seen:
            try:
                seen.append(run.kept())
            except (OSError, ValueError):  # it was being deleted: not whole any more
                seen.append({})

    evidence = run.play(downloads, *arguments, extra=verdicts.move_variables(layout, for_person(run, extra)),
                        maybe_each_poll=look if keep_look else None, **options)
    apps = tuple(files_at(app) for app in layout.destinations)
    names = [path for pattern in ("*", "*/*") for path in layout.places.glob(pattern)]
    return verdicts.Moved(
        layout=layout, run=evidence, apps=apps,
        places=tuple(sorted(path.relative_to(layout.places).as_posix() for path in names)),
        verified=tuple(bool(files) and package.output("codesign", "--verify", "--deep", "--strict", app).returncode == 0
                       for files, app in zip(apps, layout.destinations)),
        kept=run.kept(), maybe_kept_at_start=seen[0] if seen else None, kept_polls=tuple(polls))


def judge(run, part: str, moved: verdicts.Moved, results: dict) -> None:
    run.judge(part, {**results, **checks.clean_ends(moved.run)})
    run.times(part, moved.run, since=checks.STARTING)


def make_due(layout: checks.Layout) -> None:
    state = layout.updates / "state.txt"
    state.write_text(verdicts.made_due(state.read_text(encoding="utf-8")), encoding="utf-8")


PRESS = {"GE_UPDATE_TEST_PRESS": "1"}


# ---- the cases --------------------------------------------------------------------------------------

def move(run, downloads: str) -> None:
    with on_an_image(run) as layout:
        moved = play(run, downloads)
        judge(run, "move", moved, verdicts.move_results(moved))
        moved = play(run, downloads, maybe_app=layout.destinations[0])
        judge(run, "move, the moved app again", moved, verdicts.told_before_results(moved))


def notify_move(run, downloads: str) -> None:
    with on_an_image(run, mode="notify") as layout:
        run.answer_seconds = SLOW_ANSWER_SECONDS
        try:
            moved = play(run, downloads, {"GE_AUTOBTN": TAP_B})
        finally:
            run.answer_seconds = 0
        judge(run, "notify-move, launch 1", moved, verdicts.notified_results(moved, SLOW_ANSWER_SECONDS))
        make_due(layout)
        moved = play(run, downloads, PRESS)
        judge(run, "notify-move, launch 2", moved, verdicts.pressed_results(moved))


def move_replace(run, downloads: str) -> None:
    with on_an_image(run, run.app):
        moved = play(run, downloads, keep_look=True)
        judge(run, "move-replace", moved, verdicts.replace_results(moved))


def move_start(run, downloads: str) -> None:
    with on_an_image(run, run.new_app):
        moved = play(run, downloads)
        judge(run, "move-start", moved, verdicts.start_results(moved))


def move_foreign(run, downloads: str) -> None:
    with on_an_image(run, run.foreign_app):
        moved = play(run, downloads)
        judge(run, "move-foreign", moved, verdicts.foreign_results(moved, archive.bundle_files(run.foreign_app)))


def start_3(run, downloads: str, placed: Path) -> None:
    """The start that takes the PLACED app away. Its message box is shown only to a person who is there."""
    if not (run.args.visible and run.by_hand):
        moved = play(run, downloads, frames=1, maybe_app=placed)
        run.judge("move-rollback, start 3", verdicts.rolled_back_results(moved))
        return
    print(f"BY HAND, this launch: read the message box and click its button, within {BOX_SECONDS} s. It must say:\n"
          f"    {verdicts.box_text(placed)}", flush=True)
    moved = play(run, downloads, frames=1, maybe_app=placed, maybe_box_seconds=BOX_SECONDS)
    answered = verdicts.box_results(moved, BOX_SECONDS)
    print(f"start 3 ended with status {moved.run.status} after {moved.run.seconds:.1f} s")
    if moved.run.status == -9:
        print(f"the box was not answered in {BOX_SECONDS} s, or never came: the game was ended")
    run.judge("move-rollback, start 3", {**answered, **verdicts.rolled_back_results(moved)})


def move_rollback(run, downloads: str) -> None:
    with on_an_image(run) as layout:
        placed = layout.destinations[0]
        moved = play(run, downloads, kill_at_restart=True)
        run.judge("move-rollback, the move", verdicts.killed_results(moved))
        for number in (1, 2):
            moved = play(run, downloads, frames=1, maybe_app=placed)
            judge(run, f"move-rollback, start {number}", moved, verdicts.failed_start_results(moved, number))
        start_3(run, downloads, placed)
        make_due(layout)
        moved = play(run, downloads)
        judge(run, "move-rollback, the image's app again", moved, verdicts.old_again_results(moved))


def press_install(run, downloads: str) -> None:
    run.lay_out("notify")
    evidence = run.play(downloads, extra=for_person(run, PRESS))
    run.judge("press-install", {**verdicts.press_install_results(evidence, run.layout.app / checks.PROGRAM),
                                **checks.clean_ends(evidence)})
    run.times("press-install", evidence)


CASES = {"move": move, "notify-move": notify_move, "move-replace": move_replace, "move-start": move_start,
         "move-foreign": move_foreign, "move-rollback": move_rollback, "press-install": press_install}
