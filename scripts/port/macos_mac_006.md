# MAC-006 Signing, Release and Hand-over Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Status: done (2026-12-07).** Task 7's whole check passed at `main`
a916e8a and the owner's download test passed ("I tested the download and
it works"), so MAC-006 and the macOS plan are closed (FORK-093, "MAC-006
as built"). Drafted on 2026-12-07 from measurements at `main` 11d83e9.
**Task 0 built on 2026-12-07** (FORK-093, "MAC-006 Task 0"); its CI run
is recorded there. **Tasks 1 and 2 built the same day** (FORK-093,
"MAC-006 Tasks 1 and 2"); **Task 3 done the same day:** Apple accepted the app and the image, and
Gatekeeper accepts both as notarized (FORK-093, "MAC-006 Task 3").
**Task 4 done the same day:** CI signs, notarizes and checks the package
on `main` (FORK-093, "MAC-006 Task 4"). **Task 5 built the same day:**
each release carries the notarized image, first on
`build-596.1-6df976a9405b` (FORK-093, "MAC-006 Task 5"). **Task 6 written
the same day:** the guide's "Making a release" and
[the Apple TV hand-over](apple_tv_handover.md) (FORK-093, "MAC-006 Task 6"). **Accepted by the owner on 2026-12-07** ("I accept all 6 except, can we
widen our supported macOS versions to allow for decently older versions
of mac, whatever is reasonable, say, perhaps up to 5 to 10 years old mac
os / OSX versions?"): decisions 2 to 6 as recommended, and decision 1
rewritten to macOS 11 Big Sur, the oldest macOS an Apple Silicon Mac
runs, measured the same day and added as Task 0.

**Goal:** One push to `main` publishes `Iron-Sights-macos-arm64.dmg`
beside the Windows and Linux packages on the same GitHub release,
attested. The image and the app inside it are signed with the owner's
Developer ID Application certificate under the hardened runtime,
notarized by Apple and stapled. A player downloads it in a browser,
opens the image, drags the app to Applications and opens it with a
double click, with no prompt beyond the ordinary first-open notice
(verification 12 of [the macOS plan](macos_plan.md)). The README offers
the download, the guide says how a release is made, the Apple TV project
has a written hand-over, and nothing is left on `macos/strict`.

**Architecture:** The measurements below show that the bundle MAC-004 and
MAC-005 made needs no entitlement under the hardened runtime once all its
code carries one Team ID. Signed that way with the owner's Apple
Development identity, a copy passed the nine crash cases, the thirteen
platform cases and the 20 missions. So signing is a change of identity
and flags in the packager, not a change to the game. Notarization is one
new tool, `scripts/port/notarize_macos.py`, around `xcrun notarytool` and
`xcrun stapler`, used on the Mac with a keychain profile and in CI with an
App Store Connect API key. CI's `macos-arm64-tests` job keeps packaging
ad hoc on pull requests; on a push to `main` it imports the certificate
into a temporary keychain, signs, notarizes, staples, checks with
`spctl` and `stapler validate`, and hands `publish` a
`macos-arm64-player-package` artifact, which `publish` attests and
releases with the others.

**Tech Stack:** Python 3 (the packager, the notarization tool, their
tests), GitHub Actions on `macos-26` and `macos-15`, Xcode's `codesign`,
`notarytool`, `stapler` and `spctl`. No C or strict-tier change; one
CMake value and one macOS-only warning flag (Task 0).

**Spec:** [macos_plan.md](macos_plan.md): "Design" (Packaging and release),
milestone 6, verification 12, "Needed from the owner" ("Before MAC-006")
and the question "the oldest macOS the download claims to support". It
builds on [MAC-004's plan](macos_mac_004.md) (the bundle, the image, the
package check) and [MAC-005's plan](macos_mac_005.md) (the reporter, whose
Team ID refusal this plan settles).

## What was measured for this plan (2026-12-07, `main` at 11d83e9)

On the owner's Mac (Apple M4 Max, macOS 27.2.1, Xcode 27.2), with the
package of the clean release tree of `a2c37a4` that MAC-005's whole check
made (`build/mac/dist`), copied to a scratch folder with a space:

- **The keychain holds one signing identity**, `Apple Development: Peter
  Ryszkiewicz (MS7EC4PWRX)`, Team ID `2QYZ88DN8A`. There is no Developer
  ID Application identity yet. The owner's paid Apple Developer Program
  membership is active (the owner, 2026-12-07).
- **One Team ID settles MAC-005's refusal.** The copy's three inner files
  (SDL2, `libsentry.dylib`, `sentry-crash`) and then the bundle were
  signed with that identity, `--options runtime` and no entitlements
  file. `codesign -dv` shows `flags=0x10000(runtime)` and
  `TeamIdentifier=2QYZ88DN8A`, `codesign --verify --strict --deep`
  passes, and `codesign -d --entitlements -` shows none. MAC-005 measured
  the hardened runtime refusing an ad hoc signed SDK beside a
  team-signed game ("different Team IDs"); with every file signed by one
  team, nothing is refused.
- **The hardened copy plays and reports.** An image made from it passed
  `test_sentry_macos.py`, `OK (9 cases)` (event 112,129 bytes, 546
  images, so the SDK loaded, the helper ran and curl sent), and
  `macos_platform.py check --bundle ... --rom` passed its 13 cases on the
  copy, Dam played hidden among them. The 20 missions, run hidden from
  the copy with `audit_buffers.py --mission-smoke ... --in-place`:
  all 20 `PASS`.
- **Gatekeeper refuses it, as it should.** `spctl --assess --type execute`
  says `rejected` with `origin=Apple Development: ...`; the image, which
  is not signed, `rejected` with `source=no usable signature`; `stapler
  validate` finds no ticket. An Apple Development signature is for the
  developer's own devices, not for a download.
- **The tools are present.** `xcrun notarytool` 1.1.4 and `stapler` ship
  with Xcode 27.2 on the Mac; the `macos-26` runner has Xcode 26.6
  (MAC-005's CI log), which carries both.

### macOS 11 as the oldest (measured after the owner's answer, 2026-12-07)

In a scratch tree, `build/mac/target11` (deleted after), with
`macos_build.py`'s own argument lists at target `11.0` and
`-Wunguarded-availability -Wunguarded-availability-new` added to every C,
C++ and Objective-C flag: SDL2 2.32.10, sentry-native 0.17.4 and the
release game all built. The availability warnings, which name a call to
an API newer than the target that no `@available` check guards, fired
**zero** times in the three builds. SDL2 printed only its usual
deprecation warnings, the SDK none, and the game two unrelated ones (a
section alignment note and `-Wnull-character`). `vtool -show-build`
gives `minos 11.0` for `IronSights`, `libsentry.dylib`, `sentry-crash`
and `libSDL2-2.0.0.dylib`. No libc++ feature the game uses is newer than
11.0, or the build would have failed with "is unavailable: introduced
in macOS". MAC-004's drafting had already built a video tree at 11.0 and
played Dam for 300 frames with it on this Mac (FORK-093, "MAC-004
planned"). macOS 11 Big Sur (November 2020) is the oldest macOS any
Apple Silicon Mac runs, so every such Mac, from the first M1, can open
the download; anything older would need an Intel build, which the macOS
plan leaves out.

### What could not be measured

- Signing with a Developer ID Application identity, notarization,
  stapling and Gatekeeper's verdict on a quarantined download: they need
  the certificate and the notary key the owner has not yet made. Task 3
  measures them first, on the Mac, before CI does anything with them.
- How long Apple's notary service takes: usually minutes, sometimes
  much longer. Task 3 records it, and the CI step's limit follows it.
- A run on macOS 11 to 14. This Mac runs 27.2.1, and GitHub's oldest
  Apple Silicon runner image is `macos-15` (15.8.2): `macos-14` arm64
  was retired on 2 November 2026, which Task 0 found from GitHub's
  runner list when it wrote the job (this plan had first named
  `macos-14`). Task 0 runs the package there; 11 to 14 are checked by
  the compiler and the linker only. See decision 1.

## What MAC-006 owns, and what it leaves

It owns: Developer ID signing with the hardened runtime and a secure
timestamp; notarization and stapling of the app and the image; the CI
steps and secrets that do them on a push to `main`; the macOS package on
the release, its checksum, its attestation and its install notes; the
README's download line; the release's section in `macos.md` and the
released state in `crash_reporting.md`; a `WHATS_NEW.md` line, since a
new download is player-visible; the Apple TV hand-over; landing what is
left on `macos/strict`; and verification 12.

It leaves: the in-game updater on macOS (the updater's plan lists macOS
as a non-goal until a signed, notarized `.app` exists, and later; decision
5); Intel Macs, and with them any macOS older than 11; the Mac App
Store; and the Apple TV build itself.

## Landing: all on `main`, except one laptop session

No task edits a strict-tier file, so all of it lands on `main` from the
Mac. One thing does not: `macos/strict` holds 99cc8ea (the weapon icon
worker's log on Linux and macOS, FORK-019) and its merge of `main`. The
milestone closes only with nothing left on that branch, which needs the
owner's laptop session that the macOS plan already lists ("Since
2026-12-07"). It can come at any point before Task 7. *It came on
2026-12-07 (FORK-093, "The laptop's session for 99cc8ea"): no image cell
changed, and `git log origin/main..origin/macos/strict` is empty.*

## Global Constraints

- **No secret leaves GitHub's secrets or the owner's keychain.** The
  certificate, its password and the notary key are read only by the CI
  steps that use them, from step `env:`, on a push to `main`. They are
  never written to the log, to an artifact or to the repository; the
  temporary keychain and key file are deleted in an `always()` step.
  Pull requests and forks never see them: their packages stay ad hoc.
  On the Mac, signing uses the owner's keychain and notarization a
  `notarytool` keychain profile the owner stores; no session reads the
  values.
- **Unsigned builds keep working.** `package_macos.py` without an
  identity signs ad hoc exactly as today, so local trees, pull requests
  and the package check without secrets behave as before.
- **No game code changes.** If a measurement shows an entitlement or a
  code change is needed after all, the task stops and returns to the
  owner with the measurement.
- **The other platforms' releases are unchanged** except that the release
  also carries the macOS files and the notes gain a macOS paragraph.
  `test_distribution.py` checks the release list.
- **The release is not blocked by Apple for long.** The notarization step
  has a limit (decision 3); past it the job fails visibly and that push
  publishes nothing, as any failed platform does today.
- The fork inventory (FORK-093, and FORK-031 for the release) and the
  status table are updated in each commit. Commits that touch only tools
  and documents need no `Changelog: none`; the commit that first puts the
  download on a release adds its `WHATS_NEW.md` line.

### Task check

A task ends with the tools' own tests, `python3 scripts/port/
fork_inventory.py`, `python3 scripts/port/whats_new.py`, `bun
scripts/bright-builds-check.ts all`, and `actionlint` on the workflow when
it changed. A task that changes the packager also repackages and runs the
package check (about 5 minutes) and the crash cases (about 7 s):

```bash
python3 scripts/port/package_macos.py check build/mac/dist/Iron-Sights-macos-arm64.dmg --rom "$ROM" --work "build/mac/package check"
python3 scripts/port/test_sentry_macos.py --image build/mac/dist/Iron-Sights-macos-arm64.dmg --build build/mac/release --output "build/mac/crash check"
```

## Review Focus

1. A secret reaches a log, an artifact, a pull request or a fork.
   Expected: the signing steps run only on a push to `main`, read their
   secrets from step `env:`, write the key and keychain under
   `$RUNNER_TEMP`, and delete them in an `always()` step; `actionlint`
   passes; a pull request's run shows the steps skipped. (Task 4.)
2. A signed bundle that Gatekeeper still refuses on a player's Mac.
   Expected: `spctl --assess` accepts the app and the image (`source=
   Notarized Developer ID`), `stapler validate` passes on both, and the
   owner opens the browser download with a double click. (Tasks 3 and 7.)
3. Signing breaks what MAC-005 built. Expected: the package check and the
   nine crash cases pass on the signed, notarized image. (Tasks 1 and 3.)
4. The release misses or misnames a macOS file, or attests none.
   Expected: `test_distribution.py` checks the macOS files in `needs`,
   `subject-path`, `sha256sum -c`, the build-info check and the release
   list. (Task 5.)

### Task 0: macOS 11 as the oldest

**Files:** `CMakeLists.txt` (`GE_MACOS_DEPLOYMENT_TARGET` 26.0 to 11.0,
and `-Werror=unguarded-availability-new` for macOS only),
`scripts/port/macos_build.py` (the same error flag for SDL2 and the SDK),
`scripts/port/test_macos_build.py`, `.github/workflows/windows-release.yml`
(a `macos-arm64-oldest` job), `scripts/port/macos.md`,
`scripts/port/macos_plan.md`, FORK-093.

**Interfaces:**
- Every macOS tree is built for 11.0. `LSMinimumSystemVersion`, the
  packager's `minos` check and the package check follow
  `deployment_target()`, so they need no edit; `test_macos_build.py`
  expects `11.0`.
- A call to an API newer than 11.0 without an `@available` check fails
  the build, so a later change cannot silently raise the floor.
- `macos-arm64-oldest` runs on `macos-15`, the oldest Apple Silicon
  image GitHub offers (to be confirmed against GitHub's runner list when
  the job is written; if it is retired, the oldest arm64 one left). It
  needs `macos-arm64-tests`, downloads the unsigned package and the
  game's dSYM from the same run, and runs the package check without a ROM
  and the crash cases with their loopback DSN. It builds nothing.
- The owner's trees are rebuilt with `cmake --build ... --target clean`
  first, never by deleting the folder (the files beside the video game
  are the owner's).

- [x] **Step 1:** Change the value and the tests; add the error flag.
  Rebuild the headless, video and release trees from clean. Expected: no
  new warning, `minos 11.0` on every Mach-O file, MAC-002's task check,
  the platform check, the package check and the crash cases pass.
- [x] **Step 2:** Add the job; `actionlint`; push, and record the
  runner's macOS version and both results.
- [x] **Step 3:** The guide says "macOS 11 or later", untested on 11 to
  14 (checked by the compiler and linker, run on 15). Task check, and
  commit with FORK-093 ("MAC-006 Task 0").

### Task 1: Signing in the packager

**Files:** `scripts/port/package_macos.py`, `scripts/port/
package_macos_checks.py`, `scripts/port/test_package_macos.py`, FORK-093.

**Interfaces:**
- `package_macos.py --build B --output O [--identity ID]`: with no
  identity it signs ad hoc as today. With one (a certificate's name or
  SHA-1 in the keychain, or `MACOS_SIGNING_IDENTITY`), it signs each
  `SIGNED_INNER` file and then the bundle with `--options runtime
  --timestamp` and no entitlements, then signs the image with the same
  identity and `--timestamp`. It refuses an identity whose certificate
  is not a Developer ID Application one unless `--development` is given
  (for local tests with an Apple Development identity, never in CI).
- `package_macos_checks.signature_problems` learns the expected form:
  ad hoc, or a Team ID with the runtime flag and a timestamp. A bundle
  whose inner files carry another Team ID than the bundle's, or no
  runtime flag, is refused.
- `macos-arm64-build-inputs.json` records the signature's kind, the Team
  ID and the certificate's SHA-1, never more.

- [x] **Step 1:** Write the failing tests (argument lists for ad hoc and
  identity signing, the refusal of a development certificate without
  `--development`, the Team ID and runtime checks on `codesign -dv`
  text). See them fail.
- [x] **Step 2:** Implement. Package with `--identity` and
  `--development` using the Apple Development identity, and run the
  package check and the crash cases on it. Expected: both pass, and
  `spctl` still rejects it (no notarization). Package without an
  identity and see the ad hoc result unchanged.
- [x] **Step 3:** Task check, and commit with FORK-093 ("MAC-006 Task 1"),
  one commit with Task 2, which edits the same packager.

### Task 2: The notarization tool

**Files:** `scripts/port/notarize_macos.py` (new), `scripts/port/
test_notarize_macos.py` (new), FORK-093.

**Interfaces:**
- `notarize_macos.py app APP` zips the app with `ditto -c -k
  --keepParent`, submits it with `notarytool submit --wait --timeout`,
  and on `Accepted` staples the app. `notarize_macos.py image DMG`
  submits and staples the image. Each then runs `stapler validate` and
  `spctl --assess` (`--type execute` for the app, `--type open --context
  context:primary-signature` for the image) and fails unless the verdict
  is `accepted` with `source=Notarized Developer ID`.
- Credentials: `--keychain-profile NAME` (the Mac) or the environment
  variables `MACOS_NOTARY_KEY_ID`, `MACOS_NOTARY_ISSUER_ID` and
  `MACOS_NOTARY_KEY_PATH` (CI, an App Store Connect API key). It refuses
  to run with neither, and never prints a value.
- On a status other than `Accepted` it fetches `notarytool log` for the
  submission, prints its issues and fails.
- The package flow becomes: sign the app, notarize and staple the app,
  make the image from the stapled app, sign the image, notarize and
  staple the image (decision 2).

- [x] **Step 1:** Write the failing tests: the argument lists for both
  credential kinds, the refusal without credentials, the parsing of
  `notarytool`'s JSON output (`--output-format json`) for `Accepted`,
  `Invalid` and a timeout, and of `spctl`'s verdict. See them fail.
- [x] **Step 2:** Implement, and wire it into `package_macos.py` behind
  `--notarize` (which needs `--identity`). Task check; commit with
  FORK-093 ("MAC-006 Task 2").

### Task 3: The first notarized package, on the Mac

Needs the owner's Developer ID Application certificate in the Mac's
keychain and a `notarytool` keychain profile ("Needed from you").

- [x] **Step 1:** Package the release tree of `main` with `--identity`
  (the Developer ID) and `--notarize --keychain-profile iron-sights`.
  Record each submission's time and status, `spctl` and `stapler`
  output, and the image's size, in FORK-093.
- [x] **Step 2:** Run the package check and the crash cases on the
  notarized image. Copy the image with the quarantine attribute a
  browser sets (`xattr -w com.apple.quarantine ...`), attach it, copy
  the app out, and assess the copy with `spctl`. Expected: accepted,
  `source=Notarized Developer ID`.
- [x] **Step 3:** If Apple rejects a submission, record the log's issues
  and stop with them for the owner; nothing in this plan expects one.
  (Apple accepted both, with no issue.)

### Task 4: CI signs and notarizes on `main`

**Files:** `.github/workflows/windows-release.yml` (`macos-arm64-tests`),
`scripts/port/macos_ci_keychain.sh` (new: make, unlock and delete a
temporary keychain; import the certificate), its test in
`scripts/port/test_macos_ci_keychain.sh` or a Python test, FORK-093.

**Interfaces:**
- On a push to `main` only (`if: github.event_name != 'pull_request' &&
  github.ref == 'refs/heads/main'`), after the release tree is built:
  decode `MACOS_DEVELOPER_ID_P12` into `$RUNNER_TEMP`, import it with
  `MACOS_DEVELOPER_ID_P12_PASSWORD` into a temporary keychain with a
  random password, write `MACOS_NOTARY_KEY` to a `.p8` under
  `$RUNNER_TEMP`, package with `--identity` and `--notarize`, and delete
  the keychain and key in an `always()` step. The step limit is decision
  3's.
- On pull requests the job packages ad hoc and runs the checks as today.
- The signed job uploads `macos-arm64-player-package` (the image, its
  `SHA256SUMS`, build info and inputs) for `publish`; the unsigned
  artifact stays for pull requests.

- [x] **Step 1:** Write the keychain script and its test (it refuses
  missing variables, never echoes a value, and its cleanup is
  idempotent). Add the steps. Run `actionlint`.
- [x] **Step 2:** Push, and record the run: the import, each
  notarization's time and status, `spctl` and `stapler` on the runner,
  and the artifact. A pull request's run must show the steps skipped.
  (Run 47962588349 on c0d9a5e passed; no pull request has run since.)

### Task 5: The release carries macOS

**Files:** `.github/workflows/windows-release.yml` (`publish`),
`scripts/port/test_distribution.py`, `README.md`, `WHATS_NEW.md`,
`scripts/port/crash_reporting.md`, FORK-093, FORK-031.

**Interfaces:**
- `publish` needs `macos-arm64-tests` (decision 4), downloads
  `macos-arm64-player-package` into `dist/`, attests the image, checks
  `sha256sum -c SHA256SUMS-macos-arm64.txt`, asserts the build info
  (`ci`, not `dirty`, `aarch64`, the commit), adds a macOS install
  paragraph to the notes (open the image, drag to Applications, the ROM
  in the player's folder the no-ROM box names, macOS 11 or later on
  Apple Silicon; crash reporting on by default; no in-game updater on
  macOS yet), and releases the image, its sums, build info and inputs.
- `test_distribution.py` gains `test_publish_job_releases_macos` and the
  release count moves from 21 to 25.
- The README gains a **macOS (Apple Silicon)** line after Linux, in the
  others' form, linking `releases/latest/download/Iron-Sights-macos-arm64.dmg`.
- `WHATS_NEW.md`: "Added a macOS download for Apple Silicon Macs
  (FORK-093)", in the commit that first publishes it.

- [x] **Step 1:** Write the failing test; add the publish steps, the
  README line and the `WHATS_NEW.md` line; run `actionlint` and the test.
- [x] **Step 2:** Push, and record the release: the macOS files, the
  attestation's subjects (`gh attestation verify Iron-Sights-macos-arm64.dmg
  -R pRizz/Iron-Sights`), and that the other platforms' files are as
  before.

### Task 6: The guide and the Apple TV hand-over

**Files:** `scripts/port/macos.md`, `scripts/port/apple_tv_handover.md`
(new), `scripts/port/macos_plan.md`, FORK-093.

- `macos.md` gains "Making a release": the certificate and key, the
  secrets' names, how to sign and notarize on the Mac, how CI does it,
  and how to renew the certificate (decision 6: this guide, not a new
  file beside `linux_64bit.md`).
- `apple_tv_handover.md` says what the tvOS project inherits and what it
  does not: the 64-bit port and its rules; Apple clang's warning set and
  the link check; SDL2 2.32.10 (which supports tvOS); OpenGL is not on
  tvOS, so ANGLE over Metal or a Metal backend is that project's first
  question; no user file system, so how a player brings the ROM is its
  second; the Siri Remote and game controllers; signing through the App
  Store with provisioning profiles, not Developer ID; whether the
  sentry-native native backend works on tvOS, unmeasured; and the
  checks (`macos_harnesses.sh`, the platform cases) that do or do not
  carry over.

- [x] **Step 1:** Write both, and update the macOS plan's status table.
  Task check; commit.

### Task 7: The whole check and the owner's list

- [x] **Step 1:** After the laptop session has landed `macos/strict`
  (`git log origin/main..origin/macos/strict` empty), rebuild the macOS
  trees from clean, run MAC-002's task check, the platform check, and
  the package check and crash cases on CI's notarized image of the
  release, and `compare_win32.py` over the milestone's commits.
- [x] **Step 2:** FORK-093 "MAC-006 as built" and the status table, each
  figure named by its commit.
- [x] **Step 3:** The owner's list, about 10 minutes, on the Mac: in
  Safari, download `Iron-Sights-macos-arm64.dmg` from the latest
  release page; open it; drag the app to Applications; eject the image;
  open the app from Applications with a double click. Expected: only
  the first-open notice naming the developer, then the no-ROM box or the
  game. Put the ROM where the box says and play to the title screen. The
  owner's word that it passed closes the milestone and the macOS plan.

## What runs where

| | The Mac | CI (`macos-26`, `macos-15`) | Only a person |
|---|---|---|---|
| Ad hoc packaging and every existing check | yes | yes, every run | |
| The package run on the oldest arm64 image (`macos-15`) | | yes, every run | |
| A run on macOS 11 to 14 | | | only if someone has such a Mac |
| Developer ID signing and notarization | yes (Task 3) | yes, on `main` | |
| `spctl` and `stapler validate` | yes | yes, on `main` | |
| The release with the macOS files, attested | | yes, on `main` | |
| A browser download opened with a double click | | | yes |
| Making the certificate and key, storing the secrets | | | yes |
| Landing `macos/strict` | | | yes (the laptop) |

## What this plan does not do

- It does not sign or notarize anything on a pull request or a fork.
- It adds no entitlement and changes no game code; a measurement that
  needs one returns to the owner.
- It does not add macOS to the in-game updater (decision 5), support
  Intel Macs, or submit to the Mac App Store.
- It does not build for Apple TV; it writes what that project inherits.

## Decisions for the owner

*Accepted on 2026-12-07: 2 to 6 as recommended, and 1 as settled
below.*

1. **The oldest macOS the download supports.** *Drafted:* macOS 26.
   *The owner (2026-12-07):* widen it to something 5 to 10 years old,
   "whatever is reasonable". *Settled:* **macOS 11 Big Sur** (2020), the
   oldest an Apple Silicon Mac runs, so every Apple Silicon Mac. It
   builds with no availability warning ("macOS 11 as the oldest" above).
   Task 0 makes it the target, makes such a warning an error, and runs
   the package on `macos-15`, the oldest arm64 runner; 11 to 14 are
   checked by the compiler and linker, not run, and the notes say so. A
   fault found there is fixed, or the floor raised with a new line
   in `WHATS_NEW.md`. Older than 11 would need an Intel build, out of
   scope.
2. **What is notarized and stapled.** *Recommended:* the app and then
   the image, each stapled (two submissions). An app copied out of the
   image then opens offline on its first launch too. *Alternative:* only
   the image (one submission); the copied app needs Apple's servers on
   its first launch.
3. **How long CI waits for Apple.** *Recommended:* 30 minutes for each
   submission, after which the job fails and that push publishes
   nothing. *Alternative:* a shorter limit, or publish the other
   platforms without macOS when Apple is slow (decision 4's
   alternative).
4. **Whether a macOS failure holds back the release.** *Recommended:*
   `publish` needs `macos-arm64-tests`, as it needs each other platform,
   so every release carries all of them. *Alternative:* a separate job
   uploads the macOS files to the release afterwards, so Windows and
   Linux publish even when macOS fails, at the cost of releases without
   a macOS file.
5. **The in-game updater on macOS.** *Recommended:* not in this
   milestone; the release notes and README say a Mac player downloads
   each new build. The updater's plan already defers it to after
   MAC-006. *Alternative:* extend the updater to swap the bundle, a
   milestone of its own.
6. **Where the release guide lives.** *Recommended:* a "Making a
   release" section in `macos.md`, the macOS guide that already exists.
   *Alternative:* a new `macos_release.md` beside `linux_64bit.md`, as
   the macOS plan's milestone line words it.

**Calls made in drafting, which the owner can correct:**

- The notary credential is an App Store Connect API key (a team key with
  the Developer role), not an Apple ID with an app-specific password: a
  key belongs to the team, not a person, and can be revoked alone.
- The secrets are named `MACOS_DEVELOPER_ID_P12` (the certificate and its
  private key, exported as `.p12`, base64), `MACOS_DEVELOPER_ID_P12_PASSWORD`,
  `MACOS_NOTARY_KEY_ID`, `MACOS_NOTARY_ISSUER_ID` and `MACOS_NOTARY_KEY`
  (the `.p8` file's text).
- The image keeps its name, `Iron-Sights-macos-arm64.dmg`, and the
  bundle identifier `io.github.prizz.iron-sights`.

**Needed from you:**

1. A **Developer ID Application** certificate. In Xcode: Settings >
   Accounts > your team > Manage Certificates > + > Developer ID
   Application. It lands in this Mac's keychain, which Task 3 uses.
   Then export it with its private key from Keychain Access as a `.p12`
   with a password of your choosing, for CI.
2. An **App Store Connect API key**: App Store Connect > Users and
   Access > Integrations > Team Keys > +, with the Developer role. Note
   its Key ID and the Issuer ID, and download the `.p8` (Apple lets you
   download it once).
3. On this Mac, a `notarytool` profile from that key, so a session can
   notarize without seeing it:
   `xcrun notarytool store-credentials iron-sights --key <path to .p8> --key-id <Key ID> --issuer <Issuer ID>`.
4. The five GitHub secrets above, set by you (Settings > Secrets and
   variables > Actions, or `gh secret set`).
5. The laptop session for `macos/strict` (99cc8ea), before Task 7.
   *Done on 2026-12-07.*
