# FORK-130 — Rendering audit: GPU time by pass, slowest-frame attribution, the baseline census and five rounds of experiments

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
(2026-12-12). A second round followed the same day at the owner's word
("The second round" below, with
[a page of its own](FORK-130/experiments-2026-12-12.md)): it takes stalls
out of play at the price of a longer load, and changes no picture. The
owner had that build installed to play as well and said to land it
(2026-12-18). A third round followed at the owner's word that day ("The
third round" below, with
[a page of its own](FORK-130/experiments-2026-12-18.md)): the browser
builds its retained twin programs at startup, and HD textures are sharp
the first time they are drawn. The HD part changes pictures: the owner
was sent the side-by-side, had the build installed to play, and said to
land it with the HD change (2026-12-18). A fourth round, on the
browser's leads only at the owner's word (2026-12-19, "The fourth round"
below, with [a page of its own](FORK-130/experiments-2026-12-19.md)), is
the first to make a steady frame faster: the browser build instruments a
tenth of the functions it did for its pauses, and its renderer takes 29
to 35% less processor time; with Emscripten's assertions off as well, at
the owner's word (2026-12-19), 33 to 40% less. The owner said to land
it the same day; a preview of the site was served for a play, and
whether it was played is not recorded. A fifth round the same day ("The
fifth round" below, with
[a page of its own](FORK-130/experiments-2026-12-19-b.md)) found that
outlined HUD text was 42 to 68% of the triangles drawn in a frame and
writes an outline's copies from its first: the browser's renderer takes
5 to 19% less processor time and the Windows game's 2 to 15%. The owner
had the build installed to play and said to land it (2026-12-19); the
installed game's log shows one start and one load of Dam, and what was
looked at, there or in the browser preview, is not recorded. See
Validation for what was and was not run.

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

**The second round**
([experiments-2026-12-12.md](FORK-130/experiments-2026-12-12.md),
2026-12-12). Four more of the census's leads and one finding. None of it
changes a steady frame: Render ms, Game ms, GPU ms and draw batches read
the same before and after in six scenarios. It takes long frames out of
play, and a stage's load grows by 38 ms in the median stage and 106 at
most:

- **A thread made in a stage's second hidden frame** (`GE_LOAD_THREAD=0`
  leaves it out; Windows only; FORK-090's warm-up frames). The finding:
  with NVIDIA's Windows driver the first thread a process makes once it is
  drawing stalls the next two presents for about 135 ms, whoever makes it
  and whatever it does, with or without the HD pack; one made in a hidden
  frame after the load's uploads costs nothing measurable and no later
  thread stalls. FORK-090 had this as a driver stall on newly uploaded
  textures; the threads that met it were the HD pack's read workers,
  started at the first image read in play. In a tour of all 26 stages, 17
  had a frame of 100 to 155 ms before; after, every stage's worst frame
  is 4.8 to 10.2 ms. Why the driver does it is not known, and it was seen
  only with hidden windows, as every run here is.
- **HD images uploaded with the load** (`GE_HD_AHEAD=0` for the old path,
  `=check` to read each adopted image again and count differences;
  FORK-053, FORK-090). Every image the prefetch has read gets its texture
  and mip levels in the stage's first hidden frame, up to 96 MB, and a
  texture's first whole draw adopts it; it was uploaded in the frame that
  first drew it. Uploads during a tour's play, summed over 26 stages: 672
  ms to 141. The slowest frame of a walk or fight: 55.8 to 8.4 ms (Dam),
  19.3 to 10.5 (Streets), 18.2 to 9.5 (Jungle), 13.1 to 11.4 (Depot's
  rockets); the 1% low frame rate 156 to 191, 145 to 193, 167 to 202 and
  163 to 175. Price: the load (the upload line reads 30 to 230 ms a
  stage) and 12 to 27 MB more private memory at the peak, with the
  32-bit build's address space unchanged; textures no draw has asked for
  are the first to go when the 128 MB HD budget is passed. Every compared
  frame is identical and no adopted image differed.
- **The pack folder listed on a thread of its own** (`GE_HD_SCAN=0`,
  `=check`). The look for a changed pack, every 300 frames, took 0.85 to
  1.5 ms of a frame on the render thread; the thread is started with the
  pack. 104 listings made both ways, none different.
- **The multiplayer shader** (`0000000001082108 10000000`) is the 90th
  line of [shaders_base.txt](../tools/shaders_base.txt): every
  multiplayer match compiled it in its first frames, 4.5 ms in
  four-player Temple.
- **Losers and leads set aside,** with their figures on the page: the room
  cache on PC (`room_cache=2`) now lowers the frame rate 5 to 26% and
  worsens the slowest frames, since it builds the level cube every frame,
  so the default stays 0 and
  [the settings help](../tools/midas_ini_help.txt), which said 2 and
  "faster", was corrected; drawing each uploaded texture once during the
  load changed nothing and was removed; the arm's built mesh kept between
  frames was not attempted (at most 0.04 ms of the game thread, which
  does not bound a Windows frame); the images the prefetch does not know
  (4 to 44 a stage, read in the background) are still read in play.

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
[port_grip_memo.h](../port/include/port_grip_memo.h) (the arm), and, from
the second round, [hd_texture_ahead.cpp](../port/fast3d/hd_texture_ahead.cpp),
[hd_texture_ahead.h](../port/fast3d/hd_texture_ahead.h),
[hd_texture_import.inl](../port/fast3d/hd_texture_import.inl),
[hd_textures.cpp](../port/fast3d/hd_textures.cpp),
[hd_textures.h](../port/fast3d/hd_textures.h),
[hd_texture_prefetch.h](../port/fast3d/hd_texture_prefetch.h) and
[port_late_loads.c](../port/src/port_late_loads.c). None is in a file of
the original game yet.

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

