# TV-001 Headless on the tvOS Simulator Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Status:** Drafted on 2026-12-07 from measurements on `main` at e1881f6
and accepted by the owner the same day with all three recommendations
("Accept all three"); "Decisions for the owner" at the end lists them, and
the tasks are written for them. **TV-001 is done (2026-12-08):** Tasks 1
(2026-12-07) and 2 to 8 (2026-12-08) are done; a ticked box below is a step done, and FORK-123 records what
ran.

**Goal:** The 64-bit headless game builds for tvOS from `main`, and in the
tvOS simulator boots, plays the 20 missions and the play sets, passes the
sanitizers and matches the aarch64 Linux build's simulation, without
changing any other build and without touching a strict-tier file.

**Architecture:** The measurements below show that the headless game
needs no source edit for tvOS: every one of its 395 C files compiles, it
links, and in the simulator it boots, plays Dam and writes its save beside
itself, as on Linux and macOS. What TV-001 adds is the means to build it
the same way every time (a CMake toolchain file and one relaxed check)
and the means to check it (the harnesses learn to start the game through
`xcrun simctl spawn`, which runs a simulator executable without an app
bundle). Then the macOS plan's checks run on it, and a CI step keeps
both tvOS trees linking until TV-005 adds the rest.

**Tech Stack:** C (Apple clang 21, Xcode 27.2, the tvOS 27.2 SDK and
simulator runtime), CMake with Ninja, Python 3 standard library, the
existing Linux containers (`lp64_env.py`) for the reference builds and
the Windows comparison.

**Spec:** [apple_tv_plan.md](apple_tv_plan.md): "What was measured",
"Design" (Build, What needs a second process), verification items 1 and
7, milestone TV-001 and its accepted decisions (7: tvOS 17 as the oldest).
Read it first, then `AGENTS.md` ("Repo-Local Guidance", the 64-bit
paragraphs), [the macOS MAC-001 plan](macos_mac_001.md), whose checks
this one repeats, and [the 64-bit rules](native_64bit_rules.md), "The
play harness" and "The equivalence runner".

## What was measured for this plan (2026-12-07, `main` at e1881f6)

On the owner's Mac: macOS 27.2, Apple clang 21.0.0, Xcode 27.2 with the
tvOS 27.2 SDK and simulator runtime, the Apple TV 4K (4th generation)
simulator. Every tree was configured from the unedited checkout into a
scratch folder outside the repository; nothing in the repository was
written. The ROM was read through `GE_ROM`. The simulator was shut down
afterwards, as it was found.

- **The headless sources compile whole.** The parent plan's three
  headless failures (`port_hidpi.c`, `port_macos.c`, `port_macos_data.c`)
  were an artefact of its syntax-only run (`-c` with `-fsyntax-only`
  under `-Werror`). A real build compiles all 395 C files for tvOS. The
  Core Graphics cursor calls the parent plan counted against TV-001 are
  in the video tree only, so they move to TV-002.
- **One CMake check refuses tvOS.** Configured with
  `-DCMAKE_SYSTEM_NAME=tvOS -DCMAKE_OSX_SYSROOT=appletvsimulator
  -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=17.0
  -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON`, the configure stops at
  `CMakeLists.txt:69`, "macOS builds are Apple Silicon only": a cross
  build leaves `CMAKE_SYSTEM_PROCESSOR` empty. With
  `-DCMAKE_SYSTEM_PROCESSOR=arm64` added it configures.
- **It builds and links.** 398 steps, the link check `OK: 705 weak
  references, 0 strong`, the same count as macOS. CMake makes a tvOS
  executable an app bundle by default (`IronSights.app/IronSights`); with
  `CMAKE_MACOSX_BUNDLE OFF` in a toolchain file it is a bare `IronSights`,
  as on macOS: `platform TVOSSIMULATOR`, `minos 17.0`, `sdk 27.2`, linking
  only `libSystem` and `CoreFoundation`. The compile warnings are macOS's
  (one, `null-character` at `port_mission_record_card.c:344`, which a
  scratch macOS tree gives too). The linker gives macOS's
  `__DATA,__common` alignment warning and one more:
  `-undefined dynamic_lookup is deprecated on tvOS-simulator`.
- **It runs in the simulator.** Through `xcrun simctl spawn`, the
  600-frame boot exits 0 with `ge: lp64: address space OK` (every arena
  above 4 GB) and `ge: frame limit reached: frames=600`; Dam with
  `GE_STAGE=dam GE_STAGE_AFTER=1` runs 1,800 frames in 30 s and exits 0.
  The root is the executable's folder (`ge: root: <folder>/`), where it
  writes `Data/Saves/eeprom.bin`, as the harnesses expect. Four Dam runs
  at once in one simulator all passed, in 30 s together.
