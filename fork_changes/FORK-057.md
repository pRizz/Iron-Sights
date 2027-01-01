# FORK-057 — Shader prewarm list recorded over the fork's screens

**Status:** Implemented 2026-11-07 on Windows. The list is shared by every
target and ships to the browser too.

The shader prewarm list (`tools/shaders_base.txt`, shipped as
`Data/shaders_base.txt`) is compiled before play, so a colour combiner
program's first use does not stall gameplay. Since FORK-090 the native build
compiles the whole list while a stage (the title at boot included) loads, not
3 ms a frame behind the front end; a stage started straight from the command
line, or before the front end had finished the walk, compiled the rest during
play (one program took 170 ms at Runway's start). The late-load audit lists
any program compiled during play. On mobile web each such stall costs
hundreds of ms. The inherited recorder, `scripts/port/record_shaders.sh`,
drives every solo stage, the front end, a watch open, 2P/4P multiplayer and the
attract demos. That list dates from the 2026-10-18 import, and the recorder
never reached the fork's own screens. Scripted runs also skip preparing the icon
cache, so it never saw icons: that is how the weapon strip's two programs were
missed (FORK-019, added in `403cedd`).

The recorder now also runs:
- **Icons:** the front-end run prepares the icon cache in the foreground
  (`GE_ICON_CACHE_FORCE`), so every later mission shows the strip with icons.
- **Sights:** the ADS audit raises every gun, single and dual, to its sights
  (`GE_ADS_AUDIT`, with the all-guns cheat), covering scopes, crosshairs and
  the strip on each weapon.
- **Debrief:** the hit-map probe aborts into the debrief and its closer look
  (`GE_HITMAP_PROBE=40,zoom`).
- **HD pack:** with `HD_PACK=<zip>`, Dam and Facility run with that pack.

It also copies every DLL beside the executable, now that the build ships
Sentry's. Shader ids do not change with the texture filter (a filter change
recompiles the same list), so one recording covers every filter setting.

**Result:** a full recording with the 2026-11-07 build (`36ded5a` plus this
change) and the GLideN64 HD pack ran all 55 scenarios with exit 0. It compiled
71 distinct programs. Exactly one was missing from the list:
`0000000001080108 10000100`, a fogless world-geometry program with a
horizontally clamped texture, first used in the ADS run (all guns, intro
skipped). It is added (89 to 90 lines). The icons, hit-map debrief, HD pack and
multiplayer runs needed nothing new, and the strip's two programs were
recorded in the Facility run as expected. Not covered: the hidden Iron Sights
font (MSDF programs; players cannot select it), the downloaded Enhanced font,
and non-default display modes such as N64 AA or Classic Mode. A player's own
`Data/shaders.txt` still learns anything beyond the list after its first use.

**Sources:** [recorder](../scripts/port/record_shaders.sh),
[list](../tools/shaders_base.txt), [prewarm](../port/fast3d/gfx_pc.cpp).

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 11) the list has 119
programs, 23 more. Upstream 1.1.0 gives its solid-core translucent pass an
option bit (`SHADER_OPT_GE_XLU_CUT`, bit 27 on the branch, since the fork's
open-font bit has upstream's 31), so the programs that pass uses had no line
and were compiled during play: the late-load audit counted 1 to 12 of them a
mission, up to 6 ms each. Twenty came from that audit's own runs and three
from `record_shaders.sh`, run hidden over every stage, screen and demo. The
audit run again shows no shader compiled during play in any stage. The text
above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 11) that option bit
is read back. Upstream's Core commit gives the fragment shader a discard on
the pass's alpha window, `xlu_cut`, compiled in when the option is set, but
the line of `gfx_cc_get_features` (`port/fast3d/gfx_cc.cpp`) that sets it
comes only with upstream's later Vulkan, HDR and HD Font commit
(`172bc0d3`, UPS-005). Without it the discard was never compiled, and the
pass drew the whole of a cut-out solid: the owner saw black boxes in the
fence near the end of Dam. The branch has upstream's line now, so UPS-005's
merge meets it word for word. Every other `opt_` field of `gfx_cc.h` is set.
Compared in pictures on the 32-bit Windows game with `main`'s: Dam's
railings, tower balcony and chain-link gate were solid black before and are
as `main` draws them after. The Mac game shows the same before and after,
and in Chrome the railings and balcony are clear.

*Cost* (`bench.py run --smoke --hidden`, the commit before and after, three
repeats, hidden, 2026-12-30): no cell moves beyond the runs' range.

| Scenario, preset | Render ms before | after | Average fps before | after |
| --- | --- | --- | --- | --- |
| Cradle, default | 0.82 | 0.79 | 594 | 599 |
| Dam, default | 0.53 | 0.53 | 680 | 671 |
| Temple, four players, default | 0.71 | 0.72 | 462 | 453 |
| Cradle, matched | 0.79 | 0.77 | 787 | 794 |
| Dam, matched | 0.43 | 0.43 | 1179 | 1172 |
| Temple, four players, matched | 0.58 | 0.60 | 1015 | 1014 |

Cradle's and Dam's routes draw the pass (3 of 238 and 3 of 125 draws go
with `GE_XLU_CORE=0`). In Chrome, Render ms is 1.18, 0.77 and 1.05 for
Cradle, Dam and Temple (one or two runs each, a day later) where Tasks 1
to 5 measured 1.21 to 1.24, 0.82 and 1.04. Dam's late-load audit logs the
same 1,545 events before and after.

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 4, 2026-12-30):**
upstream's Rendering commit draws cut-outs straight from the room cache and
brackets a pane with its bullet holes so that they keep their order. The
game from just before that merge and the merged one were pictured from ten
places on a fixed clock: the chain-link gate of Dam's tunnel from four, and
Archives' panes from six, three of them with a burst of KF7 hits on the
pane. All ten are the same to the pixel. In a turning camera, 30 frames each
of the gate and of two shot panes, one pixel of one frame differs. The
mesh is clear between its wires, without black boxes. So on OpenGL here the
two changes alter no picture found; the flicker upstream mends was not seen
in either build.

**On the `upstream-1.1.0` branch (FORK-148, UPS-010, 2027-01-01):** Statue,
an arena since upstream's Multiplayer commit, made three cut-out shaders the
first time they were drawn, a stall of 85 ms about 21 seconds into a hidden
match with the owner's settings (a plain match and King of the Hill alike).
They are `020d020d0108818a 08000013`, `020d020d010c818a 08000013` and
`020d020d010c818a 08000513`, now in `tools/shaders_base.txt`. With the new
list the same two matches log no late shader, and no frame after the load is
over 18 ms.
