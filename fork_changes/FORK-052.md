# FORK-052 — Font styles plan

**Status:** Plan accepted with its recommended decisions on 2026-11-05.
FONT-1 (the setting), FONT-2 (the Enhanced renderer with manual install),
FONT-3 (the in-game download), FONT-4 (the browser download) and FONT-5
(release) are done; the owner signed off on the play-test on 2026-11-06.

**Shared with FORK-053 (2026-11-06).** The Enhanced Fonts pages now run on the
download-page table (`port_download_page.h`) that the HD Textures pages also
use, in both menus; the Options folder's extra rows come from
`portOptionsExtraRows`. Labels, actions, prompts and help keys are unchanged.
The HTTPS layer gained `platform_stream_transport` beside the fonts' capped
in-memory transport, which now wraps it; `test_enhanced_fonts.sh` passes.

**Text Antialiasing (2026-11-06).** Small Enhanced text, such as the 0.5x and
0.6x cheat lines on the difficulty screen, showed strokes of uneven weight.
Each mask is 8x its glyph, so text at native size or smaller shrinks it
several times (about 3.5x for 0.5x text at 1080p), and glyph texture
rectangles had no mip chain unless the 3D filter was linear with anisotropy
on: 3-point filtering forced `GL_NEAREST` plus the shader's three taps at full
mask resolution, and linear with anisotropy off sampled plain bilinear. Each
pixel then read a few of the dozen or so texels under it, so stems snapped to
whole pixels. Captures at 1080p measured it: in the footer text only 21% of
inked pixels were partial-coverage edges with 3-point or with anisotropy off,
against 64% with linear and anisotropy.

**Iron Sights > System > Text Antialiasing** (`[display]
text_antialiasing`, default 1, applies live; in the Options folder and the
watch, after the Enhanced Fonts row) now makes an Enhanced mask minify through
a trilinear mip chain whatever the texture filter; magnification keeps the
chosen filter. The sampler latch treats such a draw as a mip draw
(`ge_mip_active` 2, so toggling re-applies it per texture) and
`gfx_opengl_set_sampler_parameters` builds the chain and sets
`GL_LINEAR_MIPMAP_LINEAR`. 0 samples the masks as before. Original glyphs are
magnified, not shrunk, and the open fonts' distance fields compute their own
coverage, so neither changes. With it on, the same footer measured 67%
partial edge pixels under 3-point and 69% with anisotropy off; with it off the
3-point capture matched the earlier one exactly, and only text pixels change.
Input: an ordinary toggle row, so every supported input changes it as it does
the rows around it. Upstream hooks: the `text_aa` term and the `ge_mip_active`
value in `gfx_pc.cpp`'s sampler latch, and the new first branch in
`gfx_opengl.cpp`'s sampler setup. Sources: [renderer](../port/fast3d/gfx_pc.cpp),
[GL sampler](../port/fast3d/gfx_opengl.cpp), [global](../port/fast3d/gfx_api.h),
[setting](../port/src/video.c), [options](../port/src/port_options.c),
[frontend row](../src/game/front.c), [watch row](../port/src/port_watchpages.c),
[help](../port/src/port_option_help.c), [ini reference](../tools/midas_ini_help.txt).
Checks: Windows build; difficulty-screen captures at 1080p with 3-point,
linear and linear without anisotropy, on and off; the System sheet capture;
settings placement and standards checks; `test_enhanced_fonts.sh`,
`test_open_fonts.sh`, `test_hud.sh`, `test_web_menu_pointer.sh` and
`test_upstream_merge.sh`; the hand gallery regenerated with zero changed image
cells. Not run: the browser and Linux
builds at run time, and other screens' Enhanced text side by side.

