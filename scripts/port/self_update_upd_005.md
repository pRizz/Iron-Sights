# UPD-005: the Mac's measurements and release file, implementation plan

This plan was carried out on 2026-12-26; its boxes were not ticked. Where
what was done differs from it is in
[FORK-095](../../fork_changes/FORK-095.md): the probe was started with
`open -g -n -W`; two notary submissions were used, both for the probe, and
none for a packaging on the Mac; `applications` ran in both Applications
folders; and the probe's two builds were kept past Task 7.

> **For agentic workers:** REQUIRED SUB-SKILL: Use
> superpowers:subagent-driven-development (recommended) or
> superpowers:executing-plans to implement this plan task-by-task. Steps use
> checkbox (`- [ ]`) syntax for tracking.

**Goal:** Measure the four things the Mac's updater design rests on, and
make every release carry the notarized app as a `.tar.gz` the game's
updater will be able to read.

**Architecture:** A small probe app, signed and notarized as the game is,
does to itself what the updater will do (swap its bundle, swap its
contents, check a signature, start a moved copy) and writes what happened;
a Python tool builds it, runs the cases and reports. Separately, the Mac
packager writes `package.txt` into the bundle and a second release file
from the stapled app, and CI checks, attests and releases it. No game code
changes.

**Tech stack:** C with the Security framework and AppKit through the
Objective-C runtime (the probe); Python 3 standard library (`tarfile`,
`gzip`, `unittest`); `codesign`, `notarytool`, `stapler`, `spctl`,
`lsappinfo`, `log`; GitHub Actions.

**Spec:** [the in-game update plan](self_update_plan.md), section "macOS
(UPD-005 to UPD-008)". Read it first; this plan argues from it.

## Global constraints

- **No game code.** Nothing under `src/`, `port/` or `include/` changes.
  `package_identity.FLAVORS` and the C flavor table are not touched:
  `test_update.c` holds them equal, and a row there is UPD-006's.
- **Names, exactly:** the release file is
  `Iron-Sights-macos-arm64-update.tar.gz`; the flavor is `macos-arm64-app`;
  the bundle's file is `Contents/Resources/package.txt`; the sums file
  stays `SHA256SUMS-macos-arm64.txt`; the archive's one top folder is
  `Iron Sights.app`.
- **The probe is never the game.** Its bundle is `Iron Sights Update
  Probe.app`, its identifier `io.github.prizz.iron-sights.update-probe`,
  its folder `~/Library/Application Support/Iron Sights Update Probe`. No
  step reads, moves or writes an installed `Iron Sights.app` or the
  player's folder.
- **Every probe run starts through Launch Services** (`open -n -W`), never
  by running the executable from a shell: macOS charges a program started
  from a terminal to the terminal, and the guard's answer would be the
  terminal's.
- **Nothing is written to `/Applications` or `~/Applications`, and nothing
  is sent to Apple's notary service, without the owner's leave** (see
  "Needed from the owner"). A task that needs leave it does not have stops
  and asks.
- **Windows stay out of the way.** The probe has no window. One case shows
  a Dock icon for a few seconds; say so before running it.
- **Delivery:** each task is one commit on `main`, with FORK-095 updated in
  the same commit (`python3 scripts/port/fork_inventory.py` must pass). No
  `WHATS_NEW.md` line: nothing a player meets changes. Wrap prose at 78.
- **Clean up:** `build/mac/update-probe` and every probe copy are removed
  before the last push (Task 7).

## Needed from the owner

1. Leave to send to Apple's notary service with the `iron-sights`
   profile: the two probe apps (Task 2), and one packaging of the game on
   the Mac, its app and its image (Task 5). Four submissions, about a
   minute each (MAC-006 measured 25 to 64 s).
2. Leave to copy the probe into `/Applications` and `~/Applications` for
   Task 3, removed when it ends.
3. About five minutes at the Mac for Task 3's quarantine case: open a disk
   image, drag the probe to Applications, open it, and click Open on
   Gatekeeper's question.
