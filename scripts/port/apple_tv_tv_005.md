# TV-005 The Builder's Guide and CI Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [x]`) syntax for tracking.

**Status:** Drafted on 2026-12-11 from read-only measurements at `main`
d52bf4d8; its three [decisions](#decisions-for-the-owner) accepted by
the owner as recommended the same day; executed natively. **Done
(2026-12-11):** Tasks 1 to 6 on `main` f19e3da5..d5ac18c4, CI green at
d5ac18c4. One step ran otherwise than planned: Task 3's red dispatch
could not reach a package job, which runs only for `main`; the scanner's
failure is shown by its tests and Task 1's zipped-ROM check (FORK-123,
"TV-005 Task 3" and "TV-005 Task 6").

**Goal:** A builder who has only this repository, a Mac with Xcode and
an Apple TV builds, installs and updates the game from a guide alone;
CI builds the simulator app on every push and runs the checks that need
no ROM there; and a check fails any package that carries a ROM (the
parent plan's verifications 6 and 7).

**Architecture:** A new `scripts/port/rom_leak.py` owns what a ROM looks
like (its size, the three regions' SHA-1s) and scans a folder or a
package, opening the formats the workflow ships (zip, tar, disk image,
AppImage) and refusing one it cannot open. `tvos_build.py` takes its ROM
test from it. CI's macOS job builds the simulator app, runs the
no-ROM stop in a booted simulator if the runner has a tvOS runtime, and
every job that keeps a player package scans it before the upload.
`scripts/port/tvos.md` is the guide; a second checkout, worked by an
agent given only that file, proves it.

**Tech Stack:** Python 3 standard library, `hdiutil`, `unsquashfs`
(squashfs-tools, already in the Linux release image), `xcrun simctl`,
GitHub Actions; the tvOS tools from TV-001 to TV-004.

**Spec:** [apple_tv_plan.md](apple_tv_plan.md): "Goals", "Constraints",
"Design" (Build, Signing and installing), verifications 6 and 7,
milestone TV-005, its accepted decisions (1: self-build only; 4: the ROM
copied into the app on the builder's Mac) and "Needed from the owner".
Read it first, then [TV-004's plan](apple_tv_tv_004.md) ("Landing", the
task check), `tvos_build.py`'s docstring (every command the guide
explains), [the macOS guide](macos.md) (the guide's model),
`CONTRIBUTING.md` (no ROM-derived data in Git or in a package) and
[the 64-bit rules](native_64bit_rules.md): "macOS trees and checks".

## What was measured for this plan (2026-12-11, `main` at d52bf4d8)

Read-only, on the owner's Mac (macOS 27.2, Xcode 27.2) and from CI's
logs; nothing was dispatched, built for this plan or installed.

1. **CI's macOS job** (`macos-arm64-tests` in
   `.github/workflows/windows-release.yml`, `runs-on: macos-26`): Xcode
   26.6 (17F113) with the tvOS 26.5 and tvOS Simulator 26.5 SDKs (run
   48727018418). It builds the four tvOS trees (headless and video, for
   both SDKs; SDL2 for tvOS cached) and runs `test_tvos_cmake.py`, the
   eight `test_tvos_*.py` host tests and `test_tvos_store.sh` and
   `test_tvos_http.sh` on the host. It makes no app and boots no
   simulator. Whether the image has a tvOS simulator runtime is not in
   its logs (the identification step lists SDKs, not runtimes).
2. **When CI runs:** on a push to `main`, a pull request, or a dispatch.
   `publish` runs only for `main` outside pull requests, and needs
   `tests`, `windows`, `sentry-smoke`, `windows-x64`, `sentry-smoke-x64`,
   `linux`, `linux-x86_64` and `macos-arm64-tests`; a dispatch on another
   branch runs everything but `publish`.
3. **The packages CI keeps:** `windows-player-package` and
   `windows-x64-player-package` (`dist/*`, zips), `linux-player-package`
   and `linux-x86_64-player-package` (`.tar.gz`, `.AppImage`, `.zip`),
   `macos-arm64-package-unsigned` (the `.dmg`) and, on `main`,
   `macos-arm64-player-package` (signed). The others are diagnostics,
   Sentry runtimes and a dSYM. Nothing checks any of them for a ROM.
   The Linux image has `squashfs-tools`; the AppImage is a runtime
   followed by a squashfs payload (`package_linux.py`).
4. **The ROM test that exists:** `tvos_build.py` has `ROM_BYTES` (12 MiB),
   `ROM_SHA1_FILES` (`ge007.u.sha1`, `.e`, `.j` at the root),
   `rom_hashes`, `refuse_rom` (an app with a ROM-sized file or a ROM's
   SHA-1) and `rom_sized_files` (what a run leaves in the simulator).
   `tvos_build.py` is 625 lines, three under the limit.
5. **The guide's material:** there is no `tvos.md`. The commands are in
   `tvos_build.py`'s docstring and FORK-123; `macos.md` (1,043 lines) is
   the platform guide's model. The ROM-free checks the game has:
   `macos_no_rom.sh` (exit 3 and `ge: romdata: NO ROM` with no ROM),
   which no tvOS run uses.

## What TV-005 owns, and what it leaves

It owns verifications 6 and 7, the guide and CI's tvOS steps, and the
hand-over: the parent plan is done when TV-005 is. It does not reopen
TV-004's device findings; the two left to see at the television (two
controllers at once, a fresh install's icon stage silent until the
title) stay in "Needed from the owner" for the owner's next session.

## Landing

Every task commits on `main` from the checkout. No task touches a
strict-tier file; if one must, it goes on `tvos/strict` in `W` as
TV-004's "Landing", and Task 6 hands the branch to the laptop.

## Global Constraints

- **No ROM leaves the builder's Mac but for the builder's own Apple TV.**
  `app` refuses a ROM; `install` and the device runs stage it under
  `build/tvos/stage/` and delete the copy after; CI has no ROM.
- **The owner's copy is left alone by automated runs:** they use
  `io.github.prizz.iron-sights.check`, uninstalled after each run.
- **No secret is read.** Identity names, SHA-1s and a profile's name,
  platforms, app identifier, expiry, device list and entitlements only.
  The guide names no team, account or device of the owner's.
- **Deadlines.** Every `devicectl`, `simctl`, `hdiutil`, `xcodebuild`
  and `codesign` call has a timeout and fails naming what it waited for.
- **Every commit updates FORK-123.** No `WHATS_NEW.md` line (no build is
  shipped for tvOS, and a scan players never see). Commits touching
  `src/`, `port/` or `include/` end with `Changelog: none`; messages end
  with `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Never
  `--no-verify`. Direct to `main`.
- **CI changes are dispatched before they land:** a workflow edit is
  pushed to a branch and run with `gh workflow run --ref BRANCH` (never
  on `main`, whose dispatch publishes), and lands only once that run is
  green. The branch is deleted after.
- Python uses the standard library only; files stay under 628 lines.

### Task check

Every task ends by running what exists of this and recording the results
in FORK-123.

```bash
# 1. TV-004's task check (about 40 minutes; in the checkout).
# 2. The tests this plan adds or extends.
python3 scripts/port/test_rom_leak.py
python3 scripts/port/test_tvos_build.py
python3 scripts/port/test_tvos_no_rom.py
# 3. The simulator app without a ROM (from Task 2).
python3 scripts/port/tvos_build.py app --sdk appletvsimulator
python3 scripts/port/tvos_no_rom.py build/tvos/headless/IronSights build/tvos/app/IronSights.app
# 4. Every package a local build makes, scanned.
python3 scripts/port/rom_leak.py scan build/tvos/app build/tvos/app-device build/tvos/app-check
```

Expected: step 1 as in TV-004; step 2 every test passes; step 3 prints
`OK: stopped without a ROM` for both and leaves no app in the
simulator; step 4 prints `OK: no ROM in N files` and exits 0.

## Review Focus

1. **A package the scan cannot open.** A new format (a `.7z`, a Flatpak,
   a nested archive) passing because the scanner saw only its outer
   bytes. Expected: a file whose name says archive and that the scanner
   cannot open fails the scan naming it; `test_rom_leak.py`'s
   `unknown_archive_fails` and `zip_inside_tar_is_opened` pin it.
2. **A ROM renamed or byte-swapped.** A `.n64` or `.v64` dump of the same
   game has the ROM's size but another SHA-1. Expected: the size alone
   fails it; `rom_sized_file_fails_whatever_its_name` pins it.
3. **The scan run on the wrong folder.** A step that scans an empty or
   missing path passes having checked nothing. Expected: a missing path
   fails, and a scan of no files fails; `missing_path_fails` and
   `empty_scan_fails` pin it.
4. **A simulator left booted or an app left installed on the runner or
   the Mac.** Expected: `tvos_no_rom.py` shuts down a simulator it
   booted and uninstalls its app after a failure too;
   `test_tvos_no_rom.py`'s `app_uninstalled_after_failed_launch` pins it.
5. **A guide step that only works on the owner's Mac.** A path, a
   paired device or a profile the owner already has, which a second
   builder lacks. Expected: Task 5's second checkout starts from a
   fresh clone and the guide alone, and every gap it meets is fixed in
   the guide.

---

### Task 1: The ROM-leak scanner

**Files:**
- Create: `scripts/port/rom_leak.py`, `scripts/port/test_rom_leak.py`
- Modify: `scripts/port/tvos_build.py` (`ROM_BYTES`, `ROM_SHA1_FILES`,
  `rom_hashes`, `refuse_rom`'s test and `rom_sized_files` move to
  `rom_leak.py` and are imported), `scripts/port/test_tvos_build.py`,
  `.github/workflows/windows-release.yml` (the test runs with the other
  host tests), `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `rom_leak.ROM_BYTES: int` (12 MiB); `rom_leak.rom_hashes()
  -> set[str]`; `rom_leak.is_rom(data_size: int, sha1: str, hashes:
  set) -> bool`; `rom_leak.scan(paths: list[Path], hashes: set = None)
  -> ScanResult` with `.files: int`, `.leaks: list[str]` (each a path
  inside the package, `outer.zip!inner/file`) and `.unopened:
  list[str]`; CLI `python3 scripts/port/rom_leak.py scan PATH...`,
  printing `OK: no ROM in N files` and exiting 0, else each leak or
  unopened package and exiting 1.
- Opens: folders (an `.app` is one), `.zip`, `.tar`, `.tar.gz`, `.tgz`,
  `.dmg` (`hdiutil attach -readonly -nobrowse -mountrandom` to a
  temporary folder, detached after, macOS only), `.AppImage`
  (`unsquashfs -o OFFSET -d TMP` at the first `hsqs` magic after the
  ELF runtime, where `unsquashfs` exists), recursively. A file inside
  is hashed by streaming; ROM-sized files are hashed, others only sized.

- [x] **Step 1: Write the failing tests** in `test_rom_leak.py`, each
  with a fake hash set (`{sha1(b"fake rom")}`) and files built in a
  temporary folder: `rom_sized_file_fails_whatever_its_name`
  (`x.bin` of `ROM_BYTES` zeros: one leak), `rom_hash_fails_at_any_size`
  (`b"fake rom"` in `Data/a.z64`: one leak), `clean_folder_passes`
  (`files == 3`, no leak), `zip_is_opened` (the fake ROM inside a zip:
  leak named `pkg.zip!Data/a.z64`), `zip_inside_tar_is_opened`,
  `tar_gz_is_opened`, `unknown_archive_fails` (`pkg.7z` in `unopened`,
  exit 1), `missing_path_fails`, `empty_scan_fails`, and
  `dmg_is_opened` (skipped off macOS; an image made with `hdiutil create
  -srcfolder`), `appimage_payload_is_opened` (skipped without
  `mksquashfs` and `unsquashfs`; an ELF-headed stub followed by a
  squashfs holding the fake ROM).
- [x] **Step 2:** Run `python3 scripts/port/test_rom_leak.py`. Expected:
  every test fails with `No module named 'rom_leak'`.
- [x] **Step 3:** Write `rom_leak.py`; move the ROM facts out of
  `tvos_build.py` (its `refuse_rom` becomes a call to `scan` on the
  bundle with no unopened package allowed), keeping `test_tvos_build.py`
  passing unchanged but for its import.
- [x] **Step 4:** Run both test files. Expected: all pass (the
  AppImage test skipped on the Mac unless squashfs-tools is installed:
  say so in FORK-123).
- [x] **Step 5:** `python3 scripts/port/rom_leak.py scan build/tvos/app
  build/mac/dist` on the Mac. Expected: `OK: no ROM in N files`. Then
  with a copy of the ROM in a scratch folder (deleted after): exit 1
  naming it.
- [x] **Step 6:** Task check step 2; FORK-123; commit; push.

### Task 2: The simulator app without a ROM

**Files:**
- Create: `scripts/port/tvos_no_rom.py`, `scripts/port/test_tvos_no_rom.py`
- Modify: `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: `tvos_sim` (booting, `spawn`, shutting down one it booted),
  `tvos_sim_testkit.FakeSimulator`.
- Produces: `python3 scripts/port/tvos_no_rom.py HEADLESS [APP]`: the
  headless executable spawned in the simulator in an empty root with
  `GE_ROM` unset, `GE_NOINPUT=1` and `GE_NOMSGBOX=1`, which must exit 3
  having logged `ge: romdata: NO ROM` (as `macos_no_rom.sh`); with APP,
  the app installed in the simulator, launched with the same
  variables through `simctl launch --console`, held to the same, and
  uninstalled after, a failure too. Prints `OK: stopped without a ROM`
  for each. Each `simctl` call has a deadline (60 s; 120 s for a boot).

- [x] **Step 1: Write the failing tests** with `FakeSimulator`:
  `headless_stops_by_name` (a stand-in exiting 3 with the line: OK),
  `crash_is_a_failure` (exit 139: fails naming the signal),
  `wrong_message_is_a_failure`, `rom_variable_never_passed` (no
  `SIMCTL_CHILD_GE_ROM` in any recorded spawn), and
  `app_uninstalled_after_failed_launch` (the fake's `launch` failing;
  the recorded calls end with `uninstall`).
- [x] **Step 2:** Run them. Expected: they fail for want of the module.
- [x] **Step 3:** Write `tvos_no_rom.py` (extend the fake `xcrun` in
  `tvos_sim_testkit.py` with `install`, `launch` and `uninstall` if it
  needs them, keeping its existing users passing).
- [x] **Step 4:** Run the tests, then the real thing:
  `python3 scripts/port/tvos_no_rom.py build/tvos/headless/IronSights
  build/tvos/app/IronSights.app`. Expected: two `OK` lines; `xcrun simctl
  list devices` shows the simulator as it was before.
- [x] **Step 5:** Task check steps 2 and 3; FORK-123; commit; push.

### Task 3: CI builds the app and scans every package

**Files:**
- Modify: `.github/workflows/windows-release.yml`,
  `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: `rom_leak.py scan` (Task 1), `tvos_no_rom.py` (Task 2).

- [x] **Step 1: Measure the runner.** On a branch `tv005-probe`, add a
  step to `macos-arm64-tests` printing `xcrun simctl list runtimes` and
  `xcrun simctl list devicetypes | grep -i tv`; dispatch the workflow on
  it. Record the runtimes in FORK-123.
- [x] **Step 2:** In `macos-arm64-tests`, after the tvOS video trees:
  `tvos_build.py app --sdk appletvsimulator`, then
  `rom_leak.py scan build/tvos/app`; and, if step 1 found a tvOS
  runtime (decision 1), `tvos_no_rom.py build/tvos/headless/IronSights
  build/tvos/app/IronSights.app` with `timeout-minutes: 10`. No
  artifact is uploaded for tvOS (decision 1 of the parent plan).
- [x] **Step 3:** Before each `upload-artifact` of a player package
  (decision 2), a step `python3 scripts/port/rom_leak.py scan` over the
  same paths: the two Windows jobs, the two Linux jobs (inside their
  container, where `unsquashfs` is), both macOS packages.
- [x] **Step 4:** Add `test_rom_leak.py` and `test_tvos_no_rom.py` to the
  host tests' list beside `test_tvos_menu_rows.py`.
- [x] **Step 5:** Push the branch and dispatch. Expected: every job
  green, each scan printing `OK: no ROM in N files` with N above zero,
  the simulator step's two `OK` lines (or its absence recorded, per step
  1). Then a deliberate red: one dispatch with a test step that writes
  a 12 MiB file into the Windows `dist/` before the scan. Expected: that
  job fails naming the file. Drop that commit.
