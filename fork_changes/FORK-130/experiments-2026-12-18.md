# Rendering audit: the third round, 2026-12-18

A page of [FORK-130](../FORK-130.md), the rendering performance audit. The
[first round](experiments-2026-12-11.md) and
[the second](experiments-2026-12-12.md) landed on `main`. This round takes
the three leads the second left: what the renderer costs in a browser, the
HD images a stage's load does not know about, and a measurement in a
visible window.

No steady frame gets faster in this round either. In the browser it takes
shader compiles of 11 to 79 ms out of the first seconds of a mission, for
a longer start. On Windows it makes HD textures sharp the first time they
are drawn, where some were drawn from the original images for a moment
first, for a longer load; that changes pictures, and the owner, sent the
side-by-side, kept it (2026-12-18). The room cache, tried in the browser, loses there as it does
on PC. The visible-window measurement was not made.

## Method

- **Windows:** as the earlier rounds: the development laptop (Windows 11,
  i7-10870H, RTX 3070 Laptop, NVIDIA's driver), the 32-bit Windows game
  from this worktree, hidden, 1920x1080, the `default` preset, the owner's
  HD texture pack linked in (`--pack`).
  - `before` is the commit this round started from (`5d33d0fa`), built by
    `stock.py --ref HEAD --name before`.
  - `off` is the final executable with `GE_HD_LEARN=0`: no list of the
    install's own and one texture of an image. The explosion's images
    stay with the effects (item 2), which has no switch.
  - `after` is the final executable with `GE_HD_LEARN=<file>`, a list kept
    outside the run folders. A benchmark or audit run gets a new `Data`
    folder, so a list kept there would never be read back; the file holds
    what three earlier plays of the scenarios wrote, so `after` is a
    stage's second visit.
  - 54 timing runs in one session (six scenarios, three builds, three
    repeats, none marked disturbed), then 24 runs with `GE_SHOT=300` for
    pictures, with a fourth build under the check modes.
  - `late_load_audit.py` toured all 26 stages three times with
    `GE_HD_TRACE=1`: `before`, then the final executable twice with one
    list file, a first and a second visit.
- **Browser:** the runtime built from this worktree
  (`web_build.py video`, `bun run build`), served from the laptop, played
  by `web/tools/bench-audit.mjs` in headless Chrome 158 on ANGLE's
  Direct3D 11, a 1280x960 canvas, the `default` preset, about 50 seconds a
  run. Only Render ms and Game ms compare
  ([the guide](../../scripts/port/benchmarks.md#the-browser-build)), and
  a session's first reading runs high, so a pair is played twice in
  opposite order. A switch that restores the old path is set in the plan
  (`--env`), so both sides are one runtime. Each session is a new browser
  profile, so its first launch prepares its shaders cold.

## Summary

| | Change | Result | Price | Verdict |
|---|---|---|---|---|
| 1 | Browser: the retained twin programs join the startup batch | no shader compiles in play (Streets had 285 to 300 ms of them, 85 ms the longest); slowest frame 178 to 19 ms on Streets, 96 to 15 on Jungle; loads 80 to 100 ms shorter on Depot and Cradle | startup shader preparation 120 to 128 ms, then 207 to 256; in a new browser profile 1.0 s, then 2.1 | keep |
| 2 | HD: the explosion's 28 images belong to the effects | HD from an explosion's first frame; they were read at each stage's first explosion | a stage's load reads 28 more images: 29 to 56 ms and 8 to 9 MB in five scenarios | the owner's, with item 3 |
| 3 | HD: the install's own list, and a texture for each cache entry that draws an image | images read in play, 26 stages: 65, then 10 on a second visit; Streets' fight 16 to 0 | Streets' load 33 ms and 16 MB more, Dam's nothing measurable; no frame time gained | the owner's: it changes pictures |
| 4 | Browser: the room cache | Render ms -22% on Dam, -6% on Cradle, +26% on Streets, +13% in four-player Temple | loads 45 to 53% longer | loser as it stands; default stays off |
| 5 | The browser profile's other costs | named and sized, not acted on | | leads |
| 6 | A visible-window measurement | not made | | open |

## 1. Browser: the retained twins join the startup batch

**What was found.** The browser runner now keeps each run's game log
(`<run>.log`). With the runtime as it was, every mission that shows the
level reflection compiled programs in its first seconds of play:

| Run | Tick | Program | ms |
|---|---:|---|---:|
| Streets | 362 | `0000000010001000 10002001` | 25.7 |
| Streets | 362 | `020d020d818a818a 20000012` or `20000512` (by preset) | 68.7, 71.8 |
| Streets | 427 | `0000000010000108 10002001` | 41.1 |
| Streets | 764 | `020d020d818a818a 20000f13` | 78.8 |
| Depot | 363 | `0000000010001000 10000000` | 24.6 |
| Jungle | 363 | `0000000010001000 10002001` | 10.8 |
| Jungle | 363 | `020d020d818a818a 20002f13` | 71.1 |

Streets' three slowest frames were those ticks: 88.2, 84.2 and 63.3 ms,
199 ms of compiling in a 60-second run. The profile showed it too, as
`getProgramParameter`: 0.07 ms a frame averaged over the run, all of it
the link-status question at a program's build.

Each line is a *retained twin*: the program the level reflection's cube
draws a captured room with, the interpreter's fragment shader with a
vertex shader that takes its transform from uniforms. On the desktop a
program built while a stage loads builds its twin as well (FORK-090). The
browser prepares its shaders another way, in a batch that asks the driver
nothing until a link is reported done (FORK-025), and that path built the
interpreter's programs only. Every listed program's twin was therefore
built at the cube's first use of it, in play, with a status question that
blocks the page until the compile is over.

**What changed.** `gl_ret_program_build`
([gfx_opengl.cpp](../../port/fast3d/gfx_opengl.cpp)) is two steps now,
`gl_ret_program_issue` (sources, compile, attach, link) and
`gl_ret_program_finish` (status, locations), as `GlShaderBuild` already is
for the interpreter's program; the desktop calls them one after the
other, with the compile's status asked as before. The browser's batch
([shader_parallel.inl](../../port/web/shader_parallel.inl),
[shader_prewarm.inl](../../port/web/shader_prewarm.inl)) issues a finished
program's twin into the same window of eight and finishes it when its
link is reported done. A sky or water program gets none: its fragment
shader reads a varying only the interpreter's vertex shader writes, WebGL
refuses the link, and none is ever drawn retained (MAC-002 has the same
note for macOS). Twins are issued only when the rooms are being captured
(Glass Reflections or the level reflection on).

`GE_WEB_TWINS=0` leaves the twins out of the batch, as before. There is no
check mode: the same programs are built from the same sources, only
sooner. A browser without `KHR_parallel_shader_compile` prepares its
shaders one at a time through the desktop's path, which built the twins
already.

**Measured.** Four sessions in the order old, new, new, old
(`GE_WEB_TWINS=0` is old), one run of each scenario in each, both figures
given:

| Scenario | | Render ms | Game ms | Compiled in play, ms | Slowest frame's work, ms | Load ms |
|---|---|---|---|---|---|---|
| Streets fight | old | 1.74, 1.79 | 0.67, 0.67 | 299, 295 | 178.4, 178.9 | 121, 119 |
| | new | 1.65, 1.63 | 0.59, 0.58 | 0, 0 | 19.4, 16.2 | 128, 128 |
| Depot rockets | old | 1.73, 1.72 | 0.76, 0.76 | 24, 26 | 30.9, 33.2 | 259, 223 |
| | new | 1.71, 1.76 | 0.75, 0.78 | 0, 0 | 15.5, 30.6 | 161, 165 |
| Jungle fight | old | 1.92, 1.86 | 0.67, 0.67 | 85, 81 | 96.4, 92.5 | 136, 136 |
| | new | 1.88, 1.92 | 0.64, 0.65 | 0, 0 | 15.4, 15.5 | 125, 127 |
| Cradle fight | old | 2.16, 2.23 | 0.57, 0.57 | 0, 0 | 27.2, 14.2 | 228, 208 |
| | new | 2.20, 2.19 | 0.55, 0.55 | 0, 0 | 14.9, 16.1 | 126, 131 |

- **Steady frames are the same.** Render ms and Game ms are within the
  two sessions' spread on Depot, Jungle and Cradle, and draw batches are
  equal everywhere. Streets reads 0.12 ms lower in Render ms and 0.08 in
  Game ms, which is its 299 ms of compiling spread over 3,600 frames, not
  a cheaper frame.
- **The stalls are gone.** Streets' five compiles, Depot's one and
  Jungle's two no longer happen; the slowest frame's work falls from 178
  to 16 to 19 ms on Streets and from 96 to 15 on Jungle. (Depot's 30.6 in
  one new session is a frame with no compile in it.)
- **Loads get shorter** where the level's own load built twins: capturing
  a stage's rooms built the twins of their programs, 64 to 74 ms on Depot
  and 100 to 109 on Cradle. Those are built at startup now.
- **Startup pays.** Shader preparation takes 120 to 128 ms with the
  browser's shader cache warm and 207 to 256 with the twins (88 of them
  for the 90 listed programs; a sky or water program has none). A session's
  first launch, in a new browser
  profile with nothing cached, takes 1,012 to 1,052 ms without them and
  2,003 to 2,138 with them: a second more, once, while the loading screen
  shows, and again whenever the browser discards its cache. Issuing took
  13 to 15 ms and the longest slice of finishing 3 to 7, so the page
  stays live meanwhile.
- **Pictures show no change.** The runner now writes a SHA-256 of each
  `GE_SHOT` frame (`<run>.shots.json`). Two sessions each way, 13 frames
  of four scenarios: 47 of the 52 frames are equal in all four sessions,
  Streets' all among them. The other five (Depot's first, two late in
  Jungle, two in Cradle) differ between two sessions of the *same* path
  as often as between old and new, so a browser run does not draw the
  same pictures twice and nothing here is the twins'. What differs in
  them was not looked at: the runner keeps hashes, not frames.
- **The capture had to be fixed first.** A browser `GE_SHOT` frame had
  always been black: `gfx_sdl_maybe_screenshot` read `GL_RGB`, which
  WebGL refuses (a `GL error 0x0502` line every two seconds was the
  sign), and the first hashes taken here were 13 equal ones a run. It
  reads `GL_RGBA` in the browser build now, as the tvOS build does.

**One more program for the shipped list.** In a new profile's first
mission (Dam, at tick 318) one interpreter program compiled in play, 37 to
39 ms, with or without the twins: `0000000001080108 10000200`, which
[shaders_base.txt](../../tools/shaders_base.txt) did not hold. It is
added (91 lines). With it a new profile's
first mission compiles nothing in play (three sessions).

## 2. HD: the explosion's images belong to the effects

The second round left, as not done, the images a stage still reads in the
background during play, and guessed at a learned list. The trace
(`GE_HD_TRACE=1`) named them: Streets' fight read 44 and Cradle's 28.
Twenty-eight on each are the explosion: 14 fire frames and 14 smoke
layers, the entries of
[hd_effect_remaps.json](../../port/fast3d/texture_packs/hd_effect_remaps.json).
The pack holds them under keys of its own, and the scope maps the game's
native textures to those keys. `Pack::add` gave an image the group of its
folder only when the scope's own list named its key; an image that is in
the scope only as the target of a remap got no group, so no stage's load
read it, and every stage read all 28 at its first explosion. (Jungle's
shipped list happened to name them, from the tour that wrote it.)

A remap now takes its group from its `source` path, where its image has
none ([hd_texture_pack.cpp](../../port/fast3d/hd_texture_pack.cpp),
`Remap::group`). The 28 are effects, read and uploaded with every stage.
`test_hd_textures.cpp` covers a remap with a source, one without, and an
image that has a group already. This part has no switch of its own;
`GE_LOAD_AHEAD` without its part 1 turns the whole prefetch off.

**Measured**, `before` against `off`, three runs each, medians:

| Scenario | Textures with the load | MB of them | Load ms |
|---|---:|---:|---:|
| Dam walk | 115 to 143 | 80 to 88 | 452 to 525 |
| Cradle fight | 29 to 57 | 11 to 19 | 146 to 181 |
| Temple, four players | 12 to 40 | 25 to 34 | 423 to 479 |
| Streets fight | 85 to 113 | 69 to 78 | 393 to 430 |
| Depot rockets | 72 to 100 | 45 to 54 | 286 to 328 |
| Jungle fight | 80 to 80 | 37 to 37 | 233 to 230 |

Render ms, Game ms, draw batches, the 1% low and the slowest frame are
the same within the runs' range in all six; Depot's rockets spend the same
3.9 ms uploading in play. The reads were already off the render thread,
so this buys no frame time. It buys the picture: an explosion is drawn
from its HD images from its first frame (item 3 has the comparison).

## 3. HD: the install's own list, and a texture for each cache entry

**What was found.** With the explosion's 28 gone, Streets' fight still
read 16 images in play, Dam's walk 4 and Depot's rockets 1. One of Depot's
was the kind the second round expected: an image from another mission's
folder that the shipped list
([hd_stage_prefetch.json](../../port/fast3d/texture_packs/hd_stage_prefetch.json))
does not name. The rest were images the load *had* read. The renderer
keeps a texture for each place and tile setup a native texture is loaded
with, and the HD pack is keyed by what the texture holds; two cache
entries with the same contents ask for the same image, the first takes
the one texture made of it, and the second reads the file again in the
background and is drawn from the original image until it arrives.

**What changed.**

- **`Data/hd_prefetch.txt`**, the install's own list
  ([hd_texture_prefetch.cpp](../../port/fast3d/hd_texture_prefetch.cpp)),
  beside the pack folder as `Data/shaders.txt` is beside the shader list.
  A download image read in play is written there as
  `<stage> <native key>`, by a worker thread, and the stage's next load
  reads the stage's lines with the rest.
- **A line asks for one texture.** An image the stage's folders or the
  shipped list name gets one texture; each line of the install's list
  after the one that made an image wanted adds one, up to four. As the
  load ends each is uploaded (`ge_hd_upload_ahead`), and `find()` hands a
  decoded image over that many times where the upload is off.
- **A stage learns only while its textures are whole.** After the HD
  budget, the cache's cap or a cleared cache has taken an HD texture
  (`ge_hd_node_lost`, set where a cache entry is released), a texture that
  asks again is not one the load missed, and nothing more is written until
  the next load. An image still being read, and one asked for cut down
  (which no whole texture can serve), are not written either. A key is
  written once in a visit.
- **`GE_HD_LEARN=0`** neither reads nor writes the list and makes one
  texture of an image, as before; `GE_HD_LEARN=<file>` keeps the list
  there. `test_hd_prefetch.cpp` (new, run by `test_hd_textures.sh` at
  every width) covers the line's form, a first and a second texture
  learned and read back, the count that comes with an image, each stage's
  own lines, and no learning before the textures are whole, after one is
  lost, or with no list.

**Measured: images read in play.** `GE_HD_TRACE=1`, one run each:

| | Before | First visit | Second | Third |
|---|---:|---:|---:|---:|
| Streets fight | 44 | 16 | 0 | 0 |
| Cradle fight | 28 | 0 | 0 | 0 |
| Depot rockets | 29 | 1 | 0 | 0 |
| Dam walk | 4 | 4 | 1 | 1 |
| 26 stages toured, in all | 65 | 65 | 10 | |

Before's Depot figure is the second round's. The tours meet no explosion,
so their 65 are all of the second kind: 16 stages read some before, 8 on
a second visit (one or two each), where a third or fourth texture of an
image is still to be learned. The tours' list held 74 lines after one
visit and 88 after two. Dam's one is a texture with at least five cache
entries, past the four a load makes.

**Measured: time.** `off` against `after`, three runs each, medians:
Streets makes 113 textures with its load and then 129 (78 to 94 MB), in
430 and 463 ms; Dam 143 and 149 (88 to 91 MB), 525 and 514 ms; the other
four scenarios make the same number. Render ms reads 0.52 to 0.53 on Dam
in all three builds, 0.87 to 0.89 on Cradle, 0.83 in four-player Temple,
0.63 on Streets, 0.68 to 0.69 on Depot and 0.70 on Jungle; Game ms and
draw batches are equal; the 1% low and the slowest frame are within the
runs' range. An earlier set of the same 54 runs, taken before a counting
fault was fixed (below), read the 1% low 15% higher on Streets and Cradle;
this set did not repeat it, so it is not claimed.

In the tours a stage's load is 28 ms longer in the median on a first
visit and 20 on a second (one run each, with single stages as far off as
139 ms either way), 7,522 ms for all 26 against 7,821 and 7,785. Uploads
during play sum to 586, 576 and 554 ms; the worst frame with loading work
in it is 3.6 to 17.6 ms before and 3.5 to 17.2 after; 52 frames are over
the budget each time; no shader compiles in play.

**The counting fault.** The first version counted one texture for an
image's folder and one for each listed key. Jungle's shipped list names
the explosion's keys, which are now in the effects folder too, so Jungle
made 28 textures twice. It showed as Jungle making 108 textures where
`off` made 80. An image the folders or the shipped list name is one
texture now, however many of their keys reach it, and the figures above
are from the build with that fix.

**Pictures.** This part and item 2 change pictures: a texture is drawn
from its HD image at its first draw where it was drawn from the original
image until the background read came in. Thirteen frames of each of six
scenarios, against `before`:

| Scenario | `off` | `after` | What differs |
|---|---|---|---|
| Temple, four players | all identical | all identical | |
| Jungle fight | all identical | all identical | |
| Dam walk | all identical | 2 frames, 4 and 7 pixels | a distant surface |
| Cradle fight | 2 frames, 1 and 82 pixels | 1 frame, 82 pixels | a distant explosion |
| Streets fight | 4 frames | 7 frames | a wall drawn sharp; explosions |
| Depot rockets | 9 frames | 10 frames | every explosion |

The owner was sent two of them side by side: Depot's rocket explosion and
a wall on Streets, each from the original image before and the HD image
after. An unpaced benchmark draws a frame in 3 ms, so a background read
of 10 to 20 ms spans several frames there; at 60 frames a second the same
read is over in one to three.

The owner had the build installed to play and said to land it with this
change (2026-12-18).

`after` and the same build under the check modes drew identical frames in
all but one frame of Cradle (30 pixels in a pane of glass). Cradle does
that with no change at all: two runs of `before` differed from each other
in one frame, and `before` under the check modes in two more. It is not
this round's and is not explained.

**Check modes** (`GE_HD_AHEAD=check`, `GE_HD_SCAN=check`,
`GE_GLSHADOW_CHECK=1`, `GE_TRIHOIST_CHECK=1`, six scenarios): 325 adopted
images read again, none different; 0 mismatches of GL state and of
hoisted triangles; no folder listing different.

**Limits.** A list written by one version is read by the next: when a
later shipped list names a key the install had learned, that image gets
one texture more than it needs, which is the first to go when the HD
budget is passed. Deleting the file is safe.

## 4. Loser as it stands: the room cache in the browser

The second round measured the room cache (`[display] room_cache=2`,
`GE_ROOMCACHE=2`) as a loss on PC and left the browser open, where the
display-list interpreter is the largest single cost. One run each, the
runtime from before this round's changes:

| Scenario | Render ms | Draw batches | Load ms |
|---|---|---|---|
| Dam walk | 1.59 to 1.24 (-22%) | 94 to 48 | 488 to 710 |
| Cradle fight | 2.36 to 2.21 (-6%) | 208 to 75 | 251 to 384 |
| Streets fight | 1.66 to 2.09 (+26%) | 133 to 70 | |
| Temple, four players | 2.43 to 2.75 (+13%) | 165 to 104 | |

It halves the draw batches everywhere and wins only where rooms are
simple. The profile of Streets says why (processor ms a frame on the
page's thread, 4.06 without the cache and 4.67 with it):

- The interpreter does get cheaper: `gfx_sp_tri1` 0.81 to 0.47 and
  `gfx_run_dl` 0.39 to 0.22 of their own time.
- The replay costs more than that saved: `gl_ret_draw` 0.50 and
  `roc_apply_state` 0.49, most of it calls from WebAssembly into WebGL
  (0.68 to 1.53 for all such calls), since a retained draw sets its
  uniforms, vertex array and sampler state each time (`uniform3fv`,
  `uniform4fv`, `bindVertexArray`, `texParameteri`).
- The level reflection's cube is built every frame under the cache
  (`roc_env_cube`, 0.60): the first round's rule, built only when glass
  shows, covers the capture-only mode the default uses, not `room_cache=2`.
- More twins compile in play (`getProgramParameter` 0.07 to 0.14).

The default stays off. To win in a browser the replay would need fewer
calls for a draw (state set once for a run of draws with the same
program and textures, a uniform block in place of single uniforms) and
the lazy cube. Its pictures are a question as well: FORK-086's Room Seams
are not drawn on its replay paths, and it has not been checked with Baked
Lighting.

## 5. The browser profile's other costs

From the same profile of Streets without the cache (4.06 ms a frame on
the page's thread; these are leads, none acted on):

| ms a frame | What |
|---:|---|
| 1.88 | the display-list interpreter (`gfx_run_dl` with what it calls), 1.27 of it in `gfx_sp_tri1` |
| 1.14 | `(program)`: the browser's own time, which no function of the game's owns |
| 0.68 | all calls from WebAssembly into WebGL |
| 0.31 | the HUD's rectangles and text (`gfx_draw_rectangle`), one draw each |
| 0.25 | Baked Lighting's bake (`trace`), which runs for a stage's first seconds |
| 0.14 | `gfx_opengl_load_shader`: the attribute calls at each change of program |
| 0.11 | `bufferData`: each batch's vertices |

Three models also load in play in a browser as a mission's intro ends
(the PPK, the left hand and the suit, 3 to 8 ms each), as the original
game loads them; on Windows they are under the 3 ms a line is printed at.

## 6. Not done: a visible-window measurement

Every figure of all three rounds is from a hidden window or a headless
browser. The owner uses the machine while the runs are made, and a visible
run needs it free; this was not asked for in this round.

## Late loads

- **Windows.** `late_load_audit.py --compare` of the 26-stage tours: a
  first visit has the same late events as `before` in every stage, by
  stage, kind and name, but for one upload of a title-screen glyph in the
  six multiplayer arenas (25 against 26). The two builds draw different
  stamps on the title: `before`, built from an exported tree, calls itself
  `build 0 commit nogit`, and the worktree's build has its number and
  commit. A second visit has the same count of events in every stage;
  uploads move from an original image at first draw to an HD one.
- **Browser.** No `ge: late load: shaders` line is left in the runs of
  item 1; the three models of item 5 are, as before.

## What was not run

- **A visible window** (item 6), another graphics card or driver, the
  Linux, macOS and 64-bit Windows games. The HD changes are in all native
  builds and were run only in the 32-bit Windows one.
- **Another browser, a phone or a tablet.** Only headless Chrome on the
  laptop's NVIDIA card through Direct3D 11 was measured. A browser without
  `KHR_parallel_shader_compile` was not run; its path did not change.
- **Pictures in the browser** for item 1 were compared by hash only, and
  five of 52 frames vary from run to run for a reason not found; none was
  looked at as a picture.
- **A custom pack.** The list holds download images only; a custom pack's
  images are read in the background as before.
- **The list on a real install.** Every run kept its list in a file named
  by `GE_HD_LEARN`; `Data/hd_prefetch.txt` itself was written only by the
  unit test's path and by one benchmark run with no list named (Streets: 15 lines in the run's own
  `Data` folder, none in the main folder's). The owner's play of the
  installed build then wrote the main folder's: four lines for Dam after
  one load of it. No second load of a stage with that list was observed.
- **The HD budget passed with the list in use.** The rule that stops a
  stage learning is covered by the unit test; no run here passed the
  128 MB budget.

## Reproducing

```sh
python scripts/port/bench/stock.py --ref <the commit before> --name before
python scripts/port/bench/bench.py run --hidden --repeats 3 --pack <the HD pack> --preset default \
    --scenario dam-walk --scenario cradle-fight --scenario temple-4p \
    --scenario streets-fight --scenario depot-rockets --scenario jungle-fight \
    --build "before=build_win/bench-before/build/IronSights.exe" \
    --build "off=build_win/IronSights.exe@GE_HD_LEARN=0" \
    --build "after=build_win/IronSights.exe@GE_HD_LEARN=<a list file>"
python scripts/port/late_load_audit.py --exe build_win/IronSights.exe --pack <the HD pack> \
    --env GE_HD_TRACE=1 --env GE_HD_LEARN=<a list file> --keep --out <folder>
python scripts/port/late_load_audit.py --compare <before's folder> <folder>
```

Run the first `bench.py` line once with `--env GE_HD_TRACE=1` and the list
file empty to fill it. Add `--env GE_SHOT=300 --env GE_EXPOSURE_DT=0.016667
--keep` for frames to compare.

```sh
python scripts/port/bench/bench_web.py plan build/web-bench/old --preset default --env GE_WEB_TWINS=0 \
    --scenario streets-fight --scenario depot-rockets --scenario jungle-fight --scenario cradle-fight
python scripts/port/bench/bench_web.py plan build/web-bench/new --preset default \
    --scenario streets-fight --scenario depot-rockets --scenario jungle-fight --scenario cradle-fight
cd web && MIDAS_BROWSER=chrome MIDAS_ANGLE=d3d11 node tools/bench-audit.mjs <rom> ../build/web-bench/new <the served site>
python scripts/port/bench/bench_web.py collect --build old=build/web-bench/old --build new=build/web-bench/new
```

`MIDAS_BENCH_FIRST_ENV='{"GE_WEB_TWINS":"0"}'` gives the old path to the
session's first launch as well, whose log (`first-launch.log`) holds the
cold preparation time. The room cache's pair is the same with
`--env GE_ROOMCACHE=2`, and `MIDAS_BENCH_PROFILE=1` records the profiles.
