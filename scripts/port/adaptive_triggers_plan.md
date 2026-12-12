# DualSense Adaptive Triggers Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** Give the DualSense's fire trigger a per-weapon pull that breaks
where the shot fires, rattles during automatic fire and goes slack when the
gun cannot fire (FORK-127).

**Architecture:** A pure C module decides everything: weapon class, the
wanted effect, the effect's bytes and whether the fire trigger counts as
pulled. Two small hooks in game files feed it what the gun is doing and
which button fires. `input_pc.c` asks it once per pad per frame and sends
the effect through SDL, or through Apple's GameController framework on
Apple TV (and on macOS if Task 6's spike allows).

**Tech Stack:** C (gnu11), SDL2 2.30.11 / 2.32.10, Objective-C (ARC),
Apple GameController, bash harnesses with `harness_widths.sh`.

**Spec:** [adaptive_triggers_design.md](adaptive_triggers_design.md)

## Global Constraints

- The shot fires at the break; `trigger_threshold` stays the fire point for
  any other pad, for the DualSense with the feature off, and for "free"
  weapons.
- Slack (Off) whenever the gun that fires next cannot fire; still pulled at
  the break position.
- Dual wielding: the gun that fires next sets the pull; slack only when
  neither can fire; a hold firing both guns rattles.
- Automatic fire rattles from the break zone at the gun's rate of fire.
- Effects follow the fire action's trigger; the aim trigger never gets an
  effect or a moved fire point; fire on a button (1.3, 1.4) means no effect.
- Off whenever play stops, focus is lost, the pad closes or the game quits.
- Send an effect only when it differs from the last one sent to that pad.
- Settings on Iron Sights > Combat Feedback in both menus, defaulting on:
  `adaptive_triggers` Off/Light/Standard/Heavy (default Standard),
  `trigger_break` Early/Middle/Late (default Middle), `trigger_rattle`
  Off/On (default On), all in `[input]`.
- No browser support; Steam Input, `hidapi=0` and Linux without hidraw fall
  back silently.
- 64-bit rules from AGENTS.md: no pointer/int mixing, prototypes for every
  function, `@available` guards on macOS 11.0 (`-Werror=unguarded-availability`).
- Upstream files (`src/game/gunfire.c`, `src/game/bondview2.c`,
  `src/game/front.c`) get hooks of a few lines only.

## Review Focus

1. A pad unplugged or a Bluetooth drop mid-mission: on reconnect the effect
   is sent again (the last-sent cache is cleared when a pad opens). Test in
   Task 2: `test_forget_resends`.
2. Two DualSenses in split screen: each slot follows its own player's gun.
   Test in Task 2: `test_two_slots_independent`.
3. The feature switched off mid-mission: Off is sent once and the fire point
   returns to `trigger_threshold` the same frame. Test in Task 2:
   `test_disable_sends_off_and_restores_threshold`.
4. A reload finishing, or a weapon switch, while the trigger is held past
   the break: no shot until the trigger is released below the start zone.
   Test in Task 2: `test_no_phantom_shot_when_held_through_state_change`.
5. Fire bound by a custom map to a button, or to the aim trigger: no effect
   and no moved fire point on any other axis. Test in Task 4:
   `GE_TRIGGER_LOG` check in its verification step, and in Task 2:
   `test_no_fire_axis_means_off`.

---

## File Structure

| File | Responsibility |
|---|---|
| `port/include/port_trigger_feel.h` | Types and the pure API (Tasks 1-3) |
| `port/src/port_trigger_feel.c` | Class table, settings, encoder, state machine, per-player notes |
| `scripts/port/test_trigger_feel.c`, `.sh` | ROM-free tests |
| `src/game/gunfire.c` | Hook: report the gun that fires next (Task 3) |
| `src/game/bondview2.c` | Hook: report the fire button and pad per player (Task 3) |
| `port/src/input_pc.c` | Per-frame update, fire point, SDL send, Off on close/focus/quit, `GE_TRIGGERTEST` (Task 4) |
| `port/src/port_options.c`, `src/game/front.c`, `port/src/port_watchpages.c`, `port/src/port_option_help.c`, `port/src/port_settings_reset.c`, `port/src/video.c`, `tools/midas_ini_help.txt` | Settings (Task 5) |
| `port/src/port_trigger_feel_apple.m`, `port/include/port_trigger_feel_apple.h`, `CMakeLists.txt` | Apple path (Task 6) |

---

### Task 1: Classes, settings and the effect encoder

**Files:**
- Create: `port/include/port_trigger_feel.h`, `port/src/port_trigger_feel.c`
- Create: `scripts/port/test_trigger_feel.c`, `scripts/port/test_trigger_feel.sh`
- Modify: `.github/workflows/windows-release.yml:110` (add the harness
  after `test_stick_scale.sh`)

**Interfaces:**
- Produces (all `<stdint.h>` types, no SDL, no game headers in the `.h`):

```c
typedef enum { PORT_TRIG_FREE, PORT_TRIG_PISTOL, PORT_TRIG_RIFLE,
               PORT_TRIG_SHOTGUN, PORT_TRIG_LAUNCHER } PortTrigClass;
typedef enum { PORT_TRIG_FX_OFF, PORT_TRIG_FX_WEAPON,
               PORT_TRIG_FX_VIBRATION } PortTrigFxMode;
typedef struct { PortTrigFxMode mode; uint8_t start; uint8_t end;
                 uint8_t strength; uint8_t frequency; } PortTrigFx;
    /* zones 0-9; strength 1-8; frequency in Hz (Vibration only) */
typedef struct { int32_t level;  /* 0 Off, 1 Light, 2 Standard, 3 Heavy */
                 int32_t breakShift; /* -1 Early, 0 Middle, 1 Late */
                 int32_t rattle; } PortTrigSettings;

PortTrigClass portTrigClassForItem(int32_t item);
PortTrigFx portTrigWeaponFx(PortTrigClass c, const PortTrigSettings *s);
PortTrigFx portTrigRattleFx(PortTrigClass c, const PortTrigSettings *s,
                            int32_t shotsPerSecond);
int32_t portTrigFxEqual(const PortTrigFx *a, const PortTrigFx *b);
void portTrigEncodeDs5(const PortTrigFx *fx, uint8_t out[11]);
uint16_t portTrigZoneAxis(int32_t zone); /* SDL axis 0-32767 at a zone */
```

- [ ] **Step 1: Write the failing tests** in `test_trigger_feel.c`
  (`#include "../../port/src/port_trigger_feel.c"` directly, as a pure
  translation unit; item ids from `src/bondconstants.h`'s `ITEM_IDS`, or
  copied as literals with a comment if that header does not compile alone):
  - `test_classes`: WPPK, WPPKSIL, TT33, RUGER, GOLDENGUN, SILVERWPPK,
    GOLDWPPK, FLAREPISTOL, TASER, PITONGUN → PISTOL; SKORPION, AK47, UZI,
    MP5K, MP5KSIL, SPECTRE, M16, FNP90, SNIPERRIFLE, LASER, WATCHLASER →
    RIFLE; SHOTGUN, AUTOSHOT → SHOTGUN; GRENADELAUNCH, ROCKETLAUNCH,
    TANKSHELLS → LAUNCHER; UNARMED, FIST, KNIFE, THROWKNIFE, GRENADE and an
    unknown id (e.g. 9999) → FREE.
  - `test_weapon_fx_standard_middle`: initial values, tuned in Task 7:
    PISTOL `{WEAPON, 4, 6, 5}`, RIFLE `{WEAPON, 4, 6, 6}`, SHOTGUN
    `{WEAPON, 3, 6, 8}`, LAUNCHER `{WEAPON, 3, 7, 8}`, FREE `{OFF}`.
  - `test_level_scales_strength`: Light is `(s + 1) / 2`, Heavy is
    `min(8, (3 * s + 1) / 2)` (integer division; pistol 5 → 3 and 8), Off
    gives `{OFF}` for every class.
  - `test_break_shift`: Early moves start and end down 1, Late up 1; the
    result always keeps `2 <= start < end <= 8`.
  - `test_rattle_fx`: RIFLE at 10 shots/s → `{VIBRATION, start = the
    weapon end zone, strength 4, frequency 10}`; frequency clamps to 1..40;
    `rattle == 0` gives the Weapon effect instead.
  - `test_encode_off`: `{0x05, 0 ...}`.
  - `test_encode_weapon`: start 4, end 6, strength 5 →
    `{0x25, 0x50, 0x00, 0x04, 0 ...}` (bytes 1-2: little-endian bit mask
    `(1<<start)|(1<<end)`; byte 3: strength − 1).
  - `test_encode_vibration`: start 6, strength 4, 10 Hz →
    byte 0 `0x26`; bytes 1-2 the mask of zones 6..9 (`0xC0, 0x03`); bytes 3-6
    a little-endian 32-bit value holding `strength − 1` in 3 bits per zone
    for zones 6..9 (zone z at bit `3*z`); byte 9 = 10; others 0.
  - `test_zone_axis_monotonic`: `portTrigZoneAxis` rises with the zone;
    zone 0 is 0, zone 9 is 32767 (initial table `zone * 32767 / 9`, replaced
    in Task 7 by measurement).

  The byte layouts follow Nielk1's published DualSense trigger effect
  documentation (modes 0x05, 0x25, 0x26); Task 7 confirms them on the pad.

- [ ] **Step 2: Write `test_trigger_feel.sh`** as a copy of
  `test_stick_scale.sh`'s loop (`harness_widths`, `harness_flags`,
  `harness_gc_flags`, `-Iport/include -Isrc`), and run it.
  Expected: compile failure (no `port_trigger_feel.c`).

