# FORK-128 — Reload Feel

**Status:** Asked for by the owner on 2026-12-11 during the DualSense
tuning of [FORK-127](FORK-127.md), designed and approved the same day
([reload_feel_design.md](../scripts/port/reload_feel_design.md), plan
[reload_feel_plan.md](../scripts/port/reload_feel_plan.md)). Built on
FORK-127's branch `claude/dualsense-trigger-feedback-1c9294` and pushed
to `main` with it at `f2b92132` on 2026-12-11; tuned on the owner's DualSense on the Apple TV, where the owner
confirmed the final timing on 2026-12-11.

**Inherited behaviour:** Upstream rumbles a controller only when the game
drives its Rumble Pak (`portInputRumble` in `port/src/input_pc.c`: a
500 ms burst at 0xC000 on each start, cut by each stop). A reload and a
draw play the game's "cock" click (`GUN_RIFLECOCK_SFX`, as the hand enters
`GUN_ANIM_STATE_RELOAD_SWAP` in `gunTickHandState`) and nothing is felt.

**Now:** when the game plays that click, for a reload or a draw, the
player's controller pulses twice, once for each of the click's two snaps
(owner decisions, 2026-12-11: both the pad and the trigger; reloads and
draws alike, as the sound does; caught beside the game's own click; a
pulse for each snap the owner hears). The click is one sound, not an
unload and a reload: decoded from the ROM's sfx bank (sound 50, 1,616
samples at 22,050 Hz, about 73 ms) and played at key 40 against the
synth's base of 60, so at 0.315 speed, about 230 ms; its high-passed
energy shows one snap peaking about 73 ms in and a second, after a clear
dip, about 200 ms in. Pulses at the sound's own 125 ms spacing (80 ms
each) felt like one rumble on the pad, so at the owner's request (2026-12-11,
"ok if this does not line up perfectly with the sound") they are shorter
and further apart, then placed by feel over several tries (both 50 ms
later, the second 30 ms later, both 50 ms later again, then both 30 ms
later with the length back to 80 ms, since a 50 ms pulse sometimes felt
short, then both 30 ms later again, then the second 20 ms later four
times, to 160 ms and 520 ms), then both earlier by the owner in Rumble
Lab (FORK-129) on the Mac, the same day: 80 ms each, the first 102 ms
after the click and the second 458 ms after it
(`portTrigClickPulse`: 102-182 ms and 458-538 ms). The
figures are one table, `g_PortReloadFeelShipped` in
[port_trigger_feel.c](../port/src/port_trigger_feel.c), read through
`portReloadFeelFigures`: each pulse's start and length, the thud's motors,
the tick's strength and frequency, and a switch each for the thud and the
tick. [Rumble Lab](FORK-129.md) is a Mac development build that changes
them live to find new figures. Each pulse is:

- the player's own pad thuds through its rumble motors (80 ms, low motor
  0x9000, high 0x3000), only with Rumble on for that pad, only on a pad
  opened as an SDL game controller (a custom-mapped pad opened as a raw
  joystick, and a raphnet adapter's Rumble Pak, get none), not for player
  1's pad when player 1 plays with mouse and keyboard, only while that
  player is in play (not in an attract demo, a pause, the watch or an
  unfocused window, as for the triggers), and never while the game's own
  rumble burst is running, so a hit's rumble is never cut short (each
  pulse checks these again as it starts);
- on a DualSense with Adaptive Triggers on, the trigger the player fires
  with ticks: an 80 ms Vibration effect across the whole pull (zones 0-9,
  strength 8 at Standard, scaled by the Adaptive Triggers level, 30 Hz),
  after which the trigger's own effect returns. A reloading trigger is
  slack, so the tick is felt on its own. It needs play (no tick in a pause
  or the watch) and goes through FORK-127's path, so Apple TV gets it from
  Apple's framework. FORK-127's fire point ignores the tick: it judges a
  pull by the trigger's own effect underneath (`PortTrigPad.lastPull`), so
  a pull made during a reload or a switch still needs a new pull through
  the break once the gun is ready, tick or no tick.

