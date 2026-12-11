# Apple TV icon progress screen: implementation plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps
> use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The first run's weapon icons are made without any frame of the
stage reaching the screen, and tvOS shows a native progress screen
("Preparing weapon icons 12/38" over a thin bar) while they are made.

**Architecture:** The renderer blanks the window instead of presenting the
game framebuffer while the icon stage is busy. A pure C model turns the
stage's events into what the progress screen shows; `weapon_cache.cpp`
feeds it and hands each state to a tvOS UIKit view. Pad, keyboard and touch
input reads neutral while the stage is busy.

**Tech Stack:** C/C++ (fast3d renderer, game port), Objective-C/UIKit
(tvOS), CMake, bash test harnesses.

**Spec:** [apple_tv_icon_overlay.md](apple_tv_icon_overlay.md)

## Global Constraints

- Work in `/Users/peterryszkiewicz/Repos/Iron-Sights-icon-overlay`, branch
  `tvos/icon-stage-overlay` (from `origin/tvos/strict` c9777a1c). Never
  edit, build in or commit to `../Iron-Sights-tvos-strict`; never push
  to or merge into `tvos/strict` or `main` without the owner's word.
- Label copy, exact: `Preparing weapon icons %d/%d` (completed, total);
  total is `PORT_ICON_IMAGES` (38).
- The owner's app `io.github.prizz.iron-sights` is never uninstalled; only
  the check app (`tvos_build.py --check`) goes on and off the Apple TV, and
  only after the owner says when.
