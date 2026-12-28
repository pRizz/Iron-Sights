# Benchmarks

The benchmark suite times the game on fixed work, several times over, and
compares builds: Iron Sights before and after a change, and stock Project
Midas 1.0.2b. It covers the Windows build, the
[Linux packages](#linux-packages) and, with its own runner, the
[browser build](#the-browser-build). It needs the local US ROM
(`baserom.u.z64` in the repository root, or `GE_ROM`) and the project's build
container. Nothing ROM-derived is committed: routes are generated controller
input, and frame logs and result files stay under the ignored `build_win` and
`build`.

## Quick start

```sh
python scripts/port/bench/stock.py
```

```sh
python scripts/port/bench/bench.py run --build stock=build_win/bench-stock/build/ProjectMidas.exe --build fork=build_win/IronSights.exe --preset default --preset matched
```

The first command builds the stock comparison executable once (about five
minutes). The second prints a Markdown report and writes the full results to
`build_win/bench-results/<time>.json`. The first `--build` is the one the others
are compared against; `--base <label>` picks another.

Close other programs first and leave the machine alone while it runs. A game
window opens for each run and takes the foreground. Runs are silent.

To compare a change, build the commit from before it and run both together:

```sh
python scripts/port/bench/stock.py --ref HEAD~1 --name before
```

```sh
python scripts/port/bench/bench.py run --build before=build_win/bench-before/build/IronSights.exe --build after=build_win/IronSights.exe
```

Always measure the builds you compare in one session. Numbers from another
day, or from a busier machine, do not compare.

`bench.py report <results.json> --out <file.md>` renders a results file again.

## What a run measures

Each run plays one scenario in **fixed tick, unpaced** mode: every frame
advances the game by exactly one 60 Hz tick, and the game draws as fast as it
can, with no vsync and no frame cap. Game time follows the frames drawn, so a
run of 3,600 ticks draws the same 3,600 frames on any machine and in any build.
The measured window starts 300 ticks into the mission, after the load.

Per frame, the game logs the time from one present to the next and what it was
spent on (`GE_BENCH`, `port/src/port_bench.c`). The report gives, per build and
scenario, the median over the repeats of:

| Column | Meaning |
|---|---|
| Average fps | Frames in the window over the time they took |
| 1% low fps | Frame rate over the slowest 1% of frames |
| Median frame ms, 99th pct ms | Frame-time percentiles |
| Render ms | Mean time in the renderer per frame, without the buffer swap |
| Game ms | Mean of the longest stretch of game code per frame (tick plus display-list build); where the renderer shares the game's thread, its time is taken off |
| Draws | Mean draw batches per frame; a workload check, not a score |
| Load ms | The stage's load, taken as its longest frame before the window |

A change is printed in bold only when it is larger than the slowest-to-fastest
range of the runs it compares; otherwise treat it as noise. A single run has no
range, so nothing is bold. The results file
also holds frame counts over the 120, 60 and 30 fps budgets, the swap, audio and
pacer times, time in timed load events, and `work_ms`: render plus game, the
processor time a frame costs.

Fixed tick makes every frame do a whole 60 Hz game tick. In normal uncapped
play most frames are sub-ticks that skip the 60 Hz logic, so the in-game fps
counter reads higher than these numbers. The suite measures cost per frame of
full work; it is a comparison tool, not a prediction of the fps counter.

Each run plays in a folder of its own with a copy of the executable, laid
out as an install is: the shipped shader list (`Data/shaders_base.txt`)
comes along from beside the executable, so the game compiles its shader
programs while the stage loads, as a player's does. Until FORK-130's second
stage a run had no list and compiled each program at its first draw, in
play; 1% low and 99th percentile figures from before it carry those
compiles and do not compare with later ones.

The textures are the original ones unless the run names a pack:
`--pack <folder>` hard-links a texture pack's files (the player's
`build_win/Data/TexturePacks`) into every run's folder, copying and
changing nothing. In such a session a preset with the line `texture_pack=0`
measures the same builds without it. Stock ignores the pack.

## Scenarios, routes and presets

`scripts/port/bench/scenarios.json` defines them.

- **Scenarios** are a mission, or a split-screen arena, with a route, a seed, a
  warm-up and a length in ticks. The missions were picked from a survey of all
  of them as the heaviest to draw (Cradle, Streets, Depot, Jungle) plus Dam.
  Three more hold what those leave out (FORK-130): `cradle-rcp90` a long
  automatic gun with its arms at the hip, and `depot-rockets` explosions,
  smoke and scorch marks close to the camera. A scenario's `env` is `GE_`
  variables for its runs alone, which is how those two hold their gun
  (`GE_BENCH_WEAPON`). No scenario draws glass: the generated route passes
  none in any of the twenty missions (FORK-130's survey), so Glass
  Reflections is not yet measured.
  In the four-player scenario player 1 follows the route and the other three
  stand at their spawns, so all four views are drawn.
- **Routes** are generated, not recorded: a route description (walk forward,
  turn the camera by a fixed list of angles between straight legs, fire in
  bursts) becomes controller and mouse-look input in the game's own
  `GE_INPUTREC` format, replayed by game tick with `GE_INPUTPLAY`. The same
  description gives the same input for any build on any machine. Bond walks
  into walls for part of a route; it is a repeatable load, not a play-through.
  For a route you played yourself, record it with `GE_INPUTREC` (same
  `GE_STAGE`, `GE_SEED` and cheats, `maxfps=60`), put the file under
  `scripts/port/bench/` and name it in the scenario as `route_file` in place
  of `route`. Results from different routes do not compare.
- **Presets** are `midas.ini` lines added to the harness settings (window, no
  vsync, no frame cap). `default` is the game as it ships. It still needs two
  lines, `tone_mapping=1` and `baked_lighting=1`: a run sets `GE_WINDOW`,
  and every run with that set starts with Tone Mapping and Baked Lighting
  off unless its own `midas.ini` turns them on (FORK-082's capture defaults).
  Until FORK-130 the preset was empty, so `default` figures recorded before
  it were taken without those two and do not compare with later ones.
  `matched` sets the settings both builds share to stock's defaults and turns
  the fork's graphics features off, and Visual Dead Bodies Kept with them
  (100 by default on the desktop builds, FORK-114; a fight then draws bodies
  stock has freed), to
  compare the engines alone.

The game's own scripted drivers (`GE_DRIVE`, `GE_MPDRIVE`) are not used: they
count controller polls, which outrun game ticks in an unpaced run, so they give
different input every time.

## The stock build and other reference builds

`stock.py` exports a commit into `build_win/bench-<name>`, copies this
checkout's generated assets into it, and builds it in the project container
with the same compiler and flags. With no arguments the commit is the inherited
baseline named in `FORK_CHANGES.md` and the name is `stock`. It adds only what a
measurement needs, and only where the commit lacks it: the same `port_bench.c`,
the one call to it in `hitchlog.c`, and an early return that stops
`GE_FIXEDTICK` waiting on the clock. Stock's replay, seed, stage and fixed-tick
switches are its own. `--ref <commit> --name <name>` builds any other commit
the same way, which is how a "before" executable is made without keeping old
executables around. `--name <name> --clean` deletes a folder.

## Linux packages

`bench.py run` also drives a Linux package's executable, i686 or x86_64, on
Linux (WSL included): give the extracted package's `IronSights` as `--build`.
Each run copies the `lib/` folder beside it into the run folder, as it copies
`SDL3.dll` on Windows (`SDL2.dll` beside a build from before the merge of
upstream 1.1.0), and puts that copy first on `LD_LIBRARY_PATH`, keeping
any value already set after it, as the package's `AppRun` does. Off Windows
`--out` is required (a run without it stops before it starts, naming the
option): the default results file is under `build_win`, and off Windows the
run folders go beside the `--out` file instead of `build_win`.

```sh
python3 scripts/port/bench/bench.py run --smoke --build i686=pkg/Iron-Sights-linux-i686/IronSights --build x64=pkg/Iron-Sights-linux-x86_64/IronSights --out build/bench/linux.json
```

- **Quiet machine.** The game processes the guard waits for are those named
  `IronSights` in `/proc`. It also waits while the one-minute load average in
  `/proc/loadavg` is at or above the processor count, within the same
  15 minutes; if the machine is still not quiet then, it logs what it waited
  for and the last load average it read, and runs anyway. The machine's
  processor use comes from `/proc/stat`.
- **Host facts.** The report's GPU, processor and build come from the game's
  log, as on Windows. Its system comes from a `ge: sys: Linux` line, which the
  game does not yet print, so it reads `unknown` (seen in WSL, LP64-007
  Task 10); name the system in your notes.
- **WSL (Windows 11, WSLg, Mesa 25.2.8; LP64-007 Task 10 on an i7-10870H and
  RTX 3070).** WSL has no 32-bit GPU path, so an i686 package draws with
  Mesa's software renderer, `llvmpipe`, about 5 fps in a 1920x1080 mission;
  compare the two packages like for like there with `--resolution 640x480`.
  The i686 package's bundled `libstdc++` (GLIBCXX_3.4.30) is too old for Mesa
  25's i386 `libLLVM` (3.4.32) and no GLX window opens, so run the bench with
  `LD_PRELOAD=/usr/lib/i386-linux-gnu/libstdc++.so.6:/usr/lib/i386-linux-gnu/libgcc_s.so.1`
  (not a `GE_` variable, so it reaches the game; 64-bit helper programs print
  `wrong ELF class` and ignore it). From LP64-007 Task 11 the i686 package
  bundles neither and takes the system's, so a package from that change on
  should need no preload; that is not yet confirmed on Mesa 25. The x86_64 package reaches the GPU through
  Mesa's d3d12 driver only with `GALLIUM_DRIVER=d3d12` and, on a laptop with
  an Intel chip as well, `MESA_D3D12_DEFAULT_ADAPTER_NAME=NVIDIA`; without
  them it draws with `llvmpipe` or the Intel chip. There its frames are paced
  by WSLg's presentation (78-98 fps at 1920x1080 with 4-6 ms of render work a
  frame), so a WSL GPU figure measures the presentation, not the renderer.
  Every x86_64 run on NVIDIA's WSL driver ends in a segfault at exit
  (`libnvwgf2umx.so`, status 139), after its frame log is written; the bench
  still records it. Task 10's smoke run, both packages on `llvmpipe` at
  640x480: the x86_64 package 14-18% faster in average fps with the default
  preset and 32-41% with `matched`, Game ms 5-15% lower, every difference
  beyond the runs' 1-7% range.
- **Settings and data.** A run sets no `HOME`: the game's per-user folder (the
  icon cache) is the caller's. Point `HOME` at a scratch folder for a run that
  must leave yours alone; the bench passes it through, and every `GE_` variable
  but its own is dropped, so give game variables with `--env`.
- `--hidden` does nothing on Linux, and the profilers below are Windows only:
  the sampler (`port_profile.c`) is compiled only under `_WIN32`, and
  `bench_profile.py` reads symbols with the MinGW `nm`.
- Offscreen with Mesa's software renderer (`SDL_VIDEODRIVER=offscreen`, as in
  the project's containers) a run completes, but it times the software
  renderer, not the game on a graphics card; such figures are not results.

## The browser build

The browser runs the same scenarios, routes, presets and metrics. Three steps,
after building the runtime (`python scripts/port/web_build.py video`) and the
site (`bun run build` in `web/`) and serving it
(`node tools/serve-site.mjs 4191 /Iron-Sights/` in `web/`; from Git Bash set
`MSYS_NO_PATHCONV=1` so the prefix is not rewritten):

```sh
python scripts/port/bench/bench_web.py plan build/web-bench/current --preset default --preset matched
```

```sh
cd web && MIDAS_BROWSER=chrome MIDAS_ANGLE=d3d11 node tools/bench-audit.mjs ../baserom.u.z64 ../build/web-bench/current http://127.0.0.1:4191/Iron-Sights/
```

```sh
python scripts/port/bench/bench_web.py collect --build web=build/web-bench/current
```

`plan` writes the run list (environment, `midas.ini`, route and tick window
for each run). The Playwright tool plays it in one browser profile: a first
launch prepares the weapon icons, then each run reloads the page with its own
settings and saves the game's frame log beside the plan. `collect` turns one or
more such folders into the usual results file and report; give it a "before"
and an "after" folder to compare two runtimes.

Beside each run's frame log the tool keeps the game's own log (`<run>.log`,
and `first-launch.log` for the first launch): the `ge: late load:` lines,
which name work done in play, and the startup shader preparation time are
there. A plan made with `--env GE_SHOT=300 --env GE_EXPOSURE_DT=0.016667`
also gets `<run>.shots.json`, the SHA-256 of each captured frame; two
folders whose files are equal drew the same pictures. Thirteen equal hashes
in one file mean the capture failed, not that nothing moved.
`MIDAS_BENCH_KEEP_SHOTS=1` also keeps the frames, as `<run>.shot_N.bmp`,
for looking at one whose hash differs; they are the game's pictures and
stay in the ignored build folder.

A switch between an old path and a new one goes in the plan (`--env`), so
both sides are one runtime in two folders. The first launch plays before any
plan entry; `MIDAS_BENCH_FIRST_ENV='{"GE_X":"0"}'` gives it variables too,
which matters for a switch that changes startup. Each session is a new
browser profile, so its first launch compiles every shader cold.

A switch that is a link option, and the build from before a change, are two
runtimes. `MIDAS_BENCH_RUNTIME=<folder>` plays another one on the same
site: the runner serves `ProjectMidas.mjs` and `ProjectMidas.wasm` from
that folder and gives the launcher's manifest the new file's size and hash,
so nothing is assembled twice. Keep a copy of the two files from before a
change (`build/web/video`) and name the copy's folder.

`MIDAS_BENCH_YIELDS=1` records the game's functions on the stack at each
pause, each time the game hands the page its event loop, as
`<run>.yields.json` (a stack and how often it was seen) and
`first-launch.yields.json`. The build instruments for a pause only the
functions that reach one by direct calls (FORK-130), and
`python scripts/port/web_asyncify.py stacks RUNTIME.wat FOLDER/*.yields.json`
fails when a recorded stack has a call through a pointer on it; `RUNTIME.wat`
is `wasm-dis` of the runtime that was played. A recorded run is not a timed
one: do not compare its figures.

A run that fails leaves `failure-log.txt` in its folder, with the page's
errors and their stacks.

Read browser results differently:

- **Compare Render ms and Game ms, not fps.** The browser schedules frames
  itself, and an unpaced run hands it the event loop twice a frame, each a wait
  of about 4 ms. Average fps and frame times mostly measure that. Render ms and
  Game ms are processor time inside the game and do not include the waits (the
  swap's wait is counted as swap, the pump's as pacer sleep).
- **The renderer shares the game's thread**, so a frame costs render plus game
  (`work_ms` in the results), and that sum against the display's frame time is
  the headroom: at 60 Hz a frame has 16.7 ms.
- **Timers are coarse.** Without cross-origin isolation Chrome rounds the
  game's clock to 0.1 ms, which is fine for the millisecond-scale browser
  numbers and too coarse for anything smaller.
- **Sound is not switched off** in the browser runs; a headless browser plays
  none. `MIDAS_HEADED=1` shows the window (and plays the sound).
- The runner has no guard against other programs. Keep the machine quiet.

## Smoke check for a render change

`AGENTS.md` asks for this before committing a change that can alter what
every frame costs: a render pass or post-process, a shader, a mesh or texture
built or uploaded every frame, or code every draw or triangle goes through
(owner decision, 2026-12-20). A mark or HUD element of a fixed number of
triangles records its triangle and draw-call change in its inventory entry
instead. It takes about ten minutes:

```sh
python scripts/port/bench/stock.py --ref HEAD --name before
```

```sh
python scripts/port/bench/bench.py run --smoke --hidden --build before=build_win/bench-before/build/IronSights.exe --build after=build_win/IronSights.exe
```

`--smoke` is three scenarios (Cradle, Dam, four-player Temple), both presets
and three repeats. `--ref HEAD` builds the last commit, which is "before" while
the change is still uncommitted. When the change sits behind a switch, one
executable can be measured against itself instead:
`--build off=build_win/IronSights.exe@GE_GLSHADOW=0 --build on=build_win/IronSights.exe`
gives a build its own environment after the `@`. Then profile one scenario of
each build as below and read the differences table, and record the before and
after figures in the change's inventory entry.

The routes hold the stage's own weapon, a pistol on most stages. A cost that
only another gun shows needs `--env GE_BENCH_WEAPON=<item>` (an `ITEM_IDS`
number: 9 the ZMG, 14 the RC-P90; `port/src/port_bench_weapon.c`): player 1
holds that gun in the right hand for the whole run, asked for again when the
stage hands Bond its own. `GE_SPAWNWEAPON` only drops props on the floor, and
`GE_CHEATS=dualzmg` loses its guns to Dam's start, so neither does this.
Check the gun in one kept run's `GE_SHOT` picture.
A setting with no environment switch, such as Hip-Fire Arms, is compared
through two presets that differ only in it. Put them in a copy of
`scenarios.json` under `build_win` and pass it with `--scenarios FILE`; the
committed file stays as it is, since `--smoke` runs every preset in it.

The runs must draw what changed. Before recording figures, check that a
route exercises the change: a kept run's `GE_SHOT` picture shows it, or its
function is in the profile. When none does, switch it on as above (an
`--env` switch, a weapon, two presets) and say in the entry which was used.
When it cannot be put in a route, such as a menu cursor or a reticle that
needs the aim held, run no benchmark for it and say so in the entry, with
its triangle and draw-call change. The smoke routes hold no aim and have
Always Crosshair off, so they draw neither the red reticle nor the small
cross; a preset with `always_crosshair=1` draws the cross every frame.

The browser runner ([above](#the-browser-build)) is part of this check only
for a change the browser build compiles that adds or alters a shader, a
render pass or GL state handling.

A change to the triangle path (`gfx_sp_tri1`), or to renderer state set
between triangles, also gets one kept run with `--env GE_TRIHOIST_CHECK=1`
(FORK-111): the `ge: trihoist:` lines in its `stdout.log` must report 0
mismatches. A difference of a few hundredths of a millisecond in one function
needs more samples than one profiled run has: repeat it, or add `--env
GE_PROFILE_HZ=4000`.

A change to the Hardware pacing estimate (the `GE HW pacing` block of
`gfx_sp_tri1`, or anything else that adds to `g_PortHwLoad`) must leave its
figures as they were, since `tickhz=hw` holds frames by them (FORK-112).
Compare them between the two builds, not their timings: add a temporary
preset `"hwpace": ["tickhz=hw", "render_thread=0"]` to `scenarios.json`, run
`bench.py run --preset hwpace --keep --env GE_TICKHZ=60` with each build as
`LABEL=PATH@GE_HWDBG=1`, twice, and compare the `ge: hwpace:` lines of the
kept `stdout.log` files; all but `stage load took`, which is the host's own
load time, must be the same in every run. Each run takes about three minutes,
since the frames are held in real time. `GE_HWCAL=1` with `GE_DEMO=<name>`
prints the whole record at every tick of an attract demo, for a comparison
of every frame. Do not commit the preset: `--smoke` runs every preset.

### Comparing pictures

A change that should leave the picture alone is checked against the old
path's pictures, not judged by eye. A bench run plays the same ticks every
time, so two runs' frames can be compared byte for byte:

```sh
python scripts/port/bench/bench.py run --hidden --keep --repeats 2 --env GE_SHOT=300 --env GE_EXPOSURE_DT=0.016667 --build old=build_win/IronSights.exe@GE_GLASS_CUBE=0 --build new=build_win/IronSights.exe
```

`GE_SHOT=300` writes every 300th frame as `shot_NNNNN.bmp` in each kept run
folder (6 MB each at 1920x1080, so delete the folders afterwards).
`GE_EXPOSURE_DT` gives Auto Exposure a fixed step in place of the clock;
without it no two runs' pictures match. Compare the two repeats of one build
first: that is the floor. On 2026-12-11 Streets and four-player Temple gave
identical frames run to run; Dam and Cradle did in most pairs, and one
frame in thirteen differed by 1 pixel of 1 level (Dam) or up to 3 levels
(Cradle) in the others. Then compare
old with new, frame by frame. Name the switch that restores the old path
after the `@`, so that one executable gives both.

The switches the audit's refactors keep (FORK-130), each read once at start:

| Switch | Old path | Check mode |
| --- | --- | --- |
| `GE_GLASS_CUBE=0` | the level cube is built when a glass span opens | `GE_GLASS_CUBE=check`: `ge: glasscube:` lines |
| `GE_GRADE_MIPS=0` | Tone Mapping builds whole mip chains | the pictures |
| `GE_ARM_MEMO=0` | the pistol arm works every point out every frame | `GE_GRIP_MEMO_CHECK=1`: `ge: grip memo:` lines |
| `GE_TEXT_RING=0` | every copy of an outlined glyph goes through `gfx_sp_tri1` | `GE_TEXT_RING=check`: `ge: textring:` lines |
| `GE_WEB_BORDER=0` | the browser sends a program its border flags at every sampler change | `GE_WEB_BORDER=check`: `ge: webborder:` lines |

## Profiling

The benchmarks say how long a frame takes; the profilers say where the time
goes. Both use the same scenarios and tick window. There is no profiler for
the Linux packages: `GE_PROFILE` is a Windows sampler.

**Windows.** The game samples itself. `GE_PROFILE=<file>` starts a sampler
thread ([port_profile.c](../../port/src/port_profile.c)) that, a thousand times
a second (`GE_PROFILE_HZ`), suspends each thread that has used processor time,
reads its program counter and walks its frame-pointer chain. The 64-bit exe
(WIN64-003) walks its stack with the unwind tables instead, which also see
through the GL driver and system DLLs; `bench_profile.py` rebases its
addresses, which ASLR moves, and names its functions with the x86_64 `nm`.
Names lose the 32-bit compiler's leading underscore, so a 32-bit and a 64-bit
run compare row by row; between them, inclusive time can differ by what each
walk sees, not only by cost. `stock.py --arch x64 --ref <commit>` builds a
64-bit ref (stock 1.0.2b has none). Take a profiled run of each build and keep
the folders:

```sh
python scripts/port/bench/bench.py run --build stock=build_win/bench-stock/build/ProjectMidas.exe --build fork=build_win/IronSights.exe --scenario cradle-fight --preset matched --repeats 1 --keep --env GE_PROFILE=profile.txt
```

```sh
python scripts/port/bench/bench_profile.py --run stock=build_win/bench-run-<time>/matched-cradle-fight-stock-1 --run fork=build_win/bench-run-<time>/matched-cradle-fight-fork-1 --exe stock=build_win/bench-stock/build/ProjectMidas.exe --exe fork=build_win/IronSights.exe
```

The report gives processor milliseconds per frame by function, self and
inclusive, for each busy thread, and for two runs the functions whose
inclusive time differs most (the first `--run` is the base). `--folded <prefix>`
also writes folded stacks for a flame graph tool. Function names come from the
project container's `nm`. Delete the kept run folders afterwards.

- Counts are processor time: a thread that has not run since the last sample
  is not sampled.
- At 32 bits the GL driver and system DLLs have no frame pointers, so a walk
  that starts inside one may stop there. Such samples are still charged to the module
  (`[nvoglv32.dll]`), and usually to the game function that called it.
- Time the game thread spends in the pump is set aside and reported as one
  figure. Unpaced, that thread spins there waiting for the renderer, polling
  input tens of thousands of times a second; it is not the cost of a frame.
- Sampling costs little: a profiled run's frame rates match an unprofiled one's.

**Browser.** `MIDAS_BENCH_PROFILE=1` makes the browser runner record a Chromium
CPU profile of each run, from the moment the player has control to the end, as
`<run>.cpuprofile` beside the frame log, with the number of frames it covers:

```sh
python scripts/port/bench/bench_profile_web.py --profile temple=build/web-bench/current/matched-temple-4p-1.cpuprofile --profile dam=build/web-bench/current/matched-dam-walk-1.cpuprofile
```

Functions of the game keep their C names; WebGL calls show as the browser's
own functions (`getParameter`, `bufferData`), which is exactly what shows a
costly call across the JavaScript boundary. The files also open in Chrome's
DevTools Performance panel.

**The slowest frames.** `bench_profile.py --slow 0.01` adds a table for each
run: what its slowest 1% of frames cost, function by function, against all
of its frames, largest difference first, with the ticks those frames are at.
It reads the slow frames from the run's `frames.csv` and charges samples to
them by game tick. The render thread draws a tick behind the game, so each
slow frame's tick is taken with the tick either side (`--slow-pad`, default
1), which dilutes a lone slow frame by its two ordinary neighbours. A
thousand samples a second puts only a few in a frame of a few milliseconds:
take the run with `--env GE_PROFILE_HZ=4000`, read the sample count the
table prints, and for a slow stretch (an explosion, a crowd) profile its
ticks alone with `--first-tick` and `--last-tick`.

## GPU time by pass

The frame log and the samplers measure processor time. `--gpu` times the
GPU's own work, split by the render pass that asked for it
(`GE_GPUPROF=<file>`, [gfx_gpuprof.inl](../../port/fast3d/gfx_gpuprof.inl),
FORK-130):

```sh
python scripts/port/bench/bench.py run --hidden --gpu --build fork=build_win/IronSights.exe --scenario cradle-fight --scenario depot-rockets
```

Each scenario's report gains a second table: GPU milliseconds a frame in
all, then by pass, beside the frame's present-to-present time. The results
file holds the same as `gpu_ms` and `gpu_<pass>_ms`.

| Pass | What it times |
|---|---|
| scene | Everything drawn through the ordinary triangle path: props, characters, guns, effects, the HUD, and the rooms when `room_cache` is 0 (the PC default) |
| rooms | Rooms drawn from GPU buffers (`room_cache=2`) |
| clear, resolve, copy | Clearing a target, the multisample resolve that puts the picture on the window, and framebuffer copies |
| envcube | The level's reflection cube for shiny guns, its room draws included |
| env, glint, glass, bloom | Screen reflections, Gun Glint, Glass Reflections, Glow |
| grade | Tone Mapping with its exposure reading |
| xray | Enemy X-Ray |

- **A timed run is not a scored run.** Between a frame's start and its end
  one timer query is always open, changed at each pass, and read four frames
  later. Reading a query is a question to the driver in a per-frame path,
  which `AGENTS.md` forbids in play; it is allowed here because nothing but
  a `--gpu` run does it. Compare frame rates only between runs that all
  have `--gpu` or all lack it.
- **The split follows the calls, the total does not depend on it.** State
  set between two passes is charged to the earlier one. A frame has 512
  queries; one that needs more keeps timing into the pass it was in, and
  the report says so (`gpu_dropped`).
- **The buffer swap is not in it.** The queries close at the frame's end,
  before the swap. The window system's own presentation is the frame log's
  `swap_ms`, processor side only.
- **GPU time under the frame time does not mean the GPU is idle.** Unpaced,
  a frame takes what the slowest of the game thread, the render thread and
  the GPU needs. When GPU ms is close to the frame time the GPU bounds the
  frame, and a cut in Render ms will not show in the frame rate.
- Windows, Linux and macOS with desktop GL 3.3. Not the browser build:
  WebGL's timer reads through other calls and only after the page has
  yielded.
- `GE_ENVCUBE_TIME=1`, the reflection cube's older timer, is off in a
  `--gpu` run: timer queries cannot nest. The `envcube` pass is the same
  figure.

**Fill cost: the same run at several sizes.** Work per pixel grows with the
window and work per draw does not, so the same scenario at three sizes
separates them:

```sh
python scripts/port/bench/bench.py run --hidden --gpu --resolution 640x480 --build fork=build_win/IronSights.exe --scenario cradle-fight
```

Run it again at `1920x1080` and compare the GPU tables. A pass that costs
nearly the same at both sizes is paying for something other than pixels
(its own setup, target switches, a reading it takes every frame); one that
grows with the size is fill. On Cradle, 640x480 against 1920x1080 hidden
(FORK-130): `scene` 0.76 and 0.94 ms, `grade` 0.42 and 0.61, for 6.75 times
the pixels.

Windows does not make a window larger than the desktop at the size asked
for: on the 1920x1080 laptop a `3840x2160` run gave the 1080 run's GPU
figures. A size above the screen needs a larger display.

## Method notes

- **Hidden by default, visible when the machine is free.** The owner uses
  the machine while sessions measure, so runs pass `--hidden` (owner
  decision, 2026-12-11; `AGENTS.md`, "Local build artifacts"). A hidden
  window ran about 30% slower on the development machine and varied more,
  so compare a build only with others run the same way in the same
  session, say in the entry which way they ran, and repeat more when the
  range is too wide to decide. A visible run, steadier and the only kind
  comparable with earlier visible figures, waits until the owner says the
  machine is free.
- **Hidden, read the work figures, not the frame rate.** In FORK-130's 36
  hidden smoke runs (2026-12-11) the buffer swap took 1.6 ms a frame with
  the `matched` preset and 2.5 to 3.1 ms with `default`, nearly the same in
  every scenario, and a frame lasted the swap plus about a quarter of a
  millisecond. A hidden frame is bounded by presenting it, so its frame
  rate hardly moves when the render thread's work does. Render ms, Game ms
  and, with `--gpu`, GPU ms are what a hidden comparison can show.
- **Keep the machine to itself.** Before each run the runner waits (up to 15
  minutes) for other game processes to exit: another session's audit, a gallery
  capture or the player's own game takes the GPU. A run one of them overlapped
  is repeated, up to three times; if it still overlapped, it is kept and the
  report says how many such runs there were. The report also gives processor
  use across the whole machine during the runs, which shows up a build or
  another heavy job the process check cannot see. Each run's own share is
  in the results file (`cpu_busy`): on the development laptop a quiet run
  reads 17 to 20%, and in FORK-130's census runs above 26% stood apart
  from their repeats (another session's audits were sharing the machine),
  so a run above about a quarter is taken again or left out, and the
  record says which. GPU time is disturbed the same way: another game on
  the GPU added up to half to a pass's figure.
- **Repeat and interleave.** Run-to-run variation of 5–15% is normal on a
  laptop. The runner alternates builds within each repeat and reports medians;
  the default is five repeats.
- **Check the workload.** Repeats of one build and scenario draw the same
  frames, so their mean draw counts agree; the report says so when they differ
  by more than half a percent, and part of their range is then a difference in
  work. Builds differ from each other in draws by design.
- **Sound is silent, not skipped.** Runs use SDL's dummy audio driver; the game
  still synthesises its audio, and the log reports that time.
- **Clean up.** Each run's executable copy is deleted when it exits and its
  folder when it has been measured. `--keep` keeps the folders
  (`build_win/bench-run-*`) for a closer look; delete them afterwards.

## Checks

`python scripts/port/perf_markers.py` checks that every `PERF(FORK-NNN)`
marker in the sources names an entry that names its file (`list` prints
them); `python scripts/port/test_perf_markers.py` tests it.
`python scripts/port/test_bench_profile.py` tests the profilers' sample
parsing, naming and tables, and the slowest-frame attribution. `python scripts/port/test_bench.py` tests the metrics, the GPU log's reading
and its table, run planning (Windows, Linux and browser), route generation,
host checks, report and stock patching without a ROM, a container or a game
executable.
