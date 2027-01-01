# FORK-030 — Native Sentry crash reporting and symbol uploads

**Status:** Implemented.

Adds Windows and Linux reporting, default ON, with a persistent Iron Sights > System toggle
and early section-aware `[diagnostics] crash_reporting=0` opt-out. OFF stops the
SDK and clears its dedicated queue; `GE_CRASH_REPORTING=0` suppresses a process.
Render/audit runs suppress reporting. The inherited Windows crash log remains;
its stack walker now receives a context copy before forwarding the original
exception to Sentry. Persistent watchdog stalls produce an explicit error.

The GCC x86 game optionally loads a matching, unmodified MSVC x86 Sentry DLL and
native crash helper. Missing reporter files leave gameplay available. GNU PE
build IDs make embedded DWARF matchable. Trusted main CI builds the pinned SDK,
records runtime hashes/license, uploads exact game/SDK symbols and source context
with a CI-only secret, and tests the packaged executable with a loopback crash
receiver before publishing. This is new fork behavior, not inherited upstream
telemetry. Existing main-build provenance and packaging remain the delivery path.

Linux uses a focused POSIX adapter with executable-relative optional SDK loading,
early section-aware INI parsing and descriptor-relative no-follow queue cleanup.
It shares the menu toggle and project, uses `linux-release` for CI builds, and
restores the prior local signal handlers on shutdown. AppImage queues follow its
writable root. FORK-031 records the Linux release build and package formats.

Symbol-upload tooling pins both supported Sentry CLI 3.8.2 asset SHA256 values
in `sentry_config.json` and downloads from the versioned release URLs directly.
Every cached/downloaded binary is checked before use; a valid cached binary
needs no network access. This removes the unauthenticated GitHub release-metadata
API lookup that hit a hosted-runner 403 rate limit and blocked Windows release
publication. Pins were verified against the upstream release asset digests;
missing or malformed pins and mismatched downloads fail closed.

Only structured events are enabled; no minidumps, ROMs, saves, screenshots or raw
logs are attached. Default native events contain module paths, a generated
installation ID and technical system/CPU state; see the payload disclosure.
Offline retry uses a dedicated queue with startup pruning of ten events, 5 MiB
and seven days. Opt-out deletes pending data without traversing reparse points.

