# UPS-009: Upstream's Co-Op and split screen commit

The tenth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `c3b6d65f`, "Co-Op and split screen", on the
`upstream-1.1.0` branch. It follows [UPS-008](upstream_1_1_0_ups_008.md).

**Status:** done on the branch (2027-01-01). It was accepted on 2026-12-31
with its recommendations, and the owner waived their own play of it. The plan
was measured with a trial merge on the branch, since undone.

**What the measuring found** ([What was measured](#what-was-measured)): the
merge is small and Co-Op already runs with the fork's features in the trial,
at two, three and four players. What needs care is where the fork takes more
than one player to mean a deathmatch. Three things were wrong or undecided
there:

- **Aim assist** (Aim Down Sights) can pick a teammate. Upstream's Auto-Aim
  skips them.
- **Achievements** have no rule for Co-Op, so they would count.
- **Your records:** a Co-Op win writes the save's best time. The plan said
  the fork's Headshots Only record too, which was wrong: that one counts solo
  runs only.

## What the stage does

- **Takes the commit:** Co-Op for two to four players in the solo missions,
  its pause watch and exit scenes, and the split-screen layouts.
- **Makes Co-Op pickable** in the multiplayer scenario list, where UPS-008
  greyed it.
- **Goes through the fork's features one by one** in Co-Op, and through the
  first-person hands, arms and HUD additions in every split.
- **Shows that one player's game is unchanged.**
- **Keeps every platform building.**

It publishes nothing. New modes, teams and mirrored arenas are UPS-010's.

## What was measured

On 2026-12-31, the branch at `1883b25a` against `c3b6d65f`.

**The commit** changes 24 files, with 2,593 lines added and 271 removed.
Three files are new: `menu_coopwatch.c` (the pause watch),
`game_viewlayout.c` (the splits) and `game_coopcinema.c` (the scenes). It
brings no settings page.

**Seven files conflict,** in 19 places:

| File | Places | What meets |
|---|---|---|
| `src/game/bondview2.c` | 10 | The fork's aim lock, lean, frame buffers, subtitles and timer beside upstream's Co-Op rules and its larger HUD. Both |
| `src/game/chraction.c` | 2 | The fork's 64-bit comparisons with upstream's new condition. Both |
| `src/game/sky.c` | 2 | The fork's ground fill (FORK-086) stays; upstream's removal of a diagnostic is taken |
| `port/src/port_pending.c` | 2 | The stand-ins for the splits and the watch go |
| `port/fast3d/gfx_pc.cpp` | 1 | The fork's icon stage and upstream's player windows. Both |
| `src/game/chrai.c` | 1 | A script's message: Co-Op's audience first, else the fork's held notice (FORK-008) |
| `src/game/objective_status.c` | 1 | The fork's objective card for one player, upstream's line to every player in Co-Op |

With those settled the 32-bit Windows game builds and links with no error and
no warning. At 64 bits only `bondview2.c` fails, in six casts on five lines;
the three new files compile clean.

**Co-Op in the trial,** in hidden runs, all ended as asked with no crash:

| Run | Seen |
|---|---|
| Dam with 2, Facility with 3, Silo with 4, Bunker 1 with 2, Archives with 4 | The opening for every player, then each player's own full view with hands, gun, ammunition, bars and the weapon strip |
| The pause watch at 2, 3 and 4 players | Players, Objectives and Inventory pages draw in the player's own view, and the others play on |
| Four players shot down in Archives | Each dies, waits at "Press Start" and comes back; the mission goes on |
| Dam with 2 and 4, Facility with 4, every heavy setting on | Enemy Boxes, Enemy X-Ray, the aim assist cone and the debug rows draw in each view |

The players stood still or ran by a script. Nobody finished a mission.

**Memory** is not a concern. In the three runs with the heaviest settings the
fullest frame pool was 30% used, and no pool passed 80%. The fullest was the
trigger hand's gun room, 35,936 of 45,008 bytes, which is a matter of the
weapon and not of Co-Op.

**Cost,** the same 30 seconds of Dam's start, standing still, hidden at
1280x720 on the laptop, one run each, 500 frames at the end:

| Players | A frame, median | Draw calls |
|---|---|---|
| 1 | 2.7 ms | 390 |
| 2 | 4.5 ms | 523 |
| 4 | 6.6 ms | 1,095 |

Four full views cost two and a half times one. That is the price of Co-Op,
not of the merge. One player's cost before and after the merge was not
compared yet; Task 5 does.

**The fork's features, by reading the code:**

| Feature | In Co-Op as merged |
|---|---|
| Hands, arms, wardrobes, Aim Down Sights, weapon strip, tracers, Enemy Boxes and X-Ray | Work in each view |
| Aim assist | **Takes a teammate holding a gun as a target** |
| Reinforcements | Work. The director runs in every living player's turn, so guards come for the whole team. It looks for a place out of that one player's sight, so a guard could appear in front of a teammate |
| Objective cards, held notices, mission mark | One player only; Co-Op shows upstream's plain lines to everyone |
| Mission clock, hit map, mission record, ending song | One player only |
| Headshots Only | One player only (the plan first said that a Co-Op win writes its record, which was wrong) |
| Suspend points | Refused with more than one player |
| Achievements | **No test for Co-Op**: the client reads player 1's game as if it were solo |
| Touch | The browser's touch controls ask for the solo watch. Whether they open and work Co-Op's watch is not known |

**The save.** Upstream records a Co-Op win as it does a solo one: it unlocks
the next mission, writes the best time and can unlock a target-time cheat. It
also notes how many players won, which the screen does not show. The fork's
mission record (FORK-098) is kept for solo runs, so the card behind a best
time would describe an older run than the time beside it.

## Decisions

1. **Achievements pause in Co-Op.** *Recommended.* Teammates who respawn make
   a mission easier than the original, which is the owner's rule of
   2026-12-23. The other choice is to let them count.
2. **A Co-Op win counts in the save as upstream has it:** missions, best
   times and cheats. *Recommended.* Friends then open the campaign together,
   and the code stays upstream's. The other choice is to count the mission as
   done and leave your best time and cheats alone, which would be a fork
   change to the save's rule.
3. **The fork's own records stay solo only.** *Recommended.* Headshots Only,
   Reinforcements and the mission record take no Co-Op run, and a best time
   set in Co-Op has no record card behind it.
4. **Aim assist never picks a teammate,** as upstream's Auto-Aim does not.
   *Recommended.* This changes nothing for one player.
5. **The fork's notices stay solo only for now:** objective cards, the
   mission mark, the mission clock, the hit map and suspend points.
   *Recommended.* Upstream has its own lines for Co-Op, laid out for its
   splits. The other choice is to bring the cards to Co-Op, as work of its
   own after the landing.
6. **Co-Op is offered on every platform,** the browser and Apple TV
   included. *Recommended.* Each player after the first needs a controller,
   as in multiplayer today. Touch must be able to open, use and close
   Co-Op's watch as player 1; if it cannot, that is mended here.

## Tasks

1. **The merge.** `c3b6d65f` with its seven conflicts, the six casts, and
   Co-Op pickable in the scenario list. The 32-bit game builds, and a Co-Op
   mission is started from the menu by pad, not by a harness switch.
2. **The fork's features in Co-Op.** Decisions 1 to 5, each with a test where
   it can be tested without the ROM. Then every fork setting that touches play
   or the HUD is looked at with two players, and what is odd is mended or
   written down. Reinforcements is watched for guards appearing in a
   teammate's view.
3. **Pictures in every split.** Two players, three with and without 3P Wide
   Top, and four: hands, arms and both-handed aiming, the weapon strip, text
   size (HUD Scale), subtitles, the three pause pages, a death and its
   return. The gallery review covers the single-player hands. Flag Tag's new
   score and the team colours are looked at in a match.
4. **A mission from end to end.** Two scripted players through an opening, an
   exit scene and the report, won, lost with lives set, and aborted. What the
   save holds after each is checked on copies. The pause watch is walked by
   pad, keyboard and mouse, and touch.
5. **One player is unchanged.** Every play case is compared with the game
   from before the merge, and each difference is traced to a line of the
   commit. The smoke benchmark and a profile are taken before and after,
   since every frame goes through the changed view code.
6. **64 bits and the other platforms.** The gate and its checks; the
   harnesses at both widths; the comparison across widths, with Co-Op cases
   added at two and four players; the pool stress with a Co-Op case; the
   mission smoke; the Mac, the Apple TV simulator, the browser, both Linux
   widths and the aarch64 container; CI on the branch, started by hand.
7. **The owner's play and the record.** The Windows x64 play folder made anew
   with a short list, then the stage's record, the inventory, the status row,
   FORK-148 and what is left for UPS-010.

## What was done

On the branch: the merge commit `8740d4dc`, and `61c7ebff` with a prototype
the browser's linker asked for, the touch audit and a pinned count, and
`f372f631` with the pool stress test's reviewed line.

**Task 1, the merge.** The seven conflicts and the six casts are settled, and
the 32-bit game builds with no warning. Co-Op can be picked in the scenario
list. A mission was started from the menus by pad, with no harness switch for
the start.

**Task 2, the fork's features.** Each was looked at in Co-Op:

| Feature | Now |
|---|---|
| Achievements | Pause in Co-Op, tried against a made-up server on the laptop with a mission started from the menus |
| Aim assist | Never picks a teammate, by test. It still locks on in multiplayer |
| Reinforcements | A place within 600 units of another living player is passed over. Forced at level 5 it sent 53, 57 and 62 guards to two, three and four players, with no crash |
| Weapon strip | Was laid out for a deathmatch's small view. It sits where it does for one player, in every split |
| Enemy Boxes, aim cone, both-handed aiming | Draw right with two players |
| Headshots Only | Counts solo runs only, and the difficulty page offers neither it nor your times in Co-Op |
| Touch | Player 1's pause watch had no arrows, Select or Back by touch. Now it has, and so has multiplayer's pause menu |

This corrects the plan: a Co-Op win never wrote the Headshots Only record.
The fork's count was solo only already.

**Task 3, pictures.** Two players, three with and without 3P Wide Top, and
four: hands, arms, strip, text and the watch draw in each view. A player's
death and return with "Died once" was seen, and mines. The hand
gallery's 146 cells are the same before and after. Its repeat check had to
be let off one view, which repeats with 58 pixels off by one step of 255; the
build from before the merge does the same.

**Task 4, a mission from end to end.** On copies, by script:

- **Won:** Dam on 00 Agent for two players ends with the report. The save
  holds the time and that two players won (`dam.00=22`, `dam.00.coop=2`). The
  fork writes no mission record, and the record card stays shut.
- **Lost:** in Archives with one life each, the report says KILLED IN ACTION.
- **Aborted** from the watch: ABORTED.
- **The watch** was walked by pad and, in Chrome, by touch: player 1 opens it,
  turns to Inventory, equips the Covert Modem, and closes it with Start and
  with B.

**Task 5, one player is unchanged.** The 38 play cases were run twice each on
the game before the merge and after it. All 100 streams that can be judged
are identical: state, pictures and sound. Dam, Facility and Jungle load the
same things late as before. The smoke benchmark, hidden on the laptop with
three runs a build, puts every average within the runs' own range, with the
same draw calls:

| Scene | Before, fps | After, fps | Draw calls |
|---|---|---|---|
| Cradle, a fight | 621 | 627 | 238 |
| Dam, a walk | 706 | 706 | 125 |
| Temple, four players | 465 | 463 | 155 |

Those are the default settings; with the matched ones the largest change is
3% in Temple, where the runs themselves range over 5%. A profile of each
build shows no function that grew by more than 0.04 ms a frame.

**Task 6, 64 bits and the other platforms.** The gate compiles 457, 579 and
532 files with 0 failed and its other checks pass. All 75 harnesses pass.
The two widths play all 38 cases the same, without pictures, with them and
with every setting on, and so they do two new cases, Co-Op with two and with
four players. The pair of builds on the system's own maths functions
differs only where that was recorded.

The pool stress plays every level a fourth way, with four Co-Op players. In
86 runs one pool passed the 75% mark: the trigger hand's gun room, 80%. It
holds one of two fixed models and nothing adds to it, so that is its ceiling
and it is allowed.

| Platform | Result |
|---|---|
| Windows x64 | Builds; all 20 missions load and run, hidden |
| Mac | Builds; 73 harnesses pass, 2 skipped by name; mission smoke 20 of 20 |
| Apple TV simulator | Builds, starts, no ROM in the app; mission smoke 19 of 20. Frigate drew 29 pictures where the check asks for 30, as in earlier stages |
| Browser | Builds; the pause check, seven audits in Chrome (one new, Co-Op's watch by touch) and 321 unit tests pass |
| Linux x86_64 | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux 32-bit | Builds and starts; the stage and menu sets pass, 61 of 61 |
| Linux aarch64 | The gate and its checks pass, with four harnesses; all 40 cases match the Mac's game |
| CI on the branch | Passes at `61c7ebff`: gate, link, harnesses and the Mac's tests |

**Task 7, the owner's play,** is waived. The owner wrote on 2026-12-31: "I
accept the plan; and furthermore, we can yolo commit the impl; I am ok not
testing that piece."

**Not checked:** how Co-Op feels with two people, and two real controllers at
once. Flag Tag's new score and the team colours were not looked at in a
match. On Co-Op's watch the keyboard was read from the code and the mouse was
not tried. A D-pad does not move in the split-screen pause menus, as on
`main`; the stick does. A teammate more than 600 units from where a guard
arrives can still see it arrive. That achievements count again in the next
solo mission rests on the unit test. The Linux packages were not rebuilt.

**Left for UPS-010:** the four greyed scenarios, You Only Live Twice, and the
multiplayer Cheats page.

## Verification

- **One player's game matches** the game from before the merge in every play
  case, but for differences named and explained.
- **Co-Op starts, plays and ends** at two, three and four players, and the
  save afterwards holds what decisions 2 and 3 say.
- **No teammate is ever an aim assist target,** by test.
- **Achievements pause** for a Co-Op mission and resume for the next solo
  one, tried against the made-up server on the laptop.
- **Every split** shows whole hands, arms and HUD, by picture.
- **The watch** opens, acts and closes with each input.
- **The settings, inventory, diagnostics and overlay checks** pass.
- **The owner plays** Co-Op on Windows x64 with a second controller, or with
  the keyboard and mouse as player 1 and a controller as player 2.

**What a session cannot check:** how Co-Op feels with two people, and two real
controllers at once.

## Stops

The builder stops and asks the owner when:

- one player's game changes in a way the commit's lines do not explain;
- a fork feature cannot work in Co-Op without changing it for one player;
- a saved setting, time or record would be lost;
- one player's frames cost more than the runs' own range;
- a sitting on the Mac, the Apple TV or the iPad turns out to be needed;
- any download is needed. None is expected.

## Estimate

Two working sessions, then the owner's play. It rests on the trial, which
built and ran the same evening, and on the checks of UPS-008, which are the
same. The unknowns are Task 4, since no mission has been finished in Co-Op
with the fork's code, and touch.

## For the landing

- For players: Co-Op, 3P Wide Top now working in a three-player split, Flag
  Tag's score shown as time held, and that achievements pause in Co-Op each
  get their `WHATS_NEW.md` line then.
