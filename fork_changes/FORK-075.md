# FORK-075 — Hip-Fire Arms: the long guns' ADS arms at the hip

**Status:** Implemented on 2026-11-11 for
[issue #7](https://github.com/pRizz/Iron-Sights/issues/7) at the owner's
request and built for Windows (`build_win`). The owner's first play-test asked
for better hip grips, a bent rocket elbow and larger non-pistol hands; the
second asked for further grip changes and reported the rocket launcher's
lettering flickering; the third asked for the KF7 fingers out of the gun,
larger arms again and the sniper hand further back, and raised the dual-wield
switch, for which they then chose the lowering support arm (below), the
fifth revision. Temporary renders of an open
KF7 support hand (palm up under the wood, or flat along its side) did not
improve on the closed hand, which the owner kept. Further renders moved the
closed hand lower, out, back or forward, or flattened its finger curl; the
owner found the fingers glitched in all of them. On 2026-11-12 they chose,
from a third round of renders, the KF7 support hand drawn behind the gun and
raised against the wood (below), and approved that sixth revision in
play-test the same day. They then asked for the AR33's support thumb to point
up the hand guard instead of along the barrel, and chose, from four renders,
the hand tilted, raised and out to the guard's side (below). Their play-test
of that seventh revision found it mostly good but asked for the index finger
out of sight, then for the hand closer to the gun and a fuller arm, and gave a
reference photo of their own hand holding a bottle; from the renders that
followed they chose the hand tucked under the guard with a light roll and a
1.3 times fuller forearm (below). Their play-test of that eighth revision
found it mostly good but the wrist too small; on 2026-11-14 they chose, from
four renders, a wrist 1.5 times thicker from palm to back and 1.25 times wider
(below). Their play-test of that ninth revision found it mostly good but
thought a finger might be clipping through the gun, and asked for the hand
slightly lower; it now sits 0.5 lower (below). They then asked why the thumb
tip looked pointy, declined reshaping the model for now, and chose, from
renders of the hand moved left in small steps, 0.25 left (below). They
approved that eleventh revision in play-test the same day. Linux, Steam Deck
and browser builds not run locally.

Inherited behaviour: GoldenEye's rifles, SMGs, shotguns, sniper rifle, laser
and launchers have no first-person hands; the guns float at the hip. FORK-004
adds generated hands and wardrobe forearms to those 14 guns, but only while
aiming: they fade in with the ADS blend (alpha `blend*255`) and their elbows
rise 18 units as they do, so at the hip (blend 0) nothing draws. Players asked
to keep those arms on all the time.

**Gameplay > Iron Sights > Aiming and Movement > Hip-Fire Arms** (`[display]
hip_arms`, default 1 since 2026-12-10, 0 before) keeps them at the hip,
opaque. The arm keeps its settled
ADS shape relative to the gun: `adsSettledGun` rebuilds the settled ADS gun
matrix (view-facing basis, ADS pitch and roll, muzzle-derived sight pose, as
the gallery fixture builds it in `gunfire.c`) and `adsGunCarried` carries the
camera-space ADS elbow onto the current gun matrix, so the arm rides rigidly
with the gun through hip fire, bob, raises, lowers, reloads and switches.
Aiming lerps that carried elbow onto the camera-space ADS target; at a settled
ADS the original pose path runs, so ADS pixels are the same with the setting
on or off, and with it off the fade is unchanged. Hands, wrists, scale,
wardrobe meshes, watch and the RC-P90's support-only grip are FORK-004's. Dual
wielding keeps the right gun's trigger hand and slides the support arm away
(below). It was off by default until 2026-12-10, because the stock game
has no hip hands and FORK-004's ADS-only arms were the established look;
the owner then chose it on for every platform (below).

The hip camera sees the support hand from above and beside the gun. In the
first play-test the ADS palm-up cradle left fingers floating beside the Klobb,
ZMG, D5K, RC-P90 and shotgun, sank into the assault rifle, held the sniper by
its muzzle, and the rocket launcher's carried arm ran straight to the lower
left corner. A per-gun hip fit (`sAdsHipGrips`) adjusts only the support hand,
fading out linearly as the gun rises: a weapon-local grip offset, extra outward
roll and a carried-elbow offset. After the second play-test (the Klobb's hand
clipped, the KF7's floated, the D5K, AR33, RC-P90 and shotgun hands stood
upright beside the gun, the Phantom's sat too near the muzzle and the sniper's
clipped): the Klobb and ZMG wrap the fore-end's side, rolled out; both D5Ks,
the AR33, RC-P90 and shotgun hold the gun from underneath, palm up; the
Phantom's hand sits 6 units back; the rocket's elbow moves down and towards the
body, bent under the tube. After the third, the KF7's hand sat below its wood
(offset y -1.2), which the behind-the-gun hand below replaced. The automatic
shotgun (approved as is), laser and grenade launcher keep the plain carried
grip. Values came from captured hip frames of three or four candidates per
gun, compared side by side. The trigger hand and settled ADS are unchanged.
The sniper's support grip itself moved in `sAdsGrips`, from the muzzle
(1.7,6,35) to the wooden fore-end (0.1,1,19): as a fading hip fit it slid back
onto the muzzle during the raise, where it clipped (a 4:3 capture showed the old
grip on the muzzle; the new one sits below the screen edge at the hip). The
scope hides both hands once raised, so no settled view changes.
The owner asked twice for larger hands and arms on the non-pistol guns:
FORK-004's base grip scale rises from 0.052 to 0.058 and then 0.065 (about 25%
in all), in ADS and at the hip alike, so the hands keep one size through a
raise.