- [x] **Step 6:** Land on `main` as one commit cherry-picked without the
  probe and the red step (no force-push anywhere); FORK-123; delete the
  branch; CI on `main` green.

### Task 4: The builder's guide

**Files:**
- Create: `scripts/port/tvos.md`
- Modify: `tvos_build.py`'s docstring (points at the guide), `README.md`
  (where it lists the platforms' guides), `scripts/port/macos.md` ("What
  it lacks so far", if it names the Apple TV), `fork_changes/FORK-123.md`

The guide follows `macos.md`'s order and voice, about 250 to 400
lines, and says only what a check has run:

1. **What you need:** a Mac on Apple silicon with Xcode (the version the
   checks used, and the oldest tvOS, 17), an Apple account in Xcode with
   a developer team (the profile is made with it; how long a profile
   lasts), an Apple TV in Developer Mode, paired with the Mac in Xcode on
   the same network, your own ROM (the US, European or Japanese release
   `ge007.*.sha1` names), a controller or the Siri Remote.
2. **Build:** SDL2 (`sdl` for both SDKs), the device video tree, the
   profile (`profile --device UDID`; finding the UDID with `devicectl
   list devices`), the app (`app --sdk appletvos`), with times.
3. **Install and update:** `install --rom ROM --device UDID`; installing
   again keeps the saves; never uninstall the app from the Home screen
   unless you mean to lose them (uninstalling deletes them); renewing an
   expired profile.
4. **Where the data is:** the root in `Library/Caches/Iron Sights`, the
   saves and settings in the system's preferences (why: tvOS empties
   caches), what survives an update, a purge and an uninstall.
