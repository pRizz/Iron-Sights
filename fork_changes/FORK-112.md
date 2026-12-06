# FORK-112 — The Hardware pacing estimate is worked out only for frames something reads

**Status:** implemented on 2026-12-01, the task FORK-111 left open. Measured
on the Windows build and in a browser. The owner approved it for `main` on
2026-12-03, and it was pushed there together with FORK-111, which it is
built on. Not played by the owner. See Measured and Checks.

**Inherited behaviour:** upstream's `gfx_sp_tri1` (`port/fast3d/gfx_pc.cpp`)
estimates, for every triangle and rectangle it draws, the pixels the N64's
RDP would have filled at 320x240: six divides for the corners, the area, a
bounding box clipped to the screen through twelve `fminf` and `fmaxf` calls
(the 32-bit build calls them in the C library), and two more divides, for
the share of the box on screen and to undo the port's aspect pin. It adds
the result to `g_PortHwLoad` (`fill1`, `fill2`,
`fillx`, `fillr`, `tris`), and `gfx_run` publishes that record as
`g_PortHwLoadLast` once a frame. Three places read the record:

- `portHwPaceFields` (`src/game/frametiming.c`), which turns it into the
  fields a frame is held under `[display] tickhz=hw` (Max FPS: Hardware).
  `bossMainloop` calls it only while `portTickHwPace()` is true.
- The same function's `GE_HWDBG=1` line, once every 60 frames.
- `GE_HWCAL=1`'s line at every tick of a demo (`src/game/ramromreplay.c`),
  the calibration print.

With the default settings none of them runs, and the estimate was worked out
for every triangle all the same: 0.106 ms a frame at Dam and 0.199 at
Cradle, 8 and 10% of the render thread (Measured).

**Now:** two changes to that block, neither to its figures.

1. **It runs only for a frame something will read.** `portHwLoadWanted()`
   (`frametiming.c`) is true while the Hardware pacing setting is on, or
   when `GE_HWDBG` or `GE_HWCAL` is set. `gfx_run` asks once, before a
   frame's first triangle, and keeps the answer for the frame
   (`s_GeHwLoadFill`), so a record is whole or has no fill at all. A frame
   nobody reads leaves `fill1`, `fill2`, `fillx`, `fillr` and `tris` at 0;
   `loads`, `lbytes`, `draws`, `cmds` and `frame` are counted as before,
   since they cost an addition a texture load or a command.
2. **The box's smaller and larger values are comparisons** (`ge_hw_lo`,
   `ge_hw_hi`), one instruction each where the 32-bit build made a call. The
   Windows object now holds no reference to `fminf` or `fmaxf`.

The setting counts, not `portTickHwPace()`: that is also false under the
watch, in a demo and in the front end, and a frame drawn there with the
setting on is still measured, so the first frame held afterwards has a whole
record.

**Why the figures cannot differ.**

- *The comparisons.* `a < b ? a : b` differs from `fminf(a, b)` only when an
  operand is NaN, and in which zero it returns for +0 and -0. The sign of a
  zero changes no difference, product or comparison the block makes with the
  box. A NaN corner has already made the triangle's area NaN before the box
  is used, and it stays NaN whatever the box is. A scratch program (not
  committed) ran the block both ways over 407.5 million corner sets: every
  combination of seven special values (both zeros, 1, both infinities, a
  NaN, the smallest denormal) in the six coordinates with four `w` values,
  and 400 million random sets drawn from special values, screen-range and
  wide floats and raw bit patterns. Built with the i686 and x86_64 MinGW
  compilers and with GCC against glibc, each gave 0 mismatches in the float
  handed to the integer conversion (bit for bit) or in the converted count;
  51 million of the sets gave NaN in both.
- *Under `tickhz=hw`.* `dam-walk` and `cradle-fight` (the benchmark's
  fixed-tick routes, 3,900 ticks) with `tickhz=hw`, `render_thread=0` and
  `GE_HWDBG=1`, twice on each build ("before" is commit `7eb1039c`): Dam's
  96 and Cradle's 201 `ge: hwpace:` lines (65 once-a-second lines each with
  the frame's ms, fields, running mean of fields, fills, loads, triangles
  and characters; the rest load hitches and the stage load) are the same in
  all four runs of each. The one line left out is `stage load took N ms
  here`, the host's own load time.
- *Every frame.* Five attract demos (`dam1`, `facility2`, `bunker2`,
  `frigate1`, `train`) with `GE_HWCAL=1`, twice on each build: all 2,633
  `ge: hwcal:` lines, one a demo tick with every member of the record, are
  the same in all four runs of each demo.
