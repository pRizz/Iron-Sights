# MAC-005 Crash Reporting Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Status:** Planned on 2026-12-07 from measurements at `main` 8fda5f5,
and accepted by the owner the same day with all five recommendations
("Accept all five"); "Decisions for the owner" at the end lists them,
and the tasks are written for them. **Nothing is built.**

**Goal:** The packaged `Iron Sights.app` reports a crash to Sentry as the
Windows and Linux packages do. It has the same Crash Reporting row (on by
default), the same `[diagnostics] crash_reporting=0` opt-out, the same
queue rules and the same payload. The bundle carries the pinned
sentry-native 0.17.4 SDK and its crash helper. CI uploads the game's and
the SDK's debug files, with source context, on each push to `main`. A
check with a local receiver passes the macOS crash cases (verification 11
of [the macOS plan](macos_plan.md)).

**Architecture:** The measurements below show that the SDK, at the
commit and with the backend the other platforms pin, builds on this Mac
with Apple clang and no warning. A program that loads it with `dlopen`,
as the game does, and sets the game's options reports a SIGSEGV to a
loopback receiver in 0.13 s. The event names the program's image by its
Mach-O UUID, which is the dSYM's debug ID, and its crash frame lies
inside that image. Under the hardened runtime the crash helper needs no
entitlement. So the milestone is the Linux adapter taught to find itself
and its SDK on macOS, the SDK built by `macos_build.py`, two more files
in the bundle, and the test and upload tools the other platforms have.
The adapter is shared, not copied (decision 2). One measured fault from
MAC-004 is fixed on the way: the game's dSYM records its sources by
relative paths, so `sentry-cli` finds none of them and a report would
have no source context (decision 4). No file is strict tier, so
everything lands on `main` from the Mac and no laptop session is needed.

**Tech Stack:** C (the adapter and one pure macOS helper), CMake 3.27,
sentry-native 0.17.4 (commit `740313523edd`) built with its `native`
backend, the curl transport and the system's `libcurl.4.dylib`, loaded
at run time, sentry-cli 3.8.2 (`sentry-cli-Darwin-universal`), Python 3
standard library, Apple's `codesign`, `install_name_tool`, `otool`,
`dsymutil` and `dwarfdump`, and GitHub Actions' `macos-26` runner.

**Spec:** [macos_plan.md](macos_plan.md): "Design" (Crash reporting;
Package, as MAC-004 decided it), verification 11, milestone MAC-005, and
"Left to the builder" (the sentry-native backend on macOS and how its
symbols are made). Read it first, then `AGENTS.md`,
[the 64-bit rules](native_64bit_rules.md#macos-trees-and-checks) ("macOS
trees and checks" and "The macOS window"),
[MAC-004's plan](macos_mac_004.md) (the packager and its check),
[the reporting guide](crash_reporting.md), FORK-030 (the reporting) and
FORK-031 (the Linux packages), `port/crash/reporting_linux.c`,
`scripts/port/sentry.cmake`, `scripts/port/sentry_tools.py`,
`scripts/port/linux_build.py` (its `sdk()`) and
`scripts/port/test_sentry_linux.py`.

## What was measured for this plan (2026-12-07, `main` at 8fda5f5)

On the owner's Mac (macOS 27.2.1, Apple M4 Max, Xcode 27.2, Apple clang
21.0.0, CMake 3.27.9), with the owner's leave to fetch two things: the
SDK's source at the pinned commit (a shallow Git fetch, 15 MB checked
out) and sentry-cli 3.8.2's `sentry-cli-Darwin-universal` (28,680,352
bytes; its SHA-256 `2d1b118f...b77db` equals the digest GitHub's API
gives for that asset). Every run was in `build/mac/sentry` or the
session's scratch folder, with a loopback receiver. Nothing was sent to
Sentry, nothing was shown on screen, and both folders were deleted at the
end.

- **The SDK builds.** At `740313523edd` ("release: 0.17.4"),
  `SENTRY_BACKEND=native` is a supported choice on macOS. Its
  `CMakeLists.txt` builds `sentry-crash` with
  `sentry_minidump_macos.c` for `APPLE`, takes `curl` as the default
  transport and needs no Git submodule (crashpad, breakpad and
  libunwindstack are left out). Configured as `linux_build.py`
  configures it (`-DSENTRY_BACKEND=native -DSENTRY_BUILD_SHARED_LIBS=ON
  -DSENTRY_LINK_CURL=OFF -DSENTRY_BUILD_TESTS=OFF`), with Ninja,
  `RelWithDebInfo` and `-DCMAKE_OSX_DEPLOYMENT_TARGET=26.0`, all 130
  steps (the examples included) built with no compiler warning.
  `libsentry.dylib` (530,720 bytes) has the install name
  `@rpath/libsentry.dylib` and links only CoreFoundation, Security and
  libSystem. `sentry-crash` (590,560 bytes) links the same three. Both
  are `minos 26.0`, and each comes with a `.dSYM`. With curl not linked,
  the SDK opens `libcurl.4.dylib`, falling back to `libcurl.dylib`, at
  run time. Both are system libraries on macOS, and the game already
  uses the first for downloads (MAC-003).
