# FORK-070 — Thrown grenades slide the same at any tick rate

**Status:** Implemented on 2026-11-10 at the owner's request, after they saw
hand grenades slide well past the Projectile Arc's ring (FORK-069) on Runway
at their raised tick rate. Built for Windows (isolated worktree build) and
play-tested with the Projectile Arc; committed and pushed to `main` with it
on 2026-11-10. Linux, Steam Deck and browser builds
not run locally.

Inherited behaviour (the PC port's raised tick rates): once a thrown object
stops bouncing, `objSettle` (`propobj.c`) sets how fast it turns flat from
how far it spun over the last tick divided by `g_GlobalTimerDelta`, and
`objectTick` slides it a whole field per pass of a `g_ClockTimer` loop with
friction `unk94 * g_GlobalTimerDelta`. The spin (`sub_GAME_7F057DF8`) and the
slide only advance on whole-field ticks. At 60 Hz the step is one field and
a hand grenade loses 0.133 units of speed a field; above 60 Hz the tick's
fraction made the friction too weak (0.056 a field at 144 Hz, so it slid
about 2.4 times as far after turning), and a grenade settling on an
in-between tick measured no spin, so it took the slowest turn the game
allows (about 15 friction-free fields instead of the usual 5). Traced at
144 Hz on Dam, a grenade that stops in the open at 60 Hz slid on about
1,800 units and into a barrier, still moving at 10 units a field.

Now, above 60 Hz only (`portTickHz() != 60`; 60 Hz, demos recorded at it
and the N64 build keep the inherited code):

- each slide pass applies one field of friction (`SLIDE_FRICTION_STEP`,
  `portSettleFrictionStep`);
- `objSettle` measures the spin over the last whole field: each airborne
  tick that spins the object records the axis it spins from and the fields
  it covers (`portSettleSpinNote`, one record per `g_Projectiles` slot), and
  `objSettle` uses that axis and divides by those fields
  (`portSettleSpinPrevious`), so an in-between tick sees what a 60 Hz tick
  would.

This applies to every settling projectile with friction (`unk94`), which in
the game are hand grenades thrown by the player and by guards
(`chraction.c`); objects without it keep the per-field 0.9 factor, which
was already tick-rate independent. No setting: it restores the 60 Hz
behaviour. The Projectile Arc's prediction (FORK-069) follows it.

**Hooks** (inside `#ifndef TARGET_N64`, `propobj.c`): the
`SLIDE_FRICTION_STEP` macro beside `MONITOR_TIMER_DELTA` and its use in the
slide's friction, `portSettleSpinNote` after `objectTick` reads the axis
before the spin, and `portSettleSpinPrevious` plus the divisor in
`objSettle`.

**Sources:** [header with the pure rules](../port/include/port_settle_ticks.h),
[game side](../port/src/port_settle_ticks.c) and the
[ROM-free test](../scripts/port/test_settle_ticks.c) (included by `test_ads.c`).

**Checks:** `test_ads.sh` passes with the new test: the friction step is the
tick's at 60 Hz (2 for a frame of two fields) and one field above it; above
60 Hz a settle on an in-between tick uses the axis from before the last
whole-field spin, over its fields, and before any spin the current axis over
one field; at 60 Hz the game's axis and step pass through. With the isolated
Windows build and `audit_projectile_arc.ps1` on Dam at 144 Hz (`-MaxFps
144`), grenades thrown at -25 degrees came to rest at 18,465-18,526 along x,
in the range 60 Hz throws reach (18,450-18,622 in these runs), where before the change
they slid on to the barrier at about 18,240; a per-tick trace (temporary,
removed) showed 0.133 units of friction a field at 144 Hz and turn rates at
settle spread as at 60 Hz (six of eight at the 0.15 cap). Not checked:
guards' grenades, uncapped and hardware-paced tick rates, and rates other
than 144 Hz.
