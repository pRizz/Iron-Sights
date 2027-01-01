# UPS-011: The release commit and the landing

The last milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148):
upstream's commit `9930e8cc`, "Release 1.1.0", on the `upstream-1.1.0`
branch, and then the branch on `main`. It follows
[UPS-010](upstream_1_1_0_ups_010.md).

**Status:** accepted in advance. The owner asked for the plan and its work
in one go (2027-01-01), the landing included; the recommendations below are
what is carried out.

**What a landing does.** Every push to `main` publishes a release for
Windows, Linux and the Mac and the browser game's page, and the in-game
updater moves players to it by itself. So this stage's first care is the
step from the last SDL2 build to the first SDL3 one, made by a game that is
already in players' hands and can no longer be changed.

## What was measured

On 2027-01-01, the branch at `1834a711` against `9930e8cc` and `main` at
`8f67d4b9`.

- **The release commit** changes six files, 248 lines added and 69 removed:
  the changelog, the readme, the version in `CMakeLists.txt`, version
  details for the Windows executable, its packaging script and the text in
  `Data`. Three files conflict: `ProjectMidas.rc`, `readme.md` (the fork's
  is `README.md`) and `package_release.ps1` (a script the fork's releases do
  not use).
- **`main` merges into the branch without a conflict,** and holds nothing
  the branch lacks.
- **The branch's workflows** already build and package every platform with
  SDL3. Off `main` the packaging jobs are skipped, so the Windows and Linux
  ones have never run in CI on the branch.
- **The updater's own test** can be given one game to update from and
  another's package to update to, with a small change on Windows. On Linux
  and the Mac its tools take packages already.

## Decisions

1. **The version the fork shows.** The fork's builds keep their own name:
   branch, build number and date, which the updater, What's New and crash
   reports go by. Upstream's `GE_BUILD_NAME "1.1.0"` is not taken as the
   default. That the game is based on Project Midas 1.1.0 is said in the
   README and in the Windows executable's details, where it is called Iron
   Sights.
2. **The baseline** moves from `adfbbf81` to `9930e8cc`, Project Midas
   1.1.0, in `FORK_CHANGES.md`, with an entry of its own (FORK-150). The two
   lists of upstream's settings become one.
3. **Upstream's 64-bit layer stays in the tree, switched off,** as UPS-003
   left it: deleting it would make every later merge stop where upstream
   changes it.
4. **SDL2 stays in the development image only,** for the benchmark tools'
   builds of older commits, stock 1.0.2b first. It leaves everything else.
   The image takes its old name, `goldeneye`, again.
5. **The stock benchmark build** stays 1.0.2b. Upstream's 1.1.0 is built
   with `--ref` and a name, as any commit is.
6. **Nothing starts switched on that the stages left off.** Upstream's
   Adaptive Triggers among them.
7. **The landing is one merge commit,** so that undoing it is one revert.
   The branch is kept afterwards.

## Tasks

1. **The release commit** with its three conflicts; decisions 1 to 5.
2. **The update from the published game.** `main`'s game, built as it is
   published but for the test address, updates itself to the branch's
   package: on Windows at both widths, on Linux from the archive and the
   AppImage, and on the Mac. After each the game starts on SDL3, SDL2's
   library is gone, and the old save has been read into `midas.sav` with the
   old file kept.
3. **What players are told.** The `WHATS_NEW.md` lines the stages collected,
   and the README: what the game is based on, the save file, the font folder.
4. **The last check.** `main` merged in; the gate and its checks; the
   harnesses; the mission smoke; both Windows games, the Linux packages,
   the Mac's package, the Apple TV app and the browser build made and
   started; the comparison across widths; CI on the branch.
5. **The landing.** The merge on `main`, pushed; the release run and the
   page's deploy watched to their end; the published packages checked.
6. **The record:** this file, the merge plan, `AGENTS.md`, whose rules for
   the time of the merge go, and FORK-148.

## Stops

The builder stops before the landing and asks the owner when:

- the published game cannot update itself to the merged one on some
  platform, or a save is not carried over;
- a check finds a fault in play that is not in the published game;
- the landing would need a force-push or a check switched off.

After the landing, a release run that fails publishes nothing and is mended
on `main`. A fault in a published build that cannot be mended at once is
answered by reverting the merge.

## Estimate

One long session. The checks of Task 4 took about three hours in UPS-010;
the release run takes about 20 minutes and the page's about 9. The unknown
is Task 2, which no stage has tried.

## What was done