- [ ] **Step 3: Implement the functions above** in `port_trigger_feel.c`.

- [ ] **Step 4: Run** `bash scripts/port/test_trigger_feel.sh`.
  Expected: `test_trigger_feel: PASS (32-bit)` and `PASS (64-bit)` (each
  width the helpers offer).

- [ ] **Step 5: Add the source to the game build** in `CMakeLists.txt`
  beside the other `port/src/port_*.c` files; build the Mac tree
  (`python3 scripts/port/macos_build.py` or the tree's usual command).
  Expected: builds without warnings.

- [ ] **Step 6: Commit** (`Changelog: none`; FORK-127 Status gains "core
  module and tests").

### Task 2: The per-pad state machine and fire point

**Files:**
- Modify: `port/include/port_trigger_feel.h`, `port/src/port_trigger_feel.c`
- Test: `scripts/port/test_trigger_feel.c`

**Interfaces:**
- Consumes: Task 1.
- Produces:

```c
typedef struct { int32_t item; int32_t canFire; int32_t autoFiring;
                 int32_t shotsPerSecond; } PortTrigGun;
    /* the gun that fires next; autoFiring also covers a dual hold */
typedef enum { PORT_TRIG_APPLE_UNKNOWN = -1, PORT_TRIG_APPLE_NONE = 0,
               PORT_TRIG_APPLE_FIRED = 1 } PortTrigAppleStatus;
typedef struct { int32_t dualsense; int32_t inPlay; int32_t hasFireAxis;
                 PortTrigGun gun; int32_t axis; /* 0-32767 */
                 int32_t threshold; /* trigger_threshold */
                 PortTrigAppleStatus apple; } PortTrigInput;
typedef struct { PortTrigFx fx; int32_t send; int32_t fireDown; } PortTrigOutput;
typedef struct { PortTrigFx lastSent; int32_t haveSent; int32_t armed;
                 int32_t down; } PortTrigPad;

void portTrigPadForget(PortTrigPad *pad);   /* next update always sends */
PortTrigOutput portTrigPadUpdate(PortTrigPad *pad, const PortTrigInput *in,
                                 const PortTrigSettings *s);
```

Rules `portTrigPadUpdate` implements (the decisions the tests pin):
- Wanted effect: Off when `!dualsense || !inPlay || !hasFireAxis ||
  level == 0` or the class is FREE or `!gun.canFire`; Rattle when
  `gun.autoFiring && rattle`; otherwise the Weapon effect.
- `send` is 1 when the wanted effect differs from `lastSent` or nothing has
  been sent since `portTrigPadForget`.
- Fire point: with the feature off, no fire axis, not a DualSense, or a FREE
  class: `fireDown = axis > threshold`. Otherwise a latch: it goes down when
  `axis >= portTrigZoneAxis(weapon.end)` (or `apple == FIRED`) while
  `armed`, and up, re-arming, only when `axis < portTrigZoneAxis(weapon.start)`.
  The zones come from the Weapon effect for the gun's class even while the
  effect sent is Off or Vibration, so a slack or rattling trigger still
  fires at the same place.
- On a change from not-latched rules to latched rules (or back), the latch
  starts released and unarmed until the axis is below the start zone.

- [ ] **Step 1: Write the failing tests:** `test_idle_when_not_in_play`,
  `test_ready_sends_weapon_once` (second identical update has `send == 0`),
  `test_slack_when_cannot_fire`, `test_rattle_when_auto_firing`,
  `test_rattle_off_setting_keeps_weapon`, `test_fire_at_break_not_threshold`
  (axis between threshold and break → not down; at break → down),
  `test_release_below_start_rearms`, `test_slack_fires_at_break_position`,
  `test_free_class_uses_threshold`, `test_not_dualsense_uses_threshold`,
  and the Review Focus tests `test_forget_resends`,
  `test_two_slots_independent`,
  `test_disable_sends_off_and_restores_threshold`,
  `test_no_phantom_shot_when_held_through_state_change`,
  `test_no_fire_axis_means_off`, `test_apple_fired_status_fires`.
- [ ] **Step 2: Run** the harness. Expected: compile failure.
- [ ] **Step 3: Implement** `portTrigPadForget` and `portTrigPadUpdate`.
- [ ] **Step 4: Run** the harness. Expected: PASS at each width.
- [ ] **Step 5: Commit** (`Changelog: none`).

### Task 3: Game hooks: the gun that fires next, and the fire button

**Files:**
- Modify: `port/include/port_trigger_feel.h`, `port/src/port_trigger_feel.c`
- Modify: `src/game/gunfire.c` (end of `gunTickGameplay`, about line 5780)
- Modify: `src/game/bondview2.c` (the fire choices at about 6857, 6939-6950,
  7179-7183 and 8151)
- Test: `scripts/port/test_trigger_feel.c`

**Interfaces:**
- Produces:

```c
void portTrigNoteGun(int32_t player, const PortTrigGun *gun);
void portTrigNoteFire(int32_t player, int32_t padSlot, uint16_t n64Mask);
    /* n64Mask 0 means fire is not on a trigger-capable button */
int32_t portTrigSlotFire(int32_t padSlot, uint16_t *n64Mask,
                         PortTrigGun *gun); /* 1 if a player fires from it */
```

- `gunfire.c` fills `PortTrigGun` for the current player once per tick:
  - the hand that fires next: `current_trigger_hand` when both hands hold
    guns, else the right hand;
  - `canFire`: that hand's `weapon_action_state == GUN_ANIM_STATE_IDLE`
    and (`gunCanUseWeapon(hand)`), and `lvlGetControlsLockedFlag() == 0`;
    with two guns, 1 if either hand qualifies (slack only when neither can);
  - `autoFiring`: the hand is in the FIRE state with `field_88C > 0` for an
    item `bondwalkItemGetAutomaticFiringRate` gives a positive rate, or
    `z_trigger_timer > DUAL_WIELD_TRIGGER_SWAP_TICKS` with both hands
    firing;
  - `shotsPerSecond`: ticks per second divided by that rate (check how
    `portTickCadence` changes the rate's units in `gun.c:1521`), 0 when not
    automatic.
- `bondview2.c` calls `portTrigNoteFire(player, slot, mask)` where it
  decides the fire button: `Z_TRIG` for 2.1, 2.2 and the 1.x styles that use
  Z; `R_TRIG` on pad 1 for twin-stick 2.3/2.4 (line 6857), `Z_TRIG` on the
  second pad otherwise; `0` for 1.3 and 1.4 (fire on A).
- Each hook is one call guarded by `#ifdef` only if the file already uses a
  port guard for port calls; follow the neighbouring fork hooks.

- [ ] **Step 1: Write the failing tests** `test_note_gun_reaches_slot`
  (a note for player 0 on slot 0 is returned by `portTrigSlotFire(0, ...)`),
  `test_fire_on_a_reports_no_mask`, and
  `test_second_pad_style_maps_to_its_slot`.
- [ ] **Step 2: Run** the harness. Expected: failure.
- [ ] **Step 3: Implement** the three functions and add the two hooks.
- [ ] **Step 4: Run** the harness (PASS), build the Mac tree, and run
  `lp64_diagnostics.py gate`, `narrowing --check`, `unprototyped --check`
  as AGENTS.md lists. Expected: no new findings.
- [ ] **Step 5: Commit** (`Changelog: none`); FORK-127 records the two
  hooks in upstream files.

### Task 4: SDL path in `input_pc.c`, and `GE_TRIGGERTEST`

**Files:**
- Modify: `port/src/input_pc.c`: `portInputPadMerge` (8094), the fire
  decisions at 8657 and in `inputEntryDown` (365), `inputOpenController`
  (1010), `inputCloseController` (1054), focus in `inputEventWatch`
  (2316), shutdown.
- Modify: `port/src/main.c:1177` (a `GE_TRIGGERTEST` check beside
  `GE_RUMBLETEST`).

**Interfaces:**
- Consumes: Tasks 1-3.
- Produces: `void portInputTriggerTestAndExit(int32_t chan);` and the
  settings variables Task 5 exposes: `static PortTrigSettings s_OptTrig =
  {2, 0, 1};` in `input_pc.c`.

- [ ] **Step 1:** In `portInputPadMerge`, for a slot whose pad is
  `SDL_CONTROLLER_TYPE_PS5` (or PS5 Edge if SDL types it separately), find
  the fire axis: from `portTrigSlotFire`'s mask, the trigger axis the slot's
  map binds to it (fixed map: `Z_TRIG` ↔ `TRIGGERRIGHT`, `R_TRIG` ↔
  `TRIGGERLEFT`; custom maps: the entry bound to that N64 button, if it is
  a trigger axis). Build `PortTrigInput` (`inPlay` from
  `portPlayerControlsLive(player)` and `portInputWindowFocused()`), call
  `portTrigPadUpdate`, and use `fireDown` in place of that bit's threshold
  test. When `send`, encode and call `SDL_GameControllerSendEffect` with a
  48-byte buffer laid out as SDL's `DS5EffectsState_t` (`ucEnableBits1`
  0x04 for the right trigger or 0x08 for the left; trigger blocks at offsets
  10 and 21). Keep the send in one function so Task 6 can add its Apple
  branch there.
- [ ] **Step 2:** `portTrigPadForget` in `inputOpenController`; send Off and
  forget in `inputCloseController`, on focus loss and before SDL quits.
- [ ] **Step 3:** A `GE_TRIGGER_LOG=1` line per effect sent:
  `ge: trigger: slot %d fx %d start %d end %d str %d hz %d`.
- [ ] **Step 4:** `GE_TRIGGERTEST=<slot>`: open the pad like
  `portInputRumbleTestAndExit`, then for each class's Weapon effect, a
  Vibration effect and Off, hold it for 8 s while printing the right
  trigger's axis 10 times a second and, on Apple, the trigger `status`;
  then send Off and exit.
- [ ] **Step 5: Verify:** build Windows (`worktree_build.py`) and Mac; run
  the harness and the 64-bit gates. On the owner's Mac with a DualSense
  over USB and Bluetooth: `GE_TRIGGERTEST=0` shows each effect; in play
  with `GE_TRIGGER_LOG=1`, the log shows Weapon on a pistol, Off during a
  reload, Vibration during held KF7 fire, Off on pause, watch and focus
  loss, and nothing for a pad bound with fire on a button.
- [ ] **Step 6: Commit** (`Changelog: none` until Task 5 adds the rows).

### Task 5: Settings rows

**Files:** `port/src/port_options.c` (beside `explosive_rounds`, line 390),
`port/src/input_pc.c` (`portInputSetOption` 3934, `portInputOptionGet`
7726, `portInputOptionSet` 7766), `src/game/front.c`
(`port_sheet_rows_is_feedback[]`, 4985), `port/src/port_watchpages.c`
(`sIsFeedback[]`, 203), `port/src/port_option_help.c`,
`port/src/port_settings_reset.c` (`sResetIsFeedback[]`), `port/src/video.c`
(`videoWriteDefaultIni`), `tools/midas_ini_help.txt`.

**Interfaces:** Consumes `s_OptTrig` from Task 4.

- [ ] **Step 1:** Registry rows, `[input]`, `PORTOPT_CAT_CONTROLLER`:
  `ENUMR("adaptive_triggers", ..., "Adaptive Triggers\n", ...)` with values
  `{0,1,2,3}`, text `Off/Light/Standard/Heavy`, ini spellings
  `off/light/standard/heavy`; `ENUMR("trigger_break", ..., "Trigger Break
  Point\n", ...)` with `{-1,0,1}`, `Early/Middle/Late`,
  `early/middle/late`; `TOGGLE("trigger_rattle", "[input]", "Automatic
  Rattle\n", ...)`.
- [ ] **Step 2:** Get/set/load for the three keys in `input_pc.c`; a
  change to `adaptive_triggers` takes effect the next frame (Review Focus 3).
- [ ] **Step 3:** Rows after `explosive_rounds_guards` in both menus; help
  lines (they say a DualSense connected directly is needed, with Steam
  Input off, and that the browser build has none); default ini lines; ini
  help rows; reset list entries.
- [ ] **Step 4: Verify:** `python3 scripts/port/settings_placement.py`,
  `python3 scripts/port/settings_reset.py`, the Mac build; open both menus
  and check that each row cycles with keyboard, pad and mouse, and Reset
  This Page restores Standard / Middle / On.
- [ ] **Step 5: Commit** with the `WHATS_NEW.md` line, added by
  `python3 scripts/port/whats_new.py add "Added Adaptive Triggers for the
  DualSense: each gun has its own trigger pull that breaks as the shot
  fires (Iron Sights > Combat Feedback) (FORK-127)"`.

### Task 6: Apple path (Apple TV, and macOS if the spike allows)

**Files:**
- Create: `port/include/port_trigger_feel_apple.h`,
  `port/src/port_trigger_feel_apple.m`
- Modify: `CMakeLists.txt` (the `.m` file in the tvOS and macOS source
  lists; `-weak_framework GameController` for macOS too)

**Interfaces:**

```c
int32_t portTrigAppleAvailable(int32_t padSlot);
void portTrigAppleSend(int32_t padSlot, int32_t rightTrigger,
                       const PortTrigFx *fx);
PortTrigAppleStatus portTrigAppleStatus(int32_t padSlot,
                                        int32_t rightTrigger);
```

- [ ] **Step 1: Spike on the owner's Mac (throwaway):** with SDL's HIDAPI
  owning the DualSense, set a Weapon effect through `GCDualSenseAdaptiveTrigger`
  and play rumble and the light bar through SDL. Record in FORK-127 whether
  either undoes the other. If they clash, macOS keeps the SDL path and this
  task covers Apple TV only.
- [ ] **Step 2:** Implement the three functions: the `GCController` whose
  `physicalInputProfile` is a `GCDualSenseGamepad`, paired to the SDL slot by
  name and order; with more than one DualSense and no sure match,
  `portTrigAppleAvailable` returns 0. Zone `z` maps to `z / 9.0f`,
  strength `s` to `s / 8.0f`; Weapon → `setModeWeaponWithStartPosition:
  endPosition:resistiveStrength:`, Vibration →
  `setModeVibrationWithStartPosition:amplitude:frequency:` (frequency scaled
  as the header documents), Off → `setModeOff`. `status` read under
  `@available` (FIRED for Weapon firing or fired); otherwise UNKNOWN.
- [ ] **Step 3:** In Task 4's send point, use the Apple functions when
  `portTrigAppleAvailable(slot)` (always tried on Apple TV; on macOS only
  if Step 1 found no clash), and pass `portTrigAppleStatus` into
  `PortTrigInput.apple`.
- [ ] **Step 4: Verify:** `python3 scripts/port/tvos_build.py` and the Mac
  build (no availability errors); on the owner's Apple TV, `GE_TRIGGERTEST`
  and a mission with a pistol, the KF7 and a reload.
- [ ] **Step 5: Commit** (`Changelog: none`; the Task 5 line covers it).

### Task 7: Tune on the owner's DualSense

- [ ] **Step 1:** With `GE_TRIGGERTEST`, record the axis value where each
  zone's resistance starts and where the Weapon effect breaks, on USB and
  Bluetooth; replace `portTrigZoneAxis`'s table and update
  `test_zone_axis_monotonic` to the measured values.
- [ ] **Step 2:** With the owner, play a mission per class (Facility for
  pistols and the KF7, Surface for the sniper, Jungle for dual RC-P90 and
  grenade launcher) and adjust the Task 1 class numbers they ask for; update
  `test_weapon_fx_standard_middle` to match.
- [ ] **Step 3:** The owner confirms on Windows, macOS and Apple TV: the
  shot lands on the break, slack in reloads and a shotgun's wait, the
  rattle, dual wielding, and a free trigger after pause, watch, death, focus
  loss and quit.
- [ ] **Step 4:** Record the measurements and each confirmation in
  FORK-127; commit.

### Task 8: Finish

- [ ] **Step 1:** FORK-127 describes the built behaviour (Status, Now,
  Sources, Validation with the checks actually run; Linux untested by hand);
  the design doc's status says built.
- [ ] **Step 2:** Run the pre-commit checks, the harness at every width, the
  64-bit gates, and `whats_new.py`.
- [ ] **Step 3:** Merge `origin/main`, then push to `main` as AGENTS.md's
  default delivery says, after the owner's go-ahead.
