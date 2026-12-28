# FORK-073 — Leaning: Lean Left / Lean Right controls for the stock lean

**Status:** Implemented on 2026-11-10 for
[issue #8](https://github.com/pRizz/Iron-Sights/issues/8) at the owner's
request, built for Windows (isolated `build_win/hd-prototype` build) and
play-tested by the owner; committed and pushed to `main` on 2026-11-11.
Lean Tilt was added afterwards, play-tested by the owner, and committed and
pushed to `main` on 2026-11-11. Linux, Steam Deck and browser builds not run locally.

Inherited behaviour: the game leans. While `moveData.rLeanLeft` /
`rLeanRight` is set, `bondviewProcessInput` calls
`currentPlayerSetSwayTarget` (-1 / +1, 75 units) and `MoveBond` eases Bond's
body that far to the side, stopped by walls; the camera does not roll. Only
the strafe input in red-reticle aim mode (the port's Move input and the
keyboard's A / D on an N64 slot) and the N64 C buttons set them, so in ADS or
at the hip the Move keys strafe and there was no way to lean.

**Iron Sights > Aiming and Movement > Leaning** (`[display]
leaning`, default 1) lets two new held controls set them too, in any stance:
**Lean Left** (`[input] lean_left`, keyboard default Z) and **Lean Right**
(`lean_right`, C), rebindable in Controls on the watch and in the Options
folder. Left wins when both are held, as in the stock code; the stock
aim-mode lean keeps working either way. Not while noclip flies (FORK-072) or
the controls are not live; the lean code itself is skipped in the tank.
The first version added no camera tilt, at the owner's request, because the
stock lean has none; they then asked for it as an option, default off:
**Lean Tilt** (`[display] lean_tilt`: Off 0 by default, Subtle 6, Strong 12
degrees; any whole number up to 20 in midas.ini) rolls the camera around its
line of sight in proportion to how far the body has actually moved (the sway
offset along Bond's right over the full 75 units), so it eases with the lean,
stops where a wall stops it, and follows every lean source. The look
direction, and so the aim and crosshair, is unchanged; the first-person gun is
drawn with its own matrix and stays upright. Not in demo playback or while
noclip flies; each split-screen player rolls with their own lean. Z and C were
free on the shipped layout; the Q / E convention of other
shooters was declined because Q is Next Gadget and E is Use, and because
`videoPortBindNewDefaults` leaves a new control unbound when its default key
is already taken in a player's saved binds.

**Hooks:** `bondviewProcessInput` ORs `portLeanInput` into
`rLeanLeft` / `rLeanRight` just before the stock sway-target code (inside
`#ifndef TARGET_N64`). The actions are appended as `PORTACT_LEAN_LEFT` (31)
and `PORTACT_LEAN_RIGHT` (32; 36 and 37 on the `upstream-1.1.0` branch,
FORK-148) in `joy_port.c`, with `portJoyPortLeanHeld`,
the pad-map names in `input_pc.c` (`PM_PORT_LAST` + 32) and Controls rows in
`port_watchpages.c`'s shared `sBindsAllExtra`; the stale "Lean has no action"
comment there is updated. `bondviewMoveAnimationTick` calls `portLeanTilt`,
which turns `headup` around `headlook` (Rodrigues), after the No Head Roll
block so both apply. `video.c`'s `PORT_BIND_MAX` rises from 32 to 64:
`portJoyPortPoll` reads `PORTACT_COUNT` entries from its `pdown[PORT_BIND_MAX]`
arrays, so at 33 actions the 33rd (Lean Right) read a stray stack byte and
pressed at random, which also made the hand gallery's repeated poses differ.
The option registers in `joy_port.c`'s dispatch,
`port_options.c`, the folder (`front.c`) and watch Aiming and Movement rows,
help (`port_option_help.c`, which also names leaning in the page
description), `tools/midas_ini_help.txt`, the default midas.ini writer
(`video.c`) and README.md.

**Input:** keyboard (Z, C), mouse (bind buttons) and gamepads (bind
`padN_lean_left`, `padN_lean_right`) can lean; the stock aim-mode lean stays
on every device. Browser touch has no lean controls: as with Noclip, a held
button needs a native touch context, overlay control and fixture audits, so
it is deliberately left for later. A browser keyboard's Z and C work.

**Sources:** [header with the pure rule](../port/include/port_lean.h),
[setting and input](../port/src/port_lean.c) and the
[ROM-free test](../scripts/port/test_lean.c) (included by `test_noclip.c`,
which keeps `test_ads.c` within its line baseline).

**Checks:** in the `goldeneye` Docker image, `test_ads.sh` passes with the
new tests: the lean rule (left, right, left winning, setting off, controls
not live, flying), the default, toggle row, bind slots 31 / 32 and defaults Z
/ C, held controls reaching the game side and releasing; Fog on by default,
one environment reload when it changes and none while unchanged.
`test_hud.sh`, `test_states.sh`, `test_upstream_merge.sh`,
`test_wardrobe.sh`, `settings_placement.py` and `bright-builds-check.ts all`
pass, and the test asserts `PORTACT_COUNT` stays within the 64-entry bind
table. In game (isolated `hd-prototype` build on Dam, a scratch audit with
its own midas.ini): sixteen one-poll Lean Left and Lean Right presses at the
hip, not in aim mode, drove the stock sway (`GE_LEANDBG`) to +63 and -63 of
its 75 units, and an idle run logged no lean;
with `fog=0` the distant canyon walls lost their blue haze (a third of
sampled pixels changed) and the far distance was unchanged. Not checked in
game: holding the keys for a full lean, ADS and moving while leaning,
toggling Fog live from the menus, gamepads, split-screen and other stages.
Lean Tilt: the ROM-free test checks the default, the three choices, the angle
rule (full, partial and clamped leans, off, demo playback, flying) and that
the roll turns up by the setting's angle around an unchanged look; captures
with Strong showed the far barriers sloping down to the right while leaning
left, level with no lean, and up to the right while leaning right.
The hand gallery was regenerated from the isolated build for the
`bondview2.c` and `bgfog.c` input changes with no changed image cells.
