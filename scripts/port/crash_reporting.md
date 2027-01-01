# Native crash reporting

Windows and Linux player releases, and the unreleased macOS build, report crashes to
the `iron-sights` project in the Bright Builds Sentry organization. Reporting defaults to **ON**. Disable it in
**Iron Sights > System > Crash Reporting**, or edit the executable's `midas.ini` before
starting:

```ini
[diagnostics]
crash_reporting=0
```

The preference is read before the reporter initializes, independently of video
initialization. Switching OFF stops reporting and removes its pending queue.
`GE_CRASH_REPORTING=0` suppresses reporting for one process without changing the
saved preference. Audit runs with `GE_NOINISAVE`, `GE_NOINPUT` or `GE_HAND_GALLERY` are suppressed.
If the INI cannot be written, switching OFF still stops this process's uploads;
the console explains that the preference could not be saved for future runs.
Local Windows crash logs (`Data/Logs/crash-<date>_<time>.log`, the newest 30) and Linux stderr backtraces remain available with reporting OFF.

## Data sent

Reports contain the exception code, native stack addresses, registers, loaded
module names and paths, operating system/architecture, build commit/environment,
a generated installation identifier, and game stage/menu/frame numbers. A
Windows report of a freeze has the stacks of the main and render threads and the
seconds since launch in place of an exception. Full
module paths can contain an account name. Sentry receives the connection's
IP address; normal Sentry project data-scrubbing and retention settings apply.

The integration uses the SDK's **native stacktrace-only** reporting mode. It does
not attach minidumps, screenshots, recordings, logs, ROM files, save files, user
settings, or extracted game assets. A stacktrace is technical diagnostic data;
this is not an anonymous-reporting claim.

The dedicated executable-relative queue is `Data/CrashReports`. Offline HTTP retry
is enabled, with startup pruning limits of ten events, 5 MiB and seven days. These
are SDK cache-pruning limits, not a promise that the filesystem never temporarily
exceeds them. Opt-out discards queued reports, including on the next startup;
reports already transmitted cannot be recalled. Queue cleanup never follows
directory junctions or symbolic links. Keep this directory out of bug-report ZIPs.
The pinned SDK retries connection failures; it treats HTTP responses, including
5xx server errors, as final rather than automatically retrying them.

## Build and CI

The game stays on the existing GCC/MinGW **x86** toolchain. The Windows CI job
builds an unmodified, commit-pinned Sentry Native SDK using MSVC **Win32**, the
`native` backend and static Microsoft runtimes. It packages `sentry.dll`,
`sentry-crash.exe`, `sentry-wer.dll`, the SDK license and input/hash metadata.
The game loads the DLL from its own directory with restricted dependency lookup;
missing or incompatible reporting files do not prevent gameplay. The SDK and
headers must always come from the same pinned revision.

The 64-bit Windows exe (WIN64-003) loads the same SDK built for **x64**:
`sentry_tools.py build --arch x64` builds it with `-A x64` and records
`architecture: x64` in its `sentry-build.json`, and `stage --arch x64` refuses
any other runtime, as the default `--arch x86` refuses an x64 one. CI's
`sentry-sdk` job builds and caches both, the x64 one as the `sentry-msvc-x64`
artifact, which the `windows-x64` job (WIN64-004) stages into
`Iron-Sights-windows-x64.zip` after uploading the x64 exe's debug files the
same way; `sentry-smoke-x64` tests that zip. Windows events carry the
`architecture` tag (`i686` or `x86_64`), as the Linux packages' do.

`scripts/port/sentry_config.json` contains the SDK/CLI pins, project and **public
DSN**. The DSN permits ingestion; it is not an administrative credential. Never
put a privileged auth token in that file, a game binary, an artifact or a log.