- Commits that touch `src/`, `port/` or `include/` end with
  `Changelog: none` (AGENTS.md: a port not yet shipped gets no What's New
  line; tvOS has none). Every message ends with
  `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Never
  `--no-verify`.
- Every commit updates the inventory: FORK-019 (icon stage) and FORK-123
  (tvOS). `python3 scripts/port/fork_inventory.py` must pass.
- `midas.galleryDefer` is set in this clone; a strict-tier commit on this
  branch passes the hook with the gallery reported stale. Do not
  regenerate the gallery here.
- New test harnesses source `scripts/port/harness_widths.sh`, run at every
  width it offers, and are named in `.github/workflows/windows-release.yml`
  beside `test_tvos_life.sh`.
- Per-frame code asks no GL query; the blank uses `gfx_rapi` calls only.

## Review Focus

1. **The stage fails or times out:** the progress screen must still go
   away and the title must follow (Task 2 test
   `end_hides_after_any_finish`; Task 4 simulator run, where the stage
   gives up at icon 1-7).
2. **Presses during the stage:** a Siri Remote, controller or keyboard
   press must neither open the watch nor spoil a capture (Task 3; Task 5
   device run with the owner pressing buttons).
3. **The app sent to the Home screen mid-stage and back:** the screen
   stays until the stage ends or its 60 s limit passes, then goes (Task 5,
   the owner's run).
4. **Ordinary frames unchanged:** outside the stage the present is the
   same call as before (Task 1 benchmark; the review checks the diff).
5. **A step after the end:** a late progress update must not show the
   screen again (Task 2 test `step_after_end_stays_hidden`).

---

### Task 1: Stage frames never reach the window

**Files:**
- Modify: `port/fast3d/gfx_pc.cpp` (`gfx_end_frame` near the
  `gfx_icon_stage_capture(); if (game_renders_to_framebuffer)` lines;
  `gfx_ge_con2d_set`'s early present)
- Modify: `fork_changes/FORK-019.md`

**Interfaces:**
- Consumes: `int portIconStageBusy(void)` (`port/include/port_icon_cache.h`,
  stubbed to 0 in `port/src/port_icon_stubs.c`).
- Produces: `static void gfx_present_or_blank(void)` in `gfx_pc.cpp`.

- [ ] **Step 1: Build the "before" macOS tree from the unchanged branch**

Run: `cmake -S . -B build/mac/video-before -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/mac/video-before`
Expected: `build/mac/video-before/IronSights` exists. (Several minutes; tell
the owner the estimate.)

- [ ] **Step 2: Add `gfx_present_or_blank`**

While `portIconStageBusy()`, it binds the window
(`gfx_rapi->start_draw_to_framebuffer(0, 1)`) and clears it
(`gfx_rapi->clear_framebuffer(true, true)`, which clears to black);
otherwise it calls `gfx_present_game_fb()`. Use it at the frame-end
present and in `gfx_ge_con2d_set`'s early present. A comment names
FORK-019 and says why (the stage's frames flickered on tvOS).

- [ ] **Step 3: Build the "after" tree and check the stage natively**

Run: `cmake -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/mac/video`
Then, with an empty scratch cache folder:
`GE_ROM="$ROM" GE_ICON_STAGE=1 GE_ICON_CACHE_DIR=<scratch> build/mac/video/IronSights`
Expected log: `ge: icons: prepared 38/38`, `cache write complete`,
`in-process preparation ready`; the window stays black until the legal
screen. Write the run's log to the scratchpad, not the repo.

- [ ] **Step 4: Smoke benchmark, before and after, one session**

Run: `python3 scripts/port/bench/bench.py run --smoke --build before=build/mac/video-before/IronSights --build after=build/mac/video/IronSights --out build/mac/bench/icon-overlay.json`
(with `GE_ROM` set; add `--hidden` only if the owner is using the Mac,
and say so). Expected: after within the runs' own range of before.
`GE_PROFILE` is Windows-only (macos.md "Cost"): record that no profile was
possible on the Mac.

- [ ] **Step 5: Load audit, before and after**

Run `python3 scripts/port/late_load_audit.py --exe <tree>/IronSights --no-pack --env GE_WINDOW_HIDDEN=1 --env SDL_MAC_BACKGROUND_APP=1 --keep --out build/mac/late-loads-<before|after>`
for both trees. Expected: no new or costlier `late load` line.

- [ ] **Step 6: Record and commit**

FORK-019 gets the behaviour (stage frames blanked, why, the
`portIconStageBusy` states), the benchmark's before/after figures, the
audit's result and the native run. Run
`python3 scripts/port/fork_inventory.py`, then commit
`gfx_pc.cpp` and `fork_changes/FORK-019.md`.

### Task 2: The progress model

**Files:**
- Create: `port/include/port_icon_progress.h`, `port/src/port_icon_progress.c`
- Test: `scripts/port/test_icon_progress.c`, `scripts/port/test_icon_progress.sh`
- Modify: `.github/workflows/windows-release.yml` (next to
  `bash scripts/port/test_tvos_life.sh`), `fork_changes/FORK-019.md`

**Interfaces:**
- Produces:
  ```c
  typedef struct PortIconProgress { int visible, completed, total; } PortIconProgress;
  void portIconProgressBegin(PortIconProgress *p, int total);
  void portIconProgressStep(PortIconProgress *p, int completed); /* clamped to 0..total; ignored when hidden */
  void portIconProgressEnd(PortIconProgress *p);
  /* Writes the label; returns 0 (and writes "") when hidden. */
  int portIconProgressLabel(const PortIconProgress *p, char *out, size_t size);
  float portIconProgressFraction(const PortIconProgress *p); /* 0..1; 0 when total < 1 */
  ```
  Plain C, no SDL; compiled into every build by `port/src/*.c`'s glob.

- [ ] **Step 1: Write the failing tests** (Arrange/Act/Assert comments,
  `CHECK` macro as in `test_tvos_life.c`)

- `begin_shows_zero_of_total`: Begin(38) → visible 1, label
  `"Preparing weapon icons 0/38"`, fraction 0.
- `step_updates_label_and_bar`: Begin(38), Step(12) → label
  `"Preparing weapon icons 12/38"`, fraction 12/38.
- `step_clamps_to_range`: Step(40) → completed 38; Step(-1) → 0.
- `end_hides_after_any_finish`: Begin(38), Step(5), End → visible 0, label
  returns 0 and `""`.
- `step_after_end_stays_hidden`: End then Step(38) → visible 0.
- `label_fits_a_small_buffer`: size 8 → NUL-terminated, no overflow.

- [ ] **Step 2: Write `test_icon_progress.sh`** after `test_tvos_life.sh`
  (`set -euo pipefail`, `harness_widths`, `-Wall -Wextra -Werror
  -Iport/include`), printing `test_icon_progress: PASS (<width>-bit)`.

- [ ] **Step 3: Run it to see it fail**

Run: `bash scripts/port/test_icon_progress.sh`
Expected: compile failure (`port_icon_progress.c` missing).

- [ ] **Step 4: Implement `port_icon_progress.c`** (`snprintf` for the
  label).

- [ ] **Step 5: Run it and the harness checker**

Run: `bash scripts/port/test_icon_progress.sh && bash scripts/port/test_harness_widths.sh`
Expected: a PASS line per width; the checker passes.

- [ ] **Step 6: Commit** the five files and the FORK-019 note.

### Task 3: Input reads neutral while the stage is busy

**Files:**
- Modify: `port/src/libultra_shim.c` (the `if (portConIsOpen())` branch
  near line 1459, and the `portWebTouchPoll` call after it),
  `fork_changes/FORK-019.md`

**Interfaces:**
- Consumes: `int portIconStageBusy(void)`.

- [ ] **Step 1: Neutralise pads during the stage.** The console branch's
  condition becomes `portConIsOpen() || portIconStageBusy()` (its loop
  already zeroes every pad, keyboard pad 0 included, and calls
  `portInputPadNeutral`); `portWebTouchPoll` runs only when
  `!portIconStageBusy()`. Comment: why (a press could open the watch or
  spoil a capture; FORK-019). Mouse look is left: the browser's overlay
  keeps the pointer off the canvas, and tvOS has no mouse; say so in
  FORK-019.

- [ ] **Step 2: Rebuild the macOS tree and rerun Task 1 Step 3,** holding
  keys (fire, Start) during the stage. Expected: the same three log lines;
  no `non-repeatable capture`.

- [ ] **Step 3: Commit** `libultra_shim.c` and FORK-019.

### Task 4: The tvOS progress view

**Files:**
- Create: `port/src/port_tvos_progress.m`
- Modify: `port/include/port_tvos.h`, `CMakeLists.txt` (the tvOS
  `target_sources` and its `-fobjc-arc -Wall -Wextra -Werror` list),
  `port/fast3d/weapon_cache.cpp` (`portIconStageBegin`, `stageProgress`,
  `portIconStageFrontTick`), `fork_changes/FORK-123.md`,
  `fork_changes/FORK-019.md`

**Interfaces:**
- Consumes: Task 2's `PortIconProgress` functions.
- Produces: `void portTvosIconProgressShow(int visible, int completed, int total);`
  in `port_tvos.h`.

- [ ] **Step 1: Feed the model in `weapon_cache.cpp`.** A static
  `PortIconProgress`: Begin(`PORT_ICON_IMAGES`) in `portIconStageBegin`,
  Step in `stageProgress`, End in `portIconStageFrontTick` where the state
  returns to none. After each, under `#if defined(GE_TVOS) && defined(GE_VIDEO)`,
  call `portTvosIconProgressShow` with the model's fields. The web's
  `portWebStartupProgress` calls stay as they are.

- [ ] **Step 2: Write `port_tvos_progress.m`.** One black, full-window
  `UIView` added on top of the scene's window (the first `UIWindowScene`
  in `UIApplication.sharedApplication.connectedScenes`, its key or first
  window), autoresizing to fill it, `userInteractionEnabled = NO`, holding
  a centred `UILabel` (white, system font, about 38 pt; text from
  `portIconProgressLabel`) and below it a `UIProgressView` about 600 pt
  wide (`progress` from `portIconProgressFraction`). Shown when visible,
  removed when not. Calls off the main thread go through
  `dispatch_async(dispatch_get_main_queue(), ...)`; on it they apply at
  once. Log `ge: tvos: icon progress shown` and `... hidden` once each.

- [ ] **Step 3: Build the simulator tree and app, and run it**

Run (`ROM` set): `python3 scripts/port/tvos_build.py sdl --sdk appletvsimulator`,
`cmake -S . -B build/tvos/video -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvsimulator -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/tvos/video`,
`python3 scripts/port/tvos_build.py app --sdk appletvsimulator`,
`python3 scripts/port/tvos_build.py run --rom "$ROM" --seconds 8`.
Expected: the screenshot in `build/tvos/run` shows the black screen,
label and bar; the log has `icon progress shown`, then (the simulator's
renderer gives up after icon 1-7) `in-process preparation failed` and
`icon progress hidden`. A second run with `--seconds 60` shows the title.

- [ ] **Step 4: Run the existing tvOS and icon checks**

Run: `python3 scripts/port/test_tvos_build.py && python3 scripts/port/test_tvos_cmake.py && python3 scripts/port/test_tvos_guards.py && python3 scripts/port/test_audit_buffers.py && python3 scripts/port/test_weapon_icons.py && bash scripts/port/test_tvos_life.sh && bash scripts/port/test_icon_progress.sh`
Expected: all pass. Also the macOS tree's 64-bit gate:
`python3 scripts/port/lp64_diagnostics.py gate build/mac/video`.

- [ ] **Step 5: Commit** with FORK-123 (the view, the simulator run) and
  FORK-019.

### Task 5: The owner's check on the Apple TV

**Files:**
- Modify: `fork_changes/FORK-123.md`, `scripts/port/apple_tv_icon_overlay.md`
  (status line)

- [ ] **Step 1: Ask the owner** when to run and whether they will watch
  and press buttons. Do not wake the TV or press anything.

- [ ] **Step 2: Build the device tree and check app**

Run: `python3 scripts/port/tvos_build.py sdl --sdk appletvos`,
`cmake -S . -B build/tvos/video-device -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/tvos.cmake -DGE_TVOS_SDK=appletvos -DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64 -DGE_VIDEO=ON && cmake --build build/tvos/video-device`,
`python3 scripts/port/tvos_build.py app --sdk appletvos --check`.

- [ ] **Step 3: A fresh check app on the TV, no harness variables**

Run: `python3 scripts/port/tvos_build.py device-run --rom "$ROM" --device 00008110-0019259021D9A01E --seconds 4`
(the screenshot lands mid-stage), then again with `--seconds 60`.
Expected: the first `shot.png` shows the progress screen; the log has
`prepared 38/38`, `cache write complete`; both end `uninstalled; no check
app left`. The owner confirms no flicker, the screen, and that presses
did nothing.

- [ ] **Step 4: Record and commit.** FORK-123 gets the device run and the
  owner's confirmation; the design's status line says done. Delete
  `build/tvos/device-run`, `build/tvos/run`, `build/mac/late-loads-*` and
  the scratch cache before any push.

- [ ] **Step 5: Ask the owner** whether the full check in
  `../Iron-Sights-tvos-strict` has finished, and whether to merge
  `tvos/icon-stage-overlay` into `tvos/strict` and push it.
