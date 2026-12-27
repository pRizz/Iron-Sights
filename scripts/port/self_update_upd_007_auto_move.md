# The move without a question: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development to implement this plan task by
> task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Mac copy of the game that cannot replace itself moves to an
Applications folder without asking, when an update is waiting, and says so
once in a timed pop-up at the moved game's first start.

**Architecture:** The question's dialog and everything built for it are
removed; the launch that used to ask starts the move it used to start on a
yes. A new pair of plain files holds the pop-up's rules (when it is owed,
its text, its fade), a small screen file draws it from the frame's overlay
hook, and one new key in the updater's state remembers which place the
player has been told about.

**Tech stack:** C (the game, `port/src`), the ROM-free harness
`scripts/port/test_update.sh`, Python (the end-to-end tool
`scripts/port/update_e2e_macos.py`), the macOS test tree
`build/mac/update-test` (`GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`).

**Spec:** [the in-game update plan](self_update_plan.md): "Owner's decisions
(2026-12-27, at the first runs in a window)", decisions 13 and 14, and "The
move without a question" under the Mac section's Design. The owner approved
it on 2026-12-27 ("Build the move without a question").

## Global Constraints

- The Mac's updater is behind `GE_MAC_UPDATER`, off in every release; no
  release tree gets it or `GE_UPDATE_TEST`. No `WHATS_NEW.md` line; every
  commit that changes `src/` or `port/` ends its message with
  `Changelog: none`.
- It moves exactly when the question was asked until now: Updates on
  Automatic, a launch's held check finds a newer build, the copy fits a
  move (`portUpdateOfferFits`), a destination exists, the game is in the
  front end. Notify never moves by itself and keeps the page's **Move and
  Update**; Off does nothing; `--update-now` moves in any mode.
- What a move does is unchanged: the build fetched, the signature check,
  the two folders and their order, the start by `execv`, the journal, the
  rollback, the copy left behind (decision 14: as built).
- A test build writes only to the folders `GE_UPDATE_TEST_APPS` gives it.
  Nothing in this work writes to `/Applications` or `~/Applications`, and
  nothing is sent to Apple (test apps are signed with no timestamp).
- The pop-up: heading `MOVED TO APPLICATIONS`; body `Iron Sights now runs
  from <place> so it can update itself. The old copy can be deleted. To
  turn updates off: Iron Sights > System > Updates`, where `<place>` is
  `Applications` for `/Applications`, `your Applications folder` for
  `~/Applications`, and a test build's folder by its last name. The
  sentence `The old copy can be deleted.` is left out when the copy the
  move came from is on a mounted volume (its path begins `/Volumes/`), as a
  disk image is. Printable ASCII only.
- The pop-up shows once: at a start of the app at `moved_to`, in the front
  end, once the journal has settled that start, when `moved_to` is not the
  place the player was already told of (`move_told`). It stays 720 frames
  (12 s at 60), fading in and out, takes no input, holds nothing, and is
  drawn top right in the look of the achievements pop-ups. It is the
  updater's own drawing: it must work in a build without
  `GE_RETROACHIEVEMENTS`.
- Log notes, exact: `moving to <app> without asking` when the move starts
  from a launch; `told the player of the move to <app>` when the pop-up
  comes up.
- `src/game/front.c` returns to its content at commit `3d0a2998`, byte for
  byte (`git checkout 3d0a2998 -- src/game/front.c`; only this work's four
  commits have touched it since). `port/include/port_front_dialog.h` is
  deleted. Other upstream-owned files get at most one small hook.
- Do not edit `port/src/input_pc.c`, `port/src/video.c` or `port/fast3d/`.
- 64-bit rules: a prototype for every function, no pointer mixed with a
  32-bit integer, storage sized by `sizeof`. Only functions the game's own
  headers declare (the gate refused an undeclared `strncmp` on 2026-12-27).
- No GL query, no new pass or shader, nothing loaded on first use during
  play.
- Game runs are hidden, through the end-to-end tool, never through `open`,
  never `--visible` or `--by-hand`. Pictures and work folders are made from
  the ROM: commit none, and remove `build/mac/update-e2e` when done. Keep
  `build/mac/update-test`.
- The record (`FORK_CHANGES.md`, `fork_changes/`, the plans, `macos.md`) is
  the controller's: builders do not edit it.
