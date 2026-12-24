# FORK-144 — Snow puffs and a smaller hole where bullets hit snow (Visual Snow Impacts)

**Status:** implemented on 2026-12-11 at the owner's request and checked as
listed under Validation. Built in this worktree's own `build_win` and
installed in the main one for the owner to play; the owner played it,
asked for the fog on far puffs and accepted the look on 2026-12-24.
Linux, Steam Deck, macOS and browser builds not run locally. It was FORK-127 until 2026-12-20, when the branch was
brought up to `main` (96 commits, to `523e6ef5`): the DualSense triggers had
taken that number there. It was FORK-138 until 2026-12-24, when the branch
was brought up to `main` again (54 commits, to `94e21165`): the hand pointer
over a link had taken that number. The work was rebuilt after each;
Validation says which checks were run again.

**Inherited behaviour:** each texture has a surface class, read from the ROM's
texture table at boot (`romdataImageTableApply`, `port/src/romdata.c`), which
picks the sound and the hole of a bullet that lands on it. Class 6 is snow
(`HIT_SNOW`): it has its own thud (`snow_hit_sfx`, `src/game/tex.c`) and
stone's 6 by 6 hole, and `chraiDefaultWeaponFireHandler`
(`src/game/chrprop.c`) leaves out the dust burst (explosion type 1) for water
and snow.

The ROM gives class 6 to one texture, 1157. The snow of Surface 1 and 2 is
classed as stone (class 1). A temporary scan, removed again, sent a ray down
every 200 units across both stages with every room loaded and counted the
texture each ray met first: 12,991 rays met the level, and the same count on
both stages, which share their ground.

| Texture | Rays | Class | What it is |
|---|---|---|---|
| 1264 | 9,904 | 1 | the plain |
| 1263 | 1,822 | 1 | the banks |
| 1265 | 567 | 1 | the rutted track |
| 1267 | 472 | 1 | the path |

What each texture is was read from pictures with one texture darkened at a
time (`Data/Textures/Base/tNNNNN.bmp`). Texture 1266, between them, is not
drawn on either stage. So a shot into Surface's snow is a shot into stone:
stone's hole, a yellow spark, a flash, ten dark tumbling chips and grey smoke
that rises.

**Now:** **Gameplay > Iron Sights > Combat Feedback > Visual Snow Impacts**
(`[display] snow_impacts`, default 1 = On), in the Options folder and on the
watch. With it on, a shot of Bond's that lands on texture 1263, 1264, 1265 or
1267, or on a texture the ROM classes as snow, is a snow hit:

- **A smaller hole.** The hole is made as before, with Rare's hole type, and
  its four corners are then drawn in to half the size about its centre
  (`PORT_SNOW_HOLE_SCALE`). Paintball's splats keep their size.
- **A puff in place of the burst.** The flash, chips and smoke are not made,
  nor the spark. The hit throws eight pieces from its own pool:
  - four clouds, which leave the surface at 1.6 to 4.2 units a field within
    a cone of the surface's normal, lose 8% of their speed each field, grow
    from 9 to 14 units by about 18 more, and sink at up to 0.35 units a
    field once they have slowed. Each fades in over 3 fields, is at its most
    opaque until 30% of its 100 to 150 fields, and fades out over the rest;
  - four clumps, 1.5 to 3.5 units, which arc under nearly five times the
    gravity and stop where they land on ground (a surface whose normal is more than half
    upward), fading there over 10 fields. On a wall they fall away.
- **Its colour** is the hit triangle's vertex shade, four fifths of it plus a
  fifth of white, so a puff is dimmer on shaded snow. A shade under 48 counts
  as 48.
