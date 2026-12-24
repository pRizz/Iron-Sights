# FORK-099 — Ammo Capacity: carry more or less of every weapon's ammo

**Status:** implemented on 2026-11-28 at the owner's request, built for
Windows into the main `build_win/IronSights.exe` and approved by the owner
after play-testing it. Linux, Steam Deck, macOS and browser builds not run
locally.
The 1/4x and 1/2x choices were added on 2026-12-20 (sub-issue
[21](https://github.com/pRizz/Iron-Sights/issues/21) of issue 16).

Inherited behaviour: each ammo type has a cap in `ammo_related[].MaxAmmo`
(`src/game/gun.c`): 800 9 mm, 400 rifle, 200 magnum, 100 shotgun shells and
Golden Gun bullets, 12 grenades and grenade rounds, 10 of each mine kind and
of throwing knives, 3 rockets; gadgets and mission items have their own.
`give_cur_player_ammo` cuts added ammo to the cap, and a player at the cap
leaves a gun of that ammo or an ammo box on the floor (`propobj.c`). The Max
Ammo and Infinite Ammo cheats fill to the cap.

**Iron Sights > Challenges > Ammo Capacity**
(`[display] ammo_capacity`, default 1 = Original), the page's first row,
offers 1/4x, 1/2x, Original, 2x, 5x and Unlimited:

- A multiplier scales every weapon ammo type alike, `AMMO_9MM` through
  `AMMO_GGUN`, explosives included (at 5x: 4,000 9 mm, 15 rockets, 60
  grenades, 50 of each mine). Unlimited (midas.ini `ammo_capacity=0`) sets
  each to 1,000,000 (`PORT_AMMO_CAPACITY_UNLIMITED_MAX`), so pickups are never
  refused; the HUD shows such counts as 7k+ (FORK-100). midas.ini accepts any
  whole number from 0 to 10 (the menu snaps an unlisted one to the nearest
  choice); larger values read as 10.
- A divisor (1/2x as `ammo_capacity=-2`, 1/4x as `-4`) divides every weapon
  ammo type's cap, rounding down but never below 1, so a type the player
  could carry stays one the player can carry: at 1/4x 200 9 mm, 100 rifle,
  50 magnum, 25 shotgun shells and Golden Gun bullets, 3 grenades and
  grenade rounds, 2 of each mine and of throwing knives, 1 rocket (at 1/2x
  400, 200, 100, 50, 6, 5 and 1). The cap holds the spare rounds, not the
  loaded magazine, so at 1/4x a grenade launcher can carry 3 spare rounds
  besides the ones loaded. Added on 2026-12-20 for sub-issue 21 of issue 16;
  until then a negative value read as 1. Now -1 reads as 1, -3 as -2 and
  anything lower than -4 as -4, so the menu can always name the value (a
  bare -3 is not one of its choices).
- Gadgets and mission items (darts and the later types, the watch laser, the
  tank's shells) keep their caps, so no objective sees a new count.
- Demo playback (`get_is_ramrom_flag`) keeps the original caps, since its
  recorded input expects the pickups the recording made. Multiplayer players
  share the global setting.
- Lowering the setting mid-mission keeps ammo already above the new cap
  until it is used; only pickups are refused.
- The pickup messages still name the amount picked up, which the setting
  does not change.

**Hooks** (`gunfire.c`, inside `#ifndef TARGET_N64`, with the N64 build
keeping the inherited code): `give_cur_player_ammo` and
`get_max_ammo_for_type` ask `portAmmoCapacityMax(type, MaxAmmo)`;
`set_max_ammo_for_cur_player` and `get_max_ammo_for_weapon` take
`get_max_ammo_for_type`, so the pickup checks in `propobj.c` and every cheat
use the same cap. The option registers through `joy_port.c`'s option
dispatch, `port_options.c` (ENUM after Reload Speed), the folder's Aiming and
Movement rows (`front.c`) and the watch's (`port_watchpages.c`), with help in
`port_option_help.c`, `tools/midas_ini_help.txt`, the default `midas.ini`
writer (`video.c`) and README.md. `lp64_equiv_profile.py`'s `all` profile
sets `ammo_capacity=0` (Unlimited, the strongest choice).

**Placement:** the first proposal was a new Iron Sights subsection, Weapons
and Ammo; Aiming and Movement held Reload Speed, the other setting about
the player's guns, so Ammo Capacity sat beside it in both menus. On
2026-12-23 it moved, with Ammo Pickups (FORK-135) and Knockback
(FORK-137), to the new Challenges subsection that Indestructible Props
(FORK-141) opened for issue 16's settings; its key and section are
unchanged.

**Input:** an ordinary option row, adjusted as Reload Speed is.

**Sources:** [header with the pure rules](../port/include/port_ammo_capacity.h),
[setting and hook](../port/src/port_ammo_capacity.c) and the
[ROM-free test](../scripts/port/test_ammo_capacity.c) (included through
`test_reload_speed.c` by `test_ads.c`).

**Checks:** `test_ammo_capacity.c` passes at 32 and 64 bits inside the
`test_ads.c` binary: the default and menu entry, midas.ini clamping, each
multiplier on guns, rockets, grenades, every mine and knives, each divisor
on the same types with its floor of one (rockets at both), the -1, -3 and
below -4 readings, Unlimited,
gadgets and the tank unchanged, demos unchanged, and each menu choice;
`test_ads.sh` passes end to end (FORK-100's checks). The `gunfire.c` change is
a strict hand-gallery input: the
gallery was regenerated with this build with no changed image cells (only its
input hashes moved), and `hand_gallery.py verify` passes. A gameplay-only
change needs no benchmark; it shipped with FORK-100's, which covers the
same builds. Not checked in this work: picking up
past the original caps, carrying dozens of mines (the level's limit on placed
objects), the Max Ammo cheat at each setting, and multiplayer.

**RetroAchievements (2026-12-23, [FORK-136](FORK-136.md)).** In a build with
RetroAchievements, achievements pause while this setting is above Original,
and until the next mission once it has been so in one, since the ammo is still
carried.
