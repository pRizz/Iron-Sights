# FORK-095 — In-game updater

**Status:** UPD-001 (package identity) is done on `main` (0f82e0d, every CI
job passed; release `build-453.1-0f82e0da71ea` is the first with
`package.txt`). UPD-002 (the updater core) is done on `main` (87c8d4a, fixed
in a63b6fe and db85471; every CI job passed on db85471, and release
`build-457.1-db85471e61ea` is the first with it): a
release package updated itself only when its `midas.ini` set
`[updates] mode=automatic` or it was launched with `--update-now`. UPD-003
(the screens) is done on `main` (334e1d1, fixed in 8441b97; every CI job
passed on 8441b97, and release `build-463.1-8441b979f9fa` is the first with
it): the Updates page in both
menus, the legal screen's indicator, the file-select notice, and Automatic
as the default. The page's What's New button was removed after UPD-003
(owner decision, 2026-11-28). UPD-004 (the real release cycle and
hand-over) is done (2026-11-28): `update_cycle.py` ran every flavor from
build-463.1 to build-467.1 (14 of 16 cases passed), found a 32-bit Linux
large-inode bug, fixed in 11cc113 (every CI job passed; release
`build-469.1-11cc113e0332` is the first with the fix), and then passed all
16 cases from build-469.1 to build-471.1. The plan
was drafted on 2026-11-27 and the owner accepted it
the same day with five decisions. Every CI release counts as an update, with
checks at most twice a day. Automatic mode holds the launch with an indicator
while it downloads and installs, then restarts into the new build. There is
no manifest signing yet. Automatic is the default with no consent screen,
because the player already downloaded the game from GitHub; System > Updates
turns checks off. The held launch allows 5 s for the check and gives up on a
download after 15 s without progress. `AGENTS.md`'s Repo-Local Guidance
points to the plan. The Mac's updater was planned on 2026-12-26 as UPD-005
to UPD-008 (below). UPD-006 (the swap, 2026-12-26) and UPD-007 (the move
of a copy that cannot replace itself, made without a question since
2026-12-27 and told afterwards in a pop-up) are done, behind the CMake
option `GE_MAC_UPDATER`, which is off: no Mac release has either until UPD-008
turns it on. From 2026-12-26 to 2026-12-27 such a copy asked first, by
four lines on the legal screen and then by the game's dialog; paragraphs
below from those days describe the question, its answers, `move_declined`
and `GE_UPDATE_TEST_ANSWER` as they were built, and all of that is removed
("The move without a question", at the end of this file). UPD-005 (the
measurements and the release file) is done (2026-12-26): from
`build-787.1-3c87eade904a` on, CI releases the notarized app as
`Iron-Sights-macos-arm64-update.tar.gz` too, with `package.txt` in the
bundle, and what macOS allows an app to do to its own bundle was measured with a
probe on one Mac ("UPD-005's measurements", below).

**What it is.** [The in-game update plan](../scripts/port/self_update_plan.md)
proposes an **Updates: Off / Notify / Automatic** setting under Iron Sights >
System in both menus. Desktop packages would find newer GitHub releases
through each flavor's existing `build-info.json` asset and check the package
against its `SHA256SUMS` file. They would replace only the allowlisted program
files, with a rename-first swap and a journal, and restart with the same
arguments through FORK-034's restart helper. `Data/`, `midas.ini` and the ROM
stay untouched. A new build that fails to reach the legal screen puts the old
files back by itself. Local, dirty and comparison builds never update. The web
build is out of scope, and macOS was until 2026-12-26. The plan has four
milestones for Windows and Linux (UPD-001 to UPD-004), four for macOS
(UPD-005 to UPD-008, with UPD-005 to UPD-007 done) and a status table.

**UPD-001: package identity.** Every player package now has `package.txt`
beside its executable (`schema=1`, `flavor=`, one of `windows-x86-zip`,
`windows-x64-zip`, `linux-{i686,x86_64}-tar`, `linux-{i686,x86_64}-appimage`,
`steamdeck-{i686,x86_64}`). [`package_identity.py`](../scripts/port/package_identity.py)
writes it, maps each flavor to the release package, checksum file and
build-info file it updates from (`FLAVORS`), and checks a package
(`check`): `package.txt` names the expected flavor, and the package's own
`SHA256SUMS.txt` lists every other file with the right hash and nothing
else. That file existed before; the updater will use it as its list of
program files, so the plan's proposed `package-files.txt` was not added.
[`package_windows.py`](../scripts/port/package_windows.py) adds `package.txt`
to the zip and builds the sums through the module (same format as before).
[`package_linux.py`](../scripts/port/package_linux.py) builds the tarball,
Steam Deck ZIP and AppImage from one AppDir; `write_identity` now rewrites
its `package.txt` and `SHA256SUMS.txt` before each of the three, and
`checksums` writes LF line endings on every host.
[`test_sentry_linux.py`](../scripts/port/test_sentry_linux.py) runs `check` on
the built tarball, Steam Deck ZIP and extracted AppImage in CI. Player data
under `Data/` is unchanged; the package's own `Data/README.txt` and
`Data/shaders_base.txt` count as program files.

**UPD-002: the updater core.** `portUpdateStartup` (`main.c`, before the
arenas are pinned) first recovers. It undoes a swap that a crash
interrupted, counts a new build's starts, and after a third start that never
reached the legal screen it restores the previous files, records the build
as bad and restarts. Then it checks when `[updates] mode=automatic` (read
from `midas.ini` directly) or `--update-now` asks, at most every 12 hours
unless forced. The check fetches the flavor's `build-info.json` from
`releases/latest/download/`, offers only a clean CI build with a larger
`build_number` whose `release_url` names this repository and a valid tag,
then fetches that tag's `SHA256SUMS` file and the package. The package is
streamed to `Data/Updates/<tag>/` and checked, and a zip or tarball is
unpacked into `staged/`. Every file must be listed in the package's own
`SHA256SUMS.txt` with its hash, every listed file must be present,
`package.txt` must name the installed flavor, and no entry may be unsafe or
player data (`midas.ini`, or `Data/` beyond its README and shader list). The
swap renames each current file to `.old` before moving the new one in (a
running Windows executable can be renamed but not overwritten), moves aside
files only the old package listed, and journals each step so a failure
undoes all of it. A file the player edited is kept as `NAME.edited`. An
AppImage is one file renamed over `$APPIMAGE`. The game then restarts with
its own command line (`CreateProcessW`, or `execv` on Linux). The legal
screen's first frame (`portUpdateLegalScreen`, `port_startup.c`) confirms
the build and deletes the `.old` files. A second copy of the game cannot
install at the same time (`Data/Updates/lock`). Local, dirty and comparison
builds never update, and only Windows and Linux desktop builds with video
compile the updater. The updater's lines also go to `Data/Updates/log.txt`,
which outlives the restart. Downloads use the Enhanced Fonts and HD textures
stream transport through `port/src/port_update_http.cpp`, which enforces the
owner's 5 s check and 15 s stall limits from a worker thread. libcurl
already followed redirects, so no `port/fast3d/` file changed and the
gallery is not involved. [`AppRun`](../scripts/port/linux/AppRun) now refreshes
`midas_ini_help.txt` and `Data/shaders_base.txt` in the AppImage's data
folder when they differ, so an updated AppImage's own copies reach it; the
controller files are still seeded only when missing, because players edit
them. `tools/midas_ini_help.txt` documents `[updates] mode`. The key is read
by the updater rather than registered as an option, so it is in neither
menu until UPD-003, which adds the rows and makes Automatic the default.
Sources: [`port_update.h`](../port/include/port_update.h),
`port/src/port_update*.c`, `port_update_files.h`, `port_update_http.cpp`,
the hooks in `main.c` and `port_startup.c`, and `CMakeLists.txt`
(`GE_UPDATER` only on those two files; `GE_UPDATE_TEST`, never shipped,
only on `port_update_startup.c`). The game's own `isdigit` (`src/str.c`) and
`string.h` (no `strncmp`, `strcpy` or `strcat`) shadow the C library's, so
the updater uses neither.

**UPD-003: settings and screens.** `[updates] mode` is now the option row
`mode` (`port_options.c`, section `[updates]`, labelled **Updates**: Off /
Notify / Automatic), bridged to `port/src/port_update_ui.c` like Crash
Reporting's, and **Automatic is the default** (`PORT_UPDATE_DEFAULT_MODE`).
`video.c` loads the row section-aware after the options' defaults are
captured and no longer logs `mode` as an unknown control. The launch's run
no longer blocks `main`: `portUpdateStartup` recovers and decides what the
launch runs (Automatic or `--update-now` installs, Notify checks), and
`portUpdateFrame`, called once a game frame from `boss.c`'s main loop beside
`portStateFrame`, starts it on the first frame on a worker thread and
collects it. (`videoStartFrame` was the first choice, but with the render
thread on, the default at 120 Hz, the sim thread never calls it.) A run
`GE_FRAMES` limits, or one with `GE_NOUPDATE` set, never runs at launch, so
the audits and CI's smoke runs of CI-built packages stay offline; a
`GE_UPDATE_TEST` build pointed at a local fixture still does. The core
gained `check_only`, progress and cancel callbacks (`PortUpdateEnv`),
`portUpdateEligible`, two results (`PORT_UPDATE_AVAILABLE`,
`PORT_UPDATE_CANCELLED`), and `newest_tag` and `outcome` in
`Data/Updates/state.txt`; a cancel stops the run before anything moves, and
the swap is never cancelled half way. While the launch's Automatic run
works, the legal screen holds (`portUpdateLegalHold` in `front.c`'s
legal-screen tick) and `port_startup.c` draws two lines in the gap above the
music credits: "Checking for updates...", "Downloading build N - X MB" or
"Installing build N - restarting", and "Press Esc or click to skip" (or
"Press any button to skip" when player 1 last used a controller). Esc, a
click and every pad button reach that screen as player 1's buttons; a skip
cancels the run, counts as a finished check, and is refused once the swap
has begun. The total size is not shown because no file the check reads
gives it. After an install in the front end the game restarts; one that
finishes in a mission waits for the next start. In Notify (and in Automatic
when a found build was not installed) the file select's build stamp gains
"Build N is out - System > Updates". Iron Sights > System >
**Updates** in the Options folder and on the watch (`PORT_SHEET_IS_UPDATES`,
`PORTWATCH_IS_UPDATES`, `GE_MENU=zupdates`) shows the mode row, six lines on
what the modes do, a status line ("Up to date (build N).", "Build N is
available.", "Last check failed.", "Downloading: X MB" and the like), a
first button that follows the state (Check for Updates, Cancel, Install
Build N, or Open Release Page, the newest build's release page, where this
copy cannot install). Both menus draw it from one `PortDownloadPage`
(`portUpdatesPage`). UPD-003 also shipped a What's New button that opened
that page after the folder's Yes/No window (on the watch, after a second
press); the owner removed it on 2026-11-28, because the releases CI
publishes on every push do not yet say what changed, so the page has one
button and no `@updates_news` help line. The releases quote `WHATS_NEW.md`
since FORK-116, and FORK-117 gives the game its own What's New page and a
notice after an update; the updater tells it that a build was just
installed (`portWhatsNewAfterUpdate` in `portUpdateLegalScreen`).
The watch is open in a mission, so its button checks or cancels and never
installs. The page's
files (the state, `package.txt`, a write probe of the program folder) are
read on the first frame, not when a menu opens. The status line leaves out
the failure's reason, which is in `Data/Updates/log.txt`: the transport's
reasons are too long for the watch's 29 characters. Help lines are in
`port_option_help.c`, and `tools/midas_ini_help.txt` documents the modes,
the skip, `GE_NOUPDATE` and `GE_FRAMES`. Sources:
[`port_update_ui.h`](../port/include/port_update_ui.h), `port_update_ui.c`,
`port_update_page.c` and `port_update_run.h` (the page, since UPD-007),
`port_update_app.h` (the glue `port_update_startup.c` now exports), and the
hooks in `boss.c`, `front.c`, `port_watchpages.c`, `port_watchpages.h`,
`port_options.c`, `port_startup.c`, `video.c` and `port_download_page.h`;
`GE_UPDATER` is defined for those files too. Inputs: every row and button is
an ordinary option or action, which keyboard, mouse and gamepad already
confirm, adjust and back out of; the legal screen's skip takes each of
them. The web build has no updater, so browser touch has none of these
screens.

**Why it differs from upstream.** Upstream has no updater. This fork
publishes a release on every push to `main`, and updating by hand means
replacing program files while keeping `Data` and `midas.ini`
([releases.md](../scripts/port/releases.md)).

**Validation.** The plan commits were documentation only and ran the
standards checks. For UPD-001, `test_distribution.py`'s new
`PackageIdentity` tests (each Windows zip's flavor and full sums, the Steam
Deck ZIP after the tarball's identity, every flavor against the packagers'
asset names, refused packages, unknown flavors and schemas) pass on Windows
and in the `midas-linux-release-x86_64` image. The suite's other failures
are the same before the change: on Windows,
`test_bundling_copies_strips_and_relinks_every_library`, and in that image the
two tests that need a 32-bit compiler. The zips packaged from the local
`build_win` and `build_win64` trees (21 files each) pass
`package_identity.check`. No game code changed, so no game build, gallery
or benchmark is needed. In CI on 0f82e0d both Linux jobs' `test_sentry_linux.py`
ran `check` on the built tarballs, Steam Deck ZIPs and extracted AppImages,
and `test_distribution.py` ran its 36 tests; every job passed.