- *Switching it on during a session* (read from the code, not exercised by a
  run). `tickhz=hw` is set in one place, `videoSetDisplayOption`'s `tickhz`
  arm in `port/src/video.c`: from `midas.ini` before the first frame, from
  Max FPS: Hardware in the Options folder (no stage is running) or on the
  watch (`portTickHwPace()` stays false until the watch is put away, many
  measured frames later), and from the console's `set`. Only the last can
  take effect in the middle of play: a frame already drawn then has no fill
  in its record (one frame, or two with the render thread still on), so the
  first hold after `set tickhz hw` or `set maxfps -1` typed during play
  counts that frame's texture loads and characters alone. Every later frame
  is measured.

**Price that remains.** With Hardware pacing on (or either variable set) the
estimate still runs for every triangle, now at 0.047 ms a frame at Dam and
0.090 at Cradle, down from 0.106 and 0.199. Its samples are spread over the
block's lines (the divides, the area, the box, the conversion). The obvious
further cut, three reciprocals in place of the corners' six divides, would
change the figures by a rounding step, so it was not made. Turning Hardware pacing off (any other
Max FPS) removes it.

**Measured** (2026-12-01, Windows 11, i7-10870H, RTX 3070 Laptop, 1920x1080
visible; "before" is commit `7eb1039c` built by `stock.py --ref HEAD --name
before`, "after" this change, "on" the same executable with `GE_HWDBG=1`,
which only switches the estimate on; `bench.py run --smoke`, three repeats,
medians; no other game ran beside any of the 54 runs, processor use across
the machine 25% median, 29% highest):

| Preset | Scenario | Render ms, before | after | on | Average fps, before | after | on | Draws, all |
|---|---|---:|---:|---:|---:|---:|---:|---:|
| default | cradle-fight | 1.16 | 1.02 (-12%) * | 1.05 (-9%) * | 581 | 573 (-1%) | 591 (+2%) | 245 |
| default | dam-walk | 0.61 | 0.53 (-13%) * | 0.57 (-7%) * | 933 | 937 (0%) | 912 (-2%) | 122 |
| default | temple-4p | 1.07 | 0.87 (-19%) * | 0.95 (-11%) * | 675 | 678 (0%) | 681 (+1%) | 187 |
| matched | cradle-fight | 1.07 | 0.87 (-18%) * | 0.95 (-11%) * | 812 | 927 (+14%) * | 887 (+9%) * | 245 |
| matched | dam-walk | 0.57 | 0.48 (-16%) * | 0.52 (-9%) * | 1326 | 1390 (+5%) * | 1343 (+1%) | 122 |
| matched | temple-4p | 0.98 | 0.84 (-14%) * | 0.89 (-9%) * | 980 | 1052 (+7%) * | 1050 (+7%) * | 187 |

\* beyond the runs' own range. Draw counts are equal in every row. Game ms
moved by 4% at most, either way. Frame rate follows only in the `matched`
rows: with the default settings the render thread is not what bounds a
frame.

The block itself, from three profiled runs of each build and scenario
(`default` preset, `GE_PROFILE` at `GE_PROFILE_HZ=4000`, samples of
`gfx_sp_tri1` read by source line with `addr2line`, plus `fminf` and `fmaxf`
called from it), milliseconds a frame, mean and the runs' range:

| Scenario | | before | after | on |
|---|---|---:|---:|---:|
| dam-walk | the block's own lines | 0.064 (0.061 to 0.067) | 0.0003 (0 to 0.0007) | 0.047 (0.045 to 0.049) |
| | `fminf`, `fmaxf` | 0.042 (0.037 to 0.047) | 0 | 0 |
| | `gfx_sp_tri1`, inclusive | 0.439 | 0.320 | 0.373 |
| | render thread | 1.34 | 1.26 | 1.26 |
| | Render ms | 0.72 | 0.60 (-16%) | 0.64 (-12%) |
| cradle-fight | the block's own lines | 0.121 (0.118 to 0.127) | 0.002 (0.001 to 0.002) | 0.090 (0.085 to 0.092) |
| | `fminf`, `fmaxf` | 0.078 (0.073 to 0.081) | 0 | 0 |
| | `gfx_sp_tri1`, inclusive | 0.794 | 0.591 | 0.670 |
| | render thread | 2.08 | 1.88 | 1.92 |
| | Render ms | 1.39 | 1.21 (-13%) | 1.27 (-9%) |

What is left on the block's lines in "after" is the test of
`s_GeHwLoadFill`. A first set of profiles of the unchanged build at
`83ceac45`, taken while another session's benchmark shared the machine, read 0.113 and 0.200
for the block with its calls, the same within a few thousandths.

Browser (headless Chrome 158, ANGLE/Direct3D 11, 1280x960 canvas; the
runtime built from `7eb1039c` and from this change, `bench_web.py` and
`bench-audit.mjs`, `default` preset, three repeats of each, all of one build
and then the other), renderer milliseconds a frame, medians, with equal draw
counts in both:

