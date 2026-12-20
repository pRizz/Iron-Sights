# Load before play

A stage pays for its loading while it loads, not when the player first looks
at something. A loading screen that lasts a little longer is better than a
frame that stalls during play: a stall is seen and felt, a longer load is
hardly noticed. This guide is the rule, the tools that measure it and the
mechanisms that keep it.

The rule came from Runway (FORK-090). Opening the shutter at the start made
the outdoor rooms visible for the first time, and in that one frame the
renderer decoded 60 HD textures from the pack, inflating each PNG with the
reference decompressor `puff`: a 350 ms frame, against 25 ms with original
textures. A per-frame benchmark cannot see this, because every frame of a
benchmark window has already loaded what it draws.

## The rule

- Work done on first use is loading. Reading or decoding a file, building or
  uploading a texture, compiling or linking a shader, making GL objects, and
  anything that waits for the driver belong to the stage load (or the boot),
  not to play.
- When something can only be known on first use, record it so a later run
  does it while loading (the shader list, `tools/shaders_base.txt`; the HD
  prefetch list, `port/fast3d/texture_packs/hd_stage_prefetch.json`).
- When neither works, do it in the background and show the old result until
  it is ready (custom HD pack images; HD images a stage was not known to
  draw). Never stall a frame of play for it.
