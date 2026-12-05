# FORK-021 — Enhanced community font textures (removed)

**Status:** Removed on 2026-11-05. No target embeds, loads or ships the masks.

From 2026-10-23 the fork embedded 186 eight-times-resolution Bank Gothic and
Zurich Bold glyph masks from Carnivorous's GoldenEye/GoldFinger texture pack
(Graslu's GEPDTexturePacks, CC0, `ca06e063`). A default-on **Gameplay > Iron
Sights > System > Enhanced Fonts** setting (`[display] enhanced_fonts=1`) swapped
them in for matching original glyph textures by content fingerprint, grew glyph
quads to show ink past the native advance, and kept them smooth-sampled
independently of 2D Filtering.

The owner removed them after the GoldenEye 007 HD maintainer disallowed bundling
that pack's art in ports
([GhostlyDark/GoldenEye-007-HD#3](https://github.com/GhostlyDark/GoldenEye-007-HD/issues/3),
see FORK-047 and FORK-033). The font masks came from a different pack, but they
are redrawn versions of Rare's own glyphs, so a CC0 dedication by the pack's
author could not clear their underlying rights, and the issue had credited
GhostlyDark for fonts. The planned replacement is original, MIT-licensed fonts
drawn from scratch (never traced from the ROM or any pack) and a renderer that
draws text sharply at any resolution ([plan](../scripts/port/open_assets_plan.md),
FORK-050); until then every target draws the original glyphs from the
player's ROM. The accepted font styles plan (FORK-052) will let players
download the pack themselves, on request, without Iron Sights bundling it.

The removal deleted the masks, notice, license and provenance
(`port/fast3d/fonts/`), the decoder and glyph-extent code
(`port/fast3d/enhanced_fonts.*`), the generator, guide and tests
(`generate_enhanced_fonts.py`, `enhanced_fonts.md`, `test_enhanced_fonts.*`),
the renderer's upload swap, cache-key field, smooth-sampling exception, quad
growth and setting-change flush in `gfx_pc.cpp`, the setting, Options and watch
rows and Nintendo 64/Modern preset entry, the CI step, the Windows/Linux
`Enhanced-Fonts-*.txt` files, the browser site's notice entries, the
`build-inputs.json` record, and the LICENSE, third-party notice, README,
release and ini-help text. Glyphs again follow 2D Filtering (smoothed by
default), with their half-texel transparent border when filtered. An existing
`enhanced_fonts=` line in midas.ini is ignored as an unknown key. The package
test now requires that no `Enhanced-Fonts-*` file ships. `audit_fonts.ps1`
stays as a text audit that captures point-sampled and smoothed glyphs
(`filter_2d` 0 and 1) on the video, difficulty, credits or HUD screens.
Releases published before the removal still contain the masks.

**Sources:** the removal across [renderer](../port/fast3d/gfx_pc.cpp),
[cache key](../port/fast3d/gfx_pc.h), [renderer API](../port/fast3d/gfx_api.h),
[settings](../port/src/video.c), [options](../port/src/port_options.c),
[watch](../port/src/port_watchpages.c), [frontend](../src/game/front.c),
[help](../port/src/port_option_help.c), [ini reference](../tools/midas_ini_help.txt),
[build](../CMakeLists.txt), [CI](../.github/workflows/windows-release.yml),
[Windows](../scripts/port/package_windows.py)/[Linux](../scripts/port/package_linux.py)/[browser](../web/tools/build-site.ts)
packaging, [release inputs](../scripts/port/release_inputs.py),
[package test](../scripts/port/test_distribution.py), [text audit](../scripts/port/audit_fonts.ps1),
[notices](../tools/THIRD_PARTY_NOTICES.txt), [license scope](../LICENSE),
[README](../README.md) and [release notes](../scripts/port/releases.md).
**Checks:** the reconfigured Windows build (Docker `goldeneye`, `build_win`)
compiles and links without the masks. The distribution test (now asserting no
`Enhanced-Fonts-*` files ship), CI dependency, Linux launcher and Steam art
tests, `test_hud.sh`, `test_hitmap.sh`, settings placement, the standards
check and the web package's `bun test` (209 tests) pass. The regenerated
gallery verifies 72 views and 38 icons with zero changed image cells. A
1280x960 `audit_fonts.ps1 -Mode Video` capture shows the original glyphs,
smoothed and point-sampled. The audit's `-Mode Hud` run stayed in the stage
intro and captured no HUD text, an existing gap in that mode. The browser build
was left to CI.
