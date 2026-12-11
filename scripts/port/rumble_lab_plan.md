# Rumble Lab Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Mac-only development build in which the owner changes Reload
Feel's figures live, replays the click, and sees the mixed sound and the
pulses as sent on one millisecond strip.

**Architecture:** Reload Feel's figures move into one table that an
ordinary build keeps constant and a lab build (`-DGE_RUMBLE_LAB=ON`)
makes live. A pure-C lab core holds the live table and a timeline of the
sound's per-millisecond peaks, the click and the pulses; small guarded
hooks feed it from the mixer, the gun tick and the pad code; a Dear ImGui
panel (Pose Lab's vendored copy) draws the values and the strip.

**Tech Stack:** C, C++ (the panel), SDL 2, OpenGL, Dear ImGui, CMake,
Python (the build/run script).

**Spec:** `scripts/port/rumble_lab_design.md`

## Global Constraints

- `GE_RUMBLE_LAB` is a CMake option, off by default; on, it needs
  `GE_VIDEO=ON`, macOS (not Apple TV) and `GE_POSE_LAB=OFF`, else
  configuring fails. A lab run also needs `GE_RUMBLE_LAB=1` in its
  environment, as Pose Lab needs `GE_POSE_LAB`.
- Shipped figures, unchanged by this plan: pulse 1 at 160 ms for 80 ms,
  pulse 2 at 520 ms for 80 ms, thud motors 0x9000 / 0x3000, tick strength
  8, tick 30 Hz.
- An ordinary build behaves the same (tests) and, after Task 1, its
  objects do not change with the lab's hooks (Task 4 compares them).
- Packaging refuses a lab tree. No What's New line; a new FORK entry.
- AGENTS.md: the 64-bit gate before pushing; a new `test_*.sh` that
  compiles `port/` sources runs at every width `harness_widths.sh` offers
  and is named in `.github/workflows/windows-release.yml` beside
  `test_trigger_feel.sh`.

## Review Focus

1. The mixer and the panel on different threads touching the timeline at
   once: every access goes through one lock in the glue (Task 4); the
   core's functions are not called unlocked.
2. Nonsense figures (pulse 2 before pulse 1, overlapping pulses, zero
   length): clamped ranges and a defined overlap rule. Tests in Task 1
   (`test_overlap_second_takes_over`) and Task 2 (`test_set_clamps`).
3. Mashing Replay: a new click restarts the pulses and the strip. Test in
   Task 2: `test_new_click_restarts_strip`.
4. Typing in a panel field or moving the mouse over the panel must not
   move Bond or turn the view. Checked in Task 5's run.
5. The lab's run must never write the owner's own settings or saves:
   its own folder. Test in Task 3: `test_run_folder_is_the_labs`.

---

### Task 1: Reload Feel's figures in one table (no change in behaviour)

**Files:** `port/include/port_trigger_feel.h`, `port/src/port_trigger_feel.c`,
`port/src/port_trigger_sdl.c`, `scripts/port/test_trigger_feel_reload.c`.

**Interfaces:**
- Produces: `typedef struct { int32_t firstMs, firstLen, secondMs,
  secondLen, thudLow, thudHigh, tickStrength, tickHz, thudOn, tickOn; }
  PortReloadFeelFigures;`
  `const PortReloadFeelFigures *portReloadFeelFigures(void);` (defined in
  `port_trigger_feel.c` under `#ifndef GE_RUMBLE_LAB`, returning a static
  const table of the shipped figures);
  `int32_t portTrigClickPulseAt(const PortReloadFeelFigures *f,
  uint32_t sinceMs);` (1, 2, 0 or `PORT_TRIG_CLICK_OVER`);
  `int32_t portTrigClickPulseLength(const PortReloadFeelFigures *f,
  int32_t pulse);`. `portTrigClickPulse(sinceMs)` stays, as
  `portTrigClickPulseAt(portReloadFeelFigures(), sinceMs)`.

- [ ] **Step 1: Failing tests** in `test_trigger_feel_reload.c`:
  `test_shipped_figures` (the Global Constraints' values, both on);
  `test_unequal_lengths` ({100,40,300,120}: 139→1, 140→0, 419→2,
  420→OVER); `test_overlap_second_takes_over` ({100,200,150,50}: 149→1,
  150→2, 200→OVER); `test_pulse_length` (1→firstLen, 2→secondLen).
- [ ] **Step 2:** `bash scripts/port/test_trigger_feel.sh` — Expected:
  compile failure (names missing).
- [ ] **Step 3: Implement.** `portTrigTickFx` takes strength and Hz from
  the figures; `tickOn == 0` means no tick; the thud uses the figures'
  motors, the pulse's own length, and `thudOn`. Remove `TRIG_CLICK_*`,
  `TRIG_TICK_*`, `RELOAD_THUD_*` and `PORT_TRIG_CLICK_PULSE_MS` (the
  existing timing tests read lengths from the figures instead).
- [ ] **Step 4:** the harness — Expected: `PASS (64-bit)`; Mac video and
  Apple TV device trees build without new warnings.
- [ ] **Step 5:** Commit (`Changelog: none`).

### Task 2: The lab core: live figures and the timeline

**Files:** create `port/include/port_rumble_lab.h`,
`tools/rumble_lab/rumble_lab_core.c`, `scripts/port/test_rumble_lab.c`,
`scripts/port/test_rumble_lab.sh` (sources `harness_widths.sh`, compiles
the core and `port_trigger_feel.c` with `-DGE_RUMBLE_LAB`); name it in
`windows-release.yml`.

**Interfaces:**
- Consumes: Task 1's struct.
- Produces (all in the core, compiled only with `GE_RUMBLE_LAB`):
  - `portReloadFeelFigures()` returning the live table;
    `enum PortRumbleLabField` (one per struct member, in order);
    `int32_t portRumbleLabGet(int field)`,
    `void portRumbleLabSet(int field, int32_t value)` (clamps);
    `const char *portRumbleLabName(int field)`,
    `int32_t portRumbleLabMin(int field)`, `portRumbleLabMax(int field)`;
    `int portRumbleLabFormat(char *out, size_t size)`.
  - Timeline: `void portRumbleLabAudio(const int16_t *stereo,
    uint32_t frames, uint32_t rate, uint64_t mixUs, uint32_t queuedFrames)`;
    `void portRumbleLabClick(uint64_t us)`;
    `void portRumbleLabPickup(uint64_t us)`;
    `void portRumbleLabPulse(int row, int pulse, uint64_t startUs,
    int32_t lenMs)` (row 0 thud, 1 tick);
    `int portRumbleLabStrip(PortRumbleLabStrip *out, int shiftByQueue)`,
    where `PortRumbleLabStrip` holds `peak[750]` (ms -50..699 after the
    click, 0..32767), `pickupMs`, `queueMsAtClick`, and up to 4 pulses
    (row, pulse, startMs, lenMs); returns 0 before any click.

- [ ] **Step 1: Failing tests** in `test_rumble_lab.c`:
  `test_defaults_are_shipped`; `test_set_clamps` (ranges: starts 0..1000,
  lengths 10..500, motors 0..65535, strength 1..8, Hz 1..40, on/off 0..1);
  `test_format_line` (`reload_feel first_ms=160 first_len=80
  second_ms=520 second_len=80 thud_low=36864 thud_high=12288
  tick_strength=8 tick_hz=30 thud=1 tick=1`);
  `test_chunk_lands_in_order` (a 16 ms chunk with one loud sample at
  frame 10*rate/1000, mixed at the click, peaks at ms 10 only);
  `test_burst_continues_stream` (two chunks mixed at the same instant:
  the second's samples land after the first's, not on top);
  `test_gap_restarts_stream` (a chunk mixed 100 ms after the last one
  ended starts at its own mix time); `test_queue_shift` (queued 441
  frames at 44100 Hz moves the sound 10 ms later when shifting, not
  otherwise); `test_pulses_relative_to_click`;
  `test_new_click_restarts_strip`; `test_no_strip_before_click`.
- [ ] **Step 2:** `bash scripts/port/test_rumble_lab.sh` — Expected: fails
  to compile.
- [ ] **Step 3: Implement.** Peaks are `max(|L|,|R|)` per millisecond of
  stream time; a chunk's stream start is the end of the previous chunk
  unless its mix time is later (a gap). Keep about 1.5 s of peaks in a
  ring so the strip can include the ms before the click.
- [ ] **Step 4:** both harnesses — Expected: PASS at every width.
- [ ] **Step 5:** Commit (`Changelog: none`).

### Task 3: The build switch, the packaging refusals and the script

**Files:** `CMakeLists.txt` (option beside `GE_POSE_LAB`),
create `tools/rumble_lab/rumble_lab.cmake` (an object library of the
panel and Pose Lab's vendored ImGui sources, as `pose_lab.cmake` does,
plus the core), `scripts/port/package_linux.py`,
`scripts/port/package_windows.py`, the macOS packaging path
(`macos_build.py`, if it takes a configured tree; otherwise its test
asserts it never sets the option), their existing tests, create
`scripts/port/rumble_lab.py` and `scripts/port/test_rumble_lab.py`.

**Interfaces:**
- Produces: `rumble_lab.py build` (configures `build/mac/rumble-lab` from
  `build/mac/video/CMakeCache.txt`'s `GE_*`, build type and SDL root, plus
  `-DGE_RUMBLE_LAB=ON`, then builds); `rumble_lab.py run [--refresh]`
  (run folder `build/mac/rumble-lab-run`; on first run or `--refresh`,
  copies `midas.ini` and the save files from
  `~/Library/Application Support/Iron Sights`, then sets
  `render_thread=0`, `rumble=1` and player 1 on the controller in the
  copy; starts the game visible with `GE_DATA_ROOT`, `GE_ROM` and
  `GE_RUMBLE_LAB=1`).

- [ ] **Step 1: Failing tests:** `test_rumble_lab.py`:
  `test_lab_options_from_video_cache`, `test_refuses_pose_lab_cache`,
  `test_run_folder_is_the_labs`, `test_settings_copy_sets_lab_keys`;
  the packaging tests: a cache with `GE_RUMBLE_LAB:BOOL=ON` is refused.
- [ ] **Step 2:** run them — Expected: FAIL.
- [ ] **Step 3: Implement** the option (with its `FATAL_ERROR`s), the
  cmake file, the refusals and the script.
- [ ] **Step 4:** the tests pass; `cmake -S . -B
  /private/tmp/.../rl-check -DGE_VIDEO=ON -DGE_RUMBLE_LAB=ON
  -DGE_POSE_LAB=ON` fails to configure with the clash message.
- [ ] **Step 5:** Commit (`Changelog: none`).

### Task 4: The hooks

**Files:** `port/src/audio_pc.c` (beside `portAudioCaptureFrame`),
`port/src/port_trigger_gun.c` (click mark in `portTrigGunClick`; Replay:
`portTrigGunTick` takes the panel's request and plays `GUN_RIFLECOCK_SFX`
then calls `portTrigGunClick`), `port/src/port_trigger_sdl.c` (pickup
when the click is taken, each pulse as it is sent), create
`tools/rumble_lab/rumble_lab_glue.c` (the lock and the clock:
`SDL_GetPerformanceCounter` in microseconds; queued frames from
`SDL_GetQueuedAudioSize`), every hook inside `#ifdef GE_RUMBLE_LAB`.

**Interfaces:**
- Produces: `void portRumbleLabAudioFrame(const int16_t *stereo,
  uint32_t frames)`, `void portRumbleLabNoteClick(void)`,
  `void portRumbleLabNotePickup(void)`, `void portRumbleLabNotePulse(int
  row, int pulse, int32_t lenMs)`, `int portRumbleLabTakeReplay(void)`,
  `void portRumbleLabRequestReplay(void)`, `int
  portRumbleLabStripLocked(PortRumbleLabStrip *out, int shift)`.

- [ ] **Step 1:** Build `build/mac/video` at Task 3's commit and keep
  `objdump -d` of `audio_pc.c`, `port_trigger_gun.c` and
  `port_trigger_sdl.c`'s objects.
- [ ] **Step 2:** Add the hooks; `rumble_lab.py build`. Expected: builds
  with no new warnings.
- [ ] **Step 3:** Rebuild `build/mac/video`; the three disassemblies
  match Step 1's. Run both harnesses.
- [ ] **Step 4:** Commit (`Changelog: none`).

### Task 5: The panel

**Files:** create `tools/rumble_lab/rumble_lab_ui.cpp`; hooks in
`port/fast3d/gfx_sdl2.cpp` beside Pose Lab's two
(`portRumbleLabUiEvent`, `portRumbleLabUiFrame`); the route by which the
game ignores the keyboard and the mouse in a lab run (mouselook, the
pointer grab and key bindings), found where Pose Lab's and play's pointer
decisions are made.

- [ ] **Step 1:** The panel as the design describes: a slider and an
  exact field per field, the two on/off boxes, Replay (button and the R
  key), hide/show (F1), the queue-shift box, Copy (to the clipboard), a
  line suggesting Music volume down, and the strip drawn with ImGui's
  draw list (sound row, pickup mark, thud and tick rows, 50 ms ticks,
  100 ms labels, hover readout). Each change writes `ge: rumble-lab:
  <format line>` to the log.
- [ ] **Step 2:** `rumble_lab.py selftest`: a hidden run
  (`GE_WINDOW_HIDDEN=1`) that requests one Replay after the stage loads
  and logs `ge: rumble-lab: strip sound_peak_ms=<n> pulses=<k>`.
  Expected: `pulses=2` and a sound peak between 0 and 300 ms.
- [ ] **Step 3:** One visible run with the owner present: the panel
  shows; a figure change takes effect on the next Replay; typing in a
  field does not move Bond; the mouse over the panel does not turn the
  view; the pad plays.
- [ ] **Step 4:** Commit (`Changelog: none`; `gfx_sdl2.cpp` is a strict
  gallery input, pending on this branch already).

### Task 6: Guide, inventory, gate

**Files:** create `scripts/port/rumble_lab.md` (build, run, controls,
what the strip shows and cannot show), a new FORK entry via
`fork_inventory.py new "Rumble Lab"`, a line in FORK-128 pointing to it.

- [ ] **Step 1:** Write both; `fork_inventory.py` passes.
- [ ] **Step 2:** The 64-bit gate in the aarch64 container, both
  harnesses in the x86_64 container, `lp64_casts.py check`,
  `lp64_overlays.py check --no-defects`. Expected: all pass.
- [ ] **Step 3:** Commit; then the owner's tuning session, whose figures
  go into Task 1's shipped table as an ordinary Reload Feel change.