- **Fog.** Rare's smoke and debris are drawn without the level's fog, and so
  was the puff at first: the owner's play-test (2026-12-20) found far puffs
  very bright against the dark of the level. Each puff now takes the fog by
  its depth in front of the camera, with the curve the port gives props
  (`fogGetPropDistColor`, `src/game/bgfog.c`, unedited: it is handed a
  record holding only that depth): the tint goes that share of the way to
  the fog's colour, and the share of the colour the tint gives goes the same
  way to all of it (`portSnowFog`), so a puff deep in the fog is the fog's
  colour, as the ground beside it is. With Distance Fading on, a puff past
  the fog's end is not drawn, as a prop is not. Surface 2's fog reaches 84%
  at 250 units of depth by that curve, which is why it showed there.
- **Drawn** with Rare's smoke texture and its setup (`globalDL_0x000`: the
  texture is in the global bank, loaded at boot), as camera-facing quads, one
  matrix and at most 32 vertices a puff. The combiner takes the colour three
  quarters of the way from the texture's grey to the tint (`SNOW_WHITEN`,
  more in fog, set a puff in the environment colour's alpha), so the puff is
  pale where Rare's smoke is grey. That is one new shader,
  `0000000001088281 10000001`, added to `tools/shaders_base.txt` so it is
  compiled while the game starts. Each puff is one sorted group
  (`G_DXLU_GROUP_EXT`), and its pieces are drawn a little toward the camera
  at the same size on screen, so the ground does not cut them. A frame with
  no room left in the frame pools for a puff leaves that puff out.
- **24 puffs** at once (`PORT_SNOW_PUFFS`); a new hit takes the oldest slot.
  A frame with no live puff costs two calls that return at once.

Rules it keeps:

- **Looks only.** The sound is the texture's own (stone's on Surface), and
  the bullet does what it did. Only Bond's shots mark the level, as before,
  so a guard's missed shot throws no puff.
- **Its own random numbers.** The puff draws from its own generator, reseeded
  at each stage load, never from the game's. Leaving out Rare's burst and
  spark does leave out their draws from the game's generator, so with the
  setting on the game's random sequence after a snow hit is not stock's.
  Demo playback (`get_is_ramrom_flag`), whose recorded input expects those
  draws, keeps Rare's impacts whatever the setting.
