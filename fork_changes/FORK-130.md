# FORK-130 — Rendering audit: GPU time by pass, slowest-frame attribution, the baseline census and the first experiments

**Status:** implemented on 2026-12-11 at the owner's request, as the first
two stages of a rendering performance audit. Stage 1 is the instruments the
audit needs before it measures anything; stage 2, the same day, is the
baseline census, [a page of its own](FORK-130/census-2026-12-11.md), with
two changes to the benchmark runner that it showed were needed (item 7).
Built for 32-bit Windows and run hidden on the development laptop. Nothing
a player sees or plays changes in those two stages: the timer runs only
when `GE_GPUPROF` is set, and the rest is benchmark tooling and
measurements. The census ends with the leads, and the first three were
tried the same day ("The first experiments" below, with
[a page of their own](FORK-130/experiments-2026-12-11.md)): two leave the
picture as it was, and the third, the largest gain, changes it in rare
frames; the owner saw the side-by-side and kept it (2026-12-12). The
owner then had the build installed to play and said to land all three
(2026-12-12). See Validation for what was and was not run.

**Inherited behaviour:** upstream has no GPU timing. The fork's benchmark
suite (FORK-085) and samplers (FORK-087) measure processor time only, and
FORK-087 listed GPU time per render pass as not done. The reflection cube
had a timer of its own (`GE_ENVCUBE_TIME`, FORK-058). The profile report
gave a run's whole window, with no view of its slowest frames. The scenarios
held each stage's own weapon, and none drew explosions.

**Now:**

1. **GPU time by render pass**
   ([gfx_gpuprof.inl](../port/fast3d/gfx_gpuprof.inl)). `GE_GPUPROF=<file>`
   keeps one `GL_TIME_ELAPSED` query open from a frame's start to its end
   (they cannot nest). Each backend entry that draws names its section
   (`gl_gpuprof_mark`): `scene` (the ordinary triangle path), `rooms` (the
   retained room draws), `clear`, `resolve`, `copy`, `bloom`, `env`,
   `envcube`, `glint`, `glass`, `grade`, `xray`. A mark for another section
   closes the open query and opens the next, so a run of draws of one kind
   is one query; the reflection cube, which draws rooms through the ordinary
   entries, holds its section until it ends. Results are read four frames
   late and kept in memory, one row a frame (frame, tick, stage, queries
   used, marks dropped, nanoseconds a section), and written once at the
   benchmark's end or at exit. A frame has 512 queries; `GE_GPUPROF_MAX`
   sets the rows kept (default 200,000). Desktop GL 3.3 only: the browser
   build prints that it has no timer and stays off. `GE_ENVCUBE_TIME` is
   off while it runs.
2. **`bench.py run --gpu`** sets the variable for every run, reads each
   run's `gpu.csv` over the measured tick window, and adds `gpu_ms` and
   `gpu_<section>_ms` to the results and a second table to each scenario's
   report (`bench_metrics.gpu_metrics`, `bench_report.gpu_table`).
3. **The slowest frames** (`bench_profile.py --slow 0.01`): for each
   profiled run, what its slowest 1% of frames cost by function against all
   of its frames, with the ticks they are at. Slow frames come from the
   run's `frames.csv`; samples are charged to them by game tick, each slow
   tick taken with `--slow-pad` ticks either side (default 1), since the
   render thread draws a tick behind the game.
4. **Scenarios.** A scenario's `env` gives its runs `GE_` variables of
   their own. New: `cradle-rcp90` (the RC-P90 held, `GE_BENCH_WEAPON=14`)
   and `depot-rockets` (the rocket launcher, 25: explosions, smoke and
   scorch marks close to the camera); one picture of each run showed its
   gun in hand. `bench.py run --scenarios FILE` reads scenarios and presets
   from a copy, so a temporary preset no longer means editing the committed
   file.
