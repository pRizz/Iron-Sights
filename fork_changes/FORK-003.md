# FORK-003 — ADS controls, movement and weapon alignment

**Status:** Implemented.

Throwing knives now also support single-hand ADS. **Iron Sights > Aiming and Movement
> Knife ADS** selects **Butt Centered** (default, `[display] knife_ads=0`) or
**Tip Centered** (`knife_ads=1`) in the frontend and watch. The simple style
retains the stock blade grip/orientation and depth, translating the handle butt
onto the center ray. The advanced style moves the knife within the unchanged
native hand into a handle grip, centers its actual tip and exposes a little blade
face. Its view distance leaves the grip visible. Both styles use continuous,
simulation-time raise/lower transitions and the existing hold/toggle/dedicated
ADS controls. Red-reticle aiming, dual wielding and other thrown items retain
their inherited behavior. (FORK-108 later gave two guns their own ADS: the
view turns and the red reticle stays centred, with both guns at the hip.)

The tip style flips back into the native blade grip during the original wind-up;
releasing aim cannot unwind a committed throw. Native release timing, ammo,
gravity/upward launch bias and inherited player velocity remain authoritative.
The tip is a direction reference, not a promise of impact at every distance.
Recovery returns to the requested aim state; switch/watch/death/input reset clear
transient presentation per player. Focused `port_knife_ads.c` owns settings,
presentation and temporary knife-only matrix-list copies. Small existing fork
hooks in `joy_port.c`/`gunfire.c` connect it; no model renderer refactor is needed.
Original knife/hand vertices, UVs, materials and display lists remain immutable,
and temporary node pointers are restored after drawing. Unknown list layouts
fall back to the native draw. `port_knife_ads_audit.c` exercises real native throws
only under the private `GE_ADS_AUDIT=3` harness.

Knife regressions run inside `test_ads.sh` and cover defaults/persistence,
projection, rigid grip transforms, four tick rates, reversals, committed-throw
interruption/recovery, player isolation/input reset, immutable lists and partial
patch rollback. The ADS test disables compiler builtins to catch legacy-header
ABI discrepancies that native Windows exposes. Early native captures found that
issue in float min/max calls; the final bounded interpolation uses plain C.
Native simple/tip raise/lower is captured and reviewed in wide/4:3, with alternate
weapon FOV/HFOV 110 at 120 Hz. Wide native throw captures include aim release
during the second wind-up. A no-reserve case verifies the last knife releases and
auto-switches cleanly to the pistol. All 20 existing firearm captures still pass.
Native Windows/optimized Wasm builds, all 278 strict callback compilations,
ADS/wardrobe/HUD checks, five Linux distribution/metadata tests and 146 browser
unit tests pass. Edge renders both actual-ROM styles and its native menu's
touch-accept input changes Butt Centered to Tip Centered; the saved choice
survives a cached-ROM reload. Gallery integrity/eight workflow tests pass and
both independent passes reproduce all 72 views/35 icons without changed pixels.
Private evidence is under `build/knife-ads`; raw captures/ROM data are not staged.
Main sources: [knife implementation](../port/src/port_knife_ads.c),
[interface](../port/include/port_knife_ads.h),
[throw audit](../port/src/port_knife_ads_audit.c),
[regressions](../scripts/port/test_knife_ads.c),
[pose/validation guide](../scripts/port/knife_ads.md), shared option/help tables,
frontend/watch settings and [capture driver](../scripts/port/audit_ads.ps1).

