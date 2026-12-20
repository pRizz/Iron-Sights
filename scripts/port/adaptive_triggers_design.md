# DualSense adaptive triggers: design

Status: draft for the owner's approval (2026-12-11). Nothing is built yet.

## Intent

On a PlayStation 5 DualSense controller, the fire trigger should feel like a
real gun's trigger: resistance as it is pulled, then a "break" where the
shot goes off. Each kind of gun pulls differently, and automatic weapons
make the trigger rattle with each shot while it is held. The point is
realism: the trigger tells the player's finger what the gun is doing.

Sony calls the feature "adaptive triggers". The PS5 SDK's effect modes are
`SCE_PAD_TRIGGER_EFFECT_MODE_OFF`, `_FEEDBACK`, `_WEAPON`, `_VIBRATION` and
others (the same names appear in Steamworks' `isteamdualsense.h`). This
design uses Weapon (resistance, then a break), Vibration (the rattle) and
Off.

## Goals

- With a DualSense and the feature on, the trigger bound to fire has a
  Weapon effect, and **the shot fires at the break**, not at
  `trigger_threshold` (10% of the pull by default). Owner decision.
- Each weapon class has its own pull: where the resistance starts, where it
  breaks and how strong it is.
- Automatic weapons: after the break, while the trigger is held and the gun
  keeps firing, the trigger vibrates at the gun's rate of fire; on release
  the break comes back. Owner decision.
- Whenever the gun cannot fire, the trigger goes slack: no resistance, no
  break. That covers an empty magazine, reloading (the game reloads by
  itself when a magazine empties), drawing or switching a gun, a gun's wait
  between shots (shotgun, launchers, sniper, a pistol's rate cap) and
  locked controls. A player never feels a break without a shot. Owner
  decision.
- Dual wielding: the pull belongs to the gun that will fire next; the
  trigger is slack only when neither gun can fire; holding until both guns
  fire rattles. Owner decision.
- Windows, Linux, macOS and Apple TV, by USB and by Bluetooth, where SDL
  talks to the DualSense directly.
- The settings default to On. Owner decision. (Since 2026-12-19 Adaptive
  Triggers itself defaults to Off, also the owner's decision: FORK-127.)

## Non-goals

- The browser build. It reads pads through Emscripten SDL's browser
  gamepad path (`port/web/devices.c`), and the Gamepad API cannot set
  trigger effects. WebHID could, as separate work later.
- Effects on the aim trigger, Xbox impulse triggers and the DualSense's
  voice-coil haptics. The existing rumble (`portInputRumble`) is unchanged.
- Any controller other than a DualSense (or DualSense Edge).
- Steam Input, Linux without access to `/dev/hidraw*`, and the
  `hidapi=0` setting: there SDL sees no DualSense, so the feature falls back
  silently to today's behaviour. My call: the help text says the feature
  needs the controller connected directly (Steam Input off for the game).
  Steam's own `SetDualSenseTriggerEffect` could cover Steam later.

## Anti-goals (a failure even if it works)

- The shot fires noticeably before or after the felt break.
- A trigger stays stiff or rattling outside play: in a menu, on the watch,
  in a pause, a cutscene, after death, after the window loses focus, or
  after the game quits.
- Anything changes for a player without a DualSense, or with the feature
  off: `trigger_threshold` stays the fire point there.
- A stall in play: the controller is written only when the wanted effect
  changes, never every frame.

## What exists today

- Input is SDL2 in `port/src/input_pc.c` (about 9,600 lines). R2 is the
  default fire binding (`PM_Z`); an axis bound to a button fires when its
  pull passes `s_OptTrigThreshold` (`inputEntryDown`'s axis case near line
  379, and the fixed-map path near line 8657, both inside
  `portInputPadMerge`). DualSense pads are known as
  `SDL_CONTROLLER_TYPE_PS5`.
- SDL versions: Windows 2.30.11 (MinGW package), macOS and Apple TV 2.32.10
  (pinned in `scripts/port/macos_build.py`, built by `tvos_build.py` for
  Apple TV). All have `SDL_GameControllerSendEffect` (2.0.16+), which sends
  the DualSense effects report (`DS5EffectsState_t` in SDL's
  `src/joystick/hidapi/SDL_hidapi_ps5.c`): enable bits 0x04 (right trigger)
  and 0x08 (left trigger) in the first byte, and an 11-byte effect block per
  trigger.
- Deployment targets: macOS 11.0 (`GE_MACOS_DEPLOYMENT_TARGET`, built with
  `-Werror=unguarded-availability`), Apple TV 17.0 (`cmake/tvos.cmake`).
  Apple's `GCDualSenseAdaptiveTrigger` needs macOS 11.3 / tvOS 14.5; its
  `status` property (which reports Weapon firing) is newer, so macOS calls
  need `@available` guards with a fallback.
- Firing is decided in `gunTickGameplay` (`src/game/gunfire.c`, around
  line 5640). With two guns, one trigger alternates hands on each fresh
  pull, and holding past 20 ticks fires both; the two guns can be different
  classes (RC-P90 with the grenade launcher in Jungle).
- Which button fires depends on the control style: Z (R2) in most styles,
  A in 1.3 Kissy and 1.4 Goodnight, and the pad's R binding (L2 by default)
  in the one-pad 2.3 and 2.4 styles (`src/game/bondview2.c`, around lines
  6860 and 7180). `input_pc.c` produces N64 button bits and does not know
  the style.
- Weapon facts the game already has: the held item
  (`get_item_in_hand_or_watch_menu`), the magazine
  (`get_ammo_in_hands_magazine`), and the stats' `AutomaticFiringRate`
  (frames between automatic shots, 0xFF when the gun is not automatic) in
  `src/game/gun.h`.
- Objective-C already builds for Apple TV (`port/src/port_tvos*.m`, which
  weak-links GameController). The macOS build has no `.m` file and does not
  link GameController.
- SDL 2.32.10 on Apple TV cannot set trigger effects: its MFi driver owns
  the DualSense there and its `IOS_JoystickSendEffect` returns
  `SDL_Unsupported()` (`src/joystick/iphoneos/SDL_mfijoystick.m`). On macOS
  SDL's HIDAPI driver owns the DualSense and `SendEffect` works; it switches
  Bluetooth to enhanced reports itself. SDL's rumble reports never set the
  trigger bits, so rumble leaves a trigger effect alone.

## Approaches

1. **SDL alone.** One path on every platform: `SDL_GameControllerSendEffect`
   with the raw effect bytes, and the fire point matched to the break from
   the trigger's position. Simple, but SDL does not report the break, so the
   match rests on calibration.
2. **SDL plus Apple's API (chosen by the owner).** As 1, plus on macOS and
   Apple TV the effects go through `GCDualSenseAdaptiveTrigger`, whose
   `status` reports the Weapon effect firing, so the shot lands exactly on
   the break there. A second path to build and test.
3. **Our own HID writes.** Ruled out: SDL already owns the device, so a
   second writer would fight it, and USB and Bluetooth reports differ.

## Design

### Trigger feel table

A new fork file, `port/src/port_trigger_feel.c` (with a header), holds the
whole feature's logic, independent of SDL and Apple so a ROM-free test can
drive it:

- A table of weapon classes: pistol, rifle/SMG, shotgun, launcher, and
  "free" (knife, fists, throwables, watch). Each class gives the Weapon
  effect's start, break and strength, and the rattle's strength. The
  builder maps `ITEM_*` ids to classes; whether a gun is automatic comes
  from `AutomaticFiringRate`, not the table.
- A per-pad state machine, fed each frame with: is a DualSense present, is
  the game in play, the gun that will fire next (its item and whether it can
  fire now), whether the gun is firing automatically now (or both guns
  together), and the trigger's position. It answers two things: the
  effect wanted now (Off, Weapon(start, break, strength) or Vibration(from,
  strength, frequency)), and whether the fire trigger counts as pulled.
- States: **free** (Off, fires at `trigger_threshold`), **ready** (Weapon),
  **rattling** (Vibration from the break point, entered when an automatic
  gun fires its second shot while held, or when a dual-wield hold fires both
  guns, left on release), **slack** (Off while the gun cannot fire; the
  trigger still counts as pulled at the break position, so the pull length
  and the game's own empty click and reload behaviour stay the same), and
  **idle** (Off outside play).
- Rattle frequency comes from the gun's rate of fire (shots per second,
  from `AutomaticFiringRate` at the game's tick rate), clamped to what the
  controller accepts.

### Can it fire now

A small hook in `src/game/gunfire.c`, an upstream file, reports per hand
whether a pull now would fire: magazine, reload, draw or switch, the gun's
wait between shots, locked controls; and which hand fires next. It only
reads the gun state the game already keeps, and the inventory records it as
a shared hook. The slack state follows it, so the effect changes around
each reload and each shot of a slow gun; those changes are rare enough to
send as they come.

### Which trigger

My call: the effect follows the fire action, on whichever DualSense trigger
axis the current control style and bindings put it. In the one-pad 2.3 and
2.4 styles that is L2; in 1.3 and 1.4, where fire is A, there is no effect.
The aim trigger is never given an effect or a moved fire point. This needs
`input_pc.c` to be told which N64 button fires in the current style (a
getter beside the style code), not a guess from the bindings.

### Fire point

- A DualSense with the feature on, on the trigger bound to fire: in the SDL
  path the trigger counts as pulled when its position passes the break
  point; in the Apple path when `status` reports the Weapon effect firing or
  fired (falling back to the position where `status` is unavailable).
  Releasing below the break's start re-arms it.
- The position for each break zone is measured on a real DualSense (the
  effect's 0-9 zones are not exactly linear in SDL's 0-32767 axis) and
  written into the table, with the measurement recorded in the inventory.
  My call: a `GE_TRIGGERTEST` mode, like the existing `GE_RUMBLETEST`, sets
  each effect in turn and prints the trigger position and, on Apple, the
  `status`, so the owner can measure and tune without playing a mission.
- `trigger_threshold` still applies to everything else, and to the
  DualSense when the feature is off or the gun is "free".

### Sending effects

- `input_pc.c` gets a small hook per frame per pad: ask the state machine
  for the wanted effect, and send only when it differs from the last one
  sent to that pad.
- SDL path: encode to the `DS5EffectsState_t` bytes and call
  `SDL_GameControllerSendEffect`. The byte layouts for Weapon and Vibration
  follow SDL's own test program and the community documentation of the
  effect modes; the encoder is the unit-tested part.
- Apple path (macOS and Apple TV): a new `port/src/port_trigger_feel_apple.m`
  finds the `GCController` whose `physicalInputProfile` is a
  `GCDualSenseGamepad` and calls `setModeWeaponWithStartPosition:...`,
  `setModeVibrationWithStartPosition:...` or `setModeOff` on the matching
  trigger, and reads `status`. Pairing SDL's pad with the `GCController`: by
  name and connection order when one DualSense is connected; with more than
  one and no sure match, those pads use the SDL path instead.
- Every exit from play sends Off: pause, watch, menus, cutscenes, death,
  mission end, focus lost, controller closed and quit.

### Settings

On Iron Sights > Combat Feedback, in both `src/game/front.c` and the watch
(`port/src/port_watchpages.c`), with help lines, `midas_ini_help.txt`, the
reset list in `port/src/port_settings_reset.c`, and
`settings_placement.py` passing. Proposed rows (the names and steps are my
call; the On defaults are the owner's):

| Row (ini key) | Values | Default |
|---|---|---|
| Adaptive Triggers (`adaptive_triggers`) | Off, Light, Standard, Heavy (scales every class's strength) | Standard (Off since 2026-12-19) |
| Trigger Break Point (`trigger_break`) | Early, Middle, Late (shifts every class's break) | Middle |
| Automatic Rattle (`trigger_rattle`) | Off, On | On |

The help text says the rows need a DualSense and do nothing in the browser.
The rows are ordinary option rows, so keyboard, mouse, pad and touch all
work as on the other rows.

## Verification

- A ROM-free `scripts/port/test_trigger_feel.sh` (sourcing
  `harness_widths.sh`, named in a workflow) covering: the byte encoding of
  each effect, the class table, each state change (cannot fire, automatic
  fire, a dual-wield hold, release, leaving play), the gun that fires next
  setting the pull, "send only on change", and that the fire point is
  unchanged with the feature off, with another pad, and on the aim
  trigger.
- The 64-bit builds and gates as AGENTS.md lists, since `input_pc.c`
  changes.
- On the owner's DualSense, USB and Bluetooth: Windows, macOS and Apple
  TV (the owner's hardware). Linux is covered by the build and the unit
  tests only, and the inventory says it was not tried by hand. Check each
  class's feel, the break matching the shot, the rattle, the trigger going
  free in every exit from play and after quitting, slack during reloads
  and a shotgun's wait, and dual wielding with two different guns.
- No render benchmark: nothing is drawn. `late_load_audit.py` is not needed
  (no assets, files or GL objects).
- Inventory: a new FORK entry and one `WHATS_NEW.md` line ("Added Adaptive
  Triggers for DualSense ...").

## Left to the builder

- The class for each `ITEM_*` and the effect numbers per class, tuned on
  the controller.
- Whether Apple's framework and SDL's HIDAPI driver both writing to one
  DualSense on macOS undo each other's rumble, lights or trigger state.
  Spike this first; if they clash, macOS uses the SDL path and Apple's API
  is used on Apple TV only.
