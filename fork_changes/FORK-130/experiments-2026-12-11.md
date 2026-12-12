# Rendering audit: the first three experiments, 2026-12-11

A page of [FORK-130](../FORK-130.md), the rendering performance audit. The
[census](census-2026-12-11.md) ranked the leads; this page takes its first
three: the level reflection cube, Tone Mapping's mip chains and the pistol
arm. Each is behind a switch that restores the old path, was measured alone
and together against the build from before, and has its pictures compared
with the old path's.

Two of the three leave the picture exactly as it was. The first changes it in
rare frames; the owner saw the changed frame
beside the old one and kept the change (2026-12-12).

## Method

- **Machine and runs:** as the census: the development laptop (Windows 11,
  i7-10870H, RTX 3070 Laptop), the 32-bit Windows game from this worktree,
  `bench.py run --hidden --gpu`, 1920x1080, the `default` preset, the
  owner's HD texture pack linked in (`--pack`). Hidden runs compare Render
  ms, Game ms and GPU ms; their frame times are bounded by the driver's
  thread and are given for the direction only.
- **Builds:** `before` is this worktree's game as it stood when the census
  was taken (a copy of the executable, kept for the session). The rest are
  the final executable with switches: `after` (all three on), `off` (all
  three switched off), and `cube`, `grade` and `arm` (one on, two off),
  given as `--build cube=IronSights.exe@GE_GRADE_MIPS=0,GE_ARM_MEMO=0` and
  the like, so that one executable gives every column.
- **One session:** 90 runs, six builds over five scenarios, three repeats,
  interleaved, 21 minutes. Every run was quiet (16 to 25% of the machine in
  use). A cell is the median of three with their range. The pistol arm was
  measured again after its last change (36 runs, 16 to 23%).
- **`off` is `before`:** with the three switches off the final executable
  reads as the build from before in every cell, inside the runs' ranges, so
  the switches restore the old cost.
- **Draw batches** are equal in every column of every scenario (122.5,
  170.3, 245.3, 155.2, 187.1 a frame).
