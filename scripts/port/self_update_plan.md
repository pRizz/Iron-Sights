# In-game update plan

Iron Sights will find newer builds on GitHub and install them itself. It will
keep the player's ROM, settings, saves, profiles and packs, and restart into
the new build. The owner asked for this on 2026-11-27 and accepted the plan
the same day with the five decisions below. Acceptance is not evidence that
any milestone works; the [milestone status](#milestone-status) records what
has been built and verified.

## Why

- Every push to `main` publishes a release marked latest (see
  [releases.md](releases.md)). Today a player updates by downloading the
  matching package, unpacking it and copying the program files over the old
  ones, keeping `Data` and `midas.ini`. Few players do that each time, so most
  play old builds and report bugs that are already fixed.
- Player data is already outside the program files. In the Windows zips, the
  Linux tarballs and the Steam Deck ZIPs, `Data/` and `midas.ini` sit beside
  the executable (`portInitRootDir`, `port/src/main.c`). The AppImage keeps
  them in `${XDG_DATA_HOME:-$HOME/.local/share}/iron-sights`. Replacing the
  program files is the whole update, so the player never enters their ROM or
  moves their settings again.

## What already exists

| Need | Existing piece |
|---|---|
| HTTPS download with progress and cancel | `port/fast3d/enhanced_fonts_http.cpp` (WinHTTP; libcurl, loaded when first needed, on Linux), used by Enhanced Fonts (FORK-052) and HD textures (FORK-053) |
| SHA-256 | `port/fast3d/hd_download_engine.cpp`, `save_backup.cpp` |
| Inflate (zip and gzip) | `port/fast3d/third_party/puff/puff.c` |
| Stage now, apply at the next start, restart with the same arguments | FORK-034's save import: `portSaveTransferStartup` and `restartAfterShutdown` (`port/fast3d/save_transfer.cpp`), a marker applied before settings and saves load, journal recovery (`save_restore.cpp`) |
| Build identity | `build_number` (commit count, only grows), `ci`, `dirty` and `release_url` in `port_buildinfo.h` and each package's `build-info.json` (`scripts/port/build_info.py`) |
| A per-flavor version file on every release | `build-info.json` (Windows x86), `windows-x64-build-info.json`, `linux-build-info.json`, `linux-x86_64-build-info.json` |
| A per-flavor checksum file | `SHA256SUMS.txt`, `SHA256SUMS-windows-x64.txt`, `SHA256SUMS-linux.txt`, `SHA256SUMS-linux-x86_64.txt` |
| Explicit package contents | `package_windows.py`'s and `package_linux.py`'s allowlists |

No new release asset is needed to find an update.

## Owner's decisions (2026-11-27)

1. **Every CI release is an update. Checks are throttled, not promoted.** The
   game checks at most twice a day: a check at launch runs only when 12 hours
   have passed since the last one that finished. **Check for updates** in the
   menu always checks. No release is marked as more important than another.
2. **Automatic mode holds the launch on purpose.** When a check is due, the
   game shows a small indicator while it checks and downloads, installs the
   update and restarts into the new build. The player always plays the latest
   build without relaunching by hand. Downloads from GitHub are expected to be
   quick. The indicator can be skipped (see [Design](#design)).
3. **No manifest signing yet.** An update is trusted because it comes over
   HTTPS from the repository's immutable release (release immutability is on,
   [releases.md](releases.md)) and matches that release's `SHA256SUMS` file.
   An ed25519 signature with a key baked into the game is the planned
   hardening, recorded under [Later](#later-not-planned-here).

4. **Automatic is the default, with no consent screen.** The player already
   downloaded the game from GitHub, so checking GitHub again needs no
   separate question. The Enhanced Fonts rule ("nothing over the network
   until the player agrees") covers third-party content and does not apply
   here. A `midas.ini` without the key means Automatic. The player turns
   checks off, or down to Notify, in System > Updates. `START-HERE.txt` and the
   row's help text say that the game checks GitHub at most twice a day and
   where to turn it off.
5. **Limits for the held launch.** 5 s for the check (one small JSON file),
   and the download gives up after 15 s without progress. There is no
   overall cap, because a slow but moving download still finishes and the
   player can skip it. A failed or skipped check counts as a finished check
   for the throttle, so a bad connection holds the launch at most twice a
   day.

## Goals

- One setting, **Updates: Off / Notify / Automatic**, on every desktop
  package: Windows x86 and x64 zips, Linux i686 and x86_64 tarballs and
  AppImages, and Steam Deck ZIPs.
- Updating never touches player data under `Data/` (ROM if kept there,
  saves, profiles, logs, font and texture packs), `midas.ini`, or a ROM named
  by `[data] rom=` or on the command line. The two files a package itself
  puts in `Data/`, `README.txt` and `shaders_base.txt`, are program files and
  are replaced like the rest.
- The new build starts with the same arguments, so a dragged ROM path or a
  Steam launch option still applies.
- A failed download, a bad checksum, an unwritable folder or no network
  leaves the installed build untouched and boots it.
- A new build that cannot start puts the previous one back by itself.
- Every input works on every new screen and row: keyboard, mouse, gamepad and
  browser touch (the web build only gets the menu row's "not available" text).

## Non-goals

- The web build updates when the page reloads. A "new version, reload" banner
  is a later item.
- macOS has no shipped build yet (MAC-004 to MAC-006). Its updater waits for a
  signed, notarized `.app`. *That build has shipped since 2026-12-07, and
  the Mac's updater is planned as UPD-005 to UPD-008,
  [below](#macos-upd-005-to-upd-008). It was a non-goal of UPD-001 to
  UPD-004 only.*
- No delta or partial updates. The whole package is downloaded.
- No release notes fetched by the updater. A **What's new** row that opened
  the release page was built in UPD-003 and removed after it, since the
  releases did not yet say what changed (see [Screens](#screens)). The
  owner reopened "no release notes inside the game" on 2026-12-05, once
  `WHATS_NEW.md` existed (FORK-116): the game now carries that list and
  shows the lines a player has not seen (FORK-117). That is not updater
  work: the list is compiled into each build and nothing is downloaded.
  The updater's one part in it is `portWhatsNewAfterUpdate`, called where
  `portUpdateLegalScreen` confirms a newly installed build.
- No choice of an older build, and no channels.

## Anti-goals

- Never update a local or modified build: `PORT_BUILD_CI` must be 1 and
  `PORT_BUILD_DIRTY` 0. The owner's `build_win/IronSights.exe`, audit copies,
  comparison builds (`GE_COMPARE`) and every developer tree are never
  replaced. This is checked in code, not left to the setting.
- Never update during play. Checks and installs happen at launch or from the
  menu row only.
- Never write outside the install's own program files (those its
  `SHA256SUMS.txt` lists) and `Data/Updates/`.
- Never follow a URL from a response. The game builds every address itself
  from the repository name compiled into it and a tag that must match
  `build-[0-9]+\.[0-9]+-[0-9a-f]{12}`.

## Design

### Finding the install's package

Two files beside the executable, written by the packagers
(`scripts/port/package_identity.py`, UPD-001):

- `package.txt`: `schema=1` and `flavor=windows-x64-zip` (or
  `windows-x86-zip`, `linux-i686-tar`, `linux-x86_64-tar`,
  `linux-i686-appimage`, `linux-x86_64-appimage`, `steamdeck-i686`,
  `steamdeck-x86_64`). `package_identity.FLAVORS` maps each flavor to its
  release package, checksum file and build-info file; UPD-002's C table must
  match it.
- `SHA256SUMS.txt`: every other file the package installs, by path relative
  to the executable's folder, with its SHA-256. Every package already had
  this file before UPD-001; it is now checked to list every file and only
  those, and it lists `package.txt`. It is the list of program files the
  updater may replace. (The plan first proposed a separate
  `package-files.txt`; UPD-001 used this existing list instead of adding a
  second one.)

Without `package.txt` (an older package, an unpacked developer tree) the
updater is off and says so ("This copy cannot update itself. Download the
latest build from GitHub."). An AppImage is the one file in `$APPIMAGE`; its
`package.txt` is inside the image.

### Checking

1. Fetch `https://github.com/pRizz/Iron-Sights/releases/latest/download/<flavor's build-info file>`.
   This is a redirect to the asset, not the GitHub API, so the API's limit of
   60 requests an hour does not apply. Both transports already follow it:
   WinHTTP by default, and `enhanced_fonts_http.cpp` sets libcurl's
   `CURLOPT_FOLLOWLOCATION`. (The plan first expected to add that switch;
   UPD-002 found it there, so nothing under `port/fast3d/` changes.)
2. Read `build_number`, `commit`, `ci` and `release_url`. Offer the build only
   when `ci` is true and `build_number` is larger than this build's. Take the
   tag from `release_url` and download everything else from
   `releases/download/<tag>/...`, so a release published during the update
   cannot mix two builds.
3. Record the check's time, result and the newest build seen in
   `Data/Updates/state.txt` (not `midas.ini`, which holds settings only).

### Downloading and installing

1. Download the package and its `SHA256SUMS` file to `Data/Updates/<tag>/`.
   Check the package's hash against the sums file.
2. Unpack it into `Data/Updates/<tag>/staged/`: zips through a small central
   directory reader and `puff`, tarballs through gzip and ustar readers and
   `puff`. Strip the package's top folder if it has one. Refuse absolute paths, `..`,
   links and any file not in the staged `SHA256SUMS.txt`. Check every file's
   hash against that list.
3. Refuse the install when the program folder is not writable (an install
   under `Program Files`, a read-only mount). Notify mode then shows the
   download page instead.
4. Write a journal, then swap file by file: rename each current program file
   to `<name>.old` and move the staged file into place. Windows lets a running
   executable and its loaded DLLs be renamed but not overwritten, so the
   rename comes first on every platform. Delete files that the old
   `SHA256SUMS.txt` listed and the new one does not. If any step fails,
   undo the renames from the journal and boot the old build.
   - AppImage: download beside `$APPIMAGE` and rename over it. Its launcher
     (`scripts/port/linux/AppRun`) copies `Data/shaders_base.txt` into the
     data folder only when it is missing, so an updated AppImage would keep
     the old list; UPD-002 makes AppRun refresh the copy when it differs.
   - A package may not write player data: an entry named `midas.ini`, or one
     under `Data/` other than `Data/README.txt` and `Data/shaders_base.txt`
     (in any case), fails the install before anything moves
     (`portUpdatePackagePath`). This replaced the first draft's copy of the
     save folder before each swap: the swap cannot reach the saves at all.
   - A program file whose bytes differ from the installed `SHA256SUMS.txt`
     (one the player edited, such as `gamecontrollerdefault.txt`) is replaced
     like the others, and the edited copy is kept as `NAME.edited`.
5. Restart with the original command line on Windows (`CreateProcessW` with
   `GetCommandLineW`, then exit) and `execv` on Linux (`$APPIMAGE`, not
   `/proc/self/exe`, for an AppImage). On Linux `execv` keeps the process
   ID, so Steam still tracks the game. FORK-034's restart helper does the
   same, but it is a static function in `port/fast3d/save_transfer.cpp`
   (strict tier), so `port_update_startup.c` carries its own small copy.
6. The updater writes each line it logs to `Data/Updates/log.txt` as well
   as the run's log, since the restarted game starts its own
   `ge_direct.log`. The file moves to `log.old.txt` past 64 KB.

### Confirming the new build

Every start reads `Data/Updates/journal.txt` early, before settings and
saves load (`portUpdateRecover`, called from `main.c` before the arenas are
pinned). A journal without its closing `installed` line is an interrupted
swap, and it is undone. A finished one counts the start in
`Data/Updates/attempts.txt`. When the new build first draws the legal screen
(`portUpdateLegalScreen`), it deletes the `.old` files, the journal and the
count. On a third start without that, it restores the `.old` files from the
journal, restarts into the old build, and records the bad build in
`state.txt` so Automatic skips it until a newer one appears. A crash before that startup code (a missing DLL, say) cannot be
caught this way. The player can still copy the `.old` files back by hand, and
`START-HERE.txt` says how.

Suspend points belong to one executable and do not load in the new build.
Campaign saves, profiles and settings do. The icon cache rebuilds itself
when its generator version changes (about 6 s).

### Screens

As built in UPD-003 (`port/include/port_update_ui.h`, `port/src/port_update_ui.c`):

- **The run.** `portUpdateStartup` (`main.c`) only recovers and decides
  what the launch runs: Automatic or `--update-now` installs, Notify
  checks, Off runs nothing. The run starts on the first frame
  (`portUpdateFrame`, called from `boss.c`'s main loop beside
  `portStateFrame`, on the game thread in menus and missions) on a thread of its own, so the
  window and the legal screen are up while it works, and the crash-report
  test modes, which exit before the first frame, never reach the network.
  The run reports its phase and the bytes received, and stops before
  anything moves when it is cancelled (`PortUpdateEnv`'s `progress` and
  `cancelled`); once the swap starts it is not cancelled. A run that
  `GE_FRAMES` limits (the audits and smoke runs) or that has `GE_NOUPDATE`
  set never runs at launch, unless a `GE_UPDATE_TEST` build is pointed at a
  local fixture.
- **Indicator (Automatic, check due).** It is drawn on the legal screen
  (`port/src/port_startup.c`, in the gap above the music credits), which
  holds while the launch's install runs (`portUpdateLegalHold`, in
  `front.c`'s legal-screen tick). Lines: "Checking for updates...", then
  "Downloading build 452 - 12.4 MB", then "Installing build 452 -
  restarting". The package's total size is not shown: the build-info files
  are written before the packages exist, so nothing the check reads gives
  it. Below them: "Press Esc or click to skip" for the keyboard and mouse,
  "Press any button to skip" for a controller (player 1's last device,
  `portInputP1PromptDevice`); Esc, a click and every pad button arrive as
  player 1's buttons on that screen. Skip cancels the run and counts as a
  finished check; it is refused once the install has begun. A launch with
  no check due shows nothing, and a run the legal screen never holds (a
  harness that boots into a stage) finishes in the background. The web
  build has no updater, so touch needs no skip.
- **Notification (Notify).** The check runs in the background at launch.
  When it finds a build, a dim line appears under the file-select build
  stamp: "Build 452 is out - System > Updates". It shows in Automatic too
  when a found build was not installed (skipped or failed), never in Off,
  and never in a mission.
- **Menu.** Iron Sights > System > **Updates**, in both the
  Options folder (`src/game/front.c`) and the watch
  (`port/src/port_watchpages.c`), drawn from one `PortDownloadPage`
  (`portUpdatesPage`):
  - **Updates**: Off / Notify / Automatic (`[updates] mode=`).
  - Six lines saying what the modes do, then a status line: "Checking for
    updates...", "Downloading: 12.4 MB", "Installing build 452...", "Build
    452 is available.", "Build 452 is out (read-only)." (a folder it cannot
    write), "Up to date (build 446).", "Last check failed." (the reason is
    in the log; the transport's are too long for the watch), "Not checked
    yet." or "This copy cannot update.".
  - The first button follows the state: **Check for Updates** (ignores the
    throttle), **Cancel** while a run checks or downloads, **Install Build
    452** once one is found, and **Open Release Page** where this copy
    cannot install it. The install shows its progress on the status line
    and then restarts.
    Open Release Page opens the newest build's release page (the latest
    release when none is newer) in the browser.
  - There is no **What's New** button on this page (owner decision,
    2026-11-28): the releases were published by CI on every push and did
    not say what changed. It was built in UPD-003 and removed after it.
    Since 2026-12-05 the releases quote `WHATS_NEW.md` (FORK-116) and the
    game has its own What's New page under System, with a notice on the
    file-select screen after an update (FORK-117), so the button is not
    coming back here.
  - The watch is open in a mission, so its button checks or cancels and
    never installs. A build that finishes installing in a mission waits for
    the next start.
  All of these are ordinary rows and actions, which every supported input
  can already confirm, cancel and adjust.

### Settings

`[updates] mode=off|notify|automatic`, `automatic` by default (decision 4)
from UPD-003. In UPD-002 the updater read the key from `midas.ini` itself
(`portUpdateModeFromIni`) and defaulted to `off` (`PORT_UPDATE_DEFAULT_MODE`):
without the indicator, an automatic update would have held the launch with
nothing on screen. UPD-003 made the key the option row `mode`
(`port_options.c`, section `[updates]`, bridged to `port_update_ui.c` like
Crash Reporting's), with its help line in `port/src/port_option_help.c`, and
flipped the default. `video.c` loads it section-aware after the options'
defaults are captured and no longer calls it an unknown control.
`tools/midas_ini_help.txt` documents it. `settings_placement.py` passes.

### Where the code goes

As built in UPD-002 (`port/include/port_update.h` documents the interface),
all under `port/src/`:

- `port_update_core.c`: settings, the flavor table, build-info parsing, tag
  and path checks, checksum lists. No files and no network.
- `port_update_sha256.c`: SHA-256 in C (the renderer's are C++ in
  `port/fast3d/`).
- `port_update_archive.c`: the zip, gzip and ustar/pax readers over `puff`.
- `port_update_files.c` and `port_update_files.h`: files, folders, renames,
  the install lock and the journal.
- `port_update.c`: the check, download and staging. `port_update_swap.c`:
  the swap, its undo, recovery and confirmation.
- `port_update_startup.c`: this executable's paths and build, the restart,
  the update log and the two hooks. `port_update_http.cpp`: the bridge onto
  the existing stream transport. It runs the transport on a worker thread so
  that the 5 s and 15 s limits hold whatever the transport's own timeouts
  are.
- CMake builds them only for Windows and Linux desktop builds with video,
  never a comparison build, and leaves them out elsewhere. `GE_UPDATER` is
  defined only for `main.c` and `port_startup.c`, which hold the hooks. The
  ROM-free harness compiles all but the startup and HTTP files.
- UPD-003 added `port_update_ui.c` (the option, the worker, the screens'
  text and the page) and `port_update_app.h` (the glue it shares with
  `port_update_startup.c`), the rows in `front.c` and `port_watchpages.c`,
  the hold in `front.c`'s legal screen, the indicator and file-select lines
  in `port_startup.c`, the option hook in `port_options.c`, the option's load in
  `video.c`, and the frame hook in `boss.c`. `GE_UPDATER` is defined for
  those files too.
- The game defines its own `isdigit` (`src/str.c`), and its include folders
  shadow `<limits.h>` and `<string.h>`; the latter declares no `strncmp`,
  `strcpy` or `strcat`. The updater uses none of these, so the Windows link
  and `lp64_diagnostics.py unprototyped` stay clean.

## Constraints

- **Strict tier.** Any edit under `port/fast3d/` needs a fresh, reviewed hand
  gallery. The updater makes none; it only includes the transport's header.
- **Load before play.** The check and download run at launch, before play,
  which is where AGENTS.md wants first-use work. The Notify check runs on a
  background thread and must never stall a frame. Only its result is shown.
- **No per-frame work** beyond drawing one line of text. No GL queries.
- **Settings placement** and **input idioms** as above.
- **Privacy.** The request carries no player data: a fixed `User-Agent:
  IronSights` and no query string.
- **Packaging.** `package.txt` joins every package, and
  `package_identity.check` holds each package to it: `test_distribution.py`
  on the Windows zips and the Steam Deck ZIP, and `test_sentry_linux.py` on
  the built tarball, Steam Deck ZIP and extracted AppImage in CI.

## Verification

- `scripts/port/test_update.sh`, at every width `harness_widths.sh` offers and
  named in CI: throttle arithmetic, version comparison, tag and path
  checking, archive reading (zip, tar.gz, refused entries), the swap and its
  undo on an injected failure, the rename-first rule, and the confirmation
  count and restore. It uses a temporary folder and needs no ROM or network.
- An end-to-end run on a real executable: `scripts/port/update_e2e.py`
  serves a fake release over plain HTTP on 127.0.0.1 to a test build
  (`-DGE_UPDATE_TEST=ON`, which only `port_update_startup.c` sees and no
  release configures). Only such a build reads `GE_UPDATE_TEST_DOWNLOADS`
  (an `http://127.0.0.1:` address), `GE_UPDATE_TEST_BUILD` and
  `GE_UPDATE_TEST_CI`. The run installs the test exe as build 100. It must
  update itself to build 200 while it runs, restart, reach the legal screen
  and confirm; the run then checks the files, the player data and the update
  log. It covers the Windows zip flavor. The Linux flavors are covered by
  the harness until UPD-004's release cycle.
- A real release cycle on each flavor: install release N with a ROM in
  `Data`, saves and changed settings, push N+1, and check that Automatic
  installs it on launch and Notify offers it, with the ROM, saves, settings
  and packs unchanged and the old program files gone.
  `scripts/port/update_cycle.py` (UPD-004) does this: `prepare --from N`,
  then `run` against the latest release ([releases.md](releases.md#in-game-updates)).
- No benchmark is needed (nothing new per frame). Run
  `late_load_audit.py` once to show the stage loads are unchanged.

## Milestones

**UPD-001 - Package identity.** `package.txt` in every package and a
`SHA256SUMS.txt` checked to list every file, with `test_distribution.py`
and `test_sentry_linux.py` checks. Changes no game code. CI
releases carry the files from then on.

**UPD-002 - Updater core.** The updater files above, the swap, restart and
confirmation, the update log, `test_update.sh`, `update_fixture.py`,
`update_e2e.py`, and AppRun's refresh of the AppImage's own files. Reachable
only through `[updates] mode=automatic` and `--update-now`, so it can be
tested before there is any UI.

**UPD-003 - Settings and screens.** The menu rows in both menus, the
indicator, the file-select line,
help text and settings placement, all checked with every input.

**UPD-004 - Release and hand-over.** The real release cycle on every flavor,
`START-HERE.txt` and `DATA-README.txt` updated ("This build checks GitHub
for new builds at most twice a day and updates itself; turn it off in
Options > Iron Sights > System > Updates"), and [releases.md](releases.md) updated.

## macOS (UPD-005 to UPD-008)

The owner asked for the updater on the Mac on 2026-12-25, settled the
design below on 2026-12-26 and approved this section the same day
("Approve it"). Acceptance is not evidence that any of it works;
the [milestone status](#milestone-status) records what has been built and
verified. Everything above holds on the Mac unless this section says
otherwise: decisions 1 to 5, the goals and anti-goals, the `[updates] mode`
key, the Updates page, the launch indicator and the file-select line.

### Why

Since MAC-006 every release carries a Developer ID signed, notarized
`Iron-Sights-macos-arm64.dmg` ([the macOS plan](macos_plan.md)). It is the
one desktop package that does not update itself: MAC-006's decision 5 left
the updater out, and the release notes tell a Mac player to download each
build and replace the app. The reason for the updater is the same as on the
other desktops: few players do that, so most play old builds.

### What already fits

- Every release has `macos-arm64-build-info.json` and
  `SHA256SUMS-macos-arm64.txt`, so the check needs no new release file.
- A bundled game keeps its data in `~/Library/Application Support/Iron
  Sights`, outside the app, so `Data/Updates/` has a home and a new app
  finds the ROM, saves and settings where they were.
- The download transport works on the Mac: the Enhanced font and HD texture
  downloads load the system's libcurl (MAC-003).
- The game already restarts itself in place on the Mac: the save import's
  restart (`port/fast3d/save_transfer.cpp`) names the executable through
  `portMacExecutablePath` and calls `execv`.
- The bundle is 22 plain files and no links (corrected 2026-12-26: the 21
  of `package_macos_checks.bundle_sources` and the stapled ticket), so the
  updater's tar reader can unpack it.
- CI notarizes and staples the app itself before it makes the disk image.

### What does not fit

- The release is a disk image, and the updater reads zip and tar.gz.
- The swap is file by file and leaves `NAME.old` and `NAME.edited` beside
  the program files. Inside a signed app that breaks the seal while the
  swap runs and after it.
- `SHA256SUMS.txt`, the list of files the updater may replace, cannot be
  complete inside a signed app: signing rewrites the executable and writes
  `_CodeSignature/CodeResources` after any such list is sealed, and
  stapling adds `Contents/CodeResources` after that.
- An app run from the disk image, or from a download that Finder never
  moved, runs from a read-only path. An app in `/Applications` on an
  account that is not an administrator's sits in a folder the player
  cannot write to.
- The bundle has no `package.txt` (UPD-005 added it on 2026-12-26), and
  CMake builds the updater only where
  `NOT APPLE` holds (`CMakeLists.txt`, the `GE_UPDATER` block), or in a
  macOS video build that sets `GE_MAC_UPDATER` (as built, UPD-006).

### Owner's decisions (2026-12-26)

6. **The Mac behaves as the other desktops do.** The same Updates page,
   the same three modes with Automatic as the default, the same launch
   indicator and file-select line, drawn by the game and worked by every
   input. Not Sparkle and its window ("Let's go with identical").
7. **A second release file carries the app.** CI publishes the notarized,
   stapled app as a `.tar.gz` beside the disk image, and the game installs
   from that. The game does not mount the disk image ("Let's go with the
   tar.gz release file").
8. **An app that cannot replace itself offers to move, when an update is
   waiting.** The offer is made where the game would otherwise install,
   never at a launch with no newer build ("Let's offer it when an update
   is waiting").
9. **A new app lifts the mark.** A copy that macOS would not let be
   replaced is marked by its path and its inode number. An app the player
   puts at that path by hand is another app and gets one automatic try;
   nothing expires, and a marked copy is offered the move ("A new app
   there", 2026-12-26, for UPD-007's plan). Nothing else retries by itself:
   only `--update-now` tries a marked copy again, and only a swap of it that
   succeeds clears its mark (as built, UPD-007).

### Owner's decisions (2026-12-27, at the first runs in a window)

10. **The question is the game's own dialog, drawn over the legal screen.**
    In a window the owner looked at the legal screen for 40 seconds and did
    not see the four lines: they read as legal text ("Yes, it blends in").
    "I don't like the text blending into the legal screen; we need to make
    it draw on top of the legal screen so it is more obvious, perhaps with a
    box or window around it." Of three looks (the game's dialog, a box with
    today's keys, a screen of its own) the owner chose the game's dialog.
11. **Three answers, and only Don't Ask Again is kept.** Move and Update,
    Later, Don't Ask Again. The lit answer starts on Later, and Esc or B says
    Later; Later keeps nothing, so the next launch that finds a build asks
    again ("Later, or Don't Ask Again"). This settles the gate the final
    review left on a press meant for the skip prompt
    ([the gates](#milestones-1), under UPD-008). Decision 12 changed which
    answer is lit.
12. **Move and Update is lit first, and the arrow keys step the answers**
    (2026-12-27, before any run of the dialog in a window): "Let's allow
    the arrow keys to work and make the Move and Update option the default
    selected option". The owner was told what it changes: after the half
    second in which no answer counts, a stray Enter, a controller's A or a
    click starts the move; Esc, B and a right click still say Later, and
    Later still keeps nothing. So decision 11's settlement of the gate now
    rests on the half second and on Esc alone, not on the lit answer
    ([the gates](#milestones-1)).
13. **No question: the game moves itself, and says so afterwards**
    (2026-12-27, after the first run of the dialog in a window, which the
    keyboard answered and the tool passed 18 of 18): "I change my mind
    about the legal screen popup; how about we just automatically move the
    game to Applications without asking the user, and when the game next
    loads, on the first load after it was moved, show a toast telling the
    user the game was moved to Applications for auto-update purposes, with
    some instruction telling the user how to disable auto-update if they
    want." This replaces decisions 10 to 12 and the "not now" of the
    section's first decisions; the dialog and its three answers go.
14. **The old copy stays as built, and the notice is a timed pop-up**
    (2026-12-27, a question card). Of "as built today" and "always hand
    over" for the copy left behind, the owner chose as built: opened again
    it runs as the old build, and at its next due check that finds a newer
    build it updates the copy in Applications and starts that one, now
    without asking. Of a timed pop-up, a pop-up with a line that stays on
    the file-select screen, and a box that waits for OK, the owner chose
    the timed pop-up, told that one can be missed.

Decisions 13 and 14 are designed under [The move without a
question](#design-1) below, which the owner approved on 2026-12-27 ("Build
the move without a question"). [Its task plan](self_update_upd_007_auto_move.md).

Decisions 10 and 11 are designed under [The question as a
dialog](#design-1), which the
owner approved on 2026-12-27 ("Build the question as a dialog"). They were
built that day ([task plan](self_update_upd_007_dialog.md)) and removed the
same day: the owner answered the dialog once in a window, by the keyboard,
and then decided against it (decision 13).

### Approaches

| Approach | Cost | Verdict |
|---|---|---|
| Sparkle | A bundled Objective-C framework with helper programs to sign and notarize; a second feed, throttle and window beside the game's own; an ed25519 key in CI (decision 3) and a download address taken from a feed (an anti-goal); its window takes no gamepad, and no rollback after a failed start. | Rejected by decision 6. |
| The game mounts the `.dmg` (`hdiutil` as a helper) | No new release file. Helper processes with their own time limits, a volume left mounted when the game dies or the player skips, no ROM-free harness without a real image; the packager's own notes record `hdiutil` hanging. | Rejected by decision 7. |
| The app as a `.tar.gz`, unpacked by the game, swapped whole | One more release file. The Linux tarball's path with a different last step; fixtures test it without a Mac. | **Chosen** (decision 7). |
| The file-by-file swap, as Windows | `.old` and `.edited` files inside a sealed app, and a broken seal between renames. | Rejected in drafting. |
| Reading the disk image's format in the game | A UDIF and HFS+ reader. | Rejected in drafting. |

### Calls made in drafting

The owner saw these on 2026-12-26 and accepted them ("Nothing's missing");
each can still be corrected. Where one says that a copy is offered the move,
since decision 13 (2026-12-27) such a copy moves without a question on
Automatic, and has the offer, the page's **Move and Update**, on Notify and
after a skipped launch.

- **The whole app is swapped**, as an AppImage is one file. The previous
  app is kept under `Data/Updates/`, not beside the new one, so
  `/Applications` never shows two copies; the three-start rollback
  restores it from there.
- **An update must carry the owner's signature.** In place of the per-file
  list, the game checks Apple's code signature on the staged app: valid,
  with no file outside the seal, and meeting the running app's designated
  requirement, which names the identifier, the Team ID and the Developer
  ID certificate (owner decision, 2026-12-26; the check had been "the same
  identifier and Team ID", which UPD-005 measured a development-signed
  copy to pass). This is decision 3's hardening on the Mac, with no new
  key: Apple's seal lists every file's hash.
- **Where a moved app goes:** `/Applications` when the player can write to
  it, otherwise `~/Applications`, which the game makes when it is missing.
  Player data does not move. The folder must also be on the disk of
  `Data/Updates/`, since a move is a rename and nothing is copied; a player
  with neither folder on that disk has no destination. Where macOS refuses to
  place the app in the first folder, the same staged app goes to the next (as
  built, UPD-007).
- **"Not now" is asked once.** *Replaced by decision 13 (2026-12-27):
  nothing is asked and no answer is kept; see "The move without a question"
  under [Design](#design-1). As it was:* after it, a launch never stopped
  for the offer again; the file-select line and the page's button stayed.
  Builds come out several times a day, so asking for each would have been
  asking at nearly every check. From decision 11 until decision 13, both
  of 2026-12-27, this held for Don't Ask Again alone, and Later was asked
  again at the next launch whose check was due.
- **Notify and Off.** Notify never holds the launch, so it gets the line
  and the button only. Off gets nothing. `--update-now` moves in any mode, as
  it installs in any (as built, UPD-007; until decision 13 it asked first).
- **An account that is not an administrator's:** UPD-005 measures whether
  the game can update such an install in place. If it can, those players
  update with no question. If it cannot, they get the move offer and a
  line saying to delete the old copy, which the game cannot remove. The
  second is what is built: such a copy counts as one in a locked folder and
  lands in `~/Applications`, and the page says "The old copy can be deleted."
  while the copy it came from is still in one of the two folders (as built,
  UPD-007). It was not measured on a standard account.
- **The disk image stays mounted** after a move, for the player to eject.
- **No administrator's password**, ever. A copy that can neither update
  nor move shows "Build N is out (read-only)." and Open Release Page, as
  on the other platforms.

Made while writing this section. The owner saw these six with the section
and approved it on 2026-12-26 ("Approve it"); each can still be corrected:

- The release file is `Iron-Sights-macos-arm64-update.tar.gz`. The name
  says what it is for, so a player choosing a download takes the disk
  image.
- A release build does not compile the Mac's updater until UPD-008 turns
  it on (the CMake option `GE_MAC_UPDATER`, off by default), and until
  then `package_macos.py` refuses a tree with the option on and a game that
  holds the updater's code (as built, UPD-006). The row's default is Automatic
  and `midas.ini` keeps what it is given, so a build that shipped with the
  Mac's updater present but off would leave `mode=off` in players' files.
- The game does not check notarization itself. CI publishes only a
  notarized, stapled app (MAC-006), and the signature check holds the
  update to the owner's Developer ID.
- The move is the one write outside the install's program files and
  `Data/Updates/` (an anti-goal above). Since decision 13 (2026-12-27,
  built the same day) it happens without a question on Automatic, and on
  Notify only by the page's **Move and Update**, and only to one of the two
  folders named. A test
  build never writes there: it takes its folders from `GE_UPDATE_TEST_APPS`,
  has none without it, and refuses one that is, or lies in, a real
  Applications folder (as built, UPD-007).
- **The copy left behind by a move.** It stays where it was (the disk image, a
  folder the player cannot write to), and a player may open it again. Every
  copy shares one `Data/Updates/`, so: the journal's confirmation and its
  count of starts act only for the copy the journal placed; a copy is never
  replaced by one that is not newer; and when the old copy's due check finds
  a newer build on Automatic, it installs that build over the copy in
  Applications by the ordinary swap, or just starts that copy when it already
  is that build, without a question (decisions 13 and 14). On Notify it does
  so only from the page. Until decision 13 it asked the same question first,
  and a Don't Ask Again ("not now" until the dialog), kept in the shared state
  file whichever copy had asked, stopped it from asking.
- **A translocated copy is not resolved** (as built, UPD-007). macOS may run
  a download that Finder never moved from a random read-only path, and
  finding the original takes a private call. Such a copy is offered the move
  as a locked one. The rule does not know the original as the running app, so
  an original in an Applications folder is replaced there and kept for the
  rollback like any older copy. From reading; not measured.
- **The measurements are made on one macOS.** The owner's Mac runs
  27.2.1 (corrected 2026-12-26);
  the download supports 11 and later, and the guard on app bundles exists
  from 13 and has changed between versions. As the release notes already
  say of 11 to 14, the others are supported and not run. What covers them
  is the updater's own rule: a swap the system refuses leaves the install
  as it was, is written to the update log, and marks that copy as one that
  cannot update itself, so it shows "Build N is out (read-only)." and Open
  Release Page and does not try again at each check. A launch then only
  checks; `--update-now` still tries a marked copy, and a swap that succeeds
  clears the mark (as built, UPD-006). A marked copy is offered the move, to
  another path than its own: one in `/Applications` is offered
  `~/Applications` (as built, UPD-007). A second Mac or a
  virtual machine on an older macOS would turn this into a measurement;
  that is the owner's to offer.

### Design

**The release file.** `package_macos.py` writes
`Iron-Sights-macos-arm64-update.tar.gz` from the same signed bundle the
disk image holds, after the app's notarization and stapling: one top
folder, `Iron Sights.app/`, entries in a fixed order with fixed owners and
times, the executables' mode bits kept, and no extended-attribute or
AppleDouble entries. It is listed in `SHA256SUMS-macos-arm64.txt` beside the
image. The package check unpacks it with the format's plain rules and runs
`codesign --verify --deep --strict`, `stapler validate` and `spctl` on what
comes out, and holds its file list to the image's bundle. CI releases,
attests and leak-scans it with the other Mac files (26 release files, up
from 25).

**Finding the install's package.** `Contents/Resources/package.txt`, with
`flavor=macos-arm64-app`, written before the bundle is signed. There is no
`SHA256SUMS.txt` in the bundle; the seal stands in for it. `FLAVORS` and
the C table gain the flavor, with a new kind, `PORT_UPDATE_KIND_BUNDLE`,
and `Iron Sights.app` as the folder inside the archive. A game that is not
in a bundle (a build tree, the platform check's stand-in) has no
`package.txt`: the log says "this copy cannot update itself" and the page
"This copy cannot update." (corrected 2026-12-26).

**Checking.** As on the other desktops: the build-info file through
`releases/latest/download/`, the tag from its `release_url`, the throttle
and the state file. Nothing changes.

**Downloading and installing.**

1. Download the `.tar.gz` and the sums file to `Data/Updates/<tag>/` and
   check the package's hash.
2. Unpack into `Data/Updates/<tag>/staged/Iron Sights.app` with the tar
   reader, under the rules it has: no absolute path, no `..`, no link. The
   player-data rule (`portUpdatePackagePath`) is applied to paths under
   `Contents/Resources/`, where `Data/shaders_base.txt` is a program file. An
   entry outside `Contents/`, a name that is not ASCII and a repeated entry
   are refused (as built, UPD-006).
3. Check the staged app's signature (the call above). A failure leaves the
   install untouched and counts as a failed check.
4. Write the journal, then exchange the staged app and the installed one in
   one step (`renamex_np`, `RENAME_SWAP`), so that there is always an app at
   the install's path, and rename the old one to
   `Data/Updates/<tag>/previous`, without `.app` so that Finder and Spotlight
   show no second copy. Where the system refuses the exchange, two renames do
   it: the installed app to `previous`, the staged one into its place. Each
   move is journalled first, and a failed one is undone from the journal (as
   built, UPD-006). `/Applications` and the player's Library are on
   one volume on a stock Mac; where they are not (an app on another disk),
   nothing is copied: the app cannot replace itself (as built, UPD-006).
   No swap begins once a mission is loading: the build then waits for the
   next launch, which does not wait out the 12 hours. A mission started while
   a swap is in hand waits for it before it loads, at most 10 seconds, in
   `portUpdateLeaveStage`, called from `src/boss.c`; past that it loads, and
   the swap may end under it (as built, UPD-006).
5. Restart with the original arguments, by the updater's own `execv`, as on
   Linux (as built, UPD-006).

For step 4 the app and its folder must be writable and on the disk of
`Data/Updates/` (as built, UPD-006); when they are not, see "An app that
cannot replace itself".

**Confirming the new build.** As above: an unfinished journal is undone at
the next start, a finished one counts starts, the legal screen confirms
and deletes the previous app, and a third start without that puts the
previous app back and records the bad build. On the Mac the journal names
the app it placed, and only that app counts a start or confirms, where
`portUpdateConfirm` and the count had taken any copy that reads the journal
for the new build, which a second copy sharing `Data/Updates/` would be. While
one copy's install waits to be confirmed, another copy's is refused (as built,
UPD-006). That refusal is a result of its own (`PORT_UPDATE_BLOCKED`), and the
page says "Start your other copy first." An app placed where none was has no
previous app: the journal says `old_id=0`, and at the third start without the
legal screen the app is taken away, the build recorded as bad, and the process
ends, since there is nothing to restart into (as built, UPD-007).

**An app that cannot replace itself.** The game finds this out as it does now
(`canInstall` in `port_update_ui.c`), with the Mac's rule: the app or its
folder cannot be written, the app is on another disk than its data, or the
system refused an earlier swap of it (as built, UPD-006), or a disk cannot be
read (as built, UPD-007). With no folder that could take the app, such a
copy's launch only checks, in the background, and the page says "(read-only)"
and has Open Release Page. With one, an Automatic launch whose check is due
holds the legal screen for the check, which a press skips; other copies'
checks stay in the background (as built, UPD-007; until decision 13 a kept
"not now" or Don't Ask Again also stopped the hold). Then, when a check has
found a newer build:

- *Automatic, at a held launch.* The move starts without a question
  (decision 13; "The move without a question", below), when the folder rule,
  asked again with the build the check found, still gives a destination. It
  downloads, stages and checks the new build as above, places it at the
  destination, and starts it there; the app the player ran is not copied.

  *Replaced, the record of what was built first (UPD-007; removed on
  2026-12-27):* in place of installing, the indicator asked, once:

  ```
  Build 452 is out, but this copy
  cannot update itself.
  Enter or click: move to Applications and update
  Esc or right-click: not now
  ```

  A controller was named its own two buttons. The mouse answered by its
  buttons, a left click for yes and a right click for not now, since the
  legal screen has no pointer; and no answer counted in the question's first
  half second, so that a press meant to skip the check would not give one.
  The half second did not achieve that (the final review's gate, under
  UPD-008 below). These lines and their two answers gave way to a dialog with
  three (decisions 10 and 11, "The question as a dialog" below), whose Don't
  Ask Again was recorded in `Data/Updates/state.txt` (`move_declined`), and
  the dialog to decision 13.
- *The Updates page.* The first button is **Move and Update** where it would
  be Open Release Page, in every mode but Off. The watch, open in a mission,
  never moves or installs. The button is there only while a folder can take
  the app. When a mission loads during a move begun on the page (as built,
  UPD-007): a placing that has begun is waited for, at most 10 seconds, and
  the moved app starts in place of the mission; a move whose download or
  signature check ends in the mission is dropped, with nothing placed and only
  a log line to say so; and one that ends as installed in the mission, because
  the app was there already or the 10 seconds ran out, starts the moved app at
  the first frame of the title stage after it. The page does not say that the
  build starts next time, since this copy's next start is the old build.
- *The file-select line* is unchanged: "Build 452 is out - System >
  Updates".
- *The destination.* `/Applications` when writable, else `~/Applications`.
  An `Iron Sights.app` already there is replaced only when its signature
  is the owner's, and by the same swap; anything else of that name is left
  alone and the next folder is tried. With no folder left the page shows
  "Build 452 is out (read-only)." and Open Release Page. A copy there
  that already is the build found, or a newer one, is started as it is:
  nothing is downloaded or placed, and it is recorded as the moved app all the
  same. The rule is asked before the download and again before the placing. A
  destination is known by its resolved path (`realpath`), so that a linked
  folder, `..` or another letter case is neither taken for another place nor
  journalled under a name the started app does not know itself by; the running
  app is never a destination. When macOS refuses a placing, all is undone, the
  staged app is kept and the next folder is tried; only a refusal does that.
  Any other failure ends the run, because the journal may still be live (as
  built, UPD-007).
- *The start.* The game becomes the moved app by the updater's own `execv`,
  with the same arguments and environment, not through Launch Services (as
  built, UPD-007). The Dock and Launch Services then knew the app by its new
  place (measured with the probe). A limit: for that one session macOS's
  privacy system still names the old copy as responsible, so a permission
  asked for then may be judged against it; the game asks for none that is
  known. When the start fails, this copy keeps running, and the page's button
  tries it again.
- *Afterwards.* The game runs from the new place and updates itself from
  then on. The page's status line says where it now is: "Runs from
  /Applications now." or "Runs from ~/Applications now.", by the folder's
  resolved path, in place of "Up to date" or "Last check failed" until the
  moved app's first update in place. A test build's own folders are shown by
  their last name (as built, UPD-007). The rollback
  treats the moved app like any installed build: a third failed start
  removes it and records the build as bad, and the player's old copy is
  where it was. Nothing starts the old copy for the player. Where the move
  replaced an older app, that app is put back instead (as built, UPD-007).

**Where the code goes.** The bundle kind's staging, swap, undo and recovery
are plain C over files in `port_update_bundle.c`, `port_update_bundle_swap.c`
and `port_update_bundle_plan.c`, called from `port_update.c` and
`port_update_swap.c`, and the rules for when a swap may begin and which copy
may install are in `port_update_gate.c` (as built, UPD-006); the recovery
half of the swap's file was split out into `port_update_bundle_recover.c` in
UPD-007, where a move goes is in `port_update_move.c`, and when a launch moves
by itself (until decision 13, when the player was asked) is in
`port_update_offer.c`. They are compiled
by the ROM-free harness on every platform, with the signature check passed in
as the transport is. What only a Mac has sits under `__APPLE__` beside the
Mac's other code (`port/src/port_macos*.c`; `port_macos_update.c` as built,
UPD-006): the signature check through the Security framework's C interface,
the bundle's path, the destination folders and the start of a moved app (the
last two are UPD-007's). CMake builds the updater for macOS desktop video
builds as for Windows and Linux, only with `GE_MAC_UPDATER` on (as built,
UPD-006), never for tvOS (the Apple TV has no in-game updater), a comparison
build or a headless one. No file under `port/fast3d/` changes.

**The question as a dialog (decisions 10 and 11, 2026-12-27; built that day
and removed the same day by decision 13).** *Nothing of it is in the game:
"The move without a question", below, replaced it. What follows, "As built"
included, is the record of what was designed and built, in the words of that
day.* It replaced the four lines above; when it was asked, what a yes did and
the page's **Move and Update** did not change. Where the build differed from
what follows, "As built" at the end says how.

```
   Iron Sights - a fork of Project Midas
  TWYCROSS BOARD OF GAME CLASSIFICATION
        . . . the legal screen, dimmed . . .
 +----------------------------------------------+
 |    Build 452 is out. This copy cannot        |
 |    update itself where it is.                |
 |    Move it to Applications and update?       |
 |                                              |
 |  Move and Update   [Later]   Don't Ask Again |
 +----------------------------------------------+
        . . . the legal screen, dimmed . . .
```

- *The look.* The sheet, the text colour and the lit answer of the dialog the
  folder menus ask "Are you sure?" with (`portDlg` in `src/game/front.c`:
  black at 70 %, `PORT_DLG_TEXT`, `PORT_DLG_PICK`), centred on the legal
  screen, with the text at full size. The legal screen behind it is dimmed
  by one black layer at about 50 % (a drafting call: the owner judges it in
  the window). The indicator's gap holds only the check's progress lines
  again, at full size: the four lines and their 0.7 scale go
  (`port/src/port_startup.c`).
- *The answers.* Left to right: **Move and Update**, **Later**, **Don't Ask
  Again**. The lit one starts on Move and Update (decision 12; it started on
  Later until then). It is changed as in the game's dialog: on the shipped
  keyboard layout with A and D, one step a press, with a controller's C
  buttons, or with the pointer moved onto an answer; and, in this question
  alone, with the Left and Right arrow keys (decision 12). Enter or E, a left click, or a controller's A, Z or
  Start gives the lit answer; Esc, Q, `[`, a right click, or whatever else
  presses B, says Later whichever is lit. "As built" has the detail. The
  dialog names no keys, so the lines that named them go (`controlFor`,
  `portUpdateOfferAcceptKeys`, `portUpdateOfferLine`).
- *A correction to what the owner was shown.* The card said a click counts
  only on an answer. The game's dialog does not work so: a click gives the
  lit answer wherever the pointer is. That is kept (a drafting call). While
  the lit answer started on Later a stray click, Enter or Esc all said
  Later; since decision 12 a stray click or Enter after the first half
  second starts the move, and Esc or a right click says Later.
- *What each answer does.* Move and Update is today's yes. Later closes the
  dialog and lets the legal screen go on; nothing is fetched and nothing is
  written, and the next launch whose check is due and finds a build asks
  again. Don't Ask Again is today's "not now": it writes `move_declined=1`,
  and no launch asks again. After either, the page keeps **Move and Update**.
- *The pointer.* The legal screen has none, and a mouse alone must be able to
  reach every answer (AGENTS.md, input idioms). The menu's pointer is shown
  while the dialog is up.
- *The settle time stays* (a drafting call): no answer counts in the dialog's
  first half second. It stops one press from both skipping the check and
  confirming, and since decision 12 it is all that stands between a press
  made for the screen before and the move.
- *The test build's answer* becomes `GE_UPDATE_TEST_ANSWER=yes|later|never`;
  `no` goes. The end-to-end `declined` case becomes: Later, and nothing is
  fetched or written; a launch made due asks again; Don't Ask Again, kept; a
  further due launch asks nothing; the page's button still moves.
- *Its cost.* While it is up: three filled rectangles (the dim layer, the
  sheet, the lit answer; seven as built, with the border's four) through the
  menus' own fill, three lines and three answers of text. Nothing during play.
  A fixed number of triangles through an existing path, so no benchmark
  (AGENTS.md, render performance).
- *Left to the builder.* The game's dialog is private to the folder menus,
  holds a one-line title of 47 characters and has a fixed height and a
  width for short answers: either it learns a title of several lines and
  gets a small door for the legal screen, or the same look is drawn in the
  updater's file from the same constants; one dialog is better than two.
  How the pointer is shown. Whether the dialog's sounds can play at the
  legal screen; silent if not. The dialog's size in each text style.
- *Verification.* The rules as plain functions (the lit answer, the three
  results, the settle time, that only Don't Ask Again writes). A hidden
  picture of the dialog, looked at. Then in a window, with the owner: each
  of the three answers given by the keyboard, the mouse and a controller.
- *As built.*
  - The sheet is not the folder menus' 70 % black. Over the dimmed legal
    screen that sheet could not be told from its surroundings, and the
    legal text showed through the question (a hidden picture). On the
    legal screen the dialog has a sheet of black at 94 % and a thin border
    in the text's gold; the folder menus' dialogs are as they were. A
    drafting call made while building, for the owner to judge in the
    window. At 94 % a faint trace of the legal text ("PRESIDENT", "Suitable
    only") can still be found in the picture when looked for.
  - The pointer is put 20 units under the sheet when the dialog opens,
    where it covers neither the question nor an answer, and back when it
    closes. At the picture's middle, its usual place, it covered a word.
  - The keyboard, on the shipped layout, by reading (the binds in
    `port/src/video.c` and `port/src/joy_port.c`, `portDlgTick` and
    `menu_init` in `src/game/front.c`). A and D step the lit answer left and
    right, one step a press: they are C left and C right. They are the Move
    keys too, so with W and S they also slide the pointer. The arrow keys
    did nothing until decision 12 (below). Enter (the main one, not the
    keypad's) or E gives the lit
    answer; Esc, Q or `[` says Later. A left click gives the lit answer and a
    right click says Later, wherever the pointer is. The pointer starts under
    the sheet, where A and D step cleanly. While it is over an answer it
    lights that answer whenever it moves, which A and D make it do, so a step
    is lost there. An N64-style controller in player 1's place takes A, D, W
    and S away from the dialog; Enter, E, Esc and the mouse stay.
  - A controller steps the answers with the right stick (the C buttons)
    and moves the pointer with the left; on a Pro or Standard layout the
    D-pad does not step them. The folder menus' dialog is the same.
  - The dialog is the folder menus' own, through a door in
    `src/game/front.c` (`port/include/port_front_dialog.h`); there is one
    dialog, not two. Its sounds play at the legal screen: in the recording
    the step's sound stands clear, and the closing one comes just before the
    intro's music and is less cleanly separated from it.
  - Seven filled rectangles, 14 triangles, while it is up; in a wide window
    the renderer draws the dim layer as three, so nine and 18.
  - Later asks again only at a launch whose check is due, 12 hours after the
    last one. A player who says Later and starts the game again the same
    evening is not asked.
  - A dialog closed from elsewhere while the question is up (only a
    harness gets there) drops the question, with a line in the log.
  - `GE_UPDATE_TEST_ANSWER` takes `yes`, `later` or `never`; the
    end-to-end `declined` case has the four launches given above.
  - Decision 12, as built. `PORT_UPDATE_OFFER_LIT` is 0: Move and Update
    is lit when the dialog opens. A new press of the Left or Right arrow
    key steps the lit answer one place, stopping at the ends, once a press
    and with the dialog's click; Up and Down are not read. Only this
    question does it: the question's own file reads the two keys
    (`stepByArrows` in `port/src/port_update_offer_ui.c`) and steps the
    dialog through one more function of the door (`portFrontDlgStep`), so
    the folder menus' dialogs are as they were. The keys are followed from
    the question's first frame and step only once the half second is over,
    so one held from before steps nothing. An arrow the player has bound to
    a control the dialog already hears is left to that control, so one
    press never steps twice. Nothing is read in a run that takes no input,
    and nothing steps while the console is open. By reading and by the
    rule's tests: no hidden run can press a key, so the owner's sitting is
    the arrow keys' first run. A tap that goes down and up between two
    frames is missed.
  - Not done: the three answers by a person's keyboard, mouse and
    controller, and the dialog's size in the other text styles.

**The move without a question (decisions 13 and 14, 2026-12-27; approved
and built the same day, [task plan](self_update_upd_007_auto_move.md)).** It
replaces "The question as a dialog" above; *As built*, at the end of this
list, says where the build differs from the bullets before it. What a move does
(the build that is fetched, checked and placed, the two folders and their
order, the start, the rollback, the copy left behind) does not change: only
who says yes, and what the player is told.

- *Intent.* A Mac player who opens the game from the disk image, from
  Downloads or from a locked folder should end up with a game that updates
  itself, as a Windows or Linux player does, without being stopped at the
  first screen by a question they did not see or did not understand. The
  owner looked for 40 seconds without seeing the first form of the question
  and set the second aside after one run.
- *When it moves.* Exactly when the question was asked until now: Updates
  is on Automatic, a launch's check finds a newer build, this copy cannot
  replace itself, and one of the two Applications folders can take it. The
  launch is held on the legal screen with the indicator's lines, as any
  Automatic update holds it, and the game restarts from the new place. The
  trigger stays the owner's first decision ("when an update is waiting"):
  the move places the new build, and nothing of the running copy is copied
  (a drafting call: a move with no update waiting would need a copy of the
  running app, which nothing here does).
- *Notify, Off and `--update-now`.* Notify never moves by itself: it keeps
  the file-select line and the page's **Move and Update**. Off does
  nothing. `--update-now` moves, as it installs, in any mode.
- *No way to say no beforehand.* Automatic is the row's default, so a fresh
  download opened from the disk image moves at its first launch that finds
  a build. `move_declined` and Don't Ask Again go with the question. A
  player stops it afterwards by setting Updates to Notify or Off, which the
  pop-up names; that does not undo a move. Nothing is deleted by a move:
  the old copy stays where it was.
- *The anti-goal it changes.* The section's drafting call said the one
  write outside the install's own files "happens only after the player
  says yes". It now happens without a yes, on Automatic only, to one of the
  two folders named, and never with an administrator's password. A test
  build still writes only to the folders `GE_UPDATE_TEST_APPS` gives it.
- *The pop-up.* At the moved game's first start, and only then, a boxed
  pop-up at the top right, in the look of the achievements pop-ups (a dark
  panel, a heading, a few lines), over whatever screen is up: the legal
  screen, the titles, the file-select screen. It comes up with the first
  frame, stays about 12 seconds and fades; it takes no input and stops
  nothing. Text, printable ASCII, a drafting call for the owner to correct:
  heading `MOVED TO APPLICATIONS`; body "Iron Sights now runs from
  Applications so it can update itself. The old copy can be deleted. To
  turn updates off: Iron Sights > System > Updates". The body says "your
  Applications folder" where the move went to `~/Applications`. It is drawn
  by the updater's own small pop-up, not by the achievements code, which a
  build may lack and which a harness run never starts.
- *Shown once.* The move writes a mark with `moved_to`; the moved game's
  first start that reaches the legal screen (the start the journal
  confirms) shows the pop-up and clears the mark. A start that fails and
  is rolled back shows nothing, and clears the mark with the move's other
  keys. The old copy never shows it. A second move (the old copy at a later
  check, into a place that already holds the game) is an update of the
  moved copy and shows nothing.
- *What stays on the page.* "Runs from /Applications now." (or
  `~/Applications`) and "The old copy can be deleted." are as built, on Iron
  Sights > System > Updates, where updates are turned off. They tell a
  player who missed the pop-up less than it did (by the code, corrected
  2026-12-27). "Runs from ... now." shows only while no newer build is
  available, no run is in progress and no installed build waits for the next
  start, and only until the moved app's first update in place. "The old copy
  can be deleted." shows under that line alone, and only when the old copy
  still lies in one of the two Applications folders: after a move from a
  disk image or from Downloads it never shows.
- *The copy left behind* (decision 14): as built. Its check, when due and
  finding a newer build, updates the copy in Applications and starts it,
  with no question; between checks it runs as the old build.
- *What goes.* The dialog on the legal screen and all that was built for
  it: the door in `src/game/front.c` (`portFrontDlg*`,
  `port/include/port_front_dialog.h`), the dialog's title of several lines
  and wider sheet, the dim layer, the arrow keys, the three answers' rules,
  `move_declined`, and `GE_UPDATE_TEST_ANSWER`. `front.c` returns to what
  it was before the dialog, which is less for the upstream merge to put
  back. The end-to-end `declined` case goes; `move` and its fellows run
  with no answer given, and a new case shows the pop-up once.
- *Inputs.* The pop-up asks nothing, so no input is needed for it. The
  page's **Move and Update** is reached as built.
- *Cost.* The pop-up is a fixed handful of rectangles and a few lines of
  text for about 12 seconds of one launch; nothing during play after that,
  no pass, no shader, no GL query.
- *Left to the builder.* The pop-up's size and place in the 440 by 330
  space and at wide windows; its fade; whether it needs the fonts'
  prefetch; the mark's name; how the hidden cases show it (a picture, and
  a line in the log).
- *Verification.* The rules as plain functions (it moves exactly when it
  asked before; the pop-up shows once, at the confirmed first start only).
  The end-to-end cases with no answer given. A hidden picture of the
  pop-up, looked at. Then in a window, with the owner: a move, the pop-up
  read, and the Updates page's lines.
- *Not measured, as before:* a move on a standard account, a translocated
  copy and the `execv` start with a release build (UPD-008).
- *As built (2026-12-27).* The dialog and all that was built for it are
  gone, and `src/game/front.c` is byte for byte what it was before it.
  Where it differs from the bullets above:
  - *No mark is written.* The pop-up is owed when the state's `moved_to` is
    the app now running and is not `move_told`, a new key that holds the
    place the player was told of (`portUpdateNoticeOwed`,
    `port/src/port_update_notice.c`). So the old copy never tells, and a
    second move to the same place tells nothing.
  - *A rolled-back move forgets where it moved:* `moved_to` and
    `moved_from` are cleared, so an older game put back in Applications is
    not told it moved. Before this they stayed (found by the task's
    review).
  - *When it comes up.* Not with the first frame: at the first frame in
    the front end after the legal screen has confirmed this start, with no
    update run in progress (a run writes back the state it read, and would
    lose `move_told`) and the menu fonts loaded. In the hidden runs that
    was the frame after the first legal screen. It stays 12 seconds of the
    game's own time at any frame rate: 720 sixtieths of a second, fading in
    over 20 and out over 40, advanced at each drawn frame by the tick's
    length (`g_GlobalTimerDelta`). In a mission it neither draws nor counts.
    As first built it counted 720 drawn frames, which is 6 seconds where the
    front end runs at 120 frames a second (found by the final review).
  - *Its look.* Larger than the achievements pop-ups (text at 0.75 against
    their 0.6, 312 units wide against 210), since their size came out
    small in the 440-unit menu view, and its panel is opaque where theirs
    lets the screen through, so that the legal screen's top line does not
    show behind its heading. It lies from 120 to 432 across and 24 to 75
    down in the 440 by 330 view, over the right part of that top line.
    An achievements pop-up starts under it (`portHudReserveTopWide`); the
    two were never seen together, only read.
  - *"The old copy can be deleted."* is left out of the pop-up when the
    copy the move came from is under `/Volumes/`, as a disk image's is: it
    cannot be deleted there. A test build's folder is named by its last
    name.
  - *A press that skips the legal screen* before the move's install begins
    skips the move for that launch, as it skips an Automatic update; the
    next due check moves.
  - *Checked.* The rules' tests in `test_update.sh`; the fourteen
    end-to-end cases with no answer given (`declined` became
    `notify-move`); a hidden picture of the pop-up, looked at. No person
    has seen a move without a question, or the pop-up, in a window, and no
    run has shown the pop-up at 120 frames a second: the end-to-end tool
    plays at 60, and the rule's tests hold the rest.

### To be measured first (UPD-005)

Each is measured on the owner's Mac with two bundles signed with the
Developer ID, before the design above is built on it. A result that breaks
the design returns to the owner.

- **macOS's guard on app bundles.** Since macOS 13 the system watches
  changes to an installed app by another program. Does a notarized app
  that renames its own bundle out of `/Applications`, and a new one in,
  run without a prompt or a refusal? The same for an app that Finder
  copied from a quarantined disk image.
- **An install the player cannot rename.** With the app in a folder that
  refuses writes, can the game swap the app's `Contents` instead? The
  folder is simulated without a second account; who owns an app that such
  a player dragged into `/Applications` needs a real standard account, or
  the measurement is skipped and those players get the move offer.
- **Starting a moved app.** After `execv` into an app at a new path, do
  the Dock and the system know the app by its new place, or must the game
  start it through Launch Services and exit? *They do, also when the app
  already had a Dock icon at the old place (UPD-007's Task 1); see "The
  start", above.*
- **The signature check from C.** That the Security framework's calls
  accept the released app, refuse one with a changed, added or removed
  file, and refuse one signed by another identity; and what they cost in
  time on the bundle, 9.5 MB unpacked (corrected 2026-12-26).

### Verification

- `test_update.sh` gains the bundle kind: staging from a tar fixture, a
  refused signature, the exchange and the two renames (as built, UPD-006) and
  their undo on an injected failure, recovery, the three-start restore, the
  destination rule, when a launch moves by itself, and when the pop-up is owed
  and for how long (in place of the once-only "not now", gone with
  decision 13). It runs at every width on every platform.
- The Mac's end-to-end run is a tool of its own, `update_e2e_macos.py`, not a
  case of `update_e2e.py` (as built, UPD-006): a `GE_UPDATE_TEST` build
  packaged twice and signed with the Mac's development identity, served on
  127.0.0.1. Build 100 updates itself to 200 in a folder it can write to; in a
  read-only folder it only checks (as built, UPD-006). From a read-only disk
  image it moves without a question and installs 200 into a folder a test
  build is given (`GE_UPDATE_TEST_APPS`), never the real `/Applications`: six
  cases of the move, and a seventh that presses the page's Install. Since a
  hidden run takes no input and cannot open the page, `GE_UPDATE_TEST_PRESS`
  runs the page's first button (as built, UPD-007; `GE_UPDATE_TEST_ANSWER`,
  which answered the question, went with it). Hidden windows.
- `update_cycle.py` gains `macos-arm64-app` in Automatic and Notify: the
  app from release N's disk image, in a folder of its own with
  `GE_DATA_ROOT` set, updates to N+1 with the ROM, saves and settings
  unchanged.
- The owner's list, about 15 minutes: a release downloaded in a browser,
  dragged to `/Applications`, updating itself; the same release run from its
  disk image, moving and updating without a question, and its pop-up; on
  Notify, the page's button, with a controller, with the keyboard and with
  the mouse. (Until decision 13 the list had the question's answers.)
- The package check, the 64-bit gate, the platform check and the crash
  cases as for any Mac change. No benchmark (nothing new per frame); the
  late-load audit once, as UPD-003 ran it.

### Milestones

Each gets its own task plan before it starts.

**UPD-005 - The measurements and the release file.**
([Its task plan](self_update_upd_005.md).) The four measurements
above, recorded in FORK-095. `package.txt` in the bundle, the flavor in
`package_identity.py`, the `.tar.gz` from the packager with its checks, and
CI's release of it. Changes no game code. Done when a release carries the
file and the measurements say the design stands, or the owner has settled
what they changed.

**UPD-006 - The Mac's swap.**
([Its task plan](self_update_upd_006.md).) The bundle kind, the signature check, the
swap, restart, recovery and rollback, behind the CMake option; the harness
and the e2e's in-place case. Done when a test build updates itself on the
Mac and every check above that does not need the offer passes.

**UPD-007 - The move offer.**
([Its task plan](self_update_upd_007.md), approved by the owner on
2026-12-26.) *As the milestone was set. The question, its "not now" and its
answers by each input were removed by decision 13 (2026-12-27): "The move
without a question", under [Design](#design-1). The rest stands.*
The launch's question, **Move and Update**,
the destination rule, the once-only "not now" (Don't Ask Again since the
dialog), the start of the moved app,
and what UPD-005 decided for an account that is not an administrator's.
Checked with every input the Mac has: keyboard, mouse and controller, each
able to give both answers. Done when the e2e's disk-image case passes. It
passes; the inputs were read in the code and tested as button masks, and no
device has given an answer in a run (as built, UPD-007).

*The first runs in a window (2026-12-27, the owner at the Mac):*

- `update_e2e_macos.py` has `--by-hand`, which leaves out the test build's
  answers and presses and lets the game read the keyboard, the mouse and a
  controller, and `--frames`, which gives the person time. Its first two
  runs by hand failed through the tool: every run sets `GE_NOINPUT=1`, and
  the switch did not yet leave it out.
- The update in place (`automatic --visible`, twice, 14 of 14 each): the
  owner saw one window open and stay, and no restart.
- The move, yes by the keyboard (`move --visible --by-hand --frames 2400`):
  Enter was taken 17 seconds after the question, the build was placed, started
  and confirmed, 17 of 18. The eighteenth is the frame limit: the owner
  closed the game. What the window and the Dock did at the start of the
  moved app was not noticed.
- The question itself went unseen in a window; decisions 10 and 11 replaced
  it with the dialog, and decision 13 removed that.
- Not run: an answer by the mouse or a controller; "not now" by any device.
  They will not be, since nothing is asked any more. The page's lines and
  button are for the owner's next sitting (under UPD-008, below).

*Not measured at UPD-007's close (2026-12-27; the three lines about the
question have had nothing to measure since decision 13):*

- a real Applications folder with the game: only the probe went there, in
  Task 1;
- one copy replacing another in a real Applications folder;
- a standard (not an administrator's) account; another macOS version;
- a translocated copy;
- the Updates page's lines and its button, seen or pressed by a person: no
  hidden run can open the page, and the test press runs the button's action;
- an answer from any input device (since given once: yes, by the keyboard,
  on 2026-12-27);
- the question in a window: there is one picture, from a hidden run (since
  seen, or rather not seen: decision 10);
- whether the question fits in the other text styles;
- whether anything appeared on the screen during the first probe run of Task 1
  (21:38 on 2026-12-26): the owner has been asked and has not answered;
- a mission that loads during a move, in any of its outcomes;
- a moved app that cannot be started.

*What UPD-006 left for it (2026-12-26; all built or settled since, see the
notes marked UPD-007).* The whole of the offer. Whether
this copy can replace itself is already answered, by `portMacAppReplaceable`
and `portMacSameDisk` (`port_macos_update.c`) and the mark `no_swap` in
`Data/Updates/state.txt`, which names the app's path (and its inode number, as
built, UPD-007): a swap of that app that
succeeds clears it, another copy's refused swap replaces it, since there is
one mark, and a moved app is no longer the one it names. Then still to settle
or measure: how a moved app is started and the move itself (both measured in
Task 1), and standard accounts (still not measured).
The probe's two notarized builds are kept in `build/mac/update-probe` for
that.

Found by the review of UPD-006 as a whole, and settled by UPD-007 as each
says:

- **Decided on 2026-12-26 (owner's decision 9): a `no_swap` mark was permanent
  for a player without a command line.** Any refusal but another disk's sets it, a
  passing one too. Only a swap that succeeds clears it, only `--update-now`
  may try one, and the page offers a marked copy no Install. The mark names a
  path, so an app the player puts there by hand stays read-only as well. An
  app already in `/Applications`, where the exchange was never measured, would
  have no way out. Two ways, from the review: key the mark to the path and the
  build (or the app's inode), so that a new app gets one try; or let the mark
  expire. The mark now holds the inode number (as built, UPD-007).
- A copy blocked by another copy's unconfirmed install shows an Install button
  that always fails, and only the log says why. If that other copy is never
  opened again, this one never updates. The page now says "Start your other
  copy first."; the rest stands (as built, UPD-007).
- The journal cannot express an install with no old app: a plan needs an
  `old_id`, and `portUpdateSwapBundle` refuses when nothing is at the app's
  path. Placing an app in Applications also needs a destination other than
  `env->bundle` and a restart path other than the running executable's. It
  can now: `old_id=0`, `portUpdatePlaceBundle` and `portUpdateAppStart` (as
  built, UPD-007).
- `state.txt` is rewritten whole: a run's end drops any key that copy's build
  does not know, and overwrites what the game thread wrote during the run. The
  "not now" key had therefore to be in the first Mac build that has the
  updater, and be written only when no run is busy. Both held (as built,
  UPD-007) until decision 13 removed the key. The same goes for `move_told`,
  which the game thread writes for the pop-up: it waits for the run to end.
- A failed `stat` in the disk rule is noted as "another disk"; the offer will
  give that reason. The log now says "its disk cannot be read", and the offer
  gives no reason (as built, UPD-007).

**UPD-008 - Release and hand-over.** The option on for release builds; the
real release cycle; the owner's list; the release notes, README, the disk
image's `START-HERE.txt`, the row's help text, [releases.md](releases.md)
and [the macOS guide](macos.md) say that the Mac updates itself; a
`WHATS_NEW.md` line. Done when a Mac that installed release N plays N+1
without the player downloading it.

Mac builds released before UPD-008 have no updater. Every Mac player
downloads one more build by hand.

*What UPD-006 leaves for it (2026-12-26),* to settle before the option is
turned on:

- "Only the app the journal placed confirms" is held by path alone. A second
  process of the old build, started before the swap and drawing its legal
  screen after it, confirms the install, and the new build loses its rollback.
  It takes `open -n` or a direct start during the download. The remedy is to
  record the app's inode number at startup and count or confirm only when it
  is the journal's `new_id`; comparing builds would break the end-to-end run,
  whose restarted process keeps `GE_UPDATE_TEST_BUILD=100`.
- Only the Mac's packager refuses `GE_UPDATE_TEST`; the Windows and Linux ones
  do not. Once the refusal of the updater is lifted, a test game whose cache
  was changed is no longer caught either. All three should then refuse a game
  that holds the text `GE_UPDATE_TEST_DOWNLOADS`.
- A mission's wait for a swap handles no events, so a wait of seconds may show
  the wait cursor: look at it in the visible run.
- The 10 second deadline running out in a real game, and the next start then
  counted and confirmed, have no test.
- `update_cycle.py` leaves the Mac's flavor out until this milestone adds its
  leg.

*What UPD-007 leaves for it (2026-12-27, with its final review's findings):*

Two gates, each to be passed before the updater is turned on. There were
three; the first, about the question, went with decision 13 (below the two).
**Both passed on 2026-12-27**, at Task 1's sitting of
[UPD-008's task plan](self_update_upd_008.md), measured with the game
itself as a notarized test build
([FORK-095](../../fork_changes/FORK-095.md), "UPD-008's two gates,
measured with the game"): from a signed image, which macOS does not
translocate and which is a release's own case, and from an unsigned one,
which it does. In both the game took its copy for one that cannot replace
itself, moved, started by `execv`, confirmed and showed its pop-up;
Gatekeeper asked its one question and macOS nothing after the restart; a
key and a controller button answered in the moved game.

*Measured so far (2026-12-27).* No release has the updater, and a game built
outside CI refuses to update itself, so the owner chose: the notarized probe
now, and the game itself, notarized as a test build, as the first task of
[UPD-008's task plan](self_update_upd_008.md). The probe, opened by the
owner from a download-marked disk image without being dragged anywhere, ran
translocated, checked a staged version's signature, placed it in
`/Applications` and in `~/Applications` and became it by `execv`; Gatekeeper
asked once at the first open, and nothing else was asked or refused
([FORK-095](../../fork_changes/FORK-095.md), "UPD-008's two gates, measured
with the probe"). The gates stayed open until the game had done the same,
which it did the same day (above).

- **The start by `execv` is measured with a release build before the updater is
  turned on.** After it macOS's privacy system names the old copy as
  responsible, and may judge the moved app's first session by it. That a
  permission asked for then does no harm is reasoned, not measured.
- **A copy that macOS runs translocated is measured with a release build before
  the updater is turned on.** It is not resolved to its original, and what the
  move then does is from reading only. A download opened where the browser
  left it is likely the move's commonest player. (Measured on 2026-12-27:
  not for the image. An app on a signed disk image is not translocated, and
  every release's image is signed, so the commonest player runs the game
  from the image's read-only volume.)

*The gate that went (removed by decision 13, 2026-12-27).* It was how a press
made for the skip prompt is kept from answering the question. There is no
question to answer now: a press skips the check, or the move until its install
begins, for that launch, no answer is kept, and the next due check moves. As
the review left it, the held check said "Press Esc or click to skip" ("Press
any button to skip" for a controller), and the question that replaced it was
answered by the same inputs after 30 frames: Esc, Q, `[`, a right click or a
controller's B said "not now" for good (`move_declined=1`); Enter, E, a left
click, or a controller's A, right trigger or Start said yes. FORK-095 has the
whole list, under Task 7. The review's options, none chosen, were a "not now"
within about 2 seconds of the prompt counting as a skip, a settle time of
about 1.5 seconds, and an answer only when no answer button had been pressed
since the prompt. Decision 11 settled it another way (Later was Esc's answer
and kept nothing) and decision 12 changed that the same day (Move and Update
lit first, so that a stray Enter, left click or A after half a second started
the move, which the owner chose knowing it).

To settle or fix (all of these were done in UPD-008's Tasks 2 to 5 on
2026-12-27, as [FORK-095](../../fork_changes/FORK-095.md) records under
"UPD-008 Tasks 1 to 6 built"; the list is kept as the review left it):

- A page move that a mission's load overtakes is dropped and the press is not
  kept ("The Updates page", above). Decide whether to keep the staged app and
  place it at the next title frame, or to tell the player.
- "Start your other copy first." outlasts the other copy's confirmation, and
  the moved copy itself can show it. Show it only while the journal names
  another app and is unconfirmed.
- The rollback of a moved app with no older app says "restarting", then that
  it cannot, and the game is gone with no word to the player. Give that case
  its own note, and consider a message box.
- A missing `~/Applications` under a home that is itself a link gives no
  destination. Test it.
- A moved app whose start waited for a mission's end is started by its path
  alone, without a look at whether it is still the app placed there (its inode
  number) or at its signature (`startMoved` in `port_update_ui.c`).
- `finish` in `port_update.c` ignores a state write that fails: on a full disk
  after a place that succeeded, `moved_to`, `moved_from` and the outcome are
  lost without a line.
- The button's help line (`@updates_action` in `port_option_help.c`) does not
  mention moving.
- First of all, split `scripts/port/test_update_place.c` (622 lines of 628) and
  `port/src/port_update.c` (613).

Cases to add before the updater is turned on (added in UPD-008's Task 5:
the first four as end-to-end cases, the last as rule tests, with a case
for the ten-second deadline besides):

- the old copy opened again after a move that was confirmed;
- a blocked copy, and its line on the page;
- a mission that begins during a page move, in each of its outcomes;
- a moved app whose start fails;
- a refused place whose undo is refused too, and a journal that cannot be
  written during a place: the paths that leave a journal for the next start.

And from before the final review:

- Everything under "Not measured at UPD-007's close", above, that needs a
  release build or the owner at the Mac: the real Applications folders with
  the game, one copy replacing another there, a download opened where the
  browser left it (a translocated copy, likely the offer's commonest player),
  the page seen and pressed, each text style, a move that ends in a mission,
  a moved app that cannot be started, and a standard account or another macOS
  if there is one.
- The visible runs by hand, `update_e2e_macos.py --visible --by-hand`, which
  leaves the page's press to the person. Two were made on 2026-12-27 while
  the game still asked (a yes by the keyboard to the four lines, and one to
  the dialog); none since the question went. The rest are the owner's
  sitting, below.
- Known limits, in FORK-095 under Tasks 4 to 7: three races with another app
  or an empty folder put at the destination within a few system calls; the
  mission report lost when the moved app starts after a mission; the signature
  check on the game's thread at boot when an app of that name is at a
  destination, to be measured with the release app.
- Of the tasks' minor findings (FORK-095, under "UPD-007 closed"), those the
  final review gave to this milestone:
  - *Code.* `replaceRule` stats the app on every call. The swap's look whether
    an app is there is apart from `placeApp`'s, with the failure block written
    twice. The home's fallback is written twice. The first folder's refusal is
    lost from the log. The watch dims `Runs from ... now.` and has no row for the old copy's
    line.
  - *Tests.* That a locked or ineligible copy is named before an unreadable
    disk, and the unreadable disk in the test of every answer; a folder that
    cannot be made giving way to the next (a missing `~/Applications` is the
    common case for a standard account); how `GE_UPDATE_TEST_APPS` is split;
    the refusal when the system names no home, which is compiled and not run;
    the end-to-end tool's `follow`; a positive control for "not held", which
    rests on a skip line that is missing; the checks of a clean end, which the
    killed move and the third start skip.
  - *To look at.* Where
    `hdiutil create -srcfolder` mounts its temporary image; the probe's
    `moved-start` Dock check, only if the probe is run again.

*What the move without a question leaves for it (2026-12-27; the dialog,
and what it had left here, went with decision 13):*

- The owner's sitting was made on 2026-12-27 with the test build (see
  [FORK-095](../../fork_changes/FORK-095.md), "The move without a question
  in a window"): a move seen, the pop-up read and found good as it is, the
  page's lines and button found clear, by the mouse. Left of it: the page
  by the keyboard and a controller, and all of it with a release build in
  a real Applications folder.
- Nothing asks beforehand, so what the player reads must say it: the disk
  image's `START-HERE.txt`, the release notes and the Updates help (the
  row's, `mode`, and the page's, `@page_is_updates` and `@updates_action`, in
  `port_option_help.c`, and `tools/midas_ini_help.txt`) must say that on
  Automatic a Mac copy that cannot update where it is moves itself to
  Applications. None does today; `START-HERE.txt` also says that the game
  runs from the disk image and never updates.
- An app already in Applications that the old copy merely starts (the
  `move-start` case; `alreadyThere` in `port_update_move.c`) also shows
  MOVED TO APPLICATIONS at that start, though nothing was moved. A heading
  true of both is for the owner's look at the words.
- A copy on an external disk is told nothing of the old copy, in the pop-up
  or on the page, though it could be deleted: its path is under `/Volumes/`
  as a disk image's is. The other way round, a copy in a locked folder is
  told it can be deleted, which only someone who can write there can do.
- `move_told` is never cleared. A player who deletes the moved app and is
  later moved to the same place again is not told.
- After `--update-now` the pop-up names how to turn updates off even when
  they are Off: its words do not depend on the mode.
- The pop-up looked at in each text style, in a 320-unit menu view, and
  with an achievements pop-up up at the same time (read, never seen).
- `--update-now` moving in any mode has no kept case: it was run once by a
  scratch script, on Notify and on Off. The switch is passed on to the moved
  app, whose own forced check runs before its first start is confirmed; in
  the tool's runs, where the moved app is made to believe it is still build
  100, that left "build 200 is not confirmed yet" as the state's outcome,
  with the app confirmed and `moved_to` right. By reading, a release's
  moved build ends "up to date" there, over the move's own outcome.
- A translocated copy that came from a disk image is not under `/Volumes/`,
  so its pop-up says the old copy can be deleted.
- A moved game whose first start ends before the pop-up comes up, and whose
  next launch updates in place, is never told: an update in place clears
  `moved_to`.
- A run reads the state before it takes the update lock and writes all of
  it back, so a run in another copy at the same moment can lose `move_told`
  and the player is told twice. Older than the pop-up.
- A second move over an app that was itself moved, rolled back, loses the
  page's "Runs from ... now." line though that app still runs from there.
  A rollback that finds another app in its place, or the old one gone,
  keeps `moved_to` and `moved_from`.
- No end-to-end case rolls a move back over an older app (the rules' tests
  do), and `move-rollback`'s failed starts run one frame, so its "told of
  no move" could hardly fail there.
- The pop-up's draw calls were not counted and nothing was timed (a fixed
  two rectangles and four lines of text for 12 seconds of one launch).

### Needed from the owner

- **For UPD-005, if wanted:** a standard account on the Mac, to see who
  owns an app such a player installs. No session creates one. And, if
  there is one, a second Mac or a virtual machine on macOS 13 to 15 for
  the guard's measurement.
- **For UPD-008:** the owner's list above.

### Left to the builder

- The tar's exact form, and the Security framework calls used.
- The journal's lines for a bundle, and where under `Data/Updates/` the
  previous app is kept.
- How the mouse gives both answers on the launch screen, and the wording
  of each new line at the watch's width. Settled: the lines as quoted above
  (as built, UPD-007). The mouse gave its answers by its two buttons, then by
  the dialog's pointer, and since decision 13 there is nothing to answer.
- How the chart of downloads (FORK-145) counts the new file: it ends in
  `.tar.gz`, so `download_stats.py` takes it for a package as it stands.
- Whether `update_cycle.py` takes release N's app from the disk image or
  from the `.tar.gz`.

## Later (not planned here)

- An ed25519-signed manifest, with the public key in the game (decision 3's
  hardening).
- A "new version, reload" banner in the web build.
- macOS, after MAC-006, through Sparkle or a bundle swap. *Planned on
  2026-12-26 as UPD-005 to UPD-008, [above](#macos-upd-005-to-upd-008): a
  bundle swap by this updater, not Sparkle.*
- A **Roll back to previous build** row.

Release notes in the game were on this list until 2026-12-05. They are now
FORK-117: a What's New page under System and a notice on the file-select
screen after an update, both drawn from the `WHATS_NEW.md` lines compiled into
each build. It is outside UPD-001 to UPD-004, whose status below is unchanged.

## Milestone status

| Milestone | Status | Notes |
|---|---|---|
| UPD-001 | Done (2026-11-28) | On `main` as 0f82e0d; every CI job passed, including `test_distribution.py` (36 tests) and both Linux jobs' `test_sentry_linux.py`, which ran `package_identity.check` on the built tarballs, Steam Deck ZIPs and extracted AppImages; release `build-453.1-0f82e0da71ea` is the first with `package.txt`. `package_identity.py` writes `package.txt` and checks each package (FORK-095). Locally: `test_distribution.py`'s five new tests pass on Windows and in the x86_64 release image, and the zips packaged from `build_win` and `build_win64` (21 files each) pass `package_identity.check`. |
| UPD-002 | Done (2026-11-28) | On `main` as 87c8d4a, with fixes a63b6fe and db85471 after CI caught a file missing from CMake's updater list, a buffer GCC 13 flagged, and two undeclared wide-string calls in the MinGW tree. Every CI job passed on db85471 (`test_update.sh` at both widths, the three gate trees, the narrowing and prototype checks, the macOS job, the packaged Windows and Linux builds), and release `build-457.1-db85471e61ea` is the first with the updater, off by default. The updater (FORK-095) with no screens yet: it runs only with `[updates] mode=automatic` or `--update-now`, and the default is `off` until UPD-003. No strict-tier file changed (libcurl already followed redirects). Locally: `test_update.sh` passes at 64 bits (x86_64 release image) and 32 bits (`midas-lp64-i686-video`); `update_e2e.py` passes all eleven checks on a 32-bit Windows `GE_UPDATE_TEST` build; `build_win`, `build_win64` and the test tree build and link; `lp64_diagnostics.py gate` compiles a 64-bit Linux video tree, 402 files with 0 failures; narrowing finds none; `unprototyped --check` passes; `lp64_casts.py` and `lp64_overlays.py check --no-defects` pass; `test_linux_launcher.py` passes. A MinGW x64 gate tree in this container lacked SDL headers for 11 renderer and input files (none of them the updater's), so CI's tree is the check there. A 64-bit Linux video link and the Linux packages are first built by CI. |
| UPD-003 | Done (2026-11-28) | On `main` as 334e1d1, with 8441b97 after CI's `tests` job found the new `mode` key missing from the comparison's `all` profile. Every CI job passed on 8441b97, and release `build-463.1-8441b979f9fa` is the first with the screens and Automatic as the default. The Updates page in both menus, the legal-screen indicator with its skip, the file-select notice, the launch's run on a worker thread from the first frame, and Automatic as the default (FORK-095). Deviations from the design above: no total size in the indicator (nothing the check reads gives it), the folder's install shows its progress on the page's status line rather than the legal screen, the watch never installs (it is open in a mission), and the status line leaves out a failure's reason. Locally: `test_update.sh` passes at both widths with check-only and cancel cases; `update_e2e.py` passes 18 checks (Automatic held the legal screen, installed, restarted and confirmed; Notify found the build and installed nothing); captures of the legal-screen indicator and the folder's Updates page were reviewed; the watch's page was not captured, and Skip, Cancel, Install and What's New were not pressed in a run. `build_win`, `build_win64` and the test tree build; the 64-bit gate compiles 403 files with 0 failures; Dam's late loads match the build before. |
| UPD-004 | Done (2026-11-28) | `scripts/port/update_cycle.py` runs the real release cycle on all eight flavors in Automatic and Notify (FORK-095). The first run, from `build-463.1-8441b979f9fa` (build 708) to `build-467.1-323fb8bf21ae` (build 712), passed 14 of 16 cases: the i686 tarball and Steam Deck ZIP installed but lost the player's edited file, because a 32-bit Linux `stat` fails on 64-bit inode numbers and the updater took every installed file for missing (no `.old` copies, so no rollback, on such a disk). 11cc113 builds `port_update_files.c` and `port_update_startup.c` with `_FILE_OFFSET_BITS=64` in a 32-bit Linux build; every CI job passed, and from its release, `build-469.1-11cc113e0332` (build 714), to `build-471.1-46159797d7e3` (build 716) all 16 cases passed (132 checks). `START-HERE.txt` (Windows and both Linux), the Steam Deck notes, `DATA-README.txt`, CI's release notes and [releases.md](releases.md#in-game-updates) describe the updates. 0cb97d1's `publish` job was refused with HTTP 403 twice and published no release; the cause was not found. |
| UPD-005 | Done (2026-12-26) | [Task plan](self_update_upd_005.md); figures and limits in [FORK-095](../../fork_changes/FORK-095.md). First release with the archive: 787.1; build 788.2's passed the checks of an updater's download. Notarized probe, one Mac (macOS 27.2.1, administrator's account). **Swap:** the whole bundle, in a writable folder, `/Applications` and `~/Applications`, also of a copy dragged from a quarantined image (Gatekeeper asked at the first open, not at the next, of a version 2 already run there with no quarantine mark). In one that refuses writes (a stand-in: the user's own, write bit off) it gave `EACCES`; swapping `Contents` worked, the app being writable. **Signature:** the running app's designated requirement accepted the sound copy and refused six altered or re-signed; identifier and Team ID alone accept a development-signed one, so the requirement is the check (owner, 2026-12-26). **Moved app:** known by its new path after `execv` or `open`. **Not measured:** the restart by `execv` after a swap (Launch Services reopened it); one app changing another copy in an Applications folder, as the move does; prompts during swaps there (none by the logs, under a rule changed after the first run; nobody watched); a standard account, other macOS versions, a rollback of either swap, a signed or really downloaded image, a version new to the Mac, a staged copy with a quarantine mark, `swap-contents` or `execv` in an Applications folder. **For UPD-006:** swap the whole bundle; check the designated requirement (the seal alone: 27 to 37 ms, ad hoc game app, warm files; the requirement on the game and a cold disk are not timed); test its own rollback and restart. **For UPD-007:** a player who cannot write to the app's folder gets the move offer; start the moved app through Launch Services: `execv` from an app already in the Dock is not measured, nor an app run from the disk image or a translocated path. |
| UPD-006 | Done (2026-12-26) | [Task plan](self_update_upd_006.md); detail and limits in [FORK-095](../../fork_changes/FORK-095.md). Behind the CMake option `GE_MAC_UPDATER`, off by default and refused by the packager: no Mac release updates itself. **Built:** the bundle kind, staging and the signature check; the one-step exchange with two renames as its fallback, its undo, recovery, confirmation and three-start rollback; no swap once a mission is loading; a copy that cannot replace itself only checks. **Ran, on one Mac (macOS 27.2.1), hidden, development-signed:** `update_e2e_macos.py`, 7 cases and 139 checks in 150 s: a real game replaced itself and restarted by `execv`, rolled back, refused two bad signatures, and kept a swap and a mission's load apart; the signature check took 9 to 11 ms over the full runs. At `ab674513`: the 64-bit gate (411 and 466 files, 0 failed), `test_update.sh` at both widths, the Mac harnesses (70 passed, 2 skipped by name, after a skipped case that failed them there and on CI was removed), the platform check (16 and 7 cases), a default release tree's package with no updater in it (6 checks), the crash cases (9), and the same 1542 late loads in Dam with and without the updater. **Not seen:** the window and the Dock across a restart (no visible run). **Not measured:** an install asked from the Updates page; the exchange and the swap in an Applications folder; an app on another disk, or a swap the system refuses, in a real game (only the harness has run the two renames); a standard account; another macOS version; a Developer ID build's own requirement; a real kill in mid-swap or a power loss; the 10 second deadline running out; a Windows run of `update_e2e.py` since its change. **For UPD-007:** the move offer, how a moved app is started, standard accounts and the owner's decision on the `no_swap` mark, as listed under [its milestone](#milestones-1). |
| UPD-007 | Done (2026-12-27) | [Task plan](self_update_upd_007.md), approved by the owner on 2026-12-26 with its nine departures; detail and limits in [FORK-095](../../fork_changes/FORK-095.md). Behind `GE_MAC_UPDATER`, off by default and refused by the packager: no Mac release moves or updates itself. **Built:** the held launch's question (its first form had two answers, the dialog's three; both removed since by decision 13, below); **Move and Update** on the page; the folder rule; a placing with no old app, its undo and its three-start rollback; the start of the moved app by `execv`; the mark by path and inode; a blocked copy's own result and line. **Ran, on one Mac (macOS 27.2.1):** Task 1's notarized probe moved into both Applications folders with no refusal (in `~/Applications` the case did not pass: another application's banner came up). At `3e6c59f2`, hidden, development-signed: `update_e2e_macos.py`, 14 cases and 326 checks in 326 s, seven of the cases new: a real game moved itself from a read-only disk image, replaced an older copy, started one already there, left another signer's app alone, rolled a move back, and installed from the page's button. Also the 64-bit gate (412 and 518 files, 0 failed), `test_update.sh` at both widths, the Mac harnesses (70 passed, 2 skipped by name), the platform check (16 and 7), a default release tree's package with no updater in it (6 checks), the crash cases (9), and the same 1542 late loads in Dam with and without the updater. **Not seen by a person:** the question, the page or a move (no leave for a visible run). **Not measured:** a real Applications folder with the game, and one copy replacing another there; a standard account; another macOS version; a translocated copy; the page's lines and button; an answer from any input device; the question in a window and in other text styles; whether anything appeared during the first probe run (the owner has not answered); a mission that loads during a move; a moved app that cannot be started. **Final review (2026-12-27):** no critical finding; the record corrected and small fixes made. It found that a press made for the check's skip prompt can answer the question, Esc or B for good: the owner decided the remedy on 2026-12-27 (below). It also found that a page move still downloading when a mission loads can be dropped without a word. **Not run:** the MinGW x64 gate tree (CI's); a Windows run of `update_e2e.py` since its change. **For UPD-008:** the list under [its milestone](#milestones-1), with its gates: the start by `execv` and a translocated copy measured with a release build. **In a window (2026-12-27, the owner at the Mac):** the update in place showed one window and no restart (14 of 14, twice); the move after a yes by the keyboard placed, started and confirmed (17 of 18, the owner closed the game); the question went unseen, as legal text. **Decided then and built the same day** ([task plan](self_update_upd_007_dialog.md)): the question is the game's dialog over the dimmed legal screen with Move and Update, Later and Don't Ask Again, Later lit and kept nowhere ([decisions 10 and 11](#owners-decisions-2026-12-27-at-the-first-runs-in-a-window)). At `d382c882`, hidden: the fourteen cases, 341 of 341 checks in 331 s; the 64-bit gate (412 and 518 files, 0 failed); a default release tree's package. **Not seen or answered by a person:** the dialog; each of its three answers by the keyboard, the mouse and a controller; the page's lines and button. **Changed the same day** ([task plan](self_update_upd_007_auto_move.md), decisions 13 and 14): after one run of the dialog in a window (a yes by the keyboard, 18 of 18) the owner set the question aside. A copy on Automatic that cannot replace itself now moves without asking, the dialog and all built for it are removed (`front.c` is as before it), and the moved game says so once in a pop-up at its first start. At `2139a2b9`, hidden: the fourteen cases, 340 of 340 checks in 310 s; the 64-bit gate (412 and 520 files, 0 failed); a default release tree's package. That commit was then rebased over documentation commits to `365bb66c`, with no source file changed. After the final review of the change the pop-up's 12 seconds are the game's own time at any frame rate, no longer 720 drawn frames (`d5956f8a`); on that tree before its commit, hidden: the fourteen cases, 340 of 340 checks in 311 s. **In a window (2026-12-27, the owner at the Mac, the test build):** a move without a question, watched (27 of 27): the pop-up seen and read, its look "good as it is", the restart smooth, no pop-up at the moved game's next start; then on Notify the page's lines and **Move and Update** found clear and pressed by the mouse, the game restarted and the pop-up came, and the moved game's page said where it runs from. **Not seen by a person:** the page by the keyboard or a controller; any of it with a release build in a real Applications folder. |
| UPD-008 | Done (2026-12-28): the Mac's release build updates itself since `build-863.5`, and a real update to `build-864.1` was seen hidden and by the owner's hand | [Task plan](self_update_upd_008.md), approved by the owner on 2026-12-27 for Tasks 1 to 6; its Task 7, which turns the updater on, waits for a second word, and Task 8 follows. **Built:** only the app an install placed counts a start, confirms and rolls back (its inode number), and a moved app is started only while it is still the one placed; a rollback that leaves no app has its own note and a message box; the page's and the pop-up's words in four more cases; a missing Applications folder in a home that is a link is a destination; seven more end-to-end cases (21 in all) and the rule tests for what no run can stage; all three packagers refuse a test build by its bytes; the cycle tool's Mac leg and the tool that measures the game from a translocated copy. **Task 1's sitting (2026-12-27):** the game itself, notarized as a test build (two sends to Apple, by the owner's leave), opened from a download-marked image, signed and unsigned: both gates pass. The owner read the Mac's two help lines whole; the error box of a rollback that leaves no app did not show (the app was removed first), was fixed to come before the removal with the owner's wording, and was then seen and clicked. **Task 7 (2026-12-28, on the owner's word of that day):** `macos_build.py`'s release configure line has `-DGE_MAC_UPDATER=ON`, the packager packs such a tree and still refuses a test build, and the Mac's note, the README and the release notes say what the updater does. **Task 8 (2026-12-28, on the owner's word of that day):** the cycle tool's Mac leg passed with releases 863.5 and 864.1 (Automatic installed and confirmed in 8 s, Notify found the build in 3 s); the owner, with release 863.5's image from a browser, saw the move without a question (into the home's Applications folder, because the app in `/Applications` was an ad hoc build the game would not replace), the update in place in `/Applications` by keyboard, and Move and Update on Notify by controller into `/Applications`; the final review found nothing critical or important, and one wave fixed three minor findings (a box before an unfinished place removes itself, a test of the way to stop updates, a stale results file). **Left unverified:** a standard account, another macOS, an older signed release replaced in a real Applications folder, a rollback with a real release. **Measured for the gates so far, with the probe:** a notarized app opened from a download-marked disk image runs translocated and may check, place into both real Applications folders and become the placed app, with Gatekeeper's one question and nothing else (one Mac, macOS 27.2.1, an administrator's account). What UPD-006 and UPD-007 leave for it is listed under [its milestone](#milestones-1); the task plan says which of it is in a task and which is left, with the reason. Detail in [FORK-095](../../fork_changes/FORK-095.md). |
