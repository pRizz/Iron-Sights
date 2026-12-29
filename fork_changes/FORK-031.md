# FORK-031 — Linux i686 and x86_64 portable releases and AppImage

**Status:** Implemented.

Adds trusted-main Linux compilation, a portable tar.gz, a type-2 AppImage and
a Steam Deck ZIP to the existing native release workflow, for i686 and, since
LP64-007 (published from Task 11), for x86_64: each release carries both sets.
This opening describes the i686 set as first built; the LP64-007 paragraphs
below say what the x86_64 set does differently. Each ZIP reuses the same game
and bundled libraries as its architecture's tarball, adds a launcher that works
from any Steam working directory, and keeps writable player data beside the
executable.
Device-verified SteamOS support remains pending. All game/SDL/Sentry ELF files
are built in a digest-pinned Ubuntu 22.04 container. SDL source and the AppImage
runtime are SHA256 pinned; the Sentry source remains commit pinned. The tarball
preserves executable permissions. Allow-listed packaging excludes ROMs, saves,
INI files, crash queues, extracted assets and debug companions. Non-system
runtime dependencies and license notices are bundled; the 32-bit loader, glibc
2.35+ and OpenGL driver stack remain distribution requirements. AppImage does
not remove these requirements or claim verified Steam Deck support.

The AppImage launcher seeds missing packaged defaults into
`${XDG_DATA_HOME:-$HOME/.local/share}/iron-sights`. A small Linux-only root hook
accepts an absolute `GE_DATA_ROOT`; tarball launches retain executable-relative
data by default. The SDK/helper still load relative to the executable, separate
from this writable root. This is fork distribution work, replacing the prior
local-only status for Linux; the historical PowerShell three-platform packager
remains a manual legacy path. Native publication waits for Windows and Linux
smoke tests, uploads exact ELF symbols/source context, attests all three Linux
packages and publishes one commit-tagged release. Compiler-object caching is
separate from packages; a clean-build dispatch bypasses it.

FORK-033 once added the same verified HD artwork artifact to all three Linux
packages, with a separate read-only bundled texture root set by AppRun and a
runner-side artwork download placed before Docker created build output. That
artwork, the AppRun variable and the download step were removed on 2026-11-05;
the smoke test now requires each Linux format to contain no `Data/TexturePacks`.

A Linux-only ELF export rule keeps the game's N64 libc/math replacements
private, so shared graphics/audio/reporting libraries use standard libc calls.
It retains the private symbol table and DWARF companions for source resolution.

The requested native x86_64 port was first assessed and deferred as substantial
engine work: an ABI probe changes pointer size from 4 to 8 and `Gfx` from 8 to 16
bytes; texture paths then rejected 64-bit host pointers. That assessment is
superseded: FORK-089 (milestones LP64-001 to LP64-007) made the port, and from
LP64-007 Task 11 the x86_64 packages are attached to each release beside the
i686 ones (below).

LP64-007 Task 1 (2026-11-24, local, not published) taught the build script a
second architecture. `linux_build.py --arch {i686,x86_64}` (default `i686`)
reads what differs from `ARCHITECTURES`: for `x86_64`, SDL has no `-m32` flags
and installs to `lib` (the directory a 64-bit `SDL2_LINUX_ROOT` is linked
from), the Sentry SDK has no `SENTRY_BUILD_FORCE32`, the game adds
`-DGE_POINTER_BITS=64`, and `sentry-build.json` records `x86_64`; the SDL
options are the i686 ones. The x86_64 tree is built in its own image,
`linux-release-x86_64.Dockerfile` (`midas-linux-release-x86_64`): the same
digest-pinned Ubuntu 22.04 base line as `linux-release.Dockerfile`, which is
unchanged, with the 64-bit development packages and no i386 architecture.
For `i686` the three configure argument lists are those of f04e0a7, which
`test_linux_build.py` holds literally. No x86_64 package was made or published
then (superseded: Task 4 made them in CI and Task 11 publishes them, below);
the `linux` job is unchanged.

