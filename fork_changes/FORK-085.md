# FORK-085 — Benchmark suite: fixed-work frame timing against stock

**Status:** Implemented on 2026-11-15 at the owner's request, as the first step
of performance work (measure, then profile, then optimize). It covers the
Windows build, the Linux packages (since LP64-007 Task 9) and, with its own
runner, the browser build. No game behaviour
changes: the frame log is off unless `GE_BENCH` is set.

Inherited behaviour: upstream has no benchmark. It does have the pieces one
needs, all present at the 1.0.2b baseline and reused here unchanged: the input
recorder and replayer (`GE_INPUTREC` / `GE_INPUTPLAY`, `port/src/inputrec.c`),
`GE_SEED`, `GE_STAGE`, `GE_MP`, `GE_FIXEDTICK`, `GE_NOSLEEP`, `GE_TICKHZ`, and
the hitch log's per-frame split of render, swap and game time
(`port/src/hitchlog.c`, called once per presented frame by `gfx_sdl2.cpp`).

**What it does:** `python scripts/port/bench/bench.py run` times builds on
fixed work and prints a comparison; [the benchmark guide](../scripts/port/benchmarks.md)
is the reference. Each run plays one scenario in fixed tick, unpaced mode
(`GE_FIXEDTICK`, `GE_NOSLEEP`, `tickhz` 0, no vsync, no frame cap): every frame
advances the game one 60 Hz tick and draws as fast as it can, so a run draws
the same frames on any machine and in any build. The measured window is 3,600
ticks, starting 300 ticks into the mission. Runs are repeated (five by
default) with the builds interleaved, and the report gives medians and marks a
change as real only when it exceeds the runs' own slowest-to-fastest range.

- **Frame log** (`GE_BENCH=<file>`, [port_bench.c](../port/src/port_bench.c)): one
  row per presented frame with the present-to-present interval, renderer time,
  swap, limiter, longest stretch of game code, audio, pacer sleep, draw
  batches, stage, game tick and the five timed load-event kinds. Rows are held
  in memory (60 bytes each, 200,000 by default, `GE_BENCH_MAX`) and written
  once. `GE_BENCH_END=<tick>[,<stage>]` writes the file and leaves the process
  when the mission reaches that tick (`_Exit`, after flushing every stream;
  the browser build writes the file and stays up). The one hook is a call from
  `portHitchFrame`, which already holds every value.
- **Scenarios** ([scenarios.json](../scripts/port/bench/scenarios.json)): Dam,
  Streets, Depot, Jungle and Cradle, and four-player Temple. A one-off survey
  of 19 missions with the same route picked the heaviest (Cradle, Streets,
  Depot, Jungle); Dam is kept as the familiar opening.
- **Routes** are generated from a description (walk forward, turn the camera by
  a fixed list of angles between straight legs, fire in bursts) into
  `GE_INPUTPLAY` pad and mouse-look records, so the input is a function of the
  game tick and identical for every build. In the four-player scenario player
  1 follows the route and the others stand at their spawns.
- **Presets**: `default` runs each build as it ships; `matched` sets the
  settings both builds share to stock's defaults (`msaa`, `anisotropy`,
  `filter_2d`, `filtering`) and turns off `shiny_weapons`, `glass_reflections`,
  `tone_mapping` and `baked_lighting`.
- **Reference builds** ([stock.py](../scripts/port/bench/stock.py)): exports a
  commit (by default the inherited baseline) into `build_win/bench-<name>`,
  copies this checkout's ignored generated assets, and builds it in the project
  container with the same flags. It adds this checkout's `port_bench.c` (and
  the profiler, FORK-087), the `hitchlog.c` call
  and, for stock, an early return in `waitForNextFrame` so `GE_FIXEDTICK` does
  not wait on the clock (the fork has had that since the 2026-11-06 gallery
  speed-up, FORK-022); a commit that already has one keeps its own. The same
  script builds a "before" executable from any commit, so no old executable is
  kept as a backup.
- **Host guard**: before each run the runner waits for other game processes to
  exit, repeats a run one overlapped (up to three times) and reports how many
  stayed overlapped, with processor use across the machine during the runs.
  Each run uses its own folder, `midas.ini` and executable copy under
  `build_win/bench-run-*`, deleted when measured; the player's game, settings
  and saves are not touched. Runs use SDL's dummy audio driver.