UPD-002, locally: [`test_update.sh`](../scripts/port/test_update.sh) passes at
64 bits (in the `midas-linux-release-x86_64` image) and at 32 bits (in
`midas-lp64-i686-video`). It covers SHA-256 vectors, settings, tags, paths,
the flavor table against `package_identity.py`'s, a zip install and its
confirmation (edited file kept, obsolete file removed, player data
untouched), the throttle (a failed check counts), a rollback after three
starts, a failure mid-swap that undoes every earlier step, refused releases
(tampered file, unsafe path, player-data path, other flavor, not CI,
missing, corrupt download), an interrupted swap, a tarball install with a
pax long name, and an AppImage install, all against fake releases from
[`update_fixture.py`](../scripts/port/update_fixture.py). CI's tests job runs
it. [`update_e2e.py`](../scripts/port/update_e2e.py) passes all eleven of its
checks on a 32-bit Windows `GE_UPDATE_TEST` build with the local ROM: the
installed build found the release on 127.0.0.1, downloaded, unpacked and
swapped its own files while running, restarted, and the new process counted
its first start and confirmed at the legal screen, with player data and
`midas.ini` untouched, about a second after launch. `build_win`,
`build_win64` and the test tree build and link. `lp64_diagnostics.py gate`
compiles a 64-bit Linux video tree (402 files, 0 failures); `narrowing
--check` finds no narrowing, and `unprototyped --check` passes after the
updater stopped using the C library's string functions that the game's
`string.h` lacks. A MinGW x64 gate tree in this container lacked SDL headers
for 11 renderer and input files, none of them the updater's, so CI's tree is
the check there. `lp64_casts.py check` and `lp64_overlays.py check
--no-defects` pass, after the updater dropped nine casts the overlay review
flagged. `test_linux_launcher.py` passes with a new case for the AppImage
refresh. A 64-bit Linux video link and the Linux packages are first built by
CI. CI's first run on 87c8d4a failed two jobs. GCC 13 at 64 bits
flagged a 16-byte buffer for a `long` (`port_update_swap.c`; the local GCC
11 image had not). And `port_update_swap.c` was missing from CMake's updater
list, so the macOS headless build, which has no updater, kept it and left 17
references undefined. Both were fixed in a63b6fe. Its CI run then passed
every gate tree (gate, gate-video and gate-mingw compiled with 0 failures),
`test_update.sh` at both widths and the macOS job, but `unprototyped
--check` found `wcslen` and `wcscpy` undeclared in the MinGW tree's
`port_update_startup.c` (the game's `string.h` again). The restart now uses
`lstrlenW` and `lstrcpyW` from `windows.h`; a local MinGW x64 tree lists no
updater call, and `build_win` and `build_win64` rebuild. No benchmark or
late-load audit was run: nothing is drawn or computed
per frame, and the stage loads are unchanged. The work happens at boot
before the window opens; the legal screen's first frame does one journal
read, plus about twenty deletes on the start after an install.

UPD-003, locally: `test_update.sh` passes at 32 and 64 bits in
`midas-lp64-i686-video`, with two new cases: a check-only run reports the
build and its tag without moving a file and reports only the checking phase,
a full run reports checking, downloading and installing in order, and a run
cancelled while checking or while downloading moves nothing, counts as a
check, and installs on the next try. `update_e2e.py` now runs two cases on a
32-bit Windows `GE_UPDATE_TEST` build with the local ROM, both passing
(18 checks): Automatic, with `--slow 6` stretching the package over six
seconds, held the legal screen with "Downloading build 200 - 7.5 MB" and
"Press Esc or click to skip" (screenshot reviewed), installed, restarted
and confirmed about nine seconds after launch; Notify found build 200 at
launch, recorded it with its tag, installed nothing and did not restart. A
capture of `GE_MENU=zupdates` from that Notify install showed the Updates
page with the mode row reading Notify, the six lines, "Build 200 is
available." and the Install Build 200 and What's New buttons. The watch's
page was not captured (the `GE_JOYPORT_AUTO` press did not open the watch
in that run), and the skip, Cancel, Install from the folder and What's New
were not pressed in a run. The first end-to-end attempt found the per-frame
hook in `videoStartFrame` never ran with the render thread on, which moved
it to `boss.c`. `build_win` and the test tree build and link.
`lp64_diagnostics.py gate` compiles a 64-bit Linux video tree in the
`goldeneye` image (403 files, 0 failures), `narrowing --check` finds none,
`unprototyped --check` passes, and `lp64_casts.py check` and
`lp64_overlays.py check --no-defects` pass. `settings_placement.py` passes.
`late_load_audit.py --stage dam --keep` with the build of b796f65 (the
commit before, through `stock.py --ref HEAD --name before`) and with this
one, then `--compare`: the same 1,545 late events by kind and name. Both
builds have frames over the audit's 4 ms budget in Dam (5 before, 4 after,
the HD pack's uploads at tick 544), so those predate UPD-003; the updater
does not run in a `GE_FRAMES` run or a local build. No benchmark was run:
the only per-frame work in play is one call that reads a few counters and
atomics, and the indicator and notice draw only on the legal and
file-select screens. CI's first run on 334e1d1 passed every job but
`tests`, where `test_lp64_equiv_cases.py` found the new key `mode` in
neither the comparison's `all` profile nor its exclusions; it is now in
`lp64_equiv_profile.EXCLUDED`, since a comparison build has no updater and
the key would call the network. The lines after it in that step had not
run, so the Python tests that follow, `lp64_pointer_types.py check` (121
types, as pinned) and an LTO video tree with `lp64_lto.py check` (15
mismatches, all allowed, none the updater's) were run in the `goldeneye`
image before the fix was pushed.

What's New's removal (2026-11-28, after UPD-003): `port_update_ui.c`'s
page returns no second button (the folder leaves out a page's action 1
when its label is NULL, as on the Custom Texture Packs page), the watch
loses its `PWACT_UPDATES_NEWS` row, and the release-page opener is now
private to the first button's Open Release Page. Validation: `build_win`,
`build_win64` and a `GE_UPDATE_TEST` tree build and link;
`update_e2e.py --mode notify` passes its 6 checks; a `GE_MENU=zupdates`
capture from that install was reviewed and shows the mode row, the six
lines, "Build 200 is available." and Install Build 200 as the only button.
`settings_placement.py` and `bright-builds-check.ts all` pass. The watch's
page was not captured. On `main` as 323fb8b; every CI job passed, and
release `build-467.1-323fb8bf21ae` is the first without the button.

**UPD-004: the real release cycle and hand-over.**
`scripts/port/update_cycle.py` (with `update_cycle_checks.py`, the layouts
and verdicts, and `test_update_cycle.py`, 15 ROM-free tests in CI's tests
step) runs the cycle on real releases. `prepare --from TAG --rom ROM`
downloads TAG's eight packages, each checked against the release's
`SHA256SUMS` file, into `build_win/update-cycle/download/TAG` and installs
each flavor in Automatic and in Notify in `cases/FLAVOR-MODE`, with a
player's data: the ROM in `Data`, a save, a texture pack, the Enhanced
fonts' folder, a `midas.ini` with a changed setting and the mode, and
(outside an AppImage) a `gamecontrollerdefault.txt` with a line the player
added. `run` launches each case as a player would, with no test switches:
the Windows zips natively (a 640x480 window for a few seconds, sound off),
the Linux tarballs, the AppImages (`APPIMAGE_EXTRACT_AND_RUN=1`, data under
the case's XDG folder) and the Steam Deck ZIPs (through `run.sh`)
offscreen in `midas-lp64-i686-video`, whose Mesa has GL and EGL at both
widths, as root, since files Windows wrote into the mount belong to root
there. Each updates from the real latest release; the run stops a case
once `Data/Updates/log.txt` shows its end (or its container ends) and
checks it: Automatic must install a newer release, restart, confirm at the
legal screen and leave no `.old` file, journal or staging folder, with the
program files matching the new package's `SHA256SUMS.txt` (an AppImage:
the new release's image) and the edited file kept as `NAME.edited`;
Notify must find the newer build, install nothing and not restart; both
must leave the ROM, save and packs byte for byte and `midas.ini`'s
settings. It writes `cycle.json`. The cases hold a ROM copy each, so the
folder is deleted afterwards (`releases.md` says so).

The first full run (2026-11-28, from `build-463.1-8441b979f9fa`, build
708, to the latest release, `build-467.1-323fb8bf21ae`, build 712) passed
14 of the 16 cases: both Windows zips, both AppImages and every x86_64
package installed and confirmed (Windows 8 to 10 s from launch, Linux 10 to
35 s, most of it the download), and every Notify case found build 712 and
installed nothing. The i686 tarball and i686 Steam Deck ZIP installed too,
but lost the player's edited file. Cause: a 32-bit Linux `stat` fails with
`EOVERFLOW` on a file whose inode number needs 64 bits (the Docker mount's
were near 2^52; btrfs, XFS and network mounts have them too), so
`portUpdateExists` took every installed file for missing. On such a disk an
i686 install was overwritten without `.old` copies (no rollback of a build
that does not start), without `NAME.edited`, and with files only the old
package had left in place. `CMakeLists.txt` now gives
`port_update_files.c` and `port_update_startup.c` (whose log rotation
stats too) `_FILE_OFFSET_BITS=64 _TIME_BITS=64` in a 32-bit Linux build,
as `ge_hd_textures` and `ge_save_transfer` already had, and
`test_update.sh` compiles with them. A probe of `portUpdateExists` built
with `gcc -m32` in that image read a file on the mount as missing without
the flags and present with them; `test_update.sh` passes at 32 and 64
bits. The fix acts in the installed build, so it is shown by a cycle from
the first release that carries it to a later one. The i686 AppImage
passed, since its swap replaces one file and needs no `stat`.

The second full run (2026-11-28, from `build-469.1-11cc113e0332`, build
714, the first release with the fix, to `build-471.1-46159797d7e3`, build
716, published by another change pushed meanwhile) passed all 16 cases,
132 checks: every Automatic case installed build 716, restarted, confirmed
and kept the edited file as `NAME.edited`, the i686 tarball and Steam Deck
ZIP included (Windows 8 to 9 s from launch, AppImages 10 s, the other Linux
packages 33 to 39 s), and every Notify case found build 716 and installed
nothing. The commit that recorded 11cc113's CI result (0cb97d1) published
no release: every build and test job passed, but its `publish` job's `gh
release create` was refused with HTTP 403 ("Resource not accessible by
integration"), and again on a rerun of that job, while the runs for the
commits before and after it published normally; the cause was not found,
and its packages were not needed, since the cycle ran to build 716. CI's
release notes (`windows-release.yml`) now say that desktop builds from
build-463.1 update themselves and where to turn it off, instead of only
"Preserve Data and midas.ini when updating".

Player documents: the Windows `START-HERE.txt` has a new UPDATING section
(the twice-a-day check and self-update, the skip, Off and Notify in
Options > Iron Sights > System > Updates or `[updates]
mode=off`, what an update replaces and keeps, `NAME.edited`, unwritable
folders, the automatic rollback and renaming `NAME.old` back by hand, and
updating by hand); both Linux `START-HERE` files gain the same as an
Updates paragraph, the Steam Deck notes point to it, and `DATA-README.txt`
names `Data/Updates` and says an update never changes the ROM, saves,
packs or `midas.ini`. `releases.md` gains In-game updates: which release
assets and names every installed copy depends on, and when to run
`update_cycle.py`. The plan's non-goal about What's New now says it was
removed. `test_distribution.py`, `test_linux_launcher.py` and
`test_steam_art.py` pass in the `goldeneye` image, except
`test_every_ci_build_folder_is_ignored_by_git`, which fails there because
the container's git refuses the mounted checkout's owner (`git
check-ignore` exits 128 with git's safe-directory message; no
`.gitignore` changed); on Windows `test_steam_art.py` and one
`test_distribution.py` test fail on path handling with or without them.

**macOS planned (2026-12-26).** The owner asked for the updater on the Mac
on 2026-12-25, and the plan gained a section for it,
[macOS (UPD-005 to UPD-008)](../scripts/port/self_update_plan.md#macos-upd-005-to-upd-008),
on 2026-12-26. Documentation only: no source, packager or workflow file
changed, nothing is measured or built, and a Mac build still does not
update itself. The owner's three decisions, numbered on from the plan's
five: the Mac behaves as the other desktops do, with the game's own
Updates page, modes and launch indicator, not Sparkle (6); CI publishes
the notarized app as a `.tar.gz` beside the disk image and the game
installs from that, never mounting the image (7); and an app that cannot
replace itself (run from the disk image, or in a folder the player cannot
write to) offers to move to `/Applications` or `~/Applications`, only when
a newer build is waiting (8). The section's calls in drafting, which the
owner accepted: the whole app is swapped and the previous one kept under
`Data/Updates/`; the per-file `SHA256SUMS.txt`, which cannot be complete
inside a signed app, gives way to a check of Apple's signature against
the running app's own identifier and Team ID (since then the owner has made
it the running app's designated requirement: "Not as the design expects",
under Task 2 below); "not now" is asked once; no
administrator's password is ever asked for. The owner approved the
section on 2026-12-26 ("Approve it"), with six calls made while writing
it, which the hand-over listed: the file's
name (`Iron-Sights-macos-arm64-update.tar.gz`), a CMake option that keeps
the Mac's updater out of release builds until UPD-008, no notarization
check in the game, the move as the one write outside the install and
`Data/Updates/`, what the copy a move leaves behind does when it is opened
again, and the measurements being made on one macOS (27.2) with a refused
swap failing safe on the others. The last two answer a reviewer's reading
of the section as a builder, which also found that the built
`portUpdateConfirm` does not check which copy it confirms; the section
makes that a requirement of the Mac's journal. UPD-005 measures four things
before anything is built on
them: macOS's guard on changes to an installed app, an install in a folder
the player cannot write to, how a moved app is started, and the signature
check from C. The plan's Non-goals and Later lines about macOS point to the
section, the status table has four rows marked Not started, and
`AGENTS.md`'s pointer names the new milestones. Validation:
`fork_inventory.py` and `whats_new.py`; no build, harness or game run was
needed or made.

**UPD-005's task plan (2026-12-26).**
[The plan](../scripts/port/self_update_upd_005.md) was written the day the
owner approved the macOS section; later that day the owner chose how to
build it and gave each leave it asked for.
Documentation only. Seven tasks: a probe app (`Iron Sights Update
Probe.app`, never the game) that swaps its own bundle, swaps its contents,
checks a signature and starts a moved copy, with a Python runner; the
measurements a session can make with it; the guard on installed apps,
which needs the owner at the Mac for about five minutes; `package.txt` in
the bundle; `Iron-Sights-macos-arm64-update.tar.gz` from the packager,
with its checks and a harness case that reads it with the game's own tar
reader; CI's release of it (26 files); and the close. Two things it
settles that the section left open: the Mac's flavor is kept in a
`PENDING` table of `package_identity.py`, not in `FLAVORS`, until UPD-006
gives the game its row, because `test_update.c` holds `FLAVORS` and the C
table equal and UPD-005 changes no game code; and `download_stats.py` is
left as it is, so the chart counts the archive with the Mac's downloads,
as it counts every other platform's updater fetches. It lists what it
needs from the owner: leave for four notary submissions, leave to put the
probe in `/Applications` and `~/Applications` while measuring, and the
five minutes.

**UPD-005 Task 1: the probe (2026-12-26).**
[`update_probe.py`](../scripts/port/update_probe.py) builds, starts, reads
and cleans up after a small app,
[`macos/update_probe.c`](../scripts/port/macos/update_probe.c), that does
to its own bundle what the Mac's updater would have to. It is never the
game: `Iron Sights Update Probe.app`, with its own identifier and its own
folder in Application Support, and no game file changed. The probe takes
its commands from `command.txt` and answers in `report.txt`. It removes
`command.txt` before running it, so a swapped-in copy does not repeat the
swap, and leaves the lines after a `start` for the copy it starts. A swap
whose second rename fails is undone, which is a line of its own
(`verb=restore`). The runner starts it only through Launch Services, in the
background (`open -g -n -W`), with a deadline, and refuses a case that
writes to an Applications folder without `--applications`, which says that
the owner's leave was given (Task 3's `applications` needs it). `clean`
finds copies by name and by the executable inside them, since a swap keeps
the old bundle under another name, and empty folders in its own work folder.
It keeps the two builds and says so; `clean --all` removes them too, and
`--check` fails while anything in the same scope is left. Validation, on macOS
27.2.1 (Apple Silicon) with ad hoc signatures only:
[`test_update_probe.py`](../scripts/port/test_update_probe.py) (20 tests,
also in CI's `tests` job); `build`; `run launched`, which reported
`version=1 ... verb=launched result=ok`; `clean --check` after `clean`; and
each command but `dock` run once in scratch copies under `build/`, with the
front app unchanged. `dock` was not run, since it shows an icon: only its
argument check and its AppKit messages' types were. Nothing was notarized,
signed with an identity or written to an Applications folder, and nothing
here measures the guard on installed apps; the `--notarize` path has not
been run.

**UPD-005 Task 4: package.txt in the Mac bundle (2026-12-26).** The Mac
app now holds `Contents/Resources/package.txt`, naming the flavor
`macos-arm64-app`, so that a later updater can tell which release file an
install came from.
[`package_macos.py`](../scripts/port/package_macos.py) writes it before any
signing, so the code signature seals it, and
[`package_macos_checks.py`](../scripts/port/package_macos_checks.py) lists
it and names one whose bytes differ. The flavor is in a `PENDING` table of
[`package_identity.py`](../scripts/port/package_identity.py), not in
`FLAVORS`, which a test holds equal to the game's C table; the game has no
row for the Mac yet (UPD-006 Task 1, below, has since added it). The archive
the flavor names is not made yet. No game code changed. The new Mac tests
are in
[`test_package_macos_identity.py`](../scripts/port/test_package_macos_identity.py),
also run by CI's `tests` job, since `test_package_macos.py` was one line under
the length limit. Validation on the Mac: `test_package_macos.py` 72 tests and
`test_package_macos_identity.py` 3 tests pass; `test_distribution.py` ran 45
with one skipped and one error, `test_runtime_inline_model_texels`, whose
`gcc -m32` compile does not work here and fails the same way without this
change. The existing `build/mac/release` tree packaged ad hoc, the no-ROM
`check` of the image gave `package_macos: OK (5 checks)`,
`codesign --verify --deep --strict` passed on the bundle, which held 21
files and listed `package.txt` in its
sealed resources, and a copy with one byte added to that file was refused by
both `bundle_problems` and `codesign`. Nothing was notarized or signed with
a keychain identity.

**UPD-005 Task 5: the Mac update archive (2026-12-26).** The Mac packager
now also writes `Iron-Sights-macos-arm64-update.tar.gz`, the same finished
app as the disk image holds, in a form the game's own gzip and tar readers
take; `SHA256SUMS-macos-arm64.txt` lists both. No Mac build reads it yet
and CI did not release it until Task 6 (below). The form is fixed in
[`package_macos_archive.py`](../scripts/port/package_macos_archive.py): one
top folder, `Iron Sights.app`; an entry for each folder and then the files,
each sorted; modes 755 or 644; owner, group and time 0 with empty names; a
pax header only for a name past 100 bytes; gzip level 9 with no time or
name. The same app therefore gives the same bytes (with the same zlib), and no
entry names the user who built it.
[`package_macos.py`](../scripts/port/package_macos.py) makes it after the
app is signed and, in CI, stapled, and before the image; it refuses an app
that holds a link, a special file, a `.DS_Store` or a `._` file.
`archive_problems` in
[`package_macos_checks.py`](../scripts/port/package_macos_checks.py), run by
the packager and by its `check`, reads the archive without `tar`, refuses a
link, a name outside the app, a `..` and a `._` file, compares files, bytes
and executable bits with the app on the image, and runs `codesign --verify
--deep --strict` on the unpacked copy, with `stapler validate` and `spctl`
too when the build inputs say the package was notarized. A missing archive
fails the check; so, since the final review (below), do sums that do not
list both files. `update_fixture.py` writes a small archive with the same
function, and `testMacArchiveIsReadable` in
[`test_update.c`](../scripts/port/test_update.c) reads it with the game's
unchanged readers: six files, all inside the app, two of them executable. No
game code changed. Validation on the Mac:
[`test_package_macos_archive.py`](../scripts/port/test_package_macos_archive.py)
(20 tests, also in CI's `tests` job), `test_package_macos.py` (72) and
`test_package_macos_identity.py` (3) pass; `test_update.sh` passes at 64
bits, the one width this Mac offers. The existing `build/mac/release` tree
packaged ad hoc: an archive of 3,738,575 bytes with 21 files, beside an
image of 3,785,058; both sums pass `shasum -a 256 -c`; a second archive of
the same bundle had the same bytes; the no-ROM `check` gave `package_macos:
OK (5 checks)`; `rom_leak.py scan` found no ROM in its 21 files. An archive
of an app changed after signing was refused by `codesign`, and asking for a
ticket and Gatekeeper's acceptance of the ad hoc one was refused by both.
The notarized path was not run here, so CI is the first to run it.

**UPD-005 Task 6: CI releases the Mac update archive (2026-12-26).**
[`windows-release.yml`](../.github/workflows/windows-release.yml) now handles
`Iron-Sights-macos-arm64-update.tar.gz` wherever it handled the disk image as
a release file. In `macos-arm64-tests`, both ROM scans (the ad hoc package
and the player one) read it, so a ROM in it holds back the upload, and both
artifact lists upload it: `publish` checks `SHA256SUMS-macos-arm64.txt`,
which lists it, with `sha256sum -c`, and would fail on a missing file.
`publish` attests it, so an updater or a player can verify it as any other
package, and releases it, which makes a release 26 files. The notes' macOS
paragraph ends: "`Iron-Sights-macos-arm64-update.tar.gz` is the same app for
the game's own updater, which no Mac build has yet: download the disk
image." The README links no copy of it and the notes have no button for it:
[`test_readme_downloads.py`](../scripts/port/test_readme_downloads.py), which
required every released package to be offered in the README, now exempts it
by name and fails if it stops being released. `download_stats.py` is
unchanged and counts it as a macOS download. Tests first:
`test_distribution.py`'s two publish tests failed (25 files, the archive not
attested) before the workflow changed. After it, on the Mac,
`test_download_stats.py` (31), `test_readme_downloads.py` (13),
`test_steam_art.py` (48), `test_package_macos.py` (72),
`test_package_macos_archive.py` (20) and `test_package_macos_identity.py` (3)
pass; `test_distribution.py`'s 45 have only the Mac's `-m32` compile error
(one skipped). `actionlint` reports the same four shellcheck notes, on other
jobs' steps, as before the change. The existing `build/mac/release` tree
packaged ad hoc: the five files of the player artifact's list passed
`shasum -a 256 -c` for both sums, the ROM scan line's files gave no ROM, and
the notes script ran on stand-in build records. No release run had happened
when this was written ("the first release with the archive", below).
The disk image's
[`START-HERE.txt`](../scripts/port/macos/START-HERE.txt) now gives the check
as `shasum -a 256 -c --ignore-missing`: the sums file lists the archive too,
so a plain `shasum -c` beside the disk image alone would report a missing
file and exit non-zero. The plan's status table now has UPD-005 in progress.

### UPD-005's measurements

**UPD-005 Task 2: what a session can measure (2026-12-26).** Made with the
probe of Task 1 on one Mac with one macOS version: macOS 27.2.1 (26B131),
an Apple M4 Max (arm64), Xcode 27.3 (27C47). Other Macs and versions are
not measured. Both probe versions were signed with the Developer ID and
notarized, which used two submissions, both accepted; `stapler validate`
passed and `spctl -a -t exec -vv` gave `source=Notarized Developer ID` for
each. Every probe run went through Launch Services. Everything was under
`build/mac/update-probe`: nothing was written to an Applications folder, no
copy carried a quarantine mark, and so nothing here answers for macOS's
guard on installed apps, which is Task 3's.

The runner gained four cases, `home`, `unwritable`, `verify` and
`moved-start`. Each prints a table like those below and fails on a row
against the design. A command the probe left without an answer is a failure,
and `start`'s `ok` alone does not count: the started copy has to answer.
What reads the answers is in
[`update_probe_reading.py`](../scripts/port/update_probe_reading.py), which
needs no Mac; its tests are in `test_update_probe.py` (38 tests now). In the
tables, `codesign` is `codesign --verify --deep --strict`, `spctl` is
`spctl -a -t exec -vv`, and paths are given from the case's work folder.

**`home`: the whole app swapped, in a folder the player can write to.**

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| `swap-bundle`, then the app at v1's path | ok, 1 ms | codesign: accepted; spctl: accepted, notarized | ok, and both accept | yes |
| the bundle it kept (v1) | - | codesign: accepted; spctl: accepted, notarized | both accept | yes |
| the app opened again | `version=2 self=home/Iron Sights Update Probe.app` | - | version 2 at the same path | yes |

The running app can move its own bundle away and the new one in. The app it
kept still has a sound seal. Putting that app back, as a rollback would, was
not run.

**`unwritable`: the same in a folder with `chmod 555`.** The folder's mode
was put back afterwards (755). The case was run twice, with the same answers
both times.

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| who owns the folder and the app | - | folder: the user, 555; app: the user, 755 | - | recorded |
| `swap-bundle` | `result=errno:13:EACCES ms=0` | codesign: accepted; spctl: accepted, notarized | `errno:13:EACCES` | yes |
| `swap-contents` | `result=ok ms=1` | codesign: accepted; spctl: accepted, notarized | open: is it a way in? | recorded |
| the app opened again | `version=2 self=unwritable/locked/Iron Sights Update Probe.app` | - | version 2 at the same path | yes |

A refused bundle swap leaves the install as it was. Swapping `Contents`
worked in a folder that refuses writes, and the app then started as version
2, so it is a possible way in for an install whose folder the player cannot
write to. The folder and the app were both the user's own here: the folder
had its write bit off, standing in for one that belongs to an administrator,
and the app's own folder could be written to. From file permissions, that
write access to the bundle's folder is what the contents swap needs, so an
app without it should refuse this swap too; that is expected, not measured.
Who owns an app that a standard account installs, and whether that account
can write to it, is not measured either. Nor is a rollback: the `Contents`
that the swap kept was neither checked nor put back.

**`verify`: v1 checks copies of v2 against its own designated requirement,
then the game's app.**

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| as built | ok, 27 ms | codesign: accepted; spctl: accepted, notarized | ok | yes |
| `marker.txt` changed | `status:-67054`, 26 ms | codesign and spctl: a sealed resource is missing or invalid | a refusal | yes |
| a file added in `Contents/Resources` | `status:-67054`, 26 ms | codesign and spctl: a sealed resource is missing or invalid | a refusal | yes |
| `marker.txt` removed | `status:-67054`, 28 ms | codesign and spctl: a sealed resource is missing or invalid | a refusal | yes |
| a file added in the bundle's root | `status:-67014`, 33 ms | codesign and spctl: unsealed contents present in the bundle root | a refusal | yes |
| signed again ad hoc | `status:-67050`, 15 ms | codesign: accepted; spctl: rejected | a refusal | yes |
| signed again with the Apple Development identity | `status:-67050`, 19 ms | codesign: accepted; spctl: rejected | a refusal | yes |
| the game's app, `verify any`, five starts | ok each time: 30, 27, 29, 28 and 37 ms | - | ok | yes |

The check from C accepts the sound copy alone. The two re-signed copies
have a valid seal (`codesign` accepts them), and `-67050` is "code failed to
satisfy specified code requirement(s)": the requirement refused them.

The identifier and the Team ID alone would not have refused the development
copy. On one signed again the same way, `codesign -dvv` gives:

```
Identifier=io.github.prizz.iron-sights.update-probe
TeamIdentifier=2QYZ88DN8A
```

which are the release build's own. `codesign --verify --deep --strict -R=`
accepted that copy (exit 0) against a requirement of that identifier, an
Apple certificate and that team (`certificate leaf[subject.OU]`), and
refused it (exit 3) against v1's designated requirement, which v1 itself
passes. The designated requirement also asks for two Developer ID
certificate fields, one on the intermediate and one on the leaf. What this
means for the design is under "Not as the design expects".

The game's app was `build/mac/release` packaged ad hoc for this (21 files,
9,514,949 bytes) and never started. Its 27 to 37 ms are for the seal alone,
of an ad hoc app, with files just written. The check of a Developer ID
signed game against its requirement, and any check from a cold disk, are not
timed, so these figures do not settle whether the check needs to show
progress.

**`moved-start`: v1 places v2 in another folder and starts it there.** The
second column gives the report's lines, the third the runner's own line:
each different record that `lsappinfo` held of a running probe, read about
every 0.05 s (`Foreground` is an app with a Dock icon). The case passes on
the `Foreground` record alone; it does not judge an earlier one. No record
of v1 was read in either run. Each way was run once.

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| `place`, `start exec`, `dock 8` | v1 pid 12775 place ok, start ok; v2 pid 12775 dock ok | `pid 12775 UIElement version 2 at moved-start/exec/to/Iron Sights Update Probe.app, then pid 12775 Foreground version 2 at moved-start/exec/to/Iron Sights Update Probe.app` | version 2 answers, known by its new place | yes |
| `place`, `start open`, `dock 8` | v1 pid 13056 place ok, start ok (109 ms); v2 pid 13064 dock ok | `pid 13064 UIElement version 2 at moved-start/open/to/Iron Sights Update Probe.app, then pid 13064 Foreground version 2 at moved-start/open/to/Iron Sights Update Probe.app` | version 2 answers, known by its new place | yes |

Both ways, Launch Services knew the app by its new path and version;
`execv` kept the process and `open` made a new one. For an app like the
probe `execv` is enough. The probe had not shown itself in the Dock before
its `execv`, though, and the game, which asks its question in a window,
will have. Whether a process that already has a Dock icon is known by the
new path after `execv` is not measured. Until it is, starting the moved
app through Launch Services and exiting is the way these figures support
for the game.

**Not as the design expects.** One result, for the owner before Task 3 or
anything else is built on the design.

- *What the design says.* An update must be "signed as the running app is
  (the same identifier and Team ID)"
  ([the plan](../scripts/port/self_update_plan.md), lines 493 to 495), and
  the game does not check notarization because "the signature check holds
  the update to the owner's Team ID" (lines 525 to 527).
- *What was measured.* That check, as worded, is not enough. A copy signed
  with the Mac's Apple Development identity has the same identifier and the
  same Team ID, and a requirement of those two accepted it. Gatekeeper
  rejects that copy (`spctl`), and the running app's designated requirement
  refused it (`status:-67050`).
- *What it would mean.* An updater that compared the two names would install
  a development-signed build, which is not a release and not notarized.
- *Proposed, for the owner to decide.* UPD-006 checks the staged app against
  the running app's designated requirement, as the probe does, in place of
  comparing the identifier and Team ID. The design's text is unchanged until
  the owner says so.
- *Decided (owner, 2026-12-26).* The check is the running app's designated
  requirement. The plan's two passages now say so; the lines quoted above
  are the design as it stood when this was measured.

Every other row with an expectation met it. Still to be measured: `execv`
from an app already in the Dock, and putting back what either swap kept.

Validation: `test_update_probe.py` (38 tests); the four cases, each through
`update_probe.py run`, exit 0; `clean` and `clean --check`, exit 0. The
notarized `v1` and `v2` are kept for Task 3. No game file changed.

**UPD-005 Task 3: macOS's guard on an installed app (2026-12-26).** On the
same Mac as Task 2: macOS 27.2.1 (26B131), Xcode 27.3 (27C47), an
administrator's account, and Task 2's two notarized builds, unchanged. The
probe swapped its whole bundle in `/Applications` and in `~/Applications`,
and again as a copy the owner dragged out of a quarantined disk image. Each
swap gave `ok`. The staged v2 and the kept v1 were in the probe's folder in
Application Support, where the design keeps them.

The cases are in
[`update_probe_installed.py`](../scripts/port/update_probe_installed.py),
and what all cases share moved to
[`update_probe_core.py`](../scripts/port/update_probe_core.py).
`applications` is refused without `--applications`; `quarantine-image`
writes to no Applications folder (the owner does) and is not. `clean` now
covers both Applications folders. It looks only at direct children whose
names begin with the probe's, so it never reads the game; it removes one
only when its identifier is the probe's, and otherwise leaves it, reports it
and fails. `report --last TIME` gives the installed copy's state and the
system's logs. In the tables, "TCC" is
`log show --last 3m --predicate 'subsystem == "com.apple.TCC"'` from the
start of the case, and "Sandbox" the kernel's Sandbox entries that name the
probe.

**The pass rule was changed after the first run.** The case was to pass with
no refusal in the TCC log. The first run, in `/Applications`, swapped (`ok`, 1
ms) but found two `authValue=0` answers and so failed, before `~/Applications`
was tried. Both were to `service=kTCCServiceDeveloperTool, preflight=yes`,
asked by `syspolicyd`, one as each version started. A control, `run launched`,
with no swap and outside the Applications folders, logged the same query and
the same answer: it is not about the swap. The check now exempts that one
query, and counts it; any other refusal or question still fails, and so, since
the review, does a log with no entry about the probe (each run below had 14).
The Sandbox row was added at the same time. Its rule was narrowed later, after
the owner's steps: it now counts denials to the probe alone, since the log
also holds denials to Spotlight's and Siri's processes for reading the probe's
files. No denial to the probe is in any of the logs kept.

**`applications`: the second run, in both folders.** The shell copied the
app in (`ditto`), so it was not quarantined.

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| `swap-bundle` in `/Applications`, then the app at v1's path | ok, 1 ms | codesign: accepted; spctl: accepted, notarized | ok, and both accept | yes |
| `com.apple.quarantine` of the app | - | none before the swap, none after | - | recorded |
| the app opened again | `version=2 self=/Applications/Iron Sights Update Probe.app` | - | version 2 at the same path | yes |
| the system's logs | - | TCC: 70 entries, 14 about the probe: 2 launch queries, 0 refusals or questions besides; Sandbox: 4 entries, 0 denials | no refusal and no question, by the changed rule | yes |
| `swap-bundle` in `~/Applications`, then the app at v1's path | ok, 0 ms | codesign: accepted; spctl: accepted, notarized | ok, and both accept | yes |
| `com.apple.quarantine` of the app | - | none before the swap, none after | - | recorded |
| the app opened again | `version=2 self=~/Applications/Iron Sights Update Probe.app` (the full path, shortened here) | - | version 2 at the same path | yes |
| the system's logs | - | TCC: 70 entries, 14 about the probe: 2 launch queries, 0 refusals or questions besides; Sandbox: 4 entries, 0 denials | no refusal and no question, by the changed rule | yes |

At 12 of the 14 launches of the probe in the kept log (14:20 to 14:28, the
owner's two among them), the kernel logged two lines that name the guard's
service. Every launch of `applications`, the control and the owner's two
opens have them. This is the first, and the second says "package exception":

```
kernel: (Sandbox) registered kTCCServiceSystemPolicyAppBundles exception for Iron Sights Update Probe.app, team-id=2QYZ88DN8A
```

The two launches without them, pid 52815 (14:21:37.015) and pid 52819
(14:21:37.188), also have no `syspolicyd` evaluation and no TCC query. They
were the second and third starts in the rerun of `unwritable`, from the path
that pid 52802 had started from at 14:21:36.851. The third was version 2:
the kept logs do not print that, but it follows from the case's order, whose
contents swap came before that start, and from its exit 0. That the system
does not look again at a path it has just seen is a reading, not a
measurement.

The line's words suggest that an app may change apps of its own team. That
is a reading too: a swap by, or for, an app of another team was not run.

**`quarantine-image`: a copy Finder made from a quarantined image.** The
image held v1 and a link to `/Applications`, was neither signed nor
notarized, and carried `0083;6b3021d5;Safari;`. The owner was given written
steps: open the image, drag the probe to Applications, eject the image, open
the probe from Applications and click Open, and open it a second time. The
owner did not describe the first three. What was read agrees with them: the
log has the system checking the image at 14:26:07 and its volume unmounted
at 14:26:19, both opens ran from `/Applications`, and the v1 that the swap
kept carries the image's quarantine time and agent. The rows say which facts
are the owner's; the session read the rest afterwards and did not open the
probe itself.

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| the first open, from Applications | `version=1 self=/Applications/Iron Sights Update Probe.app verb=swap-bundle result=ok ms=1` | the owner reported one question (below); `syspolicyd`: one `Prompt shown` at 14:26:46, `Marked application as user approved: 1` at 14:27:05 | Gatekeeper asks once; the swap is ok | yes |
| the second open | `version=2 self=/Applications/Iron Sights Update Probe.app verb=launched result=ok` | the owner reported "then nothing"; no `Prompt shown` for this launch, at 14:27:20 | version 2 at the same path, with no question | yes, for a v2 that had already run at this path (14:20:38 and 14:21:24, in `applications`) |
| the installed app afterwards (v2) | - | `com.apple.quarantine`: none; codesign: accepted; spctl: accepted, notarized | both accept | yes |
| the v1 the swap kept | - | `com.apple.quarantine`: `01c3;6b3021d5;Safari;`; codesign: accepted; spctl: accepted, notarized | - | recorded |
| the system's logs over both opens | - | TCC: the 2 launch queries alone; Sandbox: 0 denials to the probe | no refusal and no question | yes |

Asked what macOS asked at the first and the second open, the owner said:
"Asked once, then nothing". The owner's picture of the question reads:

> "Iron Sights Update Probe" is an app created by the app Safari. Are you
> sure you want to open it?
>
> Safari created this file today at 2:21 PM. Apple checked it for malicious
> software and none was detected.

Its buttons are Cancel and Open. That Safari is named because the image's
quarantine value names it is an inference.

This answers the design's question for the swap itself, on this Mac: the swap
of a quarantined app from a disk image was not refused, and the one question
reported was Gatekeeper's about opening it, answered before the swap ran. Its
main limits are an administrator's account, an unsigned image, and a v2 that
carried no quarantine mark and had already run on this Mac, at that same path.
So it does not show that a version new to the Mac opens with no question. Both
times the app ran from `/Applications` and not from a translocated path, so
the swap was aimed at the installed app. The new version carried no quarantine
mark, since the staged v2 had none; the kept v1 took its own along.

**Not measured in Task 3.**

- A standard account: not measured, no standard account. Who owns an app
  that such a player installs, and what either swap gives there, stay open.
- Another Mac or macOS version. All of this is macOS 27.2.1 alone.
- A signed and notarized image, as the game's is, and one that a browser
  really downloaded: the mark was set by the tool.
- A staged version that carries a quarantine mark, and a v2 never run on
  this Mac before: `applications` had already started this one.
- The quarantine value of the owner's installed copy before its swap: it was
  never read. Only the kept v1's was, afterwards.
- An app run from the image itself, or from a translocated path.
- `swap-contents`, a rollback, and `execv` into the new version, in an
  Applications folder.
- The updater's own restart: an app that replaces itself by `execv` after a
  swap, step 5 of the design's "Downloading and installing". It was run in no
  folder: every swapped app was opened again through Launch Services. The
  `execv` of Task 2's `moved-start` was into a copy placed elsewhere.
- One app changing another copy's bundle in an Applications folder, which is
  what the move does, whether it places the app or replaces one installed
  there. Every swap was an app's own; `moved-start` placed its copy in the
  probe's work folder.
- What the owner did not report: whether any other warning or notification
  appeared at any step, whether the image itself drew a question, and
  whether a dialog appeared during the `applications` runs. The tool cannot
  see the screen; for those runs there are only the logs and the 0 to 1 ms
  the swaps took. That they drew no prompt is therefore a reading of the
  logs, by the pass rule changed after the first run; nobody watched.

**Not as the design expects:** nothing, by the changed rule; by the rule as
first written, the two launch queries.

Validation: `test_update_probe.py` (37 tests; one moved) and
[`test_update_probe_installed.py`](../scripts/port/test_update_probe_installed.py)
(37 tests, also in CI's `tests` job); `launched`, `home` and `unwritable`
run again after the shared code moved, exit 0 (`verify` and `moved-start`
were not); `clean` and `clean --check`, exit 0, with no probe left in either
Applications folder. The notarized `v1` and `v2` are kept in
`build/mac/update-probe`, ignored by Git, until the owner decides on two
measurements ("closed", below). No game file changed.

**UPD-005: the first release with the archive (2026-12-26).** The push of
Tasks 1, 4, 5 and 6 (commit `3c87eade`) gave release build 787.1
(`build-787.1-3c87eade904a`). Every job of its run passed, the macOS job
among them, which signs with the Developer ID, notarizes the app, makes the
archive from the stapled app and checks it against that app with
`stapler validate` and Gatekeeper's assessment: the first run of that path,
since it was not run on the Mac. The release holds 26 files;
`Iron-Sights-macos-arm64-update.tar.gz` is 3,739,253 bytes beside a disk
image of 3,794,211. Read from the release's file list alone: no file was
downloaded, and `gh attestation verify` on the archive is left to Task 7.

**UPD-005: closed (2026-12-26).** The newest release at the time,
`build-788.2-4bd08937dccb`, was checked as an updater would get it, on the
Mac of Tasks 2 and 3. Its archive (3,739,258 bytes) and sums file were
downloaded with `gh`, and `read_update_archive` and `write_bundle` of
[`package_macos_archive.py`](../scripts/port/package_macos_archive.py)
unpacked it: 22 files, 9,537,722 bytes. The 22nd, beside the 21 the packager
lists, is the stapled ticket, `Contents/CodeResources`: the one other file
its check lets a signed app hold, and an app packaged ad hoc has none. The
packager's `archive_problems` was not used, since it compares an archive with
the app it was made from. The app was not opened. Each command below exited 0;
paths are shortened to the app's
name.

- `shasum -a 256 -c --ignore-missing`:
  `Iron-Sights-macos-arm64-update.tar.gz: OK`.
- `codesign --verify --deep --strict --verbose=2`:
  `Iron Sights.app: valid on disk` and
  `Iron Sights.app: satisfies its Designated Requirement`.
- `xcrun stapler validate`: `The validate action worked!`
- `spctl -a -t exec -vv`: `Iron Sights.app: accepted`,
  `source=Notarized Developer ID`.
- `gh attestation verify --repo pRizz/Iron-Sights`:
  `Verification succeeded!`, for the archive's SHA-256 and this repository's
  `windows-release.yml` on `main`.
- `Contents/Resources/package.txt`: `schema=1`, `flavor=macos-arm64-app`.

`update_probe.py clean --check` exited 0 and named only the two notarized
builds, `v1` and `v2`, as kept. The run copies and the probe's folder in
Application Support are gone, and neither Applications folder holds a probe.
The two builds, `build/mac/update-probe/v1` and `v2`, are kept on the
owner's Mac, ignored by Git, and were not removed at the close as the task
plan said. They wait for the owner's word on two measurements the final
review left open: a watched swap, and one app replacing another copy in an
Applications folder. When the owner has decided,
`update_probe.py clean --all` deletes them. The download and its unpacked copy
were removed. The plan's status table has UPD-005 done, with what UPD-006 and
UPD-007 take from it. No game file changed.

**UPD-005: open for the owner before UPD-006 and UPD-007.** Questions the
final review left, recorded and not decided. Line numbers are of
[the plan](../scripts/port/self_update_plan.md) on 2026-12-26.

- *The restart after an in-place swap.* The design's step 5 (line 596) is an
  `execv` that was not measured. Is UPD-006's own end-to-end run its
  measurement?
- *How a moved app is started.* `execv` and `open` both left the probe known
  at its new path. The status row gives Launch Services, because `execv` from
  an app already showing in the Dock is not measured. A Launch Services start
  is a new process that does not inherit the arguments or the environment:
  the design's "original arguments" (line 596) and the test builds'
  environment switches (line 691). Is Launch Services confirmed, or does
  UPD-007 measure `execv` first?
- *Players on a standard account.* None was measured. In the stand-in, the
  `Contents` swap worked where the player owns the app. The status row sends
  these players to the move offer, the design's stated fallback (lines 509
  to 512). Is that confirmed, or will the owner provide an account?
- *The move itself.* An app elsewhere placing a bundle in an Applications
  folder, or replacing an installed copy there, was not measured. The
  end-to-end test installs into a folder it is given, never the real
  `/Applications` (lines 690 to 692), so macOS's guard on the move is first
  met in UPD-008's owner's list. Is that accepted, or may UPD-007 measure it
  with a probe?
- *"Without a prompt" in the Applications folders.* It rests on the logs and
  a pass rule changed after the first run. Is it accepted, or will one swap
  be watched?
- *The cost of the signature check.* It was answered only for the seal, on an
  ad hoc app, with warm files. The design says "the 7.6 MB bundle" (line
  679); the unpacked release app is 9.5 MB. Is that enough, or is the
  requirement on the released game to be timed, and from a cold disk?
- *Signing in the end-to-end test.* Whether a development-signed app's
  requirement accepts another development-signed build was not measured, and
  an ad hoc build's requirement is its own hash, so the test needs a signing
  identity wherever it runs. Where is it to run, and with which identity?
- *An app the player does not own, in a folder they can write to* (a second
  administrator's account). The design's `canInstall` rule (lines 609 to 611)
  looks at the app's folder alone. This was not measured. Which message does
  such a copy show?
- *Text in the design that has been overtaken.* "21 plain files" (line 435):
  a released app has 22, with the ticket. "27.2" (line 544): the measurements
  were on 27.2.1. The design's text is the owner's: is it to be corrected?

**UPD-005: the final review's fixes (2026-12-26).** The package check now
reads `SHA256SUMS-macos-arm64.txt` beside the image (`sums_problems` in
[`package_macos_checks.py`](../scripts/port/package_macos_checks.py)). It
must have a line for the disk image and one for the update archive, each with
that file's own SHA-256; a missing sums file, a missing line and a wrong hash
are each named. Before, sums without the archive passed every test and CI
step, since `sha256sum -c` checks only the lines it is given. It runs from
`archive_beside_problems`, so both the packager and its `check`, in CI too,
make it. `test_package_macos_archive.py` (26 tests) covers each case, and
that a record of a notarized package has the archive's ticket validated, with
the Mac tools' answers given. The missing-file, missing-line and wrong-hash
tests failed before the change. On the packager's real output it ran once on
the Mac, before the push: this worktree's build packaged ad hoc, then
`package_macos.py check --no-rom`, gave `package_macos: OK (5 checks)`, and
with the archive's line taken out of the sums file gave `FAIL the image:
SHA256SUMS-macos-arm64.txt: no line for
Iron-Sights-macos-arm64-update.tar.gz`. A notarized package's run is CI's
macOS job. The rest is records: the limits above, the status row, the
Mac in [`releases.md`](../scripts/port/releases.md), and a note in the task
plan. No game file changed.

**UPD-006: planned (2026-12-26), since built** ("UPD-006: done", at the end
of this file, is its close).
[Its task plan](../scripts/port/self_update_upd_006.md) was approved by the
owner on 2026-12-26, with its six departures from the design. It was written
from a reading of the updater's code against the design, which found that the
code as built does not fit a whole app in these ways: between the design's two
renames no app is at the install's path, so a process killed there could not
be undone; every delete handles a file or an empty folder, never a kept or
staged app; the writability probe would write `.update-write-test` inside the
signed app, in `Contents/MacOS`; recovery takes no lock, and every Mac copy
shares one `Data/Updates/`; the journal's `placed` line must equal the
executable's path and the kept copy's place is derived, not recorded;
`package.txt` is looked for beside the executable; and an install that ends
during a mission swaps under the running game. The plan's seven tasks answer
each, and it departs from the design in six places, listed at its top for the
owner: an exchange (`renamex_np`, `RENAME_SWAP`) tried before the two renames;
no copy for an app on another disk; no swap during a mission; the updater's
own `execv` restart; a kept app named `previous`; and the player-data rule
applied under `Contents/Resources/`. None of that was measured or built when
the plan was approved.

*The nine questions above, as the plan settles them.* 1: UPD-006's own
end-to-end run is the restart's measurement, hidden, with one visible run
if the owner gives leave. 2, 3, 4: UPD-007's plan; the probe's two
notarized builds are kept for it. 5: the owner, asked on 2026-12-26 whether
anything besides Gatekeeper's one question appeared during the five steps
with the probe (a notification, a second dialog, a question about the
image), answered "Nothing else appeared"; that is the swap in
`/Applications` from the quarantined image, watched. The session's own runs
at 14:20 to 14:22 remain read from the logs. 6: the check runs once an
install on files just written, so a cold disk is not its case; the
end-to-end run logs its time. 7: the run signs with the Apple Development
identity on the owner's Mac, and first measures whether one such build
meets another's requirement. 8: an app the player cannot rename is one
that cannot replace itself, the same line as a read-only folder. 9: the
overtaken figures are corrected when the plan is approved.

*CI for the close.* The push that closed UPD-005 (8c7ef6cd) passed, and
build 793.1 was published from it: the first release whose macOS job ran
the check that the sums file lists the update archive, on a notarized
package.

*UPD-006 Task 1.* The package kind `PORT_UPDATE_KIND_BUNDLE` and the flavor
`macos-arm64-app` now exist: the flavor has its row in the game's table
([`port_update_core.c`](../port/src/port_update_core.c)) and in `FLAVORS`,
and `PENDING` is empty. `struct PortUpdateEnv`
([`port_update.h`](../port/include/port_update.h)) has `bundle`, `verify`
and `may_swap`; nothing in the game fills them yet, and `may_swap` is not
asked. With `bundle` set, `package.txt` is read from the app's
`Contents/Resources`; a bundle flavor without `bundle` is "this copy has no
package.txt" and without `verify` "no signature check". A check reports a
newer build, but an install fails with "not built yet" before it downloads
the package or writes in the app (Task 2, below, has since moved that stop
to after the signature check): no Mac copy can update itself. The
harness's shared declarations are in
[`test_update.h`](../scripts/port/test_update.h), the bundle's tests in
[`test_update_bundle.c`](../scripts/port/test_update_bundle.c), and
[`update_fixture.py`](../scripts/port/update_fixture.py) gives every release
the Mac's archive, sums and build info and makes Mac installs whose app and
data root both have a space in their paths. On the Mac: `test_update.sh`
passes (64-bit only here), as do `test_package_macos_archive.py` (26),
`test_package_macos.py` (72) and `test_package_macos_identity.py` (3);
`test_distribution.py` runs 45 with one skip and one error,
`test_runtime_inline_model_texels`, which needs `gcc -m32`. Not run: a GCC,
32-bit or Windows build.

*UPD-006 Task 2.* A forced install of the bundle kind now downloads the
archive, stages the app and asks `env->verify` about it, then still fails
with "not built yet" and leaves nothing staged: the swap does not exist.
The new file is
[`port_update_bundle.c`](../port/src/port_update_bundle.c), in
`UPDATER_SRC`, with large-file `stat` in the 32-bit Linux build as the
other updater files that need it have. `portUpdateBundleStage` empties
`Data/Updates/<tag>/staged/`, writes every entry of the archive, reads
`Contents/Resources/package.txt` back from the staged app, which must name
this install's flavor, and only then calls the check with the staged app's
path. An entry must be a safe path under `Iron Sights.app/Contents/` in
ASCII only and, under `Contents/Resources/` whatever the case of its ASCII
letters (a Mac's disk ignores case), one a package may install, so never
`midas.ini` nor anything in `Data/` but its README and `shaders_base.txt`;
any other is "unsafe path NAME". The ASCII rule came with Task 3: the disk
folds case past ASCII too, so a name with U+017F for its s landed in
`Resources`. So did the refusal of an entry whose file is already there
("repeated entry NAME"), which had replaced the first without a word. A
refusal at any point removes `staged/`, and says so when it cannot; and the installed app is not
written to: the writable-folder probe is skipped for this kind.
`portUpdateRemoveTree` refuses a path that is not strictly inside the
updates folder (the folder itself, `..` or an empty part, a sibling such as
`Data/Updates-old`) and one reached through a link below that folder; it
removes a link itself, at any depth, and never what it points to. On
Windows both functions do nothing and return 0. An installed app whose
`package.txt` names another kind's flavor is "this copy has no
package.txt". The fixture's Mac sums now list the disk image first, as a
release's do, and it has six Mac archives that must be refused. On the Mac:
`test_update.sh` passes (64-bit only here); broken on purpose, the link,
path, letter-case, flavor and clearing rules each fail it.
`test_package_macos_archive.py` passes (26); `test_distribution.py` runs 45
with one skip and one error, `test_runtime_inline_model_texels`, which
needs `gcc -m32`. GCC, at 32 and 64 bits, first ran it with Task 3 (below);
no Windows build of it has been made.

*UPD-006 Task 3.* An install of the bundle kind now swaps the app, and the
swap can be undone, recovered, confirmed and rolled back. "Not built yet" is
gone, but no Mac build has the updater, so no copy can use it. The new files
are [`port_update_bundle_swap.c`](../port/src/port_update_bundle_swap.c),
the moves and their undo, and
[`port_update_bundle_plan.c`](../port/src/port_update_bundle_plan.c), the
journal's lines; what a start and a confirmation do with them is in
[`port_update_bundle_recover.c`](../port/src/port_update_bundle_recover.c)
since UPD-007 Task 4. `port_update_swap.c` hands them any bundle's journal. The
staged app and the installed one are exchanged in one step (`renamex_np`,
`RENAME_SWAP`), so that there is always an app at the install's path, and
the old one is then renamed to `Data/Updates/<tag>/previous`. Where the
system refuses the exchange, two renames do it: the old app to `previous`,
the new one to the install's path. Nothing is ever deleted at that path or
beside it.

The journal is written whole before anything moves: `tag=`, `build=`,
`app=` (the install's path), `staged=`, `previous=` (the kept app),
`old_id=` and `new_id=` (the two apps' inode numbers) and `planned`, one a
line, and is read back: a path it does not give back as it was (a line break,
a blank at its end) stops the install with "cannot write the journal". Then
come `exchange P`, `keep S`, `move-old P` or `move-new S`, each before its
move, and `installed`. A rollback adds `rolling-back P` before its first
move, and `installed` again if the system refused it with nothing moved. An
undo goes by the inode numbers, which a
rename keeps, and not by the last line, so it knows an exchange that was
made and not journalled, and can itself be cut short at any step. The device
number is left out, as a restart of the Mac can change it. If the numbers no
longer fit (a restored disk), the app at the path stays, and a kept app goes
back when there is none. An app at the path that is neither of the two is
the player's own and is never replaced. With no old app left and nothing at
the path, the new app goes there.

What each refusal does. A move refused for another disk ends the run with
"the app is on another disk than its data"; any other with "the system
refused the swap: REASON", and `state.txt` then marks the app, by its path and its
inode number (`no_swap`, `no_swap_id`), until a swap of that copy succeeds or
another app is put at the path. Both leave the old app in place and nothing
staged. `may_swap` answering no gives "build N waits for the next launch",
with `last_check` put back so that the next launch does not wait. While
another copy's install waits for its confirmation, a run ends as blocked
(`PORT_UPDATE_BLOCKED`) with "build N is not confirmed yet: PATH": the
journal has room for one, and
writing over it would take that copy's rollback away. The refusal comes
before the download, and ends when that copy confirms, or when its kept app
is gone or the app at its path is no longer the one placed there. An install
also first undoes the install, or completes the rollback, that another
copy's dead process left, and then does not take a build so rolled back; its
own copy's waits for its next start. A copy's own unconfirmed install keeps
its journal until a newer build's swap writes over it. An undo that fails
keeps the journal and both apps and is tried again at the next start.

Only the copy whose path the journal names counts starts, confirms and
begins a rollback. One that has begun is completed by whichever copy next
takes the lock, since between its two renames there is no app at the path to
start. Confirmation removes the journal first and the kept app after
it. A folder to delete is renamed to `Data/Updates/discard-N` and removed
there with `portUpdateRemoveTree`; what cannot go is retried from
`cleanup.txt`, where a Mac copy drops a line outside `Data/Updates/`. An
install removes what earlier releases' dead runs left.

*A change to every flavor:* recovery of an unfinished journal now takes the
update lock, without waiting, and does nothing when another process holds
it. Before, a second copy started while the first was swapping read the
unfinished journal and would have undone the swap under it. The count of
starts and the confirmation take no lock, as before; a bundle's rollback
takes it.

Checks: `test_update.sh` passes on the Mac (64-bit; every swap test once
with the exchange and once with it refused) and under GCC in the containers,
aarch64 (64-bit) and x86 (32- and 64-bit), which have no exchange and run
the two renames only. The tests stop the swap after each of its steps, and
the undo and the rollback after each of their own, and find the old app
whole each time; a rollback is completed there by a second copy, at its
start and at its install. A
death is simulated by returning at once; no process was killed.
`test_package_macos_archive.py` passes (26); `test_distribution.py` runs 45
with one skip and one error, `test_runtime_inline_model_texels`, which needs
`gcc -m32`. Not yet measured: a build of the game with this, a real
`renamex_np` in an Applications folder, a loss of power (the journal is
synced with `fsync`, which on a Mac does not empty the disk's own cache),
and any run on Windows.

*What Task 3's review found.* The first version (03bc06c6) moved the apps of
a rollback while the journal still read `installed`. Killed between the two
renames, it left no app at the path; every other copy took the journal for a
finished install of someone else's, and the next install by one of them
called it void and deleted the kept app. Its test missed that by recovering
as the copy at the path, which could not have been started. The rollback's
journal line, its completion by any copy and tests from a second copy are
the fix. Two cases the code handled had no test and now have one: a swap
refused after its first move, and a rollback while another process holds the
lock. Six smaller ones were fixed or tested in the same round: an undo that
could delete the only app left; a copy's own journal ended before the newer
build was even staged (its count of starts was also carried over to that
build); a copy blocked by an install whose app had since been replaced; the
refusal that came after the download; the read-back; and a death between the
journal's removal and the kept app's in a confirmation, which leaves the new
app in place and an orphan that a later install removes. The recovery's
tests are in
[`test_update_bundle_recover.c`](../scripts/port/test_update_bundle_recover.c).
Each rule was broken on purpose and failed the harness, except two additions
that have no test: a failed close after the journal's `installed` line no
longer undoes the install, and a rollback's journal is kept when `bad_build`
cannot be written. One gap stays, with a repair: when a rollback dies between
its two renames on a system that refused the exchange, there is no app at the
path, and any other copy of the game that is opened (a fresh download, say)
shares the data root and puts the old app back.

*UPD-006 Task 4.* The three questions the updater has for macOS are written,
in [`port_macos_update.c`](../port/src/port_macos_update.c), and nothing in
the game calls them yet (Task 5). It is plain C on the Security and
CoreFoundation frameworks.

- `portMacBundlePath` gives `<x>.app` for an executable at
  `<x>.app/Contents/MacOS/<name>`, and nothing for any other;
  `portMacBundlePathOf` is the same rule for a path given to it, and rests on
  `portMacBundleResources`.
- `portMacCodeMeets` says whether an app is sealed whole and meets the
  designated requirement of this process, or of the code at a path given to
  it. It checks every architecture and the nested code, strictly. A refusal's
  reason is `status N`, or `no requirement for this app: status N` when the
  reference cannot be read, so an unsigned game accepts no app. The app must
  be a real folder: a symbolic link to a sound one, which the framework would
  follow, is `not a real folder`, as is a missing app.
- `portMacAppReplaceable` says whether the app's folder can be written and
  searched, and the app written, by this user. It asks `access()` and writes
  nothing, so it knows permissions only: a sticky folder, or macOS's own
  protection of apps, is met by the rename.

The CMake option `GE_MAC_UPDATER` (`OFF`) compiles the file, under `-Wall
-Wextra -Werror`, and links Security, only in a macOS video build that is not
`GE_COMPARE`. Turned on in any other configuration it does nothing, and CMake
warns so. The portable updater files are still left out of every macOS build.

[`test_macos_update.c`](../scripts/port/test_macos_update.c), run by
`test_macos_host.sh` on a Mac, makes small apps in a folder with a space and
signs them ad hoc. A copy of an app is accepted. Refused are a changed
resource and a file added inside `Contents/` (both -67054), a file added
beside `Contents/` (-67014), another sound app (-67050), a signed library in
`Contents/Frameworks` with one byte changed and a universal program with one
byte of its x86_64 half changed (both -67061), an unsigned reference
(-67062), a link to a sound app and a missing app. The test also runs itself from
inside an app, to find its own path and to check a copy and another app
against its own requirement. An app in a writable folder is replaceable; one
in a read-only folder, or itself read-only, is not, and neither the entries
nor the modification times of the two folders change. An ad hoc app's
requirement is its code hash: no Developer ID or development identity is
exercised until the end-to-end run.

On the Mac, `test_macos_host.sh` and `test_harness_widths.sh` pass. The test
fails without the requirement, without any one of the check's three flags
(strict, nested code, all architectures), without the refusal of a link, and
without the folder's check or the app's. Task 4's first version (6a94815b)
had the nested-code and all-architectures flags but no case for either; its
review found that. A debug video build with `GE_MAC_UPDATER=ON` and `GE_UPDATE_TEST=ON`
compiles and links with Security; the default video build has the option
`OFF`, no object of the file and no link to Security, and neither has a
headless or a comparison configure with the option on. Both video trees pass
the 64-bit gate and the narrowing check. The game was not run, and no tvOS,
Linux or Windows build was made.

*UPD-006 Task 5.* The updater is wired into the Mac game behind
`GE_MAC_UPDATER`, still `OFF`. The `GE_UPDATER` block of `CMakeLists.txt` now
takes a macOS video build with that option on, by the same condition that
compiles `port_macos_update.c` and links Security; a default macOS, tvOS,
headless or comparison build compiles no updater file, as before.

- [`port_update_startup.c`](../port/src/port_update_startup.c) finds the
  executable and the app with `portMacExecutablePath` and `portMacBundlePath`,
  never reads `$APPIMAGE` on a Mac, and passes a signature check that notes
  `signature check: <ms> ms`, on a refusal too. The check runs on the worker's
  thread, so on a Mac the log's path comes from the updater's own copy of the
  data root, not from `portRootPath`'s one buffer.
- The restart is the updater's own `execv` of the executable at its path,
  which holds the new build after a swap in place.
- An install is offered when the copy is eligible and nothing says it cannot
  replace itself. The four reasons, in the order they are asked: `its folder
  cannot be written` (`portMacAppReplaceable`), `its disk cannot be read` or
  `the app is on another disk than its data` (`portMacSameDisk`, against
  `Data/Updates/`) and `the system refused an earlier swap` (the mark in
  `state.txt` names the app now at the path). The first two questions are
  asked once a run, the mark at every look. The page then shows
  "(read-only)", and a launch's install becomes a check, with one note: `this
  copy cannot replace itself: <reason>`. Since UPD-007 such a copy is offered
  the move when a folder can take the app (Task 7 there, below).
  `--update-now` still tries a marked
  copy. A swap that succeeds clears the mark, and another app put at the path
  is not marked (UPD-007 Task 3 below). A Mac makes no `.update-write-test`, here or in
  the run.
- No swap happens once a mission is loading. The worker and the game move one
  shared state, each by compare-and-swap: the worker from "front end" to
  "swapping", or it is refused and the build waits for the next launch; the
  game, leaving the title, from "front end" to "away". When the game finds a
  swap begun it waits for it, at most 10 seconds, and collects the run while
  the title is still the current stage, so an install restarts the game
  before the load. Past the deadline it notes `the swap did not finish in
  time` and the mission loads; only then can a swap end under a mission, which
  is reported as an install that starts next time.
- *A shared hook in an upstream file:* `bossMainloop` in
  [`src/boss.c`](../src/boss.c) calls `portUpdateLeaveStage` just before the
  next stage becomes the current one, under `GE_UPDATER` and `__APPLE__`. An
  upstream merge must keep it before that assignment.

The handshake's states and the install rule are pure functions, in
[`port_update_gate.c`](../port/src/port_update_gate.c), which every build with
the updater compiles and only a Mac calls.

The tools: `macos_build.py --define NAME=VALUE` (repeatable) adds to the
game's configure line and is listed under `defines` in `macos-build.json`.
`package_macos.py`'s command refuses a tree with `GE_MAC_UPDATER=ON` until
UPD-008 and one with `GE_UPDATE_TEST=ON` always, any value CMake does not take
for false counting as on, and then a game that holds words only the updater's
code has, whatever the cache says; `make_bundle` and the signing functions ask
neither, for the end-to-end run. Its refusals and a failure to make
the update archive are now messages, as is an image missing beside its sums.
Case (g) of `macos_platform.py` reads the CMake cache beside the executable
and expects, from a tree with the updater, one `ge: update:` line ending
`this copy cannot update itself`. That line is what the case proves of the
updater: `GE_FRAMES` stops any launch's check, and the updater is not pointed
at the case's local server, whose silence speaks for the two packs only. Tests
are in
[`test_package_macos_updater.py`](../scripts/port/test_package_macos_updater.py),
which CI runs.

From earlier reviews: `portMacCodeMeets` also refuses a path ending in `/.`,
which would follow a link; and a rollback that cannot write `state.txt` has
its test, which fails when the journal is dropped there: the old app is back,
further starts of either copy lose nothing and ask for no other restart, and
the first start that can write the file records the bad build.

Checks, on the Mac: debug video trees with the option on (and
`GE_UPDATE_TEST=ON`) and off, and a headless one, build and link; the last two
hold no `portUpdate` symbol, and the default video tree's compile commands are
the same as before. The platform check passes on all three (16, 16 and 7
cases). The updater tree logged `ge: update: a local build never updates; this
copy cannot update itself`.
`test_update.sh`, `test_macos_host.sh`, `test_harness_widths.sh`, the
packager's, builder's and platform cases' tests and the settings checks pass.
`port_update_startup.c`, `port_update_ui.c` and `boss.c` preprocess to the
same text as before Task 5 for 64-bit and 32-bit Linux and 32-bit Windows
(MinGW). Not yet measured: an install in a real Mac game, and so the restart,
the signature check's time, the wait in `boss.c` and the read-only page there
(the end-to-end run is next); a Windows or Linux build with these edits; and
the 64-bit gate, which is run before the push.

*What Task 5's review found.* In the first version (82d5117d) the worker read
a flag set at the last title frame. It stayed set while a mission loaded, so a
swap could land there and leave the mission running from the kept app; asking
again would only have narrowed that, hence the handshake. A launch's install
did not ask whether the app could be replaced, and so would have downloaded
the whole app at every due check only to fail. An app on another disk than its
data was offered an install that could not succeed. The packager took only
`ON` and its like for on, while CMake takes `2` as well, and never looked at
the game. Smaller: `has_updater` now follows CMake's condition (video, no
`GE_COMPARE`), and the worker's note no longer rotates `log.txt`, which two
threads could have done at once. `test_update_gate.c` asks every state with
every event, both orders of the race and all sixteen answers of the install
rule; each rule, removed, fails a test. The compare-and-swap loop, the wait
and the launch's choice around them have no test of their own (Task 6's
end-to-end cases run them). The disk test's refused case is `/dev`. It had a
second one, `/usr/bin`, which was removed at the close: `/usr/bin` shares the
home folder's disk number on this Mac and on CI's runner, so the case only
printed that it was skipped, and `macos_harnesses.sh`, which refuses a skip
not on its list, failed CI's macOS job once for it (the run for `ab674513`).

*UPD-006 Task 6.* A real Mac game has now replaced itself, on one Mac
(macOS 27.2.1, Apple Silicon), hidden and development-signed.
[`update_e2e_macos.py`](../scripts/port/update_e2e_macos.py) does it, with
what each case must show in
[`update_e2e_macos_checks.py`](../scripts/port/update_e2e_macos_checks.py);
[the guide](../scripts/port/macos.md#the-updaters-end-to-end-run) has the
commands. The option stays `OFF`.

First the identity was measured: two small apps with different code, signed
with the Apple Development identity, have the same designated requirement
(the identifier, Apple's anchor and the certificate, not the code's hash),
and `codesign --verify -R` with the first's accepts the second. That first
measurement used the packager's `--timestamp`, so each of the two throwaway
apps asked Apple's timestamp server to date its signature; such a request
carries a hash of the signature. Repeated with `--timestamp=none`, it gave
the same result, and the tool signs without a timestamp.

The tool makes apps A and B from a `GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`
release tree with the packager's `make_bundle`, then signs each again with
that identity. It does not pass the identity to `make_bundle`, whose
signature asks Apple's server for a timestamp: here it is
`--timestamp=none`. B has one more resource and is served on 127.0.0.1 as
build 200; A runs as build 100 from a folder with a space, with its own
`HOME` and data root. The last full run of the seven cases passed all 139
checks in 2 min 30 s; the first version of the tool passed its 136 twice.
Every run that ends by itself also checks that the app at the path verifies,
the app's folder holds it alone, the player's file is unchanged, nothing is
in the home's own data folder, and the game ended with status 0 after logging
that it reached its frame limit. The runs of 15 seconds and more also check
that they were never listed in the Dock while sampled. `rollback`'s killed
install and its three one-frame starts are too short to sample: the tool
prints that it skips the check there, as it does with `--visible`.

- `automatic` (15 checks): A installed B, restarted and confirmed; the app
  is byte for byte B, and the kept app, the staged app and the journal are
  gone. After the restart the process first started, by the same number, ran
  the program inside the app at the install's path.
- `notify` (14): build 200 was found and nothing moved; the server was never
  asked for the archive.
- `rollback` (41, over five runs): the install's process was killed as its
  restart replaced the program. The journal shows the one-step exchange, not
  the two renames, and the kept app was whole. Two starts of one frame were
  counted, the third put A back byte for byte and named build 200 bad, and a
  fourth with `--update-now` said `skipping the rolled-back build: 200`.
- `refused` (13): B signed ad hoc, which itself verifies, was refused with
  status -67050 (the requirement is not met).
- `changed` (13): B with a notice altered after signing was refused with
  -67054 (a sealed resource differs). Each case accepts its own status only.
  In both the archive was downloaded, and A is byte for byte as it was,
  unmarked and not restarted.
- `read-only` (14): the log gives `its folder cannot be written`, the launch
  only checked, the server was asked for the build info and the sums at most
  and never the archive, and the state has no `no_swap`.
- `mission` (29): with Dam loaded before the worker asked, `build 200 waits
  for the next launch`, A unchanged and `last_check` put back. With a swap
  granted and held for 8 seconds, the start of Dam waited 3.8 seconds in
  `portUpdateLeaveStage`, and the game restarted into B before Dam loaded.
  `GE_STAGE`, which the harnesses already use, starts the mission from the
  title.

The signature check took 9 to 10 ms on the whole app and 3 ms for the ad hoc
one. From the restart's line to the new process's first line took about
0.05 s, and to the legal screen 0.6 to 0.7 s in the full runs; the first
start ever made on that tree took 2.1 s.

For `mission`, a `GE_UPDATE_TEST` build on a Mac reads
`GE_UPDATE_TEST_ASK_MS`, `GE_UPDATE_TEST_SWAP_MS` and
`GE_UPDATE_TEST_LEAVE_MS` (`portUpdateTestHold` in `port_update_startup.c`),
each a wait that notes its place was reached. `CMakeLists.txt` now defines
`GE_UPDATE_TEST` for `port_update_ui.c` too. Any other build compiles none
of it, and the default video tree still has no `portUpdate` symbol. The note
never rotates `log.txt`, which is the game thread's to do.

Also changed: `option_is_on` in `package_linux.py` takes `notfound` in small
letters for on, as CMake does (measured with `cmake -P`); `package_macos.py`
refuses a game it cannot read with a message instead of a traceback; and the
comment on the mission's wait says all that it covers.
[`test_update_e2e_macos.py`](../scripts/port/test_update_e2e_macos.py), 55
tests of the tool's own parts that sign and start nothing, runs in CI's tests
job; the tool itself is in no workflow.

Not shown: a swap in an Applications folder; the window or the Dock across a
restart, since every run was hidden (the Dock was only sampled for a listing);
a Developer ID or notarized app; a standard account, another Mac or another
macOS version; an app on another disk or a swap the system refuses; the
10 second deadline of the mission's wait running out; and a mission started
by a player's own input.

*What Task 6's review found.* No defect in the updater. In the tool's first
version (083c9274) `refused` and `changed` accepted any status and never
asked whether the ad hoc app was sound, the frame limit was judged by the
exit status alone, and the Dock check could pass with nothing sampled. The
tool now also refuses a ROM or a build inside the folder it empties, and ends
with a message, without a certificate's name or hash, when a tool it runs
fails or hangs. Each new check has a test in which it fails.

**UPD-006: done (2026-12-26).** A macOS video build configured with
`GE_MAC_UPDATER=ON` finds a newer build, downloads its archive, checks the
owner's signature, swaps its whole app, restarts into it and confirms it at
the legal screen, and puts the previous app back at the third start that never
got there. The option is off by default and the packager refuses a build that
has it, so no Mac release updates itself. The six tasks above have the detail,
and [the plan](../scripts/port/self_update_plan.md#macos-upd-005-to-upd-008)
is brought into line with the code, each changed sentence marked. The last
full end-to-end run passed its 7 cases and 139 checks in 150 s, with the
signature check at 9 to 11 ms (4 ms for the ad hoc app). Its game was built
from the sources of `5066376c`. One branch of the undo has changed since: what
`putOldBack` does when no old app is left and the staged one is not the
journal's (below). No case of the run reaches it.

*The closing checks,* on the one Mac (macOS 27.2.1), at `ab674513` unless a
line says otherwise. The close itself changes one comment in
`port_update_startup.c`, a case of `test_macos_update.c` and documents; what
was fixed after it, and run again, is below:

- The 64-bit gate, in the aarch64 container (GCC 13.3): 411 files headless and
  466 with video, 0 failed; 0 narrowings; 3 unprototyped calls, all allowed;
  pointer types as pinned. `lp64_casts.py check`: 24 casts, all allowed.
  `lp64_overlays.py check --no-defects`: 1670 sites, all reviewed.
  `test_update.sh` passed there at 64 bits, and at 32 and 64 in the x86 image,
  with the two renames only.
- `macos_harnesses.sh`: at `ab674513` 69 harnesses passed, 2 were skipped by
  name and 1 failed: `test_macos_host` printed a skip that is not on the list,
  as on CI (Task 5's review, above). With that case removed: 70 passed, 2
  skipped by name (`test_web_touch`, no emcc; `test_xwayland_pointer`, Linux
  only), 0 failed (77 s).
- The platform check: 16 cases on the default video tree (104 s), 7 on the
  headless one (2 s).
- The package: a default release tree was packaged ad hoc, and
  `package_macos.py check` with the ROM passed its 6 checks (291 s), the 20
  missions among them. The game in the package has 15,996 symbols and none
  named `portUpdate`, none of five strings looked for that the updater's build
  holds, and no link to Security. The notarization parts of the check
  (`stapler`, `spctl`) do not run on such a package. `build/mac/update-test`
  was refused ("is an updater test build (GE_UPDATE_TEST=ON): it is never
  shipped") and nothing was written.
- The crash cases, `test_sentry_macos.py`, on that package: 9 cases passed (13
  s), against its loopback receiver.
- `late_load_audit.py` on Dam, original textures, hidden, twice each for the
  default video tree and one with the updater (a `GE_UPDATE_TEST` build): the
  same 1542 late events by kind and name, no shader among them and no frame
  over budget. That game is a local build in no app, so its updater stopped at
  "a local build never updates" and made no check.

*Not seen:* what the window and the Dock do across the restart. The owner has
not given leave for a visible run; the hidden runs showed the process, its
path and the app's bytes.

*Not measured:*

- the exchange and the swap by the game in an Applications folder;
- an install asked from the Updates page: every install in the end-to-end run
  was a launch's;
- what the launch's indicator and the page's "(read-only)" line with Open
  Release Page look like on a Mac: the `read-only` case reads the log, the
  server and the state;
- a mission started by a player's own input (the run used `GE_STAGE`), and how
  the window behaves during a long wait, which handles no events;
- an app run from the disk image or a translocated path;
- a standard account, another Mac or another macOS version;
- a Developer ID build's own requirement: the test apps were
  development-signed;
- a real kill in mid-swap or a loss of power: the harness simulates those
  deaths, and the end-to-end run killed a process only once its swap was done
  (the journal is synced with `fsync`, not `F_FULLFSYNC`);
- an app on another disk, or a swap the system refuses, in a real game;
- the 10 second deadline of a mission's wait running out, and the next start
  after it;
- a Windows run of `update_e2e.py` since its `serve` gained an argument.

*CI.* The run for `ab674513` passed its other jobs, the gate among them; its
macOS job failed on the skip above, so no release was published. CI's run for
the close had not finished when this was written. The run for `5d18b83d`,
which holds the close and both rounds of fixes, has since passed every job,
the macOS one among them, and published build 807.1, the first release
since 793.1 (read on 2026-12-26).

*What the review of the whole milestone found.* Nothing that can reach a
player or change another flavor. Two things were fixed after the close:

- `update_cycle.py`, the release-cycle tool, broke when the Mac's flavor
  joined `FLAVORS`: it took it for a zip and ended in a traceback. It now runs
  every flavor but the Mac's and refuses that one by name until UPD-008. Its
  tests lay out every default flavor and form the start command of each Linux
  and Steam Deck one.
- An undo that found no app at the install's path and no kept one moved
  whatever was staged there. It now moves only the app whose inode number the
  journal names, and otherwise drops the install and its folder. The branch
  could not be reached with an unchecked app before, and its test fails
  without the comparison. The price: on a disk restored from a backup, whose
  numbers are new, that last staged app is deleted and not put back; the
  player still has the copy they started. The first fix (5066376c) kept the
  journal instead; the re-review recommended dropping it, since every start of
  every copy would have met the same mismatch and no copy could have installed
  again. The checks run again: `test_update.sh` passes on the Mac (64-bit) and
  in the containers, aarch64 (64-bit) and x86 (32- and 64-bit);
  `macos_harnesses.sh` ends with 70 passed, 2 skipped by name, 0 failed; and
  the end-to-end run is the one above. The 64-bit gate's lines were run again
  on this change before it was pushed, in the aarch64 container: 411 and 466
  files compiled, none failed, and the other lines' figures as at `ab674513`
  (the MinGW x64 tree cannot be built on this Mac and is CI's).

The test that no flavor may ever be pending was dropped. The other findings
are recorded in the plan, under UPD-007 and UPD-008: a decision for the owner
on the `no_swap` mark, a confirmation held by path alone, and smaller ones.
These are limits that stay:

- A swap refused for another disk leaves no mark. If the disk numbers match
  but the system still says another disk, Automatic downloads the archive
  every 12 hours for nothing.
- The swap's three test switches (`portUpdateBundleNoExchange`,
  `portUpdateBundleDieAfter`, `portUpdateBundleFailWith`) are compiled into
  every build with the updater, Windows and Linux included. Only the harness
  writes them.
- Not judged by the reviewer: a loss of power in mid-swap, and a downgrade by
  an older archive with the owner's signature, against which the plan relies
  on HTTPS and the checksums.

*Open:* `build/mac/update-test`, `update-e2e`, `updater`, `release`, `video`,
`headless`, `deps` and `update-probe` are kept for now, ignored by Git: the
visible run may still be wanted, and the probe's two notarized builds are for
UPD-007. What else UPD-006 leaves for UPD-007 and UPD-008 is listed under
those milestones in the plan.

**UPD-007: planned (2026-12-26), since built** ("UPD-007 closed", at the end
of this file).
[Its task plan](../scripts/port/self_update_upd_007.md) has nine tasks and was
approved by the owner on 2026-12-26. Two things were put to the owner first.
What lifts the `no_swap` mark: "A new app there", so the mark will name the
app by its path and its inode number, an app put at that path by hand gets
one automatic try, and nothing expires. Whether the plan's first task may
put the kept notarized probe in `/Applications` and `~/Applications` to
measure the move: "Yes, measure it first". That is leave for that task's
probe alone; the game writes to neither folder in any task.

The plan settles what UPD-005 and the review of UPD-006 left open for the
offer, and names nine places where it departs from the design's text: the
moved app is started by `execv` (measured first, from a probe that already
shows in the Dock); a destination must be on the disk of `Data/Updates/`; a
placing that macOS refuses tries the next folder; a left click answers yes
and a right click not now, with no answer taken in the question's first half
second; the launch is held for the check only when a question could follow;
a marked copy is never offered its own path; a moved app that never reaches
the legal screen is removed and its process ends; three status lines of the
page; and three test switches, with a test build never using the real
Applications folders. It changes no file under `src/`. Its hidden run cannot
open the page or give an answer from an input device, so those are for a
visible run with the owner or for UPD-008's list.

Validation: documentation only; `python3 scripts/port/fork_inventory.py`.

**UPD-007 Task 1: the move, measured with the probe (2026-12-26).** Two runs
on the Mac of UPD-005's measurements: macOS 27.2.1 (26B131), an
administrator's account, and the same two notarized builds, neither rebuilt
nor signed again. The move worked in `/Applications` and in `~/Applications`.
**The case has not passed in `~/Applications`:** in the second run a
notification of another application came up on the screen there, and the
screen row fails on any window. Every other row of that run is as expected.

The case is `move-in`, in
[`update_probe_installed.py`](../scripts/port/update_probe_installed.py), and
is refused without `--applications`. v1 runs from the probe's work folder and
v2 is staged in the probe's folder in Application Support, on the same disk
as both Applications folders. v1 is told `dock 3`, `place`, `start exec`,
`dock 8`, so its `execv` comes from a process that already has a Dock icon.
The row for the move passes only when v1 was seen in the Dock at its own
place, each command gave `ok`, version 2 answered from the new place, every
record from version 2's first on is version 2 at the new place, and the last
is in the Dock. The case takes its copy out of the folder again itself, and
stops at the first folder with a row against expectation.

**The first run (21:38), stopped in `/Applications`.** `~/Applications` was
not tried. The rows are as the case then judged them.

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| `dock 3`, `place` in `/Applications`, `start exec`, `dock 8` | v1 pid 16071 dock ok, place ok (0 ms), start ok; v2 pid 16071 dock ok, `self=/Applications/Iron Sights Update Probe.app` | `pid 16071 Foreground version 1 at move-in/Iron Sights Update Probe.app, then pid 16071 Foreground version 2 at /Applications/Iron Sights Update Probe.app` | each ok; version 2 answers from the new place, and its Dock icon is the app there | yes |
| the app placed in `/Applications` | - | codesign: accepted; spctl: accepted, notarized | both accept | yes |
| the system's log (TCC) | - | 161 entries, 62 about the probe: 2 launch queries, 6 refusals or questions besides | no refusal and no question | **NO** |
| the system's log (Sandbox) | - | 6 entries about the probe, 0 denials to it | no denial | yes |

*What the privacy system's log showed.* The probe was the subject of eight
access queries, all `preflight=yes, query=1`: the two launch queries, and
three for each version to `kTCCServiceListenEvent` (watching the keyboard and
mouse), answered `authValue=1`, not decided. Those six are the ones counted
against the row. v1's came as its `dock 3` began, three seconds before
`place`, and v2's as its `dock 8` began. After each three, the probe's own
process sent a request that is no preflight query and that the case's filter
did not show, since it does not name the probe:

```
REQUEST: ... sender_pid=16071, ... function=TCCAccessLaunchDisclosurePromptIfNeeded, msgID=16071.2
#ManagedTCCDefaults showing the prompt for io.github.prizz.iron-sights.update-probe
REQUEST: ... function=TCCAccessCheckIfDisclosurePromptIsNeeded, msgID=(null)
REPLY: (0) function=TCCAccessCheckIfDisclosurePromptIsNeeded, msgID=(null)
REPLY: (501) function=TCCAccessLaunchDisclosurePromptIfNeeded, msgID=16071.2
```

The replies came 1.9 and 6.4 ms after their requests for v1, and 1.2 and 6.0
ms for v2. What they answered is not in the log. The probe's code makes no
such call; that AppKit makes it when an app shows itself is a reading.

*Controls, from the same day's log.* This morning's `moved-start` (pids 12775
and 13064), which wrote to no Applications folder, left the same for each
version that ran `dock`: the three queries, the request, the check, the line
and the replies. So did one of Apple's own applications at 21:37:42. The
"showing the prompt" line was logged 184 times between 11:27 and 21:41, four
of them for the probe and 43 for that application. So these entries come with
an app that shows itself, and not with the move.

*The Dock's request.* As v1's icon appeared, three seconds before `place`,
the kernel logged that `sandboxd` rejected an approval request from the Dock
for `kTCCServiceSystemPolicyAppBundles`, naming v1 in the work folder: "would
require prompt". It is the Dock's, not the probe's, and by its words nothing
was asked. It did not recur in the second run, so the count of such requests
in the Sandbox row is tested on text only.

*Was a question on the screen?* The log does not say whether anything was
displayed. At 21:47:38 the session that directed this task listed the windows
on the screen from a Swift script (`CGWindowListCopyWindowInfo`, on-screen
only): 58 windows, none owned by `tccd`, `UserNotificationCenter`,
`CoreServicesUIAgent` or `SecurityAgent`. One that the owner had dismissed by
then, or that had timed out, is not ruled out. Whether anything was on the
screen at 21:38:26 and 21:38:30 is asked of the owner. Nothing was answered or
dismissed by the tool.

**The rules, amended before the second run.** Since the log cannot answer
that, the case now looks at the screen.

- *The screen row* is new.
  [`update_probe_screen.py`](../scripts/port/update_probe_screen.py) compiles
  a small helper,
  [`macos/update_probe_windows.c`](../scripts/port/macos/update_probe_windows.c),
  into the work folder. It lists the owner, process and layer of every window
  on the screen, never a title, about every 50 ms, from before v1 starts until
  v2 has ended. The row fails when an owner has more windows at some sample
  than in the last one before the start. The probe, the Dock and the Window
  Server are reported and do not fail it. A row names only those and the
  system's own processes; any other owner is "another application". It counts
  windows, so one that closes as another of the same owner opens between two
  samples is not seen. Each start of the helper causes three `ListenEvent`
  and one `ScreenCapture` preflight queries of its own, here answered allowed
  and with no prompt; an application without that permission was not measured.
- *The TCC row* now also shows what the probe's process sends and the whole
  activity of a disclosure request. It counts two kinds apart, as it did the
  launch queries: `ListenEvent` queries that are preflights answered not
  decided, and disclosure requests with their check and line, the latter only
  when the screen was watched. Any other service, function or answer, and any
  other line about a prompt, fails it.
- *The Sandbox row* counts the Dock's rejected requests apart, and still
  fails only on a denial to the probe.

**The second run (21:52), both folders.**

| What was done | The probe | The system's tools | The design expects | As expected |
|---|---|---|---|---|
| `dock 3`, `place` in `/Applications`, `start exec`, `dock 8` | v1 pid 30756 dock ok, place ok (1 ms), start ok; v2 pid 30756 dock ok, `self=/Applications/Iron Sights Update Probe.app` | `pid 30756 Foreground version 1 at move-in/Iron Sights Update Probe.app, then pid 30756 Foreground version 2 at /Applications/Iron Sights Update Probe.app` | each ok; version 2 answers from the new place, and its Dock icon is the app there | yes |
| the app placed in `/Applications` | - | codesign: accepted; spctl: accepted, notarized | both accept | yes |
| the screen | - | the probe 0 windows before, 0 at most; the Dock 1 and 1; the Window Server 6 and 6; 20 other owners seen, 0 with more than before; 219 samples, 95 ms apart at most | no window of another process appears | yes |
| the system's log (TCC) | - | 141 entries, 70 about the probe: 2 launch queries, 6 Dock queries, 2 disclosure requests (2 checks, 2 notes of managed defaults); 0 refusals or questions besides | no refusal and no question, by the amended rule | yes |
| the system's log (Sandbox) | - | 4 entries about the probe, 0 denials to it | no denial | yes |
| `dock 3`, `place` in `~/Applications`, `start exec`, `dock 8` | v1 pid 31136 dock ok, place ok (1 ms), start ok; v2 pid 31136 dock ok, `self=~/Applications/Iron Sights Update Probe.app` (the full path, shortened here) | `pid 31136 UIElement version 1 at move-in/Iron Sights Update Probe.app, then pid 31136 Foreground version 1` at the same place, `then pid 31136 Foreground version 2 at ~/Applications/Iron Sights Update Probe.app` | each ok; version 2 answers from the new place, and its Dock icon is the app there | yes |
| the app placed in `~/Applications` | - | codesign: accepted; spctl: accepted, notarized | both accept | yes |
| the screen | - | the probe 0 windows before, 0 at most; the Dock 1 and 1; the Window Server 6 and 6; Notification Center 6 before, 7 at most (the new one on layer 23, 5.8 s after the start); 20 other owners seen, 1 with more than before; 218 samples, 63 ms apart at most | no window of another process appears | **NO** |
| the system's log (TCC) | - | 141 entries, 70 about the probe: 2 launch queries, 6 Dock queries, 2 disclosure requests (2 checks, 2 notes of managed defaults); 0 refusals or questions besides | no refusal and no question, by the amended rule | yes |
| the system's log (Sandbox) | - | 4 entries about the probe, 0 denials to it | no denial | yes |

*The window in the second folder.* It was on the screen from 21:52:22.9 to
21:52:28.2. Notification Center's log for those seconds has it as a banner of
another application, neither Apple's nor the probe's, to be dismissed after 5
seconds, and does not name the probe. So by the log it has nothing to do with
the move. The rule was not changed for it and the case was not run again.

*What the move showed.* macOS refused neither move, and Launch Services knew
the process by the new path and version after `execv`, although it had a Dock
icon at the old one. No record of version 2 at the old place was read. The
records are read about every 0.05 s and carry no time, so how long the old
one stayed after `execv` is not known. In `/Applications` nothing but the
Dock icon came of it: no other owner gained a window.

**A limit: after `execv` the privacy system still goes by the old copy.** In
the first run `tccd` gave version 2 its new path as `binary_path`, but v1's
in the work folder as `responsible_path`, and read the code to judge from
there. `moved-start`'s `start exec` has the same with its `from` folder; its
`start open` names no other path. What it could mean is a reading, not
measured: a permission the moved app asks for in that one session is judged
against the old copy. The next launch is a new process, which starts clean;
that too is a reading. The start by `execv` is kept, and this is recorded and
not fixed.

*Not measured:* a run in `~/Applications` with nothing else on the screen; one
copy replacing another there, for which the probe has no command; a standard
account; another Mac or macOS version; an old copy that is quarantined, run
from a disk image or gone after the move.

`watch` moved to
[`update_probe_core.py`](../scripts/port/update_probe_core.py), which
`moved-start` now shares, and gives a record again when a process goes back
to it, and the move's row refuses any record at the old place after version
2's first, so that a Dock record that returns to the old place cannot pass
unseen. The row at first looked only at the last record; neither run held a
return, so their results stand. `moved-start` and `applications` were not run again after these
changes; the amended TCC rule was tried on their entries in the stored log
and passes them.

Validation: `test_update_probe.py` (38 tests),
`test_update_probe_installed.py` (65 tests) and
[`test_update_probe_screen.py`](../scripts/port/test_update_probe_screen.py)
(12 tests, also in CI's `tests` job; the helper itself needs a Mac's window
server and is not run there); `run move-in --applications`, twice, exit 1
each time for the row named above; `clean` and `clean --check`, exit 0, with
no probe left in either Applications folder and none running. v1 and v2 are
kept and still pass `codesign --verify --deep --strict`. No game file changed.

**UPD-007 Task 2: the Updates page in a file of its own (2026-12-26).** A
move only, to make room under the file length limit; nothing a player sees
changed. The page (its status and description lines, its button and what the
button does, Open Release Page, `portUpdatesPage`) and the "X MB" formatter
went from `port_update_ui.c` to
[`port_update_page.c`](../port/src/port_update_page.c). The page reads and
drives the run through
[`port_update_run.h`](../port/src/port_update_run.h), a private header of
the two files for the game thread only: thin reads of `port_update_ui.c`'s
state, a start and a cancel. The formatter, which the legal screen's line
also uses, is now `portUpdateUiMegabytes` there. `portUpdateUiMode` had no
caller until Task 7. `port_update_ui.h` is unchanged.
`CMakeLists.txt` lists the new file in `UPDATER_SRC` and defines
`GE_UPDATE_TEST` for it too.

Validation, on the Mac: every string of the moved section is in the new file
once (the one the legal screen's line shares, "Checking for updates...",
stays in both); `bash scripts/port/test_update.sh`, PASS (64-bit);
`build/mac/update-test` (`GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`) rebuilt,
and both files pass `-fsyntax-only -Wall -Wextra` with its flags with no
warning of their own; `update_e2e_macos.py` with the ROM, its seven cases,
139 of 139 checks in 150 s; `bash scripts/port/macos_harnesses.sh`, 70
passed, 2 skipped by name, 0 failed;
`python3 scripts/port/test_package_macos_updater.py`, 24 tests. The Updates
page was not opened in a running game, and the Linux containers' 64-bit gate
was not run for this entry.

**UPD-007 Task 3: the mark by inode, the new state keys and a blocked copy's
result (2026-12-26).** What lifts the "cannot replace itself" mark is the
owner's decision, "A new app there". The mark names the app by its path and
its inode number (`no_swap=PATH`, `no_swap_id=N`), and `portUpdateMarked`
(`port_update_gate.c`) holds only for both. An app put at that path by hand
has another number, so it is not marked and gets one automatic try; a refusal
of that try marks it in turn. A swap that succeeds, and `--update-now`, do as
before. Nothing expires. A mark with no number, or `no_swap_id=0`, written
before this key, stays a mark whatever the number. On a file system that gave
the new app the old one's number it would stay marked.

`state.txt` has four new keys, read and written on every platform and written
only when set; a file without them reads as 0 and empty, and nothing off a
Mac sets them. *(Since 2026-12-27 `move_declined` is gone with the question,
and `move_told`, the place the player was told of, is new: "The move without a
question", at the end of this file.)* `no_swap_id` goes with the mark.
`move_declined`, `moved_to` and `moved_from` were the move offer's as this
task built them: Tasks 5 and 7 set them, a run keeps them as it found them, and a swap in place that succeeds clears `moved_to` and
`moved_from`. The file is now read and written up to the size three full
paths need; it was read only up to 4,096 bytes.

A run that another copy's unconfirmed install holds back ends as
`PORT_UPDATE_BLOCKED` (`blocked` in the log, outcome 7), not as a failure; its
line, `build N is not confirmed yet: PATH`, is unchanged.
`portUpdateBundleReady` answers it apart. A copy that installed and has not
restarted is refused in the same words and still ends as a failure. The
Updates page's line for a blocked copy came with Task 7.

`portMacSameDisk` answers -1 when either path cannot be read, apart from 0 for
another disk. `portUpdateReplaceRule` then gives
`PORT_UPDATE_REPLACE_NO_DISK`, the log says `this copy cannot replace itself:
its disk cannot be read`, and `--update-now` does not try it.

Files: `port/include/port_update.h` and `port_macos.h`;
`port/src/port_update.c`, `port_update_swap.c`, `port_update_bundle.h`,
`port_update_bundle_swap.c`, `port_update_files.h`, `port_update_gate.c` and
`.h`, `port_update_ui.c`, `port_macos_update.c`; the new
[`test_update_move.c`](../scripts/port/test_update_move.c), with
`test_update.c`, `.h` and `.sh`, `test_update_gate.c`,
`test_update_bundle_recover.c` (its blocked case expects the new result) and
`test_macos_update.c` (a missing path is now -1, not 0).

Validation: with the interfaces in place and `portUpdateMarked` a stub,
`bash scripts/port/test_update.sh` failed 27 checks. With the code it passes:
on the Mac (64-bit), and in local Linux containers at 64 bits on aarch64 (GCC
13) and at 32 and 64 bits on x86_64 (GCC 13 and 11), where there is no
exchange and only the two renames run. `bash scripts/port/test_macos_host.sh`,
PASS (64-bit). `build/mac/update-test` (`GE_MAC_UPDATER=ON`,
`GE_UPDATE_TEST=ON`) rebuilt and `update_e2e_macos.py` run with the ROM: its
seven cases, 139 of 139 checks in 151 s. No end-to-end case makes macOS refuse
a swap or runs two copies, so those rest on the harness.
`bash scripts/port/macos_harnesses.sh`, 70 passed, 2 skipped by name, 0
failed.
The Linux containers' 64-bit gate and a Windows build were not run for this
entry.

**UPD-007 Task 4: an install at another path, with no old app (2026-12-26).**
`portUpdatePlaceBundle` puts the staged app at any path, not only the running
app's; the run that calls it for another path is Task 5's.
`portUpdateSwapBundle` is now that call with the running app's path. It still
refuses when no app is there, and it alone sets and clears the "cannot
replace itself" mark; a place says only that the system refused.

With an app at the path (P), the moves, the journal and the kept app are the
swap's as before. With nothing there the journal says `old_id=0`, one rename
(`move-new`) puts the staged app (S) at P, and nothing is kept. An `old_id=0`
journal is whole; one with no `old_id`, or with one that is not a number, is
not. Its undo and its rollback never put anything at P:

| At P | An unfinished install's undo | A rollback |
|---|---|---|
| the new app, by its inode number | moved to S, the release's folder deleted | the same, and `bad_build` recorded |
| nothing | nothing moves, the folder is deleted | the same, and `bad_build` recorded |
| any other app | it stays, "dropped an interrupted install" | it stays, "is not rolled back" |

A P that cannot be looked at (a folder that may not be searched) is not taken
for an empty one: a place there is refused, and an undo keeps its journal for
the next start, and an installed app there goes on holding other copies back.
A placed app that takes itself away asks for a restart, which cannot find it,
so its process ends. Until a placed app is confirmed, another copy's update is
held back (`PORT_UPDATE_BLOCKED`), as with a kept app, since writing over the
journal would end its rollback.

A place that the system refuses, at its first move or its second, undoes what
it did and leaves the staged app and the release's folder as they were, with
no journal, so that the caller can try the same app at another path. It says
"refused" only when all of that holds and no old app is left at `previous`.
Otherwise, with one exception below, the journal stays for the next start and
nothing else may be placed in that run, since another place would delete the
kept app and write over the journal. That is so when the undo is refused as
well, and when, between the two renames, another app appears at P: the second
rename is refused, the undo leaves that app alone, and the old one stays at
`previous`. The next start puts the old app back if P is free by then. If the
other app is still there it stays, and the old one is deleted with the
release's folder, as an interrupted swap in place has done since UPD-006: a
known limit.

The exception, a known limit too, is on the exchange's path: another app
replaces the new one at P just before the old one's move to `previous` (`keep`)
is refused. `previous` is then empty and the old app is in the staged folder.
The call undoes that as an unfinished install, which deletes the release's
folder with the old app in it and ends the journal in the same call, without
saying "refused". What is lost is the older build that the install was
replacing, which a finished install deletes at its confirmation anyway; the
app that appeared is not touched. This was found by reading and is not tested.

Any other failure (another disk, a journal that cannot be written) deletes the
release's folder. A swap in place has no other path to try, so after a refusal
it deletes the folder itself and sets the mark, as it did.

A known limit: the look at P and the rename to it are a few journal syncs
apart, and a rename replaces an empty folder, so an empty folder that appears
at P in between is lost. An app that appears there is not (`ENOTEMPTY`, a
refusal). It was left so because an empty folder holds nothing and the window
is that short.

To stay under the file length limit, `portUpdateBundleJournal`, `rollBackApp`,
`portUpdateBundleRecover` and `portUpdateBundleConfirm` moved unchanged to the
new
[`port_update_bundle_recover.c`](../port/src/port_update_bundle_recover.c);
the five functions they share with `port_update_bundle_swap.c` lost their
`static`, took the `portUpdate` prefix and are declared in
`port_update_bundle_plan.h`. The other files: `port_update_bundle.h`,
`port_update_bundle_plan.c`, `CMakeLists.txt`, the plan's list of files
([`self_update_plan.md`](../scripts/port/self_update_plan.md)), the new
[`test_update_place.c`](../scripts/port/test_update_place.c), and the
harness's `test_update.sh`, `test_update.c`, `test_update.h` and
`test_update_move.c`.

Validation, on the Mac: with a stub for the function,
`bash scripts/port/test_update.sh` failed 180 checks; with the code it passes
(64-bit), each swap test with the exchange and with the two renames, and no
UPD-006 or Task 3 test was changed. The tests in `test_update_place.c` kill a
place into an empty folder, one over an older app, the first's undo and the
rollback after each of their steps, and cover the placed app's own starts,
another app at P, and a folder that cannot be searched. What a refusal leaves
was tested first too: 26 checks failed while a refusal still deleted the
staged app, and they pass now, for an empty path, an older app, and a refusal
of the second move, the same staged app then going to another folder. Broken
on purpose, each of these failed the harness: the reading of `old_id`, the
undo of an `old_id=0` install, the refused rollback, the holding back of other
copies, a path that cannot be read, the refusal of a swap with no app, the
folder's removal after a refused swap, and another disk taken for a refusal.
An app that appears between the two renames, and an installed app that cannot
be looked at, were tested first as well (11 checks failed); the first needs
`portUpdateBundleAtStep`, a switch for tests that is called at each step. No
test makes the undo of a refused place fail.
`bash scripts/port/test_macos_host.sh`, PASS (64-bit).
`build/mac/update-test` (`GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`) rebuilt and
`update_e2e_macos.py` run with the ROM: its seven cases, 139 of 139 checks in
151 s; they swap in place only. `bash scripts/port/macos_harnesses.sh`, 70
passed, 2 skipped by name, 0 failed.
The Linux containers' 64-bit gate, the harness at 32 bits or under GCC, and a
Windows build were not run for this entry.

**UPD-007 Task 5: where the app goes, and the run that moves it (2026-12-26).**
A run with `env->move` set (`struct PortUpdateMove`: the folders, how an app's
build is read, who hears a note) installs the new build in one of those
folders instead of over the running app. The game's folders are Task 6's and
the question that sets it Task 7's. Without it nothing changes, and only a
bundle moves.

`portUpdateMoveDest` ([`port_update_move.c`](../port/src/port_update_move.c))
asks the folders in order and takes the first that can have the app. For one
folder, "next" meaning that the following one is asked:

1. The app's path there is the running app's: next. The two are compared as
   files, so a link, `..`, a doubled separator or another case is seen
   through, and by their folders when the running app has been taken away.
2. The folder is missing: its parent is judged instead, resolved first, so
   that a parent which is a link counts as what it names (UPD-008; until then
   it had to be a real folder and not a link, which left a home that is a
   link without a destination). A link to nothing, or a file, is no missing
   folder.
3. The folder, or that parent, cannot be written and searched: next.
4. It is not on the disk of `Data/Updates/` (of the data root, before the
   first run has made that): next.
5. Nothing is at the app's path: it goes there (`EMPTY`).
6. What is there is not a real folder, or its signature is refused: next, and
   the note `left alone: <app> (<reason>)`.
7. It is of the release's build or newer: it is to be started (`START`).
8. It cannot be written: next. Otherwise it is replaced (`REPLACE`).

A destination is known by its resolved path, as `realpath` gives it, and by
nothing else: that is what the rule gives out, what is placed and journalled,
and what `placed`, `moved_to` and the log's lines name. The started app knows
itself by that path (`port_macos.c`), and its starts, its confirmation and its
rollback count only when the journal has the same spelling. With a linked
`~/Applications` the folder's own spelling left the install never confirmed
and every later update held back. For a folder still to be made the parent is
resolved and the folder's name added, which is the path it then has. An app
that is there already is named as the disk names it, since a disk that ignores
case may have it as `iron sights.app` and an exchange keeps that. A folder or
an app with no resolved path, or with one that does not fit, is passed over,
never cut short.

The rule only looks. A run asks it once, after a newer build is found and
before anything is downloaded, and by its answer:

| Answer | The run |
|---|---|
| `NONE` | fails, `no folder can take the app`; no package is asked for |
| `START` | ends as installed, `build <N> is already at <app>`, N being that app's own build; nothing is downloaded, placed or journalled |
| `EMPTY`, `REPLACE` | goes on as an install does (another copy's journal, the download, staging and signature, the front end's leave), then places the app |

The placing asks the rule again from the first folder, makes a missing folder,
and calls `portUpdatePlaceBundle`; an older app is kept at the release's
`previous` until the new one is confirmed. `placed build <N> at <app>` ends
it. When the system refuses a folder, the same staged app goes to the next one
by the same rule. When the last has refused, the staged app and the release's
folder are deleted and the run fails with that refusal's words. Any other
failure ends the run at once and nothing more is placed or removed, because
the journal may still be live. A folder made for the app stays, empty, if the
system then refuses to put the app in it: nothing is deleted at a destination.

After an installed result `move->placed` is the app to start, and `state.txt`
has it as `moved_to` and the running copy as `moved_from`. That is so for an
app that was there already too: the game goes on from that place either way,
and the Updates page's lines about it are then true. The running app is not
written, renamed or deleted, and the "cannot replace itself" mark is not set,
changed or cleared. The copy left behind, run again, starts the moved app, or
replaces it when it is older than the release, never the other way round.

Known limits. An app that macOS runs from a translocated path is seen on
another disk than the original it was copied from, so the rule would not know
the original as the running app. This is from reading, not measured. And the
first folder's refusal is not in the log when a later folder takes the app.

The other files: the new `port_update_move.h`; `port_update.h` (the struct,
and `PORT_UPDATE_PATH`, moved from `port_update_files.h`); `port_update.c`
(three calls); `CMakeLists.txt`; the plan's list of files
([`self_update_plan.md`](../scripts/port/self_update_plan.md)); the tests
[`test_update_dest.c`](../scripts/port/test_update_dest.c) (the rule),
[`test_update_dest_run.c`](../scripts/port/test_update_dest_run.c) (the runs,
with the exchange and with the two renames) and `test_update_dest.h`; the
harness's `test_update.sh`, `test_update.c` and `test_update.h`; and
`update_fixture.py`, whose installs went from 600 to 700.

Validation. With a stub for the rule and no call from the run,
`bash scripts/port/test_update.sh` failed 130 checks; with the code it passes
on the Mac (64-bit), and no earlier test was changed. In local Linux
containers it passes at 64 bits on aarch64 (GCC 13), as root and as another
user, and at 32 and 64 bits on x86_64 (GCC 13), where only the two renames
run. 21 changes that each break one part of the code were tried: 20 fail the
harness, one after a check for it was added, and the other (a folder that can
be written but not searched) changes nothing, since the look at the app's path
fails there too. No Mac offers a second disk to write to, so
the disk rule is tested with `Data/Updates/` said to be `/dev`.
`port_update_move.c`, `port_update.c` and the two test files compile with
MinGW's i686 compiler, `-Wall -Wextra -Werror`; the game was not built for
Windows. `bash scripts/port/test_macos_host.sh`, PASS (64-bit).
`build/mac/update-test` (`GE_MAC_UPDATER=ON`, `GE_UPDATE_TEST=ON`) rebuilt and
`update_e2e_macos.py` run with the ROM: its seven cases, 139 of 139 checks in
151 s; none of them moves an app. `bash scripts/port/macos_harnesses.sh`, 70
passed, 2 skipped by name, 0 failed. The Linux containers' 64-bit gate was not
run for this entry.

The resolved path was a fix after review, its tests written first: 57 checks
failed on the Mac before it. They move through a folder given by a link, with
`//`, `/./` and `..`, into a missing folder whose parent is reached through a
link, and over an app whose name has another case on the disk; then the app,
started from its resolved path, confirms build 200, the journal goes and its
next update installs. A link to itself and a folder too deep for the app's
path are passed over; the second was seen to fail before the fix on Linux
only, where the system's own limit does not come first. The harness passes
again on the Mac (64-bit), and in the containers under GCC 13 at 64 bits on
aarch64 and at 32 and 64 bits on x86_64, as root and as another user;
`test_macos_host.sh` and `macos_harnesses.sh` give the same results as above.
`port_update.c` was not touched, so the end-to-end cases were not run again.

**UPD-007 Task 6: the Mac's part (2026-12-26).** The move now has the Mac's
real parts, which the question and the page's button (Task 7) call.
`portUpdateAppMove` gives `/Applications/` and `<home>/Applications/`, the
home being `HOME` when it is absolute and else the one the system names, as
the data root finds it. An app's build is its `Info.plist`'s
`CFBundleVersion`, read as data without loading the app: 0 when it is not a
string of digits, does not fit, cannot be read, or the app's path is a link.
The notes of the rule that picks a folder go to the updater's log.
`portUpdateAppStart` releases the update lock, says `starting <app>` and
`execv`s the moved app's executable of the same name with this run's
arguments; when that fails it says `cannot start <app>; this copy keeps
running` and returns, and a later run takes the lock as usual. Off a Mac
there is no move (NULL), and a start only says that line. A
`GE_UPDATE_TEST` build never names the two real folders itself: it offers
those of `GE_UPDATE_TEST_APPS` (one or two absolute paths separated by `:`),
and no move without them. It also offers no move, and logs one line, when
either path is, or lies inside, `/Applications` or an `Applications` folder
of `HOME` or of the home the system names. `portMacIsApplicationsFolder`
compares resolved paths, letter case aside, and then identity (device and
inode) along the path: of the folder itself when it is there, else of the
longest part of it that is, followed by the missing names, so that another
spelling of the home (`/System/Volumes/Data/...`) does not pass. A path that
cannot be told apart from those (a link to nowhere) is refused too, and so is
every path when the system names no absolute home.

Two known limits. After an `execv` macOS's privacy system (TCC) keeps the old
copy's path as the new process's "responsible" path (measured with the probe
on 2026-12-26; no prompt was seen and no access was denied in that
measurement). A copy that macOS runs translocated, from a randomized
read-only path, is not resolved to its original, and this was not measured:
the rule sees the translocated path as the running app, so an original of the
same owner in an Applications folder is replaced by the newer build and kept
for the rollback like any older app there.

Files: `port_macos_update.c`, `port_macos.h`, `port_update_startup.c` (whose
POSIX restart now builds its arguments with the helper the start uses),
`port_update_app.h`, the new
[`test_macos_update_move.c`](../scripts/port/test_macos_update_move.c) and
`test_macos_host.sh`. Checks, on the Mac: `test_macos_host.sh` failed to
compile the new test before the code and passes with it (64-bit);
`test_update.sh` passes; `build/mac/update-test` builds and links, and
`port_update_startup.c` also passes a syntax check without
`GE_UPDATE_TEST`; `update_e2e_macos.py` with the ROM, 139 of 139 checks in
151 s; `macos_harnesses.sh`, 70 passed, 2 skipped by name, 0 failed.
`port_update_startup.c` and `port_update_move.c` pass a GCC syntax check for
Linux aarch64 in a local container, with and without `GE_UPDATE_TEST`;
nothing was compiled for Windows, and the 64-bit gate was not run for this
entry. Neither `portUpdateAppStart` nor `portUpdateAppMove`, with its
reading of the test switch and its log notes, had been run then; Task 8's
end-to-end cases run both.

After review (2026-12-26): the refusal of the real folders above was added,
its tests in `test_macos_update_move.c` failing to compile before it; the
`Info.plist` is read into its own allocation, not a buffer two threads could
share; and `port_update_app.h` says that the start must not be called during
an update run. `test_macos_host.sh`, `test_update.sh`,
`update_e2e_macos.py` (139 of 139 checks) and `macos_harnesses.sh` (70
passed, 2 skipped by name, 0 failed) gave the same results again. A second
review found the Data-volume spelling of a home with no `Applications` folder
yet accepted; the new test failed on it before the fix, and the same four
checks gave the same results after it.

**UPD-007 Task 7: the question, its answers and the page's button
(2026-12-26).** *The question is gone. On 2026-12-27 a dialog replaced its
four lines ("The move question as the game's dialog", below), and the same day
the owner's decision 13 removed the dialog too: the game moves without asking
("The move without a question", at the end of this file). Gone with them: the
lines and their drawing, every answer and the input table, the 30 frames in
which none counted, `move_declined`, `GE_UPDATE_TEST_ANSWER`, and what a press
meant for the skip prompt could answer. What still stands of this paragraph:
which copies move; the folder rule asked at the first frame and again with the
build found; the launch held for the check, now whatever was answered before;
the page's button, its status lines and the old copy's line; what a mission
does to a move from the page, except that a later Automatic launch now moves
where it says it asks; the cost of the folder rule; a moved app that cannot be
started; and `GE_UPDATE_TEST_PRESS`.*

A Mac's copy that cannot replace itself (its folder is locked, it is on
another disk than its data, a disk cannot be read, or the system refused an
earlier swap) can now offer to move. It is still behind `GE_MAC_UPDATER`, off
in every release. No setting was added.

*When the launch asks.* At the first frame such a copy asks the folder rule
once, with build 0, whether any folder could take the app. An Automatic launch
(or `--update-now`) whose check is due then holds the legal screen for that
check, with the lines an install has, unless the player said "not now" before.
A press skips the check as it skips an install, and then nothing is asked.
When the held check finds a newer build, the rule is asked again with that
build, and the question is put only when a folder can still take the app, so
that a yes has somewhere to go. The log says `asked to move to <app>`, and the
legal screen shows:

- `Build <N> is out, but this copy`
- `cannot update itself.`
- `<accept>: move to Applications and update`
- `<back>: not now`

Nothing counts in the first 30 frames (half a second at 60 a second). That is
too short to keep a press meant for the check from answering, which was its
purpose: see "A press meant to skip the check", below. *Yes* starts a move,
which holds the screen with an install's download and install lines and can be
skipped as one can. Once it is collected as installed, in the front end only,
the game becomes the moved app. *Not now* writes `move_declined` and changes
nothing else in the state; no later launch asks, but the page still offers the
move. A move that fails or is blocked lets the legal screen go, its outcome is
recorded as any run's, and the question does not come again in that process.

*A press meant to skip the check.* While the check is held, the legal screen
says `Press Esc or click to skip`, or `Press any button to skip` when a
controller was used last. When the check finds a build, the question takes the
place of those lines, and the same inputs answer it. After the 30 frames a
fresh press of player 1's gives:

- *Not now, for good:* Esc, the gadget keys (Q and `[`), the right mouse
  button; a controller's Menu Back and gadget buttons (B, and Y in the Pro
  layouts, by Xbox names); an N64-style controller's B; and any key bound to
  `b` or `menu_back`. It wins over a yes in the same frame.
- *Yes:* Enter, E, the left mouse button; a controller's Menu Accept, Use,
  Fire and Start (A, the right trigger, Start); an N64-style controller's A, Z
  and Start; and any key bound to `a` or `menu_accept`.

These are the shipped binds; a changed bind takes its answer along, but Esc is
fixed, and Aim says not now only from a mouse button: a key bound to Aim does
not answer. Any other press does nothing. So with a check that takes 0.3 s, a player
who follows the prompt and presses Esc one second after it appeared is 0.7 s
into the question: `move_declined=1` is written, and no launch asks again. A
click there starts the move, which another press skips until the install
begins. The page keeps **Move and Update** after either, and no release has
the updater. The remedy is the owner's to choose before UPD-008 turns the
updater on; the plan has the options, under "What UPD-007 leaves for it".

*A move from the page, and a mission.* What a mission does to a move that is
still running depends on how far it is when the mission loads. None of the
three was run with a move; `mission`, an end-to-end case of UPD-006, ran the
first two with an install in place.

- *The placing has begun.* The mission's load waits for it, at most 10
  seconds, and the game becomes the moved app instead of loading the mission.
- *It is still downloading, or checking the signature.* The mission loads. If
  that work ends while the mission still runs, the placing is refused: the
  staged app is deleted, nothing is placed, the run ends as `available` and
  the yes is not kept. Only the log says so, as `build <N> waits for the next
  launch`, which is not true of a move: the next launch places nothing by
  itself. It asks, if Updates is Automatic (or it was started with
  `--update-now`), its check is due and "not now" was never said; in Notify no
  launch asks, and the page's button is the way. The page
  says `Build <N> is out (read-only).`, as before the press, and has the
  button again. When the player is back at the title before the work ends, the
  placing goes on.
- *It ends as installed in the mission,* because the app was there already (no
  placing, so nothing is refused) or a placing outlasted the 10 seconds. The
  moved app then starts at the first frame of the title stage after the
  mission, which is the mission report and not the main menu, so the player
  loses the report screen; the progress is saved before it. Until then the
  page says `Build <N> is out (read-only).`, and not that the build starts
  next time: this copy's next start is still the old build.

*The cost of the folder rule.* When an app of that name is already in a
folder, the rule checks its signature, on the game's thread: at boot in every
mode, for a copy that cannot replace itself, once more if a refused swap makes
it one, and again when the held check is collected. The end-to-end runs up to
this task took 9 to 11 ms for a check of the whole app on the worker's thread.
On the game's thread Task 8's recorded full run took 16 to 28 ms a check. The
closing run (below) logged 7 to 34 ms over both threads; why it spreads was
not measured.

When the moved app cannot be started, the log says `cannot start <app>; this
copy keeps running`. The legal screen goes on as usual, and the page shows
`Build <N> is out (read-only).` with Move and Update, which finds the app
already placed and tries to start it again.

*The Updates page.* While a newer build is available, the first button is Move
and Update where it would else be Open Release Page: in Notify and Automatic,
in the front end, for a copy as above with a folder that can take it. Never in
Off, in a mission or on the watch, whose button does what it did. The status
line, first match first: a run's progress; a build that starts next time;
`Start your other copy first.` (another copy's install waits to be confirmed);
the available build; `Runs from /Applications now.` or `Runs from
~/Applications now.` for the app a move placed; then the lines there were. So
a moved copy shows its folder instead of "Up to date" or "Last check failed"
until its first update in place, which clears the record. The folder is found
by resolved paths. Another folder, which only a test build offers, is shown
by its own name, cut at 14 characters. Under it `The old copy can be deleted.`
shows while the old copy was still in one of the move's folders when the state
was last read, at the start and after each run. An Options folder opened
during a check gets it when it is opened again. The watch's page has no row
for that second line, and draws its status line dimmed while there is one.

*How each input answers.* The question reads player 1's buttons, where the
menus already put these presses:

| Input | Yes | Not now | Named as |
|---|---|---|---|
| Keyboard | Pause (Enter), Use (E) | Esc, a gadget key (Q, `[`) | `Enter`, or the first key bound to Pause; `Esc` |
| Mouse | left click (Z, by the Fire bind) | right click (B, by the Aim bind; its R is ignored) | `or click`; `or right-click` |
| Controller | Menu Accept, Use, Fire, Start or A | Menu Back, a gadget button or B | what is bound to Menu Accept and Menu Back, else to the next of these |
| N64-style controller | A, Z or Start | B | what is bound to `a` and `b` |

The names follow the input used last, each time the lines are drawn. With no
key on Pause the third line says `Click`. The mouse's two names are fixed, so
a player who took Fire or Aim off the mouse is still told to click, and has
the keys. Browser touch and the Apple TV have no updater, so they have no
question.

*Drawing.* The question is text through the indicator's own path: four lines
(about 110 characters, a textured rectangle each) against the indicator's one
or two, and only while it is up. No mesh, shader or pass was added, so nothing
was timed. Four lines at the indicator's size and spacing would cover the
music credits, which start at line 266 of 330, so
[`port_startup.c`](../port/src/port_startup.c) draws them at 0.7 of the size,
centred at lines 226 to 253, 9 apart. The fit is tight: the free gap is from
223 to 260, measured in a picture with the default text style, and the four
lines take 222 to 257 by calculation. Other text styles are not checked.

*Test switches,* read only by a `GE_UPDATE_TEST` build:
`GE_UPDATE_TEST_ANSWER=yes` or `no` answers 90 frames after the question
shows. `GE_UPDATE_TEST_PRESS=1` presses the page's first button once in a
process, 60 frames after its launch's run was collected as available with no
question up, in the front end. It never opens the browser: a button that is
Open Release Page is only named in the log.

Off a Mac nothing changes for the player: there is no move
(`portUpdateAppMove` is NULL) and the rule there is always "can replace
itself", so nothing is held, asked or offered.

*Not shown by any run.* No input device answers in a hidden run, and the
Updates page cannot be opened in one: its button's action was run by the test
switch, and its lines were only read in the code. The question was first seen
in Task 8's picture, below. A moved app
that cannot be started, and a move that ends in a mission, were not run.

Files: the new [`port_update_offer.c`](../port/src/port_update_offer.c) (the
rules) and `port_update_offer.h`,
[`port_update_offer_ui.c`](../port/src/port_update_offer_ui.c) (the question,
the destination, the moved copy) and
[`test_update_offer.c`](../scripts/port/test_update_offer.c);
`port_update_ui.c`, `port_update_page.c`, `port_update_run.h`,
`port_update_startup.c`, `port_update_app.h`, `port_update_ui.h`,
`port_startup.c`, `CMakeLists.txt`, the plan's list of files, and the
harness's `test_update.sh`, `test_update.c` and `test_update.h`.

Validation. With stubs for the rules `test_update.sh` failed; with the code it
passes on the Mac (64-bit) and in local Linux containers under GCC 13, at 64
bits on aarch64 and at 32 and 64 bits on x86_64. `test_macos_host.sh`, PASS
(64-bit). `build/mac/update-test` rebuilt and `update_e2e_macos.py` run with
the ROM: its seven cases, 139 of 139 checks in 151 s, none changed.
`macos_harnesses.sh`, 70 passed, 2 skipped by name, 0 failed. The five files
of the screens and rules pass a syntax check with GCC for Linux aarch64 and
with MinGW's i686 compiler, with and without `GE_UPDATE_TEST`; the game was
not built for Linux or Windows, and the 64-bit gate was not run for this
entry. Five exploratory hidden runs of a
copy in a locked folder, with test folders below `build/mac/update-e2e`, were
judged by their logs and files, not by checks: a yes placed build 200, started
it and confirmed it; a "not now" wrote `move_declined=1`; the next launch
asked nothing and the page's button moved the app; so it did in Notify; and B
with R, sent by `GE_AUTOBTN`, answered "not now". These came before the
question's text was made smaller.

After review (2026-12-27): the test press came 59 frames after the collection
and now comes after 60, as written above (the test answer's 90 were right),
and a move that waits for a mission's end no longer says `Build <N> starts
next time.` On the Mac, `test_update.sh`, `test_macos_host.sh`,
`update_e2e_macos.py` (139 of 139 checks, on a rebuilt tree) and
`macos_harnesses.sh` (70 passed, 2 skipped by name, 0 failed) gave the same
results again. No run of these presses the button or waits for a mission.

**UPD-007 Task 8: the end-to-end run of the move (2026-12-27).** The real
game has now moved itself, hidden, in the test build and between folders of
the work folder. `update_e2e_macos.py` has seven more cases, in
[`update_e2e_macos_move.py`](../scripts/port/update_e2e_macos_move.py), with
what each must show in
[`update_e2e_macos_move_checks.py`](../scripts/port/update_e2e_macos_move_checks.py).
In all but the last, build 100 runs from a disk image attached read-only and
unlisted inside the work folder, and a move may use two folders there, `first`
and `second`, given in `GE_UPDATE_TEST_APPS`.

| Case | Checks | What it shows |
|---|---|---|
| `move` | 19 | Yes: build 200 is placed in the empty `first`, started by the same process, and confirmed at the legal screen. The image's app is unchanged; the state names both places; no release folder stays. |
| `declined` | 50 | Gone since 2026-12-27: `notify-move` is in its place ("The move without a question, Task 1", below). As it was until that day; the dialog's Task 3 below made it four launches (Later, Don't Ask Again, a quiet launch, the page's press). Then: not now: nothing is fetched and the answer is kept. The next launch checks, asks nothing and does not hold the legal screen. On the third the page's button, Move and Update, moves the app as `move` does. |
| `move-replace` | 20 | Build 100 in `first` is replaced. It is kept whole as the new build counts its first start, is there as long as the journal is, and is gone after the legal screen. |
| `move-start` | 17 | Build 200 already in `first` is started. The archive is never asked for, and no journal is made. |
| `move-foreign` | 19 | Another signer's app in `first` is left alone, byte for byte, with the reason in the log; the new one goes to `second`, a folder the move makes. |
| `move-rollback` | 44 | The placed app is killed as it begins and twice ends before the legal screen. Its third start takes it away, leaves `first` empty and ends with status 1, since there is nothing to restart into. The image's copy then skips build 200 and asks nothing. |
| `press-install` | 18 | In Notify, a copy that can replace itself: the page's Install updates it in place. |

The full run of the fourteen cases passed 326 of 326 checks in 319 s: the 139
of the earlier seven, and 187 of these. From the start of the placed app to
its first line took 0.04 to 0.06 s and to the legal screen 0.60 to 0.66 s. No
defect of the game was found, and nothing under `port/` changed. The run used
the test tree built before this work was rebased onto newer achievements code.

How long the replaced app is kept is judged by order, not by time. The
confirmation removes the journal before the kept app and logs its line after
both. From the first start on, each poll of the log looks for the kept app and
then for the journal; a kept app missing while the journal stands went too
early. A run that deleted it 0.2 s after the first start failed that check
alone.

Each test app now carries its build, 100 or 200, in its `Info.plist`, written
before it is signed. That a launch does not hold the legal screen is shown by
tapping B (`GE_AUTOBTN`) while the local server delays its answers: a held
check logs that the player skipped it. A run by hand with a held check logged
exactly that, so the taps do arrive. An image still attached from a killed run
stops the next one with the command that detaches it; SIGTERM detaches it.

*The question's picture.* A hidden `move` run with the new `--shots 20` gave
whole pictures of 640x480. All four lines are whole and well inside the
screen's sides, so the third was not split. They name the keyboard's and
mouse's controls: `Enter or click: move to Applications and update` and `Esc
or right-click: not now`. They touch nothing of the original screen: five rows
of the picture are clear below "Suitable only for 1-4 persons", three above
the music credits, and the first line starts about 25 pixels right of the
signature's end. Among themselves they are set very close: a tail of
"Applications" meets the top of "right-click" below it, and the comma of the
first line the "d" of "update". They can be read; the spacing was left as it
is. Other text styles, sizes of window and a controller's names were not
looked at.

*Seen, and left.* The state's `result=` holds 159 characters, so `placed build
200 at <app>` is cut there for a long path. It is only a description;
`moved_to` has the whole path.

*Still not run.* No input device gave an answer in any run, and nobody has
opened the Updates page in one: the test switches answered and pressed. Also
not run: a visible run; a real Applications folder; a standard account; a
translocated copy; a move that ends in a mission; a moved app that cannot be
started.

Files: the two above and
[`test_update_e2e_macos_move.py`](../scripts/port/test_update_e2e_macos_move.py),
17 tests that sign and start nothing, in CI's tests job; for every check of
every case one of them holds a piece of evidence that fails it. Changed:
`update_e2e_macos.py` (the cases, `--shots`, SIGTERM, the Dock watched for the
moved app too), `update_e2e_macos_checks.py`, `test_update_e2e_macos.py` (56
tests), `update_e2e.py`, whose `serve` can wait before an answer,
`windows-release.yml` and the guide. The Windows run of `update_e2e.py` was
not repeated.

**UPD-007 closed (2026-12-27).** *Since then the question is gone and the game
moves without asking ("The move without a question", at the end of this file);
this is the record of the close.* A Mac's test build that cannot replace its
own app asks at a held launch whether to move, places the newer build in the
first folder it is given that can take it, becomes it there, and the moved app
confirms itself. The Updates page has **Move and Update** for the same. All of
it is behind `GE_MAC_UPDATER`, off by default and refused by the packager: no
Mac release has it. Tasks 1 to 8 above have the detail, and
[the plan](../scripts/port/self_update_plan.md#macos-upd-005-to-upd-008)
marks each place where the design said otherwise "(as built, UPD-007)". The
close changes documents only.

*The closing checks,* at `3e6c59f2`, on the one Mac (macOS 27.2.1). Its trees
were rebuilt at that commit first, incrementally, each in 7 s or less.

| Check | Result |
|---|---|
| `update_e2e_macos.py`, `build/mac/update-test`, fourteen cases, hidden | `326 of 326 checks passed in 326 s` |
| `lp64_diagnostics.py gate`, aarch64 container (GCC 13.3) | 412 files headless and 518 with video, 0 failed |
| `narrowing --check`, `unprototyped --check`, `lp64_pointer_types.py check`, there | 0 narrowings; 3 unprototyped calls, all allowed; 122 pointer-only types, as pinned |
| `test_update.sh` | PASS on the Mac (64-bit, 6 s), in the aarch64 container (64-bit) and in the x86 one (32- and 64-bit); both containers have the two renames only |
| `test_macos_host.sh` | PASS (64-bit), 4 s |
| `macos_harnesses.sh` | 70 passed, 2 skipped by name (`test_web_touch`, no emcc; `test_xwayland_pointer`, Linux only), 0 failed, 87 s |
| `lp64_casts.py check` | 24 casts in 11 files, all allowed |
| `lp64_overlays.py check --no-defects` | 1670 sites, all reviewed; 0 defect lines |
| `macos_platform.py check` | 16 checks on `build/mac/video` (105 s), 7 on `build/mac/headless` (2 s) |
| `package_macos.py` on a default release tree, ad hoc | packaged in 10 s |
| `package_macos.py check` on it, with the ROM | 6 checks (282 s), the 20 missions among them |
| `package_macos.py` on `build/mac/update-test` | refused, exit 1: "is an updater test build (GE_UPDATE_TEST=ON): it is never shipped"; nothing was written |
| `test_sentry_macos.py` on the package | 9 cases (7 s), against its loopback receiver |
| `late_load_audit.py` on Dam, `build/mac/video` against `build/mac/updater`, twice each | the same 1542 late events by kind and name, both times |

The gate, the containers' tests and these unit tests ran in a clean worktree
of the same commit: `test_update_e2e_macos.py` (56),
`test_update_e2e_macos_move.py` (17), `test_package_macos_updater.py` (24),
`test_update_cycle.py` (15), `test_update_probe.py` (38),
`test_update_probe_installed.py` (65), `test_update_probe_screen.py` (12) and
`test_buffers.sh` with the sanitizer (29), all passed.

- *The package has no updater in it.* Its tree's cache says
  `GE_MAC_UPDATER=OFF`. The packaged game has 16,017 symbols and none named
  `portUpdate` (the test tree's has 144), none of nine strings that the test
  tree's game holds ("Move and Update", "move to Applications",
  `move_declined` and `GE_UPDATE_TEST` among them), and no link to Security.
  The parts of the check about notarization do not run on such a package.
- *The end-to-end run's times.* A signature check took 7 to 34 ms, against 9
  to 11 ms in the runs up to Task 7; the spread was not looked into. From a
  restart to the new process's first line took 0.05 to 0.06 s, and to the
  legal screen 0.65 to 0.82 s.
- *The audit.* No shader was compiled in play in any run. One frame was over
  budget in each run of the default tree and none in the updater's; two long
  frames in one run of the default tree, none in the others. The updater's
  game is a local build in no app, so its updater stopped at "a local build
  never updates" and neither checked nor looked for a folder: what a move's
  questions cost at boot is not in these figures.

*Not run:* the workflow's MinGW x64 gate tree, which this Mac's containers
cannot build (CI's); a Windows run of `update_e2e.py` since its `serve` gained
an optional argument; a Windows or Linux build of the game. Nothing had been
pushed from the close when this was written, so CI's result is not here.

*Not seen by a person:* the visible run of `move`, answered with a controller,
the keyboard and the mouse. The owner has not given leave for one.

*Not measured:*

- a real Applications folder with the game (only the probe went there, in Task
  1), and one copy replacing another there;
- a standard account, another macOS version, a translocated copy;
- the Updates page's lines and button, seen or pressed by a person: no hidden
  run can open the page, and the test press runs the button's action;
- an answer from any input device;
- the question in a window (there is one picture, from a hidden run), and its
  fit in the other text styles;
- whether anything appeared on the screen during the first probe run of Task 1
  (21:38 on 2026-12-26): the owner has been asked and has not answered;
- a move that ends in a mission, and a moved app that cannot be started.

What of this UPD-008 takes, with the known limits of Tasks 4 to 7, is listed
under that milestone in the plan.

*Minor findings of the tasks' reviews, left as they are:*

- The probe (Task 1). The window watch takes no sample after the last command.
  A privacy answer whose question is missing from the log is judged by fewer
  rules. `moved-start` would fail on a Dock record that flickers.
- The mark and the page (Tasks 2, 3). The page asks for the
  app's inode number each frame a build is available, also with no mark set.
  No test holds that a locked or ineligible copy is named before an unreadable
  disk.
- The placing (Task 4). `portUpdateSwapBundle` and the placing each look
  whether an app is there, and an app that vanishes in between turns a swap
  into a placing. A refused place whose undo is refused too, and a journal
  that cannot be written during a place, have no test.
- The folder rule (Task 5). A folder that cannot be made gives way to the next
  one, untested. An app's build is read twice when it is only started. A
  running app that was removed is
  known by its name's exact case only. A missing folder named through a link
  and `/./` is still taken, by its resolved path. `port_update.c` is 15 lines
  under the length limit.
- The Mac's part (Task 6). How `GE_UPDATE_TEST_APPS` is split, and the refusal
  when the system names no home, have no test. The rule for the home folder is
  written twice.
- The question (Task 7). Its half second is short (the final review, below).
  "Not now" is written without the update lock and rewrites the whole state,
  so another copy's last check or outcome could be lost.
- The end-to-end tool (Task 8). That the legal screen was not held rests on a
  log line that is missing, with no standing proof that the taps arrive. The
  killed move and the third start skip the checks of a clean end, the Dock's
  among them. Following a restarted game has no unit test. A SIGTERM during
  the detach leaves the image attached, which the next run reports. Where
  `hdiutil create` mounts anything while it builds the image was not looked
  into.

*Kept, ignored by Git:* `build/mac/update-test` and the probe's two notarized
builds in `build/mac/update-probe`, until the owner answers on the visible
run; the picture of the question, for the owner (removed since, with the
question it showed); and the ordinary trees `updater`, `release`, `video`,
`headless` and `deps`. `build/mac/update-e2e` and the closing checks' folders
are removed. `update_probe.py clean --check` exits 0: no probe is in either
Applications folder.

Validation of the close itself: `python3 scripts/port/fork_inventory.py`.

**UPD-007's final review (2026-12-27).** A review of the whole milestone found
nothing critical. It corrected this record and led to a few small fixes; what
it leaves is in the plan, under "What UPD-007 leaves for it".

*Corrected in Task 7's text above:* which presses answer the question, and
that one meant to skip the check can answer it for good; and what a mission
does to a move from the page.

*Known limits it added,* none of them changed in the code:

- *"Start your other copy first." can outlast its reason* (narrowed by
  UPD-008, below: the journal must name another app that exists and is
  unconfirmed). As UPD-007 left it, the page showed it
  while a newer build is known and the last run recorded in the shared
  `state.txt` ended as blocked. The other copy's confirmation does not change
  that record, so the blocked copy keeps the line until some copy's next run.
  If the blocked run had found a build newer than the moved one, the moved
  copy itself shows the line beside its own Install button, for up to 12
  hours, when its next check is due.
- *A moved app that is rolled back with no older app to put back* ended without
  a word to the player (UPD-008 gave it a note of its own and a message box,
  below). As UPD-007 left it, its third start logs `rolled back build <N>: it never
  reached the legal screen; restarting`, `restarting into the installed build`
  and `cannot restart <path>; open Iron Sights again`, then exits with status
  1. Nothing is restarted, and the app is gone from its folder. That is the
  design, and `move-rollback` asserts those lines, but a player sees the game
  vanish.
- *A home folder that is itself a link* gave no destination in a
  `~/Applications` that does not exist yet: the folder it would be made in had
  to be a real one (`findFolder` in
  [`port_update_move.c`](../port/src/port_update_move.c)). An `~/Applications`
  that exists was accepted through a link. UPD-008 made the missing one a
  destination too, with rule tests (below).

*Fixed.* The home that the system names is copied out of `getpwuid`'s own
storage at once, since a test build holds it across a call that may ask again
([`port_macos_update.c`](../port/src/port_macos_update.c)). On this macOS a
second look-up left the first result alone, so no test can show the
difference, and none was added. Comments in `port_update_run.h`: what the
run's phase reads before and after a run, and which file has the "X MB"
formatter. Two comments of the update probe. The test of an app's name in
another letter case now prints a note where the disk minds case and it cannot
run; this Mac's disk does not, so the note was not seen printed.

*Looked at, and right as it is.* `portStartupAttribution` sets the text scale
to 1.0 after the updater's lines in every updater build. Every caller of
`portTextScale` under `src/` and `port/` sets 1.0 again before it returns, so
no other scale can be in force there; a comment says so.

Validation, on the Mac: `test_update.sh` and `test_macos_host.sh`, PASS
(64-bit); the probe's three test files (38, 65 and 12 tests);
`macos_harnesses.sh`, 70 passed, 2 skipped by name, 0 failed; and
`build/mac/update-test` rebuilt. Then, on that commit: all fourteen end-to-end
cases on the rebuilt tree, hidden, 326 of 326 checks in 319 s; and in the
aarch64 container (GCC 13) the 64-bit gate over `build/lp64/gate` and
`build/lp64/gate-video`, 412 and 518 files compiled, 0 failed, with
`narrowing --check`, `unprototyped --check` and the pointer types check all
exit 0, `test_update.sh` there and in the x86_64 container at both widths
(where the new note printed: `this disk minds case: an app whose name has
another case is not tested`), and the sanitized `test_buffers.sh`. Neither
Linux gate tree compiles `port_macos_update.c`; `test_macos_host.sh` and the
Mac test tree do. Not run: the MinGW x64 gate tree, which this Mac's
containers cannot build, and a Windows or Linux game build.

A re-review of these corrections found two sentences above inexact, and they
were corrected after it: that a key bound to Aim does not answer, and that
only an Automatic launch asks.

**UPD-007 in a window, and the question to be redrawn (2026-12-27).** The
first runs a person watched, the owner at the Mac, with the test build in
its work folder.

- *The tool.* `scripts/port/update_e2e_macos.py` has `--by-hand` (with
  `--visible`: the test build's answers, presses and taps are left out, the
  game reads the keyboard, the mouse and a controller, and a line says what
  the person is to do in each launch) and `--frames N` (each launch's
  length; 900 as before). The first two runs by hand failed through the
  tool alone: every run sets `GE_NOINPUT=1`, and the switch did not yet
  leave it out, so the owner's Enter went unread. Unit tests: 57 and 19.
  After the change, hidden: `move` and `press-install`, 37 of 37.
- *The update in place* (`--case automatic --visible`, twice, 14 of 14
  each). The owner saw one window open and stay: no restart was seen.
- *The question* (`--case move --visible --by-hand --frames 2400`). In 40
  seconds of looking at the legal screen the owner did not see the four
  lines; shown the hidden run's picture: "Yes, it blends in". They sit in
  the legal text's own colour between two of its lines.
- *The move after a yes by the keyboard* (the same command): Enter was taken
  17 seconds after the question; the build was placed, started and
  confirmed; 17 of 18. The eighteenth is the frame limit: the owner closed
  the game. What the window and the Dock did then was not noticed.
- *Decided by the owner; built the same day* (the next paragraphs). The
  question becomes the game's own dialog over the dimmed legal screen, with
  three answers: Move and Update, Later, Don't Ask Again. Later was lit first
  (Move and Update since the owner's next decision, at the end of this
  entry) and is Esc's and B's answer; it keeps nothing, and only Don't Ask Again
  writes `move_declined`. This settles the final review's gate on a press made
  for the skip prompt. The design is in [the
  plan](../scripts/port/self_update_plan.md), under "The question as a
  dialog", with what was left to its builder; one thing the owner was shown is
  corrected there (a click gives the lit answer wherever the pointer is, as in
  the game's dialog, and does not have to be on one).
- *Not run.* An answer by the mouse or a controller; "not now" by any device;
  the page's lines and button. They waited for the dialog, built since, whose
  answers replace these.

**The move question as the game's dialog, Tasks 1 and 2 (2026-12-27).**
*Removed the same day (owner's decision 13): the dialog, its door into
`front.c` and its answers are gone; see "The move without a question" at the
end of this file. This paragraph and the three after it are the record of
what was built and why it went.*
([Its task plan](../scripts/port/self_update_upd_007_dialog.md); the
owner's decisions 10 and 11 in [the plan](../scripts/port/self_update_plan.md).)
Behind `GE_MAC_UPDATER` as the rest: no release has it.

- *What a held launch now shows.* The legal screen dimmed by black at 50 %
  and, over it, a sheet with a thin gold border holding three centred lines
  ("Build N is out. This copy cannot / update itself where it is. / Move it
  to Applications and update?") and three answers: **Move and Update**,
  **Later**, **Don't Ask Again**. Later was lit first as these tasks built
  it; Move and Update is since the same day (below). The four small lines
  in the legal screen's gap, their 0.7 scale and the code that named keys
  for them are removed (`portUpdateOfferLine`, `controlFor`, `boundTo`,
  `portUpdateOfferAcceptKeys`, `portUpdateOfferAnswer`, the button macros,
  and their tests); the gap holds the check's progress lines alone again.
- *The answers.* Move and Update is the yes that was built. Later closes
  the dialog, fetches nothing and writes nothing; a later launch whose
  check is due (12 hours, as every launch's check) and finds a build asks
  again. Don't Ask Again writes `move_declined=1`, as "not now" did. A
  cancel is Later, and so is any result that is not a chosen answer
  (`portUpdateOfferResult`). The log's notes are `the player answered
  yes`, `... later` and `... don't ask again`. No answer is taken in the
  first 30 frames: the dialog is not ticked then.
- *Inputs, as the folder menus' dialog reads them.* Keyboard, on the shipped
  layout: A and D step the lit answer, one step a press (they are C left and C
  right), and, with W and S, move the pointer; the arrow keys did nothing
  here as these tasks built it, and step the answers since the same day
  (below);
  Enter or E gives the lit answer; Esc, Q or `[` says Later. While the pointer
  is over an answer it lights that answer whenever it moves, so a step by A or
  D is lost there; it starts under the sheet, clear of them. An N64-style
  controller in player 1's place takes A, D, W and S away. Mouse: the pointer
  over an answer lights it, a click gives the lit answer wherever the pointer
  is, a right click says Later. Controller: the left stick moves the pointer,
  the right stick (the C buttons) steps the answers, A, the trigger or Start
  gives the lit one, B says Later; on a Pro or Standard layout the D-pad does
  not step them, as in the folder menus. The browser build has no updater, so
  touch has nothing to answer. Read in the code and driven by scripted button
  presses in hidden runs; no device has answered the dialog yet.
- *The shared hook, for later upstream merges.* `src/game/front.c`'s dialog
  (`portDlg`, fork code inside that file) learned a title of several lines,
  each centred, a sheet wide enough that no two answers touch
  (`portDlgMeasure`), and a door for a screen outside the folder menus:
  `portFrontDlgOpen`, `portFrontDlgTick`, `portFrontDlgDraw`,
  `portFrontDlgClose` and `portFrontDlgIsOpen`
  (`port/include/port_front_dialog.h`). The door's dialog alone has the
  near-opaque sheet (`PORT_DLG_DOOR_SHEET`, black at 94 %; the menus' 70 %
  showed the legal text through the question) and the border, puts the pointer
  20 units under the sheet when it opens and back when it closes, and is not
  seen by `portDlgIsOpen`, so that no folder menu takes it for its own. For a
  one-line title, in the default text style and for the answers the menus pass
  today, every place in the folder menus' dialogs comes out as before (the
  builder's reduction, checked by the task's reviewer; no picture of one was
  compared). The wider sheet applies to them too: in a text style where an
  answer is over 54 units wide their sheet would grow. The other styles are
  not measured; the widest answer in the default one is Cancel, 43. The legal
  screen draws it last (`portUpdateOfferDraw` from `portStartupAttribution`),
  only while the question is up; that a legal screen shown again later draws
  none is from reading.
- *Its cost.* While it is up: seven filled rectangles (the dim layer, the
  sheet, four of the border, the lit answer) through the menus' own fill,
  14 triangles, or 18 in a wide window, where the dim layer is drawn as
  three; and its text, about 130 characters at a textured rectangle each
  against about 110 of the old lines, and the pointer. At FORK-111's 155 ns a
  triangle the rectangles come to 2 to 3 microseconds a frame and the text to
  about 40, against about 34 before. Its draw calls were not counted. Nothing
  during play, no new pass, no GL query. Not timed: a fixed number of
  triangles through an existing path (AGENTS.md, render performance). No
  setting turns the dialog alone off: it goes with an answer, Updates on
  Notify or Off never shows it at a launch (`--update-now` asks in any
  mode), and the updater itself is off in every release.
- *Ran, hidden, on one Mac,* while it was built. `test_update.sh` PASS
  (64-bit); `update_e2e_macos.py --case move`, 19 of 19, with a picture of the
  dialog looked at (kept locally, never committed); `--case automatic`, 15 of
  15, with no dialog or pointer in its pictures; scripted presses: A alone
  gave later, left then A yes, right then A don't ask again, right then B
  later, and A held for the first 45 input polls nothing, in a run whose log
  says the question was asked (whether A was still down when it came was not
  looked at); `macos_harnesses.sh`, 70 passed, 2 skipped by name. The dialog's
  two sounds were recorded at the legal screen (`GE_AUDIO_CAPTURE`): the
  step's is clear; the closing one comes just before the intro's music and is
  less cleanly separated from it.
- *A trace of the legal text.* At 94 % "PRESIDENT" and "Suitable only" can
  still be found, very faint, in the picture. The owner judges the sheet.
- *Not yet.* No person has seen the dialog in a window, and no mouse or
  controller has moved its pointer. The other text styles' widths are not
  measured. Known and left: after an answer by the mouse, the pointer goes
  back to the mouse's place at its next motion; a harness that leaves the
  legal screen for a folder menu while the question is up can leave the
  pointer where the door put it, or, if the question comes while a folder menu
  has a dialog open, close that dialog and leave the menu's own flags set.

**The move question as the game's dialog, Task 3: the end-to-end cases
(2026-12-27).** *Removed the same day (owner's decision 13); see "The move without a question"
at the end of this file. The record of what was built:*
`scripts/port/update_e2e_macos_move.py` and its checks know
the three answers, and the test switch `GE_UPDATE_TEST_ANSWER` takes `yes`,
`later` or `never`; `no` gives no answer any more.

- *The `declined` case is four launches.* Later: asked once and answered
  later, nothing fetched or placed, the state written by the check alone
  and without `move_declined=1`. Made due, Don't Ask Again: asked again,
  nothing fetched, `move_declined=1`. Made due, with a slow server, B
  tapped while the check runs and a yes standing by: build 200 found and
  nothing asked. Made due, the page's press: the button still moves.
- *`--by-hand`* names the answer to choose in each launch.
- *A question whose dialog was closed elsewhere is dropped.* If a folder
  menu closes the door's dialog while the question is still up, the held
  frame drops the question and notes `the question's dialog was closed
  elsewhere; dropped`. Only a harness that leaves the legal screen gets
  there. No committed test covers it: a temporary line that closed the
  dialog showed it once, and was removed.
- *Ran, hidden, on one Mac.* All fourteen cases, 341 of 341 checks in 338 s;
  the tool's unit tests, 57 and 19; `test_update.sh` PASS;
  `macos_harnesses.sh`, 70 passed, 2 skipped by name.
- *Not pinned.* "Later writes nothing" is checked as no `move_declined=1`,
  no move named, nothing fetched and nothing placed; another key of the
  state changed by mistake would pass.

**The move question as the game's dialog, closed (2026-12-27).** *Removed the same day (owner's decision 13); see "The move without a question"
at the end of this file. The record of what was built:*
On `main` as
3d0a2998 (the task plan), a504ef0d (the rules), 13c623da and 73cfca5e (the
dialog; its sheet and pointer), 8148d6e7 (this inventory), 29b247bc (the
end-to-end cases) and d382c882 (the record as built). The final review found
nothing critical and asked for no change of code; this paragraph and the
corrections beside it are what it asked for.

*The 64-bit gate and its neighbours, at d382c882.* In the aarch64 container
(GCC 13): 412 files (headless) and 518 (video) compiled, 0 failed; 0
narrowings; 3 unprototyped calls, all allowed; 122 pointer-only types as
pinned; the sanitized `test_buffers.sh`, 29 tests. `test_update.sh` passed
there at 64 bits and in the x86 container at 32 and 64. On the Mac:
`lp64_casts.py check` (24 casts, all allowed), `lp64_overlays.py check
--no-defects` (1,670 sites, all reviewed), `test_macos_host.sh`, the
settings, PERF marker, inventory and standards checks, and the Python tests
of the updater's tools.

*The closing checks, at d382c882, on one Mac, every game hidden.*

| Check | Result | Time |
|---|---|---:|
| `build/mac/update-test` rebuilt (`GE_MAC_UPDATER`, `GE_UPDATE_TEST` on) | built | 5 s |
| `update_e2e_macos.py`, all fourteen cases | 341 of 341 checks | 332 s |
| `build/mac/release` rebuilt, the default tree, with no updater | built | 4 s |
| `build/mac/video` and `build/mac/headless` rebuilt, no updater | built | 1 and 2 s |
| `package_macos.py` on `build/mac/update-test` | refused, as it must be | under 1 s |
| `package_macos.py` on the default tree | packaged | 9 s |
| `package_macos.py check` on that image, with the ROM | OK, 6 checks | 283 s |
| `macos_platform.py check`, video, with the ROM | OK, 16 checks | 104 s |
| `macos_platform.py check`, headless, no ROM | OK, 7 checks | 2 s |
| `macos_harnesses.sh` | 70 passed, 2 skipped by name, 0 failed | 79 s |
| `test_update.sh` | PASS (64-bit) | 7 s |

The builds are incremental; `front.c` and `port_startup.c` were compiled in
each of the three default trees, the first build of this change recorded on a
Mac without the updater. The default game holds no `portUpdate` symbol.
The fourteen cases had also passed 341 of 341 in 338 s before the commits were
rebased; the rebase changed nothing under `src/` or `port/`, nor the tool or
its tests.

*Not run.*

- The changed `front.c` was not compiled for Windows (MinGW, 32-bit or x64),
  tvOS, the browser or a 32-bit Linux game on this Mac. CI's jobs are the
  check, and their result for this push had not been read when this was
  written.
- The MinGW x64 gate tree, which this Mac's containers cannot build. The
  `__APPLE__` branches are not in the container gate; the Mac trees above
  compile them.
- The late-load audit, the browser run and a benchmark: the dialog loads
  nothing, draws nothing during play and adds no pass or shader.
- `test_sentry_macos.py`, the crash cases the close of UPD-007 ran: not
  repeated for this change.

*Not seen, and not pinned by a test.*

- No person has seen the dialog in a window, and no keyboard, mouse or
  controller has answered it. The answers by scripted button presses came
  from a scratch script that was not kept, on intermediate commits. On the
  dialog's first commit: left then A, right then A, right then B, A held. On
  its second: A alone, left then A. None after Task 3's change to the held
  frame.
- No committed test presses a button on the dialog. `GE_UPDATE_TEST_ANSWER`
  answers before the dialog reads its input, so the end-to-end cases do not
  cover a pick becoming an answer, Later being the lit one, B saying Later or
  the settle time in the game. `test_update.sh` pins each rule alone.
- From reading alone: the pointer's return to its place when the dialog
  closes; that a legal screen shown again draws no dialog (the pictures of
  `automatic` show a launch that never asked); the folder menus' unchanged
  dialogs; and the keys in the inputs above, the arrow keys and the lost step
  among them.
- The dialog's width in the other text styles.

*For the owner to know.* Later asks again only at a launch whose check is due,
12 hours after the last: a player who says Later and starts the game again the
same evening is not asked. The sheet at 94 % leaves a very faint trace of the
legal text. The closing sound comes just before the intro's music.

Kept, ignored by Git: `build/mac/update-test`, for the owner's sitting
(rebuilt since, without the dialog), and `build/mac/update-probe`. The
dialog's picture was deleted when the dialog went. What was left is in the
plan, under "What the move without a question leaves for it", which replaced
the dialog's own list.

**The move question: Move and Update lit first, and the arrow keys
(2026-12-27).** *Removed the same day with the dialog (decision 13).* The owner, before any run of the dialog in a window: "Let's
allow the arrow keys to work and make the Move and Update option the default
selected option" (decision 12 in [the
plan](../scripts/port/self_update_plan.md)). Behind `GE_MAC_UPDATER` as the
rest: no release has it.