An open hand for the KF7's support grip was asked for and tried: `GfistZ`'s
flat chop hand loads through the grip-source path, but its native orientation
does not match the grip basis (a blade at the hip and in ADS), so the
experiment was reverted. The pause-watch hand (open, used by these arms before
the closed PP7 hand) remains a possible source; swapping hands between the hip
and ADS would pop during a raise, so it would replace that gun's ADS hand too.
The owner kept the closed hand.

The KF7's glitched fingers: a zoomed hip capture showed the closed hand's
finger tips passing through the fore-end and showing on its near side as pale
shards, and as a white sliver when the raise starts. Moving the hand (lower 1
and 2, out 1, back 3, forward 3) or squashing its finger curl (70% and 55%)
left them, and pressing the vertices onto the wood's underside left shards and
added a spike. What removed them was order: `AdsHipGrip` gains `behind`, and
below a settled ADS such a support hand draws alone before the gun
(`portAdsDrawHandsBehindGun`), so the painter's-order gun covers whatever
overlaps it; the pass after the gun draws only the trigger hand
(`adsHandInPass`). Of three heights rendered, the owner chose the hand raised
1.2 against the wood, so the KF7's fit is offset (0.2, 0, 0), roll 0.2,
behind. Only the KF7 sets it. The cost: no finger shows on the gun's near
side, only the back and heel of the hand beside and below the wood. A settled
ADS is unchanged, and the raise showed no pop at 56%, 78% and 100%.

The AR33's thumb: the closed hand is rigid and its thumb lies along the hand's
axis, which ran from the elbow to the wrist, so under the hand guard the thumb
pointed along the barrel. Rolling the hand out or moving the carried elbow
under it (six renders) barely changed that. `AdsHipGrip` gains `tilt`:
`adsArmPose` leans the support hand's axis towards the gun's up by that much
before building the hand basis, so the hand, wrist seam, cuff and watch turn
together as one rigid piece about the palm, the thumb runs up the guard's left
face, and the generated forearm behind the protected cuff still ends at the
same elbow. Like the rest of a hip fit it fades out linearly with the raise.
Of twelve further renders, more tilt or height (tilt 1.5 and above, or the
hand raised 2.5) pushed finger tips through the guard. The owner chose, from
the current hand and three tilted ones, the hand raised 1.0, out 0.75 to the
guard's left, rolled out 0.5 and tilted 1.0: the AR33's fit is offset
(0.75, -1.5, 0), roll 0.2, tilt 1.0 (was (0, -2.5, 0), roll -0.3, untilted).
Only the AR33 sets it. Tilting lowers the cuff, so more wrist skin shows
between the guard and the sleeve than before.

