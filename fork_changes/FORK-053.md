# FORK-053 — HD texture packs: downloaded or copied in by the player

**Status:** Implemented in the native Windows and Linux builds (2026-11-06);
not in the browser or Xbox builds. The owner reviewed it in play and approved
it on 2026-11-06; custom packs (added the same day) await the owner's review.

Iron Sights again draws HD campaign environment textures from intermissionfb's
GoldenEye 007 HD pack, but never bundles it. The pack's maintainer disallowed
integrating its textures in a port and asked that packs stay "an external mod
added by the user and kept updated by its original maintainers"
([GhostlyDark/GoldenEye-007-HD#3](https://github.com/GhostlyDark/GoldenEye-007-HD/issues/3),
2026-11-05). The owner reads that as allowing a download the player starts,
from the makers' own GitHub, as long as no Iron Sights package carries the art
(owner's decision, 2026-11-06; the maintainer was not asked about a download).
So the pack arrives only when the player chooses Download, or when they copy it
in; releases still carry nothing under `Data/TexturePacks` (the packaging
guards from FORK-033 stay), and Iron Sights does not convert or modify it.
Since 2026-11-06 the same folder also takes **custom packs**: anything else a
player puts there, such as the artist repository's own ZIP (asked for in
[issue #6](https://github.com/pRizz/Iron-Sights/issues/6#issuecomment-6671173971))
or a pack of their own being made.

**Gameplay > Iron Sights > System > Texture Pack** (`[display] texture_pack`:
0 Original, 1 HD; default 1; there is no 4K choice), in the Options folder and
the watch, below the Enhanced Fonts row, followed by an **HD Textures** page.
With HD, the game looks in `Data/TexturePacks` under the
root (beside midas.ini, or the AppImage's writable data folder) for a
GLideN64 PNG pack exactly as published: any ZIP, such as
`ge007-hd-v2025.12.30-gliden64-png-hd.zip`, and any PNGs from an extracted
copy, in any subfolder. With no usable texture found the value reads `HD (Get)`
(`HD (not found)` where this build cannot download) and the originals stay.
FORK-033's ini values `hd`, `4k` and `2` read as HD.

- **Download page.** HD Textures (Options folder and watch), and **GET HD
  TEXTURES** as a row of the Options folder's top level (after GET ENHANCED
  FONTS) while the files can be downloaded and are not all in place, work as
  the Enhanced Fonts page does (FORK-052): a description naming the pack, its
  author, its 150 MB size and its source, a status line, then Download /
  Cancel Download / Retry Download / Use HD Textures / Use Original Textures
  and Remove HD Textures (the folder asks Yes/No, the watch asks twice).
  Picking Download is the player's consent. A finished download sets Texture
  Pack to HD; Remove leaves the setting alone (HD without a pack draws the
  originals). Status lines count megabytes (`Downloading: 59 of 150 MB`), a
  busy server's wait, or a failure's reason.
- **What it fetches.** Pinned to release v2025-12-30: the PNG release's ZIP
  (135,256,079 bytes, SHA-256 `a72d082e...`, which matches GitHub's own digest
  for the asset) from the release, and the three Egyptian textures missing from
  that ZIP from the repository at the revision the scope came from (their SHA-1
  blob ids were checked against the repository's). Files go to
  `Data/TexturePacks` and `Data/TexturePacks/ge007-hd-egyptian`, then
  `SOURCE.txt` records the source, the author and that the art is not part of
  Iron Sights. `hd_download_engine.cpp` streams each file to a `.part` name
  while hashing it, checks size and SHA-256, and renames it into place; a busy
  server (429, 502-504) is asked again after its Retry-After or 2, 4, 8 and
  16 s, five tries a file. The shared HTTPS layer gained a streaming form for
  this (`platform_stream_transport`: no size cap, no overall time limit, curl
  gives up after 30 s under a byte a second), so 150 MB never sits in memory.
  `GE_HDPACK_BASE_URL=http://127.0.0.1:port` points a test at a local fixture.

- **Index.** `hd_texture_pack.cpp` reads each ZIP's central directory (stored
  and deflated entries, ZIP64 included, with 64-bit offsets, so the
  repository's 2.4 GB ZIP reads on the 32-bit Windows build; encrypted
  entries, other methods and images over 80 MB are skipped) and lists PNGs
  with Rice names (`GOLDENEYE#tttttttt#f#s[#pppppppp|#$]_all.png` /
  `_ciByRGBA.png`). Custom packs come first, then the download; within each,
  extracted PNGs win over ZIP copies, and the order is sorted by path, so the
  same files always give the same choice. The log line counts both
  (`hd: N textures in ... (C from custom packs, D from the HD download)`).
- **Downloaded or custom.** The files the HD Textures page fetches, at their
  exact paths (the release ZIP's name at the top of the folder and the three
  PNGs in `ge007-hd-egyptian`), are the download and keep the reviewed scope
  below. Every other ZIP or PNG under `Data/TexturePacks` is a custom pack: it
  is read for every texture it names (the scope's aliases still apply) and
  wins over the download, so a player can add the repository's extra
  textures (effects, smoke, explosions, crosshairs, gun barrel, portraits,
  watch art, world weapon pickups) or override any of them with their own.
  The Hacks folder's textures are for ROM hacks and do not match this game's
  textures. A copied-in release ZIP under another name, or an extracted
  release, is a custom pack too.
- **Custom images load in the background, at the HD tier.** The repository
  holds the artist's masters (mostly 1024 to 4096 px; the release's copies are
  mostly at most 256 px), which take about 100 ms each to inflate at 2048 px
  (270 ms at 4096 px, measured at -O2 on Linux). Read on the render thread,
  they froze Dam's first frames until the stall watchdog exited the game, and
  a handful would have filled the 128 MB budget. So a custom pack's image is
  read on one of two worker threads while the original draws, reduced to at
  most 8x native per side (`kMaxScale`; the tent filter widens with the
  ratio, and it now premultiplies as it reads, so a 4096 px master needs a
  16 MB buffer rather than a 128 MB copy), and swapped into the waiting cache
  node at the next frame start (`hd_request`; a node evicted meanwhile is
  skipped). An image that cannot be read, or an allocation the 32-bit
  Windows build's address space refuses, keeps the original. Re-indexing
  discards outstanding work. The download's images are read while the stage
  loads (FORK-090), so its reviewed look shows from the first frame without
  an immediate read in play. This matches the Original/HD choice: there is
  still no 4K tier.
- **Custom Texture Packs page (2026-11-06).** Gameplay > Iron Sights >
  System > **Custom Texture Packs**, after HD Textures in the Options folder
  and on the watch (native builds only, like HD Textures), explains in seven
  short lines where a player's own pack goes, what counts as one, that it wins
  over the download and updates within seconds, and that the gun and hands
  stay original; a status line then reads `Custom packs: N textures`, `No
  custom pack found.`, `Looking for packs...` (before the first search) or
  `Texture Pack is Original.`, from the index's custom count
  (`portTexturePackCustomCount`). **Open Folder** creates `Data/TexturePacks`
  if needed (`portTexturePackFolder`) and opens it with `portOpenFolder` in
  `port/fast3d/about.cpp`, which hands `SDL_OpenURL` a `file://` URL
  (backslashes turned to slashes, spaces and other awkward bytes escaped), as
  the About page opens links. The opener lives in C++ beside the About code
  because `SDL.h` cannot follow `ultra64.h` on glibc: `PR/os.h` declares
  `bcopy`, `bzero` and `bcmp` with `int` lengths, and the Linux CI build of the
  first version failed on those conflicts. The page is a `PortDownloadPage`
  without a Remove (action 1 is NULL, so the folder skips that button); the
  watch's rows are `sIsCustomTex` (`PWHINT_CUSTOMTEX` 3000, `PWACT_CUSTOMTEX`
  114), and its page sits before the Control tab's, so their numbers do not
  move. `GE_MENU=zcustom` opens the folder page. Input: the description and
  status are text rows, and Open Folder is an action row that every input
  confirms as on the HD Textures page; Back leaves as on every page.
- **Tracing.** `GE_HD_TRACE=1` logs each texture once: `match` (the download),
  `custom` (requested from a custom pack), `miss` (no pack has it), and `kept`
  for every first-person weapon or hand texture, naming the pack file that
  has it, so a pack author can see why weapon art does not apply in the hand.
- **Protected from every pack.** The first-person weapon and hands keep the
  game's textures, so the hand and arm contracts (`arm_rendering.md`) hold
  whatever a pack contains: `gunfire.c` brackets the span from the ADS hand
  layer to its end with `portHudViewmodelTag` (a `0x5C` G_NOOP), and while it
  is open the renderer neither looks a texture up in the pack nor reuses a
  pack image the world drew (`hd_native` in the cache key: a pickup on the
  floor may use the same texture). The flag also clears at frame start. Text
  glyphs stay on their own paths (FORK-050, FORK-052), and the ammo icons take
  the pack's art by slot.
- **Scope.** The download draws campaign environment textures: our inventory of the
  pack's area folders (`port/fast3d/texture_packs/hd_level_sources.json`,
  641 names) plus our reviewed native-palette aliases
  (`hd_level_native_aliases.json`, 162, and `hd_dam_native_aliases.json`,
  15; plus `hd_level_close_aliases.json`, 17, under Close HD Matches below),
  restored from FORK-033 and embedded at configure time
  (`hd_texture_scope_embed.cmake`). They hold names and fingerprints, no
  artwork. Since 2026-11-07 it also covers the gunbarrel intro, sky clouds,
  impact effects, explosions and smoke (below). Weapons, fonts and the rest of
  the HUD are outside it.
  With the v2025.12.30 PNG pack 466 of
  the 641 are present (640 keys with aliases, 610 before the coverage
  audit below); three Egyptian textures exist
  only in the artist repository and are used if the player adds those PNGs.
- **Images.** Inflated with the vendored puff and decoded by
  `png_decode.cpp` (8-bit RGB/RGBA, non-interlaced; every image in the
  v2025.12.30 pack is one of these). An image must keep the native aspect
  ratio and be at least the native size, otherwise the original stays. Since
  FORK-090 the download's images for a stage are read on worker threads while
  it loads (`hd_texture_prefetch.cpp`: its mission folder, the effects and
  `hd_stage_prefetch.json`). One the stage was not known to draw is read on
  the spot while the stage still loads, and in the background during play,
  showing the original until it is ready. Before, every image was read on the
  render thread when a level first drew it, which stalled Runway's shutter
  frame for over 300 ms.
- **Renderer.** Restored from FORK-033 (`hd_texture_import.inl`): the Rice
  fingerprint of each native tile (`hd_texture_format.cpp`), the upload at the
  authored scale with native UVs and masks, the `hd_bytes` cache field, deleting
  rather than recycling HD texture ids, and a 128 MB budget evicted at frame
  start. `hd_textures.cpp` re-indexes when the setting changes and when any
  file under the pack folder is added, removed, replaced or edited (a
  recursive listing of paths, sizes and times, checked about every 5 s), so a
  pack being made shows each saved PNG within seconds.
- **Coverage audit (2026-11-07).** A local audit ran each campaign level (an
  isolated copy, walking and firing rockets while turning) with the pack
  treated as custom, so every key could apply, and compared the traced
  textures with the scope. Two gaps in the intended coverage were closed:
  - *Row order.* GE swaps odd rows only for textures it builds a set number of
    images for (`texSwapAltRowBytes` in `src/game/image.c`), so GLideN64
    hashed the others unswapped. `Pack::find(tile, key)` tries the swapped key
    first, then the natural row order (`hd_texture_pack.cpp`); `lookup` and
    the `kept` trace use it. Mostly effects outside the scope matched this
    way, plus about one Dam environment texture.
  - *Palette aliases.* 47 in-scope textures were drawn with a native palette
    that no alias named. Native/HD contact sheets were reviewed as for the
    first 132: 30 were added to `hd_level_native_aliases.json` (signs and
    decals, brick, windows and posters in Streets, stone in Statue, foliage
    and panels in Jungle, and others in Depot, Caverns, Frigate, Runway,
    Archives and Bunker). The other 17 have colours that only roughly match:
    noise-like native colours (perhaps a palette read in another format),
    opaque corners or transparent bands that the HD art fills differently,
    or painted detail this palette variant hides. The private evidence was in
    `build_win/hd-alias/review` until the 2026-11-14 build-folder cleanup
    (FORK-001) removed it.
  - *Close HD Matches.* Those 17 are in `hd_level_close_aliases.json` and
    apply while **Gameplay > Iron Sights > System > Close HD Matches**
    (`[display] close_hd_matches`, default 1, after Texture Pack in the
    Options folder and on the watch; native builds only, like Texture Pack)
    is on, so they show by default and a player can keep those originals.
    `hd_textures.cpp` keeps two scopes, with and without them, and
    re-indexes when the setting changes; custom packs take the same
    aliases. Input: an ordinary toggle row, adjusted as every other one by
    keyboard, mouse, gamepad and the watch's arrows.
  The audit scripts and ROM-derived images stay local. Checks:
  `test_hd_textures.sh` gained a fixture PNG named
  for a tile's natural row order, found second for the swapped tile and not
  tried for an unswapped one. With the normal download in isolated copies of
  the Windows build, Depot, Caverns, Streets, Statue, Jungle, Frigate, Runway,
  Archives and Bunker indexed 653 keys (623 before) and the trace showed all
  30 new aliases as `match` and none of the 17 close ones (before they had a
  setting). `test_hd_textures.sh` also checks that the close list parses,
  names in-scope textures and shares no palette with the reviewed lists.
  With the setting on, nine levels indexed 670 keys and traced all 17 close
  aliases as `match`; with it off, Runway, Jungle and Depot indexed 653 and
  drew the 8 they reached as originals. A 1280x720 capture shows the row
  and its help line on the Options folder's System page. Not checked: the
  live re-index when the row changes in play, and the watch's row.
  Not run: Linux, a long play session, and side-by-side captures of each
  new alias.

- **Intro, sky and effects (2026-11-07).** The download's scope grew past the
  environments, following the coverage audit:
  - `hd_effect_sources.json` (307 names, matched by key): the gunbarrel intro's
    299 strips (`UI/Gunbarrel`, 440x1 I8 drawn as 1760x4), the sky clouds
    (64x64 IA8 as 512x512, in 12 levels) and seven impact textures (debris,
    five spark sprites, glass shards). `parse_scope` now takes several texture
    lists. The audit's eighth, the bullet hole (`8E4AB4BE`), was removed on
    2026-11-09: its image is one small hole across the whole mip strip, so
    only a sliver landed in the square the game samples (FORK-068).
  - `hd_effect_remaps.json` (28 remaps): explosions and their smoke. Each of
    the 15 frames in `g_ExplosionDisplayLists` draws, in two cycles, a 56x56 IA8
    smoke texture under a 64x64 wrap mask times a 16x14 RGBA16 fire frame
    (`IMAGE_SMOKE_n`, `IMAGE_FIRE_n`). GLideN64 hashed the fire frame as 16
    rows and the smoke as 64 rows of 64 bytes at its 56-byte stride, both
    running past the data into the next pool record: an 8-byte header (the
    texture number and 6 stale bytes, `texLoad`) and the next texture. With
    those stale bytes zero, 8 fire and 9 smoke textures reproduce a pack key
    exactly; the others take the remaining distinct art in the bright-to-dark
    order between them. A remap names a native key and a pack key (which joins
    the scope) plus `keep_rows`/`of_rows` (the fire frames keep 14 of 16 rows;
    `Pack::read` crops) or `masked` (the smoke image covers the whole 64x64
    mask, exactly what `ge_upload_masked` rebuilds the tile as).
    `hd_texture_import.inl` now looks mask-wrapped tiles up with
    `maskWrapped`, which only masked entries satisfy, and uploads them at the
    mask's size; Rare's RGBA16 water stays excluded. Frame 0 is fully
    transparent on both layers and keeps its original: paired with the pack's
    dark smoke it painted black puffs in the middle of every blast. Frames 13
    and 14 are transparent too, but their exact matches carry the artist's
    fading smoke and stay.
  Not done: the death effects, monitors and crosshairs never appeared in the
  audit, and letters stay on the font paths. A custom pack's copies of these
  keys are remapped the same way. Checks: `test_hd_textures.sh` covers several
  texture lists, a remap's row crop, a masked remap, a refused crop and a
  document with neither list. Captures with the download (isolated copies of
  the Windows build) traced the 299 intro strips, the clouds in Dam, Runway and
  Surface, seven impact textures in Facility with a KF7 (the bullet hole did
  not appear there) and all 28 explosion and smoke remaps in Dam as `match`;
  the intro, clouds, sparks and debris, and the explosions frame by frame,
  were compared with the original side by side. Not checked: Linux, the
  bullet hole in play, and other levels' explosions.

The removed `.istex` format, the CI preparer and its download, the bundled
packs and the AppImage bundle root do not return.

- **HUD ammo icons (2026-11-06).** With Texture Pack on HD, the HUD's ammo
  icons draw the pack's own `UI/Ammo` art, the feature FORK-047 had embedded
  and then removed: 13 of the 14 slots (the plain mine has no art; the tank
  shell's six palette copies are one image). The pack's keys never match the
  game's 32-bit icons, so, as in `5a3b7c0`, the ammo draw tags its slot
  (`port_hud_ammo.c`, a `0x5B` G_NOOP from `gunfire.c`) and the renderer reads
  that slot's PNG from the pack, resizes it to the icon's visible size x8
  (`hd_textures::resample`: a tent filter in premultiplied alpha; the art has
  other proportions than the icons) and lays it over a canvas the size of the
  padded native tile x8, keeping native UVs, placement and colours, sampled
  smoothly. The art is read from the installed pack, never embedded; there is
  no separate setting.
- **Edge smear fixed (issue #6).** The renderer's in-shader clamp for a tile
  wider than its visible image stopped half a native texel short of the
  edge, so on an enlarged image the last half native texel (four texels of 8x
  art) repeated one column: the smear reported on the 5- and 7-texel ammo
  icons. Each cached texture now records its enlargement (`hd_scale_s/t`), and
  the clamp stops half a texel of the uploaded image short instead. It applies
  to every HD image, the pack's environment textures included.
- **Distant HD ground minified through mips (2026-11-14).** Walking forward
  from Statue's start, the HD ground shimmered between patterns. Its 32x32 CI8
  grass tiles become 512x512 to 1024x1024 images, and outside Classic Mode
  Mipmaps are off, while 3-point filtering minifies with nearest taps (the
  anisotropy path is bilinear only), so each distant pixel read one texel in
  hundreds. An HD image in a 3D draw now always minifies through trilinear
  mips (`ge_mip_active` mode 4 in `gfx_opengl.cpp`, as for Enhanced font masks
  and weapon icons); magnification keeps the chosen filter, so close textures
  look as before. Alpha cut-outs that did not ask for LOD keep the existing
  mode-2 rule (mips average alpha), and the sky, 2D rects and HUD ammo art keep
  their own sampling. Retained room and translucent lists now record the mode
  (`ge_mip_mode`) instead of a mipped flag, so a replay re-asserts the same
  sampler. Original textures and the Mipmaps setting are unchanged; the HD
  budget already counted a mip chain (`hd_bytes`). Measured on one scripted
  walk from the Statue start at 960x540 with the player's settings (3-point,
  tickhz 120, render thread on), as the mean frame-to-frame difference in the
  distant ground: original textures 1.79, HD before 6.79, HD with
  `GE_HWMIPMAPS=1` 3.53, HD with this change 3.17. A texture trace in the same
  walk showed each HD match imported once and no evictions, ruling out cache
  churn. The owner's report of ground textures flipping on Statue turned out to
  be mostly a separate decal bug that also affects the original textures
  (FORK-077). Not checked: Linux, bilinear filtering, a play session.

**Unsupported, by decision:** the browser and Xbox builds have neither the
Texture Pack row nor the HD Textures page; 150 MB in browser storage would not
suit the browser version. The 4K and HTS versions of the pack are not read or
offered (7z archives in a different format). Linux downloads need libcurl,
like the fonts; without it the page reads `Copy to Data/TexturePacks`.
macOS downloads through the system's own libcurl
(`/usr/lib/libcurl.4.dylib`, MAC-003 Task 5, [FORK-093](FORK-093.md)).

**Input:** both pages use the shared download-page code, so keyboard, mouse
and gamepad confirm, back out and scroll as on Enhanced Fonts; there is no
browser touch context because the browser build has no such page.

**Earlier rendering fixes, kept:** the restored adapter keeps FORK-033's
wrap-mask cropping at the authored scale and leaves special composite and
water addressing on the original path, and images keep the PNG's own row
order (the prototype's vertical flip of asymmetric braces and labels was fixed
by that in FORK-033).

**Upstream hooks:** in `gfx_pc.cpp` the texture release helper at the cache's
five free sites, the import call before the format decoders, the frame-start
call and the include of the adapter; `hd_bytes` in `gfx_pc.h`; the ammo slot
tag (`0x5B`) and its smooth sampling, and the clamp's
HD scale in the vertex setup, in `gfx_pc.cpp`; the HD minification mode
(`ge_mip_mode`, the `hd_minify` term of the sampler latch and the `tex_mip`
mode recorded in `DXluState`) in `gfx_pc.cpp` and `gfx_roomcache.inl`, and
mode 4 in the sampler setup of `gfx_opengl.cpp`; two `portHudAmmoIconTag` calls
around the ammo icon draw in `gunfire.c`; the first-person tag (`0x5C`), its
frame-start reset, the `hd_native` cache-key field and the skipped import in
`gfx_pc.cpp`/`gfx_pc.h`, the `hd_request` cache-value field, and two
`portHudViewmodelTag` calls in `gunfire.c` (inside the existing
`#ifndef TARGET_N64` blocks around the hand layer).

**Sources:** [pack index](../port/fast3d/hd_texture_pack.cpp) and
[header](../port/fast3d/hd_texture_pack.h),
[ammo slot tag](../port/src/port_hud_ammo.c) with its [declarations](../port/include/port_hud.h) and
[draw hook](../src/game/gunfire.c), [HUD audit](../scripts/port/audit_hud.ps1),
[download engine](../port/fast3d/hd_download_engine.cpp), [download
API](../port/fast3d/hd_textures_download.cpp)
and its [C header](../port/include/port_hd_download.h), [menu
actions](../port/src/port_hd_download.c),
[shared page table](../port/include/port_download_page.h), [streaming
transport](../port/fast3d/enhanced_fonts_http.cpp),
[runtime](../port/fast3d/hd_textures.cpp), [identity](../port/fast3d/hd_texture_format.cpp),
[adapter](../port/fast3d/hd_texture_import.inl), [scope
data](../port/fast3d/texture_packs/hd_level_sources.json),
[embedding](../port/fast3d/hd_texture_scope_embed.cmake), [C
API](../port/include/port_hd_textures.h),
[renderer](../port/fast3d/gfx_pc.cpp), [build](../CMakeLists.txt), [setting](../port/src/video.c),
[options](../port/src/port_options.c), [frontend row](../src/game/front.c),
[watch row](../port/src/port_watchpages.c), [help](../port/src/port_option_help.c),
[watch page list](../port/include/port_watchpages.h),
[headless fallback](../port/src/libultra_shim.c), [ini reference](../tools/midas_ini_help.txt),
[notices](../tools/THIRD_PARTY_NOTICES.txt), player guides
([Windows](../scripts/port/release/START-HERE.txt),
[Linux](../scripts/port/linux/START-HERE.txt), [Data](../scripts/port/release/DATA-README.txt)),
[release notes](../scripts/port/releases.md), [README](../README.md),
[tests](../scripts/port/test_hd_textures.sh) with the [pack
fixture](../scripts/port/make_hd_texture_fixture.py)
and the [download test](../scripts/port/test_hd_download.cpp), and
[CI](../.github/workflows/windows-release.yml).
**Checks:** `test_hd_textures.sh` (Docker) checks the restored fingerprint
vectors, Rice names, the scope, and the index over a generated pack (deflated
and stored ZIP entries, an extracted PNG, a palette alias, an out-of-scope name
and a corrupt image); it runs in the release workflow. The Windows build
compiles and links. With the local v2025.12.30 PNG pack in an isolated folder,
Dam found 610 textures from the ZIP and the same from the extracted folder, and
1600x900 captures show its rocks, mountains, road and stripes in HD while the
weapon's and hand's surfaces stay pixel-identical (edges differ by sub-pixel
pose shifts, which also occur between two HD runs). The download engine's
test (fake transport) covers success, a checksum mismatch, a longer body than
pinned (which caught a bug: a stopped transfer had been accepted), busy retries
and giving up, cancel and removal sparing the player's own files. In the game,
Download on the HD Textures page against a local fixture serving the same four
files showed `Downloading: 59 of 150 MB`, then `Installed.` and Use Original
Textures; the files verified and the pack loaded 616 textures (the Egyptian
three and their aliases added). Captures show GET HD TEXTURES in the Options
folder, the watch's System page reading `HD (Get)` and its HD Textures page.
`test_enhanced_fonts.sh` and `test_ads.sh` still pass. Ammo icons: the
resampler test (no colour bleeding from transparent texels, uniform images stay
uniform), `test_hud.sh`, and 1600x900 HUD captures (`audit_hud.ps1`, which
gained `-TexturePack`) of the 9 mm, rifle, magnum and grenade icons in HD with
clean right edges, against the originals. Not run: a download from GitHub
itself, the Linux build locally, other levels, and a long play session.
Custom packs: the fixture gained `player/`, a hand-written ZIP64 archive (every
size, offset and count in its 64-bit fields; Python's `zipfile` reads it
back) and a loose PNG, and the tests check that custom copies win over the
download, read keys outside its scope, keep aliases, and that with no
download every file is custom. In the 32-bit Windows build, with GitHub's
"Download ZIP" of the repository (2,387,276,857 bytes, 2,412 entries, 1,091
of them past 2 GiB) in an isolated folder, Dam indexed 2,384 textures, read 56
custom ones in the background (the longest frame gap was 270 ms, against
201 ms with Original; before the background reads the game stalled and the
watchdog exited, and the first background version ran out of address space
in the resampler) and drew the repository's scenery and its rifle ammo art,
whose entry starts at byte 2,352,547,137. A synthetic pack of solid magenta
images for the KF7 view's 13 textures (`kept`, each found in the pack) and
the 56 scenery textures drew magenta scenery around an unchanged KF7 and
hand. With the release ZIP alone the index found 623 keys from the download
(the 610 environment keys and 13 ammo slots); with both, 2,384 custom and 10
from the download. `test_wardrobe.sh`, `test_ads.sh`, `test_hud.sh`,
`test_enhanced_fonts.sh` and `test_upstream_merge.sh` pass, and the hand gallery
regenerated with zero changed image cells. Not run for custom
packs: effects, explosions and menus in play, other levels, Linux, and a long
session. Custom Texture Packs page: Windows build; captures of the folder page
(reading `Custom packs: 69 textures` with a test pack) and the watch page
(`No custom pack found.` without one); the first folder capture caught a crash
from a missing sheet title, fixed by adding it to `port_sheet_title`;
`test_hd_textures.sh`, `test_enhanced_fonts.sh` and `test_web_menu_pointer.sh`
pass, and the hand gallery regenerated with zero changed image cells. Not run:
pressing Open Folder (it would open a file manager on the desktop) and Linux.

**Uploads with the load and the folder listing (FORK-130, 2026-12-12).**
A prefetched image is uploaded to the GPU, with its mip levels, as its
stage's load ends ([hd_texture_ahead.cpp](../port/fast3d/hd_texture_ahead.cpp),
`ge_hd_upload_ahead` and `ge_hd_adopt` in `hd_texture_import.inl`), and its
first whole draw takes that texture; it was uploaded in the frame that
first drew it. `lookup` gained a `whole` argument and the answer
`Found::ahead`. `GE_HD_AHEAD=0` restores first-draw uploads and
`GE_HD_AHEAD=check` reads each adopted image again and counts differences
(none in eight scenarios). The 128 MB budget counts the waiting textures
and drops them before any that is drawn (`GE_HD_BUDGET_MB` sets another
budget for a test). The periodic look for a changed pack lists the folder
on a thread of its own, started with the pack (`GE_HD_SCAN=0` for the
render thread, `=check` for both). Run only in the 32-bit Windows build
with the download pack; a custom pack and a pack copied in during play
were not. [FORK-130's page](FORK-130/experiments-2026-12-12.md) has the
figures.

**The explosion's images and the install's own list (FORK-130,
2026-12-18).** A remap in the scope gives its image the group of its
`source` path where the image has none (`Remap::group` in
[hd_texture_pack.cpp](../port/fast3d/hd_texture_pack.cpp)): the
explosion's 28 fire and smoke images are in the scope only as the targets
of remaps, had no group, and were read in the background at every stage's
first explosion; they are effects now, read and uploaded with each stage.
An image the load did not read is written, as `<stage> <native key>`, to
`Data/hd_prefetch.txt` beside the pack folder and read with that stage's
next load ([hd_texture_prefetch.cpp](../port/fast3d/hd_texture_prefetch.cpp),
`learn`, `load_learned_file`, `trust`). The renderer keeps a texture for
each place and tile setup a native texture is loaded with, so two cache
entries can ask for one image; the first took the one texture made of it
and the second read the file again. A line of the install's list
therefore asks for one more texture of an image already wanted, up to
four, and the load makes that many (`copies` in `take_ready`). Nothing is
written once the budget or a cleared cache has taken an HD texture in the
stage, for a cut-down request, or for a custom pack's image.
`GE_HD_LEARN=0` reads and writes no list and makes one texture of an
image; `GE_HD_LEARN=<file>` keeps the list there. The price is the load:
29 to 56 ms and 8 to 9 MB of textures for the explosion in five measured
scenarios, and up to 33 ms and 16 MB more for a stage's own lines
(Streets). It buys no frame time; textures are HD at their first draw
where they were drawn from the original image until a background read
came in, which changes pictures.
[FORK-130's page](FORK-130/experiments-2026-12-18.md) has the figures,
the comparison and what was not run.
