# FORK-050 — Open assets and sharp text plan

**Status:** Plan, repository rule and vendored assets; the owner accepted the plan
with its recommended decisions on 2026-11-05. The assets repository
[`pRizz/iron-sights-assets`](https://github.com/pRizz/iron-sights-assets) was
created the same day with its license, rules, roadmap, CI and Bright Builds
Rules (OPEN-1), and
released the parametric title font as v0.1.0 after the owner's review (OPEN-2),
then v0.2.0 with comparison-informed refinements and v0.3.0 with taller small
capitals after the owner's Sharp Fonts play-test (OPEN-4). v0.4.0
(2026-11-06, OPEN-5) adds the body font, drawn in code as variable-width
strokes and approved by the owner after play-tests, and a generator fix that
also rebuilds the title font's atlas. Iron Sights first vendored v0.2.0
(OPEN-3), then v0.3.0, and now vendors v0.4.0:
`scripts/port/update_open_assets.py` fetches a tag, checks every download
against the release's SHA256SUMS and copies the LICENSE and each font's
`atlas.png` and `metrics.json` (title and body) byte for byte into
`port/fast3d/open_assets/` with a `manifest.json` of checksums (`--verify`
rechecks offline; `.gitattributes` keeps the folder byte-exact).
`test_open_assets.py` runs in the release workflow, `build-inputs.json` records
the release, Windows and Linux packages ship `Open-Assets-LICENSE.txt`, the
browser site lists it, and THIRD_PARTY_NOTICES describes it. The renderer that
draws it is FORK-051 (OPEN-4), the Fonts setting's Iron Sights choice
(Original by default).

[open_assets_plan.md](../scripts/port/open_assets_plan.md) plans original,
MIT-licensed fonts to replace the ROM's glyphs, and a renderer that draws them
sharply at any resolution. It follows the removal of every bundled third-party
art set (FORK-021, FORK-033, FORK-047). The plan covers provenance rules
(drawn from scratch, never traced from the ROM or any pack or copied from their
outlines, coordinates, pixels or metrics, no ROM-derived data in the assets;
local comparison with the game's glyphs allowed since 2026-11-05), a hybrid
layout (a separate MIT assets repository as the source
of truth, its built outputs vendored here at a pinned, checksummed version), a
parametric title font and a body font (planned as hand-drawn; OPEN-5 drew it
in code as variable-width strokes), and a renderer that keeps the
game's glyph pipeline but swaps ROM bitmaps for MSDF atlas cells through a glyph
registry and a new `SHADER_OPT_MSDF` shader bit, behind a Sharp Fonts setting
with the ROM fonts as fallback. It also records the owner's intent to grow the
repository into other original game assets later, and to let other projects
use them, including a deferred exporter that builds an emulator texture pack
from the player's own ROM. Milestones OPEN-1 to OPEN-6 are listed with a
status table.

Accepted decisions: the assets repository is `pRizz/iron-sights-assets`
(public, MIT), Arimo (Apache-2.0) is a
development-only body-font placeholder that never ships, the renderer uses MSDF,
Sharp Fonts (now the Fonts setting's Iron Sights choice) defaults to off
until both fonts exist and the owner has play-tested them (on 2026-11-06,
with both done, the owner kept Original as the default instead), and the
emulator exporter (OPEN-6) is deferred. `AGENTS.md`
now sends work on fonts, text rendering and original assets to the plan and its
provenance rules, as it does for the web target.

`scripts/port/compare_open_font.py` (local review only) reads the game's glyph
bitmaps from the decompilation's `assets/font/font*.c` (kerning table, 94
six-field character entries with signed baselines, 8-bit glyph rows padded to
multiples of 8 bytes with one extra row) and an open TrueType font, scales the
open glyphs to the game's cap height and baseline, and writes a sheet of four
panels per character (game, ours, overlay with overlap in red, difference in
red) with each glyph's overlap share. It writes only to the ignored
`build_win/font-compare/`. A few game character slots hold special symbols
rather than their ASCII characters (`@` and `\` in Bank Gothic), so those rows
do not compare like for like. The first sheet, Bank Gothic against title font
v0.1.0, gave a mean overlap of 34%; at 8-pixel capitals a one-pixel offset
moves the share a lot, so it is a rough guide.

**Sources:** [plan](../scripts/port/open_assets_plan.md), [repository rules](../AGENTS.md),
[comparison tool](../scripts/port/compare_open_font.py),
[vendored assets](../port/fast3d/open_assets/manifest.json),
[update script](../scripts/port/update_open_assets.py),
[tests](../scripts/port/test_open_assets.py),
[release inputs](../scripts/port/release_inputs.py), [Windows](../scripts/port/package_windows.py)
and [Linux](../scripts/port/package_linux.py) packaging, [browser
notices](../web/tools/build-site.ts),
[notices](../tools/THIRD_PARTY_NOTICES.txt), [release
workflow](../.github/workflows/windows-release.yml).
**Checks (OPEN-3):** the vendored files verify against their manifest; the open
asset tests (4), the distribution test (now requiring the license) and the web
package's 209 tests pass, and the standards check reports no findings.
**Checks:** documentation only; no build or render regeneration needed.
