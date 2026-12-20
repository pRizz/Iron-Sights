# FORK-062 — Tracer Strength: wider, longer, glowing bullet tracers

**Status:** Implemented on 2026-11-08 and built for Windows; a scripted Dam
capture confirmed the look at 100/200/400%. Awaits the owner's play-test.
Linux and browser builds not run locally.

Inherited behaviour: every bullet tracer (the player's, guards',
multiplayer characters' and autoguns') is one camera-facing strip drawn by
`sub_GAME_7F061E18` in `gunfire.c` with the orange `flareimage3` texture: 6
world units wide (radius 30 at the 0.1 model scale), a streak 20% of the
shot's path (`unk24`, capped at 3000), crossing the whole path in about five
fields. Its width is fixed in the world, so long shots thin to under a pixel,
and short shots that hit the floor ahead show for only one to three frames.

**Gameplay > Iron Sights > Combat Feedback > Tracer Strength**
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

- **Hook.** `sub_GAME_7F061E18` scales `radius` and `dist` after the per-item
  radius, cuts the streak to the part in front of the camera (returning
  without drawing when none is), rewrites the four strip vertices with `portTracerShapeStrip` (the
  native layout times per-end scales, truncated to s16 as natively) and emits
  the glow strip before the core. The Moonraker laser and watch laser return
  no look and keep their beams.
- **Drawing only.** `CapBeamLengthAndDecideIfRendered` and
  `gunAdvanceBeamTimer` are untouched, so tracer timing, its draws from
  `randomGetNext`, hits and demos are unchanged. The lifetime is therefore the
  native one; a visual afterglow that outlives the native timer would be a
  separate addition.
- **Not covered.** Shotguns draw no tracers natively; FORK-063 adds a tracer
  per pellet, on by default.
- **Input.** An ordinary percentage row, so keyboard, mouse, gamepad and touch
  adjust it like any other.

**Sources:** [tracer module](../port/src/port_tracers.c) and its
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
