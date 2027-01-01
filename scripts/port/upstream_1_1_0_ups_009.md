# UPS-009: Upstream's Co-Op and split screen commit

The tenth milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `c3b6d65f`, "Co-Op and split screen", on the
`upstream-1.1.0` branch. It follows [UPS-008](upstream_1_1_0_ups_008.md).

**Status:** drafted on 2026-12-31, waiting for the owner. Nothing is merged.
The plan was measured with a trial merge on the branch, built and run on
32-bit Windows and since undone.

**What the measuring found** ([What was measured](#what-was-measured)): the
merge is small and Co-Op already runs with the fork's features in the trial,
at two, three and four players. What needs care is where the fork takes more
than one player to mean a deathmatch. Three things are wrong or
undecided there:

- **Aim assist** (Aim Down Sights) can pick a teammate. Upstream's Auto-Aim
  skips them.
- **Achievements** have no rule for Co-Op, so they would count.
- **Your records:** a Co-Op win writes the save's best time, and the fork's
  Headshots Only record too.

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
| Headshots Only | **Its record is written by a Co-Op win** |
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