5. **The `default` preset now measures the game as it ships.** A run sets
   `GE_WINDOW`, and every run with that set starts with Tone Mapping and
   Baked Lighting off (`portGraphicsCaptureDefaults`, FORK-082) unless its
   own `midas.ini` turns them on. The preset was empty, so every `default`
   figure recorded since FORK-082 was taken without those two. It now holds
   `tone_mapping=1` and `baked_lighting=1`. Earlier `default` figures in the
   inventory do not compare with later ones; before-and-after pairs within
   one entry are unaffected, since both sides ran the same way. The browser
   runner drops `GE_WINDOW`, so its `default` runs already had both on.
6. **End hooks** ([port_profile.c](../port/src/port_profile.c)).
   `portProfileAtEnd` registers a function and `port_bench.c` runs the
   registered ones when a benchmark ends, before it leaves the process
   without running exit handlers. The GPU timer writes its file from one.
   They are in `port_profile.c` because `stock.py` copies that file and
   `port_bench.c` into every reference build, so a build from before this
   change still links.
7. **A run is laid out as an install is** (stage 2, the same day). Each run
   folder now gets `Data/shaders_base.txt` from beside the executable
   (`bench_plan.SHADER_LIST`), the shipped list the game compiles while a
   stage loads. Until then a benchmark run had no list, so it compiled each
   shader program at its first draw, in play, which a player's game does
   not: every 1% low and 99th percentile figure recorded before this had
   those compiles in it, and they do not compare with later ones. `bench.py
   run --pack FOLDER` hard-links a texture pack's files into each run's
   `Data/TexturePacks` (as `late_load_audit.py` does), so a run can draw
   the HD textures the owner plays with; without it runs draw the original
   textures, as before. A preset line `texture_pack=0` turns the pack off
   for one preset of a `--pack` session.

**Why the timer is harness-only.** Reading a timer query is a question to
the driver in a per-frame path, which `AGENTS.md`'s Render performance rule
forbids in play, and it has a price: on Cradle with the `default` preset
(hidden, three repeats of one executable with and without the variable)
Render ms went from 1.08 to 1.11, beyond the runs' range of 1%, and the
99th percentile frame from 7.21 to 7.55 ms; the frame rate, bounded by the
swap in a hidden run, stayed at 268. So a `--gpu` run gives GPU figures and
is never compared with an untimed run.
`AGENTS.md` names it as the rule's one exception and tells a new pass to
name its section.

**Measured: the change with the timer off** (2026-12-11, Windows 11,
i7-10870H, RTX 3070 Laptop, 1920x1080, hidden runs; "before" is commit
`8b13754a` built by `stock.py --ref HEAD --name before`, "after" this
change; `bench.py run --smoke --hidden`, three repeats, medians; no other
game ran beside any of the 36 runs, processor use across the machine 16%
median, 19% highest):

| Preset | Scenario | Render ms, before | after | Game ms, before | after | Average fps, before | after | Draws, both |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| default | cradle-fight | 1.06 | 1.07 | 0.33 | 0.34 * | 273 | 272 | 245 |
| default | dam-walk | 0.54 | 0.54 | 0.30 | 0.30 | 330 | 331 | 122 |
| default | temple-4p | 0.90 | 0.90 | 0.72 | 0.72 | 248 | 247 | 187 |
| matched | cradle-fight | 0.83 | 0.84 | 0.30 | 0.30 | 406 | 409 | 245 |
| matched | dam-walk | 0.45 | 0.45 | 0.25 | 0.25 | 473 | 474 | 122 |
| matched | temple-4p | 0.76 | 0.76 | 0.53 | 0.53 | 421 | 418 | 187 |

\* beyond the runs' own range: 0.333 (0.332 to 0.336) against 0.337 (0.334
to 0.337), four thousandths of a millisecond, in a figure the change adds
no code to. Nothing else moved beyond its range. The `default` rows are the
new preset, with Tone Mapping and Baked Lighting on in both builds.

Three profiled runs of each build (Cradle, `default`, `GE_PROFILE` at 4,000
samples a second, `bench_profile.py`): the render thread cost 1.77 to 1.82
ms a frame before and 1.80 to 1.82 after. The largest differences in a
pair were 0.02 to 0.05 ms and changed sign between pairs: `gl_ret_draw`,
which gained a mark, read 0.135 to 0.181 ms before and 0.150 to 0.175
after, `gfx_sp_tri1` 0.493 to 0.518 and 0.490 to 0.514. Nothing the
profiles can tell from the runs' own range.