4. Optional: a standard account, for who owns an app such a player
   installs. Without it that case is skipped and recorded as skipped.
5. Optional: a second Mac or a virtual machine on macOS 13 to 15, to run
   Tasks 2 and 3 again there.

## Review focus

Failure modes the spec implies and the tasks' own tests would not meet
unless pinned; each names the task that now pins it.

1. A probe started from a shell measures the terminal's permissions, not
   the app's. Task 1's runner starts every case with `open -n -W` and its
   test holds the command line to that.
2. An archive made by `tar` or `ditto` carries `._` records and extended
   attributes, and the unpacked app's seal breaks. Task 5 writes it with
   `tarfile` only, and its reader refuses a `._` name.
3. The archive is made from the app before stapling, so an offline Mac
   meets an app with no ticket. Task 5's check runs `stapler validate` on
   the unpacked app whenever the package's record says `notarized`.
4. The sums file still lists the image alone, and the updater has nothing
   to check the archive against. Task 5 tests the sums text for both
   names, and CI's `sha256sum -c` then covers both.
5. A probe copy is left in `/Applications`, where Launchpad shows it.
   Task 7 runs `update_probe.py clean --check`, which fails while any
   copy, image or folder of the probe exists.

---

### Task 1: The probe and its runner

**Files:**
- Create: `scripts/port/macos/update_probe.c`
- Create: `scripts/port/update_probe.py`
- Test: `scripts/port/test_update_probe.py` (add it to the workflow's
  `tests` job beside `test_package_macos.py`,
  `.github/workflows/windows-release.yml:166`)

**Interfaces:**
- Produces, the probe's commands. It reads them from `command.txt` in its
  folder, one a line, fields separated by tabs, and appends one line a
  command to `report.txt` there:
  `version=N pid=P self=<bundle path> verb=<verb> result=ok` or
  `result=errno:<number>:<name>` or `result=status:<OSStatus>`, then
  `ms=<milliseconds>`.
  - `swap-bundle <staged app> <kept path>`: rename its own bundle to the
    kept path, then the staged app to the bundle's path.
  - `swap-contents <staged app> <kept path>`: the same two renames for
    `Contents` inside its own bundle.
  - `place <staged app> <destination app>`: rename the staged app there.
  - `verify <app>`: `SecStaticCodeCheckValidityWithErrors` on the app with
    `kSecCSCheckAllArchitectures | kSecCSCheckNestedCode |
    kSecCSStrictValidate` and the probe's own designated requirement
    (`SecCodeCopySelf`, `SecCodeCopyDesignatedRequirement`). A third
    field, `any`, checks with no requirement: the seal alone, for timing
    an app that is not the probe.
  - `start exec <app>` and `start open <app>`: `execv` the app's
    executable, or run `/usr/bin/open -n` on it and exit.
  - `dock <seconds>`: become a regular AppKit application for that long
    (`NSApplication`, activation policy regular), so the Dock shows it.
  - Compiled with `-DPROBE_VERSION=1` or `2`; with no `command.txt` it
    writes one line (`verb=launched`) and exits.
- Produces, the runner:
  - `update_probe.py build --output build/mac/update-probe [--identity
    NAME [--notarize --keychain-profile NAME]]` writes `v1/Iron Sights
    Update Probe.app` and `v2/...`, built for the deployment target
    `macos_build.deployment_target()` gives, signed as
    `package_macos.codesign_args` signs the game (ad hoc with no
    identity), notarized through `notarize_macos.notarize(path, "app",
    credentials, minutes)`.
  - `update_probe.py run CASE --work FOLDER [--applications]`, `report`,
    and `clean [--check]`; the cases are Tasks 2 and 3's.
  - `command_text(commands: list[tuple]) -> str`,
    `parse_report(text: str) -> list[dict]`,
    `open_args(app: Path) -> list` and
    `quarantine_value(now: int) -> str` (`0083;<hex time>;Safari;`), for
    the tests.