Through SDL (the Mac, Windows, Linux), a trigger effect sent while a thud
plays carries the thud. A DualSense report without the rumble bits stops
the rumble, and the tick's effect goes out in the same poll as its thud,
so on the owner's Mac on 2026-12-11 no thud was felt with the tick on and
both were felt with it off. Sending the thud again after the effect did
not help: SDL drops a rumble equal to the one playing, and merges a
report into an unsent one with the same enable bits, so the thud still
went out first. Now each effect report sent before the thud's end
(`TrigSlot.thudUntil`) holds its motors, written as SDL 2.32's own rumble
writes them (`HIDAPI_DriverPS5_UpdateEffects`): firmware 2.24 and later
with the improved emulation bit at full strength, older firmware with the
compatible bit at half, and audio haptics off in both. The Apple TV sends
its effects through Apple's framework, where the thud was felt with the
tick from the start.

A DualSense paired by Bluetooth starts in its basic mode, where SDL
(2.30.11 on Windows, `SDL_hidapi_ps5.c`) reports no rumble and sends none
until the pad is switched to its full mode. The game asks
`SDL_GameControllerHasRumble` once, when it opens the pad
(`s_PadHasRumble`), so on the owner's Windows PC over Bluetooth on
2026-12-11 no thud was felt, though a trigger effect had since switched
the pad (the same answer kept the game's own rumble off there, inherited).
`inputBackendHints` in `input_pc.c` now sets
`SDL_HINT_JOYSTICK_HIDAPI_PS5_RUMBLE`, so SDL asks for the full mode at
connect and the pad opens with rumble. SDL's note on the hint: the full
mode stays until the pad is switched off, and a program that reads the pad
without SDL may misread it meanwhile; a trigger effect already switched a
Bluetooth pad on its first send, so this extends it only to players with
Adaptive Triggers off. An environment `SDL_JOYSTICK_HIDAPI_PS5_RUMBLE=0`
still wins. A DualShock 4's hint (`..._PS4_RUMBLE`) is left unset: that
pad was not tried.

Because it follows the click, it follows Reload Speed (FORK-071) and the
game's own rules for when the click plays (not for the gadgets whose cue
the port plays instead, not in the intro camera, not while invincible).

**Setting:** Reload Feel (`[input] reload_feel`, default 1), on Iron
Sights > Combat Feedback after Automatic Rattle in both the Options folder
(`port_sheet_rows_is_feedback` in `src/game/front.c`) and the watch
(`sIsFeedback` in `port/src/port_watchpages.c`), and on that page's Reset
This Page list (`sResetIsFeedback`). Help line in
`port/src/port_option_help.c`; default ini in `port/src/video.c`;
`tools/midas_ini_help.txt`; `lp64_equiv_profile.py`'s `all` profile sets
it on.

**Sources:** the hook is one line in `src/game/gunfire.c`,
`portTrigGunClick()` inside the existing `#ifndef TARGET_N64` block just
before the click's `sndPlaySfx` (after the gadget-cue skip), defined in
[port_trigger_gun.c](../port/src/port_trigger_gun.c). It notes the click
for the current player in [port_trigger_feel.c](../port/src/port_trigger_feel.c)
(`portTrigNoteClick`), as two flags, one taken by the trigger the player
fires from (`portTrigTakeTriggerClick`) and one by the player's own pad
(`portTrigTakePadClick`); a flag no pad takes within three gun ticks
(`TRIG_CLICK_TICKS`, aged by `portTrigNoteGun`) is dropped, so a keyboard
player's clicks are never felt later. `portTrigTickFx` is the tick, and
`PortTrigInput.tick` puts it in place of the trigger's wanted effect on
the pad only; `portTrigThudWanted` decides the thud.
[port_trigger_sdl.c](../port/src/port_trigger_sdl.c)'s `portTrigSdlFrame`
takes both flags each poll (`trigReloadFeel`, `trigReloadThud`), times
both pulses from the click with `portTrigClickPulseAt` (the pulses play
in time order, so a pulse 2 set before pulse 1 plays first, and a second
pulse that starts inside the first takes over from its start) and sends a thud
with the table's motors and that pulse's length as each pulse starts,
noting its motors and end; `trigSend` adds them to any effect report
until then (`portTrigThudLeftMs`, `portTrigDs5AddRumble` in
`port_trigger_feel.c`, the pad's firmware from
`SDL_GameControllerGetFirmwareVersion`, 2.24 assumed when SDL cannot
say); `input_pc.c`
records when the game's own rumble burst ends (`s_PadRumbleUntil`) and
passes whether the pad's motors are free (`inputReloadRumbleFree`).
`gunfire.c` is a strict hand-gallery input, so the gallery is regenerated
before this reaches `main`, with FORK-127's.

