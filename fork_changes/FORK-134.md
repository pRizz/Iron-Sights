# FORK-134 — macOS: Metal pipelines are built while loading, not at first draw

Numbered FORK-131 on `macos/strict` until 2026-12-20, when `main` was merged
in and its ROM setup window had that number; this entry, not then on `main`,
took the next one. Commits `8c34e13d` and `27847112` name it FORK-131.

**Status:** measured and built on 2026-12-12 on an Apple M4 Max (macOS
27.2.1), from `main` at `924e83e5`; the figures below are that state's.
The owner asked for it to be committed the same day. By then `main` was at
`f70dbf8b`: the rendering audit (FORK-130, the number this entry first
had) had landed and had changed the glint, glass and cube code this change
calls. The change was reapplied there without a conflict, rebuilt and
checked again (Validation, last item). `port/fast3d/` was strict tier, so
the commit was made on `macos/strict`, with that commit of `main` under
it, to reach `main` through a hand gallery regenerated on a machine that
could render. That gate was retired on 2026-12-20
([FORK-022](FORK-022.md)), and the branch was merged with `main` that day
to land there.
The Apple TV build is left as it was (`!TARGET_OS_TV`): nothing was
measured there.

**Inherited behaviour:** upstream has no macOS build. The fork's (FORK-093)
draws with OpenGL 4.1 core, which Apple implements over Metal. A GL program
has no Metal pipeline until it first draws, and the pipeline is for that
program with one vertex layout, one blend state and colour mask, and one
target's formats and sample count. Apple's driver builds it inside the draw
call, 5 to 41 ms each on this Mac, and macOS then keeps it in a cache for
the game's bundle identifier
(`$(getconf DARWIN_USER_CACHE_DIR)<identifier>/com.apple.metal`), so only
the first launch after an install, an update of the game or of macOS, or a
change of Anti-Aliasing, Classic Mode or HDR Output pays. The shader prewarm (FORK-057)
and the load-before-play work (FORK-090) compile every listed program while
loading but draw nothing with most of them, so on such a launch each
program's first draw was a stall in play, and the late-load audit could not
name it: no timed load event covers a draw call.

**What a first launch cost.** A cold cache without touching the player's
files: the audit runs the game from a stand-in bundle whose `Info.plist`
names an identifier never used before (`late_load_audit.py --bundle-id
example.NAME`), which gets a cache folder of its own; the same identifier
again is a later launch, and `--forget-bundle-id` deletes only that folder.
The identifiers used here were `example.pipe-*.iron-sights`; all were
deleted afterwards. All runs: default settings, original textures
(`--no-pack`), 1280x720, hidden window (`GE_WINDOW_HIDDEN=1`,
`SDL_MAC_BACKGROUND_APP=1`), the room tour of all 26 stages, each stage its
own launch sharing the one cache, so the first stage (Dam) starts with
nothing built and each later stage has what the earlier ones built, as a
player going through the missions does. "Before" is the same executable
with `GE_PIPELINES_AHEAD=0`. A long frame is a frame of play whose drawing
took 12 ms or more.

| Run | Draw calls of 1 ms+ in play | of 5 ms+ | of 12 ms+ | Long frames | holding a pipeline build | Stage loads, 26 | Warm-up at boot |
|---|---:|---:|---:|---:|---:|---:|---:|
| Before, cold | 47 / 684 ms | 42 | 26 | 38 / 790 ms | 34 / 738 ms | 1,335 ms | - |
| Before, warm | 3 / 7 ms | 0 | 0 | 1 / 12 ms | 0 | 814 ms | - |
| After, cold | 1 / 2 ms | 0 | 0 | 1 / 13 ms | 0 | 761 ms | 2,073 ms |
| After, warm | 2 / 3 ms | 0 | 0 | 2 / 27 ms | 0 | 748 ms | 29 ms |

Before, cold: 36 of the 47 draws were combiner programs into the scene, 10
were room-cache twins into the level cube and 1 was the Gun Glint's pass (8
ms when the gun first showed). The worst frames were 46 to 57 ms (Dam, Silo,
Bunker 2, Archives), where several programs first drew in one frame. Dam's
load was 368 ms against 40 ms warm: the warm-up frames (FORK-090) already
drew, and so built, what the opening view uses.

