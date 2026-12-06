# FORK-100 — Number Format: grouped ammo counters, 7k+ and the Infinite Ammo sign

**Status:** implemented on 2026-11-28 at the owner's request, together with
Ammo Capacity (FORK-099), and built for Windows into the main
`build_win/IronSights.exe`. The owner's first play-test found the infinity
sign fine with the Original fonts but pixelated under Enhanced, which the HD
sign below fixes; the owner approved the HD build after a second play-test
the same day. Linux, Steam Deck, macOS and browser builds not run locally.

Inherited behaviour: the HUD and watch ammo counters print the magazine and
reserve with `"%d\n"` (`gunDrawHudInteger`, `gunfire.c`), so 4000 reads
`4000`; the original caps never pass 800, so no counter was longer than three
digits. The Infinite Ammo cheat refills the reserve to its cap every frame
(`lv.c`) and the counter shows that number.

**Gameplay > Iron Sights > HUD Additions > Number Format**
(`[display] number_format`, default 0 = System) offers System, 1,000, 1.000,
1 000, 1'000 and 1000:

- **System** reads the operating system's region once, while the fonts load
  (`load_font_tables`, so never during play), through
  `port/src/port_number_locale.c`: Windows' user locale
  (`GetLocaleInfoEx`, `LOCALE_STHOUSAND` and `LOCALE_SGROUPING`), the browser's
  `Intl.NumberFormat` (`formatToParts`), and on Linux, Steam Deck and macOS the
  POSIX locale named by `LC_ALL`, `LC_NUMERIC` or `LANG` through a private
  `newlocale` (`nl_langinfo_l` on glibc, `localeconv_l` on macOS). The
  process's global locale is never changed, since `setlocale` would change how
  `midas.ini` and the game read decimal points. An unset or C/POSIX locale, or
  a failed call, gives 1,000. Grouping follows the region, so India reads
  12,34,56,789. A macOS app opened from the Finder usually has no `LANG` and so
  gets 1,000; reading `CFLocale` instead is not done (it would need
  CoreFoundation linked into the macOS build).
- The ROM fonts have only ASCII (0x21 to 0x7E), so a region's separator is
  drawn with the nearest glyph: comma, period, apostrophe (also for the Swiss
  ’), the comma for one the fonts cannot draw (the Arabic ٬ included), and for
  a space of any width (U+0020, U+00A0, U+202F, U+2009; French, Nordic, Czech)
  the new thin group space below, since the game's 5-texel space splits the
  number in two. Regions whose digits are not Latin (Arabic-Indic, Devanagari)
  keep Latin digits with their separator: the fonts have no others.
- A counter above 7,000 reads **7k+** (`PORT_HUD_COUNT_LIMIT`), so the
  longest counter is five characters ("7,000"). "7k+" is the same in every
  region: the game has English text only, so there is no translation to take
  a regional abbreviation from.
- With the Infinite Ammo cheat on (solo, or Unlimited Ammo in multiplayer),
  the **reserve** shows an infinity sign; the magazine keeps its number,
  since reloads still happen.

**Extra glyphs** (`port/include/port_text_extra.h`,
`port/src/port_text_extra.c`): the text renderer draws two bytes the ROM
fonts have no glyph for, which it drew as a space before (FORK-049's guard
for unknown bytes):

- 0x7F is an infinity sign in the HUD font (Bank Gothic), a 13 by 5 I8
  bitmap drawn from scratch by `scripts/port/make_infinity_glyph.py` (a
  stroked lemniscate of Gerono, supersampled; standard library only; `--check`
  fails when `port/src/port_text_infinity.inc` is stale). It sits at the
  font's small-capital height on the digits' baseline and kerns in the digits'
  class (0). No ROM pixel is in it, as the open assets plan requires. The
  body font (Zurich Bold) still draws 0x7F as a space.
- 0x1F is a 2-texel gap in any font: the thin group space.
- **HD sign (2026-11-28, after the owner's play-test):** the 13 by 5 bitmap
  looked pixelated beside the Enhanced pack's smooth digits. The open (Iron
  Sights) and Enhanced registries take only 0x21..0x7E (`open_fonts.cpp`,
  `enhanced_fonts.cpp`), and the Enhanced pack cannot gain a glyph (the fork
  never hosts or changes its files), so the generator also draws the sign as
  an 8x mask over the padded bitmap (128 by 40, at the Enhanced digits'
  stroke of about 1.375 texels and their peak of 210), and the renderer draws
  that mask in place of the bitmap whenever Fonts is Enhanced or Iron Sights.
  `port/fast3d/hd_glyphs.{h,cpp}` holds fork-drawn masks keyed by their
  ROM-sized pixels (`portHdGlyphRegister`, called by `portTextExtraLoad` from
  `load_font_tables`; a weak no-op in `libultra_shim.c` for headless builds),
  and `gfx_pc.cpp`'s `ge_glyph_mask` asks it after the Enhanced registry at
  the three places that already drew Enhanced masks: the I8 upload, the
  texture cache key and the quad growth with its half-texel border, so the
  sign takes exactly the Enhanced masks' path. The Original fonts keep the
  bitmap. Under Iron Sights the mask stands beside MSDF digits: smooth, but
  drawn in the ROM glyph's cell rather than placed by the open font's
  metrics. A true Iron Sights glyph would need the external
  `iron-sights-assets` title font and a new vendored release
  (`port/fast3d/open_assets/manifest.json`).
