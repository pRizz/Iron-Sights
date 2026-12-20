# FORK-004 — ADS hands, forearms and transition occlusion

**Status:** Implemented.

Added hands and forearms for the 14 firearms that lack them during ADS, with
per-weapon trigger/support grips. The current implementation supersedes the
initial octagonal procedural hands and estimated sleeve/cuff percentages: it
loads the original pause-watch forearm, cuff and watch meshes from the
player's ROM, preserving their clothing/watch material assignments and UVs. Those
meshes supply the actual wrist openings, rolled jungle sleeves, snow gear and
formal cuffs, rather than stretching jacket textures over the wrist/hand.
The current rifle/SMG/shotgun grip hand comes from the ROM's closed PP7 hand,
retaining its actual fingers, thumb, palm, textures and UVs. This replaces the
single curl previously applied to the open watch hand, which distorted fingers
and could fold skin around the wrist. Only main-bone skin triangles are used;
weapon metal and reload-only hands are excluded. The same measured native wrist
interface joins the hand and wardrobe forearm. The hand stays rigid, and only
the proximal arm stretches toward the elbow. The owner's additional thickness
request increases the rigid grip scale from 0.045 to 0.052 (about 16% larger
hands), with wrist, cuff and watch scaled uniformly alongside it to retain their
joint and case/face proportions. Its body now smoothly increases
to 2.5 times the native width/depth behind the protected wrist/cuff region,
making forearms about 26% wider/deeper than the previous 0.045/2.3 profile.
The palm origin stays anchored to the weapon; authored finger shapes, UVs,
materials and source vertices are preserved. Hand scale, protected wrist length, bulk ramp
and body multiplier now have a
single named profile (`sAdsArmProfile`); pose tests lock the protected transforms,
body radius and continuity at the boundary independently.
The owner's 2026-11-02 request scales the Klobb, ZMG, regular shotgun and grenade
launcher grips by a further 1.08x (`adsArmScale`): hand, wrist, cuff, watch and
forearm grow together around the anchored palm origin, with the same 2.5 body
profile; other long guns keep the base scale. The owner's 2026-11-11 requests
(with FORK-075) raise that base from 0.052 to 0.058 and then 0.065, about 25%
in all, for every
generated non-pistol hand and arm in ADS and at the hip; the 1.08 multiplier,
body profile and elbow targets are unchanged, and the 0.052 figures below
describe earlier checkpoints. The [arm contracts](../scripts/port/arm_rendering.md)
and pose tests record the per-weapon multiplier. The RC-P90 draws only its generated support
hand in ADS (`adsGripHands`), at the owner's request: its trigger grip sits under
the body, where the generated right hand read badly. The canted rocket
launcher's support hand uses a counter-rolled basis (`adsCounterRoll`) and stays
under the tube relative to the ground. Side-on debug captures re-measured the
stocked guns' grips. Trigger points are shotgun (1.25,-3,-5), automatic shotgun
(1.25,1,-5), which supersedes the earlier (-0.6,-4.5,-11), and grenade launcher
(1.25,-2.5,-3.5). The shotgun points first sat at z -2; the grip showed through
the middle of the fist there, so they moved towards the body. The grenade
launcher's support palm moves from inside its cylinder (1.1,0.5,25) to the
underside of the body, (1.1,-3,10). That replaces an interim cupping of the
cylinder's outside at (6.5,-4,17). `adsShoulderedGrip`
raises those three guns' trigger elbows to (14,-12,6), so the rigid closed hand
wraps a slanted pistol grip. The rocket regression checks the restored hand
basis and its offset from the tube axis. `test_ads.c` checks that the
shouldered elbow is higher and behind the eye, with a less steep forearm and an
unchanged palm. It also checks the shotguns' hip depths, and `test_rocket_ads.c`
checks their unzoomed field of view.
The preceding body-only refinement increased 1.75 to 2.3 (approximately 31%
in width/depth) while retaining the old hand scale. The new hand/body adjustment
supersedes those size values and is confined to the generated long-gun ADS arm transform;
native pistol/chopping arms and weapon icons do not use this shaping profile.
The protected 40-native-unit wrist band and 35-unit bulk ramp remain unchanged
in source space; elbow targets stay fixed. The rendering contract and pose
regression deliberately adopt the new hand scale and body radius, including an
explicit grip-origin anchor check for both hands and all 13 grip pairs/blends.
Shaping writes frame-owned generated arm vertices; the shared wardrobe source
model stays immutable, so separate duplicated source models are unnecessary.
The hand-size adjustment itself leaves weapon poses, sight alignment and recoil
anchors intact; FORK-003 separately owns the closer unscoped ADS placement.
At the hand-size-only checkpoint, the thickness refinement passed the ROM-free
ADS/wardrobe regressions,
native Windows and optimized Wasm builds, Wasm logo policy and public-site
allowlist. The Windows Runway audit verifies 20 weapons and 220 raise/lower
frames; additional Jungle/Snow KF7 audits verify 11 transition frames each.
Overview, both-hand and intermediate-pose crops were visually reviewed.
That gallery reproduced all 72 views across repeated samples and
an independent second process. Exactly the 12 fork KF7/Klobb ADS views changed
across six outfits; the other 60 views and all 35 icons were byte-identical.
All changed views and the native PP7 stock/fork comparison were reviewed.
Private captures/logs stay under `build/ads-thickness` and the audit directories
referenced there; the approved final gallery is updated alongside its sources.
The original watch body, strap,
face and moving hands accompany every added left ADS arm, driven by the same
clock as the pause animation; the right arm has no watch.
Native pistol/chop arms use the same forearm source (FORK-017).
These arms show only while aiming unless Hip-Fire Arms (FORK-075) keeps them
on at the hip.