5. **Playing:** the remote's layout and the controller's, Menu and the
   Home screen, what is hidden on tvOS and why, `low_res` 1080.
6. **The simulator and the checks:** `run`, `check-storage`, the
   mission smoke, the device runs on the check copy, the task check.
7. **The ROM:** where it goes and where it never does; `rom_leak.py`.
8. **What it lacks so far.**

- [x] **Step 1:** Write the guide from the docstring, FORK-123 and the
  plans' measurements; each command as it is run, each time measured.
- [x] **Step 2:** `python3 scripts/port/fork_inventory.py` (its links)
  and `bun scripts/bright-builds-check.ts all`. Expected: both pass.
- [x] **Step 3:** FORK-123; commit; push.

### Task 5: A second checkout from the guide alone

**Files:**
- Modify: `scripts/port/tvos.md` (each gap found), `fork_changes/FORK-123.md`

- [x] **Step 1:** A fresh clone of `origin/main` in the scratchpad.
  A fresh agent, given only the clone, the ROM's path, the Apple TV's
  UDID and `tvos.md`, and told to use nothing else (no FORK-123, no
  plan, no existing `build/`), builds and installs as the guide says
  (decision 3), reporting every step it had to guess or that failed.
- [x] **Step 2:** Each gap fixed in the guide in the checkout; the agent
  redoes the steps it touched in the clone. Expected: a run with no gap.
