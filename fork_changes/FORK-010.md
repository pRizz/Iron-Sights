# FORK-010 — Smooth aiming reticles and cursors

**Status:** Implemented.

**Gameplay > Iron Sights > HUD Additions > Always Crosshair Size** adjusts the
always-on target from 10%
to 200% in five-point steps; 100% preserves the existing default. The watch's
Iron Sights page exposes the same explicit label, clarifying that other sights are unaffected;
both menus leave room for the longer label beside the slider and percentage.
A live vector preview sits beside each slider,
using the current crosshair colour and HUD Scale. Mouse dragging, wheel, keys
and controller editing share the same grid; endpoints clamp rather than wrap.
`[display] always_crosshair_size` persists through the existing options/INI and
browser save-backup paths. Missing keys retain 100%; out-of-range values clamp.
It affects solo and multiplayer always-on targets, preserving their visibility,
colour, fractional aim position, wide-aim mapping and HUD Scale. The red aiming
reticle, sniper optic and menu/watch cursors retain their original sizing.
The focused [size/slider helper](../port/src/port_crosshair.c) and
[interface](../port/include/port_crosshair.h) own policy and presentation, with small
hooks in the existing HUD setting bridge, sight path and two menu drawers.
The [sight audit](../scripts/port/audit_sights.ps1) covers HUD-menu/watch previews,
size and HUD Scale alongside existing gameplay modes. It disables watch static
for stable glyph review and removes temporary executables even after startup
failures. The [private browser audit](../web/tools/crosshair-size-audit.mjs) uses
the matching local linker map to observe the virtual cursor without writing
native state, and drives real browser input rather than assuming an OS warp.
It now targets the slider directly through the centred 4:3 menu band and asserts
cursor agreement; the former iterative offset compensation is removed as part
of the browser menu-pointer correction in FORK-024.
Windows, Linux i386 and optimized Wasm builds pass. Native ADS/HUD/Start/upstream
regressions cover defaults, INI loading/saving, range clamps, pointer bounds,
preview parity and composition with HUD Scale/wide aim; other sight sizes remain
unchanged. Native captures review the 10% minimum, 100% default, 200% maximum,
custom cyan and High HUD Scale in both menus and gameplay. Type checking, 152
browser unit tests, public allowlist/digest and standards checks pass. The final
two-pass gallery reproduces all 107 PNGs byte-for-byte. Diagnostics stay private
under `build/crosshair-size` and `build_win/sight-audit-*`.
Edge's real-ROM audit passes actual pointer drags through 100%/200%/10%, preview
captures, export of the selected INI value in the existing backup format, and
remembered-ROM reload with 10% restored. Synthetic frontend key presses were not
reliably observed in headless acceptance; native value-step regressions cover
the shared grid, without claiming a physical keyboard/controller UI test.