The GitHub Actions repository secret `SENTRY_AUTH_TOKEN` must hold a Sentry
organization CI token (`org:ci`) permitted to upload debug files for this project.
The upload step runs only in the trusted main build, before publication, and fails
if the secret or usable symbols are missing. PR checks do not receive the token.
CLI downloads use direct versioned release URLs and SHA256 values pinned in
`sentry_config.json`, verified against GitHub's upstream asset digests. Cached
binaries are checked against the same pins and need no release-metadata API call.
When updating the CLI version, update both Linux and Windows SHA256 pins together.

GNU ld's `--build-id` emits the PE CodeView identifier needed to match this GCC
executable to its embedded DWARF information. CI uploads the exact executable,
source bundle and SDK debug files. Symbol files are not added to the player ZIP.
Existing release input fingerprints and attestations also cover the reporter.
The Windows smoke job exercises a real access violation in the packaged game
against a loopback receiver without a ROM, and gates release publication.

For a local build, first run the SDK builder on Windows with VS2022 C++ tools:

```powershell
python scripts/port/sentry_tools.py build --work build_win/sentry-sdk --output build_win/sentry-runtime
python scripts/port/sentry_tools.py stage --source build_win/sentry-runtime --destination build_win
```

Pass `-DMIDAS_SENTRY_INCLUDE_DIR=/home/dev/project/build_win/sentry-runtime/include`
to the existing Docker GCC CMake configuration, then rebuild normally. For the
64-bit exe, build and stage with `--arch x64` into another folder (for example
`build/sentry-runtime-x64`, staged into `build_win64`) and configure
`build_win64` with that folder's `include`. A Windows
build without this optional header path keeps local diagnostics and the opt-out,
but cannot start Sentry. Browser reporting is unchanged.

## Validation and deliberate crash

```powershell
python scripts/port/test_sentry_tools.py
python scripts/port/test_sentry_windows.py --build build_win --output build_win/sentry-smoke
```

The Windows suite checks an enabled access violation, INI opt-out and queued-data
removal, runtime opt-out even with a read-only INI, process suppression, missing
DLL fallback, normal shutdown, watchdog error reporting, connection-failure retry, debug identification
of the image's architecture (x86 or x86_64, from the exe's PE machine) with the matching `architecture`
tag, and event-only payloads; `--build build_win64` runs it on the 64-bit exe. Each run uses a fresh audit directory, keeps diagnostic logs and removes its
copied executables. To deliberately crash an isolated copy of the game before ROM
loading, run `IronSights.exe --test-crash-reporting`. `--check-crash-reporting`
initializes and closes reporting without loading a ROM or crashing. These flags
never run during ordinary gameplay.

`GE_SENTRY_DSN` redirects an isolated test copy to a loopback receiver or a test
project; `GE_SENTRY_ENVIRONMENT` labels it. Never run dashboard tests against
players' normal save/configuration directory. Verify the test fault's function,
file, line and source snippet in Sentry against the **same executable's** debug
ID. Capturing an envelope alone does not prove server-side symbolication.

The existing local exception logger receives a context copy, preserving the
original CPU state for Sentry. Its filter explicitly forwards to the SDK after
local logging. The Windows watchdog records an explicit error before its deliberate exit,
with the stacks of the main and render threads; Sentry shows the stuck one first (`stuck` in the
extra data). That event is not presented as an access violation.
`--test-stall-reporting` freezes an isolated copy for the watchdog to find, about 8 seconds.

The watchdog ends a game that shows no frame for about 4 seconds, or submits no drawing task for about 16.
Work that one call can spend longer in on a slow machine (the driver compiling a shader, an antivirus
reading a new program) says so as a slow step, with the longest it may take: `PortSlowStepScope` or
`portSlowStepBegin` in `port/include/port_modal.h`. Give new work of that kind on the main or the render
thread a step of its own, one for each item when there are many. A step past its time is reported and named
(`overdue` in the extra data); `--test-stall-slow-step` tests both sides, about 20 seconds. Abrupt process termination,
power loss and some resource-exhaustion failures can still prevent capture.