- **A crash is reported.** A scratch program sets exactly the options
  `reporting_linux.c` sets: native crash mode, consent required then
  given, unsymbolized stacks, an `on_crash` callback that adds `extra`,
  and a handler path beside itself. It loads the SDK with `dlopen` and
  writes to address 1. It exited with status 139, and one envelope
  (80,335 bytes) reached the receiver 0.13 s after the start. The event
  is `level: fatal`, `platform: native`, with mechanism `signalhandler`,
  signal 11 `SIGSEGV`, the callback's `extra` and the tag set after
  init, and no attachment. `debug_meta` lists 395 images, every library
  loaded from the system's shared cache included. The program's image
  is `type: macho` with `debug_id` `b97a5cd0-062c-36e3-8452-5ac4e457c7ea`,
  which is its `LC_UUID` as `dwarfdump --uuid` prints it for both the
  program and its dSYM. So Sentry's debug ID on macOS is the UUID as it
  is, with no byte reordering (unlike Linux's GNU build ID rule in
  `test_sentry_linux.py`). The crashed thread's first frame (`trust:
  context`) lies inside that image.
- **A leaf frame loses its caller.** The crashed thread has two frames:
  the faulting instruction, then a frame-pointer step into `dyld`'s start
  (not among the listed images). `main`, which called the faulting
  function, is missing, because a leaf function on arm64 makes no frame
  record, and the helper's walk follows frame records, not the link
  register. The game's `testCrashFault` is such a leaf, so the crash
  test can require a frame inside the game's image, but not its caller.
- **The helper does not outlive the game.** After a healthy run
  (`sentry_close`, exit 0, 0.02 s) and after a crash, no `sentry-crash`
  process was left. A healthy run leaves `installation_id` and
  `user-consent` in the database folder. A crash also leaves
  `last_crash` and a `<uuid>.run` folder with its lock.
- **No entitlement is needed under the hardened runtime.** The same
  program and `sentry-crash`, signed ad hoc with `-o runtime`, cannot
  load the SDK. `dlopen` refuses `libsentry.dylib` because "mapping
  process and mapped file (non-platform) have different Team IDs":
  library validation, which an ad hoc signature, having no team, cannot
  pass. Signed again with only
  `com.apple.security.cs.disable-library-validation`, to separate the
  two questions, it reported the crash as before (status 139, one
  envelope). So the helper needs no `task_for_pid` or other entitlement
  in native mode. The SDK's macOS minidump writer calls `task_for_pid`,
  but only to write a minidump, which the game's mode never asks for.
  The Team ID refusal is MAC-006's to settle: a Developer ID signature
  gives the game, SDL2 and the SDK one team.
- **The game's dSYM is usable, but its sources cannot be bundled.**
  `build/mac/release/symbols/IronSights.dSYM` (15 MB, made by
  `macos_build.py` at 13:28 that day) and the release game have the same
  UUID, `62F1B48C-151F-37F4-8D9D-25989EB3D335`. `sentry-cli debug-files
  check` reports the dSYM's DWARF file as a `dsym debug companion` with
  `symtab, debug, unwind`, `Usable: yes`, and the game itself as `dsym
  executable` with `symtab, unwind`. Given the `.dSYM` folder, it
  refuses ("can only check individual debug files"), so
  `sentry_tools.py upload`'s `debug-files check EXE` must be given
  `IronSights.dSYM/Contents/Resources/DWARF/IronSights`. `debug-files
  bundle-sources` on that file, run from the repository's root and from
  elsewhere, bundles 314 files, every one a header under
  `/Applications/Xcode.app`, and none of the game's. The game's compile
  units are named relative to the tree (`port/fast3d/open_fonts.cpp`)
  with `DW_AT_comp_dir` `build/mac/release`. That is MAC-004's
  `-ffile-prefix-map=<root>/=`, chosen so that no file names the
  builder's home. A scratch file compiled with absolute paths, or with
  only `-fmacro-prefix-map`, is bundled (its source is in the zip), and
  with only `-fmacro-prefix-map` the stripped (`strip -S`) program holds
  no string of its folder.

### What could not be measured

- **The game itself reporting on macOS.** The adapter does not compile
  for macOS yet (it reads `/proc/self/exe`). The probe stands in for it,
  and Task 2's first run is the game's.
- **A Developer ID signature with the hardened runtime.** No certificate
  exists yet (MAC-006). Ad hoc shows only that the helper needs no
  entitlement.
- **An upload, and Sentry's symbolication of a macOS event.** These need
  `SENTRY_AUTH_TOKEN`, which only CI has, and an event sent to the real
  project, which is the owner's to send (Task 6, Step 4).
- **The `sentry-cli-Darwin-arm64` asset.** Only the universal one was
  fetched, and Task 4 pins that one.
- **CI's runner building the SDK or running the crash cases.** Nothing
  was pushed.
- **How long the SDK takes to build.** It was not timed. On the owner's
  Mac the configure took 1.5 s.

## What MAC-005 owns, and what it leaves

It owns the macOS plan's milestone 5 and verification 11's crash cases:
the macOS list of `test_sentry_linux.py`'s cases that are not about the
AppImage or the Steam Deck zip, plus one for the app bundle. It also owns
what the macOS plan left to the builder for this milestone (the
sentry-native backend on macOS and how its symbols are made) and the
dSYM's source paths MAC-004 left unusable.

It leaves to MAC-006: the Developer ID signature of `libsentry.dylib` and
`sentry-crash` under the hardened runtime, and the Team ID question the
measurements raise; notarization; the release notes' crash reporting
line, which still says "Windows and Linux" (`windows-release.yml`, the
publish step); and the README.

It does not reopen: crash reporting on by default with its menu row and
`[diagnostics] crash_reporting=0`; what is sent (structured events only,
no minidump, ROM, save, screenshot or log); the queue limits (ten
events, 5 MiB, seven days); the Sentry organization, project and public
DSN in `sentry_config.json`; the SDK version and commit; the bundle's
layout, identifier and ad hoc signature (MAC-004); and the player's
folder (MAC-003).

## Landing: all on `main`

No task edits a file under `port/fast3d/` or one of `STRICT_FILES`
(`scripts/port/hand_gallery.py`). `port/crash/`, `port/src/main.c`,
`port/src/port_options.c`, `port/src/port_watchpages.c`,
`port/src/port_macos_data.c`, `port/include/`, `src/game/front.c`,
`scripts/port/sentry.cmake` and the tools are outside the strict tier.
So each task is committed on `main` from the checkout at
`/Users/peterryszkiewicz/Repos/Iron-Sights` and pushed, and
`macos/strict` is not touched. `src/game/front.c` is a rendering input
outside the strict tier: its one-line edit (Task 2) may leave the
gallery pending on this clone (`midas.galleryDefer`), and the commit's
inventory paragraph says so. A task that finds it must edit a
strict-tier file stops and says so.

## Global Constraints

- **No strict-tier file is edited.** Before each push, `git diff
  --name-only origin/main..main` names no file under `port/fast3d/` and
  none of `STRICT_FILES`.
- **The other builds do not change.** The rename and the new macro
  (Task 2) are the only edits other builds compile. *(Corrected after Task 2:
  Linux also compiles the adapter's four shared functions, so its object
  changed; Windows did not change. See FORK-093, "MAC-005 Task 2".)*
  Before each commit that touches `src/`, `port/`, `include/`, `CMakeLists.txt` or
  `scripts/port/sentry.cmake`, `python3 scripts/port/compare_win32.py
  commits main WORKTREE` exits 0 with `identical in loaded code and
  data`. The Linux gate passes, and the i686 and x86_64 Linux release
  builds configure and build in their containers with `-DMIDAS_SENTRY_
  INCLUDE_DIR` set (`linux_build.py`).
- **The owner's files.** No automated run reads or writes
  `~/Library/Application Support/Iron Sights`, the icon cache
  `~/Library/Application Support/IronSights`, or the files beside
  `build/mac/video/IronSights`. Every run of a bundle gives `HOME` and
  `GE_ICON_CACHE_DIR` folders under its work folder, each with a space
  in its name, as MAC-004's check does.
- **Nothing reaches the real Sentry project from an automated run.**
  Every automated run sets `GE_SENTRY_DSN` to a loopback receiver
  (`http://public@127.0.0.1:<port>/1`), as `test_sentry_linux.py` does.
  A run of a bundle that has the real DSN compiled in, without that
  variable, is the owner's (Task 6, Step 4). The upload step runs only
  in CI, only on a push to `main`, and only with `SENTRY_AUTH_TOKEN`.
