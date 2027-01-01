# FORK-135 — Ammo Pickups: none, less or more ammo from each pickup

**Status:** implemented on 2026-12-08 at the owner's request, from the
suggestion list in [issue 16](https://github.com/pRizz/Iron-Sights/issues/16)
(tracked as its sub-issue
[20](https://github.com/pRizz/Iron-Sights/issues/20)). Built for Windows
from its worktree into the main `build_win/IronSights.exe` and approved by
the owner after play-testing it on 2026-12-20. Linux, Steam Deck, macOS and
browser builds not run locally.

**Inherited behaviour:** each pickup gives a fixed amount (`propobj.c`). An
ammo box (`get_ammo_in_magazine`) and a gun on the floor, including one an
enemy dropped (`ammo_collected_from_weapon`), give 10 9 mm or rifle rounds,
5 shotgun shells or magnum rounds, 3 Golden Gun bullets, 4 darts, 3 grenade
rounds and 1 of anything else; a mixed ammo crate (`PROPDEF_AMMO`) gives what
each of its slots holds. In solo play those amounts are first multiplied by
the difficulty's `g_SoloAmmoMultiplier` (`lv.c`: 2 on Agent, 1.5 on Secret
Agent, 1 on 00 Agent and 007), truncated to whole rounds; the boxes and guns
apply it only to amounts above 1, the crates to every slot. Ammo Capacity
(FORK-099) then limits what the player can hold.

**Now:** **Iron Sights > Challenges > Ammo Pickups**
(`[display] ammo_pickups`, default 1 = Original), right after Ammo
Capacity in both menus (on Aiming and Movement until FORK-141 opened
Challenges; key unchanged), offers None, 1/4x, 1/2x, Original, 2x and 5x:

- The setting scales the amount after the difficulty bonus, at the three
  pickup sites, so it stacks with it: 1/2x on Agent gives what Original
  gives on 00 Agent.
- A multiplier (2x, 5x; midas.ini accepts any whole number up to 10)
  multiplies every weapon ammo pickup, explosives included.
- A divisor (1/2x as -2, 1/4x as -4) divides, and carries the share below
  one round to that ammo type's next pickup, per player: at 1/2x two 5-shell
  boxes give 2 and then 3, and single grenades, mines and rockets come every
  second pickup instead of being rounded away. The carries are cleared when
  the setting changes, so they always count in the current divisor's parts;
  they are not cleared between missions, which can move a single round to
  the first pickup of the next one. In midas.ini -1 reads as Original, -3
  as -2 and anything lower than -4 as -4, so the menu can always name the
  value (since 2026-12-20; before, -3 was kept as a third, which the menu
  showed as a bare -3).
- None (`ammo_pickups=0`) gives no ammo from pickups. A gun on the floor
  still goes into the inventory, empty, as a gun flagged with no ammo
  always has; an ammo box is still taken, with its pickup sound and no
  message; a crate plays its sound as before. The player keeps the starting
  loadout, so a run lasts as long as that ammo.
- Only weapon ammo scales, `AMMO_9MM` through `AMMO_GGUN` (the range Ammo
  Capacity scales). Gadgets and mission items (darts and the later types,
  the watch laser, the tank's shells) keep their amounts, so no objective
  sees a new count.
- The starting loadout and the level's own gives (`bondview2.c`'s intro
  ammo, the weapon case in `gunfire.c`) and the cheats do not pass through
  the pickup sites and keep their amounts.
- Demo playback (`get_is_ramrom_flag`) keeps the original amounts, since its
  recorded input expects the pickups the recording made, and leaves the
  carries alone. Multiplayer players share the global setting, with a carry
  each (`get_cur_playernum`).
- The pickup messages name the amount actually given.
- A player at an ammo type's cap still leaves its boxes and guns on the
  floor, as before: the cap checks (`propobj.c`, FORK-099) come before the
  pickup and are unchanged.

**Hooks** (`propobj.c`, inside `#ifndef TARGET_N64`, the N64 build keeping
the inherited code): the `PROPDEF_MAGAZINE` case, the `PROPDEF_AMMO` slot
loop and the `PROPDEF_WEAPON` ammo step each pass their amount through
`portAmmoPickupsScale(type, amount)` before adding it; the magazine case
also plays the box's pickup sound when the result is nothing, since
`add_ammo_to_inventory` plays it only for a positive amount. The functions
that compute the inherited amounts are unchanged. The option registers
through `joy_port.c`'s option dispatch, `port_options.c` (ENUM after Ammo
Capacity), the folder's Challenges rows (`front.c`) and the
watch's (`port_watchpages.c`), the page's Reset This Page list
(`port_settings_reset.c`), with help in `port_option_help.c`,
`tools/midas_ini_help.txt`, the default `midas.ini` writer (`video.c`) and
README.md. `lp64_equiv_profile.py`'s `all` profile sets `ammo_pickups=5`
(the largest choice).

**Placement:** beside Ammo Capacity, the other setting about the player's
ammo, as FORK-099 sits beside Reload Speed. The issue's other suggestions
are tracked as sub-issues 21 to 28 of issue 16; lower Ammo Capacity choices
(sub-issue 21) are separate work.

**Input:** an ordinary option row, adjusted as Ammo Capacity is.

**Sources:** [header with the pure rules](../port/include/port_ammo_pickups.h),
[setting and hook](../port/src/port_ammo_pickups.c) and the
[ROM-free test](../scripts/port/test_ammo_pickups.c) (included through
`test_reload_speed.c` by `test_ads.c`).

**Validation:** `test_ammo_pickups.c` passes at 32 and 64 bits inside the
`test_ads.c` binary, run in the goldeneye container: the default and menu
entry, midas.ini clamping, each multiplier and None on guns and explosives,
the carry under 1/2x and 1/4x (and the rule's -3 divisor), per-player carries and their clearing
when the setting changes, gadgets, mission items and empty pickups
unchanged, demos unchanged, and each menu choice. `test_ads.sh` and
`test_states.sh` (which compiles `joy_port.c`) pass at both widths. A
gameplay-only change needs no benchmark and loads nothing; it draws no
hands, so it needs no gallery review. The 64-bit gate (three trees,
narrowing, unprototyped, pointer types) and the casts and overlays
checks passed on 2026-12-09 and again on 2026-12-20 on top of
that day's main. The owner play-tested the Windows build.
Not checked: multiplayer and the browser build.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build with
RetroAchievements, achievements pause while this setting is above Original,
and until the next mission once it has been so in one, since the ammo is still
carried.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) the
share below one round goes with the body when two players trade bodies in
Swop 'n' Pop (`portAmmoPickupsSwap`, called by `port/src/game_swop.c`), as
the ammo itself does. `test_ammo_pickups.c` covers it.