- **How `simctl spawn` differs from a direct run** (a probe executable):
  the child's working folder is the simulated device's data folder, not
  the caller's; it gets only the variables passed as
  `SIMCTL_CHILD_<NAME>`; an exit status passes through (5 gives 5); a
  signal gives 128 + n (SIGSEGV gives 139) and the line `Child process
  terminated with signal 11: Segmentation fault`, where Python's direct
  run reports -11; terminating the `xcrun` process ends the child
  (SIGTERM gives 143). *Corrected on 2026-12-08 (Task 2):* killing it
  with SIGKILL, as Python's timeout and the play harness's watchdog do,
  left the child running in 4 of 10 kills, adopted by the simulator's
  `launchd_sim`, at any delay from 1 to 6 s; the helper's `end(child)`
  ends such a copy.
- **The comparison and sanitizer trees.** `-DGE_COMPARE=ON` builds and
  boots 600 frames. `-DGE_SANITIZE=ON` builds, links
  `@rpath/libclang_rt.asan_tvossim_dynamic.dylib`, and boots 600 frames
  with `ASAN_OPTIONS=detect_leaks=0` and no report.
- **The device tree.** With `-DCMAKE_OSX_SYSROOT=appletvos` the same tree
  builds and links for the Apple TV itself: `platform TVOS`, `minos 17.0`,
  the same warnings, "deprecated on tvOS".
- **The simulators.** The tvOS 27.2 runtime offers the Apple TV 4K (4th
  generation) only; the owner's Apple TV is the third generation. The
  headless game draws nothing, so the model does not matter here.

### What could not be measured

- The harnesses through `simctl spawn`: each starts the game itself
  (Task 3 teaches them).
- The 20 missions in a mission smoke, the play sets, the sanitizer smoke
  and the simulation comparison.
- Whether GitHub's `macos-26` image carries the tvOS SDK (Task 7 found
  it does: Xcode 26.6 with `appletvos26.5` and `appletvsimulator26.5`).
- Whether `-undefined dynamic_lookup` loads on the device (TV-004).

## What TV-001 owns, and what it leaves

It owns the parent plan's verification item 1 (the 600-frame boot, the
20 missions and the 38 simulation streams against aarch64 Linux's) and
item 7 for its own commits. It leaves to TV-002 the video tree, SDL, the
scene life cycle, the app bundle, everything under `port/fast3d/` and
the other strict-tier files; to TV-003 the player's data, input and the
three uses of a second process; to TV-004 the device; to TV-005 the
guide and the CI job that runs the simulator.

## Global Constraints

- **No other build changes.** Before every commit that touches
  `CMakeLists.txt` or a file a 32-bit build compiles,
  `python3 scripts/port/compare_win32.py commits HEAD WORKTREE` exits 0.
  The macOS trees configure as they do today: the toolchain file is the
  only way into tvOS, and a configure without it reads no tvOS line.
- **No source edit unless a check needs one.** The measurements need
  none. A fix a later task finds goes behind `__APPLE__` with a tvOS
  test from `<TargetConditionals.h>` (`TARGET_OS_TV`), in a fork file
  where one exists, and is recorded in FORK-123.
- **No strict-tier file is edited:** nothing under `port/fast3d/` and
  none of the 16 `STRICT_FILES` in `scripts/port/hand_gallery.py`. A fix
  that needs one is recorded for TV-002, not made.
- **The simulator is left as found.** The helper boots the simulator
  only when it was shut down, and then shuts it down when it is done.
  Nothing is installed in it.
- **Every commit updates FORK-123**: what changed, what ran, the counts.
  Its title becomes "Apple TV build" with the first commit that builds
  something.
- tvOS trees and run output live under `build/tvos/` (ignored by Git, as
  all of `build/` is), and
  the folder's run output is deleted before each push. No ROM-derived data
  in Git. Python uses the standard library only.
- Delivery is direct to `main`, one push per task after its review is
  clean. Never `git commit --no-verify`. Commit messages end with
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. A commit
  that changes `CMakeLists.txt` or files under `port/` without a
  What's New line ends with `Changelog: none`: TV-001 changes nothing a
  player meets.

### Task check

Every task ends by running this and recording the results in FORK-123.
`ROM` is the ROM's path. Steps 1 and 2 exist from Task 1, step 3 from
Task 3.

