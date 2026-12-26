# FORK-062 — Tracer Strength: wider, longer, glowing bullet tracers

**Status:** Implemented on 2026-11-08 and built for Windows; a scripted Dam
capture confirmed the look at 100/200/400%. The texture fix of 2026-12-22
(below) is built for Windows; the owner play-tested it and approved it on
2026-12-23. The renderer fix of 2026-12-26 (below) is built for Windows and
checked by captures; the owner play-tested it and approved it that day. Linux
and browser builds not run locally.

Inherited behaviour: every bullet tracer (the player's, guards',
multiplayer characters' and autoguns') is one camera-facing strip drawn by
`sub_GAME_7F061E18` in `gunfire.c` with the orange `flareimage3` texture: 6
world units wide (radius 30 at the 0.1 model scale), a streak 20% of the
shot's path (`unk24`, capped at 3000), crossing the whole path in about five
fields. Its width is fixed in the world, so long shots thin to under a pixel,
and short shots that hit the floor ahead show for only one to three frames.

**Iron Sights > Combat Feedback > Tracer Strength**
(`[display] tracer_strength`: 100 to 400 percent in steps of 50; default 200),
after Debrief Hit Map in the Options folder and on the watch. 100% draws the
native strip untouched. Above it, with s = percent / 100, `portTracerLookFor`
gives width × s, streak length × (1 + (s − 1) / 2) up to 2 (and never past
the native 3000-unit cap, which keeps vertices in s16 range), a minimum full
width of (s − 1) × 1.5 px of a 1080-line screen (scaled with the current
field of view and per strip end, so distant ends widen and near ends keep
their width), and a glow strip 2.5 times the core's width at vertex alpha
90 × (s − 1), capped at 160. The glow is drawn first with the same texture and
render mode, then the core over it.

