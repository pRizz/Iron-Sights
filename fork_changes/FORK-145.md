# FORK-145 — Download counts: a nightly job writes down each release file's downloads and draws the README's chart

**Status:** on `main` since 2026-12-24 (`f2cce5d3`), at the owner's
request, to see how many times the project's files are downloaded and to
make the figures public. The workflow's first run, started by hand after
the push, made the `download-stats` branch, and the README on GitHub shows
the chart. The nightly schedule had not yet fired when this was written;
its first run is due at 07:23 UTC on 2026-12-25.

**Inherited behaviour:** upstream has no releases workflow and no download
figures. The fork publishes a release for every push to `main` (638
published by midday on 2026-12-24, 25 files each by then). GitHub counts each
download of a release's file and gives the running total through its public
API (`download_count` on each asset of `GET /repos/{owner}/{repo}/releases`),
but it keeps no history: nothing says how many downloads fell on a given
day, and nothing in the repository read or showed the totals.

**Now:**

- **A nightly count.** `.github/workflows/download-stats.yml` runs at 07:23
  UTC and on a manual start. It checks out the two scripts from `main`,
  clones the `download-stats` branch (or starts it on the first run), runs
  `download_stats.py update`, and commits what changed to that branch. It
  needs one API request for every 100 releases (7 on 2026-12-24).
- **Its own branch, never `main`.** The figures and the chart live on
  `download-stats`, which holds nothing else and which nobody edits by hand.
  A commit to `main` every night would sit in front of every push from a
  checkout. Only the pushing step has the token; the checkout does not keep
  it. The release and browser workflows start only for `main`, so the
  branch starts neither.
- **Totals that only rise.** `ledger.json` keeps the highest count seen for
  each file of each release, a line a release, and every total is a sum
  over it. A release that is deleted, or a file uploaded again under the
  same name, keeps the count it was last seen with. Drafts are left out.
- **A line a day.** `history.jsonl` gains one line a night with the total
  for each file name, every file included, marked `"source": "counted"`. A
  second run on one day replaces that day's line.
- **The days before the first run are an estimate.** The first run fills
  them in once, marked `"source": "release-date"`: each release's
  downloads, placed on the day the release was published. With several
  builds a day each build is the newest for only hours, so the day a build
  came out stands in for the day it was fetched; a build fetched days
  later is still counted on its own day, so the estimate runs ahead of the
  truth, and days with no build (2026-12-13 to 18) show flat. The estimate
  is never redrawn from later counts. Real daily history cannot be had:
  GitHub does not keep it.
- **The chart counts game packages.** `downloads.svg` draws the running
  total and a line each for Windows, Linux, Steam Deck and macOS, from the
  `.zip`, `.AppImage`, `.tar.gz` and `.dmg` files only (owner decision,
  2026-12-24: checksums, build records and provenance roughly double the
  figure without meaning more players; 11,582 packages against 20,728
  downloads of every file that day). The old `Project-Midas-ADS` Windows zip
  counts as Windows. A dashed line marks the first counted night, with the
  estimate named on its other side. Each line is named and numbered at its
  end, since a picture in a README cannot be hovered. The picture carries
  its own surface and is dark unless the reader's system asks for light.
  Its colours are the first four of a palette checked for colour-blind
  readers in that order, so a new platform is added at the end of
  `PLATFORMS`.
- **The README shows it.** A Download counts section, above the AI
  Disclaimer, shows the chart from the branch
  (`raw.githubusercontent.com/.../download-stats/downloads.svg`) and links
  to the branch, whose own `README.md` has the same figures as tables,
  platform by platform and file by file. It says what a count is: one
  fetch, whether by a new player, the in-game updater (which fetches the
  same packages), a mirror or a bot; and that the browser build has none.
- **Not counted:** the browser build (Pages has no download count) and
  views or clones of the repository (GitHub's traffic API covers 14 days
  and needs more than the workflow's own token).
- `AGENTS.md` tells a session to leave the branch alone, and
  [the release guide](../scripts/port/releases.md#download-counts) has the
  files, the hand-run commands and how to add a platform.

**Sources:** [download_stats.py](../scripts/port/download_stats.py) (the
ledger, the history, the estimate, the tables, the API calls),
[download_stats_chart.py](../scripts/port/download_stats_chart.py) (the SVG),
[test_download_stats.py](../scripts/port/test_download_stats.py),
[download-stats.yml](../.github/workflows/download-stats.yml),
[windows-release.yml](../.github/workflows/windows-release.yml) (runs the
test), [README.md](../README.md), [releases.md](../scripts/port/releases.md),
[AGENTS.md](../AGENTS.md).

**Validation:** `python scripts/port/test_download_stats.py` passes its 30
checks: a package's platform from its name; every package the release
workflow uploads has a platform; a deleted release keeps its count and no
count falls; the estimate by release date and that a later night leaves it
alone; a second run on one day; both files read back the same; the API's
pages; the tables' totals; the axis values, month ticks, label spacing, and
that the SVG is well formed and names each line with its number. A run
against the live API on 2026-12-24 listed 638 published releases, wrote 62
estimated days from 2026-10-23 and the counted day, and gave 11,582 packages (Windows 4,856,
Linux 4,372, Steam Deck 2,014, macOS 340); a second run minutes later
replaced the day's line (11,583) and left the 62 estimated lines byte for
byte the same. The chart was looked at in light and dark, rendered by
headless Edge, as it is on the first night and with 45 made-up later nights
to see the counted side of the dashed line: no label met another. The
palette's four colours passed the chart skill's validator in both modes
(worst adjacent pair under colour-blind simulation 11.8 light, 11.1 dark,
against a target of 8); three are under 3:1 against the light surface,
which the labels at each line's end answer. `test_readme_downloads.py`
still passes with the new README image.

On GitHub, the first run (run 51643801637, started with `gh workflow run`)
passed every step in under a minute: it found no branch, started one, and
pushed commit `5e6362c41` by `github-actions[bot]` holding the four files
and nothing else. `raw.githubusercontent.com` then served `downloads.svg`
as `image/svg+xml`, 8,530 bytes, reading 11,583, and the README page on
github.com showed it under Download counts (880 by 440 as drawn, dark).
The push itself started the release, browser and standards runs for
`main` and none for the new branch.