**Late loads:** the instruments have none to audit: without `GE_GPUPROF`
they make no GL object and load nothing, and with it 2,048 query objects
are made at the first frame. The second round moves work from play to the
load on purpose (above); its audit of all 26 stages logged nothing new.

**The third round**
([experiments-2026-12-18.md](FORK-130/experiments-2026-12-18.md),
2026-12-18). The three leads the second round left: the browser's
renderer cost, the HD images a load does not know, and a visible-window
measurement. Again no steady frame changes; Render ms, Game ms and draw
batches read the same before and after on Windows and in the browser.

- **Browser: the retained twins join the startup batch**
  (`GE_WEB_TWINS=0` leaves them out; FORK-025, FORK-090). The finding:
  the browser's parallel shader batch built the interpreter's programs
  only, so the level reflection's cube compiled each program's retained
  twin at its first use, in play: five compiles on Streets (285 to 300 ms
  in a minute, 85 ms the longest), two on Jungle, one on Depot. The batch
  issues a finished program's twin into the same window of eight
  (`gl_ret_program_build` split into `gl_ret_program_issue` and
  `gl_ret_program_finish`). No shader compiles in play in four scenarios;
  the slowest frame's work goes from 178 to 16-19 ms on Streets and 96 to
  15 on Jungle; Depot's and Cradle's loads are 80 to 100 ms shorter,
  since capturing their rooms built twins too. Price: startup shader
  preparation 120-128 ms to 207-256 with the browser's shader cache warm,
  and 1.0 s to 2.1 in a new profile. Captured frames show no
  change: 47 of 52 are equal in two sessions each way, and the other five
  differ between sessions of one path as well.
- **The explosion's HD images belong to the effects** (no switch;
  FORK-053). Its 28 fire and smoke images were in the pack's scope only
  as the targets of remaps, so they had no group and every stage read
  them in the background at its first explosion. A remap gives its image
  the group of its `source` now. A stage's load is 29 to 56 ms longer and
  makes 8 to 9 MB more textures in five scenarios.
- **The install's own HD list** (`GE_HD_LEARN=0` for the old path, or a
  file to keep the list in; `Data/hd_prefetch.txt`; FORK-053, FORK-090).
  An image the load did not read is written there and read with the
  stage's next load. Most were images the load had read: two cache
  entries of the renderer with the same contents ask for one image, and
  the second read it again; a line asks for one more texture of such an
  image, up to four. Images read in play, 26 stages toured: 65, then 10
  on a second visit; Streets' fight 16 to 0. Price: Streets' load 33 ms
  and 16 MB of textures more, a tour's median stage 20 to 28 ms.
- **These two change pictures and buy no frame time.** A texture is HD at
  its first draw where it was drawn from the original image until a
  background read came in. Against the build before, 9 and 10 of 13
  frames differ on Depot's rockets (every explosion) and 4 and 7 on
  Streets; Temple and Jungle are identical. The 1% low and the slowest
  frame are within the runs' range in 54 runs. This is the owner's to
  decide, with two frames side by side.
- **One more shader:** `0000000001080108 10000200` is the 91st line of
  [shaders_base.txt](../tools/shaders_base.txt); a new browser profile's
  first mission compiled it in play (37 to 39 ms on Dam).
- **The browser runner** keeps each run's game log and, with `GE_SHOT`, a
  hash of each captured frame (FORK-085). A browser `GE_SHOT` frame was
  black until now: the capture read `GL_RGB`, which WebGL refuses
  (`gfx_sdl_maybe_screenshot` in
  [gfx_sdl3.cpp](../port/fast3d/gfx_sdl3.cpp), browser build only).
- **Losers and leads set aside,** with their figures on the page: the
  room cache in the browser changes Render ms by -22% (Dam), -6%
  (Cradle), +26% (Streets) and +13% (four-player Temple) and lengthens
  loads by half, because its replay makes more calls into WebGL than the
  interpreter it replaces and builds the level cube every frame, so the
  default stays 0; the profile's other costs (the interpreter at 1.9 ms
  of a 4.1 ms frame, the HUD's rectangles, the attribute calls at a
  change of program) were sized and not acted on; the visible-window
  measurement was not made, since it needs the machine free.

**The fourth round**
([experiments-2026-12-19.md](FORK-130/experiments-2026-12-19.md),
2026-12-19). The owner asked for the browser's leads only.

- **The finding:** the browser build pauses the game where it stands to
  hand the page its event loop (Asyncify), and a function that can be on
  the stack at a pause is instrumented for it. The linker assumed a pause
  could sit under any call through a function pointer, so 1,842 of the
  runtime's 3,727 functions were instrumented, the display-list
  interpreter among them (`gfx_sp_tri1` tested the pause state in 946
  places). The game pauses in six kinds of place, all near the top of its
  loop.
- **Pauses are reached by direct calls only** (FORK-024). The link says
  a pointer call never pauses (`-sASYNCIFY_IGNORE_INDIRECT=1` in
  [emscripten.cmake](../cmake/emscripten.cmake)), which leaves 167
  functions instrumented. The two pauses that did sit under a pointer
  call were the swap's: in the browser build `gfx_run` calls the swap by
  name, its `gfx_wapi` entry is empty, SDL's own pauses are off and the
  swap makes the same pause itself. Old path:
  `web_build.py video --asyncify-indirect`
  (`-DGE_WEB_ASYNCIFY_INDIRECT=ON`), a build option since the
  instrumentation is made at link time.