- [ ] **Step 1: Write the failing tests** in `test_update_probe.py`:

```python
def test_a_command_is_tab_separated_and_one_a_line(self):
    text = probe.command_text([("swap-bundle", "/a b/x.app", "/k"), ("verify", "/v.app")])
    self.assertEqual(text, "swap-bundle\t/a b/x.app\t/k\nverify\t/v.app\n")

def test_a_report_line_is_read_into_its_fields(self):
    line = "version=1 pid=77 self=/A p/P.app verb=swap-bundle result=errno:13:EACCES ms=2\n"
    self.assertEqual(probe.parse_report(line), [dict(version="1", pid="77", self="/A p/P.app",
                     verb="swap-bundle", result="errno:13:EACCES", ms="2")])

def test_every_case_starts_the_probe_through_launch_services(self):
    self.assertEqual(probe.open_args(Path("/x/P.app")), ["/usr/bin/open", "-n", "-W", "/x/P.app"])

def test_the_quarantine_value_is_a_browser_download(self):
    self.assertEqual(probe.quarantine_value(0x65000000), "0083;65000000;Safari;")

def test_the_probe_is_never_the_game(self):
    self.assertNotEqual(probe.IDENTIFIER, checks.IDENTIFIER)
    self.assertNotEqual(probe.BUNDLE_NAME, checks.BUNDLE_NAME)
```

- [ ] **Step 2: Run them:** `python3 scripts/port/test_update_probe.py`.
  Expected: an import error for `update_probe`.
- [ ] **Step 3: Write `update_probe.py`'s pure functions**, then run the
  tests again. Expected: 5 pass.
- [ ] **Step 4: Write `update_probe.c` and `build`.** A path in a report
  line may hold spaces: `self=` runs to ` verb=`. `clang` links
  `-framework Security -framework CoreFoundation -lobjc -framework AppKit`;
  the bundle holds `Contents/MacOS/UpdateProbe`, `Contents/Info.plist`
  (identifier above, `CFBundleShortVersionString` the version) and
  `Contents/Resources/marker.txt`, a file for Task 2 to change.
- [ ] **Step 5: Build ad hoc and prove the plumbing:**
  `python3 scripts/port/update_probe.py build --output build/mac/update-probe`
  then `python3 scripts/port/update_probe.py run launched --work
  build/mac/update-probe/work`. Expected: `report` prints one line,
  `version=1 ... verb=launched result=ok`.
- [ ] **Step 6: Commit** the three files, the workflow line and FORK-095's
  record of the tool.

### Task 2: The measurements a session can make

**Files:**
- Modify: `scripts/port/update_probe.py` (the cases)
- Modify: `fork_changes/FORK-095.md` (the results)

**Interfaces:**
- Consumes: Task 1's commands, `build`, `run`, `report`.
- Produces: `run` cases `home`, `unwritable`, `verify`, `moved-start`,
  each laying its folders out under `--work`, starting v1 with
  `open_args`, and printing a table of what it found against what the
  design expects.

Before the cases: with leave 1, `build --identity "Developer ID
Application" --notarize --keychain-profile iron-sights`. Without it, stop
and ask; do not measure the guard with an ad hoc probe.

- [ ] **Step 1: `home`.** v1 in `work/home/`, v2 staged beside it;
  `swap-bundle`. Expect `result=ok`, then `codesign --verify --deep
  --strict` and `spctl -a -t exec -vv` accept the app now at v1's path,
  and `open` on it reports `version=2`.
- [ ] **Step 2: `unwritable`.** The same in a folder with `chmod 555`.
  Expect `swap-bundle` to give `errno:13:EACCES`, and record what
  `swap-contents` gives, with `codesign`, `spctl` and a second `open`
  after it. Restore the folder's mode in every case.
