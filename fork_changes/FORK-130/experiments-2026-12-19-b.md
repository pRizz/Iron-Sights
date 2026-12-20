# Rendering audit: the fifth round, 2026-12-19

A page of [FORK-130](../FORK-130.md), the rendering performance audit. The
[first](experiments-2026-12-11.md), [second](experiments-2026-12-12.md),
[third](experiments-2026-12-18.md) and [fourth](experiments-2026-12-19.md)
rounds landed on `main`. The owner asked for a fifth on the browser leads
the fourth left (2026-12-19).

The largest thing found was not on that list. Outlined HUD text (the ammo
counters and their like, FORK-056) draws each glyph's outline as the glyph
repeated round a ring, 32 times at 1280x960, and every copy went through
the whole triangle routine twice. Those copies were 42 to 68% of every
triangle the game drew in a frame. Writing the copies from the first
copy's triangles, and not sending the browser a border flag it already
holds, takes 5 to 8% off the renderer's processor time in the
single-player scenarios and 19% off four-player Temple's, with the same
draws and the same pictures. The outline change is the Windows game's too
(Render ms 2 to 15% lower; its frame rate does not move, since the render
thread does not limit it).

## Method

The fourth round's: headless Chrome 158 on ANGLE's Direct3D 11, a
1280x960 canvas, the `default` preset, the runtime built from this
worktree and served from the development laptop (Windows 11, i7-10870H,
RTX 3070 Laptop), played by `web/tools/bench-audit.mjs`. Only Render ms
and Game ms compare
([the guide](../../scripts/port/benchmarks.md#the-browser-build)).

- `before`: the runtime of `fcc9d3b7`, the commit the round started
  from, played through `MIDAS_BENCH_RUNTIME`.
- `ring`: this round's runtime with `GE_WEB_BORDER=0`, so only the
  outline change is on.
- `border`: this round's runtime with `GE_TEXT_RING=0`, so only the
  border flags' change is on.
- `both`: this round's runtime as it ships.

Eight sessions of four scenarios and two repeats, 64 runs: the four in
that order, then in the reverse order. No run is left out: the browser's
own waits read 4.67 to 4.76 ms in every one. The machine ran nothing else
of this work's meanwhile.

The Windows figures are `bench.py run --smoke --hidden` with the owner's
HD pack at 1920x1080: the game of `fcc9d3b7` as installed in the main
folder against this worktree's build, three scenarios, two presets, three
repeats, 36 runs in one session. Hidden runs: only figures of that kind
compare.

## Summary

| | Change | Result | Price | Verdict |
|---|---|---|---|---|
| 1 | An outline's copies after the first are written from the first copy's triangles | browser Render ms -2 to -15% alone; Windows Render ms -2 to -15%; draws and pictures the same | none found | kept; `GE_TEXT_RING=0` is the old path |
| 2 | A program is not sent border flags it already holds (browser) | Render ms -3 to -5% alone, beyond the runs' range on Dam and Cradle | none found | kept; `GE_WEB_BORDER=0` is the old path |
| | Both | Render ms -5 to -8% single-player, -19% four-player Temple | | |
| 3 | Leads sized and not acted on | | | below |

## 1. An outline's copies are written from the first

**What was there.** `textrelated.c` tags an outlined glyph
(`PORT_TEXT_OUTLINE`) and `gfx_draw_rectangle` in
[gfx_pc.cpp](../../port/fast3d/gfx_pc.cpp) repeats its rectangle round
the square one native pixel out, copies at most a framebuffer pixel apart
(FORK-056): 2(2nx+1) + 2(2ny-1) copies, which is 32 at 1280x960, 40 at
1080p and 72 at 2160p. Each copy was two calls of `gfx_sp_tri1`, which
works out the draw's whole state, finds it unchanged and writes three
vertices of 10 or more floats each.

A counting build of the Windows game (the same display lists; a temporary
counter, since removed) at 1280x960, a frame's average over each
scenario:

| Scenario | Triangles submitted | Drawn | Outline copies | Their triangles, of those drawn |
|---|---:|---:|---:|---:|
| Dam | 2,337 | 932 | 198 | 42% |
| Streets | 3,207 | 1,582 | 489 | 62% |
| Cradle | 3,350 | 1,825 | 524 | 57% |
| Four-player Temple | 5,531 | 2,653 | 904 | 68% |

The most in one frame was 1,922 copies (Cradle).

**The change.** The copies of one glyph differ only in where they are.
The first copy goes through `gfx_sp_tri1` as before. If that wrote
exactly its two triangles, one after the other, to the vertex buffer and
nowhere else, the block is kept (`gfx_text_ring_keep`), and each further
copy is that block with its six positions put in (`gfx_text_ring_copy`):
the same floats in the same order, the same counters, and the buffer
drawn when it fills at the same triangle as before. Anything else (a
triangle kept for the sorted translucent pass, a full buffer between the
two, a room being recorded, a glint or glass corner) and that glyph goes
the long way. The kept block is checked against the positions before it
is trusted, so a change to where `gfx_sp_tri1` writes them turns the
short way off and not the picture wrong.

`GE_TEXT_RING=0` sends every copy through `gfx_sp_tri1`, as before.
`GE_TEXT_RING=check` does that too and compares each copy's floats with
what the short way would have written (`ge: textring:` lines). Marked
`PERF(FORK-130)` at `gfx_text_ring_mode` and in `gfx_draw_rectangle`.

**Check mode.** Four scenarios on Windows and the same four in the
browser: 5,600,000 copies written both ways in each by the last lines
printed (one every 200,000), 0 mismatches, 0 not compared.

**Browser,** Render ms, the mean of four runs and their range:

| Scenario | before | ring | border | both |
|---|---:|---:|---:|---:|
| Dam | 0.92 (0.92-0.93) | 0.91 (0.90-0.91) -2% | 0.88 (0.86-0.89) -5% | 0.86 (0.84-0.88) -7% |
| Streets | 1.01 (0.99-1.04) | 0.95 (0.94-0.96) -7% | 0.99 (0.98-1.00) -3% | 0.93 (0.91-0.95) -8% |
| Cradle | 1.40 (1.39-1.41) | 1.35 (1.34-1.36) -3% | 1.37 (1.34-1.38) -3% | 1.33 (1.31-1.34) -5% |
| Four-player Temple | 1.43 (1.40-1.46) | 1.21 (1.19-1.26) -15% | 1.39 (1.37-1.41) -3% | 1.16 (1.15-1.17) -19% |

Game ms is the same in all four (0.48 to 0.50 single-player, 0.73 to
0.74 in Temple), as are draw batches a frame (94, 133, 208, 165), loads
(within their range) and the 1% low (61.5 to 70.5 fps, every build inside
the others' range). No `ge: late load:` line in any of the 64 runs.

Profiles, one run of each, main thread ms a frame:

| | Temple before | Temple new | Cradle before | Cradle new | Streets before | Streets new | Dam before | Dam new |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Main thread | 3.75 | 3.34 | 3.48 | 3.24 | 3.04 | 2.79 | 3.19 | 2.98 |
| `gfx_run_dl`, inclusive | 1.609 | 1.242 | 1.738 | 1.601 | 1.209 | 1.074 | 1.177 | 1.076 |
| `gfx_sp_tri1`, self | 0.642 | 0.328 | 0.669 | 0.581 | 0.469 | 0.346 | 0.365 | 0.335 |
| `gfx_draw_rectangle`, inclusive | 0.490 | 0.236 | 0.139 | 0.076 | 0.218 | 0.105 | 0.079 | 0.046 |
| `uniform3fv`, self | 0.023 | 0.004 | 0.029 | 0.003 | 0.021 | 0.005 | 0.044 | 0.001 |

**Windows,** the smoke benchmark, hidden, the median of three:

| Preset, scenario | Render ms before | new | Average fps before | new |
|---|---:|---:|---:|---:|
| default, Cradle | 0.86 | 0.82 (-5%) | 332 | 335 |
| default, Dam | 0.52 | 0.51 (-2%) | 347 | 346 |
| default, four-player Temple | 0.82 | 0.71 (-14%) | 293 | 293 |
| matched, Cradle | 0.83 | 0.80 (-3%, within the range) | 404 | 405 |
| matched, Dam | 0.46 | 0.45 (-2%, within the range) | 468 | 463 |
| matched, four-player Temple | 0.77 | 0.65 (-15%) | 417 | 417 |

Game ms and draws are the same (245, 122, 187). The frame rate does not
move: on Windows the render thread does not limit it (the census). Loads
read 8 to 16% shorter in three of the six cells and the same in the
rest; nothing in the change runs in a load, so that is the session's
own variation. Profiles of one run each (`GE_PROFILE`, all threads,
inclusive ms a frame): `gfx_sp_tri1` 0.424 to 0.304 in four-player
Temple and 0.370 to 0.330 on Streets; `gfx_draw_rectangle` 0.216 to
0.116 and 0.096 to 0.064.

**Pictures.** Every 300th frame, 13 a run, `GE_EXPOSURE_DT` fixed.

- Windows, 1280x960: the old path twice, the new path and the check mode
  on four scenarios. All of Dam's, Cradle's and Temple's frames are equal
  in all four runs. One Streets frame of the new path's run differed from
  the old path's in 5 pixels by 1 level, in the middle of the picture
  and away from any text; four more runs of each path on Streets were
  then equal in every frame, all eight.
- Browser: the old paths twice, the new paths twice and the check modes.
  Streets' frames are equal in all five. Cradle's and Dam's differ in the
  frames the fourth round found to vary (Cradle 300 and 3,600, Dam 600
  and 900), between two runs of one path as much as between paths.
  Temple's hashes at first looked to follow the path in four frames, so
  Temple was played four more times with the frames kept (the old paths,
  each change alone, both): the hashes fell differently again, the old
  path giving the value the new one had, and the frames that differ do
  so in 1 or 2 pixels by 1 level (once 4), never in text. That is the
  browser's own variation.

## 2. A program is not sent border flags it already holds

**What was there.** WebGL has no border-clamp sampling, so the browser's
shaders take a flag per tile (`uWebBorder0`, `uWebBorder1`, FORK-024).
`portWebSamplerSync` in [sampler.cpp](../../port/web/sampler.cpp) sent
both tiles' flags to the program at every sampler change and every
change of program, whether or not that program already held them. Each
send is a call out of the wasm runtime: `uniform3fv` alone was 0.021 to
0.044 ms a frame in the profiles, before the cost of the call.

**The change.** A program keeps its uniforms, so each program remembers
the flags it was last sent (`web_border_pushed` beside
`web_border_locations` in [gfx_opengl.cpp](../../port/fast3d/gfx_opengl.cpp),
for the interpreter's programs and the retained twins) and an equal
value is not sent again. The first sync after a program is linked always
sends. The fault FORK-024 fixed, a glyph's flag left for a later sky or
water draw, is a flag another draw set in the same program; the
remembered value is that program's own, so such a draw still sends.

`GE_WEB_BORDER=0` sends every time, as before. `GE_WEB_BORDER=check`
reads the program's value back (`glGetUniformfv`, in the check mode
only) wherever a send is skipped (`ge: webborder:` lines). Marked
`PERF(FORK-130)` at `samplerMode` and at the two `web_border_pushed`
members.

**Check mode.** The four scenarios: 3,200,000 skipped sends read back, 0
mismatches, none with another program bound.

**Figures.** The `border` column above: -5% on Dam and -3% on Cradle,
beyond the runs' range; -3% on Streets and Temple, within it.
`uniform3fv` falls to 0.001 to 0.005 ms a frame.

## 3. Leads sized and not acted on

From the profile of the runtime before this round, per frame:

- **The arm mesh in a four-player match:**
  `portArmMeshBuildJoinedSurface` 0.205 ms inclusive in Temple, 0.059 in
  Cradle. Keeping the built mesh between frames is the census's lead; the
  left arm's watch hands move every frame, the lists and vertices live in
  the frame's arena, and the code is under the arm contracts. Not
  attempted: four-player only, and the riskiest of these.
- **A vertex array object for each program:** `vertexAttribPointer`,
  `enableVertexAttribArray` and `disableVertexAttribArray`, made at
  each change of program, are 0.06 ms a frame of self time. Every pass
  that sets its own
  arrays (glint, glass, bloom, the grade, X-ray, the retained draws)
  would have to be gone through. Not attempted.
- **`bufferData`,** 0.09 to 0.16 ms: one upload a draw, and the bytes
  must cross to the GPU process either way. The outline's copies are
  still most of those bytes.
- **Baked Lighting's bake** (`trace`, 0.14 ms) is not a steady cost: the
  browser has no bake thread, so it works to a budget in each frame
  until the level is done.
- **The interpreter** after this round: `gfx_run_dl` 1.07 to 1.60 ms
  inclusive, `gfx_sp_tri1` 0.33 to 0.58 ms of it and `gfx_run_dl`
  itself 0.32 to 0.34.
- **`(program)`,** 1.0 to 1.1 ms, is the browser's own.

## Late loads

Neither change adds or moves a load: no asset, texture, shader, pass,
file read or GL object. The late-load audit was not run again; the 64
timing runs' logs hold no `ge: late load:` line.

## What was not run

- A visible window, another GPU, driver or browser, a phone or a tablet.
- Resolutions other than 1280x960 in the browser and 1920x1080 on
  Windows. The outline has more copies at a higher resolution (72 a
  glyph at 2160p), so the saving should grow with it; that was not
  measured.
- A recorded play session by the owner. The Windows build was installed
  in the main folder and a preview of the site served; the installed
  game's log shows one start and one load of Dam, and the owner said to
  land the round (2026-12-19).
- `render-flash-audit`, the real-ROM check for the single-frame fault
  the border flags fixed (FORK-024). It fails 41 seconds in, on this
  round's runtime and the same way on the runtime before: its click on
  Resume game is covered by the startup screen, after the game has drawn
  240 frames. The audit's fault is older than this round and is not
  fixed here; the flags' check mode and the pictures stand in for it.
  `sampler-audit` (10 cases), `launcher-game-audit` and
  `touch-game-audit` pass on the new runtime.
- The Linux, macOS and 64-bit Windows games.
- The room cache (`room_cache=2`) with either change.
- The late-load audit, for the reason above.

## Reproducing

```sh
python scripts/port/web_build.py video
cd web && bun run build && node tools/serve-site.mjs 4197 /Iron-Sights/
python ../scripts/port/bench/bench_web.py plan ../build/web-bench/ring --preset default --scenario dam-walk --scenario streets-fight --scenario cradle-fight --scenario temple-4p --repeats 2 --env GE_WEB_BORDER=0
MIDAS_BROWSER=chrome MIDAS_ANGLE=d3d11 node tools/bench-audit.mjs ../baserom.u.z64 ../build/web-bench/ring http://127.0.0.1:4197/Iron-Sights/
python scripts/port/bench/bench.py run --hidden --keep --repeats 1 --env GE_SHOT=300 --env GE_EXPOSURE_DT=0.016667 --build old=build_win/IronSights.exe@GE_TEXT_RING=0 --build new=build_win/IronSights.exe --build chk=build_win/IronSights.exe@GE_TEXT_RING=check
```

`--env GE_TEXT_RING=0` in the plan gives the flags' change alone, both
give the old paths and neither the runtime as it ships; the runtime
before goes in a folder named by `MIDAS_BENCH_RUNTIME`. The check modes'
lines are in each run's log.
