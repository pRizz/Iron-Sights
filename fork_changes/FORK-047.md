# FORK-047 — HD HUD ammo icons (removed)

**Status:** Removed on 2026-11-05, the day it was added. No target carries the
art or its setting. Since 2026-11-06 FORK-053 draws the same `UI/Ammo` art from
the pack the player downloads or copies in, reusing this entry's slot tag, and
fixes the right-edge smear described below.

Commit `5a3b7c0` embedded intermissionfb's HD ammo art from the GoldenEye 007 HD
release (v2025.12.30, `UI/Ammo`) in every target. It replaced the HUD's
ammo-type icons beside the ammo counters, switched by a default-on **Gameplay >
Iron Sights > System > HD HUD Icons** setting (`[display] hd_hud_icons`),
requested in issue #6. The source repository has no license. Asked to add one
([GhostlyDark/GoldenEye-007-HD#3](https://github.com/GhostlyDark/GoldenEye-007-HD/issues/3)),
its maintainer replied on 2026-11-05 that integrating the textures directly in a
port like Iron Sights is explicitly disallowed: texture packs should stay
external mods added by the user and kept updated by their maintainers. The
owner then removed all of the pack's art, along with FORK-033.

The removal reverts that commit: the embedded art, decoder/canvas, generator,
provenance and notice files (`port/fast3d/hud_icons/`, `hd_ammo_icons.*`,
`generate_hd_ammo_icons.py`), the `0x5B` slot tag in `gunfire.c`
(`port_hud_ammo.c`), the renderer cache key and smooth-sampling exception in
`gfx_pc.cpp`, the setting, rows, preset and help, the About credit, the
Windows/Linux `HD-Ammo-Icons-NOTICE.txt`, the browser site's notice entry, the
`build-inputs.json` record, `audit_hud.ps1 -OriginalAmmoIcons` and the icon
tests. The HUD draws the original ammo icons again on every target. An existing
`hd_hud_icons=` line in midas.ini is ignored as an unknown key (logged once at
startup). Releases published before the removal still contain the art; they
were left in place for now.

A right-edge smear reported on issue #6 came from this feature: the in-shader
clamp works in native texels, so on the 8x art it skipped the last half native
texel of icons with padded TMEM rows (5- and 7-texel widths). It went away with
the feature and needed no separate fix.

**Sources:** the revert of `5a3b7c0` across [renderer](../port/fast3d/gfx_pc.cpp),
[draw hook](../src/game/gunfire.c), [settings bridge](../port/src/video.c),
[option row](../port/src/port_options.c), [frontend row](../src/game/front.c),
[watch rows and preset](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [About](../port/fast3d/about.cpp),
[Windows](../scripts/port/package_windows.py)/[Linux](../scripts/port/package_linux.py)/[browser](../web/tools/build-site.ts)
packaging, [release inputs](../scripts/port/release_inputs.py),
[CI](../.github/workflows/windows-release.yml),
[HUD tests](../scripts/port/test_hud_weapons.c) and [HUD audit](../scripts/port/audit_hud.ps1).
**Checks:** The Windows build (Docker `goldeneye`, `build_win`) compiles and links
without the art. `test_hud.sh` passes without the slot-tag cases; wardrobe, state,
buffer and ADS regressions pass (ADS after the separate FORK-048 test-link fix),
as do the distribution, settings placement and its tests, CI dependency, Steam
art, enhanced font and gallery tests, the web package's `bun test` and the
standards check. The regenerated gallery verifies 72 views and 38 icons with zero
changed image cells. The original icons were not captured in play, and the
browser build was left to CI.