- **The owner's screen.** The crash cases are hidden. `--test-crash-
  reporting` crashes before the window opens, but every run still sets
  the hidden-window variables the package check sets. No step shows a
  window, a box or a Dock icon. The macOS crash dialog does not appear,
  because the game ends with `_exit`, not by the signal.
- **Downloads.** Task 1 fetches the SDK's source at the pinned commit
  (as `sentry_tools.checkout_source` does for the other platforms), and
  Task 4 fetches the pinned sentry-cli. Each step says so before it
  runs. No automated run fetches the font or texture packs.
- **No secret and no generated file is committed.** Trees, SDK builds,
  bundles, images, envelopes and logs stay under `build/mac/` and are
  deleted before the close, except the trees (`release`, `deps`).
- **No new setting, no new `midas.ini` key, no `WHATS_NEW.md` line.**
  The Crash Reporting row appears in the macOS menus, but the macOS
  build is not shipped, so every commit that touches `src/`, `port/` or
  `include/` ends its message with `Changelog: none`. MAC-006's release
  adds the player's line.
- **The inventory.** Every commit updates FORK-093, and the commits that
  change the reporting, its tools or its guide also update FORK-030.
- New source files stay under 500 lines. Python uses the standard
  library only. Shell scripts start with `#!/usr/bin/env bash` and
  `set -euo pipefail`. Every command that waits has a deadline. Never
  `git commit --no-verify`. Commit messages end with the attribution the
  session gives.

### Task check

A task that changes C, CMake or `sentry.cmake` ends with
[MAC-002's task check](macos_mac_002.md#task-check) in the checkout (both
macOS trees with their link check, gate and narrowing check; the 20
missions hidden; the headless boot and `macos_harnesses.sh`; the Linux
gates; `compare_win32.py`), the platform check with its 14 cases, and
the package check. That takes about 40 minutes, said to the owner when
it starts:

```bash
python3 scripts/port/package_macos.py check build/mac/dist/Iron-Sights-macos-arm64.dmg --rom "$ROM" --work "build/mac/package check"
```

Expected: `package_macos: OK (N checks)`. A task that changes only tools
runs the tools' own tests, `python3 scripts/port/fork_inventory.py`,
`bun scripts/bright-builds-check.ts all` and `bash scripts/port/
test_harness_widths.sh`. From Task 5 on, every task also runs the crash
cases:

```bash
python3 scripts/port/test_sentry_macos.py --image build/mac/dist/Iron-Sights-macos-arm64.dmg --build build/mac/release --output "build/mac/crash check"
```

Expected: a `results.json` with nine cases and `OK`.

## Review Focus

1. Another build compiles differently. Expected: `compare_win32.py`
   identical, and the Linux trees' only change is the adapter's file
   name and the macro, which the Linux crash test still passes in CI.
   (Task 2.)
