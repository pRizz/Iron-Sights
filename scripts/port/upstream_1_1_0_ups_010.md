# UPS-010: Upstream's Multiplayer commit

The eleventh milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `3263c03d`, "Multiplayer: new modes, teams, mirrored
arenas", on the `upstream-1.1.0` branch. It follows
[UPS-009](upstream_1_1_0_ups_009.md).

**Status:** done on the branch (2027-01-01), with the owner's play offered.
It was accepted in advance: the owner asked for the plan and its work in one
go, and its recommendations are what was carried out. The plan was measured
on the branch with the merge made and not yet committed.

**What the measuring found** ([What was measured](#what-was-measured)): the
merge is small and every new mode already runs. Five things need the fork's
care:

- **Mirrored arenas at 64 bits.** Undoing a mirrored level wrote through
  tables that a 64-bit build has already given back.
- **Seven saved cheat switches** are replaced by a page whose switches last
  until the game is closed.
- **You Only Live Twice** is a saved set-up now, not a scenario.
- **Swop 'n' Pop** trades bodies between players, and two of the fork's
  timers stay with the seat.
- **The carried flag** is held as a hunting knife, and the fork's weapon
  strip would call it one.

## What the stage does

- **Takes the commit:** King of the Hill, Pad Intentions, Capture the Flag
  and Swop 'n' Pop, up to four teams, mirrored arenas, the Random Arenas,
  Music and Cheats pages, the head picker and names above players.
- **Removes the last stand-ins** for later features (`port_pending.c`) and
  the last carried menu code (`ups_menus_mpsetup.c`).
- **Goes through the fork's features in the new modes.**
- **Shows that one player's game is unchanged.**
- **Keeps every platform building.**

It publishes nothing. The release commit and the landing are UPS-011's.

## What was measured

On 2027-01-01, the branch at `ef52f87c` against `3263c03d`.

**The commit** changes 33 files, with 8,169 lines added and 642 removed.
Eight files of code are new. The largest are `menu_mpsetup.c` (the set-up
pages) and `game_modes.c` (the modes).

**Five files conflict:**

| File | What meets |
|---|---|
| `port/src/port_mpsettings.c`, `port/src/port_wsets.c` | The stand-in list the branch carried, and upstream's own. Upstream's |
| `port/src/port_options.c` | The fork's crash report and update rows beside the new cheat rows. Both; the list of settings with no code behind them goes |
| `src/game/bg.c` | The fork's 64-bit display lists and the mirror. Both |
| `port/src/port_pending.c` | Deleted, as upstream did |

With those settled, the 32-bit Windows game builds with no error and no
warning. At 64 bits one file failed, for a function used without its
prototype.

**The new modes,** in hidden runs of 40 seconds with every player driven by a
script, all ended as asked with no crash:

| Run | Seen |
|---|---|
| Swop 'n' Pop, Temple, 4 players | Seven swaps; each view goes on in its new body |
| King of the Hill, Complex, 3 players | The hill's room in its colour and its square on the radar |
| Pad Intentions, Facility, 2 players | Six pads on the radar; one taken |
| Capture the Flag, Temple, 4 players in 2 teams | The flag in the carrier's hand in the team's colour, its mark, both bases |
| Four teams, Stack, 4 players | Four colours on the radar, with two cheats on |
| Facility mirrored and plain | The level check counts the same in both: 2,599 floor tiles, 5,748 links, no pad off the floor |

**Mirrored arenas at 64 bits.** A mirror turns a level's tables round in
place, and the next load turns them back. A 64-bit build makes the room and
portal tables anew in the stage's memory at each load, so by then the old ones
are gone, and turning them back would write into whatever is there. Only the
portals' corners are still the level file's own. The room drawing lists are
also eight bytes a word there, not four.

**The Cheats page.** Its switches belong to the sitting, as the original
game's solo cheats do: never saved, and applied only in a game with two or
more players. They replace seven saved rows: Invisibility, DK Mode, Tiny
Players, Paintball, No Radar, Turbo Mode and Unlimited Ammo. Nothing reads
those any more.

**The fork's features, by reading the code:**

| Feature | In the new modes as merged |
|---|---|
| Weapon strip, quick switches, both-handed aiming | A flag's carrier cannot change weapon by any of them: all go through the one function upstream locks |
| The strip's name and picture | **Calls the flag a hunting knife** |
| Damage Cooldown, Ammo Pickups | Count by seat. In Swop 'n' Pop **a body loses its protection** and its owed part of a round at a swap |
| Aim assist | Skips teammates by upstream's own test, which now knows four teams. To be checked |
| Achievements | See decision 3 |
| Touch | The new pages are new to the browser's touch controls |

## Decisions

Each is the recommendation, taken as accepted.

1. **Upstream's Cheats page replaces the seven saved switches.** A switch a
   player had left on is off after the update, which the landing's list of
   changes says. The other choice was to keep saving them, against upstream's
   page and the original's custom.
2. **The Cheats page has no reset row of its own in the fork's list.**
   Closing the game clears it. The reset check learns that a setting kept for
   the sitting is no part of a reset.
3. **The Cheats page does not pause achievements.** It acts only with two or
   more players, so it cannot reach a solo mission, and Co-Op, which plays
   the missions, pauses them already.
4. **You Only Live Twice is a built-in set-up,** found under Load Settings.
   A player's saved set-up that used the old scenario is read as Normal with
   two lives, as upstream reads it.
5. **A swap takes the fork's timers with the body,** as it takes the
   original's.
6. **The carried flag is called Flag** in the weapon strip.

## Tasks

1. **The merge.** `3263c03d` with its five conflicts, the mirror at 64 bits,
   the prototype, and the lists of reviewed places brought up to date. The
   32-bit and 64-bit games build.
2. **The fork's features in the modes.** Decisions 2, 5 and 6, each with a
   test where it can be tested without the ROM. Aim assist is checked with
   four teams.
3. **Matches and pictures.** Each mode at two to four players; the flag
   taken, struck with, brought home and dropped; the two added arenas, Statue
   and Cradle; a mirrored arena played, then a plain one after it, at both
   widths; names above players.
4. **The pages.** The set-up, Random Arenas, Music, Cheats and head pages by
   pad, keyboard, mouse and touch. An old settings file and an old saved
   set-up are loaded, and what was saved is read back.
5. **One player is unchanged.** Every play case is compared with the game
   from before the merge, and the smoke benchmark is taken before and after.
6. **64 bits and the other platforms.** The gate and its checks; the
   harnesses; the comparison across widths; the pool stress with the new
   modes; the Mac, the Apple TV simulator, the browser, Linux and the aarch64
   container; CI on the branch, started by hand.
7. **The record.** This file, the inventory, the status row, FORK-148 and
   what is left for UPS-011. The owner's play is offered.

## What was done

On the branch: the merge commit `c6c27a6f`; `687ea8d4`, the new modes in the
width comparison and the pool stress test; `95b25658`, a declaration the
link check refused and a test's stand-ins; `ce855130`, the touch audit;
`f572e2af`, the stress test's figures; and `1f25b6fd`, four lines for the
comparison of the system's maths.

**Task 1, the merge.** The five conflicts are settled as the plan's table
says. Both Windows games build, the 32-bit one with no warning. Undoing a
mirrored level at 64 bits touches only the level file's own portal corners,
and the room drawing lists are turned by their own word size. `port_pending.c`
and `ups_menus_mpsetup.c`, the last stand-ins and the last carried menu code,
are gone.

**Task 2, the fork's features.**

| Feature | Now |
|---|---|
| The carried flag | The strip calls it Flag (FORK-009) |
| Damage Cooldown, Ammo Pickups | Follow the body at a swap, by test (FORK-044, FORK-143) |
| The seven old cheat switches | Gone. An old settings file with them on starts as usual, and they do nothing |
| You Only Live Twice | An old saved set-up with it loads as Normal with two lives |
| Reset Settings | Leaves the Cheats page alone; closing the game clears it (FORK-103) |
| Achievements | Not paused by the Cheats page, which acts only with two or more players (FORK-136) |
| Aim assist | Follows Auto-Aim's own choice of targets in a team match, four teams included |

That last row corrects the plan: outside Co-Op the original's Auto-Aim does
not skip teammates, and neither does the fork's aim assist. Both stay so.

**Task 3, matches.** In hidden runs with every player driven by a script:

- **Every mode** was played at two, three and four players over ten arenas,
  five of them mirrored, in the 32-bit game. The 64-bit one played the same,
  two of them only in the comparison below. None crashed.
- **The flag** was taken, struck with, aimed with, dropped at a death, sent
  home after about five seconds on the floor, captured and scored.
- **Statue and Cradle** play with four players.
- **Mirrors:** Facility and Dam were loaded in turn, mirrored, twice in one
  sitting at both widths, so each mirror was undone and made again. The level
  check counts the same each time, and the same as in the plain level.
- **Names above players** draw with four players.

**Task 4, the pages.** Random Arenas, Music, Cheats and the head row were
worked by pad and, in Chrome, by touch. The mouse moves the same cursor. What
Random Arenas leaves out is saved and read back, and with every arena out
Random picks from all of them. A Capture the Flag set-up with four teams was
saved and loaded.

**Task 5, one player is unchanged, but for a fault put right.** The 38 play
cases were run twice each on the game before the merge and after it. State
and sound are identical in all of them. The pictures differed in all of them,
by one thing: the tint of objects. Upstream's Core commit came with a stand-in
that gave every object a black tint in place of its room's, and the branch had
drawn them so since UPS-002. Upstream's own function, which this commit
brings, passes the room's tint on. With the old stand-in corrected to do the
same, all 100 streams that can be judged are identical: state, pictures and
sound. The published game never had the fault.

Dam, Facility and Jungle load the same things late as before.

The smoke benchmark, hidden on the laptop with three runs a build, puts every
average within the runs' own range, with the same draw calls:

| Scene | Before, fps | After, fps | Draw calls |
|---|---|---|---|
| Cradle, a fight | 627 | 605 | 238 |
| Dam, a walk | 716 | 712 | 125 |
| Temple, four players | 480 | 480 | 155 |

Those are the default settings. Two figures came near the range: Cradle here,
and Temple at 7% slower with the matched ones. Both were run again with the
builds in the opposite order, five and six times: Cradle 623 before and 625
after, Temple 1,081 and 1,077. In the profiles of those two scenes no
function of the game grew by more than 0.03 ms a frame.

The hand gallery's 146 cells are the same before and after, with its repeat
check let off one view as in UPS-009. The new modes make no shader during
play that a plain match does not.

**Task 6, 64 bits and the other platforms.** The gate compiles 463, 585 and
538 files with 0 failed and its other checks pass. All 75 harnesses pass.
The two widths play all 44 cases the same, without pictures, with them and
with every setting on. The pair of builds on the system's own maths functions
differs only where that was recorded, with four lines added for the two Co-Op
cases, which that pair had not played before.

The comparison gained four cases, one for each mode. Capture the Flag did not
repeat itself at first: a match draws its flags' bases by the host's clock, so
the case names them.

The pool stress plays each of the six multiplayer arenas three ways, two of
them new. In 98 runs no pool passed its limit, and the new ways are the
fullest in none. Jungle in Co-Op first ran into the run's time limit, with the
laptop busy; alone it ends in
three minutes and passes.

| Platform | Result |
|---|---|
| Windows x64 | Builds; all 20 missions load and run, hidden |
| Mac | Builds; 73 harnesses pass, 2 skipped by name; mission smoke 20 of 20 |
| Apple TV simulator | Builds, starts, no ROM in the app; mission smoke 19 of 20. Frigate drew 29 pictures where the check asks for 30, as in earlier stages |
| Browser | Builds; the pause check, eight audits in Chrome (one new, the set-up pages by touch) and 320 unit tests pass |
| Linux x86_64 | Builds and starts; all 61 play cases pass (missions and menus) |
| Linux 32-bit | Builds and starts; all 54 mission cases and 7 menu cases pass |
| Linux aarch64 | The gate and its checks pass; all 44 cases match the Mac's game |
| CI on the branch | Passes at `f572e2af`: gate, link, harnesses and the Mac's tests |

**After the record, `main` was merged in** (`9935751a`). It brought the slow
steps of the freeze watchdog, the longer list of props near a place and the
fix to dead bodies' blood. The first two met upstream's own changes: the
watchdog sits in `crash_handlers.c` on the branch, and upstream's check of the
list's end stays beside the longer list. Both Windows games build, their crash
report tests pass, and the gate and CI pass. All 44 cases play as they did
before that merge, at both widths. The pool stress was run again; FORK-146 on
the branch has its figures. The Mac, Apple TV and browser games were not built
again after it, beyond CI's Mac tests.

**Full matches by script, after the record** (2027-01-01). The
owner asked for the step that was their play, and a session did what it can:
eight matches of five minutes on a copy of the x64 play folder (`0f08d772`)
with the owner's settings, hidden, every player driven by the harness, from
the start to the score screen and on into a second match.

| Match | Players | Arena |
|---|---|---|
| King of the Hill | 4 | Complex |
| King of the Hill, two teams | 4 | Statue, mirrored |
| Pad Intentions | 2 | Temple, mirrored |
| Pad Intentions, three teams | 3 | Archives |
| Capture the Flag, two teams | 2 | Facility |
| Capture the Flag, four teams | 4 | Cradle |
| Swop 'n' Pop | 4 | Stack |
| Normal, with a switch of the Cheats page | 2 | Library, mirrored |

None crashed, and each ended on time with its scores. Hills and pads gave
points, a flag was taken and carried in both Capture the Flag matches, and
bodies were swapped 16 times. The pictures show the teams' colours on
radar, flag and hill, the names above players and the score screens as they
should be. The harness steers badly: most players stood against walls for
much of a match, and no flag was captured in these. One fault was found and
mended on the branch (`9b4f7c33`): Statue stalled once for 85 ms on three
shaders that the shipped list lacked (FORK-057).

**Not checked:** how the modes feel with people, and two or more real
controllers at once. The Linux packages were not rebuilt.

**Left for UPS-011:** upstream's release commit, the baseline, the version the
fork shows, and the landing.

## For the landing

Each gets its `WHATS_NEW.md` line then: the four new modes, up to four teams,
mirrored arenas, Statue and Cradle as arenas, Random Arenas, the Music page,
the head picker, names above players, the Cheats page whose switches last
until the game is closed (which replaces seven saved ones), and You Only Live
Twice as a saved set-up.