**Small-capital baseline (2026-11-14).** With Fonts on Enhanced, mixed-case
Bank Gothic text such as the pickup message "Picked up a KF7 Soviet." drew its
lowercase small capitals below the capitals, so each initial capital looked
raised off the line. The pack draws Bank Gothic's 26 lowercase letters (7 ROM
rows) and `:`, `<`, `>` (7 rows), `=` and the two quotes (5 rows) on 64-texel
canvases, while the mask placed every image at 8x, which put their ink up to
seven mask texels (0.88 native pixels) too low. Measured over all 93 files
per font, the lowercase ink then ended at row 9.88 against 9.0 for the ROM and
9.12 for the pack's capitals; stretched over the glyph's rows, it ends at 9.02
and its top matches the ROM's within a quarter pixel. `prepare` now stretches a
64-texel canvas over the cell for glyphs shorter than eight rows
(`kSpanCanvas`). Taller canvases still keep their ink at 8x, because there the
extra height is only padding: `#` (128 for 10 rows) and `{`/`}` (112 for 12)
match the ROM unchanged. Zurich Bold has no such canvas: its short glyphs
are exact 8x images, and its tall digits were already fitted. The small capitals are also
about 12% shorter than before, matching the ROM's small-capital proportion.
Original and Iron Sights fonts are unchanged. The ROM font has no baseline
offset: its capitals and small capitals end on the same row, and capitals are
one row taller by design. FORK-008's lowercase objective alerts stay as they are.
This was fixed in the glyphs rather than by changing the case of HUD strings,
so the watch, menus and other Bank Gothic text are corrected too. The HUD audit gained
`-Pickup` (`GE_HUD_AUDIT_PICKUP`), which shows the localized gun pickup message
in the bottom-left box. Checks: `test_enhanced_fonts.sh`, whose new case covers
a 7-row glyph stretched to the cell, a capital and a padded tall canvas, and
fails without the fix; `test_hud.sh`; an isolated Windows build; the two-pass
hand gallery regenerated with zero changed image cells (its fixture uses the
Original fonts), refreshing its source fingerprint. In
1920x1080 Dam captures of the pickup message with the pack installed, the
small capitals' lowest ink row was 849 against 846 for the capitals before the
fix, and every glyph ends on 845-846 after it. Sources:
[masks](../port/fast3d/enhanced_font_masks.cpp),
[constant](../port/fast3d/enhanced_font_masks.h),
[tests](../scripts/port/test_enhanced_fonts.cpp),
[audit fixture](../port/src/port_hud_audit.inl), [HUD audit](../scripts/port/audit_hud.ps1).

[`scripts/port/font_styles_plan.md`](../scripts/port/font_styles_plan.md)
proposes one **Iron Sights > System > Fonts** setting choosing
Original (ROM), Enhanced (the community GEPD masks removed in FORK-021) or
Iron Sights (the open title font, and the open body font since OPEN-5,
FORK-051), replacing the Sharp Fonts row.
The Enhanced fonts would stay out of every package and commit: choosing them
asks the player before downloading the pack's 186 font PNGs from
Graslu/GEPDTexturePacks at its pinned final commit, checks each file against a
pinned SHA-256 and installs it in `Data/FontPacks/gepd/`, where a manual
install also works. The plan covers the setting and `sharp_fonts` migration,
the consent prompt for every input, WinHTTP, libcurl and browser `fetch()`
transports, the Enhanced renderer rebuilt from FORK-021's history on the
FORK-051 glyph registry, milestones FONT-1 to FONT-5 and the accepted
decisions.
`AGENTS.md` points to it.

**FONT-1 (2026-11-05).** **Iron Sights > System > Fonts**
(`[display] font_style`: 0 Original, 1 Enhanced, 2 Iron Sights; default 0)
replaces the Sharp Fonts toggle in the Options folder and the watch. Iron
Sights draws Bank Gothic text with the open title font (FORK-051); Original
draws the ROM fonts, and so did Enhanced until FONT-2. An older `sharp_fonts=1` loads as
Iron Sights unless a `font_style` line is present; saving writes only
`font_style`. Sources: [setting](../port/src/video.c),
[options](../port/src/port_options.c), [frontend row](../src/game/front.c),
[watch row](../port/src/port_watchpages.c), [help](../port/src/port_option_help.c),
[ini reference](../tools/midas_ini_help.txt), [notices](../tools/THIRD_PARTY_NOTICES.txt),
[README](../README.md), a `-FontStyle` choice (Original, Enhanced, IronSights,
LegacySharpFonts) on the [HUD audit](../scripts/port/audit_hud.ps1) and a
`-WatchPage` parameter on the [sight/watch audit](../scripts/port/audit_sights.ps1);
the audits' `-SharpFonts` switches now write `font_style=2`.

**Checks:** the plan's download size (247,988 bytes) and file list were
checked against the pinned commit through the GitHub API. For FONT-1, the
Windows build compiles and links and settings placement and the standards
check pass. 1280x720 HUD captures with `font_style` 0 and 1 draw the ROM font
(maximum vertical edge step 74 on the mission hints), while `font_style=2`
and a file with only `sharp_fonts=1` draw the open font (200 and 203); a
1600x900 capture of the watch's Iron Sights > System page shows the Fonts row
reading Iron Sights. Saving a migrated file was not exercised at run time.

