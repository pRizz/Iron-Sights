# FORK-127 — DualSense adaptive triggers

**Status:** Designed on 2026-12-11 and approved by the owner; built on
branch `claude/dualsense-trigger-feedback-1c9294` and pushed to `main` at
`f2b92132` on 2026-12-11, at the owner's request.
The design is [adaptive_triggers_design.md](../scripts/port/adaptive_triggers_design.md).
The build plan is [adaptive_triggers_plan.md](../scripts/port/adaptive_triggers_plan.md).
Built so far: the core module and its tests (Tasks 1 and 2), the game
hooks that tell it each player's gun and fire button (Task 3), and the SDL
path that sends the effects and moves the fire point (Task 4), and the
settings rows (Task 5), and Apple's path on Apple TV (Task 6), with the
fixes from the whole-branch review, and tuned with the owner on their
DualSense on the Mac, over USB and Bluetooth (Task 7, 2026-12-11). On
the Windows PC over USB, with Steam not running, the owner found the
triggers and Reload Feel working (2026-12-11); over Bluetooth there,
reloads and hits rumbled once the pad opened in its full mode
(FORK-128's hint). On the Apple TV, from `main` at `f2b92132`, the owner
found every check working (2026-12-11). Adaptive Triggers starts Off
since 2026-12-19 (see **Default: Off** below).

**Default: Off (2026-12-19, owner decision).** The owner found that
Adaptive Triggers seemed to add lag when firing rapidly on the DualSense.
That follows from the design: the shot is taken one zone past the break
(25,485 of 32,767, 78% of the pull, for a break at zone 6), where a plain
trigger fires at `trigger_threshold` (10% of the pull), and a single-shot
gun needs the trigger back below the pull's start before its next shot. So
`adaptive_triggers` now defaults to 0 (Off) in every build
(`g_PortTrigSettings` in `port_trigger_sdl.c`, the fresh `midas.ini` in
`video.c`), and the row's help line warns that it "May add input lag and
slow rapid fire" (`port_option_help.c`; `tools/midas_ini_help.txt` says
the same). Trigger Break Point (Middle) and Automatic Rattle (On) keep
their defaults for a player who turns the row on. Nothing about the
effects themselves changed. A `midas.ini` that already holds
`adaptive_triggers=2` keeps it: the game writes every setting whenever one
is saved, so a saved default cannot be told from a choice, and no
migration was added; Reset This Page on Combat Feedback, or the row
itself, turns it off. With the row Off nothing is written to the pad, as
before, so a Bluetooth DualSense is no longer switched into its enhanced
reports by default. Not play-tested: the change is the two defaults and
the text. `test_trigger_feel.sh` passed at 32 and 64 bits in the
`goldeneye` image, and the settings placement and reset checks on the
host (2026-12-19).

**Inherited behaviour:** Upstream drives a controller's rumble motors only
(`portInputRumble` in `port/src/input_pc.c`, `SDL_GameControllerRumble`).
A DualSense's fire trigger is free, and fires once its pull passes
`[input] trigger_threshold` (10% of the pull by default), like any pad's.

**Now (planned):** with a DualSense connected directly through SDL, the
trigger bound to fire gets Sony's "adaptive trigger" effects:
- a Weapon effect (resistance, then a break) whose pull depends on the
  weapon class, with the shot fired at the break instead of at
  `trigger_threshold`, and, for a gun that is not automatic, one shot a
  pull: holding fire no longer repeats a pistol, shotgun or launcher, as
  the original game does, because the repeat came with no break to feel;
- a rattle at the gun's rate of fire while an automatic weapon, or a
  dual-wield hold of both guns, keeps firing;
