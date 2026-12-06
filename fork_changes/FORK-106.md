# FORK-106 — Kill Markers: the hit that kills shows red

**Status:** implemented on 2026-11-29 at the owner's request. The owner
play-tested the Windows build and accepted the look. See Validation for what
was and was not run.

**Behaviour:** **Gameplay > Iron Sights > Combat Feedback > Kill Markers**, on
by default, is the row under Hit Markers in the Options folder and the watch
(`[display] kill_markers`). With it and Hit Markers (FORK-007) on, a hit that
leaves its target dead draws the hit marker in red (`0xf5222d`) instead of
white or headshot gold, and holds it for 18 timer units (300 ms) instead of 12
(200 ms); the last 5 units fade as before. Red wins over gold: a headshot that
kills is red. The longer hold is a cue that does not depend on colour, since
gold against red is weak for red-green colour blindness. The red is not the
Damage Direction arcs' `0xff5144`. Off, a kill's marker is the plain white or
gold one. The row does nothing while Hit Markers is off, as its help line says.
The upstream game has no hit marker, so this is all fork behaviour.

**What counts as a kill:**

- A guard: `chr->damage >= chr->maxdamage` after the accepted damage, the test
  `triggered_on_shot_hit` uses to choose a death animation and the Debrief Hit
  Map uses for a kill shot (`port_hitmap_game.c`). A guard already in `ACT_DIE`
  or `ACT_DEAD` takes no damage and so raises no marker, as before. A guard
  that has taken its lethal hit but still waits for its animation to let the
  death start (`ACT_PREARGH`) can take more rounds; those are red too, since
  the target is dead, rather than turning the marker white again.
- An explosion: `chrlvExplosionDamage` sets a killed guard's damage to its
  maximum, so the same test holds. Only blasts that FORK-078 lets raise a
  marker show one.
- Another player in multiplayer: the victim's `bondhealth <= 0` after accepted
  damage, at both player-damage hooks.

**One blast, one marker:** hits within two timer units of the last one share
its marker, so a later pellet hides neither a kill nor a headshot (FORK-007
had this for headshots only). A later shot starts its own marker: a white hit
on a second guard replaces the first guard's red one.

**Sources:** [HUD state and drawing](../port/src/port_hud.c) (`portHudHit` takes
a third argument, `kill`; `HUD_HIT_TIME`, `HUD_KILL_TIME`),
[its declaration](../port/include/port_hud.h). The damage hooks in upstream-owned
files pass that argument and are otherwise unchanged:
[character damage](../src/game/chraction.c) (a guard, and a player shot by a
player), [player damage](../src/game/bondview2.c), [explosions](../src/game/explosion.c).
The setting: [option row](../port/src/port_options.c),
[Options folder row](../src/game/front.c), [watch row](../port/src/port_watchpages.c),
[Combat Feedback reset list](../port/src/port_settings_reset.c) (FORK-103),
[help line](../port/src/port_option_help.c), [default midas.ini](../port/src/video.c),
[ini help](../tools/midas_ini_help.txt), [README](../README.md), and the `all`
profile of the 64-bit comparison ([lp64_equiv_profile.py](../scripts/port/lp64_equiv_profile.py)).

**Inputs:** an on/off row like its neighbours; keyboard, mouse, gamepad and
touch change it as they change Hit Markers.

**Render cost:** no draw is added. The marker is the same two commands
(`G_HITMARKER_EXT`) with another colour word, shown 6 timer units longer after
a kill; `portHudHit` runs once a damage event. No asset, texture, shader or GL
object is added, so there is no load to move ahead of play.

Smoke benchmark (`bench.py run --smoke`, visible window, three runs each),
the commit before the change (`5ba7a055`) against the change, on Windows:

| Preset | Scenario | Average fps before / after | Render ms before / after | Draws |
|---|---|---:|---:|---:|
| default | cradle-fight | 485 / 498 | 1.39 / 1.36 | 245 / 245 |
| default | dam-walk | 833 / 824 | 0.69 / 0.69 | 122 / 122 |
| default | temple-4p | 482 / 503 | 1.58 / 1.52 | 187 / 187 |
| matched | cradle-fight | 792 / 786 | 1.12 / 1.11 | 245 / 245 |
| matched | dam-walk | 1274 / 1292 | 0.60 / 0.59 | 122 / 122 |
| matched | temple-4p | 830 / 865 | 1.16 / 1.11 | 187 / 187 |

Every difference is inside the runs' own range (2% to 45% of average fps,
1% to 8% in the matched preset), and the draw counts are equal. One profiled
run of each build (matched cradle-fight, `GE_PROFILE`): the largest
differences in `bench_profile.py`'s table are 0.056 ms a frame or less, in
both directions, in the renderer's triangle and display list functions and
system modules; no HUD function is in the table. The browser build's Render
ms was not measured: it compiles the same code, which changes a colour word
and a hold time and adds no draw.

**Validation:**

- [HUD tests](../scripts/port/test_hud.sh), 32 and 64 bits, pass with
  [the kill marker cases](../scripts/port/test_hud_kill_markers.inl): default on,
  a plain hit, a headshot kill kept through a later pellet, a later shot's own
  marker, a kill after a plain hit of the same blast, the row off, and Hit
  Markers off.
- [ADS and settings harness](../scripts/port/test_ads.sh) passes. Its saved-key
  array was six entries for the six HUD keys; the seventh key wrote past it
  and failed the Sprint FOV check, so the array is now sized by `HUD_OPTIONS`.
- [HUD audit](../scripts/port/audit_hud.ps1) gained `-KillHit` (the
  `GE_HUD_AUDIT_KILL` fixture in [port_hud_audit.inl](../port/src/port_hud_audit.inl)),
  which makes its scripted hit a kill. Its Dam capture at 960x540 showed the
  marker's four strokes at RGB 245, 34, 45 beside a Damage Direction arc, the
  two reds told apart by shade, shape and place.
- `settings_placement.py`, `settings_reset.py`, `test_settings_placement.py`,
  `test_lp64_equiv.py` (in the container), `test_harness_widths.sh` and
  `bun scripts/bright-builds-check.ts all` pass.
- 64 bits, in the x86_64 container: `lp64_diagnostics.py gate` (373 and 416
  files, 0 failed), `narrowing --check` and `unprototyped --check` over
  `build/lp64/gate` and `gate-video`, `lp64_pointer_types.py check` and
  `test_lp64_typed_reads.sh` pass; `lp64_casts.py check` and
  `lp64_overlays.py check --no-defects` pass on the host. The MinGW x64 tree
  (`gate-mingw`) was not checked here: this container has no SDL headers for
  it, so 12 of its files stop at `SDL.h`; CI checks it.
- The hand gallery was regenerated with the worktree's executable, because
  `src/game/bondview2.c`, a strict-tier file, has the hook's new argument: it
  changed 0 image cells, and `hand_gallery.py verify` passes.
- The harnesses and the settings, standards, casts and overlays checks were
  run again after the change was moved onto `5ba7a055`; the 64-bit compile
  gate was run on the tree before that move and not repeated.
- Not run: Linux and browser builds.
- Not run: the 64-bit comparison (`lp64_equiv.py`). The `sim` streams hold no
  HUD state. A case in which Bond's fire kills draws its marker in another
  colour and for 6 more units, in every build alike, so that case's `gfx`
  digest changes and a pinned `gfx` hash of it in
  `scripts/port/lp64_equiv_expected.txt` needs a traced re-pin at the next
  comparison run.