**FONT-2 (2026-11-05).** With Fonts on Enhanced, both fonts' glyphs are drawn
from Carnivorous's CC0 GEPD font images, which the player installs in
`Data/FontPacks/gepd/` under their pack file names; Iron Sights ships none of
them. `port/fast3d/enhanced_fonts_list.inc` pins the 186 files (93 per font;
the pack has no tilde) by font, character, path in the pack, size and SHA-256,
taken from FORK-021's removed manifest with sizes from the GitHub tree at
commit `ca06e063`. Files map to glyphs by character rather than by the pack's
texture CRCs, because the game clears each glyph's padding before registering
it. On the first Enhanced glyph the port reads the folder, skips any file
whose size or checksum differs (logging it), decodes the PNGs and prepares 8x
masks with the removed generator's rules, now at run time
(`enhanced_font_masks.cpp`; short glyphs' 64-texel canvases are stretched since
the 2026-11-14 small-capital baseline fix above): the red channel, authored X coordinates with at
most one native texel of overhang, oversize images fitted with a port of
Pillow's Lanczos filter, and fringe that would touch a tightly kerned
neighbour trimmed using the font's kerning table. The texture import uploads
the mask under its own cache-key flag (`enhanced_glyph`), it is always
smooth-sampled, and the texture rectangle grows a whole glyph's quad to show
ink past its width, as FORK-021 did. Glyphs without a valid file keep the ROM
bitmap. Advances, kerning and line spacing stay the ROM's.

The font loader's fork block in `textrelated.c` also registers each glyph
with its kerning index and its font's kerning table
(`portEnhancedFontsGlyph`, with a weak no-op in `libultra_shim.c`). PNG
decoding moved from `open_fonts.cpp` into `png_decode.cpp`, which also reads
8-bit RGB. The font sources build in the `ge_open_fonts` object library.
`scripts/port/enhanced_fonts_pack.py install|check --dest DIR` downloads the
pinned files from the pack's repository at that commit and checks them, for
manual installs and local tests; `audit_hud.ps1 -FontPack DIR` and
`audit_fonts.ps1 -FontPack DIR` copy a folder into the audit's isolated
`Data/FontPacks/gepd`. Sources: [masks](../port/fast3d/enhanced_font_masks.cpp),
[loader](../port/fast3d/enhanced_fonts.cpp), [file list](../port/fast3d/enhanced_fonts_list.inc),
[PNG decoding](../port/fast3d/png_decode.cpp), [renderer](../port/fast3d/gfx_pc.cpp),
[cache key](../port/fast3d/gfx_pc.h), [font registry hook](../src/game/textrelated.c),
[weak fallback](../port/src/libultra_shim.c), [setting](../port/src/video.c),
[build](../CMakeLists.txt), [pack tool](../scripts/port/enhanced_fonts_pack.py),
[tests](../scripts/port/test_enhanced_fonts.sh).