- *2026-12-27, after the final review:* the pop-up's 720 frames became game
  time, 720 sixtieths of a second, since at 120 frames a second that many
  drawn frames pass in 6 seconds, not 12.

## Review Focus

1. A copy on Notify, or one whose check found nothing, must not move by
   itself: only Automatic with a build found does. Task 1 pins it in the
   rule tests and in the `notify-move` case.
2. A press made for the legal screen's skip prompt must no longer be able
   to do anything to the move: there is nothing to answer. Task 1 removes
   every reader of an answer; its test list has none left.
3. The pop-up must not show for a move that was rolled back, nor twice for
   one move, nor from the old copy. Task 2 pins the rule
   (`portUpdateNoticeOwed`) and the `move` and `move-rollback` cases.
4. The pop-up and an achievements pop-up can be up together at a first
   start (the login summary). They must not be drawn over each other. No
   hidden run starts the achievements client, so Task 2 settles it by
   reading and says how.
5. Folder menus' dialogs (Exit Game, Reset All Settings) must be exactly as
   before the dialog work: Task 1 restores `front.c` byte for byte and
   shows the empty diff against `3d0a2998`.

---

### Task 1: It moves without asking, and the dialog goes

**Files:**
- Modify: `port/src/port_update_offer.h`, `port/src/port_update_offer.c`
  (the rules), `port/src/port_update_offer_ui.c` (the screen side),
  `port/src/port_update_files.h`, `port/src/port_update_swap.c` (the state
  file's keys), `port/src/port_update_startup.c` (the test switch),
  `port/src/port_startup.c`, `port/src/port_update_ui.c`,
  `port/include/port_update_ui.h`, `port/src/port_update_run.h`
- Restore: `src/game/front.c` to `3d0a2998`
- Delete: `port/include/port_front_dialog.h`
- Test: `scripts/port/test_update_offer.c`, `scripts/port/test_update.h`
  and whatever of `scripts/port/test_update*.c` names the removed pieces
- Modify: `scripts/port/update_e2e_macos_move.py`,
  `scripts/port/update_e2e_macos_move_checks.py`,
  `scripts/port/test_update_e2e_macos_move.py`, and
  `scripts/port/update_e2e_macos.py` where its case list or help names
  `declined` or the answer

**Interfaces:**
- Produces: `int portUpdateOfferHolds(int launch, int rule, int hasDest);`
  and `int portUpdateOfferMoves(int held, int result, int rule, int
  hasDest);` (the old `Asks`, without `declined`);
  `portUpdateOfferFits` and `portUpdateOfferPageMoves` unchanged. The state
  struct has no `move_declined`.
- Removed: `enum PortUpdateAnswer`, `PORT_UPDATE_OFFER_SETTLE`,
  `PORT_UPDATE_OFFER_ANSWERS`, `PORT_UPDATE_OFFER_LIT`,
  `PORT_UPDATE_OFFER_DIM`, `portUpdateOfferAnswerText`,
  `portUpdateOfferQuestion`, `portUpdateOfferResult`,
  `portUpdateOfferTakes`, `portUpdateOfferArrowStep`,
  `portUpdateOfferKeyIn`, `portUpdateOfferKeeps`,
  `portUpdateOfferTestAnswer`, `portUpdateTestAnswer`,
  `GE_UPDATE_TEST_ANSWER`, `portUpdateOfferDraw`, `portUpdateOfferUp` if
  nothing needs it, and the door (`portFrontDlg*`).

- [ ] **Step 1: the rule tests, failing.** In `test_update_offer.c`: one
  test each that `portUpdateOfferHolds` is 1 for an install launch of a
  copy that fits with a destination, and 0 without a destination, for a
  copy that does not fit, and for a launch that is not an install; that
  `portUpdateOfferMoves` is 1 only when held and the result is
  `PORT_UPDATE_AVAILABLE`; that neither takes a `declined`. Remove the
  tests of the removed functions. Run `bash scripts/port/test_update.sh`:
  it fails to compile.
- [ ] **Step 2: the rules and the state.** Change the two rules, remove
  the listed functions and constants, take `move_declined` out of the
  struct and out of the state file's write. Reading a state file that
  still has a `move_declined` line ignores it (a test in the state file's
  own test: such a file reads as one without the line). `test_update.sh`
  PASS.
- [ ] **Step 3: the screen side.** In `port_update_offer_ui.c`:
  `portUpdateOfferCollected`, where it put the question up, finds the
  destination as before and then arranges the move: note
  `moving to <app> without asking` and start what a yes started
  (`portUpdateUiStartHeld(PORT_UPDATE_UI_MOVE)`), from the held frame if
  starting inside the collection is not safe (say which and why). Remove
  `putUp`, `decline`, `dialogHears`, `stepByArrows`, `answerNow`, the
  answer's branches and `portUpdateOfferDraw`; keep the test press
  (`GE_UPDATE_TEST_PRESS`) and the page's part (`portUpdateUiCanMove`,
  the place and old-copy lines). The legal screen is held while the move
  runs, as an Automatic update holds it, and never for a question.