- **Hooks** (`src/game/textrelated.c`, all inside `#ifndef TARGET_N64`):
  `textRender`, `textRenderOutlined` and `textMeasure` ask
  `portTextExtraGlyph` before their space test and draw or measure the sign
  through the unchanged `textRenderGlyph` / `textRenderGlyphOutlined`, then
  kern the next glyph as a digit; the thin space moves the pen as the space
  does, by its own width. `load_font_tables` calls `portNumberFormatInit`.
  `gunfire.c`'s `gunDrawHudInteger` formats through `portHudCountText`, and
  the four reserve calls (HUD right and left, watch NTSC and PAL) pass
  `PORT_HUD_RESERVE(reserveammo)`, which is `portHudReserveCount` (the
  `PORT_HUD_COUNT_INFINITE` value while `CHEAT_INFINITE_AMMO` is on) and the
  plain value on N64. The mission timer's single digits, the only other
  `gunDrawHudInteger` callers, are unchanged.

**Settings plumbing:** `port_options.c` (ENUM after Ammo Capacity),
`joy_port.c`'s option dispatch, the folder's HUD Additions rows (`front.c`)
and the watch's (`port_watchpages.c`), help in `port_option_help.c`,
`tools/midas_ini_help.txt`, the default `midas.ini` writer (`video.c`) and
README.md. `lp64_equiv_profile.py`'s `all` profile sets `number_format=2`.

**Input:** an ordinary option row, so keyboard, mouse, gamepad and browser
touch adjust it as they adjust the other HUD Additions rows.

**Load before play:** the region is read while the fonts load. The sign's
16 by 5 texture uploads on its first draw, like each ROM glyph's: a cheat is
set before a mission, so that is normally a stage's warm-up frames.
`late_load_audit.py --stage dam --no-pack --env GE_CHEATS=invuln,invis,guns`
logged no 16x5 upload during play; the same audit shows the cheat message's
ROM glyphs uploading during play (8x7, 1 to 9 µs each), inherited behaviour
that this change does not alter. The HD mask is copied into the renderer's
registry while the fonts load and uploads (128 by 40, no decoding) on its
first draw like an Enhanced mask; that audit ran before the HD sign existed.

**Sources:** [formatting rules and setting](../port/src/port_number_format.c)
([header](../port/include/port_number_format.h)),
[region probe](../port/src/port_number_locale.c)
([header](../port/include/port_number_locale.h)),
[extra glyphs](../port/src/port_text_extra.c)
([header](../port/include/port_text_extra.h)),
[HD glyph registry](../port/fast3d/hd_glyphs.cpp)
([header](../port/fast3d/hd_glyphs.h)),
[glyph generator](../scripts/port/make_infinity_glyph.py); tests
[test_hd_glyphs.cpp](../scripts/port/test_hd_glyphs.cpp) (built by
`test_enhanced_fonts.sh`),
[test_number_format.c](../scripts/port/test_number_format.c) (included through
`test_reload_speed.c` by `test_ads.c`) and
[test_text_extra.c](../scripts/port/test_text_extra.c) with
[its harness](../scripts/port/test_text_extra.sh) (run by `test_ads.sh`).
`audit_hud.ps1` gained `-Ammo N` (the `GE_HUD_AUDIT_AMMO` fixture in
`port_hud_audit.inl`: N rounds in the audited gun's reserve, without the
guns cheat), `-AmmoCapacity` and `-NumberFormat`.

