# Rendering audit: the second round, 2026-12-12

A page of [FORK-130](../FORK-130.md), the rendering performance audit. The
[first round](experiments-2026-12-11.md) took the census's first three
leads. This round takes four more of [the census's](census-2026-12-11.md):
the HD pack's work during play, the multiplayer shader missing from the
shipped list, the room cache on PC and the first-person arm's mesh. The
first of them turned up a stall that none of the leads had named.

Nothing here changes a steady frame: Render ms, Game ms and GPU ms read the
same before and after. What changes is the slowest frames, the ones a player
feels as a hitch, and the price is a longer load.

## Method

- **Machine and runs:** as the first round: the development laptop
  (Windows 11, i7-10870H, RTX 3070 Laptop, NVIDIA's driver), the 32-bit
  Windows game from this worktree, hidden, 1920x1080, the `default` preset,
  the owner's HD texture pack linked in (`--pack`).
- **Builds:** `before` is the game as the first round landed it (`f70dbf8b`,
  a copy of the executable kept for the session, with the shader list it
  shipped with). `after` is the final executable. `off` is the final
  executable with this round's switches off
  (`GE_HD_SCAN=0,GE_HD_AHEAD=0,GE_LOAD_THREAD=0`).
- **Two instruments,** because they see different things:
  - `bench.py run --hidden --gpu`, three repeats, six scenarios, 54 runs in
    one session, every one quiet (16 to 24% of the machine in use). Its
    window starts 300 ticks into a mission, so it sees the uploads a walk
    or a fight meets and not the first seconds of play.
  - `late_load_audit.py`, which tours every room of a stage from its first
    frame and names each timed load event after the load, with the worst
    frame of the whole tour.
- **Pictures:** `GE_SHOT=300` with `GE_EXPOSURE_DT=0.016667`, 13 frames a
  run, compared byte for byte.

## Summary

| Item | What it changes | Picture | Verdict |
| --- | --- | --- | --- |
| 1. A thread made in a stage's second hidden frame | a 100 to 155 ms stall, once a run, in 17 of 26 stages' tours: gone | not touched | winner (a finding of this round) |
| 2. HD images uploaded with the load | uploads during a tour's play 22 to 60 ms down to 5 to 10; the slowest frame of a walk or fight 13 to 56 ms down to 8 to 11; the load up to 106 ms longer, 38 in the median stage | identical | winner, with a price |
| 3. The pack folder listed on a thread of its own | 0.85 to 1.5 ms of one frame in 300 | not touched | winner, a small one |
| 4. The multiplayer shader in the shipped list | one shader compiled in the first frames of every multiplayer match, 4.5 ms: none | not touched | winner |
| 5. Each uploaded texture drawn once during the load | nothing measurable | - | tried and removed |
| 6. The room cache on PC (`room_cache=2`) | frame rate 5 to 26% lower, slowest frames worse, loads 70 to 100 ms longer | not compared | loser; the default stays 0 |
| 7. The arm's built mesh kept between frames | at most 0.04 ms of the game thread solo | - | not attempted |
| 8. HD images the prefetch does not know | 4 to 44 images a stage still read in the background | - | not done |

## 1. The first thread made in play stalls two presents

**Found** while auditing the upload change: with the uploads moved to the
load, a tour's worst frame was still 100 to 140 ms, with nothing timed in
it. [The late-load guide](../../scripts/port/late_loads.md) and FORK-090
recorded this as a driver stall when "several newly uploaded large
textures" are first drawn, with the texture uploads, address space and
program first draws ruled out, and suspected the driver making textures
resident.

**It is not the textures.** On Windows with NVIDIA's driver, the first
thread the process makes once it is drawing stalls the next two presents
(`SDL_GL_SwapWindow`) for about 135 ms: 100 and 35, or one of 135. Shown on
Dam's tour with a thread that does nothing, made at a chosen frame:

| Where the first thread is made | The stall |
| --- | --- |
| frame 20, 150 or 300 of play, with the HD pack | 100 to 102 ms then 32 to 44 ms, in the presents that follow |
| frame 150 of play, original textures | 101.7 ms then 33.1 ms |
| the first hidden frame, before the load's uploads | 145 ms more in the load, none in play |
| the second or third hidden frame | none: no load frame longer, and none in play |
| the title's second hidden frame only | none on Dam either: once a run is enough |
| at boot (the pack's listing thread) or during the load (the prefetch workers) | does not help: the next thread in play stalls |

The thread itself starts at once (made in 50 to 160 microseconds, running
0.2 to 0.3 ms after the request); the wait is in the present. After one
stall no later thread stalls, at frame 300 or 2,500. Why the driver does
this is not known; nothing here asks it.

Before this round the threads that met it were the HD pack's read workers,
made at the first image read in play (Dam's tick 545 in FORK-090 is that
read), which is why it showed with the pack and not with original
textures. A weapon icon job or the operating system's own pool thread would
do the same.

**The change** ([port_late_loads.c](../../port/src/port_late_loads.c),
`lateWarmThread`). In a stage's second hidden frame the game makes one
thread that returns at once (Windows only; `CreateThread`).
`GE_LOAD_THREAD=0` leaves it out, as does `GE_LOAD_AHEAD` without its
warm-up frames. The pack's listing thread (item 3) is started when the pack
is switched on, not at its first look, which falls in play.

**Measured** (tours of six stages with the HD pack; the worst frame of
play, in ms):

| Stage | Before | New build, `GE_LOAD_THREAD=0` | New build |
| --- | ---: | ---: | ---: |
| Dam | 136.0 | 134.2 | 8.2 |
| Bunker II | 101.6 | 99.7 | 7.2 |
| Archives | 102.0 | 143.9 | 6.7 |
| Control | 143.1 | 135.6 | 8.0 |
| Runway | 100.3 | 101.7 | 7.4 |
| Train | 99.8 | 100.9 | 5.0 |

All 26 stages are under "Late loads" below.

**Not known:** whether a visible window stalls the same. Every run here is
hidden, as the owner's use of the machine requires; the stall is in the
present, and a hidden window's present is not a visible one's. FORK-090
met it in audits, which are hidden too. A player's run makes threads at
boot and at the title (sound, the update check), and which of them comes
after the driver's point of no return is not known, so for a player the
stall may have fallen in a menu, or in the first mission. Other drivers
and other systems were not measured; the thread is made on Windows only.

## 2. HD images uploaded with the load

**The lead.** A prefetched HD image (FORK-090) was decoded during the load
and given to the GPU in the frame that first drew it: 1 to 13 ms for a
large image, and its mip levels the first time it was drawn small. A tour
of Dam uploaded 60 ms' worth during play, 34 of them in one frame.

**The change**
([hd_texture_ahead.cpp](../../port/fast3d/hd_texture_ahead.cpp),
[hd_texture_ahead.h](../../port/fast3d/hd_texture_ahead.h),
[hd_texture_import.inl](../../port/fast3d/hd_texture_import.inl),
[hd_textures.cpp](../../port/fast3d/hd_textures.cpp),
[hd_textures.h](../../port/fast3d/hd_textures.h),
[hd_texture_prefetch.cpp](../../port/fast3d/hd_texture_prefetch.cpp),
[hd_texture_prefetch.h](../../port/fast3d/hd_texture_prefetch.h); a
declaration and a call in [gfx_pc.cpp](../../port/fast3d/gfx_pc.cpp)).
While a stage is loaded and its first frame has not been shown
(`portLateLoadWarming`), the frame's start takes every image the prefetch
has read, makes its texture, uploads it and builds its mip levels
(`ge_hd_upload_ahead`), up to 96 MB of textures. The list of them, by the
prefetch's name for the image, knows no GL. A texture drawn whole for the
first time takes the one made for it (`Found::ahead`, `ge_hd_adopt`): no
upload, no read. One the game draws cut down (a tile smaller than the
image's native tile) is read and uploaded as before, and one of another
shape is refused as an image read then would be. What a stage never draws
is deleted when the texture cache is cleared for the next stage. The
128 MB HD budget counts the list, and when the budget is passed the
textures no draw has asked for go before any that is drawn
(`ahead::drop`); one dropped and drawn later is read in the background,
as an evicted one is. With the download pack no stage comes near it: the
most a load uploads is Dam's 80 MB.

`GE_HD_AHEAD=0` uploads at first draw as before. `GE_HD_AHEAD=check` reads
each adopted image from the pack again and counts those whose size or
bytes are not the ones uploaded.

**Measured: a walk or a fight** (54 runs; median of three and their range;
`off` reads as `before` in every cell but Temple's slowest frame, where
both builds of the final executable have the shader of item 4):

| Scenario | Slowest frame ms, before | after | 0.1% low fps, before | after | 1% low fps, before | after | Load ms, before | after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Dam, walking | 55.8 (50.3 to 56.4) | 8.4 (8.2 to 9.4) | 52 (50 to 56) | 138 (119 to 144) | 156 (143 to 157) | 191 (185 to 199) | 349 (295 to 353) | 427 (419 to 437) |
| Streets, fight | 19.3 (19.1 to 20.8) | 10.5 (10.4 to 10.7) | 65 (56 to 65) | 123 (117 to 135) | 145 (145 to 147) | 193 (182 to 193) | 290 (283 to 294) | 369 (360 to 369) |
| Cradle, fight | 8.6 (7.9 to 9.7) | 7.5 (7.2 to 7.8) | 135 (121 to 137) | 145 (141 to 155) | 169 (168 to 183) | 185 (172 to 186) | 148 (140 to 157) | 132 (125 to 137) |
| Depot, rockets | 13.1 (12.6 to 13.2) | 11.4 (11.2 to 12.3) | 100 (89 to 104) | 120 (104 to 120) | 163 (153 to 164) | 175 (162 to 175) | 214 (208 to 257) | 251 (246 to 265) |
| Jungle, fight | 18.2 (17.0 to 19.9) | 9.5 (9.4 to 9.6) | 84 (77 to 90) | 126 (122 to 129) | 167 (163 to 168) | 202 (189 to 202) | 175 (172 to 181) | 205 (205 to 214) |
| Temple, four players | 6.4 (5.3 to 7.0) | 5.1 (5.0 to 5.8) | 167 (166 to 200) | 199 (181 to 215) | 208 (205 to 228) | 224 (218 to 236) | 416 (415 to 418) | 412 (408 to 412) |

Unchanged, inside the runs' ranges, in all six: Render ms (0.55, 0.65,
0.88, 0.69, 0.72, 0.84), Game ms (0.29, 0.30, 0.30, 0.43, 0.36, 0.70), GPU
ms (1.09, 1.09, 1.22, 1.38, 1.06, 1.64), the 99th percentile frame and the
draw batches (122, 170, 245, 155, 166, 187). Frames of 16 ms or more in
the window: 1, 1, 0, 0, 1, 0 before and none after.

**Measured: a tour** (six stages; uploads during play as events and ms,
the worst frame that loaded anything, and the load):

| Stage | Uploads in play, before | after | Worst loading frame ms, before | after | Load ms, before | after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Dam | 327 / 59.5 | 327 / 7.2 | 45.6 | 5.0 | 250 | 344 |
| Bunker II | 283 / 52.5 | 283 / 5.3 | 30.1 | 3.6 | 184 | 261 |
| Archives | 266 / 36.5 | 266 / 5.0 | 22.1 | 2.9 | 200 | 238 |
| Control | 399 / 22.8 | 399 / 8.7 | 10.2 | 4.6 | 113 | 151 |
| Runway | 216 / 22.4 | 216 / 4.5 | 11.1 | 5.5 | 504 | 493 |
| Train | 427 / 33.2 | 427 / 9.5 | 12.5 | 4.8 | 123 | 125 |

The events are as many because a texture's first draw is still counted,
with nothing left to do in it. What is left in play is the original game's
small textures, a fraction of a millisecond each.

**The price.**

- **The load:** the upload line reads 30 to 230 ms a stage (Dam's 115
  images, 80 MB of textures, 140 to 230 ms; Streets' 85, 69 MB, 125 to
  190; Cradle's 29, 11 MB, 30). The stage's frames before play grow by up
  to 94 ms in the tours and 80 in the benchmark; where the pack has little
  for a stage they do not grow.
- **Memory:** a texture is made for every prefetched image, drawn or not.
  On a walk of part of a level most are not: of Dam's 115, 50 were adopted
  in the benchmark's walk; of Streets' 85, 75. The game's peak private
  memory rose from 351 to 366 MB on Dam and 338 to 365 on Streets (two
  runs each, within 4 MB), and its address space did not move (1.23 to
  1.27 GB of the 32-bit build's, either way): the decoded images the
  prefetch held until first draw are freed at the load instead.

**Checks.** `GE_HD_AHEAD=check` in eight scenarios: 25 to 75 adopted
images a scenario read again, none different; none asked for cut down, one
of another shape (Jungle), refused as before. Frames, old paths against
new, 13 a scenario: identical in Streets, Depot (both), Jungle, Cradle
(both) and four-player Temple; on Dam one pair of runs differed in one
frame by 4 pixels of 1 level and three more pairs were identical, the
floor the first round found. `before` against `after` on Streets and Dam:
identical. `GE_GLSHADOW_CHECK` and `GE_TRIHOIST_CHECK` in the same runs: 0
mismatches. [test_hd_ahead.cpp](../../scripts/port/test_hd_ahead.cpp), run
by `test_hd_textures.sh`, covers the list: what suits, what stays, what is
handed over once, what the budget drops and what a stage's end returns.
With `GE_HD_BUDGET_MB=48`, a test switch that sets the budget below what
Dam and Streets upload, 69 and 45 textures were dropped and both runs
played on; their frames differ from the old path's under the same budget,
as any two orders of eviction do.

## 3. The pack folder listed on a thread of its own

Every 300 frames the game lists the texture pack folder to notice a pack
copied in while it runs. The listing ran on the render thread:
`GE_HD_SCAN=check` timed it at 0.85 to 1.5 ms (104 listings in eight
scenarios, about 0.95 ms as a rule). It now runs on a thread that lives as
long as the game, and the render thread reads one flag a frame and takes
the listing when it is ready, a frame or more after it asked
([hd_textures.cpp](../../port/fast3d/hd_textures.cpp), `Scan`). A change of
pack or of the setting still lists at once, as before. `GE_HD_SCAN=0` lists
on the render thread; `=check` lists both ways: none of the 104 differed.

A new pack is noticed a frame or two later than it was. Nothing else
changes.

## 4. The multiplayer shader in the shipped list

Every multiplayer match compiled one shader in its first frames
(`0000000001082108 10000000`): 18 hidden runs, six arenas with two, three
and four players, each logged that one program late at tick 286 and no
other. It is the 90th line of
[tools/shaders_base.txt](../../tools/shaders_base.txt) now, compiled with
the rest while the title loads. Temple with four players, Complex with two
and the Stack with three then compile none in play. In four-player Temple
the compile took 4.5 and 4.6 ms of the frame at tick 286 (two runs of the
build from before; none in two runs of the final build).

## 5. Tried and removed: drawing each uploaded texture during the load

FORK-090's next step was to upload and draw each prefetched image during
the load, in case the driver made a texture resident at its first draw. A
pass that sampled each uploaded texture at every mip level with one point
was written and measured on Dam's tour: with it and without it the slowest
frames were the same (7.2 against 7.0 ms where the first rooms come into
view), and the stall it was meant for was the thread of item 1. It is not
in the tree.

## 6. Loser: the room cache on PC

The census gave `room_cache=2` 0.10 to 0.21 ms of Render ms. Measured
again on the final executable (24 runs, quiet; `GE_ROOMCACHE=2` against
the default 0):

| Scenario | Average fps, 0 | 2 | 1% low fps, 0 | 2 | Render ms, 0 | 2 | Slowest frame ms, 0 | 2 | Load ms, 0 | 2 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Dam, walking | 345 | 326 | 193 | 170 | 0.54 | 0.43 | 9.1 | 10.9 | 412 | 483 |
| Cradle, fight | 330 | 269 | 177 | 112 | 0.88 | 0.91 | 7.5 | 12.3 | 121 | 214 |
| Streets, fight | 343 | 255 | 190 | 96 | 0.63 | 0.71 | 10.3 | 35.8 | 338 | 409 |
| Temple, four players | 296 | 260 | 221 | 176 | 0.84 | 0.82 | 5.9 | 7.1 | 392 | 492 |

Draw batches fall as the census said (122 to 68, 245 to 96, 170 to 92,
187 to 119), and that is all that improves outside Dam. The first round
took the level cube out of frames with no glass; the room cache builds it
every frame regardless (0.07 to 0.20 ms of GPU time, against none
without it where no glass shows), which is where the census's gain went.
A tour's worst frame is 8 to 34 ms with it against 5 to 8 without
(Archives 25, Control 34, Train 30), from the capture of rooms first
seen. And FORK-086's Room Seams are not drawn
on its replay paths, so Dam's seams would show again.

The PC default stays 0. [The settings help](../../tools/midas_ini_help.txt)
said 2 and "faster"; it now says 0 and that 2 is slower on PC. The browser
build, where the display-list interpreter costs most and one thread does
everything, was not measured here: the census's reasoning for it stands
untested.

## 7. Not attempted: the arm's built mesh kept between frames

The first round left `armCopyPart` at 0.037 ms a frame on Cradle and 0.124
with four players, all on the game thread. Keeping a built arm would save
at most that, and less in practice:

- A kept mesh is only valid while the arm's fit, light, watch hands and
  parts are the same. That holds for the pistol arm with native skin, the
  case the first round's memo already covers. A long gun's arm is mapped
  through a pose that moves every frame, and its light follows the room.
- On Windows the render thread bounds a frame (0.55 to 0.88 ms against the
  game thread's 0.29 to 0.43), so the frame rate would not move.
- The render thread reads a frame's vertices and lists a frame later, so a
  kept mesh needs storage that outlives the frame and a second copy while
  it is rebuilt, in code the arm contracts protect.

It would matter most in the browser, where one thread does both: perhaps
0.04 of about 2.1 ms. That does not pay for the risk.

## 8. Not done: HD images the prefetch does not know

With the HD trace on (`GE_HD_TRACE=1`), a stage still reads some images in
the background during play: Dam 4 (a second native palette asking for an
image the prefetch handed over once), Streets 44 and Depot 29 (28 each
from no scope group, early in the run, and the rest from other missions'
folders that the tour-learned list does not name), Cradle 28, Jungle 0. They are read off the render thread and swapped in when ready,
so they cost a late picture, not a stalled frame; their upload when ready
is still in play. A list learned on the player's own machine at the first
late read, as `Data/shaders.txt` is for shaders, would move them to the
load.

## Late loads

`late_load_audit.py` with the HD pack, all 26 stages (the 20 missions and
the 6 multiplayer-only arenas), on the build from before and on the final
build, 52 hidden runs, compared with `--compare`:

- **Nothing new loads late.** 24 stages logged the same late events by
  kind and name, 16,973 in each audit. Complex and Basement logged one
  more in the build from before, the title screen's legal page model, read
  as that run went back to the title (the first round saw the same on two
  arenas). No shader compiled in play in either.
- **The worst frame of play.** Before, 17 of the 26 stages had a frame of
  100 to 155 ms (the median stage's worst was 100.6 ms). After, every
  stage's worst frame is 4.8 to 10.2 ms (median 6.7), and no stage has
  one of 16 ms.
- **Uploads during play,** summed over the stages: 672 ms to 141. All
  late work: 1,530 ms to 1,009. Frames of play that loaded for 4 ms or
  more: 70 to 28.
- **The load,** summed: 5,906 ms to 6,915. The median stage loads 38 ms
  longer; Dam, the most, 106; Cradle 4 less.

The stages with no long frame before (Statue, Jungle, Cradle and the
arenas) are the ones whose tour read no image in the background, so made
no thread in play.

| Stage | Worst frame of play ms, before | after | Uploads in play ms, before | after | Worst loading frame ms, before | after | Load ms, before | after |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Dam | 154.9 | 6.9 | 65.1 | 6.7 | 49.8 | 5.1 | 252 | 358 |
| Facility | 144.9 | 6.3 | 28.1 | 7.9 | 6.2 | 5.3 | 235 | 308 |
| Runway | 101.0 | 7.7 | 24.6 | 4.9 | 11.6 | 5.3 | 475 | 502 |
| Surface | 102.1 | 6.7 | 23.8 | 5.0 | 8.6 | 5.5 | 805 | 833 |
| Bunker | 100.2 | 5.7 | 62.8 | 7.2 | 38.0 | 5.7 | 218 | 280 |
| Silo | 138.3 | 5.5 | 39.9 | 8.0 | 28.5 | 5.5 | 114 | 167 |
| Frigate | 100.3 | 7.6 | 28.8 | 7.1 | 14.0 | 7.0 | 107 | 140 |
| Surface II | 102.9 | 6.1 | 4.5 | 2.8 | 6.0 | 6.1 | 888 | 914 |
| Bunker II | 100.8 | 7.1 | 54.2 | 5.3 | 32.6 | 3.9 | 186 | 267 |
| Statue | 13.5 | 8.4 | 22.2 | 6.3 | 12.4 | 4.9 | 169 | 207 |
| Archives | 101.4 | 7.2 | 36.9 | 4.6 | 22.5 | 3.2 | 204 | 245 |
| Streets | 100.3 | 5.2 | 44.0 | 6.0 | 11.8 | 5.1 | 235 | 296 |
| Depot | 101.3 | 6.9 | 33.2 | 6.0 | 12.9 | 4.8 | 156 | 206 |
| Train | 101.7 | 6.7 | 34.3 | 11.2 | 12.9 | 6.3 | 96 | 143 |
| Jungle | 16.9 | 6.7 | 24.1 | 5.7 | 16.9 | 5.9 | 138 | 180 |
| Control | 142.4 | 9.1 | 24.6 | 8.8 | 11.7 | 5.1 | 124 | 155 |
| Caverns | 100.2 | 8.5 | 40.0 | 12.6 | 11.4 | 7.8 | 119 | 151 |
| Cradle | 5.4 | 5.5 | 8.1 | 7.5 | 5.4 | 5.3 | 112 | 108 |
| Aztec | 100.6 | 6.5 | 40.4 | 7.6 | 17.6 | 5.0 | 147 | 183 |
| Egyptian | 100.9 | 5.1 | 4.9 | 3.7 | 5.2 | 5.1 | 435 | 439 |
| Temple | 9.3 | 10.2 | 1.1 | 0.7 | 4.1 | 4.2 | 365 | 369 |
| Complex | 3.8 | 5.6 | 0.7 | 0.8 | 3.8 | 3.9 | 44 | 52 |
| Caves | 4.3 | 5.6 | 0.9 | 1.3 | 4.3 | 4.9 | 31 | 56 |
| Library | 9.0 | 5.2 | 10.1 | 0.8 | 9.0 | 3.9 | 87 | 130 |
| Basement | 9.3 | 4.8 | 5.4 | 0.7 | 3.7 | 3.7 | 80 | 99 |
| Stack | 5.3 | 7.3 | 9.5 | 1.4 | 3.4 | 3.5 | 84 | 124 |

## Profiles

One profiled run each of `before` and `after` on Streets
(`GE_PROFILE`, `bench_profile.py`). The render thread reads 2.41 and 2.37
ms a frame and the game thread 0.55 and 0.52, the driver's thread 2.96 in
both: no function of either moves by more than the two runs differ. The
HD pack's read workers decode in both runs' windows (item 8); in the
`after` run each fell under the report's floor for a thread and is not
listed, which reads as a saving in the differences table and is not one.

## What was not run

- **A visible window.** Everything is hidden. The stall of item 1 is in
  the present; whether a visible window has it is not known.
- **Other drivers and systems:** Intel and AMD graphics, Linux, macOS, the
  64-bit Windows game. The upload change is in all native builds and was
  run only in the 32-bit Windows one; the thread is made on Windows only.
- **The browser build:** it has no HD packs, and nothing it compiles
  changed but the shader list's one line.
- **A custom pack** and a pack copied in while the game runs, for the
  listing thread: checked by `GE_HD_SCAN=check` against the same folder
  only.
- **The budget's drop on the full sets.** Dropping waiting textures first
  when the HD budget is passed was added after the 54 benchmark runs, the
  check modes on eight scenarios and the 26-stage audit. After it: Dam
  and Streets played with the old paths, the new paths and the check
  modes (frames identical, none dropped, no image differed), the 48 MB
  test above, and six stages toured again (Dam, Bunker II, Archives,
  Control, Runway, Train: the same late events, worst frames 5.2 to 8.2
  ms, loads within 16 ms of the audit's).
- **The title screen's own images.** The title's list (299 small images,
  10 MB) is uploaded the same way. Every run here skips the menus, so
  none of them was drawn or adopted.
- **What the owner's play covered.** The build was installed for the
  owner to play on 2026-12-18, the first time it ran in a visible window;
  what that play covered is not recorded here.

## Reproducing

```sh
python scripts/port/bench/bench.py run --hidden --gpu --repeats 3 --pack <the HD pack> --preset default \
    --scenario dam-walk --scenario streets-fight --scenario cradle-fight \
    --scenario depot-rockets --scenario jungle-fight --scenario temple-4p \
    --build "before=<the build from before>" \
    --build "off=build_win/IronSights.exe@GE_HD_SCAN=0,GE_HD_AHEAD=0,GE_LOAD_THREAD=0" \
    --build "after=build_win/IronSights.exe"
python scripts/port/late_load_audit.py --exe build_win/IronSights.exe --pack <the HD pack> --keep --out <folder>
python scripts/port/late_load_audit.py --exe build_win/IronSights.exe --pack <the HD pack> --stage dam \
    --env GE_LOAD_THREAD=0
```

Add `--env GE_SHOT=300 --env GE_EXPOSURE_DT=0.016667 --keep` to the first
for frames to compare, and
`--build "chk=build_win/IronSights.exe@GE_HD_AHEAD=check,GE_HD_SCAN=check,GE_GLSHADOW_CHECK=1,GE_TRIHOIST_CHECK=1"`
for the check modes.
