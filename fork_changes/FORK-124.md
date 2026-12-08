# FORK-124 — README download buttons

**Status:** Implemented on 2026-12-08 on a branch, not yet on `main`; not yet
seen on GitHub's rendered README page.

**Inherited behaviour:** Upstream's README has no download section. Before
this entry, the fork's README put one bold Windows link under "Download and
play", below the video and the version notes, with the other platforms in
paragraphs further down.

**Now:** A Download section sits right under the README's first paragraph.
It shows six image buttons, three to a row, each 260 px wide:

| Button | Links to | Why this file |
| --- | --- | --- |
| Windows | `Iron-Sights-windows-x86.zip` | keeps suspend points, runs on 32- and 64-bit Windows |
| macOS | `Iron-Sights-macos-arm64.dmg` | the only Mac build |
| Linux | `Iron-Sights-linux-x86_64.AppImage` | needs no 32-bit libraries, so it starts on a stock distribution |
| Steam Deck | `Iron-Sights-steamdeck-i686.zip` | keeps suspend points; SteamOS carries the 32-bit libraries Steam needs |
| Browser | `https://prizz.github.io/Iron-Sights/` | the GitHub Pages build (FORK-024) |
| Apple TV | no link | greyed, "Coming soon" (FORK-123) |

Each package link is `releases/latest/download/<file>`, which GitHub serves
from the newest release while the file keeps its name. A centred "Other
builds" line under the buttons links the remaining packages (Windows x64,
Linux x86_64 tar.gz, both i686 Linux packages, Steam Deck 64-bit) and the
release page. A sentence says every download needs the player's own ROM and
points to the renamed "Install and play" section, which keeps the
per-platform instructions, now starts with a "Windows:" label, and ends with
an Apple TV line. That line says the tvOS build will be built by its owner on
their own Mac and never downloaded, as the Apple TV plan decided (no App
Store distribution, 2026-11-15), so the button is not a promise of a file.

The buttons are SVG files in `.github/readme/` (`/docs/` is ignored: the
docs live in the private repo), written by `scripts/port/readme_buttons.py`,
which `scripts/port/make_brand_art.py` (FORK-059) calls. Each is a flat
260 x 70 rounded rectangle in GitHub's button green `#1f883d` (Apple TV:
grey `#6e7781`) holding the platform's logo in white, its name in Inter
SemiBold 22 px and a detail line in Inter Regular 12 px, both white (4.5:1
and 4.6:1 contrast). The text is turned into outlines with fontTools, with
Inter's GPOS kerning, because an SVG shown through `<img>` cannot load a
font; Inter comes from the same pinned Google Fonts commit as Black Ops One.
The logos are copied path for path from pinned, checksummed files:

| Logo | Source | Licence of the drawing |
| --- | --- | --- |
| Windows | Bootstrap Icons 1.13.2 `windows.svg` | MIT |
| Apple (macOS button) | Simple Icons 16.40.0 `apple.svg` | CC0 1.0 |
| Tux (Linux) | Simple Icons 16.40.0 `linux.svg` | CC0 1.0 |
| Steam Deck | Simple Icons 16.40.0 `steamdeck.svg` | CC0 1.0 |
| Apple TV | Simple Icons 16.40.0 `appletv.svg` | CC0 1.0 |
| Browser | Bootstrap Icons 1.13.2 `play-circle-fill.svg` | MIT |

Each SVG names its logo's source, licence and copyright in a comment. Simple
Icons removed Microsoft's logos in November 2024 (its PR #10019, citing
Microsoft's trademark terms), so Windows comes from Bootstrap Icons. The
packs' licences cover only their drawings: the logos remain their owners'
trademarks, and using them was the owner's decision (2026-12-08) after the
trademark terms were laid out (Microsoft and Apple allow their logos only
with permission; Valve's branding is for games on Steam; Tux is free with
credit). A small credit line under the README's ROM note names each owner,
credits Tux to Larry Ewing and The GIMP, says Iron Sights is not affiliated
with or endorsed by them, and names the two icon packs. Earlier on the same
day the buttons were dark olive PNGs with gold Black Ops One text and our own
glyphs instead of logos; the owner chose a plain font and the GitHub green.
A GitHub README cannot use CSS, so image links are the only way to get large
buttons; the green reads on GitHub's light and dark themes alike.

`scripts/port/test_readme_downloads.py` (standard library only) fails when
a README download link names a file that `gh release create` in
`windows-release.yml` does not upload, when an uploaded player package has no
README link, when a button image is missing or not recorded in
`brand-art.sha256`, when the trademark credit line is missing an owner, or
when the Apple TV button sits inside a link.
CI runs it through `test_steam_art.py`, which imports its test case.
`windows-release.yml` is a hand-gallery render input, so a new step there
would have left the gallery stale, and `bright-builds-checks.yml` is
managed upstream.

**Sources:** [README](../README.md),
[generator](../scripts/port/make_brand_art.py),
[button drawing](../scripts/port/readme_buttons.py),
[link check](../scripts/port/test_readme_downloads.py),
[buttons](../.github/readme/), [brand-art test](../scripts/port/test_steam_art.py).

**Validation (2026-12-08, Windows, Pillow 12.0.0, fontTools 4.68.0):** the
generator rewrote every earlier brand-art output byte for byte, wrote the six
SVG buttons and their checksums, and wrote identical files on a second run.
The buttons were viewed in the browser pane over white and over GitHub's
dark background. `test_readme_downloads.py` passes its 6 tests.
`test_steam_art.py` passes 38 of 39 on Windows (its 33 and the 6 it
imports); the failing one,
`test_two_installs_keep_two_entries_and_two_artwork_sets`, compares a Linux
desktop entry's path and fails on Windows without this change too. CI runs
it on Linux. Release asset names were checked against build 618.1's assets.
The commit hook found the hand gallery stale from deferred inputs that
earlier commits had changed (none of this entry's files is a render input),
so it was regenerated with this worktree's own build: both passes verified
108 cases and 38 icons with 0 changed image cells; only the source
fingerprint moved.
