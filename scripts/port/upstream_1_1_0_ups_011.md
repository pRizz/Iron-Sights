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
