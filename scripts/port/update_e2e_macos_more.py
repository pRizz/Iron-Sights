"""Further cases of update_e2e_macos.py for the move of an app that cannot replace itself (FORK-095, UPD-008
Task 5); that tool runs them, staged as update_e2e_macos_move.py stages its own:

    move-again           after a move that was confirmed the image's app is opened again: the moved app is
                         started, nothing is placed, and the pop-up does not come again
    blocked              another copy's install in place waits to be confirmed: the move is refused and the page
                         asks for that copy; it is started and confirms, and the page offers the move again
    move-mission         a mission begins during the page's move: before the place it is dropped, and the page
                         says so; during it the load waits and the moved app starts instead; and one that finds
                         the app there while Dam is played starts it when Dam has ended
    move-no-start        `first` holds build 200 whose program may not be run: this copy goes on, and the page
                         offers the move again
    update-now           --update-now moves the app in Notify and in Off, and the moved app's own forced check
                         leaves the state's record of the move
    move-rollback-older  `first` holds build 100, and the new app placed over it never reaches the legal screen:
                         its third start puts build 100 back and restarts into it
    move-deadline        the place is held for longer than a mission's load waits: the mission is played, the
                         install finishes in it, and the next start is counted and confirmed; and, moved by the
                         page, the game itself starts the placed app when the mission has ended

and one that moves nothing:

    no-build-info        the release has no macos-arm64-build-info.json, which is how the updates of players' Macs
                         are stopped: in Automatic and in Notify the launch's check fails and the game goes on,
                         and the next launch does not ask

GE_UPDATE_TEST_PAGE has the test build note what the Updates page says, whenever that changes: a hidden run
cannot open the page. GE_KILLBOND ends the mission that has to end. move-mission and move-deadline
are not for --by-hand: their press has to come within seconds.
"""
import contextlib
import json
import time

import package_macos
import package_macos_archive as archive
import update_e2e_macos_checks as checks
import update_e2e_macos_more_checks as verdicts
import update_e2e_macos_move as move

PAGE = {"GE_UPDATE_TEST_PAGE": "1"}
# Dam, 4 s into the title: past the page's press, which comes about 1 s after the launch's check.
DAM = {"GE_STAGE": "dam", "GE_STAGE_AFTER": "240", "GE_UPDATE_TEST_LEAVE_MS": "0"}
LAUNCH_REQUESTS = 2  # the build info and the sums, which a check asks for
SLOW_ANSWER_SECONDS = 4  # twice, from the press on: Dam is loaded by then, and the game waits 5 for an answer
HELD_MS = 20000  # well past Dam's load and its 10 seconds
SHORT = 120  # frames of a launch that is only to show its page


@contextlib.contextmanager
def answering(run, before_answer):
    """The local server calls BEFORE_ANSWER before each of its answers."""
    kept, run.before_answer = run.before_answer, before_answer
    try:
        yield
    finally:
        run.before_answer = kept


@contextlib.contextmanager
def newest_once_moved(run):
    """The server's newest build becomes the one every run of this tool takes itself for, once the archive was
    asked for. The moved app still believes it is build 100, and build 200 would be news to it."""
    info = run.releases["good"] / package_macos.BUILD_INFO_NAME
    before = info.read_text(encoding="utf-8")

    def before_answer() -> None:
        if any(path.endswith("/" + archive.ARCHIVE_NAME) for path in run.requests):
            info.write_text(json.dumps(dict(json.loads(before), build_number=checks.OLD_BUILD)), encoding="utf-8")

    try:
        with answering(run, before_answer):
            yield
    finally:
        info.write_text(before, encoding="utf-8")


@contextlib.contextmanager
def without_build_info(run):
    """The server answers 404 for the Mac's build info; the release's other files are there."""
    info = run.releases["good"] / package_macos.BUILD_INFO_NAME
    before = info.read_bytes()
    info.unlink()
    try:
        yield
    finally:
        info.write_bytes(before)


# ---- the cases --------------------------------------------------------------------------------------

def move_again(run, downloads: str) -> None:
    with move.on_an_image(run) as layout:
        moved = move.play(run, downloads)
        move.judge(run, "move-again, the move", moved, verdicts.moved_first_results(moved))
        move.make_due(layout)
        moved = move.play(run, downloads)
        move.judge(run, "move-again, the old copy", moved, verdicts.again_results(moved))


