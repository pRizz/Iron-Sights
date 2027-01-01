# FORK-020 — Embedded build identity and About links

**Status:** Implemented.

Frontend and watch Iron Sights > System pages offer **About / Build Info**.
The frontend now honors the action row's label instead of falling through to
the invalid-option `?` fallback; its helper explains build version, commit,
timestamp and source links through `port_option_help.c`.
The executable embeds UTC time, build number/date, full Git commit, branch,
dirty status and available source, Actions run and release/download URLs, with
matching packaged JSON. CI labeling requires an exact commit and clean tree.
Local/modified/no-Git builds do not invent an attested run. Controlled builds
can fix timestamps with MIDAS_BUILD_TIME_UTC or SOURCE_DATE_EPOCH.

The startup legal screen identifies **Iron Sights - a fork of Project
Midas**, retaining the inherited Nintendo/Rare, film and music credits. Its
footer shows build number/date, short commit, modified status when applicable,
and the baked build instant converted to the player's local time zone. Native
startup/About use a readable month/day/year and 12-hour clock with an explicit
UTC offset, including daylight saving at the build instant. Windows uses 64-bit
time conversion in the x86 player. Missing timestamps show `Unavailable`;
invalid or unconvertible timestamps retain their exact UTC source value.
A focused port helper owns the copy/layout through a small `front.c` hook.
The file select screen adds a subtle two-line stamp under the SELECT FILE art,
left-aligned with it: `Build <number-date> - <short commit>` and
`Built <local time>`, at half the menu text scale in translucent grey
(`0x9C9C9CB4`). This label omits the UTC offset (`portFormatBuildTimeCompact`)
so both lines stay clear of the Import/Export column on web and save-transfer
builds; a modified build appends ` - modified` to the shorter time line. It is
not interactive and has no setting; dialogs draw over it. A second
`front.c` hook in `constructor_menu05_fileselect` calls
`portFileSelectBuildStamp`, passing the art's lower-left corner.
A comparison build (`-DGE_COMPARE=ON`, LP64-006, never shipped) draws
`Build comparison - build` and `Unavailable` on both screens instead, so that
trees built at other times draw one picture (FORK-089, Task 8 cause D;
`scripts/port/test_startup_stamp.sh`).
A 64-bit build names its architecture (LP64-007 Task 2):
`portBuildArchitecture()` (`port/include/port_build_arch.h`) returns
`x86_64`, `i686`, `aarch64` or `wasm32` from the compiler's predefined
macros, else `unknown`. The Linux crash reports' `architecture` tag is that
string (an i686 build still sends `i686`); at 64 bits only, the
`ge: sys: build` log line ends ` arch NAME` and the legal-screen line reads
`Build N - COMMIT - 64-bit` (after ` (modified)` when the tree is dirty), while
a comparison build keeps its fixed stamp and the file select stamp is
unchanged. `build-info.json` gains `"architecture"` for every build, Windows
included: CMake picks the same name (`wasm32` for Emscripten, `i686` for any
32-bit native build, which is always x86 with `-m32`, else from
`CMAKE_SYSTEM_PROCESSOR`) and passes it to `build_info.py --architecture`
through `buildinfo.cmake`; the generated `port_buildinfo.h` is the same for
every architecture. The About dialog (`port/fast3d/about.cpp`, strict tier) shows
it, after `Builder:`, as `Platform: <platform> <architecture>` (MAC-003
Task 9, in every build). The 32-bit program does not change
(`compare_win32.py`; `scripts/port/test_build_arch.sh` checks the names at
every width).
Beside it, `portBuildPlatform()` (MAC-003 Task 9, FORK-093) returns
`Windows`, `Linux`, `macOS` or `Web`, else `unknown`, also from the
compiler's predefined macros only, so that every harness and tool can use
it. Emscripten's macro is tested first, since Emscripten defines
`__unix__` and its older releases `__linux__`. `test_build_arch.sh` now
also requires the host's own name, from `uname -s` rather than the macros
(macOS on a Mac, where `macos_harnesses.sh` and CI's macOS job run it,
Linux in the containers and on CI's Ubuntu; its case for a Windows shell,
MSYS2, has not been run anywhere).
The About dialog's `Platform:` line is its one caller; in the Windows
program `about.cpp`'s object differs from before only in `portAboutOpen`
and its strings (FORK-093 has the comparison).
A linked worktree built in the container, whose Git cannot open it, takes its
commit, branch, build number and dirty flag from the host's
`MIDAS_HOST_*` variables (`build_info.py`'s `host_identity`, set by
`worktree_build.py`, FORK-102); Git's own answer wins wherever it has one, and
such a build is never marked CI.
The browser's returning-player loading screen uses the same fork attribution
and formats the runtime manifest's build instant with the browser's locale and
time zone, including a zone label. Its semantic `time` element and tooltip retain
the exact ISO timestamp. Packaged JSON, generated headers and crash tags remain
UTC for reproducible provenance; display localization does not change the stamp.
Compact spacing on short browser viewports keeps this copy visible in phone
landscape; overflow remains scrollable at smaller sizes.

