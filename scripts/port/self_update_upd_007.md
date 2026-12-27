# UPD-007: the move offer, implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** A test build of the Mac game that cannot replace its own app (it
runs from a read-only disk image) asks at launch whether to move, places
the newer build in a folder it is given, starts it there, and the moved
app confirms itself and updates in place from then on.

**Architecture:** A move is the swap UPD-006 built, aimed at another path.
The journal learns an install with no old app, the swap takes the app's
path as an argument, and a new portable file picks the destination. The
question is a small state on the legal screen whose rules are plain
functions the ROM-free harness asks. The Updates page moves to a file of
its own first, because `port_update_ui.c` has four lines left under the
limit.

**Tech stack:** C11 (POSIX `access`, `stat`, `execv`; CoreFoundation for
an app's `Info.plist`); CMake; Python 3 standard library; `hdiutil` for a
read-only image; `codesign` with the Mac's Apple Development identity.

**Spec:** [the in-game update plan](self_update_plan.md), section "macOS
(UPD-005 to UPD-008)": "Owner's decisions", "Calls made in drafting",
"Design" ("An app that cannot replace itself"), "Verification" and the
UPD-007 milestone with what UPD-006 left for it. Read it first; this plan
argues from it. UPD-005's measurements and UPD-006's limits are in
[FORK-095](../../fork_changes/FORK-095.md).

## The owner's two decisions for this plan (2026-12-26)

- **What lifts the mark: a new app there.** The `no_swap` mark names the
  app on disk, by its path and its inode number. An app the player puts at
  that path by hand is another app and gets one automatic try. Nothing
  expires. ("A new app there")
- **Task 1 may put the probe in `/Applications` and `~/Applications`** to
  measure the move, with the kept notarized builds as they are. ("Yes,
  measure it first") This is leave for that task's probe alone.

## Where this plan departs from the design

Approving this plan approves these; say so to keep the design's way.

1. **The moved app is started by the updater's own `execv`**, as the swap
   in place restarts. It keeps the arguments and the environment, and a
   hidden test run can follow it. UPD-005 measured `execv` only from a
   probe that had no Dock icon yet; Task 1 measures it from one that has.
   If the Dock or Launch Services then keep the old place, Task 1 stops
   and the question returns to the owner.
2. **A destination is on the disk of `Data/Updates/`.** A move is a
   rename, as UPD-006 decided for the swap; nothing is copied. A player
   whose data root is on another disk than both Applications folders has
   no destination and keeps "(read-only)" and Open Release Page.
3. **A placing that macOS refuses tries the next folder.** The design says
   that only of a folder holding someone else's app of that name.
4. **The mouse answers by its buttons:** a left click is yes, a right
   click is not now. The legal screen has no pointer, so no line can be
   clicked. No answer is taken in the question's first half second, so a
   press meant to skip the legal screen cannot answer it.
5. **The launch is held for the check only when a question could follow**
   (Automatic, a copy that cannot replace itself, a destination, no
   earlier "not now"). Other copies' checks stay in the background.
6. **A marked copy is offered the move, never to its own path.** A marked
   app in `/Applications` is offered `~/Applications`.
7. **A moved app that never reaches the legal screen is removed at its
   third start and that process ends.** Nothing starts the old copy for
   the player; it is where it was.
8. **Three status lines the design does not word:** "Runs from
   /Applications now." (or "~/Applications") on the moved app's page until
   its next update; under it "The old copy can be deleted." while the copy
   it came from is still in an Applications folder (the design asks for
   this line for an account that is not an administrator's); and "Start
   your other copy first." where another copy's install waits to be
   confirmed, which until now only the log said.
9. **A test build never uses the real Applications folders.** It takes its
   folders from `GE_UPDATE_TEST_APPS` and has none without it. Two more
   switches answer the question and press the page's button in a hidden
   run, which also presses the page's Install for the first time.

## The open questions, settled

From FORK-095 ("UPD-005: open for the owner") and the review of UPD-006:

| Question | Settled as |
|---|---|
| How a moved app is started | `execv`, measured in Task 1 from a process with a Dock icon (departure 1) |
| Standard accounts | The design's fallback: such a copy is "locked", gets the offer, and lands in `~/Applications`. Still not measured on a real standard account. |
| The move itself was not measured | Task 1, in both Applications folders, with the probe. One copy replacing another copy there is not measured: the probe has no command for it and is not rebuilt. |
| The `no_swap` mark is permanent | The owner's decision above (Task 3) |
| A blocked copy's Install always fails, and only the log says why | A result of its own and a status line (Tasks 3 and 7) |
| The journal cannot express an install with no old app | Task 4 |
| `state.txt` is rewritten whole | The new keys are in the first Mac build that has the updater, since UPD-008 follows this; "not now" is written only when no run is busy (Task 7), and a run keeps the keys it read (Task 3) |
| A failed `stat` is noted as "another disk" | The offer gives no reason, so only the log was wrong: it now says "its disk cannot be read" (Task 3) |

UPD-008's two (confirmation by path alone; the other packagers'
`GE_UPDATE_TEST` refusal) stay UPD-008's.

## Global constraints

- **Off by default.** Everything is behind `GE_MAC_UPDATER`, `OFF`.
  `package_macos.py` still refuses a tree with it on and always refuses
  `GE_UPDATE_TEST=ON`. No release tree gets either.
- **Never a local, dirty or comparison build** (`env->ci`); no tvOS,
  headless or `GE_COMPARE` build compiles any of this.
- **Names, exactly:** state keys `no_swap_id`, `move_declined`,
  `moved_to`, `moved_from`; result `PORT_UPDATE_BLOCKED`; journal value
  `old_id=0`; test switches `GE_UPDATE_TEST_APPS`,
  `GE_UPDATE_TEST_ANSWER`, `GE_UPDATE_TEST_PRESS`; page button "Move and
  Update".
- **The log's lines, exactly** (Task 8 looks for them):
  - `asked to move to <app>`
  - `the player answered yes` and `the player answered not now`
  - `left alone: <app> (<reason>)`
  - `no folder can take the app`
  - `placed build <N> at <app>`
  - `build <N> is already at <app>`
  - `starting <app>` and `cannot start <app>; this copy keeps running`
  - `this copy cannot replace itself: its disk cannot be read`
  - `build <N> is not confirmed yet: <app>` (as now, with the new result)
- **The screen's lines, exactly.** On the legal screen, centred, in the
  indicator's place:
  - `Build <N> is out, but this copy`
  - `cannot update itself.`
  - `<accept>: move to Applications and update`
  - `<back>: not now`

  `<accept>` and `<back>` name controls that give that answer for the
  input in use: for a controller, what is bound to `menu_accept` and
  `menu_back` (`portInputDeviceBindText`); for keyboard and mouse, "Enter
  or click" and "Esc or right-click", with "Enter" replaced by the first
  key bound to Pause when the player rebound it. The third line may be
  split in two if Task 8's picture shows it too wide. On the page, each
  at most 29 characters: `Move and Update`, `Runs from /Applications
  now.`, `Runs from ~/Applications now.`, `The old copy can be deleted.`,
  `Start your other copy first.`
- **The app the player ran is never changed by a move**: not written,
  renamed, marked or deleted.
- **Nothing at a destination is deleted there.** What a move replaces is
  exchanged out to `Data/Updates/<tag>/previous`; an app of that name that
  is not the owner's is not touched at all.
- **Every delete of a folder goes through `portUpdateRemoveTree`**, which
  refuses a path outside `Data/Updates/`.
- **One path a journal line**, and paths with spaces in every fixture.
- **The other eight flavors do not change behaviour.** The new state keys
  are read and written on every platform and never set off a Mac.
- **Shared C keeps every build working:** `portUpdateStartsWith` and
  `snprintf`, never `strncmp`, `strcpy` or `strcat`; size by `sizeof`;
  every function has its prototype; POSIX-only code in a file Windows
  compiles sits under `#ifndef _WIN32`; macOS-only code is in
  `port/src/port_macos_update.c`, `-Wall -Wextra -Werror`.
- **File lengths:** the hook refuses a source file over 628 lines.
  `port_update_ui.c` has 624, `port_update.c` 595,
  `port_update_bundle_swap.c` 577, and each harness file is near it: new
  code and new tests go in the new files named below.
- **No change to `src/`.** The legal screen's hold is already called each
  frame; the offer reads player 1's buttons itself.
- **Before a push with C changes** run the 64-bit gate's lines from
  [the 64-bit rules](native_64bit_rules.md#the-64-bit-diagnostics-gate) in
  the aarch64 container, `bash scripts/port/test_update.sh`, and `bash
  scripts/port/macos_harnesses.sh` (CI's macOS job fails on a skip note
  that is not on its list).
- **Delivery:** each task is one commit on `main` with FORK-095 updated in
  it (`python3 scripts/port/fork_inventory.py` passes). A commit that
  changes `port/` ends with `Changelog: none`.
- **Runs:** hidden (`GE_WINDOW_HIDDEN=1`, `SDL_MAC_BACKGROUND_APP=1`,
  `GE_NOMSGBOX=1`), with their own `HOME`, never through `open`. Only
  Task 1's probe writes to `/Applications` or `~/Applications`; the game
  never does, and nothing touches the installed
  `/Applications/Iron Sights.app` or the player's folder. Test apps are
  signed with `--timestamp=none`. Nothing is sent to Apple. A keychain
  prompt is the owner's to answer. A disk image is attached with
  `-nobrowse -readonly` at a mount point inside the work folder and
  detached in a `finally`.

## Needed from the owner

- **Given:** leave for Task 1's probe in both Applications folders. Its
  Dock icon shows for about 11 seconds, twice.
- **The Apple Development identity** for Task 8, as UPD-006's run used.
- **Optional, about 10 minutes** (Task 9): one visible run of the move
  with a controller, the keyboard and the mouse each giving an answer.
  Without it the question is first seen by a person in UPD-008's list.

## Review focus

Conditions the design implies that are most likely to bite a player; each
has its test in the task named.

1. **A press meant to skip the legal screen lands on the question.** It
   must not answer it, above all not with a permanent "not now". (Task 7,
   the settle time.)
2. **An app of the same name that is not ours is in Applications.** It
   stays byte for byte, and the move goes to the next folder or nowhere.
   (Tasks 5 and 8.)
3. **The copy left behind is opened again.** It shares `Data/Updates/`
   with the moved app: it must start or update that app, never put an
   older build over it, and never ask when "not now" was said. (Tasks 5,
   7 and 8.)
4. **The game dies between placing the app and writing "installed".** The
   next start of any copy leaves no half-placed app in Applications and
   nothing of the player's deleted. (Task 4, the crash points.)
5. **`~/Applications` does not exist, or the home folder is on another
   disk than the data.** The first is made; the second is no destination.
   (Task 5.)

---

### Task 1: Measure the move with the probe

**Files:**
- Modify: `scripts/port/update_probe_installed.py` (the case),
  `scripts/port/update_probe.py` (`CASES`),
  `scripts/port/test_update_probe_installed.py`
- Modify: `fork_changes/FORK-095.md`

**Interfaces:**
- Consumes: `build/mac/update-probe/v1` and `v2`, notarized and not
  rebuilt; the probe's commands `dock`, `place`, `start exec`;
  `core.Folders`, `lay_out`, `watch`, `tcc_row`, `sandbox_row`, `clean`.
- Produces: `python3 scripts/port/update_probe.py run move-in
  --applications`, a `Case(..., applications=True)`.

- [ ] **Step 1: Write the case's tests** (no probe started): the commands
  it gives v1 are, in order, `dock 3`, `place <staged v2> <root>/<probe's
  bundle>`, `start exec <that app>`, `dock 8`; it refuses when a probe
  bundle is already in either folder; it runs `/Applications` first and
  stops at the first folder that goes against expectation.
- [ ] **Step 2: Write `move_in(folders)`.** v1 is laid out in the probe's
  work folder and v2 staged in the probe's Application Support folder. A
  row passes when `place` and `start` report ok, version 2 answers `dock`
  from the new path, the only `Foreground` record after the start is
  version 2 at the new path, `codesign` and `spctl` accept the placed app,
  and the TCC and Sandbox rows pass by `applications`' rule.
- [ ] **Step 3: Run it,** then `clean` and `clean --check`.

  Run: `python3 scripts/port/update_probe.py run move-in --applications`
  Expected: exit 0, two folders' rows, no probe left in either folder.
- [ ] **Step 4: Record it in FORK-095** as UPD-005's tables are: what was
  done, the probe's lines, the system's tools, as expected or not; and
  what is still not measured (one copy replacing another there; a standard
  account; another macOS; nobody watched the screen).
- [ ] **Step 5: Stop if a row failed.** A refusal, a question from macOS,
  or a Dock record at the old place goes to the owner before Task 2.
- [ ] **Step 6: Commit.**

**Outcome (2026-12-26).** FORK-095 has the tables. Two runs. The first
stopped at `/Applications` on the log's row; the case then gained a watch
of the windows on screen, and the second run did both folders.

- The move and the start by `execv` are as expected in both folders: the
  Dock's record goes from version 1 at the old place to version 2 at the
  new one, and `codesign` and `spctl` accept the placed app.
- Showing a Dock icon makes macOS log queries about Input Monitoring and
  a launch-disclosure check, with a line that reads "showing the prompt
  for". A copy outside Applications logs the same. The log does not say
  whether anything is displayed, so the rule counts these apart only
  where the window watch saw no other process gain a window.
- In `/Applications` no other process gained a window. In
  `~/Applications` Notification Center showed one banner for about five
  seconds, another application's by its own log, so that folder's screen
  row is recorded as not as expected and the run ended 1. It was not run
  again: three Dock showings had been made, where the owner was told two.
- After the move, macOS's permission service still holds the old copy's
  path as responsible for the new process. Departure 1 stands (the
  controller's ruling, for the owner to overturn): a permission asked in
  that one session would be judged against the old copy; the next launch
  is clean. The game is not known to ask for one.
- Step 5's stop was judged not met: no refusal, no question seen on the
  screen, no Dock record at the old place. Whether anything was on screen
  during the first run (21:38:26 and 21:38:30) is asked of the owner.

### Task 2: The Updates page in a file of its own

No behaviour changes. `port_update_ui.c` keeps the option, the worker, the
launch and the legal screen; the page's 170 lines move.

**Files:**
- Create: `port/src/port_update_page.c`, `port/src/port_update_run.h`
- Modify: `port/src/port_update_ui.c`, `CMakeLists.txt` (`UPDATER_SRC`,
  and `GE_UPDATE_TEST` for the new file)

**Interfaces:**
- Produces, in `port_update_run.h`, for the page and for Task 7 (game
  thread only):

```c
enum PortUpdateUiRun { PORT_UPDATE_UI_CHECK, PORT_UPDATE_UI_INSTALL };
int portUpdateUiBusy(void);
int portUpdateUiPhase(void);    /* enum PortUpdatePhase; -1 before the first */
long portUpdateUiBuild(void);   /* the build the run names */
long portUpdateUiKbytes(void);
long portUpdateUiAvailable(void);
long portUpdateUiPending(void);
int portUpdateUiEligible(void);
int portUpdateUiCanInstall(void);
int portUpdateUiInFrontEnd(void);
int portUpdateUiMode(void);
const struct PortUpdateState *portUpdateUiState(void);
void portUpdateUiStart(int run);  /* from the menu: forced, not held */
void portUpdateUiCancel(void);
```

- [ ] **Step 1: Move** everything under "the Updates page" in
  `port_update_ui.c`, with `megabytes`, to `port_update_page.c`; give
  `port_update_ui.c` the functions above over its statics.
- [ ] **Step 2: Check that only the place changed.** Every string of the
  page is found once, in the new file; `port_update_ui.h` is unchanged;
  both files are under 500 lines.
- [ ] **Step 3: Build and run.** The 64-bit gate's trees compile both
  files; on the Mac, rebuild `build/mac/update-test` and run UPD-006's
  seven cases.

  Run: `python3 scripts/port/update_e2e_macos.py --build
  build/mac/update-test --rom "$GE_ROM"`
  Expected: 7 cases, 139 checks, none failed (about 3 minutes).
- [ ] **Step 4: Commit.**

### Task 3: The state's new keys, the mark by inode, a blocked copy

**Files:**
- Modify: `port/src/port_update_files.h`, `port/src/port_update_swap.c`
  (state read and write), `port/src/port_update_bundle_swap.c`
  (`markNoSwap`), `port/include/port_update.h` (the result),
  `port/src/port_update.c` (`bundleMayInstall`), `port/src/port_update_gate.h`
  and `.c`, `port/src/port_update_ui.c` (`replaceRule`, `onDataDisk`,
  `kResultNames`), `port/src/port_macos_update.c` and
  `port/include/port_macos.h` (`portMacSameDisk`)
- Create: `scripts/port/test_update_move.c`
- Modify: `scripts/port/test_update.h`, `scripts/port/test_update.c`
  (`main` calls `runMoveTests`), `scripts/port/test_update.sh`,
  `scripts/port/test_update_gate.c`, `scripts/port/test_macos_update.c`

**Interfaces:**
- Produces:

```c
/* added to struct PortUpdateState */
unsigned long long no_swap_id;        /* the marked app's inode number; 0 with no mark */
int move_declined;                    /* the player answered "not now" */
char moved_to[PORT_UPDATE_PATH];      /* the app a move placed; "" for none */
char moved_from[PORT_UPDATE_PATH];    /* the copy that placed it */

/* added to enum PortUpdateResult, before PORT_UPDATE_RESULTS */
PORT_UPDATE_BLOCKED,  /* another copy's install waits to be confirmed */

/* port_update_gate.h: 1 when the mark names the app now at APP. */
int portUpdateMarked(const struct PortUpdateState *state, const char *app, unsigned long long id);
/* added to enum PortUpdateReplace, after OTHER_DISK */
PORT_UPDATE_REPLACE_NO_DISK,  /* the app's disk, or its data's, cannot be read */

/* port_macos.h: 1 the same disk, 0 another, -1 when either cannot be read. */
int portMacSameDisk(const char *a, const char *b);
```

  `portUpdateReplaceRule`'s `sameDisk` takes those three values.

- [ ] **Step 1: Write the failing tests** in `test_update_move.c`
  (`runMoveTests`) and `test_update_gate.c`:
  - a state with the four keys set reads back equal; a state file without
    them reads as 0 and `""`; an outcome of `PORT_UPDATE_BLOCKED` reads
    back;
  - a run that ends (a check that finds nothing) keeps `move_declined`,
    `moved_to` and `moved_from` as they were before it;
  - a refused swap writes `no_swap=<path>` and `no_swap_id=<the app's
    inode>`; `portUpdateMarked` is 1 for that path and number, 0 for the
    path with another number, 0 for another path, and 1 for a mark with
    `no_swap_id=0` whatever the number (a mark written before this key);
  - a marked install whose app is replaced by hand (the folder removed and
    another put at the path) is no longer marked:
    `portUpdateLaunchMayInstall(portUpdateReplaceRule(...), 0)` is 1, and
    the swap that follows clears both keys;
  - a successful swap in place also clears `moved_to` and `moved_from`;
  - two copies, the first's install unconfirmed: the second's run returns
    `PORT_UPDATE_BLOCKED` with `build 200 is not confirmed yet: <app>`
    (UPD-006's tests of that case expect the new result);
  - `portUpdateReplaceRule(1, 1, -1, 0)` is `NO_DISK` and its reason is
    "its disk cannot be read"; with 0 it is `OTHER_DISK` as now.
- [ ] **Step 2: Run them to see them fail.**

  Run: `bash scripts/port/test_update.sh`
  Expected: FAIL at the new checks.
- [ ] **Step 3: Implement.** `markNoSwap` takes the app's inode number
  (`portUpdateIdOf`); the UI's `replaceRule` asks `portUpdateMarked` with
  `portUpdateIdOf(env->bundle)`.
- [ ] **Step 4: Run the harness at every width, and `test_macos_host.sh`**
  with `portMacSameDisk`'s third answer tested on a path that does not
  exist.

  Expected: `test_update: PASS` at each width; the Mac's harness passes.
- [ ] **Step 5: Commit.**

### Task 4: An install with no old app, at a path that is not the running app's

**Files:**
- Modify: `port/src/port_update_bundle.h`,
  `port/src/port_update_bundle_plan.h` and `.c`,
  `port/src/port_update_bundle_swap.c`
- Create, if `port_update_bundle_swap.c` would pass 628 lines:
  `port/src/port_update_bundle_recover.c`, taking
  `portUpdateBundleJournal`, `rollBackApp`, `portUpdateBundleRecover` and
  `portUpdateBundleConfirm`, with what they share declared in
  `port_update_bundle_plan.h`
- Modify: `scripts/port/test_update_move.c`, `scripts/port/test_update.h`

**Interfaces:**
- Produces, in `port_update_bundle.h`:

```c
/* Puts the app at STAGED at APP, which need not be env->bundle, and keeps
 * what was there at <tagdir>previous. With nothing at APP the journal says
 * old_id=0 and nothing is kept. 1 when done and journalled; else 0, MSG,
 * APP as it was, and *REFUSED set when the system would not make a move.
 * It marks no copy. */
int portUpdatePlaceBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const char *app, const char *staged, const char *tagdir, const char *tag,
                          long build, int *refused, char *msg, size_t msgsize);
```

  `portUpdateSwapBundle` keeps its signature and becomes that call with
  `env->bundle`, then sets or clears the mark as now.
- The journal: `old_id=0` is whole and means nothing was at P. Such an
  install takes steps `PLANNED`, `MOVE_NEW_TOLD`, `NEW_MOVED`, with no
  exchange. Its undo and its rollback never put anything at P:

  | At P | An unfinished install's undo | A rollback |
  |---|---|---|
  | the new app (`new_id`) | moved to S, the release's folder discarded | the same, and `bad_build` recorded |
  | nothing | nothing moves; the folder is discarded | the same, and `bad_build` recorded |
  | any other app | it stays; "dropped an interrupted install" | it stays; "is not rolled back" |

  Recovery asks for a restart, as now, when it took away the app this
  process runs from; the restart then fails and the process ends with
  `cannot restart ...; open Iron Sights again`.

- [ ] **Step 1: Write the failing tests:**
  - a place into an empty folder beside the install: the new app whole at
    the destination, the running app untouched, no `previous`, the journal
    `installed` with `old_id=0`;
  - a place over an older app at the destination: exchanged, the old one
    at `previous`, the running app untouched; the same with
    `portUpdateBundleNoExchange`;
  - each crash point of the empty place (`dieAfter` at `PLANNED`,
    `MOVE_NEW_TOLD`, `NEW_MOVED`), then `recover` from the running copy:
    nothing at the destination, `noTrace`, the running app untouched;
  - the placed app's own three starts without the legal screen: at the
    third the destination is empty, `bad_build` is 200, recovery returns
    1, the running copy untouched;
  - the placed app confirmed: the journal and the release's folder gone;
  - an app the player put at the destination after a crash stays, with
    "dropped an interrupted install";
  - a refused move (`portUpdateBundleFailWith = EPERM`) sets `*refused`,
    leaves the destination as it was and writes no mark;
  - a journal with `old_id=0` and no other fault reads as whole; one with
    no `old_id` line does not.
- [ ] **Step 2: Run them to see them fail.**
- [ ] **Step 3: Implement.** In an `old_id=0` plan nothing compares a
  number with `old_id`: 0 is also what `portUpdateIdOf` gives for a path
  with nothing at it.
- [ ] **Step 4: Run the harness at every width.** Every UPD-006 test of
  the swap, its undo and two copies still passes unchanged.
- [ ] **Step 5: Commit.**

### Task 5: Where the app goes, and the run that moves it

**Files:**
- Create: `port/src/port_update_move.c`, `port/src/port_update_move.h`
- Modify: `port/include/port_update.h`, `port/src/port_update.c`
  (`portUpdateRun`, `installBundle`), `CMakeLists.txt` (`UPDATER_SRC` and
  the large-file property), `scripts/port/test_update.sh`,
  `scripts/port/test_update_move.c`, `scripts/port/update_fixture.py` if
  the tests need an app with a build number

**Interfaces:**
- Consumes: `portUpdatePlaceBundle` (Task 4), the state keys (Task 3).
- Produces:

```c
/* port_update.h. A move: the app goes to the first of FOLDERS that can
 * take it, not over env->bundle. */
struct PortUpdateMove {
    const char *const *folders;         /* NULL-ended; each ends in a separator */
    long (*build_of)(const char *app);  /* the build of the app at a path; 0 when it cannot be read */
    char placed[PORT_UPDATE_PATH];      /* out: the app to start; "" for none */
};
/* added to struct PortUpdateEnv */
struct PortUpdateMove *move;  /* NULL: install in place */

/* port_update_move.h */
enum PortUpdateDest { PORT_UPDATE_DEST_NONE, PORT_UPDATE_DEST_EMPTY, PORT_UPDATE_DEST_REPLACE,
                      PORT_UPDATE_DEST_START };
/* The first folder from index FROM on that can take the app NAME for BUILD:
 * its index in *AT and the app's path in APP. NONE past the last. */
int portUpdateMoveDest(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                       const char *name, long build, int from, int *at, char *app, size_t appsize);
/* Places STAGED by that rule, a refused folder giving way to the next. 1
 * with env->move->placed set and moved_to and moved_from in STATE. */
int portUpdateMovePlace(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *staged, const char *tagdir,
                        const char *tag, long build, char *msg, size_t msgsize);
```

- The rule for one folder, in this order; "next" tries the following one:
  1. the app's path there is `env->bundle`: next;
  2. the folder is missing: it counts only when its parent is a real
     folder this user can write, and is made when the app is placed;
  3. the folder (or that parent) cannot be written and searched: next;
  4. it is not on the disk of `Data/Updates/`: next;
  5. nothing is at the app's path: `EMPTY`;
  6. what is there is not a real folder, or `env->verify` refuses it:
     next, with `left alone: <app> (<reason>)`;
  7. `build_of` gives BUILD or more: `START`;
  8. the app there cannot be written: next; otherwise `REPLACE`.
- `portUpdateRun` with `env->move` set: after a newer build is found it
  asks the rule once. `NONE` fails with `no folder can take the app`,
  before any download. `START` downloads nothing, sets `placed`, says
  `build <N> is already at <app>` and returns `PORT_UPDATE_INSTALLED`.
  Otherwise it goes on as an install does (ready, download, staging and
  the signature check, `may_swap`), and `installBundle` calls
  `portUpdateMovePlace` where it would swap. The running app is never the
  destination, so no mark is set or cleared.

- [ ] **Step 1: Write the failing tests** (fixture folders with spaces):
  - the rule, one case a line of the list above, each with a second
    folder that is then chosen or not; a folder whose app is the running
    one is passed over; a link at the app's path is left alone;
  - a missing second folder is made at the placing and not before;
  - a folder on another disk is passed over (the harness's `/dev` case,
    as `testOtherDiskIsRefused` finds one, skipped by its listed note
    where there is none);
  - a move run into an empty folder: `PORT_UPDATE_INSTALLED`, `placed` is
    the app, the state names `moved_to` and `moved_from`, the running app
    is byte for byte as before, `no_swap` untouched;
  - an app of the same name that `verify` refuses in the first folder is
    byte for byte as before, and the app lands in the second;
  - an older owner's app in the first folder is replaced and kept at
    `previous`; one of build 200 or 201 is started as it is, with no
    request for the package (`sHttpCalls`) and no journal;
  - a first folder that refuses the move (`portUpdateBundleFailWith`)
    gives way to the second; with no second the run fails, nothing is
    staged or journalled, and no mark is written;
  - no folder at all fails before the package is requested;
  - the copy left behind runs again after the moved app was confirmed and
    a build 300 is out: it replaces the moved app, never the reverse.
- [ ] **Step 2: Run them to see them fail.**
- [ ] **Step 3: Implement** `port_update_move.c` (its POSIX part under
  `#ifndef _WIN32`; on Windows the rule answers `NONE`).
- [ ] **Step 4: Run the harness at every width.**
- [ ] **Step 5: Commit.**

### Task 6: The Mac's part

**Files:**
- Modify: `port/src/port_macos_update.c`, `port/include/port_macos.h`,
  `port/src/port_update_startup.c`, `port/src/port_update_app.h`
- Create: `scripts/port/test_macos_update_move.c`
- Modify: `scripts/port/test_macos_host.sh`

**Interfaces:**
- Produces:

```c
/* port_macos.h. Folder INDEX of those a player keeps apps in, ending in a
 * separator: 0 "/Applications/", 1 "<home>/Applications/". 0 past the last
 * or when it does not fit. */
int portMacApplicationsFolder(int index, const char *home, char *out, size_t size);
/* CFBundleVersion of the app's Info.plist as a number; 0 when it cannot be
 * read or is not one. */
long portMacAppBuild(const char *app);

/* port_update_app.h */
/* The move this platform offers, for a run's env->move; NULL for none. */
struct PortUpdateMove *portUpdateAppMove(void);
/* Becomes the game in the app at APP, with this run's arguments. Returns
 * only when that is impossible, having said so. */
void portUpdateAppStart(const char *app);
```

- `portUpdateAppMove` gives, on a Mac, the two folders with the home
  folder found as the player's folder is (`port_macos_data.c`) and
  `portMacAppBuild`. In a `GE_UPDATE_TEST` build it gives the folders of
  `GE_UPDATE_TEST_APPS` instead (one, or two separated by `:`), and none
  without it. Off a Mac it is NULL.
- `portUpdateAppStart` releases the update lock, says `starting <app>`,
  and `execv`s `<app>/Contents/MacOS/<this executable's name>`; when that
  fails it says `cannot start <app>; this copy keeps running` and
  returns.

- [ ] **Step 1: Write the failing tests** in `test_macos_update_move.c`,
  on small apps made and signed ad hoc as `test_macos_update.c` makes
  them: the two folders for a given home, and 0 for index 2 and for a
  buffer too small; `portMacAppBuild` for a plist with `CFBundleVersion`
  "859" (859), "1.2" (0), none (0), no plist (0), and a path that is a
  link (0).
- [ ] **Step 2: Run to see them fail,** implement, run again.

  Run: `bash scripts/port/test_macos_host.sh`
  Expected: passes, with no skip note that is not on
  `macos_harnesses.sh`'s list.
- [ ] **Step 3: Build `build/mac/update-test`** to see the game link.
- [ ] **Step 4: Commit.**

### Task 7: The question, its answers and the page's button

**Files:**
- Create: `port/src/port_update_offer.c`, `port/src/port_update_offer.h`,
  `scripts/port/test_update_offer.c`
- Modify: `port/src/port_update_ui.c`, `port/src/port_update_page.c`,
  `port/src/port_update_run.h`, `port/src/port_update_startup.c` (the two
  test switches), `CMakeLists.txt`, `scripts/port/test_update.sh`,
  `scripts/port/test_update.h`, `scripts/port/test_update.c`

**Interfaces:**
- Consumes: `portUpdateAppMove`, `portUpdateAppStart` (Task 6);
  `portUpdateMoveDest` (Task 5); the state keys and
  `PORT_UPDATE_BLOCKED` (Task 3); `port_update_run.h` (Task 2).
- Produces, in `port_update_offer.h`, free of SDL and of files:

```c
#define PORT_UPDATE_OFFER_SETTLE 30  /* frames before an answer counts */
enum PortUpdateAnswer { PORT_UPDATE_ANSWER_NONE, PORT_UPDATE_ANSWER_YES, PORT_UPDATE_ANSWER_NO };

/* 1 when a launch's check is held because a question could follow it. */
int portUpdateOfferHolds(int launch, int rule, int hasDest, int declined);
/* 1 when the launch asks: that held check found a newer build. */
int portUpdateOfferAsks(int held, int result, int rule, int hasDest, int declined);
/* The answer in the N64 BUTTONS pressed this frame, the question having
 * been shown for FRAMES: none before the settle time; B is no, and wins;
 * A, Z or START is yes. */
int portUpdateOfferAnswer(unsigned buttons, int frames);
/* 1 when the page's first button is Move and Update. */
int portUpdateOfferPageMoves(int mode, int rule, int hasDest, int frontEnd, int watch);
```

  and in `port_update_run.h`: `PORT_UPDATE_UI_MOVE` in the enum, and
  `int portUpdateUiCanMove(void);`.
- Behaviour, in `port_update_ui.c`:
  - whether a destination exists is asked once, at boot with the other
    files the screens read, by `portUpdateMoveDest` with build 0;
  - an Automatic launch of a copy that cannot replace itself runs its
    check held when `portUpdateOfferHolds` says so; a press during the
    check skips it as now, and then nothing is asked;
  - when that check is collected and `portUpdateOfferAsks`, the legal
    screen stays held, `asked to move to <app>` is logged, and
    `portUpdateIndicatorLine` gives the four lines. The buttons are read
    in `portUpdateLegalHold`, where the menu's own presses for Esc and a
    right click (B) are already in player 1's buttons;
  - yes logs `the player answered yes` and starts a move run, held, with
    the indicator's download and install lines as an install has; when it
    is collected as installed the game calls
    `portUpdateAppStart(placed)`;
  - no logs `the player answered not now`, reads the state, sets
    `move_declined`, writes it, and lets the legal screen go. No run is
    busy then;
  - `GE_UPDATE_TEST_ANSWER=yes` or `no` (test builds) answers 90 frames
    after the question shows; `GE_UPDATE_TEST_PRESS=1` runs the page's
    first button's action once, 60 frames after the launch's run is
    collected with no question up, in the front end.
- The page (`port_update_page.c`): the first button is "Move and Update"
  where `portUpdateOfferPageMoves`; it starts the same move run, not
  held. The status line gains, in this order of precedence after the
  busy and pending lines: `Start your other copy first.` when the last
  outcome is `PORT_UPDATE_BLOCKED` and a build is available; the
  available lines as now; `Runs from <folder> now.` when `moved_to` is
  this app. A second status line, `The old copy can be deleted.`, shows
  under that one while `moved_from` still exists in one of the move's
  folders. The watch's button never moves.

- [ ] **Step 1: Write the failing tests** in `test_update_offer.c`
  (`runOfferTests`):
  - `portUpdateOfferHolds` and `Asks` over every value of launch (none,
    check, install), rule (each of the six), destination, declined and
    result: they ask only for an install launch, a rule of `LOCKED`,
    `OTHER_DISK`, `NO_DISK` or `MARKED`, a destination, not declined, and
    `PORT_UPDATE_AVAILABLE`;
  - `portUpdateOfferAnswer`: nothing at frame 29 for any buttons; at 30,
    A, Z and START each yes, B no, B with R (a right click) no, B with A
    no, R alone none, no buttons none;
  - `portUpdateOfferPageMoves`: never for Off, the watch, a mission, a
    copy that can replace itself, or no destination; yes for Notify and
    Automatic otherwise, whatever `move_declined` is.
- [ ] **Step 2: Run to see them fail,** implement the pure file, run the
  harness at every width.
- [ ] **Step 3: Implement the screens.** The controls' names come from
  the input in use each time the lines are asked for.
- [ ] **Step 4: Build `build/mac/update-test` and run UPD-006's seven
  cases:** none changes, since none has a destination.
- [ ] **Step 5: Record in FORK-095** how each input gives each answer
  (keyboard, mouse, controller), that the watch never moves, and that the
  browser and the Apple TV have no updater.
- [ ] **Step 6: Commit.**

### Task 8: The Mac's end-to-end run of the move

**Files:**
- Create: `scripts/port/update_e2e_macos_move.py` (the cases, their image
  and folders), `scripts/port/test_update_e2e_macos_move.py`
- Modify: `scripts/port/update_e2e_macos.py` (`CASES`),
  `scripts/port/update_e2e_macos_checks.py` (or a new
  `update_e2e_macos_move_checks.py` if it would pass 628 lines),
  `.github/workflows` where `test_update_e2e_macos.py` is named

**Interfaces:**
- Consumes: the test switches of Tasks 6 and 7; `Run.lay_out`,
  `Run.play`, `Run.judge`, `checks.Evidence`, `checks.clean_ends`.
- Produces: `--case` values `move`, `declined`, `move-replace`,
  `move-start`, `move-foreign`, `move-rollback`, `press-install`. The
  folders a move may use are `<work>/run dir/places/first` and `second`
  (`work_problem` refuses any path with a part named "applications").
- Each test app's `Info.plist` carries its build, 100 or 200, in
  `CFBundleVersion`, written before it is signed.

- [ ] **Step 1: Write the checks' tests** (no game started): for each
  case, a passing piece of evidence and one that fails each check, as
  `test_update_e2e_macos.py` does.
- [ ] **Step 2: Write the cases.** In all but `press-install` build 100
  runs from an image attached read-only inside the work folder.
  - `move`: answer yes, `first` empty. In order: the check finds 200;
    `asked to move to`; `the player answered yes`; the signature check;
    `placed build 200 at`; `starting`; then `start 1 of build 200 after
    its install` and `build 200 reached the legal screen` from the
    program in `first`. The image's app is unchanged by its hashes;
    `state.txt` names `moved_to`; `Data/Updates/` holds no release
    folder; the run ends cleanly.
  - `declined`: answer no. `the player answered not now`, no request for
    the package, `move_declined=1`. A second launch, its check due, is
    not held and asks nothing. A third with `GE_UPDATE_TEST_PRESS=1`
    moves and updates as `move` does.
  - `move-replace`: `first` holds build 100, signed as the test apps are.
    It is replaced; `previous` exists until the legal screen and not
    after.
  - `move-start`: `first` holds build 200. `build 200 is already at`,
    no request for the package, no journal, `starting`.
  - `move-foreign`: `first` holds an app of that name signed otherwise
    (as the `refused` case's). `left alone:`; its hashes are unchanged;
    the app lands in `second`.
  - `move-rollback`: as `move`, the new process killed at its start; two
    more starts of the placed program with one frame; at the third
    `rolled back build 200`, `first` empty, `bad_build=200`, the image's
    app unchanged. The image's copy started again asks nothing.
  - `press-install`: Notify, in a folder it can write to, with
    `GE_UPDATE_TEST_PRESS=1`: the page's Install installs in place and
    restarts, as `automatic`'s checks say.
- [ ] **Step 3: Run all fourteen cases.**

  Run: `python3 scripts/port/update_e2e_macos.py --build
  build/mac/update-test --rom "$GE_ROM"`
  Expected: every check passes (about 8 minutes: the seven new cases make
  about twenty starts of 15 seconds).
- [ ] **Step 4: Look at the question.** One `move` run kept, with
  `GE_SHOT` at a frame while the question is up: the four lines are whole,
  clear of the lines above and below, and name the keyboard's controls.
  Split the third line if it is too wide, and say so in FORK-095.
- [ ] **Step 5: Record in FORK-095** the cases, their counts and times,
  and that no input device gave an answer in any run.
- [ ] **Step 6: Commit.**

### Task 9: Close the milestone

**Files:**
- Modify: `scripts/port/self_update_plan.md`, `fork_changes/FORK-095.md`,
  `scripts/port/macos.md`, `scripts/port/releases.md` if it names the
  end-to-end tool's cases

- [ ] **Step 1: The checks for any Mac change,** each with its result in
  FORK-095: the 64-bit gate's lines in the aarch64 container; `python3
  scripts/port/lp64_casts.py check`; `python3
  scripts/port/lp64_overlays.py check --no-defects`; `bash
  scripts/port/test_update.sh` on the Mac and in both containers; `bash
  scripts/port/macos_harnesses.sh`; the platform check on
  `build/mac/video` and `build/mac/headless`; `package_macos.py` and its
  `check` on a default release tree, a package with no updater in it, and
  its refusal of `build/mac/update-test`; the crash cases; the late-load
  audit on one stage with and without the updater.
- [ ] **Step 2: With the owner's leave, one visible run** of `move
  --visible` without `GE_UPDATE_TEST_ANSWER`, the owner answering with a
  controller, the keyboard and the mouse in turn. Without leave, record
  it as not seen by a person.
- [ ] **Step 3: Write the record.** The status row for UPD-007: done,
  what ran and its counts, what was not measured (a real Applications
  folder with the game; one copy replacing another there; a standard
  account; another macOS; the page's lines, which no hidden run can
  open), and what UPD-008 takes. In the design, each departure above
  where the text says otherwise, marked "(as built, UPD-007)", and the
  owner's decision on the mark among the owner's decisions.
- [ ] **Step 4: The review of the whole milestone,** its one round of
  fixes, and the list of rulings.
- [ ] **Step 5: Clean up.** Remove the probe from anywhere but
  `build/mac/update-probe`; remove `build/mac/update-e2e`. Keep
  `build/mac/update-test` and the probe's two builds until the owner
  answers on the visible runs.
- [ ] **Step 6: Commit and push;** report CI from the newest run.