**Task 1** is the branch's merge commit `dcbf4892`, with decisions 1 to 5.

**Task 2, the update from the published game** (2027-01-01). `main`'s game at
`8f67d4b9` was built with the updater's test address and run number, and the
branch's the same way as build 200. Nothing else in them differs from a
release but the Linux packager's refusal of such builds, which a script
outside the tree stepped round. Each install held an old `eeprom.bin` with
twelve missions done. The old game found the package, installed it and
started it again by itself; the new one reached the legal screen and removed
the old files.

| Download | Result |
|---|---|
| Windows zip, 32-bit and 64-bit | 16 of 16 checks each |
| Linux archive, i686 and x86_64 | Every file is the new package's; SDL2's library gone, SDL3's in |
| Steam Deck zip, i686 and x86_64 | The same, started by `run.sh` |
| AppImage, i686 and x86_64 | Replaced by the new one and started |
| Mac | **Not tried before the landing** |

In all eight `midas.sav` has the twelve missions, and the old save is byte for
byte as it was. Two first tries failed by the tests' own doing: a relative
work folder, which the game cannot start itself again from, and a frame limit
that ended the 32-bit Linux game in the middle of its install. That second run
left a half-made swap with its journal; whether the next start mends it was
not looked at here, and FORK-095 has the tests for it.

The Mac's updater replaces the app only with one signed by the same signer,
so a test needs two signed apps, and signing over SSH needs the owner's
keychain, which stays locked. It is tried with the real releases after the
landing. The app is replaced whole, so no library can be left behind.

**Task 3** is `ddc47d5d`: 29 lines in `WHATS_NEW.md`, the README, the guides
and FORK-150.

**Task 4, the last check.** `main` has nothing the branch lacks. This stage
changes no game code but the Windows file details.

| Check | Result |
|---|---|
| 64-bit gate | 463, 585 and 538 files, 0 failed; its other checks pass |
| Harnesses in the Linux image | All 75, `test_web_touch.sh` in the browser compiler's image |
| Windows packages, both widths | Made as the release makes them; no ROM in them; CI's crash test passes on each |
| Linux packages, both widths | Made; CI's crash test passes on each |
| Mac | Headless, video and release builds; gate; 73 harnesses, 2 skipped by name; package check with the ROM; mission smoke 20 of 20 |
| Apple TV | Both SDKs build; no ROM in the app; simulator smoke 19 of 20 (Frigate drew 29 pictures where 30 are asked, as in UPS-010) |
| Browser | Builds; the pause check; 320 unit tests; the launcher, touch and mouse audits in Chrome |
| Comparison, i686 and x86_64 | All 44 cases identical: 44 streams headless, 118 of state, picture and sound with video |
| CI on the branch | Passes at `db258f84`: gate, link, harnesses, the Mac job, and the browser build |

Two things on the way were set-up, not the game. My first Windows packages
sent no crash report because I had left out `MIDAS_SENTRY_INCLUDE_DIR`, which
CI's configure line names. The owner's Mac lacks the SDK its command-line
tools point to, so the release build there needs `SDKROOT=macosx`.

**Task 5, the landing.** `524a8057` on `main`, one merge commit whose tree is
the branch's, pushed on 2027-01-01. The browser game was deployed from it and
its manifest names that commit. The release run passed but for the macOS job,
which no runner took at the first two attempts; the third published
`build-928.3-524a80578528`.

`update_cycle.py` then updated `build-924.1`, the last SDL2 release, from the
real one. The Mac's two cases pass: the signed app replaced itself, its
signature is valid, the data is as it was, and the new game reached the legal
screen. **All 16 Windows and Linux cases failed**, with a 404 and nothing
changed in the install: their packages were built at the first attempt and
named its tag, not the third's. The fault came with the retry of unclaimed
jobs, not with the merge, and release 922.2 had it too. FORK-139 has the mend.

The next release, `build-929.1-3f097881f0e5`, has it. `update_cycle.py` from
`build-924.1` to it passed 14 of 16 Windows and Linux cases, started seconds
after the release appeared. The other two (`linux-i686-tar-notify`,
`linux-x86_64-tar-automatic`) met a 404 from GitHub for a file that other
cases and, moments later, every request got. Both downloads were prepared
again and passed, 4 of 4. So every download of the last SDL2 release updates
itself to the merged game.

**Not seen by a person:** Co-Op and the new multiplayer modes, which only
scripts have played; the Linux packages on a desktop or a Steam Deck; the
iPad since the menus changed; and the Apple TV icons' mend on a device.