The long frames left after the change are not pipeline builds. None holds a
draw call of 5 ms or more, and each of the three spent four fifths of its
time in the buffer swap (12 to 15 ms; the Mac was in use, its load average
about 7). Another session measured on this Mac the same day, and the long
frames follow it. The same pair of audits half an hour earlier, while that
session ran games of its own (six at once at times), counted 7 and 9 long
frames, some of 100 ms, 15 of the 16 in the swap, with the same 1 and 2
draw calls of 1 ms or more. The "before" rows were taken while it launched
small programs, each of which costs a running game a frame of about 18 ms:
the 4 long frames of "before, cold" that hold no pipeline build may be
those. An earlier "before, warm" run counted 56. On a machine in use the
count of long frames is not a measure; the draw calls of 1 ms or more,
which the log attributes, are.

In combat (the benchmark's Streets firefight as the first stage on a cold
cache, same method): 25 draw calls of 1 ms or more in play, 318 ms, and 10
long frames before; 2 draw calls, 18 ms, and 1 long frame after (see "What
it leaves").

**Now:** on macOS, once the shader prewarm has compiled its programs and
whenever a stage loads (the title at boot included), the renderer draws
with every combiner program it holds, once: one triangle whose three
corners are one point, which no pixel sees, with the program's own vertex
layout and the blend state its options give it (blending on for a program
with the alpha option, as `gfx_pc.cpp` sets it), into the scene's target.
When the room cache is on, as it is at the default settings for the level
cube (Richer Reflections), each program's room-cache twin is drawn the same
way into a 4x4 target with the level cube's formats (RGBA8 and 24-bit
depth; the cube itself is first made when a gun or a pane of glass first
shows, which on Streets is in play), and into the scene when rooms are
drawn from the cache (`[display] room_cache=2`). The Gun Glint (FORK-058)
and Glass Reflections (FORK-066) passes are drawn through their own draw
functions with three zero vertices. A program is drawn again only when the
scene's target changes its colour format, sample count or depth buffer, or
a new program or twin appears; with nothing changed the call returns after
five comparisons, and during play it returns at once.

- **Cost.** On a cold cache the walk makes its 178 draws (89 programs, 87
  twins and the 2 passes) in 2.0 to 2.4 s (six launches), at boot,
  before the title. On a warm cache it takes 29 ms a launch (26 launches,
  30.4 ms at most). Dam's load on a first launch fell from 368 ms to 45
  ms, since the boot has built what its warm-up frames draw. A first
  launch therefore loads about 1.9 s longer and plays without the 0.7 s
  of stalls; it builds every listed program's pipeline, where play built
  only those the toured stages used.
- **Settings.** None in the menus. `GE_PIPELINES_AHEAD=0` leaves every
  pipeline to its first draw, as before; `GE_LOAD_AHEAD` without part 2
  (the prewarm's part) does the same.
- **What it covers.** Per program: its vertex layout, blending on or off by
  its alpha option with the renderer's one blend function, the scene's
  target as the current Anti-Aliasing, Classic Mode and HDR Output
  settings make it, and the level cube's formats. Depth and stencil state are not part of
  a pipeline here: the cold audit shows no build for them.
- **What it leaves.** (1) The decal clip's two passes that write no colour
  (FORK-077): the first bullet hole and the first scorch mark on a cold
  cache each cost one draw of about 9 ms (8.6 and 9.7 ms in the Streets
  firefight). Covering them would mean drawing all 59 blending programs on
  the list a second time with colour writes off, some 0.6 s more on a
  first launch, for two programs. (2) A program the shader list does not
  have is compiled and first drawn in play, as before: the four-player
  Temple benchmark shows one (`0000000001082108 10000000`, 11.5 ms).
  Adding it to `tools/shaders_base.txt` would cover it on every platform.
  (3) The fork's other passes with programs of their own (bloom, Enemy
  X-Ray, exposure, Tone Mapping, HDR Output) are not drawn ahead. The
  26-stage audit at default settings shows no first draw of theirs in
  play; with a setting that turns one on, a cold audit would name it as
  `pass <GL name>`, and its draw function is then added to the walk as
  the glint's was. (4) A change of Anti-Aliasing, Classic
  Mode or HDR Output during play: programs draw into the new
  target cold until the next stage loads, when the walk runs again.
- **Seeing it.** With `GE_LATELOG` set (the audit sets it), `glDrawArrays`
  and `glDrawElements` are timed during play and one of 1 ms or more is a
  late event of the new kind `pipelines`, naming the program (`<id0>
  <id1>`, `twin ...` or `pass <GL name>`), the target and whether it
  blended; `ge: late load:` lines print the costly ones. Without
  `GE_LATELOG` no draw is timed and glad's two entries are untouched. The
  walk prints `ge: pipelines: 178 drawn ahead of use in 2194.9 ms (scene
  8051026, level cube)`. The audit's report gained a Pipelines column, a
  Long frames column (`--long-ms`, default 12) and their total.