```bash
# 1. The tvOS simulator headless tree and its link check.
cmake -S . -B build/tvos/headless -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON && cmake --build build/tvos/headless

# 2. The Apple TV device tree links.
cmake -S . -B build/tvos/device -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvos -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON && cmake --build build/tvos/device

# 3. The boot in the simulator.
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/lp64_boot.py --rom "$ROM" --expect-run --frames 600 build/tvos/headless/IronSights

# 4. macOS is unchanged: its headless tree, its boot and its CMake tests.
cmake -S . -B build/mac/headless -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON && cmake --build build/mac/headless
python3 scripts/port/lp64_boot.py --rom "$ROM" --expect-run --frames 600 build/mac/headless/IronSights
python3 scripts/port/test_macos_build.py

# 5. The Linux 64-bit gate (aarch64 container; x86_64 compiles can stall
#    under Rosetta) and the shipped Windows program (before committing).
python3 scripts/port/lp64_env.py run --arch aarch64 -- sh -c '
  cmake -S . -B build/lp64/gate -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON &&
  cmake --build build/lp64/gate --target ge_buildinfo &&
  cmake -S . -B build/lp64/gate-video -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON &&
  cmake --build build/lp64/gate-video --target ge_buildinfo &&
  python3 scripts/port/lp64_diagnostics.py gate build/lp64/gate build/lp64/gate-video &&
  python3 scripts/port/lp64_diagnostics.py narrowing --check build/lp64/gate build/lp64/gate-video &&
  python3 scripts/port/lp64_diagnostics.py unprototyped --check build/lp64/gate build/lp64/gate-video'
python3 scripts/port/compare_win32.py commits HEAD WORKTREE
```

Expected: steps 1 and 2 build with exit 0 and print `OK: 705 weak
references, 0 strong` (the count may move with the tree; the strong count
may not); step 3 prints `OK: ran 600 frames`; step 4 prints the same and
the tests pass; step 5 prints `0 failed` for both trees and both checks
`OK`, and the comparison exits 0. `build/mac/headless` is a tree the owner
uses: build it, never delete it. Times: steps 1, 2 and 4 take seconds
each (the tvOS tree built in 2 s); step 3 about 30 s with the
simulator's boot; step 5 about 15 minutes, most of it the container's
compile and the two Windows builds (61 s each).

## Review Focus

1. A tvOS line leaks into the macOS configure (the deployment target, the
   bundle, the processor check). Expected: `test_tvos_cmake.py`'s macOS
   case and `test_macos_build.py` fail. (Task 1.)
2. A harness passes on tvOS because the game never ran in the simulator
   (the runner fell back to the host, or ran a stale copy). Expected:
   each harness's report names the simulator it ran in, and the helper
   refuses an executable whose build platform is not the tvOS
   simulator's. (Tasks 2 and 3.)
3. A crash in the simulator reads as a pass because the signal came back
   as 139, not -11. Expected: the helper's status mapping, and a test
   with a planted signal. (Task 2.)
4. A timed-out run leaves the game running in the simulator. Expected:
   the helper's kill test, and no `IronSights` process in the simulator
   after a run. (Task 2.)
5. The simulator is left booted, or shut down when the owner had it
   running. Expected: the helper's state tests. (Task 2.)

---

### Task 1: The toolchain file

**Files:**
- Create: `cmake/tvos.cmake`, `scripts/port/test_tvos_cmake.py`
- Modify: `CMakeLists.txt` (a tvOS refusal beside the Apple Silicon
  check, about line 64, and a comment in the deployment-target block),
  `fork_changes/FORK-123.md`. CI runs the new test from Task 7: it skips
  off macOS.

