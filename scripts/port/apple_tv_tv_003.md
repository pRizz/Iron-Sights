# TV-003 Player Data, Input and What tvOS Lacks Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Status:** Drafted on 2026-12-09 from measurements and a reading of the
code on `main` at a33c07e; accepted by the owner on 2026-12-09, all four
[decisions](#decisions-for-the-owner) as recommended. Task 1 (the root on
tvOS), Task 2 (the ROM in the app), Task 3 (the store) and Task 4 (the
storage check) are done; Task 5 is next. *Since then:* Tasks 5 to 9 and
Task 10's steps 1 and 2 are done, and the laptop landed `tvos/strict` on
`main` (2026-12-09, the commit "TV-003 Task 10: the laptop's gallery,
tvos/strict lands on main"), and Task 10 step 3, the Mac's check on
`main` at 7409699, passed the same day: TV-003 is done.

**Goal:** On tvOS the game finds the builder's ROM in its own app, keeps
campaign saves and settings where a cache purge cannot reach them, works on
every screen with the Siri Remote alone and with a controller, renders its
weapon icons, downloads its packs, and shows no row or button tvOS cannot
honour; checked in the simulator (the parent plan's verification 4 and 5).

**Architecture:** On a device the game today has nowhere to write: with no
`GE_DATA_ROOT` its root is the app bundle, which is read-only, and only
`Library/Caches` and `tmp` are writable there. So the root moves to
`Library/Caches/Iron Sights/`, which tvOS may purge, and a small store
mirrors the files that must survive (saves, settings, profiles, layouts,
records: about 7 KB measured) into the system's preferences, restoring them
at start and pushing changes from a background scan, so no file call in
the game changes. The ROM rides in a copy of the app made in a scratch
folder for the install and removed after it. The remote becomes a layout
of its own (Play/Pause is Start, Menu is back), Menu reaches the Home
screen from the top screen only, and rows tvOS cannot honour are compiled
out behind one CMake definition, `GE_TVOS`. Four strict-tier edits (icons
in process, the download transport's choice, About's links, the credits'
prompt) go on `tvos/strict` and land through the laptop.

**Tech Stack:** C, C++ and Objective-C (Apple clang 21, Xcode 27.2, the
tvOS 27.2 SDK and simulator), SDL2 2.32.10 with the scene patch,
Foundation (`NSUserDefaults`, `NSURLSession`), CMake with Ninja, Python 3
standard library, `xcrun simctl`.

**Spec:** [apple_tv_plan.md](apple_tv_plan.md): "Constraints" (Storage),
"Approaches" (The ROM; Saves and settings), "Design" (The app's life,
Input, Player data, What needs a second process, or AppKit), verification
items 4, 5 and 6, milestone TV-003 and its accepted decisions (4: the ROM
copied into the app on the builder's Mac; 5: saves and settings in the
system's preferences; 6: crash reporting off and hidden). Read it first,
then [TV-002's plan](apple_tv_tv_002.md) ("Landing: the strict branch",
its task check, Tasks 3, 5 and 7, whose `port_tvos.m`, `tvos_sim.py` and
`tvos_build.py` this plan extends), `AGENTS.md` ("Input idioms", "Iron
Sights settings", "Load before play") and
[the 64-bit rules](native_64bit_rules.md): "macOS trees and checks".

## What was measured for this plan (2026-12-09, `main` at a33c07e)

On the owner's Mac (macOS 27.2, Xcode 27.2, the Apple TV 4K (4th
generation) simulator on tvOS 27.2, booted and shut down by `tvos_build.py
run`). One run of the app; the rest is a reading of the code and of the
tvOS SDL2 source (`build/tvos/deps/appletvos-source`), marked *read*.

- **What a run writes.** `tvos_build.py run` (90 s, to the title stage,
  with a `GE_DATA_ROOT` on the Mac) left `midas.ini` 2,796 bytes,
  `Data/Saves/eeprom.bin` 512 bytes, `Data/shaders.txt` 234 bytes and an
  empty `Data/Devices/`. Its console: `crash reporting preference=ON
  active=0`, `icons: no worker on tvOS`, `icons: background preparation
  failed; weapon names stay`.
- **The root on a device** (*read*). `portInitRootDir`
  (`port/src/main.c:814-909`) has no tvOS branch. Without `GE_DATA_ROOT`
  it takes the executable's folder; `portMacBundledRoot` wants
  `X.app/Contents/MacOS/X`, which a tvOS app's flat bundle is not, so the
  root is `IronSights.app/`. On a device that folder is read-only: saves
  would be memory-only (`libultra_shim.c:1687`) and the settings box would
  warn (`video.c:5195-5225`). The simulator works only because `run` gives
  a folder on the Mac. The four default files the bundle carries
  (`gamecontrollerdb.txt`, `gamecontrollerdefault.txt`,
  `Data/shaders_base.txt`, `midas_ini_help.txt`) are copied to the root on
  macOS only (`main.c:905-907`).
- **Where a tvOS app may write.** Apple's tvOS guidance, as cited, keeps
  `NSUserDefaults` to 500 KB; one report has the system warn at 512 KB and
  end the app at 1 MB. On a device only `Library/Caches` (purgeable) and
  `tmp` are writable; `Documents` and `Application Support` refuse writes,
  while the simulator allows all of them (a developer's report on an Apple
  TV 4K, tvOS 26.5). SDL's `SDL_GetPrefPath` on tvOS is under
  `Library/Caches` and logs that tvOS has no persistent local storage.
  The storage limits are checked on the device in TV-004.
- **What must survive** (*read*, sizes from the run above and the code's
  limits): `Data/Saves/eeprom.bin` (exactly 512 bytes),
  `Data/Saves/{missionstats,headshots,reinforcementrecords}.ini`,
  `Data/Saves/whats_new_seen.txt`, `midas.ini`, `gamecontrolleruser.txt`
  (at most 32 layouts), `Data/Devices/*.gedevice`,
  `Data/Profiles/*.geprofile` (at most 32, each under 2,048 bytes) and
  `*.gestats`, `Data/MatchSettings/*.gemp` (at most 50),
  `Data/WeaponSets/*.gewset` (at most 50). About 7 KB in a typical root.
  No controller pak (`libultra_shim.c:1532`). Everything else under the
  root can be rebuilt or downloaded again: the shader list, HD textures
  (143 MB on the owner's Mac), the Enhanced font pack, crash output.
- **How they are written** (*read*). All by `fopen` on a root path: 16
  calls through `portRootFopen` (`main.c:918`) and 43 accesses in 13 other
  files, among them 4 `remove`, 4 `rename` and 5 folder listings. A bridge
  under every call would touch all of them; a mirror of the files touches
  none.
- **The ROM** (*read*). Found in order: `argv[1]`, `--rom-file`, `GE_ROM`,
  `midas.ini`'s `[data] rom=`, the first ROM in `<root>/Data/`,
  `<root>/baserom.u.z64` (`romdata.c:17-23`, `1505-1558`). Nothing reads
  the bundle's own path. With none, a box offers "Show in Finder"
  (`romdata.c:1581-1643`), which tvOS cannot do. `tvos_build.py app`
  refuses any ROM-sized or ROM-hash file (`refuse_rom`), and `run` passes
  the ROM as a path on the Mac (`GE_ROM`).
- **The remote** (*read*, SDL2's `SDL_mfijoystick.m`). The remote opens as
  a game controller: the touch surface is the left stick, the centre click
  is A, Menu is B as a 250 ms pulse (it cannot be held), Play/Pause is X;
  no Start, Back, shoulders, triggers or right stick. In TV-002's run it
  was named `'Gamepad'`, matching the `Xbox Standard` layout, which puts
  Start on Start (absent). So with the remote alone the watch (the game's
  pause) cannot be opened or closed (`options.c:3322`,
  `bondview2.c:6662-6740`), the Cuba credits cannot be skipped
  (`bondview2.c:1329`), a multiplayer waiting screen needs a trigger
  (`front.c:1650-1662`), two value rows step only on the D-pad
  (`front.c:16084`, `16820`), and in a bind capture Menu becomes the bind
  (the way out is the 10 s timeout). Prompts name controls by
  `inputPadStyle` (`input_pc.c:4306-4404`): the remote gets Xbox names;
  "Press Start to Skip", "Press A" and "Del or Hold to Unbind" are fixed
  text.
- **Menu and the Home screen** (*read*). SDL keeps
  `controllerUserInteractionEnabled` off, so Menu never leaves the app; its
  hint `SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` turns it on and off at run
  time (`SDL_uikitviewcontroller.m:39-45`, a hint callback). On the Files
  screen B does nothing; Exit Game asks and quits.
- **Leaving the foreground** (*read*). Nothing handles
  `SDL_APP_WILLENTERBACKGROUND` or `DIDENTERBACKGROUND`; a tvOS app that
  draws with OpenGL ES in the background is ended by the system. SDL
  keeps the idle timer off while the app runs
  (`SDL_uikitvideo.m:183-187`).
- **Icons** (*read*). The browser's icon stage already renders the icons in
  the game's own process before the title (`weapon_cache.cpp:169-235`,
  `inProcess` at `:422`), writing the cache to `SDL_GetPrefPath`; on tvOS
  `weapon_worker.cpp:230` fails instead, every launch.
- **Downloads** (*read*). The Enhanced font pack and HD textures fetch
  through `port/fast3d/enhanced_fonts_http.cpp`, which on Apple opens
  `/usr/lib/libcurl.4.dylib` with `dlopen`; tvOS has no libcurl, so both
  report unsupported and tell the player to copy files into a folder. A
  transport is `Transport` and `StreamTransport`
  (`enhanced_fonts_download.h:20-31`, `126-133`).
- **Dialogs and rows** (*read*). `posix_dialog.cpp` serves only save
  backup and restore, which on tvOS throws ("cannot be chosen on Apple
  TV"). Error boxes go through SDL's message box, a `UIAlertController` on
  tvOS, which the remote can work only while the controller-UI hint is on.
  Shown on tvOS though meaningless there: Crash Reporting (front
  `:4989`, watch `:297`), Save Import/Export (`GE_SAVE_TRANSFER`, every
  target but the browser and Xbox), Display Mode and Resolution, Mute in
  Background, the Mouse and Keyboard device and its pages, HD's Open Folder,
  What's New's full list and About's three links (`SDL_OpenURL`), Exit
  Game. Rows are already compiled out per platform with `#if` in both
  menus' tables (`__EMSCRIPTEN__`, `_WIN32`, `GE_UPDATER`).

## What TV-003 owns, and what it leaves

It owns verification 4 (storage) and 5 (input) in the simulator, and the
ROM half of verification 6 (the staged bundle removed, nothing left in the
simulator); the root on tvOS; the store; the remote's layout, prompts and
Menu; leaving the foreground; the icons in process; the download
transport; the rows tvOS cannot honour. It leaves to TV-004 everything a
simulator cannot show: the device's storage rules and the store's limit,
the GPU in the background, the DualSense in the owner's hands, the
remote's clickpad ring; to TV-005 the guide, CI's simulator job and the
ROM check over artifacts.

## Landing

As TV-002's "Landing: the strict branch", with the same `W`
(`/Users/peterryszkiewicz/Repos/Iron-Sights-tvos-strict`, branch
`tvos/strict`, `main` merged in before each strict commit). Only Task 9
has strict-tier files; Tasks 1 to 8 are committed on `main` from the
checkout and need no laptop. Task 10 hands the branch to the laptop.

## Global Constraints

- **One guard.** CMake defines `GE_TVOS=1` for every tvOS tree and for no
  other; a shared C or C++ edit for tvOS sits inside `#ifdef GE_TVOS`
  (Objective-C files are tvOS-only already). Under `port/fast3d/` the
  guard stays `defined(__APPLE__) && TARGET_OS_TV`, as TV-002 left it.
  macOS objects of an edited shared file disassemble the same (`otool
  -tV`, before and after), and `compare_win32.py commits HEAD WORKTREE`
  exits 0 before every commit touching a shared file or `CMakeLists.txt`.
- **tvOS-only code** lives in `port/src/port_tvos.m`,
  `port/src/port_tvos_store.m` and `port/src/port_tvos_http.m`, their
  headers in `port/include/`, each under `-Wall -Wextra -Werror` and
  under 500 lines.
- **The store's budget.** At most 400 KB stored (`STORE_LIMIT`), below the
  500 KB tvOS allows; the store never grows past it.
- **No ROM leaves the builder's Mac.** `tvos_build.py app` still refuses a
  ROM. Only `run` (and later `install`) puts the ROM in a copy of the app
  made under `build/tvos/stage/`, deleted when the install returns, also
  after a failure. No ROM in Git, CI or a published artifact.
- **The simulator is left as found**, as in TV-002: booted only if shut
  down; an app installed is uninstalled before the command returns, with
  TV-002's 30 s settle.
- **Settings.** A row hidden on tvOS keeps its ini key and its place in
  `port_settings_reset.c`; `settings_placement.py` and
  `settings_reset.py` pass. No new setting.
- **Input idioms.** Every screen works with the remote alone and with a
  controller; a prompt names the control the player holds.
- **Load before play.** The icon stage runs before the title, as in the
  browser; the store's restore runs at start; nothing new loads during
  play. The store's scan runs on its own thread, every 2 s, never on the
  game's.
- **Every commit updates FORK-123.** No `WHATS_NEW.md` line: no build is
  shipped for tvOS, and other builds do not change. Commits touching
  `src/`, `port/` or `include/` end with `Changelog: none`. Never
  `--no-verify`; messages end with `Co-Authored-By: Claude Opus 5.5
  <noreply@anthropic.com>`. Delivery direct to `main`.
- Downloads by tools: none. Python uses the standard library only. Run
  output lives under `build/tvos/` and is deleted before each push.

### Task check

Every task ends by running what exists of this and recording the results
in FORK-123. `ROM` is the ROM's path.

```bash
# 1. TV-002's task check, steps 1 to 5 (in the checkout for Tasks 1 to 8,
#    in W for Task 9).
# 2. The tests this plan adds or extends.
python3 scripts/port/test_tvos_cmake.py
python3 scripts/port/test_tvos_build.py
bash scripts/port/test_tvos_store.sh
bash scripts/port/test_remote_layout.sh
# 3. The app in the simulator: the ROM from its bundle, the store across a
#    purge (from Task 4).
python3 scripts/port/tvos_build.py app --sdk appletvsimulator
python3 scripts/port/tvos_build.py run --rom "$ROM"
python3 scripts/port/tvos_build.py check-storage --rom "$ROM"
```

Expected: step 1 as in TV-002; step 2 every test passes; step 3 `run`'s
console names the ROM inside the app and its root inside the app's
`Library/Caches`, and `check-storage` prints `OK: restored`. Times: step
1 about 35 minutes (TV-002's); step 3 about 5 minutes.

## Review Focus

1. **The app ended between a write and the next push.** A save made in
   the last 2 s before the system ends the app is lost if tvOS then
   purges the cache. Expected: the store pushes everything when the scene
   leaves the foreground and at exit; `test_tvos_store.sh`'s
   `flush_pushes_unscanned_change` pins it.
2. **A file pushed half-written.** The scan may meet a file mid-`fwrite`.
   Expected: a file is pushed only when its size and time are the same at
   two scans in a row; `unstable_file_waits` pins it.
3. **A store that would pass its budget.** Fifty weapon sets, fifty match
   settings and 32 profiles. Expected: the file that would pass 400 KB
   stays on disk unpushed, the stored copies stay whole, and the console
   says `ge: store: full`; `limit_keeps_earlier_copies` pins it.
4. **A screen the remote cannot leave.** Expected: Task 8's walk reaches
   and leaves every screen in its table with the remote's four controls,
   and a bind capture on the remote ends on Menu;
   `test_remote_layout.sh`'s `remote_menu_cancels_capture` pins the last.
5. **A ROM left behind.** A failed install or launch must not leave the
   staged app, or the installed app with its ROM. Expected:
   `test_tvos_build.py`'s `staged_copy_removed_after_failure` and, after
   each simulator run, no file of a ROM's size under the simulator's
   folder for this device.

---

### Task 1: The root on tvOS

**Files:**
- Main: `CMakeLists.txt` (`GE_TVOS=1` for tvOS trees), `port/src/main.c`
  (`portInitRootDir`'s tvOS branch), `port/src/port_tvos.m`,
  `port/include/port_tvos.h` (new), `scripts/port/test_tvos_cmake.py`,
  `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `GE_TVOS` (compile definition, tvOS trees only);
  `int portTvosRootDir(char *out, size_t size)`: writes the caches folder's
  `Iron Sights/` with its trailing slash, creating it, and returns 1, or 0
  when it cannot; `void portTvosCopyDefaults(const char *root)`: copies
  each of the bundle's four default files into the root where it is
  missing.

- [x] **Step 1:** `test_tvos_cmake.py`, failing first: a configured tvOS
  simulator tree's `build.ninja` defines `GE_TVOS=1` for the game's
  objects; a macOS tree's does not.
- [x] **Step 2:** The files above. `GE_DATA_ROOT`, when set, still wins;
  otherwise the root is `portTvosRootDir`'s, followed by
  `portTvosCopyDefaults`, before anything reads the root.
  *As done (2026-12-09):* no `portTvosRootDir` or `portTvosCopyDefaults`:
  MAC-003's bundled-game path already makes the root, copies the default
  files and refuses a root it cannot make, so `port_macos_data.c`'s
  `portMacBundleResources` and `portMacPlayerFolder` gained their tvOS
  forms (`GE_TVOS`: the flat bundle, the caches folder), tested by
  `test_tvos_root.c` in `test_macos_host.sh`; `main.c` and `port_tvos.m`
  are unchanged.
- [x] **Step 3:** `tvos_build.py run` keeps its `GE_DATA_ROOT` until Task
  2. By hand, in a booted simulator: `simctl install` the app, `simctl
  launch` it with `GE_ROM` and without `GE_DATA_ROOT`: the console's `ge:
  root:` is inside the app's data container (`simctl get_app_container
  ... data`), under `Library/Caches/Iron Sights/`, and the four default
  files are there; then terminate, uninstall, wait 30 s and shut down.
- [x] **Step 4:** The task check; FORK-123; commit; push.
  *As done:* the task check runs per task without the simulator's video
  smoke, which runs at Tasks 4, 8 and 10 (15 minutes each, and only
  Tasks 3, 6 and 9 touch what it plays).

### Task 2: The ROM in the app

**Files:**
- Main: `scripts/port/tvos_build.py`, `scripts/port/test_tvos_build.py`,
  `port/src/romdata.c` (the bundle's `Data/` searched on tvOS; the no-ROM
  text), `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `stage(app: Path, rom: Path) -> contextmanager[Path]` in
  `tvos_build.py`: copies the app under `build/tvos/stage/<random>/`, puts
  the ROM at `IronSights.app/Data/rom.z64`, signs the copy ad hoc, yields
  it, and removes the folder on exit, also after an exception. `run` stages
  and installs the copy, sets no `GE_ROM`, and no longer sets
  `GE_DATA_ROOT`; after the uninstall it fails if a file of a ROM's size
  is left under `~/Library/Developer/CoreSimulator/Devices/<udid>/data`.

- [x] **Step 1:** `test_tvos_build.py`'s new cases, failing first:
  `staged_copy_holds_the_rom_and_is_signed`,
  `staged_copy_removed_after_failure` (an exception inside the context
  leaves no `build/tvos/stage/` entry), `app_still_refuses_a_rom`,
  `run_installs_the_staged_copy_without_ge_rom`,
  `run_fails_when_a_rom_sized_file_is_left`.
- [x] **Step 2:** `tvos_build.py`. Then `romdata.c`: on tvOS, after the
  root's `Data/`, the first ROM in `SDL_GetBasePath()`'s `Data/`; the
  no-ROM text on tvOS says to install again with
  `tvos_build.py run --rom` (or `install`, TV-004) and offers no Finder
  button.
- [x] **Step 3:** `tvos_build.py run --rom ROM`: the console's
  `romdata: ROM =` names `IronSights.app/Data/rom.z64`, the root is in
  `Library/Caches`, the screenshot shows the title stage, and nothing of
  a ROM's size is left after the uninstall.
- [x] **Step 4:** The task check; FORK-123; commit; push.
  *As done (2026-12-09):* the bundle is found through
  `portMacExecutablePath` and `portMacBundleResources` (Task 1's flat
  bundle), not `SDL_GetBasePath()`, so the headless trees have it; the
  new scan is all under `GE_TVOS` and the root's scan is unedited, so
  no other build's code changes. `app_still_refuses_a_rom` is the
  existing `App` cases' refusal, unchanged.

### Task 3: The store

**Files:**
- Main: `port/src/port_tvos_store.m` (new), `port/include/port_tvos_store.h`
  (new), `port/src/main.c` (restore and start after the root),
  `port/src/port_tvos.m` (flush when the scene leaves the foreground),
  `CMakeLists.txt`, `scripts/port/test_tvos_store.sh` and
  `scripts/port/test_tvos_store.m` (new, ROM-free, compiled for macOS
  against Foundation), `scripts/port/test_harness_widths.sh` (the test on
  `HARNESS_WIDTH_EXEMPT`: Objective-C and Foundation, 64-bit macOS only),
  `.github/workflows/windows-release.yml` (the test in the macOS job),
  `fork_changes/FORK-123.md`

**Interfaces:**
- Produces, in `port_tvos_store.h`:
  `void portTvosStoreRestore(const char *root)`: for each stored file
  missing on disk, writes it; for each file of the set on disk and not
  stored, pushes it; logs `ge: store: restored N, pushed M, K bytes`.
  `void portTvosStoreStart(const char *root)`: starts the scan thread,
  every 2 s. `void portTvosStoreFlush(void)`: pushes every changed file
  and every removal at once, from any thread; registered with `atexit`.
  `void portTvosStoreUseSuite(const char *name)`: the defaults suite to
  use, for the test (the app uses the standard defaults).
- The set, relative to the root: `midas.ini`, `gamecontrolleruser.txt`,
  `Data/Saves/*`, `Data/Devices/*.gedevice`, `Data/Profiles/*.geprofile`,
  `Data/Profiles/*.gestats`, `Data/MatchSettings/*.gemp`,
  `Data/WeaponSets/*.gewset`. Each file is one `NSData` value under the
  key `store/<relative path>`; `STORE_LIMIT` 400 KB counts the values.

- [x] **Step 1:** Bound the set's largest size from each writer's format
  (profiles, match settings, weapon sets, layouts, device records) and
  record it in FORK-123. If it can pass 400 KB, stop and ask the owner.
- [x] **Step 2:** `test_tvos_store.sh`, failing first, one case each:
  `restore_writes_missing_files`, `disk_copy_wins_at_start`,
  `new_file_on_disk_is_pushed`, `removal_is_mirrored`,
  `files_outside_the_set_are_ignored`, `unstable_file_waits` (pushed only
  after two scans see the same size and time),
  `flush_pushes_unscanned_change`, `limit_keeps_earlier_copies` (the file
  that would pass 400 KB is not stored, earlier values stay, `ge: store:
  full` is logged).
- [x] **Step 3:** The files above. `main.c` calls restore, then start,
  right after the root and its defaults (Task 1), before the ini is read;
  `port_tvos.m`'s scene delegate calls `portTvosStoreFlush` in
  `sceneWillResignActive:` and `sceneDidEnterBackground:`.
- [x] **Step 4:** The test passes; the task check; FORK-123; commit; push.
  *As done (2026-12-09):* the bound was about 948 KB at worst (about
  420 KB with every record slot filled at realistic figures), so the
  owner was asked, asked for research
  ([apple_tv_storage_research.md](apple_tv_storage_research.md)), and
  chose compression and a priority: each value is LZFSE-compressed,
  `STORE_LIMIT` counts compressed bytes, the record files leave 128 KB
  (`RECORDS_RESERVE`) to the rest, and tvOS's size warning is logged.
  `portTvosStoreScanOnce` is in the header for the test. Two more
  cases: `values_are_compressed`, `records_leave_room_for_saves`.

### Task 4: Storage across a purge in the simulator

**Files:**
- Main: `scripts/port/tvos_build.py` (`check-storage`),
  `scripts/port/test_tvos_build.py`, `fork_changes/FORK-123.md`

**Interfaces:**
- Consumes: Task 2's `stage`, Task 3's store.
- Produces: `tvos_build.py check-storage --rom ROM [--app] [--device]`.
  It installs the staged app once, writes a marker file
  `Data/Saves/storage-check.txt` (fixed text, a file the game never
  writes; `Data/Saves/*` is in the set) into the app's caches root,
  launches the app with `GE_FRAMES=600` and waits for it to exit, deletes
  the container's `Library/Caches`, launches again with `GE_FRAMES=600`,
  and passes when the marker is back with the same bytes and the second
  console says `ge: store: restored` with N of at least 1. It prints
  `OK: restored N files`, then uninstalls (TV-002's settle).

- [x] **Step 1:** `test_tvos_build.py`'s cases, failing first, with
  `app_simctl` patched: `check_storage_order` (install, write marker,
  launch, wait, purge, launch, wait, compare, uninstall),
  `check_storage_fails_when_marker_differs`,
  `check_storage_uninstalls_after_failure`.
- [x] **Step 2:** `check-storage`. Run it: `OK: restored`. Run it once
  with the store's restore disabled by hand (a scratch build) to see it
  fail, then not again.
- [x] **Step 3:** The task check; FORK-123; commit; push.
  *As done (2026-12-09):* `OK: restored 3 files`; the scratch build
  without the restore failed. The consoles are read through
  `--console-pty`. The failed run showed `end_app` left the app to come
  back at the next boot; it now waits for the uninstall
  (`check_storage_fails_without_a_restore` is a fourth case).

### Task 5: The remote's layout and prompts

**Files:**
- Main: `tools/gamecontrollerdefault.txt` (an `Apple Remote` line),
  `port/src/input_pc.c` (the `remote` match term; the remote's prompt
  style; Menu ends a capture on the remote), `src/game/front.c` (the two
  stepping rows take the stick's left and right on the remote; "Press A"
  and "Del or Hold to Unbind" from the prompt device's names),
  `port/src/port_watchpages.c` (its unbind line likewise),
  `scripts/port/test_remote_layout.sh` and its C file (new, ROM-free, at
  every width `harness_widths.sh` offers), the workflow line for it,
  `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: the match term `remote`, true for a controller SDL reports as
  vendor 0x05AC with no right stick and no Start
  (`SDL_GameControllerHasAxis`, `SDL_GameControllerHasButton`);
  `PAD_STYLE_REMOTE` in `inputPadStyle`, naming A "Select", B "Menu", X
  "Play/Pause" and the left stick "Touch Surface"; the layout `Apple Remote
  | remote | stick_x=leftx+; stick_y=lefty-; start=x; menu_accept=a;
  menu_back=b; ...`, its play bindings per decision 1.

- [x] **Step 1:** In the simulator, through the simulator's remote (Back,
  Play/Pause, arrows, select): the name, vendor, product, buttons and axes
  SDL reports for the remote, from a one-off log line in a scratch build.
  Record them in FORK-123; if the remote cannot be told from a profile
  controller by the term above, stop and report.
- [x] **Step 2:** `test_remote_layout.sh`, failing first:
  `remote_term_matches_the_remote_only` (the remote's reported shape, a
  DualSense's and an Xbox pad's), `play_pause_is_start`,
  `menu_is_menu_back`, `select_is_menu_accept`,
  `remote_names_its_controls` ("Select", "Menu", "Play/Pause",
  "Touch Surface"), `remote_menu_cancels_capture`.
- [x] **Step 3:** The files above. The fixed prompts change only on tvOS
  (`GE_TVOS`).
- [x] **Step 4:** The test passes at every width; the task check;
  FORK-123; commit; push.
  *As done (2026-12-09):* the simulator has no remote controller; its
  remote arrives as keys, so (owner, 2026-12-09) those keys drive a
  virtual controller of the remote's shape (`port_tvos_remote.c`), the
  layout is written from SDL's source and the device confirms it at
  TV-004. The layout carries `n64` too, and play binds z to the click.
  The rules and prompts live in a plain-C `port_remote.c` so the test
  needs no SDL. The stepping rows needed no change (Select opens their
  lists). A press lasts at least 100 ms and two game ticks. The test
  has 14 cases.

### Task 6: Menu, the Home screen and leaving the foreground

**Files:**
- Main: `src/game/front.c` (the controller-UI hint on while the Files
  screen has no highlighted button, and on the title and logo screens;
  Exit Game per decision 2), `port/src/port_tvos.m`, `port/src/input_pc.c`
  (the background events), `fork_changes/FORK-123.md`

**Interfaces:**
- Produces: `void portTvosAllowHomeMenu(int allow)`: sets
  `SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` to `"1"` or `"0"`, only on a
  change. `void portTvosWaitInBackground(void)`: called on
  `SDL_APP_DIDENTERBACKGROUND`; pauses the sound, waits for the render
  thread to finish its frame, then waits on SDL's events until
  `SDL_APP_WILLENTERFOREGROUND`, then resumes the sound. In play,
  `SDL_APP_WILLENTERBACKGROUND` opens the watch as Start does.

- [x] **Step 1:** The files above.
- [ ] **Step 2:** In the simulator, with the simulator's remote: Menu on
  the Files screen shows the Home screen and the app is still running;
  Menu on any other screen goes back in the game; in a mission, the Home
  button and a return show the watch open, and the console has `ge:
  tvos: background` and no frame drawn between it and `ge: tvos:
  foreground`. *Open (final review):* all of this was seen but Menu
  reaching the Home screen, which is left to TV-004 (see the note below).
- [x] **Step 3:** The task check; FORK-123; commit; push.
  *As done (2026-12-09):* the rules live in a plain-C
  `port_tvos_life.c` with a 9-case test. The wait runs in the scheduler's
  event pump, since UIKit ends an app that blocks its background
  notification; leaving presses player 1's Start through the pad when
  play is live (the watch code stays out of the strict-tier
  `bondview2.c`), and `audio_pc.c` pauses the sound. SDL's view keeps every
  press from UIKit, so `sdl2-scene.patch`
  gains a hunk passing the remote's Menu to UIKit while the hint is on.
  Not seen: Menu reaching the Home screen. The simulator tool's Menu is a
  keyboard Escape, which UIKit does not leave on; the simulator's own
  remote (Device Hub) or the Apple TV at TV-004 must show it.

### Task 7: Rows and boxes tvOS cannot honour

**Files:**
- Main: `CMakeLists.txt` (no `GE_SAVE_TRANSFER` on tvOS), `src/game/front.c`
  and `port/src/port_watchpages.c` (`#ifndef GE_TVOS` around Crash
  Reporting, Display Mode, Resolution, Mute in Background, HD's Open
  Folder), `port/src/input_pc.c` (the Mouse and Keyboard device not listed
  on tvOS), `port/src/port_whats_new_ui.c` (no full-list link),
  `port/src/video.c` (`portShowErrorBox` and `portShowErrorBoxChoice` on
  tvOS per decision 3), the crash-consent first run never asked on tvOS,
  `fork_changes/FORK-123.md`

- [x] **Step 1:** The files above. `settings_placement.py` and
  `settings_reset.py` pass, unchanged.
- [x] **Step 2:** In the simulator: none of these rows or buttons shows in
  either menu; the console has no crash-consent prompt; an error box
  (forced by a read-only root in a scratch build) is answered with the
  remote.
- [x] **Step 3:** The task check, with the macOS objects of each edited
  shared file disassembling the same; FORK-123; commit; push.
  *As done (2026-12-09):* Crash Reporting goes by the build
  (`sentry.cmake` leaves `MIDAS_POSIX_CRASH` off on tvOS), not by
  `#ifndef`; HD's Open Folder is the Custom Texture Packs page's only
  action, so the page is left out whole; the Full List button goes in
  `port_whats_new.c`, which owns it. The keyboard is never a player and
  the device picker starts at the first controller. The error box was
  invisible and the game hung: SDL's alert window had no scene, so
  `sdl2-scene.patch` gains a third hunk. The box was forced by a
  read-only `GE_DATA_ROOT`, with no scratch build, and answered with the
  simulator tool's Return; the remote's own Select is left to TV-004.

### Task 8: Every screen with the remote and with a controller

**Files:**
- Main: this file (the screen table, as done), `fork_changes/FORK-123.md`,
  and a fix in the owning file for each screen that fails

- [x] **Step 1:** The table, in this file: every front-end screen, the
  briefing, the watch's tabs and sub-pages, the bind and device captures,
  the on-screen keyboard, the multiplayer setup and waiting screens, the
  credits, the boxes, and play itself. For each: how the remote reaches it
  and leaves it, and how a controller does.
- [x] **Step 2:** The walk with the remote, in the app in the simulator
  through the simulator's remote, screen by screen, each reached and left;
  the walk with a controller, through the play harness's pad routes in the
  headless simulator tree (TV-001's) and `test_remote_layout.sh`'s
  DualSense case. A screen that fails gets its fix, its test where one can
  be written, and its row's result.
- [x] **Step 3:** The task check; FORK-123; commit; push.
  *As done (2026-12-09):* three screens failed with the remote and were
  fixed: the on-screen keyboard's TYPE WITH KEYBOARD row raised tvOS's own
  keyboard, which nothing could type into or leave (the row is gone on
  tvOS); a Yes / No box could not be answered, since the remote has no
  D-pad and a swipe jumps the crosshair past an answer (a fresh push left
  or right now steps, `portRemoteDlgStep`, tested by
  `test_remote_layout.sh`'s `tvos_box_steps_on_a_fresh_push`); and the bind
  rows' help named Delete and a keyboard (`portRemoteHelpFor`,
  `portRemoteUnbindHint`). The controller's walk is the play harness's 29
  `input` cases in the headless simulator tree, all OK. The device-assign
  capture, the multiplayer seating, the cheat menu and the end credits were
  checked by reading: at the simulator's 0.4 s to 5.3 s a frame, a 10 s
  capture is a few frames.

#### The screen table

The remote's four controls: the touch surface (the simulator's arrow
keys) moves the cursor or the stick, Select (Return) is A in a menu and Z
in play, Menu (Escape) is B, Play/Pause is Start. A controller uses its
stick or D-pad, A, B and Start. "Walked" is the result of Step 2's walk
with the remote in the app in the simulator; "pad" is the play harness's
`input` set (pad 0) in the headless simulator tree.

| Screen | The remote reaches / leaves it | A controller reaches / leaves it | Result |
|---|---|---|---|
| Title and logo screens | Select or Play/Pause skips each; Menu goes Home (Task 6) | A or Start skips (pad `front-end`) | Walked; Home not seen (TV-004) |
| Files screen | After the logos; Select opens a folder, Copy, Erase or Options; Menu goes Home when idle | Stick and A; B backs out (`front-end`) | Walked; pad OK |
| Mode select | Select on a folder; Select picks, Menu back to Files | `front-end` | Walked; pad OK |
| Mission, difficulty and 007 | Select picks; Menu back a step | `front-end`, `briefing` | Walked; pad OK |
| Briefing | Select on a difficulty; Select starts, Menu back | `briefing` | Walked; pad OK |
| Play | The touch surface is the stick, Select fires (Z) | `walk-fire-*`, `strafe-temple-2p`, `respawn-*` (16 stages) | Walked; pad OK |
| The watch (the pause), its tabs and pages | Play/Pause opens and closes it; the surface moves, Select picks, Menu backs out | `watch-control`, `-options`, `-status`, `-inventory`, `-briefing`, `pause-train`, `-dam`, `-facility` | Walked; pad OK |
| Abort and mission report | The watch's Abort, its box; Select through the report | `abort` | Walked; pad OK |
| Options folder sheets | Select on Options; the crosshair picks a row, Select steps it, Menu back to Files | Stick or D-pad, A, B (`front-end`) | Walked; crosshair imprecise (ruling) |
| Bind capture | Select on a bind row; a press adds, a hold unbinds, Menu cancels | Any press adds and ends it, a hold unbinds | Walked; fixed (help names no key) |
| Device-assign capture | Select on a player row; the remote's press assigns it; ends after 10 s | A press assigns that pad; ends after 10 s | By reading (`input_pc.c`) |
| On-screen keyboard | Select on a name; the surface moves, Select types, Menu closes | Stick or D-pad, A, B | Walked; fixed (no TYPE WITH KEYBOARD row) |
| Yes / No boxes | Opened by their row; the crosshair or a push left or right picks, Select confirms, Menu cancels | D-pad or C left and right, A, B | Walked; fixed (a push steps) |
| Error box (system alert) | Shown by the game; Select answers (Task 7) | A answers | Return in the simulator; Select left to TV-004 |
| Multiplayer setup | Select on Multiplayer; Select steps a row's value, Menu back to mode select | Stick or D-pad, A, B; the pad set starts its arenas past it (`GE_MP`) | Walked |
| Multiplayer seating (Player Options) | Select on Player Options; the remote's press skips a seat, a controller's takes it, 10 s moves on; Menu leaves the panels | A press takes the seat; player 1's pad skips it | By reading (`input_pc.c`, `front.c`) |
| Folder credits | The Options folder's CREDITS tab; Menu leaves the folder | Stick, A, B | Walked |
| Cheat menu | A folder sheet, as Options | As Options | By reading (the sheet code) |
| End credits | After the last mission; Play/Pause (Start) skips | Start skips | By reading; the prompt names Play/Pause (Task 9) |

### Task 9: Icons, downloads and the strict-tier prompts

**Files:**
- Main: `port/src/port_tvos_http.m` and `port/include/port_tvos_http.h`
  (new, per decision 4), `CMakeLists.txt`, `fork_changes/FORK-123.md`
- Branch: `port/fast3d/weapon_cache.cpp` (`inProcess` on tvOS, as for the
  browser), `port/fast3d/enhanced_fonts_http.cpp` (the tvOS transport
  chosen), `port/fast3d/about.cpp` (no links on tvOS),
  `src/game/bondview2.c` (the credits' "Press Start to Skip" names the
  prompt device's Start on tvOS)

**Interfaces:**
- Produces: `int portTvosHttpGet(const char *url, int (*sink)(void *ctx,
  const unsigned char *data, size_t size), void *ctx, const volatile int
  *cancel, char *reason, size_t reason_size, int *retry_after)`: an
  `NSURLSession` data task that streams the body to `sink`, honours
  `cancel`, and returns 1 on HTTP 200; on 429, 502, 503 or 504 it sets
  `retry_after` from the header. `enhanced_fonts_http.cpp` wraps it as its
  `Transport` (with the 1 MiB cap) and `StreamTransport`.

- [x] **Step 1:** In the simulator, the icon stage on tvOS (a scratch
  build with `inProcess` true): its time and whether the cache is written
  before its 60 s limit; record it. The simulator draws in software, so a
  give-up there is recorded for TV-004, not fixed.
- [x] **Step 2:** The main files; then the branch files in `W`. In the
  simulator: the Enhanced pack downloads after consent and the text style
  changes; HD textures download (`Data/TexturePacks` in the caches root);
  About shows no links; the credits' prompt names Play/Pause with the
  remote. *Walked (2026-12-09, with the owner's permission):* see the
  As done note below.
- [x] **Step 3:** The task check in `W`; FORK-123 on `main`; commit each
  side; push both.

*The download walk (2026-12-09, owner's permission; `tvos/strict` at
dbc71fa5, installed with the ROM in the simulator, player 1 pinned to the
remote in the caches root's `midas.ini`):* on Enhanced Fonts the remote's
Select on DOWNLOAD fetched the 186 files from GitHub (the sheet counted
up, then said Installed); `Data/FontPacks/gepd` in the caches root held
187 files, 776 KB. USE ENHANCED FONTS redrew the text in the new style
and saved `font_style=1`, which a relaunch kept. On HD Textures one
Select fetched the 150 MB pack: `Data/TexturePacks` held the zip and
`ge007-hd-egyptian`, 159 MB, the sheet said Installed and
`texture_pack=1` was saved. At the next launch the game indexed 1039 HD
textures and prefetched Dam's 115 (60 MB) and the title's 299 (8 MB)
from the pack, with no `late load` line. A mission drawn with the pack
was not seen: with no icon cache the in-process icon stage plays Dam
before the title and then goes to the title, so a `GE_STAGE` run on tvOS
reaches the intro, not the stage (the browser build has the same rule),
and a menu walk into a mission costs many minutes at the simulator's
speed. The app was uninstalled, no ROM was left, and the simulator was
shut down.

*As done (2026-12-09):* the icon stage in the simulator made 5 of 38
icons in 22 s, then gave up on a repeat capture that differed (icon 7;
icon 1 on a second run), so it is left to TV-004. The interface takes a
`cancelled(ctx)` callback instead of `const volatile int *cancel`, since
the fonts' cancel is a `std::atomic<bool>`. The transport's eight cases
pass on macOS and in the tvOS simulator; the walk in the app (the
Enhanced pack after consent, HD textures) waited for the owner's
permission to download and was walked later that day (the note above).
About shows only Close, its help promises no
links and it names tvOS (it said macOS); the credits read "Press
Play/Pause to Skip" and Play/Pause skipped them.

### Task 10: CI and the hand-over to the laptop

**Files:**
- Main: `scripts/port/apple_tv_plan.md` (TV-003's row), this file,
  `fork_changes/FORK-123.md`

- [x] **Step 1:** CI's macOS job runs `test_tvos_store.sh`; its other
  jobs run `test_remote_layout.sh`. A dispatched run on the branch passes
  but for the gallery's freshness.
- [x] **Step 2:** The full task check from clean trees at the branch's
  tip; the laptop's list, as TV-002's: regenerate the gallery (expected
  unchanged), verify, merge into `main`, push. The row says "Ready for the
  laptop".
- [x] **Step 3 (after the landing):** A Mac session reruns the task check
  on `main`; the row says Done, with the hand-over line for TV-004.

*As done (2026-12-09):* the dispatched run failed on the HTTP fixture's
5 s start on the busy runner (now 30 s) and on the overlay test's pinned
count, which the branch's cast moves to 295 (pinned on the branch); the
run after both fixes passed but for the gallery's freshness; the
full check in `W` from clean trees passed, the video smoke 20 `PASS`.
The final review's four fixes (the store after a purge while running,
the install's cleanup, `input_pc.c` under `GE_TVOS`, the ticks) are on
`main` and merged into the branch. The laptop's list, as TV-002's: merge
`main` into `tvos/strict`, build the worktree's own `build_win` with
`worktree_build.py`, `hand_gallery.py generate` with that executable
(expected: no image cell changed, only the input fingerprints),
`hand_gallery.py verify`, commit the gallery on the branch, fast-forward
`main` to it and push.

*Laptop's list as done (2026-12-09):* the branch already had `main`
merged; the gallery regenerated with no image changed (only its two input
fingerprints) and verified, committed on the branch and fast-forwarded
onto `main`. The landing commit is "TV-003 Task 10: the laptop's gallery,
tvos/strict lands on main (FORK-123)"; FORK-123 has the run.

*Step 3 as done (2026-12-09, `main` at 7409699, the main checkout):*
the four tvOS trees built from clean (`OK: 705 weak references, 0 strong`
headless and device, 702 both video trees), the simulator's boot and macOS's
headless boot `OK: ran 600 frames`, the host tests and the store, remote,
background, HTTP and platform-name harnesses passing, the simulator's video
smoke at 10,000 frames 20 `PASS` in 861 s, the 64-bit gate (395 and 438 files,
0 failed, narrowing and unprototyped within their allowlists), the casts and
overlays checks and the overlay pin test, `hand_gallery.py verify`, and
`compare_win32.py` over the landing (cef5e39 to 7409699): identical in loaded
code and data, only `.buildid` differing. CI passed every workflow on the
landing (a4c3527) and on 7409699.

## What this plan does not do

- Install on, or measure, an Apple TV; check the store's limit or the
  writable folders on a device (TV-004).
- Sync saves through iCloud (the parent plan's alternative to decision 5).
- Back up or restore saves on tvOS: the rows are hidden.
- Make the remote a good way to play: per decision 1 it can play, a
  controller is how to play well.
- Change any other build's behaviour, files or menus.

## Decisions for the owner

Accepted by the owner on 2026-12-09: all four as recommended.

1. **What the remote does in play.** It has a touch surface, a click,
   Menu and Play/Pause. *Recommended:* the N64's one-stick way: the touch
   surface moves and turns, the click fires, Menu is B (doors and reload),
   Play/Pause opens the watch; a player can finish a mission, and a
   controller plays well. *Alternative:* the remote only for menus, play
   showing "Connect a controller to play".
2. **Exit Game on tvOS.** tvOS apps leave by Menu to the Home screen and
   are not quit by the player. *Recommended:* the button hidden on tvOS;
   Menu on the Files screen goes to the Home screen. *Alternative:* kept,
   quitting the app after "Are you sure?".
3. **Error boxes.** Few remain on tvOS (no ROM, settings not saved, the
   64-bit notice). *Recommended:* the system's alert, through SDL, with
   the remote let through to it while it shows (the controller-UI hint on,
   then off); it works before the ROM is read. *Alternative:* the front
   end's own box (the parent plan's wording), which cannot show before
   the ROM and its fonts load, so the no-ROM case would still need the
   alert.
4. **Downloads.** *Recommended:* an `NSURLSession` transport, so the
   Enhanced font pack (after the player's consent, as now) and HD
   textures download as elsewhere, into `Library/Caches`; after a purge
   the game offers them again. *Alternative:* both off on tvOS, their rows
   hidden.