**Checks:** in the `goldeneye` image, `test_text_extra.sh` passes at 32 and
64 bits (the sign's and thin space's measured widths, the plain and outlined
pens moving exactly as measured, the HUD font loading the sign's bitmap and
the body font not, and `portTextExtraLoad` handing the renderer the HD mask
keyed by those pixels). `test_enhanced_fonts.sh` passes with
`test_hd_glyphs.cpp` (registration by address, the 128 by 40 mask and its
ink width, the Enhanced quad growth leaving the sign's extent, refused empty
input). `test_number_format.c` passes at both widths inside the
`test_ads.c` binary: separators, every choice, India's grouping, negatives,
truncation, 7,000 against 7,001, the infinity value, System from a fixture
region and the C-locale fallback, and the menu choices. `test_ads.sh` passes
end to end at both widths (with `test_dyn.sh` and `test_text_extra.sh`), after
the same change fixed `test_graphics.c`'s stale HDR launch expectation
(FORK-082), which had stopped it at line 130 since `b9137b01`.
`test_harness_widths.sh`, `test_settings_placement.py`,
`settings_placement.py` and `bright-builds-check.ts all` pass; the
`test_lp64_equiv*.py` cases that ran on Windows pass (the others need a POSIX
shell). The Windows build has no warnings. `audit_hud.ps1` captures at
960x540 (reviewed, then deleted): Infinite Ammo shows `30 ∞`; 4000 reads
`4,000`, `4.000` and `4 000` with the thin gap; 7000 reads `7.000`; 9000 reads
`7k+`; in four-player Temple `7,000` fits player 1's quadrant clear of its
name label. After the HD sign: Original still draws the bitmap, and
Enhanced (with the owner's installed pack copied into the audit folder) and
Iron Sights draw the smooth mask, at 960x540 and, for Enhanced, at 1920x1080,
where it is as crisp as the pack's digits; `4 000` under Enhanced keeps its
thin gap. `gfx_pc.cpp` and `hd_glyphs.cpp` are strict hand-gallery inputs:
the gallery was regenerated with the HD build with no changed image cells,
and `hand_gallery.py verify` passes.

**CI fix (2026-11-29):** the first commit (`c42f0246`) broke four CI legs on
`main`, none of which its local checks ran. The browser build: the
`EM_ASM_INT` script in `port_number_locale.c` is a macro argument, and its
`var g1 = ..., g2 = ...` comma split it, so clang read the rest as C; the
declaration is now two statements, and the script's strings use double
quotes (`''` is an empty character constant to the preprocessor). The
64-bit gate and link legs: the POSIX probe's `strncmp` and `strncpy` had no
prototype (the tree's `include/string.h` declares neither), which
`unprototyped --check` refused and `lp64_lto.py check` reported as a return
type mismatch against `src/str.c`; that branch now includes `<str.h>`, as
`port_options.c` does (the Windows and browser branches call neither). The
harness legs (Linux and macOS): `test_lp64_typed_ammo.c` includes
`gunfire.c` whole and had no stub for its new `portHudCountText` and
`portHudReserveCount` calls, so `test_lp64_typed_reads.sh` failed to link;
it now stubs both (plain decimal, reserve as given). Checked locally: the
pinned-SDK `web_build.py video --callback-types` builds and links (366 of
366 audited), and in the x86_64 container `lp64_diagnostics.py gate`
(371 and 414 files, 0 failed), `narrowing --check`, `unprototyped --check`
(3 allowed calls, none here), `lp64_pointer_types.py check` and
`test_lp64_typed_reads.sh` pass; `lp64_casts.py check` and
`lp64_overlays.py check --no-defects` pass on Windows. The `lto` and
`lto-video` trees built as CI builds them, and `lp64_lto.py check` reports
15 mismatches, all allowed. Not run locally: the MinGW gate tree (no MinGW
SDL headers in the local image) and the macOS harnesses; CI covers both.
The review gallery was regenerated with this worktree's build: 0 changed
image cells.

**Render performance** (the text loops, the counter formatting and
`gfx_pc.cpp`'s glyph lookups run every frame): `bench.py run --smoke` on
2026-11-28 (i7-10870H, RTX 3070 Laptop, 1920x1080 visible, quiet machine)
compared `stock.py` builds of `4716366d` (before) and of this change's own
commit before it was rebased onto `c3c39fb2`, a macOS-only `video.c` change
(after), so both carry the same harness hooks. Every change is within the runs' own
range or in the after build's favour: default preset Cradle 559 → 566 fps
(render 1.26 → 1.22 ms), Dam 897 → 891 fps (0.65 → 0.64 ms), four-player
Temple 656 → 667 fps (1.23 → 1.19 ms); matched preset Cradle 799 → 796 fps
(1.11 → 1.11 ms), Dam 1269 → 1279 fps (0.60 → 0.59 ms), Temple 855 → 860
fps (1.13 → 1.12 ms); run-to-run ranges 1 to 9%. One profiled run of each
(matched Cradle, `GE_PROFILE`, `bench_profile.py`): no text, HUD or glyph
function appears in either profile, and the largest inclusive differences
are within ±0.13 ms in system DLLs and the renderer, mostly lower in the
after run. The smoke scenarios do not turn on Infinite Ammo, Enhanced or
Iron Sights, so the HD mask's draw is not in them; it is one 128 by 40
texture and one hash lookup per glyph that is not an MSDF glyph. A first
smoke attempt was discarded: another session rebuilt the shared
`build_win/IronSights.exe` from its own checkout while the benchmark ran,
so the after builds were then made with `stock.py` in their own folders.

Not run: the region probe on Linux, macOS and the browser (only the Windows
probe ran, with this machine's region), the comparison runs of the `all`
profile, and the browser runner's Render ms (no local browser build).