- [x] **Step 3:** The clone and its trees deleted; the Apple TV shows the
  owner's copy installed (`devicectl device info apps`) and no check
  copy. FORK-123; commit; push.

### Task 6: The close and the hand-over

**Files:**
- Modify: `scripts/port/apple_tv_plan.md` (the TV-005 row, the plan's
  status), `fork_changes/FORK-123.md`, this plan

- [x] **Step 1:** The full task check. Verification 7: `compare_win32.py
  commits` over TV-005's first and last commit (they touch no game
  code: exit 0), macOS's whole check (`macos.md`'s "Build and check"),
  the Linux 64-bit gate, CI on `main` green. Verification 6: Task 1's
  tests, Task 3's red and green dispatches, `app`'s refusal.
- [x] **Step 2:** If `tvos/strict` has commits: the laptop's list, as
  TV-004's.
- [x] **Step 3:** The TV-005 row says Done with the evidence; the plan's
  status line says the Apple TV plan is done, with what is left for the
  owner's next session at the television.

## What this plan does not do

- Give the app to anyone, upload a tvOS build as an artifact, or sign in
  CI (decision 1 of the parent plan: self-build only).
- Run the game with a ROM in CI.
- Scan the browser build's Pages artifact (no ROM-derived data reaches
  it by design; `web-pages.yml` is another workflow), or old releases.