- *The lit answer.* Move and Update is lit when the dialog opens
  (`PORT_UPDATE_OFFER_LIT` 0; it was Later). The answers, their order and
  what each does are unchanged: Esc, a right click or a controller's B
  still says Later whichever is lit, Later keeps nothing, and only Don't
  Ask Again is kept. What changes for a player: after the first half
  second, in which no answer counts, Enter, a left click or a controller's
  A given without choosing starts the move, where it said Later before.
  The owner was told so before deciding.
- *The arrow keys.* A new press of Left or Right steps the lit answer one
  place, stopping at the ends, once a press, with the dialog's click. Up
  and Down are not read: the answers are one row. In this question alone:
  its own file reads the two keys (`stepByArrows` in
  `port/src/port_update_offer_ui.c`, the edge rule
  `portUpdateOfferArrowStep` in `port/src/port_update_offer.c`) and steps
  the dialog through one more function of the door, `portFrontDlgStep`
  (`port/include/port_front_dialog.h`, eleven lines in `src/game/front.c`;
  `portDlgTick` is untouched). The folder menus' dialogs do not hear the
  arrow keys, as before; that is a choice made while building, the owner's
  to change.
- *Its guards.* The keys are followed from the question's first frame and
  step only once the half second is over, so a key held from before steps
  nothing. An arrow the player has bound to a control the dialog already
  hears (C left or right, the D-pad, confirm, cancel and the like) is left
  to that control, so one press never steps twice or steps and confirms.
  Nothing is read in a run that takes no input (`GE_NOINPUT`), and nothing
  steps while the console is open.