The rocket launcher now joins the supported ADS weapons. At the owner's
2026-11-02 request, its near and far pins are stacked on the centered ray again,
using the initial -0.026732 pitch and 6.143 sight height. The launcher is canted
0.575 radian (about 33 degrees, raised from 0.40 after a play-test) about that
sight line (`portAdsWeaponRoll`), so the tube rests on
the right shoulder as if the head tilts behind the sights. It stays at its hip
depth (eye distance 14.5, matching WeaponStats PosZ) instead of travelling out to
60 units, and its ADS keeps the unzoomed field of view (`portAdsWeaponFovScale`
is 1.0 for it and, since a later request, both shotguns; 0.875 for the grenade
launcher; 0.75 for other guns). ADS therefore rolls the launcher into line
without seeming to push it forward. This supersedes
both the upright hold, which looked aimed into the face, and a brief shoulder
offset with inward yaw, which no longer lined up the pins. The intermediate
refinement described next centered only the native near sight's aiming pin,
using a -0.005 radian pitch, 7.040 sight height, launcher-only -0.3 lateral
offset and 60-unit eye distance. This tilts the loaded
muzzle down about 1.25 degrees from the initial -0.026732/6.143 pose, which
centered both sight pins but let the rocket nose overlap the aiming reference.
The near pin now has clear background above the farther sight and loaded nose.
This supersedes the original two-pin alignment while keeping the long rear tube
ahead of the eye and preserving original model/sight geometry, materials and
the loaded rocket. It shares the existing hold/toggle/dedicated controls and
smooth transitions; dual wield, tank controls,
reload/switch gates and native projectile behavior are retained (two launchers
now aim through FORK-108's Dual Wield ADS, without the shoulder pose). The existing
rigid grip renderer supplies trigger and tube-support hands (FORK-004).
The focused [rocket regressions](../scripts/port/test_rocket_ads.c) check the near
pin against the center ray, farther-pin/nose/rear-tube clearance, aim modes,
exclusion gates and four tick rates. The
[alignment guide](../scripts/port/ads_alignment.md) records the measurements; the
visual audit now includes all 21 firearms and launcher details. The initial
full wide audit captures all 21 firearms and 231 transition frames.
The pin-clearance refinement passes the ADS/wardrobe regressions and native
Windows/optimized Wasm builds. Its wide and 4:3 native captures, plus FOV 110 at
120 Hz with weapon FOV and snow wardrobe, each include 11 raise/lower frames.
These views confirm that the centered near pin clears the loaded nose. Private
evidence is indexed by `build_win/rocket-clearance-*.log`.
Both independent gallery passes reproduce all 72 views and all 35 icons with
zero changed image cells; the refreshed manifest/HTML records the new rendering
inputs. Gallery integrity and all eight workflow tests pass.

Owner pose refinements (2026-11-02, [alignment guide](../scripts/port/ads_alignment.md)):
Klobb 28.8 → 26.5, ZMG 32 → 29.5, shotgun 33.6 → 31 and grenade launcher 40 → 36.5
eye distances, with 1.08x generated arms on those four (FORK-004). The ZMG
pitches -0.090 to look along its top, the shotgun -0.090 to show its front bead
above the red shells, and the Phantom -0.002 to level its far sight posts inside
the near notch. Silver and gold PP7 sight heights rise from 1.0 to 1.35, lowering
their taller tips onto the shot ray; a play-test moved them to 1.5. The grenade
launcher pitches -0.200, muzzle well up to suggest its arcing lob, with half the
usual ADS zoom (87.5% FOV). The RC-P90 draws only its support hand (FORK-004).
Following play-tests, the
PP7 and silenced PP7 sit at 1.25 and the DD44 at 1.65, centering their tips like
the plated PP7s. A pre-change capture shows this offset was long-standing, not a
regression. The automatic shotgun moves from 44.8 to 32 units, with its trigger
grip on the model's pistol grip, so its right hand stays out of view. The rocket
launcher's raise eases out over 250 ms, and its support hand stays under the tube
through the cant. A further play-test asked for those trigger hands back, looking
natural. Both shotguns got re-measured grips and a raised trigger elbow, so the
fist wraps the pistol grip; the grip then moved towards the body. At the owner's
request, both shotguns then took the rocket launcher's treatment. They stay at
`WeaponStats` hip depth (shotgun 19.5, automatic shotgun 19) with no ADS zoom
(`portAdsWeaponFovScale` 1.0), which puts that hand out of view. The grenade
launcher's support hand moves from inside its cylinder to the underside of the
body. A later request lowered all five pistols until screen center just touches
the topmost point of each sight, measured from capture pixels. The final heights
are PP7 1.55, silenced PP7 1.49, DD44 2.01, silver PP7 1.56 and gold PP7 1.62.
The Klobb's trigger grip moves from z -1 to -2.5, towards the body, so the fist
wraps its wooden grip instead of the grip showing through the hand. On
2026-12-04 the owner placed that grip again, by dragging it in Pose Lab
(FORK-113) at a settled ADS from the orbit camera, and its export was
applied: `sAdsGrips`' Klobb trigger point is (-0.549, -0.745, -1.086), the
exported (-0.54858977, -0.74450195, -1.0858335) rounded to thousandths, and
was (-0.6, -0.5, -2.5). That puts z back near the earlier -1 with the fist a
quarter of a unit lower. The gallery's six Klobb ADS images changed and no
other: in them the fist sits lower, the fingertip that came over the corner
of the gun's body is gone, and the wooden grip does not show through the
hand. No test locks the figure. The build was installed as the owner's game
and approved the same day. `test_ads.c`
bounds the new PP7 pose.
The rocket launcher uses the canted stacked
pose above. The automatic shotgun and stock PP7 were unchanged in that first pass. The follow-up
shotgun/PP7/rocket captures use an isolated `build_win/hd-prototype` build
while the main executable was in use; rocket transitions and hands were
reviewed. ADS/rocket/wardrobe regressions and
the Windows build pass. The full 21-firearm wide audit, sight details, and
Klobb/rocket transitions and hand details were reviewed in native captures.
Both independent gallery passes regenerate 72 views and 36 icons. Only the 12
Klobb ADS views (stock and fork, six outfits) and the new tank icon change;
the changed views were reviewed. The optimized Wasm build and its logo-payload
audit pass.

Added aim-down-sights for 21 supported firearms with individual weapon poses
and sight alignment. Right mouse defaults to ADS; **Iron Sights > Aiming and Movement
> Aim Mode** can restore the red reticle. The existing hold/toggle aim setting
applies to either mode, with Hold as the default. The separate hold-to-ADS
action is now unbound by default on desktop and web, replacing its middle-mouse
default. An `ads_mouse_upgraded` marker in the keyboard device's binds section
removes that old mouse key once from loaded bindings, retaining other custom
keys and later intentional rebindings. The ordinary Aim binding remains Mouse
Right by default. The optional dedicated action remains available to custom
keyboard/controller layouts and the browser touch adapter. Documentation and
the ADS default regression now match this policy. Players can walk and strafe
at half speed while aiming. Per-player ADS
state and simulation-time transitions support different tick rates. Refined the
view to reveal front sights with a slight perspective along the top of each gun.
Recalibrated the AR33/M4 square sight aperture and RC-P90 sight tip vertically
against the centered shot ray after the perspective adjustment left them low.
That earlier correction changed only those ADS poses. The AR33 also uses a little more
muzzle-up tilt to keep the receiver clear of its square opening; it retained eye
distances and the RC-P90's pitch at that checkpoint. A subsequent long-gun audit also raised
the Klobb, ZMG, both D5K variants and regular shotgun to correct smaller
vertical sight offsets. These use individual height corrections; the other
audited long-gun poses are retained.
The silenced D5K explicitly compensates for its longer muzzle node so its
shared sight mesh receives the same pose as the unsilenced D5K.
Crosshair calibration (2026-11-08, [alignment guide](../scripts/port/ads_alignment.md)):
with ADS Crosshair (FORK-060) showing the aim point, the owner saw the
Magnum's tip right of it and the D5K rings off centre. An all-guns audit at
1600 × 900 measured each sight against the cross: the D5K pair's ring centres
sat 5 px high (heights 5.8 → 6.11 and 5.0 → 5.31, centred to the pixel), the
Magnum's tip 1-1.5 px right and 1.5 px low (height 4.0 → 3.92 and a new
optional `sightX` of 0.075 view units in the pose table, the tip's offset right
of the muzzle axis), and the Golden Gun's post about 2.3 px low (1.7 → 1.56).
At the owner's request the ZMG rose until its rear fins' tops sit flush with
the cross's horizontal arms (height 4.0 → 3.41; they had been 14 px below).
The other guns were within about a pixel or deliberately posed (shotgun,
laser and grenade launcher sit lower); they are listed in the guide.
On 2026-11-10 the owner asked for the grenade launcher to sit much lower in
ADS, since it covered most of the Projectile Arc (FORK-069), whose path and
ring lie straight below the crosshair: its sight height went from 2.4 to 18,
keeping its depth, pitch and FOV (captures on Dam at 12 still hid the ring of
a level shot behind the muzzle; at 18 the ring shows above it). It no longer
sights down the barrel. The owner then asked for it lower still with the
muzzle tilted down: sight height 26 and pitch -0.060 (from -0.200, so the
muzzle points only slightly up, no longer suggesting the lob); captures show
it at the bottom of the screen with the ring of level and downward shots
in clear view. `test_ads.sh`, `test_wardrobe.sh` and `test_hud.sh`
pass; the regenerated render gallery changed no image (it has no grenade
launcher ADS view).