def blocked(run, downloads: str) -> None:
    with move.on_an_image(run) as layout:
        other = layout.run / "apps" / archive.BUNDLE_NAME
        other.parent.mkdir()
        package_macos.run("ditto", run.app, other)
        moved = move.play(run, downloads, maybe_app=other, kill_at_restart=True)
        run.judge("blocked, the other copy's install",
                  verdicts.other_killed_results(moved, other, move.files_at(other)))
        journal = moved.run.journal
        move.make_due(layout)
        moved = move.play(run, downloads, PAGE)
        move.judge(run, "blocked, this copy", moved,
                   verdicts.blocked_results(moved, other, move.files_at(other), journal))
        moved = move.play(run, downloads, PAGE, maybe_app=other)
        move.judge(run, "blocked, the other copy started", moved,
                   verdicts.other_started_results(moved, move.files_at(other)))
        moved = move.play(run, downloads, PAGE, frames=SHORT)
        move.judge(run, "blocked, this copy again", moved, verdicts.unblocked_results(moved))


def move_mission(run, downloads: str) -> None:
    pressed = {**move.PRESS, **PAGE, **DAM}
    with move.on_an_image(run, mode="notify"):
        moved = move.play(run, downloads, {**pressed, "GE_UPDATE_TEST_ASK_MS": "9000"}, frames=1200)
        move.judge(run, "move-mission, before the place", moved, verdicts.dropped_results(moved, run.output))
    with move.on_an_image(run, mode="notify"):
        moved = move.play(run, downloads, {**pressed, "GE_UPDATE_TEST_SWAP_MS": "8000"}, frames=1200)
        move.judge(run, "move-mission, during the place", moved, verdicts.in_hand_results(moved, run.output))

    def slow_after_the_launch() -> None:
        if len(run.requests) >= LAUNCH_REQUESTS:
            time.sleep(SLOW_ANSWER_SECONDS)

    with move.on_an_image(run, run.new_app, mode="notify"), answering(run, slow_after_the_launch):
        moved = move.play(run, downloads, {**pressed, "GE_KILLBOND": "30"}, frames=3000)
        move.judge(run, "move-mission, the app found in it", moved,
                   verdicts.after_mission_results(moved, run.output))


def move_no_start(run, downloads: str) -> None:
    with move.on_an_image(run, run.new_app) as layout:
        program = layout.destinations[0] / checks.PROGRAM
        program.chmod(0o644)  # which the signature does not cover
        unstartable = move.files_at(layout.destinations[0])
        moved = move.play(run, downloads, PAGE)
        move.judge(run, "move-no-start", moved, verdicts.no_start_results(moved, unstartable))


def update_now(run, downloads: str) -> None:
    for mode in ("notify", "off"):
        with move.on_an_image(run, mode=mode), newest_once_moved(run):
            moved = move.play(run, downloads, arguments=("--update-now",))
            move.judge(run, f"update-now, {mode}", moved, verdicts.update_now_results(moved))


def move_rollback_older(run, downloads: str) -> None:
    with move.on_an_image(run, run.app) as layout:
        first = layout.destinations[0]
        moved = move.play(run, downloads, kill_at_restart=True)
        run.judge("move-rollback-older, the move", verdicts.older_killed_results(moved))
        for number in (1, 2):
            moved = move.play(run, downloads, frames=1, maybe_app=first)
            move.judge(run, f"move-rollback-older, start {number}", moved,
                       verdicts.older_failed_start_results(moved, number))
        moved = move.play(run, downloads, frames=1, maybe_app=first)
        move.judge(run, "move-rollback-older, start 3", moved, verdicts.older_back_results(moved))


def move_deadline(run, downloads: str) -> None:
    with move.on_an_image(run) as layout:
        moved = move.play(run, downloads, {**DAM, "GE_UPDATE_TEST_SWAP_MS": str(HELD_MS)}, frames=1500)
        move.judge(run, "move-deadline, the wait", moved, verdicts.overrun_results(moved, run.output))
        moved = move.play(run, downloads, maybe_app=layout.destinations[0])
        move.judge(run, "move-deadline, the next start", moved, verdicts.next_start_results(moved))
    with move.on_an_image(run, mode="notify"):
        moved = move.play(run, downloads, {**move.PRESS, **DAM, "GE_UPDATE_TEST_SWAP_MS": str(HELD_MS),
                                           "GE_KILLBOND": "30"}, frames=3000)
        move.judge(run, "move-deadline, the start after the mission", moved,
                   verdicts.late_start_results(moved, run.output))


def no_build_info(run, downloads: str) -> None:
    for mode, launch in (("automatic", checks.LOOKING), ("notify", checks.CHECKING)):
        run.lay_out(mode)
        with without_build_info(run):
            first = run.play(downloads)
            run.judge(f"no-build-info, {mode}", {**checks.stopped_results(first, launch, run.output),
                                                 **checks.clean_ends(first)})
            again = run.play(downloads)
            run.judge(f"no-build-info, {mode}, the next launch",
                      {**checks.stopped_again_results(again, first.state, run.output), **checks.clean_ends(again)})


CASES = {"move-again": move_again, "blocked": blocked, "move-mission": move_mission, "move-no-start": move_no_start,
         "update-now": update_now, "move-rollback-older": move_rollback_older, "move-deadline": move_deadline,
         "no-build-info": no_build_info}
