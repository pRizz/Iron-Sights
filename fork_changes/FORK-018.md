# FORK-018 — Windows player releases and recorded provenance

**Status:** Implemented; publication is performed by the checked-in workflow.

FORK-031 extends publication to Linux tar.gz/AppImage packages; from LP64-007
Task 11 (FORK-089) a release also carries and attests the three x86_64 Linux
packages, seventeen assets in all: the first is `build-415.1-5a3b99fe7f1f`
(CI run 45866116537 on 5a3b99f, every job passed; its attestation covers 8
subjects).
The workflow is shown on GitHub as `Native builds and provenance` from
2026-12-07; it was `Windows builds and provenance` until then, and earlier
runs and the entries that cite them keep that name. It had come to build
and check every native package (Windows x86 and x64, Linux i686 and x86_64,
the notarized macOS package) and publish each release, which it names
`Native build N`. Only the display name changed: the file stays
`.github/workflows/windows-release.yml`, because each release's attestation
records that path and the shipped `VERIFY.txt` and `release_inputs.py`
require it, so renaming the file would fail verification for players
following an older `VERIFY.txt`.

FORK-030 adds a separate MSVC x86 reporter build, exact symbol/source uploads and
a packaged Windows crash-reporting smoke gate. The game itself remains a GCC x86
build. The player ZIP now includes the optional Sentry runtime, license and
recorded SDK hashes; existing attestation and immutable-release behavior remains.

The Windows player/attested EXE is now `IronSights.exe`. CMake changes the Windows
artifact name; Linux/Steam Deck now output `IronSights`, while `ge` stays the build
target. The allowlisted ZIP, standalone
attestation subject, release copy/notes and verification instructions use that
name. The package regression deliberately puts the retired `ProjectMidas.exe`
beside the current build and verifies it cannot leak into a player ZIP. Current
manual packaging/audit/shader/icon/gallery tools use the new Windows filename;
Wasm artifacts retain their deployed names. Manual Linux/Deck packaging uses the
renamed player and copies the checked-in LF-only
[Deck launcher](../scripts/port/steamdeck_run.sh) instead of embedding shell source
inside PowerShell. The packager checks its resolved output stays inside
`releases/` before replacing a release directory. Seven ROM-free subprocess
checks exercise diagnostic process guards, argument/environment forwarding,
failure propagation and both bundled/system SDL launch paths; the release test
job runs them. See FORK-002 for visible branding and attribution preservation.

Replaced the inherited Linux/Windows EXE-only, three-day artifact workflow with
ROM-free regression tests, a Windows x86 player ZIP and a versioned development
GitHub Release on each successful main push or manual main dispatch. PRs run
tests with read-only permissions. Full-SHA-pinned actions, checksum-pinned SDL2,
exact checkout checks and recorded compiler/runner inputs identify the process.
The publish job alone receives release/OIDC/attestation permissions. ZIP and EXE
receive attestations; the bundle, checksums, identity and input record persist
as release assets. Actions artifacts last 30 days. Unique immutable releases
provide durable downloads; repository release immutability was enabled during
setup. Maintainer setup also documents explicit workflow enablement for an
existing fork and the canonical origin URL; the local origin was updated from
the renamed repository redirect. This is recorded provenance, not a claim of
hermetic compilation. The fork-specific windows-release.yml supersedes the
inherited main.yml workflow path; historical build 1 used main.yml. The ROM-free
C test job installs only gcc-multilib, without unused C++/CMake packages.
Windows now installs only the Win32 MinGW variant, preserves preinstalled
CMake/make, and uses official Ubuntu HTTPS archive/security repositories rather
than the slow Azure mirror. Fresh signed APT indexes resolve a per-profile
package cache: every restored .deb must match the signed index's size/SHA256
before installation. Stale/corrupt files are discarded. Only archive downloads
are cached, with plan/helper/profile keys and validated fallback reuse; no
installed package database or signed index is restored. Network and step
timeouts bound dependency setup.