- **Figures,** headless Chrome 158 on ANGLE's Direct3D 11, 1280x960, four
  scenarios, 12 sessions of 8 runs with 11 runs left out as disturbed:
  Render ms 1.39 to 0.99 on Dam, 1.61 to 1.11 on Streets, 2.12 to 1.49 on
  Cradle and 2.34 to 1.53 in four-player Temple (-29 to -35%); Game ms
  -7 to -9%; the 1% low 6 to 11% higher; loads 3 to 10% shorter; draw
  batches equal; `ProjectMidas.wasm` 5,031,060 to 4,173,911 bytes. The
  new sources linked the old way read as the build before in every
  figure. A profile has the interpreter at 1.67 ms a frame in Temple
  where it was 2.83.
- **Pictures:** the same. Streets' 13 frames are equal in four sessions;
  the frames that differ on Dam, Cradle and Temple differ between two
  sessions of one runtime as well (ten sessions of Dam: 11 frames equal
  in all, two that vary in 6 to 84 pixels with either runtime).
- **The check that keeps it true:** a pause under a pointer call is not
  saved, and the game would resume in the wrong place.
  [web_asyncify.py](../scripts/port/web_asyncify.py), run by every
  `web_build.py video`, reads the linked runtime and fails when a
  function in the function table can reach a pause by direct calls,
  unless
  [web_asyncify_reviewed.txt](../scripts/port/web_asyncify_reviewed.txt)
  has it with the places it can wait and why none of them pauses (23
  functions: SDL's own, two thread entries the port never runs, and
  callbacks that read the ROM, whose reply is posted before it is
  awaited). Its `stacks` mode checks recorded pauses the same way;
  17,941 pauses of a first start, Dam and four-player Temple are on six
  stacks of direct calls. `AGENTS.md` has the rule.
- **Emscripten's assertions are off in the shipped runtime** (owner
  decision, 2026-12-19, given the figures and the price).
  `-sASSERTIONS=0` with the pause check kept (`asyncify-asserts`) takes
  Render ms to -33 to -40% in all (Dam 0.93, Streets 1.04, Cradle 1.39,
  Temple 1.41), shortens loads by 19 to 28% and leaves no model read
  over 3 ms in play (56 in the 24 runs before): with them on, every
  WebGL call went through a JavaScript wrapper that checked the pause
  state. The price: an abort says less, and the runtime no longer
  refuses a pause that arrives through a JavaScript import. Old path,
  and the build to reproduce an abort with: `web_build.py video
  --assertions` (`-DGE_WEB_ASSERTIONS=ON`). The runtime as built, played
  against the old link on a shared machine: Render ms -36 to -42%, loads
  -21 to -32%, draws equal, pictures the same.
- **The browser runner** plays another runtime on one site
  (`MIDAS_BENCH_RUNTIME`), records the stack at each pause
  (`MIDAS_BENCH_YIELDS=1`), keeps captured frames on request
  (`MIDAS_BENCH_KEEP_SHOTS=1`) and leaves `failure-log.txt` with the
  page's errors when a run fails (FORK-085).
- **Leads,** sized on the page and not acted on: the interpreter (1.7 to
  1.9 ms a frame), calls out to the browser (0.7 to 0.8), the HUD's
  rectangles (0.48 in a four-player match) and Baked Lighting's bake
  (0.15).

**The fifth round**
([experiments-2026-12-19-b.md](FORK-130/experiments-2026-12-19-b.md),
2026-12-19). The owner asked for the browser leads the fourth left.

- **The finding:** outlined HUD text (FORK-056) repeats each glyph round
  a ring, 32 copies at 1280x960, 40 at 1080p and 72 at 2160p, and each
  copy went through `gfx_sp_tri1` twice. A counting build put the copies
  at 198 to 904 a frame in four scenarios (1,922 at most): 42 to 68% of
  every triangle drawn. The fourth round's "HUD rectangles" were these.
- **An outline's copies are written from the first**
  ([gfx_pc.cpp](../port/fast3d/gfx_pc.cpp), `gfx_text_ring_*` and the
  loop in `gfx_draw_rectangle`). The first copy goes through
  `gfx_sp_tri1` as before; if that wrote exactly its two triangles to
  the vertex buffer, each further copy is that block with its six
  positions put in: the same floats, counters and buffer flushes.
  Anything else and the glyph goes the long way. Old path:
  `GE_TEXT_RING=0`. Check mode: `GE_TEXT_RING=check`, `ge: textring:`
  lines. All builds.
- **A program is not sent border flags it already holds** (browser,
  FORK-024; [sampler.cpp](../port/web/sampler.cpp) and
  `web_border_pushed` in
  [gfx_opengl.cpp](../port/fast3d/gfx_opengl.cpp)). Both tiles' flags
  went to the program at every sampler change and change of program.
  Each program now remembers what it was last sent. Old path:
  `GE_WEB_BORDER=0`. Check mode: `GE_WEB_BORDER=check` reads the
  program's value back where a send is skipped, `ge: webborder:` lines.
- **Browser figures,** headless Chrome 158 on ANGLE's Direct3D 11,
  1280x960, eight sessions of eight runs, none left out. Render ms, the
  runtime of `fcc9d3b7` against this round's: Dam 0.92 to 0.86 (-7%),
  Streets 1.01 to 0.93 (-8%), Cradle 1.40 to 1.33 (-5%), four-player
  Temple 1.43 to 1.16 (-19%). The outline alone: -2, -7, -3 and -15%;
  the flags alone: -5, -3, -3 and -3% (beyond the runs' range on Dam
  and Cradle). Game ms, draws (94, 133, 208, 165), loads and the 1% low
  are the same. Profiles: the main thread 3.75 to 3.34 ms a frame in
  Temple and 3.48 to 3.24 in Cradle, `gfx_sp_tri1` itself 0.642 to
  0.328 and 0.669 to 0.581, `uniform3fv` 0.021-0.044 to 0.001-0.005.