- [ ] **Step 3: `verify`.** Seven copies of v2: as built; `marker.txt`
  changed; a file added in `Contents/Resources`; `marker.txt` removed; a
  file added in the bundle's root; re-signed ad hoc; re-signed with the
  Mac's Apple Development identity. Expect `result=ok` for the first
  alone. Then time the check on the game: package this Mac's release
  tree into a fresh folder, `build/mac/update-probe/game` (about 10 s,
  ad hoc; the packager leaves `Iron Sights.app` there), and run `verify
  <that app> any` five times. Record the status and the milliseconds.
  Nothing is downloaded.
- [ ] **Step 4: `moved-start`.** Announce the Dock icon. v1 in
  `work/from/`, `place` v2 into `work/to/`, then `start exec` it with
  `dock 8` as v2's command; while it waits, read `lsappinfo info -only
  bundlepath,pid -app <pid>`. Repeat with `start open`. Record, for each,
  the pid and the bundle path Launch Services holds.
- [ ] **Step 5: Record** in FORK-095, under "UPD-005's measurements": the
  macOS version and the Mac, each case's table, and what each means for
  the design: whether a contents swap is a way in for an install the
  player cannot rename; whether a moved app is started by `execv` or
  through Launch Services; that the signature check tells the seven
  copies apart, and its cost. A result the design does not expect is put
  to the owner before Task 3.
- [ ] **Step 6: Commit** the cases and the record.

### Task 3: The guard on installed apps, with the owner

**Files:**
- Modify: `scripts/port/update_probe.py` (cases `applications`,
  `quarantine-image`)
- Modify: `fork_changes/FORK-095.md`

**Interfaces:**
- Consumes: Tasks 1 and 2; leaves 2 and 3.
- Produces: `run applications --applications` and `run quarantine-image`,
  and `clean`, which removes every probe copy from `/Applications`,
  `~/Applications`, the work folder and the probe's own folder.

- [ ] **Step 1: `applications`.** Copy v1 to `/Applications` with `ditto`,
  stage v2 in the probe's folder, start v1 with `open_args`,
  `swap-bundle`. Record the result line, and the system's own account of
  it: `log show --last 3m --predicate 'subsystem == "com.apple.TCC"'`,
  the lines naming the probe's identifier. Expect `result=ok` and no
  denial. Then `clean`.
- [ ] **Step 2: `quarantine-image`.** Write `build/mac/update-probe/Iron
  Sights Update Probe.dmg` holding v1 and a link to `/Applications`
  (`hdiutil create -srcfolder`, as `package_macos.hdiutil_create_args`),
  and set `com.apple.quarantine` on the image to `quarantine_value(now)`.
  Stage v2 and write `command.txt` with one `swap-bundle`. Print the
  owner's four steps: open the image, drag the probe to Applications,
  eject, open the probe from Applications and click Open.
- [ ] **Step 3: After the owner's steps,** `report` and the same `log
  show`. Record whether Gatekeeper asked once, whether the swap ran, and
  whether v2 then opens from the Dock or Finder without a question.
- [ ] **Step 4: The standard account,** only if the owner made one: the
  owner repeats Step 2's drag there. Record `stat -f '%Su %Sp'` of the
  app and of `/Applications`, and what `swap-bundle` and `swap-contents`
  give. Otherwise record "not measured: no standard account".
- [ ] **Step 5: `clean`, then record** in FORK-095 and say what the guard
  allows. If the swap is refused or asks the player anything, stop: that
  goes to the owner with the result, and UPD-006 does not start.
- [ ] **Step 6: Commit.**

### Task 4: `package.txt` in the bundle

**Files:**
- Modify: `scripts/port/package_identity.py`
- Modify: `scripts/port/package_macos_checks.py:66-77` (`bundle_sources`),
  `:219` (`bundle_problems`)
- Modify: `scripts/port/package_macos.py:175-205` (`make_bundle`)
- Test: `scripts/port/test_distribution.py` (beside the test that refuses
  `identity.text("macos-app")`),
  `scripts/port/test_package_macos.py`

**Interfaces:**
- Produces: `package_identity.PENDING: dict`, the flavors a packager
  writes before the game can read them, in `FLAVORS`' form, holding
  `"macos-arm64-app": ("Iron-Sights-macos-arm64-update.tar.gz",
  "SHA256SUMS-macos-arm64.txt", "macos-arm64-build-info.json")`.
  `text(flavor)` and `read_flavor(data)` take a flavor from either table.
  `package_macos_checks.FLAVOR = "macos-arm64-app"` and
  `PACKAGE_TXT = "Resources/package.txt"`.

- [ ] **Step 1: Write the failing tests.**

```python
# test_distribution.py
def test_a_pending_flavor_has_its_package_text(self):
    self.assertEqual(identity.read_flavor(identity.text("macos-arm64-app")), "macos-arm64-app")