LP64-007 Task 4 (2026-11-24, pushed to `main` in 0e47440 and fixed in c4af747
and b688f64) applies the Linux reporting to
the native x86_64 packages. The crash test, `test_sentry_linux.py`, now
requires at both architectures that the `enabled` case's event names the
`IronSights` image by the debug id of `symbols/IronSights.debug`'s GNU build
id (read with `readelf -n`; the first 16 bytes as a GUID with little-endian
first fields, Sentry's ELF rule) and that at least one crash frame's
instruction address lies inside that image (`image_addr` to `image_addr +
image_size`), so the uploaded debug file symbolicates the report; the debug
file is taken from the build folder beside the packages' `dist/`. Before, it
required only a non-empty debug id. `sentry_tools.py upload` needs no change
for x86_64: it runs the pinned `sentry-cli-Linux-x86_64` (the host tool at
both widths) `debug-files check` on the given file, then refuses without
`SENTRY_AUTH_TOKEN`, then uploads the file and the SDK symbols folder with
sources; nothing in it names a width. The CI job `linux-x86_64` (FORK-031)
uploads the x86_64 debug files the same way. Every Linux event carries the tag
`architecture` (`i686` or `x86_64`, LP64-007 Task 2, FORK-020).

macOS (FORK-093, MAC-005, [its plan](../scripts/port/macos_mac_005.md)):
`macos_build.py` builds the same pinned SDK, native backend, for the
macOS release tree (Task 1, 2026-12-07). Since Task 2 (2026-12-07) Linux
and macOS share one adapter, `reporting_posix.c` (until then
`reporting_linux.c`), built with `MIDAS_POSIX_CRASH` (until then
`MIDAS_LINUX_CRASH`). It differs by platform only in four functions:
where the game is, where its SDK is (`lib/libsentry.so` on Linux, the
bundle's `Frameworks/libsentry.dylib` or the tree's on macOS), where the
helper is (beside the game on both) and the default environment
(`macos-release`/`macos-local`). Linux compiles those functions too, so
its object changed with the refactor, though it behaves the same; a
path too long for its buffer now leaves reporting off. A macOS event
names the game's image by its `LC_UUID`, which is also the debug ID.
The bundle carries the helper and the SDK (Task 3). Since Task 4 the
game's dSYM keeps absolute source paths (only macros are mapped), `sentry_tools.py`
runs the pinned `sentry-cli-Darwin-universal` on a Mac, `sources` checks
offline that a debug file bundles the tree's sources, and
`macos-arm64-tests` uploads the three dSYMs with sources on a push to
`main`. Since Task 5, `test_sentry_macos.py` runs nine ROM-free crash
cases on every macOS CI run against a loopback receiver: Linux's eight,
less the AppImage and Steam Deck ones, plus `image`, from the attached
image. The game's helper, `sentry-crash`, runs as long as the game when
reporting is on, named bare with the game's pid. The check refuses to
run the game without the loopback DSN. On 2026-12-07 the owner ran CI's
package of a2c37a4 with `--test-crash-reporting` and saw its event in
Sentry (issue 7887720146), which closed MAC-005.

**Sources:** [Windows adapter](../port/crash/reporting_win.c),
[Linux and macOS adapter](../port/crash/reporting_posix.c),
[public API](../port/include/port_crash.h), [startup/logger](../port/src/main.c),
[menu table](../port/src/port_options.c), [menu row](../src/game/front.c),
[help](../port/src/port_option_help.c), [build integration](../scripts/port/sentry.cmake),
[pins/public DSN](../scripts/port/sentry_config.json),
[SDK/symbol tooling](../scripts/port/sentry_tools.py),
[workflow](../.github/workflows/windows-release.yml),
[packager](../scripts/port/package_windows.py),
[manual packager](../scripts/port/package_release.ps1),
[input metadata](../scripts/port/release_inputs.py),
[reporting guide](../scripts/port/crash_reporting.md).

**Validation:** Tooling/distribution tests, ADS, wardrobe, HUD, Windows compilation
and all nine packaged Windows reporting scenarios pass locally. These cover
access violations, early and live opt-out (including a read-only INI), missing-DLL
fallback, process suppression, healthy shutdown, explicit watchdog error delivery
and exactly-once retry after a connection failure. Watchdog reporting is bounded
so an unavailable SDK cannot prevent its existing forced exit. Standards report
zero findings. Cloud source-line verification uses the exact CI executable and
its debug ID, following the reporting guide; receipt logs remain local.
The CLI download refinement passes eight ROM-free tooling tests, including
offline cache reuse, direct repair of corrupt caches and rejected mismatched
downloads. Real Linux/Windows downloads match the pins and report version 3.8.2;
the native release workflow passes actionlint.
Both independent gallery passes retain all 72 views and 35 icons with zero
changed image cells after the CI ordering fix; nine gallery workflow tests pass.
LP64-007 Task 4, on the Mac (x86_64 under Rosetta 2, in
`midas-linux-release-x86_64`): the tightened test passed at once on fresh P1
and P2 packages (debug image `0x555555554000`, 4,136,960 bytes, debug id
`59a83871-ada9-a1cd-f3dc-6a074e1c87d5` from build id `7138a859...b4ef`; four
of the event's frames inside it), and a scratch copy that expected a build id
with its first byte changed failed on the debug-id assertion; the frame check
was seen failing on that event with the image moved to `0x10000`. The
`appimage` case cannot run on this Mac (Rosetta 2 refuses the AppImage's
`AI\x02` magic: `Exec format error`); FORK-089 has the run. Not run: the i686
crash test (no i686 packager here) and `sentry_tools.py upload` (no token on
the Mac; it has no dry mode, and `--help` only lists `--exe`, `--sdk`,
`--work`). On GitHub's runner (CI run 45543249690) the i686 `linux` job
passed the tightened test; the `linux-x86_64` job stopped before packaging
(FORK-031). In CI run 45550221862 on b688f64 the `linux-x86_64` job ran all ten
cases on GitHub's x86_64 runner, the real AppImage included, with the tightened
assertion, and passed; `linux` passed again.

**The opt-out's menu path (2026-12-07).** The toggle has been on the
Iron Sights > System page for some time, but five texts still sent players to
"Port Options > Crash Reporting": the release notes' crash reporting
sentence (`.github/workflows/windows-release.yml`), both Linux
`START-HERE` notes (`scripts/port/linux/START-HERE.txt`,
`START-HERE-x86_64.txt`), the legacy `scripts/port/package_release.ps1` and
the Windows console line at start-up (`port/crash/reporting_win.c`). They now
say Iron Sights > System > Crash Reporting, as the console line and the
Windows and macOS notes already did (they said Gameplay > Iron Sights
until the folder's page moved on 2026-12-23, FORK-044). The change is to strings only; no test checks them.

Since upstream 1.1.0 (FORK-148, UPS-003 Tasks 7 to 9, 2026-12-28)
`scripts/port/test_sentry_windows.py` copies `SDL3.dll` when the build has
one, and reads the crash report from `Data/Logs/crash-latest.txt`, where
upstream 1.1.0 keeps the newest of its dated crash logs, falling back to
`crash.log`. It passes on the worktree's 32-bit game with the x86 runtime
and on its x64 game with the x64 runtime. The fork's 28 changes to the
crash handler for Win64, parked in the put-back ledger since UPS-002, are
closed as not needed: upstream's own address types and unwind-table walk
serve the Windows x64 build, with the fork's thread label, access kind and
Sentry frame functions on top in `port/src/crash_handlers.c`. The text
above describes the game before it, and still names `crash.log`.