- **Browser runner**: `bench_web.py plan` writes the same runs as data (the
  environment, `midas.ini`, generated route and tick window of each);
  [bench-audit.mjs](../web/tools/bench-audit.mjs) (`bun run audit:bench`) plays
  them in one Playwright browser profile, reloading the page per run, and saves
  each frame log; `bench_web.py collect` turns one or more such folders into
  the same results file and report. In the browser the renderer shares the
  game's thread, so the metrics take its time off the game's stretch, and the
  results add `work_ms` (render plus game). An unpaced browser run hands the
  browser its event loop at the top of every pump; `pcsched.c` now counts that
  wait as pacer sleep (browser build only), or it was charged to the game code
  before it.

- **Linux packages** (added with LP64-007 Task 9, 2026-11-25; FORK-089's
  Task 9 note): `bench.py run` also drives a Linux package's `IronSights`.
  `bench_plan.launch_plan` says what a run copies and its environment: an
  `.exe` exactly as before (itself and `SDL2.dll`, the caller's environment
  without `GE_` variables, then the run's); any other executable takes the
  `lib/` folder beside it into the run folder and puts that copy first on
  `LD_LIBRARY_PATH`, keeping a value already set after it, as the package's
  `AppRun` does. On Linux the guard lists processes named `IronSights` from
  `/proc/*/comm`, also waits (within its 15 minutes) while the one-minute
  load in `/proc/loadavg` is at or above the processor count, and the
  processor-use probe reads `/proc/stat` (idle and iowait inside kernel time,
  as Windows counts). A log's `ge: sys: Linux` line is the `os` fact; the
  game does not print one yet, so a Linux report names it `unknown`. Off
  Windows, `--out` also takes the run folders beside the results file, so a
  Linux run makes no `build_win`. The profilers stay Windows only. Windows
  runs are unchanged: `test_windows_plan_is_unchanged` pins the plan f04e0a7
  gave an `.exe`. `test_bench.py` (45 tests, 8 new) now runs in the CI
  tests step.
- **Smoke check and switches** (added with FORK-088): `bench.py run --smoke`
  is three scenarios, every preset and three repeats, the check `AGENTS.md`
  asked of any change to what is drawn or computed every frame until
  2026-12-20, and since then of the changes named under "The rule's scope"
  below. A build
  can carry environment of its own (`label=path@NAME=VALUE,...`), so one
  executable can be measured against itself with a switch flipped, and
  `bench_web.py plan --env` does the same for a browser session.
- **A Mac run's own folders** (MAC-003 Task 6, FORK-093): on macOS each run
  gets a `HOME` and `GE_ICON_CACHE_DIR` inside its run folder
  (`bench_plan.folder_env`). Without it, a Mac game makes the player's
  `~/Library/Application Support/IronSights/IronSights` when it is missing
  and reads the weapon icon cache there (`portIconCacheInit`). A bench run is
  a diagnostic one (`GE_FRAMES`), so it starts no icon worker, on `main`,
  which has none on macOS, or on `macos/strict`, whose worker runs only for
  a run that is not diagnostic. Other hosts are unchanged.

**Findings while building it** (they shape how the numbers must be read):

- A hidden window ran about 30% slower than a visible one on the development
  machine (296 against 418 frames a second on the same Dam run), so measured
  runs show their window.
- The game's scripted drivers (`GE_DRIVE`, `GE_MPDRIVE`) count controller
  polls. Unpaced, the pump polls tens of thousands of times a second, so those
  scripts gave different input on every run (the four-player scenario's draw
  counts diverged from tick 115 with them, and matched tick for tick without
  them). They are not used. `GE_DRIVE=1` also walks Bond into the first wall
  and leaves him there, so it was no use as a route either.
- Replay matches by tick, so a generated route puts the fork and stock at the
  same position and view on the same tick (checked by screenshots at tick 1,400
  and 2,800 in Facility).
- Fixed tick makes every frame do a whole 60 Hz game tick; in normal uncapped
  play most frames are sub-ticks, so the in-game counter reads higher. The
  suite compares cost per frame of full work.

**Baseline, stock 1.0.2b against Iron Sights at `21ccff3`** (2026-11-15; the
development laptop, an i7-10870H with an RTX 3070 Laptop GPU; 1920x1080
visible window; five repeats, medians; 120 runs):

| Scenario | Stock fps (default / matched) | Fork fps, default | Fork fps, matched | Stock render / game ms, matched | Fork render / game ms, matched |
|---|---:|---:|---:|---:|---:|
| dam-walk | 1168 / 1230 | 481 (-59%) | 788 (-36%) | 0.53 / 0.16 | 1.05 / 0.44 |
| streets-fight | 917 / 1068 | 329 (-64%) | 562 (-47%) | 0.66 / 0.13 | 1.52 / 0.44 |
| depot-fight | 979 / 1181 | 367 (-62%) | 645 (-45%) | 0.56 / 0.12 | 1.28 / 0.42 |
| jungle-fight | 912 / 1033 | 402 (-56%) | 563 (-46%) | 0.75 / 0.20 | 1.51 / 0.58 |
| cradle-fight | 718 / 834 | 294 (-59%) | 449 (-46%) | 0.95 / 0.16 | 1.97 / 0.57 |
| temple-4p | 907 / 1065 | 306 (-66%) | 764 (-28%) | 0.70 / 0.15 | 1.24 / 0.89 |

- At default settings the fork draws 34-44% of stock's frames a second on
  every scenario. Its 1% lows fall the same way (91-174 against 205-439).
- With settings matched and the fork's graphics features off it draws 53-72%.
  The renderer then takes about twice stock's time per frame and the game code
  about three times (six times in four-player split screen). That gap remains
  with those settings off, so it comes from fork work the preset does not
  switch off; profiling has to say which.
- The fork's default-on graphics (2x MSAA, anisotropy, Tone Mapping, Baked
  Lighting, the reflections) take a further 29-60% of its own frame rate.
