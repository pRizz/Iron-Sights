# Reload Feel: design

Owner request, 2026-12-11, during the DualSense adaptive-trigger tuning
(FORK-127): feel a reload in the hand, in step with the reload's click, as
if holding the gun.

## What it does

When the game plays its "cock" click (`GUN_RIFLECOCK_SFX`), which it does
as the new magazine goes in and when a gun is drawn, the player's
controller gives one short pulse:

- **Whole pad, any controller with rumble:** a short, low thud through the
  rumble motors (about 80 ms).
- **Fire trigger, DualSense with Adaptive Triggers on:** a sharp tick in
  the trigger the player fires with (about 80 ms of strong, low-frequency
  vibration across the whole pull), after which the trigger's own effect
  returns. A reload's trigger is slack, so the tick is felt on its own.

Owner decisions (2026-12-11): both the pad and the trigger; reloads and
draws alike, as the sound does; caught beside the game's own click.

## Goals, non-goals, anti-goals

- Goal: the pulse lands with the click, so it follows Reload Speed
  (FORK-071) and the game's own rules for when the click plays (not for
  gadgets, not in the intro camera, not while invincible).
- Non-goals: a pulse for the magazine coming out (the game has no sound
  there); new sounds; changing the original Rumble Pak rumble.
- Anti-goals: a pulse that cuts short the game's own rumble; anything
  written to a DualSense's triggers with Adaptive Triggers Off; a pulse on
  the wrong player's pad in split screen.

## Approaches

1. **Beside the click (chosen).** One guarded call next to the game's
   `sndPlaySfx(..., GUN_RIFLECOCK_SFX, ...)` in `gunTickHandState`
   (`src/game/gunfire.c`) notes a click for the current player. Always in
   step with the sound; one more small hook in an upstream file the branch
   already touches.
2. Watch the hand state from fork code (`port_trigger_gun.c`) for the swap
   starting. No upstream line, but it copies the click's conditions, which
   could drift.
3. Watch the sound system for the click. Catches non-gun uses of the sound.

## How (decided)

- The hook calls `portReloadFeelClick(get_cur_playernum())`, inside
  `#ifndef TARGET_N64`, in the same branch that plays the sound.
- The click is delivered on the next input poll:
  - the thud on the player's own pad (`SDL_GameControllerRumble`), only
    with Rumble on, and never while the game's own rumble is running;
  - the tick on the slot and trigger the player fires from (the mapping
    FORK-127 already keeps, `portTrigSlotFire`), as a short Vibration
    effect in place of the trigger's wanted effect, through the same
    send-on-change path (SDL, or Apple's framework on Apple TV).
- One setting, **Reload Feel** (`[input] reload_feel`, On by default), on
  Iron Sights > Combat Feedback after Automatic Rattle, in both menus and
  that page's Reset This Page list. The thud also follows Rumble; the tick
  also follows Adaptive Triggers.

## Left to the builder

The pulse's exact strength, frequency and length (tuned on the owner's
pad), the file the delivery lives in, and whether the tick is timed in
polls or milliseconds.

## Checks

- Unit tests (ROM-free): a click gives the tick effect for its length and
  then the trigger's own effect again; no tick with Adaptive Triggers Off
  or Reload Feel Off; the click reaches the right player's slot.
- On the owner's DualSense: the thud and tick land with the click on a
  reload and a draw, at Reload Speed's settings; nothing with Reload Feel
  Off; the game's own rumble unchanged.
