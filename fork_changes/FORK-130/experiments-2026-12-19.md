# Rendering audit: the fourth round, 2026-12-19

A page of [FORK-130](../FORK-130.md), the rendering performance audit. The
[first](experiments-2026-12-11.md), [second](experiments-2026-12-12.md) and
[third](experiments-2026-12-18.md) rounds landed on `main`. The owner asked
for a fourth on the browser's leads only (2026-12-19), so the
visible-window measurement and the HD images still read in play are left
where the third round put them.

This is the first round that makes a steady frame faster. The browser
build prepared half its functions to be paused part-way through, the
renderer's inner loops among them, though the game only ever pauses in a
few places near the top of its loop. With that taken away the renderer's
processor time falls by 29 to 35% in four scenarios and the game's by 7 to
9%, with the same draws and the same pictures. Turning the linker's
assertions off as well, with the check on pauses kept, takes it to 33 to
40% and shortens loads by a fifth to a quarter; that has a price in what
an abort says, so it was measured and put to the owner, who had it turned
off (2026-12-19). The shipped runtime is the one called `a0a` below.

## Method

The third round's: the runtime built from this worktree
(`web_build.py video`, `bun run build`), served from the development
laptop (Windows 11, i7-10870H, RTX 3070 Laptop), played by
`web/tools/bench-audit.mjs` in headless Chrome 158 on ANGLE's Direct3D 11,
a 1280x960 canvas, the `default` preset, about 50 seconds a run. Only
Render ms and Game ms compare
([the guide](../../scripts/port/benchmarks.md#the-browser-build)).

A link option cannot go in a plan, so the builds here are runtimes, played
on one site through the runner's new `MIDAS_BENCH_RUNTIME`:

- `before`: the runtime of `67d0751a`, the commit the round started from.
- `ind`: this round's sources linked as before
  (`-DGE_WEB_ASYNCIFY_INDIRECT=ON`), the old path.
- `new`: this round's sources and link.
- `a0a`: `new` with `-sASSERTIONS=0` and the pause check kept
  (`-sBINARYEN_EXTRA_PASSES=--pass-arg=asyncify-asserts`).
- `a0`: `new` with `-sASSERTIONS=0` alone.

`ind`, `a0a` and `a0` are the `new` build's objects linked again with the
other options. Twelve sessions of four scenarios and two repeats, 96 runs:
the five runtimes in the order above, then in the reverse order, then
`new` and `before` once more. Eleven runs are left out, four at the end of
the first `a0` session and seven of the second `new` session: the
browser's own waits read 5.2 to 6.9 ms in them where every other run
reads 4.7 to 4.8, and Game ms read 0.04 to 0.35 higher, so something else
had the machine. The third `new` session was taken for that reason.
Render ms in those runs read within 0.06 ms of the others.

## Summary

| | Change | Result | Price | Verdict |
|---|---|---|---|---|
| 1 | Pauses reached by direct calls only: the link instruments 167 functions for a pause where it instrumented 1,842 | Render ms -29 to -35%, Game ms -7 to -9%, the 1% low 6 to 11% higher, loads 3 to 10% shorter, the download 0.86 MB smaller; draws and pictures the same | a pause may no longer sit under a call through a pointer; a check in every build enforces it | kept |
| 2 | The linker's assertions off, the pause check kept | a further 4 to 5 points of Render ms (-33 to -40% in all), loads 19 to 28% shorter than before, no model load over 3 ms in play | an abort says less, and the guard on a pause that arrives through a JavaScript import goes | kept, at the owner's word (2026-12-19); `web_build.py video --assertions` links with them |
| 3 | The same without the pause check | -36 to -42% in all | as 2, and a pause through an uninstrumented function is no longer trapped | not recommended |
| 4 | The profile after the change | named and sized | | leads |

## 1. Pauses reached by direct calls only

**The finding.** A browser gives a page one thread, and the game's loop
never returns, so the build pauses the game where it stands to hand the
page its event loop (Emscripten's Asyncify): after each swap, and where
the game waits for a message. A function that can be on the stack at a
pause is instrumented: it tests a state word after every call and can
save and restore its locals. The linker cannot see where a call through a
function pointer goes, so by default it assumes any of them can pause,
and everything above one is instrumented too. In the runtime of
`67d0751a` that was 1,842 of 3,727 functions, with the display-list
interpreter among them: `gfx_sp_tri1` read the state word in 946 places,
`gfx_run_dl` in 686, `gfx_opengl_draw_triangles` in 525.

The game pauses in six kinds of place, all reached from `main` by direct
calls. Recorded over a first start, a mission and a four-player match
(17,941 pauses, `MIDAS_BENCH_YIELDS=1`):

| Pauses | Stack, innermost first |
|---:|---|
| 8,784 | `portPumpEvents < osRecvMesg < bossEntry < main` |
| 8,645 | `bossEntry < main` (the swap, inlined) |
| 452 | `portWebStartupProgress < main` |
| 38 | `portWebStartupProgress < portIconWorkerCapture::$_1::operator()() const < portIconWorkerCapture < bossEntry < main` |
| 20 | `portPumpEvents < osRecvMesg < joyCheckStatusThreadSafe < bossEntry < main` |
| 2 | `portWebStartupProgress < bossEntry < main` |

**The change.**

- The link says a call through a pointer never pauses
  (`-sASYNCIFY_IGNORE_INDIRECT=1` in
  [emscripten.cmake](../../cmake/emscripten.cmake)), so only the
  functions that reach a pause by direct calls are instrumented: 163 of
  the game's, 167 with the pause's own four. `gfx_sp_tri1` and the rest
  of the interpreter are not among them.
- Two pauses did sit under a pointer call, and both were the swap's: the
  renderer called the window code through its `gfx_wapi` table, and SDL
  reached its own pause through its video driver's table. In the browser
  build `gfx_run` now calls the swap by name
  (`gfx_sdl_web_swap_buffers_begin`), its entry in the table is empty,
  SDL's pauses are turned off (`SDL_HINT_EMSCRIPTEN_ASYNCIFY`) and the
  swap makes the same pause itself, `emscripten_sleep(0)`. The hitch
  audits' switch, `SDL_EMSCRIPTEN_ASYNCIFY=0`, still takes that pause
  away: a run with it shows no pause at the swap and 0.00 ms of swap
  wait. The edits are in
  [gfx_pc.cpp](../../port/fast3d/gfx_pc.cpp) and
  [gfx_sdl2.cpp](../../port/fast3d/gfx_sdl2.cpp), under
  `__EMSCRIPTEN__`, each marked `PERF(FORK-130)`.
- **The old path:** `web_build.py video --asyncify-indirect`
  (`-DGE_WEB_ASYNCIFY_INDIRECT=ON`) links as before. It is a build
  option, since the instrumentation is made at link time; `ind` above is
  that build, and it reads as `before` does in every figure.

**What keeps it true.** A pause under a pointer call is not saved, and
the game would resume in the wrong place: the first trial link, made
before the swap was called by name, stopped at its first swap. So the
rule is checked where it can be broken, in the build:

- [web_asyncify.py](../../scripts/port/web_asyncify.py) `check` reads the
  linked runtime's disassembly and fails when a function that is in the
  function table can reach a pause by direct calls, unless
  [web_asyncify_reviewed.txt](../../scripts/port/web_asyncify_reviewed.txt)
  has it with the places it can wait and the reason none of them pauses.
  It fails again when those places change. `web_build.py video` runs it
  after every release link; its reach analysis and the linker's agree on
  the 163 functions exactly.
- 23 functions are on the list, in three groups. SDL's own (thread,
  audio-capture and software-framebuffer code, and its spinlock): SDL
  pauses only with the hint on, and the hint is off before SDL starts.
  The scheduler's and the audio manager's thread entries: the port runs
  no game threads, `osCreateThread` never calls an entry. The arm, replay
  and recording callbacks that read the ROM: `osPiStartDma` posts its
  reply before `romCopy` receives it, so the receive finds a message and
  never pumps.
- `web_asyncify.py stacks` reads recorded pauses and fails when a
  function on a stack reached the next through a pointer; the table
  above passed it.
- With assertions on, as they are, the runtime also traps a pause that
  unwinds through an uninstrumented function, and refuses a pause that
  arrives through a JavaScript import not declared as pausing.
- [test_web_asyncify.py](../../scripts/port/test_web_asyncify.py) covers
  the reader, the two checks and the list's format; the browser workflow
  runs it.

**Figures.** Means of the runs kept, with their range; six runs of
`before`, four or five of `new`, four of the others, three of `a0`.

| Render ms | before | ind | new | a0a | a0 |
|---|---|---|---|---|---|
| Dam | 1.39 (1.38-1.42) | 1.41 (1.41-1.42) | 0.99 (0.99-1.00), -29% | 0.93 (0.91-0.94), -33% | 0.89 (0.88-0.89), -36% |
| Streets | 1.61 (1.57-1.68) | 1.60 (1.59-1.61) | 1.11 (1.08-1.15), -31% | 1.04 (1.01-1.10), -35% | 0.99 (0.98-1.01), -38% |
| Cradle | 2.12 (2.10-2.14) | 2.13 (2.12-2.14) | 1.49 (1.46-1.54), -30% | 1.39 (1.38-1.41), -34% | 1.35 (1.34-1.36), -36% |
| Temple, four players | 2.34 (2.31-2.41) | 2.34 (2.31-2.36) | 1.53 (1.49-1.56), -35% | 1.41 (1.39-1.45), -40% | 1.37 (1.35-1.40), -42% |

| Game ms | before | ind | new | a0a | a0 |
|---|---|---|---|---|---|
| Dam | 0.54 (0.53-0.55) | 0.53 | 0.49 (0.49-0.50), -9% | 0.48, -10% | 0.47, -12% |
| Streets | 0.56 (0.54-0.59) | 0.55 | 0.52 (0.51-0.55), -7% | 0.52, -7% | 0.49, -11% |
| Cradle | 0.54 (0.53-0.57) | 0.54 | 0.50 (0.48-0.52), -8% | 0.48, -12% | 0.47, -13% |
| Temple, four players | 0.81 (0.79-0.84) | 0.80 | 0.74 (0.73-0.75), -8% | 0.73, -9% | 0.72, -11% |

| | before | new | a0a |
|---|---|---|---|
| Render and game together, ms: Dam, Streets, Cradle, Temple | 1.93, 2.16, 2.66, 3.15 | 1.49, 1.63, 1.98, 2.27 | 1.41, 1.56, 1.87, 2.15 |
| The 1% low, fps | 63.2, 61.0, 56.2, 62.7 | 68.9, 64.7, 62.2, 68.6 | 70.4, 64.2, 64.2, 68.3 |
| The slowest frame, ms | 22, 23, 22, 25 | 20, 25, 24, 22 | 19, 26, 22, 22 |
| A stage's load, ms | 167, 121, 128, 78 | 155, 117, 115, 72 | 127, 87, 96, 63 |
| Draw batches a frame | 94, 133, 208, 165 | the same | the same |
| Startup shader preparation, new profile, ms | 2,041 to 2,159 | 1,885 to 2,277 | 1,987 to 1,997 |
| `ProjectMidas.wasm`, bytes | 5,031,060 | 4,173,911 | 4,170,222 |

The slowest frame is within its range in every column: a browser's
longest frame here is the browser's, not the game's. Frame rates are not
compared: an unpaced browser run waits about 4.7 ms twice a frame
whatever the game does, so 87 fps became 92.

**The profile.** One profiled run of each, processor time on the page's
main thread per frame:

| | Temple before | Temple new | Cradle before | Cradle new |
|---|---:|---:|---:|---:|
| The main thread | 5.15 | 3.78 | 4.67 | 3.74 |
| `gfx_run_dl`, inclusive | 2.83 | 1.67 | 2.62 | 1.89 |
| `gfx_sp_tri1`, inclusive | 1.82 | 1.01 | 1.69 | 1.21 |
| `gfx_sp_tri1`, self | 1.21 | 0.60 | 1.14 | 0.67 |
| `gfx_draw_rectangle`, inclusive | 0.85 | 0.48 | 0.26 | 0.17 |
| Calls out to the browser (`wasm-to-js`), inclusive | 0.83 | 0.72 | 0.78 | 0.80 |

**Pictures.** `GE_SHOT=300` with `GE_EXPOSURE_DT=0.016667`, 13 frames a
run, two sessions of each runtime over the four scenarios. Streets' 13
frames are the same in all four sessions. On Cradle and Temple some
frames differ between two sessions of one runtime (2 frames on Cradle
with either runtime, 4 and 3 on Temple) about as often as between the
runtimes (0 to 4 and 2 to 5), as the third round found. Dam was the
exception at first, with a frame that differed only between the
runtimes, so it was captured three more times with each: 11 frames are
the same in all ten sessions; frame 600 takes four forms among the five
`before` sessions and four among the five `new` ones, with two sessions
of each alike, and frame 900 takes two and three. The frames were kept
for that (`MIDAS_BENCH_KEEP_SHOTS=1`): two forms differ in 6 to 84 pixels
of 1,228,800. Nothing here is the change's.

## 2. The linker's assertions off, at the owner's word

The runtime has been linked with `-sASSERTIONS=1` since the first
prototype. In this build it does two things that cost time in play:
every import, and so every WebGL call, goes through a JavaScript wrapper
with a `try` and `finally` that checks the pause state did not change
(`imports.<computed>` in the profile, 0.62 to 0.70 ms a frame inclusive
of the calls themselves), and every function that is not instrumented
tests the state word after its calls (`gfx_sp_tri1` in 305 places).

`a0a` turns the assertions off and keeps the second check: a further 4 to
5 points of Render ms, 0 to 4 of Game ms, and a stage's load 19 to 28%
shorter than `before`. The game logs a model read in play that takes
over 3 ms: 56 such lines in the 24 `before` runs (3.0 to 7.4 ms, a weapon
or a hand at its first draw), 49 in the 24 `new` runs, none in any
`a0a` or `a0` run. `a0` drops the second check too, for 2 to 3 points
more.

The price is the reason it is not on:

- An abort names less. With assertions on, a failed check, a call
  through a null or wrongly typed pointer and a use of a runtime method
  that was not exported each say what happened; without, the page gets a
  bare trap, and the stack cookie is no longer checked.
- The guard on imports goes: a pause that arrives through a JavaScript
  function calling back into the game would no longer be refused. The
  build-time check does not see through JavaScript.
- `a0` also loses the trap on a pause through an uninstrumented
  function, which is what would catch a wrong line in the reviewed list
  in a player's browser. Keep that one in any case.

Nothing of the game changes either way. The owner, given the figures and
the price, said to turn them off (2026-12-19). `midas_web_target` links
`a0a`'s options by default, marked `PERF(FORK-130)`; the old path is
`-DGE_WEB_ASSERTIONS=ON` (`web_build.py video --assertions`), which is
also the build to reproduce an abort with.

**The final build.** After that the runtime was built by the tool, with
its check (the same 163 functions), and played against the old link
(`web_build.py video --asyncify-indirect --assertions`), sessions in the
order old, final, final, old, with two other sessions' container builds
sharing the machine, so every figure reads higher than in the tables
above and the ranges are wider; no run's waits read over 5 ms.

| | Old link | Final | Change |
|---|---|---|---|
| Render ms: Dam, Streets, Cradle, Temple | 1.62, 1.87, 2.52, 2.69 | 1.04, 1.09, 1.56, 1.55 | -36, -42, -38, -42% |
| Game ms | 0.63, 0.64, 0.66, 0.95 | 0.54, 0.54, 0.56, 0.81 | -14 to -16% |
| A stage's load, ms | 190, 134, 134, 84 | 138, 90, 97, 66 | -21 to -32% |
| The 1% low, fps | 59.6, 55.5, 47.4, 57.7 | 65.8, 64.6, 57.7, 63.5 | +10 to +22% |
| Draw batches a frame | 94, 133, 208, 165 | the same | |
| Model reads over 3 ms in play, 16 runs | 46 | 0 | |

The quiet sets above are the better record of the size; this one shows
the built runtime does what the trial link did. Its pauses were recorded
again (17,923 on the same six stacks, each a run of direct calls), and
its pictures compared in four more sessions: Streets' 13 frames are equal
in all four, and of the other 39 frames 29 are equal in all four and
each of the rest differs between two sessions of one runtime here or in
the sets above.

## 3. The profile after the change: leads

Sized from the `new` profiles above, per frame, not acted on:

- **The interpreter**, 1.67 to 1.89 ms inclusive, is still the largest
  cost, with 0.60 to 0.67 ms inside `gfx_sp_tri1` itself.
- **Calls out to the browser**, 0.72 to 0.80 ms: `bufferData` 0.11 to
  0.18 ms (one a draw), and the attribute calls at a change of program.
- **HUD rectangles**, 0.48 ms in a four-player match: each is a draw of
  its own.
- **Baked Lighting's bake** (`trace`), 0.15 ms.
- **`(program)`**, 1.0 ms, is the browser's own and the same before and
  after.

## Late loads

The runs' logs hold the same kinds of `ge: late load:` line before and
after: model reads only, no shader compiled in play, no GL error. Loads
are shorter (the table above). Nothing new loads late.

## What was not run

- A visible window, another GPU, driver or browser, a phone or a tablet.
  Everything is headless Chrome on one laptop.
- A recorded play session by the owner. The Windows game cannot show
  this change; a preview of the site was served locally for one, and the
  owner said to land the round (2026-12-19).
- The whole of the game under the recorder: the pauses were recorded over
  a first start, Dam and four-player Temple. The other paths were played
  without it: `launcher-game-audit`, `room-exit-audit` (leaving to the
  room and resuming), `control-transition-audit` and `touch-game-audit`
  with its frame-pacing step (15 held frames, 15 waits) pass on the new
  runtime, and again on the final one with assertions off.
- `icon-stage-audit` passes on the new runtime in 3 runs of 9 and on the
  runtime before in 2 of 4: it samples the startup label every 50 ms and
  misses "Starting GoldenEye" in the others. The stage itself ran in
  every run. The fault is older than this round and is not fixed here; a
  session started for it reports that the page takes the startup screen
  down before that step is painted.
- The headless browser build (`web_build.py core`): it did not link at
  the commit this round started from, for duplicate symbols between the
  headless stubs and the game, so its smoke was not run with the new link
  options. `6f70f70a` on `main` has since fixed the link.
- The other leads of item 3.

## Reproducing

```sh
python scripts/port/web_build.py video                       # new; runs the check
python scripts/port/web_build.py video --asyncify-indirect --assertions   # the old link
cd web && bun run build && node tools/serve-site.mjs 4197 /Iron-Sights/
python ../scripts/port/bench/bench_web.py plan ../build/web-bench/new --preset default --scenario dam-walk --scenario streets-fight --scenario cradle-fight --scenario temple-4p --repeats 2
MIDAS_BENCH_RUNTIME=../build/web/video MIDAS_BROWSER=chrome MIDAS_ANGLE=d3d11 node tools/bench-audit.mjs ../baserom.u.z64 ../build/web-bench/new http://127.0.0.1:4197/Iron-Sights/
```

Keep `ProjectMidas.mjs` and `ProjectMidas.wasm` of the other build in a
folder of its own and name it in `MIDAS_BENCH_RUNTIME`. For the recorded
pauses add `MIDAS_BENCH_YIELDS=1`, disassemble the runtime that was
played (`wasm-dis` in the SDK's container) and run
`python scripts/port/web_asyncify.py stacks ProjectMidas.wat
build/web-bench/new/*.yields.json`.