**Near the camera (2026-12-11).** Above 100% each end of a tracer also has a
maximum on-screen width, s × 20 px of a 1080-line screen for the core and
2.5 times that for the glow (shotgun pellets' scaled as their width is), and
the part of the streak less than 20 world units in front of the camera (twice
the game's near plane of 10) is not drawn (`portTracerClipToView`,
`portTracerEndScale`, `portTracerGlowWiden`). Both ends are then in front
of the camera, and since a strip's world width and its depth are both linear
along it, its on-screen width lies between its ends' everywhere, so the two
limits hold along the whole tracer. A tracer wholly within those 20 units is
not drawn.

The owner found the tracers on Surface looking distorted and flattened. The
strip is a fixed width in the world and faces the camera, so a part of it
close to the eye covers the screen: the player's own tracer starts at the
muzzle about 20 units out, where at 200% the core was 12 units and the glow
30 units wide (taller than the screen), and a guard's shot that passes beside
or through Bond crossed the near plane and was drawn as a flat orange sheet
with hard edges over up to half the screen. Surface's long, open valleys make
both frequent. The original game does the same at 100%, narrower and without
a glow; at the owner's request (2026-12-11) 100% keeps it, so 100% is still
the original tracer exactly. Mid-range and far tracers are unchanged: at 200%
the core stays under 40 px from about 320 units out.

Checked by `test_tracers.c` (the cut: a shot passing the camera, one from
behind it, one wholly too near; both limits at 200%, none at 100%, the
pellets' limits) and by screenshots of Surface at 200% with Relentless 5x
forced, 1280x720, `GE_SHOT=10` over 3600 frames: before, the frame with
the most tracer orange (sampled at 320x180) had about 4,500 such pixels,
a sheet over half the screen; after, the most was about 830, mostly the
health bar, and no frame showed a sheet. Dam at close range draws normal
lines. A 100% capture still shows the original sheet, as intended.

Cost, against `dd62045d` with `bench.py run --smoke`: two runs shared the
machine with another session's benchmark and disagreed (Cradle at the
default preset -5% and -13% average fps, inside ranges of 22 to 57%; the
other five cases within their ranges). Run alone, Cradle at the default
preset (Tracer Strength 200%) gave 480 and 484 fps, Render 1.20 ms in
both; profiled at 4,000 samples a second, no tracer function appears in
either build and no function differs by more than 0.035 ms a frame. The
change adds two depth tests and a few multiplies per tracer.

**Texture across a narrowed tracer (2026-12-22).** The owner found guards'
tracers no longer smooth and a little distorted. The width limits above make
a strip's two ends different widths in the world: a guard's shot that ends
20 units from the camera is 12 units wide at its far end and under 1 at its
near one. That strip is a trapezoid drawn as two triangles, and a texture is
laid over each triangle on its own, so the tracer's bright middle ran
straight to the edge the triangles share and bent there: a hard diagonal
line along the tracer, with the glow's bend beside the core's. The texture
was also spread evenly along the strip in the world, so on screen most of
its length fell in the short far part and the long near part showed only
its faint tail. The minimum width had made the same shape since 2026-11-08,
but only where a tracer is a pixel or two wide.

A strip whose ends are scaled apart now gets a model matrix for each end
(`portTracerEndMatrices`). An end's matrix has its origin at that end, and
the origin's camera position and the matrix's homogeneous element are
multiplied by the end's weight, 1 / its scale; the end's corners are then
its full, unscaled offsets. Every corner lands at the same place and depth
on screen as before, so the width limits, the cut at 20 units and the depth
test are unchanged, but the renderer weights the texture across the strip
as it would on a strip of one width whose end stood that much farther away
(or nearer, for an end widened to the minimum). The texture is straight
again and spread evenly along the line. The corners also keep their whole
`s16` offsets: a narrowed end's had been as small as four model units,
where truncating to whole units changes the width. A strip with both scales
at 1, which is every mid-range tracer and all of 100%, is built and drawn
exactly as before.

- The weight is held where an element of the matrix would pass 30,000
  (`PORT_TRACER_MATRIX_LIMIT`; the matrix is `s15.16` fixed point), and the
  corners take up the rest, so an end far to the side of the camera keeps
  its place and gives up only some of the correction.
- The glow is drawn under its core's two matrices. That is right because
  its limit is the core's times its width, so it is the same share of the
  core at every depth; `test_tracers.c` fails if a look breaks that.
- The translucent sorter (`gfx_dxlu_vertex_dist`) works out a triangle's
  distance from its clip position, which now holds the weight. A narrowed
  end therefore sorts as if it stood where its width would be natural
  (about 280 units out at a 60 degree field of view) instead of where it
  is. A tracer's near part can so be drawn before translucent glass or
  smoke that is behind it and within that distance, and be tinted by it
  for the few frames it lasts. The captures had no such scene, so this is
  not checked; recorded as a known limit.
- Triangles are unchanged (two a strip, four with the glow), and a matrix
  load does not end a batch (`gfx_sp_matrix`). A strip with an end held to
  a limit takes one more matrix from the frame's pool and loads its
  vertices in four commands instead of two. Not benchmarked: a fixed number
  of triangles through the existing path.

Checked by `test_tracers.c` (the two matrices for a narrowed end, a widened
one and one held at the limit, each corner's place, the untouched case, the
flare-less strip and the glow's share), which passes at 32 and 64 bits in
`test_ads.sh`, and by two hidden Windows captures of the build before and
after: Surface at 200% with Relentless 5x forced, Bond invincible and
standing still, 1280x720, `GE_SEED=1`, `GE_FIXEDTICK=1`, every third of
4,200 frames. The runs matched frame for frame: 1,066 of 1,396 pictures
were identical and 330 differed, of which the seven that differed most
were looked at side by side. Before, a guard's tracer passing the camera
showed the diagonal line and a faint, broken near part; after, each is one
even line from the guard to the edge of the screen, and nothing else in
those pictures changed. A second pair with the RC-P90 fired by the harness showed
the player's own tracer change the same way, from a short streak bright
only at its far end to an even line from the muzzle. Neither log had a
`ge: late load:` line or an error. The pictures were deleted afterwards.
The 64-bit gate, `narrowing --check`, `unprototyped --check` and the
pointer-type check passed over `build/lp64/gate` and `build/lp64/gate-video`
in the x86_64 container, as did `lp64_casts.py check` and
`lp64_overlays.py check --no-defects` on the host.

**Broken-up tracers after a detail-textured surface (2026-12-26).** Guards'
tracers on Surface switched, for seconds at a time, between a clean line and
a wide strip of blotchy orange and white segments; at 100% the strip was flat
orange with its white line on an edge. The fault was in the renderer, not in
the tracer's shape, vertices or texture coordinates, which were right in the
bad frames.

- A room surface with a detail texture sets the RDP's detail mode
  (`G_TD_DETAIL`), and neither `texSelect` nor the tracer draw clears it, so
  a guard's tracer is drawn in that mode whenever such a surface was the last
  to set it. The mode comes and goes with the rooms in view, hence the
  seconds. The player's own tracer, drawn later with the gun, did not have it.
- In detail mode a draw samples tile 1 as well as tile 0: for the tracer, the
  8x16 level of its 16x32 RGBA32 image. `import_texture` (`gfx_pc.cpp`) found
  a level's bytes at 8 a TMEM word. A 32-bit texel lies half in each half of
  TMEM, so a word of its tile's address stands for 16 bytes; at 8, the small
  level was read from the middle of the large one, at half its row length,
  which gives the repeated slanted segments. It now takes 16 for a 32-bit
  tile and 8 for every other size, as before.
- The fault is inherited: the unmodified 1.0.2b breaks a guard's tracer on
  Surface the same way. Upstream's 1.1.0 (`9930e8cc`) hides it by another
  route, clearing the detail mode in `texSelect`
  (`src/game/othermodemicrocode.c`), and keeps the wrong address
  (`port/fast3d/gfx_texture.inl`). There its tracers drew clean unfixed, and
  the address fix changed no picture on 14 levels beyond what two runs of one
  build differ by. A merge of 1.1.0 can take the clearing and keep this fix;
  a tracer then never draws in the detail mode described next.
- The detail mode is left as the game leaves it. With its level read
  correctly such a tracer has a slightly softer white core than one drawn
  without the mode, and the rest is the same; clearing it would change what
  100% draws and the state of the draws that follow.
- Only a 32-bit image with its levels, drawn in detail mode, takes the new
  path: other sizes, and draws outside that mode (which use level 0 and the
  GPU's own levels), read the same bytes as before. The change is one
  comparison when a texture is imported, with no change to triangles, draw
  calls or shaders, so it was not benchmarked.

Checked with hidden Windows captures, before and after, at 1920x1081. Surface
(Relentless 5x forced, Enemy X-Ray and Boxes on, `GE_SEED=1`,
`GE_FIXEDTICK=1`): the bad tracers of frames 795, 861, 945, 987, 1164 and 1176
are clean lines after, at 200%, and those of 861, 945, 987, 1164 and 1176 at
100%. X-Ray, Boxes, Snow Impacts and Tracer Strength each made no difference
to the fault before. A 2,300-frame run without the fixed tick, as in the
report, showed only clean tracers in the frames with the most tracer colour.
Dam, Runway and Streets, 72 pictures each: no pixel differed by more than 1 of
255, which two runs of one build also show. The late-load lines name the same
first-use shaders in both. The pictures were deleted afterwards. No ROM-free
test covers this import path.

- **Hook.** `sub_GAME_7F061E18` scales `radius` and `dist` after the per-item
  radius, cuts the streak to the part in front of the camera (returning
  without drawing when none is), rewrites the four strip vertices with `portTracerShapeStrip` (the
  native layout times per-end scales, truncated to s16 as natively) and emits
  the glow strip before the core. For a strip with an end scaled it rewrites
  the function's matrix, takes a second one, and loads the start's corners
  under the first and the end's under the second (glow in vertex slots 0 to
  3, core in 4 to 7) before returning. The Moonraker laser and watch laser
  return no look and keep their beams.
- **Drawing only.** `CapBeamLengthAndDecideIfRendered` and
  `gunAdvanceBeamTimer` are untouched, so tracer timing, its draws from
  `randomGetNext`, hits and demos are unchanged. The lifetime is therefore the
  native one; a visual afterglow that outlives the native timer would be a
  separate addition.
- **Not covered.** Shotguns draw no tracers natively; FORK-063 adds a tracer
  per pellet, on by default.
- **Input.** An ordinary percentage row, so keyboard, mouse, gamepad and touch
  adjust it like any other.

**Sources:** [texture import](../port/fast3d/gfx_pc.cpp) (the 32-bit level's
address); [tracer module](../port/src/port_tracers.c) and its
[header](../port/include/port_tracers.h); draw hook in [gunfire.c](../src/game/gunfire.c);
option bridge in [joy_port.c](../port/src/joy_port.c), rows in
[port_options.c](../port/src/port_options.c), [front.c](../src/game/front.c) and
[port_watchpages.c](../port/src/port_watchpages.c), [help](../port/src/port_option_help.c),
[ini template](../port/src/video.c), [ini reference](../tools/midas_ini_help.txt) and
[README](../README.md).
**Checks:** [tracer tests](../scripts/port/test_tracers.c), run by
[test_ads.sh](../scripts/port/test_ads.sh), cover the default, clamping and menu
bridge, the 100/200/400% looks and their caps, view depth and field of view,
the minimum-width scale near and far, the native strip layout and per-end
widening, the glow strip, and the laser and 100% exemptions; they pass
(Docker `midas-linux-release`), as do `settings_placement.py` and
`bright-builds-check.ts all`. The Windows build compiles; the regenerated hand
gallery changed 0 image cells. A scripted capture (Dam, PP7, `GE_AUTOFIRE`,
`GE_SHOT=1`, isolated copies in `build_win/tracer-audit-*`) showed the firing
frame's tracer adding about 1.9 times the native brightness at 200% and 2.4
times at 400% in the tracer region (which also holds part of the muzzle
flash), with a visibly wider streak and glow. The capture frames were deleted
afterwards; the logs remain.