- **Render performance.** The change adds one call a frame, which during
  play returns on a flag. Smoke benchmark (`bench.py run --smoke --hidden`:
  hidden runs, three repeats, each figure their median) of a build of
  `924e83e5` (`git archive` into its own tree, configured as
  `build/mac/video` is) against this one, in one session:

  | Scenario, preset | Average fps, before | after | Render ms, before | after | Range of the runs' fps, before, after |
  |---|---:|---:|---:|---:|---|
  | cradle-fight, default | 430 | 426 | 1.93 | 1.95 | 1%, 3% |
  | dam-walk, default | 599 | 599 | 1.24 | 1.25 | 3%, 2% |
  | temple-4p, default | 431 | 432 | 1.92 | 1.92 | 6%, 2% |
  | cradle-fight, matched | 953 | 948 | 0.72 | 0.73 | 1%, 2% |
  | dam-walk, matched | 1,345 | 1,348 | 0.43 | 0.44 | 2%, 2% |
  | temple-4p, matched | 1,049 | 1,044 | 0.64 | 0.65 | 2%, 1% |

  Every average is inside the runs' range. The report flagged one cell as
  beyond it, Cradle's Render ms at the default preset (+0.02 ms, 1%). Two
  more sessions followed (ranges up to 19%); the other session's games ran
  between about 10:50 and 11:10, over the first two sessions and part of
  the third.
  With the builds in the other order Render ms differed by -0.01 to +0.07
  ms. With one executable, the warm-up on against `GE_PIPELINES_AHEAD=0`,
  it differed by 0.00 to +0.06 ms and the report flagged no Render cell.
  No cost shows apart from the noise. The benchmark's games are unbundled
  and found their pipelines cached, so the walk cost each about 30 ms at
  boot, outside the timed frames. No profile was taken: `GE_PROFILE` is
  Windows code and `stock.py` builds Windows executables (FORK-093).
- **Pictures.** No change. `GE_SHOT=120` pictures of three benchmark
  scenarios (dam-walk, streets-fight, temple-4p: fixed tick, replayed
  route, 640x480, hidden), from the build of `924e83e5` twice and from
  this build on a cold cache and on a warm one, 97 pictures a run: the
  earlier build's two runs are the same byte for byte, and this build's
  are the same as them in 96. The 97th is the legal screen, which differs
  in 390 pixels: the "Built at" time each build prints there. The walk's
  triangles have no area, so they write no pixel.