- [ ] **Step 4: the dialog's door.** `git checkout 3d0a2998 --
  src/game/front.c`; delete `port/include/port_front_dialog.h`; take
  `portUpdateOfferDraw` out of `port/src/port_startup.c` (the gap keeps
  the check's progress lines only: do not bring the four lines back) and
  every declaration and comment of the dialog out of the updater's
  headers. `git diff 3d0a2998 -- src/game/front.c` prints nothing.
- [ ] **Step 5: the end-to-end cases.** No case gives an answer:
  `ANSWER_YES`, `ANSWER_LATER`, `ANSWER_NEVER` and the answer's stand-in
  for `--by-hand` go. The verdicts that looked for `asked to move to` and
  `the player answered yes` look for `moving to <app> without asking`,
  once. `declined` is replaced by `notify-move`, two launches of the
  image's app with Updates on Notify: (1) the check finds build 200,
  nothing is moved, fetched or placed, the legal screen is not held, and
  the log has no `moving to`; (2) made due, the page's press
  (`GE_UPDATE_TEST_PRESS`) moves the app as `move` does. Each new check
  gets one piece of evidence that passes it and one that fails it in
  `test_update_e2e_macos_move.py`, as that file's rule says. The tool's
  docstrings and help list the cases truly.
- [ ] **Step 6: build and run.** `test_update.sh` PASS; both unit test
  files of the tool pass; rebuild `build/mac/update-test`; rebuild
  `build/mac/release` and `build/mac/headless` (no updater: `front.c` and
  `port_startup.c` must compile there with no new warning); all fourteen
  cases hidden, every check passing (say the count); `macos_harnesses.sh`
  (70 passed, 2 skipped by name, 0 failed);
  `lp64_casts.py check`, `lp64_overlays.py check --no-defects`,
  `bun scripts/bright-builds-check.ts all`.
- [ ] **Step 7: commit.**
  `In-game updater: the move without a question; the dialog removed (FORK-095)`

### Task 2: The pop-up

**Files:**
- Create: `port/src/port_update_notice.h`, `port/src/port_update_notice.c`
  (the rules, free of SDL and of files), `port/src/port_update_notice_ui.c`
  (the screen side), `scripts/port/test_update_notice.c` (or tests in an
  existing file of the harness, whichever `test_update.sh` takes with the
  smaller change)
- Modify: `port/src/port_update_files.h`, `port/src/port_update_swap.c`
  (the key `move_told`), the build's source list where the updater's files
  are named, one hook in the frame's overlay (`src/boss.c`, beside the
  achievements pop-up's hook, under the guards the updater's other hooks
  use), `scripts/port/update_e2e_macos_move.py`,
  `scripts/port/update_e2e_macos_move_checks.py`,
  `scripts/port/test_update_e2e_macos_move.py`

**Interfaces:**
- Consumes: the state's `moved_to` and `moved_from`; the running app's
  bundle path (`portUpdateAppEnv()->bundle`); how the page names the place
  (`nameFolder` and `portUpdateUiRunsFrom` in `port_update_offer_ui.c`).
- Produces:
  - `#define PORT_UPDATE_NOTICE_FRAMES 720`
  - `int portUpdateNoticeOwed(const char *movedTo, const char *told, const
    char *running);` 1 when `movedTo` is not empty, is `running`, and is
    not `told`.
  - `int portUpdateNoticeAlpha(int frame);` 0 to 255: rising over the
    first 20 frames, 255 until 40 frames before the end, falling to 0 at
    `PORT_UPDATE_NOTICE_FRAMES`, and 0 for any frame outside.
  - `int portUpdateNoticeOldDeletable(const char *movedFrom);` 0 when the
    path begins `/Volumes/` or is empty, else 1.
  - `void portUpdateNoticeBody(char *out, size_t size, const char *place,
    int oldDeletable);` the body of Global Constraints.
  - `const char *portUpdateNoticeHeading(void);`
  - `Gfx *portUpdateNoticeRender(Gfx *gdl);` the hook; returns `gdl`
    untouched when nothing is shown.
  - state key `move_told`: the path of the place the player was told of.