The pause model's bracelet has an open underside; a generated back completes
it for left long-gun grips, using the original metal texture setup and measured
attachment edges. Its inner/outer surfaces and rims follow a convex envelope
of the entire wardrobe-arm slab beneath the band, including intermediate
bulges, with clearance. Original case/face/clock geometry, UVs and natural grip
roll, arm/cuff placement and hand/seam are retained. Right arms, pistol/chopping
arms and icon transforms retain their existing fit. Unknown bracelet materials
retain the authored bracelet. The face can remain out of sight when turned
away; the band now has geometry on that visible side of the wrist.
ROM-free fixtures cover six wardrobes, full-slab band clearance, alpha,
identical fade-depth topology and source immutability. Attempts to expose the
watch by changing wrist spacing
exposed shirt-cuff polygons through the blue jacket and were discarded; the
current fix adds the missing bracelet geometry without changing the arm fit.
At the bracelet-only checkpoint, wardrobe/ADS regressions and Windows/Linux
builds passed. Its Windows audit captured all 20 guns and 220 ADS transition
frames in the blue wardrobe,
plus Jungle and Snow Klobb raise/lower checks. Overview and sleeve/watch crops
were visually reviewed. All 72 gallery views matched repeated samples and an
independent process pass. Compared with the preceding thickness-only gallery,
the 12 long-gun ADS image differences are confined to the watch area; the other
60 views and all 35 icons are byte-identical. The version-6 icon cache also
matches its preceding bytes. The main executable and gallery were rebuilt.

The thickness-only refinement passed the wardrobe and ADS regressions and
Windows/Linux builds. A Runway gameplay audit captured all 20 guns and 219 ADS
transition frames, with the overview and AK47 raise/lower details visually
reviewed. Gallery regeneration matched all 72 views across successive samples
and independent processes. Exactly the 12 fork AK47/Klobb ADS views changed
across six wardrobes; the other 60 weapon views and all 35 icons remained
byte-identical. The native version-6 icon cache also reproduced its previous
bytes. The updated main Windows executable and gallery are available locally.

The rifle wrist roll now follows the weapon grip instead of aiming the watch
face at the camera. Since the owner's 2026-11-03 request, the support hand
cradles the fore-end palm up on every generated long-gun arm. Its back faces
the ground with a slight outward cant (`adsNativePose` knuckle direction
0.2·x − 1.0·y, replacing 0.85·x − 0.55·y), and the palm rises 0.4 units to meet
the fore-end. That rolls the watch under the wrist, away from the camera; its
band can be the only visible part. The earlier hold faced the palm inward/up
beneath the fore-end. Side-on debug captures checked the AK47 cradle; a full
21-gun ADS audit with hand details and transitions checked the rest.
`test_ads.c` asserts the downward knuckle direction and that the watch never
faces the camera. The trigger hand rolls outward around its grip as well.
Skin, sleeve, cuff and watch geometry rotate together, retaining their original
texture mapping. Measured native wrist/arm proportions now supersede the earlier
hand-heel bulk curve and separately bent watch-hand profile. The watch band,
case and clock hands refit together, keeping the face's proportions and
the grip-driven roll. Native arms use measured source/target wrist joints rather
than sizing their width/depth from arm length (FORK-017). This keeps the hand,
cuff and forearm connected without the narrow peg visible in the previous icons.
Wardrobe icons share the same correction (FORK-019).
The shared sleeve-rim closure (FORK-017) also keeps coat cuffs solid through
ADS transitions, using the same geometry in the color and depth-only passes.