- **Windows figures,** the smoke benchmark, hidden, 1920x1080 with the
  owner's HD pack, 36 runs: Render ms on the default preset Cradle 0.86
  to 0.82 (-5%), Dam 0.52 to 0.51 (-2%), four-player Temple 0.82 to
  0.71 (-14%); on the matched preset 0.83 to 0.80, 0.46 to 0.45 (both
  within the runs' range) and 0.77 to 0.65 (-15%). The frame rate does
  not move (the render thread does not limit it), nor do Game ms or
  draws.
- **Pictures:** the same. On Windows every compared frame of the old
  path, the new and the check mode is equal but one Streets frame of one
  run (5 pixels by 1 level, away from text), which eight further runs
  did not show again. In the browser Streets is equal in every session
  and the other three differ only as two runs of one path do (1 or 2
  pixels by 1 level in Temple).
- **Leads,** sized on the page and not acted on: the arm mesh in a
  four-player match (0.2 ms a frame, under the arm contracts), a vertex
  array object for each program (0.06 ms, every pass to go through),
  `bufferData` (0.09 to 0.16) and what is left of the interpreter (1.1
  to 1.6).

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
The second round's hooks, each marked `PERF(FORK-130)`: in
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp), a declaration of
`ge_hd_ahead_drop` and its call in `gfx_texture_cache_clear`; in
[hd_texture_import.inl](../port/fast3d/hd_texture_import.inl),
`ge_hd_upload_ahead`, `ge_hd_ahead_drop` and `ge_hd_adopt`, a `whole`
argument and a `Found::ahead` case in `ge_hd_try_import`, and in
`ge_hd_start_frame` the call and the budget's starting figure; in
[hd_textures.cpp](../port/fast3d/hd_textures.cpp), the block after
`note_used` in `lookup` and the `Scan` functions before `beginFrame`,
which calls `scan_periodic` and `scan_start`; in
[hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp),
`name_of` and `take_ready`; in
[port_late_loads.c](../port/src/port_late_loads.c), `portLateLoadWarming`,
`lateWarmThread` and its call in `portLateLoadHideFrame`;
`hd_texture_ahead.cpp` in the `ge_hd_textures` library's list in
`CMakeLists.txt`. All are fork files; `boss.c` and the game's own files
are not touched.
The third round's hooks, each marked `PERF(FORK-130)` but for the pack's
group and the capture's format, which are fixes: in inherited
[gfx_opengl.cpp](../port/fast3d/gfx_opengl.cpp), `GlRetBuild`,
`gl_ret_program_issue` and `gl_ret_program_finish` in place of one
`gl_ret_program_build`, which now calls them; in
[shader_parallel.inl](../port/web/shader_parallel.inl) and
[shader_parallel.h](../port/web/shader_parallel.h), `portWebTwinWanted`,
`portWebTwinIssue`, `portWebTwinReady` and `portWebTwinFinish`; in
[shader_prewarm.inl](../port/web/shader_prewarm.inl), the `twins` list in
the batch's loop; in [gfx_pc.cpp](../port/fast3d/gfx_pc.cpp),
`ge_hd_node_lost` and its line in `gfx_release_cached_texture`; in
[hd_texture_import.inl](../port/fast3d/hd_texture_import.inl),
`ge_hd_stage_whole`, the `copies` loop in `ge_hd_upload_ahead`, the
`ge_hd_node_lost` lines where a texture is dropped and the `trust` call
that ends `ge_hd_start_frame`; in
[hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp), the
install's list (`load_learned_file`, `learn`, `trust`, the `copies`
count in `rebuild`, `find` and `take_ready`); in
[hd_textures.cpp](../port/fast3d/hd_textures.cpp), the list's path in
`portTexturePackRoot` and the `learn` call in `lookup`; in
[hd_texture_ahead.cpp](../port/fast3d/hd_texture_ahead.cpp), the waiting
textures as a multimap; in
[hd_texture_pack.cpp](../port/fast3d/hd_texture_pack.cpp), `Remap::group`;
in [gfx_sdl3.cpp](../port/fast3d/gfx_sdl3.cpp), `__EMSCRIPTEN__` beside
tvOS at the capture's read.
The fourth round's hooks, all under `__EMSCRIPTEN__` and marked
`PERF(FORK-130)`: in inherited [gfx_pc.cpp](../port/fast3d/gfx_pc.cpp),
the declaration of `gfx_sdl_web_swap_buffers_begin` and its call in
`gfx_run` in place of `gfx_wapi->swap_buffers_begin()`; in inherited
[gfx_sdl3.cpp](../port/fast3d/gfx_sdl3.cpp), `web_swap_yield`, the hint
in `gfx_sdl_init`, the `emscripten_sleep(0)` after `SDL_GL_SwapWindow`,
`gfx_sdl_web_swap_buffers_begin` and the empty `swap_buffers_begin`
entry of `gfx_sdl`; in [emscripten.cmake](../cmake/emscripten.cmake),
`GE_WEB_ASYNCIFY_INDIRECT`, `GE_WEB_ASSERTIONS` and their link options;
in [web_build.py](../scripts/port/web_build.py), `check_pauses`,
`--asyncify-indirect` and `--assertions`. The fifth round's, marked
`PERF(FORK-130)`: in inherited [gfx_pc.cpp](../port/fast3d/gfx_pc.cpp),
`gfx_text_ring_mode`, `GfxTextRing`, `gfx_text_ring_keep`, `_copy`,
`_write`, `_checked` and `_mark` before `gfx_draw_rectangle`, and its
loop over the ring, which upstream writes as two `gfx_sp_tri1` calls a
rectangle; in [gfx_opengl.cpp](../port/fast3d/gfx_opengl.cpp),
`web_border_pushed` in `ShaderProgram` and in the retained program's
record and the three arguments of `portWebSamplerSync` and
`portWebSamplerFind` at their five calls, all under `__EMSCRIPTEN__`; in
[sampler.cpp](../port/web/sampler.cpp), `samplerMode` and
`samplerChecked`. A change to what `gfx_sp_tri1` writes first for a
vertex (x, then y, turned over when the framebuffer is) makes the kept
block fail its own check, and the outline then goes the long way. An upstream
change that adds a wait to the
browser's frame, or calls the swap from a second place, meets the check.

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
[the second round](FORK-130/experiments-2026-12-12.md),
[the third round](FORK-130/experiments-2026-12-18.md),
[the fourth round](FORK-130/experiments-2026-12-19.md),
[the fifth round](FORK-130/experiments-2026-12-19-b.md),
[sampler.cpp](../port/web/sampler.cpp),
[emscripten.cmake](../cmake/emscripten.cmake),
[web_asyncify.py](../scripts/port/web_asyncify.py),
[web_asyncify_reviewed.txt](../scripts/port/web_asyncify_reviewed.txt),
[test_web_asyncify.py](../scripts/port/test_web_asyncify.py),
[web_build.py](../scripts/port/web_build.py),
[gfx_sdl3.cpp](../port/fast3d/gfx_sdl3.cpp),
[shader_parallel.inl](../port/web/shader_parallel.inl),
[shader_prewarm.inl](../port/web/shader_prewarm.inl),
[hd_texture_pack.cpp](../port/fast3d/hd_texture_pack.cpp),
[test_hd_prefetch.cpp](../scripts/port/test_hd_prefetch.cpp),
[bench-audit.mjs](../web/tools/bench-audit.mjs),
[hd_texture_ahead.cpp](../port/fast3d/hd_texture_ahead.cpp),
[hd_texture_ahead.h](../port/fast3d/hd_texture_ahead.h),
[hd_texture_import.inl](../port/fast3d/hd_texture_import.inl),
[hd_textures.cpp](../port/fast3d/hd_textures.cpp),
[hd_textures.h](../port/fast3d/hd_textures.h),
[hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp),
[hd_texture_prefetch.h](../port/fast3d/hd_texture_prefetch.h),
[port_late_loads.c](../port/src/port_late_loads.c),
[test_hd_ahead.cpp](../scripts/port/test_hd_ahead.cpp),
[shaders_base.txt](../tools/shaders_base.txt),
[the late-load guide](../scripts/port/late_loads.md),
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
`GE_HD_AHEAD`, `GE_HD_SCAN`, `GE_LOAD_THREAD`, `GE_HD_LEARN`,
`GE_WEB_TWINS` (read in the browser build only),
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