SDL's archive has a separate version/SHA256 cache and is checked before each
extraction. A 256 MiB ccache reuses unchanged C/C++ compilations, with compiler
content checks, Ubuntu/architecture/toolchain identity and source/header/flag
invalidation. Unrelated runner-image revisions do not invalidate identical
tools; each release still records its exact runner revision and tool hashes.
No sloppiness is enabled. CMake uses available runner cores, fresh build
directories, fresh linking/metadata and fresh packages/attestations on every
run. Prior executables and ROM assets are never cached. Only main runs save
caches; PR tests use dependency restores without publication. Manual
clean_build disables object-cache restore/save and compilation reuse for an
independent source build. Cache statistics go into the run summary and
build-inputs.json alongside verified package fingerprints and reuse/mode data.

The normal GE_ROMDATA_FALLBACK=OFF build now compiles without a ROM, extraction
or private ROM secret. The three formerly retained inline menu/logo models
(legal page, Nintendo and GoldenEye logos) load from the user's ROM. Their
inline texture words match the host representation before texel fixup; fresh
ROM buffers bypass the compiled-pointer texture cache. Fallback-only assembler
blobs are no longer unconditional build dependencies. Inherited checked-in
scaffolding, tables, fonts and port resources remain; this does not claim
removal of every inherited source resource.

Packaging explicitly allows the program, SDL runtime/license, controller
defaults, shader list, help, licenses and instructions/metadata. ROMs, icons,
settings, saves, profiles and old executables are excluded. The README puts a
latest Windows ZIP link and three-step setup near the top, covering extraction,
the user's USA ROM in Data, local asset preparation, About and updating. The
inherited native missing/invalid-ROM explanation remains in use. Instructions
distinguish signed provenance from Windows Authenticode signing.