**FONT-2 checks:** `enhanced_fonts_pack.py install` fetched all 186 files and
each matched its pinned size and SHA-256. With them, a local harness (not
committed; it used the removed manifest's glyph metrics and the extracted
fonts' kerning tables) found all 186 run-time masks byte-identical to the
FORK-021 generator's recorded mask checksums, including the 15 fitted with
Lanczos and the 2 trimmed. `test_enhanced_fonts.sh` (added to the release
workflow) checks the pinned list, verification, RGB PNG decoding with row
filters, mask preparation and fitting, Lanczos resizing, the kerning trim,
quad growth and that the loader refuses a file with the wrong checksum, with
no pack files; `test_open_fonts.sh` passes with the shared decoder. The
Windows build compiles and links, and the new sources compile under the CI
Linux image's GCC 11. In 1280x720 HUD captures with the files installed,
Enhanced draws the timer, ammo, mission hints and weapon strip sharply in the
original letter shapes and places; without them it matches Original. A
1280x960 difficulty-screen capture shows Zurich Bold text replaced. Not yet
run: the Linux and browser builds, and captures beyond 720p and 960p.

**FONT-3 (2026-11-05).** **Iron Sights > System > Enhanced Fonts**
opens a page in the Options folder and the watch. It says who made the fonts,
their license, that Iron Sights does not include them, and the download's
size and source (186 files, 250 KB, GitHub Graslu/GEPDTexturePacks), then
a status line (Not installed, Incomplete: N of 186, Downloading: N of 186,
Failed: reason, Installed) and two actions. The first reads **Download**,
**Cancel Download**, **Retry Download**, **Use Original Fonts** /
**Use Enhanced Fonts** (installed: switches Fonts; see FONT-4) or, where the
build cannot download, **Check Folder Again**; the second is **Remove Enhanced
Fonts**, which asks first (the
folder's Yes/No dialog, starting on No; on the watch a second press on
**Confirm Remove**, as Reset to Default does) and sets Fonts back to Original
if it was Enhanced. Picking Download on this page is the player's consent; the
game never contacts the network otherwise. While the files are missing, the
Fonts row's Enhanced value reads **Enhanced (Get)**; choosing it applies, and
draws the ROM fonts, rather than jumping to the page, because stepping through
the values with arrows or the stick passes over it. When a download the player
started finishes with every file installed, Fonts switches to Enhanced on the
next frame (`videoStartFrame`).

The download (`enhanced_fonts_download.cpp`) runs on a detached worker
thread: for each pinned file not already valid it fetches
`raw.githubusercontent.com/Graslu/GEPDTexturePacks/ca06e063.../GoldenEye
Texture Pack/<path>` (percent-encoded), checks the size and SHA-256, writes
`<name>.part` and renames it into `Data/FontPacks/gepd/`, then writes
`SOURCE.txt` (source, commit, author, CC0). Cancel stops between files and
inside a transfer; quitting mid-download abandons it, and no partial file is
ever used. Transports (`enhanced_fonts_http.cpp`): WinHTTP on Windows (linked
as `winhttp`) and, on Linux, libcurl loaded at run time (`libcurl.so.4`, then
`libcurl-gnutls.so.4`) and, on macOS (MAC-003 Task 5,
[FORK-093](FORK-093.md)), the system's libcurl loaded at run time by its
full path, `/usr/lib/libcurl.4.dylib`; on macOS
`scripts/port/test_http_transport.sh` runs both transports against a
local fixture. Each caps a file at 1 MiB and gives short reasons (No
connection, Timed out, Secure link failed, Server error N, File too large, A
file did not match, Folder not writable). A Linux system without libcurl gets
**Check Folder Again** and the manual-install hint. Xbox has no transport;
the browser fetches through its own pump (FONT-4). `GE_FONTPACK_BASE_URL`
points the download at a local
fixture for tests and is honoured only for `http://127.0.0.1:` addresses.
`port/src/port_enhanced_fonts.c` holds the actions both menus share; the
menus' C API is `port/include/port_enhanced_fonts.h`, with weak fallbacks in
`libultra_shim.c`. Upstream-file hooks: the folder's `SHROW_INFO` (a text
line) and `SHROW_FONTACT` row kinds, the `PORT_SHEET_IS_FONTS` sheet and a
`GE_MENU=zenhanced` harness in `front.c`; the watch's `PORTWATCH_IS_FONTS` page
with hint and action rows in `port_watchpages.c`, placed before the Control
tab's pages because `options.c` tells those apart by number, so the Control
tab's `GE_WATCHPAGE` sub-page numbers move up by one (the new page is 14);
`port_options.c`'s Enhanced value text; and `videoStartFrame`. Every input
reaches the page and its actions through the existing row handling: keyboard,
mouse and gamepad in the folder and on the watch.

**FONT-3 checks:** `test_enhanced_fonts.sh` also builds
`test_enhanced_fonts_download.cpp`, which drives the engine with a fake
transport: fetching and installing, keeping valid files without fetching,
refusing a mismatched file (nothing written), cancel, a network failure,
removal and URL encoding. A 64-bit Linux build of the engine with the libcurl
transport installed all 186 files from a local server (through
`libcurl-gnutls.so.4`) and reported No connection for a closed port. The new
sources compile under the CI Linux image's GCC 11 (32-bit), and the Windows
build compiles and links. Windows captures at 1280x960, with scripted gamepad
A presses on the folder page: a download from a local fixture installed 186
files and `SOURCE.txt` and switched the text to the Enhanced fonts; a real
download from GitHub over HTTPS installed all 186; a slowed fixture showed
**Downloading: 15 of 186** with **Cancel Download**, and cancelling left
**Incomplete: 18 of 186 files** with no `.part` files; a closed port showed
**Failed: No connection** with **Retry Download**; Remove showed its dialog,
and Yes deleted every file and set Fonts back. The System page shows **Fonts:
Enhanced (Get)** and the new row, and a 1600x900 capture shows the watch page
(seven description lines, both actions, Back) fitting the face. Not covered:
the watch's armed Remove and the Linux and browser builds at run time; harness
runs never write `midas.ini`, so saving the switched setting was not seen. `scripts/port/test_ads.c`
builds `port_options.c` on its own, so it stubs `portEnhancedFontsValueText`;
FONT-3's first push failed CI's tests job at link time without it.