- The second round (2026-12-12, the worktree's sources on `f70dbf8b`,
  before `main`'s FORK-131 and FORK-132 were merged in;
  [the page](FORK-130/experiments-2026-12-12.md) has each figure).
  Measured: 54 hidden runs in one session, three repeats of six scenarios
  with the build from before, the final build with its switches off and
  the final build, all quiet, draw batches equal, `off` reading as
  `before`; 24 more for the room cache. Late loads: all 26 stages with
  the pack, before against after, the same 16,973 events by kind and
  name but a title screen model in two arenas. Check modes on eight
  scenarios (`GE_HD_AHEAD=check`, `GE_HD_SCAN=check`,
  `GE_GLSHADOW_CHECK=1`, `GE_TRIHOIST_CHECK=1`): no mismatch, no adopted
  image different, no listing different. Pictures: 13 frames a run on
  eight scenarios, old paths against new, identical, but for 4 pixels of
  1 level in one Dam pair that three more pairs did not repeat. Memory:
  12 to 27 MB more private bytes at the peak on Dam and Streets. A
  profile of Streets each way shows no difference in a steady frame.
  `test_hd_textures.sh` with the new
  [test_hd_ahead.cpp](../scripts/port/test_hd_ahead.cpp), the wardrobe,
  ADS and harness-width harnesses, the 64-bit gate (401, 447 and 445
  files, 0 failed; `narrowing` 0, `unprototyped` 3 allowed, 121 pointer
  types as pinned), `lp64_casts.py`, `lp64_overlays.py`, the bench,
  marker, late-load and inventory tests, the settings checks and the
  Bright Builds checks pass; the gallery was regenerated with 0 changed
  image cells. Not run: a visible window (so whether a visible game has
  the thread's stall is not known), another GPU or driver, the Linux,
  macOS and 64-bit Windows games, the browser, a custom pack and the
  Pose Lab harnesses (nothing of the arm changed). The build was
  installed for the owner to play on 2026-12-18 before it landed; what
  that play covered is not recorded here. The page says which checks
  were run before the budget's drop was added and which after.

- After `main` was merged in again (`841b013c`, which had added FORK-131
  and FORK-132; 2026-12-18), on the merged tree's Windows build: Dam,
  Streets and four-player Temple played once each with the old paths,
  the new paths and every check mode. All 13 frames of each are
  identical between the three; the check modes report no mismatch, no
  adopted image different (50 and 75 read again) and no listing
  different; no shader compiled in play. Six stages toured with the old
  paths and the new (Dam, Bunker II, Archives, Control, Runway, Train):
  the same late events, the worst frame of play 100.7 to 176.3 ms with
  the old paths and 5.7 to 9.3 with the new, uploads in play 24.5 to
  71.1 ms down to 5.1 to 10.1, loads 25 to 84 ms longer. The 64-bit gate
  compiled all 401, 452 and 450 files of its three trees, with
  `narrowing` (0), `unprototyped` (3, allowed) and the pointer types
  (121, as pinned) passing; the gallery was regenerated with 0 changed
  image cells; and the HD texture, wardrobe, ADS, ROM setup and
  harness-width harnesses, the bench, marker, late-load and inventory
  tests, `lp64_casts.py`, `lp64_overlays.py`, the settings checks and
  the Bright Builds checks pass. The second round's full sets (54
  benchmark runs, 26 stages) were not taken again on the merged tree.

