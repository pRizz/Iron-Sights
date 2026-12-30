# FORK-101 — Near Depth: Dam's under-the-truck intro keeps the truck whole

**Status:** implemented on 2026-11-28 at the owner's request, after the owner
reviewed before and after videos of the shot and approved the after. Windows
only was run; the change is in the shared renderer, so the other builds
compile it, but none was run locally.

**Inherited behaviour:** one of Dam's six intro cameras (the first in
`assets/obseg/setup/UsetupdamZ.c`'s `intro` list; `GE_SEED=3` picks it) sits
on the ground under the truck, pitched about 26 degrees up, as the truck
drives over. The world's projection has its near plane at 10 units, and the
renderer draws with `GL_DEPTH_CLAMP` (`gfx_opengl.cpp`), so nothing is
clipped at the near plane: every fragment closer than it clamps to depth 0
and they all tie. Whatever draws later wins, so the rear wheel at the
screen's left edge and the front wheel as it passes over the camera vanish
behind the chassis and the rock, along a line that sweeps across the truck.
Stock 1.0.2b shows the same. The cut along the chassis's lower edge at the
end of the shot is the rock outcrop in front of the truck, which is real
level geometry: a scratch build that moved the near plane changed it at no
setting.

**Now:** for that one shot the renderer compresses depth so surfaces closer
than the near plane keep their order:

- `port/src/port_near_depth.c` (`port/include/port_near_depth.h`) emits
  G_NOOP tag `0x69` at the start of each world view, from one line in
  `bgLevelRender` (`src/game/bg.c`) after its `0x46` marker. Bit 0 is set
  only while the camera is in intro mode on Dam and the chosen intro camera
  (`ptr_random06cam_entry`, its setup index counted through `prev`) is index
  0. It also logs `ge: intro camera N of M (stage S)` once per chosen camera.
- `port/fast3d/gfx_pc.cpp`: while the tag is on, each emitted vertex's clip z
  becomes `s z + (1 - s) w` before the 0..1 remap, in `gfx_sp_tri1` and on
  Room Seams' backing copy (FORK-086, off by default). That is affine in clip
  space, so it interpolates exactly. It leaves `z > w` where it was, so the
  far clip and its discard hold, and maps the near plane to depth `1 - 2s`
  instead of -1, which leaves room in front of it. Per-pixel fog reads
  `z / w`, so its multiplier and offset become `mul / s` and
  `ofs - mul (1 - s) / s`, which gives the same fog. The tag is cleared at
  each frame start and after the world's deferred translucent draw
  (`G_DXLU_WORLDEND_EXT`), so the gun, hands and HUD keep their depth.
- While it is on, the room cache (`room_cache` 1 or 2) neither replays nor
  captures a list: its retained draws compute their own depth, which would
  not be compressed, and a capture must not record compressed corners. Every
  list of that shot runs on the interpreter.
- `GE_NEAR_DEPTH=<s>` sets the compression, from 0.05 to 1 (default 0.2); 1
  turns it off. It is listed in `port_console_env.h`; there is no menu
  setting, since it changes one cutscene.

Every other intro camera, cutscene, stage and frame draws as before. Any
other shot from inside the near plane keeps the inherited ties; widening the
gate is a one-line change in `port_near_depth.c`, once a shot is found that
needs it.

**Validation:** captures of the intro with `GE_SEED=3`, `GE_FIXEDTICK=1` and
`GE_SHOT=1` at 1280x720 with the owner's `midas.ini`, before
(`GE_NEAR_DEPTH=1`) and after (default), from one executable. Frames 11 to
263, before the truck arrives, are identical pixel for pixel, so the fog
adjustment changes nothing. From 264 to about 550 the wheels draw whole
(frames 310 and 440 to 464 show it best). After 560 the two differ only by
noise, a mean difference of 0.077 at most. The same shot with `room_cache=2`
against `room_cache=0` (both after) differs by a mean of 0.098 at most, with
0.1 percent of pixels off by more than 24. The videos and frames are
ROM-derived and stayed local.

**Render performance:** the change adds a tag to every world view, one
untaken branch per emitted vertex and a flag on the room cache's lookup.
`bench.py run --smoke` on 2026-11-28 (the same laptop as FORK-100, visible
window, no game running) compared `stock.py` builds of `c2070ac7` (before)
and of this change (after). Default preset: Cradle 567 → 549 fps (render
1.22 → 1.29 ms), Dam 904 → 894 fps (0.63 → 0.66 ms), four-player Temple
654 → 641 fps (1.18 → 1.21 ms). Matched preset: Cradle 803 → 797 fps
(1.09 → 1.11 ms), Dam 1281 → 1274 fps (0.59 → 0.60 ms), Temple 871 → 862
fps (1.11 → 1.12 ms). Run-to-run ranges were 1 to 8%. The after build ran
second in every pair, so default Cradle, the largest gap, was run again with
the order swapped: after 565 fps, before 555 fps (render 1.25 against 1.22
ms, range 4% each). The gap follows the order, not the build. One profiled
run of each (matched Cradle, `GE_PROFILE`, `bench_profile.py`): every
inclusive difference is within ±0.04 ms, mostly lower in the after run;
`gfx_sp_tri1` went from 0.752 to 0.737 ms a frame, and `portNearDepthTag`
does not appear. The browser runner was not run (no local browser build).

`gfx_pc.cpp` is a strict hand-gallery input: the gallery was regenerated
with this build, with no changed image cells (the tag is never on in the
gallery's scenes). The LP64 comparison runs were not repeated. The digest
hashes renderer calls, not the G_NOOP tag, and the tag is on only in a Dam
intro on camera 0, which both widths change alike. No Dam line in
`lp64_equiv_expected.txt` carries a hash pin.

`late_load_audit.py` was not run: the change loads nothing and adds no
texture, shader, pass, file read or GL object.

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 2, 2026-12-30):**
upstream took the `#ifndef TARGET_N64` guard from around its new-view marker
in `bgLevelRender`, and `portNearDepthTag`'s call after it went outside with
it. Every build of the fork compiled the guarded lines already.

**VSync's help on the branch (UPS-005 Task 4, 2026-12-30):** the row has
upstream's four choices, and its help says what they do on each platform.
Measured on the laptop's 300 Hz screen, hidden, Max FPS off: Off 375 frames
a second, On 296, Adaptive 294, VRR 297, and VRR with Max FPS 60 does not
wait. While HDR Output presents (`GE_HDR_FORCE=1`): 392, 296 and 296, so
Adaptive is On there, as DXGI's present has the one wait. SDL 3.4.18 has no
Adaptive in the browser and the game falls back to On; on a Mac it has its
own; on X11 it needs the driver's `GLX_EXT_swap_control_tear`. Read in
SDL's source, not timed there. **Fixed:** VRR was chosen before the game
asked for the screen's rate, so a game started with VRR waited as with On
until a setting changed (`videoSwapInterval` in `port/src/video.c`).
