# FORK-143 — Damage Cooldown: how long a hit protects you from the next

**Status:** implemented on 2026-12-23 at the owner's request, from the
suggestion list in [issue 16](https://github.com/pRizz/Iron-Sights/issues/16)
(tracked as its sub-issue
[24](https://github.com/pRizz/Iron-Sights/issues/24)). Built for Windows
from its worktree and approved by the owner on 2026-12-24. Linux, Steam Deck,
macOS and browser builds not run locally.

**Inherited behaviour:** a hit counts only while the player's
`damageshowtime` is below 0 (`bondview2.c`, `record_damage_kills`; in
multiplayer also on its first tick, so that two hits at once both count).
Each hit that counts starts that timer, and `g_DamageTypes` ends it by the
health left: after 30 ticks (half a second) at three quarters of health and
above, up to 60 below a quarter. The same timer does more than protect:

- it draws the damage flash, which ends sooner (15 to 40 ticks), and hides
  the crosshair, the ammo count and messages;
- in solo play it keeps the player from firing (`MoveBond` clears
  `triggerOn`);
- a hit pushes the player only while it is not running (FORK-137);
- guards (`chraction.c`) and drone guns (`propobj.c`) do not build up their
  next hit while it runs.

**Now:** **Iron Sights > Challenges > Damage Cooldown**
(`[display] damage_cooldown`, default 1 = Original), after Knockback in both
menus, offers None, 1/2x, Original, 2x and 3x:

- The setting changes the protection alone. It runs on a timer of its own
  (`port/src/port_damage_cooldown.c`, one for each player), which starts at
  every hit that counts and lasts the game's own length for the health left
  times the setting. Guards and drone guns wait for this timer.
- The game's timer keeps its length and its other work, and a hit that
  counts while it runs does not start it again. Were it started again, a
  player under steady fire at None could never fire back. A push is still
  added once a flash, so pushes do not stack at None.
- Under None every hit counts, several in one tick included. A blast
  damages in several passes a quarter of its life apart (37 ticks for a
  grenade); at high health those already counted, so None changes gunfire
  far more than blasts.
- midas.ini accepts any whole number up to 10 as a multiplier; -2 is 1/2x,
  anything lower reads as -2 and -1 as Original, so the menu can always
  name the value.
- At Original, and in demo playback, the game's own timer decides, by the
  inherited test. Multiplayer players share the setting, and its rule that
  hits on the first tick all count stays.
- A change of the setting takes effect at once. Death ends the protection,
  as does making the player for a new mission. The timer is not part of a
  Suspend Point: after a load it goes on from where it was, at most a few
  seconds of protection more or less.
- While the setting is changed, a hit during the health display restarts it
  at its second frame (`portHealthShowRestart`, as the Armor Pickup HUD
  does), because its first frame hides it and quick hits would blink it.

**Hooks**, each inside `#ifndef TARGET_N64`: `record_damage_kills` asks
`portDamageCooldownBlocks` and reports a hit with `portDamageCooldownHit`;
`bondviewPlayerTickDamageAndHealth` steps the timer; the guards' and drone
guns' gates ask `portDamageCooldownRunning`; `initBONDdataforPlayer`
(`player.c`) resets it. The option registers through `joy_port.c`'s option
dispatch, `port_options.c`, both menus' Challenges rows, the page's Reset
This Page list, help in `port_option_help.c`, `tools/midas_ini_help.txt`,
the default `midas.ini` writer (`video.c`) and README.md.
`lp64_equiv_profile.py`'s `all` profile sets None.

**Achievements ([FORK-136](FORK-136.md)):** above Original pauses them until
the next mission, since the health not lost is kept once the setting is put
back (owner decision, 2026-12-23). None and 1/2x are harder and do not.

**Input:** an ordinary option row, adjusted as Knockback is.

**Sources:** [header with the rules](../port/include/port_damage_cooldown.h),
[setting, timers and hooks](../port/src/port_damage_cooldown.c) and the
[ROM-free test](../scripts/port/test_damage_cooldown.c) (included through
`test_reload_speed.c` by `test_ads.c`).

**Validation:** `test_damage_cooldown.c` passes at 32 and 64 bits inside the
`test_ads.c` binary: the default and menu entry, midas.ini clamping, each
length, Original and demos answering as the inherited test for one player
and two, each player's timer apart, death and a new player, and ten seconds
of constant fire. `test_ads.sh`, `test_states.sh`, `test_ra_play.sh`,
`test_ra_menu.sh` and `test_ra_client.sh` pass at both widths, the 64-bit
gate compiled its three trees and one with achievements on with no
failures, and the stand-in server run paused under "Damage Cooldown".

In the game (hidden, Dam, with a temporary probe since removed), a hit tried
on every tick for 600 ticks at full health:

| Setting | Hits that counted | Ticks unable to fire |
|---|---|---|
| None | 600 | 600 |
| 1/2x | 36 | 566 |
| Original | 19 | 600 |
| 2x | 10 | 320 |
| 3x | 7 | 224 |

The ROM-free test gives the same hits. With the guards Reinforcements
sends doing the shooting (`reinforcements=3`, forced every 2 ticks, 15
seconds, two seeds), 21 and 21 hits counted at None, 15 and 16 at 1/2x, 11
and 12 at Original, 9 and 9 at 2x and 6 and 7 at 3x; Bond was kept from
firing no longer at None (261 and 209 ticks of the last 600) than at
Original (358 and 325). Health was not topped up, so a death may have ended
a run's count early. Captures of both menus' Challenges pages read well. A
gameplay-only change needs no benchmark and loads nothing. Not checked: a
mission played at each setting, multiplayer, and the browser build.

On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01) two
players who trade bodies in Swop 'n' Pop trade this timer with them
(`portDamageCooldownSwap`, called by `port/src/game_swop.c`): a body hit a
moment ago stays protected, whoever plays it. The original's own timer is
part of the body already. `test_damage_cooldown.c` covers it.
