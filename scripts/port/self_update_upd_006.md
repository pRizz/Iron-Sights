# UPD-006: the Mac's swap, implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** A test build of the Mac game, in a folder it can write to,
downloads a newer build, checks its signature, swaps its whole app,
restarts into it, confirms it at the legal screen, and puts the previous
app back when the new one never gets there.

**Architecture:** The updater gains a fourth package kind, a bundle,
beside the zip, the tarball and the AppImage. Its staging, swap, undo,
recovery and rollback are plain C in one new portable file that the
ROM-free harness compiles on Linux and on a Mac, with the signature check
passed in as the transport is. The Mac's own code (the Security framework
call, the bundle's path, the rule for whether the app can be replaced) is
one new `port_macos_*.c` file. All of it is behind a CMake option that is
off, so no release changes.

**Tech stack:** C11 (`renamex_np`, `dirent`, `lstat`, the Security
framework through its C interface); CMake; Python 3 standard library for
the fixture and the end-to-end tool; `codesign` with the Mac's Apple
Development identity.

**Spec:** [the in-game update plan](self_update_plan.md), section "macOS
(UPD-005 to UPD-008)", above all "Design" and "Verification". Read it
first; this plan argues from it. What UPD-005 measured is in
[FORK-095](../../fork_changes/FORK-095.md) under "UPD-005's measurements".

## Where this plan departs from the design

The design was written before the updater's code was read against it and
before UPD-005's measurements. Six things below differ from its text.
Approving this plan approves them; say so to keep the design's way.

1. **One exchange in place of two renames, where the system has it.**
   Between the design's two renames there is no app at the install's path,
   and a process killed there leaves nothing to start, so nothing can undo
   it. `renamex_np(..., RENAME_SWAP)` exchanges the staged app and the
   installed one in one step. The game tries it first and falls back to
   the two renames, journalled before each, when the exchange fails for
   any reason. UPD-005 measured the two renames, not the exchange, so in
   an Applications folder the exchange is first met in UPD-008's owner
   list; the fallback is the measured path.
2. **No copy for an app on another disk.** The design copies where a
   rename cannot cross volumes. This plan refuses instead: such a copy
   "cannot replace itself", shows "(read-only)" and Open Release Page now
   and gets the move offer in UPD-007. It saves a recursive copy and a
   second signature check for an app on an external disk.
3. **No swap during a mission.** On the other desktops an install that
   finishes during play swaps files under the running game. On the Mac the
   running game would then be living in the app kept under
   `Data/Updates/`, and whatever it starts by path afterwards (the weapon
   icon worker, the crash helper) would come from the new build. The Mac
   swaps only in the front end; otherwise the build waits for the next
   launch, which installs it without waiting twelve hours.
4. **The restart is the updater's own**, a direct `execv` with the
   original arguments, as Linux does it. The design says "as the save
   import does"; that code restarts from an exit handler and lives under
   `port/fast3d/`, which the design also says does not change.
5. **The kept app is named `previous`, without `.app`**, so Finder and
   Spotlight never show a second Iron Sights.
6. **The player-data rule is applied under `Contents/Resources/`**, and
   an entry outside `Contents/` is refused outright. Applied "inside
   `Contents/`" as written it tests nothing, since no path there starts
   with `Data/`.

## Corrections to the design's text, made when this plan is approved

Task 7 makes these in `self_update_plan.md`, marked "(corrected
2026-12-26)": "21 plain files" is 22 (the stapled ticket); "27.2" is
27.2.1; "7.6 MB" is 9.5 MB unpacked; "This copy cannot update itself" is
the log's wording, and the page says "This copy cannot update."; and the
six departures above, each where the design says otherwise.

## The review's nine questions, settled

From FORK-095, "UPD-005: open for the owner before UPD-006 and UPD-007":