- **Pictures:** `GE_SHOT=300` with `GE_EXPOSURE_DT=0.016667`, a fixed step
  for Auto Exposure added for this (it follows the clock otherwise, and no
  two runs' pictures match). A bench run plays the same ticks each time, so
  frames are compared byte for byte: 13 frames a run. The floor, two runs
  of the same build: identical on Streets and four-player Temple and in
  most pairs on Dam and Cradle; one Dam pair differed in one frame by 1
  pixel of 1 level, one Cradle pair in one frame by up to 3 levels, and
  one Depot pair (rockets in the air) by 2 pixels of 1 level.

## Summary

| Experiment | What it saves | Picture | Verdict |
| --- | --- | --- | --- |
| 1. The level cube waits for a glass triangle | 0.09 to 0.24 ms of Render ms, 0.04 to 0.5 ms of GPU time and 0.8 to 2.8 ms of the 99th percentile frame wherever no glass is on screen | changed in rare frames where glass is on screen | kept by the owner's decision, 2026-12-12 |
| 2. Tone Mapping's mip chains stop where they are read | 0.07 to 0.10 ms of GPU time a view, 0.26 with four views | identical | winner |
| 3. The pistol arm's same-every-frame answers are kept | 0.02 to 0.05 ms of Game ms with a pistol held | identical | winner, a small one |

All three together, against the build from before:

| Scenario | Render ms | Game ms | GPU ms | 99th pct frame ms | 1% low fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dam walk | 0.57 to 0.55 | 0.30 to 0.28 | 1.13 to 1.09 | 4.58 to 4.73 | 154 to 152 |
| Streets fight | 0.79 to 0.65 | 0.33 to 0.29 | 1.55 to 1.08 | 7.43 to 4.48 | 104 to 150 |
| Cradle fight | 1.12 to 0.87 | 0.37 to 0.30 | 1.80 to 1.22 | 7.69 to 4.76 | 116 to 178 |
| Depot rockets | 0.89 to 0.68 | 0.43 to 0.43 | 1.74 to 1.38 | 7.09 to 5.20 | 118 to 165 |
| Temple, four players | 0.92 to 0.82 | 0.73 to 0.70 | 1.90 to 1.63 | 5.22 to 4.06 | 176 to 230 |

Dam's last two columns are inside its runs' ranges (4.52 to 5.16 before,
4.46 to 4.93 after; 144 to 161 and 141 to 159).

## 1. The level cube waits for a glass triangle

**The lead.** Glass Reflections (FORK-066) builds the level's reflection
cube, six views of the placed rooms, once a frame. The game opens a glass
span around every glass prop and windowed door it submits, in each of its
passes, and the cube was built as the first span opened, whether or not a
triangle of it survived clipping and culling. The census found it built in
all twenty missions on routes that drew no glass.

**The change** (`gfx_glass_span` and `gfx_sp_tri1` in
[gfx_pc.cpp](../../port/fast3d/gfx_pc.cpp)). A span now only notes that the
cube is owed (`s_GeGlassCubeDue`), and the first see-through triangle of it
to survive clipping and culling builds it (`gfx_glass_cube_now`), by the
blender bits that `gfx_sp_tri1` itself reads to send a triangle to the
glass pass (`gfx_glass_tri_needs_cube`). Nothing between a span's opening
and its triangles places a room, so that cube is the one the opening would
have built. It applies where the rooms are captured and never replayed
(`room_cache=0`, the PC default); with `room_cache=2` a prop's list may be
mid-capture or mid-walk at its first triangle, and the cube is built at the
opening as before. The shiny gun's span builds it as before.
`GE_GLASS_CUBE=0` restores the old path and `GE_GLASS_CUBE=check` counts
what waiting changed.

**Measured alone** (`cube` against `before`):

| Scenario | Render ms | GPU ms | cube ms | 99th pct frame ms | 1% low fps |
| --- | ---: | ---: | ---: | ---: | ---: |
| Dam walk | 0.57 (0.57-0.59) to 0.55 (0.54-0.59) | 1.13 to 1.16 | 0.069 to 0.029 | 4.58 to 4.55 | 154 to 151 |
| Streets fight | 0.79 (0.79-0.87) to 0.65 (0.65-0.66) | 1.55 to 1.15 | 0.157 to 0 | 7.43 to 4.65 | 104 to 149 |
| Cradle fight | 1.12 (1.09-1.14) to 0.88 (0.87-0.91) | 1.80 to 1.29 | 0.092 to 0 | 7.69 to 4.88 | 116 to 168 |
| Depot rockets | 0.89 (0.88-0.89) to 0.69 (0.68-0.69) | 1.74 to 1.45 | 0.093 to 0 | 7.09 to 5.27 | 118 to 161 |
| Temple, four players | 0.92 (0.92-0.93) to 0.83 (0.83-0.83) | 1.90 to 1.86 | 0.082 to 0 | 5.22 to 4.40 | 176 to 213 |

- The cube's own section is the small part. After a cube the interpreter
  derives its whole state again, and the `scene` section falls with it:
  0.77 to 0.45 ms on Streets, 0.98 to 0.53 on Cradle, 1.07 to 0.85 on
  Depot.
- A profiled pair on Cradle (before against all three on): `roc_env_cube`
  0.178 ms of the render thread to nothing, the retained draws under it
  0.140 to nothing, and time inside the graphics driver's library, on all
  threads, 3.64 to 2.82 ms.
- **Dam, where glass is on screen in a third of the frames,** gains least:
  the cube is built in 1,201 of 3,904 frames, Render ms falls 0.02 and GPU
  time does not fall (1.13 to 1.16, beyond the range).
- **Unexplained:** with the cube not built, the Tone Mapping section reads
  0.02 to 0.09 ms higher in every scenario (0.53 to 0.62 on Streets) and
  Dam's `scene` 0.04 higher. The passes' work is the same; it may be how
  the timer charges work in flight or how the GPU clocks itself under less
  load. The totals are what the table gives.

**The check** (`GE_GLASS_CUBE=check`, ten scenarios, hidden). No span's
inputs moved between its opening and its triangle, and no glass triangle
was drawn while a cube was owed. Streets, Cradle, both Cradle guns, Depot,
Temple, Control and Frigate built no cube at all; Archives and Facility
built one in 3,904 frames (so did Bunker, and Silo none, in a run of their
own). On Dam, of 1,201 cubes:

| | Cubes |
| --- | ---: |
| built at the frame's first span that could build one, as before | 219 |
| built at a later span, from the same rooms, places, view and fog | 519 |
| built later, a room's place worked out again this frame (float rounding) | 452 |
| built later, drawing another number of rooms | 11 |
| built later, another view, fog, planes or sky | 0 |

A cube takes each captured room at the place last worked out for it. A
cube built later in the frame therefore has this frame's place for a room
drawn in between, where the old cube had last frame's, the same place to
within rounding; and it has a room that was first placed, or captured
again, in between, which the old cube lacked until the next frame.

**The pictures.** Streets, Cradle and four-player Temple: 13 of 13 frames
identical. Depot: identical but for its floor pixel. Dam: 11 of 13
identical. One frame (600) differs in one guardhouse pane: 3,539 pixels,
1,257 of them by more than 2 levels, 20 at most, the pane 2.3 levels
darker on average with the new path. One more frame differs in 2 pixels by
1 level, which is no more than Dam's floor. The side-by-side of frame 600
went to the owner; ROM-derived pictures are not kept in Git.

**Verdict.** The largest gain of the three, and the only one that changes
a picture: in about one frame in 350 on Dam a pane reflects a room one
frame sooner than it did, and in about one in nine a few pixels move by a
level. By the audit's own rule that goes to the owner before it lands:
the owner was sent frame 600, old beside new with the difference
brightened, and answered "Keep it" (2026-12-12). It is on by default, and
`GE_GLASS_CUBE=0` restores the old path.

**Not done:** the same wait for the shiny gun's span (Richer Reflections),
and for `room_cache=2`. A cube built once and kept while the camera stands
still. Dam's pictures at more than 13 frames.

## 2. Tone Mapping's mip chains stop where they are read

**The lead.** Tone Mapping (FORK-082) was the largest GPU pass in 17 of 20
missions, and it barely shrank at 640x480. For each player's view it copies
the target and builds its whole mip chain (eleven levels at 1920x1080),
builds the half-size glow target's chain, and with Glow and Gun and Hands
on copies the scene before the gun and builds that chain too.

**The change** (`gl_grade_mips` in
[gfx_grade.inl](../../port/fast3d/gfx_grade.inl), `gl_exposure_lod` in
[gfx_exposure.inl](../../port/fast3d/gfx_exposure.inl)). Each chain is
built only as far as a shader reads it, by setting the texture's
`GL_TEXTURE_MAX_LEVEL` before `glGenerateMipmap`: the copy to level 5 with
Glow on (the bright pass's surroundings) and 2 without (Clarity), or to
the level Auto Exposure's meter reads when that is deeper
(`ceil(log2(longer side / 64))`, 5 at 1920x1080); the glow target to
level 4; the copy from before the gun to level 5. `GE_GRADE_MIPS=0`
builds whole chains as before. WebGL 2 has the same parameter, so the
browser build takes the change too.

**Measured alone** (`grade` against `before`):

| Scenario | Tone Mapping ms | GPU ms | Render ms |
| --- | ---: | ---: | ---: |
| Dam walk | 0.560 (0.557-0.564) to 0.480 (0.476-0.518) | 1.13 to 1.03 | 0.57 to 0.57 |
| Streets fight | 0.531 (0.522-0.562) to 0.457 (0.453-0.484) | 1.55 to 1.48 | 0.79 to 0.80 |
| Cradle fight | 0.639 (0.607-0.644) to 0.542 (0.534-0.544) | 1.80 to 1.68 | 1.12 to 1.08 |
| Depot rockets | 0.494 (0.491-0.496) to 0.419 (0.418-0.425) | 1.74 to 1.66 | 0.89 to 0.89 |
| Temple, four players | 1.414 (1.391-1.418) to 1.155 (1.132-1.162) | 1.90 to 1.65 | 0.92 to 0.91 |

The pass costs 14 to 18% less GPU time. The render thread's own time does
not move: the calls are the same in number, and the saving is the GPU's.
Most of the pass remains (0.42 to 0.54 ms a full-screen view): the two full-size
copies, the bright pass, the meter and the final pass.

**The pictures.** With this and experiment 3 on and the cube as before:
Dam, Streets, Cradle and four-player Temple 13 of 13 frames identical,
Depot identical but for its floor pixel. Alone on Dam and Depot: the same.
Again on the final build, two runs each on Dam, Cradle and Temple: Cradle
and Temple identical in every pair, Dam identical or at its floor.
With the old chains against the new under five other settings, on Cradle
and four-player Temple (whose views are a quarter the size, so the meter
reads another level): Glow off; Auto Exposure off; Glow, Auto Exposure and
Clarity off; Clarity, Sharpen, Glow and Auto Exposure at 100; Gun and
Hands off. All 130 frames identical.

**Verdict.** A winner: a GPU saving beyond the runs' range in all five
scenarios, the same pictures. It has no check mode of its own, since a
chain that stopped short of a level a shader reads would show in the
picture comparison; a new reader of a deeper level raises the constants
beside `gl_grade_mips`.

**Not done:** one copy of the target in place of two; the glow target
blurred by draws instead of mips (FORK-082 tried the like for the before
copy and it cost more). GPU time in the browser cannot be timed.

## 3. The pistol arm's same-every-frame answers are kept

**The lead.** `portWardrobeRenderNode` builds the generated forearm of each
native pistol hand from nothing every frame, for each player: 0.05 to 0.13
ms of the game thread solo and 0.21 to 0.24 with four players. The long-gun
grip already keeps its repeatable steps in a memo (FORK-075).

**The change** ([port_native_arm_memo.inl](../../port/src/port_native_arm_memo.inl),
included by [port_native_arms.c](../../port/src/port_native_arms.c);
[port_grip_memo.c](../../port/src/port_grip_memo.c)). Two of the questions
a build asks depend on the point asked about and the arm's fit alone: a
point's place on the native forearm (`paNativePoint`) and a wrist point's
skin triangle and weights (`paSurfaceSelect`, which copied the whole
4 KB fit for every point). `paMemoPoint` and `paMemoSurface` keep the
answers in the FORK-075 memo, one arm per wardrobe, hand and gun. The fit
is still worked out each frame from the hand's model, and the whole of it
(`NativeArmPose`, zeroed before it is filled) is given to the new
`portGripMemoUnder`: the same bytes as last frame keep the arm's answers,
any other bytes forget them first. The memo holds 24 arms where it held 8.
`GE_ARM_MEMO=0` asks directly, as before; `GE_GRIP_MEMO=0` and
`GE_GRIP_MEMO_CHECK=1` cover this arm as they do the grip.

**A step tried and taken out.** The wrist seam's corners (`paWristJoin`)
were kept too at first. A profiled pair showed the kept step costing what
the worked-out one did (0.017 against 0.016 ms on Cradle) or more (0.068
against 0.056 with four players): most edges are turned away by one cheap
test, and a lookup costs as much. They are asked directly again.

**Measured** (the second session, `before`, `armoff` and `after`, which
differ from each other in this switch alone):

| Scenario | Game ms before | switched off | on |
| --- | ---: | ---: | ---: |
| Dam walk | 0.31 (0.31-0.31) | 0.31 (0.30-0.31) | 0.29 (0.28-0.29) |
| Streets fight | 0.33 (0.33-0.33) | 0.33 (0.32-0.34) | 0.30 (0.30-0.31) |
| Cradle fight | 0.35 (0.35-0.36) | 0.35 (0.34-0.35) | 0.30 (0.30-0.30) |
| Temple, four players | 0.73 (0.72-0.73) | 0.73 (0.73-0.73) | 0.70 (0.70-0.70) |

Depot holds the rocket launcher, whose arms are the grip's, and does not
move (0.43). Render ms is the same with the switch on and off.

A profiled pair on the final build, the switch off against on:
`portWardrobeRenderNode` 0.108 to 0.069 ms a frame on Cradle and 0.245 to
0.222 with four players. `paNativePoint` (0.015 and 0.049) and
`paSurfaceSelect` (0.036 on Cradle; the four players' fists take no native
skin) went to lookups of 0.002 and 0.009.

**The check.** `GE_GRIP_MEMO_CHECK=1` on ten scenarios, hidden: every kept
value worked out again and compared, none different (671,440 on Cradle,
3,124,366 in four-player Temple, 544,346 on Dam). `test_grip_memo.c` has a
new case for the state (kept under the same bytes, forgotten under others
or a shorter state); `test_wardrobe_memo.c`, part of `test_wardrobe.c`,
builds each hand's pistol arm worked out, kept and handed back and
requires the same bytes of mesh and display list, then runs the check
mode; both at 32 and 64 bits.

**The pictures.** Identical, with experiment 2 above; alone on Dam and
Depot the same.

**Memory.** By its count of kept values a pistol arm holds about 20 KB and
a long-gun arm about 140 KB (an estimate from about 70 bytes a value, not
measured), so four players with both kinds stay near 1.3 MB.

**Verdict.** A winner, and a small one: 0.02 to 0.05 ms of the game thread
in the four scenarios with a pistol, beyond their ranges.

**Not done, and the larger part:** the mesh itself is still assembled each
frame: `armCopyPart` is 0.037 ms on Cradle and 0.124 with four players
after this change, most of it the wrist seam, which `armJoinCounts` and
`armJoinTriangle` each ask of `paWristJoin` for every forearm triangle
(0.061 ms with four players). Keeping a built arm's vertices and lists
between frames would take most of it; the render thread reads them a frame
later, so they would need storage that outlives the frame.

## Late loads

`late_load_audit.py` with the HD pack, all 26 stages, on the build from
before and on the final build, compared with `--compare`: 24 stages logged
the same late events by kind and name (1,545 on Dam, 1,345 on Cradle). The
two multiplayer stages Complex and Library logged one more in the build
from before, the title screen's legal page model, read as that run went
back to the title; nothing the experiments touch loads a model. No shader
compiled in play in either. The experiments make no GL object and read no
file: the cube's target, the grade's textures and the memo's storage are
made as before, the memo's on an arm's first build as FORK-075's are.

## The browser

The browser build compiles all three. Headless Chromium on the same laptop
(ANGLE on Direct3D 11, 1280x960, original textures, the `default` preset),
the final runtime against itself: `bench_web.py plan --env
GE_GLASS_CUBE=0 --env GE_GRADE_MIPS=0 --env GE_ARM_MEMO=0` for the old
paths and no switch for the new, three runs a scenario, the two played
twice in the order old, new, new, old, since a first session reads
differently from a later one (36 runs).

| Scenario | Render ms, old paths | new | Game ms, old | new | Average fps, old | new |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dam walk | 1.47, 1.49 | 1.41, 1.44 | 0.56, 0.57 | 0.55, 0.55 | 86, 86 | 87, 87 |
| Cradle fight | 2.58, 2.57 | 2.15, 2.11 | 0.57, 0.57 | 0.55, 0.55 | 79, 79 | 82, 82 |
| Temple, four players | 2.77, 2.75 | 2.38, 2.34 | 0.85, 0.83 | 0.81, 0.82 | 75, 76 | 78, 78 |

Render ms falls 0.4 to 0.5 ms on Cradle and Temple (14 to 18%) and 0.03 to
0.08 on Dam, where the two passes of each differ by 0.02 to 0.03. The 1%
low goes from 51 to 54 and 55 fps on Cradle. Draw batches are equal (94,
208, 165). The browser has no GPU timer, so Tone Mapping's part there is
not known apart from the rest; the runs were not played one switch at a
time. A phone or tablet was not measured.

## Checks run on the final sources

- `GE_GLSHADOW_CHECK=1` and `GE_TRIHOIST_CHECK=1` on the same ten
  scenarios: no mismatch (for example 419,279 queries and 8 million
  triangles on Cradle).
- In the build container, at 32 and 64 bits: `test_wardrobe.sh`,
  `test_ads.sh`, `test_pose_lab.sh`, `test_harness_widths.sh`; and
  `test_pose_lab.py`.
- The 64-bit gate over three trees (399, 443 and 441 files, none failed),
  `narrowing --check`, `unprototyped --check` and the pointer types check.
- The hand gallery, regenerated with the final executable: both passes
  verified 108 of 108 cases, 0 changed image cells; `verify` and
  `test_hand_gallery.py` (31 tests) pass.
- On the host: `test_bench.py`, `test_bench_profile.py`,
  `test_perf_markers.py`, `test_gl_queries.py`, `perf_markers.py` (16
  markers in 6 files), `lp64_casts.py check`, `lp64_overlays.py check
  --no-defects` (1,662 sites, all reviewed), the settings checks, the
  inventory and What's New checks, and the Bright Builds checks (no
  finding; the arm's memo code and its test are in files of their own
  because `port_native_arms.c` and `test_wardrobe.c` were at the length
  limit).
- Not run: the Linux, macOS and 64-bit Windows games (compiled by the gate,
  not played); a visible window; a weak or non-NVIDIA GPU; `room_cache=2`;
  Richer Reflections on. The build was installed for the owner to play
  before it landed (2026-12-12); what that play covered is not recorded
  here.

## Taking it again

```sh
python scripts/port/bench/bench.py run --hidden --gpu --repeats 3 --pack <the HD pack> --preset default --scenario dam-walk --scenario streets-fight --scenario cradle-fight --scenario depot-rockets --scenario temple-4p --build "off=build_win/IronSights.exe@GE_GLASS_CUBE=0,GE_GRADE_MIPS=0,GE_ARM_MEMO=0" --build after=build_win/IronSights.exe
```

One column for each experiment alone switches the other two off after the
`@`. The check modes and the picture comparison are in
[the guide](../../scripts/port/benchmarks.md#comparing-pictures). The run
folders, the results files and the `before` executable were deleted when
the session ended; this page is the record.
