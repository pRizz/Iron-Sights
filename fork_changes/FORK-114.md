# FORK-114 — Visual Dead Bodies Kept: dead guards stay where they fall

**Status:** implemented on 2026-12-04 at the owner's request. The owner first
asked whether dead enemies could stay drawn and which limits that would need
raised, then named the setting and its values (Original, +100, +500, +1000,
+5000 (unstable)), asked that the other limits rise with them, and asked for
a second setting for whether bodies take shots. The soaks, harnesses, 64-bit
gate, benchmarks and gallery regeneration under Validation were run that
day. On 2026-12-05 the owner asked for two changes before playing it: Dead
Bodies Shootable on by default (it was off), and the level names without
their plus sign (100, 500, 1000, 5000 (unstable)), since Original keeps no
body and a level's number is the whole count, not an addition to one. The
stored numbers and the counts did not change. That build was installed as
the owner's game; the owner played it the same day, said it looks good and
approved it for `main`. The owner also accepted, as the price of bodies that
block nothing, that a swinging door passes through a kept body (a pitfall
raised in a community discussion of an earlier mod, whose kept bodies
stopped doors). That state is commit e175cb03. Later the same day the owner
asked for 100 as the default in place of Original; "The default of 100"
under Validation has what that changed and what was measured for it. That
state is commit a5a13798. Shown the browser figures there, the owner then
chose Original as the browser build's default and kept 100 for the desktop
builds ("Browser: Original", the same day).

**Inherited behaviour:** when a character's death animation ends, the game
fades it for 90 ticks (1.5 seconds, `chrlvTickDead`, `chraction.c`) and frees
it: its character slot, model slot, prop and attached items go back to their
pools, and its number is cleared so scripts see that it no longer exists. A
level has a character slot for each placed guard and 10 more, 600 props, 10
run-time hat slots, and a blood stain store of 1000 vertices in 40 batches;
all of them are sized when the stage loads.

**Now:** two settings on **Iron Sights > Enemies**, in the folder
and the watch, both in that page's reset list:

