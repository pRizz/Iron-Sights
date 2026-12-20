# FORK-090 — Load before play: late-load audit, HD prefetch, warm-up frames

**Status:** Implemented on 2026-11-15 at the owner's request, after the owner
reported frames skipped when the shutter opens at the start of Runway. Built
and measured for Windows (RTX 3070 Laptop GPU, NVIDIA driver). The owner
play-tested the Windows build and confirmed the Runway hitch is gone. The
browser, Linux and Steam Deck builds were not built or run.

**The Runway hitch.** Opening the shutter makes the outdoor rooms visible for
the first time. With the HD texture pack on, the renderer then read 60 HD
images from the pack in that one frame, on the render thread, inflating each
PNG with the vendored reference decompressor `puff`: a 330-365 ms frame
(uploads 285-315 ms) against 25 ms with original textures. A profile of the
frame put 98% of the render thread in `import_texture` -> `hd_textures::lookup`
-> `Pack::read` -> `png_decode::rgba`: 69% inflating PNG data in `puff`, 16%
unfiltering rows, 6% creating and uploading GL textures, 3% inflating the ZIP
entry. FORK-053 had kept the download's images on that immediate read on
purpose, so they never showed their originals first.

Inherited behaviour: upstream loads everything on first use, as the N64 did.
The fork's HD packs (FORK-053), shader prewarm (FORK-057) and room-cache and
level-cube passes (FORK-058, FORK-066) added first-use work of their own.

**The rule.** A slightly longer load is better than a stall during play:
`AGENTS.md` ("Load before play") and
[the guide](../scripts/port/late_loads.md). First-use work belongs to the stage
load or the boot, is recorded so later runs load it ahead, or runs in the
background; leaving it on first use needs a reason here.

**What changed:**