def test_no_flavor_is_both_pending_and_known(self):
    self.assertEqual(set(identity.PENDING) & set(identity.FLAVORS), set())

def test_the_game_has_no_row_for_a_pending_flavor(self):
    # the repository's root, as test_distribution.py already names it
    table = (ROOT / "port/src/port_update_core.c").read_text()
    self.assertEqual([name for name in identity.PENDING if f'"{name}"' in table], [])

# test_package_macos.py
def test_the_bundle_names_its_flavor(self):
    self.assertIsNone(checks.bundle_sources(Path("b"))[checks.PACKAGE_TXT])
    self.assertEqual(checks.FLAVOR, "macos-arm64-app")
```

- [ ] **Step 2: Run both files.** Expected: four failures (no `PENDING`,
  no `PACKAGE_TXT`).
- [ ] **Step 3: Implement.** `make_bundle` writes
  `package_identity.text(checks.FLAVOR)` to `Contents/Resources/package.txt`
  before any signing. `bundle_problems` names a `package.txt` whose bytes
  are not that text. The game's `portMacSeedDefaults` copies four named
  files and is not touched.
- [ ] **Step 4: Run both test files,** then on the Mac package a release
  tree (about 10 s) and run the no-ROM check (about 10 s), as
  [the macOS guide](macos.md#the-package) gives them. Expected: both test
  files pass; `package_macos: OK`; `codesign --verify --deep --strict` on
  the bundle passes with the file inside the seal.
- [ ] **Step 5: Commit.**

### Task 5: The update archive

**Files:**
- Modify: `scripts/port/package_macos_checks.py`
- Modify: `scripts/port/package_macos.py` (`make_image` at `:231`, `main`)
- Modify: `scripts/port/update_fixture.py`, `scripts/port/test_update.c`
- Test: `scripts/port/test_package_macos.py`

**Interfaces:**
- Produces, in `package_macos_checks.py`:
  - `ARCHIVE_NAME = "Iron-Sights-macos-arm64-update.tar.gz"`.
  - `update_archive_bytes(files: dict) -> bytes`: `files` maps a path
    under the bundle (`Contents/MacOS/IronSights`) to `(data, executable)`.
    The same input gives the same bytes: `tarfile` in pax format (a
    header only for a name past 100 bytes), one directory entry a folder
    and then the files in sorted order, each mode `0o755` or `0o644`,
    owner and group 0 with empty names, time 0; gzip at level 9 with time
    0 and no name.
  - `read_update_archive(data: bytes) -> dict`: the inverse; raises
    `ValueError` for an entry that is not a folder or a regular file, a
    name outside `Iron Sights.app/`, a `..` or empty part, or a last part
    starting `._`.
  - `archive_problems(archive: Path, app: Path, work: Path, notarized:
    bool) -> list`: unpacks under `work`; the files, bytes and executable
    bits must be `app`'s; `codesign --verify --deep --strict` must pass;
    with `notarized`, `xcrun stapler validate` and
    `notarize_macos.spctl_args(path, "app")` too.
- Produces, in `package_macos.py`:
  `make_update_archive(app: Path, output: Path) -> Path`, which refuses a
  link in the bundle, and `make_image(..., also_listed: tuple = ())`,
  whose sums are `sums_text([image, *also_listed])`.
- Consumes: Task 4's `PACKAGE_TXT`.

- [ ] **Step 1: Write the failing tests** in `test_package_macos.py`,
  with `FILES = {"Contents/Info.plist": (b"p", False),
  "Contents/MacOS/IronSights": (b"x", True)}`:

```python
def test_the_archive_has_one_top_folder_the_bundle(self):
    names = tarfile.open(fileobj=io.BytesIO(checks.update_archive_bytes(FILES))).getnames()
    self.assertTrue(all(n == "Iron Sights.app" or n.startswith("Iron Sights.app/") for n in names))