2. The packaged game loads its SDK or helper from the build machine, or
   the bundle's signature breaks when they are added. Expected: `otool
   -L` names only `/usr/lib/` and `/System/Library/`, there is no
   `LC_RPATH`, inner files are signed before the bundle, and
   `codesign --verify --deep --strict` passes on the attached image.
   (Task 3.)
3. An automated run sends an event to the real project. Expected:
   `GE_SENTRY_DSN` is set to the loopback receiver in every run of the
   crash cases, and the check fails if it is missing. (Task 5.)
4. A crash writes inside the bundle, or the queue lands outside the
   player's folder. Expected: after every case the bundle's file list
   and signature are unchanged, and envelopes appear only under
   `<HOME>/Library/Application Support/Iron Sights/Data/CrashReports`.
   (Task 5.)
5. The shipped game names the builder's home after the source path
   change. Expected: the package check's `strings` test still finds no
   path of the tree, and only the dSYM, which is never packaged, holds
   absolute paths. (Task 4.)

---

### Task 1: The pinned SDK, built for macOS

**Files:** `scripts/port/macos_build.py`, `scripts/port/
test_macos_build.py`, `.github/workflows/windows-release.yml` (the
`macos-arm64-tests` job's cache key), FORK-093, FORK-030. None is strict
tier.

**Interfaces:**
- `macos_build.sentry(work, target) -> Path`: checks out the SDK with
  `sentry_tools.checkout_source(work / "sentry")` (the pinned commit,
  refusing a modified tree), which gives the build folder `work /
  "sentry/build"`. It configures that folder with
  `sentry_configure_args(source, build, target)`, builds it, and returns
  the source and build folders.
- `sentry_configure_args(source, build, target) -> list`: Ninja,
  `RelWithDebInfo`, `-DCMAKE_OSX_ARCHITECTURES=arm64`,
  `-DCMAKE_OSX_DEPLOYMENT_TARGET=<target>`, macro paths mapped
  (`-fmacro-prefix-map=<source>/=`, as decision 4 maps the game's, so
  that the SDK's dSYMs keep absolute source paths),
  `-DSENTRY_BACKEND=native`, `-DSENTRY_BUILD_SHARED_LIBS=ON`,
  `-DSENTRY_LINK_CURL=OFF`, `-DSENTRY_BUILD_TESTS=OFF` and
  `-DSENTRY_BUILD_EXAMPLES=OFF`: the Linux arguments, less the
  `$ORIGIN` paths, plus the macOS target.
- The release tree gains `libsentry.dylib` and `sentry-crash` beside the
  game. `install_name_tool -id @executable_path/../Frameworks/
  libsentry.dylib` gives the library its bundle name now, so no file
  says `@rpath`, and the library is signed ad hoc again, since
  `install_name_tool` leaves the linker's signature invalid and the
  tree's game loads it. The tree also gains `symbols/libsentry.dylib.dSYM` and
  `symbols/sentry-crash.dSYM` (made by `dsymutil` from the SDK build),
  `include/
  sentry.h` for the game's configure, and `Sentry-LICENSE.txt` from
  `sentry_tools.licenses`.
- `macos-build.json` gains `sentry_version`, `sentry_commit`,
  `sentry_backend: "native"` and the two files' SHA-256 values, as
  `sentry-build.json` records them for Linux.
- `game_configure_args` gains `-DMIDAS_SENTRY_INCLUDE_DIR=<tree>/
  include` (used from Task 2 on; until then `sentry.cmake` ignores it on
  macOS).

- [x] **Step 1:** Say that this step fetches sentry-native's source at
  the pinned commit from GitHub (about 15 MB). Then write the failing
  tests in `test_macos_build.py`: the configure arguments name the
  backend, the target and `SENTRY_LINK_CURL=OFF`, and no `$ORIGIN`; the
  record carries the SDK's fields; and the library's install name check
  refuses `@rpath`. Run them and see them fail.
- [x] **Step 2:** Implement `sentry`, `sentry_configure_args`, the
  copies and the record. Run `python3 scripts/port/macos_build.py --work
  build/mac/deps --output build/mac/release`. Expected: the SDK builds
  with no compiler warning. `otool -L` of both files names only
  CoreFoundation, Security and libSystem, `otool -l` shows `minos 26.0`
  and no `LC_RPATH`, and `strings` of both finds no path under the
  builder's home. *Done on 2026-12-07: as expected, but `nm -ap` finds
  52 and 58 debug-map (`OSO`) paths of the SDK's build tree, under the
  builder's home, which `strings -a` does not show and `strip -S`
  removes; the game has 421 (FORK-093, "MAC-005 Task 1"). Task 3 strips
  the SDK's files and checks with `nm`.*
- [x] **Step 3:** The cache key of `build/mac/deps/downloads` in
  `macos-arm64-tests` already hashes `macos_build.py`. Add the SDK's
  checkout to what is cached, keyed by `sentry_config.json` as well, so
  the runner fetches it once per pin.
- [x] **Step 4:** Run the tools' tests and the checks named in "Task
  check" for tools. Commit with FORK-093 ("MAC-005 Task 1") and a line
  in FORK-030.

### Task 2: One adapter for Linux and macOS

**Files:** `port/crash/reporting_linux.c` renamed with `git mv` to
`port/crash/reporting_posix.c`; `port/include/port_crash.h`;
`port/src/main.c`; `port/src/port_options.c`; `port/src/
port_watchpages.c`; `src/game/front.c` (one `#if` line);
`port/src/port_macos_data.c` and `port/include/port_macos.h` (one pure
function); `scripts/port/test_macos_host.c` (its test);
`scripts/port/sentry.cmake`; `.bright-builds-rules-checks.tsv` if it
names the old file; FORK-093, FORK-030. None is strict tier.

**Interfaces:**
- The macro `MIDAS_LINUX_CRASH` becomes `MIDAS_POSIX_CRASH` everywhere
  it is read: `main.c` (`portCrashInit`), `port_crash.h`,
  `port_options.c` (two bridges), `port_watchpages.c` and `front.c` (the
  System rows). `sentry.cmake` defines it for Linux and, newly, for a
  macOS build. Preprocessor names only: no compiled code changes on
  Windows or Linux. *(Corrected after Task 2: Linux also compiles the
  adapter's four shared functions, so its object changed; Windows did not
  change. See FORK-093, "MAC-005 Task 2".)*