- Leaving loading on first use needs a reason, written in the inventory
  entry: memory the 32-bit Windows build cannot spare, or behaviour the
  original game has on purpose (the CLASSIC preset's Load Hitches row, which
  imitates the N64's cart reads, is one).

## What the game does now

- **HD textures** are read on worker threads while the stage loads
  (`port/fast3d/hd_texture_prefetch.cpp`): the stage's mission folder in the
  pack, the in-game effects, and the other folders' textures the stage was
  seen to draw. `boss.c` waits for them at the end of the load. A download
  image not prefetched is read in the background during play and swapped in
  when ready.
- **The install's own HD list** (FORK-130, `Data/hd_prefetch.txt`). A
  download image still read during play is written there, a line for each
  texture made of it (`<stage> <native key>`), and the stage's next load
  reads it with the rest. Two kinds are met: an image from another
  mission's folder that the shipped list does not name, and a second
  texture of an image the load did read (the renderer keeps a texture for
  each place and tile setup a native texture is loaded with, and the first
  took the image). A worker thread writes the line. A stage stops learning
  once one of its HD textures has been evicted or the cache cleared, since
  a texture that asks again then is not one the load missed. The explosion's
  28 fire and smoke images, which were in no folder's list because the pack
  holds them only as remaps, now belong to the effects and load with every
  stage. `GE_HD_LEARN=0` neither reads nor writes the list and makes one
  texture of an image, as before; `GE_HD_LEARN=<file>` keeps it there, which
  is how a benchmark or an audit, each run of which has a new `Data` folder,
  plays a stage's second visit.
- **HD uploads** (FORK-130). As the load ends, in the stage's first hidden
  frame, each prefetched image is given to the GPU with its mip levels
  (`port/fast3d/hd_texture_ahead.cpp`, up to 96 MB of textures). A texture
  drawn whole for the first time takes the one made for it; one the game
  draws cut down, or never draws, is uploaded as before or deleted when the
  stage ends, and the ones no draw has asked for are the first to go when
  the 128 MB HD budget is passed. `GE_HD_AHEAD=0` uploads at first draw as before, and
  `GE_HD_AHEAD=check` reads each adopted image again and counts the ones
  that differ.
- **The pack folder's listing** (FORK-130), which notices a pack copied in
  while the game runs, is made on a thread of its own every 300 frames and
  compared when it is ready (`GE_HD_SCAN=0` lists on the render thread as
  before, `GE_HD_SCAN=check` does both and counts the differences).
- **Shaders.** The prewarm compiles every listed program while a stage (the
  title at boot included) loads, instead of 3 ms a frame during play; a
  combiner program made while loading builds its room-cache twin too. The
  list is `tools/shaders_base.txt` plus the install's own `Data/shaders.txt`.
  The browser's startup batch builds each listed program's twin as well
  (FORK-130, `GE_WEB_TWINS=0` to leave them out): the level reflection's
  cube compiled them in play, 11 to 85 ms each.
- **GL texture names** come 64 at a time and are stocked up while loading: a
  threaded driver answers `glGenTextures` only after its queue drains.
- **Warm-up frames.** A stage's first three frames are drawn in full and
  presented black, each finished in the driver. A program's first real draw,
  the driver's background compiles and the level cube's first build (Richer
  Reflections, Glass Reflections) cost there, behind the load's black screen.
- **A thread made in the second warm-up frame** (FORK-130, Windows). With
  NVIDIA's Windows driver the first thread a process makes once it is
  drawing stalls the next two presents for about 135 ms, whoever makes it:
  the HD read workers at the first image read in play, the folder listing,
  a weapon icon job. One that does nothing, made in a hidden frame, costs
  nothing measurable and no later thread stalls. `GE_LOAD_THREAD=0` leaves
  it out. Do not start a thread during play when it can be started with
  the load or the boot.

- **Pipelines (macOS).** Apple's OpenGL builds a Metal pipeline at a
  program's first draw, which the prewarm's compile does not reach. While a
  stage loads, every combiner program is drawn once, one triangle no pixel
  sees, into the scene's target, and its room-cache twin into a small target
  with the level cube's formats
  (`port/fast3d/gfx_mac_pipelines.inl`, FORK-134; "Pipelines on macOS"
  below). `GE_PIPELINES_AHEAD=0` leaves them to their first draws.

`GE_LOAD_AHEAD=0` turns all of this off and loads on first use as before, for
before/after measurements of one executable. A mask keeps some parts: 1 HD
prefetch, 2 prewarm at load, room-cache twins and macOS pipelines, 4 texture
names ahead, 8 warm-up frames and the loading finish (unset is 15, all of
them).

## Seeing late loads

Every timed load event after a stage's load is a *late load*
(`port/src/port_late_loads.c`). The game prints one line for each that takes
`GE_LATEWARNMS` (default 3) or more, at most 20 a stage:

```
ge: late load: uploads 64.9 ms during play (stage 35, tick 303): fmt 2 siz 0 1024x1024 name 286 us | hd 1024x1024 lookup 63513 us
```

`GE_LATELOG=<file>` writes every late event. Kinds: `rooms` (room geometry),
`models` (a model file), `tex` (a texture inflated from the ROM), `shaders`
(a combiner program, or `retained` for its room-cache twin) and `uploads` (a
texture decoded and uploaded, with its GL name wait and any HD read). The
hitch log (`GE_HITCHMS`) and the benchmark frame log (`GE_BENCH`) count the
same events per frame. On macOS a run with `GE_LATELOG` also times every draw
call, and one of 1 ms or more during play is an event of kind `pipelines`,
naming its program (`twin` for a room-cache twin, `pass` and a number for one
of the fork's own passes) and its target; it is in neither counter, and a run
without `GE_LATELOG` times no draw.

## The audit

```sh
python scripts/port/late_load_audit.py
```

Each mission and multiplayer-only arena runs in its own folder with an
isolated copy of the game, unpaced, with the HD pack from
`build_win/Data/TexturePacks` linked in (`--no-pack` for original textures).
`GE_LOADTOUR` (`port/src/port_load_tour.c`) puts Bond on one pad of every
room in turn and turns him a full circle, so each room comes into view.
The report (`build_win/late-load-audit/<time>/report.md`) has a row per
stage: the load, late events by kind, the worst frame of play that loaded
something, the worst frame of play for any reason, the frames whose
load work reached `--budget-ms` (default 4), and the long frames: frames of
play whose drawing took `--long-ms` (default 12) or more, whatever they
loaded, with the ticks of the first twelve. It also lists the costliest
late events and every shader compiled during play. A long frame with no late
event at its tick is the driver's own first-use work or the machine's other
work: two audits of one build tell which, since only the first recurs at the
same ticks.

- `--check` exits 1 when a frame of play loaded `--budget-ms` or more, or a
  shader compiled during play.
- `--env GE_LOAD_AHEAD=0` audits the old behaviour for comparison.
- `--learn-prefetch` records which HD textures from other folders each stage
  drew and writes them to `hd_stage_prefetch.json`. Rerun it after the pack's
  scope (`texture_packs/hd_level_sources.json`) changes.
- `--stage <name>` (repeatable) audits only those.
- The game's windows stay hidden (`GE_WINDOW_HIDDEN=1`, and a background app
  on macOS), since the owner uses the machine while audits run (`AGENTS.md`,
  2026-12-11); `--visible` shows them. Timings can differ between the two, so
  compare an audit's figures with one run the same way.

Shaders the report lists go into `tools/shaders_base.txt` (or rerun
`scripts/port/record_shaders.sh`). A tour ends early when a room it enters
finishes the mission (Dam's bungee); the Rooms column says how far it got.
Delete the audit folders when done (`build_win/late-load-audit`).

`python scripts/port/test_late_load_audit.py` and
`python scripts/port/test_late_load_pipelines.py` test the report and the
macOS audit's bundle without a ROM.

### Pipelines on macOS

Apple's OpenGL draws through Metal, and builds a Metal pipeline the first
time a program draws with a vertex layout and a blend state into a target of
some format and sample count: 5 to 40 ms inside that draw call on an M4 Max.
macOS keeps what it built in a cache for each bundle identifier
(`$(getconf DARWIN_USER_CACHE_DIR)<identifier>/com.apple.metal`; a program
with no bundle shares `com.apple.metal` with every other one), so a machine
that has run the game shows none of it. A new install, an update of the game
or of macOS, and a target whose format a setting has just changed
(Anti-Aliasing, HDR Output) start cold. The game draws its programs once
while loading so that the builds happen there (FORK-134, "What the game does
now" above); this is how to check that.

```sh
python3 scripts/port/late_load_audit.py --exe build/mac/video/IronSights --no-pack --keep \
    --bundle-id example.cold-1.iron-sights --out build/mac/late-loads/cold
```

`--bundle-id` runs each stage's game from a stand-in bundle,
`Audit.app`, whose `Info.plist` names that identifier (and `LSUIElement`,
so it never has a Dock icon), with `GE_DATA_ROOT` the run's folder. An
identifier never used before is a new player's first launch: the first stage
starts with no pipeline built, and each later stage has what the earlier ones
built, as a player going through the missions does. The same identifier
again is a later launch. The audit prints the cache's size before and after,
and the report's settings line says cold or warm. Only identifiers that start
with `example.` are taken, so an audit can neither share nor delete the
shipped game's cache. Delete an identifier's cache when done; it is not
under `build/`:

```sh
python3 scripts/port/late_load_audit.py --forget-bundle-id example.cold-1.iron-sights
```

Read three things. The `Pipelines` column and the costliest events name every
draw call of 1 ms or more during play: on a cold cache without the warm-up
there are dozens, of 5 to 40 ms; on a warm one a few of 1 to 4 ms, which are
ordinary large draws. The long frames show what a player would feel. And each
run's `stdout.txt` has the warm-up's own cost, in a line such as `ge:
pipelines: 178 drawn ahead of use in 1993.6 ms (scene 8051026, level
cube)`: at boot, once the prewarm has compiled the programs, and again at a
later load only if a target's formats or the programs have changed.
`--env GE_PIPELINES_AHEAD=0` audits the build without the warm-up. Do not
start other programs while a cold audit runs: launching one costs the game a
frame of about 18 ms, which the report counts as a long frame.

A program newly added to `tools/shaders_base.txt` is covered with no further
work. A new pass with a program of its own that first draws during play (as
the Gun Glint did, 8 to 10 ms when the gun first showed) is drawn ahead by
adding its draw function to `gfx_opengl_pipelines_ahead`; the cold audit's
`pass` lines name one that is not.

### In a Linux container (the 64-bit port)

The 64-bit builds (FORK-089) are audited in the project's containers, with
Mesa's software GL and no display:

```sh
python3 scripts/port/lp64_env.py run --arch aarch64 -- python3 scripts/port/late_load_audit.py \
    --exe build/lp64/video/IronSights --no-pack --video-driver offscreen --keep --out build/lp64/lla/NAME
```

`--video-driver offscreen` sets `SDL_VIDEODRIVER` and gives each run its own
`HOME` and icon cache (`GE_ICON_CACHE_DIR`) inside its folder, as
`lp64_play.py run --video` does; without it SDL picked the offscreen driver by
itself in the aarch64 container, but the choice is then SDL's. `--run-timeout`
(default 600 seconds a stage) is for an emulated host: the 32-bit reference
(`build/lp64/ref-i686-video`, `--arch i686 --video`) runs under qemu-i386 at a
small fraction of native speed: Temple's tour took 15 minutes there, and Dam's
intro alone did not end in 30. Software rendering changes how long uploads
and shader compiles take, so compare such reports by kind and name of late
event, not by milliseconds. The reports are ROM-derived run output: they stay
under `build/lp64/` and are deleted when done.

The shipped x86_64 executable is audited from its package: extract
`Iron-Sights-linux-x86_64.tar.gz` (P4 of the
[64-bit Linux guide](linux_64bit.md) does, into `build/lp64/ship/x64/run`)
and give its `IronSights` as `--exe`, with the package's `lib/` as
`LD_LIBRARY_PATH`, since the audit runs a copy of the executable from each
stage's folder:

```sh
python3 scripts/port/lp64_env.py run --arch x86_64 -- env \
    LD_LIBRARY_PATH=/home/dev/project/build/lp64/ship/x64/run/Iron-Sights-linux-x86_64/lib \
    python3 scripts/port/late_load_audit.py --exe build/lp64/ship/x64/run/Iron-Sights-linux-x86_64/IronSights \
    --no-pack --video-driver offscreen --keep --out build/lp64/lla/package-x64
```

LP64-007 Task 8 compared that audit with a GCC 13 x86_64 video tree's: all
20 missions logged the same late events, and the arenas differed by one
build-stamp glyph (FORK-089). Task 10 audited both Linux packages with the HD
pack in WSL; there the x86_64 package drew on the GPU and the i686 one on
`llvmpipe` (`benchmarks.md`, "Linux packages").

To compare two such audits, keep both (`--keep`) and run
`python3 scripts/port/late_load_audit.py --compare BEFORE AFTER`: it counts
each stage's late events by stage, kind and name, with ticks and the
microseconds in an upload's name left out, names every count that differs and
exits 1 when any stage differs or is in one audit only.

## Known remaining first-use costs

- With the HD pack, an image the prefetch does not know (4 to 44 a stage in
  FORK-130's trace: a second native palette of a prefetched image, or
  another mission's folder the learned list does not name) is read in the
  background and uploaded when ready, during play. A list learned on the
  player's own machine at the first late read would move these to the load.
- The 100-250 ms wait this section used to record, "when several newly
  uploaded large textures are first drawn", was the first thread made in
  play (the HD read workers, at the first image read): see "A thread made
  in the second warm-up frame" above and FORK-130. An audit whose worst
  frame of play is again 100 ms or more with nothing timed in it should
  look for a thread made in play before anything else.
- A room that comes into view for the first time is captured by the room
  cache, and the level cube draws it with its programs for the first time:
  about 17 ms of untimed render work in the Runway shutter frame, the same
  with original textures. Drawing every room during the warm-up frames was
  tried and does not help: the game unloads rooms it has not seen for a while,
  and the room cache forgets them with it.
- A prefetched HD image still uploads to GL when first drawn: 1-13 ms for the
  pack's largest (1024 px) images.
- Models (a guard's body and head, a weapon) and their textures are read
  from the ROM the first time a stage spawns them, 1 to 3 ms each, as the
  original game does.
- Native textures are inflated from the ROM when a room or model first uses
  them (about 0.1 ms each) and uploaded at first draw.
- On macOS, pipelines the warm-up does not draw ahead ("Pipelines on macOS"
  above) are still built at their first draw on a cold cache: a program not
  on the shader list (four-player Temple has one, 11.5 ms), the fork's
  passes other than the Gun Glint and Glass Reflections if one first draws
  in play (the 26-stage audit at default settings shows none), the two
  passes of the decal clip that write no colour (the first bullet hole and
  the first scorch mark, about 9 ms each: covering them would draw 59
  programs a second time, some 0.6 s more on a first launch), and every
  program after Anti-Aliasing, Classic Mode or HDR Output is changed
  during play, until the next stage loads (FORK-134).
