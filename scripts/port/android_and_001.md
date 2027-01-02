# AND-001 Headless on Android: detailed plan

**Status:** drafted on 2027-01-01 from measurements on `main` at dca5f4d9,
not yet accepted. Its three [decisions](#decisions-for-the-owner) wait for
the owner, and its runs wait for an Android emulator, which needs the
Android SDK and the owner's acceptance of its licence
("[Needed from the owner](#needed-from-the-owner)"). A ticked box below is
a step done; FORK-151 records what ran.

**Goal:** the 64-bit headless game builds for Android from `main`, for
`arm64-v8a` and `x86_64`, and in an Android emulator boots, plays the 20
missions and the play sets and matches the Linux build's simulation,
without changing any other build.

**Architecture:** the measurements show the headless game is four small
compile causes and three missing symbols away from Android, on both
processors. AND-001 mends those behind `__ANDROID__`, adds the means to
build it the same way every time (`GE_ANDROID` and `android_build.py`),
and the means to check it: a helper that puts the game in an emulator and
runs it there through `adb shell`, as `tvos_sim.py` does with `simctl
spawn`. Android needs no app for this: a headless executable runs from
the emulator's `/data/local/tmp`. Then the 64-bit port's checks run on
it, and a CI step keeps both trees linking.

**Tech stack:** C (the NDK r30's clang 21), CMake with the NDK's toolchain
file, Ninja where the machine has it and the NDK's `make` where not,
Python 3's standard library, `adb` and the Android emulator, the existing
Linux containers for the reference builds and the Windows comparison.
No Java, no Gradle and no SDL: those are AND-002's.

**Spec:** [android_plan.md](android_plan.md): "What was measured",
"Design" (Build), verification items 1 and 7, milestone AND-001, and
decisions 6 (Android 8.0, API 26) and 7 (`arm64-v8a` for players, `x86_64`
for the emulator and CI). Read it first, then `AGENTS.md` ("Repo-Local
Guidance", the 64-bit paragraphs), [TV-001's plan](apple_tv_tv_001.md),
whose checks this one repeats, and
[the 64-bit rules](native_64bit_rules.md), "The play harness" and "The
equivalence runner".

## What was measured for this plan (2027-01-01, `main` at dca5f4d9)

On the owner's Windows laptop, with the NDK r30 unpacked outside the
repository, CMake 3.31.5 and the NDK's `make`; the sources edited in
scratch and restored. Nothing was run: there is no emulator.

1. **Both processors link.** With the parent plan's four compile causes
   mended in scratch (seven added lines and `-U_FORTIFY_SOURCE`) and a
   scratch object giving `bzero`, `bcopy` and `backtrace`, the headless
   tree (`-DGE_POINTER_BITS=64 -DGE_HEADLESS=ON`, Debug, API 26) builds
   and links for `arm64-v8a` and for `x86_64`: 462 C files, 12 warnings
   and about 19 s each. Each result is a position-independent executable
   for `/system/bin/linker64` with its segments aligned to 16 KB, which
   Android 15 and later ask for: 14,654,552 bytes for arm64 and
   14,293,176 for x86_64, unstripped.
2. **The warnings** are of four classes: `-Winclude-next-absolute-path`
   (6), `-Wformat` (4), `-Wreturn-type` (1) and `-Wnull-character` (1).
   The NDK's toolchain file adds `-Wformat -Werror=format-security`
   itself.
3. **How the harnesses reach tvOS** (`scripts/port/tvos_sim.py`): `run`
   sets one environment variable; a harness that starts the game asks the
   helper for the child's command (`launch`), its environment
   (`environment`), its exit status (`status`) and its cleanup (`end`),
   and each does nothing while the variable is unset.

### What could not be measured

Whether the game runs: the boot, the missions, the play sets, the
simulation's streams. How `adb shell` passes the environment, the exit
status and a signal, and what is left running after a kill. How long a
push of the executable and the ROM takes. Whether the emulator has
hardware acceleration on the laptop beside Docker, and how fast it plays.
Whether a sanitizer build runs from `/data/local/tmp`. Whether CI's Linux
runner has the NDK r30.

## What AND-001 owns, and what it leaves

It owns the parent plan's verification item 1 (the 600-frame boot, the 20
missions and the 38 simulation streams against the Linux build's of the
same processor) and item 7 for its own commits. It leaves to AND-002 the
video tree's link, SDL, Java, Gradle, the app and crash reporting; to
AND-003 touch; to AND-004 the player's data and what Android lacks; to
AND-005 a phone; to AND-006 the release.

## Global constraints

- **No other build changes.** Every source fix sits behind `__ANDROID__`
  or `GE_ANDROID`. Before every commit that touches `CMakeLists.txt` or a
  file a 32-bit build compiles, `python scripts/port/compare_win32.py
  commits HEAD WORKTREE` exits 0, and a Linux configure reads no Android
  line.
- **Android is Linux to the compiler.** A fix never narrows an existing
  `__linux__` test unless what it guards cannot work on Android; AND-001
  touches only what the headless game needs to build and run.
- **The ROM stays the builder's.** The helper pushes it to the emulator's
  `/data/local/tmp` for a run and removes it, with everything else it
  pushed, when the run ends, also after a failure. It refuses a device
  that is not an emulator unless told otherwise.
- **The emulator is left as found:** started only when none was running,
  and then stopped when the run is done. Nothing is installed in it.
- **The 64-bit rules** bind every edit: the diagnostics gate, the
  narrowing and unprototyped checks, the casts and overlays checks before
  each push.
- Android trees and run output live under `build/android/` (ignored by
  Git), and the run output is deleted before each push. Python uses the
  standard library only.
- Delivery is direct to `main`, one push per task. A commit that changes
  `CMakeLists.txt` or files under `src/`, `port/` or `include/` ends with
  `Changelog: none`: AND-001 changes nothing a player meets.
- **Every commit updates FORK-151:** what changed, what ran, the counts.

### Task check

Every task ends by running this and recording the results in FORK-151.
`ROM` is the ROM's path. Step 1 exists from Task 2, step 2 from Task 4.

```bash
# 1. Both Android headless trees build and link.
python scripts/port/android_build.py headless --abi arm64-v8a
python scripts/port/android_build.py headless --abi x86_64

# 2. The boot in the emulator (the laptop's is x86_64, the Mac's arm64).
python scripts/port/android_emu.py run -- python scripts/port/lp64_boot.py --rom "$ROM" --expect-run --frames 600 build/android/headless-x86_64/IronSights

# 3. The helper's and the build's own tests.
python scripts/port/test_android_build.py
python scripts/port/test_android_emu.py

# 4. The Linux 64-bit gate and the shipped Windows program, as the
#    64-bit rules give them, and the casts and overlays checks.
python scripts/port/compare_win32.py commits HEAD WORKTREE
```

## Tasks

### Task 1: The game compiles and links for Android

- [ ] `src/game/lv.c` and `src/game/spectrum.c`: Android takes the macro
      the browser and Mach-O builds take in place of the weak alias.
- [ ] `port/src/romdata_internal.h`: `port_errno` is `(*__errno())` on
      Android.
- [ ] `include/limits.h` and `include/stddef.h`: Android's own headers
      get `SSIZE_MAX` and `wchar_t`, so `_FORTIFY_SOURCE` stays as the
      NDK sets it and no file needs an include added for it. If that
      cannot be done without changing what another build's preprocessor
      sees, the two files that fail include what they need instead.
- [ ] `bzero` and `bcopy`: the two callers (`src/game/zlib.c`,
      `port/src/game_viewlayout.c`) get them on Android as every other
      build does, read first for where those builds get them.
- [ ] `backtrace` (`port/src/profsample.c`): the sampling profiler is a
      non-goal on Android and is left out of an Android tree, as it is
      out of the builds that have none.
- [ ] `include/math.h:1`: Android joins Apple in deferring to libc++'s
      `math.h` for C++, so the video tree compiles too. Its link is
      AND-002's.
- [ ] The 12 warnings: each class fixed, or named with its count beside
      the 64-bit branch's list in `CMakeLists.txt`; never `-w`.
- [ ] Every other build's objects are unchanged: `compare_win32.py`, and
      the Linux 64-bit gate.

### Task 2: `GE_ANDROID` and `android_build.py`

- [ ] `CMakeLists.txt`: `GE_ANDROID` where `CMAKE_SYSTEM_NAME` is
      Android, 64-bit only, with a refusal of any other pointer width and
      of an API level under 26.
- [ ] `scripts/port/android_build.py headless --abi ABI`: finds the NDK
      (`--ndk`, then `ANDROID_NDK_HOME`), refuses one that is not r30
      (`source.properties`), and configures and builds
      `build/android/headless-<abi>` with Ninja, or the NDK's `make`
      where the machine has no Ninja.
- [ ] `scripts/port/test_android_build.py`: the NDK check, the command
      lines, and that a Linux configure is unchanged.

### Task 3: The emulator helper

- [ ] `scripts/port/android_emu.py run [--serial S] -- COMMAND`: picks a
      running emulator or starts the named one without a window, waits
      for its boot, runs COMMAND with `IRONSIGHTS_ANDROID_DEVICE` set
      (decision 2), and stops the emulator only if it started it.
- [ ] `launch`, `environment`, `status`, `run_child`, `where` and `end`,
      as `tvos_sim.py` has them: the executable, the ROM and the files a
      run names are pushed to a folder of the run's own under
      `/data/local/tmp`; the environment goes on the `adb shell` line;
      the folder's output is pulled back; the folder is removed.
- [ ] The first step measures what could not be: the environment, the
      exit status, a signal, and what a kill leaves running.
- [ ] `scripts/port/test_android_emu.py`, with a stand-in `adb` as
      `tvos_sim_testkit.py` stands in for `simctl`.

### Task 4: The harnesses start the game through the helper

- [ ] The boot, mission smoke, play and equivalence harnesses go through
      one place that answers for tvOS or Android by which variable is
      set, and for neither when none is.
- [ ] `android_emu.py run -- lp64_boot.py ... --frames 600` prints
      `OK: ran 600 frames` for the emulator's processor.

### Task 5: The missions and the play sets

- [ ] The 20-mission smoke and the 117 play cases pass in the emulator,
      every pool within its budget, or each failure is traced and
      recorded.

### Task 6: The sanitizers

- [ ] Measured first: whether an AddressSanitizer build of the headless
      game runs from `/data/local/tmp` with the NDK's runtime beside it.
      If it does, the smoke runs under it with no report. If it does not
      within the task, that is recorded in FORK-151 with what was tried,
      and the Linux sanitizer build stays the check.

### Task 7: The simulation matches the Linux build

- [ ] The comparison build (`GE_COMPARE`) in the emulator against the
      Linux comparison build of the same processor, all 38 streams:
      identical, or each difference traced and recorded (decision 1 says
      which processors).

### Task 8: CI keeps both trees linking

- [ ] Per decision 3: a step on a Linux runner takes the NDK r30 (the
      runner's own if it has that revision, else the pinned download by
      its SHA-1, cached) and runs Task check step 1 and the tests.

### Task 9: The close

- [ ] The full task check from clean trees, the 64-bit gate, the casts
      and overlays checks, `compare_win32.py` over AND-001's commits.
- [ ] The parent plan's status table and FORK-151 updated; the run
      output under `build/android/` deleted; the hand-over to AND-002.

## What this plan does not do

It builds no app, draws nothing, plays no sound and reads no controller
or finger. It does not run on a phone. It ships nothing.

## Decisions for the owner

1. **Which emulators check it.** *Recommended:* the laptop's x86_64
   emulator for every task, compared with x86_64 Linux, and the Mac's
   arm64 emulator for Task 7 and one run of Tasks 4 and 5, compared with
   aarch64 Linux: arm64 is what players get, and the Mac runs an arm64
   Android image at native speed. *Alternative:* the laptop only, with
   arm64 first run on a phone in AND-005.
2. **How the harnesses reach the emulator.** *Recommended:* one
   environment variable, `IRONSIGHTS_ANDROID_DEVICE`, set by
   `android_emu.py run` and read in one shared place, as TV-001's
   decision 1 chose for tvOS. *Alternative:* an option on each harness.
3. **CI before AND-006.** *Recommended:* a step that builds both headless
   trees and runs the two tests on every push, with no emulator in CI
   yet. *Alternative:* the emulator in CI as well, for the boot's stop
   without a ROM; it adds minutes to every run and is AND-006's to weigh.

## Needed from the owner

- **The review of this plan** and its three decisions.
- **The Android SDK on the laptop,** outside the repository: Google's
  command-line tools, then `sdkmanager --licenses` (the licence is the
  owner's to accept) and `sdkmanager "platform-tools" "emulator"` with
  one x86_64 system image of Android 8.0 (API 26) and one of a current
  Android. Several gigabytes. A session can run every other command once
  the licence is accepted and the owner says so.
- **The same on the Mac,** with arm64 images, if decision 1 is accepted
  as recommended.