- a slack trigger whenever the gun cannot fire (empty, reloading, switching,
  between a slow gun's shots, locked controls);
- the effect cleared whenever play stops and on quit.

Effects go through `SDL_GameControllerSendEffect`, and on Apple TV through
Apple's `GCDualSenseAdaptiveTrigger`, whose status reports the break
exactly (owner decision, 2026-12-11, for macOS and Apple TV; macOS waits on
the test described below). Three rows on Iron Sights >
Combat Feedback: Adaptive Triggers (Off by default since 2026-12-19; it
was Standard), Trigger Break Point and Automatic Rattle. The browser build, Steam Input and Linux without hidraw
access keep today's behaviour.

**Sources:** [port_trigger_feel.h](../port/include/port_trigger_feel.h)
and [port_trigger_feel.c](../port/src/port_trigger_feel.c) hold the
weapon classes (`portTrigClassForItem`), the settings' effect on each
class's pull (`portTrigWeaponFx`, `portTrigRattleFx`) and the 11-byte
DualSense effect block (`portTrigEncodeDs5`), and each pad's state
(`portTrigPadUpdate`): the effect wanted, whether to send it, and the fire
point. The fire point is a latch: it fires at the break and re-arms only
when the trigger is let back below the pull's start. A finger already past
the break never fires a gun whose break it did not feel: after play
resumes, after a draw it was pulled through while slack, after a change
of pull, or after any change of the guns in hand (`PortTrigGun.loadout`,
right and left items), even one made while the trigger was slack. A gun
that is not automatic (`PortTrigGun.automatic`, no automatic firing rate)
counts its trigger released the moment it takes its shot (ready, then not
ready, while down), so the next shot needs the trigger back below the
start and through the break again; a pull on an empty gun, never ready,
still reaches the game, which reloads on it. Where Apple's status still
says `WeaponFired` after a shot, the pad has not reset its break, so the
trigger re-arms only near rest (below zone 1) instead of below the
pull's start: on the owner's Apple TV a half release and squeeze
otherwise fired the pistol again with no resistance (2026-12-11). A hold
that broke a felt break stays down through the same gun's slack between
shots, and through its reload, so automatic fire continues as the game's
own held trigger would. Where Apple's status is known it decides the
break: `WeaponFired` fires, `WeaponReady` and `WeaponFiring` hold the shot
even at the table's position, and a full pull fires whatever the status
says, so a status that never arrives cannot lock the gun. The first Off a
pad gets clears what an earlier run left on it, but with Adaptive Triggers
Off nothing at all is written to the pad: SDL's first effect switches a
Bluetooth DualSense into its enhanced reports, which with the feature on
happens to every Bluetooth DualSense. It also keeps each player's notes:
`portTrigNoteFireStyle` maps the control style to the pad slot and N64
button that fire (Z on the player's own pad; none in 1.3 and 1.4, which
fire with A; in 2.3 and 2.4 the second pad's Z, or the own pad's R when its
right stick stands in for the second pad), and `portTrigSlotFire` answers,
for a pad, which player fires from it and with which gun.
[port_trigger_gun.c](../port/src/port_trigger_gun.c) reads the current
player's hands once a gun tick: the hand that fires next, whether a pull
would fire now (idle, a round in the magazine, controls not locked; with
two guns, either), automatic fire from the second shot of a hold, or a
dual-wield hold past the swap time while either gun can fire or is firing
(`portTrigApplyDualHold`; with both empty or reloading the trigger goes
slack), and the shots a second
(`60 / (rate * portTickCadence)`; 8 for a held pair of guns that are not
automatic, to be tuned).

[port_trigger_sdl.c](../port/src/port_trigger_sdl.c) runs once a poll
for each pad slot (`portTrigSdlFrame`, called at the top of
`portInputPadMerge` before its early returns): it asks which player fires
from the slot, finds the trigger the slot's map binds to that button
(`portInputTrigFireAxis` in `input_pc.c`: the seeded or custom map's Z row,
or R for twin-stick, matched to the controller's TRIGGERLEFT or
TRIGGERRIGHT binding; on the fixed map RT is Z and LT is R), treats the
player as in play only while `portPlayerControlsLive` holds and the window
has focus, and sends a changed effect with `SDL_GameControllerSendEffect`
as SDL's 47-byte `DS5EffectsState_t` (enable bit 0x04 for the right
trigger at byte 10, 0x08 for the left at byte 21). Only a pad SDL types
as `SDL_CONTROLLER_TYPE_PS5` gets effects, never in the browser build; a
pad that refuses one (Steam Input, an Apple TV pad through SDL, `hidapi=0`)
is logged once and keeps plain triggers until it reconnects. When fire
moves to the other trigger the old one is freed first. `inputEntryDown`
and the fixed map ask `portTrigSdlJoyAxisDown` / `portTrigSdlCtrlAxisDown`
for the fire trigger, so the break replaces `trigger_threshold` there and
nowhere else. A pad that opens is sent its effect afresh; one that closes
is sent Off first; at exit an `atexit` handler sends Off to every trigger
holding an effect and waits 50 ms, because SDL writes effects from its
own thread and drops what is queued when it shuts down. A crash, or an
exit that skips `atexit`, leaves the last effect on the pad until the game
next opens it or the pad is switched off. On Apple TV,
`SDL_APP_WILLENTERBACKGROUND` (Home) sends Off to every pad through
`portTrigSdlAllOff` in `input_pc.c`'s event loop, since no poll runs while
the app is away; the effects return with the next poll.
`GE_TRIGGER_LOG=1` logs each effect sent
(`ge: trigger: slot N fx M start S end E str T hz H`).
`GE_TRIGGERTEST=<SDL index>` (in `main.c` beside `GE_RUMBLETEST`) holds
each class's Weapon effect, a rifle rattle and Off on R2 for 8 seconds
each, printing R2's position ten times a second, then exits. CMake drops
the file wherever it drops `input_pc.c` (headless and non-video trees).