- *Inputs now.* Keyboard: Left and Right, or A and D, step the answers;
  Enter or E gives the lit one; Esc, Q or `[` says Later. Mouse and
  controller as before. Touch: the browser build has no updater.
- *Ran, hidden, on one Mac.* `test_update.sh` PASS, with tests for the lit
  answer, the edge rule and the bound-key lookup; all fourteen end-to-end
  cases, 341 of 341 in 333 s; the release, headless and video trees build
  with the changed `front.c` and no compiler warning; `macos_harnesses.sh`,
  70 passed, 2 skipped by name. Scripted button presses on the dialog, from
  a scratch script that is not kept: A alone gave yes; B later; C right
  then A later; C right twice then A don't ask again; A held from the first
  poll through the half second no answer, and a new A after it yes.
- *Not run.* No run has pressed an arrow key: a hidden run takes no key,
  so the rule's tests and reading are the evidence until the owner's
  sitting. A tap that goes down and up between two frames is missed.
- *Known and left.* An arrow the player has bound both to C left or right
  and to the stick does nothing here while an N64-style controller is in
  player 1's place, as A and D do nothing then. The list of controls the
  dialog hears is written out in `dialogHears`; a control renamed in the
  bind tables (`sBindInfo`, `sPortActs`) would drop out of that guard
  without a failing test.