Windows uses native blue underlined hyperlinks and keyboard navigation; baked
HTTPS GitHub links open through SDL in the default browser. A manifest enables
common controls and UTF-8 paths without elevation. Text is escaped separately
from link markup, and the game window owns the dialog. Closing resets activation
input. Linux uses native buttons for the same links. About shows cache status.
Display metadata is informational; attestations verify downloaded bytes.

**Sources:** [stamp generator](../scripts/port/build_info.py),
[CMake wrapper](../scripts/port/buildinfo.cmake), [dialog](../port/fast3d/about.cpp),
[architecture name](../port/include/port_build_arch.h),
[architecture tests](../scripts/port/test_build_arch.sh),
[URL validation](../port/src/port_about.c), [modal tracking](../port/src/port_modal.c),
[watchdog](../port/src/main.c), [error dialogs](../port/src/video.c),
[manifest](../port/win/ProjectMidas.manifest),
[frontend](../src/game/front.c), [startup attribution](../port/src/port_startup.c),
[startup interface](../port/include/port_startup.h),
[local time formatter](../port/src/port_build_time.c),
[time interface](../port/include/port_build_time.h),
[native time tests](../scripts/port/test_build_time.sh),
[browser time formatter/tests](../web/src/build-time.ts),
[browser startup audit](../web/tools/startup-audit.mjs),
[browser loading screen](../web/src/startup-screen.tsx),
[loading styles](../web/src/startup.css), [watch](../port/src/port_watchpages.c).
**Validation:** Identity tests use actual temporary commits and cover modified/
untracked files, missing Git and fixed timestamps. Windows/Linux builds passed.
The Windows dialog was visually inspected with the correct full commit,
dirty/local label, timestamp, cache status and hyperlink controls. Desktop
automation initially failed during the browser click check; a screenshot-based
retry confirmed that Download releases opens the correct default-browser tab.
About and the inherited missing-ROM error window now suspend hang detection
while open, with counters reset before normal monitoring resumes. This fixes
the watchdog treating a healthy, long-lived native dialog as a stalled game.
A Windows audit kept About open beyond the 60-second startup grace (70 seconds)
and verified it remained responsive and resumed the normal game loop on close.
URL tests reject missing values, HTTP, lookalike domains and injected markup or
control characters. Corrected the existing malformed inventory heading to UTF-8.
The startup attribution refinement passes native Windows/optimized Wasm builds,
all five distribution/metadata tests in Linux, browser type checking and 144
unit tests. Real-ROM native and Edge startup captures were reviewed in wide/4:3;
the cached-ROM browser audit checks manifest timestamp equality and loading
content bounds at desktop, portrait-phone and landscape-phone sizes. Private
evidence is under `build/startup-attribution`; no ROM/captures are packaged.
Startup download/retry checks and eight gallery workflow tests pass. Both
independent gallery passes reproduce all 72 views and 35 icons unchanged;
gallery metadata tracks the updated sources.
The local-time refinement passes Linux and Windows formatter tests covering
standard/daylight offsets, date/year rollover, non-hour zones, invalid inputs,
bounded buffers and Windows dates after 2038. CI includes the native formatter
regression. Windows and optimized Wasm builds, browser locale/time-zone tests,
all 176 Bun tests, strict TypeScript and exact site allowlisting pass. Native
wide/4:3 startup captures and Edge desktop/portrait/landscape loading captures
show readable local times without clipping; the browser checks raw ISO metadata
and its UTC tooltip as well. The broader startup audit passed on retry after
one initial progress-label sampling gap during visible cartridge insertion.
Both independent gallery passes reproduce all 72 views and 35 icons unchanged.
Private evidence is under `build/build-time` and ignored `build_win` logs.
The file select stamp passes the Linux formatter test, now including the
compact label (converted offset dropped; raw fallback and `Unavailable` kept).
The Docker MinGW Windows build compiles it without warnings. Real-ROM captures
of a save-transfer build at 1920x1080, 1440x1080 and 1280x720 (`GE_MENU=select`,
ignored `build_win/filestamp-*`) show both lines under SELECT FILE, clear of
the Import/Export icons, with "modified" on the time line. An earlier one-line
"(modified)" variant at 0.55 scale overlapped the Export icon and was dropped.
The browser build's smaller SELECT FILE art was not captured.
Both independent gallery passes reproduced all 72 views and 38 icons with zero
changed image cells; only the gallery's source fingerprint changed.

Since upstream 1.1.0 (FORK-148, UPS-002 Task 9) `about.cpp` calls
SDL3: `SDL_OpenURL` and the message boxes return true on success, so each test
of their result is turned round. The About page was not opened in a run. The
text above describes the game before it.