- **Not in a suspend point.** The puffs live a few seconds and stay with the
  process (the file is not in `embed_state_layout.py`'s set); a stage load
  clears them (`alloc_explosion_smoke_casing_scorch_impact_buffers`).
- **Other snow.** Only Surface 1 and 2 were scanned. Snow on another stage
  that the ROM classes as stone under another texture number is still stone;
  add its number to `snowTextures` (`port/src/port_snow_impacts.c`).

Hooks in upstream files, each under `#ifndef TARGET_N64`:

- `src/game/chrprop.c`, `chraiDefaultWeaponFireHandler`: `portSnowImpactHole`
  after `explosionCreateBulletImpact`; `portSnowImpactPuff` in front of the
  test that makes explosion type 1, which becomes its `else`;
  `portSnowImpactNoSpark` in front of `bullet_spark_create`. Explosive
  Rounds' blast (FORK-078), in the same block, is unchanged on snow.
- `src/game/lv.c`: `portSnowImpactsTick` after
  `explosionUpdateFlyingParticles`, `portSnowImpactsDraw` after
  `explosionRenderFlyingParticles`.
- `src/game/initexplosioncasing.c`: `portSnowImpactsReset`.
- `src/game/front.c`: the row in `port_sheet_rows_is_feedback`.

**Sources:** [port_snow_impacts.h](../port/include/port_snow_impacts.h) (the
rules and the API), [port_snow_impacts.c](../port/src/port_snow_impacts.c)
(the setting, the texture list, the motion and the pool; no engine state),
[port_snow_impacts_game.c](../port/src/port_snow_impacts_game.c) (the hooks
and the drawing), [test_snow_impacts.c](../scripts/port/test_snow_impacts.c).
The setting is wired as Explosive Rounds' is: `port/src/joy_port.c`,
`port_options.c`, `port_option_help.c`, `port_settings_reset.c`,
`port_watchpages.c`, `video.c`, `tools/midas_ini_help.txt` and
`scripts/port/lp64_equiv_profile.py`.

**Validation:**

- **Unit harness.** `bash scripts/port/test_ads.sh` in the `goldeneye`
  container passes at 32 and 64 bits with `test_snow_impacts.c`: the setting
  (default on, toggle, Gameplay category), the texture list, the tint, a
  puff's start on ground and on a wall, the clouds' rise, turn and fall,
  that nothing goes under the ground and a clump comes to rest, the fade,
  the pool's 24 slots, a paused tick, the 15-field cap and the same puffs
  again after a reset.
- **In the game**, hidden and silent, the worktree's 32-bit Windows build at
  960x540 and 60 Hz on Surface 1: a PP7 shot into the plain from 250 units,
  an RC-P90 burst from 390 units and a PP7 shot at a slope 719 units away,
  each beside the same shot with the setting off. On: a pale puff that
  rises, grows and fades, a hole half as wide, no spark, flash or chips.
  Off: Rare's burst and hole. `GE_DUMP_BOND=1` logged texture 1264, class 1,
  for those hits. Surface 2 was scanned, not played. The capture folders
  were removed.
- **The shader.** A run with the shipped list recorded
  `0000000001088281 10000001` in its `Data/shaders.txt` at the first puff;
  with the line in `tools/shaders_base.txt` the same run compiled 90
  programs ahead, recorded none and logged no late load.
- **Late loads.** `late_load_audit.py --stage surface --stage surface2`,
  hidden, with the build of `77bb8110` and with this one, then `--compare`:
  the same 435 late events on Surface 1 and 152 on Surface 2, and no shader
  compiled during play. The tour fires no shot; the shot is covered above.
- **Smoke benchmark**, hidden: `bench.py run --smoke --hidden` with the
  build of `77bb8110` (before) and this one (after). Another session's game
  runs shared the machine for most of it, so it took 48 minutes, and the
  tool marked 18 of its 36 runs as accompanied. The eight pairs in which
  neither run was accompanied, before to after in fps: Cradle 285 to 295,
  302 to 303 and 383 to 381; Dam 374 to 374 and 449 to 453; Temple 321 to
  323, 316 to 315 and 413 to 406. Render ms in those pairs moved by 0.03 at
  most in either direction, and average draws were equal in every scenario (245, 122
  and 187). No difference beyond the runs' own range. In one profiled run
  of each on Cradle (`GE_PROFILE`, `bench_profile.py`),
  `portSnowImpactsDraw` and `portSnowImpactsTick` took no sample.
- **With puffs alive**, hidden, the machine otherwise idle: a temporary
  scenario, not committed, walked Surface 1 looking 30 degrees down and
  fired the RC-P90 for 50 ticks in every 60 (`GE_BENCH_WEAPON=14`), which
  landed 548 shots on the four snow textures in 3,600 ticks. Three runs
  each of one executable:

  | `snow_impacts` | Average fps | Render ms | Game ms | Draws | Range of fps |
  |---|---:|---:|---:|---:|---:|
  | 0 | 323 | 0.68 | 0.41 | 175 | 3% |
  | 1 | 344 | 0.55 | 0.33 | 126 | 2% |

  On is the cheaper: the puff replaces Rare's burst. In a profiled pair
  `portSnowImpactsDraw` took 0.014 ms a frame, and Rare's debris and smoke
  (`explosionRenderFlyingParticles`, `explosionRenderPropSmoke`,
  `explosionSmokeRenderPart`, `explosionRenderPropExplosion`,
  `explosionSmokeTick`) went from 0.113 ms to 0.001.
- **Hand gallery.** The change draws no hands, arms or wardrobe. On
  2026-12-11 `port/src/joy_port.c` was a strict input of the committed
  gallery, and regenerating it changed 0 image cells; that gate was retired
  on 2026-12-20.
- **64 bits.** In the container, `lp64_diagnostics.py gate` compiled 401
  and 445 files of `build/lp64/gate` and `gate-video` with none failing;
  `narrowing --check`, `unprototyped --check` and `lp64_pointer_types.py
  check` pass. `unprototyped` first refused a call to `fabsf` without a
  prototype, which got its declaration. On the host, `lp64_casts.py check`
  and `lp64_overlays.py check --no-defects` pass.
- **Other checks.** `settings_placement.py`, `settings_reset.py`,
  `bun scripts/bright-builds-check.ts all`, `whats_new.py`,
  `fork_inventory.py` and `test_harness_widths.sh` pass.
- **After the sync of 2026-12-20** (`523e6ef5`): the six files where both
  sides had added a row beside the same lines were merged by hand, keeping
  both. Run again on the merged tree: the unit harness at 32 and 64 bits,
  `settings_placement.py`, `settings_reset.py`, the standards check,
  `whats_new.py`, `fork_inventory.py`, `lp64_casts.py check`,
  `lp64_overlays.py check --no-defects`, `test_harness_widths.sh`, and one
  hidden PP7 shot into Surface 1's plain, which drew the puff and the small
  hole as before. With the fog in, the 64-bit gate was run again on the
  merged tree: 405 and 456 files compiled with none failing, and
  `narrowing --check`, `unprototyped --check` and `lp64_pointer_types.py
  check` pass. Not run again: the benchmark and its profiles and the
  late-load audit, whose figures above are the earlier tree's.
- **After the sync of 2026-12-24** (`94e21165`): the work went onto
  `main`'s 54 commits with no conflict and was renumbered. Run again on
  the merged tree: the unit harness at 32 and 64 bits,
  `settings_placement.py`, `settings_reset.py`, the standards check,
  `whats_new.py`, `fork_inventory.py`, `perf_markers.py`,
  `lp64_casts.py check`, `lp64_overlays.py check --no-defects`,
  `test_harness_widths.sh`, and one hidden PP7 shot on each Surface
  stage (249 units on Surface 1, 1,034 on Surface 2), which drew the
  puff, the small hole and the fogged far puff as before. The 64-bit
  gate on that tree: 409 and 460 files compiled with none failing, and
  `narrowing --check`, `unprototyped --check` and `lp64_pointer_types.py
  check` pass. Not run again: the benchmark and its profiles and the
  late-load audit.
- **Achievements (2026-12-24).** The setting is `active` in
  `scripts/port/ra_fairplay_reviewed.txt` (FORK-136): it only draws, and
  the burst it replaces on snow (explosion type 1) has no damage and no
  damage range. The first push (`7b152cdd`) lacked that line and CI's
  harness job failed at `ra_fairplay.py`; the hook that would have
  caught it runs from the main checkout, which was behind `main`. With
  the line, `ra_fairplay.py` and `test_ra_fairplay.py` pass, as do the
  harnesses that job had not reached and that build files this entry
  touches (`test_states`, `test_start_input`, `test_osk_typing`,
  `test_abi_probe`, `test_lp64_address`).
- **Fog (2026-12-20).** The unit harness passes at both widths with
  `portSnowFog`'s test (no fog, half, full and past full). Hidden PP7 shots
  on Surface 2 from one spot: at 471 units the puff is a soft grey a little
  lighter than the half-fogged ground, and at 1,072 units it is barely
  lighter than the dark ground. On Surface 1 a shot at 250 units looks as
  it did and one at 1,004 units is a pale puff on the pale ground. The
  unfogged build was not captured at those distances; the owner's report is
  the record of it. No new shader: the combiner is the same and only the
  environment colour changes. The fog's cost was not benchmarked: it is one
  call a live puff a frame.
- **Not run:** the 64-bit play and comparison cases (`lp64_play.py`,
  `lp64_equiv.py`), whose Surface cases fire shots and so now see a
  different random sequence there with the setting on; the Linux, macOS and
  browser builds; split screen; a snow hit beside a suspend point.