- **Visual Dead Bodies Kept** (`[display] dead_bodies_kept`, 0 to 4, default
  1, which is 100, on the desktop builds and 0, Original, in the browser,
  both the owner's choices): **Original**, **100**, **500**,
  **1000**, **5000 (unstable)**, the owner's names. Original keeps no body:
  each fades and is freed as inherited. A number is how many bodies a solo
  mission keeps.
- **Dead Bodies Shootable** (`[display] dead_bodies_shootable`, default on,
  the owner's choice): whether a kept body takes the player's shots. It does
  nothing at Original, where no body is kept.

**A kept body is only drawn.** At the tick Rare would have freed it, the body
becomes, to the game, a character that no longer exists
(`port_dead_bodies_game.c`):

- its number is cleared and `chrFindByLiteralId` passes over it, so a script
  that waits for it to be gone (Rare's clone rule, a respawn of a fixed guard
  number) goes on as it always did;
- it leaves Reinforcements' tables (FORK-081), and the director's spawn
  clearance and a proximity mine no longer count it;
- its sounds stop, and its AI list, action tick and animation no longer run;
- at its next tick it leaves its rooms' prop lists, which collision,
  explosions, doors and the tank read, and every item still attached to it
  but its hat is freed, as Rare frees them. `prop->rooms` stays, since that
  says where it is drawn. The two halves are a tick apart (state
  `BODY_LEAVING`) because the rest of the tick that would have freed it still
  updates its animation, which registers it in its rooms again.

What stays is the character record, its posed model, its prop and its hat.
Each frame a kept body is tested for view (`posIsOnScreen`, as a living
character is) and, in view, posed and drawn by the game's own code from
`after_position_update` in `chrTick`. It does not count as a character for the
Hardware pacing figures (`g_PortHwChrsTicked`, the `chrFindByLiteralId` step
count), which model what the console would have carried.

**The count.** Kept bodies wait in a ring, oldest first. When a mission holds
its count, the oldest is released: it fades over Rare's 90 ticks if it is on
screen, and is freed at once if it is not or if more than 32 are already
fading. A body that is freed any other way (the stage ends) leaves the ring
where it is.

**Drawn in a frame.** At most 1000 kept bodies are drawn in a frame
(`PORT_DEAD_BODIES_DRAWN_MOST`), the bound the frame's buffers and the hit
entry pool are sized for. When more are kept than that, the nearest 1000 of
those in view are chosen once a frame (`chooseNearest`, a quickselect over
their squared distances from Bond); the rest wait.

**Dead Bodies Shootable.** `chrTestHit` returns at once for a dead character;
with the setting on, a kept body is tested as a body in its death animation
is, so a hit on it does what a hit on a falling guard does: the flesh impact
sound (and Hit Sounds' raise of it), the puffs, a blood stain, a hat knocked
off, a dot on the hit map and a hit in the mission's accuracy figures. It does
no damage, shows no hit marker and plays no confirmed-hit sound, since those
follow damage. A kept body never stops the bullet (`portDeadBodiesShotStops`
gives `chrpropAddBulletHit` FALSE for it) and one shot marks three of them at
most (`PORT_DEAD_BODIES_SHOT_HITS`; a shot holds 10 hits), so a pile of bodies
is never cover for a living guard. Off, shots pass through as if nothing were
there. The setting is read as each shot is tested.

**Where it applies.** Solo missions. Multiplayer, demo playback (its recorded
input expects Rare's pools) and the title screen keep Original
(`portDeadBodiesStageLevel`). The level is read when a stage loads
(`portDeadBodiesStageBegin`, called from `dynInitMemory`, the first of the
stage's pools to be sized), so a change applies from the next mission start.
Mission records are not marked: the setting changes nothing a mission is
played by.

**The default by build.** 100 is the default of a desktop build someone
plays: one with `GE_VIDEO` that is neither a comparison build nor the
browser build, so the Windows, Linux and macOS games
(`PORT_DEAD_BODIES_DEFAULT_FOR`, `port_dead_bodies.h`). The browser build
(`__EMSCRIPTEN__`) starts at Original, the owner's choice on the figures
under "The default of 100": a drawn body cost Chrome on this laptop three
to six times what it cost the Windows build, a forced firefight with the
count full fell from 57 to between 42 and 49 fps, and nothing was measured
on a phone or tablet. The row is the same there, so a browser player can
choose a count, and Reset This Page returns the row to Original there,
since a reset uses the build's own default (FORK-103). No harness compiles
for the browser, so `port_dead_bodies.c` holds that default with a static
assertion the browser build compiles. A browser `midas.ini` that already
holds `dead_bodies_kept=1`, written or saved in the hours a5a13798 was the
deployed page, keeps its 100. Two more kinds of build start at Original,
because their recorded figures were measured with Rare's pools and a level
above Original grows them:

- a headless build (no `GE_VIDEO`), which draws nothing and reads no
  `midas.ini`: the 64-bit play sets' frames and pool budgets
  (`lp64_budgets.txt`), the oracle and the sanitizer runs;
- the comparison build (`GE_COMPARE`), whose streams and pinned hashes
  (`lp64_equiv_expected.txt`) are those of the game without kept bodies. Its
  `--profile all` still leaves the key out (`lp64_equiv_profile.py`'s
  `EXCLUDED`); `dead_bodies_shootable` is in it at 1, its default, and does
  nothing at Original.

The 64-bit play harness's video runs use an ordinary video build, so the
`midas.ini` it writes for each case (`WINDOWED_INI`, `lp64_play_run.py`,
which `audit_buffers.py --mission-smoke --video` and the comparison's
`default` profile share) now also holds `dead_bodies_kept=0`, for the same
reason. No automated 64-bit run therefore plays at the shipped default, and
`lp64_budgets.txt` has no line for a stage's pools at level 100; the one
64-bit run made at that level is under Validation. The benchmark's `matched`
preset (`scripts/port/bench/scenarios.json`) sets `dead_bodies_kept=0` too,
since it compares the engines with stock, which frees its bodies; `default`
runs each build as it ships, so the browser runner's `default` preset plays
at Original again. `GE_DEAD_BODIES_LEVEL=N` sets the level of any build for
one run.

**The limits raised** (the owner's second question). Each is sized when the
stage loads, by the stage's count; at Original every figure is Rare's:

| Pool | Original | With a count of N |
|---|---|---|
| Character slots (`initguards.c`) | placed + 10 + Reinforcements' | + N + 32 |
| Animated and plain model slots (`initunk_005520.c`, `model.c`) | as before | + N + 32 each |
| Props in the free list (`initobjects.c`) | 600 | 600 + 2 × (N + 32) |
| Run-time hat slots (`chrai.h`'s `MAX_HAT_SLOTS`) | 10 | 10 + N + 32 |
| Blood stain store (`vtxstore.c`, type 0xCCCC) | 1000 vertices, 40 batches | + 100 N vertices (30,000 at most), + 4 N batches (4,000 at most) |
| Frame vertex buffer, each half (`dyn.c`) | as before | + 2048 bytes × min(N, 1000) |
| Frame display list buffer, each half (`dyn.c`) | as before | + 2560 bytes × min(N, 1000), doubled at 64 bits with the buffer's own unit |

- The 32 is for bodies fading out beside a full count
  (`PORT_DEAD_BODIES_FADING`). Two props a body are the body and its hat.
- Three arrays are static and are now built for the largest level:
  `g_Props` (600 to 10,664 records), `g_HatSlots` (10 to 5,042) and
  `g_OnScreenPropList` (500 to 10,665 entries); a stage threads and uses only
  its own share. Since 2026-12-11 Reinforcements (FORK-081) add their own
  share after this one (960 more props, 240 more hat slots and 960 more
  on-screen entries for Relentless 10x, and the 510 run-time gun records), so its added guards are never short of a
  gun or hat; `port_dead_bodies_game.c`'s size checks include it. The hit
  entry pool (FORK-081's `PORT_MODEL_HIT_ENTRIES`)
  grows by 24 entries for each of the 1000 bodies a frame may draw, from
  6,360 to 30,360. With the feature's own tables the executable's
  zero-initialised data grows by 1.86 MB (25.68 to 27.63 MB in the link
  maps), at every level including Original.
- Reinforcements' side tables (`PORT_REINFORCEMENTS_MAX_SLOTS`) grow from 512
  to 5,544 slots: a spawn takes the lowest free slot and a body stays in its
  own, so with thousands of bodies the living guards are in high slots, and a
  slot past the tables was never a reinforcement source.
- The stain store's counters are 16 bits, so it cannot hold a stain for every
  body of the larger levels. When a new stain finds the store full, the oldest
  kept body that still has one gives it up (`portDeadBodiesBloodMakeRoom`,
  from a wrapper around `vtxstore_allocate`) and the request is tried again.
- *Whose head the walk meets* (2027-01-01). Guards share their body's model
  file, and the file's head slot holds the head of whichever guard was walked
  last. Until this date `freeBlood` walked a body without putting that body's
  own head in first (`modelApplyHeadRelations`), so it read another head's
  records at this model's offsets, took them for stains, and wrote that head's
  vertex pointer over this one's records, often over a display list pointer.
  The renderer then ran vertices as commands. It now calls Rare's own walk
  (`sub_GAME_7F050DE8`, which a freed character goes through), and puts the
  heads' parents back after it, since the shot being dealt out still finds its
  records through them. This was the `gfx_run_dl` crash players reported from
  2026-12-06 on (23 reports, 32-bit Windows, in play), and the one inside
  `freeBlood` itself (4 reports).
- Not raised, with the reason: the rooms' prop list blocks (256 blocks of 15)
  and the lookup list `roomGetProps` fills, which a kept body never enters
  (that list holds every prop since 2027-01-01, [FORK-146](FORK-146.md)); the
  run-time gun slots (30), since a body's guns are freed when it is kept; and
  the on-screen list's sort, which is still Rare's selection sort.

**Shared hooks in upstream files**, each inside `#ifndef TARGET_N64`:

- `chraction.c`: `chrlvTickDie` reports the end of a death animation
  (`portDeadBodiesDied`); `chrlvTickDead` starts with `portDeadBodiesTickDead`,
  which runs Rare's 90 ticks without the fade and returns TRUE while it holds
  the body; `chrlvIterateGuardSeeShotDie` skips kept slots.
- `chr.c`: `chrTick` asks `portDeadBodiesTick` first (kept: jump to
  `after_position_update`; released and faded: free it);
  `chrpropCleanupForRemoval` calls `portDeadBodiesChrFreed`;
  `chrFindByLiteralId` hands the search to `portDeadBodiesFindLiteral` while a
  stage keeps bodies; `chrTestHit` has the two Shootable lines above.
- `vtxstore.c`: the stain store's two sizes, and the wrapper that compiles
  Rare's `vtxstore_allocate` unedited under another name.
- `dyn.c`, `initguards.c`, `initobjects.c`, `initunk_005520.c`, `model.c`,
  `chrai.h`, `chrprop.c`: the pool sizes in the table. `propobj.c`:
  `check_guard_detonate_proxmine` skips kept slots. `lv.c`: one call a frame
  to `portDeadBodiesFrame`, after the Reinforcements director's.

**Inputs and menus.** Both rows are ordinary option rows (an enum row and a
toggle), so every input changes them as it changes any other row of the page,
in the folder and on the watch; neither adds a prompt, a capture or a new
screen.

**Audits** (`port_dead_bodies_audit.c`; nothing runs unless its variable is
set). `GE_DEAD_BODIES_LOG=1` prints the stage's pool sizes and, every 5
seconds, the bodies kept, fading and drawn, the free character slots and
props, the stage bank's free bytes, the hits recorded on kept bodies, and the
character model records whose display list is no longer their file's (it must
be 0). `GE_DEAD_BODIES_STAINS=1` stains a guard on every part before
`GE_DEAD_BODIES_KILL` kills it, so the stain store fills within seconds.
`GE_DEAD_BODIES_KILL=N` kills the living guard nearest Bond every N ticks as
an explosion would; `GE_DEAD_BODIES_KILL_WITHIN=D` only within D units and
`GE_DEAD_BODIES_KILL_SEEN=1` only one drawn that frame, so the bodies lie in
view. `GE_DEAD_BODIES_HIDE=1` keeps the bodies and draws none: kept bodies
change nothing the game plays by, so two runs of one seed, with and without
it, differ only by the bodies' drawing. `GE_DEAD_BODIES_LEVEL=N` (0 to 4) is
the level a stage loads at in place of the setting, read at each stage load:
it is how a headless or comparison build keeps bodies, and how one
executable is benchmarked at Original against its default.
`GE_REINFORCEMENTS_EVERY=N`
(`port_reinforcements_director.c`, FORK-081) makes the director send a guard
every N ticks at any level that sends at all, so a soak that needs thousands
of guards gets them in minutes.

**Sources:** `port/include/port_dead_bodies.h` (the rules, as inline
functions the harness checks), `port_dead_bodies_pools.h` (the pool sizes the
game's headers include), `port_dead_bodies_audit.h`;
`port/src/port_dead_bodies.c` (the settings), `port_dead_bodies_game.c` (the
hooks), `port_dead_bodies_audit.c`; the rows in `port_options.c`,
`port_watchpages.c`, `front.c`, `port_settings_reset.c`,
`port_option_help.c`, `video.c` (the default `midas.ini`), `joy_port.c` and
`tools/midas_ini_help.txt`; `README.md`; for the default,
`scripts/port/lp64_play_run.py`, `lp64_equiv_profile.py`,
`scripts/port/bench/scenarios.json`, `scripts/port/benchmarks.md` and
`AGENTS.md`'s line on the play harness's `midas.ini`.

**Validation** (2026-12-04, this machine, the 32-bit Windows build from the
worktree's own `build_win`, run silently in a 640x480 window; the run folders
were deleted afterwards, so the figures are here):

- *Harness.* `scripts/port/test_dead_bodies.c`, included by `test_ads.sh`:
  the two rows and their stored numbers, the names, the clamp, the stage
  latch (one player, no demo, no title), each level's pool figures against
  the static bounds and the 16-bit counters, the ring (order, removal, wrap)
  and the nearest cutoff. `test_ads.sh` passes at 32 and 64 bits.
  `test_lp64_typed_reads.sh` gained stubs for the two hooks its `chraction.c`
  reaches. Every `scripts/port/test_*.sh` was run in the container and
  passes; `test_web_touch.sh`, which needs the Emscripten compiler, was run
  in the Emscripten image.
- *Checks.* `settings_placement.py`, `settings_reset.py`,
  `bright-builds-check.ts all`, `lp64_casts.py check` and `lp64_overlays.py
  check --no-defects` pass. The 64-bit gate (`build/lp64/gate`, `gate-video`
  and `gate-mingw`: 384, 427 and 425 files compiled, 0 failed), `narrowing
  --check`, `unprototyped --check` and `lp64_pointer_types.py check` pass.
  The 64-bit game was not run.
- *Soaks.* Dam with Reinforcements at Relentless 10x, the director forced
  (`GE_REINFORCEMENTS_FORCE=1`), `GE_SEED=1`, a fixed tick and no pacing, no
  texture pack, `room_cache=0` (the PC default), killing a guard every 6 to
  30 ticks. No run logged a pool exhaustion, a `DYN POOL` warning or a fault.
  - **Level 100, the tunnel** (`GE_SPAWNXYZ` 8194,-633,-1282), 9,000 ticks:
    95 kept, 11 drawn.
  - **Level 100, Dam's start**, killing only guards in view
    (`GE_DEAD_BODIES_KILL_SEEN=1`), 9,000 ticks: the count was full from tick
    6,300, with 1 or 2 bodies fading and 62 drawn.
  - **Level 500, Dam's start**, 36,000 ticks: 500 kept, about 303 drawn.
  - **Level 1000**, a guard killed every 6 ticks, 9,000 ticks: full from tick
    7,500, up to 16 fading, 660 to 720 drawn, never fewer than 156 of 1,318
    character slots free. The frame buffers' largest use was 1,376,584 of
    2,703,360 bytes (display list) and 1,036,464 of 2,310,144 (vertex).
  - **Level 5000**, 45,000 ticks: full from tick 35,400 to the end, 1000 drawn
    every frame, up to 10 fading, never fewer than 169 of 5,318 character
    slots free and about 5,245 of 10,664 props free. The buffers' largest use
    was 1,885,816 of 2,703,360 and 1,418,160 of 2,310,144 bytes.
  - **Every mission at level 5000:** all 20 load and play 900 ticks. The stage
    bank's free memory after the load runs from 46,122,272 bytes (Frigate) to
    46,645,712 (Jungle).
  - **Stage memory, Dam,** free bytes in the stage bank after the load:
    62,760,400 at Original, 61,493,920 at level 100, 56,919,520 at 500,
    51,601,520 at 1000 and 46,241,520 at 5000. So the levels take 1.27, 5.84,
    11.16 and 16.52 MB.
- *Suspend points.* The feature's side tables (which slots are kept, the
  ring, the stage's count) are in `port_dead_bodies_game.c`, which
  `scripts/port/embed_state_layout.py` now lists among the port files a
  suspend image holds (86 regions, 14,995,628 owned bytes in the build log).
  `GE_DEAD_BODIES_STATE=S,L` writes a quick suspend point at tick S and loads
  it at tick L: at level 100 on Dam's start, written at tick 5,000 with 79 kept
  and loaded at 8,000 with 100, the game came back with 83 kept at tick 5,301
  and reached 100 again by tick 11,901, without a fault. The stage's count
  is in the image too, so a loaded suspend point keeps the level its mission
  started at. Seen in that run and not changed here: for
  about 3,000 ticks after the load FORK-081's director sent few guards,
  because the tick of its last spawn is kept by the process, outside the
  image, and was ahead of the restored clock.
- *What a drawn body takes.* Dam's start at level 500, 36,000 ticks, against the
  same run with `GE_DEAD_BODIES_HIDE=1`: with 303 bodies drawn the frame's
  display list buffer held 559,800 bytes against 16,824 and its vertex buffer
  422,768 against 15,536, so 1,792 and 1,344 bytes a body. The buffers give
  each 2,560 and 2,048.
- *Shootable.* The tunnel at level 100 with the setting on, Bond aimed along
  the floor and firing bursts (`GE_AUTOFIRE`), 12,000 ticks at three headings:
  the run that had bodies under the crosshair recorded 10 hits on kept
  bodies, and none faulted. The sounds and the stains were not judged by ear
  or eye. The setting was off by default on that day, so every other soak
  here ran with it off. The setting is read only as a shot is tested, and no
  run with bodies kept has been made since the default changed.
- *The price of drawn bodies* (frame work is game plus render time from the
  frame log, fixed tick, unpaced; this machine, 640x480, no texture pack):

  | Level and run | Bodies drawn | Frame work, median | p99 |
  |---|---|---|---|
  | 500 with `GE_DEAD_BODIES_HIDE=1` | 0 of 500 | 1.44 ms | |
  | 500 (the two runs at 500 shared the machine) | about 303 | 15.07 ms | |
  | 1000 | 660 to 720 | 36.95 ms | 41.27 ms |
  | 5000, last 600 frames | 1000 | 42.2 ms | 49.8 ms |
  | 5000 with `GE_DEAD_BODIES_HIDE=1`, last 3,000 frames | 0 of 5000 | 1.97 ms | 2.59 ms |

  So a body in view costs about 45 to 50 microseconds a frame here, and 5000
  kept and unseen cost about half a millisecond. A profile of the run at
  level 500 (250 Hz, ticks 33,000 to 36,000, 303 drawn) puts the time in the renderer's
  ordinary character path: the render thread spent 15.77 ms a frame, of which
  `gfx_sp_tri1` 7.33 ms inclusive (5.18 its own), `gfx_run_dl` 4.63 its own
  and `gfx_sp_vertex` 1.90; the game thread spent 6.50 ms, of which
  `lvlRender` 5.57 inclusive, `chrTick` 2.57, `chrRenderProp` 2.33 and the
  shadows (`doshadow`) 1.27. Nothing of the feature's own is in it; a kept
  body is drawn as a living guard is, and that is its price. It is the
  feature's cost, stated here and in the README, not fixed: the 1000 a
  frame bounds it, Original turns it off, and a lower level lowers it.
- *Smoke benchmark at Original* (`bench.py run --smoke`, three repeats,
  before = commit 6b9f7933 built by `stock.py --ref HEAD --name before`,
  after = the worktree's exe), average fps before and after: default preset
  Cradle 541 and 536, Dam 862 and 829, Temple four-player 636 and 642;
  matched preset 873 and 863, 1315 and 1327, 986 and 981. Render ms: default
  1.07 and 1.08, 0.55 and 0.57, 0.92 and 0.93; matched 0.93 and 0.93, 0.50
  and 0.50, 0.88 and 0.90. The runs' own fps ranges were 1 to 6%. One figure
  was marked beyond its runs' range, Dam's default Render ms (0.55 to 0.57).
  A profiled Dam run of each (4000 Hz) then gave 732 and 736 fps and 0.61 and
  0.61 ms render; the differences table's largest entries are system
  libraries, and negative; `chrTick` took 0.041 ms a frame inclusive in the
  after run and no `portDeadBodies` function is among the 400 with the most
  samples. At Original the per-frame additions are one call from `lv.c` that
  returns at once and one test in `chrTick`, `chrlvTickDie` and
  `chrFindByLiteralId`.
- *Browser, at Original.* Both runtimes were built (`web_build.py video`,
  before from the same commit's checkout) and the three smoke scenarios
  played in Chrome (`bench-audit.mjs`, `MIDAS_ANGLE=d3d11`, both presets, two
  repeats), in two passes: after then before, and then before then after,
  since a pass is one browser session. Render ms, before (both passes)
  against after (both passes):

  | Scenario | Default: before | Default: after | Matched: before | Matched: after |
  |---|---|---|---|---|
  | Cradle | 2.70, 2.69 | 2.83, 2.71 | 2.11, 2.15 | 2.11, 2.10 |
  | Dam | 1.53, 1.53 | 1.58, 1.56 | 1.25, 1.25 | 1.22, 1.24 |
  | Temple, four players | 2.87, 2.88 | 3.05, 2.86 | 2.18, 2.20 | 2.27, 2.19 |

  The first session played, the first after pass, read 4 to 6% higher in
  three cells; its repeat is within 1% of before in all of them, so that was
  the session and not the build. Game ms moved the same way (0.61, 0.60
  against 0.63, 0.61 on Cradle; 0.88, 0.87 against 0.92, 0.88 on Temple).
  One cell is higher in every pair, here and in the Windows runs: Dam's
  default Render ms, by 2 to 3% (0.02 ms on Windows, 0.03 to 0.05 ms in the
  browser). The profile above names no function for it and nothing of the
  feature runs in the renderer at Original; it is recorded as measured and
  unexplained. A guess, not a finding: the 1.86 MB of larger static arrays
  moved the data the renderer reads.
- *Late loads.* The audit was not run: the change adds no asset, texture,
  shader, pass, file read or GL object, and the larger pools are taken from
  the stage bank during the stage load, in the functions that took Rare's.
  No soak logged a `ge: late load:` line.
- *Gallery.* `joy_port.c` and `model.c` are strict-tier inputs, so
  `review/hand-gallery` was regenerated with the worktree's exe: 0 changed
  image cells, and `verify` passes (108 matrix cells, 38 icons).
- *The 2026-12-05 change* (the default and the names). `test_ads.sh` and
  `test_hud.sh` pass at 32 and 64 bits with the harness's new default and
  names; `settings_placement.py`, `settings_reset.py` and
  `bright-builds-check.ts all` pass; the gallery was regenerated again with
  the rebuilt exe (0 changed image cells, `verify` passes). The 64-bit gate
  and the soaks were not run again: the change is one constant, the row's
  five names, the default `midas.ini` line and help text.
- *Play.* The owner played the 2026-12-05 build on Windows and approved it;
  which missions and levels that play covered is not recorded.
- *The default of 100* (2026-12-05, after e175cb03; this machine). The
  change is the default by build above, `GE_DEAD_BODIES_LEVEL`, the default
  `midas.ini` line printed from the macros, the harness and preset lines, and
  text. `test_ads.sh`, `test_states.sh`, `test_lp64_typed_reads.sh`,
  `test_harness_widths.sh`, `test_lp64_equiv_cases.py`,
  `test_lp64_play_options.py`, `test_audit_buffers.py` and `test_bench.py`
  pass in the container. What the default costs was measured with one
  executable against itself (`GE_DEAD_BODIES_LEVEL=0`, or
  `GE_DEAD_BODIES_HIDE=1` for the same bodies undrawn), 1920x1080:
  - *Windows, nobody killed* (`bench.py run --smoke`, Original against the
    default, three repeats). Average fps, Original and default: default
    preset Cradle 537 and 526, Dam 829 and 865, Temple four-player 626 and
    636; matched preset 846 and 838, 1212 and 1149, 969 and 953. Render ms:
    1.08 and 1.08, 0.56 and 0.55, 0.93 and 0.92; 0.93 and 0.93, 0.52 and
    0.52, 0.85 and 0.87. Every difference is inside the runs' own range (2 to
    12%). The benchmark's fight route kills no guard (`GE_DEAD_BODIES_LOG`:
    0 kept to the end of Cradle), so this shows only that the larger pools
    cost nothing a frame.
  - *Windows, a fight* (`GE_DEAD_BODIES_KILL=30`, two repeats, bodies hidden
    against drawn). Cradle, 24 kept by the end and up to 13 in view: 508 and
    461 fps, Render 1.05 and 1.31 ms, Game 0.32 and 0.36 ms, draws 231 and
    342. Dam's walk, 36 kept and few in view: 857 and 805 fps, Render 0.52
    and 0.57 ms.
  - *Windows, the count full* (Dam's walk, Relentless 10x forced with
    `GE_REINFORCEMENTS_EVERY=10`, `GE_DEAD_BODIES_KILL=10` and
    `_KILL_SEEN=1`, two repeats): 100 kept from tick 2,700, up to 67 in view
    and up to 9 fading. Hidden and drawn: 247 and 219 fps, Render 1.67 and
    2.44 ms, Game 3.52 and 3.79 ms, 99th percentile frame 7.34 and 9.84 ms.
  - *Browser* (Chrome, `bench-audit.mjs`, `MIDAS_ANGLE=d3d11`, default
    preset, two repeats a session). The sessions drifted more than on
    2026-12-04: the same Original runs read 1.56, 1.90 and 2.32 ms Render on
    Dam over three sessions. Original against the default with nobody
    killed, three sessions each: Cradle 2.84, 2.95, 2.97 against 3.90, 2.78,
    3.24 ms; Dam 1.56, 1.90, 2.32 against 1.73, 1.60, 1.85 ms; no difference
    stands out of that spread. The Cradle fight, hidden against drawn, three
    sessions each: Render 3.20, 3.20, 2.72 against 3.51, 4.18, 5.22 ms, and
    74, 73, 77 against 72, 68, 63 fps. The count full on Dam, two sessions
    each: Render 4.59, 4.48 against 8.89, 6.91 ms, Game 3.16, 3.09 against
    4.77, 3.75 ms, 57, 58 against 42, 49 fps, 99th percentile frame 31 and
    31.5 against 57 and 50 ms.
  - *The price.* On Windows the default's bodies cost a quarter of a
    millisecond in an ordinary fight and under a millisecond with the count
    full and most of it in view. The browser pays three to six times that:
    about 0.3 to 2.5 ms in the Cradle fight, and with the count full in a
    forced firefight this laptop fell from 57 to between 42 and 49 fps. That
    is the default's price, stated here; Original turns it off, and nothing
    was measured on a phone or tablet. No new profile was taken: the code
    that draws a body is that of the 2026-12-04 profile above.
  - *64 bits, once.* A 64-bit Linux sanitizer video build (`-DGE_VIDEO=ON
    -DGE_SANITIZE=ON -DGE_POINTER_BITS=64`, the x86_64 container, offscreen
    with Mesa's software GL) played Dam for 9,000 frames in lockstep at the
    default level, with `reinforcements=5`, the director forced and
    `GE_DEAD_BODIES_KILL=15`: 62 kept at tick 1,800, the count full at 100
    from tick 5,400 with bodies fading after it, up to 20 drawn. It exited 0
    with no sanitizer report, no failing `ge: lp64:` line and no exhaustion.
    Its peaks: vertex pool 46,000 of 729,088 bytes, graphics buffer 134,336
    of 798,720, stage bank 7,498,096 of 66,805,760, room memory 255,184 of
    616,768, all under half. That is one mission, one seed and at most 20
    bodies in view, not a budget: `lp64_budgets.txt` is unchanged. A first
    attempt with `GE_FIXEDTICK` and `GE_NOSLEEP`, as the Windows soaks ran,
    reached its frame limit on the title screen, as AGENTS.md says of a
    Linux run; `GE_LOCKSTEP=1` is the unpaced way there.
  - The gallery was regenerated with the rebuilt exe (0 changed image
    cells, `verify` passes); `settings_placement.py`, `settings_reset.py`,
    `lp64_casts.py check`, `lp64_overlays.py check --no-defects` and
    `bright-builds-check.ts all` pass. The 64-bit gate's three trees were
    not run again; the 64-bit video tree above compiled the change with the
    gate's flags.
- *The browser's default of Original* (2026-12-05, after a5a13798). The
  change is a third input to `PORT_DEAD_BODIES_DEFAULT_FOR`
  (`PORT_DEAD_BODIES_BUILD_BROWSER`, from `__EMSCRIPTEN__`), the static
  assertion in `port_dead_bodies.c`, and text. `test_ads.sh` (whose
  `test_dead_bodies.c` checks the rule for each kind of build), `test_hud.sh`
  and `test_harness_widths.sh` pass in the container at 32 and 64 bits;
  `settings_placement.py`, `settings_reset.py` and `bright-builds-check.ts
  all` pass. `web_build.py video` built the browser runtime, compiling
  `port_dead_bodies.c` with the assertion, so that build's default is
  Original; the assertion was not seen failing, and the browser build was
  not played. The Windows build was rebuilt and the gallery regenerated with
  it (0 changed image cells, `verify` passes). No benchmark was run: nothing
  drawn or computed in a frame changes, the Windows build's default is as
  measured above, and the browser's is the Original those runs compared
  against. The 64-bit gate was not run again.
- *Whose head the walk meets* (2027-01-01). Hidden 32-bit runs of about a
  minute with `GE_DEAD_BODIES_STAINS=1`, `GE_DEAD_BODIES_KILL=10`,
  `reinforcements=5` forced and sent every 10 ticks, on Dam, Facility,
  Archives (render thread off) and Streets (on). With the old walk a temporary
  counter found bad display list pointers on all four (500 in 2,401 walks on
  Streets, 468,070 in 1,170,201 on Archives); Dam ended after 4 seconds and
  Streets after 5, the latter reading 0xfff4f4f4 in the renderer, an address
  three players' reports have. With the new walk the counter stayed at 0 over
  372,601 to 468,601 walks a level, and Dam, Archives and Streets played to
  the end of the run. Facility crashed in `propIsOfCdType` with either walk,
  and with no bodies kept or stained: 531 props had answered one
  `roomGetProps` query, whose list holds 512. That is a separate, inherited
  limit, met here through hundreds of guns dropped in one place, and was fixed
  the same day ([FORK-146](FORK-146.md)). No 64-bit game was played with the
  change, and no benchmark was run: the walk runs only when the stain store is
  full.
- *Not done.* The automated runs count and time more than they judge the
  picture: the session looked only at screenshots of the tunnel and of Dam's
  start, which show the bodies lying where they fell. No run opened a door
  over a kept body or set off an alarm script with bodies kept; that both
  behave as inherited rests on the code (a kept body is in no room's prop
  list and has no number). The 64-bit game has run with bodies kept once (the
  Linux sanitizer run above, level 100); the macOS and Windows x64 games have
  not, nor any 64-bit game above level 100, and no automated 64-bit run
  plays at the shipped default. The browser game has played with bodies only
  in the benchmark runs above, on one laptop. Every soak was Dam; the other
  missions were loaded at level 5000 and played 900 ticks without killing
  anyone. The owner has not played the build whose default is 100, only the
  one before it with the level chosen by hand.