**Get Enhanced Fonts shortcut (2026-11-06).** At the owner's request, so
players find the download, the Options folder's top level gains a fourth row,
**4. GET ENHANCED FONTS**, under Gameplay, Control and Audio Visual. It opens
the same Enhanced Fonts page (whose text and Download action remain the
consent), and Back returns onto it. The row shows only while the build can
download and the files are not all installed: it disappears once the pack is
installed (Back then lands on the last row) and is absent where the build
cannot download (Xbox, Linux without libcurl), where System >
Enhanced Fonts still explains a manual copy. This is a deliberate exception to
keeping fork rows on the Iron Sights pages. The watch has no shortcut: its face
holds exactly nine rows (Rare's seven plus Gameplay and Audio Visual) and a
tenth would make it scroll, so the watch keeps the page under System only.
Source: `portOptionsFontsRow`, `portOptionsRowCount`/`portOptionsRowKind` and
the folder's row drawing and Back in `src/game/front.c`. Checks: 1280x960
captures of the folder showing four rows without the pack and three with it
installed, a scripted A on the row opening the page, and B returning to the
folder with the cursor on the row.

**Enhanced Fonts buttons stand out (2026-11-06).** The owner found Download
and Remove hard to spot among the description, and chose dimmed text with
boxed buttons. In the folder the six description lines draw in a lighter ink
(`PORT_SHEET_COL_NOTE`, black at 0xA0), the status line stays full ink, a blank
line follows, and the two actions draw in capitals as rounded buttons
(`portSheetDrawRoundBox`): a one-pixel ink outline 12 pixels left and right and
6 above and below the label (native 440x330 units), its left edge on the text
column with the label moved in by the padding, corner radius 6, filled
with the highlight band's ink in the same rounded shape on hover. A second
blank line separates the two buttons so their padded boxes do not touch. On
the watch the description draws in a dimmer green
(`PORTWATCH_COL_NOTE`, through the new `portWatchRowSubdued`); its actions
already sit on button plates and its font is already capitals, and the face
has no free row for the gap. Source: `src/game/front.c` (the sheet builder,
`portSheetLabel`, the sheet's row drawing), `src/game/options.c` (the watch's
row drawing), `port/src/port_watchpages.c` and `port_watchpages.h`. Checks:
1280x960 folder captures of the page plain, with Download hovered (the help
box still names it), after a scripted A (Retry Download boxed) and installed
(Use Enhanced Fonts boxed), then of the rounded, padded buttons plain, hovered
and with A on Remove opening its dialog, and a 1600x900 watch capture with the dimmed
description, a full-strength status line and the three button plates.

**Busy-server backoff (2026-11-06).** GitHub publishes no limit for
`raw.githubusercontent.com`, and since 2025 players have reported 429 answers
there, mostly from shared addresses; 186 requests in a row could meet one.
When a file's answer is 429, 502, 503 or 504, `install` now waits and asks for
that file again instead of failing: for the Retry-After the server named, or
else 2, 4, 8 and 16 seconds, five tries in all. A fifth busy answer, or a
wait over a minute, fails with **Failed: GitHub busy** and **Retry Download**
(files already installed are kept). While it waits the status line reads
**GitHub busy: retry in Ns**, counting down, and **Cancel Download** stops
the wait at once. Transports return a `Failure` (reason plus `retry_after`)
instead of a string: WinHTTP reads Retry-After as text (its numeric query
refused the header in testing), libcurl through `CURLINFO_RETRY_AFTER` (7.66
and later; older ones read as no wait). `install` takes a `Progress` (files
done, seconds left waiting) and a `Wait`, which tests replace. Source:
`port/fast3d/enhanced_fonts_download.{h,cpp}`, `enhanced_fonts_http.cpp`.
Checks: `test_enhanced_fonts_download.cpp` covers the backoff sequence, a named
wait, giving up after five tries, refusing a two-minute wait, cancelling
during a wait and the real wait's countdown and cancel. Against a local server
answering 429: the Windows game showed **GitHub busy: retry in 5s** two
seconds into a 7-second Retry-After, finished all 186 files after two 429s,
and with every answer 429 stopped after five requests on **Failed: GitHub
busy**; a 64-bit Linux build through `libcurl-gnutls.so.4` installed 186
files in 6.3 s after one 429 naming 5 seconds and gave up after five
requests and 30 s when every answer was 429.

The same file has a third transport since 2026-12-20, for RetroAchievements
([FORK-136](FORK-136.md)): `platform_request_transport()` sends a `Request`
(a URL, the caller's User-Agent and, for a POST, a body and its content
type) and returns the `Response`, any status with its body up to 8 MiB,
since that server's refusals carry their reason in the body. WinHTTP and
libcurl only; it is empty on Apple TV and in the browser. The GET transports
call the same two functions as before (`winhttp_call`, `curl_call`) with no
request, and answer as they did: `test_http_transport.sh` passes its
earlier checks and seven new ones for a request (a POST's method, agent,
type and body, a POST with no body, a GET's agent, a 401 and a 404 with
their status, a closed port, a cancel) against `http_fixture.py`'s new
`/echo` and `/refused`.

**FONT-4 (2026-11-06).** The browser downloads the Enhanced fonts too: the
Enhanced Fonts page under System, its watch page and the Options folder's
**Get Enhanced Fonts** row now appear in the browser as on Windows and Linux.
The browser has no threads, so the download became steps:
`enhanced_fonts_download::Installer` decides what to fetch, verifies and
writes each file and applies the busy-server backoff, and `install()` is now
the blocking loop over it that the native worker runs. In the browser
`portEnhancedFontsPump`, called every frame from `portEnhancedFontsFrame`,
answers its steps: each file is fetched with `fetch()` beside the game
(`EM_JS` helpers keep the answers in `Module.midasFontFetches` until the pump
takes them), busy waits are timed with `emscripten_get_now`, and Cancel aborts
the request in flight. raw.githubusercontent.com answers with
`Access-Control-Allow-Origin: *`; a fetch that fails while the browser is
online is retried like a busy answer, since a 429 without CORS headers reaches
the page only as a failed fetch. The files go to `/user/Data/FontPacks/gepd`,
inside the browser's saved storage: `web/src/font-pack-paths.ts` lets their
writes, renames and deletions schedule the storage sync
(`persistent-files.ts`) without adding them to save backups, which stay
limited to the player's own files. Everywhere, the folder is now set from the
game's root folder at start (`portEnhancedFontsSetDirectory(portRootPath(...))`
in `video.c`) instead of the launch folder, so a native game started from
another folder finds and installs its fonts beside `midas.ini`.