The AR33's index finger and arm (eighth revision): with the thumb up, the
index finger lay on the guard's lower edge beside it. Rolling the wrist the
other way pushed finger tips through the guard; the behind-the-gun pass hid
the finger but also keeps the thumb off the guard's face; a hard roll (3.0)
hid it, and the owner found that closest, but the hand floated beside the gun
and the arm looked thin. Two causes of the thin arm were found. The wrist and
cuff, one rigid piece with the hand, are flatter than wide, and the roll
turned their narrow edge to the camera (the cuff measured about 32 px across
before and 22 px rolled). And the forearm's cross-section was built in the
hand's frame all the way to the elbow, so the roll and the tilt squeezed the
sleeve (about 75 px to 55 px at the screen's lower edge). For the second,
a tilted hand's forearm now eases from the hand's frame at the cuff to the
plain palm-up frame of the untilted forearm (`adsElbowFrame`, reached by
mid-forearm, `ADS_UNTWIST_RATE`), as an arm's twist fades towards the elbow.
`AdsHipGrip` also gains `girth`, a multiplier on the generated forearm behind
the protected cuff that fades out with the raise. The owner's photo showed a
broad forearm, a thumb gripping the near side and fingers curled round the far
side. The closed fist is rigid and cannot open round the guard, so no finger
shows on the far side; the pose takes the rest. Of the renders (rolls 0.5 to
3.0, the hand 0.5 to 1.0 nearer the gun and up to 0.75 higher, girths 1.3 and
1.6), the owner chose the light roll: offset (0, -0.75, 0), roll 0.7, tilt
1.0, girth 1.3. The hand sits under the guard, which hides the index finger by
depth; the thumb rests on the guard's edge and the wrist keeps its broad side
to the camera. Not done: reshaping the fist's fingers to wrap the guard, which
was offered as a larger experiment.

The AR33's wrist (ninth revision): beside the fuller forearm the owner found
the wrist far too small. Measured in the arm mesh, the wrist and cuff are
about 40 source units from palm to back and 62 across, against a fist of about
80 by 105 or more: half the hand's size, and thinnest from palm to back. Until
now the wrist seam, cuff and watch were fixed with the hand, so nothing could
widen them. `AdsHipGrip` gains `wristDepth` and `wristWidth`, and
`adsWristPoint` scales hand, cuff and watch points about the arm's centre line
before the rigid grip transform, easing in along the last 45 source units of
the hand's heel (`sAdsArmProfile.wristRamp`) and whole from the wrist seam
through the protected band; the generated forearm leaves the cuff at that
scale and blends to its own bulk and girth, so the elbow is unchanged. The
fingers, thumb and palm anchor keep their size, the watch grows with its
wrist, and the scale fades out with the raise, so the aimed view is as before.
Of the renders (current; 1.3 by 1.15; 1.5 by 1.25; 1.7 by 1.35; also 1.5 by
1.5 and 2.0 by 1.4, not shown), the owner chose 1.5 from palm to back and 1.25
across. Only the AR33's hip support hand has a wrist scale; every other gun,
the trigger hand, native pistols and ADS use exactly 1 and take the old path.
This is a deliberate, owner-requested exception to the arm contract's fixed
wrist, cuff and watch, recorded in `scripts/port/arm_rendering.md`.

The AR33's fingertip (tenth revision): the owner thought a finger might be
clipping through the gun. Zoomed Runway captures (960x540) found one: with
the hand 0.75 below the grip point, a fingertip of the tilted hand showed as
a speck about three pixels wide on top of the hand guard at the hip, and as a
longer streak along the guard's front edge while the gun rose. Renders with
the hand 0.25, 0.5, 0.75, 1.0 and 1.5 lower all cleared the speck at the
hip, and the 0.5 and 1.0 renders, the two zoomed through the raise, also
cleared its first frame; the fit's offset is now (0, -1.25, 0), 0.5 lower,
for margin over the 0.25 that just cleared the hip. The thumb still rests
on the guard's edge and the index finger stays hidden. Still present: about a
third to a half of the way through the raise, a shorter streak of fingertip
shows along the guard's front edge, because the tilt and the offset fade out
together; lowering the hand up to 1.5 shortened it but did not remove it.
Changing how the tilt fades was not attempted.

The AR33's thumb (eleventh revision): the owner asked why the thumb tip
looked pointy. Two causes were found. The closed fist is the game's original
low-polygon hand, whose thumb narrows to a single vertex at its tip; a render
with the hand moved clear of the gun showed the same point. And the hand guard
hides the inner half of the thumb, so only a sliver cut diagonally by the
guard's edge shows. Reshaping the thumb's tip was offered and declined for
now. The owner asked instead for renders of the hand moved left in small
steps, to show more thumb with less clipping. Of 0.25, 0.5, 0.75, 1.0 and 1.5
left: 0.25 and 0.5 showed slightly more thumb with nothing new through the
guard; at 0.75 an index fingertip showed as a streak on the guard at the hip,
at 1.0 the finger cut through the guard's edge, and at 1.5 the thumb and
index finger both showed, mostly beside the guard. The owner chose 0.25, so
the fit's offset is (0.25, -1.25, 0). The thumb tip is still pointed, and the
mid-raise streak above is unchanged.

Deferred, 2026-11-14: the AR33's thumb-up grip for the KF7. The owner asked
about it, saw six renders and put it off. What the renders showed, for
whoever resumes it:

- It needs only values in the KF7's `sAdsHipGrips` row; the tilt, girth and
  wrist scale already work for any gun.
- Clean: tilt 1.0 at the current fit (offset (0.2, 0, 0), roll 0.2), with the
  hand still drawn behind the gun. The thumb shows as a strip along the wood's
  left edge, not on its face, because the gun covers what it overlaps.
  Adding girth 1.3 and wrist 1.5 by 1.25 visibly broadens the wrist; that
  combination was the suggested pick. The hand 0.5 further left, 0.5 higher
  or lower, roll 0.7 and tilt 0.6 looked much the same.
- Not clean: the hand in front of the gun (AR33's offset (0.25, -1.25, 0),
  roll 0.7, or the KF7's own offset). The thumb and index finger show
  clearly, but the index finger crosses the wood's edge at the hip and
  through the raise; the KF7's fore-end is too narrow to hide it.
- Building it in also means: the checks in `test_hip_arms.c` that only the
  AR33 sets a tilt, girth or wrist scale; the tilted-hand and wrist-scale
  paragraphs in `scripts/port/arm_rendering.md`; and regenerating the
  gallery, whose KF7 Hip-Fire Arms views will change in all six wardrobes.

The renders were Runway stills in the blue wardrobe from a temporary tuning
build; they are not in the repository.

Dual wielding: the first version hid both arms the moment a left gun was
equipped, so with the All Guns cheat picking a 2x gun popped the support hand
away in one frame (and back on return). Of the options offered (fade, lower the
support arm, lower it and keep the trigger hand), the owner chose the last:
`sAdsSupportHold` per player eases over 300 ms towards 0 while a left gun is
equipped and back to 1 after, and `adsSupportLowered` moves the whole support
arm rigidly down, a little left and towards the eye by a smoothstep of that
hold, out of view before the second gun rises from the lower left. The right
gun keeps its trigger hand; the left gun has none (it is a mirrored model and
would need its own grip). The RC-P90, support hand only, shows no arms while
lowered. `portAdsHandsTick` runs at the top of `portAdsTick`, which returns
early when dual wielding. `GE_HIP_DUAL_AUDIT=<item>` (`joy_port.c`) takes up
and puts away the second gun, capturing every 4 ticks; a Klobb run showed the
hand leave in about four frames and return after the left gun lowered.

The rocket launcher's lettering flicker came from this feature. The stock gun
draws without depth testing, in its authored painter's order, so its coplanar
lettering and arrow, drawn after the tube, always show. Hip-Fire Arms put the
gun into the compressed first-person depth layer at the hip, where that
overlay, fractionally under the curved tube, lost the depth test and flickered
or vanished as the gun moved (switching the decal pull and clip off changed
nothing; `LEQUAL` alone fixed only part of it). Now, whenever a long gun has
generated arms and the ADS blend is below 1, its own draw keeps painter's order
with depth writes, and the arms draw after it, testing against that depth. A
settled ADS keeps the depth-tested gun with opaque arms drawn first, as before,
because from behind the gun the authored order paints a sliver of the Klobb's
grip and the rocket's lettering over nearer parts.

**Hooks:** `gunfire.c`'s first-person loop gates the arms on
`portAdsHandAlpha(item)` instead of `portAdsBlend()`, and `gunPainter` (arms
and blend below 1) brackets the gun's draw with `portAdsGunPainterTag` and
draws the arms after it, with one `portAdsDrawHandsBehindGun` call before the
opening tag for a hip support hand the gun is to cover; a settled ADS keeps the
old order (inside
`#ifndef TARGET_N64`; the unused grip locals there are removed). The renderer
(`gfx_pc.cpp`) decodes G_NOOP `0x64` into `s_GeGunPainter`, which clears the
depth compare (so `GL_ALWAYS`, writes kept) while set, beside FORK-058's
`0x5E`-`0x63` viewmodel tags; it applies to every backend through the shared
depth state. In
`ads_hands.c`, `adsNativePose` now wraps `adsArmPose` with `adsElbow` (the
same elbow expressions) and `adsArmPose` takes the support hand's added roll
and tilt (both 0 in ADS; `adsBackTerm` holds the shared back-vector seed and
`AdsArmPose` carries the girth, wrist scale and elbow frame for
`adsGripPoint`, 1 and unused in ADS, with `adsWristPoint` applying the wrist
scale ahead of the rigid branch); `adsHipPose`, `sAdsHipGrips`, the option and `portAdsHandAlpha`
are new, `sAdsArmProfile`'s hand scale is 0.065, the sniper's `sAdsGrips`
support point moved, and `portAdsDrawHands` builds
both grips in one loop (now in `adsDrawHands`, shared with the behind-the-gun
pass). The option
registers in `joy_port.c`'s dispatch, `port_options.c`, the folder (`front.c`)
and watch (`port_watchpages.c`) Aiming and Movement rows after Knife ADS, help
(`port_option_help.c`, which also names it in the page description),
`tools/midas_ini_help.txt`, the default midas.ini writer (`video.c`) and
README.md. `audit_ads.ps1` gains `-HipArms` (its blend-0 transition frames are
the hip poses). The hand gallery (FORK-022) gains 36 hip-arms cells.

**Input:** an ordinary toggle row; keyboard, mouse, gamepad and touch adjust
it like any other.

**Sources:** [arms](../port/src/ads_hands.c), [declarations and the opacity
rule](../port/include/port_ads.h), the [renderer tag](../port/fast3d/gfx_pc.cpp)
(`s_GeGunPainter`), [contract](../scripts/port/arm_rendering.md) and
the [ROM-free test](../scripts/port/test_hip_arms.c) (included by `test_ads.c`),
the [grip memo](../port/src/port_grip_memo.c) with its
[header](../port/include/port_grip_memo.h) and
[test](../scripts/port/test_grip_memo.c), and its hooks in
[port_native_arms.c](../port/src/port_native_arms.c).

**Checks:** `test_ads.sh` (with the new Hip-Fire Arms checks for all 14 grip
pairs, the hip fits, the painter's-order tag, the dual-wield slide and the
0.065 scale) and
`test_wardrobe.sh` passed in the `goldeneye` container; `settings_placement.py`,
`test_hand_gallery.py` and the Bright Builds checks passed. The Windows build
succeeded; the renderer change is not built for the browser locally. Runway
audits with `-HipArms -Transitions` (blue wardrobe) captured all 23 ADS guns
and 253 transition frames each round; the 14 long guns' hip frames (zoomed on
the support hands), the settled ADS contact sheet, the KF7 raise and the
mid-transition overview were reviewed, and the pistols matched the setting-off
run. Rocket captures with the setting off and on, and after each fix, showed
the lettering missing at the hip before the fix and complete after it. The
regenerated gallery verified all 108 views and 38 icons in both passes. Of the
original 72 images, exactly the 12 KF7/Klobb ADS fork views changed (the larger
hands); the rest, including every stock cell, are byte-identical. Of the 36 new
cells, only the KF7 and Klobb fork cells show arms.

For the KF7's behind-the-gun hand (2026-11-12): `test_ads.sh` (now also
checking that only the KF7's fit is behind and which hands each pass draws) and
`test_wardrobe.sh` passed, and the Windows build succeeded. A Runway KF7 audit
of the built exe (`-HipArms -Transitions`, blue) matched the chosen render in
all 11 transition frames, apart from one to three scattered scenery pixels in
four of them; a tuxedo run also captured. The regenerated gallery changed
exactly the six KF7 hip-arms fork cells and verified all 108 views and 38
icons. The owner's play-test approved it; the browser build is not run
locally.

For the AR33's tilted hand (2026-11-12): `test_ads.sh` (now also checking that
only the AR33's fit tilts, that the tilt leans the support hand's axis towards
the gun's up without moving its palm or elbow, leaves the trigger hand alone
and is gone at a settled ADS) and `test_wardrobe.sh` passed, and the Windows
build succeeded. Runway AR33 audits of the built exe (`-HipArms -Transitions`,
blue and tuxedo) were compared by eye with the chosen render at the hip and at
two raise frames and matched; captures taken under different load land on
different frames, so they were not compared pixel for pixel. The gallery has no
AR33 cell: regenerating it for the changed source changed no image and it
verified all 108 views and 38 icons. The owner's play-test asked for the
changes below.

