# Rumble Lab: design

Owner request, 2026-12-11, while tuning Reload Feel (FORK-128) by asking
for one value at a time over a dozen reinstalls: a playground inside the
running game to change the reload pulses' figures live, feel and hear the
result at once, and see the pulses and the reload sound drawn on one time
axis, then report the figures to settle on.

## Intent

Tuning by message and reinstall costs minutes per figure and cannot show
why a timing feels right. The lab makes each try seconds long, and the
drawn sound lets the owner line pulses up with what they hear. It also
answers an open question: the owner's settled pulses (160 ms and 520 ms
after the click) do not match the sound's snaps measured from the decoded
sample (about 73 ms and 200 ms at the pitch the game plays it), and the
gap between them is not a constant delay. The live drawing shows the
sound the game actually mixes.

## Goals, non-goals, anti-goals

- Goal: every Reload Feel figure is changeable while playing, takes
  effect on the next click, and is shown with its value.
- Goal: a replay control fires the click (its sound and its pulses)
  without a reload, as often as wanted.
- Goal: a strip draws, from just before the click to after the second
  pulse, the mixed sound and the pulses as sent, on one millisecond axis.
- Goal: the chosen figures can be read off the panel and are written to
  the game's log.
- Non-goals: other haptics (trigger pulls, rattle, hit rumble), the Apple
  TV, Windows, saving figures between runs, a shipped feature.
- Anti-goals: any change to what an ordinary build does or draws; the lab
  reaching a release; the panel taking the pad from the game.

## Constraints

- A development build like Pose Lab (FORK-113): `-DGE_RUMBLE_LAB=ON`, never
  shipped, its own build tree; an ordinary build compiles none of it and
  keeps Reload Feel's figures as constants (compare its object code
  before and after, as Pose Lab's hooks require).
- macOS only for now (owner decision, 2026-12-11). The native macOS build
  (`build/mac/video`'s options) is the base.
- The lab's hooks in `port/fast3d/gfx_sdl2.cpp` are strict-tier hand
  gallery inputs; this branch already needs the gallery regenerated on
  the Windows PC (FORK-127, FORK-128), which covers them.
- AGENTS.md rules apply: a FORK entry; no What's New line (not shipped);
  the 64-bit gate; the packaging tools refuse a lab build, as they refuse
  Pose Lab.

## Approaches

1. **A development build with an in-game panel (chosen).** The game runs
   normally with the pad; a Dear ImGui panel, the library Pose Lab already
   vendors and builds on macOS, floats over it with the values and the
   strip. The player build is untouched.
2. A hidden watch page in the normal game: no separate build, but every
   player build carries it and the repository's settings, reset, help and
   input rules (keyboard, mouse, pad, touch) all apply to a tuning tool.
3. An outside panel (a web page on the Mac or a phone) driving the game
   over the network: richest to look at, most work, and the network adds
   a delay between the panel and the pad.

Owner decision, 2026-12-11: the first.

## What the owner sees

The Mac window shows the game, played with the DualSense as usual. A
panel floats in a corner (movable, ImGui's own window):

- **Values** (each a slider, with a field to type an exact figure):
  - Pulse 1 start, Pulse 1 length, Pulse 2 start, Pulse 2 length (ms after
    the click; starting at 160, 80, 520, 80);
  - Thud low motor, Thud high motor (0-65535; 0x9000, 0x3000);
  - Tick strength (1-8, before the Adaptive Triggers level's scaling; 8)
    and Tick frequency (Hz; 30);
  - Thud on/off and Tick on/off, to feel each alone.
- **Replay click** button (and a keyboard key) plays the click's sound and
  its pulses, without a reload.
- **Strip**: about -50 ms to +700 ms around the latest click. Top row: the
  mixed sound's level (both channels' peak per millisecond). Below it: one
  bar per pulse as actually sent, the thud row and the tick row apart, and
  a tick mark every 50 ms with labels every 100 ms. Hovering shows the
  time under the pointer.
- **Copy line**: the current figures as one line of text, also written to
  the log each time a value changes.

The mouse and keyboard belong to the panel and the game ignores them; the
pad belongs to the game. A key hides and shows the panel.

## How (decided)

- **Figures as lab values.** Reload Feel's figures (`TRIG_CLICK_FIRST_MS`,
  `TRIG_CLICK_SECOND_MS`, the pulse length, `RELOAD_THUD_LOW/HIGH`,
  `TRIG_TICK_STRENGTH`, `TRIG_TICK_HZ`) are read through a macro that is
  the constant itself in an ordinary build and the lab's live value in a
  lab build, in the manner of `PORT_POSE_LAB_F`. The two pulses get their
  own lengths (the shipped build keeps both at 80 ms), and
  `portTrigClickPulse` stays the one place the timing is decided, so its
  tests keep covering it.
- **Replay.** The panel sets a request; the game's next gun tick notes a
  click for player 1 and plays `GUN_RIFLECOCK_SFX`, as `gunfire.c` does,
  so sound and pulses come from the same paths as a real reload.
- **The sound.** The mixer's output (the call that already feeds
  `GE_AUDIO_CAPTURE` in `audio_pc.c`) also goes, in a lab build, into a
  short ring of per-millisecond peaks stamped with the time it was mixed;
  the click and each pulse sent are stamped on the same clock
  (`SDL_GetTicks` or a finer counter). The strip shows mix time; the
  panel also shows the audio queue's length at the click (what SDL had
  still to play), with a toggle to shift the sound by it, so the drawn
  sound is when it leaves the game rather than when it was mixed. What the
  Mac's own output and the speakers add is not knowable and is said so on
  the panel.
