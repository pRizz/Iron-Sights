# FORK-081 — Reinforcements: more clones and a reinforcement director

**Status:** Clones and the difficulty-page row implemented on 2026-11-14 at
the owner's request; after their first play-test the owner asked for the
reinforcement director, added on 2026-11-15 together with a spawn clearance
check. Built in a separate CMake directory (another session was rebuilding
the main executable at the time) and copied into the main
`build_win/IronSights.exe` for the owner's play-test. The owner approved the
director build on 2026-11-15 and asked for it to be committed and pushed to
`main`, which was done the same day. Linux, Steam Deck and browser builds not
run locally. On 2026-12-03, at the owner's request, the **More** level was
removed and **Relentless 2x**, **5x** and **10x** were added, with the
director's pad spots, the larger hit entry pool and the shared text size of
the difficulty page's line described below; built in this worktree's own
`build_win` and soaked in isolated copies of the 32-bit Windows executable.
Those levels have not been played by the owner, and no 64-bit, Linux or
browser build of them has been run.

Inherited behaviour: Rare's only general reinforcement is the clone. A guard
running the standard guard AI (`chraidata.c` `m_StandardGuard`) that hears Bond
before Bond has seen it jumps to `m_TryCloneSendOrRunToBond`: if its single
clone (chrnum + 10000) does not exist, `chr_try_spawning_clone` makes a copy of
it beside it, which runs to Bond while the original holds its post. Only guards
whose setup sets the clone flag (`GUARD_SETUP_FLAG_CHR_CLONE`) can do it: 7 in
Archives, 10 in Runway, 4 in Surface 1, 14 in Bunker 1 and 9 in Bunker 2, none
anywhere else. Every spawn (`chrSpawnAtCoord`) needs 3 free character slots, and
the pool (`alloc_init_GUARDdata_entries`) holds the level's placed guards plus 10,
with 30 spare plain and 10 spare animated model slots (`initunk_005520.c`). On
PC, running out of character slots stops the game with "Character pool
exhausted". Level scripts time their own reinforcements (`chr_try_spawning_at_pad`,
about 330 calls in 17 setups) with local timers and fixed guard IDs; this entry
leaves them alone.

**Reinforcements** (`[display] reinforcements`, default 0 = Original) sets how
many guards the level sends:

- **Original** (0): Rare's rule, unchanged. Every hook below is a no-op.
- **Relentless** (2): any placed guard with a soldier's body (Jungle Commando,
  St Petersburg Guard, Russian Soldier and Infantry, Janus Special Forces and
  Marine, Russian Commandant, both Siberian guards and Special Forces, Naval
  Officer, Helicopter Pilot, Arctic Commando, both Moonraker Elite) may clone,
  as may Rare's flagged guards. Named characters, Bond's outfits, civilians,
  scientists, invincible characters, clones and guards spawned by scripts never
  do. Each keeps up to 3 living clones, the next at most every 4 seconds while
  it still hears gunfire, and a guard Bond has already seen may call one more
  while it is off screen (`PROPFLAG_ONSCREEN` clear), so the clone never pops
  into view. The level gets 24 more character slots, 24 more animated and 72
  more plain model slots, room in the run-time gun, hat and prop pools for
  each added guard's gear (below), and the director below sends one guard
  every 10 seconds while fewer than 8 of its own are alive.
- **Relentless 2x**, **5x** and **10x** (3, 4, 5): Relentless's clone rules
  with the director's rate, its cap and the added slots multiplied
  (`portReinforcementsMultiple`):

  | Level | Stored | Director sends one every | Its guards alive at most | Added character slots |
  | --- | --- | --- | --- | --- |
  | Relentless | 2 | 10 s | 8 | 24 |
  | Relentless 2x | 3 | 5 s | 16 | 48 |
  | Relentless 5x | 4 | 2 s | 40 | 120 |
  | Relentless 10x | 5 | 1 s | 80 | 240 |

  Animated model slots grow by the same count and plain ones by three times
  it (twice before 2026-12-11), with the gear pools below. The
  per-slot side tables hold 512 (`PORT_REINFORCEMENTS_MAX_SLOTS`, 256 before).
  Since 2026-12-04 they hold 5,544: 512 (`PORT_REINFORCEMENTS_OWN_SLOTS`) and
  a slot for every body Visual Dead Bodies Kept (FORK-114) can keep, since a
  spawn takes the lowest free slot and the living are then in the high ones.

