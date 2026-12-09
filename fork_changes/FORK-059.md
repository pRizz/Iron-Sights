# FORK-059 — Iron Sights application icons from one generator

**Status:** Implemented on 2026-11-08; not yet seen in a real Windows Explorer
or taskbar, Linux desktop, or Steam Deck menu.

Every application icon now shows the Iron Sights three-dot sight picture. They
replace the inherited Project Midas satellite-dish icon that upstream's
`port/include/icon.png` supplied to three places. `scripts/port/make_brand_art.py`
(renamed from FORK-046's `make_steam_art.py`) is now the only source of icons. It
draws one text-free mark in three versions. **Tab** is a simplified version on a
transparent rounded tile for 48 px and below. **Desktop** adds the detailed
shading (serrations, edge, glows) on the same tile. **Square** is the detailed
version on an opaque full square for iOS. The generator writes:

- `port/win/ProjectMidas.ico`: 16/24/32/48 px tab and 64/128/256 px desktop
  frames, compiled into `IronSights.exe` (Explorer and a pinned taskbar entry);
- `port/include/icon_rgba.h`: the 64 px desktop frame for `SDL_SetWindowIcon`
  (title bar and running taskbar entry), in the old layout and 1035 lines;
- `port/include/icon.png`: a 1024 px desktop master, which `package_linux.py`
  still ships as `iron-sights.png` for the Linux packages and the Steam Deck
  application menu (the icon in Steam's "Add a Non-Steam Game" list);
- FORK-024's web icons and FORK-046's Steam art, which stayed byte-identical;
- since FORK-024's search metadata, the web app manifest's 192/512 px desktop
  icons and opaque maskable 512 px icon in `web/public/icons/`, and the
  1200x630 link-preview image `web/public/social-card.png`.
- since MAC-004 (FORK-093), `port/mac/IronSights.icns`, the macOS
  application's icon: the desktop art (tab art at 48 px and below) on a tile
  of 824 of 1024 px with a 185 px corner radius, centred on a transparent
  square as Apple's icon grid has it, so it sits in the Dock at its
  neighbours' size. The generator writes the container itself, so it needs no
  macOS tool: ten entries, `ic07` to `ic14` as PNG and `ic04`/`ic05` (16 and
  32 px) in Apple's packed `ARGB` form, run-length coded per plane, because
  `iconutil` reads a PNG in their twins `icp4`/`icp5` as coloured noise.
- since FORK-124, the README's six download buttons in `.github/readme/`:
  SVGs drawn by `readme_buttons.py` with the platforms' own logos (from
  Simple Icons and Bootstrap Icons) and Inter outlines, the one output that
  is not original art and needs fontTools; `--icons-only` skips them with
  the other text art.
- since TV-002 Task 7 (FORK-123), the Apple TV app's asset catalog
  `port/tvos/Assets.xcassets`, drawn by `tvos_brand_art.py`: a layered Home
  screen icon of three layers (the opaque sky with its vignette, the sight's
  glow, the sight; `sight_glow` is split out of `sight_picture`, which draws
  it unless `with_glow=False`) at 400 x 240 and 800 x 480 and the App Store
  size 1280 x 768, and the Top Shelf image, the Steam banner's design with the
  title, at 1920 x 720 and 2320 x 720 (wide) and their 2x copies, with the
  catalog's JSON. `tvos_build.py app` compiles it with `actool`. The Top Shelf
  images carry the title, so `--icons-only` skips them.

The file names and paths are unchanged, so the `.rc` file, CMake, `gfx_sdl2.cpp`
and the packager change only in comments that named the old script. Upstream's
`scripts/port/make_icon.py` is removed. It resized one PNG to every size, so it
could not use the simplified art for small frames. If upstream changes its icon,
resolve the binary conflict by rerunning our generator.

To keep future icons aligned, the generator also records each output's SHA-256
in `scripts/port/brand-art.sha256`. `test_steam_art.py` (standard library only,
in CI) requires that record to cover every generated icon and the Steam art, and
each file to match it. It also checks the ICO frame sizes, the 64 px header, and
the master's size and transparent corner, and that Linux packaging ships the
master. `AGENTS.md` adds the rule that a new place showing an icon gets a new
generator output, never a separately drawn image. The inherited, unreferenced
Project Midas press image (`port/include/presskit/`) is deliberately left alone.

**Sources:** [generator](../scripts/port/make_brand_art.py),
[checksums](../scripts/port/brand-art.sha256), [executable icon](../port/win/ProjectMidas.ico),
[window icon](../port/include/icon_rgba.h), [master icon](../port/include/icon.png),
[macOS icon](../port/mac/IronSights.icns),
[Apple TV catalog](../scripts/port/tvos_brand_art.py).
**Checks (Apple TV catalog, 2026-12-08):** drawn on the Mac with Pillow
12.0.0 by calling `tvos_brand_art`'s two functions and `write_checksums`
alone, so the earlier outputs were not rewritten and their sums are
unchanged. `test_steam_art.py` passes its 41 tests: the record covers every
file in the catalog, each image has its role's size at its scale (13
images), and the Home icon has three layers over an opaque back. `actool`
compiled it with no warning, and the icon showed on the simulator's Home
screen while the app was installed.
**Checks (macOS icon, 2026-12-07):** `test_steam_art.py` passes its 33 tests,
one of them reading the ten entries and their sizes. With Pillow 13.0.0 the
generator reproduces every earlier output byte for byte. `iconutil -c iconset`
writes ten images from the file (1024 px by `sips`), the eight PNG ones
identical to the generator's pixels and the 16 and 32 px ones differing only
where they are partly transparent; `sips -g format` reads it as `icns`. How it
looks in the Dock and Finder is the owner's list (MAC-004 Task 8).
**Checks:** `test_steam_art.py` passes its 29 tests, and rerunning the generator
reproduces identical files. The main Windows build was rebuilt. The 32 px icon
that Windows extracts from `IronSights.exe` matches the generated frame pixel
for pixel. `icon_rgba.h` is a render input, so the hand gallery was regenerated:
both passes verified all 72 cases and 38 icons with 0 changed image cells, and
only its source fingerprint moved. The standards and settings placement checks
pass.