- `size_t portMacSentryLibrary(const char *exePath, char *out, size_t
  size)` in `port_macos_data.c`: for `<x>.app/Contents/MacOS/<name>` it
  writes `<x>.app/Contents/Frameworks/libsentry.dylib`, and for any
  other path `<dir>/libsentry.dylib`. It returns the length, or 0 when
  the result does not fit. It is pure, beside `portMacBundleResources`,
  and tested on the host.
- In `reporting_posix.c` the platform differences are four small
  functions under `#if defined(__APPLE__)`:
  - the executable's folder: `readlink("/proc/self/exe")` on Linux,
    `portMacExecutablePath` on macOS;
  - the SDK's path: `lib/libsentry.so` beside the game on Linux,
    `portMacSentryLibrary` on macOS;
  - the helper's path: `sentry-crash` beside the game on both. In the
    bundle it is `Contents/MacOS/sentry-crash`, and helper tools may
    live there;
  - the environment: `macos-release` for a CI build, `macos-local`
    otherwise, in place of the `linux-` names.

  Everything else is unchanged: the early, section-aware reading of
  `midas.ini`, the no-follow queue cleanup, the options, the tags, the
  test modes and the restored signal handlers. The game's own SIGSEGV
  handler (`main.c`), which prints a raw backtrace to standard error and
  ends with `_exit(128 + sig)`, is installed before the SDK's, as on
  Linux.
- `sentry.cmake` gains an `APPLE` branch (outside `EMSCRIPTEN`): it
  generates the header and adds `port/crash/reporting_posix.c` with
  `MIDAS_POSIX_CRASH=1`, `MIDAS_SENTRY_ENABLED` only when
  `MIDAS_SENTRY_INCLUDE_DIR` is set. It does not add Linux's
  `--version-script`, `--build-id`, `dl` link or `$ORIGIN` run paths:
  they are GNU linker options, `dlopen` is in libSystem, Mach-O has its
  `LC_UUID` already, and the game finds its SDK by path.

- [x] **Step 1:** Write the failing host test for
  `portMacSentryLibrary`: a bundle path, a tree path, a path with a
  space, and a buffer one byte too small. Run `bash scripts/port/
  test_macos_host.sh` and see it fail. Implement it, and see the test
  pass. *Done on 2026-12-07 with a path with no folder in place of one
  with a space: the function does not look at spaces, and a path with
  no slash is the case that returns 0.*
- [x] **Step 2:** `git mv` the adapter, rename the macro in the five
  files and `sentry.cmake`, and run `compare_win32.py commits main
  WORKTREE`. Expected: `identical in loaded code and data`. Build the
  i686 and x86_64 Linux release trees in their containers
  (`linux_build.py`; x86_64 runs under Rosetta 2, so tell the owner how long
  the last such build took, from FORK-031, before it starts).
  Expected: both build, and `nm` of the game names the same reporting
  functions as before. *Done on 2026-12-07, with two differences. Linux
  does compile more than the rename: Step 3's four functions are shared,
  so its adapter object changed. Windows came out `identical`. In place
  of the two release trees, the aarch64 container ran the 64-bit gate
  (0 failed), compiled the adapter against the SDK, and booted 600
  frames. CI's i686 and x86_64 jobs build the release trees and run
  `test_sentry_linux.py` on the push (FORK-093, "MAC-005 Task 2").*
- [x] **Step 3:** Add the four macOS functions and the `APPLE` branch.
  Build the macOS headless and video trees (no SDK: the menu row and the
  opt-out work, nothing reports) and the release tree (with the SDK).
  Expected: no compiler warning, the link checks `OK`, and the release
  game logs `ge: crash reporting preference=ON active=1` when run hidden
  with `--check-crash-reporting` and a loopback `GE_SENTRY_DSN` from the
  tree, where it finds `libsentry.dylib` beside itself.
- [x] **Step 4:** Run the game's first crash on macOS. Start the
  probe's receiver, run the release game with `--test-crash-reporting`,
  and record the event's image, debug ID, frames, `extra` and tags in
  FORK-093. Expected: one envelope, `extra` `{stage: -1, menu: -1,
  frame: 0}`, tag `architecture: aarch64`, the game's image named by its
  `LC_UUID`, and a frame inside it. Record whether the game's own
  `ge: fatal signal 11` backtrace follows in its standard error, as it
  does on Linux, and the exit status. If an expectation fails, stop and
  record it before going on. *Done on 2026-12-07: all as expected. The
  backtrace followed, and the game exited with 139.*
- [x] **Step 5:** Run `python3 scripts/port/settings_placement.py` and
  `settings_reset.py`: the row is now in both macOS menus, and
  `crash_reporting` stays in `sResetNever`. The `toggle-off` case (Task
  5) turns it off through the game, and the owner's list sees it. Run
  the "Task check".
  Commit with FORK-093 ("MAC-005 Task 2") and FORK-030, ending
  `Changelog: none`.

### Task 3: The bundle carries the reporter

**Files:** `scripts/port/package_macos.py`, `scripts/port/
package_macos_checks.py`, `scripts/port/test_package_macos.py`,
FORK-093. None is strict tier.

**Interfaces:**
- `bundle_sources()` adds `Frameworks/libsentry.dylib`, `MacOS/
  sentry-crash`, `Resources/Sentry-LICENSE.txt` and `Resources/
  sentry-build.json`, the last written from `macos-build.json`'s SDK
  fields as Linux writes its own. The allow-list check still compares
  the bundle's files with this list exactly.
- The Mach-O checks cover four files: arm64 alone, `minos` equal to the
  target, no `LC_RPATH`, links only under `SYSTEM_PREFIXES` and the
  bundled SDL2, and `libsentry.dylib`'s install name
  `@executable_path/../Frameworks/libsentry.dylib`. `sentry-crash` links
  nothing from the bundle. The packager strips both SDK files with
  `strip -S`, as it strips the game, and the check fails if `nm -ap`
  finds an `OSO` entry in any packaged Mach-O file: `strings -a`, which
  the check uses today, does not see the symbol table's paths (measured
  in Task 1).