The page's first button, once the files are installed, reads **Use Original
Fonts** while Fonts is Enhanced and **Use Enhanced Fonts** otherwise, and
switches between them. A finished download already set Fonts to Enhanced; the
old label made it look as if a further press were needed (owner feedback).
Help: "Downloads the files named above from GitHub and uses them, or cancels,
or switches fonts."

Input: the page needs only taps on its buttons (browser touch sends cursor
motion and A in menus, as on every folder row) and the Remove dialog's
choices, answered by tapping a choice like the folder's other Yes/No dialogs;
it needs no native touch context. Not run: the touch audits, the full launcher
in a browser, and Remove in the browser game (the scripted D-pad presses did
not reach the Remove button in the probe page).

**FONT-4 checks:** the engine and download tests (unchanged, through the new
`Installer`) and the ADS test pass; the Windows game installed 186 files from a
local server after one 429 and showed **Use Original Fonts**. `bun test
src/font-pack-paths.test.ts` checks which paths persist without being backed
up. `bun run test:filesystem` (Edge, real IDBFS) gains a case: a font file
written as `.part` and renamed survives a reload, is absent from the backup
snapshot, and its deletion survives a reload; with the tracking change
removed, the same case fails. The browser game (`web_build.py video`, the
probe page with a scripted A press, Edge headless) downloaded from a local
server through one 429 with CORS (countdown, progress, then Installed with
**Use Original Fonts** and the Enhanced text), through two 429s sent without
CORS headers (retried, then installed), and from GitHub itself: each time 186
files and `SOURCE.txt` with no `.part` left and "186 of 186 files installed"
in the log, and no page errors.

**FONT-5 preparation (2026-11-06).** Release checks: the Windows package test
plants Enhanced font files (`Data/FontPacks/gepd`) in the build folder and
asserts none ships, and the Linux package checks (`test_sentry_linux.py`,
tar.gz, AppImage and Steam Deck ZIP) reject any `Data/FontPacks` path, as they
already did texture packs. The release notes written by `windows-release.yml`
and the packaged `Data/README.txt` describe the Fonts setting and the optional
download (source, size, CC0, Remove). `audit_hitmap.ps1` takes `-FontStyle`
(0 to 2) for debrief captures. The owner play-test checklist lives in the font
styles plan. Checks: `test_distribution.py` passed locally (two tests that
need GCC skipped; CI runs them); the Linux checks run in CI. Not run: Remove
inside the browser game and the full launcher (FONT-4). The owner then
play-tested the checklist and signed off the same day; FONT-5 is Done.

