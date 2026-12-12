# FORK-124 — README download buttons

**Status:** README buttons on `main` since 2026-12-08 (`e7a8f78d`), seen on
GitHub's rendered README page. Release-note buttons on `main` the same day
(`ea150597`); first shown on release build-630.1, where all six images loaded
and each download link answered with GitHub's redirect to its file.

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
| Apple TV | [`scripts/port/tvos.md`](../scripts/port/tvos.md) | no download: the builder's guide, "Mac · Apple dev account" (FORK-123) |

Each package link is `releases/latest/download/<file>`, which GitHub serves
from the newest release while the file keeps its name. A centred "Other
builds" line under the buttons links the remaining packages (Windows x64,
Linux x86_64 tar.gz, both i686 Linux packages, Steam Deck 64-bit) and the
release page. A sentence says every download needs the player's own ROM and
points to the renamed "Install and play" section, which keeps the
per-platform instructions, now starts with a "Windows:" label, and ends with
an Apple TV line. That line says the tvOS build is built by its owner on
their own Mac and never downloaded, as the Apple TV plan decided (no App
Store distribution, 2026-11-15), so the button opens the builder's guide,
not a file.

The buttons are SVG files in `.github/readme/` (`/docs/` is ignored: the
docs live in the private repo), written by `scripts/port/readme_buttons.py`,
which `scripts/port/make_brand_art.py` (FORK-059) calls. Each is a flat
260 x 70 rounded rectangle in GitHub's button green `#1f883d` (a button
marked unavailable is grey `#6e7781`; none is now) holding the platform's logo in white, its name in Inter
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
| Download cue | Bootstrap Icons 1.13.2 `download.svg` | MIT |
| Opens-a-page cue | Bootstrap Icons 1.13.2 `box-arrow-up-right.svg` | MIT |

A 20 px cue on the right, inset 19 px like the logo on the left and
centred, says what a button does: a download tray on Windows, macOS, Linux
and Steam Deck, an arrow out of a box on Browser and Apple TV, which open a page
and download nothing. Its thin
strokes keep it secondary to the logo and name. `readme_buttons.py` measures
each text line, with kerning, and refuses to draw a button whose text comes
within 8 px of the cue; the widest line, "Steam Deck", ends 27 px short of
it. The owner asked for the cue on 2026-12-08 and chose the tray from a
preview beside arrows in thin circles. Without a cue the code writes the
earlier buttons byte for byte.

Each SVG names its logo's source, licence and copyright, and its cue's
pack, in a comment. Simple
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
when the Apple TV button does not open the builder's guide. For the release notes it fails
when a button names a file the release does not upload or one the README's
buttons do not offer, when an image is not at the release's commit or not
recorded in `brand-art.sha256`, when a download is not at the release's tag,
when the newest-build disclosure, an owner's credit or the Apple TV button's
link to the guide at the release's commit is missing, or when the workflow no longer puts the buttons at
the top of the notes. CI runs it through `test_steam_art.py`, which imports
its test case, so the release workflow (a hand-gallery render input) needs
no test step of its own, and `bright-builds-checks.yml` is managed upstream.

**Release notes:** each release made by `windows-release.yml` opens with the
same six buttons, written by `scripts/port/release_buttons.py TAG COMMIT
OWNER/REPO` (standard library only, since the release job has no fontTools)
into `buttons.md`, which the notes step puts above "What's new in this build"
(owner's request, 2026-12-08). A release's notes cannot use the README's
relative paths, so each image is
`raw.githubusercontent.com/<repo>/<commit>/.github/readme/<stem>.svg` at the
release's own commit; GitHub serves those as `image/svg+xml`. Each download
button links `releases/download/<tag>/<file>` and not `latest`, so an older
release keeps offering its own build. The Browser button still opens the
Pages site, which always runs the newest build; the owner kept it with a
disclosure, so a line under the buttons says the download buttons fetch this
build and the Browser button always plays the newest one. The Apple TV
button opens the builder's guide at the release's commit
(`github.com/<repo>/blob/<commit>/scripts/port/tvos.md`). The notes
carry their own copy of the trademark credit line. The download buttons
offer the same four files as the README's; the release's other packages stay
under Assets, and the existing "Download and install" text is unchanged. The
notes file is now written as UTF-8 explicitly, for the credit line's ®.

**Sources:** [README](../README.md),
[release notes buttons](../scripts/port/release_buttons.py),
[release workflow](../.github/workflows/windows-release.yml),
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

**Validation, release notes (2026-12-08, Windows):**
`test_readme_downloads.py` passes its 11 tests. `release_buttons.py` was run
with a sample tag and commit and its output read: six images at the commit,
four downloads at the tag, the Pages link, the unlinked Apple TV button and
the credit line in UTF-8. Changing `windows-release.yml`, a deferred render
input, made the hand gallery stale, so it was regenerated again with this
worktree's own build: 108 cases and 38 icons verified, 0 changed image
cells.

**Validation, cue (2026-12-08, Windows, Pillow 12.0.0, fontTools 4.68.0):**
`make_brand_art.py` redrew the five buttons with a cue; Apple TV's button and
every other output it owns came out byte for byte. It also rewrote the four
tvOS Top Shelf PNGs from FORK-123's commit `04cad2b4` with different bytes,
which were not taken: those images and their checksums stay as committed,
since their text drawing differs between that commit's machine and this
one. The preview was viewed in the browser pane over white and GitHub's dark
background. `test_readme_downloads.py` passes its 12 tests, the new one
checking that each button shows the right cue; `test_steam_art.py` fails
only `test_two_installs_keep_two_entries_and_two_artwork_sets`, as before.
The commit hook found the gallery stale from deferred inputs of `04cad2b4`
(none of this change's files is an input), so it was regenerated with this
worktree's own build: 108 cases and 38 icons verified, 0 changed image cells.

**The Apple TV button opens the guide (owner decision, 2026-12-11).** With
TV-005's builder's guide done (FORK-123), the Apple TV button is no longer a
grey "Coming soon": it is green, carries the opens-a-page cue, and its
detail line says what a builder needs, "Mac · Apple dev account" (140 of the
147 px beside the cue; the owner asked that the button flag the developer
account). In the README it links `scripts/port/tvos.md`, and in each
release's notes the guide at that release's commit; its alt and hover text,
and README's Apple TV paragraph, say it needs a Mac with Xcode and an Apple
developer account (the owner's is in the paid program; a free account's
seven-day signing is untried). `release_buttons.py` gained the `GUIDE`
target. Validation: `readme_buttons.render` run on the Mac with fontTools
4.69.1 and the pinned Inter and icons redrew the other five buttons byte
for byte and only `appletv.svg` changed; its checksum line in
`brand-art.sha256` was updated by hand rather than by `make_brand_art.py`,
which would also redraw the Pillow outputs this Mac lacks the package for.
`test_readme_downloads.py` (12 tests, the Apple TV ones rewritten) and
`test_steam_art.py` (47) pass. The button was viewed rendered by Quick Look.