The owner's camera-proximity refinement moves the 12 unscoped long-gun ADS
origins 20% closer along camera Z. It retains each calibrated sight height/pitch,
the world/ADS FOV and the existing interpolation/recoil path, so the centered
aiming reference is preserved while the gun and its attached grip hands occupy
more of the view. KF7 distance is now 33.6 rather than 42 view units; AR33 is 48
rather than 60. Pistols and the scoped sniper retain their previous poses.
The hand/arm size increases in FORK-004 remain intact. This is a small data-only
change within the fork's existing pose table, without new upstream hooks.
The closer KF7 receiver occupies more of the lower frame, leaving less trigger
hand visible at its bottom edge. The support hand keeps its grip connection.
Proximity validation passes ADS/wardrobe regressions, native Windows/optimized
Wasm builds, Wasm logo policy and site allowlist. All 20 guns were captured in
wide/4:3; wide includes 220 transitions. Further 11-frame checks cover KF7 at
FOV 110/120 Hz and AR33 in 4:3, both with optional weapon FOV enabled. Sight and
hand/transition crops were reviewed. Both gallery passes reproduce all 72 views;
the 24 KF7/Klobb ADS stock/fork views change across six outfits, while the other
48 views and all 35 icons stay byte-identical. Changed outfit views and the
stock controls were reviewed, and the eight gallery workflow tests pass.