## Linux releases

Linux i686 packages use the same pinned SDK, project, public DSN, default ON and
opt-out behavior. A focused POSIX adapter loads executable-relative
`lib/libsentry.so` and `sentry-crash`. It initializes after fixed game-memory
reservation and the existing local signal handlers, before ROM or SDL loading.
The SDK owns fatal-signal capture while enabled; closing it restores the prior
handlers. No Windows SEH code or MSVC binaries are used on Linux.

`linux-release.Dockerfile` pins the Ubuntu 22.04 base image. `linux_build.py`
builds the GCC i686 game, checksum-pinned portable SDL3 and commit-pinned Sentry
runtime. The SDK uses its native stacktrace-only mode and vendored libunwind;
the crash helper loads the bundled 32-bit libcurl. ELF build IDs match separate
debug files and uploaded source bundles. Auth tokens stay in the trusted upload
step, outside build and packaging containers.

The tarball keeps settings, ROM and saves beside the executable. The AppImage
uses `${XDG_DATA_HOME:-$HOME/.local/share}/iron-sights`; its launcher seeds only
missing packaged controller/shader defaults. `GE_DATA_ROOT` can select an
absolute writable root for Linux. Crash queues follow this writable root, while
SDK libraries and the helper always resolve beside the executable. Both formats
honor the same `midas.ini` setting and process suppression. Linux queue cleanup
uses descriptor-relative, no-follow traversal.

Both packages require a 32-bit-capable x86 Linux with glibc 2.35+ and 32-bit
OpenGL drivers. The loader, glibc and GPU driver libraries are system-provided;
the remaining discovered dependencies and their license notices are bundled.
AppImage is an additional container for the same i686 executable, not an x86_64
port or a guarantee of Steam Deck compatibility. Its 20251108 runtime and license are SHA256 pinned to a tagged upstream release.

CI uploads exact ELF debug files with source context before packaging. It tests
real faults, startup/live/process opt-out, missing-SDK fallback, symlink-safe
cache handling, offline retry and AppImage writable-root behavior without a ROM.
Linux test logs/event JSON are retained in a readable ZIP; private temporary
directories and runtime copies are removed before CI artifact upload.
Publication waits for Windows and Linux checks and attests both Linux packages.
For a local reproduction, use a fresh output directory:

```sh
docker build -t midas-linux-release -f scripts/port/linux-release.Dockerfile .
docker run --rm -v "$PWD:/src" midas-linux-release python3 scripts/port/linux_build.py --work /src/build_linux_ci/deps --output /src/build_linux_ci
docker run --rm -v "$PWD:/src" midas-linux-release python3 scripts/port/package_linux.py --build build_linux_ci --output build_linux_ci/dist
docker run --rm -v "$PWD:/src" midas-linux-release python3 scripts/port/test_sentry_linux.py --package build_linux_ci/dist/Iron-Sights-linux-i686.tar.gz --appimage build_linux_ci/dist/Iron-Sights-linux-i686.AppImage --steamdeck build_linux_ci/dist/Iron-Sights-steamdeck-i686.zip --output build_linux_ci/smoke
```

The native x86_64 packages (LP64-007) use the same SDK, DSN, defaults and
adapter, built in `linux-release-x86_64.Dockerfile` (Ubuntu 22.04, glibc 2.35)
with `--arch x86_64` on `linux_build.py`, `package_linux.py` and
`test_sentry_linux.py`. Their crash helper loads the bundled 64-bit libcurl
(`lib/libcurl.so.4` and its dependencies); `libstdc++.so.6` and `libgcc_s.so.1`
come from the player's system, at both widths since LP64-007 Task 11 (the i686
packages bundled them before). Every event carries the tag
`architecture` (`i686` or `x86_64`), so the two builds' reports can be told
apart. At both widths the crash test also checks that the event's debug image
for `IronSights` carries the debug id of `symbols/IronSights.debug`'s GNU build
id and that a crash frame lies inside that image, so the uploaded debug file
symbolicates it. The CI job `linux-x86_64` builds, uploads debug files for,
packages and tests the x86_64 packages on every push to `main`; its packages
are kept as the `linux-x86_64-player-package` artifact and, from LP64-007
Task 11, attached to each release and attested beside the i686 ones.