- The third round (2026-12-18, the final sources on `5d33d0fa`, hidden,
  the HD pack, 1920x1080 on Windows; headless Chrome 158 on ANGLE's
  Direct3D 11 at 1280x960 for the browser). Windows: 54 timing runs in one
  session (six scenarios; the build before, the new build with
  `GE_HD_LEARN=0`, and with a list), none disturbed: Render ms, Game ms
  and draw batches equal, the 1% low and slowest frame within the runs'
  range, loads 30 to 70 ms longer in five scenarios. Three tours of all
  26 stages with `GE_HD_TRACE=1`: 65 images read in play before, 65 on a
  first visit, 10 on a second; `--compare` finds a first visit's late
  events the same but for one title glyph in the six multiplayer arenas,
  which follows the two builds' different stamps. Pictures, 13 frames of
  six scenarios against the build before: Temple and Jungle identical,
  the others different in 1 to 10 frames, as the page's table has it; two
  were looked at (an explosion and a wall, each from the original image
  before and the HD image after) and sent to the owner. The check modes
  on six scenarios: 325 adopted images read again, none different, 0
  mismatches of GL state and of hoisted triangles, no listing different.
  One Cradle frame varies from run to run in the build before as well.
  Browser: four timing sessions (old, new, new, old) of four scenarios
  and four picture sessions, with the figures above; a new profile's
  first mission compiles nothing in play with the added shader line.
  `test_hd_textures.sh` with the new
  [test_hd_prefetch.cpp](../scripts/port/test_hd_prefetch.cpp) and
  `test_harness_widths.sh` pass in the container; the 64-bit gate
  compiled 401, 452 and 450 files with 0 failed (`narrowing` 0,
  `unprototyped` 3 allowed, 121 pointer types as pinned);
  `lp64_casts.py`, `lp64_overlays.py` (1,662 sites), the bench, marker,
  late-load and inventory tests, the settings checks, Prettier on the
  runner, the web app's 308 unit tests and the Bright Builds checks pass; the
  gallery was regenerated
  with 0 changed image cells. Not run: a visible window, another GPU,
  driver or browser, a phone or tablet, the Linux, macOS and 64-bit
  Windows games, a custom pack, the wardrobe, ADS and Pose Lab harnesses
  (nothing of the arms changed). The owner's play of the installed build
  is known only from its log: one start and one load of Dam, which read
  143 images with the load and wrote four lines for Dam to the main
  folder's `Data/hd_prefetch.txt`; what the owner looked at is not
  recorded, and the browser part cannot be played in that build. The timing and
  picture sets were taken before the capture's read and the shader line
  changed; neither changes the Windows game's code (its boot compiles one
  more program), and one run of Dam with the final build read the same.

