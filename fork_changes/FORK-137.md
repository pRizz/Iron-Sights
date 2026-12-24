# FORK-137 — Knockback: none, less or more push when Bond is hit

**Status:** implemented on 2026-12-20 at the owner's request, from the
suggestion list in [issue 16](https://github.com/pRizz/Iron-Sights/issues/16)
(tracked as its sub-issue
[22](https://github.com/pRizz/Iron-Sights/issues/22)). Built for Windows
from its worktree into the main `build_win/IronSights.exe` and approved by
the owner after play-testing it. Linux, Steam Deck, macOS and browser builds not run locally.

**Inherited behaviour:** every hit that takes health or armour pushes the
player away from it (`bondview2.c`, `record_damage_kills`):
`bondshotspeed` gains 2 units a tick along the hit's direction. Every source
passes that direction one unit long (guards' shots as an angle's sine and
cosine, other players' shots, explosions after normalising theirs), so a
bullet pushes exactly as hard as a rocket, whatever the damage; gas and the
autogun pass no direction and push nothing. The movement code (`MoveBond`,
before the tank) adds the push to `speedforwards` and `speedsideways` each
tick, in units of a full run, with no clamp, and takes 0.06666667 a tick off
its length until it is gone: about 30 ticks, half a second. The tank zeroes
it on the way in or out. The push is added only when no damage flash is
showing; in solo play damage that arrives during the flash is ignored
altogether (the game's damage cooldown, which [FORK-143](FORK-143.md) can
change), so pushes do not stack there, nor do they with that cooldown off. The view does not move.

**Now:** **Iron Sights > Challenges > Knockback**
(`[display] knockback`, default 1 = Original), right after Ammo Pickups in
both menus, offers None, 1/2x, Original, 2x, 3x and 5x:

- The setting scales the distance a hit pushes the player, not only the
  push: the push and the rate it fades are both multiplied, so it lasts the
  same half second at any strength and 2x goes twice as far. Scaling the
  push alone would go k squared as far and last k times as long (4 times as
  far and a second at 2x).
- At 5x the push briefly moves the player at up to ten times running speed;
  walls and the normal collision still stop it, ledges do not, so a high
  setting can push the player off a walkway, as the issue asked.
- None (`knockback=0`) adds no push; the damage, flash and sound are
  unchanged. A push left over from before the setting changed fades at the
  original rate rather than never.
- midas.ini accepts any whole number up to 10 as a multiplier; -2 is 1/2x,
  anything lower reads as -2 and -1 as Original, so the menu can always
  name the value.
- Demo playback (`get_is_ramrom_flag`) keeps the original push, since its
  recorded input expects the movement it made. Multiplayer players share
  the global setting.
- At Original the hooks compute the same values as the inherited code
  (2.0 x 1.0 and 0.06666667 x 1.0).

**Hooks** (`bondview2.c`, inside `#ifndef TARGET_N64`, the N64 build keeping
the inherited expressions): `record_damage_kills` adds `2.0f *
portKnockbackScale()` along the hit's direction; `MoveBond`'s fade uses
`PORT_SHOT_DECAY`, a macro that is `0.06666667f * portKnockbackDecay()` on
the PC and the inherited constant on N64, defined just before the loop and
undefined after it. The option registers through `joy_port.c`'s option
dispatch, `port_options.c` (ENUM after Ammo Pickups), the folder's Aiming
and Movement rows (`front.c`) and the watch's (`port_watchpages.c`), the
page's Reset This Page list (`port_settings_reset.c`), with help in
`port_option_help.c`, `tools/midas_ini_help.txt`, the default `midas.ini`
writer (`video.c`) and README.md. `lp64_equiv_profile.py`'s `all` profile
sets `knockback=5` (the largest choice).

**Placement:** first Aiming and Movement, since it moves the player, beside
the other issue 16 settings (Ammo Capacity, Ammo Pickups); on 2026-12-23
all three moved to the new Challenges subsection (FORK-141), key
unchanged.

**Input:** an ordinary option row, adjusted as Ammo Pickups is.

**Sources:** [header with the pure rules](../port/include/port_knockback.h),
[setting and hooks](../port/src/port_knockback.c) and the
[ROM-free test](../scripts/port/test_knockback.c) (included through
`test_reload_speed.c` by `test_ads.c`).

**Validation:** `test_knockback.c` passes at 32 and 64 bits inside the
`test_ads.c` binary, run in the goldeneye container: the default and menu
entry, midas.ini clamping, each scale and fade, demos unchanged, None's
leftover fade, and each menu choice. It also runs the game's push and fade
along one axis: each strength lasts the original 30 ticks (within the one
tick a float remainder adds, as at 3x) and covers that many times the
original distance, and scaling the push alone would last 60 ticks and go 4
times as far at 2x. `test_ads.sh` and `test_states.sh` pass at both widths.
A gameplay-only change needs no benchmark and loads nothing. Not checked:
multiplayer, thin walls and railings at 5x, and the browser build.