For the AR33's hidden index finger and fuller forearm (2026-11-12):
`test_ads.sh` (now also checking that only the AR33's fit sets a girth, that it
fades with the raise, that the tilted forearm's elbow cross-section lies in
the untilted palm-up frame at that girth, and that the hand, wrist seam,
elbow point and trigger hand map as before) and `test_wardrobe.sh` passed, and
the Windows build succeeded. Runway AR33 audits of the built exe (`-HipArms
-Transitions`, blue and tuxedo) matched the chosen render by eye at the hip and
through the raise, and their fully aimed frames looked alike. The
regenerated gallery changed no image and verified all 108 views and 38 icons,
so the KF7 and Klobb arms, which share the forearm mapping, are pixel for pixel
as before. The owner's play-test asked for the thicker wrist below.

For the AR33's thicker wrist (2026-11-14): `test_ads.sh` (now also checking
that only the AR33's fit sets a wrist scale, 1.5 by 1.25; that it fades with
the raise and is exactly 1 fully aimed and on the trigger hand; that the grip
ahead of the heel, the arm's centre line and the elbow are untouched; that the
scale is whole at the wrist and half midway along the heel; that hand, cuff
and watch points at the wrist move as one along the hand's back and side; and
that the sleeve meets the scaled cuff without a step) and `test_wardrobe.sh`
passed, and the Windows build succeeded. Runway AR33 audits of the built exe
(`-HipArms -Transitions`, blue and tuxedo) matched the chosen render by eye at
the hip and through the raise, and their fully aimed frames looked alike. The
regenerated gallery changed no image and verified all 108 views and 38 icons;
it has no AR33 cell, so this shows only that the other guns' arms are as
before. `bun scripts/bright-builds-check.ts all`, `settings_placement.py` and
`test_hand_gallery.py` passed. The owner's play-test asked for the lower hand
below.

