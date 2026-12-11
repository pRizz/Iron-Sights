# TV-004 On the Owner's Apple TV Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Status:** Drafted on 2026-12-09 from measurements on the owner's Mac
and Apple TV at `main` 0d4940e; the four
[decisions](#decisions-for-the-owner) accepted as recommended the same
day; executed natively. Done on 2026-12-11: landed through the laptop,
and the task check passed on `main` at d52bf4d8.

**Goal:** The game installs from the owner's Mac onto the owner's Apple
TV, signed with the owner's team, and is played there to a mission with a
DualSense and with the Siri Remote; its frame time at 4K and 1080p is
measured, the 20 missions run on the device, and every point TV-003 left
to a device is seen or fixed (the parent plan's verification 3).

**Architecture:** `tvos_build.py` gains the device half of what it does
for the simulator. `profile` has Xcode make a tvOS development profile
for the Apple TV through `xcodebuild -allowProvisioningUpdates` on a
small project kept in the repository; `app --sdk appletvos` signs with
the owner's Apple Development identity, the profile and the entitlements
it grants. A new `tvos_device.py` wraps `xcrun devicectl` (install,
launch with variables, copy files out of the app's container,
screenshot, uninstall), each call with a deadline. `install` puts the
owner's copy on the Apple TV with the ROM, over any earlier one so its
saves stay; automated runs use a second bundle identifier, uninstalled
after each run. The device's findings are fixed in the task that finds
them, under `GE_TVOS` or the strict branch as TV-003 did.

**Tech Stack:** Python 3 standard library, `xcrun devicectl`,
`xcodebuild`, `codesign`, `security cms`; C and Objective-C (Apple clang,
Xcode 27.2, the tvOS 27.2 SDK); SDL2 2.32.10 with the scene patch.

**Spec:** [apple_tv_plan.md](apple_tv_plan.md): "Goals" 1, 3 and 5,
"Constraints", "Design" (Signing and installing), verification 3 and the
device halves of 4 to 6, milestone TV-004, its accepted decisions (1:
self-build only; 2: OpenGL ES 3, ANGLE the fallback; 4: the ROM copied
into the app on the builder's Mac) and "Needed from the owner". Read it
first, then [TV-003's plan](apple_tv_tv_003.md) (its hand-over list in
the milestone table, "Landing", the task check), FORK-123's TV-002 Task 6
notes (the pictures near the camera), `AGENTS.md` ("Input idioms", "Load
before play", "Render performance") and
[the 64-bit rules](native_64bit_rules.md): "macOS trees and checks".

## What was measured for this plan (2026-12-09, `main` at 0d4940e)

On the owner's Mac (macOS 27.2, Xcode 27.2 27B52, the tvOS 27.2 SDK).
Read-only queries; nothing was installed, signed or launched on the
Apple TV.

1. **The Apple TV.** `xcrun devicectl list devices`: "Apple TV 4K",
   AppleTV14,1 (the third generation, A2843), `connected`, paired over
   the local network with its tunnel connected. Its details: tvOS 27.2.1
   (24K157), Developer Mode `enabled`, developer disk image services
   available (so Xcode 27.2 can install on 27.2.1), 128 GB. Its one
   display, `TVOut`, is 3840 x 2160, scale 1; the television was off
   (backlight off). The app is not installed.
2. **Signing.** The login keychain has an "Apple Development" identity
   and a "Developer ID Application" identity for the owner's team (names
   and SHA-1s only were read). Xcode's profile folder
   (`~/Library/Developer/Xcode/UserData/Provisioning Profiles`) holds
   three profiles: a Mac App Store one and two Xcode-managed iOS team
   profiles (one wildcard), for iOS and visionOS only, none listing the
   Apple TV. No profile covers tvOS. Xcode has a developer account
   (`DVTDeveloperAccountManagerAppleIDLists` present, values not read).
3. **`devicectl`** (Xcode 27.2) has what a harness needs: `device
   install app`; `device process launch` with `--console`,
   `--terminate-existing` and variables through `DEVICECTL_CHILD_*`;
   `device copy from` and `copy to` with `--domain-type
   appDataContainer`; `device capture screenshot`; `device uninstall
   app`; `device info apps`. It cannot press the remote's buttons: input
   on the device needs the owner's hands.
4. **What the game already does on tvOS** (TV-002, TV-003): the root is
   `Library/Caches/Iron Sights/` and is the working folder
   (`port/src/main.c:1079`), so relative paths in harness variables
   (`GE_BENCH`, `GE_INPUTREC`, screenshots) land in the root, where
   `copy from` reaches them. The game writes no log file on Apple
   platforms: its console is stderr.
5. **A harness gap found in TV-003's download walk.** On tvOS the icon
   stage runs in the game's own process whenever there is no icon cache
   (`weapon_cache.cpp:427`, `inProcess` true on tvOS), and so in a
   harness run too: a `GE_STAGE=dam` run played the icon stage's Dam and
   then went to the title. The mission smoke counts a run as passed when
   its log has `GE_STAGE direct launch:` and the frame limit
   (`audit_buffers.py:195`), which such a run also prints; whether the
   simulator's 20 `PASS` played each mission is to be checked (Task 3).
6. **The benchmark.** `GE_BENCH=<file>` writes one row a frame
   (`port/src/port_bench.c`); `bench_metrics.parse_log` and
   `frame_metrics` read it; `bench_plan.run_env` gives a scenario's
   variables and `bench_plan.route_text` its route. `[display] low_res`
   renders levels, never the menus, at 240, 480, 720 or 1080 lines
   scaled to the window; `GE_LOWRES` overrides it (`0` is native;
   `video.c:5395`).

## What TV-004 owns, and what it leaves

It owns verification 3 on the owner's Apple TV, the device halves of 4
(the store across a purge, its limit) and 6 (no ROM left by an automated
run), signing and `install`, and TV-003's hand-over list: Menu reaching
the Home screen, the remote's Select on an alert, the touch surface on
sheets, which device takes player 1, the in-process icon stage, a purge
while suspended, the store's limit and the writable folders, a mission
drawn with the HD pack; and TV-002's: the pictures near the camera and
the drawn play sets. It leaves to TV-005 the builder's guide, CI and the
ROM check over artifacts.

## Landing

Tasks 1, 2, 4 (but for a fix under `port/fast3d/`), 5, 6 and 7 commit on
`main` from the checkout. Task 3's `weapon_cache.cpp` edit, and any Task
4 fix under `port/fast3d/` or in `STRICT_FILES`, go on `tvos/strict` in
`W` (`/Users/peterryszkiewicz/Repos/Iron-Sights-tvos-strict`), with
`main` merged in before each strict commit, as TV-003's "Landing"; Task 8
hands the branch to the laptop.

## Global Constraints

- **One guard**, as TV-003: `GE_TVOS` in shared C and C++, `defined(__APPLE__)
  && TARGET_OS_TV` under `port/fast3d/`. macOS objects of an edited shared
  file disassemble the same, and `compare_win32.py commits HEAD WORKTREE`
  exits 0 before every commit touching a shared file or `CMakeLists.txt`.
- **Device findings.** A fault the device shows is fixed in the task that
  finds it, its test first where a host test can show it, and its ruling
  in the ledger. A fix that would change another build, needs a new
  setting, or would take more than a task's work is recorded in FORK-123
  and brought to the owner; it does not start without their say.
- **No ROM leaves the builder's Mac but for the builder's own Apple TV.**
  `app` refuses a ROM; only `install` and the device runs put it in a
  copy made under `build/tvos/stage/`, deleted when the install returns,
  also after a failure. An automated run's app is uninstalled before the
  command returns, and `devicectl device info apps` shows it gone.
- **The owner's copy is left alone by automated runs:** they use the
  check bundle identifier (decision 2), never `io.github.prizz.iron-sights`.
- **No secret is read.** Tools read identity names, SHA-1s and a
  profile's name, platforms, app identifier, expiry, device list and
  entitlements; never a private key, a password or an account's token.
  A keychain prompt for `codesign` is the owner's to answer.
- **Deadlines.** Every `devicectl`, `xcodebuild` and `codesign` call has a
  timeout and fails naming what it waited for (global `CLAUDE.md`,
  "Bounded Waits").
- **Every commit updates FORK-123.** No `WHATS_NEW.md` line: no build is
  shipped for tvOS. Commits touching `src/`, `port/` or `include/` end
  with `Changelog: none`; messages end with `Co-Authored-By: Claude Opus
  5.5 <noreply@anthropic.com>`. Never `--no-verify`. Direct to `main`.
- Python uses the standard library only. Run output lives under
  `build/tvos/` and is deleted before each push.

### Task check

Every task ends by running what exists of this, recording the results in
FORK-123. `ROM` is the ROM's path; `TV` the Apple TV's UDID.

```bash
# 1. TV-003's task check (the build/tvos/check/check.sh steps, kept in the
#    checkout as TV-003's step 3 ran them; in W for strict commits).
# 2. The tests this plan adds or extends.
python3 scripts/port/test_tvos_build.py
python3 scripts/port/test_tvos_device.py
python3 scripts/port/test_audit_buffers.py
# 3. On the Apple TV (from Task 2): the check app to the title and back.
python3 scripts/port/tvos_build.py app --sdk appletvos --check
python3 scripts/port/tvos_build.py device-run --rom "$ROM" --device "$TV" --seconds 60
```

Expected: step 1 as in TV-003 (about 35 minutes, the smoke most of it);
step 2 every test passes; step 3 prints the GPU's `GL_RENDERER`, saves
`build/tvos/device-run/shot.png`, and ends `uninstalled; no check app left`
(about 3 minutes).

## Review Focus

1. **The owner's saves lost to a check.** An automated run that installs
   or uninstalls under the owner's bundle identifier deletes their saves
   and settings with it (uninstalling removes the preferences). Expected:
   every device run uses the check identifier; `test_tvos_device.py`'s
   `runs_never_touch_owner_copy` pins that no command a run builds names
   `io.github.prizz.iron-sights` without the check suffix.
2. **A ROM left on the Mac or the device.** A failed sign, install or
   launch must not leave the staged copy, or the check app with its ROM.
   Expected: `staged_copy_removed_when_signing_fails` and
   `check_app_uninstalled_after_failed_launch` pass, and step 3 of the
   task check ends with the check app gone.
3. **A harness run taken over by the icon stage.** Expected: a run with
   `GE_STAGE` plays that stage on tvOS, and the smoke fails a run whose
   log shows the in-process icon stage; `test_audit_buffers.py`'s
   `icon_stage_run_fails` pins it.
4. **An expired or wrong profile.** A profile for another platform, app
   identifier or device, or past its date, would install nothing or fail
   on the device with an unhelpful error. Expected: `choose_profile`
   refuses it naming why; `choose_profile_refuses_expired`,
   `..._other_platform`, `..._device_missing` pin it.
5. **A device call that never returns.** A sleeping television or a lost
   network can stall `devicectl`. Expected: each call has a deadline and
   the error names the call and the device; `devicectl_timeout_names_call`
   pins it.

---

### Task 1: Signing for the Apple TV

**Files:**
- Create: `scripts/port/tvos/profile/Profile.xcodeproj/project.pbxproj`,
  `scripts/port/tvos/profile/Profile/main.m`,
  `scripts/port/tvos/profile/Profile/Info.plist`
- Modify: `scripts/port/tvos_build.py`, `scripts/port/test_tvos_build.py`

**Interfaces:**
- Produces: `CHECK_SUFFIX = ".check"`; `check_id(bundle_id: str) -> str`;
  `choose_profile(profiles: list[dict], bundle_id: str, team: str,
  device: str, now: datetime) -> dict` (raises `ValueError` naming the
  reason); `read_profile(path: Path) -> dict` (`security cms -D`);
  `entitlements(profile: dict) -> dict`; `sign(bundle: Path, identity:
  str, profile_path: Path) -> None`; `app(tree, sdk, maybe_bundle_id,
  output, check=False) -> Path`, signing for `appletvos`.

- [x] **Step 1: Write the failing tests** in `test_tvos_build.py`, with
  profile dictionaries built in the test (no profile file needed):
  `choose_profile_picks_tvos_profile_listing_device` (a tvOS profile
  whose `Entitlements["application-identifier"]` is `TEAM.` + the bundle
  identifier, `ProvisionedDevices` holding the device, future
  `ExpirationDate`, is chosen over an iOS one);
  `choose_profile_refuses_expired`, `choose_profile_refuses_other_platform`,
  `choose_profile_refuses_device_missing` (each `ValueError` naming
  "expired", "tvOS" or the device); `choose_profile_accepts_wildcard`
  (`TEAM.*`); `entitlements_from_profile` (keeps
  `application-identifier`, `com.apple.developer.team-identifier`,
  `get-task-allow`; drops nothing it grants);
  `check_id_appends_suffix` (`io.github.prizz.iron-sights.check`);
  `app_signs_device_bundle` (with `run` replaced by a recorder: `codesign
  --force --sign <identity> --entitlements <file> --timestamp=none` and
  `embedded.mobileprovision` copied into the bundle);
  `staged_copy_removed_when_signing_fails`.
- [x] **Step 2:** Run `python3 scripts/port/test_tvos_build.py`.
  Expected: the new cases fail (names undefined).
- [x] **Step 3: The profile project.** A minimal tvOS app project
  (Objective-C `main.m` calling `UIApplicationMain`, deployment target
  17.0, automatic signing) whose `PRODUCT_BUNDLE_IDENTIFIER` and
  `DEVELOPMENT_TEAM` come from the command line. `tvos_build.py profile
  --device TV [--bundle-id ID] [--check]` runs, with a 300 s deadline:
  `xcodebuild -project scripts/port/tvos/profile/Profile.xcodeproj
  -scheme Profile -destination id=TV -allowProvisioningUpdates
  -allowProvisioningDeviceRegistration DEVELOPMENT_TEAM=<team>
  PRODUCT_BUNDLE_IDENTIFIER=<id> SYMROOT=build/tvos/profile build`, the
  team taken from the Apple Development identity's name; then prints the
  chosen profile's name, platforms and expiry. Nothing is installed.
- [x] **Step 4: Signing.** `app --sdk appletvos` stops refusing; it finds
  the identity (`security find-identity -v -p codesigning`, the one
  "Apple Development" line, else an error naming the count), chooses the
  profile from Xcode's folder, copies it to `embedded.mobileprovision`,
  writes its entitlements beside the bundle and signs. `--check` sets the
  check identifier. `stage()` signs its copy the same way for
  `appletvos`, after the ROM is in, and ad hoc for the simulator as now.
- [x] **Step 5:** Run the tests. Expected: all pass, the old ones too.
- [x] **Step 6: On the Mac and the Apple TV.** `profile --device TV` and
  `profile --device TV --check`. Expected: two tvOS profiles listing the
  Apple TV (Xcode registers it on the first). Then `app --sdk appletvos`
  and `app --sdk appletvos --check`: `codesign --verify --deep --strict`
  passes on both. If `codesign` asks for the keychain, the owner answers.
- [x] **Step 7:** Task check steps 1 and 2; FORK-123 (the profiles'
  names and expiry, not their contents); commit; push.

As done (2026-12-09): `profile` made Xcode register the Apple TV and
make one wildcard profile, "tvOS Team Provisioning Profile: *" (tvOS,
expiring 2027-12-10), which serves both identifiers, so the plan's two
profiles are one. The team is the certificate's organizational unit:
an Apple Development name's parenthesis is the member's identifier,
not the team's. Both apps verify (`codesign --verify --deep --strict`)
with no keychain prompt. The project needed `CLANG_ENABLE_MODULES` to
link UIKit. Ruling: the signing went into a new `tvos_sign.py`
(tests in `test_tvos_sign.py`, run by CI's tests job) to keep
`tvos_build.py` and its test under the 628-line limit; the full task
check waits for a task that changes a game file.

### Task 2: Install and the device runner

**Files:**
- Create: `scripts/port/tvos_device.py`, `scripts/port/test_tvos_device.py`
- Modify: `scripts/port/tvos_build.py`, `scripts/port/test_tvos_build.py`,
  `port/src/port_tvos.m`, `.github/workflows/windows-release.yml` (the
  tests job runs `test_tvos_device.py` beside `test_tvos_build.py`)

**Interfaces:**
- Consumes: Task 1's `app`, `sign`, `check_id`; TV-003's `stage`,
  `refuse_rom`, `rom_sized_files`.
- Produces, in `tvos_device.py`: `DEVICECTL_SECONDS = 120`;
  `devicectl(*arguments, timeout=DEVICECTL_SECONDS) -> str` (raises
  `DeviceError` naming the call and the device on a non-zero exit or the
  deadline); `install(device, bundle)`; `launch(device, bundle_id, env:
  dict, console: Path, seconds: float) -> int` (variables as
  `DEVICECTL_CHILD_*`, `--terminate-existing --console`, ends the app
  after SECONDS); `copy_from(device, bundle_id, source: str, destination:
  Path)` (`appDataContainer`); `copy_to(...)`; `screenshot(device,
  destination: Path)`; `uninstall(device, bundle_id)`;
  `installed(device) -> set[str]`. In `tvos_build.py`: `install(bundle,
  rom, device)` and `device_run(bundle, rom, device, seconds, env) ->
  Path`.
- Produces, in `port_tvos.m`: `GE_TVOS_LOG=<name>` appends stderr to
  `<root>/<name>` (a harness variable; nothing else changes).

- [x] **Step 1: Write the failing tests** in `test_tvos_device.py`, with
  `subprocess.run` replaced by a recorder: `launch_passes_child_variables`
  (`DEVICECTL_CHILD_GE_FRAMES=600` in the environment, the bundle
  identifier last); `devicectl_timeout_names_call`;
  `runs_never_touch_owner_copy` (every command `device_run` builds names
  the check identifier); `check_app_uninstalled_after_failed_launch`
  (a launch that raises still uninstalls and checks `installed`);
  `installed_parses_apps` (from `devicectl device info apps
  --json-output` text kept in the test). In `test_tvos_build.py`:
  `install_keeps_owner_data` (`install` never uninstalls first).
- [x] **Step 2:** Run both test files. Expected: the new cases fail.
- [x] **Step 3:** Implement `tvos_device.py` and `GE_TVOS_LOG` (in
  `port_tvos.m`, before the game's first log line, with `freopen(...,
  "a", stderr)` and a `ge: log: ...` line naming the file).
- [x] **Step 4: `install --rom ROM --device TV`** builds nothing: it
  stages the owner's app (`app --sdk appletvos` output) with the ROM,
  installs it over any earlier copy (its container, and so its saves,
  stay), removes the staged copy and checks `rom_sized_files` of
  `build/tvos/stage` is empty. **`device-run --rom ROM --device TV
  [--seconds 60] [--env K=V ...]`** stages the check app, installs it,
  launches it with `GE_TVOS_LOG=device.log`, crash reports sent nowhere
  and the given variables, saves a screenshot to
  `build/tvos/device-run/shot.png` at SECONDS, copies `device.log` and any
  file named by `--fetch` from the root to `build/tvos/device-run/`,
  uninstalls, and prints `uninstalled; no check app left` once
  `installed` lacks it.
- [x] **Step 5:** Run the tests. Expected: all pass.
- [x] **Step 6: On the Apple TV.** Task check step 3. Expected: the log
  has `GL_RENDERER` naming the Apple GPU (not "Apple Software
  Renderer"), the root inside the app's `Library/Caches`, the ROM read
  from the bundle; the screenshot shows the title or the intro. Then
  `install --rom ROM --device TV`: the app's icon is on the Home screen
  (a `devicectl` screenshot of it, with the owner's leave if the
  television shows anything of theirs).
- [x] **Step 7:** Task check; FORK-123; commit; push.

Steps 1 to 6 as done (2026-12-09): the first run on the Apple TV read
the ROM from the app's bundle, made its root in the app's
`Library/Caches`, opened OpenGL ES 3.0 on the "Apple A15 GPU" (`GL:
version: OpenGL ES 3.0 Metal - 105`) with a 3840 x 2160 drawable at 60
Hz, prepared the 38 weapon icons in process in 7,739 ms (the simulator's
stage gives up), and was in the intro's cast roll at 60 s; the check app
was uninstalled with its data. The owner's copy is installed and stays.
Rulings: `GE_TVOS_LOG` names a file in the app's `Library/Caches`, not
the root, so it opens before the root and holds the root's and the
store's lines; the GL lines go to stdout, which `--console` keeps in
`console.log`; the install was confirmed by `devicectl`'s list of apps,
not a screenshot of the owner's Home screen, which the owner sees at
Task 7; `install_keeps_owner_data` is in `test_tvos_device.py`, beside
the fake `devicectl` it uses.
Found by the task check: the plan's run folder, `build/tvos/device`,
is TV-001's headless tree for the Apple TV, and the first run emptied
it; the runner now writes `build/tvos/device-run/` and deletes only its
own files there (`test_device_run_keeps_other_files_in_its_folder`,
`test_device_run_folder_is_not_a_build_tree`), and the tree was
configured again.

### Task 3: Harness runs reach their stage

**Files:**
- Modify: `scripts/port/audit_buffers.py`, `scripts/port/test_audit_buffers.py`
  (on `main`); `port/fast3d/weapon_cache.cpp` (on `tvos/strict`)

**Interfaces:**
- Produces: `ICON_STAGE_LINE = 'ge: icons: preparing in process'`; the
  smoke's verdict fails a run whose log has it, with the reason "icon
  stage took the run".

- [x] **Step 1: Write the failing test** `icon_stage_run_fails` in
  `test_audit_buffers.py`: a log with `GE_STAGE direct launch:`, the
  frame limit and `ge: icons: preparing in process before the title`
  gives `: FAIL (icon stage took the run)`.
- [x] **Step 2:** Run it. Expected: FAIL (the run is passed today).
- [x] **Step 3:** The verdict in `audit_buffers.py` checks the line.
- [x] **Step 4:** Run the test file. Expected: all pass.
- [x] **Step 5: Was the simulator's smoke real?** Rerun TV-003's smoke
  step (`SMOKE=1` of the task check) and read each mission's log.
  Expected: recorded in FORK-123 either way; a mission the icon stage
  took fails now.
- [x] **Step 6: On `tvos/strict`.** In `weapon_cache.cpp`'s tvOS branch,
  `inProcess` becomes true unless the run is `diagnostic` and sets none
  of `GE_ICON_STAGE`, `GE_ICON_CACHE_FORCE` and
  `GE_ICON_CACHE_BACKGROUND` (tvOS has no worker, so those still prepare
  in process), so a harness run on tvOS skips the icons as other
  platforms' harness runs do, and a player's run still makes them before
  the title. Expected:
  the smoke's 20 missions `PASS` in the simulator with no
  `ge: icons: preparing` line; a `run` with no variables still shows it.
- [ ] **Step 7:** Task check (in `W` for step 6); FORK-123; commit each
  side; push both.

Steps 1 to 6 as done (2026-12-09): the verdict is now
`audit_buffers.mission_verdict(status, text, frames, timeout, video)`,
which Task 6 reuses. Rerun on `main` (TV-003's simulator build plus Task
2), the smoke's 20 missions all fail "icon stage took the run": each
log shows the icon stage before the mission (in the simulator it gives
up after about 6 s), so TV-003's 20 `PASS` in the simulator, from its
Task 9 on, did not show that each mission played. From `W` with the
`weapon_cache.cpp` change, the same smoke gave 20 `PASS` and no log has
`ge: icons: preparing`. That a player's run still makes the icons is
seen on the device at Task 4 step 2.

### Task 4: First look on the device

**Files:**
- Modify: whatever a finding's fix needs (Global Constraints, "Device
  findings"); `fork_changes/FORK-123.md`
- Scratch only: a storage probe app (not committed)

**Interfaces:**
- Consumes: Task 2's `device_run` with `--env` and `--fetch`; Task 3's
  icon change (built from `W` until `tvos/strict` reaches `main`, since
  without it the icon stage takes every harness run).

- [x] **Step 1: The pictures near the camera.** For each case FORK-123's
  TV-002 Task 6 notes name (Surface, Surface 2, Streets, the walk, Bunker
  2, Silo, Depot, Train, Temple with four players), `device-run` with the
  variables `lp64_equiv.py` gives that drawn case, its input files pushed
  by `copy_to` into the root, and its picture 1200 fetched. Expected:
  each read beside the macOS video build's picture 1200 of the same
  case; the near polygons drawn whole on the GPU. If not, the fault is a
  device finding.
- [x] **Step 2: The icon stage.** `device-run` with no harness variables
  and `--seconds 120`. Expected: the log's `ge: icons:` lines end in a
  validated cache of 38 icons, and the time it took.
- [x] **Step 3: The writable folders.** A scratch probe app (the check
  identifier, built outside the repository, signed by Task 1's `sign`)
  tries to create, write, read back and delete a file in `Documents`,
  `Library/Application Support`, `Library/Preferences`, `Library/Caches`
  and `tmp`, and logs each result. Expected: recorded in FORK-123 and in
  `apple_tv_storage_research.md`'s table (the "needs a device probe"
  rows).
- [x] **Step 4:** Each finding fixed or brought to the owner per Global
  Constraints; task check; FORK-123; commit; push (a strict fix on
  `tvos/strict` in `W`).

  As done (2026-12-10): the drawn cases needed `--push` (route and
  `midas.ini`) and the Siri Remote hidden from a replayed route, which
  `device-run` now does; all nine matched the macOS views with the near
  geometry whole. The icon stage gave 38 icons in 7,704 ms. The probe
  ran from `main()` (tvOS 27 starts no app delegate without a scene
  manifest): `Documents` and `Application Support` refused,
  `Preferences`, `Caches` and `tmp` took a file.

### Task 5: Storage on the device

**Files:**
- Modify: `port/src/port_tvos_store.m`, `port/include/port_tvos_store.h`,
  `scripts/port/test_tvos_store.m`, `scripts/port/tvos_build.py`
  (`check-storage --device`), `scripts/port/test_tvos_build.py`

**Interfaces:**
- Produces: the store logs `ge: store: the system warned at its limit`
  when `NSUserDefaultsSizeLimitExceededNotification` arrives, and
  reports it through `int portTvosStoreLimitWarned(void)`;
  `GE_TVOS_PURGE=start|resume` (harness only) empties the root's files
  before the store's restore at start, or on the next return to the
  foreground.

- [x] **Step 1: Write the failing tests** in `test_tvos_store.m`:
  `limit_notification_is_logged` (posting the notification sets
  `portTvosStoreLimitWarned`); `purge_on_resume_restores` (with
  `GE_TVOS_PURGE=resume`, a foreground event empties the root and the
  next scan restores every stored file). In `test_tvos_build.py`:
  `check_storage_on_device_uses_check_app`.
- [x] **Step 2:** Run `bash scripts/port/test_tvos_store.sh` and the
  build test. Expected: the new cases fail.
- [x] **Step 3:** Implement both in `port_tvos_store.m` (under 500
  lines) and `check-storage --device TV`: the check app run 600 frames
  with a marker file, then again with `GE_TVOS_PURGE=start`, then once
  backgrounded and resumed with `GE_TVOS_PURGE=resume` by launching
  Settings (`com.apple.TVSettings`) over it and the check app again.
- [x] **Step 4:** Run the tests. Expected: all pass.
- [x] **Step 5: On the Apple TV.** `check-storage --rom ROM --device TV`.
  Expected: `OK: restored N files` after each purge; the store's size
  printed; no limit warning.
- [x] **Step 6:** Task check; FORK-123; commit; push.

  As done (2026-12-10): the device sequence is `tvos_device_storage.py`,
  since `tvos_build.py` is near the file-length limit, and its tests are
  `test_tvos_device_storage.py`; `--device` runs on
  the Apple TV when it has a device UDID's form. The purges take the
  stored files and the marker, not the bundle's default files. On the
  Apple TV: 3 files restored after the purge at start, 5 after the purge
  on resuming, the store 2,619 bytes, no limit warning.

### Task 6: Frame time and the 20 missions on the device

**Files:**
- Modify: `scripts/port/tvos_build.py`, `scripts/port/test_tvos_build.py`

**Interfaces:**
- Consumes: Task 2's `device_run`; `bench_plan.run_env`,
  `bench_plan.route_text`, `bench_metrics.parse_log`,
  `bench_metrics.frame_metrics`; `audit_buffers`'s verdict (Task 3).
- Produces: `device-bench --rom ROM --device TV [--lowres 0|1080]` and
  `device-smoke --rom ROM --device TV` (decision 3).

- [x] **Step 1: Write the failing tests** in `test_tvos_build.py`:
  `device_bench_pushes_route_and_fetches_log` (the route copied into the
  root, `GE_BENCH=bench.csv`, `GE_INPUTREC=route.rec`, `bench.csv`
  fetched); `device_smoke_runs_each_mission` (20 launches, each with
  `GE_STAGE`, `GE_FRAMES=10000`, `GE_SEED=1`, the smoke's cheats, and the
  verdict of Task 3 applied to each fetched log).
- [x] **Step 2:** Run it. Expected: the new cases fail.
- [x] **Step 3:** Implement both. One check-app install serves a whole
  command; it is uninstalled at the end, after a failure too.
- [x] **Step 4:** Run the tests. Expected: all pass.
- [x] **Step 5: On the Apple TV.** `device-bench` for the three smoke
  scenarios (`cradle-fight`, `dam-walk`, `temple-4p`), three repeats, at
  `--lowres 0` (4K) and `--lowres 1080`. Expected: each run's median and
  99th percentile frame time and frames over 16.7 ms, in FORK-123.
  Decision 4 applies the result. Then `device-smoke`. Expected: 20
  `PASS`, its time recorded.
- [x] **Step 6:** Task check; FORK-123; commit; push.
  As done (2026-12-10): the sequences are `tvos_device_bench.py` with
  tests in `test_tvos_device_bench.py`; the route replays with
  `GE_INPUTPLAY`, not `GE_INPUTREC`. At 4K the medians were 47.5, 62.8
  and 109.1 ms; at 1080 17.1, 16.9 and 30.1 ms, with 7.1 % and 36.4 %
  of single-player frames over 20 ms, so decision 4's rule was not met;
  the owner chose 1080, tvOS's `low_res` default since. The
  smoke: 20 of 20 `PASS` in 1,703 s.

### Task 7: The owner's session at the television

**Files:**
- Modify: `fork_changes/FORK-123.md`, this plan; any fix a finding needs

The owner plays; the session watches the console (`devicectl ... launch
--console` of the owner's copy, `GE_TVOS_LOG` off) and takes
screenshots. About 30 minutes. Each line is seen or a finding.

- [x] **Step 1: The DualSense.** Paired in Settings > Remotes and
  Devices. From the title to a mission (Dam), fire, aim, open the watch,
  quit to the menu. Expected: player 1 is the DualSense; prompts name
  its buttons.
- [x] **Step 2: The remote alone** (controller off): the Files screen,
  a mission started, moved and fired with the touch surface and click,
  the watch with Play/Pause, back out with Menu. Expected: every screen
  left; the console shows how the real remote opened through SDL (TV-003
  Task 5 made a virtual remote after its first key); a sheet's rows
  reached with the touch surface (how precisely,
  recorded).
- [x] **Step 3: Menu to the Home screen** from the idle Files screen and
  from the title. Expected: the Home screen; the game resumes where it
  was when opened again, the watch open if it was in play.
- [x] **Step 4: An alert answered with the remote's Select** (the owner's
  copy launched once with `GE_DATA_ROOT=/System`, read-only, which forces
  the settings box). Expected: Select closes it.
- [x] **Step 5: Who is player 1** with the remote and the DualSense both
  on, each order of waking. Expected: the DualSense, or a finding (left
  open by TV-003).
- [x] **Step 6: Leave in a mission and come back** after ten minutes on
  the Home screen. Expected: the watch is open, the save is there.
- [x] **Step 7: The downloads on the device.** Enhanced Fonts and HD
  Textures downloaded with the remote's Select (the owner's press is the
  consent), then Dam played with the pack. Expected: both sheets say
  Installed, the text and textures change, no `ge: late load` line.
- [x] **Step 8:** FORK-123 (the session's lines, seen or not); fixes per
  Global Constraints; commit; push.

As done (2026-12-10): every step was seen or recorded as a finding, with
four fixes the owner tried at the television (the remote's touch and
ring, its Auto-Aim, player 1 on connect) and the controller files
refreshed on an update; FORK-123's Task 7 paragraph has each line,
including the two late HD uploads in Dam and the prompts left unconfirmed.

### Task 8: The close and the hand-over

**Files:**
- Modify: `scripts/port/apple_tv_plan.md` (the TV-004 row, "Needed from
  the owner"), `fork_changes/FORK-123.md`, `scripts/port/tvos_build.py`'s
  docstring (the device commands), this plan

- [x] **Step 1:** The full task check from clean tvOS trees in the
  checkout, and in `W` if the branch has commits; CI dispatched on
  `tvos/strict` if it has.
- [x] **Step 2:** If `tvos/strict` has commits: the laptop's list, as
  TV-003's (merge `main`, `worktree_build.py`, `hand_gallery.py generate`
  and `verify`, commit, fast-forward `main`, push). The row says "Ready
  for the laptop" until then. Added 2026-12-10, before the fast-forward:
  the branch also holds the Enhanced Fonts download ten at once (FORK-052)
  and Hip-Fire Arms on by default (FORK-075); the regenerated gallery
  should change no image, and Hip-Fire Arms owes the smoke benchmark and a
  profile, `main` before against the branch after, with
  `--env GE_SPAWNWEAPON=rcp90` so the routes hold an SMG at the hip; its
  figures go in FORK-075. Added 2026-12-11: the icon stage drawn off screen
  behind a progress screen (FORK-019) is on the branch too, its benchmark
  and load audit taken on the Mac; the gallery may change its weapon
  icons, which the laptop reviews.
  *As done (2026-12-11, the laptop):* `main` merged; the gallery
  regenerated with no image changed, weapon icons included, and verified.
  `GE_SPAWNWEAPON` only drops props, so `GE_BENCH_WEAPON` (FORK-085) was
  added and Hip-Fire Arms measured off against on with the ZMG: about
  0.4 to 0.6 ms a frame, most of it `portWardrobeBuildGrip` rebuilding
  the arm each frame, recorded in FORK-075 as its price. Committed on the
  branch and fast-forwarded onto `main`: the landing commit is "TV-004
  Task 8: the laptop's gallery and Hip-Fire Arms' benchmark, tvos/strict
  lands on main (FORK-123)".
- [x] **Step 3:** On `main`, the task check again; the row says Done with
  verification 3's evidence and the hand-over to TV-005.
  *As done (2026-12-11):* every step passed at `main` d52bf4d8 (FORK-123,
  "TV-004 Task 8 step 3"); CI on `main` green at cafb26bf.

## What this plan does not do

- Give the app to anyone, or sign for any device but the owner's
  (decision 1 of the parent plan).
- ANGLE: it is the fallback only if the device refuses OpenGL ES 3.
- Write the builder's guide or CI's tvOS job (TV-005).
- Sync saves through iCloud, or back them up off the device.
- Use the DualSense's touchpad, light bar or adaptive triggers.

## Decisions for the owner

Accepted by the owner on 2026-12-09: all four as recommended.

1. **How the tvOS profile is made.** No profile covers tvOS or the Apple
   TV. *Recommended:* `tvos_build.py profile`, which has Xcode register
   the Apple TV and make the profile through `xcodebuild
   -allowProvisioningUpdates` on a small project in the repository,
   using the account already in Xcode; it renews a profile the same way
   when it expires, and a second builder runs the same command.
   *Alternatives:* the owner makes it once a year in Xcode by hand (a new
   tvOS app with the bundle identifier, run once on the Apple TV); or the
   App Store Connect API, which needs an Admin key the tool would read.
2. **The owner's copy and the checks' copy.** Uninstalling an app on
   tvOS deletes its saves and settings. *Recommended:* the owner's copy
   (`io.github.prizz.iron-sights`) is installed by `install`, over any
   earlier one, and never uninstalled by a tool; automated runs use
   `io.github.prizz.iron-sights.check`, uninstalled after each run with
   its ROM and data. Both copies' icons look alike; the check copy is
   only there during a run. *Alternatives:* one identifier for both, runs
   installing over the owner's copy and never uninstalling (runs see the
   owner's settings and may change them); or one identifier with
   uninstalls (the owner's saves go at each run).
3. **The 20 missions on the device.** *Recommended:* `device-smoke`, the
   simulator's smoke as launches of the check app (about 20 to 40
   minutes), and `device-bench` for frame time; the drawn play sets read
   as Task 4's pictures. *Alternative:* frame time and the owner's session
   only, the simulator's smoke standing for the missions.
4. **If 4K cannot keep 60 frames a second.** The Resolution row is hidden
   on tvOS (TV-003 Task 7). *Recommended:* if any of the three bench
   scenarios at `--lowres 0` has more than 1 % of frames over 16.7 ms
   and `--lowres 1080` keeps every one under 1 %, tvOS's default
   `[display] low_res` becomes 1080 (levels drawn at 1080 lines and
   scaled to 4K; the menus stay native), the key still settable in
   `midas.ini`; recorded with the figures. *Alternatives:* the Resolution
   row shown again on tvOS; or native 4K kept and the cost recorded.
