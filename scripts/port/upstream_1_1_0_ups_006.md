# UPS-006: Upstream's Input and sound commit

The seventh milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `002c4b4a`, "Input and sound: gyro, touchpad, rumble,
lights", on the `upstream-1.1.0` branch. It follows
[UPS-005](upstream_1_1_0_ups_005.md).

**Status:** drafted on 2026-12-30, waiting for the owner's acceptance. No
task has started. The plan was measured in a throwaway worktree, since
removed.

**What the measuring found** ([What was measured](#what-was-measured)): this
is a small merge. Eight files conflict, and a trial of it built for 32-bit
and 64-bit Windows and passed the 64-bit gate the same day. What needs
settling is what a DualSense's triggers do, because both sides send effects
to the same trigger, and which of upstream's new behaviours start on. Most
of the rest can only be judged by a person holding a controller, so the
owner's play counts for more here than in the last stage.

## What the stage does

- **Takes gyro aiming,** off until a player turns it on for a pad that has a
  gyro.
- **Takes the touchpad** as a second way to look or to move the menu
  cursor, also off by default.
- **Takes the controller's light:** the player's colour, their health, or a
  colour of their own.
- **Takes adjustable rumble,** and a repair of its length. At high frame
  rates every rumble of the game has been far too short.
- **Takes rumble in an Xbox pad's triggers** when a shot is fired.
- **Settles the DualSense's triggers** between upstream's effects and the
  fork's Adaptive Triggers (FORK-127) and Reload Feel (FORK-128)
  ([decision 1](#decisions)).
- **Takes the wider per-device settings:** player 1's pad settings are kept
  for each controller and come back with it.
- **Takes the small things in the same commit:** a screenshot key, an outer
  deadzone, both sticks moving the menu cursor, the controller's battery
  on the watch, and a few repairs to the game's own code that are not about
  input ([decision 7](#decisions)).
- **Keeps every platform building.**

It publishes nothing and does not take upstream's next commit. The folder's
new menu pages come with that one, UPS-007.

## What was measured

On 2026-12-30, the branch at `867aeb43` against `002c4b4a`.

**The commit** changes 28 files, with 3,061 lines added and 228 removed.
2,371 of the added lines are three new files: `input_gyro.c`,
`input_padfx.c` (rumble, lights, triggers, touchpad, battery) and
`input_devrec.c` (the per-device settings). It deletes `input_pending.c`,
the stand-ins that the branch has carried for these features since UPS-002.
None of upstream's later commits changes the three new files, `input_pc.c`,
`joy.c` or `audio_pc.c` again.

**Eight files conflict:**

| File | Places | What meets |
|---|---:|---|
| `port/src/input_pc.c` | 5 | upstream's outer deadzone and its poll steps, the fork's Look and ADS Sensitivity (FORK-126), trigger code and Siri Remote |
| `src/game/front.c` | 2 | both sticks on the cursor, the Siri Remote's ring; the browser's mouse lock |
| `port/src/audio_pc.c` | 2 | two old checks that upstream moved to one place |
| `tools/gamecontrollerdefault.txt` | 2 | comments |
| `src/game/bg.c` | 1 | the same fault repaired by both sides |
| `port/src/port_options.c`, `port_profiles.c`, `port_watchpages.c` | 1 each | includes; a new row beside the fork's reset row |

**The trial,** with those settled by hand:

- It builds and links for 32-bit Windows with no warning, and for 64-bit
  Windows with the 12 warnings the branch already has.
- The 64-bit gate compiles 448 and 569 files of the two Linux trees with
  none failed. The narrowing, prototype, cast and pointer-type checks pass.
- Hidden runs reach the title, Dam and Jungle. The one picture compared at
  the title and the one on Dam are the same as the branch's, byte for byte.
- `settings_reset.py` names what is missing from the fork's Reset This Page
  lists: six new rows, and the page of pad rows.
- `lp64_overlays.py` asks for three reviewed lines and drops two.
- `test_settings_reset.py` and `test_lp64_overlays.py` fail for those two
  reasons. `test_tvos_menu_rows.py` fails its two cases as before, until
  UPS-007.

No controller was connected: the harness logs what it would send
(`GE_PADFX=1`), and that is all that was seen of lights and triggers.

**What both sides built:**

| | Upstream | The fork |
|---|---|---|
| When the shot is taken | At the Trigger Point (`trigger_threshold`), as with any pad | At the break, about 78% of the pull |
| Feel | Resistance that gives way at the Trigger Point; a buzz for automatics | Resistance and a break by weapon class; a rattle at the gun's own rate; slack when it cannot fire |
| One shot a pull | No change | Yes, for guns that are not automatic |
| Settings | Per pad: Adaptive Triggers, Trigger Resistance | For all: Adaptive Triggers (Off, Light, Standard, Heavy), Trigger Break Point, Automatic Rattle |
| Starts | **On** | **Off** since 2026-12-19, because the owner felt lag in rapid fire |
| Trigger that gets it | The right one | The one that is bound to fire |
| Apple TV | Through SDL | Through Apple's own framework, since SDL refused there |

Three things follow from reading the code, and none has been felt yet:

- With both on, two senders write the same trigger, each only when its own
  effect changes, so the last one to change wins.
- Upstream's effect cannot add the lag the owner felt. Its click is placed
  at the point where the shot is taken anyway.
- Upstream's report leaves out the motors. FORK-128 found that such a report
  stops a rumble that is playing, which is why the fork's sender carries
  them. A weapon change is one of the things that sends upstream's effect,
  and it is also when Reload Feel's thuds play.

**Rumble's length.** The game counts a rumble in sixtieths of a second, but
the count goes down once a poll. By upstream's own note, a quarter-second
rumble lasts about 0.1 s at 144 frames a second. `main` has the same line,
so the published game has this fault too. The repair counts real time.

**What a player would notice without touching a setting,** if everything
kept upstream's defaults: lights in the player's colour, longer rumble at
high frame rates, rumble in Xbox triggers, resistance on a DualSense, and
the right stick moving the menu cursor instead of stepping a value.

## Decisions

The first four are the owner's to look at closely. The rest are recorded so
that they can be refused.

1. **A DualSense's triggers: keep both, one at a time.** *Recommended.* When
   the fork's setting is on, it alone drives the triggers. When it is Off,
   upstream's row for that pad decides. Both go out through the fork's
   sender, so neither stops a rumble. The other choices are to keep only
   the fork's, which loses the version without lag, or only upstream's,
   which loses the shot at the break, the rattle at the gun's rate and
   Apple TV.
2. **Upstream's trigger effect starts Off,** *recommended,* as the fork's
   does by the owner's decision of 2026-12-19. The owner tries it in this
   stage's play and can turn it on for everyone then.
3. **Two rows called Adaptive Triggers would be confusing.** *Recommended:*
   the fork's row is shown as Trigger Break (Off, Light, Standard, Heavy),
   beside its Trigger Break Point. Its key, `adaptive_triggers`, does not
   change, so saved settings keep working. Upstream's row keeps its name.
4. **Lights and Xbox trigger rumble start on, as upstream has them.**
   *Recommended.* They add no lag and Player Light and Trigger Rumble turn
   them off. A light also shows which pad is which player's.
5. **Gyro and touchpad do not pause achievements.** *Recommended.* They are
   ways to aim, as the mouse is, and like the mouse a working gyro takes
   that player's Auto-Aim away.
6. **Rumble's repair is taken,** and Reload Feel's thud follows the new
   Rumble Strength, unchanged at its default of 75%. That row's default is
   the strength the game has always used.
7. **The repairs that are not about input are taken** with the commit:
   the list of special room portals read from the cartridge, the Watch
   Laser's beam in multiplayer, and the point before the hundredths on the
   countdown. For `bg.c` upstream's code replaces the fork's 64-bit repair,
   which did the same thing.
8. **Rows appear only where they do something.** Upstream already hides a
   pad's row when the pad lacks the feature. Where a build cannot send
   trigger effects through SDL, Apple TV and the browser, upstream's two
   trigger rows are hidden as well.
9. **The new pad rows are on the watch only until UPS-007,** which brings
   the folder's pages. The Chat key in the bind list does nothing until
   UPS-010. The branch is not published, so neither reaches a player.
10. **The fork's trigger and reload settings stay the same for every
    controller,** as today, and are not added to the per-device files.

## Tasks

1. **The merge.** `002c4b4a` with its eight conflicts. The fork's Look and
   ADS Sensitivity keep working beside the outer deadzone. The Siri
   Remote's ring still moves the cursor. The reset lists, the reviewed
   lines, the file-length lines for the three new files. Settings whose
   code arrives leave UPS-005's list of held ones. The 32-bit Windows game
   builds and starts hidden, with pictures equal to before.
2. **Triggers and rumble.** One owner for each trigger at any time
   (decisions 1 to 3), sent by one piece of code that carries the motors,
   and freed on a pause, when the window loses focus, on a change of
   setting and at exit. Reload Feel's record of the game's own rumble is
   cleared when upstream stops every motor on a focus change: UPS-002 left
   that open. `test_trigger_feel.sh` gains cases for the hand-over, and a new
   harness times a rumble at 60, 144 and 300 polls a second.
3. **Gyro, touchpad, lights and per-device settings.** Read through for
   faults, with harnesses that feed made-up samples and records. A record
   that is damaged, or written by the published game, must load safely.
   Upstream marks its own test of these records on real pads as not done.
   No harness run may write the owner's `Data/Devices`.
4. **Menus.** The new rows with help text, `tools/midas_ini_help.txt` and
   reset lists. Every new row and bind is tried by keyboard, mouse, pad and
   browser touch. Every screen that stepped a value with the right stick
   still has another way to do it on a pad, the fork's own pages included.
5. **64 bits and cost.** The gate and its checks over all three trees, the
   harnesses at both widths. No picture changes and nothing is drawn, so
   there is no benchmark; the time of the new poll steps is read from one
   profile before and after. The sound's output is recorded before and
   after and compared, since `audio_pc.c` changes.
6. **The other platforms.** The Mac, Apple TV in the simulator, the
   browser, both Linux widths and the aarch64 container build and pass
   their smoke checks; the browser's touch audit and its pause check; CI on
   the branch, started by hand.
7. **The owner's play and the record.** The Windows x64 play folder is made
   anew, with a short list. Then the stage's record, the inventory on the
   branch, the status row, FORK-148, and what is left for UPS-007.

## Verification

- **With no controller,** pictures and sound match the branch's from before
  the merge at the same settings. Each difference is looked at.
- **Triggers:** for each pairing of the two settings, the log shows one
  sender, and every way out of play frees the trigger.
- **Rumble:** the same length in milliseconds at every frame rate.
- **Settings:** the placement, reset, fair-play, pool-stress and
  option-owner checks pass, with nothing held that this stage could settle.
- **Saved settings:** a `midas.ini`, profile and device record from the
  published game load with nothing lost.
- **The 64-bit checks** pass, and the harnesses at both widths.
- **Every platform** builds and passes its smoke checks.
- **The owner plays** on Windows with a DualSense, by cable and by
  Bluetooth: upstream's triggers, the fork's, Reload Feel with each, gyro,
  the touchpad, the light and rumble. An Xbox pad too, if there is one to
  hand.

**What a session cannot check:** how any of it feels. Gyro, touchpad and
lights on the Mac and Apple TV, Xbox trigger rumble without such a pad, and
an N64 controller's adapter stay unseen unless the owner tries them, and are
listed for the landing.

## Stops

The builder stops and asks the owner when:

- a rumble or trigger effect can be left running on the pad after play, and
  the cause cannot be fixed;
- settings from the published game would be lost or changed by the
  per-device files;
- a screen can no longer be used from a pad, or by touch;
- a picture or the sound changes with no controller connected;
- a sitting on the Mac, the Apple TV or the iPad turns out to be needed;
- any download is needed. None is expected.

## Estimate

Two to four working sessions, then the owner's play. It rests on the trial,
which settled the eight conflicts and built both Windows widths in one
sitting, and on UPS-005, of about the same size. In the trial the 32-bit
build took about two minutes in two parts, the 64-bit one a little over
two, and the gate with its checks about four. The unknown is the play: a fault
that only a hand can feel comes back as another round, as the triggers did
when FORK-127 was made.

## For the landing

- For players: gyro, touchpad, lights, rumble strength, Xbox trigger
  rumble, upstream's triggers, the screenshot key, and rumble that lasts as
  long as it should each get their `WHATS_NEW.md` line then.
- Trigger Break's new name gets one too, so that a player who uses it can
  find it.