def test_the_same_files_give_the_same_bytes(self):
    self.assertEqual(checks.update_archive_bytes(FILES), checks.update_archive_bytes(dict(FILES)))

def test_modes_owners_and_times_are_fixed(self):
    members = {m.name: m for m in tarfile.open(fileobj=io.BytesIO(checks.update_archive_bytes(FILES)))}
    game = members["Iron Sights.app/Contents/MacOS/IronSights"]
    self.assertEqual((game.mode, members["Iron Sights.app/Contents/Info.plist"].mode), (0o755, 0o644))
    self.assertEqual({(m.uid, m.gid, m.uname, m.gname, m.mtime) for m in members.values()}, {(0, 0, "", "", 0)})

def test_reading_gives_back_what_was_written(self):
    long_name = "Contents/Resources/" + "n" * 110 + ".txt"
    files = dict(FILES, **{long_name: (b"l", False)})
    self.assertEqual(checks.read_update_archive(checks.update_archive_bytes(files)), files)

def test_a_link_an_outside_name_and_an_attribute_record_are_refused(self):
    for member in (link("Iron Sights.app/l"), regular("Other.app/f"), regular("Iron Sights.app/../f"),
                   regular("Iron Sights.app/Contents/._Info.plist")):
        with self.assertRaises(ValueError):
            checks.read_update_archive(archive_of(member))

def test_the_sums_file_lists_the_image_and_the_archive(self):
    # two files in a temporary folder named IMAGE_NAME and ARCHIVE_NAME
    self.assertEqual([line.split("  ")[1] for line in packager.sums_text([image, archive]).splitlines()],
                     [checks.IMAGE_NAME, checks.ARCHIVE_NAME])
```

  `link`, `regular` and `archive_of` are helpers in the test file that
  build a `TarInfo` and a gzip'd tar around it.
- [ ] **Step 2: Run the file.** Expected: six failures.
- [ ] **Step 3: Implement** the two pure functions, then
  `make_update_archive`, `archive_problems` and the sums. `main` makes the
  archive after the app's notarization and before the image, and passes
  it as `also_listed`. `image_problems` gains the archive's check against
  the app on the attached image, the archive being the file named
  `ARCHIVE_NAME` beside the image and `notarized` read from
  `macos-arm64-build-inputs.json` there; a missing archive is a problem.
- [ ] **Step 4: The game's reader takes the form.** `update_fixture.make`
  writes `mac-app.tar.gz` with `update_archive_bytes` over six files:
  `Contents/Info.plist`, `Contents/MacOS/IronSights` (executable),
  `Contents/Frameworks/libSDL2-2.0.0.dylib` (executable),
  `Contents/Resources/package.txt`,
  `Contents/Resources/Data/shaders_base.txt` and
  `Contents/_CodeSignature/CodeResources`. `test_update.c` gains
  `testMacArchiveIsReadable`: `portUpdateGunzip` then `portUpdateTarEach`
  give exactly six files, every name starts `Iron Sights.app/`,
  `portUpdatePackagePath` is 1 for each name past that folder, and the
  executable flag is set for the two named and no other. No file under
  `port/` changes. Run `bash scripts/port/test_update.sh`. Expected: its
  usual pass line at each width.
- [ ] **Step 5: On the Mac,** package the release tree ad hoc and run the
  no-ROM check and `rom_leak.py scan` on the archive. Then, with leave 1,
  package it again with the Developer ID and `--notarize`, as "Making a
  release" in the guide gives it, and run the no-ROM check on that: CI's
  `publish` waits for the macOS job, so the notarized path is proved here
  before a push depends on it. Expected each time: `package_macos: OK`,
  the sums file's two lines pass `shasum -a 256 -c`, the scan finds
  nothing. Without leave 1, say that the notarized path is first run by
  CI.
- [ ] **Step 6: Commit,** with the guide's "The package" naming the new
  file.

### Task 6: CI releases the archive

**Files:**
- Modify: `.github/workflows/windows-release.yml` (the two artifact lists
  at `:969-975` and `:1030-1036`, the two `rom_leak.py scan` lines at
  `:967` and `:1027`, the attested subjects at `:1090-1100`, the release
  notes at `:1143`, `gh release create` at `:1165`)
- Modify: `scripts/port/releases.md` ("In-game updates", "Download
  counts"), `scripts/port/macos.md` ("Making a release")
- Test: `scripts/port/test_distribution.py` (`test_publish_job_releases_macos`
  and the release count in the test above it),
  `scripts/port/test_download_stats.py`

**Interfaces:**
- Consumes: Task 5's `ARCHIVE_NAME`.

- [ ] **Step 1: Change the tests first.** In
  `test_publish_job_releases_macos`, `files` gains
  `"dist/Iron-Sights-macos-arm64-update.tar.gz"` and the test asserts it
  is attested; the release count (`len(released)`, 25 today) becomes 26. In
  `test_download_stats.py`:

```python
def test_the_macs_update_archive_counts_as_a_mac_download(self):
    self.assertEqual(stats.platform_of("Iron-Sights-macos-arm64-update.tar.gz"), "macos")