- The fourth round (2026-12-19, the sources on `67d0751a`, before the
  merge of `main`;
  headless Chrome 158 on ANGLE's Direct3D 11 at 1280x960; no Windows
  figure, since the change is the browser build's). Twelve timing
  sessions of four scenarios and two repeats over five runtimes (the
  build before, the new sources linked the old way, the new link, and
  two with assertions off), in one order and its reverse, then the new
  and the old once more; 11 of 96 runs left out because the browser's own
  waits read 5.2 to 6.9 ms in them where the rest read 4.7 to 4.8, with
  the figures above. One profiled run of each of Cradle and Temple,
  before and after. Pictures: four sessions of four scenarios and six
  more of Dam, as the page has them. The recorder over a first start,
  Dam and four-player Temple: 17,941 pauses on six stacks, each a run of
  direct calls (`web_asyncify.py stacks`). `web_build.py video` ran the
  check inside the build: 163 functions reach a pause by direct calls,
  the same 163 the linker instrumented, 23 of them called through a
  pointer and reviewed. A run with `SDL_EMSCRIPTEN_ASYNCIFY=0` shows no
  pause at the swap. On the new runtime `launcher-game-audit`,
  `room-exit-audit`, `control-transition-audit` and `touch-game-audit`
  (frame pacing: 15 held frames, 15 waits) pass, and one scenario played
  on the assembled site as it is served; `icon-stage-audit` passes in 3
  runs of 9 and on the runtime before in 2 of 4, missing a label it
  samples every 50 ms. After the owner's decision the final runtime was
  built by the tool with its check, its pauses recorded again (17,923,
  the same six stacks), the four audits run again (pass), and four
  timing and four picture sessions played against the old link, with
  two other sessions sharing the machine: the figures in the item
  above. `test_web_asyncify.py`, `test_web_spike.py`, the
  bench and marker tests, `perf_markers.py`, the inventory and What's New
  checks, Prettier on the runner, the web app's type check and 307 unit
  tests, `verify:site` and the Bright Builds checks pass. The two
  renderer files changed only under `__EMSCRIPTEN__`: the Windows game
  builds, the gallery was regenerated with 0 changed image cells, and
  the 64-bit gate compiled 401, 452 and 450 files with 0 failed
  (`narrowing` 0, `unprototyped` 3 allowed, 121 pointer types as pinned),
  with `lp64_casts.py` and `lp64_overlays.py` (1,662 sites) passing. Not
  run: a visible window, another GPU, driver or browser, a phone or
  tablet, a play by the owner, the hitch and soak audits, the ROM-free
  browser tests CI runs (launcher, room, startup, stage, touch, storage,
  filesystem, sampler), the headless browser build's smoke (it did not
  link at the round's starting commit; `6f70f70a` has since fixed it),
  the Linux, macOS and 64-bit Windows games, and the Windows benchmark
  (no code of the Windows game changed).

  On the tree merged with `main` (five commits, among them the headless
  core's link fix and the icon stage's start step; only the gallery
  conflicted) before the push: the Windows game builds and the gallery
  was regenerated with 0 changed image cells; `web_build.py video`
  passed its check on the same 163 and 23 functions; a first start, Dam,
  four-player Temple and Cradle played on the assembled site under the
  recorder with 25,828 pauses on the same six stacks, each a run of
  direct calls, Render ms 0.94, 1.49 and 1.43 and no model read over
  3 ms; `launcher-game-audit`, `room-exit-audit`,
  `control-transition-audit`, `touch-game-audit` and, with `main`'s fix,
  `icon-stage-audit` (twice) pass; the 64-bit gate compiled 401, 452 and
  450 files with 0 failed (`narrowing` 0, `unprototyped` 3 allowed, 121
  pointer types as pinned); `lp64_casts.py`, `lp64_overlays.py`, the web
  app's type check and 312 unit tests, `verify:site`, the marker,
  inventory, What's New and Bright Builds checks pass. The timing and
  picture sets were not taken again on the merged tree. Four-player
  Temple drew 164 batches a frame in that one recorded run where the
  sets before the merge read 165; that was not traced.

- The fifth round (2026-12-19, the sources on `fcc9d3b7`). Browser:
  eight timing sessions of four scenarios and two repeats (the runtime
  before, each change alone, both; one order and its reverse), 64 runs,
  none left out, no `ge: late load:` line in any; five picture sessions
  with the check modes on in one, and four more of Temple with the
  frames kept; one profiled session before and after. Windows, hidden:
  the smoke benchmark against the game of `fcc9d3b7` (36 runs), one
  profiled run of each on Temple and Streets, four scenarios at
  1280x960 with the old path twice, the new path and the check mode,
  and Streets four more times each way. Check modes: 5,600,000 outline
  copies written both ways on Windows and as many in the browser, 0
  mismatches; 3,200,000 skipped sends read back, 0 mismatches.
  On the new runtime: `web_build.py video` passes its pause check (163
  functions, 23 reviewed), `sampler-audit` (10 cases),
  `launcher-game-audit` and `touch-game-audit` pass. `render-flash-audit`,
  the real-ROM check for the fault the border flags fixed, fails 41
  seconds in on the new runtime and the same way on the runtime of
  `fcc9d3b7`: its click on Resume game is covered by the startup screen,
  after the game has drawn 240 frames. That is the audit's own fault,
  older than this round and not fixed here, so the flags' check mode and
  the pictures stand in for it. (Repaired later the same day, FORK-042,
  the audit passed two runs on this round's runtime, the largest flash
  44 cells against its limit of 100.) The Windows game builds and the hand
  gallery was regenerated with 0 changed image cells. The 64-bit gate
  compiled 401, 452 and 450 files with 0 failed (`narrowing` 0,
  `unprototyped` 3 allowed, 121 pointer types as pinned);
  `lp64_casts.py`, `lp64_overlays.py`, `test_gl_queries.py`,
  `test_hud.sh`, `test_open_fonts.sh`, `test_enhanced_fonts.sh`,
  `test_web_spike.py`, `test_perf_markers.py` and the marker, inventory,
  What's New and Bright Builds checks pass.
  Not run: a visible window, another GPU, driver or browser, a phone or
  tablet, a resolution other than those two (the outline has more
  copies at a higher one), the Linux, macOS and 64-bit Windows games,
  `room_cache=2`, the late-load audit (neither change adds or moves a
  load) and a recorded play by the owner (one start and one load of Dam
  in the installed game's log).

The run folders, the reference builds and the results files of every stage
were deleted after the runs; these figures and the six pages are the
record.

**Input idioms:** no menu, prompt or setting was added.

**On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 5):** upstream
1.1.0 broke `gfx_pc.cpp` into `gfx_pc.cpp`, `gfx_pc_internal.h` and a set of
`.inl` files, and replaced `gfx_sdl2.cpp` with `gfx_sdl3.cpp`. This entry's
`PERF(FORK-130)` markers moved with their code and are the same in number:
14 where `gfx_pc.cpp` had them (3 in `gfx_pc.cpp`, 1 in `gfx_pc_internal.h`,
6 in `gfx_tri.inl`, 2 in `gfx_rect.inl`, 2 in `gfx_texture.inl`) and 5 in
`gfx_sdl3.cpp`. The text above still names the files as `main` has them; it
is brought up to date when the branch lands.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 4):** SDL3 and
upstream 1.1.0 each brought a new way to a pause, and the check found both
(505 functions reaching a pause and 104 of them called through a pointer,
on the first link).

- **SDL3's delay.** `SDL_SYS_DelayNS` calls `emscripten_sleep` when
  `SDL_HINT_EMSCRIPTEN_ASYNCIFY` is on, and `SDL_Delay` is called from all
  over SDL. The game does not want that pause: its one hand-over a frame
  is the swap's. `portWebSwapYield` (`port/web/lifecycle.c`), called at the
  top of `main` before SDL's first call, reads what the hint was and turns
  it off at override priority; `gfx_sdl_init` takes its answer for the
  swap's own yield. With the hint off the delay waits without leaving the
  game, so the link is told it never pauses (`-sASYNCIFY_REMOVE`), from a
  new list, `scripts/port/web_asyncify_removed.txt` (a function, a bar and
  the reason; one line). `web_asyncify.py` cuts a listed function out of
  the ways to a pause, and fails when one is not in the runtime or calls
  no pause itself, so a stale line cannot stay;
  `cmake/emscripten.cmake` reads the same file. With the hint off SDL's
  message box is the page's `alert`, which gets its reviewed line.
