# FORK-111 — The triangle path keeps its derived state for untextured and one-texture draws

**Status:** implemented on 2026-11-30, as the follow-up FORK-109 left open:
why one call to the shared HUD vector overlay cost about 0.085 ms. Measured
on the Windows build and in a browser. The owner approved it for `main` on
2026-12-03, and it was pushed there together with FORK-112. Not played by
the owner. See Measured and Checks. First written
as FORK-110; the wallhack reached `main` with that number first, so on
2026-12-01 this entry became FORK-111 and its commit was rebased onto the
wallhack's (`d1d19f71`), then measured and checked again there (the last
paragraphs of Measured and Checks).

**Inherited behaviour:** upstream's `gfx_sp_tri1` (`port/fast3d/gfx_pc.cpp`)
derives a triangle's draw state (depth and blend modes, combiner and shader
lookups, texture sizes, clamps, the sampler latch, the decal pull) once per
state change and reuses it for the triangles that follow (`ge_state_serial`,
`[display] tri_hoist`, on by default). It also derived it again whenever
either `rdp.textures_changed` flag was set. A flag is cleared only when that
derivation imports the slot's texture, which it does only for a slot the
combiner samples, while every texture load sets both. So an untextured draw
(a fill, every shape of the HUD vector overlay) cleared neither flag, a
one-texture draw left slot 1's set, and each triangle drawn in that state
derived everything again.

**Where the overlay's time went** (the question asked). One profiled run of
`dam-walk` with FORK-109's cone on, before any change (`GE_PROFILE`, 1,000
samples a second, read by source line with `addr2line`): 281 samples under
`gfx_ge_vector_overlay`, 0.179 ms a frame. A ring is an outlined ellipse of
96 segments in three feathered bands, 576 triangles, each through
`gfx_sp_tri1`; the two rings are 1,152 of them a frame.