- **Late-load reporting** ([port_late_loads.c](../port/src/port_late_loads.c)).
  A stage's load ends with its first frame shown. Every timed load event after
  that is late: `ge: late load:` lines in the log for events of
  `GE_LATEWARNMS` (default 3) ms or more, at most 20 a stage, and every event
  in `GE_LATELOG=<file>`. The existing timing sites now name what they loaded
  (`portHitchNoteItem`: room number, model file, texture number, shader ids,
  the upload's format, size, GL-name wait and HD read). Uploads now include
  the wait for a new GL texture name, and room-cache twin programs are timed
  as shaders.
- **Room tour** ([port_load_tour.c](../port/src/port_load_tour.c)).
  `GE_LOADTOUR=<ticks>[,<settle>]` puts Bond on one pad of every room and turns
  him a full circle there, for audits; it ends the run after the last room or
  when a room finishes the mission (`portLoadTourMissionEnded`, file.c), and
  `portBenchRequestEnd` (port_bench.c) writes the frame log then.
- **Audit** ([late_load_audit.py](../scripts/port/late_load_audit.py),
  [late_load_report.py](../scripts/port/late_load_report.py)): every mission and
  multiplayer-only arena, toured with an isolated copy of the executable, the
  HD pack linked in and the shipped shader list; a report per stage, the
  costliest late events, shaders compiled during play, `--check`,
  `--env GE_LOAD_AHEAD=0` for the old behaviour, and `--learn-prefetch`.
  On macOS each run has its own `HOME` and icon cache (`home`, `icons` in its
  folder) with or without `--video-driver` (MAC-003 Task 6, FORK-093).
  Without it, a Mac game makes the player's
  `~/Library/Application Support/IronSights/IronSights` when it is missing
  and reads the weapon icon cache there. The audit's runs are diagnostic
  (`GE_FRAMES`), so they start no icon worker (`macos/strict` adds one, for a
  run that is not diagnostic).
- **HD prefetch** ([hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp)).
  As a stage starts loading (`boss.c`, `portHdPrefetchStage`) the download's
  images for it are read on 2-8 worker threads: its mission folder in the
  scope (`group_of_path`, `Entry::group`), the in-game effects, and the other
  folders' textures it was seen to draw,
  [hd_stage_prefetch.json](../port/fast3d/texture_packs/hd_stage_prefetch.json)
  (788 native keys for 26 stages, written by `--learn-prefetch`; Runway draws
  about 40 of Dam's). The title gets the gunbarrel. `boss.c` waits for them
  after `lvlStageLoad` (`portHdPrefetchWait`, at most 20 s). A lookup takes the
  image (moved, not copied); in play, a download image not prefetched is read
  on the custom-pack workers and swapped in when ready instead of stalling the
  frame. Images are dropped at the next stage.
- **Shader prewarm at load** (gfx_pc.cpp). While a stage (the title at boot
  included) loads, the prewarm compiles every listed program instead of 3 ms a
  frame; in play, after a filter change, it keeps 3 ms a frame. A combiner
  program made while loading builds its room-cache twin too (gfx_opengl.cpp).
  The browser keeps its own pace.
- **GL texture names ahead** (gfx_opengl.cpp): 64 at a time, stocked to 512
  while loading. On Runway one `glGenTextures` waited up to 5.9 ms behind the
  driver's queue.
- **Warm-up frames** (port_late_loads.c, gfx_sdl2.cpp, gfx_opengl.cpp). A
  stage's first three frames are drawn in full and presented black
  (`gfx_sdl_blank_back_buffer`), and every loading frame ends in `glFinish`.
  The frame after Runway's load had waited 185-290 ms for the driver when the
  level cube was first built; that wait now falls in a black frame. Presenting
  matters: with the frames drawn but not presented, the first real present
  waited 180 ms instead.
- `GE_LOAD_AHEAD=0` restores first-use loading in all of the above, for
  before/after audits and benchmarks of one executable; a mask keeps parts
  (1 HD prefetch, 2 prewarm at load and twins, 4 names, 8 warm-up frames).

Tried and not kept: drawing every room during the warm-up frames (through
closed portals; `bg.c` already has `GE_ALLROOMS`) did not help, because the
game unloads rooms it has not seen for a while and the room cache forgets them
with it; making the level cube's storage at load did not help, the wait was
not the allocation; neither building the level cube in each warm-up frame nor
a no-pixel draw with each prewarmed program changed the driver stall below.

**Measured:**

- **The Runway shutter**, with the owner's settings and HD pack (fixed
  tick, walking into the shutter; one executable, `GE_LOAD_AHEAD=0` against
  the default): the shutter frame 326.6 ms (uploads 312.0) to 34.5 ms
  (uploads 13.0). The stage's frames before play, 1,462 ms to 745 ms: the
  images are decoded on several threads instead of one.
- **Every stage**, audited on 2026-11-15 (20 missions and 6 multiplayer-only
  arenas, HD pack, room tour of 24 ticks a room, the shipped shader list, one
  executable, before = `GE_LOAD_AHEAD=0`): late load work summed over the
  stages 15,850 ms to 2,068 ms; frames of play that loaded 4 ms or more, 505
  to 73; shaders compiled during play 881 to 0; frames before play
  summed 11,418 ms to 6,491 ms. Per stage, late ms before/after: Dam 941/140,
  Facility 735/113, Runway 1,264/46, Surface 1,840/57, Bunker 1,115/86, Silo
  556/85, Frigate 440/61, Surface II 543/18, Bunker II 901/81, Statue 405/50,
  Archives 1,118/268, Streets 1,014/95, Depot 634/119, Train 920/63, Jungle
  462/75, Control 541/263, Caverns 650/76, Cradle 357/108, Aztec 597/84,
  Egyptian 473/29, the arenas 18-124 to 12-41.
- **Original textures** (Runway and Frigate): late load work 180/216 ms to
  22/30 ms, mostly the GL texture-name waits (2-4 ms for each new texture
  before); the worst frame of play 12/16 ms to 9/14 ms.
- Bisected with `GE_LOAD_AHEAD` masks on Runway and Frigate: the prefetch
  (bit 1) removes the HD reads, the prewarm at load (bit 2) the shader
  compiles, the names (bit 4) the name waits.

**Known remaining first-use costs:** the room cache's capture and
level-cube draws of a room seen for the first time (about 17 ms of Runway's
shutter frame, the same with original textures), the uploads of images the
prefetch does not know, and models read from the ROM when first spawned
(1-3 ms each, as the original game does).

**The 100-250 ms stall, found and removed (FORK-130, 2026-12-12).** This
entry recorded, with the HD pack, a frame that waited 100-250 ms in the
NVIDIA driver with nothing timed: on Dam when the gun first shows after the
intro (tick 545, 185 ms), and in about half the audited stages where the
tour jumps into a large new area. The uploads, address space, program first
draws and the level cube were ruled out, and the driver making new textures
resident was suspected. It was none of those. With NVIDIA's Windows driver
the first thread a process makes once it is drawing stalls the next two
presents for about 135 ms, and the thread here was the HD read workers',
started at the first image read in play; a thread that does nothing stalls
the same with original textures. One made in a stage's second hidden
warm-up frame costs nothing measurable and no later thread stalls
(`lateWarmThread` in [port_late_loads.c](../port/src/port_late_loads.c),
`GE_LOAD_THREAD=0` to leave it out). The same round uploads each
prefetched image, with its mip levels, in the first hidden frame
(`GE_HD_AHEAD=0` for the old path), which takes the prefetched images' GL
uploads (1-13 ms for the largest) out of play. Audited on all 26 stages:
the worst frame of play was 100 to 155 ms in 17 of them and is 4.8 to
10.2 ms in every one; uploads during play 672 ms to 141; the loads 5,906
ms to 6,915 in all. [FORK-130's page](FORK-130/experiments-2026-12-12.md)
has the tables and what was not run (a visible window, other drivers).

**The browser's retained twins and the install's HD list (FORK-130,
2026-12-18).** Two more kinds of first-use work moved into loading. The
browser's startup batch built the interpreter's programs only, so the
level reflection's first use of a program compiled its retained twin in
play, 11 to 85 ms each (Streets: five, 285 to 300 ms in a minute); the
batch builds each listed program's twin now (`GE_WEB_TWINS=0` for the old
path), for a startup 0.1 s longer with a warm shader cache and 1.1 s with
a cold one. HD images a stage's load did not read are recorded on first
use in `Data/hd_prefetch.txt` and read with that stage's next load, as
`Data/shaders.txt` does for shaders (`GE_HD_LEARN=0` for the old path);
the explosion's images are read with every stage. Audited on all 26
stages: images read in play 65 before, 65 on a first visit and 10 on a
second; the same late events on a first visit; loads 28 and 20 ms longer
in the median stage. `0000000001080108 10000200` is the 91st line of the
shipped shader list: a new browser profile's first mission compiled it in
play. [FORK-130's page](FORK-130/experiments-2026-12-18.md) has the
tables.

**Not covered:** the watch and pause menus (the tour does not open them), MP
with more than two players, weapons other than those a stage starts with,
explosions, non-default display modes. Custom HD packs keep their background
reads (FORK-053). The browser does not prefetch HD textures (it has no HD
packs) and keeps its own prewarm pace; its warm-up frames and loading
`glFinish` were not measured there.

**Sources:** [port_late_loads.c](../port/src/port_late_loads.c),
[port_load_tour.c](../port/src/port_load_tour.c),
[hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp),
[hd_texture_prefetch.h](../port/fast3d/hd_texture_prefetch.h),
[hd_textures.cpp](../port/fast3d/hd_textures.cpp),
[hd_texture_pack.cpp](../port/fast3d/hd_texture_pack.cpp),
[hd_texture_import.inl](../port/fast3d/hd_texture_import.inl),
[gfx_pc.cpp](../port/fast3d/gfx_pc.cpp) (prewarm, upload timing),
[gfx_opengl.cpp](../port/fast3d/gfx_opengl.cpp) (names, twins, loading finish),
[gfx_sdl2.cpp](../port/fast3d/gfx_sdl2.cpp) (warm-up presents),
[late_load_audit.py](../scripts/port/late_load_audit.py),
[late_load_report.py](../scripts/port/late_load_report.py),
[late_loads.md](../scripts/port/late_loads.md), `AGENTS.md`.

**Shared hooks for later merges:** `src/boss.c` (stage begin, prefetch,
prefetch wait, stage ready), `src/game/bg.c` (room load timing),
`src/game/image.c` (texture load timing), `src/game/objecthandler_2.c` (model
load timing), `src/game/bondview2.c` (tour tick), `src/game/file.c` (mission
end), `port/src/hitchlog.c` (present), `port/src/port_bench.c` (end request).

**Validation:** `python scripts/port/test_late_load_audit.py` (12 tests, new),
`scripts/port/test_hd_textures.sh` (scope groups, `Pack::downloads`, the
prefetch list's keys), `python scripts/port/test_bench.py`,
`python scripts/port/test_bench_profile.py`,
`python scripts/port/settings_placement.py` and
`bun scripts/bright-builds-check.ts all` pass. The Windows build was built in
the project container and audited as above. The review gallery regenerated
with zero changed image cells. The browser runtime builds
(`web_build.py video`); its Render ms was not measured with the browser
runner, and no browser run was made.

Smoke benchmark (`bench.py run --smoke`, 2026-11-15, before = `stock.py --ref
HEAD`, three repeats, no HD pack): no cost in any scenario. Render ms,
before/after: default Cradle 1.45/1.40, Dam 0.76/0.74, Temple 4P 1.31/1.30;
matched Cradle 1.29/1.26, Dam 0.69/0.68, Temple 4P 1.18/1.16. Average fps
within the runs' range (561/572, 910/907, 662/663; 702/722, 1180/1189,
820/834). Beyond the range: Cradle's 99th-percentile frame 5.77 to 5.23 ms
(default) and 3.66 to 3.32 ms (matched), Cradle matched 1% low 240 to 264 fps,
Dam default 1% low 261 to 294 fps. One profiled run of each (matched Cradle):
render thread 1.46 to 1.44 ms a frame, every function within 0.04 ms;
`gfx_opengl_new_texture` went from 0.011 ms to nothing.

**Container options (2026-11-19, FORK-089's LP64-005 task 14).** The audit
gained `--video-driver NAME` (sets `SDL_VIDEODRIVER` and gives each run its
own `HOME` and icon cache, `GE_ICON_CACHE_DIR`, inside its folder, removed with
the run's other logs unless `--keep`) and `--run-timeout SECONDS` (default 600,
the old fixed limit), so the 64-bit Linux builds can be audited in the
project's containers with Mesa's software GL; without either option a run's
environment and limit are as before. Without `--keep` the run's `HOME` and
icon cache are deleted also when the run leaves no usable logs (a timeout or a
crash), whose frame log and ini stay as before. `test_late_load_audit.py` has
20 tests (eight new). The 64-bit audit's findings are in FORK-089.

**Hidden windows (2026-12-11, owner decision).** The owner uses the
machine while sessions audit, and the audit opened a game window for each
stage. Its runs now start with `GE_WINDOW_HIDDEN=1` (and
`SDL_MAC_BACKGROUND_APP=1` on macOS), so the game makes its window and
never shows it; `--visible` shows it as before, and `--env` still wins over
both (`window_env`). `AGENTS.md`'s rule on hidden runs (FORK-085) names
it. Hidden timings can differ from visible ones, so an audit is compared
with one run the same way. `test_late_load_audit.py` has three new tests
(hidden by default, a background app on macOS, `--visible`), which failed
first; 30 pass. A hidden audit of Dam with the Windows build ran in 9 s:
54 of 56 rooms toured (the mission ended there), no frame over budget,
no shader compiled during play.

**Comparison by kind and name (2026-11-23, FORK-089's LP64-006 Task 17).**
`late_load_audit.py --compare BEFORE AFTER` compares two audits kept with
`--keep` and runs no game: for each stage folder's `late.txt` it counts the
late events by stage, kind and name (`late_load_report.compare_names`, through
`event_name`), leaving out ticks and durations, including the microseconds an
upload's name carries (`name 12 us`, an HD `lookup 120 us`), prints each
stage's verdict and each name whose count differs with both counts, and ends
with `OK:` or `FAIL: N of M stages logged the same late events by kind and
name`, exiting 1 when a stage differs or is in one audit only. It replaces the
scratch reader LP64-006 Task 11 compared its audits with. Without `--compare`
the audit is unchanged. `test_late_load_audit.py` has 26 tests (six new,
`NameComparisonTests`), seen failing first without the two functions.