**More was removed (2026-12-03).** The first two levels were More (stored 1: 2
clones a guard 8 seconds apart, 12 slots, a director guard every 20 seconds up
to 4) and Relentless. The owner asked for the list to read Original,
Relentless, Relentless 2x, 5x, 10x, with Relentless keeping its behaviour. The
stored numbers did not move, so a `midas.ini` or a mission record written
before means what it did: a stored 1 now reads as Relentless
(`portReinforcementsClamp`; the options list holds the values 0, 2, 3, 4, 5),
values above 5 read as Relentless 10x, and a mission record made at More still
names More on its card (`portReinforcementsRecordName`, FORK-098).

**Guns and hats for every added guard (2026-12-11).** The owner found that
past a certain number of guards, at Relentless 10x and perhaps the other
levels, guards spawned without guns. A guard the level places carries guns
and a hat from the setup file, but a clone (`TRYCloningChr` in `chrai.c`)
or a director guard (`giveGear`) gets them from `chrGiveWeapon` and
`hatCreateForChr`. Those take a record from Rare's run-time pools
(`weaponCreate` and `hatCreate` in `propobj.c`): 30 gun records
(`MAX_WEAPON_SLOTS`) and 10 hat records, sized for Rare's few clones. A
record can be reused only once its gun or hat lies on the floor, never while
a living guard holds it, so once 30 armed spawns were alive `weaponCreate`
returned nothing and every later guard came unarmed (and, past the hat
records, bareheaded), until guards died and dropped their guns. Each spawn
also takes props for itself, its guns and its hat from Rare's 600, and plain
model slots, which held two guns a slot but no hat.

Each slot a level adds now brings its guard's share of every pool its gear
comes from ([port_reinforcements_pools.h](../port/include/port_reinforcements_pools.h)):

| Pool | Original | Relentless | 10x |
| --- | --- | --- | --- |
| Run-time gun records (`MAX_WEAPON_SLOTS`), 2 a slot | 30 | 78 | 510 |
| Run-time hat records (`MAX_HAT_SLOTS`), 1 a slot | 10 | + 24 | + 240 |
| Props in the free list, 4 a slot (the guard, two guns, a hat) | 600 | + 96 | + 960 |
| Plain model slots, 3 a slot (two guns, a hat) | 30 spare | + 72 | + 720 |

The arrays are static and built for 10x, as FORK-114's are for its largest
level: `g_WeaponSlots` (30 to 510 records), and `g_HatSlots`, `g_Props`
and `g_OnScreenPropList` 240, 960 and 960 records longer than FORK-114 left
them. A stage searches only its own share of the records
(`portReinforcementsWeaponSlots`, `portReinforcementsHatSlots`, latched with
the level), so a mission at Original has exactly Rare's pools.
`init_load_objpos_table` threads the prop free list before the level is
read, so `portReinforcementsBeginStage` pushes the stage's added props (the
records after FORK-114's share) onto it; it runs once a stage load, before
the setup takes any. In the 32-bit link map the arrays grow by about 146 KB
of zero-initialised data (gun records 64 KB, props 49 KB, hat records 30 KB,
the on-screen list 4 KB), at every level including Original.
`port_dead_bodies_game.c`'s size checks include the new share.