**Sources:** `port/fast3d/gfx_mac_pipelines.inl` (new: the walk and the
watch; included by `gfx_opengl.cpp` under `__APPLE__ && !TARGET_OS_TV`).
Hooks in shared files, each inside that same condition:
`port/fast3d/gfx_opengl.cpp` (`mac_pipe_keys` in `struct ShaderProgram`,
the include after `gfx_grade.inl`, and `gl_mac_pipe_watch_install()` in
`gfx_opengl_init` after the state shadow's install, so the watch wraps the
shadow's entries); `port/fast3d/gfx_pc.cpp` (`gfx_run` calls
`gfx_opengl_pipelines_ahead` right after `gfx_shader_prewarm_step()`).
`port/src/port_late_loads.c` (comments: the new kind). The walk asks the
driver for the state it puts back (`glGet*`), which is allowed where it
runs: never during play, and only when something has changed. Tooling:
`scripts/port/late_load_pipelines.py` (the stand-in bundle and its cache),
`scripts/port/late_load_audit.py` (`--bundle-id`, `--forget-bundle-id`,
`--long-ms`), `scripts/port/late_load_report.py` (the `pipelines` kind,
long frames), `scripts/port/test_late_load_pipelines.py` (new, run by CI's
Linux tests and `macos-arm64-tests`), `scripts/port/test_late_load_audit.py`.
Guides: [late loads](../scripts/port/late_loads.md#pipelines-on-macos),
[macOS](../scripts/port/macos.md#what-is-different-in-the-window).

**Validation:** on the Mac above, 2026-12-12, every game window hidden.

- `build/mac/video` (`-DGE_POINTER_BITS=64 -DGE_VIDEO=ON`, Debug) builds
  with no compiler warning and `OK: 702 weak references, 0 strong`.
  `lp64_diagnostics.py gate build/mac/video`: `440 files compiled, 0
  failed`; `narrowing --check`: `OK: 33 narrowings in 19 files, all
  allowed`.
- The cold and warm audits and the combat runs above. Three more cold
  audits of earlier states of the change agree: 1, 2 and 4 draw calls of
  1 ms or more in play (1.1, 2.7 and 16.5 ms in all; one of 11.5 ms in
  Complex that no other run shows), against 47.
- `GE_GLSHADOW_CHECK=1` (FORK-088) over a cold and a warm audit of the 26
  stages and the Streets firefight: every `ge: glshadow:` line reports `0
  mismatches`. No run of the finished build logged a `GL error` line. (An
  earlier state disabled 18 vertex attributes where a 4.1 context has 16,
  and logged `GL error 0x0501`; that is how it was found.)
- `audit_buffers.py --mission-smoke build/mac/video/IronSights --video
  --frames 1800 --jobs 4`: 20 `PASS`.
- `python3 scripts/port/test_late_load_audit.py` (30 tests) and
  `test_late_load_pipelines.py` (11 tests) pass; `fork_inventory.py`,
  `whats_new.py` and `bun scripts/bright-builds-check.ts all` pass.
- The Linux gate, on the commit (`8c34e13d`) before it was pushed, in the
  aarch64 container (GCC 13): `build/lp64/gate` 401 files and
  `build/lp64/gate-video` 446 files compiled, 0 failed; `narrowing
  --check`, `unprototyped --check` and `lp64_pointer_types.py check`
  pass; on the host `lp64_casts.py check` and `lp64_overlays.py check
  --no-defects` pass. The Mac's containers have no MinGW x64, so no
  `gate-mingw` tree.
- Not run: `compare_win32.py`, a Windows or browser build, and the Apple
  TV build. Every C and C++ edit outside the new file is inside `#if
  defined(__APPLE__) && !TARGET_OS_TV`, except two comments in
  `port/src/port_late_loads.c`, so those builds compile what they compiled
  before; `compare_win32.py` is still owed before the change lands. The hand gallery was not regenerated (see Status). Nothing was
  played by a person: the stalls and their absence are measured, not seen.
- On `main` at `f70dbf8b` with the change reapplied: the build has no
  compiler warning; the gate (440 files, 0 failed), `narrowing --check`,
  both unit test files, the repository checks and FORK-130's
  `perf_markers.py` pass; the mission smoke gives 20 `PASS`. Cold audits of
  the 26 stages: without the warm-up 41 draw calls of 1 ms or more in
  play, 666 ms (27 of them of 12 ms or more), and 33 long frames; with it
  2 draw calls, 3 ms, and no long frame, the walk taking 2,059 ms. A cold
  and a warm audit with `GE_GLSHADOW_CHECK=1`: `0 mismatches` on all 102
  lines and no `GL error` line. The pictures and the smoke benchmark were
  not taken again on this state. Under FORK-130's `GE_GPUPROF` the walk's
  glint and glass draws are charged to those sections of the load frame
  they run in.
- Not explained: each of the two cold audits run with
  `GE_GLSHADOW_CHECK=1`, one on each state, shows one draw call of 10 to
  11.5 ms in play, of a listed blending program into the scene (Complex,
  tick 498; Aztec, tick 466). None of the five cold audits without the
  check shows a draw call of 5 ms or more.
- A setting that changes the scene's target: Dam and Facility with
  `--ini msaa=8` (this context gives 4 samples), each run on its own cold
  cache. Without the warm-up 25 draw calls of 1 ms or more in play, 316
  ms, and 21 long frames; with it none of either, and a walk of 2,020 ms
  at boot (`scene 8051046`, where the default settings' is `8051026`).
- Not measured: a Retina window (the audits run at one pixel a point,
  which does not change a target's formats), HDR Output, Classic Mode,
  an HD texture pack, and Apple hardware other than this Mac.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 8):** upstream
1.1.0's solid-core pass (`port/fast3d/gfx_dxlu.inl`, the programs with
`SHADER_OPT_GE_XLU_CUT`) draws a cut-out's opaque core with blending off
through a program whose options say it blends. On a Mac that asks such a
program for a second Metal pipeline, which the walk did not make: a cold
audit of the branch's game logged one of 52.6 ms in play on Bunker 1
(`010d020d0a0c818a 18000011` into the scene) and one of 2.2 ms on Dam. The
walk in `gfx_mac_pipelines.inl` now draws each such program once more with
blending off, after each of its three draws (the program into the scene,
its twin into the scene, its twin into the level cube); 23 of the 119
programs in `tools/shaders_base.txt` have the option. After it a cold audit
of all 26 stages (`late_load_audit.py --no-pack`, a freshly built game,
hidden, M4 Max) logs no late pipeline; `main`'s Mac game, audited beside it
on the same Mac, logs five (Facility 2, Control 2, Surface 1). The walk's
own time was not measured again, and the Apple TV, which this file also
serves, was not audited.
