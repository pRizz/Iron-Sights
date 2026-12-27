# UPD-007: the move question as a dialog, implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Mac test build that cannot replace its own app asks whether to
move with the game's own dialog over the dimmed legal screen, with three
answers, of which only Don't Ask Again is kept.

**Architecture:** The folder menus' dialog in `src/game/front.c` learns a
title of several lines and gets a small door, so that the legal screen can
open, tick and draw it. The question's rules stay plain functions in
`port_update_offer.c`, which the ROM-free harness asks; its screen code in
`port_update_offer_ui.c` turns the dialog's result into the three answers.
The four small lines in the legal screen's gap, and the code that named
keys for them, are removed.

**Tech stack:** C11; the game's display lists and menu text; Python 3
standard library for the end-to-end tool; `codesign` with the Mac's Apple
Development identity for its runs.

**Spec:** [the in-game update plan](self_update_plan.md), section "macOS
(UPD-005 to UPD-008)": "Owner's decisions (2026-12-27, at the first runs in
a window)", decisions 10 and 11, and "The question as a dialog" under
Design. The owner approved that design on 2026-12-27 ("Build the question
as a dialog"). Read it first; this plan argues from it. What is built
today is in [FORK-095](../../fork_changes/FORK-095.md), "UPD-007 Task 7"
and "UPD-007 in a window".

## Global Constraints

- The answers, left to right, with these exact texts: `Move and Update`,
  `Later`, `Don't Ask Again`. The lit answer starts on `Later` (as these
  tasks built it; on `Move and Update` since the owner's decision 12 of the
  same day, built after them).
- The question, three lines: `Build <N> is out. This copy cannot`,
  `update itself where it is.`, `Move it to Applications and update?`.
- Esc, or anything else that presses B, says Later whichever answer is lit.
  A click, Enter, or a controller's A, Z or Start gives the lit answer,
  wherever the pointer is, as the game's dialog does.
- Later fetches nothing and writes nothing. Don't Ask Again writes
  `move_declined=1` and nothing else, as "not now" did. Move and Update is
  the yes that is built.
- No answer counts in the dialog's first 30 frames
  (`PORT_UPDATE_OFFER_SETTLE`).
- The look is the folder menus' dialog: `PORT_DLG_SHEET`, `PORT_DLG_TEXT`,
  `PORT_DLG_PICK`. The legal screen behind it is dimmed by black at about
  50 % (`0x00000080`).
- A dialog of the folder menus with a title of one line is drawn and
  answered exactly as before: the same sheet, the same places, the same
  sounds.
- When it is asked does not change (`portUpdateOfferHolds`,
  `portUpdateOfferAsks`), nor does what a yes does, nor the page's **Move
  and Update**.
- Nothing here asks a GL driver a question, and nothing is drawn during
  play. The dialog is three filled rectangles and its text: no benchmark,
  and the entry says so.
- The Mac updater stays behind `GE_MAC_UPDATER`, off in every release.
  Commits that change `src/` or `port/` end with `Changelog: none`.
- Runs of the game are hidden, with a HOME of their own, never through
  `open`, and never in a real Applications folder. Nothing is sent to
  Apple; test apps are signed with no timestamp. No picture from a run is
  committed.
- The 64-bit rules of AGENTS.md hold: no pointer mixed with a 32-bit
  integer, prototypes for every function, no literal sizes for records.

## Review Focus

1. **A stale dialog.** The dialog's state is one set of statics shared with
   the folder menus. A question dropped without an answer (a harness that
   leaves the legal screen, a launch that goes on by itself) must close
   it, or the folder menus later find a dialog open. Task 2's drop closes
   it, and its report says where else the legal screen can be left.
2. **The folder menus' dialogs changed by the door.** For a one-line title
   every coordinate must reduce to the old expression. Task 2's builder
   shows the reduction in the report; its reviewer checks it line by line.
3. **A press held from the skip prompt.** The dialog is not ticked before
   the settle time, so a press made in that time is not read later either.
   Task 1's rule test pins the settle time; Task 3's fourth launch taps B
   while the check runs.
4. **Text too wide.** Three answers of 15, 5 and 15 letters need more room
   than the dialog's 210: answers' boxes must not touch, and the sheet must
   stay inside the legal screen's 440. Task 2 measures the widths in the
   default text style and reports them; the other styles stay on UPD-008's
   list.
5. **The legal screen shown again.** The idle loop returns to the legal
   screen later in a session. No dialog and no pointer may be drawn then:
   the question is asked once, at the launch.

---

### Task 1: The three answers' rules

**Files:**
- Modify: `port/src/port_update_offer.h`, `port/src/port_update_offer.c`
- Modify: `port/src/port_update_startup.c` (`portUpdateTestAnswer`)
- Modify: `port/src/port_update_offer_ui.c` (the enum's new name only)
- Test: `scripts/port/test_update_offer.c`

**Interfaces:**
- Produces, in `port_update_offer.h`:
  - `enum PortUpdateAnswer { PORT_UPDATE_ANSWER_NONE,
    PORT_UPDATE_ANSWER_YES, PORT_UPDATE_ANSWER_LATER,
    PORT_UPDATE_ANSWER_NEVER };` (`PORT_UPDATE_ANSWER_NO` is renamed
    `NEVER` wherever it is used.)
  - `#define PORT_UPDATE_OFFER_ANSWERS 3` and
    `#define PORT_UPDATE_OFFER_LIT 1`
  - `const char *portUpdateOfferAnswerText(int i);` the answer at `i`, with
    its newline, or NULL.
  - `void portUpdateOfferQuestion(char *out, size_t size, long build);`
  - `int portUpdateOfferResult(int pick);` the answer of a closed dialog:
    0 is YES, 2 is NEVER, and every other value (1, a cancel's -1, anything
    out of range) is LATER.
  - `int portUpdateOfferTakes(int frames);` 1 from the settle time on.
  - `int portUpdateOfferKeeps(int answer);` 1 for NEVER alone.
  - `int portUpdateOfferTestAnswer(const char *value);` `yes`, `later`,
    `never`; `no` still means NEVER until Task 3 takes it away; NULL and
    anything else are NONE.
- The old `portUpdateOfferAnswer`, `portUpdateOfferAcceptKeys` and the
  button macros stay in this task: the screen still uses them.

- [ ] **Step 1: Write the failing tests** in `test_update_offer.c`, one
  concern each, Arrange / Act / Assert:
  - `testTheAnswersAreThreeAndLaterIsLit`: texts at 0, 1, 2 are
    `"Move and Update\n"`, `"Later\n"`, `"Don't Ask Again\n"`; at -1 and 3
    NULL; `PORT_UPDATE_OFFER_LIT == 1`.
  - `testTheQuestionNamesTheBuild`: build 452 gives
    `"Build 452 is out. This copy cannot\nupdate itself where it is.\nMove
    it to Applications and update?\n"` (one string, three lines); a buffer
    of 8 bytes is ended and not overrun.
  - `testEveryPickHasItsAnswer`: 0 YES, 1 LATER, 2 NEVER, -1 LATER, 3
    LATER, -2 LATER.
  - `testOnlyNeverIsKept`: `portUpdateOfferKeeps` for each of the four
    enum values.
  - `testNothingIsTakenBeforeTheSettleTime`: frames 0 and 29 give 0; 30
    and 31 give 1.
  - `testTheTestSwitchNamesEachAnswer`: `yes`, `later`, `never`, `no`,
    NULL, `""`, `Yes`.
- [ ] **Step 2: Run them and see them fail.**
  `bash scripts/port/test_update.sh`: a compile error naming the new
  functions.
- [ ] **Step 3: Write the functions** in `port_update_offer.c`, and make
  `portUpdateTestAnswer` in `port_update_startup.c` return
  `portUpdateOfferTestAnswer(getenv("GE_UPDATE_TEST_ANSWER"))`.
- [ ] **Step 4: Run `bash scripts/port/test_update.sh`** on the Mac: PASS
  at every width it offers.
- [ ] **Step 5: Commit** (`Changelog: none`).

### Task 2: The dialog on the legal screen

**Files:**
- Create: `port/include/port_front_dialog.h`
- Modify: `src/game/front.c` (the dialog near `portDlgOpenN`,
  `portDlgTick`, `portDlgDraw`; nothing else of the file)
- Modify: `port/src/port_update_offer_ui.c`, `port/src/port_update_run.h`,
  `port/src/port_update_ui.c` (`portUpdateIndicatorLine`),
  `port/src/port_startup.c`
- Modify: `port/src/port_update_offer.h`, `port/src/port_update_offer.c`,
  `scripts/port/test_update_offer.c` (the removals)

**Interfaces:**
- Consumes: Task 1's functions.
- Produces, in `port_front_dialog.h`, defined in `front.c` inside its
  `#ifndef TARGET_N64` part:
  - `#define PORT_FRONT_DLG_RUNNING (-2)` and
    `#define PORT_FRONT_DLG_CANCELLED (-1)`
  - `void portFrontDlgOpen(const char *title, const char *const *answers,
    s32 n, s32 lit);` TITLE may hold several lines; the answers' texts
    must outlive the dialog.
  - `s32 portFrontDlgTick(void);` RUNNING, CANCELLED, or the index of the
    answer given; RUNNING when none is open.
  - `Gfx *portFrontDlgDraw(Gfx *DL, u32 dim);` a layer of colour DIM over
    the whole picture, the dialog and the menus' pointer; DL as it came
    when none is open.
  - `void portFrontDlgClose(void);`
- Produces, in `port_update_run.h`: `Gfx *portUpdateOfferDraw(Gfx *gdl);`
  (`port_startup.c` calls it last in `portStartupAttribution`), and
  `#define PORT_UPDATE_OFFER_DIM 0x00000080u` in `port_update_offer.h`.
- Removes: `portUpdateOfferLine`, `controlFor`, `boundTo`,
  `portUpdateOfferAcceptKeys`, `portUpdateOfferAnswer`, the four
  `PORT_UPDATE_OFFER_` button macros and their `_Static_assert`, their
  tests, and in `port_startup.c` the four-line layout with its 0.7 scale
  (the progress lines keep `top = 234`, `step = 14` and full size).

- [ ] **Step 1: The dialog's title of several lines.** `port_dlg_title`
  holds 128 characters. `portDlgDraw` centres each line of the title in
  the sheet, and the sheet and the answers' row move down by the height
  the title has beyond one line. The sheet is also at least as wide as
  `n` times the widest answer plus 16 for each, so that no two answers'
  boxes touch. For a one-line title and the answers the folder menus use,
  every place must come out as before: write the reduction into the
  report (Review Focus 2).
- [ ] **Step 2: The door.** The four functions above, thin over the
  dialog's own: open with `portDlgOpenN`; tick with `portDlgTick` and
  `portDlgPick`; draw the dim layer with
  `microcode_constructor_related_to_menus`, then `portDlgDraw`, then
  `frontDrawCursor`. The dim layer must cover the whole picture at any
  window shape, not only the 440 by 330 the legal text uses. Check
  whether the dialog's two sounds can play at the launch's legal screen
  (`g_musicSfxBufferPtr` loaded); if they cannot, the door's dialog is
  silent there and the report says so. It must never crash for a sound.
- [ ] **Step 3: The question's screen** in `port_update_offer_ui.c`:
  - When the question goes up (`portUpdateOfferCollected`): build the
    title with `portUpdateOfferQuestion`, open the door's dialog with the
    three texts and `PORT_UPDATE_OFFER_LIT`.
  - `portUpdateOfferFrameHeld`: count the frame; before
    `portUpdateOfferTakes` do not tick. A test build's answer still comes
    at `TEST_ANSWER_FRAMES`. Otherwise tick; on a result take
    `portUpdateOfferResult`, close, and: YES notes
    `the player answered yes` and starts the move as today; LATER notes
    `the player answered later` and does nothing else; NEVER notes
    `the player answered don't ask again` and calls `decline()`.
  - `portUpdateOfferDrop` closes the dialog (Review Focus 1).
  - `portUpdateOfferDraw` draws it while the question is up, and only
    then (Review Focus 5).
- [ ] **Step 4: The removals** listed under Interfaces, with their tests.
  `portUpdateIndicatorLine` no longer answers for the question.
- [ ] **Step 5: Build and run.**
  `bash scripts/port/test_update.sh`; then the Mac test tree
  (`SDKROOT="$(xcrun --sdk macosx --show-sdk-path)" python3
  scripts/port/macos_build.py --work build/mac/deps --output
  build/mac/update-test --define GE_MAC_UPDATER=ON --define
  GE_UPDATE_TEST=ON`) and one hidden run with pictures:
  `python3 scripts/port/update_e2e_macos.py --build build/mac/update-test
  --rom <the ROM> --case move --shots 30 --keep`. The `move` case must
  pass as before (18 checks). Look at the pictures of frames 30 and 60:
  the dimmed legal screen, the sheet, three lines, three answers with
  Later lit, the pointer. Report the sheet's width and each answer's, and
  put one picture's path in the report. Then remove
  `build/mac/update-e2e`.
- [ ] **Step 6: `bash scripts/port/macos_harnesses.sh`**: no new failure.
- [ ] **Step 7: Commit** (`Changelog: none`).

### Task 3: The end-to-end cases

**Files:**
- Modify: `scripts/port/update_e2e_macos_move.py`,
  `scripts/port/update_e2e_macos_move_checks.py`
- Test: `scripts/port/test_update_e2e_macos_move.py`
- Modify: `port/src/port_update_offer.c`, `scripts/port/test_update_offer.c`
  (`no` leaves the test switch)

**Interfaces:**
- Consumes: the three notes of Task 2 and `GE_UPDATE_TEST_ANSWER=yes|
  later|never`.
- Produces: `ANSWER_LATER`, `ANSWER_NEVER` (in place of `ANSWER_NO`) in
  `update_e2e_macos_move.py`; `LATER`, `NEVER` (in place of `NOT_NOW`),
  `later_results(moved)` and `never_results(moved)` in the checks.

- [ ] **Step 1: Write the failing unit tests**: for each new check one
  piece of evidence that passes and one that fails it, as the file does
  for every case. `by_hand` names the answer to choose: `choose Move and
  Update`, `choose Later`, `choose Don't Ask Again`.
- [ ] **Step 2: The `declined` case becomes four launches:**
  1. Later: it asked and the answer was later; nothing was fetched; the
     state has no `move_declined=1`; the image's app is untouched.
  2. Made due, Don't Ask Again: it asked again; nothing was fetched; the
     state has `move_declined=1`.
  3. Made due, a slow server, B tapped while the check runs, a yes
     standing by: it asks nothing (today's second launch).
  4. Made due, the page's press: the button still moves (today's third).
- [ ] **Step 3: `no` leaves `portUpdateOfferTestAnswer`** and its test
  expects NONE for it.
- [ ] **Step 4: Run** both unit test files, `bash
  scripts/port/test_update.sh`, rebuild the Mac test tree, and all
  fourteen cases hidden: `python3 scripts/port/update_e2e_macos.py --build
  build/mac/update-test --rom <the ROM>`. Every check passes; report the
  count and the time.
- [ ] **Step 5: Commit** (`Changelog: none`).

### Task 4: Close

**Files:**
- Modify: `scripts/port/self_update_plan.md`, `fork_changes/FORK-095.md`,
  `scripts/port/macos.md` where it names the question

- [ ] **Step 1: Run the checks:** the 64-bit gate in the aarch64 container
  (`lp64_diagnostics.py gate`, `narrowing --check`, `unprototyped --check`
  over `build/lp64/gate` and `build/lp64/gate-video`; `lp64_casts.py
  check`; `lp64_overlays.py check --no-defects`); `bash
  scripts/port/test_update.sh` on the Mac and in both containers; `bash
  scripts/port/macos_harnesses.sh`; `package_macos.py` on a default
  release tree and its refusal of `build/mac/update-test`; the inventory,
  What's New and PERF marker checks.
- [ ] **Step 2: Write the record.** In the plan: "(as built)" on decisions
  10 and 11 and on "The question as a dialog", with what the builder
  settled of what was left to it; the status row. In FORK-095: the
  dialog as built, the door in `front.c` as a shared hook for later
  upstream merges, what was removed, how each input answers (keyboard,
  mouse, controller; the browser has no updater), the rectangles and text
  it draws and that it was not timed and why, what ran with its counts,
  and what no person has seen yet.
- [ ] **Step 3: The review of the whole change,** its one round of fixes,
  and the list of rulings.
- [ ] **Step 4: Clean up** (`build/mac/update-e2e`, scratch files; keep
  `build/mac/update-test` for the owner's runs), commit and push; report
  CI from the newest run.

Not in this plan, and waiting for the owner at the Mac: each of the three
answers given by the keyboard, the mouse and a controller, and the Updates
page's lines and button (`--visible --by-hand`).