**Sources:** [workflow](../.github/workflows/windows-release.yml),
[packager](../scripts/port/package_windows.py), [input record](../scripts/port/release_inputs.py),
[dependency cache](../scripts/port/ci_dependencies.py),
[player instructions](../scripts/port/release/START-HERE.txt),
[verification](../scripts/port/release/VERIFY.txt), [guide](../scripts/port/releases.md),
[build](../CMakeLists.txt), [ROM loader](../port/src/romdata.c),
[conversion](../port/src/romfile_model.c), [texture fixup](../src/game/objecthandler_2.c).
**Validation:** A source-only snapshot compiled and linked Windows without a
ROM or extracted model/blob files and launched with runtime ROM data. Windows
and Linux builds and gameplay/HUD/wardrobe/mission-cheat/suspend regressions
passed. Five distribution tests cover truthful build identity, allow-listed
deterministic ZIPs, bounded cache decoding and inline texture depths, shared
references and invalid offsets/depths. Actionlint passed. The first hosted
[run](https://github.com/pRizz/Iron-Sights/actions/runs/40016371907)
passed tests, compilation and publication. Its immutable release ZIP and EXE
passed attestation verification against this main workflow and source commit;
packaged metadata and all file checksums matched. Verification instructions
accept both configured push builds and deliberate manual main dispatch/retries.
Initial SSH push probes did not create Actions runs despite enabled settings
and no event policy. Registering the fork-specific workflow restored automatic
push execution: [run 40019645555](https://github.com/pRizz/Iron-Sights/actions/runs/40019645555)
passed tests, compilation and immutable publication. Its ZIP/EXE attestations
verified the expected workflow, main ref, exact commit and push trigger. The
maintainer guide retains manual dispatch as a recovery path.
The slow-run investigation measured 58m52s installing the compiler and 34s
compiling in run 40020492518, with package downloads averaging 36.6 kB/s.
Dependency-cache tests cover exact signed-metadata matching, SHA256/size and
filename checks, same-size corruption, stale-file rejection and missing files.
The toolchain-identity test checks reuse across hosted-image rollouts and
invalidation when compiler/frontend content or package versions change.
A fresh-container restore reused all 633,018 bytes of its needed archives with
zero package-download bytes, and installed successfully. Both cold and warm
MinGW builds completed locally; the warm build reused 254 of 257 cacheable
compilations (98.8%). Eight other compiler calls fell back to ordinary
compilation because inherited generated-code line directives name missing
virtual source paths. Hosted run 40035516033 completed all jobs in 2m12s;
Windows dependency installation took 14s and cold compilation took 42s.
Run 40035779322 restored all package and SDL downloads, but a concurrent
GitHub runner-image rollout invalidated the original image-version object key.
The revised key uses actual toolchain content to preserve reuse across those
image updates. Hosted run 40036110183 restored that revised cache, reused
254/257 cacheable compilations (98.8%), compiled/linked in 5s, and installed the
Windows toolchain in 9s with all 75,538,348 package bytes reused. The warm run
completed tests through publication in 1m22s, excluding its intentional queue
behind the cold run. Cold and warm release ZIP attestations verified; the warm
release recorded a fresh timestamp/run identity for the same source commit.

**Faster job graph (2026-11-06).** At the owner's request: the Windows build,
Sentry runtime and Linux jobs no longer wait for the `tests` job; they start
together, the Windows build waits only for the Sentry runtime, and `publish`
now needs `tests` as well as both packages and the smoke test, so a failing
test still stops a release (a failing test no longer stops the builds
themselves). The pinned MSVC x86 Sentry runtime is cached under a key of
`sentry_config.json`, `sentry_tools.py` and the runner image
(`ImageOS-ImageVersion`, since the image fixes the MSVC version recorded in
`sentry-build.json`); a hit skips the 54 s build, and `sentry_tools.py stage`
still checks every runtime file against its recorded hashes. An image rollout
only costs one rebuild. Measured before: tests 74 s, then Sentry 71 s, then the
Windows build 48 s, then the smoke test 30 s, then publish 16 s (4 min 11 s for
the workflow). After: 188 s on the first run (Sentry built and cached) and
132 s once cached (Sentry 16 s with the build skipped; tests 58 s and Linux
104 s alongside; then Windows 53 s, smoke 25 s and publish 21 s), all jobs
passing.

On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 10) the 32-bit Windows
package carries `SDL3.dll` and `SDL3-LICENSE.txt` where it carried SDL2's
(`package_windows.py`, `test_distribution.py`), and `START-HERE.txt` and the
README name `SDL3.dll`. The release workflow still fetches SDL2 and passes its
licence; it is moved with the other platforms' builds in a later stage, so no
package was built from the branch. The text above describes `main`.

On the `upstream-1.1.0` branch (FORK-148, UPS-002's driven play) the
converter no longer swaps the three menu models' inline pictures to the
compiled layout (`port/src/romfile_model.c`). Upstream 1.1.0 repairs the same
pictures in the game instead (`portSwapInlineTextures`' ROM arm in
`src/game/objecthandler_2.c`, which also covers mip chains), and the merge
had kept both, so each picture was converted twice: the legal screen's logo,
rating badge and signatures and the Nintendo logo were drawn scrambled, and
the GoldenEye title purple without its red ring. Upstream's repair is the one
kept. Checked by pictures of the legal screen, the three logos and the front
end beside `main`'s game, and by a texture dump: the 128x32 logo picture is
the same bytes in both.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Tasks 4 to 6, 2026-12-28)
the check that went out with the fork's swap is back in
`port/src/romfile_model.c`: an inline picture whose depth is over 3, or
that does not lie inside the file with its smaller levels, makes the
conversion refuse the file, where `portSwapInlineTextures` would otherwise
read and write past it. The texels are still left as the cart has them.
`scripts/port/test_inline_models.c` (run by `test_distribution.py`) now
expects that: the texels unchanged, and both bad files refused. It had not
compiled since the Core merge, which gave the converter a seventh argument;
the oracle and three converter harness files that still declared six have
it too. The 64-bit converter (`port/src/romconv_model_records.c`, FORK-089)
leaves the texels as the cart has them as well: it had written each word
reversed, the compiled files' form, which the game's ROM arm would have
reversed again.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Task 10, 2026-12-29) the
release workflow fetches SDL's 3.4.18 MinGW package by its SHA-256
(`SDL3_VERSION`, `SDL3_MINGW_SHA256`) where it fetched SDL2's, its caches
are keyed by them, the packagers take SDL's licence from
`third_party/SDL3-3.4.18`, and `scripts/port/release_inputs.py` records
`sdl3_version` and `sdl3_sha256` in a release's inputs. The Windows and
Linux build jobs still run on `main` alone, so none of this was run by CI;
the Windows x64 package was made locally (FORK-094).