For the AR33's lower hand (2026-11-14): `test_ads.sh` and `test_wardrobe.sh`
passed and the Windows build succeeded. Runway AR33 audits of the built exe
(`-HipArms -Transitions`, blue and tuxedo) matched the 0.5-lower render by
eye, and six-times zooms of the guard's top showed no fingertip at the hip or
at the first raise frame in either wardrobe, with the shorter mid-raise streak
described above. The regenerated gallery changed no image and verified all
108 views and 38 icons (it has no AR33 cell).
`bun scripts/bright-builds-check.ts all`,
`settings_placement.py` and `test_hand_gallery.py` passed. The owner's
play-test asked about the thumb, below.

For the AR33's hand 0.25 left (2026-11-14): `test_ads.sh` and
`test_wardrobe.sh` passed and the Windows build succeeded. Runway AR33 audits
of the built exe (`-HipArms -Transitions`, blue and tuxedo) matched the chosen
render by eye at the hip and at a third and a half raised. The regenerated
gallery changed no image and verified all 108 views and 38 icons (it has no
AR33 cell).
`bun scripts/bright-builds-check.ts all`, `settings_placement.py` and
`test_hand_gallery.py` passed. The owner then play-tested the Windows build
and approved it. Other wardrobes and levels were not captured; the captures
were standing stills, not walking; the browser build is not run locally.