| # | Question | Settled as |
|---|---|---|
| 1 | The restart after a swap in place was not measured | Task 6's run is its measurement, hidden; one visible run waits for the owner's leave (Task 7) |
| 2 | How a moved app is started | UPD-007's plan |
| 3 | Standard accounts | The design's fallback stands: the move offer, in UPD-007 |
| 4 | The move itself was not measured | UPD-007's plan; the probe's two notarized builds are kept for it |
| 5 | "Without a prompt" rested on logs | The owner watched the swap in `/Applications` and saw only Gatekeeper's question (2026-12-26) |
| 6 | The signature check's cost | It runs once an install, on files just written, so a cold disk is not its case; Task 6 logs its time |
| 7 | Signing in the end-to-end run | Apple Development identity, on the owner's Mac; Task 6 first measures that one such build meets another's requirement |
| 8 | An app the player does not own in a writable folder | It cannot be moved, so it "cannot replace itself": the same line as a read-only folder (Task 5) |
| 9 | Overtaken text | Corrected on approval, above |

## Global constraints

- **Off by default.** The CMake option is `GE_MAC_UPDATER`, `OFF`. With it
  off a macOS build compiles no updater file and has no Updates row, as
  today. `package_macos.py` refuses a tree with it on until UPD-008, and
  refuses `GE_UPDATE_TEST=ON` always. No release tree gets either.
- **Never a local, dirty or comparison build.** The existing rule
  (`env->ci`) stands; a tvOS, headless or `GE_COMPARE` build compiles none
  of this.
- **Names, exactly:** kind `PORT_UPDATE_KIND_BUNDLE`; flavor
  `macos-arm64-app`; archive folder `Iron Sights.app`; staged app
  `Data/Updates/<tag>/staged/Iron Sights.app`; kept app
  `Data/Updates/<tag>/previous`; the bundle's package file
  `Contents/Resources/package.txt`; state key `no_swap`.
- **Messages, exactly** (Task 6 looks for them in the log):
  - `no signature check` (a bundle kind with no check passed in)
  - `the new app's signature was refused: <reason>`
  - `the system refused the swap: <reason>`
  - `the app is on another disk than its data`
  - `build <N> waits for the next launch`
  - `signature check: <ms> ms`
  - and the existing `undid an interrupted install of build <N>`,
    `start <n> of build <N> after its install`, `rolled back build <N>: it
    never reached the legal screen`.
- **One path a journal line.** `Iron Sights.app` and `Application Support`
  both hold a space; a line never carries two paths.
- **Every delete of a folder goes through `portUpdateRemoveTree`**, which
  refuses a path outside `Data/Updates/` and never follows a link.
- **Nothing writes inside an installed app.** No probe file, no `.old`, no
  `.edited`, no `.bad` in it or beside it.
- **The other eight flavors do not change behaviour**, with one exception
  named in Task 3 (recovery of an unfinished journal takes the lock).
- **Shared C keeps every build working.** `include/string.h` shadows the C
  library's: use `portUpdateStartsWith` and `snprintf`, never `strncmp`,
  `strcpy` or `strcat`. Size by `sizeof`. Give every function its
  prototype. POSIX-only code in a file Windows compiles sits under
  `#ifndef _WIN32`. macOS-only code is in `port/src/port_macos_update.c`,
  under 500 lines, `-Wall -Wextra -Werror`.
- **File lengths:** the hook refuses a source file over 628 lines.
  `test_update.c` has 590 and `test_distribution.py` 624: new tests go in
  the new files named below.
- **Before a push with C changes** run the 64-bit gate's lines from
  [the 64-bit rules](native_64bit_rules.md#the-64-bit-diagnostics-gate) in
  the aarch64 container, and `bash scripts/port/test_update.sh`. Tasks may
  be pushed together.
- **Delivery:** each task is one commit on `main`, with FORK-095 updated
  in it (`python3 scripts/port/fork_inventory.py` passes). A commit that
  changes `port/` ends its message with `Changelog: none`: the port is not
  shipped, so `WHATS_NEW.md` gets no line.
- **Runs:** hidden (`GE_WINDOW_HIDDEN=1`, `SDL_MAC_BACKGROUND_APP=1`,
  `GE_NOMSGBOX=1`), with their own `HOME`, never through `open`, never in
  `/Applications` or `~/Applications`, never touching the installed
  `/Applications/Iron Sights.app` or the player's folder. Nothing is sent
  to Apple's notary service. A keychain prompt is the owner's to answer.

## Needed from the owner

- **The Apple Development identity** for Task 6: `codesign` signs the two
  test apps with it. macOS may ask whether `codesign` may use the key.
- **About 5 minutes, optional** (Task 7): one visible run of Task 6's
  first case, to see the window and the Dock across the restart. Without
  it that is first seen in UPD-008's list.

## Review focus

Conditions the design implies that are most likely to bite a player; each
has its test in the task named.

1. **The game is killed during the swap.** Whatever the moment, the next
   start finds one whole app at the install's path. (Task 3, the
   crash-point tests.)