**Apple TV:** SDL's controller driver there (`IOS_JoystickSendEffect`)
refuses every effect, so on Apple TV
[port_trigger_feel_apple.m](../port/src/port_trigger_feel_apple.m) sends
them through `GCDualSenseAdaptiveTrigger` (`setModeWeaponWithStartPosition:
endPosition:resistiveStrength:`, `setModeVibrationWithStartPosition:
amplitude:frequency:`, `setModeOff`), with zone z at position z / 9,
strength s at s / 8, and the rattle's Hz over 40 as Apple's 0-1 frequency
(a guess until measured). Its `status` reports the break: `WeaponFired`
fires the shot even before the position table says so; `WeaponReady` and
`WeaponFiring` (still in the resistance) do not. Only a lone DualSense gets
effects: with two connected there is no sure way to pair one to an SDL
slot, so both keep plain triggers. The file is built only into the tvOS
video tree (CMake adds it beside `port_tvos.m`, under `-fobjc-arc -Wall
-Wextra -Werror`).

**macOS:** SDL's HIDAPI driver owns the DualSense there and sends the
effects itself, so the Mac uses the SDL path. Apple's framework cannot
share the pad with it: on 2026-12-11 a test program on the owner's Mac set
a Weapon effect through `GCDualSenseAdaptiveTrigger` while SDL drove
rumble and the light bar; SDL's rumble and light bar worked, but Apple's
effect never applied (its `mode` stayed Off, no resistance on either
trigger). So the Mac build neither compiles nor links the Apple file.

**Settings:** three rows on Iron Sights > Combat Feedback in both the
Options folder (`port_sheet_rows_is_feedback` in `src/game/front.c`) and
the watch (`sIsFeedback` in `port/src/port_watchpages.c`), after Whose
Rounds, all in `[input]` and on that page's Reset This Page list
(`sResetIsFeedback`): Adaptive Triggers (`adaptive_triggers`, 0 Off,
1 Light, 2 Standard, 3 Heavy; default 0 since 2026-12-19, 2 before),
Trigger Break Point
(`trigger_break`, -1 Early, 0 Middle, 1 Late; default 0, which the owner
chose to keep on 2026-12-11 after the pad tuning) and Automatic
Rattle (`trigger_rattle`, default 1). `midas.ini` keeps them as numbers,
as Explosive Rounds does. They are read and clamped by
`portTrigSdlOptionGet` / `portTrigSdlOptionSet`, which `input_pc.c`'s
option functions call, and take effect on the next poll. Help lines in
`port/src/port_option_help.c`, the default ini in `video.c`, and
`tools/midas_ini_help.txt` describe them; `lp64_equiv_profile.py`'s
`all` profile sets them to Heavy, Late and On.

Shared hooks in upstream files, each inside `#ifndef TARGET_N64`:
`gunTickGameplay` in `src/game/gunfire.c` ends with
`portTrigGunTick(z_trigger_timer > DUAL_WIELD_TRIGGER_SWAP_TICKS)`;
`src/game/bondview2.c` records the second pad's slot in
`sPortTrigSecond` beside the twin-stick flags and calls
`portTrigNoteFireStyle` just before `gunTickGameplay`. Both files are
strict hand-gallery inputs, so the gallery is regenerated before this
reaches `main`. The rest of the planned sources are listed in the
design.