Replaced the PC red target's pixel/sprite construction with thin, smoothed
lines and a circle (the ring target's are heavier since 2026-12-20, below).
The same renderer supports sniper and always-on crosshairs,
menu/watch target cursors, hit markers and damage arcs. Preserved custom
crosshair colors, fractional aim positions, off-center/wide aiming and
split-screen positioning. The N64 sight path remains separate.

**Sources:** [overlay commands](../port/fast3d/gbiex_compat.h),
[PC renderer](../port/fast3d/gfx_pc.cpp), [sights](../port/src/port_sight.c),
[menu/watch cursor wrapper](../src/game/bondwalk2.c), [shared HUD API](../port/include/port_hud.h).
The 1.0.2b integration moves sight policy into `port_sight.c` behind the existing
game hook and supports upstream HUD Scale around the same aim point. It replaces
upstream's new sprite/texel sight implementation with this fork's vector path;
no ROM-derived texel table is added to the browser artifact.
**Checks:** Sight captures with multisampling off, custom colors, off-center
aiming, menu cursors and split-screen layouts.

**Cost (2026-11-30):** the shared renderer (`gfx_ge_vector_overlay`) draws
each shape as feathered triangles through the generic triangle path, so a
shape's price follows its triangle count. FORK-111 lists every caller with
its count and has the profile; it changed the triangle path, not this
renderer.

**The ring's weight and its arms' ends (2026-12-20).** The red reticle (the
ring target: the aiming reticle in play, and the frontend and watch cursors,
which are the same shape) had the stroke every other overlay shape has, 0.30
of a native pixel, with a floor of one raster pixel. On a 4K screen that was
a line of 2 to 3 pixels in the menus, whose picture is 330 lines, while
Classic Mode's 330-line picture stood at the floor and showed a line 13 to
14 screen pixels wide once stretched (the pixel, its soft edge on each side,
and the stretch's blur). From 4K captures of 0.30, 0.50, 0.67, 1.00, 1.50
and 2.00 beside Classic Mode the owner chose 1.00 at first and then, with
the weight a setting, 0.67 as the default: 5 pixels in the menus at 4K
where 1.00 is 7 to 8, and about 6 in play. A picture of 330 lines or fewer
is unchanged in weight, since the floor still decides it. The dashed cross,
the hit marker, the sprint chevrons and the damage arc keep their weights:
`half_width` in `gfx_ge_vector_overlay` picks the weight by shape. The cross
(shape 1) has its own setting, below.

**Gameplay > Iron Sights > HUD Additions > Visual Reticle Weight** (owner
request, 2026-12-20) makes that weight a setting, in the six steps of the
captures: Fine (0.30, the weight before), Light (0.50), Medium (0.67, the
default), Bold (1.00), Heavy (1.50) and Extra Heavy (2.00). The steps are
named, not percentages, so that none can be read two ways. `[display]
reticle_weight` holds the step in hundredths of a native pixel (30, 50, 67,
100, 150, 200); a missing key is 67 and any other value takes the nearest
step. The watch labels the row Reticle Weight.

**Gameplay > Iron Sights > HUD Additions > Always Crosshair Weight** (owner
request, 2026-12-20) gives the small cross of Always Crosshair and ADS
Crosshair the same six steps, after Always Crosshair Size in both menus (the
watch labels it Crosshair Weight). Its default is Medium (0.67), the owner's
pick from captures of the six steps in Dam at 3840x2160 and 1920x1080: a
line of about 6 pixels at 4K and 4 at 1080p, soft edges included, where Fine
gave 4 and 2 and Bold and above began to cover the target. Fine is the
0.30 the cross always had: a capture at `always_crosshair_weight=30` and
one from before the setting are the same picture, pixel for pixel. The cross
has no end styles. The stroke is still multiplied by Always
Crosshair Size, and the size row's preview draws at the chosen weight. The
dashed Arc Impact Crosshair does not follow it. `[display]
always_crosshair_weight` holds the step as `reticle_weight` does.

**Gameplay > Iron Sights > HUD Additions > Visual Reticle Inner Ends** and
**Visual Reticle Outer Ends** (owner request, 2026-12-20) choose how each of
the ring's four arms ends by the centre gap and outside the circle: Flat,
Round or Pointed. The defaults are Pointed inner ends and Flat outer ends,
the owner's pick from captures: the heavier stroke made the centre gap
blunt, and four points converging there give the aim point back while the
outline stays as it was. `[display] reticle_inner_ends` and
`reticle_outer_ends` hold 0 (flat), 1 (round) or 2 (pointed); a missing key
is the default and so is a value outside 0 to 2. Both menus have the rows,
after Arc Impact Crosshair; the watch labels them Reticle Inner Ends and
Reticle Outer Ends, since the longer name ran into its value there. They
step through three values as any other row does, so every input changes
them, and the cursor on the page is the reticle, so a change shows at once.
Reset This Page and Reset Settings restore them
(`port/src/port_settings_reset.c`).

`portHudReticle` puts the settings in the ring command's two floats that
the cross leaves at zero: the inner style plus three times the outer one,
then the weight in native pixels ([port_hud.c](../port/src/port_hud.c),
state in [port_crosshair.c](../port/src/port_crosshair.c)), so the render
thread reads them from the display list and nothing is shared between
threads. The cross's command carries its weight in the second float and no
ends. A command with no weight draws the ring at 1.00 and the cross at 0.30.
The
`arm` lambda in `gfx_ge_vector_overlay`
([gfx_pc.cpp](../port/fast3d/gfx_pc.cpp)) draws one arm: three feathered
bands along it, then each end. A flat end is the feathered edge the shared
`line` draws, so Flat and Flat is the geometry from before the change. A
round end is a half disc of 4 to 12 segments (one for every 2 raster pixels
of its edge) and a point tapers over three stroke widths; both lie inside
the arm's length, so no style reaches further out or nearer the centre than
a flat end. At 1920x1080, size 1 and Medium or Bold the ring is 476 triangles with
the defaults, 480 with flat ends as before, 472 with both ends pointed and
528 with both ends round. The weight changes the count only through a round
end's segments: 624 at Extra Heavy with both ends round.

**The default red (2026-12-20).** While Crosshair Color is not set, the
reticle, the cursors and the crosshairs are drawn in `FF0000`
(`PORT_HUD_RETICLE_RED` in [port_hud.h](../port/include/port_hud.h)), the
red of the original cursor image. They had been `FF3A32` since the sprite
was replaced, which read lighter and nearer orange than the menus' red text
(`A00000`), as the owner noticed. Hidden 1920x1080 captures of the frontend
cursor over the folder's paper, most-red pixels: stock 1.0.2b's sprite
`#f71c17`, the fork before `#f94d41`, the fork now `#f91b15`; in Classic
Mode `#d43026`, `#e74a3d` and `#e41a13`, the drawn line staying brighter
than the filtered sprite.

The sprite itself, decoded from the ROM through stock 1.0.2b's
`GE_TEXDUMP_ALL` (32 by 32, 32-bit, drawn flipped top to bottom), is pure
red in hue with a white part added in places: every texel is (p + w, w, w).
Each line is two texels wide, one bright and one dark. The horizontal
lines' top row is `FF0000` with a highlight that grows to `FF7676` at the
right end, and their bottom row is `B60000`; the vertical lines' right
column is `FF0000` and their left column `CB0000`; the circle has
highlights on its upper right and lower left. The image's opaque texels
average `E71414`. `FF0000` is therefore its bright edge, not its average,
and the fork's flat line reproduces none of the shading. The original also
draws the sight in play at alpha 110 of 255 where the menu cursor has 220;
the fork draws both at 220 (`port/src/port_sight.c`). A set Crosshair Color
is unaffected.

Not changed: where an arm crosses the circle the two translucent strokes
overlap and draw darker, which the heavier stroke makes easier to see. The
Always Crosshair Size preview draws the cross, not the ring.

**Checks:** `test_hud.sh` at 32 and 64 bits covers the three keys' defaults,
that one row leaves the others alone, an unnameable end style falling back
to the default, a weight between two steps taking the nearer, and the ring
command's words (shape 2 carrying the styles and the weight, the cross
carrying its own weight, whole words at 64 bits) and the crosshair weight's
default and independence from the ring's; `test_upstream_merge.sh` checks
the default red the sight draws; `test_ads.sh` and
`test_upstream_merge.sh` pass. `settings_placement.py` and
`settings_reset.py` pass. Hidden 4K captures of the frontend cursor in all
nine combinations, of the in-game reticle at 1920x1080 and 3840x2160, of
both menus' rows and of Classic Mode were reviewed; a 4K picture on this
1920x1080 desktop needed a local switch that was not kept, since the game
fits an oversize window to the display. The six weight steps set from
`midas.ini`, and 140 read as Heavy, were captured at 1920x1080. The
always-on crosshair in Dam was captured at the six weights at 3840x2160 and
1920x1080.

**Cost (2026-12-20, hidden runs, 1920x1080, this laptop).** The smoke
benchmark of the commit before (`stock.py --ref HEAD`) against the change
with its four settings, three repeats, Render ms before and after: default
preset, Cradle 0.83 and 0.82, Dam 0.51 and 0.50, four-player Temple 0.70
and 0.71; matched preset, 0.81 and 0.79, 0.44 and 0.44, 0.65 and 0.66.
Average frame rates moved by 1% or less against run-to-run ranges of 0 to
6%, and draw calls are unchanged (245, 122, 187). One profiled Dam run of
each: every function among the largest differences is lower after, by at
most 0.03 ms a frame inclusive in the system libraries, which is one run's
noise, and `gfx_ge_vector_overlay` is not among them. These routes aim down
the sights with Always Crosshair off, so they draw neither the ring nor the
cross; they show that the rest of the frame is untouched. The ring's own
price was not timed: its triangle count is given above, and at FORK-111's
measured 155 ns a triangle that is 4 triangles fewer than before with the
defaults and 144 more, about 0.02 ms a frame, at Extra Heavy with both ends
round. The cross's weight changes the width of its strokes, not their
count. The browser runner's Render ms was not checked: the owner chose to skip it
for this change (2026-12-20), since its routes draw neither mark either.
