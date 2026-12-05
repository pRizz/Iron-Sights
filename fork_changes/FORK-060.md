# FORK-060 — ADS Crosshair: the always-on crosshair while aiming

**Status:** Implemented in all builds (2026-11-08); Windows built and tested,
Linux and browser not built locally. Requested by the owner as a debugging aid
and play-tested; it led to the crosshair calibration of FORK-003's ADS poses.

Inherited behaviour: Always Crosshair (`[display] always_crosshair`, upstream)
draws a small cross at the gun's aim point while not aiming, and the fork's
ADS (`port/src/port_sight.c`) hides every target while the gun is raised to
the sights. **Gameplay > Iron Sights > HUD Additions > ADS Crosshair**
(`[display] ads_crosshair`: 0 Off, 1 On; default 0), after Always Crosshair
Size in the Options folder and on the watch, keeps that cross, at the aim
point and at Always Crosshair Size, in ADS, so the sights can be checked
against where shots go. It does not need Always Crosshair on. The scoped
Sniper Rifle keeps its own red scope mark, and the multiplayer menu and death
still hide it. An ordinary toggle row, so keyboard, mouse, gamepad and touch
adjust it like any other.

- **State and hook.** `port_crosshair.c` holds the value
  (`portCrosshairAds`), `port_hud.c`'s option get/set reads and writes it (so
  midas.ini persists it like Always Crosshair Size), and `port_sight.c`'s ADS
  early return draws the always-on target when it is on. `video.c` writes
  `ads_crosshair=0` into a new midas.ini.

**Sources:** [state](../port/src/port_crosshair.c) and its
[header](../port/include/port_crosshair.h), [option hook](../port/src/port_hud.c),
[draw](../port/src/port_sight.c), [option row](../port/src/port_options.c),
[frontend row](../src/game/front.c), [watch row](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [ini template](../port/src/video.c),
[ini reference](../tools/midas_ini_help.txt), and the
[HUD](../scripts/port/test_hud.c) and [sight](../scripts/port/test_upstream_merge.c)
tests.
**Checks:** `test_hud.sh` (default off, set and read back) and
`test_upstream_merge.sh` (drawn in ADS at the aim point, hidden when dead)
pass, with `test_wardrobe.sh`, `test_ads.sh` and `settings_placement.py`. The
all-guns ADS audit on Facility with the setting off and on changed 104 pixels
per gun (the cross; it sits in the AR33's rear aperture) and none on the
scoped Sniper Rifle, and the HUD Additions sheet was captured with the row.
Not captured: the watch page.