- Stage loads were 17-48% longer at default settings (54-128 ms against
  36-109 ms) and equal with settings matched.
- The fork still drew 294-481 frames a second at its defaults on this machine;
  the cost matters on weaker hardware and for headroom.

Read the default-preset numbers as approximate. Two other sessions were
building and running game audits on the machine: processor use across it was
41% in the median run and peaked at 94%, and average fps ranged by up to 64%
between repeats of one build. The matched preset ran in a quieter spell
(median 34%, ranges of 8-22%). Twenty runs were repeated because another game
process overlapped them; none stayed overlapped. The ratios agree across
scenarios and both presets, so the direction and rough size hold; the
individual figures need a rerun on an idle machine. The results file is local
(`build_win/bench-results/baseline.json`, ignored by Git) and is not needed
later: before and after are always measured together.

**Browser baseline, Iron Sights at `bf052df`** (2026-11-15; the same laptop;
Chromium 157 headless on ANGLE/Direct3D 11, 1280x960 canvas; two repeats,
medians; 24 runs; processor time per frame in milliseconds):

| Scenario | Browser render / game, default | Browser render / game, matched | Windows fork render / game, matched |
|---|---:|---:|---:|
| dam-walk | 10.06 / 0.67 | 8.48 / 0.59 | 1.05 / 0.44 |
| streets-fight | 11.83 / 0.76 | 9.78 / 0.62 | 1.52 / 0.44 |
| depot-fight | 11.12 / 0.74 | 9.49 / 0.60 | 1.28 / 0.42 |
| jungle-fight | 11.64 / 0.86 | 10.05 / 0.74 | 1.51 / 0.58 |
| cradle-fight | 12.20 / 0.76 | 10.44 / 0.67 | 1.97 / 0.57 |
| temple-4p | 6.58 / 0.96 | 2.69 / 0.80 | 1.24 / 0.89 |

- A single-player frame costs the browser 10.7-13.0 ms of processor time at
  default settings (render plus game), against the 16.7 ms a 60 Hz display
  allows, and 9.1-11.1 ms with settings matched. A 120 Hz display is out of
  reach.
- Nearly all of it is the renderer: 8.5-10.4 ms with the graphics features
  off, five to eight times the Windows build's figure for the same frames.
  The game code is close to the Windows build's (0.6-1.0 ms).
- The graphics features add 1.6-2.1 ms a frame in single player and 3.9 ms in
  four-player split screen.
- Four-player split screen is the cheapest scenario in the browser (2.69 ms
  of renderer with settings matched) although it draws four views. Something
  the single-player scenarios draw and it does not is expensive there; the
  profiling step starts with that.
