# FORK-108 — Dual Wield ADS: two guns turn the view and keep the red reticle centred

**Status:** implemented on 2026-11-29 at the owner's request. Windows build
only; the owner play-tested it on 2026-11-29 and approved it. The browser,
Linux and macOS builds were not built. See Validation.

**Before:** ADS (FORK-003) took one gun. With a gun in each hand
`joyPortAdsSupported` (`joy_port.c`) said no, so Aim fell through to the
inherited red reticle mode: the view stays still, the aim input moves the
reticle across it, both guns swing after it and the player stands planted. The
dedicated ADS control did nothing.

**Now:** with **Gameplay > Iron Sights > Aiming and Movement > Dual Wield
ADS** on (`[display] dual_ads=1`, the default, in the folder and the watch), a
pair whose right-hand weapon supports ADS singly (the pistols to the watch
laser, the grenade and rocket launchers, throwing knives and the taser) aims
through the same ADS path as one gun: `portAdsActive` is true, so the aim
input turns the view, the crosshair and gun swivel are held at zero (both guns
stay pointed straight ahead), the player walks at half speed without sprint,
and Aim Control's Hold or Toggle and the dedicated ADS control work as they do
for one gun. Other pairs (remote mines, gadgets) and the tank keep the red
reticle. Off, every pair keeps it, as before.

What differs from one gun's ADS, each decided with the owner on 2026-11-29:

- **No sight pose.** `portAdsBlend` stays 0 while two guns are held, so the
  gun poses, the weapon projection blend, the generated arms, the sniper scope
  and the knife grip (all of which follow it) stay as at the hip.
  `portAdsDualBlend` carries the 150 ms ease instead; the rocket launcher's
  250 ms shoulder swing does not apply to a pair. The blend restarts from 0
  when the left gun is taken up or put away, so a sight pose never starts from
  the two-gun blend (`sAdsBlendDual`).
- **The red reticle shows, at the centre.** `portHudGunSight`
  (`port_sight.c`) draws the ring target at the aim point for
  `portAdsDualActive`, under the same gates as the original (not while another
  reason hides the sight, the multiplayer menu is up or Bond is dead). One
  gun's ADS draws no reticle.
- **A slight zoom.** `portAdsFovScale` gives 90% of the default field of view
  (`PORT_DUAL_ADS_FOV_SCALE`) for any pair, where one gun gives 75% (87.5% the
  grenade launcher, none the shotguns and rocket launcher).
  `bondviewProcessInput` (`bondview2.c`) takes the smaller of it and the right
  gun's native aim zoom, as it does for one gun, and the game's own zoom
  easing applies.
- **Half the accuracy bonus.** ADS Bullet Spread and Visual ADS Kick
  (FORK-045) follow `portAdsAccuracyBlendFor`, which counts the two-gun blend
  at `PORT_DUAL_ADS_ACCURACY_SHARE` (0.5): at their default 50% a pair keeps
  75% of its spread and kick, both hands alike. Shotguns and demos stay
  unscaled.
- **No reload or switch gate.** One gun's ADS drops while it reloads or
  switches, because the sight pose has to. A pair has no pose to drop, so the
  view stays aimed through both, as the red reticle does.

`joy_port.c` holds the setting and state beside Aim Mode's;
`port/include/port_ads.h` declares the queries and constants. The upstream
files' hooks are one changed call in `bondview2.c` (`portAdsFovScale` for
`portAdsWeaponFovScale` of the right gun) and the menu row in `front.c`;
`gunfire.c` is unchanged. The setting is in `port_options.c`, the watch's
`sIsAim` rows, `port_option_help.c`, `tools/midas_ini_help.txt`, the default
ini (`video.c`), Reset Settings' Aiming and Movement list
(`port_settings_reset.c`) and the comparison's all-options profile
(`lp64_equiv_profile.py`). Hip-Fire Arms (FORK-075) is unchanged: a pair still
slides the support arm away.

Input: the row is a toggle like its neighbours, for keyboard, mouse, gamepad
and touch. Aiming uses the controls ADS already has; the touch overlay's Aim
button sends the dedicated ADS action, so it reaches a pair too.

No smoke benchmark or profile was taken: nothing new is drawn. The reticle is
the one the red reticle mode already draws, and the per-tick additions are a
few integer tests in the ADS queries. It adds no asset, texture, shader or
file read, so no late-load audit was run.

**Validation:** `test_ads.sh` (which includes the new `test_dual_ads.c`: the
setting's default, ini and menu paths, off keeping the red reticle, half-speed
movement, the zoom figure, the 150 ms ease at 30, 60, 120 and 240 Hz, no sight
pose, hands or scope, half the spread and kick bonus, aim kept through reload
and switch states, the blend restarting when a hand changes, the tank,
frozen-control and gadget gates, and per-player state),
`test_upstream_merge.sh` (the ring target at the aim point under the original
gates) and `test_states.sh` pass at 32 and 64 bits in the `goldeneye`
container. `settings_placement.py`, `settings_reset.py`,
`test_lp64_equiv_cases.py`, `lp64_casts.py check`, `lp64_overlays.py check
--no-defects`, `test_harness_widths.sh`, `test_hand_gallery.py` and
`bright-builds-check.ts all` pass. The hand gallery was regenerated with this
build: 0 changed image cells. `audit_projectile_arc.ps1 -Mode gl -Dual -Ads
-NoFire` on Dam (two grenade launchers, the ADS action held, 960x540) drew the
ring target with its lines on columns 479 to 480 and rows 269 to 270, the
screen centre, and a narrower view than the build before the change, which
showed no reticle and no zoom under the same input.
The 64-bit gate in the same container (`build/lp64/gate`, 373 files, and
`gate-video`, 416 files) compiled with 0 failures, and `narrowing --check`,
`unprototyped --check` and `lp64_pointer_types.py check` pass; the MinGW x64
gate tree was not configured.
The owner's play-test of the installed Windows build approved the feel; which
pairs and inputs it covered was not recorded, so a mixed pair, two sniper
rifles (they keep the rifle's native aim zoom), gamepad, touch and multiplayer
remain unconfirmed in game.
