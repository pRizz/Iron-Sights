# FORK-146 — Frame command buffer sized for extra guards, and never overrun

**Status:** Implemented 2026-12-26. Fixes a crash on the render thread
(`gfx_run_dl`) that players met with many guards in view.

**Inherited behaviour:** every frame's drawing commands go into one half of a
buffer whose size comes from the stage's `-mgfx` token
(`dynInitMemory`, `src/game/dyn.c`; doubled on PC). Every drawing function
appends to it and nothing checks its end. The sizes suit the original's
guards: 122,880 bytes a half on Streets, 143,360 on Archives, Facility,
Control and Surface.

**The fault.** Reinforcements (FORK-081) puts many more guards in view and
Enemy X-Ray (FORK-110) draws each twice more. Only Visual Dead Bodies Kept
(FORK-114) had added room, for its own bodies, so its Original level had the
least. With `reinforcements=5`, `enemy_xray=1` and `dead_bodies_kept=0`
Archives wrote 171,832 of 143,360 bytes, and at `reinforcements=5` with
Enemy Boxes too Streets wrote 149,760 of 122,880. The second half's excess
goes into the first half of the vertex pool, which the game thread fills for
the next frame while the render thread still reads the commands, so vertices
are run as commands. A 64-bit build stopped with a named error instead
(`portLp64PoolFatal`).

- In Sentry this is the group `gfx_run_dl`: 15 reports from 11 players by
  2026-12-26, all 32-bit Windows. In five of the six addresses read, the bad
  address is a level's ROM offset plus an exact grey vertex colour. The
  reports do not say which settings were on, so that each has this cause is
  inferred from that match and the runs below, not shown for each report.
- Reproduced on the build before the change with `render_thread=1`: two
  Archives runs (with and without Enemy Boxes) ended in `Unknown GBI opcode
  0x99` and `0x98` within 30 seconds; the same runs that stayed inside the
  buffer (Control, and Archives without Enemy X-Ray) did not.

**Now:**

- **A least size.** Each half holds at least 65,536 commands
  (`PORT_DYN_GFX_MIN_COMMANDS`, 512 KB at 32 bits, 1 MB at 64), plus the
  room for kept bodies as before. This costs at most 0.8 MB of the 64 MB
  stage memory at 32 bits.
- **A stop before the end.** `chrpropRender` draws a character, object or
  effect only while `portDynPropFits` says both frame pools still have room
  for the rest of the frame: 16,384 commands and 64 KB of vertices in the
  opaque pass, 4,096 and 16 KB in the translucent one, which is let run
  longer because it turns the matrices of what the opaque pass drew into the
  renderer's form. What does not fit is missing from that frame. Enemy X-Ray
  stopped at 1,024 commands, too few for what is drawn after it; it now uses
  the opaque pass's figure.
- **A named overrun.** Should the end still be passed, a 32-bit build writes
  `ge: graphics buffer overrun by N bytes` to its log once.
- The vertex pool's own guard (`portDynAllocate`, which stops the game) is
  unchanged; the check above keeps a crowd from reaching it.

No setting. A character's model list whose translucent pass is left out is
freed by its next tick (`chr.c`), as for one that leaves the view.

**Sources:** [port_dyn.c](../port/src/port_dyn.c),
[port_dyn.h](../port/include/port_dyn.h),
[port_wallhack_xray.c](../port/src/port_wallhack_xray.c); hooks in
`src/game/dyn.c` and `src/game/chrprop.c`.

**Cost:** two pointer comparisons for each character or object drawn, and no
triangle or draw call added, so it was not benchmarked.

**Validation (2026-12-26, hidden runs):**

- After the change the two Archives runs, Streets and Control with the same
  settings, Facility at the defaults and four-player Facility each finished
  2,700 frames with the render thread on and no overrun. The largest use was
  229,504 of 524,288 bytes (Archives; the figures above are lower because the
  old runs ended early or drew less).
- The stop itself, with the least size cut to 24,576 commands for the test and
  the same settings: Archives, Streets and Control finished 2,700 frames with
  no overrun. Archives used at most 115,480 bytes and Streets 129,464, where
  the full size had used 229,504 and 196,280, so figures were left out; the
  rooms, gun and HUD drew whole in the captures.
- `test_dyn.sh` covers the least size and both passes' limits at 32 and 64
  bits.