Local graphics validation used Mesa softpipe with a private ROM and reporting
active. The local llvmpipe/LLVM 15 software renderer also aborted with reporting
disabled (`Unknown mismatch in getCopyFromParts`); use a working hardware driver
or a different software renderer. This observation is not a Linux driver-matrix
or Steam Deck certification. A Linux ELF export rule also keeps the game's N64
libc/math replacements private from shared graphics, audio and reporting code;
private debug symbols remain available for uploaded source resolution.

## macOS builds

The macOS build (FORK-093, MAC-005, [its plan](macos_mac_005.md)) reports
with the same pinned SDK, project, public DSN, default ON and opt-out
behavior. It uses the native backend and stacktrace-only mode, as Linux
does. Since MAC-006 Task 5 every release carries it, signed with the
owner's Developer ID and notarized
(`Iron-Sights-macos-arm64.dmg`); the helper and the SDK are signed by
the same team under the hardened runtime, which loads them with no
entitlement ([MAC-006's plan](macos_mac_006.md)). Linux and
macOS share one adapter, `port/crash/reporting_posix.c`. On macOS it
opens the bundle's `Contents/Frameworks/libsentry.dylib`, or the
`libsentry.dylib` beside a tree's game, and starts the helper
`Contents/MacOS/sentry-crash`. The helper runs as long as the game
while reporting is on. `ps` shows it as `sentry-crash <game pid> ...`,
and it is never a Dock app. curl comes from the system.

- **Queue:** `~/Library/Application Support/Iron Sights/Data/CrashReports`,
  in the player's folder (MAC-003), never inside the bundle. A tree's
  game uses its own folder's `Data/CrashReports`.
- **Environments:** `macos-release` for a CI build and `macos-local`
  otherwise; every event is tagged `architecture: aarch64`.
- **Payload:** the same kinds of data as Linux. Each image's path is
  where the player put the app, so it can include their user name
  (`/Users/<name>/Downloads/Iron Sights.app/...`). The image list holds
  every loaded system library: 546 images in the game's event at
  `a2c37a4`.
- **Symbols:** the game's image is named by its Mach-O `LC_UUID`, which
  is its dSYM's UUID and Sentry's debug ID, as it is. The packager
  strips the debug map with `strip -S`, which keeps the UUID. The game
  maps only macro paths (`-fmacro-prefix-map`), so its dSYM keeps the
  absolute source paths that `sentry-cli` bundles as source context.

`macos-arm64-tests` builds the SDK from the pinned commit and packages
the bundle with the helper and SDK signed first. It checks offline that
the game's dSYM bundles its sources, runs the nine crash cases against a
loopback receiver, and on a push to `main` uploads the three dSYMs with
sources. To reproduce on a Mac:

```sh
python3 scripts/port/macos_build.py
python3 scripts/port/package_macos.py --build build/mac/release --output build/mac/dist
python3 scripts/port/sentry_tools.py sources --debug-file build/mac/release/symbols/IronSights.dSYM/Contents/Resources/DWARF/IronSights --work build/mac/sentry-cli --min 300
python3 scripts/port/test_sentry_macos.py --image build/mac/dist/Iron-Sights-macos-arm64.dmg --build build/mac/release --output "build/mac/crash check"
```

The crash cases refuse to run the game without their loopback
`GE_SENTRY_DSN`. A local release tree compiles in the public DSN, so a
game run by hand with reporting on and no `GE_SENTRY_DSN` sends a crash
to the real project. Hidden runs set `GE_NOINPUT`, which suppresses
reporting.