- These are far steadier than the Windows numbers: render time ranged by 0-4%
  between repeats. Average fps (44-58 at defaults) is not comparable with
  Windows: the unpaced browser run waits on the event loop twice a frame,
  about 4.8 ms each, and the window sizes differ.

**Since FORK-130 (2026-12-11):** the `default` preset holds
`tone_mapping=1` and `baked_lighting=1`. A run sets `GE_WINDOW`, which
starts those two off (FORK-082's capture defaults), so from FORK-082 until
then `default` measured the game without them; `default` figures from
before and after that change do not compare. Scenarios can carry `GE_`
variables of their own (`env`), `cradle-rcp90` and `depot-rockets` were
added, `--scenarios FILE` reads a copy of `scenarios.json`, and `--gpu`
adds GPU time by render pass. Each run's folder now gets the shipped
shader list from beside the executable, as an install has it: until
then a run compiled every shader program at its first draw, in play, so
1% low and 99th percentile figures from before do not compare with
later ones. `--pack FOLDER` links a texture pack into each run.
FORK-130's census page has the first figures taken this way.

**The browser runner's records (FORK-130, 2026-12-18).**
`web/tools/bench-audit.mjs` saves each run's game log as `<run>.log`
beside its frame log, and the first launch's as `first-launch.log`: the
`ge: late load:` lines and the startup shader preparation time are only
there. When a run's environment has `GE_SHOT` it writes
`<run>.shots.json`, the SHA-256 of each captured frame, and removes the
frames; two folders' files compare a runtime's pictures with another's.
Until this round a browser `GE_SHOT` frame was black: the capture read
`GL_RGB`, which WebGL refuses, and reads `GL_RGBA` there now
(`gfx_sdl_maybe_screenshot`). `MIDAS_BENCH_FIRST_ENV`, a JSON object,
gives the first launch `GE_` variables, since it plays before any plan
entry: a switch that changes startup must be set there too to time a cold
start both ways.

**Not done yet:** a paced mode for frame-time consistency at a fixed rate,
hand-played routes (a scenario takes one as `route_file`), Linux, and a guard
against other programs in the browser runner. Only headless Chromium was
measured; Firefox, Safari and phones were not. Stock's repeats of the fight
scenarios vary by a few draw batches on some ticks, well inside the report's
tolerance.

**Shared hooks for later merges:** [hitchlog.c](../port/src/hitchlog.c) (inherited)
gains one call to `portBenchFrame` after it takes its counters; keep it there
if upstream changes that function, and keep `stock.py`'s anchor text in step
(`test_bench.py` checks both). `port_console_env.h` lists the three new
`GE_BENCH*` names. [pcsched.c](../port/src/pcsched.c) times the unpaced browser
yield at the top of `portPumpEvents` (inside its existing `__EMSCRIPTEN__`
block). No upstream file changes otherwise.

**A gun for the whole run (2026-12-11).** `GE_BENCH_WEAPON=<item>` (an
`ITEM_IDS` number; 9 the ZMG, 14 the RC-P90) has player 1 hold that gun in
the right hand for the whole run, emptying the left: from the fork's tick
block in `lvlRender` (`src/game/lv.c`, one call beside
`portDualZmgTick`), `port_bench_weapon.c` asks for it whenever the right
hand's next weapon is another, so it survives the stage's own start
equip, and logs `ge: bench: weapon N requested` each time (twice a run on
Dam and Cradle). It is its own file, not `port_bench.c`, because
`stock.py` compiles `port_bench.c` into stock 1.0.2b. Added for Hip-Fire
Arms' cost (FORK-075), which the routes' pistol never shows; checked with
kept runs' `GE_SHOT` pictures (the ZMG in hand at frames 1,500 and 3,000,
the fight route's reloads in its ammo count). `port_console_env.h` lists
it; the guide's smoke section says when to use it.

**The rule's scope (owner decision, 2026-12-20).** `AGENTS.md`'s Render
performance rule had asked for the smoke benchmark, a profile and a browser
Render ms check for anything drawn or computed every frame. The owner
narrowed it three ways after the red reticle's changes (FORK-010): three
hidden before-and-after sessions of about ten minutes each, and a browser
check that would have taken two builds and four passes, on routes that hold
no aim and have Always Crosshair off, so that none of them drew the
reticle or the cross and every run could only show the rest of the frame
unchanged.

- The benchmark is for a change that can alter what every frame costs: a
  render pass or post-process, a shader, a mesh or texture built or uploaded
  every frame, or code every draw or triangle goes through. A mark or HUD
  element of a fixed number of triangles through an existing path records
  its triangle and draw-call change in its entry instead, priced at
  FORK-111's per-triangle figure when the count rises.
- The runs must draw the change: an `--env` switch, a weapon or a pair of
  presets puts it on screen, and a change that cannot be put in a route is
  recorded as not timed, with its reason. A run that never draws the change
  is not recorded as its measurement.
- The browser runner's Render ms is checked only for a shader, a render
  pass or GL state handling that the browser build compiles.

The rules against asking the GL driver a question in a per-frame path, the
`PERF` markers and load before play are unchanged and cover every change.
A periodic full run on `main` as a backstop was offered and not taken.
No count was made of how many of the recorded benchmarks had found a cost,
as there was for the gallery (FORK-022); 31 of the 134 entries name a
smoke benchmark or a Render ms figure.
[The guide](../scripts/port/benchmarks.md#smoke-check-for-a-render-change)
says the same and how to check that a route draws the change.

**Hidden by default (owner decision, 2026-12-11).** The owner uses the
laptop while sessions measure, and visible runs kept opening windows over
their work. `AGENTS.md` ("Local build artifacts", "Render performance" and
the repo-local guidance) now has sessions start the game hidden wherever a
tool allows, `bench.py run --hidden` included, and run visible only when
the owner says the machine is free; the guide's method note and smoke
command say the same. Hidden runs were measured slower and noisier (about
30 %), so a hidden figure is compared only with hidden ones from the same
session, and an entry says which kind it gives. `GE_WINDOW_HIDDEN=1`,
added for macOS (MAC-002), was said here to hide a Windows run started by
hand as well, but the code honoured it only on a Mac and the windows showed.
Since 2026-12-26 `gfx_sdl2.cpp` honours it on Windows too: a 900-frame Dam
run with it never had a visible window, and its `GE_SHOT` picture was whole. `late_load_audit.py` was the one tool that could not
hide its windows; it now does by default (FORK-090).

**Sources:** [port_bench.c](../port/src/port_bench.c),
[port_bench_weapon.c](../port/src/port_bench_weapon.c),
[bench.py](../scripts/port/bench/bench.py) (runner),
[bench_plan.py](../scripts/port/bench/bench_plan.py) (settings, environment,
routes, host checks), [bench_metrics.py](../scripts/port/bench/bench_metrics.py)
(numbers), [bench_report.py](../scripts/port/bench/bench_report.py) (Markdown),
[stock.py](../scripts/port/bench/stock.py),
[bench_web.py](../scripts/port/bench/bench_web.py) and
[bench-audit.mjs](../web/tools/bench-audit.mjs) (browser),
[scenarios.json](../scripts/port/bench/scenarios.json),
[the guide](../scripts/port/benchmarks.md) and `AGENTS.md`'s repo-local guidance.

**Checks:** `python scripts/port/test_bench.py` (36 tests: metrics, run planning
for Windows and the browser, route generation, host checks, report, stock
patching, and that the fork's
hook and the inventory's baseline match what `stock.py` uses) passed. The
Windows build passed and the frame log was exercised by every run above: a
1,500-tick Dam run replayed twice gave identical draw counts on every tick; the
four-player scenario did the same in both builds; mean draws per frame agreed
to two decimals across all five repeats of every build and scenario. Stock
1.0.2b built from the export with the three harness additions and ran every
scenario. The browser runtime built (`web_build.py video`), the site
assembled, and the browser runner completed all 24 runs with no page errors.
The Bright Builds checks and the settings placement check passed, and the
review gallery regenerated with no changed image. Linux and Steam Deck builds
were not built or run for this change.

**Input idioms:** no menu, prompt or setting was added; the suite is a
development tool run from a shell.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 10) `stock.py` gives a
ref both SDL folders, since one from before the merge reads SDL2's and one
after it SDL3's (the image's copy, or the checkout's `third_party/SDL3-3.4.18`
when the image was built before the merge), and a run copies `SDL3.dll` or
`SDL2.dll`, whichever sits beside the game (`bench_plan.py`, `run_copies.py`,
`lp64_boot.py`). The 13 PowerShell audits copy `SDL*.dll` the same way. The
text above describes the game before it.