Pistol and rifle wrist skin now samples UVs and vertex shade from the original
weapon forearm's triangles of the same skin material (1793/1796). Closest-surface
barycentric sampling transfers native mapping onto the established watch-model
geometry without changing positions, alpha, sleeves, cuffs, watch UVs or source
pixels. Shared skin/clothing vertices are excluded from remapping. Rifle grip
hands retain their native UV/RGB without the former additive skin lift; their
wrists use the same original skin source and scene brightness. Since
2026-12-20 the long-gun arms draw at full light with the held gun's fog
blend towards the floor's tint, so they darken and tint with the gun
(FORK-017, "Long-gun arm room shading"). The earlier warm
brightness correction remains only on the wardrobe icon forearms, whose
rendering is unchanged (FORK-017/FORK-019); the first-person chop's forearm
moved to the native skin source and room shading on 2026-12-20 (FORK-017).
Skin-material regression fixtures cover mixed skin/clothing lists, watch
exclusion, full/dim scene light, alpha preservation and terminal state reset.
Filtered rifle-grip fixtures also check the selective correction and state
reset in color draws while keeping fade depth lists geometry-only. The pistol
lighting and rifle bulk refinement passed wardrobe/ADS regressions and
Windows/Linux builds. Windows review covered all 20 guns and 220 raise/lower
captures on Runway, Jungle AK47/PP7 and Surface PP7 transitions, and all seven dual
pistols. A fresh 35-image preparation matched the preceding version-6 cache
byte-for-byte, confirming native chopping/icon lighting stays intact.
Windows/Linux builds and wardrobe/ADS/HUD/distribution checks passed. Windows
captures covered 20 guns and 220 ADS transition frames on Runway, Jungle rifle
transitions and Surface chopping. Version-5 icon generation completed all 35
images with exact repeated pixels; all six wardrobe silhouettes and sampled
clothing regions matched the preceding cache, and firearm/gadget icons were
unchanged. The six updated wardrobe images were visually reviewed.


The live player cuff selector resolves blue, boiler, jungle, snow, tuxedo and
Connery outfits just as `bondviewSelectCuff` does, including Folder's selected
Bond and Adzy's override. A separate persistent ROM model buffer avoids borrowing
the pause animation's left-hand slot or retaining stage-owned pointers. Emitted
vertices and display lists belong to the frame; shared source meshes remain
immutable. The transition keeps its near depth range and geometry-only depth
prepass, so texture commands cannot change blending/depth state. The sniper
still finishes in its gun-free scope view. No new setting is required.

**Sources:** [hands and grips](../port/src/ads_hands.c),
[shared authored mesh renderer](../port/src/port_arm_mesh.c),
[closed hand source](../port/src/port_grip_mesh.c),
[wardrobe selector](../port/src/port_wardrobe.c), [ADS pose data](../port/src/joy_port.c),
[gun rendering](../src/game/gunfire.c), [visual audit](../scripts/port/audit_ads.ps1),
[diagnostic environment inventory](../port/src/port_console_env.h).
**History:** `2fcbb39`, `79d3892`, `599173d`; subsequent authored-mesh replacement.
**Checks:** ROM-free ADS and wardrobe regressions pass. Synthetic authored-mesh
fixtures check all six selectors, native UV/source preservation, left-only watch
parts, original pistol/chop bone matrices, geometry-only depth lists and invalid
vertex rejection, clock-hand transforms, opaque-list memory savings and signed
GBI opcode handling. Pose regressions cover both hands on all 13 grip pairs
through the raise/lower blend, checking orthonormal axes and an outward/downward
support wrist rather than a camera-facing watch. Rigid-grip checks preserve hand
distances and exact hand/forearm wrist transforms, and assert the thicker proximal
forearm radius independently of its centerline. Proportion checks cover independently fitted
native wrist width/depth, the tilted seam, elbow fit, triangle cross-section
interpolation and watch-face scale. The current joint correction passes the
ADS/wardrobe/HUD and distribution/cache tests and Windows/Linux video builds.
Native preparation passed all 35 repeated-capture checks, and the six corrected
icons were reviewed. The corrected build passed the 20-gun Runway audit with
220 raise/lower captures, dual PP7 wrist/watch review, and Surface chopping.
The source ROM measurements also confirmed valid native wrist/elbow rings for
the fist and all seven pistol variants. The grip-roll and thickness
refinement passed Windows/Linux video builds, ADS/wardrobe/HUD regressions and
distribution/cache validation. Windows review covered all 20 guns with 220
raise/lower captures on Runway, plus AK47 transitions on Jungle and 4:3 Surface
and PP7 transitions on Archives. Surface chopping also retained the native
hand/wrist seam in the sampled poses, but later review exposed wrist/cuff
openings. FORK-017's direct seam and rim closure supersedes that incomplete fit.
Runway frame-pool checks reported no overflow.
All six fuller wardrobe icons were reviewed after native regeneration; the
35-image cache passed exact repeated black/white pixel checks. Copied material
commands cannot leak culling, combiner or
LOD settings into subsequent gun nodes. The ADS audit now uses the intro-skip
harness under no-input;
the harness stops its A taps once gameplay owns input, preventing accidental
weapon cycling. Its `-Dual` fixture checks native left wrists in hip fire;
normal ADS retains its existing single-gun requirement. Windows visual review
checked all 20 supported guns and 220 raise/lower captures on Runway, with
additional AK47 transitions on Surface (4:3) and Jungle. Frame-pool audits on
Runway and Surface reported no overflow. Native dual PP7 and Surface chopping
were checked, and the original Runway pause arm was captured for comparison.
Windows and Linux video builds pass; Linux was compile-checked. The main Windows
executable was replaced without a backup. ROM-derived models, textures, caches
and audit captures remain local, except final rendered review PNGs in FORK-022.