**First findings** (the same day and machine, hidden, `--gpu`). All twenty
solo missions with the `fight` route and the `default` preset, one run
each, a temporary scenarios file; milliseconds a frame:

| Mission | Draws | Render ms | GPU ms | scene | envcube | resolve | grade |
|---|---:|---:|---:|---:|---:|---:|---:|
| dam | 121 | 0.58 | 1.08 | 0.343 | 0.066 | 0.061 | 0.582 |
| facility | 68 | 0.31 | 0.98 | 0.198 | 0.051 | 0.065 | 0.640 |
| runway | 149 | 0.65 | 1.26 | 0.489 | 0.069 | 0.063 | 0.610 |
| surface | 110 | 0.39 | 1.00 | 0.245 | 0.051 | 0.063 | 0.619 |
| bunker1 | 74 | 0.32 | 0.97 | 0.210 | 0.049 | 0.063 | 0.625 |
| silo | 88 | 0.43 | 1.01 | 0.262 | 0.063 | 0.065 | 0.592 |
| frigate | 106 | 0.61 | 1.02 | 0.332 | 0.075 | 0.065 | 0.529 |
| surface2 | 110 | 0.40 | 1.01 | 0.240 | 0.051 | 0.064 | 0.633 |
| bunker2 | 88 | 0.33 | 0.92 | 0.264 | 0.057 | 0.062 | 0.518 |
| statue | 143 | 0.67 | 1.13 | 0.397 | 0.076 | 0.064 | 0.569 |
| archives | 66 | 0.29 | 0.87 | 0.226 | 0.059 | 0.063 | 0.505 |
| streets | 170 | 0.81 | 1.50 | 0.714 | 0.112 | 0.065 | 0.588 |
| depot | 138 | 0.79 | 1.26 | 0.506 | 0.092 | 0.063 | 0.575 |
| train | 106 | 0.44 | 1.03 | 0.288 | 0.054 | 0.063 | 0.600 |
| jungle | 166 | 0.81 | 1.17 | 0.419 | 0.056 | 0.063 | 0.610 |
| control | 89 | 0.40 | 1.04 | 0.312 | 0.059 | 0.064 | 0.584 |
| caverns | 117 | 0.55 | 1.19 | 0.538 | 0.058 | 0.064 | 0.516 |
| cradle | 245 | 1.09 | 1.74 | 0.944 | 0.091 | 0.061 | 0.621 |
| aztec | 91 | 0.42 | 1.06 | 0.348 | 0.082 | 0.065 | 0.537 |
| egypt | 105 | 0.52 | 1.06 | 0.327 | 0.065 | 0.065 | 0.581 |

`clear` was 0.014 to 0.015 and `glint` 0.010 or less in every mission;
`rooms`, `copy`, `bloom`, `env`, `glass` and `xray` were nothing. No frame
ran out of queries (a Dam frame of an earlier run used 29 at most). These are single
hidden runs: they rank the passes, and the audit's census will repeat them.

1. **Tone Mapping is the largest GPU cost in 17 of the 20 missions**, 0.51
   to 0.64 ms a frame, between a third (Cradle) and two thirds (Facility)
   of all GPU time. Streets, Caverns and Cradle spend more on `scene`. It is mostly
   not a cost of pixels: on Cradle it took 0.42 ms at 640x480 and 0.61 at
   1920x1080 (two runs each, the two within 0.01 ms of each other), for
   6.75 times the pixels.
2. **The benchmark's `default` preset had left that pass out** since
   FORK-082, with Baked Lighting (item 5 under Now).
3. **`scene` follows the draw count more than the window:** 0.20 ms at 68
   draws to 0.94 at 245, and on Cradle 0.76 ms at 640x480 against 0.94 at
   1920x1080.
