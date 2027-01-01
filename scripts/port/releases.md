# Native distribution and build provenance

The player executable is `IronSights.exe` inside `Iron-Sights-windows-x86.zip`.
EXE attestations and launch/verification instructions use that filename. Older
immutable releases retain their original executable name. Since build-463.1
every desktop package updates itself from the latest release (Automatic by
default, at most two checks a day; see [In-game updates](#in-game-updates));
updating by hand still means replacing program files while keeping `Data` and
`midas.ini`.

The default branch is `main`. Every successful push (including documentation
changes) runs ROM-free tests, builds Windows x86, packages player files and
publishes a uniquely tagged GitHub Release. Manual dispatch on `main` supports
retries (`gh workflow run windows-release.yml -R pRizz/Iron-Sights --ref main`).
If a push does not create a run, inspect Actions settings/policies and use this
manual main dispatch rather than uploading a locally modified executable.
Tags are `build-RUN.1-COMMIT`, the same at every attempt of a run: each
package names its tag in its `build-info.json`, and the game's updater looks
there, so a re-run of one job must not change it (FORK-139). `publish`
refuses packages that name another tag, and a run started again after it
published leaves its release as it is. Releases are marked latest to support the README's simple
download link; they are development builds rather than manually certified
stable versions. PRs run tests only, without publication
permissions. The previous Linux/Windows three-day EXE-only artifact workflow
has been replaced by windows-release.yml. It also builds Linux i686 tar.gz and
AppImage packages and a Steam Deck ZIP from the same pinned Ubuntu 22.04 build,
uploads exact Sentry symbols/source context, runs packaged crash tests, and
includes both platforms in one attested release. See
[crash reporting](crash_reporting.md#linux-releases)
for the Linux build, packaging, writable-root and runtime requirements. The
historical PowerShell three-platform packager remains a manual legacy path;
the allow-listed Python packagers define current CI releases.
The C test job only installs gcc-multilib. The Windows job installs the Win32
MinGW flavor; the unused POSIX variant is no longer downloaded. Existing runner
CMake/make tools are used when available. Dependency downloads use Ubuntu's
official HTTPS archive/security servers instead of the slow Azure mirror,
with bounded retries and step timeouts.

## Build caches and clean compilation

Every main push still configures, links, stamps, packages and attests a new
executable. No previous EXE, build directory, ROM or generated game data is
restored. The Windows path uses three independent caches:

- Ubuntu `.deb` downloads for tests and the Windows toolchain. Every run gets
  fresh, signature-verified Ubuntu package indexes. Cached files must match the
  resolved package's exact size and SHA256 from those indexes before installation.
  Stale/corrupt archives are discarded and downloaded again. Cache keys include
  the dependency helper, Ubuntu architecture/profile and resolved package plan;
  fallback keys reuse only archives that still pass this validation. Installed
  package databases and signed indexes are not cached.
- The SDL development archive, keyed by version and SHA256 and checked again
  before extraction, including on cache hits.
- `ccache` C/C++ object files, capped at 256 MiB and keyed by Ubuntu/architecture,
  toolchain identity and compiler/frontend content. ccache checks source,
  included headers and compiler flags and hashes compiler content. No unsafe
  sloppiness settings are enabled. Run-specific immutable cache keys with a
  toolchain prefix carry the latest objects forward. Only trusted main builds
  save caches; PR tests can restore dependency downloads but cannot publish them.

Unrelated hosted-image revision changes retain the same toolchain cache key;
the exact runner revision is still recorded in each release's input metadata.

Fresh build metadata changes its own translation units even on a documentation
push. Linking and release provenance always run again. Compiler hit/miss counts
appear in the Actions summary; build-inputs.json records verified dependency
hashes, package-download reuse, compiler-cache version/mode and statistics.
Caches are disposable accelerators and may expire or be evicted; a miss builds
normally. Release assets retain their separate immutable publication/retention.

Linux has a separate compiler-object cache keyed by its baseline Dockerfile and
build script. It uses content-based compiler checks and a fixed container path;
SDK/SDL/game sources and headers still determine object reuse. It does not
restore release executables, SDK runtime artifacts or player data. The same
clean-build dispatch disables compiler caching for Linux as well as Windows.

For independent source compilation, select **clean_build** in Run workflow, or:

```sh
gh workflow run windows-release.yml -R pRizz/Iron-Sights --ref main -F clean_build=true
```

This bypasses object-cache restore/save and disables ccache for compilation;
dependency archives are still authenticated and may be reused. Attestations
continue to identify the producing source/workflow. Caching does not make a
build hermetic or promise byte-identical output across compiler/runner changes.

## One-time repository setup

- Enable Actions and allow the checked-in pinned actions to run. For an existing
  fork, explicitly enable the workflow with
  `gh workflow enable windows-release.yml -R pRizz/Iron-Sights`.
- Use the canonical `git@github.com:pRizz/Iron-Sights.git` origin URL,
  rather than the old renamed repository redirect.
- Enable **Settings > General > Releases > Enable release immutability**.
  Releases are assembled as drafts, then published only when every asset has
  been attached. Changing this setting requires repository administration.
- Allow the publish job's scoped `contents: write`, `id-token: write` and
  `attestations: write` permissions. Other jobs have read-only access.

Actions artifacts are retained for 30 days. Release assets preserve the player
ZIP, checksums, build identity, input fingerprint record and signed Sigstore
provenance bundle beyond workflow/log retention. Immutable publication protects
the release assets and tag from replacement; a self-reported build-info file
alone does not provide that assurance.

## What is built and shipped

Releases contain no third-party texture packs: those stay external mods that
players add themselves. Native builds read such a pack from `Data/TexturePacks`
exactly as its makers publish it, downloaded at the player's request from the
HD Textures page or copied in, along with any custom pack the player adds
(FORK-053). The Windows and Linux packaging allowlists never copy
`Data/TexturePacks`, and the packaged smoke tests check that the tarball,
AppImage squashfs and Steam Deck ZIP contain none.

The build uses a fresh GitHub-hosted Ubuntu 24.04 runner, the checked-out
commit, the pinned SDL 3.4.18 package, checked by its hash, and runner-installed
MinGW/CMake/Python. Actions are pinned to full commit hashes. Tracked source
changes after compilation fail the job. No ROM, ROM URL or private asset secret
is used by CI. `build-inputs.json` records actual
compiler/runner versions and input hashes. This is recorded provenance, not
a claim of hermetic or byte-reproducible compilation across runner updates.
The existing CMake Debug configuration retains crash symbols and assertions;
the port's explicit -O2 optimization remains enabled, matching local builds.

Every Windows and Linux package carries `package.txt`, naming its flavor for
the in-game updater, and its own `SHA256SUMS.txt`, listing every other file in
it with its hash (`package_identity.py`, UPD-001 of the [in-game update
plan](self_update_plan.md)). The Mac's app carries `package.txt` at
`Contents/Resources/` and no sums file inside it: its code signature seals
every file.

Each release's notes start with "What's new in this build": the lines
[WHATS_NEW.md](../../WHATS_NEW.md) gained since the release before (FORK-116),
from `python scripts/port/whats_new.py since COMMIT`, and a link to the whole
file. The `publish` job takes the release before from `gh release list`; when
it finds none, the notes carry the link alone.

### In-game updates

Each release is an update for the packages before it (FORK-095). The game
reads its flavor's build-info file through
`releases/latest/download/<file>`, offers the build when its `build_number` is
larger and `ci` is true, and downloads the package and the flavor's
`SHA256SUMS` file from that release's tag. So every release must keep these
asset names and the four build-info and four `SHA256SUMS` files
(`package_identity.FLAVORS` names each flavor's three), and a package's
`SHA256SUMS.txt` must list every program file and only those: renaming an
asset or a flavor, or moving player data into a package, breaks every
installed copy's updates. The Mac build updates itself from the first release
after 2026-12-28 (UPD-008's Task 7: `macos_build.py`'s release configure line
has `-DGE_MAC_UPDATER=ON`); a Mac build from before it has no Updates page and
is replaced by hand once. A release
carries the Mac's three files for it (the update archive,
`SHA256SUMS-macos-arm64.txt` and `macos-arm64-build-info.json`, named in
`package_identity.FLAVORS` too), beside the four sets above; keep those names
too.
Local, dirty and comparison builds never update.
Before changing the packages, the release workflow or the updater, run the
real release cycle (UPD-004): `python scripts/port/update_cycle.py prepare
--from TAG --rom ROM` installs each flavor of an older release TAG
(build-463.1 or later) in Automatic and Notify with a player's data, and
`update_cycle.py run` launches each as a player would (the Windows zips
natively, the Linux packages offscreen in `midas-lp64-i686-video`) and checks
that it updates itself to the latest release, or only finds it, and that the
ROM, saves, packs and settings are unchanged. Delete `build_win/update-cycle`
afterwards. The Mac's flavor, `macos-arm64-app`, is among them on a Mac only,
and needs a `--from` release that has the Mac's updater
(`build-863.5-44b9bb6b9b71` or later) and a newer one after it. Its first
run, on 2026-12-28 from that release to `build-864.1`, passed both cases in
8 and 3 seconds (FORK-095, "UPD-008 Task 8"); use a work folder outside
`build_win` on a Mac (`--work build/mac/update-cycle`) and delete it after.
It runs the release's app from the tool's work folder with its own data root
and home, refuses a work folder in an Applications folder or inside an app,
and runs a prepared case once only: prepare it again for another run.
`package_windows.py` uses an explicit file allow-list. It includes the EXE,
SDL3 DLL/license, controller defaults, shader list, instructions and metadata;
it never sweeps a local build directory or includes ROM files, personal settings,
profiles or saves. `GE_ROMDATA_FALLBACK` is off and generated weapon images are
not embedded. The three previously compiled menu/logo model files are now
served from the user's ROM at runtime, including their inline textures.
A clean checkout compiles without ROM extraction. Inherited checked-in
scaffolding, tables, fonts and port resources remain part of the source tree;
this is not a claim that every inherited source resource has been removed.

The native x86_64 Linux packages (tarball, AppImage and Steam Deck ZIP, LP64-007)
are built and crash-tested by the `linux-x86_64` job on every push to `main`
and kept for 30 days as the `linux-x86_64-player-package` artifact, with
`SHA256SUMS-linux-x86_64.txt` and `linux-x86_64-build-*.json`. From LP64-007
Task 11, `publish` also needs that job: it downloads the artifact, checks
`SHA256SUMS-linux-x86_64.txt` with `sha256sum -c`, asserts that
`linux-x86_64-build-info.json` names the release's commit, `ci` and not
`dirty`, attests the three x86_64 packages beside the Windows and i686 ones,
and attaches the three packages, the sums file and the two JSON files. That
made seventeen assets: the Windows ZIP, `SHA256SUMS.txt`,
`build-info.json`, `build-inputs.json` and `build-provenance.sigstore.json`;
the three i686 packages, `SHA256SUMS-linux.txt`, `linux-build-info.json` and
`linux-build-inputs.json`; and the three x86_64 packages,
`SHA256SUMS-linux-x86_64.txt`, `linux-x86_64-build-info.json` and
`linux-x86_64-build-inputs.json`. The native Windows x64 and macOS files came
later: a release now holds 26 assets, these seventeen, the four of Windows x64
and the five of macOS (the disk image,
`Iron-Sights-macos-arm64-update.tar.gz`, `SHA256SUMS-macos-arm64.txt`, which
lists both, and `macos-arm64-build-info.json` and
`macos-arm64-build-inputs.json`; [the macOS guide](macos.md#making-a-release)).
`test_distribution.py`'s
`test_publish_job_releases_every_linux_target` holds the job to that list
for every target `package_linux.py` knows. Verify a 64-bit package with
`gh attestation verify Iron-Sights-linux-x86_64.tar.gz -R pRizz/Iron-Sights`
(or the AppImage or Deck ZIP's name). The developer's side is in the
[64-bit Linux guide](linux_64bit.md).

The ZIP and executable are both attested by the publish job in the same run.
The player downloads the ZIP; the separate executable is passed between jobs
only for its own attestation. `VERIFY.txt` describes checking the expected
repository, commit, workflow and branch. Provenance identifies the workflow
that produced the bytes; it is not an Authenticode signature or a security audit.

## Download counts

GitHub counts each download of a release's files and gives the running total
through its public API (`download_count` on each asset of
`GET /repos/{owner}/{repo}/releases`). It keeps no history, so
`.github/workflows/download-stats.yml` writes the totals down every night at
07:23 UTC and redraws the chart in the README (FORK-145). It runs
`python3 scripts/port/download_stats.py update --data DIR`, where `DIR` is a
checkout of the `download-stats` branch, and commits what changed there. The
branch holds only what the job writes, and a person never edits it:

- `ledger.json`: the highest count seen for each file of each release, a line
  a release. Totals are sums over the ledger, so they only ever rise: a
  deleted release, or a file uploaded again under the same name, keeps the
  count it was last seen with.
- `history.jsonl`: a line a day with the total for each file name, every file
  included. `"source": "counted"` is a night the job ran.
  `"source": "release-date"` is the estimate the first run wrote for the days
  before it: each release's downloads, placed on the day it was published.
  The estimate is never redrawn from later counts.
- `downloads.svg`: the chart, from `download_stats_chart.py`. It counts game
  packages only (the `.zip`, `.AppImage`, `.tar.gz` and `.dmg` files), by
  platform; checksums, build records and provenance are left out of it.
- `README.md`: the same figures as tables, file by file.

A count is one fetch of a file. The in-game updater fetches the same packages
(see [In-game updates](#in-game-updates)), so a player who updates is counted
again, and mirrors and bots are counted too. The Mac's update archive,
`Iron-Sights-macos-arm64-update.tar.gz`, is counted with the Mac's downloads,
as every platform's updater fetches are counted; Mac builds fetch it from the
first release after 2026-12-28 on. The browser build is not a download and has no count.

To count by hand, or to see the chart before a change to it lands:

```sh
python scripts/port/download_stats.py update --data /tmp/stats   # a fresh folder makes its own estimate
python scripts/port/download_stats.py render --data /tmp/stats   # redraw after editing the chart
gh workflow run download-stats.yml -R pRizz/Iron-Sights --ref main
```

Without a token GitHub allows 60 requests an hour, and a count takes one for
every 100 releases; `GH_TOKEN` or `GITHUB_TOKEN` lifts that. A new platform's
package needs a row in `PLATFORMS` (`download_stats.py`), added at the end so
the existing lines keep their colours; `test_download_stats.py` fails until
every package the release uploads has one. A night the job misses leaves no
line for that day and the chart's lines run straight across it; the next
night's total is still right, since GitHub's counts are running totals.
A release GitHub no longer lists, for whatever reason, keeps its last count
in the ledger.

## Local preparation and About

`scripts/port/build_info.py` stamps UTC time, build count, full commit, branch,
dirty status and available GitHub run/release URLs into a generated header and
matching JSON. CI status requires an exact matching commit and a clean tree.
Local builds say local, and missing Git metadata never invents a commit/run.
A worktree built by `worktree_build.py` passes the host's commit, branch,
build count and dirty flag (`MIDAS_HOST_*`), used only when Git in the build
cannot read the checkout; such a build is never marked CI.
`MIDAS_BUILD_TIME_UTC` or `SOURCE_DATE_EPOCH` fixes the timestamp for controlled
builds. These display fields are informational; use the attestation to verify
downloaded bytes.

Both Iron Sights System menus open the About dialog. Windows uses native hyperlink
controls (blue underlined links), keyboard navigation and the default browser.
Only baked HTTPS GitHub links are opened. Without a usable browser the dialog
reports the failure. Linux provides native dialog buttons for the same links.
Scoped intentional waits keep About, missing-ROM dialogs and first-launch
preparation from tripping the Windows hang watchdog; normal monitoring resumes
when they return.

On Windows the first validated-ROM launch prepares icons using an isolated,
temporary copy of the current executable and its SDL DLL. It uses the game's
own OpenGL renderer and a neutral configuration, without Python or downloads.
It runs in the background while the game starts (about 6 s on a desktop GPU), at
below-normal priority, and dies with the game. The helper is removed after exit. Normal
game settings and campaign data are not used by the helper.

The cache resides in SDL's per-user application-data directory, keyed by the
normalized ROM fingerprint and generator version. It contains transparent
512x160 renders of 29 weapons plus six wardrobe variants, never a ROM copy.
Black/white renders must repeat exactly before native alpha recovery and
premultiplied area downsampling. Cache headers, dimensions, sizes and CRCs are
validated before use, with atomic publication and a per-user generation lock.
Corrupt/stale caches regenerate; unwritable folders, generation failure or
skipping fall back to weapon names. `last-preparation.log` preserves diagnostics.
About reports readiness. Windows and Linux both generate it on first launch.
Cross-GPU pixel identity is not promised.

Keep the generator version in `port_icon_cache_format.h` current whenever
rendering/material/camera changes require regeneration. ROMs, caches, helper
files and other generated assets remain ignored.