- **Pulses as sent.** `trigReloadFeel` and the thud record when each
  pulse actually starts and ends on the pad (the poll it was sent in), so
  the strip shows the real timing, poll steps included.
- **Panel.** A lab-only ImGui source beside Pose Lab's (sharing its
  vendored ImGui, not its panel), hooked at the same two places in
  `gfx_sdl2.cpp` (the event loop and before the swap), guarded by
  `GE_RUMBLE_LAB`. `GE_RUMBLE_LAB` and `GE_POSE_LAB` cannot both be on.
- **Running it.** `python scripts/port/rumble_lab.py build` configures and
  builds `build/mac/rumble-lab` with `build/mac/video`'s options;
  `run` starts it visible, with the owner's ROM and a data folder of its
  own (a copy of the owner's settings and saves, refreshed on request), so
  the owner's own runtime is untouched.

## Calls made after the builder check

- **The strip's zero** is when the game starts the click's sound. The
  pulses are timed from the input poll that picks the click up, a game
  frame or so later; the strip marks that pickup, and the sliders keep
  their shipped meaning (ms after the pickup), so the figures copy straight
  into Reload Feel.
- **The sound's placement.** The mixer makes about 16 ms of sound a call,
  sometimes several calls at once, so each millisecond's peak is placed by
  its position in the output stream from its chunk's mix time, not by the
  call's clock; the queue shift then applies on top.
- **Music.** The panel suggests turning the game's Music volume down so
  the click's snaps stand out; the lab does not separate the click's own
  sound inside the synth.
- **Run setup.** As Pose Lab does, the lab runs with `render_thread=0` so
  the panel draws on the GL thread, and its copied settings keep Rumble on
  and player 1 on the controller, so the thud plays.

## Left to the builder

The panel's exact layout and look, slider ranges beyond those above, the
strip's colours and scale, the ring's size, the hide key and the replay
key, the macro's name, and how the lab's state is split across files.

## Checks

- ROM-free: the existing `test_trigger_feel.sh` passes unchanged against
  the ordinary figures; new tests for per-pulse lengths and for the lab's
  value table (clamping, defaults equal to the shipped figures).
- An ordinary Mac build's objects for the touched files are the same
  before and after (the figures stay constants).
- `rumble_lab.py build` and `run` on the Mac: the panel shows, a change
  takes effect on the next click, Replay plays sound and pulses, the
  strip's sound lines up with a `GE_AUDIO_CAPTURE` recording of the same
  click, and the packaging tools refuse the lab tree.
- With the owner: a tuning session on the DualSense, and the figures they
  settle on go into Reload Feel as an ordinary change.