- **`main`'s `setjmp`.** Upstream's soft reset jumps back into `main`
  (`port/src/main.c`). Emscripten then makes every later call in `main` a
  call through a table, which the link is told never pauses, and the game
  would stop at its first frame. The soft reset works on Windows only and
  says it is unavailable elsewhere (`port/src/softreset.c`), so the browser
  build compiles the `setjmp` out and `abort`s in the jump nothing reaches.
- **The second player's window.** `gfx_sdl_player_present_swap` is called
  through a pointer and reached the icon capture's pause. A page has one
  canvas: `pw_create` returns at once and the swap does nothing under
  `__EMSCRIPTEN__` (`port/fast3d/gfx_sdl3.cpp`).

`scripts/port/web_asyncify_reviewed.txt` is written anew for SDL3's names:
13 lines where `main` has 23. The check reads 4,294 functions, 143 reaching
a pause by direct calls, 13 of those called through a pointer and all 13
reviewed, 1 told to the link as never pausing (`main`: 3,753, 163, 23, 23).
`test_web_asyncify.py` has four more tests (14). A recorded run of the
three smoke scenarios (`MIDAS_BENCH_YIELDS=1`) made 25,940 pauses on 6
different stacks, every one of direct calls (`web_asyncify.py stacks`):
the frame's hand-over in `bossEntry`, the message wait's event pump, the
start-up's progress, and the icon capture.

Cost, in headless Chrome on ANGLE's Direct3D 11 (`bench-audit.mjs`, the
three smoke scenarios, three repeats, 1280x960, 2026-12-29), the branch's
runtime and `main`'s each played twice, in the order branch, `main`,
`main`, branch:

| Scenario | Render ms, `main` | branch | Game ms, `main` | branch | Draws | Load ms, `main` | branch |
|---|---:|---:|---:|---:|---:|---:|---:|
| Cradle | 1.34, 1.36 | 1.24, 1.21 | 0.50, 0.53 | 0.51, 0.50 | 208 to 203 | 99, 125 | 104, 112 |
| Dam | 0.88, 0.89 | 0.82, 0.82 | 0.49, 0.50 | 0.49, 0.51 | 94 to 96 | 127, 123 | 206, 205 |
| Temple, four players | 1.18, 1.19 | 1.04, 1.04 | 0.78, 0.78 | 0.79, 0.78 | 165 to 130 | 61, 62 | 62, 64 |

Render ms is lower on the branch in every scenario, by 7 to 12%, beyond the
runs' range; Game ms is level. The draw counts move as the desktop game's
did in UPS-003 (upstream 1.1.0's own drawing), so the figures
are of the merge as a whole and not of SDL3 alone. Dam loads 80 ms longer,
as the desktop game's does: upstream's work at load, before play. These
are headless figures on one laptop; no phone or tablet was measured.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 11):** in the
owner's sitting the browser build ran at 5 to 10 frames a second on an iPad,
menus included, and well on the Windows laptop. Upstream 1.1.0's vertex ring
(`GE_GLSTREAM`, `port/fast3d/gfx_opengl.cpp`) is the likely cause: a browser
on an Apple device draws WebGL through Metal, where the ring's
`glBufferSubData` waits for the GPU, as it did in the Mac game (FORK-093).
`GL_STREAM_DEFAULT` is now 0, a `glBufferData` a draw as `main` has it, in
the browser build as well as on Apple's platforms. One runtime serves every
device and cannot tell which it is on, and the choice costs Windows nothing:

| Browser, Dam walk | ring (1) | per draw (0) |
| --- | --- | --- |
| WebKit on the M4 Max Mac, median interval | 39.0 ms | 20.0 ms |
| the same, `run` / `swap` | 30.0 / 30.0 ms | 10.0 / 7.0 ms |
| Chrome on the Mac, the run's whole time | 29 and 28 s | 14 and 14 s |
| Chrome on the Windows laptop, mean interval | 10.74, 10.75 ms | 10.72, 10.83 ms |

WebKit is Playwright's, with one short run of each; the Chrome runs were in
the order 1, 0, 0, 1. Chrome's frame times on the Mac do not show the
difference (13 and 14 ms), only the time the run took. On the owner's second
try the iPad was faster, still slower than the published game, and touch did
not move the menu cursor.

The speed, and part of the cursor's fault, come from one more line of
upstream's: `allow_hidpi`, on for
every platform (`port/src/video.c`). The page sizes the framebuffer in the
screen's real pixels (`portWebResizeFramebuffer`), and SDL3 multiplied that
by the screen's density again, so at an iPad's density of 2 the game drew
4096x3072 for 2048x1536, with the pointer on another scale than the page's.
The line is compiled out in the browser build now, as it already was on
Apple's platforms (FORK-093). `touch-game-audit.mjs` at an iPad's size
(`MIDAS_TABLET=1`) failed on the framebuffer's size before; after, it passes
whole in Chrome on the laptop and in WebKit on the Mac. Run in Tasks 1 to 5
it would have found this: the benchmark's page has a density of 1, and so had
the laptop's sitting. The dead menu cursor had a second cause, which that
audit did not see: the page's event was one SDL3 does not listen to
([FORK-028](FORK-028.md)).

Beside the published game in WebKit on the Mac (600 ticks of the Dam walk,
mean frame interval): 19.2 and 19.0 ms published, 17.6 ms the branch at
1024x768. At 2048x1536 the branch takes 18.9 and 18.6 ms; the published
game's run at that size gave no result in three tries (not looked into), so
it is not compared there.
