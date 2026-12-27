# UPS-001: Cleanup

The second milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md) (FORK-148): the
first of upstream's nine commits, `15c5ec45` "Cleanup", merged on the
`upstream-1.1.0` branch.

**Status:** done on 2026-12-27. The plan was written at the start of the
stage, from a reading of the commit and a trial merge made in memory, when
the owner asked for the merge ("Do step 4, then stop: UPS-001: merge
upstream's Cleanup commit on the upstream-1.1.0 branch"). Decisions 2 to 6
are the builder's and were followed. Decision 1, the launcher, was put to
the owner after the merge, and the owner chose to delete it.

**Done when** `15c5ec45` is merged on `upstream-1.1.0` as its own merge
commit and the branch is pushed; the 32-bit Windows executable built from
the branch is identical in loaded code and data to the one built from
`main`; the checks listed under [Verification](#verification) pass; the
launcher question is settled; and the merge plan's status table and FORK-148
say so.

## What the commit does

Upstream's own words: "Remove GELauncher, the N64 link scripts and makefiles
the port does not use, and other dead files. Trim the Makefile to asset
preparation, add the setup, structure and style guides, and update the
helper scripts. No game code changes."

It changes 53 files (1,195 lines added, 6,961 removed): 35 deleted, 12
modified, 6 added. Its parent is the fork's comparison baseline,
`adfbbf81`.

- **Deleted:** `tools/GELauncher.cs` and `.exe`, `tools/Mods_README.txt`,
  the N64 link scripts (`ge007.ld`, `ld/`), the N64 makefiles
  (`include/Makefile.targets`, `include/make/`, `assets/Makefile.*`,
  `src/libultrare/Makefile.libultrare`, `scripts/make/`), the ROM checksum
  records (`ge007.u.sha1`, `.e`, `.j`), `allbuild.sh`,
  `scripts/check_double_promotion.sh`, `scripts/port/nat_test.sh` and a
  stray `.pyc`.
- **Modified:** `Makefile` (437 lines out, 28 in: asset preparation only),
  `.gitignore`, `CONTRIBUTING.md`, `CppProperties.json` and eight helper
  scripts under `scripts/port`.
- **Added:** `docs/SetupGuide.md`, `docs/StructureGuide.md`,
  `docs/StyleGuide.md`, `docs/port/ge-microcode.md`,
  `docs/port/n64-hw-pacing.md` and `scripts/port/compile_check.sh`.

Nothing the game is compiled from changes: under `src`, `port`, `include`
and `assets` the commit touches makefiles only, and `CMakeLists.txt` and
`cmake/` name none of the deleted paths.

## Where it meets the fork

The trial merge stops in seven files.

| File | What each side did | Settled as |
|---|---|---|
| `.gitignore` | Upstream stopped ignoring `/docs/` and added `port_check_*` and `build_*/` where the fork added its own lines. | Both: upstream's removal and its two lines, and every line of the fork's. |
| `scripts/port/ai_lint.py` | Upstream moved the tool names and two helpers into `_binutils`; the fork renamed the executable in the same lines. | Upstream's form with the fork's `IronSights.exe`. |
| `scripts/port/record_shaders.sh` | Upstream copies `ProjectMidas.exe` and `SDL3.dll`; the fork copies `IronSights.exe` and every DLL beside it. | The fork's line, which will also take `SDL3.dll` when it comes. |
| `scripts/port/make_icon.py` | Upstream edited it; the fork had deleted it for `make_brand_art.py`. | Stays deleted. |
| `scripts/port/nat_test.sh` | Upstream deleted it; the fork changed it, and `test_native_tool_launchers.py`, which CI runs, reads it. | Kept, the fork's. |
| `tools/Mods_README.txt` | Upstream deleted it; the fork reworded it, and `package_release.ps1` copies it into every Windows package. | Kept, the fork's. |
| `tools/GELauncher.cs` | Upstream deleted it; the fork renamed the executable it starts (20 lines). | Kept in the merge, then deleted by [decision 1](#decisions). |

What merges with no conflict and still matters:

- **The ROM checksum records are deleted, and the fork's ROM leak guard
  reads them.** `scripts/port/rom_leak.py` takes each region's SHA-1 from
  `ge007.u.sha1`, `ge007.e.sha1` and `ge007.j.sha1` at the repository's
  root, and the Mac and Apple TV packagers and their tests go through it.
  The fork never changed the three files, so Git removes them without a
  word. They are kept ([decision 3](#decisions)).
- **Five of upstream's helper scripts stop working.** `ai_lint.py`,
  `bg_probe.py`, `gen_romseg_list.py`, `gen_setup_kinds.py` and
  `model_probe.py` now import `scripts/port/_binutils.py`, which upstream
  adds only in its next commit, Core. Nothing in CI, the hooks or the build
  runs them; they are run by hand ([decision 2](#decisions)).
- **The Makefile's N64 targets are gone.** No fork tool, workflow or
  Dockerfile runs a target that was removed; the asset targets remain.
- **Upstream's guides arrive under `docs/`.** They are upstream's documents
  and are taken as written. Where one differs from `AGENTS.md` or the
  fork's standards pages, the fork's rules hold, as they do today.
- **`CONTRIBUTING.md`** loses upstream's rows for Co-op, mod loading and Lua
  and its Lua section; the fork's additions to it merge cleanly.
- **Inventory entries name what is deleted.** FORK-001, FORK-002, FORK-072
  and FORK-084 name the launcher, and `.bright-builds-rules-checks.tsv` has
  its file-length exception. They were brought up to date on the branch
  when decision 1 deleted it.

## Decisions

1. **The launcher is deleted, as upstream deleted it** (owner decision,
   2026-12-27). The merge plan leaves the question to the owner, so the
   merge kept the file as the fork had it and the question was put with the
   stage's first report; the owner then chose "delete the launcher on the
   branch, as upstream did (recommended)". The fork kept
   `tools/GELauncher.cs` as an optional tool that nothing built, shipped or
   tested: the executable was removed from the repository in FORK-001, and
   no workflow or packager names the source. Upstream's next commits
   rewrite the input code its controller probe, calibration and rebinding
   drive (`GE_LISTPADS`, `GE_CALIBRATE`, `GE_CAPTUREPAD`), so a kept
   launcher would have had to be repaired by the fork at every stage. Not
   taken: keeping it as a fork-owned file.

   The recommendation put to the owner said that everything the launcher
   set is in the game's menus or `midas.ini`. That was wrong in part, and
   the owner was told so with the report of the deletion. Its options
   dialog edited `midas.ini`, which the menus also edit. Its mission,
   difficulty, cheat and debug pickers set environment variables
   (`GE_STAGE`, `GE_DIFF`, `GE_CHEATS`, `GE_MP`, `GE_DEBUGPOS` and others),
   which no menu sets; the game still reads them when they are set by hand.
   The file is in the history at `7e6909a9` if the owner wants it back.
2. **`_binutils.py` is taken early**, unchanged, from upstream's Core commit
   (`9b25caee`) in a commit of its own on the branch, so that the five
   helper scripts work at this stage. When Core is merged the same file
   arrives from both sides and merges without a conflict. Not recommended:
   leaving the five scripts broken until UPS-002.
3. **A file upstream deletes that fork tooling still uses is kept**, and
   the stage's record says why: the three `ge007.*.sha1` records (the ROM
   leak guard), `scripts/port/nat_test.sh` (a CI test) and
   `tools/Mods_README.txt` (the Windows package). Each was found by
   searching the fork for every deleted file's name, by its base name as
   well as its path, since `rom_leak.py` builds the checksum files' names.
4. **This stage's verification is an identity, not a play-through.** The
   commit changes no compiled source, so the proof is that the executable
   does not change ([Verification](#verification)). The merge plan's items
   that exist to catch a changed game (the owner's play, the mission smoke
   and play sets, the equivalence runner, the gallery, the benchmark and
   the late-load audit) are met by that identity and are not run.
5. **The record is kept on `main`:** this plan, the merge plan's status
   table and FORK-148. The branch gets them when `main` is merged into it
   at the start of the next milestone. Inventory entries that describe
   files the branch changes (decision 1's) are edited on the branch, since
   they must match its files.
6. **CI for the branch is started by hand** (`gh workflow run ... --ref
   upstream-1.1.0`). On a ref that is not `main` the release workflow runs
   its test jobs and the browser workflow its build; every packaging,
   publishing and deploying job is conditional on `main`, so a run on the
   branch can publish nothing. Not taken: a pull request, which would run
   the same jobs on every push but is not this repository's way of working.

## Tasks

1. Create `upstream-1.1.0` from `main` and push it.
2. Merge `15c5ec45` there as one merge commit, with the seven files settled
   as the table says and the three checksum records restored.
3. On the branch, in commits of their own: `_binutils.py` from `9b25caee`
   (decision 2); and the launcher's removal with its inventory entries and
   its file-length exception (decision 1).
4. Verify, as below.
5. Record on `main`: what was done and found under "What was done" here,
   UPS-001's row in the merge plan's status table, and FORK-148.

## Verification

- `python scripts/port/compare_win32.py commits main upstream-1.1.0`: both
  source states built in the container, and the two executables identical
  in loaded code and data. Two clean builds; no timing of this tool is
  recorded in the inventory, so the first run gives the estimate for later
  stages.
- `git diff main upstream-1.1.0 -- src port include assets CMakeLists.txt
  cmake web` lists makefiles only.
- The checks that read the files this stage touches:
  `test_native_tool_launchers.py`, `test_rom_leak.py`,
  `test_package_macos.py`, `test_tvos_build.py` and `test_tvos_sign.py`;
  the five helper scripts import; `bun scripts/bright-builds-check.ts all`
  and the pre-commit hook pass on the branch.
- A hand-started run of the release workflow's tests and of the browser
  build on the branch.

Not run at this stage, and why: the Windows x64, Linux, Mac and Apple TV
packages are built by jobs that run on `main` only. Their sources are the
same files the 32-bit Windows build compiles, with their platform files
beside them, and the diff above shows none of those change.

## What was done

On 2026-12-27, on the Windows laptop.

**The branch.** `upstream-1.1.0` was created from `main` at `7e6909a9` and
pushed to `origin`. It holds four commits:

- `84789c94`, the merge of `15c5ec45`, with the seven files settled as the
  table above says and the three checksum records restored. Against `main`
  it changes 43 files: 27 deleted, 10 modified and 6 added. Upstream's 35
  deletions are 27 here because six files are kept and two, the launcher's
  executable and the stray `.pyc`, were already gone from the fork.
- `b6305332`, `scripts/port/_binutils.py`, the same blob as in `9b25caee`
  (`a36c451f`).
- `0659c7e1`, the launcher's deletion (decision 1): `tools/GELauncher.cs`,
  its line in `.bright-builds-rules-checks.tsv`, and what FORK-001,
  FORK-002, FORK-072 and FORK-084 said of it as current. Comments that name
  the launcher in `port/src/input_pc.c`, `main.c` and `video.c` and in
  `tools/gamecontrollerdefault.txt` are left: upstream's later commits
  rewrite those files and upstream's last one no longer names it.
- `1e4db261`, a correction to FORK-002's wording of what the launcher set.

The first three checks below were made at `b6305332`, before the launcher
was deleted. Nothing compiles the launcher, and after its deletion the
game's source folders still differ from the branch's base by the same nine
makefiles, so the comparison was not built again.

**Checked.**

- `python scripts/port/compare_win32.py commits origin/main upstream-1.1.0`
  built both in the container and reported "identical in loaded code and
  data"; the two `IronSights.exe` files are the same byte for byte
  (40,490,364 bytes). The builds took 118 and 95 seconds. This plan's guess
  for them, given to the owner as 10 to 20 minutes each, was well wrong;
  later stages can count on about two minutes a clean 32-bit build with
  this tool.
- `git diff --name-status origin/main upstream-1.1.0 -- src port include
  assets CMakeLists.txt cmake web` lists nine deleted makefiles and nothing
  else.
- Every name the five helper scripts import from `_binutils` exists in it.
- CI on the branch at `b6305332`, started by hand: the release workflow's
  `tests (link)`, `tests (gate)`, `tests (harnesses)` and
  `macos-arm64-tests` jobs passed, with every packaging and publishing job
  skipped, and the browser workflow's `build` job passed. The push itself
  ran the standards check, which passed. The release run took 37 minutes
  from start to end, the browser run 9.
- The worktree's own `.githooks/pre-commit` passed on the staged merge, and
  `fork_inventory.py` and `whats_new.py` pass on the branch.
- `test_rom_leak.py`, `test_package_macos.py` and `test_tvos_build.py` fail
  on the Windows laptop on the branch and on `main` alike, in the same 2, 9
  and 2 tests (the ones read compare a Windows path with a POSIX one);
  they are CI's to run and passed there. `test_tvos_sign.py` passed, and
  `test_native_tool_launchers.py` skips its seven tests on Windows.
- A trial merge of upstream's next commit, `9b25caee`, with the branch,
  made in memory, stops in 120 files; `_binutils.py` and the files this
  stage settled are not among them.

**Checked after the launcher's deletion.** CI on the branch at `0659c7e1`,
started by hand: `tests (link)`, `tests (gate)`, `tests (harnesses)`,
`macos-arm64-tests` and the browser `build` passed, as did the standards
check there and at `1e4db261`, which changes one inventory entry's text.
The worktree's own pre-commit hook passed on the deletion, and
`fork_inventory.py` passes on the branch.

**Not done, not run.**

- The Windows x64, Linux, Mac and Apple TV packages were not built, as
  planned: their jobs run on `main` only.
- No game was run. The executable is the one `main` builds.

**Found on the way.**

- Upstream's Cleanup commit is not whole by itself: five of its scripts
  import a module its next commit adds, and its `record_shaders.sh` already
  copies `SDL3.dll`. A later stage should expect the same of other commits
  and check for names that arrive one commit late.
- A file upstream deletes can be one the fork never changed and still
  depends on, and Git then removes it silently. The three checksum records
  were found only by searching the fork for each deleted file's base name;
  `rom_leak.py` builds their names, so a search for the paths finds
  nothing. Every later stage needs the same search.
- `/docs/` is no longer ignored on the branch. Upstream now keeps its
  guides there; the fork already tracked one file under it.
- The comparison's build folders (453 MB, `build/lp64/compare`) were
  deleted.