4. **On PC the rooms are drawn through the interpreter every frame.**
   `[display] room_cache` is 0 by default off the Xbox
   (`s_CfgRoomCache`, `port/src/video.c`, inherited), and every run logged
   `room_cache=0`; `tools/midas_ini_help.txt` gives its default as 2 (also
   inherited, and not corrected here, since which of the two should change
   is the audit's question). The retained rooms are built all the same, for
   the reflection cube. `GE_ROOMCACHE=2` switches one executable for a
   comparison.
5. **A hidden frame is bounded by presenting it.** In the 36 smoke runs the
   swap took 1.6 ms a frame with `matched` and 2.5 to 3.1 ms with
   `default`, nearly the same in every scenario, and the frame lasted the
   swap plus about 0.25 ms, while the GPU's own work on Dam was 1.08 ms. So
   a hidden run's frame rate hardly moves when the render thread's work
   does; Render ms, Game ms and GPU ms are what it can compare. What bounds
   a visible frame is not known from these runs.
6. **The slowest frames of the rocket run** (`depot-rockets`, one profiled
   run at 4,000 samples a second, `bench_profile.py --slow 0.01`: 36 frames
   of 7.6 to 17.0 ms against a median of 4.06, 921 samples). The
   reflection cube (`roc_env_cube`, with `gl_ret_draw` under it) cost 2.06
   ms a frame there against 0.195 over all frames, and `gfx_run_dl` 3.86
   against 0.89. The run also logged ten `ge: late load: shaders` lines of
   3.4 to 6.9 ms, at ticks the slow frames are at (364, 430, 454, 737,
   757). **Corrected in stage 2:** those compiles were the benchmark's own
   doing. The run folder had no shader list at all (item 7 under Now); with
   the shipped list beside it the same run logs `89 from shaders_base.txt`,
   compiles them while loading and logs no shader line in play. The
   reflection cube's figure stands.
7. **No route draws glass.** `glass` was nothing in all twenty missions
   (1.9 ms in all of one earlier Dam run), so Glass Reflections has no
   scenario yet. A scenario started beside glass would need a position
   (`GE_SPAWNXYZ`).
8. **A window larger than the desktop is not made at that size:** a
   `3840x2160` run on the 1920x1080 laptop gave the 1080 run's GPU figures
   (1.63 against 1.72 ms).

These are leads for the audit's later stages, not changes made here.

**Stage 2: the baseline census**
([census-2026-12-11.md](FORK-130/census-2026-12-11.md)). The game as it
stands on the same laptop, hidden runs: stock 1.0.2b against the 32-bit and
64-bit games, GPU time by pass in all twenty missions with the HD texture
pack, thirteen settings changed one at a time, a processor profile and the
slowest frames of six scenarios, the late-load audit of all 26 stages, and
the browser build. It replaces the single-run table above, corrects two of
the first findings and adds the larger ones:

- **Finding 6's shader compiles were the benchmark's** (item 7, corrected
  above).
- **Finding 5, restated:** a hidden frame waits on the graphics driver's
  own thread, not on the present alone. That thread takes 2.1 to 3.3 ms a
  frame at `default`, 0.8 to 0.9 of it presenting the hidden window (the
  same in stock) and the rest the driver's work for the game's commands,
  which the shipped settings make two to three times `matched`'s.
- **Glass Reflections costs most where it shows nothing:** 0.07 to 0.19 ms
  of Render ms, 0.11 to 0.47 ms of GPU time and 1 to 2.6 ms of the 99th
  percentile frame on routes that draw no glass pane, since a submitted
  glass prop builds the level cube whether or not its triangles survive.
  This is why the cube showed in every mission of finding 1's table.
- **Tone Mapping** is paid for each player's view: 1.43 ms of GPU time in
  four-player Temple.
- **The first-person arm mesh is rebuilt every frame** on the game thread,
  0.05 to 0.13 ms solo and 0.21 to 0.24 with four players, more than half
  of what the fork's game code adds to stock's with the features off.
- **The HD pack's folder is listed on the render thread every 300 frames**
  (`hd_textures::beginFrame`), which shows in Dam's and Temple's slowest
  frames.
- **The room cache** (finding 4) takes 0.10 to 0.21 ms off Render ms and
  150 draw batches off Cradle, and worsens the slowest frames.
- **The browser's renderer costs 2.4 to 3.0 times Windows's** on the same
  laptop (Render ms 1.5 to 2.7 against 0.55 to 1.11), the display list
  interpreter alone 1.0 to 1.8 ms a frame, and the level cube 0.3 to 0.6.

The page has the tables, the method (which runs were left out for a busy
machine, and what a hidden run can and cannot compare), the ranked leads
and what was not measured.

**The first experiments**
([experiments-2026-12-11.md](FORK-130/experiments-2026-12-11.md)). The
census's first three leads, each behind a harness switch that restores the
old path, measured alone and together against the build from before (90
hidden runs in one session, every one quiet), with its pictures compared
frame by frame with the old path's:

- **The level cube waits for a glass triangle** (`GE_GLASS_CUBE=0` for the
  old path, `=check` to count what waiting changed; FORK-066). A glass
  span no longer builds the cube as it opens; the first see-through
  triangle of it to survive clipping and culling does. Where no glass is
  on screen: Render ms 0.79 to 0.65 on Streets, 1.12 to 0.88 on Cradle,
  0.89 to 0.69 on Depot's rockets and 0.92 to 0.83 in four-player Temple;
  the 99th percentile frame 7.4 to 4.7, 7.7 to 4.9, 7.1 to 5.3 and 5.2 to
  4.4 ms. On Dam, with glass on screen in a third of the frames, 0.57 to
  0.55. **It changes the picture in rare frames:** of Dam's 1,201 cubes,
  11 draw another number of rooms than the old path's would have and 452
  have a room's place worked out again (float rounding); of 13 compared
  frames one shows a guardhouse pane 2.3 levels darker on average (20 at
  most) and one differs in 2 pixels by 1 level. The other four scenarios'
  frames are identical. The owner was sent the old and new frame side by
  side and decided to keep the change (2026-12-12).
- **Tone Mapping's mip chains stop where they are read**
  (`GE_GRADE_MIPS=0`; FORK-082). The pass's GPU time falls 14 to 18%:
  0.56 to 0.48 ms on Dam, 0.64 to 0.54 on Cradle, 1.41 to 1.16 with four
  views. Render ms does not move. Every compared frame is identical.
- **The pistol arm's same-every-frame answers are kept**
  (`GE_ARM_MEMO=0`; FORK-075's memo, which now holds 24 arms and keeps an
  arm's values under the bytes of its fit, `portGripMemoUnder`). Game ms
  0.31 to 0.29 on Dam, 0.33 to 0.30 on Streets, 0.35 to 0.30 on Cradle and
  0.73 to 0.70 in four-player Temple. `GE_GRIP_MEMO_CHECK=1` compared
  every kept value in ten scenarios with none different, and every
  compared frame is identical. The wrist seam was kept at first and taken
  out again: kept, it cost what it cost worked out.

With all three on, against the build from before: Render ms 0.57 to 0.55
(Dam), 0.79 to 0.65 (Streets), 1.12 to 0.87 (Cradle), 0.89 to 0.68 (Depot)
and 0.92 to 0.82 (Temple); GPU ms 1.13 to 1.09, 1.55 to 1.08, 1.80 to
1.22, 1.74 to 1.38 and 1.90 to 1.63; draw batches equal. With all three
switched off the final executable reads as the build from before.

**Marking a performance refactor** (owner decision, 2026-12-11). A place
where code is restructured for speed carries `/* PERF(FORK-NNN): what
changed, why, and the switch that restores the old path */`, in the
original game's files as much as the fork's, and its entry names the
file. [perf_markers.py](../scripts/port/perf_markers.py) lists them and
fails on a marker that names no entry, names one without a file, or sits
in a file its entry does not name
([test](../scripts/port/test_perf_markers.py)); the pre-commit hook and
CI's tests job run it, and `AGENTS.md`'s Render performance section has
the rule. The markers so far are in
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp) (the cube),
[gfx_grade.inl](../port/fast3d/gfx_grade.inl) (the mip chains),
[port_native_arms.c](../port/src/port_native_arms.c) with
[port_native_arm_memo.inl](../port/src/port_native_arm_memo.inl),
[port_grip_memo.c](../port/src/port_grip_memo.c) and
[port_grip_memo.h](../port/include/port_grip_memo.h) (the arm). None is
in a file of the original game yet.

**Comparing pictures.** `GE_EXPOSURE_DT=<seconds>`
([gfx_exposure.inl](../port/fast3d/gfx_exposure.inl)) gives Auto Exposure
a fixed step in place of the clock, read once and off unless set, so that
two bench runs' `GE_SHOT` frames can be compared byte for byte;
[the guide](../scripts/port/benchmarks.md#comparing-pictures) has the
method and the floor found (identical frames run to run on three
scenarios, a pixel or a level or three on two).

**Not done:** GPU timing in the browser build
(`EXT_disjoint_timer_query_webgl2` reads through other calls, and only
after the page has yielded). A scenario with a crowd of guards: the
generated routes cannot gather one. A split of `scene` into world, gun and
HUD: batches are flushed on state changes, so the split needs a tag carried
from the display list to the flush. The buffer swap's GPU side: the queries
close before it.

**Per-frame driver queries:** with `GE_GPUPROF` unset, none: each mark is
one test of a flag, and no query object is made. With it set, one
`glGetQueryObjectui64v` for each query of the frame four frames back,
which is the instrument.

**Late loads:** none to audit. Without `GE_GPUPROF` the change makes no GL
object and loads nothing. With it, 2,048 query objects are made at the
first frame.

**Shared hooks for later merges:** in inherited
[gfx_opengl.cpp](../port/fast3d/gfx_opengl.cpp): the include, a call in
`gfx_opengl_start_frame` and one in `gfx_opengl_end_frame`, and one
`gl_gpuprof_mark` line each in `gfx_opengl_draw_triangles`,
`gfx_opengl_clear_framebuffer`, `gfx_opengl_resolve_msaa_color_buffer`,
`gfx_opengl_copy_framebuffer`, `gl_ret_draw` and
`gfx_opengl_resolve_n64_aa`. The fork's pass files carry their own marks
(`gfx_bloom.inl`, `gfx_screen_env.inl`, `gfx_glint.inl`, `gfx_glass.inl`,
`gfx_grade.inl`, `gfx_xray.inl`). A new pass adds a section to the enum and
its name beside it, and marks its entry; one that draws through
`draw_triangles` or the retained draws holds its section instead.
The experiments' hooks, each marked `PERF(FORK-130)`: in
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp), `s_GeGlassCubeDue` beside the
glass span's state, the functions before `gfx_glass_span` and its body,
one line in `gfx_sp_tri1` after `ge_tris_drawn++`, one after the glass
face test and one in the frame's reset; in
[gfx_grade.inl](../port/fast3d/gfx_grade.inl), `gl_grade_mips` in place
of three `glGenerateMipmap` calls and a level argument to
`gl_grade_prepare`; in [gfx_exposure.inl](../port/fast3d/gfx_exposure.inl),
`gl_exposure_lod` split out of `gl_exposure_update` and the fixed step;
in [port_native_arms.c](../port/src/port_native_arms.c), the include of
[port_native_arm_memo.inl](../port/src/port_native_arm_memo.inl) (the
three `paMemo` functions and `paNativeBuild`; a file of its own only
because `port_native_arms.c` is at the length limit, and a strict-tier
gallery input) and, in `portWardrobeRenderNode`, the zeroed fit and the
call of `paNativeBuild` in place of `portArmMeshBuildJoinedSurface`. All
are fork files.

**Sources:** [gfx_gpuprof.inl](../port/fast3d/gfx_gpuprof.inl),
[port_profile.c](../port/src/port_profile.c),
[port_bench.c](../port/src/port_bench.c),
[bench.py](../scripts/port/bench/bench.py),
[bench_metrics.py](../scripts/port/bench/bench_metrics.py),
[bench_report.py](../scripts/port/bench/bench_report.py),
[bench_profile.py](../scripts/port/bench/bench_profile.py),
[bench_plan.py](../scripts/port/bench/bench_plan.py),
[scenarios.json](../scripts/port/bench/scenarios.json),
[the census](FORK-130/census-2026-12-11.md),
[the experiments](FORK-130/experiments-2026-12-11.md),
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp),
[gfx_grade.inl](../port/fast3d/gfx_grade.inl),
[gfx_exposure.inl](../port/fast3d/gfx_exposure.inl),
[port_native_arms.c](../port/src/port_native_arms.c),
[port_native_arm_memo.inl](../port/src/port_native_arm_memo.inl),
[port_grip_memo.c](../port/src/port_grip_memo.c),
[port_grip_memo.h](../port/include/port_grip_memo.h),
[test_grip_memo.c](../scripts/port/test_grip_memo.c),
[test_wardrobe_memo.c](../scripts/port/test_wardrobe_memo.c),
[perf_markers.py](../scripts/port/perf_markers.py),
[the arm contracts](../scripts/port/arm_rendering.md),
`GE_GLASS_CUBE`, `GE_GRADE_MIPS`, `GE_ARM_MEMO`, `GE_EXPOSURE_DT`,
`GE_GPUPROF` and `GE_GPUPROF_MAX` in
[port_console_env.h](../port/src/port_console_env.h), and
[the guide](../scripts/port/benchmarks.md#gpu-time-by-pass).

**Validation** (2026-12-11, Windows 11, the final sources on `8b13754a`):

- The timer: `--gpu` runs of all twenty missions and the two new scenarios
  completed and wrote 3,900 rows each; sections sum to `gpu_ms`; no frame
  dropped a mark. The same scenario at 640x480 gave lower `scene`, `grade`
  and `resolve` figures than at 1920x1080, and two runs of each size agreed
  within 0.01 ms in `gpu_ms`.
- `GE_GLSHADOW_CHECK=1` and `GE_TRIHOIST_CHECK=1` with the timer on, four
  hidden runs (Cradle, Dam, four-player Temple, `depot-rockets`): 47,488 to
  90,688 state queries answered from memory, 10 to 14 asked of the driver, 4
  to 10 million reusable triangles derived again, 0 mismatches of either
  kind.
- `port/fast3d/` is a strict-tier gallery input: the gallery was
  regenerated with the worktree's executable, both passes verified 108 of
  108 cases with 0 changed image cells, and `verify` passes.
  `test_hand_gallery.py` (31 tests) passes.
- `python scripts/port/test_bench.py` (65 tests) and
  `test_bench_profile.py` (19 tests) pass, with new tests for the GPU log,
  its table, a scenario's environment, the committed scenarios, the
  slowest frames and their attribution. One older test,
  `test_a_mac_run_keeps_its_home_and_icon_cache_in_its_folder`, failed on
  a Windows host before this change (it built a Mac path with the host's
  separators); it now uses `PurePosixPath` and passes. `test_gl_queries.py`
  passes; it scans state queries, and a timer query's reading is not one.
- The 64-bit static checks in the `goldeneye` container: `lp64_diagnostics.py
  gate` compiled all 399 files of `build/lp64/gate`, all 443 of
  `gate-video` and all 441 of `gate-mingw`; `narrowing --check` (0),
  `unprototyped --check` (3, all allowed) and `lp64_pointer_types.py check`
  (121, as pinned) pass, and there `test_ads.sh`, `test_wardrobe.sh` and
  `test_harness_widths.sh` pass at 32 and 64 bits. On the host
  `lp64_casts.py check` (24, all allowed) and `lp64_overlays.py check
  --no-defects` (0 defects) pass.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `settings_placement.py`, `settings_reset.py`, `whats_new.py` and
  `fork_inventory.py` pass. The worktree's Windows build links
  (`worktree_build.py`), and so does the "before" build with this
  checkout's `port_bench.c` and `port_profile.c` copied in.
- The browser runtime compiles and links with the change (`web_build.py
  video --link-opt 0`); there the timer is compiled out to a message, and
  each mark is the same test of a flag. Stage 2 ran it in a browser.
- Not run: the Linux, macOS and 64-bit Windows games (the three 64-bit
  trees were compiled, not linked or played), so the timer itself has run
  only on NVIDIA's Windows driver; a browser before and after (stage 2
  played the browser build, without a before build); a visible run; a
  play session. All figures here are from hidden runs.