- Signing goes inner first: `libSDL2-2.0.0.dylib`, `libsentry.dylib`,
  `sentry-crash`, then the bundle. The check verifies each file's
  signature and the bundle's `--deep --strict` on the attached image.
- The package check's Dock watch (`lsappinfo`) also covers the helper:
  no process from the bundle other than the game appears in the
  application list during a run.

- [x] **Step 1:** Write the failing tests: the list holds the four new
  paths, a bundle missing one is refused, an `@rpath` install name is
  refused, and the signing order puts the bundle last. Run
  `test_package_macos.py` and see them fail.
- [x] **Step 2:** Implement, package, and run the package check.
  Expected: `package_macos: OK`, the 20 missions and the platform cases
  as before, the image's size recorded in FORK-093 (it was 3.2 MB), and
  no Dock icon for the helper. *Done on 2026-12-07: `OK (6 checks)`, 3,537,991
  bytes. The check's runs set `GE_NOINPUT`, which leaves reporting off,
  so the helper never ran in them. This note said the helper runs only
  at a crash. In fact it runs as long as the game, named bare with the
  game's pid (corrected in Task 5). Task 5's cases watch for it.*
- [x] **Step 3:** Run the "Task check" for tools and commit with
  FORK-093 ("MAC-005 Task 3").

### Task 4: Debug files and source context

**Files:** `scripts/port/macos_build.py` (the game's flags),
`scripts/port/sentry_tools.py`, `scripts/port/sentry_config.json`,
`scripts/port/test_sentry_tools.py`, `scripts/port/test_macos_build.py`,
`.github/workflows/windows-release.yml` (one upload step), FORK-093,
FORK-030. None is strict tier.

**Interfaces:**
- `game_configure_args` passes `-fmacro-prefix-map=<root>/=` in place
  of `-ffile-prefix-map=<root>/=` (decision 4). `__FILE__` in the
  shipped game stays relative. The debug information, which reaches
  only the dSYM because the packager strips the debug map, keeps
  absolute paths that `sentry-cli` can read. SDL2 keeps its map, since
  its sources are not uploaded. The SDK has mapped only macros since
  Task 1, so `upload --include-sources` can bundle its sources too.
- `sentry_config.json` gains `"sentry-cli-Darwin-universal":
  "2d1b118fa46960ba5e8e0cca9a6e197366905776a0ddc5a89c7d05a3908b77db"`.
  `sentry_tools.cli()` chooses the asset by `sys.platform` (`darwin`,
  `win32`, otherwise Linux) in place of `os.name`, which today hands a
  Mac the Linux binary.
- `sentry_tools.py sources --debug-file F --min N`: runs `debug-files
  bundle-sources` offline into a work folder and fails unless the zip
  holds at least N files under `src/` and `port/`. It is the offline
  check that source context will reach Sentry, run on the Mac and on
  every macOS CI run.
- `upload` takes the dSYM's DWARF file as `--exe`, and the `symbols`
  folder (three dSYMs) as `--sdk`. Nothing else in it changes.
- A step in `macos-arm64-tests`, `if: github.event_name != 'pull_
  request' && github.ref == 'refs/heads/main'`, with `SENTRY_AUTH_TOKEN`
  from secrets, runs `sentry_tools.py upload` after the release tree is
  built (decision 3). Like the job, it holds back no release.

- [x] **Step 1:** Write the failing tests: `cli()` on `darwin` picks
  the universal asset and checks its pin; `sources` fails on a zip with
  only SDK headers and passes on one with `src/` files; and the game's
  configure arguments carry `-fmacro-prefix-map` and no
  `-ffile-prefix-map`. See them fail.
- [x] **Step 2:** Say that this step fetches sentry-cli 3.8.2's macOS
  binary (about 28 MB), then implement. Rebuild the release tree. Run
  `sentry_tools.py sources --debug-file build/mac/release/symbols/
  IronSights.dSYM/Contents/Resources/DWARF/IronSights --min 300`.
  Expected: more than 300 of the game's files (the measured zip held
  none). Package, and run the package check. Expected: its `strings`
  test still finds no path of the tree in the bundle. *Done on 2026-12-07:
  701 files. The package check was Task 3's, run on this tree.*
- [x] **Step 3:** Add the CI step, and run `actionlint` on the
  workflow. Run the "Task check" for tools, and commit with FORK-093
  ("MAC-005 Task 4") and FORK-030.

### Task 5: The crash cases (verification 11)

**Files:** `scripts/port/test_sentry_macos.py` (new, under 500 lines),
`scripts/port/test_test_sentry_macos.py` (new: its parsing functions on
any host), `.github/workflows/windows-release.yml` (the `tests` job's
Python tests, and one step in `macos-arm64-tests`), FORK-093, FORK-030.
None is strict tier.

**Interfaces:**
- `test_sentry_macos.py --image DMG --build TREE --output DIR`: attaches
  the image read-only with `-nobrowse` under DIR, as the package check
  does, and starts the loopback `Receiver` from
  `test_sentry_windows.py`. It runs each case with its own `HOME` and
  `GE_ICON_CACHE_DIR` (paths with a space), the hidden-window
  variables, `GE_SENTRY_DSN` set to the receiver, and
  `GE_SENTRY_ENVIRONMENT=macos-ci-smoke`. It refuses to start if it
  cannot set the DSN.