**The dialog's one run in a window, and the owner's change of mind
(2026-12-27).** After decision 12 was built, the owner answered the dialog
once in a window, by the keyboard, in the `move` case run by hand: the
question was asked, "the player answered yes" came 8 seconds later, build
200 was placed, started and confirmed, 18 of 18 checks. What the owner saw
of the arrow keys, the box and the restart was asked and not answered: the
owner decided instead that the game should not ask at all (decisions 13 and
14 in [the plan](../scripts/port/self_update_plan.md)). The game is to move
itself to Applications, on Automatic and when an update is waiting, and to
say so once in a timed pop-up at the moved game's first start, with where to
turn updates off; the copy left behind stays as built. That is designed
under "The move without a question" and not built: at this commit the game
still asks with the dialog, and no release has the updater. The other
visible runs of the dialog (the mouse, a controller, Later, Don't Ask Again,
the page's button) were not made and will not be, since the dialog goes.


**The move without a question, Task 1: it moves, and the dialog is gone
(2026-12-27).** Owner's decisions 13 and 14, approved the same day
([task plan](../scripts/port/self_update_upd_007_auto_move.md)). A Mac copy
on Automatic that cannot replace itself no longer asks. Where a launch's
held check finds a newer build and one of the two Applications folders can
take the game, `portUpdateOfferCollected`
(`../port/src/port_update_offer_ui.c`) notes `moving to <app> without
asking` and starts the held move a yes used to start, in the same call, so
no frame passes with the legal screen released. The rules are
`portUpdateOfferHolds(launch, rule, hasDest)` and
`portUpdateOfferMoves(held, result, rule, hasDest)`
(`../port/src/port_update_offer.c`); nothing reads a refusal any more.
Notify never moves by itself and keeps the page's **Move and Update**; Off
does nothing; `--update-now` makes the launch a forced install in any mode
and so moves in any mode, which needed no change. What a move does (the
build fetched, the signature check, the two folders, the start, the
journal, the rollback, the copy left behind) is unchanged. A press that
skips the legal screen before the move's install begins skips the move for
that launch, as it skips an Automatic update; the next due check moves.

Removed: the question's dialog and its door into the folder menus' dialog
(`portFrontDlgOpen`, `Tick`, `Draw`, `Close`, `IsOpen`, `Step`,
`port/include/port_front_dialog.h`), the dim layer, the multi-line title
and wider sheet, the arrow keys' stepping, the three answers and their
rules (`enum PortUpdateAnswer`, `portUpdateOfferAsks`, `AnswerText`,
`Question`, `Result`, `Takes`, `ArrowStep`, `KeyIn`, `Keeps`,
`TestAnswer`), the screen side that held the question
(`portUpdateOfferUp`, `Drop`, `FrameHeld`, `Draw`), the state key
`move_declined` (a line of it in an old state file is ignored and not
written back), the test switch `GE_UPDATE_TEST_ANSWER`, and the notes
"asked to move to" and "the player answered ...". `../src/game/front.c` is
byte for byte what it was before the dialog (its diff against `3d0a2998`
is empty), so the Exit Game and Reset All Settings dialogs are as they
were, and the upstream 1.1.0 merge has nothing of this to put back.
`../port/src/port_startup.c` draws only the check's progress lines in the
legal screen's gap.

The end-to-end tool gives no answer in any case. The `declined` case is
replaced by `notify-move`: on Notify a check that finds build 200 moves
nothing, fetches nothing and does not hold the legal screen, and the
page's press then moves the app as `move` does. Each case that moves by
itself checks that `moving to` is said once. Checked at the code's commit:
`test_update.sh` PASS; the tool's unit tests; the test tree and the
default release and headless trees build with no new warning; all fourteen
cases hidden, 315 of 315 checks (341 before: the answers' checks went);
`macos_harnesses.sh` 70 passed, 2 skipped by name, 0 failed; the aarch64
container gate over `gate` and `gate-video` and `test_update.sh` at 32 and
64 bits, all exit 0. A task review found nothing above Minor.

Not done at this commit: the pop-up that tells the player of the move
(Task 2), so a moved game says so only on the Updates page ("Runs from
... now."). `--update-now` moving in any mode was run once by a scratch
script on Notify and on Off and otherwise only read; no kept case checks
it. In those two runs the moved app, which the tool makes believe it is
still build 100, ran its own forced check before its first start was
confirmed and left "build 200 is not confirmed yet" as the state's
outcome; the app was confirmed and `moved_to` was right. By reading, a
release's moved build would end "up to date" there. It is older than this
change and is on UPD-008's list. No person has seen a move without a
question in a window, and no release has the updater.

**The move without a question, Task 2 and its close: the pop-up
(2026-12-27).** At the moved game's first start a pop-up at the top right
tells the player once: heading `MOVED TO APPLICATIONS`, body "Iron Sights
now runs from Applications so it can update itself. The old copy can be
deleted. To turn updates off: Iron Sights > System > Updates". It says
"your Applications folder" for `~/Applications`, and leaves the old copy's
sentence out when the copy the move came from is under `/Volumes/` (a
disk image's cannot be deleted). The rules are plain functions in
`../port/src/port_update_notice.c` (`portUpdateNoticeOwed`, `Alpha`,
`OldDeletable`, `Body`, `Heading`), the screen side is
`../port/src/port_update_notice_ui.c`, and the hook is one call in
`../src/boss.c`'s overlay block under `GE_UPDATER`, before the
achievements pop-ups' hook.

It is owed when the state's `moved_to` is the app now running and is not
`move_told`, a new state key that holds the place the player was told of;
no pending mark is written. It is asked for once a launch, at the first
frame in the front end after the legal screen has confirmed this start,
with no update run in progress and the menu fonts loaded; the note is
`told the player of the move to <app>`. The state's outcome is never
read. It stays 12 seconds of the game's own time at any frame rate (as
first built, 720 drawn frames: the correction below), takes no input and
holds nothing; in a mission it neither draws nor counts. A rolled-back move now clears `moved_to` and `moved_from`
(`portUpdateFinishRollBack`, and the re-read in `bundleMayInstall`,
`../port/src/port_update.c`): before, an older game put back in
Applications by a rollback would have been told it had moved and that the
old copy, perhaps the newer one, could be deleted (the task review's one
Important finding). The page of such an app shows "Up to date" again.

Its look, which no person has judged in a window: a dark opaque panel
with a green accent strip, heading at 0.8 and body at 0.75 of the HUD's
label size, 312 units wide, from 120 to 432 across and 24 to 75 down in
the 440 by 330 menu view. That is larger than the achievements pop-ups
(0.6, 210 wide), whose size came out small there, and opaque where theirs
is see-through, because the legal screen's top line showed behind the
heading; the panel covers the right part of that line, and a two-pixel
row of its letter tips shows above the panel's edge. An achievements
pop-up starts under it: the updater's reports its lower edge with
`portHudReserveTopWide` (`../port/src/port_mission_clock.c`), which
`portRaToastRender` already takes each frame; the achievements code is
unchanged, and the two were never seen together, only read. Cost, not
timed (no route can draw it: it needs a moved app's first start): two
filled rectangles and four lines of text while it is up, at most about
358 triangles by FORK-136's count of a textured rectangle a character,
about 55 us a frame at FORK-111's 155 ns; none otherwise, one test a
frame. Its draw calls were not counted. No setting turns it off alone; it
is shown once, and with Updates on Off nothing moves, so it is never shown
(but for a launch with `--update-now`, which moves in any mode). It asks for no input, so there is nothing for the keyboard,
mouse, gamepad or touch to answer.

*Its time, corrected after the final review (2026-12-27).* It counted 720
drawn frames, which is 12 seconds only at 60 frames a second. The legal
screen, the logos and the intro are held there (and the gun barrel at 30),
but the file-select screen runs at the frame rate, 120 by default, where the
same count passes in 6 seconds. The count is now in sixtieths of a second:
each drawn frame adds the game tick's own length, `g_GlobalTimerDelta`,
through the new rule `portUpdateNoticeAdvance`: a half at 120 frames a
second, one at 60, two at 30, and at most 8 after a stall. So it lasts 720
sixtieths, 12 seconds, and fades in over 20 and out over 40 at any rate; it
still counts only while it is drawn in the front end. Its place, size,
colours and words are unchanged, and so is its cost in triangles. Tests: 120
steps of a half and 60 of a whole are at the same point, it ends at 720 at
either rate, and a tick of no length does not move it. Checked on the
tree that became `d5956f8a`, before it was committed (the test tree's stamp
reads the commit before, "modified"), hidden, on the same Mac: `test_update.sh` PASS (64-bit); the test
tree and the default release and headless trees built with no compiler
warning; the end-to-end tool's unit tests; `update_e2e_macos.py`, fourteen
cases, 340 of 340 checks in 311 s; a new picture of the pop-up, looked at;
`macos_harnesses.sh` 70 passed, 2 skipped by name, 0 failed; the cast, overlay and Bright Builds
checks. The tool plays at 60 ticks a second (`GE_TICKHZ=60`), so no run has
shown the pop-up at 120: that rests on the rule's tests and on reading. The
container gate and the 32-bit tests were not run again for it.

Task 2 and its close were checked at `2139a2b9`, which was then rebased over
two documentation commits (FORK-148) to `365bb66c` with no source file
changed; hidden, development-signed, on one Mac:
`test_update.sh` PASS, with the notice's rules and four tests of the
rollback's keys; `update_e2e_macos.py`, fourteen cases, 340 of 340 checks
in 310 s (`move` now starts the moved app a further time and checks it is
told once, the image's app never; `move-rollback` checks no failed start
tells and the state names no move afterwards; `notify-move` checks the
app the page's press moved tells once); a hidden picture of the pop-up,
looked at; the test tree and the default release, video and headless
trees built with no compiler warning; `package_macos.py` refused the test
tree and packed and checked a default tree (6 checks);
`macos_platform.py check` (16 and 7); `macos_harnesses.sh` 70 passed, 2
skipped by name, 0 failed; the aarch64 container gate (412 and 520 files,
0 failed) and `test_update.sh` at 32 and 64 bits; the inventory, What's
New, PERF marker, cast, overlay, placement and Bright Builds checks.

Not run or seen: a move without a question, or the pop-up, in a window;
the pop-up in the other text styles, in a 320-unit menu view, with an
achievements pop-up, or at 120 frames a second; a real Applications folder;
the MinGW x64 gate tree (CI's). The Windows and Linux builds compile the
notice's files and its hook, where no state names a move: no game was built
or run there for this, and CI's result for the push had not been read when
this was written. Not made for the pop-up, by AGENTS.md's rules: a benchmark,
since it is a fixed handful of triangles through the HUD's existing path and
no route draws it; a late-load audit, since it adds no asset, texture,
shader, pass or GL object, and its one file access is the updater's small
`state.txt`, read and written once in the front end at the frame it is asked
for, never in play; a browser run, since the browser build has no updater.
Known and left, each on UPD-008's list in
[the plan](../scripts/port/self_update_plan.md): a translocated copy from
a disk image is told the old copy can be deleted; a moved game whose
first start ends before the pop-up and whose next launch updates in place
is never told; a run in another copy at the same moment can lose
`move_told`, so the player is told twice; a second move over a moved app,
rolled back, loses the page's "Runs from ... now." line; no end-to-end
case rolls a move back over an older app; an app already in Applications
that is only started is told it was moved; a copy on an external disk is
told nothing of the old copy; a later move to a place already told of is not
told; and nothing the player reads beforehand says yet that Automatic moves
the app. Kept, ignored by Git, for the owner's sitting:
`build/mac/update-test`. The pop-up's picture
(`build/mac/update-test-notice.bmp` and `.png`, made from the ROM and never
committed) was kept for that sitting too and removed after it, on
2026-12-27: the owner saw the pop-up itself in a window.

**CI on the move without a question (2026-12-27).** Every job of the
release run on `c3a1e716`, which holds all of the above, passed: Windows
and Windows x64, Linux and Linux x86_64, the macOS arm64 tests, the gate,
link and harness tests, the Sentry jobs and the publish; the browser build
and the standards checks passed too. It is the first run to finish its
macOS job with this day's updater code in it; the day's earlier runs were
cancelled by newer pushes. It compiles the notice's files on Windows and
Linux and runs no game with the Mac's updater, which is off in every
release.

**The move without a question in a window (2026-12-27).** The owner at the
Mac, the test build (`GE_UPDATE_TEST`, development-signed, its folders
from `GE_UPDATE_TEST_APPS`, so the pop-up names the test folder, "first").
Two runs of `update_e2e_macos.py --visible`:

- `--case move --frames 1500`, watched, input ignored: 27 of 27 checks in
  62 s (the two Dock checks are skipped in a shown run). The game moved
  without asking, restarted from its new place and told once. The owner's
  answers: the pop-up, "Yes, saw and read it"; its look (top right over
  the legal screen's top line, the opaque panel, its size), "Good as it
  is"; the restart and the moved game's next start, "Smooth; none in
  window 2" (one window, one Dock icon, nothing from macOS, no pop-up the
  second time).
- `--case notify-move --by-hand --frames 4800`, the owner driving: 24 of
  36 checks. The case expects nothing pressed in its first window and the
  page's button in its second; the owner pressed **Move and Update** in
  the first, and all twelve failed checks follow from that order, none
  from the game. By the log: on Notify the check found build 200 and
  moved nothing by itself; the page's press moved the app, started it,
  confirmed it and told once; the button pressed again in the moved game
  installed build 200 in place, with no second pop-up (the test build is
  made to believe it is still build 100, so its page offers the update
  again, as no release's would); in the second window the press found
  build 200 already at the place and started it, with no pop-up. The
  owner's answers: the page's lines and button, "Clear"; after the press,
  "Yes, restart and pop-up"; the moved game's page said where it runs
  from, "Yes, it said so"; the input used, the mouse.

So the pop-up's place, size, panel, words and time stand as built, by the
owner's word. Not seen by a person: the page by the keyboard or a
controller; the pop-up at 120 frames a second (the tool plays at 60), in
the other text styles or with an achievements pop-up; any of it with a
release build in a real Applications folder, which is UPD-008's.

**UPD-008's two gates, measured with the probe from a translocated copy
(2026-12-27).** The owner chose how the gates are measured: the notarized
probe now, from a disk image marked as a download, and the game itself as
the first task of UPD-008's task plan, since no release has the Mac's
updater and a game built here refuses to update itself. Nothing was sent to
Apple. The owner allowed the probe into both real Applications folders.

The image was the probe tool's (`write_image` in
[`update_probe_installed.py`](../scripts/port/update_probe_installed.py):
version 1 and a link to `/Applications`, the image marked as a browser's
download, itself unsigned). The owner opened it in Finder and double-clicked
the probe in the image's window, without dragging it anywhere, twice. A
scratch script left the probe its commands: show in the Dock 4 s, check the
staged version 2 against its own designated requirement, place it in the
folder, become it by `execv`, show in the Dock 6 s.

| | Into `/Applications` | Into `~/Applications` |
|---|---|---|
| Gatekeeper | one question, answered Open | nothing asked (the second open) |
| The probe's own path | `/private/var/folders/.../T/AppTranslocation/<id>/d/Iron Sights Update Probe.app` | the same path, the same id |
| Signature check of version 2 | ok, 28 ms | ok, 33 ms |
| Place by rename | ok, 1 ms | ok, 0 ms |
| `execv` | ok; version 2 answered from the folder, same process | ok; the same |
| The app placed | `codesign` accepted; `spctl` accepted, notarized; no quarantine mark | the same |
| The system's log about the probe | launch queries, Dock queries and a disclosure request at each start, as in UPD-007's runs; no refusal | the same; and a second after the `execv`, another application's request about the placed app rejected as needing a prompt, as in UPD-007's run |
| Seen by the owner besides Gatekeeper | nothing | nothing |

What this settles, on this Mac (macOS 27.2.1, an administrator's account):

- macOS does run a download opened from its disk image translocated, from a
  path under the user's temporary folder that holds `/AppTranslocation/` and
  is the same at the next open while the image stays mounted.
- A translocated, notarized app may check a staged app's signature, place it
  in `/Applications` and in `~/Applications`, and become it, with no question
  and no refusal. The system's guard on app bundles registered its exception
  for the probe at each start and after the `execv`.
- After the `execv` the privacy system's entries name the translocated path
  as the responsible one, as they named the work folder's copy in UPD-007's
  measurement. Nothing was asked and nothing refused.
- The path is not under `/Volumes/`, so the game's pop-up would say that the
  old copy can be deleted to a player whose old copy is on a disk image.
  UPD-008's task plan gives that a rule.

*Not measured by this:* the game's own code in a translocated copy (how it
finds its bundle, what it takes the copy for, its log); a permission that
the game asks for in the session after the `execv` (the probe asks for
none); an image that is signed and notarized, and one a browser really
downloaded; a download that is not a disk image; an older copy already in
the folder; a standard account; another macOS. The first two are what the
task plan's measurement with a notarized build of the game is for.

Afterwards the probe was removed from both folders, its image ejected and
removed, and `update_probe.py clean --check` exits 0; versions 1 and 2 are
kept under `build/mac/update-probe`. No game file changed.

**UPD-008 planned (2026-12-27), and approved the same day for Tasks 1 to 6.**
[Its task plan](../scripts/port/self_update_upd_008.md) has eight tasks: the
game measured from a translocated copy (a notarized test build opened from a
download-marked image, with the owner's word for two sends to Apple); the
two long files split; only the app that was placed confirms and is started;
what the page and the pop-up say; the cases still missing; the packagers,
the platform check and the cycle tool's Mac leg; the switch itself, in
`macos_build.py`'s release line, with what players read and the
`WHATS_NEW.md` line; and the real cycle with the owner's list. The seventh
waits for the owner's own word, since its push makes the first Mac release
that updates itself, and the release after it reaches players' Macs within
twelve hours. The plan lists what of the earlier milestones' leavings is in
no task, with the reason for each. Writing the plan changed no game file.

**UPD-008 Tasks 1 to 6 built (2026-12-27); the updater is still off in
every release.** The owner approved
[the task plan](../scripts/port/self_update_upd_008.md) for Tasks 1 to 6 on
2026-12-27; Task 7, which turns the updater on, waits for a second word,
and Task 8 follows it. `macos_build.py`'s release line is unchanged and the
Mac's packager still refuses a tree or a game with the updater, so no
player's game changes. What the six tasks left:

- *Only the app an install placed spends it.* A process takes its own app's
  inode number once, when it begins (`bundle_id` in `struct PortUpdateEnv`,
  set in `portUpdateAppEnv`,
  [`port_update_startup.c`](../port/src/port_update_startup.c)). A start is
  counted, an install confirmed and a rollback made only when that number is
  the journal's `new_id` as well as the path being the journal's
  (`isThePlacedApp` in
  [`port_update_bundle_recover.c`](../port/src/port_update_bundle_recover.c)).
  The path alone had let a second process of the old build, begun before
  the swap and reaching its legal screen after it, confirm the install and
  so take the new build's three starts away. `portUpdatePlacedHere` keeps
  its meaning, this copy's path, for `portUpdateBundleReady` and for the
  restart after an undone install. A number that cannot be read counts,
  confirms and rolls back nothing, so it cannot roll a good build back. An
  app put by hand at the path of an unconfirmed install is left alone, and
  the journal and the kept app stay until the next install sweeps them. A
  restore from a backup that renumbers the app leaves its install
  unconfirmed in the same way; the cost is disk space.
- *A moved app is started only if it is still the one placed.* The move
  keeps the number of what it placed or found (`placed_id` in
  `struct PortUpdateMove`), read for a found app before its signature check
  and build read, so an app swapped in during the check is not taken for
  the checked one. `startMoved`
  ([`port_update_ui.c`](../port/src/port_update_ui.c)) starts the app only
  while the number at the path is that one, and otherwise notes
  `<app> is no longer the app placed there; not started`. The number names
  the bundle's folder, not its contents, and the signature is not checked
  again at a start that waited for a mission: somebody who can write an app
  in `/Applications` that the game found there could change it in that
  time, which they could do to any app there.
- *A lost state write is noted* on a Mac:
  `could not write the update state: <reason>` (`finish` in
  [`port_update.c`](../port/src/port_update.c)); the note goes to the same
  disk, so a full one may lose it too. Windows and Linux stay silent there,
  as since UPD-003: their log path is not safe from the worker thread. The
  note's callback moved from `struct PortUpdateMove` to
  `struct PortUpdateEnv`.
- *A rollback that leaves no app says so.* When a moved app with no older
  app fails its three starts it is removed, the log has
  `rolled back build <N>: it never reached the legal screen` and then
  `the app in <folder> did not start and was removed; open your other copy`,
  with no word of a restart that cannot happen, the second line goes to
  `portShowErrorBox`, and the game exits with status 1
  (`PortUpdateRecovery` and its GONE result; `portUpdateStartup`). What the
  rollback itself said is noted first, so a record that could not be
  written keeps its reason in the log. With an older
  app at the destination the older app comes back and the state names no
  move, as before. **The box has not been seen on a screen**: every run
  sets `GE_FRAMES` or `GE_NOMSGBOX`, under which it returns at once. It is
  safe at boot by reading (`portMacStopWithoutRoot` shows the same kind of
  box earlier in `main`), and its text is the log's line; the owner looks
  at it, and settles its wording, in the sitting
  (`update_e2e_macos.py --case move-rollback --visible --by-hand`, which
  alone lets that start show it). As built in these tasks the box was asked
  for after the removal and never showed; the sitting found it, and it now
  comes first, in a player's words ("The box of a rollback that leaves no
  app", below).
- *What the page and the pop-up say.* `portUpdateNoticeOldDeletable`
  ([`port_update_notice.c`](../port/src/port_update_notice.c)) is 0 for a
  `moved_from` that holds `/AppTranslocation/`, as for one under
  `/Volumes/`: the pop-up tells nobody to delete a copy that macOS ran
  from a place of its own. "Start your other copy first." shows only while
  the journal names an app other than this one, that app exists and its
  install is unconfirmed (`portUpdateOfferOtherFirst`, read with the
  updater's state in `readOtherCopy`,
  [`port_update_offer_ui.c`](../port/src/port_update_offer_ui.c), never each
  frame); it had outlasted the other copy's confirmation, and the moved copy
  could show it. It can still outlast a confirmation made while this copy
  stays open, until its next check or start. A page move that a mission's
  load overtook now leaves `Not moved: a mission began.` and
  `Try again after the mission.` on the status line until the next check or
  press; the press is still not kept.
- *Help text.* On a Mac, and not on Apple TV, the help lines of Updates
  (`mode`) and of the page's button (`@updates_action`) in
  [`port_option_help.c`](../port/src/port_option_help.c) say that a copy
  which cannot update where it is moves to Applications first (138 and 129
  characters; the table's longest line has 146; neither has been seen on a
  screen or the watch). Windows and Linux keep their text byte for byte.
  `tools/midas_ini_help.txt`, one file for every platform, has a sentence
  beginning "On a Mac," under `[updates]`; it ships before the updater is
  on, and describes a move no Mac release makes until then.
- *A missing folder in a home that is a link* is a destination now, which
  reverses a rule UPD-007 wrote: step 2 of the rule above had refused a
  missing folder whose parent was a link. `findFolder`
  ([`port_update_move.c`](../port/src/port_update_move.c)) resolves the
  parent and judges what the link names; that it is a folder that can be
  written and searched, on the data's disk, is asked as before, and a link
  to nothing, to a file or to a locked folder is passed over. The fault was
  there and not in `port_macos_update.c`, where the task plan had put it.
  Rule tests only; no run has a linked home.
- *Files.* [`port_update.c`](../port/src/port_update.c) keeps checking and
  downloading (362 lines); unpacking and installing moved, bodies
  unchanged, to [`port_update_install.c`](../port/src/port_update_install.c)
  (259), with `portUpdateSay`, `portUpdateInstallPackage` and
  `portUpdateInstallBundle` shared through `port_update_files.h`.
  `scripts/port/test_update_place.c` gave its refusals to
  `test_update_place_refuse.c`.
- *Rule tests* (`test_update.sh`): a refused place whose undo is refused
  too, in each of its four outcomes at the next start, and a journal that
  cannot be written part-way, made by a limit on the file size this process
  may write (`test_update_place_undo.c`; with a working undo such a place is
  undone at once and no journal is left); what a missed ten-second deadline
  leaves, and the next start counted and confirmed, for a swap and for a
  move (`test_update_deadline.c`; the wait loop itself is in a file the
  harness cannot compile); a first folder that cannot be written and a
  second that is missing; the linked home; an app swapped in during its own
  check. `MAC_SWAPS` in `update_fixture.py`, the count of installs made
  ready for them, went from 700 to 850.
- *End-to-end cases.* `update_e2e_macos.py` has seven more, in
  `update_e2e_macos_more.py` with checks in
  `update_e2e_macos_more_checks.py`: `move-again` (the old copy opened
  again after a confirmed move starts the placed app, places nothing and
  shows no second pop-up), `blocked` (another copy's unconfirmed install
  holds this one back, with the page's line, which goes when that copy has
  confirmed), `move-mission` in three parts (a mission's load before the
  place drops the move and the page says so; during the place the load
  waits and the app starts in place of the mission; an app found already
  there starts after the mission), `move-no-start` (a moved app that cannot
  be started: this copy goes on and the page offers the move again),
  `update-now` (on Notify and on Off it moves, and the moved app's own
  forced check leaves `moved_to` right), `move-rollback-older`, and
  `move-deadline`, which holds the worker for twenty seconds so that the
  game's own ten-second deadline runs out: the mission loads, the install
  finishes late, and in its third part the game itself starts the placed
  app once the mission has ended, counted as start 1 and confirmed. A test
  build can note what the Updates page shows (`GE_UPDATE_TEST_PAGE`,
  written when the lines change, from the page's own functions); an
  ordinary build has none of that code. That the lines are drawn is not
  tested.
- *The packagers refuse a test build by its bytes.* All three refuse a game
  whose program holds the text `GE_UPDATE_TEST_DOWNLOADS`, whatever its
  CMake cache says (`holds_update_test_switch` in
  [`package_linux.py`](../scripts/port/package_linux.py)); on the Mac the
  check is in `refuse_updater_tree` (`refuse_update_test_tree` since Task
  7), which `main()` alone calls, so the
  end-to-end tool still bundles its test builds. A file compiled into a
  release must never hold that text, or every release is refused.
  `has_updater` in `macos_platform_cases.py` is true for a packaged app
  whose game holds the packager's `UPDATER_MARK`, so the platform check
  will not fail a release on its `ge: update:` line.
- *The cycle tool has a Mac leg*, `macos-arm64-app`
  ([`update_cycle_macos.py`](../scripts/port/update_cycle_macos.py)), **never
  run against a release**: none has the updater yet. It takes release N's
  app from the `.tar.gz`, lays it out under the tool's work folder, checks
  it with `codesign --verify --deep --strict`, and runs it on this Mac with
  an absolute `GE_DATA_ROOT`, its own `HOME` and no test switch, judging by
  `Data/Updates/log.txt`. It refuses, before anything is downloaded, removed
  or written, a work folder in `/Applications`, in the real home's
  `~/Applications` or inside an app, links resolved; it refuses an app that
  is quarantined, translocated, not writable or on another disk than its
  data; and it refuses a case that has been run before, since a first run's
  `no_swap` mark would make a later one move into the real `/Applications`.
  All chosen cases are checked before any is started. If the game is ever
  seen `moving to` a folder the tool stops it, removes nothing there and
  tells the owner which path to check. It ends only processes whose program
  lies in its own case folder. It does not watch the bundle's Saved
  Application State in the real home.
- *The measuring tool*, for the two gates:
  [`update_translocated_macos.py`](../scripts/port/update_translocated_macos.py)
  (`prepare`, `start`, `read`, `clean`) with its reader
  `update_translocated_macos_read.py`. It makes a download-marked disk image
  of a test build of the game beside a local feed, starts the image's app
  as Finder would, and reads the game's log and the system's account. It
  shares the probe tool's reading of the system log
  (`update_probe_installed.py`) and has a marker file of its own. Nothing is
  sent to Apple's notary or timestamp server without its switch; at `start`
  macOS itself may ask Apple about the app, as it does for any download.

*Validation of Tasks 1 to 6 (2026-12-27, one Mac, hidden runs).* Each task
was built by one agent and reviewed by another, with a second look at each
round of fixes (the measuring tool, the end-to-end cases and the cycle
tool each needed one), and the whole change was then reviewed once more
before the push, with one round of small fixes. On the last commit:

| Check | Result |
| --- | --- |
| `update_e2e_macos.py`, all 21 cases | 622 of 622 checks in 731 s (the fourteen older cases alone had 340) |
| `test_update.sh` | PASS at 64 bits on the Mac and in `midas-lp64-arm64`, at 32 and 64 bits in `midas-lp64-i686-video` |
| `lp64_diagnostics.py gate`, `narrowing --check`, `unprototyped --check` in `midas-lp64-arm64` | 412 and 521 files compiled, 0 failed; 0 narrowings; 3 unprototyped calls, all allowed |
| `lp64_pointer_types.py check`, `lp64_casts.py check`, `lp64_overlays.py check --no-defects` | as pinned |
| `macos_harnesses.sh` | 70 passed, 2 skipped by name, 0 failed |
| The tools' unit tests (`test_update_e2e_macos*.py`, `test_update_translocated_macos*.py`, `test_update_cycle*.py`, `test_package_updater.py`, `test_package_macos*.py`, `test_macos_platform_cases.py`, `test_update_probe_installed.py`, `test_ci_dependencies.py`) | all pass; in a Linux container one Mac-only case of `test_update_cycle_macos.py` is skipped |

*Not run or not seen* when Tasks 1 to 6 were pushed (the first three were
then met at the sitting, below): the game itself from a translocated copy
and what macOS asks after its `execv`; the error box of a rollback that
leaves no app; the Mac's two help lines on a screen. Still open, each for
a later task: the page's lines and the help lines on the watch; the wait
cursor while a mission waits for a move; the page by
keyboard and controller; a standard account, another macOS, a home that
is really a link; the cycle tool's Mac leg against a release (Task 8); the
signature check's time at boot; a late-load audit with the updater on,
which is in no task. The MinGW x64 gate tree and the Windows compile of
the shared updater files are CI's, on the push. From the whole-change
review, not settled: `portUpdateBundleReady`'s test of an unconfirmed
install at the path is by path alone
([`port_update_bundle_swap.c`](../port/src/port_update_bundle_swap.c)), so
an old process that outlived a late swap might install a still newer build
over the unconfirmed one; that needs two releases within one session of
the game and was not followed further.

**UPD-008's two gates, measured with the game (2026-12-27); both pass.**
Task 1's sitting, with the owner at the Mac (one Mac, macOS 27.2.1, an
administrator's account, a controller connected). The test tree
(`GE_MAC_UPDATER` and `GE_UPDATE_TEST`, never shipped) was rebuilt at the
pushed commit, and `update_translocated_macos.py prepare --notarize` made
build 100 and build 200 from it, signed with the release's kind of
identity and Apple's timestamp. Two sends to Apple's notary, both
accepted, by the owner's leave for exactly these: build 200's app
(stapled) and the disk image holding build 100 (signed and stapled, as a
release's image is). The image was marked as a browser's download, the
owner opened it in Finder and dragged nothing, and the tool started the
image's app with `open` and served build 200 to it from 127.0.0.1. The
move's folder was a test folder under the build directory
(`GE_UPDATE_TEST_APPS`); nothing was written to an Applications folder.

*A finding first: a signed image's app is not translocated.* In the first
run the game ran from `/Volumes/<the image>/Iron Sights.app`, not from a
translocated copy, though the image carried the download mark and
Gatekeeper asked its question: macOS does not translocate an app on a
signed disk image, and every release's image is signed. So a player who
opens the game where the release's image shows it runs it from a
read-only volume, which is the case the first run measured, and the
translocated copy is the rarer one (an app that reached the disk in an
unsigned container and was never moved by Finder). The plan's guess that a
translocated download is "likely the move's commonest player" is wrong for
the image. To measure the translocated case all the same, a second image
was made from the same notarized build 100 without a signature (a scratch
step calling the tool's own `send_and_image` with no identity; nothing
more was sent to Apple) and marked as a download; from it macOS ran the
game translocated.

| Row | From the signed image (a release's case) | From the unsigned image |
| --- | --- | --- |
| The game's own path | `/Volumes/Iron Sights Translocated Test/Iron Sights.app`: not translocated | `/private/var/folders/.../T/AppTranslocation/<id>/d/Iron Sights.app` |
| What it takes the copy for | `this copy cannot replace itself: its folder cannot be written`, then `moving to <app> without asking` | the same two lines |
| The move | `signature check: 20 ms`, placed build 200 in the test folder, `starting`, `start 1 of build 200 after its install`, `build 200 reached the legal screen`, all within two seconds | the same, `signature check: 22 ms` |
| The pop-up | seen by the owner, once; `told the player of the move to <app>` in the log | the same |
| `moved_from` in `state.txt` | the app on the volume | the translocated path |
| macOS, seen by the owner | Gatekeeper's one question, then nothing, also after the restart | the same |
| The window and the Dock at the restart | the window went and came back, one icon | the same |
| A key and a controller button in the moved game | both answered | both answered |
| The system's log about the game | the same process number before and after the `execv`, its program first the old copy's, then the placed app's; requests for which the old copy is named as responsible go on after it and are answered as before. Services named: listening for input (28 requests, each allowed), screen capture (1, a query by the Window Server, allowed), and a system daemon's query whether the game is a developer tool (3, answered no, as for any app that is none). No refusal that reached the game, and no permission question | the same: 27, 2 and 3 |
| The image's copy opened again, its check made due (`start --again --due`) | `build 200 is already at <app>`, `starting <app>`; the owner saw the game open with no pop-up and nothing asked | the same |
| The signature check at later starts | 32 to 34 ms | 12 to 16 ms |

So both gates hold on this Mac: the start by `execv` costs the moved
app's first session nothing a person can see, with the old copy still
named as responsible in the system's log, and a translocated copy is
recognized as one that cannot replace itself, is not resolved to its
original, and moves, starts and confirms as any other. *Limits:* one Mac,
one macOS, an administrator's account; a test build, whose check goes to
127.0.0.1 and whose move goes to a test folder, so the real Applications
folders were written by the probe only (above); the old copy was opened
again with its check made due, since a real one waits twelve hours; a
permission the game does not ask for at its start (the microphone, files
in a protected folder) was not met.

*Also seen at the sitting.* The Mac's two help lines on the Updates page
(138 and 129 characters) were read whole by the owner, on the Options
page in a window; the watch was not looked at.

**The box of a rollback that leaves no app: it never showed, and now comes
before the removal (2026-12-27, UPD-008).** At the sitting the owner ran
`update_e2e_macos.py --case move-rollback --visible --by-hand` and saw no
box. The game had removed its own app and then asked for the box, and
AppKit, building the alert, stopped the process on an assertion that the
main bundle has a path (a SIGABRT; the tool's check `it ended with status
1` failed, rightly). Tasks 3 and 5 had tested the words and the order of
the log's lines, and a hidden run shows no box, so nothing had met it.

- *The order.* `env->removing`, set on the Mac only, is called just before
  an app is removed with nothing to put in its place: at the third start,
  and when the placed app finishes a rollback that was interrupted
  ([`port_update_bundle_recover.c`](../port/src/port_update_bundle_recover.c)).
  It is called under the update lock and before the journal's
  `rolling-back` line, only when this process runs from the app's path,
  the app there is the placed one and its folder can be written; a game
  ended while the box is up asks again at its next start. The removal
  follows the answer, then the log's two lines as before
  (`rolled back build <N>: it never reached the legal screen`,
  `the app in <folder> did not start and was removed; open your other copy`)
  and exit status 1. An app the player deletes while the box is up counts
  as removed.
- *The box*
  ([`port_update_removed_ui.c`](../port/src/port_update_removed_ui.c), new;
  `port/src/video.c` is not changed): title `Iron Sights`, one button, and
  the owner's words (2026-12-27): "The update could not start, so Iron
  Sights was removed from Applications. Open your other copy of the game
  to keep playing." The folder is named by the last part of its path, so
  both Applications folders read `Applications`, where the pop-up says
  "your Applications folder" for the one in the home
  (`portUpdateNoticeRemoved` in
  [`port_update_notice.c`](../port/src/port_update_notice.c)). A run with
  `GE_FRAMES` or `GE_NOMSGBOX` shows nothing and does not wait; a box SDL
  cannot show is noted as `the message box could not be shown: <reason>`.
  The log keeps its own line.
- *The tool.* A by-hand third start that ends in under two seconds fails
  (`it ran for 2 s or more: in less, no box can have been shown and
  answered`), the box's expected text is printed before it, and its status
  and time after it.
- *Validation.* Rule tests red, then green
  ([`test_update_place_told.c`](../scripts/port/test_update_place_told.c),
  new, and the text's test in `test_update_notice.c`); `test_update.sh`
  PASS; `move-rollback` and `move-rollback-older` hidden, 95 of 95;
  `macos_harnesses.sh` 70 passed, 2 skipped by name, 0 failed; reviewed by
  a second agent, approved. The owner then ran the by-hand case again: the
  box came, was read and clicked ("Good as it is"), 52 of 52 checks, the
  third start ending with status 1 after 34.7 s. On the last commit:
  all 21 end-to-end cases hidden, 622 of 622 checks in 728 s; the 64-bit
  gate in `midas-lp64-arm64` (412 and 522 files, 0 failed, 0 narrowings,
  3 unprototyped calls, all allowed) and its type, cast and overlay
  checks; the tools' unit tests. The Linux gate trees do not compile the
  one changed line under `__APPLE__`; the Mac tree does. CI on
  `e88994ac`, which holds the fix: every job of the release run and the
  browser run passed, the Windows and Linux compiles of the new file
  among them.
- *Known limits.* The check before the box covers the folder only: if the
  app itself cannot be moved, or the journal cannot be written, the player
  has read "was removed", the log says `cannot roll back build <N>: ...`,
  the game goes on, and the next start shows the box again. The by-hand
  check would pass a run in which SDL failed to show the box and the start
  still lasted two seconds; a person's word is the proof. An app directly
  under `/` would read "removed from ." (no destination is there). The
  path where the journal cannot be written after the box has no test.

**UPD-008 Task 7: the Mac's updater is on in release builds (2026-12-28).**
On the owner's word of that day ("Do step 17, then stop: Task 7: turn the
Mac updater on in release builds (CI's packages), with its checks"), after
both gates had passed. The Mac build that CI packages now holds the
in-game updater, so the first release after this change is the first a Mac
can update from, and the release after that the first it updates to.

- *The switch.* `game_configure_args` in
  [`macos_build.py`](../scripts/port/macos_build.py) has
  `-DGE_MAC_UPDATER=ON` beside `-DGE_RETROACHIEVEMENTS=ON`; the option's
  default in `CMakeLists.txt` stays OFF, a `--define GE_MAC_UPDATER=OFF`
  still wins, and tvOS, which configures by its own lines and which CMake
  refuses the option on, never gets it. Every tree made with
  `macos_build.py` therefore has the Updates page, a local one too; only a
  clean CI build's app updates (`a local build never updates; this copy
  cannot update itself` from any other, as before). The development tree
  `build/mac/video` is configured without the option, so CI's 64-bit
  diagnostics there do not read `port_macos_update.c`; the release build
  compiles it under `-Wall -Wextra -Werror`.
- *The packager.* [`package_macos.py`](../scripts/port/package_macos.py)
  packs a tree with the updater. Its `refuse_updater_tree` is now
  `refuse_update_test_tree`: it still refuses an updater test build
  (`GE_UPDATE_TEST`) by the tree's cache and by the game's bytes, through
  `package_linux.refuse_update_test_game` (one read of the game, one
  body). No release tree gets `GE_UPDATE_TEST`.
- *The platform check's case (g)*
  ([`macos_platform_cases.py`](../scripts/port/macos_platform_cases.py)),
  "nothing downloads unasked", expected every app with the updater to log
  that it cannot update itself. A clean CI build's app can, and under
  `GE_FRAMES` logs no updater line, so `updates_itself` (the bundle's
  `build-info.json`: built by CI and not dirty) now tells the two apart:
  such an app must log none, any other owes its one line. Without this
  `package_macos.py check IMAGE --rom ROM` would have failed on every
  released image; CI does not run the case, which needs the ROM.
- *CI's own starts of an app that may update,* read in the code by the
  builder and again by the reviewer, not yet seen in a run before the
  push: the package checks always set `GE_FRAMES`, under which no launch
  checks, and stop with no ROM before the main loop; the crash cases
  (`test_sentry_macos.py`) have no `GE_FRAMES` but end in `main` before
  the ROM is loaded; a check, an install and a move run only from
  `portUpdateFrame` in the main loop; each case has its own `HOME`. No
  such start can reach GitHub, an Applications folder or the app under
  test.
- *What players read.* `scripts/port/macos/START-HERE.txt` has an Updates
  paragraph in place of "Not in this build: updates": the check at start,
  at most every twelve hours; what skips it on the legal screen; the
  rollback and its two endings, and that a build which does not open at
  all cannot roll itself back; the move to Applications without asking
  for a copy that cannot replace itself where it is, with examples; the
  pop-up; that the old copy stays (eject the disk image, or delete the
  copy if it was in a folder); Off and Notify. `README.md` and the release
  notes' Mac lines (`.github/workflows/windows-release.yml`) say the same
  in short, and that a Mac build without the Updates page is replaced by
  hand once. `WHATS_NEW.md` has the line the plan fixed.
- *Small things carried from earlier reviews:* `box_results` fails a run
  whose log says `the message box could not be shown`, and its first check
  is named for what it tests; `portUpdateNoticeRemoved` reads "removed
  from /." for an app directly under `/`; a rule test for a journal that
  cannot be written after the player was told
  ([`test_update_place_told.c`](../scripts/port/test_update_place_told.c)).
- *Validation* (one Mac, hidden runs, a release-line tree built locally
  and packaged ad hoc, nothing sent to Apple): the packaged game holds
  the updater's mark and not the test switch and logs
  `ge: update: a local build never updates; this copy cannot update itself`;
  `package_macos.py check IMAGE --rom ROM`, OK (6 checks: 20 of 20
  missions, 15 platform cases on a copy, 2 on the image), 4 min 43 s;
  `test_sentry_macos.py` on that image, OK (9 cases); the packager
  refuses `build/mac/update-test`, also with a cache that says OFF;
  `macos_platform.py check` OK for the video tree and the release tree
  with the ROM (16 checks each) and for the headless tree without (7);
  all 21 end-to-end cases, 622 of 622 in 732 s; `test_update.sh` at 64
  bits on the Mac and in `midas-lp64-arm64`, at 32 and 64 in
  `midas-lp64-i686-video`; `macos_harnesses.sh` 70 passed, 2 skipped by
  name, 0 failed. Reviewed by a second agent, with one round of fixes to
  the players' texts (the old copy "can be deleted" was untrue for a copy
  on the disk image).
- *Late loads* (AGENTS.md, "Load before play"):
  `late_load_audit.py --no-pack` over all 26 stages on the release tree
  and on one configured with `--define GE_MAC_UPDATER=OFF`, compared:
  the same late events by kind and name in 26 of 26 stages. A local build
  cannot update, so this covers the updater's code in the tree and its
  first frame, not a check, a download or a move, which happen on the
  legal screen or from the Updates page and never in a mission.
- *What follows, and how to stop it.* Every push to `main` publishes a
  release. The first release with this change is N; the next push by any
  session makes N+1, and Macs on N begin to update to it at their next
  start whose check is due, at most twelve hours apart. UPD-008's Task 8
  runs the real cycle at that release. To stop the Mac's updates
  meanwhile, remove `macos-arm64-build-info.json` from the latest release:
  every Mac's check then fails and installs nothing (from reading
  `port_update.c` when this was written; an end-to-end case has shown it
  since, "UPD-008 Task 8" below).
- *The push and its release (2026-12-28).* Before the push the 64-bit
  gate and the harnesses were repeated on the final sources in a scratch
  worktree: every command exit 0 (gate 412 files, gate-video 522, none
  failed; `macos_harnesses.sh` 70 passed, 2 skipped by name, 0 failed;
  `test_update.sh` in both containers), 207 s. Pushed as `44b9bb6b`. CI's
  release run needed five attempts of its macOS job, none of them for a
  fault of the change: the first failed in `test_rom_leak.py`'s
  `test_dmg_is_opened` after `hdiutil: attach failed - Resource
  temporarily unavailable` on the runner, and three re-runs (one by hand,
  two by `retry-unclaimed-jobs.yml`, which counts the one by hand among
  its three) were cancelled after 15 minutes with no runner; the fifth,
  by hand on what was still the newest run, passed every step. In that
  job the CI-stamped app with the updater was started for the first time:
  `package_macos: OK (5 checks)` and `test_sentry_macos: OK (9 cases)`,
  before and after signing, and Apple accepted both submissions. Every
  other job had passed at the first attempt; the browser run and Bright
  Builds passed. The release is `build-863.5-44b9bb6b9b71`, with
  `Iron-Sights-macos-arm64.dmg`, `Iron-Sights-macos-arm64-update.tar.gz`,
  `macos-arm64-build-info.json` (this commit, built by CI, not dirty) and
  `SHA256SUMS-macos-arm64.txt`. Checked on the Mac from the downloaded
  update archive, which was then removed: its sum matches; one top-level
  `Iron Sights.app`; `codesign --verify --deep --strict` exit 0 with a
  Developer ID authority, the hardened runtime and a stapled ticket;
  `spctl --assess` says accepted, `source=Notarized Developer ID`;
  `stapler validate` passes; the game's bytes hold the updater's mark
  once and `GE_UPDATE_TEST` nowhere; the bundle's `build-info.json` says
  built by CI and not dirty. The release notes carry the What's New line
  and the Mac's paragraph as written. The image itself was not downloaded
  or opened, and the app was not started.
- *Seen in passing, not changed:* in the failed first attempt the ROM leak
  scan answered `OK: no ROM in 1 files` for the disk image whose attach
  had failed, which is why the test failed where it did. A scan that
  cannot open an image passes it; the release's own scan would do the
  same on a runner in that state.
- *Not verified here:* a real update between two releases, the move from
  a real release into a real Applications folder, and the released app
  started by a person (Task 8); the players' texts were read by two
  agents, not by the owner.

**UPD-008 Task 8: a real update between two releases, the owner's looks,
the final review, and the close (2026-12-28).** On the owner's word of
that day ("Do step 18, then stop: Task 8: a real update between two
releases on your Mac, the final review, your list of looks"). Release N
is `build-863.5-44b9bb6b9b71` (build 1358), the first with the Mac's
updater; N+1 is `build-864.1-212a789f5e2b` (build 1359), made by pushing
the record of N, whose CI passed at the first attempt.

- *The cycle, hidden, with the two real releases and the real network*
  (`update_cycle.py prepare --from build-863.5-44b9bb6b9b71` and `run`
  for `macos-arm64-app`; the leg's first run against a release): 2 of 2
  cases, 25 of 25 checks. Automatic, 8 s: `looking for a build to install
  at launch`, `signature check: 19 ms`, `installed (installed:
  build-864.1-212a789f5e2b)`, `restarting into the installed build`,
  `start 1 of build 1359 after its install`, `build 1359 reached the
  legal screen; the previous build's files are removed`; the app did not
  move, its signature is valid, it is the new release's, and the ROM,
  save, packs, settings and the edited controller file are unchanged.
  Notify, 3 s: `checking for a newer build at launch`, `available (a
  newer build is available: 1359)`; nothing installed, no restart.
- *The owner's looks,* by the owner's own hand with release N's disk
  image downloaded in a browser, on one Mac (macOS 27.2.1, an
  administrator's account); each was read afterwards in the game's own
  `Data/Updates/log.txt` in the player's real folder, which the looks
  wrote and no tool touched.

  | Look | The owner's answer | The game's log |
  | --- | --- | --- |
  | 1. The app opened inside the image, Automatic, the first check ever | macOS: "One question, clicked Open"; the game: "Moved, restarted, pop-up"; the page: up to date, runs from the home's Applications folder | `left alone: /Applications/Iron Sights.app (status -67050)`, `moving to ~/Applications/Iron Sights.app without asking`, `installed (placed build 1359 at ...)`, `start 1 of build 1359 after its install`, `reached the legal screen`, `told the player of the move` |
  | 2. N dragged over the app in `/Applications` (Finder's Replace), opened there, the page by keyboard: Install Build 1359 | "Installed and restarted" | `looking for a build to install from the menu`, `signature check: 18 ms`, `installed (installed: build-864.1-212a789f5e2b)`, `restarting into the installed build`, `start 1 of build 1359`, `reached the legal screen` |
  | 3. Notify, both Applications copies moved to the Trash by the owner, the app opened inside the image, the page by controller: Move and Update | "Moved, restarted, pop-up" | `looking for a build to install from the menu`, `installed (placed build 1359 at /Applications/Iron Sights.app)`, `starting /Applications/Iron Sights.app`, `start 1 of build 1359`, `reached the legal screen`, `told the player of the move to /Applications/Iron Sights.app` |

  Between looks 1 and 2 the owner opened the image's copy once more and
  pressed the page's button: `installed (build 1359 is already at
  ~/Applications/Iron Sights.app)` and it started that one. Afterwards
  `/Applications/Iron Sights.app` is build 1359 and passes `codesign
  --verify --deep --strict`, the home's Applications folder holds none,
  and the owner set Updates back to Automatic.
- *What look 1 showed that no test folder had.* The app in the owner's
  `/Applications` was build 872 of 2026-12-07, signed ad hoc (a build
  from before MAC-006's Developer ID signing; releases are signed since
  `build-596.1`). The game's requirement check refused it (-67050, the
  code does not satisfy the requirement), so it was left alone, as the
  rule for an app of another signer says, and the new build went to the
  home's Applications folder, the fallback, which had never been written
  by the game itself before. A player in that state has two copies and
  the old one in `/Applications` never updates; the texts tell a player
  with a build that has no Updates page to replace it by hand, which is
  what look 2 then did. The replacement of an older app of the same
  signer in a real Applications folder was not seen: looks 2 and 3 found
  none there. The pop-up in the other two text styles was not looked at.
- *One update at launch in twelve hours.* The copies share the player's
  one data folder, so after look 1's check the later looks could not
  check at launch; they used the page's button, which always may. The
  update at launch in place is the cycle's Automatic case.
- *The final review* of the whole milestone (one agent on the most
  capable model, by reading; all of the game's diff, the tools it named,
  the record): no critical and no important finding; nothing outside
  `Data/Updates` is deleted, an app found is replaced only if it is of
  the same signer and older, no local, dirty, comparison or test build
  updates or can be packaged, and the shared files change nothing for
  Windows and Linux. Seven minor findings.
- *Fixed after it, in one wave with its own review:*
  - An unfinished place opened from its own path (the copy that placed
    it died between the rename and the journal's `installed` line, or a
    place and its undo were both refused) took its own app away without
    a word and logged a restart that could not happen. It now shows the
    same box as a rollback that leaves no app, before the removal, and
    ends as that does
    ([`port_update_bundle_recover.c`](../port/src/port_update_bundle_recover.c);
    seven rule tests in
    [`test_update_place_told.c`](../scripts/port/test_update_place_told.c)).
    When another copy starts first, it still undoes the place and tells
    no one, as before. The box on this path was not shown in a run: no
    case can stage it.
  - `update_cycle.py run` removes an earlier run's `cycle.json` first.
  - The way to stop the Mac's updates is tested: the end-to-end case
    `no-build-info` serves a release without
    `macos-arm64-build-info.json` to an Automatic and a Notify launch.
    Each asks for that one file and nothing else, logs `failed (Server
    error 404: .../latest/download/macos-arm64-build-info.json)`,
    installs and moves nothing, leaves the app byte for byte as it was
    and goes on to the legal screen. The failed check counts as a check
    (`last_check` is advanced), so such a Mac asks again only twelve
    hours later; by reading, a Mac whose check failed therefore finds a
    release whose file was put back only at its first launch twelve
    hours or more after that check. The case assumes GitHub answers 404
    for a missing file, and removing the file stops a check that starts
    after it is gone, not one that has already read it.
  - A packager test arranges the clean CI stamp its comment spoke of.
- *Left as they are, known limits:* the box can say that Iron Sights was
  removed and the game then open, when the removal is refused after the
  answer; on the unfinished place's path that box then comes at every
  start of that copy while the refusal lasts (before the wave it was a
  log line), and the copy plays but cannot update. The box's folder
  check writes and removes `.update-write-test` in the Applications
  folder where the destination rule asks `access()`. CI's unsigned Mac
  artifact (`macos-arm64-package-unsigned`, a clean CI build) is
  eligible since Task 7: at each due launch it downloads the release,
  refuses its signature and installs nothing, and does not remember the
  refusal; only someone who downloads a workflow artifact meets it. The
  Mac note's "install the game from the disk image again" does not say
  which image.
- *Validation of the wave:* all 22 end-to-end cases hidden, 674 of 674
  checks in 800 s; `test_update.sh` on the Mac and in both containers;
  `macos_harnesses.sh` 70 passed, 2 skipped by name, 0 failed; the
  tools' unit tests. The 64-bit gate was repeated on the wave's last
  commit before the push.
- *Not verified, and left so:* a standard (non-administrator) account,
  another macOS version, a second Mac; an older release of the same
  signer replaced in a real Applications folder; a rollback, or the
  removal box, with a real release; a real update of the Windows and
  Linux builds was not repeated here (UPD-004 has theirs).

Since upstream 1.1.0 (FORK-148, UPS-002 Task 9) the updater's files
call SDL3 (`SDL_AtomicInt` and its functions, a 64-bit `SDL_GetTicks`,
`SDL_OpenURL` returning true on success) and are built again (`GE_UPDATER=1`).
`update_e2e.py` puts whichever SDL library sits beside the game into its
package. A hidden run of the branch's local build logged `a local build never
updates`. `test_update.sh` passes; no update was made or offered in a run, and
`update_e2e.py` was not run. The text above describes the game before it.

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 1 to 3, 2026-12-28)
`port/src/port_update_removed_ui.c`, which `main` added after UPS-002 moved
the updater's files, calls SDL3 as they do: `<SDL3/SDL.h>`, and
`SDL_ShowSimpleMessageBox` returning true when the box was shown. The
32-bit Windows game builds with it with no warning; the dialog was not
opened in a run, and `test_update.sh` was not rerun.

Since upstream 1.1.0 (FORK-148, UPS-007, 2026-12-31) the
whole game is compiled with `GE_UPDATER` where the updater is built, no
longer a list of files. The list had missed `port/src/menu_sheet.c`, which
upstream split off `front.c`, so on that branch Iron Sights > System had no
Updates row in the Options folder from UPS-002 until this change. The watch's
page, the startup check and the install were on the list and were not
affected.

Since upstream 1.1.0 (FORK-148, UPS-011 Task 2, 2027-01-01) `update_e2e.py`
can update one game to another: `--to-exe EXE` makes build 200 that game, with
the SDL library beside it, and `--eeprom FILE` puts an old save in the
install. It then also checks that SDL3's library is in, that SDL2's is gone,
that `eeprom.bin` is byte for byte as it was, and that `midas.sav` holds its
first folder's missions. `--work` may be a relative folder; the game restarts
by the path it was started with, so a relative one had made the restart fail
in the harness. UPS-011's plan has the results of updating the published
SDL2 game to the merged one.

The release cycle from `build-924.1` to the first SDL3 release (2027-01-01):
the Mac's two cases pass, signature, data and restart included. The 16 Windows
and Linux cases failed with a 404, since that release was published at the
run's third attempt and their packages named the first one's tag; FORK-139 has
the cause and the mend. No install was changed by it.

The same cycle to the next release, `build-929.1`, passes on every Windows and
Linux download. Two of the first 16 cases met a 404 from GitHub in the first
minutes after publication and passed when repeated; the updater left the
install as it was and asks again at a later check.