**Validation:** `bash scripts/port/test_trigger_feel.sh` (ROM-free; run
by the Windows release workflow) checks the classes, strengths, break
shifts, rattle and the encoded bytes (`test_trigger_feel.c`), each pad's
effect, sends and fire-point latch (`test_trigger_feel_pad.c`), the
per-player notes and control styles (`test_trigger_feel_notes.c`), and
the review's cases (`test_trigger_feel_review.c`: a switch held through
slack, a dual hold with nothing to fire, nothing written with the feature
off, Apple's status holding the shot, a full pull firing without it). It
passed on 2026-12-11 at 64 bits on the Mac and at 32 and 64 bits in the
x86_64 container. The 64-bit gate (`lp64_diagnostics.py gate`, `narrowing
--check`, `unprototyped --check`, `lp64_pointer_types.py check`) passed in
the aarch64 GCC 13 container, and the Mac video, headless and Apple TV
device trees build with no new warnings. On the owner's DualSense on the Mac
(2026-12-11), `GE_TRIGGERTEST`
over USB and over Bluetooth gave resistance and a click on every class
at about the right distance and a buzzing rattle, the same over both.
Its R2 log, sampled every 100 ms, held against the resistance from about
the start zone (12,000 to 15,000) and clicked between the end zone's axis
value (21,844 for zone 6, 25,485 for zone 7) and about 1,600 past it over
Bluetooth (23,400 for zone 6, 25,700 for zone 7), so the shot is taken at
`portTrigFireAxis`, one zone past the end (25,485 for zone 6), where the
trigger, falling freely after the click, arrives about a frame later; the
zones stay linear. In play (Facility, the PP7, KF7 Soviet, a shotgun or
launcher, a switch while held, pause, watch, death and quit) the owner
found it "about right", except that a partial release and squeeze fired a
pistol again with no resistance, fixed by the one-shot-a-pull rule above
and confirmed by the owner. On Windows over USB it works, and over
Bluetooth the rumble does with FORK-128's hint (the owner, 2026-12-11).
The hand gallery was regenerated on the Windows PC on 2026-12-11 from this
branch at `269fd733` (108 cells and 38 icons, two samples each in two
passes): no image cell changed, only the manifest's input fingerprints,
and `hand_gallery.py verify` and `test_hand_gallery.py` passed. On the Apple TV,
built from `main` at `f2b92132`, the owner found each gun's pull and break,
one shot a pull, the automatic rattle, the reload's thuds and tick, and
the plain trigger in a pause and the watch all working (2026-12-11).

Since upstream 1.1.0 (FORK-148, UPS-002 Task 6)
`port_trigger_sdl.c` and its header call SDL3: `SDL_Gamepad`,
`SDL_GamepadAxis`, `SDL_SendGamepadEffect` and `SDL_RumbleGamepad` (both
answer true when sent), `SDL_GetGamepadType` and
`SDL_GetGamepadFirmwareVersion`; `GE_TRIGGERTEST` opens the pad by the id
SDL3 lists at the given index. The calls from the input code are in
upstream's split files (`input_pc.c`, `input_kbm.c`, `input_options.c`),
where the four settings are read again. Upstream 1.1.0 has its own
DualSense trigger effects and trigger rumble (`padN_adaptive_triggers`,
`padN_trigger_rumble`), still stand-ins at this commit; which of the two
drives a pad is settled when upstream's arrive (UPS-006). The build and
`test_trigger_feel.sh` pass; no controller was used in a run. The text
above describes the game before it.

**One owner for each trigger (upstream 1.1.0, UPS-006 Task 2).**
Upstream's Input and sound commit brought its own trigger effects
(`padN_adaptive_triggers`, `port/src/input_padfx.c`), so both would have
written the same trigger. The owner's decisions of 2026-12-30: both are
kept, one at a time; upstream's starts Off, as this one does; and this
entry's row is shown as **Trigger Break** (Off, Light, Standard, Heavy),
its key `adaptive_triggers` unchanged, while upstream's row keeps the name
Adaptive Triggers. With Trigger Break above Off it alone drives every pad;
with it Off, each pad's own Adaptive Triggers decides. The rule is
`portTrigPadFeelWanted` and `portTrigPadFeelSends` in
`port_trigger_feel.c`: upstream's side waits until this one's Off has gone
out, clears a pad it holds before this one takes over, frees it when the
window loses the focus (upstream's code did not ask), and writes nothing
to a pad while its own row is Off, so a Bluetooth DualSense with both rows
Off is sent no trigger report.
Both send through `trigSendReport` in `port_trigger_sdl.c`
(`portTrigSdlSendFeel` for upstream's bytes). A trigger report without the
motors stops a DualSense's rumble. Only Reload Feel's thud had been
carried, so a report sent during the game's own rumble cut it short; now
`portTrigSdlNoteMotors` records whichever was set last and every report
carries it. `inputPadFxAtExit` releases this entry's hold on a pad before it
closes it.
Checked with FORK-149's made-up DualSense in Bunker, the KF7 Soviet, one
run for each pairing of the two rows: one sender at a time, an Off before
each change of owner in play, both free at a focus loss, in the watch, on a
change of setting and at exit, and a report in the middle of a rumble
carrying its motors (`effect enable 06 ... motors 191 191`).
`test_trigger_feel.sh` has six new cases (`test_trigger_feel_owner.c`) that
walk every change between the pairings, and passes at both widths. How
either feels on a real pad is the owner's to say in this stage's play.