2. **Two copies share `Data/Updates/`.** A second copy started while the
   first swaps must not undo it, and a copy the journal did not place must
   not count a start, confirm or roll back. (Task 3.)
3. **An earlier attempt left files behind.** A stray file in `staged/`
   must not make every later signature check fail. (Task 2.)
4. **Paths with spaces.** The real data root is `Application Support/Iron
   Sights`; every fixture folder for the bundle kind has a space in it.
   (Tasks 1 to 3.)
5. **The app is on another disk than its data.** Refused with its own
   message, install untouched, nothing left half-moved. (Task 3.)

---

### Task 1: The bundle kind, its flavor and the environment

**Files:**
- Modify: `port/include/port_update.h`, `port/src/port_update_core.c:32-50`,
  `port/src/port_update.c` (`installedFlavor` `:261-275`, `eligible`
  `:387-402`, the gunzip at `:216`)
- Modify: `scripts/port/package_identity.py` (the row leaves `PENDING`),
  `scripts/port/test_distribution.py:574-584`, `:611-620`,
  `scripts/port/test_package_macos_archive.py:350`
- Modify: `scripts/port/update_fixture.py` (or a new
  `update_fixture_mac.py` if it would pass 628 lines)
- Create: `scripts/port/test_update.h`, `scripts/port/test_update_bundle.c`
- Modify: `scripts/port/test_update.c`, `scripts/port/test_update.sh`

**Interfaces:**
- Produces, in `port_update.h`:

```c
enum PortUpdateKind { PORT_UPDATE_KIND_ZIP, PORT_UPDATE_KIND_TARGZ, PORT_UPDATE_KIND_APPIMAGE,
                      PORT_UPDATE_KIND_BUNDLE };
/* 1 when the app at APP may replace this install; else 0 and a short REASON. */
typedef int (*PortUpdateVerify)(const char *app, char *reason, size_t reasonsize);
/* added to struct PortUpdateEnv: */
    const char *bundle;            /* the running app, "/x/Iron Sights.app"; NULL outside a bundle */
    PortUpdateVerify verify;       /* NULL where the platform has none */
    int (*may_swap)(void *user);   /* NULL: always; asked before a bundle's swap */
```

- Produces the C row `{ "macos-arm64-app",
  "Iron-Sights-macos-arm64-update.tar.gz", "SHA256SUMS-macos-arm64.txt",
  "macos-arm64-build-info.json", PORT_UPDATE_KIND_BUNDLE, "Iron Sights.app" }`.
- Produces `scripts/port/test_update.h`: `CHECK`, `setUp`, `holds`, `has`,
  `run`, `fakeHttp` and its switches, no longer `static`, and
  `void runBundleTests(const char *fixture);`, which `test_update.c`'s
  `main` calls last. `test_update.sh` compiles `test_update_bundle.c` and
  (from Task 2) `port/src/port_update_bundle.c` into the same program.
- Produces in the fixture: every release gains the Mac's archive, sums
  and build info (the six-file app `update_archive_bytes` already makes,
  with `Contents/Resources/package.txt` and
  `Contents/Resources/Data/shaders_base.txt` in it); and Mac installs
  named `mac <case>/Apps/Iron Sights.app` with the data root
  `mac <case>/Application Support/Iron Sights/`, holding a player file.
  A helper `setUpMac(case, release)` sets `root` to the data root,
  `bundle` to the app, `exe_dir` to its `Contents/MacOS/`, `verify` to
  `fakeVerify` and leaves `appimage` NULL. `fakeVerify` counts its calls
  in `sVerifyCalls`, keeps the path it was given, and answers 0 with the
  reason `test` while `sVerifyRefuses` is set.

