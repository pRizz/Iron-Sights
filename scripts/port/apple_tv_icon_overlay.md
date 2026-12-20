# Apple TV: weapon icons made off screen, behind a progress screen

Design, 2026-12-10. Owner's choice of look: the native tvOS overlay.
Inventory: FORK-019 (the icon cache and its in-process stage) and FORK-123
(the Apple TV build).

## Why

On a fresh install the Apple TV makes the 38 weapon icons in the game's own
process before the title (TV-003). For about 8 seconds the TV shows each gun
on black, white, black and white in turn: the screen flickers. The owner
wants the icons made without anything flickering, and a short, plain
progress indicator meanwhile.

## What happens now

- Windows, Linux and macOS make the icons in a worker process whose window
  is never shown (`weapon_worker.cpp`). Nothing reaches the screen.
- The browser makes them in process, but its startup screen covers the
  canvas and shows "Preparing weapon icons n/38" (`stageProgress` in
  `weapon_cache.cpp` calls `portWebStartupProgress`).
- tvOS makes them in process with nothing over the game. The stage already
  renders into the off-screen 2048x1536 game framebuffer (`gfx_pc.cpp`,
  `icon_stage`); the frame-end present copies every frame to the TV. That
  copy is the flicker. `stageProgress` does nothing there.
- Controller input reaches the game during the in-process stage. A press
  can move Bond or open the watch in the middle of Dam, which may spoil a
  capture (the repeat check then fails the stage, and the HUD keeps names).

## Goals

- Nothing of the stage reaches the screen, on any platform that runs it.
- On tvOS a progress screen covers the stage from its start to its end:
  black, the words "Preparing weapon icons 12/38" and a thin bar under them,
  in the system font, centred.
- No input is needed, and none spoils the stage.

Non-goals: changing how the icons are made, the worker, the browser's own
startup screen, or the 60 s limit.

Anti-goals: a stall in play, a per-frame cost outside the stage, any change
to an ordinary frame's pictures.

## Approaches

1. **Native tvOS overlay** (chosen by the owner). A UIKit view laid over the
   game's view, fed by the stage's existing progress hook, as the browser's
   HTML screen is. Crisp at any TV resolution, no per-frame drawing cost,
   tvOS only.
2. Game-font screen: the same words and bar drawn by the renderer in the
   game's own font. Matches the game and would show on every platform, but
   needs more renderer code on the strict-tier branch and a 2D path that
   does not upset the capture (the console's early present reads the window
   instead of the game framebuffer).
3. Bar only, drawn by the renderer with scissored clears: smallest and
   cross-platform, but no words.

## Design

1. **Frames stay off screen** (`port/fast3d/gfx_pc.cpp`). While the stage is
   busy (`portIconStageBusy`: pending, playing, finishing or returning), the
   frame-end present clears the window to black instead of copying the game
   framebuffer. The capture still reads the game framebuffer, as now. This
   covers tvOS, the browser (whose canvas is hidden anyway) and a native
   `GE_ICON_STAGE=1` run alike.
2. **One progress model** (a small C file under `port/src/`, pure, no SDL or
   UIKit): from the stage's events (began, n of 38 made, ended) it gives
   what the screen shows: visible or not, the label, the bar's fraction.
   `stageProgress` and the stage's end in `weapon_cache.cpp` feed it.
3. **The tvOS view** (`port/src/port_tvos.m` or a new `port_tvos_progress.m`):
   shows the model's state over the game's window, on the main thread
   (updates from the render thread are dispatched there). It appears as the
   stage begins and goes when the stage ends, also when it failed or timed
   out. It takes no focus and no presses.
4. **Input held neutral during the stage** (my call, for the reason above):
   the game reads no controller, keyboard, mouse or touch input while the
   stage is busy, as the worker's `GE_NOINPUT` does. On the Siri Remote,
   Menu goes to the Home screen as on any tvOS loading screen; if the app is
   away long enough for the 60 s limit to pass, the stage ends as failed and
   the next launch tries again (the HUD shows names meanwhile).

## Checks

- A unit test of the progress model (start, each step, the end on success,
  failure and timeout, the label's wording) on every width
  `harness_widths.sh` offers, named in a workflow.
- The ROM-free icon checks that exist (`test_icon_cache.c`,
  `test_weapon_icons.py`) still pass.
- AGENTS.md's render-performance check: the present change touches a
  per-frame path, so `bench.py run --smoke` before and after with a profile
  of each, on the Mac's build; the stage itself is not in a benchmark run.
- Load before play: the view is made at the stage's start, before the title;
  `late_load_audit.py` before and after for the stage the change touches.
- The gallery: a strict-tier change, committed on the branch with
  `midas.galleryDefer` set, as AGENTS.md allows. (That gate was retired on
  2026-12-20, FORK-022; a renderer change needs no gallery now.)
- The Apple TV: the check app (never the owner's), installed fresh so it has
  no icon cache, run with no harness variables while the owner watches; the
  owner confirms no flicker and the progress screen. How and when to run it
  is the owner's call.
- Inventory: FORK-019 and FORK-123 updated. No What's New line: AGENTS.md
  gives a port not yet shipped none, and no tvOS build is shipped; the
  commits end `Changelog: none`. The browser's own change (input held
  during its startup screen) is not one a player could see.

## Left to the builder

The exact hook where input is held neutral, the view's sizes and colours
within "black, centred label, thin bar", and whether the view lives in
`port_tvos.m` or its own file.

## Branch

Work on `tvos/icon-stage-overlay`, cut from `origin/tvos/strict`
(c9777a1c), in its own worktree. It merges into `tvos/strict` only after the
session running the full check in that checkout has finished and the owner
agrees; the laptop lands `tvos/strict` on `main`.
