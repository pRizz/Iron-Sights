# FORK-102 — Worktree builds: one build tree a checkout, installed into the main one

**Status:** implemented on 2026-11-29 at the owner's request, after a mixed
build reached the owner's game. Windows tooling; no game code changes.

**Why:** sessions working in linked worktrees (`.claude/worktrees/*`) built
the owner's player executable by mounting the worktree's sources over the
main checkout's `build_win` in the goldeneye container. Every checkout
appeared at the same container path, and make rebuilds an object only when
its source is newer, so one session's newer objects stayed in another's
build. On 2026-11-29 the main exe was built from `600beefc` this way. It kept
another session's `port_reload_speed.c.obj` (19:05, from its uncommitted
Reload Speed rework, where `portReloadSpeedFields` takes a hand argument)
over this checkout's source (17:42). `gunfire.c`'s two-argument call then
added a garbage number of fields to each gun's state timer every tick:
weapon switches finished at once and held fire emptied both dual PP7
magazines in about 1.3 s, where a clean build of the same commit fires about
four rounds a gun. The container's Git also cannot open a linked worktree
(its `.git` file names a Windows path), so such builds stamped `nogit` and
About / Build Info could not show where an exe came from. Upstream's README
builds one `build_win` and has no worktree workflow.

**Now:** every checkout builds into its own `build_win`.

- `scripts/port/worktree_build.py` builds the checkout it lives in. From a
  linked worktree it configures the worktree's `build_win` with the main
  tree's CMake options (`CMAKE_BUILD_TYPE`, the toolchain, `CMAKE_C_FLAGS`
  and `CMAKE_CXX_FLAGS`, every `GE_*`, `SDL2_MINGW_ROOT`, `MIDAS_SENTRY_*`),
  so both build the same game. A path inside the main `build_win`, such as the
  Sentry headers in `build_win/sentry-runtime`, is read through a read-only
  mount at `/home/dev/main-build`. It reconfigures only when those values
  differ. The worktree needs none of the main checkout's ROM-derived
  `assets/` files, since `GE_ROMDATA_FALLBACK` is off.
- `--define NAME=VALUE` (2026-12-20, for FORK-136) sets a switch the
  main tree does not carry: `GE_RETROACHIEVEMENTS`, `GE_RA_TEST` and
  `GE_RA_STUDY`, the tool's `OPTIONAL` list.
  A build that does not name one gets it as the releases have it (the
  tool's `RELEASED`): since the release with achievements (2026-12-26,
  FORK-136's RA-005) that is the client on and the test and study switches
  off, where until then all three were off. So a worktree's game has
  achievements as a released one does, `--define GE_RETROACHIEVEMENTS=OFF`
  builds one without, and the next plain build configures the tree back, so
  a tree never keeps a test switch by accident. Any
  other name is refused, and so is `--define` in the main checkout. After
  `--install` the tool says which switches the installed game was built
  with.
- `midas-build-source.txt` in a tree records the checkout that last built it.
  A tree last built from another checkout, or with no record (a failed build
  removes it), is built with `--clean-first`.
- The host reads the commit, branch, build number and dirty flag and passes
  them as `MIDAS_HOST_COMMIT`, `MIDAS_HOST_BRANCH`, `MIDAS_HOST_BUILD_NUMBER`
  and `MIDAS_HOST_DIRTY`. `scripts/port/build_info.py`'s `host_identity` uses
  them only when Git in the build cannot read a commit; malformed values are
  ignored, a missing dirty flag counts as dirty, and such a build is never
  marked CI.
- `--install` copies the files the build writes beside the game
  (`IronSights.exe`, `ProjectMidas.map`, `SDL2.dll`, the controller files,
  `midas_ini_help.txt`, `Data/shaders_base.txt`) into the main `build_win`,
  only those that differ, each through a temporary file and a rename. It
  never touches `midas.ini`, saves, profiles, packs or the Sentry runtime, and
  refuses while an `IronSights.exe` runs from that folder. Windows only.
- A worktree's `build_win` left as an empty bind-mount point by the old
  workflow is removed first; the container cannot write into it.
- `AGENTS.md` (Local build artifacts) forbids building a worktree's sources in
  the main `build_win` and names the script; the README's build section points
  worktree users at it.

**Validation (2026-12-20, `--define`):** `test_worktree_build.py` has 8
tests; the new one holds the optional switches off unless named, the other
options unchanged, a reconfigure after a build that named one, and the
refusals. Writing it showed the install-plan test failing about one run in
five on this machine, with and without the change: `filecmp` remembers a
verdict by a file's size and time, and the test replaces a file with one of
the same size within the clock's step. `install_plan` now clears that cache
first; twelve runs in a row passed. A worktree build with both switches
configured, built from clean and linked.

**Validation:** `python scripts/port/test_worktree_build.py` (7 tests: option
mirroring, configure and clean decisions, the container line, a real linked
worktree's main checkout and identity, the install plan) passes on Windows
Python and on the goldeneye image's Python 3; it runs in the Windows release
workflow's tests step. `test_distribution.py`'s new host-identity test and
its Git-wins check pass on both. Two of its older tests fail on this machine
with and without the change: the Linux library bundling test under Windows
Python, and the ignored-folders test in a container that cannot read the
worktree's Git. A real run from this worktree configured, built from clean
and installed in 1 min 20 s; the exe stamps `600beefcc`, its branch and
build 740, and is within 512 bytes of the main tree's clean build of the same
commit. The scripted weapon check (dual PP7s, fire held on Dam) on the
installed exe fires 7 → 3 and 5 → 2 rounds like the earlier builds. No
benchmark is needed: no game code changed.