| Share | Where |
|---:|---|
| 27% | `gfx_sp_tri1`: the console frame-time estimate for Hardware pacing (`g_PortHwLoad`), run for every triangle, with its eight `fminf` and `fmaxf` calls |
| 13% | `gfx_sp_tri1`: deriving the draw state again for every triangle (this entry's defect) |
| 32% | `gfx_sp_tri1`: the rest, mostly writing the three corners to the vertex buffer |
| 13% | the overlay's own code: placing four corners a quad |
| 11% | `hypotf`, `sincosf`, the aspect mapping and the C library under it |
| 2.5% | the GL driver, under `gfx_opengl_draw_triangles` |
| 2% | combiner and shader lookups, and one shader compile |

So it is processor time in the generic triangle path, about 155 ns a
triangle of which 110 ns inside `gfx_sp_tri1`, times the triangle count. It
is not a flush, a program switch, a uniform upload, a driver query, a buffer
upload or fill rate: each ring is three draw calls, and the driver is a
fortieth of the cost.

**Who else calls the overlay.** Counts are at 1920x1080 and size 1:

| Caller | Shape | Triangles | When |
|---|---|---:|---|
| Always-on crosshair and aiming reticle (`portHudReticle` from `port_sight.c` and `bondwalk2.c`; FORK-010, FORK-060) | 1, the cross | 72; 120 while Visual Reticle Shading shades it (FORK-010) | every frame it shows |
| The ring target (`portHudReticle`, `ring`) | 2 | 828 shaded with the default ends, 500 unshaded; 496 to 952 by its arms' ends, weight and shading (FORK-010) | while it shows |
| Dashed reticle for an impact out of sight (`portHudReticleDashed`, FORK-069) | 8 | 18 a dash | while the arc shows |
| Hit and kill marker (`G_HITMARKER_EXT`) | 0 | 72 | a fraction of a second after a hit |
| Directional damage arc (`phVector` in `portHudDraw`) | 3 | 180 | after damage, up to four |
| Weapon HUD icons (`phVector` in `port_hud.c`, FORK-009, FORK-011) | 4 | 10 an icon | every frame the strip shows |
| Sprint chevrons (`portHudChevrons`, FORK-006) | 9 | 72 a call, two calls | while the indicator shows |
| Ellipses (`portHudEllipse`): debrief hit map (FORK-048), Headshots Only menu picture, the aim assist cone (FORK-109) | 7 | up to 576 outlined, 288 filled | their screens; the cone every frame it is on |
| Slider preview (`port_crosshair.c`) | 1 | 72 | the two settings menus |

With the default settings at Dam the overlay is 0.010 ms a frame, so only
the debug cone, with its two large rings, was ever a visible cost.

**Now:** a pending texture change forces the derivation only on a slot the
kept combiner samples (`ts.comb_tex`, the combiner's own `used_textures`).
Nothing else changed: the derivation imports no other slot, and a change of
combiner, tile, load or mode still moves `ge_state_serial` and derives the
state as before. `[display] tri_hoist=0` still turns the hoist off.

`GE_TRIHOIST_CHECK=1` (new, in the console's `harness` list) derives the
state for every triangle, as `tri_hoist=0` does, and compares: a triangle the
hoist would have reused must derive the kept state and set no GL state
(depth mode, texture import, sampler, shader, blend). It prints `ge:
trihoist: N hoisted triangles derived again, M of them hoisted since
FORK-111, K mismatches` every 2,000,000 such triangles and the first 20
mismatches. Run it after a change to the triangle path or to anything that
sets renderer state between triangles.

**Measured** (2026-11-30, Windows, i7-10870H, RTX 3070 Laptop, 1920x1080
visible; "before" is commit `32e1a1d1` built by `stock.py --ref HEAD --name
before`, "after" this change; `bench.py run --smoke`, three repeats, medians;
`cone` is a temporary preset, `ads_aim_assist=2` and
`show_aim_assist_cone=1`, not committed):

| Preset | Scenario | Average fps, before | after | Render ms, before | after | Draws, both |
|---|---|---:|---:|---:|---:|---:|
| default | cradle-fight | 506 | 548 (+8%) | 1.34 | 1.22 (-9%) * | 245 |
| default | dam-walk | 818 | 870 (+6%) | 0.69 | 0.64 (-7%) | 122 |
| default | temple-4p | 636 | 648 (+2%) * | 1.26 | 1.09 (-13%) * | 187 |
| cone | cradle-fight | 503 | 515 (+2%) | 1.56 | 1.46 (-7%) * | 268 |
| cone | dam-walk | 818 | 815 (0%) | 0.87 | 0.81 (-8%) * | 141 |
| cone | temple-4p | 619 | 607 (-2%) | 1.28 | 1.16 (-9%) * | 187 |
| matched | cradle-fight | 779 | 804 (+3%) | 1.13 | 1.09 (-4%) | 245 |
| matched | dam-walk | 1250 | 1219 (-2%) | 0.61 | 0.60 (-1%) | 122 |
| matched | temple-4p | 843 | 959 (+14%) * | 1.14 | 0.99 (-13%) * | 187 |

\* beyond the runs' own range. The draw counts are the same in both builds
in every row, so both drew the same batches. The `default` rows are a second
pass of that preset alone (processor use across the machine 27% median, 37%
highest): in the smoke run itself another session's game audit ran beside
its first repeats, which came out 9 to 26% apart and showed nothing either
way. Frame rate moves less than Render ms because the render thread is not
all of a frame. The gain is largest in four-player Temple, where the check
below found 86% of the reusable triangles had been derived again.

The overlay itself, from three profiled runs of each build (`dam-walk`,
`cone`, `GE_PROFILE` at `GE_PROFILE_HZ=4000`, `bench_profile.py`, medians
with the runs' range): `gfx_ge_vector_overlay` 0.204 ms a frame (0.194 to
0.205) before and 0.175 (0.173 to 0.175) after, 14% less; `gfx_sp_tri1`
0.587 to 0.557 inclusive; the HUD text's `gfx_dp_texture_rectangle` 0.081 to
0.068; Render ms 0.93 to 0.89. Single runs at the default 1,000 samples a
second could not resolve this: one pair read 0.181 and 0.177, and a pair of
one executable with the fix behind a temporary switch 0.208 and 0.162.

Browser (headless Chromium 158, ANGLE/Direct3D 11, 1280x960 canvas; the
runtime built from the commit before and from this change, one run each with
`bench_web.py` and `bench-audit.mjs`), renderer milliseconds a frame, with
equal draw counts in both:

| Scenario | Default: before to after | Cone: before to after |
|---|---:|---:|
| cradle-fight | 2.85 to 2.73 (-4%) | 3.48 to 3.14 (-10%) |
| dam-walk | 1.61 to 1.54 (-4%) | 1.98 to 1.83 (-7%) |
| temple-4p | 3.07 to 2.86 (-7%) | 3.09 to 2.84 (-8%) |

These are single runs, so they have no range of their own; all six moved
the same way. Game ms did not change (within 0.03 ms in every row).

After the rebase onto the wallhack (2026-12-01, same machine and settings;
"before" is `d1d19f71` built by `stock.py --ref d1d19f71 --name before`,
"after" the rebased change; `bench.py run --smoke`, three repeats, medians).
The wallhack added one test to the triangle path and one to each batch's
drawing, so the figures above were not assumed to carry over. `wallhack` is
a second temporary preset, `enemy_xray=1` and `enemy_boxes=1`:

| Preset | Scenario | Average fps, before | after | Render ms, before | after | Draws |
|---|---|---:|---:|---:|---:|---:|
| default | cradle-fight | 551 | 559 (+1%) | 1.25 | 1.20 (-4%) * | 245 |
| default | dam-walk | 886 | 894 (+1%) | 0.66 | 0.62 (-6%) * | 122 |
| default | temple-4p | 655 | 659 (+1%) | 1.25 | 1.07 (-14%) * | 187 |
| cone | cradle-fight | 521 | 532 (+2%) | 1.51 | 1.39 (-8%) * | 268 |
| cone | dam-walk | 835 | 829 (-1%) | 0.87 | 0.80 (-8%) * | 141 |
| cone | temple-4p | 645 | 656 (+2%) | 1.26 | 1.09 (-13%) * | 187 |
| wallhack | cradle-fight | 449 | 451 (+0%) | 1.74 | 1.64 (-5%) * | 389 |
| wallhack | dam-walk | 700 | 710 (+1%) | 0.91 | 0.85 (-6%) | 222 |
| wallhack | temple-4p | 641 | 644 (+0%) | 1.25 | 1.10 (-12%) * | 198 |
| matched | cradle-fight | 810 | 821 (+1%) | 1.10 | 1.06 (-4%) * | 245 |
| matched | dam-walk | 1226 | 1280 (+4%) | 0.61 | 0.58 (-5%) * | 122 |
| matched | temple-4p | 847 | 946 (+12%) * | 1.14 | 1.00 (-12%) * | 187 |

\* beyond the runs' own range. Draw counts are equal in every row. The
`default` rows are again a second pass of that preset alone (processor use
26% median, 31% highest): in the smoke run another session's benchmark took
turns with this one, and five runs, all in that preset's Cradle, Dam and
Temple rows, overlapped its games. The other three presets had no
overlapped run. The gain is the same as on the earlier base, and it holds
with Enemy X-Ray and Enemy Boxes on. The profiled runs of the overlay and
the browser runs were not repeated after the rebase.

How often the state was derived for nothing, from temporary counters in one
`dam-walk` run of the default preset (removed before the commit): of 3.66
million scene triangles through `gfx_sp_tri1`, 10.7% derived it for a real
state change and 20.7% only for a flag on a slot the combiner does not
sample; of 1.34 million rectangle and overlay triangles (HUD text, fills,
vectors), 10.3% and 89.7%. With the cone on, 95.5% of 4.30 million.

**What was not changed, and why.** The rest of the overlay's price is the
generic triangle path doing its work for 576 triangles a ring, so nothing in
the overlay itself is wrong. Two things would cut it further and were left:

- The Hardware pacing estimate at the top of `gfx_sp_tri1` (inherited) is a
  quarter of the overlay's time and, in the scene, about 0.06 ms of the
  function's own time plus 0.04 ms in `fminf` and `fmaxf` a frame at Dam
  (one profiled run, of 1.33 ms on the render thread), whether or not
  `tickhz=hw` is on. It feeds a gameplay setting and the `GE_HWCAL`
  calibration, so changing it was its own task: FORK-112 now skips it on
  frames nothing reads and makes it cheaper on the others.
- A vertex writer for the overlay that bypasses `gfx_sp_tri1` would save
  most of the remainder, by copying that function's vertex layout, counters
  and the estimate into a second place. Not worth that for a debug overlay
  that is off by default; normal play's overlay calls cost 0.010 ms a frame.

**Checks** (2026-11-30, Windows 11, the final sources):

- `GE_TRIHOIST_CHECK=1` over twelve runs (Cradle, Dam, Jungle and
  four-player Temple, each with the `default`, `cone` and `matched`
  presets): 4 to 12 million reusable triangles derived again a run, 1.6 to
  8.6 million of them reusable only since this change, 0 mismatches. In
  four-player Temple 8.6 of 10 million were newly reusable.
- `GE_GLSHADOW_CHECK=1` in the same runs: 23 to 345,937 queries answered
  from memory, 1 to 7 asked of the driver, 0 mismatches.
- Pictures: `GE_SHOT=600` screenshots of both builds in the three smoke
  scenarios with the cone on, six frames each. All 18 frames are the same
  file in both builds. One first-pass frame of the unchanged build (Temple,
  frame 1,200) differed by one pixel, one colour step; three more runs of
  each build all gave the changed build's file for it.
- Draw counts: equal in both builds in every benchmark row above.
- `port/fast3d/` is a strict-tier gallery input: the gallery was regenerated
  with the worktree's executable, both passes verified 108 of 108 cases with
  0 changed image cells, and `verify` passes.
- The 64-bit static checks in the `goldeneye` container: `lp64_diagnostics.py
  gate` compiled all 376 files of `build/lp64/gate` and all 419 of
  `gate-video`; `narrowing --check` (0), `unprototyped --check` (3, all
  allowed) and `lp64_pointer_types.py check` (121, as pinned) pass.
  `lp64_casts.py check` (24, all allowed) and `lp64_overlays.py check
  --no-defects` (0 defects) pass on the host.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `test_gl_queries.py` and `test_bench.py` pass. The worktree's Windows
  build links (`worktree_build.py`).
- The browser build compiles and links (`web_build.py video`), before and
  after; its figures are under Measured.
- Not run: the Linux, macOS and 64-bit Windows builds; the comparison
  builds' picture digests (`lp64_equiv.py`); a play session.

After the rebase onto the wallhack (2026-12-01, the rebased sources):

- `GE_TRIHOIST_CHECK=1` and `GE_GLSHADOW_CHECK=1` over sixteen hidden runs
  (Cradle, Dam, Jungle and four-player Temple, each with the `default`,
  `wallhack`, `cone` and `matched` presets): 4 to 12 million reusable
  triangles derived again a run, 1.6 to 8.7 million of them reusable only
  since this change, 0 mismatches; 23 to 345,937 state queries answered from
  memory, 1 to 7 asked of the driver, 0 mismatches. With Enemy X-Ray and
  Enemy Boxes on, 3.3 to 8.7 million triangles a run were newly reusable.
- The X-ray span (FORK-110) and the kept state: nothing the derivation
  computes reads `gfx_ge_xray` (the capture test that does is made for each
  triangle after it), and an X-ray batch puts the blend and depth state
  back to what the backend last set, which is what the kept state holds.
- Pictures: `GE_SHOT=600` screenshots of `d1d19f71` and the rebased build
  in the three smoke scenarios with the `wallhack` preset and with `cone`,
  six frames each, hidden windows. 35 of 36 frames are the same file in
  both builds. Cradle's frame 3,600 with the wallhack differed by one
  pixel, one colour step, in one run of the changed build; three more runs
  of each build all gave the unchanged build's file for it. Draw counts
  with the wallhack on are those FORK-110 records (222 at Dam, 389 at
  Cradle).
- The gallery was regenerated with the rebased worktree's executable: both
  passes verified 108 of 108 cases with 0 changed image cells, and `verify`
  passes.
- The 64-bit static checks in the `goldeneye` container: `gate` compiled
  all 380 files of `build/lp64/gate` and all 423 of `gate-video`;
  `narrowing --check` (0), `unprototyped --check` (3, all allowed) and
  `lp64_pointer_types.py check` (121, as pinned) pass, and there
  `test_ads.sh` (with `test_dyn.sh` and `test_text_extra.sh`),
  `test_wardrobe.sh` and `test_harness_widths.sh` pass at 32 and 64 bits.
  On the host `lp64_casts.py check` (24, all allowed), `lp64_overlays.py
  check --no-defects` (0 defects), `bright-builds-check.ts all` (0
  findings), `settings_placement.py`, `settings_reset.py`,
  `test_gl_queries.py` and `test_bench.py` pass.
- Not run after the rebase: the browser build and its figures, the profiled
  runs, and what was not run before.

**Late loads:** none to audit. The change adds no asset, texture, shader,
pass, file read or GL object and does not move when one loads; it removes
repeated lookups of state that is already loaded.

**Shared hooks for later merges:** `gfx_sp_tri1` is inherited. The fork's
edits there are the reuse test (`ts_hoisted`, with `ts.comb_tex` stored
beside the kept state), a `ts_applied++` in each of the five places the
derivation sets GL state, the comparison after the state is stored, and
`gfx_tri_hoist_checked` above the function. An upstream change to the reuse
test or to what the derivation computes must keep the check's comparison in
step: a new kept field is compared there, and a new GL state call counts in
`ts_applied`. A span that draws its batches with other GL state, as Enemy
X-Ray's does (FORK-110, `gfx_xray.inl`), must put back the state the backend
last set before the next batch: a reused triangle sets none.

**Sources:** [gfx_pc.cpp](../port/fast3d/gfx_pc.cpp) (`gfx_sp_tri1`,
`gfx_tri_hoist_checked`), `GE_TRIHOIST_CHECK` in
[port_console_env.h](../port/src/port_console_env.h), and the check's place in
[the benchmark guide](../scripts/port/benchmarks.md#smoke-check-for-a-render-change).

**Input idioms:** no menu, prompt or setting was added.
