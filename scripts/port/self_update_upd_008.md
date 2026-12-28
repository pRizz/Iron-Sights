# UPD-008, the Mac's updater in releases: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development to implement this plan task by
> task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Status:** written on 2026-12-27 and approved by the owner the same day
for Tasks 1 to 6 ("UPD-008 Tasks 1 to 6: build from its task plan,
subagent-driven"). Task 7, which turns the updater on, waits for a second
word, and Task 8 follows it. Task 1's sitting is made after Tasks 2 to 6,
so that the one notarized build measured has their fixes.

**Done (2026-12-28).** Task 8 was made on the owner's word of that day
("Do step 18, then stop: Task 8: a real update between two releases on
your Mac, the final review, your list of looks"): the cycle passed with
releases 863.5 and 864.1, the owner made three looks with the real
releases, and the final review found nothing critical or important; one
wave fixed three of its minor findings. FORK-095, "UPD-008 Task 8", has
the figures, the owner's answers and the limits left. Its Step 2 was made
in another order than written, because the game checks at launch once in
twelve hours: the image first, then the update in place and the Notify
move through the page's button.

**Progress (2026-12-28):** Task 7 is built, on the owner's word of that
day ("Do step 17, then stop: Task 7: turn the Mac updater on in release
builds (CI's packages), with its checks"); FORK-095 has what it changed
("UPD-008 Task 7"). Task 8 remains.

**Progress (2026-12-27):** Tasks 1 to 6 are done. Task 1's sitting was
made the same day and both gates pass (FORK-095, "UPD-008's two gates,
measured with the game"). Its Step 2 was not made as a step of its own:
the game's own `moved_from` showed where it ran from, which was the
mounted volume for the signed image (macOS translocates nothing on a
signed image), so a second run was made from an unsigned image of the
same notarized build, for which the tool has no command yet. The sitting
also found that the error box of a rollback that leaves no app never
showed; it was fixed and seen (FORK-095, "The box of a rollback that
leaves no app"). Three things differ from the text below, each by a ruling made while
building and recorded in FORK-095: Task 4's second line reads
`Try again after the mission.`; Task 5's linked-home fix is in
`findFolder` (`port/src/port_update_move.c`), not in
`port_macos_update.c`; and Task 5 has a seventh end-to-end case,
`move-deadline`. A review of the whole change (Tasks 1 to 6) was made
before the push, with one round of fixes.

**Goal:** A Mac that installed release N plays N+1 without the player
downloading it: the Mac's in-game updater, built in UPD-006 and UPD-007
behind `GE_MAC_UPDATER`, is on in the release build.

**Architecture:** Nothing new is designed. The game is first measured as a
player gets it (notarized, opened from a download-marked disk image), then
the faults the earlier milestones left are fixed, the packagers and the
cycle tool are made ready, and only then one commit turns the option on in
the release's configure line and changes what players read. The real
release cycle and the owner's list close it, on the two releases that
follow.

**Tech stack:** C (the game, `port/src`), the ROM-free harness
`scripts/port/test_update.sh`, Python (`update_e2e_macos.py`,
`update_cycle.py`, the packagers), the macOS test tree
`build/mac/update-test` (`GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`), CI's
macOS job (`.github/workflows/windows-release.yml`).

**Spec:** [the in-game update plan](self_update_plan.md): "UPD-008 -
Release and hand-over" under the Mac section's Milestones, with the three
lists of what UPD-006, UPD-007 and the move without a question leave for
it, and the Mac section's Verification.

## What was measured first (2026-12-27)

The plan's two gates ask that the start by `execv` and a translocated copy
be measured with a release build. No release has the updater, and a game
built here refuses to update itself (`ci` is true only for CI's builds,
`build_info.py`). The owner chose: the notarized probe now, the game
itself as this plan's first task.

The probe, opened by the owner from a download-marked disk image without
being dragged anywhere, ran from
`/private/var/folders/.../T/AppTranslocation/<id>/d/`, checked a staged
version's signature, placed it in `/Applications` and in `~/Applications`
and became it by `execv`, with one question from Gatekeeper at the first
open and nothing else asked or refused
([FORK-095](../../fork_changes/FORK-095.md), "UPD-008's two gates, measured
with the probe"). So macOS lets a translocated, notarized app do what the
move does. What the game's own code does there is Task 1.

## Global Constraints

- Until Task 7 no release tree gets `GE_MAC_UPDATER`; after it the release
  line has it and nothing else new. `GE_UPDATE_TEST` never reaches a
  release tree, and after Task 6 every packager refuses a game that holds
  the text `GE_UPDATE_TEST_DOWNLOADS`.
- Only a clean CI build updates or moves (`eligible()` in
  `port/src/port_update.c`). Nothing here loosens that, and no comparison
  build has the updater.
- A test build writes only to the folders `GE_UPDATE_TEST_APPS` gives it;
  it refuses the real Applications folders. Nothing before Task 8 writes
  to `/Applications` or `~/Applications`, and Task 8 does only by the
  owner's own hand.
- The owner's installed `/Applications/Iron Sights.app` and
  `~/Library/Application Support/Iron Sights` are never touched by a
  session. A run started through `open` sets an absolute `GE_DATA_ROOT`
  in a work folder.
- Nothing is sent to Apple without the owner's word at that step, and the
  timestamp server counts. Hidden test apps are signed with no timestamp.
  The signing identity's name or hash goes in no tracked file. No session
  types, reads or stores a password, and none answers Gatekeeper.
- Game runs are hidden, through the tools, except the two sittings named
  in Tasks 1 and 8. Pictures and work folders are made from the ROM:
  commit none, and remove the work folders when done. Keep
  `build/mac/update-test`.
- What a move, an install and the pop-up do is as built. A task changes
  only what its steps name. Upstream-owned files get at most one small
  hook; do not edit `src/game/front.c`, `port/src/input_pc.c`,
  `port/src/video.c` or `port/fast3d/`.
- 64-bit rules: a prototype for every function, no pointer mixed with a
  32-bit integer, storage sized by `sizeof`, and only functions the game's
  own headers declare.
- No new setting, so no line for the fair-play or pool-stress lists.
  Nothing new is drawn or computed each frame.
- Commits that change `src/` or `port/` end with `Changelog: none` until
  Task 7, whose commit adds the one `WHATS_NEW.md` line.
- The record (`FORK_CHANGES.md`, `fork_changes/`, the plans, `macos.md`,
  `releases.md`) is the controller's: builders do not edit it, except
  where Task 7 names a file.

## Review Focus

1. A build that is not a release must never update or move, also once the
   packager no longer refuses the updater: the packagers refuse a test
   build by its cache and by its bytes (Task 6), and Task 7 shows a
   release package that holds no test switch.
2. Only the app an install placed may confirm it; a second process of the
   old build must not take the new build's rollback away, and a moved app
   is started only if it is still the one placed (Task 3).
3. A copy opened from its disk image runs translocated. It must move, and
   must not be told that an old copy can be deleted when that copy is on
   an image (Tasks 1 and 4).
4. On Notify and on Off a release moves and installs nothing by itself
   (the `notify` and `notify-move` cases, and the cycle's Notify leg in
   Task 8).
5. A release whose Mac files are wrong (no archive, no build-info file, a
   signature that does not match) leaves the installed game as it is (the
   `refused` and `changed` cases; Task 7 checks the first real release's
   files before another release follows).

## Left out, with the reason

These are on the plan's lists for this milestone and in no task. Each
stays in the record as a limit. The owner may move any of them into a task
before approving.

- *Three races with another app or an empty folder put at the destination
  within a few system calls; a run in another copy at the same moment that
  loses `move_told`; `move_told` never cleared.* Each needs a second actor
  at the exact moment and costs a pop-up shown twice or not at all, or an
  install refused and retried.
- *The mission report lost when the moved app starts after a mission.*
  Only a page press on Notify during play reaches it.
- *A second move over an app that was itself moved, rolled back, loses
  the page's "Runs from ... now." line.* Two moves and a rollback.
- *The minor code findings* (`replaceRule` stats twice, two failure
  blocks written twice, the first folder's refusal missing from the log,
  the watch's dimmed line): no player meets them.
- *The heading for an app that was only started, not moved* (the
  `move-start` case shows MOVED TO APPLICATIONS): the body is true of it,
  and the owner found the pop-up good as it is.
- *After `--update-now` the pop-up names how to turn updates off even when
  they are Off; a copy on an external disk is told nothing of its old
  copy.* Wording for rare cases.
- *The pop-up in each text style, in a 320-unit view and with an
  achievements pop-up; the wait cursor while a mission waits for a swap;
  a standard account; another macOS.* The looks are offered to the owner
  in Task 8's sitting; there is no second account or Mac.
- *A moved game whose first start ends before the pop-up comes up, and
  whose next launch updates in place, is never told.* It takes a quit
  within seconds and a release in the same hours.
- *The tasks' minor test findings but one* (the order of two refusals,
  how `GE_UPDATE_TEST_APPS` is split, the refusal when the system names
  no home, the end-to-end tool's `follow`, a positive control for "not
  held", a clean end after a killed move), *and the two things to look
  at* (where `hdiutil` mounts its temporary image, the probe's
  `moved-start` Dock check). They pin what every run made has shown. The
  one taken is in Task 5: a folder that cannot be made gives way to the
  next.
- *The pop-up's draw calls counted or timed.* Two rectangles and four
  lines of text for 12 seconds of one launch.
- *A kept case for the 10 second deadline running out in a real game.* It
  has rule tests after Task 5; a run that makes a real game miss it needs
  a new test switch.

---

### Task 1: The game measured from a translocated copy (the two gates)

Needs the owner twice: a word for the sends to Apple, and about ten
minutes at the Mac with a controller connected. If the owner is away,
Tasks 2 to 6 go first; Task 7 never starts before this task has passed.

**Files:**
- Create: `scripts/port/update_translocated_macos.py`,
  `scripts/port/test_update_translocated_macos.py`
- Modify: `scripts/port/update_e2e_macos.py` only if `make_apps` must take
  an identity and a timestamp choice

**Interfaces:**
- Consumes: `update_e2e_macos.make_apps` and `set_build` (builds 100 and
  200 from the test tree), `update_e2e.serve` (the feed on 127.0.0.1),
  `package_macos.make_update_archive` and `make_image`, the probe tool's
  `quarantine_args` and `system_account`.
- Produces: `update_translocated_macos.py prepare|start|read|clean`.
  `prepare` makes the two apps and the image under
  `build/mac/update-translocated`; `start` runs the image's app with
  `open --env`; `read` prints the game's update log, `state.txt` and the
  system's log about the game since `start`; `clean` removes everything
  but the notarized apps.

- [ ] **Step 1: the tool's plain parts, tested first.** Tests for: the
  `open` arguments (`--env` for `GE_UPDATE_TEST_DOWNLOADS`,
  `GE_UPDATE_TEST_BUILD=100`, `GE_UPDATE_TEST_CI=1`, `GE_UPDATE_TEST_APPS`
  naming one folder under the work folder, an absolute `GE_DATA_ROOT`
  under the work folder, `GE_ROM`, and `--stdout`/`--stderr` to files);
  that `start` refuses an app whose path is not under `/Volumes/`, an
  apps folder that is a real Applications folder, and a data root outside
  the work folder; the reading of the log into the rows below. Then the
  code. The ROM is named by path and never copied.
- [ ] **Step 2: `open` and translocation, with the probe.** Make the
  probe's image (`write_image` in `update_probe_installed.py`) and leave
  the probe no commands, have the owner double-click the image, then
  start the probe from the mounted image with `open -g`. Its `launched`
  line must give a path that holds `/AppTranslocation/`. If it does not, `open` is no stand-in
  for Finder here: stop and put the choice to the owner (the owner
  double-clicks the game too, with the test switches set for the session
  by `launchctl setenv` and unset afterwards).
- [ ] **Step 3: ask the owner for the sends.** Two: the image holding
  build 100, and build 200's app. Each is signed with the release's
  identity and a timestamp, as `package_macos.py --notarize` signs a
  release, and is a test build that is never published. If the owner
  allows one send, build 200 goes signed and not notarized, and the
  record says so. If none, this task stops and the gates stay open.
- [ ] **Step 4: `prepare`.** Rebuild the test tree at this commit, make
  the apps, notarize as allowed, mark the image as a browser's download.
  `spctl` must accept the image's app as notarized.
- [ ] **Step 5: the sitting.** The owner opens the image in Finder; the
  tool starts the game from it, windowed, with the feed running. The
  owner answers Gatekeeper, then leaves the game alone until the pop-up
  has gone, presses a key and a controller button on the title screen,
  and quits. Then the image's copy is started once more (the old copy
  opened again after a move).
- [ ] **Step 6: `read`, and the verdict.** The gates pass when all of
  these hold; anything else is recorded and fixed, or put to the owner,
  before Task 7:

  | Row | Expected |
  |---|---|
  | The game's own path in its log | under `/AppTranslocation/` |
  | What it takes the copy for | `this copy cannot replace itself`, then `moving to <app> without asking` |
  | The move | placed in the test folder, started, start 1, confirmed |
  | The pop-up | shown once, named the folder, `told the player of the move` in the log |
  | `moved_from` in `state.txt` | the translocated path |
  | macOS, seen by the owner | Gatekeeper's one question; nothing after the restart |
  | The system's log about the game after the `execv` | no refusal, and each service asked for named with its answer |
  | The image's copy opened again | starts the app already placed, no second pop-up, nothing asked |
  | The time of the signature check at boot | read from the log if it gives one; else said to be unread |

- [ ] **Step 7: clean and commit** the tool and its tests. The controller
  records the rows in FORK-095 and marks the two gates in the plan.

### Task 2: The two long files split

**Files:**
- Modify: `port/src/port_update.c` (616 lines), `CMakeLists.txt` (the
  updater's source list), `scripts/port/test_update.sh`
- Create: one new `port/src/port_update_*.c` and one new
  `scripts/port/test_update_*.c`, named by what they take
- Modify: `scripts/port/test_update_place.c` (622 lines)

**Interfaces:** none change. Functions that become shared between the two
C files get prototypes in an existing private header.

- [ ] **Step 1:** move a whole group of functions out of each file (the
  builder picks the group with the fewest shared statics) so that every
  file is under 500 lines. No function body changes.
- [ ] **Step 2:** `bash scripts/port/test_update.sh` passes with the same
  count of tests as before; `bun scripts/bright-builds-check.ts all`
  passes; the test tree builds; `update_e2e_macos.py` passes all fourteen
  cases.
- [ ] **Step 3:** commit (`Changelog: none`).

### Task 3: Only the app that was placed confirms, and is started

**Files:**
- Modify: `port/include/port_update.h` (`struct PortUpdateEnv`),
  `port/src/port_update_startup.c` (`portUpdateAppEnv`),
  `port/src/port_update_bundle_recover.c`, `port/src/port_update_ui.c`
  (`startMoved`), `port/src/port_update.c` (`finish`),
  `port/src/port_update_bundle_swap.c` or the recovery file, wherever the
  three-start rollback of a placed app with no older app ends
- Test: `scripts/port/test_update_bundle_recover.c`,
  `scripts/port/test_update_dest_run.c`

**Interfaces:**
- Produces: `unsigned long long bundle_id;` in `struct PortUpdateEnv`,
  the running app's inode number as `portUpdateIdOf(env->bundle)` gave it
  when the process began, 0 outside a bundle.
- `portUpdatePlacedHere` keeps its meaning (this copy's path): its callers
  in `portUpdateBundleReady` and at the undone-install restart need it.

- [ ] **Step 1: failing tests.** In `test_update_bundle_recover.c`: a
  process whose `bundle_id` is not the journal's `new_id`, at the
  journal's path, neither counts a start nor confirms, and the journal is
  unchanged; one whose `bundle_id` is `new_id` counts and confirms as
  today. In `test_update_dest_run.c`: a state write that fails after a
  place that succeeded leaves a line in the log.
- [ ] **Step 2: the id.** Set `bundle_id` once in `portUpdateAppEnv`.
  Where `portUpdateBundleRecover` counts a start and where
  `portUpdateBundleConfirm` confirms, require `env->bundle_id ==
  plan.newId` besides the path. Reading the inode again at that moment
  would be wrong: after a swap the path holds the new app.
- [ ] **Step 3: the moved app's start.** `startMoved` starts
  `move->placed` only while `portUpdateIdOf(move->placed)` is the id the
  move placed; otherwise it notes `<app> is no longer the app placed
  there; not started` and the page offers the move again. The id comes
  with the move's result (a new member of `struct PortUpdateMove`). The
  signature is not checked a second time: it was checked on the staged
  app, and the id says the app is that one.
- [ ] **Step 4: the lost state write.** `finish` notes `could not write
  the update state: <reason>` when the write fails.
- [ ] **Step 5: a rollback with no older app.** When a moved app fails
  three starts and there is no older app to put back, it says so once, in
  place of `restarting` followed by a note that it cannot: the log note
  `the app in <folder> did not start and was removed; open your other
  copy`, and the same words in the game's own error box
  (`portShowErrorBox`, which stays silent in a `GE_FRAMES` run). A rule
  test pins the note and that the state then names no move.
- [ ] **Step 6:** `test_update.sh` at both widths on the Mac; all
  fourteen cases, whose restarted process keeps
  `GE_UPDATE_TEST_BUILD=100` and must still confirm; commit.

### Task 4: What the page and the pop-up say

**Files:**
- Modify: `port/src/port_update_notice.c`, `port/src/port_update_page.c`,
  `port/src/port_update_ui.c`, `port/src/port_option_help.c`,
  `tools/midas_ini_help.txt`
- Test: `scripts/port/test_update_notice.c`, the page's rule tests

- [ ] **Step 1: failing tests.** `portUpdateNoticeOldDeletable` is 0 for
  a path that holds `/AppTranslocation/`, 1 for a path in Downloads, 0
  under `/Volumes/` as before. The page's line for a blocked copy shows
  only while the journal names another app and is unconfirmed. A page
  move that a mission's load overtook leaves a line saying so.
- [ ] **Step 2: the old copy's sentence.** Add the second rule beside the
  `/Volumes/` one. A translocated copy's original cannot be learned, so
  the sentence is left out.
- [ ] **Step 3: "Start your other copy first."** Show it only while the
  journal names an app other than this one and that install is
  unconfirmed.
- [ ] **Step 4: a move a mission overtook.** The press is not kept (as
  built); the page says so on its status line until the next check or
  press, in two lines that fit 29 characters each on the watch. This is
  the plan's call; the other was to keep the staged app and place it at
  the next title frame.
- [ ] **Step 5: the help lines.** `mode` says that on a Mac, Automatic
  moves a copy that cannot update where it is into Applications first;
  `@updates_action` names Move and Update; `tools/midas_ini_help.txt`'s
  `[updates]` says the same. They are true of a build with the updater
  and harmless in one without, so they land here and not in Task 7.
- [ ] **Step 6:** `test_update.sh`; `settings_placement.py` and
  `settings_reset.py`; the `move` and `notify-move` cases; commit.

### Task 5: The cases still missing

**Files:**
- Modify: `scripts/port/update_e2e_macos.py`,
  `scripts/port/update_e2e_macos_move.py`,
  `scripts/port/update_e2e_macos_move_checks.py`,
  `scripts/port/test_update_e2e_macos_move.py`
- Modify: `port/src/port_macos_update.c` (the linked home, Step 2)
- Test: `scripts/port/test_update_dest_run.c`,
  `scripts/port/test_update_bundle_recover.c`, and the Mac folder rule's
  test file

- [ ] **Step 1: end-to-end cases**, each with unit tests of its checks
  first: `move-again` (the old copy opened again after a confirmed move:
  the placed app is started, nothing is placed, no second pop-up);
  `blocked` (a copy that another copy's unconfirmed install blocks, and
  its page line); `move-mission` (a mission begins during a page move,
  `GE_UPDATE_TEST_LEAVE_MS`: before the place the move is dropped with
  its line, after it the app starts after the mission); `move-no-start`
  (a moved app that cannot be started: this copy goes on and the page
  offers the move again); `update-now` (`--update-now` on Notify and on
  Off moves, and the moved app's own forced check leaves `moved_to`
  right); `move-rollback-older` (a move over an older app, rolled back:
  the older app is back and the state names no move).
- [ ] **Step 2: rule tests** for what no run can stage: a refused place
  whose undo is refused too, and a journal that cannot be written during
  a place, each leaving a journal the next start settles; the 10 second
  deadline running out, and the next start then counted and confirmed.
  A first folder that cannot be written and a second that is missing:
  the second is made and takes the app (a standard account's case).
  And one with its fix: a missing `~/Applications` under a home that is
  itself a link is a destination (`portMacApplicationsFolder` and its
  callers in `port/src/port_macos_update.c`; today it gives none).
- [ ] **Step 3:** all the cases, old and new, pass; `macos_harnesses.sh`
  ends as before (70 passed, 2 skipped by name, 0 failed, plus what this
  plan added); commit.

### Task 6: The packagers, the platform check and the cycle tool

Made ready; nothing is switched on yet.

**Files:**
- Modify: `scripts/port/package_linux.py` (a shared helper, and its own
  refusal), `scripts/port/package_windows.py`,
  `scripts/port/package_macos.py`, `scripts/port/test_distribution.py`,
  `scripts/port/test_package_macos_updater.py`
- Modify: `scripts/port/macos_platform_cases.py` (`has_updater`)
- Modify: `scripts/port/update_cycle.py`,
  `scripts/port/update_cycle_checks.py`,
  `scripts/port/test_update_cycle.py`

**Interfaces:**
- Produces: `holds_update_test_switch(game: Path) -> bool` in
  `package_linux.py`, true when the file's bytes hold
  `GE_UPDATE_TEST_DOWNLOADS`; an unreadable game is refused by its
  caller. `macos-arm64-app` among `update_cycle_checks.FLAVORS`.

- [ ] **Step 1: test builds refused by their bytes.** Tests first, in
  `test_distribution.py` and `test_package_macos_updater.py`: each of the
  three packagers refuses a game holding the text, whatever its cache
  says. On the Mac the check goes in `refuse_updater_tree` (renamed
  `refuse_update_test_tree` in Task 7, when it stopped refusing the
  updater), not in
  `refuse_unshippable_tree`, which the end-to-end tool's test builds pass
  through.
- [ ] **Step 2: the platform check knows a packaged app.**
  `has_updater` is true for an app whose game holds the packager's
  `UPDATER_MARK`, so that case (g) of `macos_platform.py check` does not
  fail a packaged release on its `ge: update:` line. Test first.
- [ ] **Step 3: the cycle's Mac leg.** Tests first, replacing the two
  that pin the flavor as left out. The leg takes release N's app from
  the `.tar.gz` (the file the updater itself reads; unpacked with
  `package_macos_archive`, which keeps the executable bits), puts it in
  a folder of its own, checks it with `codesign --verify --deep
  --strict`, runs it on this Mac (no Docker) with an absolute
  `GE_DATA_ROOT`, the ROM, saves and changed settings, with no test
  switch and without `GE_FRAMES` or `GE_NOUPDATE`, and judges by
  `Data/Updates/log.txt`: Automatic ends on N+1 with the data unchanged
  and the app's signature valid, Notify offers N+1 and installs nothing.
  It edits no file inside the app, which would break its seal.
- [ ] **Step 4:** `test_distribution.py`, `test_package_macos_updater.py`,
  `test_update_cycle.py`, `test_macos_platform_cases.py`; the Mac's packager
  still refuses the test tree and the updater; commit.

### Task 7: Turned on

Starts only when Tasks 1 to 6 are done and reviewed, the closing checks
below pass, and the owner has said to turn it on. Its push makes the first
Mac release with the updater.

**Files:**
- Modify: `scripts/port/macos_build.py` (`game_configure_args` gains
  `-DGE_MAC_UPDATER=ON` beside `-DGE_RETROACHIEVEMENTS=ON`),
  `CMakeLists.txt` (the option's comment; its default stays OFF),
  `scripts/port/package_macos.py` (no longer refuses the option or the
  mark; still refuses `GE_UPDATE_TEST` by cache and by bytes),
  `scripts/port/test_package_macos_updater.py`
- Modify: `scripts/port/macos/START-HERE.txt`, `README.md`,
  `.github/workflows/windows-release.yml` (the release notes' Mac lines)
- Modify (the controller): `scripts/port/releases.md`,
  `scripts/port/macos.md`, `WHATS_NEW.md`, `fork_changes/FORK-095.md`,
  the plan's status table

- [ ] **Step 1: the closing checks before the switch**, at the last code
  commit: the container gate and `test_update.sh` in both containers;
  every end-to-end case; `macos_harnesses.sh`; `macos_platform.py check`
  for video and headless; the late-load audit once on a release-line
  tree with the updater on, if it runs on a Mac, else said not to.
- [ ] **Step 2: the switch and the packager**, tests first: the release
  configure line names `GE_MAC_UPDATER=ON`; the packager packs a tree
  with it and refuses one with `GE_UPDATE_TEST`. Build the release line
  locally and package it ad hoc: `package_macos.py check` passes, the
  game holds the updater's mark and not the test switch, and started
  hidden with its own `GE_DATA_ROOT` it logs `a local build never
  updates; this copy cannot update itself`.
- [ ] **Step 3: what players read.** `START-HERE.txt`: the game updates
  itself; a copy run from the disk image or from Downloads moves itself
  to Applications when an update is waiting, on Automatic, and says so
  once; Iron Sights > System > Updates turns it off. `README.md` and the
  release notes' Mac lines the same, without the sentence that the Mac
  build does not update itself. `releases.md` and `macos.md` where they
  say no Mac build updates.
- [ ] **Step 4: the line.** `python scripts/port/whats_new.py add "Added
  the in-game updater to the Mac build: it updates itself at launch, and
  a copy that cannot update where it is moves to Applications first
  (FORK-095)"`.
- [ ] **Step 5: the owner's word, then the push.** Watch the newest run.
  When it has published: the release has the image, the `.tar.gz`,
  `macos-arm64-build-info.json` and the sums; the archive's app passes
  `codesign --verify --deep --strict` and `spctl` as notarized, and its
  game holds the mark and not the test switch.
- [ ] **Step 6: say what follows.** Every push to `main` publishes a
  release, so the next push by any session is N+1 and Macs on N begin to
  update within twelve hours of it. Task 8 is run at that release. To
  stop the Mac's updates meanwhile, remove
  `macos-arm64-build-info.json` from the latest release: every Mac's
  check then fails and installs nothing (by reading `port_update.c`; not
  tried).

### Task 8: The real cycle, the owner's list, and the close

**Files:** the record only, unless a run finds a fault.

- [ ] **Step 1: the cycle.** `update_cycle.py prepare --from <N>` and
  `run` for `macos-arm64-app` in Automatic and Notify, hidden, once N+1
  is published. Both legs pass.
- [ ] **Step 2: the owner's list**, about 15 minutes, by the owner's own
  hand and with release N: downloaded in a browser, dragged to
  `/Applications` and opened there, it updates itself to N+1 (this
  replaces the owner's installed game, as any update would); opened from
  its disk image, it moves and updates without a question and shows its
  pop-up; on Notify, the page's **Move and Update** by a controller, by
  the keyboard and by the mouse. Offered besides, if the owner has the
  time: the pop-up in the other two text styles.
- [ ] **Step 3: the record.** The plan's status row and UPD-008 text;
  FORK-095 (what a release does now, the measurements, the cycle's
  figures, the owner's answers, the limits left); `macos.md`,
  `releases.md`; `fork_inventory.py`, `whats_new.py`.
- [ ] **Step 4: the final review** of the whole milestone on the most
  capable model, one fix wave, the push, and CI's result from the newest
  run.