**On by default (owner decision, 2026-12-10).** Playing the Apple TV build,
the owner asked for both hands on by default on every platform: Hip-Fire
Arms' default is now 1 (`PORT_HIP_ARMS_DEFAULT`, `port/include/port_ads.h`;
the written `midas.ini` in `port/src/video.c`; `tools/midas_ini_help.txt`;
Reset This Page follows the macro). A `midas.ini` that already holds
`hip_arms=0`, written by every earlier build, keeps it: no migration, so a
player who never chose turns it on in the menu. The hand gallery's fixture
and Pose Lab's new run folders now write `hip_arms=0`, so their plain hip
views stay plain and the gallery's 36 Hip-Fire Arms cells still come from
the capture switch alone; no gallery image should change. `test_dual_ads.c`'s
two-gun block, which checks the arms with the setting off, now sets it off
itself. Checks on the Mac, on `tvos/strict`: `test_hip_arms.c` (in
`test_ads.sh`) failed on the new default, then passed; `test_ads.sh`,
`test_wardrobe.sh`, `test_pose_lab.sh`, `test_hand_gallery.py`,
`test_pose_lab.py`, `settings_placement.py` and `settings_reset.py` pass.
The owner turned it on in the branch's Apple TV build (a05b08d) the same
day and found a rifle at the hip looked right.

