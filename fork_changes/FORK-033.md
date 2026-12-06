# FORK-033 — Native campaign HD texture packs (removed)

**Status:** Removed on 2026-11-05. No target prepares or ships third-party
texture packs. Since 2026-11-06, FORK-053 reads a pack the player installs
themselves, reusing this entry's fingerprints, renderer adapter and alias
data; the bundling, `.istex` format and CI preparer described below stay
removed.

From 2026-10-29 the native Windows/Linux OpenGL builds could replace campaign
environment textures from a compressed `Data/TexturePacks/hd.istex` (or `4k.istex`)
sidecar, selected by **Gameplay > Iron Sights > System > Texture Pack**
(`[display] texture_pack`, HD by default). The trusted-main `hd-artwork` CI job
converted a pinned subset of intermissionfb's GoldenEye 007 HD v2025.12.30
release (plus three textures from a pinned artist revision) into that format,
and every Windows, Linux tarball, AppImage and Steam Deck release bundled it with
attribution notices. The source repository has no license; the earlier text
here recorded that as the owner's choice. Its maintainer has since stated
([GhostlyDark/GoldenEye-007-HD#3](https://github.com/GhostlyDark/GoldenEye-007-HD/issues/3),
2026-11-05) that direct integration in a port like Iron Sights is explicitly
disallowed and that texture packs should remain external mods added by the user
and kept updated by their maintainers. The owner chose to remove the whole
feature rather than keep a converter for player-supplied copies, so nothing in
Iron Sights handles that art.

Removed: the `.istex` loader, format/identity code and renderer adapter
(`hd_textures.*`, `hd_texture_format.*`, `hd_texture_import.inl`,
`port_hd_textures.h`), the vendored puff decoder and its file-length exception,
the `ge_hd_textures` CMake object target, the renderer hooks (`gfx_pc.cpp`
texture release, import and frame-start calls, now as before `00ec557`, and the
`hd_bytes` cache field), the setting in the Options folder, watch, help, ini
writer and `midas_ini_help.txt`, the bundled-root lookup in `video.c` and
`GE_BUNDLED_TEXTURE_ROOT` in AppRun, the About credits, the preparer, source and
alias manifests, supplement verifier, artwork allowlist, CI job and downloads,
packaging, provenance (`build-inputs.json` `hd_textures`), player-guide sections,
README bullet, `hd_textures.md`, and the loader, preparation, distribution and
capture-audit scripts. `test_linux_hd_launcher.py` became
`test_linux_launcher.py` without its texture-root checks; it still covers the
Steam Deck launcher and AppRun's writable-root rules and now runs in CI by that
name. The inherited upstream BMP pool-byte texture rewrites are unaffected.

Packaging now guards the other way: `test_distribution.py` puts a stray
`Data/TexturePacks/hd.istex` in the build folder and requires that nothing under
`Data/TexturePacks/` ships, and the Linux smoke test requires the tarball,
Steam Deck ZIP and extracted AppImage to contain no `Data/TexturePacks` entry.
An existing `texture_pack=` line in midas.ini is ignored as an unknown key
(logged once at startup), and an old `Data/TexturePacks` folder is no longer
read; the Windows player guide says it can be deleted. Releases published before
the removal still contain the pack; they were left in place for now. FORK-047,
the HD ammo icons from the same release, was removed at the same time.

**Sources:** [renderer](../port/fast3d/gfx_pc.cpp), [cache metadata](../port/fast3d/gfx_pc.h),
[settings bridge](../port/src/video.c), [options](../port/src/port_options.c),
[watch](../port/src/port_watchpages.c), [frontend](../src/game/front.c),
[help](../port/src/port_option_help.c), [About](../port/fast3d/about.cpp),
[CMake](../CMakeLists.txt), [CI](../.github/workflows/windows-release.yml),
[Windows](../scripts/port/package_windows.py)/[Linux](../scripts/port/package_linux.py) packaging,
[release inputs](../scripts/port/release_inputs.py),
[package tests](../scripts/port/test_distribution.py),
[Linux smoke test](../scripts/port/test_sentry_linux.py), [AppRun](../scripts/port/linux/AppRun)
and its [launcher tests](../scripts/port/test_linux_launcher.py),
player guides ([Windows](../scripts/port/release/START-HERE.txt),
[Linux](../scripts/port/linux/START-HERE.txt), [Steam Deck](../scripts/port/linux/STEAM-DECK.txt)),
[release notes](../scripts/port/releases.md), [buffer audit](../scripts/port/buffer_audit.md),
[INI guide](../tools/midas_ini_help.txt), [README](../README.md).
**Checks:** Same run as FORK-047: the Windows build compiles and links without the
loader, `test_distribution.py` passes with a stray pack in the build folder and
`test_linux_launcher.py` passes; settings placement, the remaining ROM-free
regressions, web tests, standards check and gallery (zero changed cells) pass.
The Linux packages and their smoke test need the Linux release image and run in
CI; they were not run locally. No in-game capture was taken.
