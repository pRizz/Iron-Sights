# FORK-129 — Rumble Lab

**Status:** asked for by the owner on 2026-12-11 while tuning Reload Feel
(FORK-128): a playground in the running game to change the pulses' delays
and lengths and see the reload's sound and the pulses on one timeline,
"which I can then tell you which values to use". The owner chose a
development build ("The first one, a development build"), the Mac only
for now ("not apple tv"), Reload Feel only ("Just Reload Feel for now"),
and approved the design
([rumble_lab_design.md](../scripts/port/rumble_lab_design.md)) and the
plan ([rumble_lab_plan.md](../scripts/port/rumble_lab_plan.md)) the same
day. Built on branch `claude/dualsense-trigger-feedback-1c9294` and pushed
to `main` at `f2b92132` on 2026-12-11. Its hidden self-test passes; the
owner used it on the Mac the same day (see Validation).

**Inherited behaviour:** upstream has no Reload Feel and no such tool.
Reload Feel's figures were tuned by editing them in the source, building
and playing, eight times in one afternoon (FORK-128's history).

**Now:** `-DGE_RUMBLE_LAB=ON` configures the game as Rumble Lab; it needs a
macOS video build and refuses `GE_POSE_LAB=ON` beside it (both labs hook the
same two places in `gfx_sdl2.cpp`). The variable `GE_RUMBLE_LAB=1` turns
the panel on in a run. [The guide](../scripts/port/rumble_lab.md) is the
owner's manual. In short:

- A Dear ImGui panel (Pose Lab's vendored copy, FORK-113) over the game
  changes every Reload Feel figure live: each pulse's start and length, the
  thud's two motors, the tick's strength (1-8) and frequency, the thud and
  the tick on or off. Replay (R) plays the reload's click and its pulses
  without a reload; Copy puts the figures on the clipboard as one line,
  which every change also writes to the log.
- A strip from 50 ms before the click to 700 ms after it shows the mixed
  sound's peak each millisecond, where the pad code took the click, the
  pulses the figures place from there, and each thud and tick as sent. An
  option moves the sound later by the audio still queued when it was mixed.
- `scripts/port/rumble_lab.py build` makes `build/mac/rumble-lab` from the
  checkout's `build/mac/video` options; `run` plays it from
  `build/mac/rumble-lab-run`, a kept copy of the player's settings and saves
  (the player's folder is only read) with Rumble and Reload Feel on, player
  1 on the controller alone (`p1_hybrid=0`, `mouse=0`) and the render thread
  off; `selftest` replays one click in a hidden, silent Runway run.
- The mouse and keyboard belong to the panel; the controller plays. While
  a field is typed in or the pointer is over the panel, `video.c` blanks the
  game's keys and mouse buttons (`portRumbleLabWantsInput`, beside the
  game's own blank for p1_hybrid); the panel also keeps those events from
  the game. F2 hides the panel (F1 is the game's).

It is never shipped: `package_linux.py`, `package_windows.py` and, through
`package_linux`'s check, `package_macos.py` refuse a tree configured with
`GE_RUMBLE_LAB=ON`; `macos_build.py` configures its own tree and never sets
it. The Apple TV and Windows are not built (the owner's choice); nothing
in the lab is Mac-specific beyond its CMake guard and the script's paths.

**Sources:** the figures are one table read through
`portReloadFeelFigures` (FORK-128): the ordinary build's returns
`g_PortReloadFeelShipped`, a lab build's the live table in
[rumble_lab_core.c](../tools/rumble_lab/rumble_lab_core.c), which also holds
the ranges, the copy line and the timeline: per-millisecond peaks at mix
time (chunks mixed within 2 ms of each other, one burst, laid end to end)
in a 2,048 ms ring, the click's own copy of its window (from the ring for
the 50 ms before it, then as it is mixed, so it lasts until the next
click), the first pickup, and up to four pulses.
[rumble_lab_glue.c](../tools/rumble_lab/rumble_lab_glue.c) takes one lock
for every call and stamps events with SDL's performance counter.
[rumble_lab_ui.cpp](../tools/rumble_lab/rumble_lab_ui.cpp) is the panel and
the self-test; [rumble_lab.cmake](../tools/rumble_lab/rumble_lab.cmake)
builds it. Hooks, each under `#ifdef GE_RUMBLE_LAB`:
`port/src/audio_pc.c` (each mixed chunk and the queue, beside
`portAudioCaptureFrame`), `port/src/port_trigger_gun.c` (the click's mark;
Replay in `portTrigGunTick`), `port/src/port_trigger_sdl.c` (the pickup,
each thud as sent, each tick when the trigger is actually sent its
vibration effect and its end when it is sent anything else, through two
lab-only `TrigSlot` fields; and the log lines below), `port/src/video.c` (the input blank),
`port/fast3d/gfx_sdl2.cpp` (events and the frame, beside Pose Lab's),
and `CMakeLists.txt` (the option). The header is
[port_rumble_lab.h](../port/include/port_rumble_lab.h). `gfx_sdl2.cpp` is a
strict hand-gallery input, so the gallery is regenerated before this
reaches `main`, with FORK-127's and FORK-128's.

The lab's log (`game.log` in the run folder) traces each click:
`ge: rumble-lab: click`, `pickup +N ms`, each thud `sent at +N ms` with
SDL's answer or `NOT sent` with the three things that gate it (a
controller, free motors, play), each `tick N sent`, and each trigger
effect that `carried the thud` (FORK-128) with the milliseconds left.

**Validation:** `bash scripts/port/test_rumble_lab.sh` (the lab core, ROM-free,
named in `windows-release.yml`: shipped defaults, clamping, the copy line,
a chunk landing at its millisecond, a burst continuing the stream, a gap
restarting it, the queue shift, pulses and the first pickup relative to the
click, a new click restarting the strip, no strip before a click) and
the review's cases: steady chunks after a burst landing at their mix
time, the strip keeping its sound through three more seconds of play and
the sound just before the click, a tick's end setting its length) and
`python scripts/port/test_rumble_lab.py` (the tree's options, refusing a
Pose Lab tree, the run folder never writing the player's files, the lab's
settings, the environment, the self-test's settings and verdict) passed on
the Mac on 2026-12-11, with `test_trigger_feel.sh`, `test_package_macos.py`,
`test_macos_build.py`, `test_pose_lab.py` and `test_distribution.py`'s new
refusal test (that file's `test_runtime_inline_model_texels` cannot compile
`-m32` on the Mac). Configuring with both labs on fails with the clash
message. The disassembly of the ordinary Mac build's `audio_pc`,
`port_trigger_gun`, `port_trigger_sdl`, `port_trigger_feel` and `gfx_sdl2`
objects, and of `video.c` after its blank, is identical before and after
the hooks. A fresh review of the whole range on 2026-12-11 found the strip
drawing the sound about one queue length late (twice with the queue option
on) and losing it two seconds after the click, the game still reading keys
typed into the panel, a tick drawn when none was sent, and pulse 1 dropped
when set after pulse 2; each was fixed with a test that failed first,
except the input blank, which only a run with the game can show.
`rumble_lab.py selftest` then passed: Runway loaded hidden, the replayed
click's loudest millisecond was 135 ms after the click as mixed (291 ms
before the fix; level 7,804), the pad code took it at 55 ms, and no pulse
was sent (no pad in a hidden run). In the containers on 2026-12-11: the aarch64 64-bit gate
(`lp64_diagnostics` gate, narrowing and unprototyped checks over
`build/lp64/gate` and `gate-video`, 401 and 446 files) passed;
`test_trigger_feel.sh` and `test_rumble_lab.sh` passed at 32 and 64 bits
in the x86_64 container; `lp64_casts.py check` and
`lp64_overlays.py check --no-defects` passed. The ordinary gate trees do
not compile the lab's files; the harness compiles its core.

The first visible runs with the owner's DualSense, on the Mac on
2026-12-11, found no thud felt on a reload. The log lines above, added
for it, showed every thud sent and accepted by SDL in the same poll as
its tick; with Tick off in the panel the owner felt both, which led to
FORK-128's fix (a trigger effect carrying the thud), after which the
owner felt them with the tick on. The panel's other checks (typing into
a field, the strip's bars) were not yet reported.

**The lab never has the RetroAchievements client (2026-12-26,
[FORK-136](FORK-136.md)).** The lab's tree takes the video tree's `GE_`
options, and `CMakeLists.txt` refuses the client in a lab. Since the
releases have the client, a video tree may too, and the lab's configure
would then have stopped at that refusal. `lab_options` in
`scripts/port/rumble_lab.py` now sets `GE_RETROACHIEVEMENTS`, `GE_RA_TEST` and
`GE_RA_STUDY` off whatever the video tree has
(`test_a_lab_never_has_the_retroachievements_client`). No lab was built
for this change.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 9) the lab's three
files are moved to SDL3 by reading (`rumble_lab_ui.cpp`, `rumble_lab_glue.c`,
`rumble_lab.cmake`'s backend file). The lab is built only on a Mac, whose
build still names SDL2 until its stage, so it was not compiled or run. The
text above describes `main`.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Tasks 6 and 8):** the
Mac's Rumble Lab takes the pinned SDL3 every other Mac tree takes:
`tools/rumble_lab/rumble_lab.cmake` adds `SDL3_MACOS_ROOT`'s `include` for
`<SDL3/SDL.h>`, and `rumble_lab.py` carries `SDL3_MACOS_ROOT` from the
video tree's options to the lab's tree. On the Mac (M4 Max, 2026-12-29)
`rumble_lab.py build` built the lab (`OK: 702 weak references, 0 strong`)
and its hidden `selftest` with the ROM passed; `test_rumble_lab.py` passes.
The window and a controller's motors were not tried by a person.