**Its cost, measured on the laptop (2026-12-11, TV-004 Task 8).** The
benchmark's routes hold the stage's own weapon, a pistol, which takes no
hip arms; the plan's `GE_SPAWNWEAPON=rcp90` only drops props on the floor,
and `GE_CHEATS=dualzmg` loses its guns to Dam's start (a trace showed the
ZMGs equipped at render tick 300 and the PP7 back at 1,140). So
`GE_BENCH_WEAPON` (FORK-085, new) holds one gun for the whole run. One
Windows executable (the branch merged with `main` at 3e7fea2, with the
switch) was measured against itself, `hip_arms=0` against the default 1,
with the ZMG (`GE_BENCH_WEAPON=9`), three repeats each, the smoke's three
scenarios, a visible window, on the owner's laptop while it was in use:

| Scenario, preset | Avg fps off / on | Draws off / on | Game ms off / on | Render ms off / on |
|---|---:|---:|---:|---:|
| Cradle fight, default | 587 / 554 (-6%) | 239 / 276 | 0.20 / 0.55 | 0.98 / 1.15 |
| Dam walk, default | 978 / 882 (-10%) | 110 / 144 | 0.18 / 0.43 | 0.47 / 0.62 |
| Temple 4p, default | 609 / 559 (-8%) | 219 / 258 | 0.60 / 0.99 | 1.06 / 1.24 |
| Cradle fight, matched | 944 / 846 (-10%) | 239 / 276 | 0.19 / 0.56 | 0.85 / 1.01 |
| Dam walk, matched | 1466 / 1253 (-15%) | 110 / 144 | 0.18 / 0.43 | 0.43 / 0.57 |
| Temple 4p, matched | 869 / 785 (-10%) | 219 / 258 | 0.61 / 0.99 | 1.05 / 1.19 |

The runs' own ranges of average fps were 1 to 3 % but for four cells (7,
9, 11 and 20 %), so the cost is beyond them: about 0.25 to 0.4 ms of game
thread and 0.15 to 0.18 ms of render thread a frame, 0.4 to 0.6 ms in
all. A profiled run of each on
Cradle (hidden window, 4,000 samples a second) puts the game thread's
part in `adsDrawHands`, 0.35 ms a frame inclusive, nearly all of it
`portWardrobeBuildGrip` rebuilding the arm mesh each frame
(`armCopyPart` 0.27, `portArmMeshBuildJoinedSurface` 0.26, `armMapVertex`
0.12, `paGripArm` 0.09); the render thread draws the extra triangles
(`gfx_run` +0.16). This is the feature's price with a long gun at the
hip; Iron Sights > Aiming and Movement > Hip-Fire Arms turns it off. The
grip memo below has since taken about 0.13 ms of the game thread's part
off. With the pistol the default
draws nothing more: a `--smoke` of `main` (27ad472) against the branch
(bd47bf2) with the routes' pistol drew the same batches in every
scenario, and its timings stayed within the runs' ranges but for matched
Cradle's median and 99th percentile (+4 and +5 %), a range that also holds
the branch's other changes. The gallery regenerated on the merged branch changed no image.

**The grip memo (2026-12-11).** Most of a grip build is the same every
frame: the arm's fit to the closed PP7 hand (`paGripPrepare`), each
forearm and watch point's place on the native forearm (`paNativePoint`),
the wrist seam's corners for each edge (`paWristJoin`) and each wrist
point's skin triangle and weights (`paSurfaceSelect`, split from
`paNativeSurface`, whose arithmetic is unchanged). Only `adsGripPoint`,
the step that puts a point where the gun is now, depends on the frame.
[port_grip_memo.c](../port/src/port_grip_memo.c) keeps those four results
per arm (cuff, Bond and side; eight arms, 24 since FORK-130 keeps the
pistol arms in it too, the one used longest ago making
room) in the order a build asks for them, and hands one back only when the
exact bytes of its input match the ones it was kept for. Anything else is
worked out again and replaces it, which is what happens each frame to the
watch's turning hands, so nothing about a result is assumed: a build from
the memo is the same, bit for bit. Light, alpha and the gun's pose are
not inputs to any kept result, so walking between lit tiles and fades
lose nothing. Keys and values are compared and copied a 32-bit word at a
time, since the game builds `-ffreestanding` and each `memcmp` or `memcpy`
would be a call into the C library. `GE_GRIP_MEMO=0` builds every frame as
before, `GE_GRIP_MEMO=log` prints the hits now and then, and
`GE_GRIP_MEMO_CHECK=1` works everything out again and compares it with
what is kept (`ge: grip memo:` lines). The arm contracts guide says what a
new input to those steps must do.