- Stage 2: `test_bench.py` (66 tests, one new for the shader list and
  the pack link) and `test_bench_profile.py` (19) pass, and the Bright
  Builds checks report no finding. The census's own runs are its
  validation of `--pack` and the shader list: the ten profiled runs whose
  logs were read each logged the list's programs compiled ahead of use (89;
  87 in two of them), and the late-load audit of all 26 stages with the
  pack found no shader compiled in play. Four-player Temple compiles one
  the list lacks, during the warm-up (the census, section 6). The
  64-bit reference (`stock.py --arch x64`) and stock 1.0.2b built and ran;
  stock's build needs the generated assets, which a linked worktree lacks,
  so they were copied from the main checkout for the build and removed.
  The browser runtime built (`web_build.py video`) and played 51 runs in
  headless Chromium, which is the browser run of the stage 1 marks that
  was owed; the timer is always off there. No before build was played in
  the browser, so the marks' cost there is not measured. No
  game source changed in stage 2, so the gallery, the 64-bit gate and the
  state checks above were not run again.

- The experiments (2026-12-11 and 12, the final sources on `8b13754a`,
  before `main` was merged in; [the page](FORK-130/experiments-2026-12-11.md) has each
  figure). Measured: 90 hidden runs in one session and 36 more for the
  arm, all quiet, draw batches equal, the three switches off reading as
  the build from before. Check modes on ten scenarios: `GE_GLASS_CUBE=check`
  (no span's inputs moved, no glass triangle without its cube),
  `GE_GRIP_MEMO_CHECK=1`, `GE_GLSHADOW_CHECK=1` and `GE_TRIHOIST_CHECK=1`,
  no mismatch. Pictures: 13 frames a run compared byte for byte on five
  scenarios, and Tone Mapping under five more settings on two; identical
  or at the run-to-run floor for the mip chains and the arm, and changed
  in one Dam frame of thirteen for the cube. Late loads: all 26 stages
  with the pack, before against after, the same events in 24 and one
  fewer in two (a title screen model). The browser: 36 runs, the final
  runtime with the old paths against the new, Render ms 14 to 18% lower
  on Cradle and four-player Temple. The gallery regenerated with 0
  changed cells; the wardrobe, ADS and Pose Lab harnesses at 32 and 64
  bits, the 64-bit gate over three trees and the host checks pass. Not
  run: a visible window, another GPU, the Linux, macOS and 64-bit Windows
  games, `room_cache=2` and Richer Reflections. The build was installed
  for the owner to play before it landed; what that play covered is not
  recorded here.
- After `main` was merged in (`924e83e5`, which had added FORK-125 to
  FORK-129; 2026-12-12), on the merged tree's Windows build: Dam, Cradle
  and four-player Temple played once each with the old paths, with the
  cube alone on its old path, with the new paths and with every check
  mode. The frames repeat what was found before the merge (13 of 13
  identical with the mip chains and the arm changed; Dam's frame 600
  and 2 pixels of frame 1500 differ with the cube), the check modes
  report no mismatch, and the old and new paths log the same late
  loads. The 64-bit gate compiled all 401, 446 and 444 files of its
  three trees, with `narrowing` (0), `unprototyped` (3, allowed) and the
  pointer types (121, as pinned) passing; the gallery was regenerated
  with 0 changed image cells; and the wardrobe, ADS, Pose Lab and
  harness-width harnesses, the bench and marker tests, `lp64_casts.py`,
  `lp64_overlays.py`, the settings checks and the Bright Builds checks
  were run again and pass. The benchmark figures above were not taken
  again on the merged tree.

The run folders, the reference builds and the results files of every stage
were deleted after the runs; these figures and the two pages are the
record.

**Input idioms:** no menu, prompt or setting was added.