- [ ] **Step 1: Write the failing tests** in `test_update_bundle.c`:
  - `testMacFlavorIsKnown`: `portUpdateFlavorNamed("macos-arm64-app")` has
    kind `PORT_UPDATE_KIND_BUNDLE` and folder `"Iron Sights.app"`.
  - `testMacInstallIsFoundByItsBundle`: with `setUpMac`, a `check_only`
    run returns `PORT_UPDATE_AVAILABLE` for build 200.
  - `testNoBundleIsNotEligible`: the same with `bundle` NULL returns
    `PORT_UPDATE_NOT_ELIGIBLE`, message `this copy has no package.txt`.
  - `testNoVerifyIsNotEligible`: `verify` NULL gives
    `PORT_UPDATE_NOT_ELIGIBLE`, message `no signature check`.
  - `testAppImageVariableIsIgnoredForABundle`: `appimage` set as well
    changes nothing.
  - In `test_distribution.py`: the expected `FLAVORS` gains the Mac's row;
    `PENDING` is empty.
- [ ] **Step 2: Run** `bash scripts/port/test_update.sh` and
  `python3 scripts/port/test_distribution.py`. Expected: the new tests
  fail (no such kind).
- [ ] **Step 3: Implement.** `installedFlavor` reads
  `<bundle>/Contents/Resources/package.txt` when `env->bundle` is set and
  `<exe_dir>package.txt` otherwise. A bundle flavor without `env->bundle`
  is "this copy has no package.txt". `port_update.c:216` gunzips a
  `BUNDLE` as a `TARGZ`. An install of the kind fails with "not built
  yet" until Task 3.
- [ ] **Step 4: Run both again**, and
  `python3 scripts/port/test_package_macos_archive.py`. Expected: pass;
  `testFlavorsMatchThePackagers` passes with nine rows.
- [ ] **Step 5: Commit.**

### Task 2: Staging a bundle and checking it

**Files:**
- Create: `port/src/port_update_bundle.c`, `port/src/port_update_bundle.h`
- Modify: `port/src/port_update.c` (`unpack`, `installPackage`),
  `CMakeLists.txt:540-545` (`UPDATER_SRC`), `scripts/port/test_update.sh`,
  the fixture (releases `mac-outside`, `mac-saves` and `mac-ini`)
- Test: `scripts/port/test_update_bundle.c`

**Interfaces:**
- Produces, in `port_update_bundle.h`:

```c
/* Deletes PATH and everything in it. PATH must lie under UPDATES (Data/Updates/);
 * a link is removed, never followed. 1 when PATH is gone. */
int portUpdateRemoveTree(const char *updates, const char *path);
/* Unpacks the bundle in TAR to <tagdir>staged/Iron Sights.app, emptied first, and
 * asks env->verify. 1 with STAGED the app's path; else 0, MSG, and no staged/. */
int portUpdateBundleStage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const struct PortUpdateFlavor *flavor, const unsigned char *tar,
                          size_t size, const char *tagdir, char *staged, size_t stagedsize,
                          char *msg, size_t msgsize);
```

- On Windows both return 0 (`#ifndef _WIN32` around the bodies).
- An entry is taken only when it is under `Iron Sights.app/Contents/`,
  passes `portUpdatePathSafe`, and, when under `Contents/Resources/`, its
  path from there passes `portUpdatePackagePath`. Any other entry fails
  the staging with `unsafe path <name>`. The archive's
  `Contents/Resources/package.txt` must name this install's flavor.
  Executable entries get 0755.

- [ ] **Step 1: Write the failing tests:**
  - `testRemoveTreeStaysInside`: a tree under the updates folder with a
    link to a file outside it is removed and the outside file remains; a
    path outside the updates folder returns 0 and is untouched.
  - `testBundleIsStagedWhole`: after staging release `good`, every file of
    the archive is under `staged/Iron Sights.app` with its bytes, the two
    executables are executable, and `fakeVerify` was called once with that
    path.
  - `testRefusedSignatureLeavesTheInstall`: with `sVerifyRefuses` set, a
    forced run returns `PORT_UPDATE_FAILED`, message `the new app's
    signature was refused: test`; the installed app's files are byte for
    byte as before and `staged/` is gone.
  - `testStrayStagedFileIsCleared` (review focus 3): a file put in
    `staged/Iron Sights.app/Contents/` before the run is not there when
    `fakeVerify` is called.
  - `testBundleRefusals`: fixture releases `mac-outside` (an entry beside
    `Contents/`), `mac-saves` (`Contents/Resources/Data/Saves/x`),
    `mac-ini` (`Contents/Resources/midas.ini`) and `wrongflavor` each fail
    with the install untouched; `Contents/Resources/Data/shaders_base.txt`
    in `good` is accepted.
