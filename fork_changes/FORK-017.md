# FORK-017 — Mission wardrobe on native arms and unarmed icons

**Status:** Implemented.

Inherited pistol/chop forearms were uniformly bare, with empty wardrobe switches.
The native first-person karate-chop and all seven pistol variants now use the
pause-watch model's authored forearm geometry, materials and UV mapping. This
supersedes the initial implementation that clipped the native bare forearm at
estimated sleeve percentages and projected jacket textures onto it. The shared
watch cuff selector supplies actual blue/formal, boiler, rolled jungle, snow
and tuxedo clothing. Wrist width, depth and center now fit the original native
mesh's wrist ring independently of arm length, with the watch/palm axes mapped
to the native hand's actual width and back-of-hand directions. The shared
watch hand/forearm opening supplies source bounds; the native arm supplies target bounds.
A short fit across the tilted wrist seam joins the retained native hand. Wrist
bounds and seam membership now come from vertices shared by the authored hand
and forearm, rather than an approximate proximal-X band.
The native hand and watch forearm have different polygon outlines at the seam.
The forearm boundary now uses actual native wrist vertices, including their
authored tilt. Edge triangles split at the remaining native corners, retaining
the forearm's skin materials and interpolating its UVs/colors. Both meshes thus
share exactly the same outline without a separate patch, enlarged wrist or
changes to the hand. Split draws restore the original vertex-cache bindings;
allocations account for the added commands/vertices. This closes background
wedges through the chop animation and applies to both hands and all six wardrobe
icons. Pistol nodes contain palm surfaces as well as the forearm: replacing the
whole node previously removed those palm triangles, producing see-through hand
patches. The current implementation detects the long wrist-to-elbow strip from
the native mesh's separated longitudinal rings, preserves every distal triangle
with its original positions/materials/UVs/vertex shade, and replaces only the proximal
arm triangles. Their actual shared wrist boundary supplies the fit and stitch,
including its nonplanar tilt; there is no assumed pistol wrist plane at Z=0.
The same closed PP7 hand is reused by the rifle grip renderer (FORK-004), with
the source weapon and reload-bone geometry excluded. Generated rifle grip hands and
split wrist triangles also produce complete geometry-only ADS fade depth lists.
The shared renderer also closes the nearest substantial open clothing
rim with a fan using its existing boundary positions, UVs, colors and material.
This fills the annular opening around the wrist inside the cuff, which the
inherited watch pose normally hides but chopping and ADS angles can expose.
The cached topology selects clothing rather than skin or the elbow; generated
faces use frame-owned vertices and also enter the geometry-only ADS depth pass.
It applies across native arms, ADS arms and wardrobe icons without extending
clothing along the hand. Elbow bounds and native centerline are measured too;
cached cross-sections of
the ROM triangle mesh normalize cuff/sleeve flare to the native arm, with a small
clothing allowance. First-person arms extend only their proximal end behind
the camera, keeping elbow caps out of view while preserving wrist/cuff/watch
spacing; static HUD exports keep their complete visible forearm. This replaces
uniform length-based scaling, which
made the chopping wrist especially shallow, and supersedes the subsequent
arm-body-only thickening. The watch strap fits the corrected wrist, with its
case/face/clock kept proportional in their plane. The native palm-width and
back-of-hand axes also align with the retained hand, preventing the watch from
being mounted on the wrong side of the wrist. Native distal hand/finger
meshes, bone matrices, grip positions, chop/reload/raise animations and sights
remain intact. Both hands
are supported, including dual pistols; left-hand draws also carry the watch's
actual body, strap, face and hands. No new setting is required.