**Ten fetches at once (owner decision, 2026-12-10).** The download fetched
its 186 files one after another, so most of its time went on waiting for
each answer. `Installer` now hands out up to `kParallelFetches` (10) files
at once and takes their answers in any order (`Step::file` names the file,
and `Pending` says nothing can start until one answers). A busy answer stops
new fetches; once those out have answered, one wait serves them all, and
only the first busy answer of a round counts as one of the five tries, so
ten busy answers together do not use up the tries at once. `install()`
fetches on a pool of that many threads and reads answers only after every
fetch that can start has started; no fetch outlives the call. They live in
`port/fast3d/enhanced_fonts_install.cpp`, apart from the Installer, so that
`enhanced_fonts_download.cpp` stays under the file-length limit. The browser
keeps up to ten `fetch()` calls open. libcurl, loaded on first use, is now
loaded once thread-safely and set up with `curl_global_init` before any
thread fetches, as `curl_easy_init`'s own first-call set-up is not
thread-safe; WinHTTP and tvOS's NSURLSession open a session per fetch. The
desktop and Apple TV game log the time (`ge: enhanced fonts: download done
after N ms, 186 files verified, 10 at once`), and `GE_FONTPACK_PARALLEL`
(1 to 10) fetches fewer at once, to time against.

On the owner's Apple TV 4K over its own network: 20,785 ms one at a time
(`GE_FONTPACK_PARALLEL=1`) and 1,205 ms ten at once, 186 files verified
each time. Checks: `test_enhanced_fonts.sh`, whose new cases fetch 25
files with at most ten at once, wait once for three busy answers together,
let no fetch outlive a failure, and hand the browser's form fetches out of
order (the sequential backoff cases now run one at a time, as written);
the ten-at-once cases failed with one at a time, then passed, five runs in
a row and three under ThreadSanitizer with no report.
`test_http_transport.sh` passes (libcurl on macOS). The browser pump was
only syntax-checked on the Mac (no Emscripten there); CI compiles it.

**Busy rounds and prompt outcomes (2026-12-11).** Two minor findings of
TV-004's final review (FORK-123), fixed at the owner's request. With ten
fetches out, the busy answers of one round still wait once, but for the
longest Retry-After among them (a later one over a minute gives up with
**GitHub busy**), where the first one's wait used to serve them all; and a
file served after a busy answer in the same round no longer resets the
tries and the backoff, so a server that stays busy gets 2, 4, 8 and 16
seconds as written. `install()` now tells its outcome through a `Settled`
hook before its pool waits for the fetches still out: a blocking WinHTTP
read, which nothing may interrupt (Microsoft documents closing a
synchronous handle from another thread as unsafe), held a failure or a
cancel back until its timeouts ran out, up to about 50 seconds on
Windows. The download thread reports through the hook, so the page shows
**Failed** or the cancel at once; the fetches then end on that thread,
and no fetch still outlives `install()`. Source:
`port/fast3d/enhanced_fonts_download.{h,cpp}`,
`port/fast3d/enhanced_fonts_install.cpp`. Checks:
`test_enhanced_fonts.sh` adds five cases, each seen failing first (a
round's longest Retry-After, a later wait over a minute, the backoff kept
beside a served file, a failure and a cancel told while fetches that
ignore cancel still hang); all pass, and three runs under ThreadSanitizer
report nothing. Not yet run on Windows.

**Digits a pixel apart: one rect's fractions moved the next (2026-12-20).**
With Enhanced fonts on the Apple TV at 3840 x 2160, the owner saw the 1 of
"100%" in the options sheet sit lower than the 0 beside it. Measured in
screenshots of three rows, to a fraction of a pixel: the 1's bottom edge
was 1.1 to 1.2 pixels below the 0's, a 6 was 1.4 below a 0, and a 7 and a
5 agreed with each other. The cause was in the renderer, on every
platform, and not in the pack's art: the game's own `prepare` puts the
bottoms of the 0 and the 1 within 0.06 of a mask row of each other.

- **Cause.** Scaled text sends each glyph's rect its sub-quarter corner
  fractions (G_NOOP tag 0x59, `portRectPreciseTag`), which `gfx_pc.cpp`
  keeps in `s_GeRectFrac` for that one rect. A mask whose ink passes its
  glyph's width makes its rect precise with no tag (the quad growth
  above), and such a rect was then drawn with the fractions the last
  scaled glyph had left. The Zurich Bold 1 and 6 have such masks; the 0, 5
  and 7 do not. The Files screen's button labels are scaled, and they
  leave (0.797, 0.594, 0.594, 0.406) of a U10.2 unit: in every screen
  opened after it those glyphs sat 0.97 of a pixel low and 1.3 right at
  2160 lines, until other scaled text was drawn.
- **Fix.** `rect_fractions::take`
  ([rect_fractions.h](../port/fast3d/rect_fractions.h)) starts both rect
  paths (`gfx_dp_texture_rectangle`, `gfx_dp_fill_rectangle`): a rect with
  no tag clears the fractions, so they are the tagged rect's alone.