`GE_REINFORCEMENTS_LOG=1` now also names the gear pools at stage start,
prints `director guard refused:` with the gun or hat a director guard did
not get, and adds to the 5-second status line the living characters without
a gun (the level's own unarmed characters among them) and a `pools:` line
(gun and hat records in use, props free).

Checks: `test_reinforcements.c` covers the pools at each level (Rare's 30 at
Original, the 10x arrays' sizes, two guns a director guard within the gun
records); `test_ads.sh` passed at 32 and 64 bits, as did the 64-bit gate
(three trees, `narrowing`, `unprototyped`, pointer types), the cast and
overlay checks and Bright Builds; the hand gallery regenerated with no
changed image cell. Dam's tunnel at 10x
(isolated, silent copies of the 32-bit Windows executable,
`GE_SPAWNXYZ=8194,-633,-1282`, `GE_CHEATS=invuln,guns`,
`GE_REINFORCEMENTS_FORCE=1`, `GE_REINFORCEMENTS_EVERY=30`, 4,800 frames, Bond
not firing): before the change the gun records were 30 of 30 in use by tick
2100, 35 director guards were refused a right gun and 29 of 106 living
characters had none; after it, 76 guards were sent, none was refused, none
of 106 was unarmed, 70 of 510 gun records were in use and 1,418 of 1,557
props free. Original on the same build logged 30 gun records and nothing
added. Surface at 10x with Bond firing (`GE_AUTOFIRE=300`, 9,000 frames)
held 80 of 80 with 81 sent, none refused and none unarmed. Facility and
Archives at 10x (4,200 frames) sent 66 and 65 guards wearing hats, none
refused, with 60 and 59 run-time hat records in use (Rare's pool held 10);
the status line's unarmed count stayed at the levels' own unarmed
characters (14 on Facility, 2 on Archives) from the first tick. The run
folders were deleted. Not checked: play by the
owner, clones at the cap (their gear takes the same records), and a 64-bit,
Linux, macOS or browser build.

**Bosses (FORK-119, 2026-12-05).** At 2x, 5x and 10x Jaws, Xenia, Baron
Samedi and Cradle's Trevelyan get the level's multiple of their health and
armour, with no setting of their own. Named characters still never clone.

**Best times of each level (FORK-115, 2026-12-05).** Relentless and its three
multiples each keep their own best times, shown in the difficulty page's two
columns while this row is at that level. More has none: it was easier than
Relentless, so a record made at More is not counted as a Relentless one.

**The director (every level above Original).** Clones need a guard that hears Bond
before Bond sees it, which open levels rarely give, so the director sends guards
of its own (`port_reinforcements_director.c`, called once a frame from `lv.c`
after `propsTick`). Bond counts as noticed while any guard saw him within Rare's
10-second memory (`chrSawTargetRecently`) or the alarm is on; the director keeps
sending for 20 seconds after. It sends one guard at its level's interval while
fewer than its level's cap of its own are alive (the table above), searching at
most once a second. The guard starts at a waypoint pad (so it is on Rare's
navigation network) 600 to 6000 units from Bond across the floor and within 400
up or down, with a `waypointFindRoute` route of 2 to 14 steps to the waypoint
nearest Bond; of up to ten shuffled candidates with a free spot the shortest
route wins.

**Pad spots (2026-12-03).** Until then a guard could start only on the pad
itself, and one guard standing or lying within 60 units closed the pad. That
set how many the director could hold however high its cap: a prototype with
the cap at 80 stalled at 16 alive on Surface (7 pads in range), 24 in Dam's
tunnel (15 pads), 33 at Dam's start (59 pads) and 66 on Runway (40 pads). A
pad now offers 21 spots (`portDirectorSpotOffset`): the pad, 8 around it at 70
units and 12 at 140. A spot is taken only if a guard can walk to it from the
pad in a straight line (`stanTestLineUnobstructed` against objects, doors and
path blockers), a 20-unit guard fits there (`stanTestVolume`), it is off
screen (`chrIsPosOffScreen`: its room not drawn, or out of view), no living
character is within 60 units and no fallen one within 30
(`portReinforcementsDirectorSpotClear`; Bond not within 300). The guard walks
from its spot as it would from the pad. It wears the body, guns (doubles kept)
and hat of the nearest placed
soldier, copied while that soldier is alive and remembered after it falls, gets
Rare's clone AI (`GAILIST_STANDARD_CLONE`: run to Bond, then act as a standard
guard), never clones, and drops its gun when killed like any guard. Objectives
are untouched; the debrief counts its kills like any other.

**Spawn clearance.** Rare's `chrAdjustPosForSpawn` tests a 20-unit circle against
characters that are standing (dying and dead ones are not obstacles), so a spawn
can land touching another guard or inside a falling one. Every spawn this entry
adds, clone or director guard, now also needs no character, living or fallen,
within 60 units across the floor (and 200 up or down), and a director guard no
Bond within 300 (`portReinforcementsSpawnClear`, hooked into `chrSpawnAtCoord`).
Since 2026-12-03 a director guard needs only 30 units from a fallen character
(`portSpawnClearanceFrom`), so a pad where guards have died is not closed until
the bodies fade; clones keep 60 from the fallen. Rare's own spawns, and every
spawn at Original, skip it. A body that Visual Dead Bodies Kept (FORK-114)
keeps is no longer a character and closes no spot (`spotClear` skips it,
2026-12-04).

**Hit entry pool (2026-12-03).** A character on screen takes one
`ModelHitEntry` for each drawn part of its body, hat and held guns
(`sub_GAME_7F06B120`); the list is both what `drawjointlist` draws and what a
shot is tested against. Rare's pool holds 600, and a Dam guard was measured at
19 entries (623 in use with 33 guards on screen, 693 with 37), so 31 guards on
screen use it up. The next character drawn gets no list: it is not drawn, and
`chrTestHit` read through the null list. The first Relentless 10x soak at
Dam's start stopped there with an access violation in `sub_GAME_7F06C010`,
115 characters alive and about 43 flagged on screen. The pool is now 600 plus
24 for each of the 240 characters the heaviest level adds, 6,360 entries
([port_model_hit_pool.h](../port/include/port_model_hit_pool.h); 127 KB of static
memory in a 32-bit build, up from 12 KB; since 2026-12-04, 30,360 entries
and 607 KB, with 24 more for each of the 1000 kept bodies FORK-114 may draw
in a frame), at every level including Original,
and `sub_GAME_7F06C010` returns no hit for a character without a list instead
of reading it. This is a stock limit: the earlier Relentless (up to 70
characters on Dam) could reach it too, with more than 31 on screen.

A clone Rare would not have made (any clone above Original except a
flagged, unseen guard's first), and every director guard, only spawns while 10
character slots stay free, the margin Rare's pool always had, so scripted
reinforcements keep their room and the pool-exhausted stop cannot be reached by
these spawns. Rare's own spawns keep
the 3-slot test, now inside a bigger pool. A guard at its limit or cooldown holds
its post as Rare's clone guards do; a seen guard falls back to Rare's run at
Bond. The level is read when a stage loads (the pools are sized then), so a
change applies from the next mission start. Multiplayer (no placed guards) and
demo playback (`get_is_ramrom_flag`) keep Original.

**Where it is set:** each mission's difficulty page shows a **Reinforcements:**
row under the best times (right of the cheat footer, at y 295, just short of a
difficulty pitch below the 007 row; FORK-083 moved it up from 300 and put its
Headshots Only row at the line's left end). Since FORK-083 the value prints
after the black label in the dossier's emphasis red (`0xA00000FF`) when it is
above Original, and black at Original. Pointing at it highlights it with the
difficulty rows' box; the
page's confirm press steps to the next level and wraps, Original after
Relentless 10x (A, Start or Z on a
pad, Enter, a mouse click, a browser tap), with the options' click sound.
**Reinforcements: Relentless 10x** at full size ran about 20 menu units into
**Headshots Only: ON**, so since 2026-12-03 the two rows of that line share
one text size ([port_mission_options_line.h](../port/include/port_mission_options_line.h)):
the largest at which each row's widest text (**Headshots Only: OFF** and
**Reinforcements: Relentless 10x**), their highlight boxes and an 8-unit gap
fit between x 55 and 370, and never above full size. It is measured in the
current text style, about 0.9 in the default one, and does not change as a
setting is stepped; each row's hit area and box follow its text at that size.
It
calls the options table's `portOptStep`, so it saves `midas.ini` like any row.
Every supported input reaches it: browser touch sends cursor motion and A, which
is all it needs, so it has no native touch context. It was also the only row of a
new **Iron Sights > Enemies** subsection (FORK-083 added Headshots
Only and Headshots Melee after it), in both the Options folder
and the watch, between Combat Feedback and HUD Additions (no existing
subsection fits a setting about the guards). `GE_MENU=zguards` opens the folder
page.

**Shared hooks in upstream files** (all `#ifndef TARGET_N64`):
`initguards.c` adds the stage's slots; `chrai.h` sizes the gun, hat and prop
arrays and searches the stage's share (`chrprop.c` and `initobjects.c` use
the arrays' full lengths); `initunk_005520.c` and `model.c` grow the
spare model slots and make the level-reset searches skip them; `chraction.c`
marks placed guards at setup, swaps `chrSpawnAtCoord`'s free-slot test and lets
`chrSpawnAtChr` clone a seen, off-screen guard during a Relentless clone, and
adds the clearance test to `chrSpawnAtCoord`; `lv.c` runs the director each
frame after `propsTick`;
`chr.c` clears a slot's record when it is freed; `chrai.c` hooks
`IFChrDoesNotExist(CHR_CLONE)` and `IFIveNotBeenSeen`, both only inside Rare's
clone list, and `TRYCloningChr` (eligibility and bookkeeping around the
spawn); `front.c` adds the Enemies page and the difficulty-page row;
`objecthandler.c` and `initunk_005450.c` take the hit entry pool's size from
`port_model_hit_pool.h`, and `sub_GAME_7F06C010` in `objecthandler.c` has the
null-list return.

**Sources:** rules in [port_reinforcements.h](../port/include/port_reinforcements.h),
the gear pools' sizes in [port_reinforcements_pools.h](../port/include/port_reinforcements_pools.h),
setting in [port_reinforcements.c](../port/src/port_reinforcements.c), game hooks
and the per-slot side table in
[port_reinforcements_game.c](../port/src/port_reinforcements_game.c), the
difficulty-page row in [port_reinforcements_menu.c](../port/src/port_reinforcements_menu.c),
the director in [port_reinforcements_director.c](../port/src/port_reinforcements_director.c)
with its rules in [port_reinforcements_director.h](../port/include/port_reinforcements_director.h),
plus [port_options.c](../port/src/port_options.c), [joy_port.c](../port/src/joy_port.c),
[port_watchpages.c](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [default ini](../port/src/video.c),
[settings reference](../tools/midas_ini_help.txt), [README](../README.md) and the
subsection list in [AGENTS.md](../AGENTS.md). `GE_REINFORCEMENTS_LOG=1` prints each
stage's level, every placed guard (body, position, clone flag, whether it may
clone), every clone with its game tick, living count, free slots and floor
distance to the nearest other character, and every director guard with its pad,
spot, route steps, distance from Bond and the outfit and gun it copied. Since
2026-12-03 it also prints each search that finds no start (pads in range, on
screen, without a free spot, with a bad route) and, every 5 seconds, a status
line: the director's living guards and cap, characters alive and on screen,
free character slots, free hit entries and the stage bank's free bytes.
`GE_REINFORCEMENTS_FORCE=1` (audits) lets the director send without Bond being
noticed, so a soak can start where no guard sees him, and
`GE_REINFORCEMENTS_EVERY=N` (audits, 2026-12-04, for FORK-114's soaks) makes
it send one every N ticks at any level that sends at all. The line's shared text
size is in [port_mission_options_line.c](../port/src/port_mission_options_line.c),
used by the row here and by FORK-083's.

**Checks:** [test_reinforcements.c](../scripts/port/test_reinforcements.c), run by
[test_ads.sh](../scripts/port/test_ads.sh), covers the setting, clamping and the
difficulty page's wrapping step, the pool sizes, the multiplayer and demo
gates, eligibility and soldier bodies, the per-guard limit and cooldown, the
free slots an added clone leaves, the director's timing, cap and noticed window,
its pad distance and route limits, and the spawn clearance; since 2026-12-03
also the five levels and their stored numbers (a stored 1 reading as
Relentless, the record names), each level's slots, director interval and cap,
the fallen-character clearance, the pad spots' ring geometry, the hit entry
pool's size against the heaviest level, and the difficulty line's text size.
The four new sources
also compile with implicit declarations as errors: the director first called
`atan2f` without a prototype (this repository's `include/math.h` keeps its libc
declarations under `#if 0`), so its guards spawned with garbage headings and the
second one to aim crashed the game in `chrlvInitActAttack`; it now includes
`game/math_atan2f.h`. The settings placement check and Bright Builds
checks pass; the hand gallery regenerated with no changed image cells. In game
(isolated copies, `GE_SPAWNXYZ` beside Facility's guards 1, 3, 6 and 7 with dual
DD44s firing): Original made no clones; More made 2 per guard, the second about
8 seconds after the first (ticks 1557 and 2045); Relentless made 3 per guard
about 4 seconds apart and then stopped. A soak loaded 14 solo stages at
Relentless with the extra slots and no errors. The difficulty page was captured
with the row plain and highlighted. Not yet checked: what clones look like
arriving in a real fight (the audit spawn points were outside room geometry),
Relentless's after-seen clones, the clone rate in Rare's flagged levels, demo
playback, and the browser and Linux builds.

Director runs (isolated copies, Bond invulnerable with autofire): in Dam's
tunnel (`GE_SPAWNXYZ` 8194,-633,-1282) Relentless sent 9 guards in 90 seconds,
exactly 10 seconds apart, from pads 1200 to 2700 units away with 2 or 3 route
steps; More sent 4, 20 seconds apart. In Facility's bathroom Relentless sent 10,
from pads 700 to 1200 units away with 2 to 7 steps; most were killed by the
autofire and their slots reused, so they reached Bond. Original at the same Dam
spot ran without the director or a crash. Not yet checked: how the arrivals feel
and look in play (the audit camera faced a wall), stealth-heavy missions, and
long missions at the cap.

The owner's first play-test (Dam, Agent, Relentless, in the main executable)
found few extra guards, and some underground guards appearing inside each
other with confused behaviour. (A later `build_win/IronSights-Graphics.exe`
run, a separate graphics build sharing `midas.ini` and the log, overwrote
`Data/Logs/ge_direct.log`, so that session left no log.) Dam limits clones: 13
of its 36 guards run a
tower script (`ai_11`) that only rarely hands over to the standard guard AI,
and in a tunnel test (guards 16 to 21) every guard that reacted saw Bond first
and went straight to attacking, since Rare's standard guard checks sight before
hearing; none cloned. Open levels with long sightlines therefore gain little
from hearing-based clones, which is why the director above was added (it was
first recorded here as a follow-up). In the Facility runs each new clone landed
60 units (the spawn ring's spacing) from the nearest character; the overlapping
guards were not reproduced, and the spawn clearance above now rules out the
cases Rare's own test misses.

**Relentless 2x, 5x and 10x: prototype and soak (2026-12-03).** All runs were
isolated, silent copies of the 32-bit Windows executable in 960x540 windows,
up to four at once, on Agent with Bond invulnerable and firing
(`GE_CHEATS=invuln,guns`, `GE_AUTOFIRE`); the run folders were deleted
afterwards.

- *Prototype.* A temporary multiplier (an environment variable, removed) on
  the old one-spot rule ran 13 times for 100 to 150 seconds without a stop,
  with up to 69 characters alive and 26 on screen. The director stalled far
  below its cap, at the figures under Pad spots above, which is why the spots
  were added.
- *The levels* (9,000 frames each, 150 seconds). Dam's tunnel (`GE_SPAWNXYZ`
  8194,-633,-1282): Relentless held 8 of 8 from tick 5101 after one every 10
  seconds; 5x held 40 of 40 from tick 5104; 10x held 80 of 80 from tick 5101
  with 116 characters alive. Runway at 10x held 80 of 80 with 90 alive.
  Surface at 10x held 80 of 80 from tick 5101 (`GE_REINFORCEMENTS_FORCE=1`,
  since no guard sees Bond at its start), nearly all from the 21 spots of one
  pad about 5,700 units away. With enemy friendly fire as well
  (`GE_CHEATS=...,enemyff`) Surface sent 108 and 115 in two runs and stayed at
  the cap as guards fell. Dam's start at 10x (forced) first stopped at frame
  7926 on the hit entry pool; with the pool enlarged it ran all 9,000 frames
  with 115 characters alive, 43 on screen and 791 hit entries in use, and a
  further run of the final build with 116 alive, 82 on screen and 1,482
  entries in use (more than twice Rare's 600). At 10x
  at least 168 character slots stayed free in every run (26 of 70 at
  Relentless in the tunnel). In the tunnel the stage bank had 63.07 MB free
  at Relentless and 62.76 MB at 10x: the 216 more slots took 313 KB, about
  1.45 KB a slot. No run logged a pool exhaustion.
- *Frame time.* Game and drawing work a frame (the bench file's `run` less
  `swap` and `lim`), over the last third of each run, median and 99th
  percentile: Runway 10x 0.5 and 1.0 ms; tunnel Relentless 1.4 and 2.4; tunnel
  5x 1.7 and 3.1; tunnel 10x 2.0 and 3.5; Surface 10x 1.5 and 2.8; Dam's start
  10x, with 43 guards on screen, 4.1 and 6.9, and in the run with 82 on
  screen 6.9 and 9.6. The frame interval's median was 16.67 ms in each (60 a
  second) and its 99th percentile at most 17.3. That is the levels' price on
  this machine; **Original** removes it.
- *Late loads.* `late_load_audit.py --stage dam --stage runway --stage
  surface` with the HD pack and `GE_REINFORCEMENTS_FORCE=1`, the same
  executable at Original, Relentless and Relentless 10x (the build before
  the change was not audited; Original on this one stands in for it). No
  shader compiled during play at any level, and the late models are the same
  at each (the first-person weapon and left hand when the intro's swirl
  ends, as before). Late work in total at Original, Relentless and 10x: Dam
  248.6, 255.7 and 246.0 ms; Runway 83.3, 86.0 and 91.9 ms; Surface 101.4,
  106.6 and 98.4 ms. With the director on, at Relentless as at 10x, one more
  texture (number 2128, 0.24 ms) loads on Dam and Surface early in the stage
  (ticks 110 and 158); Relentless did that before this change. On Dam 10x
  made 334 late texture uploads against 327 at Original and Relentless, the
  extra ones 16x1 to 32x48; on Runway and Surface it made no more than
  Original.
  The soak folders above were bare (no texture pack or shader list), where a
  run at Original also logs `ge: late load:` shader lines, so the soaks say
  nothing about late loads. The audit folders were deleted.
- *Menus.* Captured at 1280x960 with Relentless 10x set: the difficulty page
  with Headshots Only ON and OFF, each row highlighted in turn, and Original
  and Relentless for comparison (the rows clear each other with their boxes);
  the Options folder's Enemies page; the watch's Enemies page. The label fits
  on each.
- *Also run:* `test_ads.sh` and `test_mission_times.sh` at 32 and 64 bits, the
  64-bit gate with `narrowing`, `unprototyped` and the pointer-type list, the
  cast and overlay checks, settings placement and reset, Bright Builds, and
  the hand gallery (regenerated, no changed image cell); all of them again
  after the rebase onto `main`'s Glow fix (5ace449c).
- *Not checked:* play by the owner (how 40 or 80 arriving guards feel, and
  whether the 10x rate is fun); the levels in a 64-bit, Linux, macOS or
  browser build (the 64-bit sources compile; none was run); missions other
  than Dam, Runway and Surface at the new levels; more than 82 guards on
  screen; clones at the new levels (their rules are Relentless's); the
  difficulty line in the Enhanced and Iron Sights text styles (its size is
  measured, not captured); a soak longer than 150 seconds.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build
with RetroAchievements, achievements pause while this setting is above
Original, or the mission in play was loaded above Original (owner
decision). Nothing here changed. What led to it, recorded there:
`addStageProps` puts a stage's added props on the head of the free list,
so the setup's own props are taken from the added block first and get
other slot numbers than at Original, where the console's numbers hold.
Adding them at the list's tail would keep those numbers; it was not
done, since the pause makes it unnecessary and it would change what a
Reinforcements stage's records hold.

On the `upstream-1.1.0` branch (FORK-148, UPS-009, 2026-12-31) a guard the
director sends in Co-Op also starts at least `PORT_DIRECTOR_MIN_DIST` from
every living teammate. The director runs in each player's pass and tests sight
for that player only, so without this a guard could appear beside another
player. A teammate farther off than that who looks at the pad can still see
one arrive. Three hidden Co-Op missions with two, three and four players sent
53, 57 and 62 guards.