**Sources:** [ADS interface](../port/include/port_ads.h),
[input/state and poses](../port/src/joy_port.c), [mouse input](../port/src/input_pc.c),
[camera and movement](../src/game/bondview2.c), [gun rendering](../src/game/gunfire.c),
the shared port settings table and frontend/watch settings pages.
**History:** `d017318`, `79d3892`.
**Earlier height-correction checks:** [ADS tests](../scripts/port/test_ads.sh),
[ADS visual audit](../scripts/port/audit_ads.ps1).
The audit skips the intro and hides persistent HUD elements for clear sight
inspection; its contact sheet marks the screen center for calibration.
Targeted captures checked both corrected sights at wide FOV 90/110, the AR33
in 4:3, and raise/lower transitions for both weapons. ADS regression tests and
Windows/Linux builds passed with the corrected poses.
The [long-gun alignment audit](../scripts/port/ads_alignment.md) records the
remaining weapon review and per-weapon corrections. The audit tool also emits
enlarged `sight-details.png` sheets. A ROM-free regression test checks matching
D5K sight poses across the two different muzzle references.
The final audit captured all 20 ADS weapons in wide/4:3 at 60 Hz and the five
changed guns at wide FOV 110/120 Hz, with 11 transition captures each. Visual
review, ADS regression tests, and Windows/Linux builds passed.

**Gyro aiming (upstream 1.1.0, on the `upstream-1.1.0` branch since
2026-12-30, FORK-148):** upstream's gyro has a While Aiming mode that asks
for the game's own aim mode. Aim Down Sights never enters that mode, so the
gyro did nothing with the sights up. `portGyroAddDeg` in
`src/game/bondview2.c` now counts `portAdsActive()` as aiming too. Measured
with a made-up pad (FORK-149) turning at 0.5 rad/s for a second: nothing at
the hip, 43 degrees with the sights up at 60 and at 144 fps (57 less ADS
Sensitivity's share), and the same at the hip in the Always mode as before.