- **Validation** (Mac build, hidden, 3840 x 2160, the Graphics page with
  the Apple TV game's settings and HD pack). Opened directly, with no
  scaled text drawn first, the page had the digits level (the 1's bottom
  at 948.1, the 0's at 947.9). Started with the Files screen's fractions
  in place, through a switch that was removed again, the build before the
  fix drew the 1 from 878.5 to 948.9 and the 6 from 745.6 to 818.2, where
  the Apple TV had them at 878.6 to 948.9 and 745.7 to 818.2, with the 0,
  5 and 7 unmoved. With the fix the same start gives the picture of the
  page opened directly: 0 of 8,294,400 pixels differ. The Files screen
  (but for its build time) and the Aiming and Movement page are the same
  before and after. The harness opens one screen a run, so the Files
  screen followed by the options was not captured; the owner looked at
  the build of commit 624dd900 on the Apple TV on 2026-12-20, asked to
  reach the Graphics page through the Files screen, and said it "looks
  great". Two cases in
  `test_enhanced_fonts.cpp` hold the rule, and `test_enhanced_fonts.sh`
  fails if `gfx_pc.cpp` reads the pending flag any other way.
- **Cost** (`bench.py run --smoke --hidden` on the Mac, three runs each,
  commit 624b4308 in its own tree against the fix): cradle-fight 957 and
  955 frames a second, dam-walk 1318 and 1358, temple-4p 1140 and 1159,
  each inside the runs' own range of 1 to 6 %. No profile: `GE_PROFILE`
  is Windows code.
- **Still the pack's art.** Its Zurich Bold digits are drawn on two
  canvases (0, 1, 2, 4, 5, 7 and 8 on 64 x 128; 3, 6 and 9 on 64 x 96),
  the ROM gives 1, 4, 5 and 7 a cell of 11 rows that starts a row below
  the 12-row cell of the others, and `prepare` fits each image to its own
  cell. So each digit has its own vertical scale: the fitted 0 is 90.3
  mask rows tall, the 1 86.2 and the 6 88.3, and the 0 stands about 4
  pixels taller than the 1 at 2160 lines. That is unchanged.

**On the `upstream-1.1.0` branch (FORK-148, UPS-005 Task 3, 2026-12-30):**
upstream's HD Font (Video > HD Font, `[display] hd_font`) draws the game's
text from the player's own `.ttf` or `.otf` files, and Fonts stays beside it
on Iron Sights > System.

- **One system draws a letter.** Both hang on the same ROM glyph, and with
  files present both grew its rectangle. `ge_glyph_field` and `ge_glyph_mask`
  (`port/fast3d/gfx_texture.inl`) are now the only places that look a letter
  up for Fonts, and both ask [glyph_source.h](../port/fast3d/glyph_source.h)
  first: a letter the player's file has is its alone, in the rectangle, the
  upload and the cache key. A letter the file lacks, and the infinity sign
  (FORK-100), are drawn as Fonts says. `portFontTag` names a glyph only when
  it is one of the font's 94; the infinity sign is not, and its distance from
  the table could have named any letter.
- **A damaged file cannot take the game down.** stb_truetype follows a file's
  offsets unchecked. [port_font_check.inl](../port/src/port_font_check.inl)
  checks the tables before the file is opened and each letter before it is
  drawn, the file's buffer has clear room after it, and a CFF outline's
  buffer ends with the file (`STBTT_cff_size`, one marked edit in the
  vendored header). `test_port_fonts.sh` builds a TrueType and an OpenType
  font, checks 93 letters and the missing one, and reads 2,000 damaged copies
  of each at both widths under AddressSanitizer; the workflow runs it. With
  the check taken out the same run overflows the stack. 600 damaged copies
  each of Arial Bold, Verdana and an OpenType font on the laptop were also
  refused or read safely.
- **Where.** Windows, Linux and the Mac. On an Apple TV and in the browser
  a player cannot put a file in the folder, so the row is left out of both
  menus and no file is looked for. The help of each row names the other.
- **An outline of a name or a chat line** uses the file's outline pictures
  only when the file has every letter of the text; else the copies, which
  outline whatever is drawn.
- **Pictures** (hidden 1280x720 runs, 32-bit Windows): the folder's Video and
  Controls pages with their side tabs, the watch, the HUD in Dam and
  four-player Temple, each with Fonts at Original and Enhanced. Without files
  every scene is the picture from before the merge, but for the Video page's
  new row and up to 577 pixels of the opening watch by at most 9 of 255, which
  differ between runs of one build. With files the picture is the same under
  both Fonts choices. HD Font off with files present is the picture without.
  A font without a `q` drew the ROM's or the pack's `q` among its own letters.
