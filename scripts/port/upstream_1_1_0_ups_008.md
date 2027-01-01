# UPS-008: Upstream's Gameplay commit

The ninth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `01e739bd`, "Gameplay: difficulty options, tweaks and
fixes", on the `upstream-1.1.0` branch. It follows
[UPS-007](upstream_1_1_0_ups_007.md).

**Status:** done on the branch (2026-12-31), the owner's play included. It was
accepted the same day with its recommendations. The plan was measured with a
trial merge in a throwaway worktree, since removed.

**What the measuring found** ([What was measured](#what-was-measured)): this
is the smallest merge so far, with three small conflicts, and the one that
changes how the game plays. Three differences from the published game meet
here:

- **Guards think half as often.** The published game paces guards' scripts to
  the N64's speed, but the code never reached a guard. This commit mends it.
- **Automatic weapons fire at two thirds of the speed,** for the player and
  for guards. This has been on the branch since UPS-002.
- **The Shoot-Through Fix starts off** for new players in solo. This has been
  on the branch since UPS-002 too.

The first two bring the game closer to the N64 by upstream's measurements.
The [decisions](#decisions) are that the fork follows.

## What the stage does

- **Takes the commit:** the guards' pacing, Mine Auto-Switch, Cutscene
  Actions' shots and doors, the pause at a mission's end, and the scenario
  list's picking.
- **Settles three questions held for this stage:** the rate of automatic
  fire, the Shoot-Through Fix's starting value, and which of upstream's
  settings pause achievements.
- **Checks upstream's Tweaks and Fixes** that change play, each one on and
  off.
- **Keeps every platform building.**

It publishes nothing. License to Kill, Dark LTK and the pages themselves came
with UPS-007. Co-Op is UPS-009's.

## What was measured

On 2026-12-31, the branch at `2627b4df` against `01e739bd`.

**The commit** changes 12 files, with 556 lines added and 88 removed. 358 of
the added lines are three documents: `difficulty-presets.md`,
`fire-rate-cadence.md` and `void-projectile-cull.md`. The knife cull the last
one describes is already in the published game.

**Three files conflict,** in one place each:

| File | What meets |
|---|---|
| `port/src/port_watchpages.c` | The watch's parent pages: the fork's own are already beside upstream's. Keep the branch's |
| `src/game/bg.c` | Both sides mended the same pointer comparison. Take upstream's |
| `src/game/chrai.c` | The end of a mission: the fork waits for the ending song (FORK-104), upstream arms its dark pause. Both, the song first |

With those settled, the nine changed source files compile for 32-bit Windows
with no error and no warning. The trial was not linked or run.

**The guards' pacing.** The game runs a guard's script once a simulated
frame, 60 times a second, where the N64 managed 20 to 30. The baseline has a
governor that lets a script run only once two fields have passed. It finds a
guard's place by its position in `g_ActiveChrs`, which holds the levels'
background scripts only. Guards are in `g_ChrSlots`, a separate allocation,
so no guard was ever paced. This was read in the code of `main` and of the
branch, and not yet counted in a running game. The commit looks in both.
Two things follow for a player:

- The random choices a guard's script makes on each pass come half as often.
  Upstream's changelog says the fault made guards "harder than on the N64".
  Movement and animation still run every frame.
- The repair for guards overshooting the points of their patrols used the
  same lookup, so it starts to work too.

**Automatic fire.** Measured on the branch's 32-bit game, hidden, the trigger
held in bursts on Dam, with the old arithmetic (`GE_GUNCADENCE=2
GE_GUNFLOOR=0`) beside the new:

| Weapon | Published game | Branch |
|---|---|---|
| ZMG, AR33, RC-P90 | A round every 4 fields, 15 a second | Every 6 fields, 10 a second |
| KF7 Soviet, Klobb | Every 6 fields, 10 a second | Every 9 fields by the weapon's own figure, 6.7 a second; the bursts were too short to measure it |
| Watch laser | Kept at a floor of its own | Every 6 fields, by a floor all weapons now share |

D5K and Phantom have the KF7's figure. Guards ask the same function for their
rate, so their automatic fire slows by as much. Upstream's reason is its
measurement of the recordings on the cartridge, where a frame lasted 2.7 to
3.7 fields; the published game assumes 2. Its document says the feel was not
yet checked by hand. The owner has played the branch in later stages with no
complaint about it, but was not asked to look for it.

**Starting values.** Of the settings that `video.c` keeps and both sides
have, one starts differently: `fix_shootthrough` is 1 on `main` and 0 on the
branch. A player who already has a `midas.ini` keeps what it says. On the
branch the setting also covers guards: with it on, a guard's hit needs a
clear line through the walls.

**The multiplayer scenario list** is wrong on the branch today, by reading
it: the page draws upstream's new list of ten rows, and the cursor still
picks by the old list's spacing and order. This commit mends that. It also
makes Swop'n'Pop, King of the Hill, Pad Intentions, Capture the Flag and
Co-Op pickable before the code that plays them exists.

**Mine Auto-Switch** has had a row in the Options folder since UPS-007 that does
nothing. This commit brings its setting and the watch's row.

**The other Tweaks and Fixes,** and what each does to a mission:

| Row (starts) | Effect on play |
|---|---|
| Train Patch (off) | Killing Xenia gives the longer bomb timer, as in the PAL and Japanese games. **Easier** than the US game |
| Cutscene Actions (off) | Fire and use work during a mission's opening shots. Shots land from the camera, and a door in view opens at any distance. **Easier**: the original drops those shots |
| Shoot-Through Fix (off) | Stops shots that pass through some walls, the player's and the guards' |
| Easy Pickups (off) | Picks things up while looking down |
| Mouse Auto Aim (off), Fast Pause (off) | Auto-Aim for the mouse; a quicker watch |
| Mine Auto-Switch (Stock), Use+Rld Detonate (on) | Controls |
| More Explosions (on), Enemy Rockets Fix (on) | As in the published game |
| Cradle Patch (off), Player Floor Snap | Trevelyan at the end of Cradle; Co-Op only |
| More Guard Heads, More Bullet Holes, Random Blood, Distance Fading, High Detail, Watch Static, Outro Hold | Drawn only, or outside play |

## Decisions

All six were accepted as recommended (2026-12-31).

1. **The guards' pacing: take it, with no setting.** *Recommended.* It is a
   repair of a fault in the published game, and the behaviour it restores is
   the one its own code describes. Guards will be somewhat easier. The other
   choice is a setting on Iron Sights > Enemies that brings the quicker
   guards back.
2. **Automatic fire: keep upstream's slower rate.** *Recommended.* It rests
   on a measurement of the console, it slows guards as much as the player,
   and the DualSense's rattle (FORK-127) follows it by itself. The other
   choices are the published game's rate for everyone, or a setting under
   Iron Sights that offers both. Either would have to say what achievements
   do with the quicker rate.
3. **The Shoot-Through Fix starts off, as upstream has it.** *Recommended.*
   It is upstream's setting, off is how the original plays, and nobody with a
   `midas.ini` notices. The other choice is to start it on, as the published
   game does, at the price of one line to keep at every later merge.
4. **Achievements: Train Patch and Cutscene Actions pause them,** and none
   of the others does. *Recommended,* by the owner's rule of 2026-12-23 that
   a setting pauses when it makes a mission easier than the original. Train
   Patch applies when Train is loaded, and Cutscene Actions while a mission
   opens, so each holds for the mission it was used in. The Shoot-Through Fix
   stops a fault on both sides, and it was on when achievements shipped. This
   closes decision 8 of the merge plan but for the multiplayer Cheats page.
5. **Scenarios that cannot be played yet are greyed** in the list until their
   stage: Co-Op until UPS-009, the four new ones until UPS-010.
6. **Upstream's removals are taken:** the N64 branches it dropped from the
   shot code, where the fork has nothing of its own.

## Tasks

1. **The merge.** `01e739bd` with its three conflicts and decision 5. The
   32-bit game builds and starts hidden, and each scenario row picks what it
   shows.
2. **The guards' pacing.** Count script runs a second for a level's guards
   before and after. Then show that nothing else changed the simulation: a
   scratch build with the two old lookups put back must match the game from
   before the merge in every play case, and what the repair changes is
   written down. Look at each fork feature that hangs on guards' scripts:
   Reinforcements (FORK-081), the ending song's wait (FORK-104), and the
   opening swirl and icon stage (FORK-019).
3. **The settings.** Decisions 2 to 4 in the code and in
   `ra_fairplay_reviewed.txt`, with a test that each of the two pauses and
   holds. Each setting in the table that changes play is run on and off:
   Train's timer, Cradle's end, a shot and a door in an opening, a mine
   thrown with each Mine Auto-Switch, and a wall with the Shoot-Through Fix. The
   watch's new rows go through the settings checks and are walked by pad.
4. **64 bits and the other platforms.** The gate over its three trees and its
   checks; the harnesses at both widths; the comparison across widths, with
   Jungle's recorded differences set anew and their cause named; the mission
   smoke; the Mac, the Apple TV simulator, the browser, both Linux widths and
   the aarch64 container; CI on the branch, started by hand.
5. **The owner's play and the record.** The Windows x64 play folder made anew
   with a short list, then the stage's record, the inventory, the status row,
   FORK-148 and what is left for UPS-009.

## What was done

On the branch: the merge commit `42845451`, and `92fda9e0` for the two
achievement pauses. `11274764` sets the comparison's
recorded differences anew.

**Task 1, the merge.** The three conflicts are settled and the 32-bit game
builds with no warning. The scenario list was tried by pad before and after.
Before, the first row read "The Living Daylights" and picked "You Only Live
Twice", and the third read "License to Kill" and picked "The Living
Daylights". Now each row lights and picks what it shows, and a greyed row is
never lit. You Only Live Twice is no longer in upstream's list; upstream
brings it back as a saved set-up with UPS-010.

**Task 2, the guards' pacing.** Three 64-bit builds without pictures were
compared: the branch before the merge, after it, and after it with the two
old lookups put back.

- **By count,** at 60 fields a second guards' scripts run exactly half as
  often as before: on Dam 19,992 passes in 3,600 fields and not 40,285, on
  Silo 45,398 and not 90,756.
- **Nothing else changed.** With the old lookups put back, all 24 play cases
  and the playback of all 14 demos equal the game from before the merge.
- **What the repair changes:** every single-player play case, most from the
  seventh tick on. The 14 demos play back as before, since a demo is never
  paced, and so does the four-player match.
- **The fork's features** that hang on guards' scripts work as before:
  Reinforcements sends the same 40 guards on Dam and keeps its clones about
  240 fields apart on Facility; Runway's ending song waits as long; Dam's
  opening swirl gives the same 24 pictures; and the weapon icons made from
  nothing are the same files.

**Task 3, the settings.** Train Patch and Cutscene Actions pause
achievements for the mission they were used in, as Allow Noclip does, tried
against a made-up achievements server on the laptop. Each setting that
changes play was tried off and on in hidden runs:

| Setting | Off | On |
|---|---|---|
| Train Patch | The bomb's countdown starts 15 seconds after Xenia dies | 30 seconds |
| Cutscene Actions | A press skips Dam's opening | The opening plays on; shots are fired in Frigate's, and a door in view answers in Silo's |
| Cradle Patch | The last script's wait is 0 | 1 |
| Mine Auto-Switch | Stock: the detonator comes up after the last mine | On Trigger: at the next press of the trigger |
| Shoot-Through Fix | Guards' shots are not checked | A guard's shot is checked against the walls between; see "Not checked" |

The watch's row for Mine Auto-Switch was set by pad and is saved. "Pause
(Escape)" is in the watch's list of binds. `option_owners.py` had counted the
achievements code's reading of the two settings as a second owner; it no
longer does, with a test.

**Task 4, 64 bits and the other platforms.** The gate compiles 454, 576 and
529 files with 0 failed and its other checks pass. All 75
harnesses pass at both widths.

**The two widths now play every case the same.** The 38 cases were run twice
each at 32 and 64 bits, without pictures, with them, and with every setting
on; state, pictures and sound are identical, Jungle's included. The plan
expected to set Jungle's recorded differences anew. They are gone instead:
the 32-bit game had never marked Jungle's special portals, and upstream's
Input commit mended that in UPS-006, which was not noticed then. `main`'s
32-bit game still has the fault. The pair of builds on the system's own
maths functions differs in fewer cases than before, and its lines are set
from the new runs.

| Platform | Result |
|---|---|
| Windows x64 | Builds; all 20 missions load and run, hidden |
| Mac | Builds; 73 harnesses pass, 2 skipped by name; mission smoke 20 of 20 |
| Apple TV simulator | Builds, starts, no ROM in the app; mission smoke 19 of 20 at 10,000 frames. Frigate drew 28 pictures where the check asks for 30, as in earlier stages, and passes when run alone |
| Browser | Builds; the pause check, six audits in Chrome (touch play, sliders, option pages, the watch, saves, the mouse) and 320 unit tests pass |
| Linux x86_64 | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux 32-bit | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux aarch64 | The gate and its checks pass, with four harnesses; 38 cases match the Mac's game and the x86_64 one in state, pictures and sound (100 of 100 streams each) |
| CI on the branch | Passes at `11274764`: gate, link, harnesses and the Mac's tests |

**Task 5, the play folder.** `build_win64\upstream-1.1.0-play` in the main
checkout has build 1471 of `11274764`. Only the program's files were
replaced; the 217 files of the owner's saves, settings and controller
records there are untouched. A copy of the folder starts and runs Dam
hidden.

**The owner played it** on 2026-12-31: "I basically felt fine; I am good with
these changes". The game's log has one mission, Dam on 00 Agent with a
DualSense, ended after about 99 seconds with 12 kills and the mission not
completed, using the PP7, the silenced PP7 and the KF7. It shows no crash and
no error. No multiplayer match was played, so the scenario list rests on the
hidden runs.

**Not checked:** how hard the guards and how slow the automatic weapons
feel, beyond the owner's one mission. A guard's shot stopped by the
Shoot-Through Fix was never seen: in crowded fights on five levels no guard
fired with a wall between, so the check was asked about guards and Bond
directly, and it answered as the walls stand. KF7 and Klobb's slower fire is
read from the weapons' figures, not measured. The Linux packages were not
rebuilt.

**Left for UPS-009:** Co-Op's row, greyed until then, and Player Floor Snap,
which is Co-Op's only. **Left for UPS-010:** the four other greyed scenarios,
You Only Live Twice, and whether the multiplayer Cheats page pauses
achievements.

## Verification

- **Guards' scripts run at half the rate** at 60 fields a second, by count,
  and demos replay as before.
- **With the two old lookups restored, every play case matches** the game
  from before the merge. Without them, each case that differs is explained by
  the pacing.
- **Across widths** the play sets match, but for the recorded Jungle lines.
- **Every mission of the smoke** loads and runs on each platform.
- **Each setting that changes play** does what its help text says, on and
  off, and the two of decision 4 pause achievements for their mission.
- **The settings, inventory and diagnostics checks** pass.
- **No benchmark:** nothing new is drawn, and scripts run less often.
- **The owner plays** on Windows x64: a mission with several guards on Agent
  and on 00 Agent, automatic weapons, and a multiplayer set-up.

**What a session cannot check:** how hard the guards feel and how the weapons
feel. Both are the point of the stage.

## Stops

The builder stops and asks the owner when:

- the pacing breaks a mission's script or a fork feature that hangs on it;
- the simulation differs in a way the pacing does not explain;
- a saved setting would be lost or change its meaning;
- a sitting on the Mac, the Apple TV or the iPad turns out to be needed;
- any download is needed. None is expected.

## Estimate

One to two working sessions, then the owner's play. It rests on the trial,
which compiled at the first try, and on the checks of UPS-006 and UPS-007,
which are the same. The unknown is Task 2: if a fork feature or a mission
leaned on guards thinking at the quicker rate, it shows there.

## For the landing

- For players: guards' pacing, the rate of automatic fire, the Shoot-Through
  Fix's starting value, Cutscene Actions, Mine Auto-Switch, and the two
  settings that pause achievements each get their `WHATS_NEW.md` line then.
  So does Jungle on the 32-bit Windows game: the rooms behind its special
  portals are marked as on the N64 (UPS-006).