**Validation:** `bash scripts/port/test_trigger_feel.sh`
(`test_trigger_feel_reload.c`: the tick's effect, Off with the feature
off, the tick replacing a slack trigger and leaving again, none out of
play, a click taken once per player, cleared by a reset, dropped when no
pad takes it, kept through the gun tick that noted it, a pull during the
tick or a gun ready during it needing a new pull, no thud out of play,
the two pulses' timing, the shipped table, unequal lengths, a second
pulse overlapping the first, each pulse's length, and a pulse 2 set
before pulse 1 playing first; those five were
added when the figures became one table for FORK-129, with the earlier
tests unchanged; then what is left of a thud, none once over or never
sent, across the clock's wrap, and its motors in an effect report for
both firmware forms, added on 2026-12-11 for the stopped thud, failing
first, and passing with the rest at 32 and 64 bits in the x86_64
container, with the aarch64 gate, the same day)
passed on 2026-12-11 at 64 bits on the Mac, and at 32 and 64 bits in the
x86_64 container; the aarch64 container's 64-bit gate (`lp64_diagnostics`
gate, narrowing and unprototyped checks over `build/lp64/gate` and
`gate-video`) passed. A fresh whole-range review found the two cases the
tick and the thud's play check now cover (both reproduced by a test that
failed first). The Mac video and headless trees and the
Apple TV device tree build with no new warnings; `settings_placement.py`,
`settings_reset.py`, `test_lp64_equiv*.py` and `test_ads.sh` pass. On the
pad: the owner found one pulse on the Apple TV "just about right" on
2026-12-11 and asked for one per snap; two pulses at the sound's spacing
felt like one, so they were spread apart and moved at the owner's
request to 160 ms and 520 ms after the click, 80 ms each, which the owner
confirmed "feels right" the same day; after more play in Rumble Lab the
owner asked for 102 ms and 458 ms (the lab's log ends with those, every
other figure as shipped). On the Mac, in Rumble Lab
(FORK-129) on 2026-12-11 with the DualSense: no thud was felt with the
tick on, both with it off; after the fix both were felt with the tick on
(the lab's log shows each effect at 175 ms and 533 ms carrying 80 ms of
thud). The tick itself was not judged separately. On the Windows PC,
with this fix and Steam not running, the owner felt both thuds and the
tick on a reload over USB (2026-12-11); over Bluetooth no thud was felt
until the hint above (the game's log line `controller '...' -> player 1
(rumble N)` says 0 before it, 1 with it); with it, the owner felt both a
reload's thuds and a hit's rumble over Bluetooth on Windows (2026-12-11).

**Rumble Strength and the focus change (`upstream-1.1.0`, UPS-006
Task 2).** The thud follows upstream's new Rumble Strength
(`padN_rumble_strength`): `portTrigThudMotor` scales the figures, which are
as placed at the row's default, 75%, and 0% sends none. The thud also stays
off a pad that player 1 is not holding, as upstream's rumble now does
(`inputP1OnKbm`: the last press was the mouse or a key). When a focus change
stops every motor (`inputRumbleHushTick`) the record of the game's own burst
is cleared too, which UPS-002 had left open: until then a reload within half
a second of coming back could go without its thud.
