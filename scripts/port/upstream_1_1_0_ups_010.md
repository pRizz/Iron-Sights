# UPS-010: Upstream's Multiplayer commit

The eleventh milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `3263c03d`, "Multiplayer: new modes, teams, mirrored
arenas", on the `upstream-1.1.0` branch. It follows
[UPS-009](upstream_1_1_0_ups_009.md).

**Status:** accepted in advance (2027-01-01): the owner asked for the plan
and its work in one go. Its recommendations are what is carried out. The plan
was measured on the branch with the merge made and not yet committed.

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