| Scenario | Render ms, before | after |
|---|---:|---:|
| cradle-fight | 2.69 | 2.61 (-3%) |
| dam-walk | 1.56 | 1.48 (-5%) * |
| temple-4p | 2.87 | 2.75 (-4%) * |

\* beyond the runs' own range. Game ms did not change (within 0.01 ms in
every row). The browser's gain is 0.08 to 0.12 ms a frame against 0.08 to
0.20 in the same three rows on Windows, of a renderer that costs two to
three times as much there.

**Checks** (2026-12-01, Windows 11, the final sources on `7eb1039c`):

- The figures: the three comparisons under "Why the figures cannot differ".
  The `tickhz=hw` and demo comparisons were also run, with the same result,
  on this change before it was moved from `83ceac45` onto `7eb1039c`.
- `GE_GLSHADOW_CHECK=1` and `GE_TRIHOIST_CHECK=1` (FORK-088, FORK-111):
  six runs with both set (Cradle, Dam and four-player Temple with the
  `default` preset, each with the estimate off and with it forced on by
  `GE_HWDBG=1`): 17,396 to 345,937 queries answered from memory, 3 to 7
  asked of the driver, 4 to 10 million reusable triangles derived again, 0
  mismatches of either kind. Nine runs of the change at `83ceac45` gave the
  same counts.
- `port/fast3d/` is a strict-tier gallery input: the gallery was regenerated
  with the worktree's executable, both passes verified 108 of 108 cases with
  0 changed image cells, and `verify` passes. `test_ads.sh`,
  `test_wardrobe.sh` (32 and 64 bits) and `test_hand_gallery.py` pass.
- The 64-bit static checks in the `goldeneye` container: `lp64_diagnostics.py
  gate` compiled all 380 files of `build/lp64/gate`, all 423 of `gate-video`
  and all 421 of `gate-mingw` (the MinGW x64 video tree, with its SDL2 root);
  `narrowing --check` (0), `unprototyped --check` (3, all allowed) and
  `lp64_pointer_types.py check` (121, as pinned) pass. The two link-time
  type-check trees (`build/lp64/lto`, `lto-video`) link, which is also the
  64-bit Linux game linking with the new function, and `lp64_lto.py check`
  passes (15 mismatches, all allowed; `portHwLoadWanted` is declared `int`
  in the renderer and `s32` in the game, the same type). `lp64_casts.py
  check` (24, all allowed) and `lp64_overlays.py check --no-defects` (0
  defects) pass on the host.
- `bun scripts/bright-builds-check.ts all` (0 findings),
  `settings_placement.py`, `settings_reset.py`, `test_gl_queries.py`,
  `test_bench.py` and `test_bench_profile.py` pass. The worktree's Windows
  build links (`worktree_build.py`).
- The browser build compiles and links (`web_build.py video`), before and
  after; its figures are under Measured.
- Not run: the macOS and 64-bit Windows games (the MinGW x64 tree was
  compiled, not linked or played); the comparison builds' picture digests
  (`lp64_equiv.py`), which do not read the record; the headless builds,
  which have no renderer and whose stub record stays 0 as before; a play
  session with Hardware pacing.

**Per-frame driver queries:** none added. `portHwLoadWanted` reads a flag
and two environment variables it looks up once.

**Late loads:** none to audit. The change adds no asset, texture, shader,
pass, file read or GL object and does not move when one loads.

**Shared hooks for later merges:** the `GE HW pacing` block of `gfx_sp_tri1`
is inherited. The fork's edits are the `if (s_GeHwLoadFill)` around it, the
four lines that call `ge_hw_lo` and `ge_hw_hi` where upstream calls `fminf`
and `fmaxf`, those two helpers and the flag beside `g_PortHwLoad`, and the
one line in `gfx_run` that sets the flag. `portHwLoadWanted` sits after
`portTickHwPace` in `src/game/frametiming.c`, with its prototype in
`frametiming.h`. An upstream change to the block's arithmetic merges inside
the test. A new reader of `g_PortHwLoadLast`'s fills or triangles must be
named in `portHwLoadWanted`, or it reads zeros; a new member counted per
triangle goes inside the test, one counted per load or command outside it.
The other places that add to `g_PortHwLoad` (the three texture loads, the
command counter, `gfx_run`'s publish) are untouched.

**Sources:** [gfx_pc.cpp](../port/fast3d/gfx_pc.cpp) (`gfx_sp_tri1`, `gfx_run`,
`s_GeHwLoadFill`, `ge_hw_lo`, `ge_hw_hi`), the record's comment in
[gfx_api.h](../port/fast3d/gfx_api.h), `portHwLoadWanted` in
[frametiming.c](../src/game/frametiming.c) and
[frametiming.h](../src/game/frametiming.h), and the comparison's method in
[the benchmark guide](../scripts/port/benchmarks.md#smoke-check-for-a-render-change).

**Input idioms:** no menu, prompt or setting was added.
