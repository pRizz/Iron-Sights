# MAC-003 Platform Features Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Status:** Planned on 2026-12-05 from measurements at `macos/strict`
63664e2, which holds `main` at e02893d, and accepted by the owner the same
day with all four recommendations ("I accept all four"); "Decisions for
the owner" at the end lists them, and the tasks are written for them.
MAC-002's strict-tier half landed on `main` from the laptop that day, at
14ca8a2, before any task here started: "Landing" below says what that
changes. **Built on 2026-12-05 and 2026-12-06 on the owner's Mac: Ready
for the laptop.** Tasks 1 to 10 and the fixes from the whole branch's
review are made and checked (FORK-093, "MAC-003 as built", has what ran
for each). The whole check at the branch's tip (Task 11, Step 2):
it passed on 2026-12-06 (02:59 to 05:11): the platform check with 13
cases, the 20 missions, also under the sanitizers with no report, the 119
play cases, the comparison with aarch64 Linux identical in every stream,
the Linux gates and play sets, and a Windows program that differs only
in the About box's line and the What's New list; FORK-093 has the
figures.
The tasks' files outside the strict tier went to `main` from the Mac; the
strict-tier half was made on `macos/strict`. **Landed on 2026-12-06:**
the owner's laptop regenerated the gallery on the branch (no image cell
changed), made the hand-over's checks as far as they go without a person
at the dialogs, and fast-forwarded `main` ("As carried out on the laptop"
under Task 11's hand-over). The Mac rebuilt `main` at dbd9978 the same
day and its platform check passed there with 13 cases (FORK-093, "The
Mac's check on `main` for MAC-003"). **Done on 2026-12-07:** the owner
went through the list (Task 11, Step 4) at the Mac and reported one
fault, the wheel doing nothing while Shift was held, fixed that day in
798c7a8; "As the owner reported" under Step 4 has it. "Open items this
build leaves with you" at the end lists what this build left unchanged
for the owner to decide; those stay open.

**Goal:** On Apple Silicon macOS the game does what the Linux 64-bit
packages do around the game itself: it keeps a player's data in a folder
of its own and fills it on first run, says where the ROM goes, downloads
the Enhanced font and HD textures, prepares the weapon icons, and exports
and imports saves through file pickers, each from a data root whose path
has a space. The four defects the 64-bit plan's final review recorded in
the save transfer files are fixed in the same landing.

**Architecture:** The measurements below show three of the six areas
already work underneath and are only switched off for macOS: the system's
libcurl answers the game's own calls, the weapon icon worker renders all
38 icons in 3 seconds when started by hand, and a data root with a space
and non-ASCII letters runs. So most of this milestone is small: guards
that say `__linux__` learn `__APPLE__`, and three things macOS lacks are
supplied (the executable's path, a way for the worker to end with the
game, a file picker). What is new is the player's folder: the game, not a
launcher script, finds it, makes it and copies the packaged defaults.
macOS-only code goes in two new files beside `port/src/port_macos.c`,
outside the strict tier, so it lands on `main` from the Mac; the
strict-tier half is seven files under `port/fast3d/` and goes on
`macos/strict`, which starts level with `main` now that MAC-002's half
has landed.

**Tech Stack:** C and C++ (Apple clang 21, Xcode 27.2), SDL2 (Homebrew's
2.32.10 until MAC-004 pins 2.30.11), AppKit called from C through
`objc_msgSend` (no Objective-C compiler, as `port_macos.c` does since
MAC-002), the system's `libcurl.4.dylib` (8.7.1 on this Mac), libdispatch,
CMake 3.27 with Ninja, Python 3 standard library, Bash harnesses, the
Linux containers for the reference builds and the Windows comparison.

**Spec:** [macos_plan.md](macos_plan.md): "Design" (Player data, Platform
features, Landing), verification 9, the two MAC-003 lines of "What no item
above exercises", milestone MAC-003, and the question it keeps for this
milestone (the About dialog). Read it first, then `AGENTS.md`,
[the 64-bit rules](native_64bit_rules.md#macos-trees-and-checks) ("macOS
trees and checks" and "The macOS window"), [the macOS guide](macos.md),
[MAC-002's plan](macos_mac_002.md) for the strict branch and the task
check, and the 64-bit plan's
[hand-over](native_64bit_plan.md#after-the-64-bit-plan) for the four
defects.

## What was measured for this plan (2026-12-05, `macos/strict` at 63664e2)

On the owner's Mac (macOS 27.2.1, Apple M4 Max, Apple clang 21.0.0,
Homebrew SDL2 2.32.10), with the video build MAC-002 left in the branch's
working tree (`build/mac/video/IronSights`, built that day). Copies of it
ran in a scratch folder outside the repository, which was then deleted;
no source file was changed and nothing below is on `main` or on any
branch. The ROM was read through `GE_ROM`. The game runs were hidden
(`GE_WINDOW_HIDDEN=1`, `SDL_MAC_BACKGROUND_APP=1`), with three exceptions
that were not announced first, as the rules ask: the no-ROM message box
was shown once for about 3 seconds and then killed, and the two worker
runs each put a second icon in the Dock for about 3 seconds (their
windows were never shown).

- **A data root with a space and non-ASCII letters runs.** A copy of the
  game in a folder named `Iron Sights é テスト`, with the four default
  files beside it, ran Dam for 300 frames: `ge: root:` names the folder,
  `ge: wrote default midas.ini`, `Data/Saves` and `Data/Devices` made,
  `ge: input: 183 mappings from gamecontrollerdb.txt`, `ge: shaders: 89
  from shaders_base.txt`, exit status 0.
- **A root that does not exist yet is not made, and the game says nothing
  a player would see.** With `GE_DATA_ROOT` naming a folder not yet
  made (`.../Application Support/Iron Sights`): `ge: romdata: could not
  create .../Data (read-only install dir?)`, `ge: cannot write
  .../Data/Saves/eeprom.bin - saves are memory-only`, no `midas.ini`
  written, exit status 0. `romdataEnsureDir` (`port/src/romdata.c:221`)
  makes one level; on Linux the AppImage's launcher makes the folder
  (`scripts/port/linux/AppRun:9`), and an app bundle has no launcher.
- **An empty root plays, with the late loads the defaults prevent.** The
  same root made but empty: `midas.ini`, `Data/Saves` and `Data/Devices`
  appear; no controller mappings are read; there is no `shaders_base.txt`
  line, and Dam's first frame compiles 18 programs during play (`ge:
  hitch: 99.1 ms frame ... shaders 18 (20.6 ms)`), where the run with the
  list compiled none. The game writes what it learns to
  `Data/shaders.txt`; `Data/shaders_base.txt` is the package's own file
  (`port/fast3d/gfx_pc.cpp:1722-1725`).
- **With no ROM the box shows before any window.** A copy of the video
  build in a folder with a space, `GE_ROM` unset: with `GE_NOMSGBOX=1`,
  exit status 3 and the log's message with the full path under "Looked
  in:"; without it, the process was still waiting after 2.5 seconds with
  one 410x550 window on screen (SDL's message box, an `NSAlert`), as a
  foreground app that was not frontmost. The text ends "You can also drag
  one onto the game", which nothing on macOS does yet, and its title is
  "GoldenEye 007" (`romdata.c:1556-1598`).
- **The system's libcurl answers the game's calls.** A throwaway C probe
  using the same entry points and option numbers as
  `port/fast3d/enhanced_fonts_http.cpp:131-146`: `dlopen` of
  `/usr/lib/libcurl.4.dylib` and of the bare name both succeed and
  resolve to `/usr/lib/libcurl.4.dylib` (`libcurl/8.7.1 SecureTransport
  (LibreSSL/3.3.6)`); a GET of a public HTTPS page returned status 200
  with its body, and the Retry-After query returned without error. The
  game's own `load_curl` (`:149-166`) names `libcurl.so.4`, which does not
  exist on macOS, and all four of the file's guards say `__linux__`.
- **The updater shares that transport and stays off.**
  `port/src/port_update_http.cpp:59` and `:100` take the same stream
  transport. A local build never updates (`port_update_startup.c:139`,
  `port_update.c:393`), and the flavor table has no macOS entry
  (`port_update_core.c`), so a macOS build with downloads working still
  runs no update. Read, not run.
- **The weapon icon worker runs on macOS as it is.** Started by hand the
  way `port/fast3d/weapon_worker.cpp:213-259` starts it (its `midas.ini`
  and input file, its environment, its own root, all under a folder named
  `Application Support`): exit status 0 in 3 seconds, `ge: icons: prepared
  38/38`, a cache of 12,779,712 bytes. Its window was 2,048x1,536 with a
  drawable of the same size and was never shown. A normal run then logged
  `ge: icons: reusing validated cache`. Two things were seen: while it
  runs the worker is a foreground app, so it has a Dock icon (`lsappinfo`:
  `type="Foreground"`), and the code that starts it is compiled for
  `_WIN32 || __linux__` only (`weapon_worker.cpp:4`,
  `weapon_cache.cpp:361`, `:435`), reads `/proc/self/exe` (`:215`) and
  calls `prctl(PR_SET_PDEATHSIG)` (`:244`), which macOS lacks. On macOS
  today the About dialog says "Weapon names (native preparation available
  on Windows and Linux)".
- **The icon cache's folder already has a space.** `SDL_GetPrefPath`
  gives `~/Library/Application Support/IronSights/IronSights/`
  (`weapon_cache.cpp:403`), which exists on this Mac from the owner's
  session.
- **The system names the player's folder without Objective-C.**
  `sysdir_start_search_path_enumeration` (`<sysdir.h>`, in libSystem)
  returns `~/Library/Application Support` for the user's domain.
- **The pickers have no helper on macOS.** `chooseFile`
  (`port/fast3d/save_transfer.cpp:203-229`) runs zenity or kdialog
  through `port/fast3d/posix_dialog.cpp`; with neither, Export and Import
  say "Install zenity or kdialog to choose save backup files." (`:217`).
  Read, not run.
- **A Mac writes key names the other platforms do not read, and the
  reverse.** SDL names the modifier keys Option and Command on macOS
  (MAC-002, Task 11). `videoParseBindValue` reads a name through
  `sSepKeyNames` and then `SDL_GetScancodeFromName`
  (`port/src/video.c:1845`, `:2264`), so `Left Alt` in a `midas.ini` from
  Windows is logged as an unknown key on a Mac.
- **Both harnesses of the files to be fixed pass on macOS today**
  (`test_posix_dialog.sh`, `test_save_transfer.sh`, in
  `macos_harnesses.sh`'s 52), and neither covers a defect on the list.

### What could not be measured

- Anything that needs a click or a key in a dialog: the box's buttons, a
  file picker, Export and Import end to end, the restart after an import.
- A panel or box over the game in the system's fullscreen, with the
  render thread drawing and the pointer hidden: it takes the owner's
  screen, so it is a task's announced step.
- A download through the game's own rows. They need the player's consent
  and the real hosts; the transport was probed on its own.
- The Linux dialogs after the defect fixes, with a real zenity: the Mac
  has none. The harness's fake tools and the laptop's WSL are the checks.
- A `midas.ini` and saves from a real Windows install.

## What MAC-003 owns, and what it leaves

It owns the macOS plan's milestone 3 and verification 9 for its changes;
the two cases "What no item above exercises" gives it (a `midas.ini` and
saves copied from a Windows install; non-ASCII letters in the data root's
path); the About dialog's question; and, by decision 4, two of the four
things MAC-002's status row hands on.

The macOS plan says MAC-003 is done when each feature works from a data
root whose path has a space, verification 9 holds, **and the branch is on
`main` through the laptop**. This plan's tasks end with the branch ready
and a hand-over; the status row says "Ready for the laptop" until the
owner has landed it.

It leaves to MAC-004: the bundle itself, its `Info.plist`, the icon, the
pinned SDL2, the packager and its checks, and opening the app from a disk
image. This plan fixes only the two things about the bundle that the game
must know now: how it recognises that it runs from one, and where the
defaults sit inside it. To MAC-005: crash reporting. To MAC-006: signing,
the oldest macOS claimed, and a macOS updater.

It does not reopen: the render thread (on), Retina, the hidden window for
automated runs, merging and never rebasing the branch, MAC-001's
sanitizer switches, or the pointer rule.

## Landing: the strict branch, after MAC-002's landing

This plan was written while MAC-002's strict-tier half waited on
`macos/strict` for the laptop, and decision 1 was not to wait for it. The
laptop landed it the same day (2026-12-05): `main` and `macos/strict` are
both at 14ca8a2, so the branch starts level with `main`, and this
milestone's strict-tier work is everything the branch gains after that
commit. The working tree `W` is
`/Users/peterryszkiewicz/Repos/Iron-Sights-macos-strict`, as in MAC-002;
the checkout at `/Users/peterryszkiewicz/Repos/Iron-Sights` stays on
`main`.

- **Work in `W`.** A task's changes are made and checked there. When its
  checks pass, its files outside the strict tier are committed on `main`
  from the checkout and pushed, `main` is merged into the branch, and its
  strict-tier files are committed on the branch and pushed. Each task
  lists its files under **Main** and **Branch**.
- **The MAC-002 mark is 14ca8a2**, the commit the laptop landed. The
  laptop's next session reviews `14ca8a2..macos/strict`, which is this
  milestone's strict-tier half and nothing else.
- **`main` alone must keep working as it does today.** Since the landing
  it builds, gates and plays both macOS trees (CI's `macos-arm64-tests`
  builds and gates them), so code this plan puts on `main` compiles in
  both, and anything that needs AppKit sits inside `#ifdef GE_VIDEO`. A
  harness or workflow line that needs the branch's code to pass is
  committed on the branch.
- The branch is pushed after each task, never force-pushed, never rebased
  and never merged into `main` from the Mac.

## Global Constraints

- **No strict-tier file reaches `main` from the Mac** (MAC-002's list
  stands). Before each push of `main`, `git diff --name-only
  origin/main..main` names none of them.
- **Edits are macOS-only unless this plan names them.** Every edit to a
  shared source or header is inside `#if defined(__APPLE__)`. For each
  strict-tier file edited that way, `unifdef -U__APPLE__` of the file
  before and after gives the same text, and that is recorded. The named
  exceptions are Task 8 (the four defects: code no Windows build
  compiles, which the Linux builds do) and Task 9 (the About dialog's
  line: every build, by decision 3).
- **The Windows program.** Before every commit, `python3
  scripts/port/compare_win32.py commits main WORKTREE` exits 0 with
  `identical in loaded code and data`, except for Task 9's commit, which
  must differ in `portAboutOpen` and its strings and nothing else.
- **The owner's files.** No automated run reads or writes
  `~/Library/Application Support/Iron Sights`, the owner's
  `~/Library/Application Support/IronSights` icon cache, or the files
  beside `W/build/mac/video/IronSights` (`midas.ini`, `Data`). Every run
  gives `GE_DATA_ROOT` or `HOME` a folder under `W/build/mac/platform/`
  and `GE_ICON_CACHE_DIR` one beside it. Each of those folders has a
  space in its name, and one has non-ASCII letters.
- **The owner's screen.** Automated runs are hidden. A step that shows a
  window, a box or a panel says "visible", is announced to the owner
  before it runs with how long it takes, and is never fullscreen unless
  it says so. A key or click is posted only to a process just checked to
  be frontmost by its process id; never a blind click.
- **Downloads.** No automated run fetches the Enhanced font pack or the
  HD texture pack from their real hosts: those are the player's to
  consent to. The transport is tested against a server the harness
  starts on `127.0.0.1`.
- **Dialogs and the pointer.** Each box or panel this plan adds or first
  reaches on macOS is checked once with real mouse movement: the pointer
  is drawn while it is up and hidden again after, in a window and in
  fullscreen (the rules, "The macOS window").
- **Load before play.** The defaults are copied before the first frame.
  A new `ge: late load:` line is a regression.
- **No new setting, no new `midas.ini` key.**
- **The inventory and the list for players.** Every commit updates
  FORK-093, and the entry of any feature it changes (FORK-092 for the
  save dialogs, the weapon icon cache's entry, the download entries, the
  About dialog's). A commit that changes what a shipped build does for a
  player (Tasks 8 and 9) adds its `WHATS_NEW.md` line with
  `whats_new.py add`; every other commit that touches `src/`, `port/` or
  `include/` ends its message with `Changelog: none`, since the macOS
  build is not shipped.
- New source files stay under 500 lines, macOS-only ones compile under
  `-Wall -Wextra -Werror`, Python uses the standard library only, shell
  scripts start with `#!/usr/bin/env bash` and `set -euo pipefail`. Run
  output is ROM-derived: it stays under `build/mac/` and is deleted
  before the close. Never `git commit --no-verify`. Commit messages end
  with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>`.

### Task check

Every task ends with [MAC-002's task check](macos_mac_002.md#task-check)
in `W` (the video build with its link check, gate and narrowing check;
the 20 missions hidden; the comparison against aarch64 Linux when shared
game code changed; the headless build, boot and `macos_harnesses.sh`; the
Linux gates; `compare_win32.py`), and from Task 1 on with:

```bash
python3 scripts/port/macos_platform.py check build/mac/video/IronSights --rom "$ROM" --work "build/mac/platform"
```

Expected: `macos_platform: OK (N checks)`, N growing with the tasks. The
whole task check took about 35 minutes in MAC-002; say so to the owner
when starting it.

## Review Focus

1. The player's folder is missing or half made and the game plays on,
   saving nothing. Expected: the folder is made before anything is read
   from it, and when it cannot be, a box names it. (Tasks 1 and 3.)
2. A path with a space or with non-ASCII letters is cut or misread on its
   way to another process: the worker's root, the restart after an
   import, the folder shown in Finder. Expected: every run of the
   platform check uses such paths. (Tasks 1, 4, 6 and 7.)
3. A box or panel opens over the fullscreen game and the player cannot
   see the pointer, or the render thread and the panel deadlock.
   Expected: the pointer check in a window and in fullscreen, and no
   report from Xcode's Main Thread Checker. (Tasks 3 and 7.)
4. A `midas.ini` from Windows is read on a Mac: CRLF line ends, `Left
   Alt`, a ROM path that starts `C:\`. Expected: every key is read, the
   ROM is then looked for in `Data`, and no key is called unknown.
   (Task 10.)
5. A download fails part way: no network, a busy server, a cancel.
   Expected: the transport reports each by name, and the row shows it
   while the game plays on. (Task 5.)

---

### Task 1: The player's folder

**Files:**
- Main: `port/src/port_macos_data.c` (new), `port/include/port_macos.h`,
  `CMakeLists.txt` (the `APPLE` source list), `port/src/main.c`
  (`portInitRootDir`, `:703-755`), `scripts/port/test_macos_host.c` and
  `.sh`, `scripts/port/macos_platform.py` (new),
  `scripts/port/test_macos_platform.py` (new), `FORK_CHANGES.md`'s entry

**Interfaces:**
- Produces:
  - `size_t portMacBundleResources(const char *exePath, char *out, size_t
    size);` When `exePath` is `<x>.app/Contents/MacOS/<name>`, writes
    `<x>.app/Contents/Resources/` and returns its length; otherwise
    returns 0 and leaves `out` alone. It reads no file.
  - `size_t portMacPlayerFolder(const char *home, char *out, size_t
    size);` Writes `<home>/Library/Application Support/Iron Sights/`,
    taking the middle part from `sysdir`, and returns its length; 0 when
    it does not fit or `home` is not absolute.
  - `int portMacMakeFolders(const char *path);` Makes `path` and every
    missing parent, mode 0755. Returns 0, or `errno`.
  - `macos_platform.py bundle EXECUTABLE FOLDER`: makes a stand-in bundle
    `FOLDER/Iron Sights.app` (the executable under `Contents/MacOS`, the
    four default files under `Contents/Resources`) for checks, since
    MAC-004's packager does not exist yet. `check` runs every case
    below it; `check --no-rom` runs those that need no ROM.
- The root on macOS, in this order: an absolute `GE_DATA_ROOT`; else the
  player's folder when the executable is in a bundle; else the
  executable's folder, as today. The first two are made when missing,
  with `ge: root: made <path>` logged.

- [ ] **Step 1: Write the failing host tests**

In `test_macos_host`: the resources path for an executable in
`/Applications/Iron Sights.app/Contents/MacOS/IronSights`, in a path
where `.app` is not the third part from the end (0), in a build tree (0),
and in a 4-byte buffer (0, unchanged); the player's folder for a home of
`/Users/José Ünï` ends `/Library/Application Support/Iron Sights/`, and
is 0 for a relative home; `portMacMakeFolders` makes three missing levels
under a folder with a space, returns 0 again when they exist, and returns
an error for a path under a regular file. Run. Expected: FAIL (no such
functions).

- [ ] **Step 2: Implement them**

In `port_macos_data.c`, which a headless build compiles too. Run.
Expected: `test_macos_host: PASS`.

- [ ] **Step 3: Write the failing platform cases**

`macos_platform.py check`, each case in its own folder under `--work`,
hidden, 300 frames of Dam: (a) the stand-in bundle with `HOME` set to
`<work>/home é テスト`: `ge: root:` names `.../Library/Application
Support/Iron Sights/`, `ge: root: made` is logged once, `midas.ini` and
`Data/Saves` are there afterwards, and a second run logs no `made`;
(b) the same bundle with `GE_DATA_ROOT` naming a folder not yet made:
the root is that folder, and it is made; (c) the bare executable in a
folder with a space: the root is beside it and nothing is made under
`HOME`. `test_macos_platform.py` tests the tool's own parsing with fake
logs. Run. Expected: (a) and (b) FAIL.

- [ ] **Step 4: Use them in `portInitRootDir`**

Inside `#if defined(__APPLE__)`. `HOME` comes from the environment, and
from the password database when it is unset. The other platforms' lines
are untouched. Run the platform check. Expected: 3 cases pass.

- [ ] **Step 5: Task check and commit**

`main`: "Keep a bundled macOS game's data in the player's folder".

### Task 2: The first run's defaults

**Files:**
- Main: `port/src/port_macos_data.c`, `port/include/port_macos.h`,
  `port/src/main.c`, `scripts/port/test_macos_host.c`,
  `scripts/port/macos_platform.py`, `FORK_CHANGES.md`'s entry

**Interfaces:**
- Consumes: `portMacBundleResources`, the root from Task 1.
- Produces: `int portMacSeedDefaults(const char *resources, const char
  *root);` Copies from `resources` into `root`:
  `gamecontrollerdb.txt` and `gamecontrollerdefault.txt` only when
  missing (a player may edit them); `midas_ini_help.txt` and
  `Data/shaders_base.txt` when missing or when their bytes differ (the
  package's own, so an update's copy replaces the old one). Each copy is
  written to a temporary name and renamed. Returns how many files it
  copied, or -1 when `resources` has none of them. This is
  `scripts/port/linux/AppRun`'s rule, kept the same on purpose.
- The bundle's layout, which MAC-004's packager must follow:
  `Contents/Resources/gamecontrollerdb.txt`,
  `gamecontrollerdefault.txt`, `midas_ini_help.txt` and
  `Data/shaders_base.txt`.

- [ ] **Step 1: Write the failing tests**

Host tests: an empty root gets four files; a second call copies none; an
edited `gamecontrollerdb.txt` is kept; a changed `Data/shaders_base.txt`
in the resources replaces the root's; resources without the files give
-1 and write nothing. Platform case (d): the stand-in bundle's first run
logs `ge: root: 4 default file(s) copied`, `mappings from
gamecontrollerdb.txt`, `ge: shaders: 89 from shaders_base.txt`, and no
`ge: hitch:` line of Dam's first frames names `shaders`; its second run
logs `0 default file(s) copied`. Run. Expected: FAIL.

- [ ] **Step 2: Implement, and call it**

From `portInitRootDir`, after the root is made and before anything reads
it, when the executable is in a bundle and `GE_ICON_WORKER` is unset (the
worker has a root of its own and needs none of the four). A failure is
logged and the game goes on. Run. Expected: PASS, 4 platform cases.

- [ ] **Step 3: Task check and commit**

`main`: "Copy a bundled macOS game's default files on first run". The
entry records the 18 programs and 20.6 ms Dam's first frame costs
without the list.

### Task 3: The messages a Mac player reads

**Files:**
- Main: `port/src/romdata.c` (`:1556-1598`), `port/src/video.c`
  (`portShowErrorBox`, `:2721`; `videoIniWritableCheck`, `:5084`),
  `port/src/libultra_shim.c` (a weak stub), `scripts/port/macos_no_rom.sh`,
  `scripts/port/macos_platform.py`, `FORK_CHANGES.md`'s entry

**Interfaces:**
- Produces: `int portShowErrorBoxChoice(const char *title, const char
  *text, const char *choice);` in `video.c`: the error box with two
  buttons, `choice` and Quit. Returns 1 when the player pressed `choice`;
  0 for Quit, for a closed box, and at once where `portShowErrorBox`
  returns at once (`GE_FRAMES`, `GE_NOMSGBOX`). A headless build's stub
  returns 0.
- Consumes: `portOpenFolder` (`port/fast3d/about.cpp:50`, unchanged),
  which opens a folder through SDL with spaces and other bytes escaped.

- [ ] **Step 1: Extend the no-ROM check (failing)**

`macos_no_rom.sh` runs in a folder whose name has a space, and for a
video build sets `GE_NOMSGBOX=1`; on macOS it requires that the message
names the folder's full path and does not contain "drag one onto the
game". Platform case (e), `--no-rom`: the stand-in bundle with no ROM
exits 3, the folder `.../Iron Sights/Data` exists afterwards, and the
message names it. Run. Expected: FAIL on the sentence.

- [ ] **Step 2: The macOS box**

In `romdata.c`, inside `#if defined(__APPLE__)`: the three messages
without the "drag" sentence (MAC-004 may give the bundle a way to take a
dropped ROM; until then the sentence is false), shown with
`portShowErrorBoxChoice(..., "Show in Finder")`; on 1,
`portOpenFolder(dir)`; then `exit(3)` as today. The other platforms keep
their text and their one-button box. Run. Expected: PASS.

- [ ] **Step 3: The unwritable-folder box**

`videoIniWritableCheck`'s text names `C:\Games` and Windows' Controlled
Folder Access. Inside `#if defined(__APPLE__)` it names the folder the
game tried (`portRootPath("")`) and says its settings and saves will not
be kept. Platform case (f): a root whose folder is read-only (mode 0555)
logs `ge: midas.ini: the game folder is not writable` and plays.

- [ ] **Step 4: See the box (visible, announced, about 10 s)**

The stand-in bundle with no ROM and `HOME` in the work folder: the box
appears before any window; the pointer is drawn; "Show in Finder",
pressed through System Events by its name, opens the `Data` folder (a
Finder window, which the step closes) and the game exits 3. If the
button cannot be pressed that way, record it and leave the press to the
owner's list (Task 11).

- [ ] **Step 5: Task check and commit**

`main`: "Say where the ROM goes on macOS and offer to show the folder".

### Task 4: The mark, and CI's bundle check

**Files:**
- Main: `.github/workflows/windows-release.yml` (`macos-arm64-tests`),
  `scripts/port/macos_harnesses.sh` if the new Python test is not picked
  up by it, this plan, `FORK_CHANGES.md`'s entry

- [x] **Step 1: Check the MAC-002 mark**

The mark is 14ca8a2 (the laptop's landing). `git -C W merge-base
macos/strict main` prints it, or a later commit of `main` once `main` has
been merged into the branch again; `git -C W diff --name-only
main..macos/strict` then lists only this plan's strict-tier files.

- [x] **Step 2: CI runs what needs no ROM**

The `macos-arm64-tests` job, after its headless build: `python3
scripts/port/macos_platform.py check build/mac/headless/IronSights
--no-rom --work "$RUNNER_TEMP/mac platform"` (cases (e) and the
folder-making halves of (a) and (b), which stop at the no-ROM exit) and
`python3 scripts/port/test_macos_platform.py`. Expected locally: `OK`.

- [ ] **Step 3: Commit, push, read CI**

`main`: "Check the macOS player's folder in CI". Read the job's result
before going on; it is not polled.

### Task 5: Downloads

**Files:**
- Branch: `port/fast3d/enhanced_fonts_http.cpp` (`:13`, `:23`,
  `:149-166`, `:245-265`), `scripts/port/test_http_transport.sh`,
  `scripts/port/test_http_transport.cpp`,
  `scripts/port/http_fixture.py` (all three new),
  `.github/workflows/windows-release.yml` (the harness's line),
  `FORK_CHANGES.md`'s entries

**Interfaces:**
- Consumes: `enhanced_fonts_download::platform_transport()` and
  `platform_stream_transport()` (`enhanced_fonts_download.h:110-120`),
  unchanged.
- Produces: `http_fixture.py PORTFILE`: a server on `127.0.0.1` at a port
  it writes to `PORTFILE`, serving `/ok` (a known body), `/moved` (302 to
  `/ok`), `/missing` (404), `/busy` (503 with `Retry-After: 7`), `/big`
  (2 MiB) and `/slow` (a body that never ends).

- [ ] **Step 1: Write the failing harness**

`test_http_transport.sh` sources `harness_widths.sh`, runs at every width
it offers, compiles `enhanced_fonts_http.cpp` with the driver, starts the
fixture and requires: `/ok` and `/moved` return the body through both
transports; `/missing` fails with `Server error 404`; `/busy` fails with
`retry_after` 7; `/big` fails the fetch with `File too large` and streams
whole; `/slow` ends within 2 s of the cancel flag being set; a closed
port fails with `No connection`. Where the transport is empty (a Linux
host without libcurl) it requires exactly that and says so; on macOS an
empty transport is a failure. Run on the Mac. Expected: FAIL (empty). Run
in the aarch64 container. Expected: PASS, which shows the harness is
right before the code changes.

- [ ] **Step 2: Let macOS take the libcurl path**

The four guards gain `defined(__APPLE__)`, and inside `load_curl` an
`__APPLE__` branch opens `/usr/lib/libcurl.4.dylib` by its full path: it
is the system's own library, and a bare name could find another one
first. Run. Expected: PASS on the Mac; `unifdef -U__APPLE__` unchanged.

- [ ] **Step 3: Nothing downloads unasked, and the updater stays off**

Platform case (g): a run whose `midas.ini` has `[updates]
mode=automatic`, with `GE_FONTPACK_BASE_URL` and `GE_HDPACK_BASE_URL`
naming the fixture. Required: the updater's line gives its reason for
doing nothing (`a local build never updates`), and the fixture's own log
shows no request, since no pack is fetched before the player consents.

- [ ] **Step 4: A pack through the game, if a script can ask for it**

Find whether a scripted run can press the Enhanced row and the HD
textures row (`port/src/port_hd_download.c`,
`enhanced_fonts_download.cpp:400-470`). If it can, case (g2) installs
each from the fixture into a root with a space and requires the files
and the row's "ready" state. If it cannot, record that and leave both
downloads to the owner's list; no hook is added to the game for it.

- [ ] **Step 5: Task check and commit**

Branch: "Download on macOS through the system's libcurl". The commit
names the harness in the workflow on a line without `--web`.

### Task 6: The weapon icon worker

**Files:**
- Main: `port/src/port_macos_data.c`, `port/include/port_macos.h`,
  `port/src/main.c`, `scripts/port/test_macos_host.c`,
  `scripts/port/macos_platform.py`, `FORK_CHANGES.md`'s entries
- Branch: `port/fast3d/weapon_worker.cpp` (`:4`, `:23`, `:188`, `:215`,
  `:244`), `port/fast3d/weapon_cache.cpp` (`:361`, `:435`)

**Interfaces:**
- Produces: `void portMacDieWithParent(void);` Arranges, once, for this
  process to exit with status 1 as soon as its parent does (a libdispatch
  process source on the parent's id), and exits at once when the parent
  is already gone. It is what `PR_SET_PDEATHSIG` does for the Linux
  worker.

- [ ] **Step 1: Write the failing tests**

Host test: a child that calls `portMacDieWithParent` and sleeps is gone
within a second of its parent being killed. Platform cases, with
`GE_ICON_CACHE_DIR` in a folder with a space: (h) `GE_ICON_CACHE_FORCE=1`
prepares in the foreground: a cache file of the right name exists, and
the next run logs `ge: icons: reusing validated cache`; (i)
`GE_ICON_CACHE_BACKGROUND=1` over 1,200 frames logs `ge: icons:
background preparation ready`, and while the worker lives `lsappinfo`
never reports it as `Foreground`; (j) a game killed with `SIGKILL` while
its worker runs leaves no `IronSights` process a second later. Run.
Expected: FAIL (`native preparation available on Windows and Linux`).

- [ ] **Step 2: The main-side half**

`portMacDieWithParent`, called from `main` inside `#if
defined(__APPLE__)` when `GE_ICON_WORKER` is set. Host test passes.

- [ ] **Step 3: The branch's half**

`__APPLE__` joins `__linux__` at the four guards; `<sys/prctl.h>` and the
`prctl` call stay Linux's; the worker's own path comes from
`portMacExecutablePath`; and on macOS its environment gains
`SDL_MAC_BACKGROUND_APP=1`, so the worker has no Dock icon and cannot
take the keys from the game. The About text for "unsupported" is not
reached on macOS any more and is left as it is. Run. Expected: cases (h)
to (j) pass; `unifdef -U__APPLE__` unchanged for both files.

- [ ] **Step 4: What it costs the game**

A hidden run at the shipped tick with the background preparation, and
one with a ready cache: compare their `ge: hitch:` lines for the seconds
the worker lives. Record both in FORK-093. A stall the worker causes is
a finding for the owner, with `GE_ICON_STAGE=1` (the in-process way the
browser uses) as the measured alternative; it is not switched here.

- [ ] **Step 5: Task check and commit**

`main`: "End the macOS icon worker with its game". Branch: "Prepare the
weapon icons on macOS".

### Task 7: The file pickers

Written for decision 2, as accepted: AppKit's own panels.

**Files:**
- Main: `port/src/port_macos_panel.c` (new, video builds only),
  `port/include/port_macos.h`, `CMakeLists.txt`, `port/src/video.c` (a
  test hook), `scripts/port/macos.md`, `FORK_CHANGES.md`'s entries
- Branch: `port/fast3d/save_transfer.cpp` (`chooseFile`, `:203-229`)

**Interfaces:**
- Produces: `int portMacChooseFile(int exporting, const char *message,
  const char *folder, const char *name, void *nsWindow, char *out,
  size_t size);` Runs an `NSSavePanel` (exporting) or `NSOpenPanel`,
  limited to `.json`, starting in `folder` with `name` suggested, modal
  on the main thread. Returns 1 with the chosen path in `out`, 0 when the
  player cancelled, -1 when the panel could not be made or the path does
  not fit. The save panel adds `.json` and asks before replacing a file
  itself.
- Produces: `GE_SAVE_TRANSFER_PROBE=export|import`, macOS only, a test
  run's hook beside `GE_WINDOW_EXERCISE` in `video.c`: after 300 frames
  it calls `portSaveTransferRequest` once.

- [ ] **Step 1: The premise (visible, announced, about 2 minutes)**

Write the function and the hook, and call the function from `chooseFile`
inside `#ifdef __APPLE__` in `W`. With `HOME` in the work folder, in a
640x480 window and then in the system's fullscreen, each with the render
thread on and once under Xcode's Main Thread Checker: the Export panel
opens over the game; the game's window is still drawn; with real mouse
movement the pointer is drawn while the panel is up; Escape, posted to
the game once it is checked frontmost, closes it; the pointer is hidden
again; the checker reports nothing; the log has no `render thread stop:
waiting`. **If the panel cannot be made sound here, stop and return to
the owner with decision 2's alternative.**

- [ ] **Step 2: Export, end to end (visible, about 30 s)**

The same run with Return in place of Escape: a backup named
`iron-sights-saves-<time>.json` is in the work folder's home, it passes
`test_save_transfer.py`'s reader, the "Save backup exported" box is
dismissed with Return, and `.save-transfer-folder` in the root holds the
folder. A second export to the same name is asked about by the panel
itself.

- [ ] **Step 3: Import is the owner's**

Choosing a file needs typing a path into the panel. The Import panel is
opened and cancelled as in Step 1; choosing, confirming and the restart
(`execv` of the executable's own path, `save_transfer.cpp:133`) are on
the owner's list.

- [ ] **Step 4: Task check and commit**

`main`: "File panels for the macOS save transfer". Branch: "Choose save
backups on macOS with the system's panels". The guide gains the hook and
the visible check's commands.

### Task 8: The four recorded defects

Not macOS-only: the Linux builds compile these lines, and no Windows
build does. Each is fixed test-first where a harness can reach it.

**Files:**
- Branch: `port/fast3d/save_transfer.cpp` (`:27`, `:66`, `:95-99`,
  `:227`), `port/fast3d/posix_dialog.cpp` (`:84-93`),
  `port/fast3d/posix_dialog.h`, `scripts/port/test_posix_dialog.sh` and
  `.cpp`, `WHATS_NEW.md`, `FORK_CHANGES.md`'s entries (FORK-092 and
  FORK-093)

**Interfaces:**
- Produces: `bool posix_dialog::addedExtensionNeedsQuestion(const
  std::string &typed, const std::string &extension, bool exists);` True
  when the game is about to add `extension` to a name the player typed
  without one and a file of the longer name exists: the picker asked
  about the name as typed, not about this file.

- [ ] **Step 1: The helper that outlives its tool (failing case first)**

`test_posix_dialog.sh` gains a fake zenity that starts `sleep 30` in the
background with the tool's stdout, prints a path and exits. Expected
today: the run returns only after 30 s (FAIL, on a 3 s deadline). Fix:
the read loop also ends once the tool has exited and nothing more is
readable. Expected: PASS within a second, with the chosen line.

- [ ] **Step 2: The name typed without `.json` (failing case first)**

Test the helper's four cases. Then in `chooseFile`: when it is true, ask
"Replace it?" through the game's own question (SDL's box, else the
dialog tool, as `confirmImport` does); No returns to "nothing chosen".
macOS's panel adds the extension itself, so this is reached on Linux.

- [ ] **Step 3: A success that is reported as an error**

`rememberFolder` (`:95-99`) uses the `std::error_code` form of
`fs::absolute` and gives up quietly; nothing after `savebackup::write`
can throw before the success message.

- [ ] **Step 4: One guard for one type**

`:27` includes `SDL_syswm.h` under `__has_include(<X11/Xlib.h>)` and
`:66` uses its type under `SDL_VIDEO_DRIVER_X11`. Both read one macro
defined once, true when both hold.

- [ ] **Step 5: Check on Linux and Windows**

In the aarch64 and x86_64 containers: `test_posix_dialog.sh`,
`test_save_transfer.sh`, and the video gate. `compare_win32.py`:
identical. On the Mac: both harnesses.

- [ ] **Step 6: Task check and commit**

Branch: "Fix four save transfer defects the 64-bit review recorded".
`whats_new.py add` for each fix a Linux player could have met (the
replaced backup; the export reported as failed; the dialog that would
not end), each ending `(FORK-092)`.

### Task 9: The About dialog names the platform

Written for decision 3, as accepted: every build.

**Files:**
- Main: `port/include/port_build_arch.h`, the harness that covers
  `portBuildArchitecture` (or a new case in `test_macos_host.c` and one
  host-independent harness), `FORK_CHANGES.md`'s entries
- Branch: `port/fast3d/about.cpp` (`:80-83`), `WHATS_NEW.md`

**Interfaces:**
- Produces: `static inline const char *portBuildPlatform(void)` in
  `port_build_arch.h`: `"Windows"`, `"Linux"`, `"macOS"`, `"Web"`, else
  `"unknown"`, from the compiler's predefined macros only.

- [ ] **Step 1: Failing test, then the function**

Each host's harness requires its own name and a non-empty architecture.

- [ ] **Step 2: The line**

`about.cpp`'s text gains `Platform: <platform> <architecture>` after
`Builder:`, for example `Platform: macOS aarch64` and `Platform: Windows
i686`. `text[2400]` has room.

- [ ] **Step 3: Check**

`compare_win32.py`: differs in `portAboutOpen` and its strings and
nothing else; record the function list it prints. The Linux gate. On the
Mac, visible and announced (about 10 s): the About box over a windowed
game shows the line, the pointer is drawn over it and hidden after
Escape.

- [ ] **Step 4: Task check and commit**

`main`: "Name the platform a build was made for". Branch: "Show the
platform and processor in About", with its `WHATS_NEW.md` line ("Added
the platform and processor type to About / Build Info (FORK-093)").

### Task 10: Settings from another platform, and the green button

Written for decision 4, as accepted: the two macOS-only items of the
four MAC-002 handed on.

**Files:**
- Main: `port/src/video.c` (`sSepKeyNames` and `videoParseBindValue`,
  `:1845`, `:2264`; the window exercise, `:5638`),
  `port/src/port_macos_panel.c`, `port/include/port_macos.h`,
  `scripts/port/macos_platform.py`, `FORK_CHANGES.md`'s entry
- Branch: `port/fast3d/gfx_sdl2.cpp` (the window event handler and the
  fullscreen state)

**Interfaces:**
- Produces: on macOS, a bind name of `Left Alt`, `Right Alt`, `Left GUI`,
  `Right GUI`, `Left Windows` or `Right Windows` is read as the Option or
  Command key in that place. Names are still written as SDL gives them
  on the Mac, which is what the bind screen shows.
- Produces: `void portMacWindowToggleFullScreen(void *nsWindow);` (a
  video build): sends the window the system's own toggle, what the green
  button sends. The window exercise uses it for one of its changes when
  `GE_WINDOW_EXERCISE_SYSTEM=1`.

- [ ] **Step 1: A Windows `midas.ini` (failing case first)**

Platform case (k): a `midas.ini` with CRLF line ends, a bind of `Left
Alt`, `[data] rom=C:\Games\ge.z64` and three display keys changed from
their defaults. Required: no `unknown key name` line; the three keys'
values in the log; the ROM line shows the `C:\` path refused by name and
the ROM then found through `GE_ROM`. Run. Expected: FAIL on `Left Alt`.
Add the alias read inside `#if defined(__APPLE__)`. Expected: PASS.

- [ ] **Step 2: Record the direction that is not fixed**

A `midas.ini` written on a Mac holds `Left Option`, which Windows and
Linux log as unknown. Reading it there changes those builds; it is
recorded in FORK-093 as an open item for the owner, with this step's
finding of which builds differ (SDL names the Windows key `Left Windows`
on Windows and `Left GUI` on Linux already).

- [ ] **Step 3: The green button (visible, announced, about 20 s)**

With the exercise's new change, a windowed 800x600 game goes fullscreen
by the system's toggle and back, and quits. Expected today (FAIL): the
saved window size is the display's, or the Display Mode key says
Windowed while fullscreen. Fix in `gfx_sdl2.cpp` inside `#ifdef
__APPLE__`: when the window's size changes, the game's fullscreen state
follows `portMacWindowIsFullScreen`, and a fullscreen size is never kept
as the windowed size. Expected: after the round trip the saved size is
800x600 and the mode Windowed; quit while in it, the mode saved is
Borderless. Once more under the Main Thread Checker: no report.

- [ ] **Step 4: Task check and commit**

`main`: "Read another platform's key names on macOS". Branch: "Follow
the macOS green button's fullscreen".

### Task 11: The whole check, the guide, and the hand-overs

**Files:**
- Main: `scripts/port/macos.md`, `scripts/port/native_64bit_rules.md`
  (the macOS sections), `scripts/port/macos_plan.md` (status table, the
  MAC-003 paragraph, "Needed from the owner"), this plan,
  `scripts/port/test_harness_widths.sh` if a list there needs a line,
  `FORK_CHANGES.md`'s entry

- [ ] **Step 1: The sanitizer build**

`build/mac/san-video` runs the platform check and the 20 missions with
no report under MAC-001's decision 2 checks.

- [ ] **Step 2: The whole check at the tip**

About three hours (MAC-002's ran 18:27 to 21:18); tell the owner when it
starts. The task check; the play sets hidden (`OK: 119 of 119 cases`);
the comparison against aarch64 Linux under the default profile and
`--profile all` (`sim` 38, `gfx` 38, `snd` 24 identical); verification
9: the x86_64 and aarch64 play sets and gates in the containers at the
commit of `main` the branch holds; `compare_win32.py commits <MAC-002's
mark> macos/strict` differing only as Tasks 8 and 9 say; the late-load
audit of Dam and Runway against MAC-002's figures (no new kind); CI
green on `main`.

- [ ] **Step 3: The guide and the rules**

`macos.md` gains "Platform features": the root's three cases, the
stand-in bundle, the platform check, the hooks, what a visible check
needs. `native_64bit_rules.md`'s macOS sections gain the rules a later
session must keep: no automated run touches the owner's player's folder
or icon cache; a new file the game expects in its root joins
`portMacSeedDefaults` and the packager's list; a box or panel is checked
with real mouse movement in a window and in fullscreen.

- [ ] **Step 4: The owner's list (about 20 minutes)**

*As the owner reported (2026-12-07).* "I tested almost everything you
mentioned and it all just about works", with one fault: the weapon could
not be changed while sprinting, that is, with Shift held. The cause was
the system's, not an item's: with a Shift key down macOS gives a wheel
turned up or down as a sideways one, and the game read only up and down
(FORK-093, "The wheel with Shift held"; fixed in 798c7a8, with a test).
Asked which items were skipped or differed, the owner answered "All
fine, mark Done". Not recorded: the items one by one, and a retry of the
wheel after the fix. The two folders' names in `~/Library/Application
Support` are as item 7 leaves them (an `IronSights (MAC-003 list)`
beside the owner's own cache, and no `(before MAC-003 list)` folder).

Written into this plan from what the tasks left to a person: the plan's
six items, each with what the tasks added to it. Everything automated
has passed; this is what only a person at the Mac can see. Items 2 to 6
need the strict-tier half, so the game is built from the branch's tree,
and started from Terminal as the stand-in bundle, which is shaped like
the app (MAC-004 makes the real one). The build takes about 4 minutes
from clean on this Mac and does nothing when the tree is current; the
two downloads of item 3 take their own time on top of the 20 minutes
(about 150 MB for the HD textures and 250 KB for the Enhanced font, each
size shown on its page before Download).

```bash
cd /Users/peterryszkiewicz/Repos/Iron-Sights-macos-strict
cmake --build build/mac/video
python3 scripts/port/macos_platform.py bundle build/mac/video/IronSights build/mac/owner
APP="build/mac/owner/Iron Sights.app/Contents/MacOS/IronSights"
"$APP" 2>&1 | tee build/mac/owner/run1.log
```

Leave `GE_ROM`, `GE_DATA_ROOT` and `HOME` unset: this run uses your own
player's folder, `~/Library/Application Support/Iron Sights`, and your
weapon icon cache, `~/Library/Application Support/IronSights`, as a
player's game would. Before the first start, move both aside if they
exist, so that item 1 sees a first start and item 4 sees the icons
prepared (with a cache in place the icons show at once, and item 4's
first half cannot be seen). Paste this whole into Terminal; it never
moves a folder onto a name that exists, and if a `(before MAC-003 list)`
folder is left from an earlier attempt it changes nothing for that
folder and says so:

```bash
cd ~/"Library/Application Support"
for d in "Iron Sights" IronSights; do
  if [ -e "$d (before MAC-003 list)" ]; then
    echo "$d (before MAC-003 list) already exists: an earlier attempt was not finished."
    echo "  Run the closing block of item 7 first, or look at the two folders. $d is left as it is."
  elif [ -e "$d" ]; then
    mv -n "$d" "$d (before MAC-003 list)" && echo "$d moved aside to $d (before MAC-003 list)"
  else
    echo "no $d: nothing to move aside"
  fi
done
cd - >/dev/null
```

Run it once, before the first start: run again after the game has made
its folders, it would take a test folder for yours. Item 7 puts them
back. The game has a Dock icon of its own,
as the app will. For each later start use the last line again with a new log
name. Anything other than what an item says is worth a note with its log.

1. **The first start, with no ROM** (about 3 minutes). Before any window,
   a box says the ROM goes in the game's Data folder and names
   `/Users/<you>/Library/Application Support/Iron Sights/Data` on a line
   of its own, with the buttons Show in Finder and Quit; nothing about
   dragging a ROM onto the game. Move the mouse over the box: the
   pointer is drawn. Press Show in Finder: Finder opens that `Data`
   folder and the game ends. The log has `ge: root: made` and `ge: root:
   4 default file(s) copied`. Copy the US ROM into that `Data` folder and
   start again: the game plays, and the log has `0 default file(s)
   copied`. Report the box's text if it differs, a missing Finder window,
   or a second start that does not find the ROM.
2. **Export and Import, in fullscreen** (about 6 minutes). A new
   `midas.ini` starts in the system's fullscreen; once a save exists, go
   to the file-select screen and click Export.
   - The panel opens over the game, on the game's own Space, and the
     picture stays drawn behind it. Move the mouse: the pointer is drawn
     over the panel and over the picture beside it.
   - The suggested name is `iron-sights-saves-<date and time>.json`,
     with `.json` shown, in your home folder. Type a `` ` `` into the
     name and delete it: when the panel closes the console does not open.
   - Press Return to save, then Return again for the box that says the
     backup was exported. The file-select screen must not open Export
     again (if it does, the fix is `SDL_ResetKeyboard` after the panel and
     the box, on the branch). The pointer is hidden again over the game.
   - Export again under the same name: the panel asks; press Replace. The
     panel starts in the folder of the last export.
   - Click Import, choose the file, confirm the question: the game
     restarts with the saves as they were.
   - Press Option-Return for a window and open Export once more: the
     pointer is drawn over the panel; Escape closes it, saving nothing.
   Report where the panel opened, a pointer not drawn or not hidden
   again, a picture gone black, or a step that did something else.
3. **The Enhanced font and the HD textures** (about 4 minutes, plus the
   downloads). **These two download from the real hosts: only you start
   them.** In Gameplay > Iron Sights > System, open Enhanced Fonts and
   press Download (the page is the consent: it names the pack, its size
   and its source); then open HD Textures and press Download. Each shows
   its progress on its page while the game goes on, and then shows (the
   Enhanced letters; the HD textures in the next stage); a finished
   download sets the Fonts row (Original or Enhanced) and the Texture
   Pack row by itself, and the Fonts row then switches between the two.
   On one of the two pages press Remove Enhanced Fonts (or Remove HD
   Textures), press Download again and Cancel Download part way: the
   page says so, and Download starts it again and it finishes (a failure
   offers Retry Download). Report an error's text and the log's lines
   about the download.
4. **Weapon icons** (about 2 minutes, in the same runs). On the first
   start with the ROM the weapons show their names, and their icons from
   the next mission on; About / Build Info then says the icons were
   prepared from the ROM. While they are prepared there is no second
   icon in the Dock. Report a second Dock icon, or icons that never come.
5. **About / Build Info** (about 1 minute). In Gameplay > Iron Sights >
   System, open About / Build Info: `Platform: macOS aarch64` is on the
   line under `Builder:`, and nothing else in the box moved. The pointer
   is drawn over the box and hidden again after Escape. Each link opens
   the browser. Report the box's text if it differs.
6. **The green button and Option-Return** (about 4 minutes). From a
   window, click the green button: the window goes into its own Space
   with the system's animation, the picture keeps drawing, nothing
   flickers or goes black, and the pointer is hidden over the game; the
   Display Mode row says Borderless. Click it again (or press
   Control-Command-F): the window comes back at its size and in its
   place. Press Option-Return in and out, then the green button again,
   in turn: each works from wherever the other left it. Quit while in
   the green button's fullscreen: the next start is fullscreen. Bind a
   control to Option on the Rebind Inputs page (the Mouse and Keyboard
   device), quit and start again:
   the control is still bound to Option. With Fullscreen (exclusive)
   chosen as the Display Mode the game does not follow the green button;
   that is known, not a finding. Report a window that comes back
   elsewhere or at the display's size, flicker or black, a visible
   pointer over the fullscreen game, or a bind that is lost.

7. **Put your folders back** (about 1 minute). The test's player's
   folder holds the ROM copy, `midas.ini`, the saves and the backups'
   last folder; the test's icon cache holds the icons it prepared. Paste
   this whole into Terminal. For each folder that was moved aside it
   moves the test's folder to `(MAC-003 list)` and renames yours back; it
   refuses, changing nothing for that folder, when a `(MAC-003 list)`
   folder already exists; run again, it finds nothing to do:

   ```bash
   cd ~/"Library/Application Support"
   for d in "Iron Sights" IronSights; do
     if [ ! -e "$d (before MAC-003 list)" ]; then
       echo "no $d (before MAC-003 list): nothing to put back for $d"
     elif [ -e "$d (MAC-003 list)" ]; then
       echo "$d (MAC-003 list) already exists: nothing changed for $d."
       echo "  Move or delete that folder, then run this again."
     else
       if [ -e "$d" ]; then
         mv -n "$d" "$d (MAC-003 list)" && echo "the test's $d moved to $d (MAC-003 list)"
       fi
       if [ -e "$d" ]; then
         echo "$d could not be moved: nothing else changed for $d"
       else
         mv -n "$d (before MAC-003 list)" "$d" && echo "your $d is back"
       fi
     fi
   done
   cd - >/dev/null
   ```

   A folder you did not have before the list (it says "nothing to put
   back") stays where the test made it: it is your player's folder or
   icon cache from now on, or you may delete it. Delete the
   `(MAC-003 list)` folders when you no longer want what is in them, and
   `build/mac/owner` in the branch's tree. An export through the panel
   added its folder to the system's Recent Places for save panels, as any
   app's does.

- [ ] **Step 5: Hand over to the laptop**

Fill in the section below, set the status row to "Ready for the laptop",
delete `W/build/mac/platform` and the other run output, and commit.

```bash
git commit -m "MAC-003: ready for the laptop"
```

#### Hand-over to the laptop session (written 2026-12-06)

MAC-002's half landed at 14ca8a2, so this session lands MAC-003's alone:
everything `macos/strict` holds that `main` does not. The branch is on
`origin`, current with `main` by merges and never rebased; review the
tip of `macos/strict` when this is read. Nothing on it was compared
against the hand gallery: this Mac cannot render it, its hook passed each
strict commit with `midas.galleryDefer`, and `review/hand-gallery` was not
touched here.

**What the laptop does** (steps 1, 2 and 4 of MAC-002's list,
[there](macos_mac_002.md#hand-over-to-the-laptop-session-written-2026-11-28)):

1. `git fetch origin && git switch macos/strict` (or a worktree), and
   merge `origin/main` into it if `main` has moved.
2. `python scripts/port/hand_gallery.py generate`, review the changed
   images, and commit the gallery **on the branch**.
3. `git switch main && git merge --ff-only macos/strict && git push`.
   The merge brings the branch's two CI lines to `main` with the files
   they run, as intended: `bash scripts/port/test_http_transport.sh`
   (the harness job) and `python3
   scripts/port/test_macos_platform_strict_cases.py` (the
   `macos-arm64-tests` job).
4. Afterwards a session on the Mac rebuilds `main`'s macOS trees, runs
   the platform check there (`macos_platform: OK (13 checks)` with the
   ROM), and marks the MAC-003 row Done once the owner's list (Step 4) is
   through. *Done: the check on 2026-12-06, the row on 2026-12-07.*

No benchmark is owed: nothing here runs in a frame. The follow of the
green button runs on window events only and only on macOS; Tasks 8 and
9 run when a button is pressed or a dialog opens; the What's New list is
compiled-in text.

**Checks for the laptop, on Windows and in WSL** (no Mac can make them):

1. On Windows: About / Build Info shows `Platform: Windows i686` under
   `Builder:`, and nothing else in the dialog moved. What's New lists the
   three Fixed lines for Linux's Export and file chooser and the Added
   line for About.
2. In WSL, with a real zenity: Export a save typing a bare name that
   already exists with `.json`: asked once more, and No keeps the old
   file; a plain Export says nothing failed; an Import still works, and
   the chooser lets the game go on as soon as a file is chosen.
3. On Windows: bind a control to the Application (context menu) key and
   another to the Windows key on the bind screen, and read which names
   the game writes to `midas.ini` (or `Data/Devices/kbm.gedevice`), then
   start again and see whether both binds are kept. If the Application
   key is written as `Menu`, a Mac probably reads that name as SDL's
   separate Menu key, silently; this was not verified here, since the Mac
   has no Windows SDL (FORK-093, Task 10's record).
4. On Windows, and on Linux if one is at hand: in a window, choose
   another Resolution on the Video page, beside Display Mode (the game
   sets the size and centres the window), go fullscreen with Alt-Enter and back, and
   quit. Whether the window comes back to the place the game set, and
   whether `midas.ini` saves that place or the one from before, is
   unchecked: on macOS SDL kept the old place until `gfx_sdl2.cpp`
   remembered the one the game set (Task 10), and SDL's window events are
   shared. This branch leaves Windows and Linux as they were; a stale
   place there is an open item for the owner.

**Every strict-tier file this plan changes, and who compiles the
change** (confirmed against `git diff --stat main macos/strict --
port/fast3d` on 2026-12-06: these eight files and no other):

| File | Change | Compiled by |
|---|---|---|
| `port/fast3d/enhanced_fonts_http.cpp` | macOS takes the libcurl path, opening the system's library by its full path (Task 5) | macOS only |
| `port/fast3d/weapon_worker.cpp`, `weapon_cache.cpp` | macOS starts the worker as Linux does, without `prctl`, with no Dock icon (Task 6) | macOS only |
| `port/fast3d/save_transfer.cpp` | the system's panels (Task 7) | macOS only |
| `port/fast3d/save_transfer.cpp`, `posix_dialog.cpp`, `posix_dialog.h` | the four recorded defects (Task 8) | **Linux and macOS; no Windows build.** The Linux packages' Export and their dialog runner change. The Windows program still changes, through the What's New list: Task 8's three Fixed lines, which every build compiles into `port_whats_new.c` (FORK-117) |
| `port/fast3d/about.cpp` | the platform line (Task 9) | **every build: the owner's decision 3.** The Windows program differs in `portAboutOpen` and, through Task 9's Added line, in the What's New list |
| `port/fast3d/gfx_sdl2.cpp` | the fullscreen state follows the system's toggle; on leaving it the kept windowed size and place are put back; a size the system's fullscreen gave is never kept as the window's; `gfx_sdl_set_dimensions` keeps the place and size the game set; the follow is announced to the exit save only with the callback (Task 10) | macOS only |

Also on the branch and not strict tier, there because they need the
files above or record them: the two CI lines in
`.github/workflows/windows-release.yml`;
`scripts/port/macos_platform_strict_cases.py` and its test (cases (h) to
(j)); `scripts/port/test_http_transport.sh` and `.cpp`;
`scripts/port/test_posix_dialog.sh` and `.cpp`;
`scripts/port/save_transfer.md`; the four `WHATS_NEW.md` lines of
2026-12-06; and the branch's records in FORK-019, FORK-020, FORK-052,
FORK-053, FORK-092 and FORK-093 ("MAC-003's strict-tier half").

*As carried out on the laptop (2026-12-06):* steps 1 to 3, at the
branch's tip da2a1a2, which held `main` as it then was (d6ce6ec). The
gallery regenerated with no image cell changed, and `main` was
fast-forwarded to the branch and pushed. No benchmark was run: the diff
under `port/fast3d` bears out that nothing here runs in a frame on
Windows or Linux. Of the four checks: 1 was made on the real dialog
(`Platform: Windows i686` under `Builder:`); 2 in part, the game's own
zenity argument lists against WSL's zenity 4.0.1, but not the game with a
name typed; 3 was answered from SDL's names and a run of the game (a
Windows bind to the Application or a Windows key does not survive a
restart; see the open items); 4 at SDL's level only (another Resolution
is remembered on Windows). FORK-093, "The laptop's session for MAC-003",
has what ran and what was not looked at by hand. Step 4, the Mac's check
on `main`, was made on 2026-12-06 at dbd9978 and passed (`macos_platform:
OK (13 checks)` with the ROM); marking the row Done waits for the owner's
list.

---

## What this plan does not do

- It makes no app bundle, icon, `Info.plist` or disk image, and pins no
  SDL2: MAC-004. Its stand-in bundle is a folder for checks.
- It does not let a ROM be dropped on the app or chosen in a panel, and
  adds no "try again" to the no-ROM box.
- It does not report crashes, sign anything, or give macOS an updater.
- It does not make a `midas.ini` written on a Mac readable on Windows or
  Linux, make Baked Lighting's sort stable on the other builds, or
  change the pacing at `tickhz=60` on a 120 Hz display: each changes a
  shipped build and is left with the owner (decision 4).
- It does not move the weapon icon cache out of SDL's folder.
- It does not download the font or texture packs in an automated run.
- It lands nothing strict-tier on `main` and does not touch
  `review/hand-gallery`.

## Decisions for the owner

**The owner accepted all four recommendations on 2026-12-05** ("I accept
all four"), in the session that wrote this plan. They are kept here as
put, each with the alternative that was not taken; the tasks are written
for the recommendations. Decision 1 was overtaken the same day, before
any task started: the laptop landed MAC-002's half at 14ca8a2, so there
is no unlanded half to build on and MAC-003 gets a laptop session of its
own ("Landing" above). Decision 2 corrects a drafting call of the macOS
plan and returns to the owner if Task 7's first step finds its premise
false; decision 3 changes every build's About dialog; decision 4 takes
two items beyond the milestone's listed scope and leaves two with the
owner.

1. **Build it now, on top of MAC-002's unlanded half.** MAC-003's
   strict-tier work needs MAC-002's, which waits for a laptop session.
   *Recommended:* start now. Its files outside the strict tier land on
   `main` as they are finished, its strict-tier files join
   `macos/strict` after a recorded mark, and one laptop session can then
   land both milestones with one gallery regeneration. The macOS plan
   allows it ("later milestones may be worked there before it lands")
   and expected two landings; this makes one likely. The cost is a
   larger branch to review at the laptop, in two parts by the mark. The
   alternative is to wait for MAC-002 to land, which holds MAC-003 and
   everything after it for the laptop.
   *Since this was put:* the owner's laptop landed MAC-002's half on
   `main` later on 2026-12-05 (FORK-093, Task 13, "The laptop's
   session"). Nothing now waits for that landing, so the two courses no
   longer differ in when MAC-003 can start; its strict-tier files still
   go on `macos/strict` and still need a laptop session of their own.
2. **File pickers: the system's own panels, not `osascript`.** The macOS
   plan's drafting call was "file pickers go through `osascript`, not a
   new Objective-C file", made before any AppKit call existed in the
   game. Since the pointer fix, `port_macos.c` calls AppKit from C with
   no Objective-C compiler. *Recommended:* `NSSavePanel` and
   `NSOpenPanel` the same way, in a new file outside the strict tier.
   The panel belongs to the game, so it opens over the game's own
   window, also in fullscreen; it adds `.json` and asks before
   replacing a file itself; and there is no second process to pass
   paths to or to wait for. An `osascript` panel belongs to another
   process: where it appears over a fullscreen game, and whether the
   game's hidden pointer shows over it, are not known and would have to
   be made to work. Neither can be tested in CI. Task 7's first step
   proves the panel over the fullscreen game with the render thread on;
   if it cannot be made sound, the question returns to you with
   `osascript`. The alternative is the plan as accepted: `osascript`
   through `posix_dialog.cpp`.
3. **The About dialog names the platform and processor, in every
   build.** The question the macOS plan kept for this milestone.
   *Recommended:* one line, `Platform: macOS aarch64` (`Windows i686`,
   `Linux x86_64` and so on), in every build. There will be at least
   seven packages, and a report that quotes About then says which one.
   It changes the Windows program in that dialog only, and it is not
   per-frame work, so the laptop owes it no benchmark. The alternatives:
   the line on macOS only (no other build changes), or no line (the log
   and the crash reports already carry it).
4. **Of the four things MAC-002 handed on, take the two that are
   macOS-only.** *Recommended:* read another platform's key names on a
   Mac, and make the game follow the green button's fullscreen (now
   cheap: the pointer fix added the question it lacked). Leave the two
   that change shipped builds, each recorded for you: Baked Lighting's
   tree build depends on the host's sort on Windows and Linux, and
   frames are uneven at `tickhz=60` on a 120 Hz display with vsync on,
   on any build. The alternatives: take none (the milestone's listed
   scope only), or take all four, which changes the Windows and Linux
   builds' baked lighting and pacing in a macOS milestone.

**Open items this build leaves with you.** Each was found while building
and left as it is, since changing it changes a shipped build or needs a
call of yours; FORK-093's "MAC-003 as built" has the details.

- A Mac's `midas.ini` binds are not read on Windows or Linux: the bind
  screen on a Mac writes `Left Option` and `Left Command`, which those
  builds call unknown key names (Linux also a Windows file's `Left
  Windows`). The Mac reads the other platforms' names; this is decision
  4's remaining direction. *Closed on 2026-12-07 (FORK-122): every build
  reads the Alt, Option, GUI, Windows and Command names from one table.*
- Windows' name for the Application (context menu) key, probably
  `Menu`, is probably read on a Mac as SDL's separate Menu key, without
  a word in the log. Unverified here; the laptop's item 3 checks the name.
  *The laptop checked it on 2026-12-06: it is so, and Windows reads its
  own file the same way.* On Windows a bind to the Application key is
  written as `Menu` and comes back as SDL's separate Menu key, silently,
  and a bind to a Windows key (`Left Windows`, `Right Windows`) is logged
  as an unknown key name at the next start and lost: the game names a
  bind after SDL's video has started and reads the bind file before.
  This is the Windows build as it was before this plan. *Fixed for
  Windows on 2026-12-06 at the owner's request (FORK-122): it reads its
  own three names. Still open: a Mac reads a Windows file's `Menu` as
  SDL's separate Menu key, and Linux does not know `Left Windows`.*
  *Closed on 2026-12-07 (FORK-122): every build reads `Menu` as the
  Application key and `Left Windows` as the left GUI key. Linux had
  Windows' defect too (X11 and Wayland rename the Application key to
  `Menu`), and its price there is in FORK-122: a bind to Linux's separate
  Menu key, `KEY_MENU`, now comes back as the Application key.*
- With Fullscreen (exclusive) chosen as the Display Mode, the game does
  not follow the green button's fullscreen, since the follow would call
  it exclusive.
- When the player's folder cannot be made (platform case (l), a home
  whose `Library` is a file), the no-ROM message still asks for the ROM
  in that folder's `Data`, which cannot exist.
- A bundled game whose player's folder cannot be named (no home, or a
  path that does not fit) plays from inside the bundle and says so only
  in the log. Its saves would then sit in the app and break the
  signature MAC-004 gives it.
- An Export through the panel adds its folder to the system's Recent
  Places for save panels, a list the panel service keeps for every app.
- Windows and Linux probably keep a stale window place after the game
  sets one itself, as macOS did before Task 10; unchecked (the laptop's
  item 4). *The laptop, 2026-12-06, at SDL's level only:* on Windows a
  place set with a new size is remembered (SDL sends `SIZE_CHANGED`, and
  the window then reads the new place), and a place set at an unchanged
  size sends no event, as on macOS. The game's own Video page was not
  looked at, and Linux was not checked.

**Calls made in drafting, which you can correct:**

- The game recognises a bundle by its own path
  (`<x>.app/Contents/MacOS/`), and the defaults sit in
  `Contents/Resources` under the names the Linux packages use.
- An absolute `GE_DATA_ROOT` that does not exist is made, on macOS only.
  On Linux the launcher does that; a bare game there still does not.
- The defaults follow the AppImage launcher's rule as it is today: the
  two controller files only when missing, the ini help and the shader
  list whenever they differ. The macOS plan said "when the packaged one
  is newer"; the launcher has since been changed to compare bytes
  (FORK-095), and the two should not differ.
- The no-ROM box has two buttons, Show in Finder and Quit, and then the
  game exits; its sentence about dragging a ROM onto the game is left
  out on macOS until that works.
- The four recorded defects are fixed for the builds that compile them
  (Linux and macOS), as the macOS plan decided; the Linux fixes are
  tested with the harness's stand-in tools on the Mac and by hand at
  the laptop.
- The weapon icon cache stays in SDL's folder
  (`~/Library/Application Support/IronSights/IronSights`), as on the
  other platforms, beside the player's `Iron Sights` folder. It can be
  made again from the ROM at any time.
- Automated runs never fetch the real font or texture packs.

**Needed from you:** the list of Task 11, Step 4 (about 20 minutes at
the Mac, with the two downloads only you start); a laptop session that
lands MAC-003's half of `macos/strict` ("Hand-over to the laptop
session"); and a word on each open item above, when you want one
changed.
