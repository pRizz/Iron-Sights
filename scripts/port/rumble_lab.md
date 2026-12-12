# Rumble Lab

Rumble Lab (FORK-129) is a development build of the game for the Mac in
which Reload Feel's figures (FORK-128) change while you play. A panel over
the game sets when each pulse starts and how long it lasts, the thud's two
motors and the trigger tick, replays the reload's click, and draws the last
click on one millisecond strip: the sound the game mixed, the moment the pad
code took the click, and each thud and tick as it was sent. When the feel is
right, Copy puts one line of figures on the clipboard to hand over; they go
into the shipped table (`port/src/port_trigger_feel.c`) as an ordinary
Reload Feel change.

It is never shipped: the packaging tools refuse a lab tree.

## Build and run

```bash
python scripts/port/rumble_lab.py build
```

```bash
python scripts/port/rumble_lab.py run
```

`build` configures `build/mac/rumble-lab` with the options of this
checkout's `build/mac/video` tree plus `-DGE_RUMBLE_LAB=ON`, and builds it.
Build the video tree first (the macOS plan has its line). Pose Lab and
Rumble Lab share the panel's hooks, so one tree cannot be both.

`run` plays from `build/mac/rumble-lab-run`. The first run copies your
settings and saves from `~/Library/Application Support/Iron Sights`, which
is only read, and later runs keep the lab's copy; `--refresh` copies them
again. The copy keeps Rumble and Reload Feel on, puts player 1 on the
controller alone (Player 1 hybrid off, no mouselook) and turns the render
thread off, since the panel draws on the thread that owns the window. The
log is `build/mac/rumble-lab-run/game.log`. `--rom` names the ROM when it is
not in this checkout or the main one.

```bash
python scripts/port/rumble_lab.py selftest
```

The self-test plays Runway hidden and silent, replays the click once, logs
the strip's figures and checks that the sound was recorded within 300 ms of
the click. It has no pad, so no pulse is sent and none is checked: that
takes a run with your controller.

## Controls

The controller plays the game. The mouse and keyboard belong to the panel:
while a field is being typed in, or the pointer is over the panel, the game
sees no key and no mouse button (in menus too). In play, once the controller
has claimed player 1, the lab's settings keep the keyboard and mouse from
Bond altogether.

| Control | What it does |
|---|---|
| Sliders, number fields | a figure; drag, or type a number and press Return |
| Thud, Tick | each part of the feel on or off |
| Replay (R) | the reload's click and its pulses, without a reload; it plays at the next gun tick, so only in play |
| Copy | the figures as one line, on the clipboard and in the log |
| Shipped figures | back to the figures the game ships |
| Sound when heard (queue) | moves the sound later by the audio still queued when the click was mixed |
| F2 | hides or shows the panel |

Every change writes `ge: rumble-lab: set reload_feel first_ms=...` to the
log, so the figures you tried are kept even without Copy.

Each click is traced in the log too, for when a pulse is not felt:
`click`, `pickup +N ms`, each thud `sent at +N ms` with SDL's answer (0
is accepted) or `NOT sent` with what stopped it (`controller`,
`motors_free` for the game's own rumble, `in_play`), each `tick N sent`,
and each trigger effect that `carried the thud` while one played.

## The strip

The strip runs from 50 ms before the click to 700 ms after it. Zero is when
the game started the click's sound (`GUN_RIFLECOCK_SFX`).

- **Sound:** the loudest sample the mixer produced in each millisecond,
  at the time it was mixed. Chunks the game mixes together in one go are
  laid end to end; every other chunk starts at its own mix time. Turn the
  Music volume down so the click stands alone. The strip keeps the click's
  sound until the next click.
- **Pink line:** when the pad code took the click, the moment Reload Feel's
  times count from.
- **Outlines:** the pulses the figures place, counted from the pink line.
- **Filled bars:** the thuds (orange) and ticks (green) as they were sent.
  A tick is sent only to a DualSense in play with Adaptive Triggers on, and
  its bar ends when the trigger was sent something else; a thud is sent only
  with Rumble free, and its bar is the length asked of the motors.
- Pulse 2 set to start before pulse 1 simply plays first: the pulses play
  in time order.
- **Hover:** the millisecond under the pointer and the sound's peak there.

What it cannot show: when the sound leaves the speakers. The mixer's time
is not the speaker's, and the queue shift only adds the audio waiting in
SDL's queue; the device's own buffer and the output's latency are not
counted. Nor does it show when the pad's motors move, only when the game
sent the command. Feel decides; the strip is a cue.

## How it works

The ordinary game reads Reload Feel's figures from one shipped table
(`portReloadFeelFigures`); a lab build replaces it with the live table in
`tools/rumble_lab/rumble_lab_core.c`. The game's hooks (`audio_pc.c`,
`port_trigger_gun.c`, `port_trigger_sdl.c`, `gfx_sdl2.cpp`) sit under
`#ifdef GE_RUMBLE_LAB` and reach the core through
`tools/rumble_lab/rumble_lab_glue.c`, which holds the lock and the clock.
The panel is `tools/rumble_lab/rumble_lab_ui.cpp`. An ordinary build's
objects are unchanged by the hooks; compare their disassembly after
changing one. `bash scripts/port/test_rumble_lab.sh` and
`python scripts/port/test_rumble_lab.py` test the core and the script
without a ROM.