- [ ] **Step 1: the rule tests, failing.** One test a concern: owed for a
  first start of the moved app; not owed when `told` is that place, when
  the running app is another (the old copy), when `movedTo` is empty (a
  rollback clears it); alpha 0 at frame 0 and at 720, 255 at frame 100,
  between at frames 10 and 700; the body for `Applications` with and
  without the old-copy sentence, and for `your Applications folder`; the
  heading; a body that does not fit `size` is cut at a whole byte and ends
  in NUL; old-deletable for `/Volumes/Iron Sights/Iron Sights.app`, for a
  path under `/Users/`, and for the empty string.
- [ ] **Step 2: the rules.** `test_update.sh` PASS.
- [ ] **Step 3: the state key.** `move_told` is read and written with the
  state's other keys; a state file without it reads as empty.
- [ ] **Step 4: the screen side.** Once a launch, in the front end, after
  the journal has settled this start (the place where the first start of a
  placed build is confirmed), ask `portUpdateNoticeOwed`. When owed: write
  `move_told`, note `told the player of the move to <app>`, and start the
  pop-up's frame count. If the state cannot be written, show it anyway and
  note that the next start will tell again. `portUpdateNoticeRender` draws
  a dark panel with an accent and the heading and body, wrapped to the
  panel, top right, with the alpha the rule gives, by the HUD's panel and
  label helpers the achievements pop-up uses (`portHudPanel`,
  `portHudLabel`), not by the achievements code. It counts one frame a
  drawn frame. Review Focus 4: when an achievements pop-up is up too, one
  sits under the other; say how you made that so and what was only read.
  Give its triangles and draw calls in the report.
- [ ] **Step 5: the end-to-end checks.** `move`: the moved app's log has
  `told the player of the move to` once, the state's `move_told` is the
  destination, and a further start of the moved app (a launch added to
  the case) has no such note. `move-rollback`: no start that failed has
  the note. `notify-move`: the app the page's press moved tells once. Each
  check with passing and failing evidence in the tool's test file.
- [ ] **Step 6: build, run and look.** `test_update.sh` PASS; the tool's
  unit tests; rebuild the test tree and the release and headless trees;
  all fourteen cases hidden, every check passing; `--case move --shots 20
  --keep`: find the picture of the moved app with the pop-up fully up,
  look at it (the panel inside the picture, the text whole and readable,
  nothing over the legal text's middle), copy it to
  `build/mac/update-test-notice.bmp` and a PNG beside it (never
  committed), remove the work folder; `macos_harnesses.sh`; the three
  checks of Task 1's Step 6.
- [ ] **Step 7: commit.**
  `In-game updater: a pop-up tells the player once that the game moved (FORK-095)`

### Task 3: Close

- [ ] **Step 1: the closing checks**, at the last code commit: the
  container gate and `test_update.sh` in both containers (the
  controller's helper); `package_macos.py` refuses the test tree and
  packs and checks the default tree; `macos_platform.py check` for video
  and headless; all fourteen cases; `macos_harnesses.sh`;
  `fork_inventory.py`, `whats_new.py`, `perf_markers.py`.
- [ ] **Step 2: the record** (the controller): the plan's "The move
  without a question" marked as built, with what differs; the status row;
  `FORK-095` (what a launch does now, the pop-up, its cost and that it was
  not timed and why, what was removed and that `front.c` is back to its
  earlier content, the inputs, the counts, what no person has seen);
  `scripts/port/macos.md` where it names the answer switch; the UPD-008
  list (what the dialog left for it goes; what this leaves comes).
- [ ] **Step 3: the final review** of the whole change on the most
  capable model, one fix wave, then the push and CI's result from the
  newest run.