Native pistol hands now have a separate protected render path: a frame-owned
copy of the original display list suppresses only proximal forearm triangles
with degenerate TRI1/TRI4 slots, preserving every retained index and every
non-triangle command. It references the unchanged original vertex buffer, so
positions, UVs and RGBA cannot be enlarged, remapped or recolored by the generated
arm renderer. The hand draws last through the original model type/culling/fog/
environment/material setup in `model.c`, with native mip LOD restored. Its
dynamic filtered list bypasses the retained GPU part cache. This supersedes the
shared copied-hand renderer and wrist brightness lift, which preserved shape
data but changed the stock palm's shading and made it appear chunky.
The added pistol wrist now uses UVs and vertex shade sampled from the native
forearm's same-material triangles, retaining its fitted geometry. This replaces
the watch wrist's separate skin mapping and uniform brightness adjustments.
The added arm also uses the native two-cycle material and authored mip/texture
commands, matching the stock hand's sampling and shading. Clothing and watch
mapping stay authored; only exclusively skin-owned vertices can be remapped.
Geometry and fade alpha are unchanged. The retained stock hand is never
recolored or remapped to hide the seam. The arm fits its measured wrist.
Surface-mapping regressions check native barycentric UV/RGB sampling, scene-light
scaling, unknown-material fallback, and preservation of geometry/alpha. Mixed
material fixtures cover skin ownership, sleeve/watch UV preservation, shared
vertices and matching color/depth topology. Native-material fixtures also
require the source mip LOD and texture commands rather than a single-tile
override. The stock hand remains on its original renderer with immutable data.
The skin-mapping correction passed wardrobe/ADS regressions and Windows/Linux
builds. Windows review covered all 20 guns on Runway and Surface/Snow (220
transition captures each), all seven dual pistols, and PP7 samples in the other
four outfits. The wrist color seam is removed while retaining the sleeve depth
fix and existing forearm proportions. No new setting is required.
Native pistols now share the near weapon depth layer between the retained hand,
gun and added sleeve/watch, including hip fire, ADS transitions and dual wield.
The sleeve writes depth and the native hand compares against it; skin drawn
later can no longer cover a cuff that is physically in front. This supersedes
the previous painter ordering for these seven pistols. The layer retains the
selected gun pass's XY projection (the scene projection by default) and restores
scene projection/depth state after each draw. FORK-026 carries upstream's optional
Weapon FOV through this layer so hands, sleeves and gun stay aligned.
Stock hand data and material colors remain untouched. Rifle grip shaping and
native chopping/icon rendering retain their existing paths.
The actual-model regression requires arm depth writes, native hand depth
comparisons and the geometry depth-enable bit while retaining the native
two-cycle material setup. The occlusion fix passed wardrobe/ADS regressions
and Windows/Linux builds. Windows audits covered all 20 guns on Runway (219
sampled transitions) and Surface/Snow (220), all seven dual pistols, and PP7
transitions in the other four outfits. Before/after review confirmed that skin
strips no longer overpaint the sleeve; stock hand vertices, UVs and colors are
unchanged. The guide and repository rule now protect cuff occlusion alongside
the stock hand data contract.
Fix for [issue 5](https://github.com/pRizz/Iron-Sights/issues/5): ending this
layer used to clear the `G_ZBUFFER` geometry mode. Upstream's `lvlRender`
enables it only once per frame (`dlZBufferGeometry`) before the player loop, so
in split screen every view drawn after a player holding one of these pistols
(or aiming a long gun with added ADS hands, which shares the layer) rendered
without depth testing and its rooms flickered as draw order changed.
Single player hid it because the next frame re-enabled the mode. The layer now
ends in `portAdsEndHandLayer` ([ads_hands.c](../port/src/ads_hands.c)), which only
reloads the scene projection; `gunfire.c` calls it instead of its inline
clear/reload. `test_hand_layer.c` (run by `test_ads.sh`) requires that the end
of the layer emits just the projection load. A display-list trace of a
2-player Temple frame showed the
clear and player 2's 382 triangles drawn without depth testing. In isolated
2-player Temple runs, player 2's view changed on about half of 250-390 sampled
frames with the PP7 or DD44 before the fix and on none after it with the PP7,
DD44 or Cougar Magnum; the AK47 control showed none either way.

A scoped model hook runs only around first-person pistol/chop draws and offline
unarmed exports. It validates the proximal forearm's vertex/matrix references,
retargets the authored watch forearm into its original bone space and emits a
frame-owned copy. Unrecognized nodes retain their native draw. World/NPC/watch
models retain their normal render path. The six wardrobe-specific unarmed HUD
images render this same treatment; cache generator version 6 refreshes their
shared wrist fit and directly stitched chopping seam. Version 5 refreshed their
exposed-skin tone to match the retained hand. Version 4 invalidated the
thin-wrist proportions. Version 2 introduced authored forearms, and version 3
expanded their bodies; the measured-joint fit supersedes that profile
(FORK-019). Source ROM assets stay immutable and
are never committed. Wardrobe selection follows player changes and restores.

Generated arm commands, vertices and transition depth lists now receive a
native auxiliary frame-buffer floor of 256 KiB per player per half, retaining
larger inherited stage budgets. The inherited PC doubling alone allowed Aztec's
AR33 transition to use 93,504 bytes in an 81,920-byte half and overwrite the
following smoke/fire texture pool. GPU texture caching could hide that damage
until a quickload cleared the cache (FORK-014). All four dynamic allocation
entry points now reject exhausted/invalid requests before advancing or writing
outside the active half. Native hand geometry, materials and arm fits are
unchanged; N64 keeps its inherited allocator. The shared non-N64 path also
protects browser frame data, without claiming to resolve issue #3's flicker.
The focused [capacity/allocator module](../port/src/port_dyn.c) and
[API](../port/include/port_dyn.h) attach through small hooks in
[dyn.c](../src/game/dyn.c). The [ROM-free regression](../scripts/port/test_dyn.sh)
links the real allocator and covers per-player capacity, larger budgets,
alignment, vertices/matrices/lights, exact exhaustion, negative/overflowing
requests, swapping halves and untouched texture sentinels. Existing ADS test
runs invoke this allocator regression, including existing release CI. It and
wardrobe, ADS, HUD and suspend regressions passed. Both Aztec stress runs reached
the formerly overflowing 93,504-byte usage within the new 262,144-byte budget,
preserved effect bytes and rendered normal smoke after repeated quickloads.
The same camera passed all 21 supported gun captures and 231 raise/lower
transition captures, with peak auxiliary usage of 114,624/262,144 bytes and no
pool-overflow reports. Windows/Linux video and optimized Wasm builds passed.
The review gallery regenerated 72 views and 35 icons, checked repeated samples
and an independent second pass, and reported zero changed image cells.

**Chop forearm shading** (2026-12-20, owner's report: during a karate chop
the colours of the hand and the forearm sometimes did not match). The
first-person chop's generated forearm now takes the pistols' skin and
material: `portWardrobeRenderNode`
([native arms](../port/src/port_native_arms.c)) separates `preserve` (a
pistol node also holds the palm, kept as the stock list) from `native` (the
arm takes the native skin and the room's shading), which the first-person
chop now has too. The chop's hand is a node of its own and its forearm node
is all forearm (72 triangles, model type 3), so the arm still replaces the
whole node; every one of its triangles is a skin source for the UV/RGB
sampling (the source limit rose from 64 to 128 triangles,
`PA_SKIN_TRIANGLES`; pistols have 16), and the arm draws with the hand's
type-3 setup at light 1, restoring the native mip LOD after it as the
pistols do. Before, the chop arm drew 1-cycle without fog, at
`0.55 + 0.45 x` the mean of `tileColor`'s RGB, with the warm skin lift.
`tileColor` RGB is the floor tile's tint (its chroma, halved;
`set_color_shading_from_tile`), not its brightness, and the room's
darkness is its alpha, which the native hand takes through
`G_RM_FOG_PRIM_A`; so the wrist kept one shade, about 55%, while the hand
darkened and tinted with the room, matching only at one middling
brightness. Measured on HUD-audit chop captures (`audit_hud.ps1 -Chop`,
Tone Mapping and Baked Lighting off), hand against wrist skin: Bunker 1
(62,39,37) against (83,71,57), the wrist pale and untinted beside the red
hand; Dam (71,56,41) against (78,67,53); Jungle (70,56,40) against
(78,67,53). After the change the Bunker 1 wrist takes the hand's red tint
with no visible step, Jungle's rolled forearm continues the hand's tone,
and on Surface the wrist's upper band matches the stock fist forearm's own
values at the same pixels (85,72,55; the stock forearm brightens smoothly
from the hand's 78). Two things remain there, both beside the snow cuff: a
step of about 10% at the seam, and a darker band of sampled skin just above
the cuff (55,43,31), which was there before the change too (57,45,34). The
offline unarmed icons keep their tile-scaled 1-cycle lighting and warm
lift, so the icon cache is unchanged. `GE_ARM_AUDIT`'s `native-skin` line
now also gives the node's triangles, the skin sources and the model type,
and covers the chop. `test_wardrobe.c` checks that the first-person chop
draws fogged at light 1 in a dark room and the icon draws 1-cycle at the
tile-scaled light. Wardrobe and ADS regressions pass at 32 and 64 bits; a
Surface chop with `GE_GRIP_MEMO_CHECK=1` logged no memo mismatch, and the
chop captures logged no new late load (the old 1-cycle chop shader no
longer compiles there). The pose's skin count now precedes
its triangles, and the pistol arm's memo compares the fit only up to the
triangles in use, not the whole record (`port_native_arm_memo.inl`).
Benchmark (`bench.py run --smoke --hidden`, before = the parent commit built
with `stock.py`, three repeats; hidden runs): average fps before/after,
default preset Cradle 328/326, Dam 348/345, four-player Temple 291/292;
matched preset Cradle 400/399, Dam 466/471, Temple 413/410, all within the
runs' own range. One figure is beyond it: four-player Temple's game thread,
0.50 to 0.54 ms in the matched preset over six repeats (0.70 to 0.73 in the
default preset, within its range). Its players are unarmed, and the
profile puts the difference in `portWardrobeRenderNode`: `armCopyPart`
with its skin-owner pass, `paMemoSurface` and `paSurfaceApply`, the same
per-vertex skin work every pistol arm already does, about 0.01 ms a frame
for each chop arm on screen. That is this fix's price; no setting turns the
wardrobe arms off. With the whole record compared, the profile also showed
`memoSame` at +0.009 ms; with the shorter compare it is gone from the
differences, though the six-repeat game figure read 0.54 ms both times.
Render ms and draws are unchanged. A
four-player Temple run with `GE_GRIP_MEMO_CHECK=1` checked 4,031,440
answers with no mismatch. The skin-sampling functions (`paSkinSetup` to
`paNativeSurface`) moved unchanged into
[port_native_skin.inl](../port/src/port_native_skin.inl), included where
they stood, to keep `port_native_arms.c` under the line limit; the
gallery's list of covered files names it. The chop check is
[test_wardrobe_chop.c](../scripts/port/test_wardrobe_chop.c), included by
`test_wardrobe.c`. The review gallery regenerated with no changed
image cell: it draws no first-person chop, and its pistols and unarmed
icons are unchanged.

**Long-gun arm room shading** (2026-12-20, found while fixing the chop
above). The generated hands and arms on long guns (rifles, SMGs, shotguns
and the other grip guns, at the hip with Hip-Fire Arms and in ADS) now take
the room's shading as the held gun does. The gun draws with model type 3
for PropType CHR+1 (`modelApplyRenderModeType3` in `src/game/model.c`):
texture times shade, 2-cycle, then `G_RM_FOG_PRIM_A` with the fog colour
set to `tileColor`, so it blends towards the floor's tint by the floor's
darkness (fast3d takes the fog factor from the fog colour's alpha when
`G_FOG` is off). The arms drew 1-cycle without fog at `0.55 + 0.45 x` the
mean of `tileColor`'s RGB: 0.55 in any neutral room (its tint is black), up
to about 0.70 in a saturated one, and the same in light and dark rooms.
`adsDrawHands` ([ADS hands](../port/src/ads_hands.c)) now draws the colour
pass through `adsArmRoomMaterial`
([ads_arm_light.inl](../port/src/ads_arm_light.inl), included where it
stands to keep `ads_hands.c` under its line limit; the gallery's list of covered files
names it): 2-cycle, `G_CC_MODULATEIA` then
`G_CC_PASS2`, fog colour `tileColor`, `G_RM_FOG_PRIM_A` with
`G_RM_AA_ZB_OPA_SURF2` (or `XLU_INTER2` while the ADS fade is translucent),
back to 1-cycle after; the depth-only prepass is unchanged. The arms' light
is `ADS_ARM_LIGHT`, 1.0, as the native pistol hands and the chop's forearm
have. Measured on hidden HUD-audit captures (KF7 at the hip against the
PP7's native hand at the same frame), median skin colour, native / before /
after: Bunker 1 (93,67,59) / (65,55,42) / (91,67,61); Surface (118,99,75) /
(63,54,40) / (115,98,75); Dam (116,98,74) / (67,57,44) / (123,106,82). So
the rifle hands had been about 55% as bright as a pistol's hand everywhere
and did not darken or tint with the gun; they now match it within a few
levels and take Bunker 1's red as the gun does. A version at light 0.55
with the fog was tried and was darker than the native hands in all three
rooms (Bunker 1 (56,37,37), Surface (66,56,44)). The hand gallery fixes
`tileColor` at (255,255,255,0) (`gunfire.c`, `portHandGalleryActive`), so
its rifle arms had shown at light 1.0, a brightness the game never gave
them; with no darkness there the fog does nothing, and the gallery
regenerated with no changed image cell. KF7 ADS raise and lower transitions
in Bunker 1 (`audit_ads.ps1 -Transitions`, Hip-Fire Arms on) show the arms
fading and settling with the gun's tone and no missing frame.
[test_arm_room_light.c](../scripts/port/test_arm_room_light.c), included by
`test_ads.c`, checks the material's commands in a dark tinted room, a
neutral one and the translucent fade, and the light. ADS and wardrobe
regressions pass at 32 and 64 bits, as do the 64-bit gate's three trees and
the casts, overlays and pointer-type checks. The owner play-tested the
change before it was committed.
Benchmark (`bench.py run --smoke --hidden --env GE_BENCH_WEAPON=8`, so
player 1 holds the KF7 and its arms draw; before = the parent commit built
with `stock.py`; three repeats; hidden runs), average fps before/after:
default preset Cradle 309/312, Dam 336/338, four-player Temple 264/266;
matched Cradle 383/384, Dam 452/448, Temple 358/360. Render ms and Game ms
moved by 0.01 to 0.03 ms either way and draws are unchanged, all within the
runs' own range. Two figures were beyond it: Dam's load in the default
preset, 133 to 150 ms (its matched load was 80/81), and Cradle's matched
99th percentile, 4.26 to 4.07 ms (faster); neither is per-frame work of this
change. Profiles of matched Dam, one run of each build, in both orders
(the second at `GE_PROFILE_HZ=4000`): the first put `adsDrawHands` at
+0.017 ms, the second at -0.006 ms, with the whole render thread changing
sign with the order, so the material costs nothing measurable. The
late-load audit (`late_load_audit.py`, Dam, Bunker 1 and Surface with
`GE_BENCH_WEAPON=8`) found the material's three shaders
(`d000d00001080108` with `00000012`, `00000112`, `00000212`) compiled during
play; they are in `tools/shaders_base.txt`, and with them the after audit
logs the same late events as the before one in all three stages and no
shader compiled in play.
Browser (`web_build.py video` of both commits, `bench_web.py` with
`GE_BENCH_WEAPON=8`, matched preset, headless Chrome on ANGLE D3D11,
sessions played after, before, before, after, then before, after):
Render ms on Cradle 1.45, 1.54, 1.47 after against 1.46, 1.45, 1.49 before,
the 1.54 a session whose Game ms also rose 13%, which the material cannot
cause; on Dam 0.88 and 0.91 after against 0.95 and 0.87 before. No cost
beyond the sessions' own spread.

FORK-036 also registers the native arm/grip model cache owners with the saved
world image. Those headers reference the restored high arena and must not
remain attached to the pre-load world; fresh-process cross-mission restoration
now passes. This is an ownership fix with no model, fit or material changes.

**Sources:** [wardrobe mapping](../port/src/port_wardrobe.c),
[API](../port/include/port_wardrobe.h), [native arms](../port/src/port_native_arms.c),
[closed grip source](../port/src/port_grip_mesh.c),
[scoped draws](../src/game/gunfire.c), [model hook](../src/game/model.c),
[ADS arms](../port/src/ads_hands.c), [icon selection](../port/src/port_hud.c),
[exporter](../port/src/port_weapon_export.c), [generator guide](../scripts/port/weapon_icons.md),
[depth-layer end regression](../scripts/port/test_hand_layer.c).
**Checks:** [ROM-free wardrobe tests](../scripts/port/test_wardrobe.sh) cover all
six authored outfits, Folder resolution, pistol/chop scope, original bone
preservation, left-only watch inclusion, UV/alpha preservation, malformed
vertex rejection and immutable source meshes. The wrist/rim regressions check
shared seam membership, a complete seven-to-twelve-sided synthetic join in both
directions, native-corner coverage/tilt, split vertex-cache restoration and
material/UV preservation. A hollow sleeve fixture checks the clothing rim cap,
excludes skin and elbow caps, and verifies its color/depth geometry and alpha.
Native-pistol preservation fixtures require unchanged vertex-buffer references,
all non-triangle commands, retained packed triangle indices, record metadata
and source bytes. They also check the neutral pistol-arm material policy cannot
inherit the generated-arm skin lift. These contracts are documented in
[the rendering guide](../scripts/port/arm_rendering.md); the existing release CI runs
the wardrobe and ADS regressions without requiring a ROM.
The wardrobe test links the actual `model.c` renderer and verifies the retained
hand receives its native two-cycle material setup and bypasses immutable-part
caching, rather than testing a duplicate rendering wrapper.
The test compiles without builtins, rejects implicit function declarations and
links the game's actual `atan2f`, matching its runtime angle convention.
Additional fixtures preserve palm triangles from a mixed node, exclude source
weapon/reload-hand branches, check rigid hand placement and identical wrist
transforms, and compare complete color/depth geometry during ADS fading.
The ADS audit supports isolated wardrobe overrides for all six outfits and
per-gun hand crops of ADS/raising/lowering views; the override changes only the
RAM fixture while `GE_ADS_AUDIT` is active, not campaign wardrobe or settings.
`-Dual` without an item audits all seven dual-capable pistols, including both
native palms and their left watches. Runtime arm diagnostics report preserved
palm/replaced arm triangle counts and the measured interface for each pistol.
`-StockHands` supplies an isolated native-pistol reference for matched camera/
pose comparisons. An initial PP7 comparison matched all 9,589 skin pixels in a
distal-hand crop exactly after restoring the native render path; the wardrobe
arm below the wrist is intentionally different. This is a local reference,
not a portable cross-GPU pixel guarantee.
Optional audit environment values treat empty strings as disabled, preventing
a preceding dual/stock-reference/wardrobe run from affecting a later audit in
the same PowerShell session.
The protected native-hand refactor passed wardrobe/ADS and distribution/cache
regressions and Windows/Linux video builds. Windows review covered 20 guns with
220 transition captures, all seven dual pistols, matched stock/wardrobe Jungle
PP7 transitions and Surface PP7 transitions. All 35 regenerated icon images
again matched the preceding version-6 cache byte-for-byte. Reference captures
and generated game data remain ignored local artifacts, except the final
rendered review PNGs explicitly covered by FORK-022.
The palm/grip fixes passed the 20-gun audit in all six outfits (120 combinations,
1,319 transition captures), plus all seven dual pistols. A separate Surface/Snow
run passed all 20 guns and 220 transitions; dynamic frame-pool checks reported
no overflow, with vertex/auxiliary usage peaking at 76,352 of 102,400 bytes.
Enlarged hand crops were reviewed. Wardrobe/ADS/HUD/distribution checks and
Windows/Linux video builds passed. Native icon regeneration completed all 35
repeated-pixel checks and matched the preceding cache byte-for-byte, so the
version-6 icon cache remains compatible.
The correction passes wardrobe/ADS/HUD/distribution tests and Windows/Linux
video builds. Windows checks cover the 20-gun Runway audit with 213 sampled
raise/lower frames and denser Surface chopping captures, including palm/back
views that previously exposed the cuff opening. Native version-6 preparation
completed all 35 repeated-pixel checks; its six wardrobe icons were reviewed.
Current Windows gameplay checks
cover all seven pistol variants through the 20-gun ADS audit, dual PP7 (including
its left watch) and native chopping on Surface. The refreshed native cache
rendered all 35 images with exact repeated black/white pixels; all six wardrobe
icons were visually reviewed. ADS, HUD, wardrobe, distribution/cache codec and
suspend-state regressions pass. Real Windows save audits passed write, all four
manual slot round trips, undo-load and cross-process/cross-mission restore with
the new native-arm cache active.

The updated HUD audit accepts `-Chop` for repeated native melee captures; it
removes the sniper only in the isolated RAM fixture (`GE_HUD_AUDIT_CHOP`), since
upstream substitutes a rifle-butt attack whenever Bond owns that weapon,
including Surface's starting inventory. Normal attack selection is unchanged.
Windows and Linux builds passed; runtime captures ran on Windows. Native
caching supersedes the previous embedded wardrobe pack (FORK-019). Generated
ROM-derived output packs remain ignored, with the final review-PNG exception in
FORK-022. Temporary audit executables are removed.