- Change any game code.

## Decisions for the owner

Accepted by the owner on 2026-12-11: all three as recommended.

1. **The simulator in CI.** *Recommended:* CI's macOS job builds the
   simulator app on every push, and, if the runner has a tvOS runtime
   (Task 3 step 1), boots a simulator and runs the no-ROM stop of the
   headless game and the app (about 2 to 4 minutes more a run); without
   a runtime, the app is built only and the guide says so.
   *Alternatives:* build the app only, never a simulator; or install a
   runtime on the runner (`xcodebuild -downloadPlatform tvOS`, about
   4 GB a run, not cached).
2. **What the ROM check covers.** *Recommended:* every player package
   the workflow keeps (Windows, Linux, macOS) and the tvOS app it
   builds, each scanned in its own job before the upload, so a leak
   fails that job and holds back `publish`, which needs them all.
   *Alternatives:* the tvOS app only (the parent plan's letter); or one
   job at the end that downloads every artifact and scans them (one
   place, but a leak is found after the upload).
3. **The second checkout's install.** *Recommended:* the guide's own
   `install`, putting the clone's build of the same `main` over the
   owner's copy, whose saves stay (TV-004 Task 2 showed it), so the path
   a builder takes is the one proven. *Alternatives:* the check copy
   through `device-run`, which never touches the owner's copy but
   proves `install` only through TV-004's runs; or no device at all,
   the clone stopping at the signed app.