- [ ] **Step 2: Run** `bash scripts/port/test_update.sh`. Expected: fail.
- [ ] **Step 3: Implement** in `port_update_bundle.c`; `installPackage`
  hands a `BUNDLE` to `portUpdateBundleStage` in place of `unpack`. Add
  the file to `UPDATER_SRC` and to `test_update.sh`'s list: a
  `port_update_*.c` left out of `UPDATER_SRC` is compiled into builds
  with no updater.
- [ ] **Step 4: Run.** Expected: pass at every width offered.
- [ ] **Step 5: Commit.**

### Task 3: The swap, its undo, recovery, rollback and confirmation

**Files:**
- Modify: `port/src/port_update_bundle.c`, `port/src/port_update_bundle.h`
- Modify: `port/src/port_update.c` (`:446-490`, the install by kind),
  `port/src/port_update_swap.c` (`portUpdateRecover` `:387-424`,
  `rollBack`, `journalPlacedRunning` `:361-365`, `portUpdateConfirm`
  `:426-454`, `retryCleanup`), `port/src/port_update_files.h`
  (`struct PortUpdateState`), `port/src/port_update_swap.c:62-72` (the
  state's buffer)
- Test: `scripts/port/test_update_bundle.c`

**Interfaces:**
- Consumes: Task 2's two functions.
- Produces:

```c
/* Puts the app at STAGED where env->bundle is and keeps the old one at
 * <tagdir>previous. 1 when done and journalled; else 0, MSG, and the old app
 * at env->bundle. */
int portUpdateSwapBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                         const char *staged, const char *tagdir, const char *tag, long build,
                         char *msg, size_t msgsize);
/* Test switches: skip the exchange; die (return 0, undoing nothing) after step N;
 * have every move fail with this errno without trying. */
extern int portUpdateBundleNoExchange;
extern int portUpdateBundleDieAfter;
extern int portUpdateBundleFailWith;
```

- `struct PortUpdateState` gains `char no_swap[PORT_UPDATE_PATH];`,
  written as `no_swap=<path>` and kept across writes; the state's buffer
  grows to hold it.
- Behaviour, which the tests below pin:
  - The journal is written before each step, names the install's path and
    the kept app's path on lines of their own, and ends `installed`.
  - The exchange is tried first; any failure falls back to two renames.
    `EXDEV` from either is `the app is on another disk than its data`;
    any other refusal is `the system refused the swap: <strerror>` and
    sets `no_swap` to `env->bundle`. Both leave the old app in place.
  - `env->may_swap` answering 0 ends the run as `PORT_UPDATE_AVAILABLE`,
    message `build <N> waits for the next launch`, with `last_check` as
    it was before the run and nothing moved.
  - An unfinished bundle journal is undone by whichever copy starts next
    and can take the update lock; a copy that cannot take it does nothing.
    This lock applies to an unfinished journal of every kind.
  - A finished bundle journal is counted, confirmed and rolled back only
    by the copy whose `env->bundle` is the path it placed.
  - Confirmation removes the kept app with `portUpdateRemoveTree`. A
    rollback puts the kept app back at the install's path, removes the
    bad one, records `bad_build`, and returns 1 so the caller restarts.
  - After a successful install an earlier tag's folder is removed, unless
    a journal still names it.

- [ ] **Step 1: Write the failing tests** (each runs once with the
  exchange and once with `portUpdateBundleNoExchange`, where the system
  has an exchange):
  - `testBundleInstallAndConfirm`: build 200's files are at the install's
    path, the old app is at `previous`, nothing else is in the app's
    folder; after `portUpdateRecover` ("start 1 of build 200 after its
    install") and `portUpdateConfirm`, `previous` and the journal are
    gone and the player file is untouched.
  - `testBundleCrashPoints` (review focus 1): for each `DieAfter` from 1
    to the last step, the run fails, and the next `portUpdateRecover`
    says `undid an interrupted install of build 200` and leaves the old
    app whole at the install's path, no app at `previous`, no `staged/`.
  - `testBundleRollbackAfterThreeStarts`: the third `portUpdateRecover`
    returns 1, the old app is back, `bad_build` is 200, and a later run
    says `skipping the rolled-back build: 200`.
  - `testAnotherCopyLeavesTheJournal` (review focus 2): with a finished
    journal, an environment whose `bundle` is a second app neither counts
    a start nor confirms nor rolls back (three recovers change nothing).
  - `testRecoveryWaitsForTheLock` (review focus 2): with the lock held and
    an unfinished journal, `portUpdateRecover` returns 0 and moves
    nothing; released, it undoes.
  - `testRefusedSwapMarksTheCopy`: the app's folder made read-only fails
    with `the system refused the swap:`, sets `no_swap`, leaves the old
    app; the mark survives a later state write.
  - `testOtherDiskIsRefused` (review focus 5):
    `portUpdateBundleFailWith = EXDEV` gives `the app is on another disk than its data`, the old app
    in place, no mark.
  - `testNoSwapOutsideTheFrontEnd`: `may_swap` answering 0 gives
    `PORT_UPDATE_AVAILABLE`, the message above, the old `last_check`,
    nothing moved; the next run with it answering 1 installs.
  - `testEarlierTagIsSwept`: a `build-150.1-…/staged` left by a dead run
    is gone after build 200 installs and confirms.
- [ ] **Step 2: Run.** Expected: fail.
- [ ] **Step 3: Implement.** The journal's lines and the way an unfinished
  exchange is told from one that never happened are the builder's; the
  tests are the contract. `journalPlacedRunning` compares with
  `env->bundle` for a bundle journal.
- [ ] **Step 4: Run** `bash scripts/port/test_update.sh` on the Mac and in
  the aarch64 container (both widths there). Expected: pass; the
  container runs the two-rename path only and says so in its log.
- [ ] **Step 5: Commit.** FORK-095 records the lock on unfinished
  recovery as a change to every flavor.

### Task 4: The Mac's own functions

**Files:**
- Create: `port/src/port_macos_update.c`, `scripts/port/test_macos_update.c`
- Modify: `port/include/port_macos.h`, `CMakeLists.txt` (the option, the
  file's rule beside `:759-766`, the Security framework beside
  `:1306-1314`), `scripts/port/test_macos_host.sh`

**Interfaces:**
- Produces, in `port_macos.h`:

```c
/* The length of "<x>.app" for an executable at <x>.app/Contents/MacOS/<name>, else 0. */
size_t portMacBundlePath(char *out, size_t size);
/* 1 when the code at APP is sealed whole and meets the designated requirement of
 * the code at REFERENCE (NULL: this process); else 0 and a short REASON. */
int portMacCodeMeets(const char *app, const char *maybe_reference, char *reason, size_t reasonsize);
/* 1 when APP's folder and APP itself both take a rename by this user. Writes nothing. */
int portMacAppReplaceable(const char *app);
```

- `portMacCodeMeets` uses what the probe measured
  (`scripts/port/macos/update_probe.c:185-234`): the reference's
  designated requirement, then `SecStaticCodeCheckValidityWithErrors` with
  `kSecCSCheckAllArchitectures | kSecCSCheckNestedCode |
  kSecCSStrictValidate`. Its reason names the status (`-67054`, `-67014`,
  `-67050` were the measured refusals).
- `option(GE_MAC_UPDATER "The in-game updater on macOS (off until
  UPD-008)" OFF)`. The file is compiled, and Security linked, only for a
  macOS video build with it on: never tvOS, headless or `GE_COMPARE`.

- [ ] **Step 1: Write the failing test** `test_macos_update.c`, run by
  `test_macos_host.sh` on a Mac only. It makes small ad hoc apps in a
  folder with a space (`codesign --force --sign -`) and checks:
  - a copy of an app meets that app's requirement (1);
  - the copy with a resource changed, with a file added inside
    `Contents/`, and with a file added beside `Contents/`, each give 0;
  - a different ad hoc app gives 0;
  - `portMacAppReplaceable` is 1 in a writable folder, 0 when the folder
    is read-only, 0 when the app itself is read-only, and no file appears
    in either.
- [ ] **Step 2: Run** `bash scripts/port/test_macos_host.sh`. Expected:
  fail to compile (no such functions).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run** it again; then configure and build
  `build/mac/updater` (the video tree's line from
  [the guide](macos.md) with `-DGE_MAC_UPDATER=ON -DGE_UPDATE_TEST=ON`).
  Expected: pass; the tree compiles with `-Werror`. It will not link the
  updater into a working game until Task 5; say so in the report if the
  build stops there.
- [ ] **Step 5: Commit.**

### Task 5: Wiring the updater into the Mac game

**Files:**
- Modify: `CMakeLists.txt:980-1008` (the `GE_UPDATER` block),
  `port/src/port_update_startup.c` (`findExecutable` `:70-97`,
  `portUpdateAppEnv` `:117-146`, `portUpdateAppRestart` `:148-190`),
  `port/src/port_update_ui.c` (`canInstall` `:132-145`, the run's
  environment `:178-182`), `port/src/port_update.c:447`
- Modify: `scripts/port/macos_build.py`, `scripts/port/package_macos.py`
  (`refuse_unshippable_tree` `:127-162`, `:341`),
  `scripts/port/package_macos_checks.py` (`sums_problems`),
  `scripts/port/macos_platform_cases.py:45-49`, `:407-412`, `:448-461`
- Create: `scripts/port/test_package_macos_updater.py`

**Interfaces:**
- Consumes: Task 1's environment members, Task 4's three functions.
- Produces: `macos_build.py --define NAME=VALUE` (repeatable), added to
  the configure line and recorded in `macos-build.json`.
- The block's condition becomes: not Emscripten, not Xbox, not
  `GE_COMPARE`, and either not Apple or (macOS with `GE_MAC_UPDATER`).
- On a Mac: the executable is found with `portMacExecutablePath`;
  `env->bundle` is `portMacBundlePath`'s answer; `$APPIMAGE` is not read;
  `env->verify` is a wrapper that calls `portMacCodeMeets(app, NULL, …)`
  and notes `signature check: <ms> ms`; the restart runs the executable
  at its own path with the original arguments.
- `canInstall` for a bundle: eligible, `portMacAppReplaceable(bundle)`,
  and `no_swap` not naming this bundle. It makes no `.update-write-test`;
  nor does `port_update.c:447` for the kind.
- The run's `may_swap` is the page's `inFrontEnd`.

- [ ] **Step 1: Write the failing tests** in
  `test_package_macos_updater.py`:
  - a tree whose cache says `GE_MAC_UPDATER=ON` is refused: `… is a build
    with the in-game updater (GE_MAC_UPDATER=ON): it is not shipped
    before UPD-008`;
  - `GE_UPDATE_TEST=ON` is refused: `… is an updater test build
    (GE_UPDATE_TEST=ON): it is never shipped`;
  - `macos_build.py`'s configure line carries each `--define`;
  - a renamed image given to `sums_problems`, and the failure at
    `package_macos.py:341`, each end in a message, not a traceback
    (carried from UPD-005's review);
  - a bundle whose `package.txt` names another flavor is a
    `bundle_problems` finding (carried from UPD-005's review).
- [ ] **Step 2: Run it.** Expected: fail.
- [ ] **Step 3: Implement** the tools, then the C wiring. Name the new
  test file in `.github/workflows/windows-release.yml` beside
  `test_package_macos_archive.py`.
- [ ] **Step 4: Build and check.**
  - `build/mac/updater` builds and links.
  - A default tree is unchanged: `nm build/mac/video/IronSights | grep -c
    portUpdate` prints 0.
  - `python3 scripts/port/macos_platform.py check` passes on both: case
    (g) expects no `ge: update:` line from a default tree, and from an
    updater tree exactly one, ending `this copy cannot update itself`,
    with nothing fetched.
  - `bash scripts/port/test_update.sh`, `python3
    scripts/port/settings_placement.py`, `settings_reset.py` and
    `ra_fairplay.py` pass (no setting is added).
- [ ] **Step 5: Commit.**

### Task 6: The Mac's end-to-end run

**Files:**
- Create: `scripts/port/update_e2e_macos.py`,
  `scripts/port/test_update_e2e_macos.py`
- Modify: `scripts/port/macos.md` (how to run it)

**Interfaces:**
- Consumes: `update_e2e.serve`; `package_macos.make_bundle(build, output,
  maybe_identity)`, `resolve_identity(wanted, listing, development=True)`,
  `make_update_archive(app, output)`, `sums_text(paths)`; Task 5's
  `--define`.
- Produces: `python3 scripts/port/update_e2e_macos.py --build
  build/mac/update-test --rom "$GE_ROM" --work build/mac/update-e2e
  [--case NAME] [--visible] [--keep]`, exit 0 when every check passes,
  printing one line a check.

- [ ] **Step 1: Measure the identity first**, before any tool is written:
  sign two small apps with the Apple Development identity and run
  `codesign --verify -R` with the first's designated requirement on the
  second. Record the answer in FORK-095. If the second does not meet it,
  stop and report: the run needs another way to sign.
- [ ] **Step 2: Write the failing unit tests** for the tool's pure parts
  (the layout it makes, the environment it sets, its verdicts from a
  log): hidden, own `HOME`, `GE_DATA_ROOT` in a folder with a space,
  never `open`, never a path under an Applications folder.
- [ ] **Step 3: Build the test tree** (about 10 minutes, a release build;
  export `SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"` first):
  `python3 scripts/port/macos_build.py --work build/mac/deps --output
  build/mac/update-test --define GE_MAC_UPDATER=ON --define
  GE_UPDATE_TEST=ON`.
- [ ] **Step 4: Implement the tool.** It makes app A and app B from the
  tree with the packager's own functions, both development-signed; B has
  `Contents/Resources/new-only.txt`, added before signing. It serves B's
  archive, sums and a build info for build 200, and runs A as build 100.
  Cases and what each must show:
  - `automatic`: the log has `signature check:`, `restarting into the
    installed build`, `start 1 of build 200 after its install` and the
    confirmation; `new-only.txt` is in the app at its path; `previous`
    and `staged` are gone; the app's folder holds the app alone; the
    player file is untouched; `codesign --verify --deep --strict` passes
    on the app.
  - `notify`: the build is found, nothing is moved.
  - `rollback`: after `automatic`'s install, three starts that end before
    the legal screen (`GE_FRAMES=1`); the third puts A back, the log has
    `rolled back build 200`, and a fourth start skips build 200.
  - `refused`: B re-signed ad hoc; the log has `the new app's signature
    was refused:`; A is byte for byte as it was.
  - `changed`: B with one resource altered after signing; refused the
    same way.
  - `read-only`: A's folder without write permission; the log has no
    install, and the state names no `no_swap` (the rule answered first).
- [ ] **Step 5: Run every case.** Expected: all pass. Record the count of
  checks and the signature check's time in FORK-095. A failure of the
  restart or the Dock is a finding to report, not to work around.
- [ ] **Step 6: Commit.** The tool is in no workflow: it needs an
  identity and the ROM. `test_update_e2e_macos.py` is named in the
  workflow beside `test_update_cycle.py`.

### Task 7: Close the milestone

**Files:**
- Modify: `scripts/port/self_update_plan.md` (the status row, the
  corrections above), `fork_changes/FORK-095.md`, `scripts/port/macos.md`

- [ ] **Step 1: The checks for any Mac change**, each with its result in
  FORK-095: the 64-bit gate's lines in the aarch64 container; `python3
  scripts/port/lp64_casts.py check`; `python3
  scripts/port/lp64_overlays.py check --no-defects`; `bash
  scripts/port/macos_harnesses.sh`; the platform check on `build/mac/video`
  and `build/mac/headless`; `python3 scripts/port/package_macos.py` and
  its `check` on a default release tree, showing a package with no
  updater in it; the crash cases (`test_sentry_macos.py`); `python3
  scripts/port/late_load_audit.py` on one stage with the updater tree
  against the default tree.
- [ ] **Step 2: With the owner's leave, one visible run** of `automatic
  --visible`: what the window and the Dock do across the restart. Without
  leave, record it as not seen.
- [ ] **Step 3: Write the record.** The status row for UPD-006: Done, what
  ran and its counts, what was not measured (the exchange and the swap in
  an Applications folder; a standard account; another macOS version; a
  Developer ID build's own requirement), and what UPD-007 takes. The
  design's corrections. `macos.md`'s "Not in this build" stays true: the
  option is off.
- [ ] **Step 4: Clean up.** Remove `build/mac/update-e2e` and
  `build/mac/update-test`; keep `build/mac/updater` only if UPD-007 starts
  next.
- [ ] **Step 5: Commit and push;** report CI from the newest run.