**Interfaces:**
- `cmake/tvos.cmake` sets `CMAKE_SYSTEM_NAME tvOS`,
  `CMAKE_SYSTEM_PROCESSOR arm64`, `CMAKE_OSX_ARCHITECTURES arm64`,
  `CMAKE_OSX_SYSROOT` from `GE_TVOS_SDK` (`appletvsimulator` by default,
  `appletvos` for the device; any other value is a fatal error),
  `CMAKE_OSX_DEPLOYMENT_TARGET` from `GE_TVOS_DEPLOYMENT_TARGET 17.0`
  (the plan's decision 7, set in this file alone), and
  `CMAKE_MACOSX_BUNDLE OFF`. Its header says how to use it, as
  `cmake/mingw-x86_64.cmake`'s does.
- `CMakeLists.txt`: the Apple Silicon check stays as it is, since the
  toolchain file sets the processor. A tvOS configure with `GE_VIDEO=ON`
  stops with "the tvOS video build arrives in TV-002
  (scripts/port/apple_tv_plan.md)". The
  macOS deployment-target block at the top already leaves a toolchain
  build alone; a comment there names tvOS.
- `test_tvos_cmake.py` configures (no build) into temporary folders and
  reads each cache: the simulator and device cases give their sysroots,
  `17.0` and no bundle; a `GE_VIDEO=ON` tvOS case fails with the message;
  a macOS case without the toolchain file still gets `11.0` and the
  macOS sysroot. Off macOS it prints `SKIP (not macOS)` and exits 0.

- [x] **Step 1:** Write `test_tvos_cmake.py` with the four cases; run it;
  the tvOS cases fail (no toolchain file).
- [x] **Step 2:** Write `cmake/tvos.cmake` and the `GE_VIDEO` refusal; run
  the test; all four pass.
- [x] **Step 3:** Run the task check, steps 1, 2, 4 and 5. Record the
  warnings of both tvOS links: macOS's alignment warning and the
  `dynamic_lookup` deprecation (decision 2); any other is investigated.
- [x] **Step 4:** FORK-123 (retitled "Apple TV build"; `fork_inventory.py
  index`), the commit (`Changelog: none`), the push.

### Task 2: The simulator helper

**Files:**
- Create: `scripts/port/tvos_sim.py`, `scripts/port/test_tvos_sim.py`
- Modify: `.github/workflows/windows-release.yml` (the tests job's
  Python list), `fork_changes/FORK-123.md`

**Interfaces:**
- `tvos_sim.py run [--device NAME_OR_UDID] -- COMMAND...`: picks the
  device (by default the newest available runtime's Apple TV 4K, by
  `xcrun simctl list -j devices available`), boots it if it is shut down
  and waits for `simctl bootstatus -b` (deadline 180 s), runs COMMAND
  with `IRONSIGHTS_TVOS_SIMULATOR=<udid>` in its environment (decision 1),
  and shuts the device down afterwards only if it booted it, also after a
  failure or Ctrl-C. Exit status: COMMAND's.
- The runner, for the harnesses (pure where it can be):
  - `launch(child: Path) -> list[str]`: `[str(child)]` when the variable
    is unset; else `['xcrun', 'simctl', 'spawn', udid, str(child.resolve())]`,
    refusing a child whose Mach-O build platform is not
    `TVOSSIMULATOR` (read with `vtool -show-build`, cached per file).
  - `environment(env: dict) -> dict`: unchanged when the variable is
    unset; else the host's own variables plus `SIMCTL_CHILD_<NAME>` for
    every variable the harness set or changed against `os.environ`
    (`GE_*`, `ASAN_OPTIONS`, `UBSAN_OPTIONS`, `HOME`), so the child sees
    what a direct run sees. Paths in them are made absolute, since the
    child's working folder is the device's.
  - `status(code: int, text: str) -> int`: 128 + n becomes -n when the
    output holds simctl's `Child process terminated with signal n` line,
    so a harness judges a crash as it does on the host.
  - `end(child: Path) -> None` (added in the task, from the corrected
    measurement): called after every run, it kills any process running
    exactly CHILD's resolved path, read from `ps`, and waits until none
    is left (10 s at most, then an error). Nothing happens while the
    variable is unset.
- `test_tvos_sim.py` tests the three functions and the state rule with
  `simctl` replaced by a fake (no simulator needed), and, on a Mac with a
  tvOS runtime, one live case per behaviour of the measurement: a probe
  built for the simulator exits 5, raises SIGSEGV (status -11), is killed
  by a timeout six times and leaves no process once ended, and sees a
  relative path made absolute; a macOS build is refused. The live cases skip with their
  reason elsewhere.

- [x] **Step 1:** The fake-`simctl` tests; run; they fail.
- [x] **Step 2:** `tvos_sim.py`; the tests pass; the live cases pass on
  the Mac with the simulator shut down before and after.
- [x] **Step 3:** Task check (steps 1, 2, 4, 5; step 3 waits for Task 3);
  FORK-123; commit; push.

### Task 3: The harnesses start the game through the helper

**Files:**
- Modify: `scripts/port/lp64_boot.py:184`,
  `scripts/port/audit_buffers.py:175`, `scripts/port/lp64_equiv.py:225`,
  `scripts/port/lp64_play_run.py:233` and `:312` (each
  `subprocess.run`/`Popen([str(child)], ..., env=...)` becomes
  `tvos_sim.launch(child)`, `tvos_sim.environment(...)`, its status
  passes through `tvos_sim.status`, and `tvos_sim.end(child)` follows
  it, a timeout's included), their tests,
  `fork_changes/FORK-123.md`. *As done:* `tvos_sim.run_child` wraps
  `launch`, `environment`, `subprocess.run` and `end` for the four
  `subprocess.run` sites, the `Popen` site uses the three itself, and
  `scripts/port/tvos_sim_testkit.py` (new) is the stand-in simulator the
  tests share; the tests went into `test_lp64_boot.py`,
  `test_audit_buffers.py` and `test_lp64_equiv.py`, the last covering
  `lp64_equiv.py`'s build check and `lp64_play_run.py`'s two sites.

**Interfaces:**
- With `IRONSIGHTS_TVOS_SIMULATOR` unset every harness runs exactly as
  today: the same argv, environment and status (their tests, unchanged,
  prove it). With it set, the copy in the run's temporary folder is what
  runs in the simulator, so the game's root, saves and shots stay in that
  folder.
- Each harness's report names where it ran (`(tvOS simulator <udid>)`)
  when the variable is set.

- [x] **Step 1:** A test per harness that, with the variable set and the
  helper's `simctl` faked, the argv is the spawn form and the environment
  carries `SIMCTL_CHILD_GE_ROM`; run; they fail.
- [x] **Step 2:** The five call sites; every harness test passes, and
  CI's harness lines pass unchanged in the containers (the 64-bit rules,
  "The play harness").
- [x] **Step 3:** The full task check, step 3 included: `OK: ran 600
  frames` in the simulator. FORK-123; commit; push.

### Task 4: The missions and the play sets in the simulator

**Files:**
- Modify: `fork_changes/FORK-123.md`; anything a failure needs, under the
  global constraints.

```bash
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/audit_buffers.py --mission-smoke build/tvos/headless/IronSights --rom "$ROM" --frames 1800 --fixed-tick --jobs 4 --output build/tvos/smoke/missions.json
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/lp64_play.py run --rom "$ROM" --set demos,stages,stops,menus,tours,attract --output build/tvos/play/plain build/tvos/headless/IronSights
python3 scripts/port/lp64_play.py peaks --budget scripts/port/lp64_budgets.txt build/tvos/play/plain
```

- [x] **Step 1:** The mission smoke: 20 `PASS` (about 2.5 minutes, as on
  macOS, 151 s with 4 jobs; four at once in one simulator was measured).
- [x] **Step 2:** The play sets: every case `OK` (about 16 minutes, as on
  macOS) and every pool within its budget.
- [x] **Step 3:** A failure is diagnosed to its cause before any fix; a
  fix in a strict-tier file is recorded for TV-002. Task check; FORK-123
  with the counts and times; commit; push.

### Task 5: The sanitizers in the simulator

**Files:**
- Modify: `fork_changes/FORK-123.md`

```bash
cmake -S . -B build/tvos/sanitize -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_SANITIZE=ON && cmake --build build/tvos/sanitize
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/lp64_boot.py --rom "$ROM" --expect-run --frames 600 build/tvos/sanitize/IronSights
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/audit_buffers.py --mission-smoke build/tvos/sanitize/IronSights --rom "$ROM" --frames 1800 --fixed-tick --jobs 4 --output build/tvos/smoke/sanitize.json
```

- [x] **Step 1:** The boot passes with no report (as measured).
- [x] **Step 2:** The mission smoke gives the reports the macOS sanitizer
  smoke gives and no other (MAC-001 Task 6 and FORK-093 list them); a new
  kind is diagnosed. Task check; FORK-123; commit; push.

### Task 6: The simulation matches the aarch64 Linux build

**Files:**
- Modify: `scripts/port/lp64_equiv_expected.txt` (its header: `a64:tvos`
  has no line, as `x64:a64` has none, if the streams are identical),
  `fork_changes/FORK-123.md`

```bash
cmake -S . -B build/tvos/cmp -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DGE_COMPARE=ON && cmake --build build/tvos/cmp
python3 scripts/port/tvos_sim.py run -- python3 scripts/port/lp64_equiv.py run --rom "$ROM" --set demos,solo,mp,menus,reload --repeat 2 --output build/tvos/equiv/RUN/tvos build/tvos/cmp/IronSights
python3 scripts/port/lp64_env.py run --arch aarch64 -- sh -c 'cmake -S . -B build/lp64/cmp-a64 -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DGE_COMPARE=ON && cmake --build build/lp64/cmp-a64 -j"$(nproc)" && python3 scripts/port/lp64_equiv.py run --rom /rom/baserom.u.z64 --set demos,solo,mp,menus,reload --repeat 2 --output build/lp64/equiv/RUN/a64 build/lp64/cmp-a64/IronSights'
python3 scripts/port/lp64_equiv.py compare --streams sim --expect scripts/port/lp64_equiv_expected.txt build/lp64/equiv/RUN/a64 build/tvos/equiv/RUN/tvos
```

- [x] **Step 1:** Both runs agree with themselves (`--repeat 2`).
- [x] **Step 2:** `compare` prints `OK: 38` streams identical, as MAC-001
  Task 9 did for macOS. A difference is traced to its cause; it is never
  added to the expected file without one (the file's header rule).
- [x] **Step 3:** Task check; FORK-123; commit; push.

### Task 7: CI keeps both tvOS trees linking (decision 3)

**Files:**
- Modify: `.github/workflows/windows-release.yml` (`macos-arm64-tests`:
  a step after the macOS headless build that builds the two tvOS trees
  with the toolchain file and runs `test_tvos_cmake.py`),
  `fork_changes/FORK-123.md`

- [x] **Step 1:** The step, with `xcodebuild -showsdks` in the image's
  identification step so the log says which tvOS SDK it had. Timeout 10
  minutes. No simulator run (TV-005).
- [x] **Step 2:** Push; watch the run by its ID with a deadline (about 40
  minutes for the whole workflow); the step passes. If the image has no
  tvOS SDK, the step is removed again and the finding goes to TV-005.
- [x] **Step 3:** FORK-123 with the run's number.

As done: the first run (614) showed the image's CMake 4 names no macOS
`-isysroot`, which failed `test_tvos_cmake.py`'s macOS case; the case
was fixed (f9fb98d) and run 615 passed the step.

### Task 8: The close

**Files:**
- Modify: `scripts/port/apple_tv_plan.md` (the TV-001 row; milestone 1's
  text loses "`port_macos.c`'s cursor calls kept to macOS", which moves
  to TV-002), this file (status), `fork_changes/FORK-123.md`

- [x] **Step 1:** The full task check from clean `build/tvos/` trees, and
  the commands of Tasks 4 to 6 once more at the final commit.
- [x] **Step 2:** The status table: TV-001 done with the evidence; the
  hand-over line for TV-002. Delete `build/tvos/` run output (not the
  trees) and the containers' `build/lp64/equiv` runs; commit; push.

As done: milestone 1's text in the parent plan had already lost the
`port_macos.c` cursor clause, which TV-002's line carries; nothing moved.

## What this plan does not do

- Draw anything, open a window, link SDL or make an app bundle (TV-002).
- Change where the player's data lives (TV-003): the headless game keeps
  its data beside itself, as on Linux.
- Run anything on the owner's Apple TV (TV-004), or in CI's simulator
  (TV-005).
- Add a tvOS build script: the toolchain file is enough for headless
  trees; `tvos_build.py` arrives with the bundle in TV-002.

## Decisions for the owner

**Accepted by the owner on 2026-12-07: all three as recommended.**

1. **How the harnesses reach the simulator.** *Recommended:* one
   environment variable, `IRONSIGHTS_TVOS_SIMULATOR`, set by
   `tvos_sim.py run` and read by one shared helper: the harnesses call one
   another (the play sets, the equivalence runner, the smoke), so a
   variable reaches every layer without each passing a flag on, and with
   it unset nothing changes. *Alternative:* a `--tvos-simulator DEVICE`
   option on each harness, threaded through each layer that calls
   another.
2. **The link's undefined symbols.** *Recommended:* keep
   `-undefined dynamic_lookup`, as macOS links, with its deprecation
   warning named in FORK-123: it works in the simulator and the link
   check refuses any strong symbol. TV-004 measures it on the Apple TV,
   and if the device refuses it, the fallback is the next item.
   *Alternative:* now, an explicit `-Wl,-U,_name` for each of the 705
   weak references on tvOS, generated from the link check's list.
3. **CI before TV-005.** *Recommended:* a step in the macOS job that
   builds both tvOS trees and their link checks (seconds), so a change
   between now and TV-005 cannot break the tvOS link unseen.
   *Alternative:* nothing until TV-005, as the parent plan's milestones
   have it.