```

  (It passes as the code stands: every platform's updater fetches are
  counted with its downloads, and `download_stats.py` does not change.)
- [ ] **Step 2: Run `test_distribution.py`.** Expected: the two publish
  tests fail.
- [ ] **Step 3: Edit the workflow** at the seven places above. The notes'
  macOS paragraph gains: "`Iron-Sights-macos-arm64-update.tar.gz` is the
  same app for the game's own updater, which no Mac build has yet:
  download the disk image." It keeps "The Mac build does not update
  itself", which is true until UPD-008.
- [ ] **Step 4: Run** `test_distribution.py`, `test_download_stats.py` and
  `actionlint .github/workflows/windows-release.yml`. Expected: all pass.
- [ ] **Step 5: Commit and push.** CI's release run takes about 20
  minutes, 16 of them the macOS job. Watch the newest run only.
  Expected: the release lists 26 files, the archive among them, and
  `gh attestation verify Iron-Sights-macos-arm64-update.tar.gz -R
  pRizz/Iron-Sights` passes on the downloaded file.

### Task 7: Close the milestone

**Files:**
- Modify: `scripts/port/self_update_plan.md` (the status row; the
  design, where a measurement changed it and the owner has agreed)
- Modify: `fork_changes/FORK-095.md`

- [ ] **Step 1: The released archive is what the updater will get.**
  Download the release's archive and sums file; `shasum -a 256 -c`;
  unpack with `read_update_archive`; `codesign --verify --deep --strict`,
  `xcrun stapler validate` and `spctl -a -t exec -vv` on the app. Expected:
  each passes, and `Contents/Resources/package.txt` names
  `macos-arm64-app`.
- [ ] **Step 2: `python3 scripts/port/update_probe.py clean --check`.**
  Expected: nothing left. Remove `build/mac/update-probe` and the work
  folders.
- [ ] **Step 3: Write the status row** for UPD-005: the release that
  first carries the file, each measurement in a sentence with the macOS
  it was made on, what was skipped (a standard account, other macOS
  versions), and what UPD-006 and UPD-007 take from them. Mark it Done
  only if the design stands or the owner has settled what changed.
- [ ] **Step 4: Run** `python3 scripts/port/fork_inventory.py` and
  `python3 scripts/port/whats_new.py`; commit and push.
