# The pool stress test

The game keeps most of what a frame needs in pools of a fixed size: props,
characters, room memory, sound commands and so on. Rare sized them for the
original game. A setting that adds guards, effects or drawing can fill one,
and some fail without a word: a full command buffer was behind a crash
players met (FORK-146).

[`pool_stress.py`](pool_stress.py) plays every level with everything turned
up and ranks the pools by how near each came to full.

```sh
python scripts/port/pool_stress.py                     # everything
python scripts/port/pool_stress.py archives streets    # those levels
python scripts/port/pool_stress.py --exe build_win64/IronSights.exe --out build_win/pool-stress-64
```

It needs the ROM (`GE_ROM`, or `baserom.u.z64` in the checkout), so CI runs
only [its tests](test_pool_stress.py). Runs are hidden and silent, four at
once, each in its own folder, and it waits for a game already running to
close. The report goes to `build_win/pool-stress/report.md`, with the logs of
failed runs beside it (`--keep` for all of them).

## What is played

A level is played four ways, an arena three, with four players:

- **tour**: Bond visits every room, which loads and draws the whole level.
- **fight**: he stands and fires for 90 seconds, so the guards come to him.
- **bodies**: a fight with 500 dead bodies kept and the grenade launcher in
  hand, whose arc is drawn. Kept bodies make some pools larger, so the others
  keep none.
- **coop**: four players fight the mission together in Co-Op, each with a
  whole frame of it drawn in their quarter of the window (FORK-148).
- **versus**: four players wander and fire for 90 seconds, with their names
  overhead, as in the two below.
- **flags**: the same as Capture the Flag by four teams in the mirrored
  arena, with Highlight Teams on (FORK-148).
- **hill**: the same as King of the Hill, which recolours the hill's room.

The settings are the script's `STRESS` list: 10x Reinforcements, Enemy X-Ray
and boxes, explosive rounds for everyone, unlimited explosions, and the extra
effects and HUD lines.

[`pool_stress_settings.txt`](pool_stress_settings.txt) decides, for every
setting this fork adds, whether it belongs there, and why.
[`pool_stress_settings.py`](pool_stress_settings.py), run by the pre-commit
hook and CI, fails when a new setting has no line, when a line names a setting
that is gone, and when the list and `STRESS` differ. Being on the list does
not prove a setting is drawn: some need another setting or a certain weapon.
Look at a picture from a run (`--keep --env GE_SHOT=1500` leaves
`shot_01500.bmp` and later ones in each run's folder).

## What fails

- A pool past 75% of its size.
- A pool that turned a request away. The game goes on, with something missing.
- One drawn thing that wrote more than the room kept for it.
- The game stopping, crashing, or not ending by itself.

The command and vertex buffers grow, so they are judged by how many of the 15
blocks each may add were used, not by their size.

## When a pool fails

Prefer a pool that grows, as the frame buffers do (`port/src/port_dyn.c`), or
a size worked out from the settings, as the character and prop pools' are, to
a larger fixed number. When a pool is meant to be nearly full, give it a line
in [pool_stress_reviewed.txt](pool_stress_reviewed.txt) with the share it may
reach and why that is safe.

A new pool joins the report by calling `portPoolUse(name, used, size)`
([port_pools.h](../../port/include/port_pools.h)), and `portPoolExhausted`
where it refuses a request.

## Limits

The test finds what these runs reach. It does not play whole missions, use
every weapon, or replace the checks inside the game.