LP64-007 Task 3 (2026-11-24, local, not published) taught the packager the
same two architectures. `package_linux.py --arch {i686,x86_64}` (default
`i686`) reads what differs from `TARGETS` (`suffix`, `elf_class`,
`elf_machine`, `system_libdir`, `runtime_url`, `runtime_sha256`,
`dockerfile`, `baseline`, `start_here`, `steam_deck`, `sums_name`,
`info_prefix`, `system_libraries`). The `i686` record holds f04e0a7's literals
and an empty `system_libraries`, so its names, runtime and bundled libraries
are unchanged (`test_i686_target_keeps_its_names_and_runtime`). The x86_64
outputs are `Iron-Sights-linux-x86_64.tar.gz` (top folder
`Iron-Sights-linux-x86_64`), `Iron-Sights-linux-x86_64.AppImage`,
`Iron-Sights-steamdeck-x86_64.zip` (top folder
`Iron-Sights-steamdeck-x86_64`), `SHA256SUMS-linux-x86_64.txt`,
`linux-x86_64-build-info.json` and `linux-x86_64-build-inputs.json`, built in
`linux-release-x86_64.Dockerfile` from `/usr/lib/x86_64-linux-gnu`, with
`START-HERE-x86_64.txt` and `STEAM-DECK-x86_64.txt` shipped as `START-HERE.txt`
and `STEAM-DECK.txt`. The x86_64 AppImage runtime is
`type2-runtime` 20251108's `runtime-x86_64`, sha256
`2fca8b443c92510f1483a883f60061ad09b46b978b2631c807cd873a47ec260d`: the
file downloaded on the Mac hashed to that value, and GitHub's release API
listed the same digest for the asset (`gh api
repos/AppImage/type2-runtime/releases/tags/20251108`); the tag is commit
`dd6cebed...`, the pinned `RUNTIME_SOURCE`, so the licence file is the one
already pinned. `refuse_unshippable_build(build, arch)` runs first: the
comparison refusal as before, then a cache with `GE_SANITIZE`,
`GE_LP64_ORACLE`, `GE_HEADLESS` or `GE_ROMDATA_FALLBACK` on or `GE_VIDEO` not
on, then an `IronSights` of the other ELF class or machine; a tree without a
cache skips the cache checks. At x86_64 an `ldd` line resolving from an
`i386` or `lib32` folder is refused like a "not found" one. `build-inputs.json`
gains `play_harness` (whether the executable's symbol tables name
`portPlayPlayerTick`, read in Python with no new command; `true` in the x86_64
tree). **The x86_64 package does not bundle `libstdc++.so.6` or
`libgcc_s.so.1`** (its `system_libraries`): with the bundled 22.04 copy, the
packaged game could not open a GL context in the Ubuntu 24.04 development
container (`version GLIBCXX_3.4.32 not found (required by
/lib/x86_64-linux-gnu/libLLVM.so.20.1)`, Mesa 25.2), because a system GPU
driver built with a newer GCC loads into the game's process and finds the
older C++ runtime already loaded. By `readelf -V`, the shipped ELF files need
at most `GLIBCXX_3.4.30` (the game's `std::condition_variable::wait`; GCC 11.4
links against the image's installed libstdc++ 12.3), `CXXABI_1.3.9`,
`GCC_3.0` and `GLIBC_2.35`, so the player's system needs the C++ runtime of
GCC 12 or newer, which Ubuntu 22.04 itself ships. The i686 package then still
bundled both; from LP64-007 Task 11 it takes them from the system too (below). The x86_64 tarball
(373 files, 39,111,857 bytes unpacked; 14,999,859 bytes packed; AppImage
15,596,024; Deck ZIP 15,820,487) holds AppImage-LICENSE.txt 1,678, AppRun
830, Crash-Reporting.md 10,458, Data/README.txt 826, Data/shaders_base.txt
2,340, IronSights 4,736,248, LICENSE.txt 1,965, Open-Assets-LICENSE.txt
1,110, SDL2-LICENSE.txt 884, SHA256SUMS.txt 34,980, START-HERE.txt 3,470,
Save-Transfer-LICENSE.txt 2,452, Sentry-LICENSE.txt 5,586, build-info.json
551, build-inputs.json 17,948, gamecontrollerdb.txt 603,507,
gamecontrollerdefault.txt 10,104, iron-sights.desktop 111, iron-sights.png
161,363, midas_ini_help.txt 56,407, sentry-build.json 512, sentry-crash
720,264, `lib/` (56 libraries, 28,536,312 bytes: libsentry, SDL2, libcurl,
libasound, libpulse and their non-system dependencies) and `licenses/` (295
copyright files, 4,201,951 bytes); no `midas.ini`, ROM, save, profile,
`.debug`, envelope, texture pack or font pack (checked by hand, and by
`test_sentry_linux.py`'s `assert_allowlisted` on the tarball, the ZIP and the
extracted AppImage). All 58 ELF files are ELF64. Sizes are of one local
packaging run (gzip timestamps vary). Nothing 64-bit was published then
(superseded by Task 11, below); the `linux` and `publish` jobs were unchanged.

LP64-007 Task 4 (2026-11-24, pushed to `main` in 0e47440 and fixed in c4af747
and b688f64) adds the CI job
`linux-x86_64` to `.github/workflows/windows-release.yml`, after `linux`: on
every push to `main` it builds, uploads debug files for, packages and
crash-tests the x86_64 packages on GitHub's x86_64 runner. It is a copy of
`linux` whose only differences are the image `midas-linux-release-x86_64`
built from `linux-release-x86_64.Dockerfile`, the folder
`build_linux_x86_64_ci`, `--arch x86_64` on `linux_build.py`,
`package_linux.py` and `test_sentry_linux.py`, the cache keys
`linux-x86_64-ccache-` (hashing the new Dockerfile and `linux_build.py`) and
`linux-x86_64-downloads-` (hashing `linux_build.py` and `package_linux.py`),
the package file names, the artifacts `linux-x86_64-player-package` (the three
packages, `SHA256SUMS-linux-x86_64.txt`, `linux-x86_64-build-*.json`, 30 days)
and `linux-x86_64-smoke-diagnostics` (7 days), the compile step's name
(`x86_64` for `i686`) and a two-line comment; `timeout-minutes: 35` as in
`linux`. It is an artifact only: `publish`'s `needs`, attest list, assets and
notes are unchanged, and `linux`'s lines are unchanged. On the first push
with the job (0e47440, CI run 45543249690) the release `build-404.1-0e474407ad91`
held exactly the eleven assets it held before (`build-info.json`,
`build-inputs.json`, `build-provenance.sigstore.json`, the three i686 Linux
packages, `Iron-Sights-windows-x86.zip`, `linux-build-info.json`,
`linux-build-inputs.json`, `SHA256SUMS-linux.txt`, `SHA256SUMS.txt`). The job
builds into `build_linux_x86_64_ci`, which `.gitignore` ignores beside
`/build_linux_ci/`: without that line the folder is untracked, `build_info.py`
marks the build dirty, and the compile step's `build-info.json` check fails,
as it did on that run. `test_distribution.py`'s
`test_every_ci_build_folder_is_ignored_by_git` requires every `build_*_ci`
folder the workflows name to be ignored (`git check-ignore`). `releases.md`
("What is built and shipped")
and `crash_reporting.md` ("Linux releases") say so; the latter loses its
stale paragraph that called a 64-bit port a separate task whose texture
entries reject 64-bit pointers.

LP64-007 Task 11 (2026-11-26; pushed with 5a3b99f and published as
`build-415.1-5a3b99fe7f1f`, below) publishes the x86_64 packages. `publish` needs `linux-x86_64`,
downloads its `linux-x86_64-player-package` into `dist`, attests
`Iron-Sights-linux-x86_64.tar.gz`, `.AppImage` and
`Iron-Sights-steamdeck-x86_64.zip` beside the Windows and i686 subjects, runs
`sha256sum -c SHA256SUMS-linux-x86_64.txt` after the i686 sums, asserts that
`linux-x86_64-build-info.json` has the Windows build's commit, `ci` and not
`dirty`, and gives `gh release create` the three packages, the sums file and
the two JSON files: seventeen assets where the release held eleven. The notes
gain one paragraph on the 64-bit Linux and Deck downloads (glibc 2.35 or newer,
OpenGL 3.3, no 32-bit libraries, the system's C++ runtime, no suspend points,
the Deck ZIP not run on a Deck, the NVIDIA WSL exit crash (status 139) as a
known issue, as also in the README and `START-HERE-x86_64.txt` since a review
fix, the i686 downloads for suspend points; a
second commit adds that the i686 Linux downloads now use the system's C++
runtime and their executables are unchanged); the i686 Deck
ZIP stays named first, as decision 2 has it while no Deck has run either.
`test_distribution.py`'s `test_publish_job_releases_every_linux_target` reads
the job's text and requires, for every target in `package_linux.py`'s
`TARGETS`, its three packages in the attest list and the release, its sums
file, build-info and build-inputs in the release, its `sha256sum -c` line and
its build-info check, `linux-x86_64` in `needs`, and seventeen distinct
release files. `START-HERE-x86_64.txt` gains the `gh attestation verify` lines
the i686 one has (repository `pRizz/Iron-Sights`); `DATA-README.txt` (shipped
as `Data/README.txt` in every native package) gains the Linux and Deck ways to
name a ROM; the README names the x86_64 downloads, their requirements, where
they have run (GitHub's x86_64 runner and one WSL session) and that the 64-bit
builds have no suspend points; `releases.md` lists the seventeen assets; the
new `scripts/port/linux_64bit.md` is the developer's guide. The `linux` job's
lines are unchanged.

**The i686 packages take the C++ runtime from the system** (LP64-007 Task 11's
second commit, 2026-11-26, the owner's decision that day; pushed with
5a3b99f). This replaces the earlier decision to keep bundling them in the
i686 packages (Task 3 above, and the LP64-007 plan's "No change to the i686
... packages" and decision 1, which this departs from deliberately).
Task 10 measured the published i686 package on Ubuntu 24.04 with Mesa 25.2.8
in WSL: its bundled `libstdc++` (GLIBCXX_3.4.30) is older than Mesa 25's i386
`libLLVM` needs (3.4.32), and no GLX window opened until the system's
`libstdc++` and `libgcc_s` were preloaded. `package_linux.py` now has one
tuple, `SYSTEM_CXX_RUNTIME` (`libstdc++.so.6`, `libgcc_s.so.1`), which both
targets give as `system_libraries`; the i686 package no longer holds
`lib/libstdc++.so.6` or `lib/libgcc_s.so.1`, and its `build-inputs.json`'s
`bundled_libraries` lists neither. The i686 executable, image
(`linux-release.Dockerfile`), build script and job are unchanged. The
player's system provides its 32-bit C++ runtime (GCC 12 or newer; on Ubuntu
or Debian `libstdc++6:i386` and `libgcc-s1:i386`): the bundled copy the
executable ran with provided at most GLIBCXX_3.4.30, so the executable needs
no newer version. Measured at the close (LP64-007's closing wave, 2026-11-26):
`readelf -V`, in the x86_64 development container, over every ELF file of the
published build-416 i686 tarball (`build-416.1-9de2822ae91e`, its
`SHA256SUMS-linux.txt` line checked) finds that `IronSights` needs at most
`GLIBCXX_3.4.30`, `GCC_7.0.0` and `GLIBC_2.35`, and that none of the other 57
(`sentry-crash` and the 56 bundled libraries) needs a `GLIBCXX_` or `GCC_`
version; so the texts' "GCC 12 or newer" and `GLIBCXX_3.4.30` stand.
`START-HERE.txt`, `STEAM-DECK.txt`, the README, the
release notes and `crash_reporting.md`'s "Linux releases" say so, and the
last also loses its stale "not yet published"; the first, the README and the
release notes add that the change is not yet confirmed on Mesa 25. Not yet
confirmed on a system with Mesa 25; the laptop can confirm it with the
published package, and CI's `linux` job (packaging
and the ten crash cases in the i686 release image, whose i386 C++ runtime
the build linked against) judges the package after the push. Nothing in that
job's steps or in `test_sentry_linux.py` names the bundled copies (read
2026-11-26).

**Sources:** [baseline container](../scripts/port/linux-release.Dockerfile),
[x86_64 baseline container](../scripts/port/linux-release-x86_64.Dockerfile),
[build](../scripts/port/linux_build.py), [build
tests](../scripts/port/test_linux_build.py),
[packager](../scripts/port/package_linux.py),
[AppImage launcher](../scripts/port/linux/AppRun),
[Steam Deck launcher](../scripts/port/linux/steamdeck-run.sh),
[Steam Deck instructions](../scripts/port/linux/STEAM-DECK.txt),
[x86_64 instructions](../scripts/port/linux/START-HERE-x86_64.txt),
[x86_64 Steam Deck instructions](../scripts/port/linux/STEAM-DECK-x86_64.txt),
[ELF export boundary](../port/crash/linux_game_symbols.map),
[player instructions](../scripts/port/linux/START-HERE.txt),
[workflow](../.github/workflows/windows-release.yml), [root hook](../port/src/main.c),
[release guide](../scripts/port/releases.md),
[packaged tests](../scripts/port/test_sentry_linux.py),
[launcher tests](../scripts/port/test_linux_launcher.py),
[reporting](FORK-030.md).

**Validation:** The 32/64-bit ABI probe reproduced the sizes above. Linux
reporter syntax, Sentry tooling, ADS/wardrobe/HUD and distribution/launcher tests
pass. The earlier nine packaged reporting scenarios passed, including a real AppImage
fault and its writable-root behavior. The Windows 72-view/35-icon gallery was
regenerated with zero changed cells. A private ROM-loaded softpipe smoke reached
6000 frame pumps/13 submitted graphics tasks and exited normally with Sentry
active. Local llvmpipe/LLVM 15 also failed with reporting disabled; this is not
a hardware-driver or Steam Deck certification. Final rebuilt tarball/AppImage
packages repeated all nine reporting scenarios successfully. Hosted CI and
dashboard verification follow the same exact-artifact release workflow. The
first hosted run passed Linux compilation, symbol uploads and the nine original tests,
then exposed an artifact-uploader permission mismatch with Docker's private
temporary directories. Tests now preserve logs/event JSON in a readable ZIP and
remove their isolated runtime copies before the host uploads diagnostics.
The Steam Deck packager produced a valid local ZIP from the previously released
Linux AppDir: its game is ELF32, its two new files match their SHA-256 entries,
and no ROM entry is present. Both ROM-free POSIX launcher tests passed in Docker.
The full-size tarball, AppImage and Steam Deck ZIP passed all ten packaged
crash-reporting scenarios locally using the previously released Linux binary.
The workflow fingerprint refresh completed two gallery passes with zero changed
image cells across all 72 views and 35 icons.
Physical Steam Deck validation remains pending.
LP64-007 Task 1, on the Mac (x86_64 under Rosetta 2): `test_linux_build.py`
(7 tests) passes, and the x86_64 tree built in `midas-linux-release-x86_64`
(GCC 11.4.0) in 354 s; its `IronSights`, `sentry-crash`, `lib/libsentry.so` and
`lib/libSDL2-2.0.so.0` are ELF 64-bit x86-64 and need at most `GLIBC_2.35`
(the game) and `GLIBC_2.34` (the other three). FORK-089 has the details.
LP64-007 Task 3, on the Mac (x86_64 under Rosetta 2): `test_distribution.py`,
`test_steam_art.py` and `test_linux_build.py` pass in the x86_64 development
container; P1 and P2 exit 0; the ten crash cases pass, the AppImage case only
against a scratch copy (the real AppImage gives `Exec format error` under
Rosetta 2; CI's x86_64 runner judges it in Task 4); the tarball's
`IronSights`, with the package's `lib/`, runs 600 frames and passes 20 of 20
missions with video in the Ubuntu 24.04 container. The i686 packager was not
run on the Mac. FORK-089 has the details.
LP64-007 Task 4, on the Mac: `actionlint` reports for the new job only the
SC2155 note it reports for `linux`'s identical compile step; Ruby's YAML
parser loads the file with `publish` needing `tests`, `windows`,
`sentry-smoke` and `linux`. CI run 45543249690 on 0e47440: `tests`, `windows`,
`sentry-smoke`, `linux` (its crash test with the new build-id assertion,
passing on its first run) and `publish` passed; `linux-x86_64` compiled and
linked, then failed its compile step's `build-info.json` check because
`build_linux_x86_64_ci` was not ignored by Git (now fixed in `.gitignore`, with
a test), so its packaging and crash test did not run. CI run 45550221862 on
b688f64 (GitHub's x86_64 runners; nothing ran on a GPU): all seven jobs passed
(`tests`, `sentry-sdk`, `windows`, `sentry-smoke`, `linux`, `linux-x86_64`,
`publish`). In `linux-x86_64` the packaging and crash-test step ran all ten
cases (enabled, healthy, optout, toggle-off, override-off, missing-sdk,
symlink-cache, offline-retry, appimage, steamdeck) on the real packages and
exited 0: the first run of the real AppImage, and of the ten cases, on a real
x86_64 processor. The release that push published, `build-405.1-b688f6447d12`,
held eleven assets, none of them 64-bit. Its
artifact `linux-x86_64-player-package`, downloaded into `build/lp64/ship/ci/`
(deleted at LP64-007's close)
(not in Git; deleted at LP64-007's close): `Iron-Sights-linux-x86_64.tar.gz`
15,000,237 bytes, `.AppImage`
15,596,024, `Iron-Sights-steamdeck-x86_64.zip` 15,820,671; `shasum -a 256 -c
SHA256SUMS-linux-x86_64.txt` on the Mac printed OK for all three.
`linux-x86_64-build-info.json`: commit `b688f644...`, `dirty` false, `ci` true,
`architecture` `x86_64`. `linux-x86_64-build-inputs.json`: `architecture`
`x86_64`, baseline `Ubuntu 22.04 / glibc 2.35`, `play_harness` true, the
reporter's compiler `gcc (Ubuntu 11.4.0-1ubuntu1~22.04.3) 11.4.0` (the job log:
`The C compiler identification is GNU 11.4.0`), SDL 2.30.11, Sentry SDK 0.17.4,
and 56 bundled libraries: libFLAC.so.8, libSDL2-2.0.so.0, libX11-xcb.so.1,
libX11.so.6, libXau.so.6, libXdmcp.so.6, libapparmor.so.1, libasound.so.2,
libasyncns.so.0, libbrotlicommon.so.1, libbrotlidec.so.1, libbsd.so.0,
libcap.so.2, libcom_err.so.2, libcrypto.so.3, libcurl.so.4, libdbus-1.so.3,
libffi.so.8, libgcrypt.so.20, libgmp.so.10, libgnutls.so.30,
libgpg-error.so.0, libgssapi_krb5.so.2, libhogweed.so.6, libidn2.so.0,
libk5crypto.so.3, libkeyutils.so.1, libkrb5.so.3, libkrb5support.so.0,
liblber-2.5.so.0, libldap-2.5.so.0, liblz4.so.1, liblzma.so.5, libmd.so.0,
libnettle.so.8, libnghttp2.so.14, libogg.so.0, libopus.so.0, libp11-kit.so.0,
libpsl.so.5, libpulse.so.0, libpulsecommon-15.99.so, librtmp.so.1,
libsasl2.so.2, libsentry.so, libsndfile.so.1, libssh.so.4, libssl.so.3,
libsystemd.so.0, libtasn1.so.6, libunistring.so.2, libvorbis.so.0,
libvorbisenc.so.2, libxcb.so.1, libz.so.1, libzstd.so.1. These are the same
56 names as the Mac build's `build-inputs.json` (Rosetta 2); 54 have the same
sha256, and the two the build compiles itself, `libsentry.so` and
`libSDL2-2.0.so.0`, differ in bytes. FORK-089 has the details.
LP64-007 Task 11, on the Mac: the new publish test failed before the workflow
edit (`'linux-x86_64' not found in ['tests', 'windows', 'sentry-smoke',
'linux']`) and passes after it; in the x86_64 container `test_distribution.py`,
`test_lp64_overlays_check.py`, `test_linux_build.py`, `test_steam_art.py` and
`test_harness_widths.sh` pass. No package was built for this change; the
published release is read after the push (FORK-089's Task 11 note).
LP64-007 Task 11 Step 5, the published release (2026-11-26): CI run
45866116537 on 5a3b99f passed all seven jobs (`tests`, `sentry-sdk`,
`windows`, `linux`, `linux-x86_64`, `sentry-smoke`, `publish`) on GitHub's
x86_64 runners; its `publish` log has `Attestation created for 8 subjects`
and `: OK` for the six Linux and Deck packages. Release
`build-415.1-5a3b99fe7f1f` ("Native build 415.1 (5a3b99fe7)", immutable,
latest) holds 17 assets, where `build-414.1-c8ee5fa4dedb` held 11, and its
notes carry the 64-bit paragraph. On the Mac, the published
`Iron-Sights-linux-x86_64.tar.gz` (15,011,859 bytes, sha256 `ade323f5...`)
and `SHA256SUMS-linux-x86_64.txt` were downloaded into
`build/lp64/ship/published/` (not in Git; deleted at LP64-007's close): `shasum -a 256 -c
--ignore-missing` printed `Iron-Sights-linux-x86_64.tar.gz: OK` (the file
lists all three x86_64 packages; only the tarball was downloaded), and `gh
attestation verify ... -R pRizz/Iron-Sights` exited 0, naming
`windows-release.yml@refs/heads/main`, run 45866116537 and source digest
5a3b99f. The extracted package's `build-info.json` reads commit 5a3b99f,
`ci` true, `dirty` false, `architecture` `x86_64`; `lib/` holds 56
libraries, neither C++ runtime file. P4 on its `IronSights` with its `lib/`,
in the x86_64 development container under Rosetta 2: `OK: ran 600 frames`;
the mission smoke with video passed 20 of 20 missions. The i686 package's
published `linux-build-inputs.json` lists
56 `bundled_libraries`, neither `libstdc++.so.6` nor `libgcc_s.so.1`, where
`build-414.1-c8ee5fa4dedb`'s listed 58 with both; the `linux` job's log shows
no list of `lib/`, only the image installing `libstdc++6:i386`
(12.3.0-1ubuntu1~22.04.3) and the ten crash cases finishing with their
expected exit codes. Still not confirmed on a system with Mesa 25.
The i686 C++ runtime change, on the Mac: `test_distribution.py`'s
`test_i686_target_keeps_its_names_and_runtime` and
`test_both_targets_take_the_cxx_runtime_from_the_system` failed before the
packager change (`'system_libraries': ()` against the two names; `i686` still
bundling `libgcc_s.so.1` and `libstdc++.so.6`) and pass after it. No i686
package was built on the Mac.
LP64-007's closing wave (2026-11-26, local, not pushed): `package_linux.py`
refuses a tree whose `generated/build-info.json` names another architecture
than the one packaged (`refuse_unshippable_build`, after the ELF check;
`test_packager_refuses_a_build_info_of_the_other_architecture` and its
accepting twin). `test_sentry_linux.py`'s `assert_allowlisted` now requires a
package's `Data/` to hold exactly `README.txt` and `shaders_base.txt`
(`PACKAGED_DATA`), what the published build-416 tarballs of both
architectures, a local x86_64 Deck ZIP and its AppDir hold, and names any
other path under it, so a save, profile or suspend image under `Data/` is
refused by name (three `test_distribution.py` tests); the extracted AppImage
is listed relative to its root. The release notes' i686 sentence now reads
that the i686 downloads take the C++ runtime from the system (Task 11's "their
executables are unchanged" is gone: build 416's i686 executable carries Task
12's changes), and the notes, README and `START-HERE-x86_64.txt` add that WSL
is not a way to play the 64-bit build. FORK-089's closing-wave note has the
checks.
MAC-006 Task 5 (2026-12-07): the same `publish` job also waits for
`macos-arm64-tests` and releases the signed macOS image with its sums,
build info and inputs, so a release then held 25 files; the Linux steps
are unchanged. FORK-093 has the details.
UPD-005 Task 6 (2026-12-26): `publish` also releases the Mac's update
archive, so a release holds 26 files and `test_distribution.py`'s Linux
publish test counts them. FORK-095 has the details.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Tasks 1 to 3, 2026-12-28)
the build image has SDL3 3.4.18 for Linux at both widths beside SDL2, built
from source as upstream's own image builds it, under the image name
`goldeneye-ups`, and `CMakeLists.txt` gives the save transfer and the ROM
setup window SDL3's headers on Linux. FORK-089 has the recipe and the
names. No Linux game was linked or packaged from the branch:
`linux_build.py` and `package_linux.py` are still on SDL2 there (UPS-003
Task 10). The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Task 10, 2026-12-29) the
Linux build and package tools name SDL3, as upstream 1.1.0's code needs.
`scripts/port/linux_build.py` builds SDL 3.4.18 from the source archive
upstream pins (SHA-256 `9c75cf16...34a3`, the one the root `Dockerfile`
checks), installs it to `lib` at either width, passes
`-DSDL3_LINUX_ROOT`, copies `lib/libSDL3.so.0` and writes
`SDL3-LICENSE.txt`. The switches are this fork's X11-only set carried to
SDL3's names (no Wayland, PipeWire, PulseAudio or camera; X11 loaded at
run time), with SDL3's Vulkan and GPU parts built at x86_64 only, as in the
development image; whether the release should take more of SDL3 is asked
at UPS-005, when upstream's SDL_GPU renderer arrives.
`scripts/port/package_linux.py` lists `libSDL3.so.0` and
`SDL3-LICENSE.txt`, `steamdeck_run.sh` and the two `START-HERE` texts say
SDL3, and both release Dockerfiles add `libxtst-dev`, which SDL3's X11
driver looks for. `test_linux_build.py`, `test_native_tool_launchers.py`
and, in the branch's image, the bundling case of `test_distribution.py`
pass. Not done: no Linux package was built from the branch. The build
fetches the Sentry SDK's source, the AppImage runtime and its licence, and
the release images need the new package, none of which the stage's plan
names as a download; CI's Linux jobs run on `main` alone. The Linux
x86_64 game with video and the 32-bit comparison game were built and run
in the branch's development images (FORK-089). The text above describes
`main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-003, the Linux packages,
2026-12-29) both packages were built and checked on the owner's laptop at
`f95d441f`, none published. `linux_build.py` built SDL 3.4.18, the Sentry
SDK and the game for x86_64 and for i686, each in a release image made
from the laptop's existing one with `libxtst-dev` added
(`midas-linux-release-x86_64-ups`, `midas-linux-release-ups`) and not from
the Dockerfile from scratch, as CI does. A full build of both at once took
13 minutes. The x86_64 game has 16 compiler warnings under the image's GCC
11.4, the i686 game none.

- The i686 build first failed in the icon cache's two files, a fault of
  the move to SDL3 (FORK-019); the x86_64 build passed as it was.
- `package_linux.py` made the tarball, AppImage and Steam Deck zip of each
  (16.2 to 17.7 MB), each tarball with 56 bundled libraries.
- `test_sentry_linux.py` passes for each: the allowlist and identity of
  all three packages, and its ten cases with real crashes, four of which
  must upload a report to the test's own receiver (the tarball's game,
  the retry after a refused upload, the AppImage and the Steam Deck
  launcher). `rom_leak.py scan` finds no ROM in them.
- Each tarball was unpacked in a development container with no network,
  its checksums verified, and its game played Dam for 900 frames on Mesa's
  software renderer through SDL3's offscreen driver (890 and 892
  pictures); a picture from each was looked at.
- Not done: the packages were not tried on a Linux desktop or a Steam
  Deck, so no window was opened on X11, no sound device was used, and
  the X11 extension libraries SDL3 loads by name from the player's
  system were never loaded from one; CI's own Linux jobs run on `main`
  alone and have not built the branch.