Checked: `test_grip_memo.c` (new, run by `test_wardrobe.sh` at 32 and 64
bits) covers hits, a changed key, the kinds' own sequences, an empty and a
growing value, the arms' slots and their eviction, the off switch and the
check's count; `test_wardrobe.c` builds both arms worked out, kept and
handed back and requires the same bytes (both failed, as they should, with
a memo that handed back a neighbouring value). Hidden runs of this
worktree's Windows build with `GE_GRIP_MEMO_CHECK=1` and
`GE_BENCH_WEAPON`: the ZMG on all three smoke routes and the KF7, AR33,
RC-P90, rocket launcher and automatic shotgun on Dam compared about 75
million kept values with none different. With the memo on, a Cradle run
handed back 12.06 million values against 79,000 worked out (99.3 %). The
gallery regenerated with it changed no image. Measured with `stock.py
--ref ce12c7c --name before` against this build, `--smoke --hidden`, the
ZMG held (`--env GE_BENCH_WEAPON=9`), three repeats each, hidden runs on
the owner's laptop while in use:

| Scenario, preset | Avg fps before / after | Game ms before / after | Render ms before / after |
|---|---:|---:|---:|
| Cradle fight, default | 300 / 299 | 0.53 / 0.39 | 1.15 / 1.16 |
| Dam walk, default | 371 / 370 | 0.40 / 0.32 | 0.60 / 0.60 |
| Temple 4p, default | 298 / 299 | 0.92 / 0.77 | 1.17 / 1.18 |
| Cradle fight, matched | 395 / 391 | 0.52 / 0.39 | 0.93 / 0.94 |
| Dam walk, matched | 465 / 464 | 0.40 / 0.31 | 0.53 / 0.53 |
| Temple 4p, matched | 375 / 375 | 0.92 / 0.77 | 1.08 / 1.08 |

The game thread spends 0.08 to 0.15 ms a frame less; average fps and the
render thread stay inside the runs' ranges (0 to 13 %), since the render
thread sets the pace of these unpaced runs on this laptop. A profiled pair
on Cradle puts `portWardrobeBuildGrip` at 0.36 ms a frame before and 0.23
after: `paNativePoint`, `paNativeSurface`, `paWristJoin` and
`portArmSectionBounds` fell from 0.25 ms to nearly nothing, and the memo's
lookups cost 0.058 (about 2,000 an arm a frame, most of them the wrist
seam asked twice for each forearm triangle by `armJoinCounts` and
`armJoinTriangle`). What is left is the build's walk of the display
lists, `armMapVertex` and `adsGripPoint`, and the render thread's extra
triangles. Matched Cradle's 1 % low read 9 % lower after, a figure
without a range of its own in hidden runs; no other cell moved.

The final TV-004 review (2026-12-10) found the arm contracts guide still
calling the setting off by default; `scripts/port/arm_rendering.md` now
says on by default, off in the gallery and Pose Lab fixtures. The What's
New line names the menu row, since an install from before wrote
`hip_arms=0` and keeps it.

**The pistol arm in the memo (FORK-130, 2026-12-11).** The native pistol
hand's generated forearm (`portWardrobeRenderNode`) now keeps a point's
place and a wrist point's skin triangle in this memo too, one arm per
wardrobe, hand and gun, under the bytes of the arm's fit
(`portGripMemoUnder`: any other fit forgets the arm's values first). Game
ms fell 0.02 to 0.05 with a pistol held; `GE_ARM_MEMO=0` asks directly, as
before, and `GE_GRIP_MEMO_CHECK=1` covers it.
[FORK-130's experiments page](FORK-130/experiments-2026-12-11.md) has the
measurements and the step that was tried and taken out.