- The cases, from `test_sentry_linux.py` without `appimage` and
  `steamdeck`:
  - `enabled`;
  - `healthy`;
  - `optout`: `midas.ini` with `crash_reporting=0` and a queued
    envelope, which is deleted;
  - `toggle-off`;
  - `override-off`;
  - `missing-sdk`: a copy of the bundle without
    `Frameworks/libsentry.dylib` starts with exit 0 and no upload;
  - `symlink-cache`: `Data/CrashReports` a link to an outside folder,
    whose file survives;
  - `offline-retry`.

  Plus `image`, the bundle case. The app runs from the attached
  read-only image, its queue goes to `<HOME>/Library/Application
  Support/Iron Sights/Data/CrashReports`, and the bundle's file list and
  signature are unchanged afterwards. The other cases run from a copy
  in a folder with a space.
- Assertions on the `enabled` event, as Linux's: `level: fatal`, a
  `release` starting `iron-sights@`, `extra` `{stage: -1, menu: -1,
  frame: 0}`, tag `architecture: aarch64`, no attachment, the game's
  image named by its `LC_UUID` (read with `dwarfdump --uuid` from the
  tree's dSYM, compared as it is), and a frame inside that image. After
  each case, no `sentry-crash` process from the run is left. The
  captured event and a `results.json` are kept in DIR. Logs are zipped,
  and the copies and the mount are removed.

- [x] **Step 1:** Write the failing tests for the parsing functions (the
  UUID reading, the envelope's event, the frame-in-image test, and the
  case table). Run them and see them fail.
- [x] **Step 2:** Implement, and run the nine cases on the Mac. Expected:
  `OK` with `enabled`, `offline-retry` and `image` uploading once each,
  `healthy`, `missing-sdk` and `symlink-cache` exiting 0, and nothing
  left in the real home (the before-and-after reading of `defaults
  domains` and `~/Library/Saved Application State` MAC-004's check
  makes). Record the event's size and its count of images in FORK-093.
  *Done on 2026-12-07: `OK (9 cases)` in 6.7 s, 112,132 bytes, 546 images. The case table has `symlink-cache` claim no
  `active=` line, because the adapter refuses a linked database before
  logging it (FORK-093, "MAC-005 Task 5").*
- [x] **Step 3:** See the check fail for the right reasons. A scratch
  copy that expects a UUID with one byte changed must fail on the debug
  ID, and a copy that does not set `GE_SENTRY_DSN` must refuse to start.
  Record both in FORK-093, as LP64-007 did for Linux.
- [x] **Step 4:** Add the step to `macos-arm64-tests`, after the package
  check, with the same timeout pattern, and the unit tests to the
  `tests` job. Run `actionlint`. Commit with FORK-093 ("MAC-005 Task 5")
  and FORK-030.

### Task 6: The whole check, the guide, and the owner's list

**Files:** `scripts/port/crash_reporting.md`, `scripts/port/macos.md`
("Crash reporting"), `scripts/port/macos_plan.md` (the status table),
this plan's checkboxes, FORK-093, FORK-030.

- [x] **Step 1:** Rebuild both macOS trees and the release tree from
  clean. Run the "Task check" and the crash cases at the tip. Run
  `compare_win32.py` over every commit since 8fda5f5. Push, and record
  CI's `macos-arm64-tests` run: the SDK built on the runner, the nine
  cases, and the upload step's output on `main`. *Done on 2026-12-07 at a2c37a4:
  everything passed, and the release tree was rebuilt after a second
  `clean` (FORK-093, "MAC-005 as built"). CI's upload on 17d69b1 sent
  six files, each `OK`.*
- [x] **Step 2:** In `crash_reporting.md`, give macOS its own lines:
  where the queue is (`~/Library/Application Support/Iron Sights/Data/
  CrashReports`), the environments `macos-release` and `macos-local`,
  and the payload. The payload is the same kinds of data as Linux, but
  each image's path is where the player put the app, which can include
  their user name (`/Users/<name>/Downloads/...`), and the list holds
  every loaded system library (395 measured; 546 in the game's event
  at a2c37a4). In `macos.md`, add how to
  build the release tree with the SDK, run the crash cases, and check
  source context offline.
- [x] **Step 3:** Update the macOS plan's status table and FORK-093
  ("MAC-005 as built"), with each figure from a run named by its commit.
- [x] **Step 4:** The owner's list, about 15 minutes at the Mac, with
  CI's `macos-arm64-package-unsigned` artifact from a push to `main`
  whose upload step passed:
  1. Open the app from the image and find Iron Sights > System > Crash
     Reporting, on by default. Its help line reads as on Windows.
  2. Quit, then run `"/Volumes/Iron Sights/Iron Sights.app/Contents/
     MacOS/IronSights" --test-crash-reporting` from Terminal, with no
     `GE_SENTRY_DSN`. This sends one real event to the project, which
     is the point of the step. In Sentry, the event is in environment
     `macos-release`, names `testCrashFault` and shows the line
     `*address = 42;` from `reporting_posix.c` as source context.
  3. Turn the row off, run the same command, and see no new event in
     Sentry. Turn it back on.

  The owner's word that the list passed closes the milestone. *Done on
  2026-12-07 with CI build 882 of a2c37a4. The owner said "It passed, the
  event shows in Sentry" (FORK-093, "MAC-005's owner's list"). MAC-005 is
  done.*

## What runs where

| | The Mac | CI (`macos-26`, no ROM) | Only a person |
|---|---|---|---|
| The SDK built from the pinned commit | yes | yes | |
| The bundle with the reporter: structure, links, signatures | yes | yes | |
| The nine crash cases with a loopback receiver | yes | yes | |
| The game's source context bundled offline | yes | yes | |
| The upload of the debug files and sources | | yes, on `main` | |
| The 20 missions and platform cases from the package | yes | no | |
| A real event in Sentry, symbolicated with its source line | | | yes |
| The menu row seen and turned off by hand | | | yes |

## What this plan does not do

- It does not sign with a Developer ID, turn on the hardened runtime or
  notarize (MAC-006). The measured Team ID refusal under the hardened
  runtime is MAC-006's first check.
- It does not attach a minidump on macOS, use crashpad or breakpad, or
  report hangs. The Windows stall watchdog has no macOS counterpart, as
  on Linux.
- It does not make the helper's walk use the link register, so a crash
  in a leaf function still loses that function's caller. That is the
  SDK's behaviour, and patching the pinned SDK is refused by
  `checkout_source`.
- It adds nothing to the release notes and no `WHATS_NEW.md` line, and
  changes nothing about Windows or Linux reporting except the adapter's
  file name and the macro. *(Corrected after Task 2: Linux also compiles the
  adapter's four shared functions, so its object changed; Windows did not
  change. See FORK-093, "MAC-005 Task 2".)*
- It edits no strict-tier file and does not touch `review/hand-gallery`.

## Decisions for the owner

**The owner accepted all five recommendations on 2026-12-07** ("Accept
all five"), in the session that wrote this plan. They are kept here as
put, each with the alternative that was not taken; the tasks are written
for the recommendations. Decision 4 changes how MAC-004's release tree
maps its paths; decision 2 renames a file and a macro that the Linux and
Windows builds read, with no change to their compiled code. *(Corrected after
Task 2: Linux also compiles the adapter's four shared functions, so its object
changed; Windows did not change. See FORK-093, "MAC-005 Task 2".)*

1. **The SDK's crash backend on macOS.** *Recommended:* `native`, the
   backend Windows and Linux ship, at the same commit. It was measured
   to build here with no warning, report a crash in 0.13 s, and need no
   entitlement under the hardened runtime. It also keeps one helper
   (`sentry-crash`) and one set of options on every platform. The
   alternative is `crashpad`, the SDK's default on macOS. It is older
   on macOS and records more (a minidump by default), but it needs its
   Git submodules and a `crashpad_handler` to sign, and it would be the
   only platform with a different backend. Nothing of it was measured.
2. **One adapter, or a copy for macOS.** *Recommended:* rename
   `reporting_linux.c` to `reporting_posix.c` and `MIDAS_LINUX_CRASH` to
   `MIDAS_POSIX_CRASH`, with the four platform differences in small
   `#if` functions. The cost is a rename that touches five files read
   by the Linux and Windows builds, including one line of the
   upstream-owned `src/game/front.c`. It changes no compiled code there
   (`compare_win32.py` proves it for Windows), and a later fix to the
   opt-out, the queue or the options then reaches both platforms. The
   alternative is a new `reporting_macos.c` with its own copy of about
   200 lines and the macro defined on macOS too. That leaves every
   Linux and Windows file alone, but two copies have to be kept the
   same by hand.
3. **When symbols are uploaded.** *Recommended:* from Task 4, on every
   push to `main`, as the Windows and Linux jobs do. Only then can the
   owner's list check a real, symbolicated event, and MAC-006 then adds
   nothing to symbols. The cost is a dSYM of about 15 MB and its
   sources sent to Sentry for builds nobody downloads yet. The
   alternative is to start uploading in MAC-006 with the release. The
   crash cases still pass with the loopback receiver, but item 2 of the
   owner's list waits for MAC-006.
4. **Source paths in the game's dSYM.** MAC-004 maps the tree out of
   the game's paths so that no file names the builder's home (its
   measurement found six such paths in the game). The same map makes
   the dSYM's paths relative, and `sentry-cli` then bundles none of the
   game's sources (measured: 314 files, all Xcode headers), so a report
   would show no source line. *Recommended:* map only macros
   (`-fmacro-prefix-map`). The shipped game still names no tree path,
   which the package check's `strings` test keeps proving, and only the
   dSYM, which is never packaged and goes to Sentry alone, keeps
   absolute paths. On CI those are the runner's paths. On the Mac they
   name the owner's home, but only in a local dSYM. The alternative is
   to keep the map and go without source context on macOS, or to give
   the build a fixed absolute prefix and rewrite the upload around it.
   That is more code, for a dSYM no player sees.
5. **The crash cases on every CI run.** *Recommended:* run the nine
   cases in `macos-arm64-tests` on every push and pull request. They
   need no ROM and no display (the test mode crashes before the window
   opens), and they take seconds next to the job's eight minutes. The
   alternative is to run them only on the Mac, as the missions are,
   which leaves a broken reporter to be found at the next local check.

**Calls made in drafting, which the owner can correct:**

- The helper is `Contents/MacOS/sentry-crash`, beside the game, as on
  Linux, not under `Contents/Helpers`.
- The SDK is a library loaded with `dlopen`, as on the other platforms,
  so a missing file leaves the game playable (the `missing-sdk` case).
- The environments are `macos-release` (CI) and `macos-local`.
- sentry-cli's universal macOS asset is pinned, the one measured, not
  the arm64 one.
- Development trees (`build/mac/headless`, `build/mac/video`) build the
  adapter without the SDK: the row and the opt-out work, and nothing
  reports. Only the release tree carries the SDK, as only Linux's
  release build does.
- The release notes keep saying "Windows and Linux" until MAC-006
  publishes a macOS download.

**Needed from you:**

- Nothing more before building: the five decisions are answered.
- Leave to fetch two things when the tasks reach them: sentry-native's
  source at the pinned commit (Task 1, about 15 MB) and sentry-cli
  3.8.2's macOS binary (Task 4, about 28 MB). Both were fetched once
  for these measurements and then deleted.
- The list of Task 6, Step 4: about 15 minutes at the Mac, which sends
  one real event to the Sentry project.
- No laptop session: nothing here is strict tier. The one commit that
  already waits on `macos/strict` (FORK-019's worker log) is separate
  and does not hold this milestone.
- Not yet needed, and still needed by MAC-006: the Apple Developer
  Program membership, a Developer ID Application certificate and a
  notarization key.
