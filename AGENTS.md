# Repository instructions

These instructions apply throughout this repository.

## Maintain the fork inventory

Whenever you add, modify, remove, or replace something in this repository,
update [FORK_CHANGES.md](FORK_CHANGES.md) as part of the same change. This applies
to gameplay, rendering, settings, fixes, documentation, assets and asset
generation, tests, tooling, build configuration, and repository rules.

- Read the relevant inventory entries before changing an existing feature.
- Update an existing entry when refining or fixing that feature. Add a new,
  stable `FORK-NNN` entry for a separate addition, using the next unused number.
- Describe the current behavior, why it differs from the inherited upstream
  baseline, relevant settings/defaults, main source paths, and validation.
- Include documentation-only and maintenance changes. Inventory bookkeeping
  itself can update its existing maintenance entry; it needs no recursive entry.
- Record removals and replacements, including what superseded an earlier
  implementation. Do not leave removed behavior described as current.
- Distinguish inherited upstream behavior from fork work. If an upstream merge
  changes ownership or makes an entry obsolete, explain that in the inventory.
  Change the comparison baseline only deliberately, with its old and new refs
  documented; do not silently reset it to the latest upstream commit.
- Keep entries factual. Do not invent commit IDs, claim unrun checks passed, or
  describe local work as released or pushed. A Git commit reference is useful
  evidence when available, but is not required before committing the change.
- Record implementation and workflow changes, rather than each local build,
  capture, or regeneration run. Keep ROM-derived images, packs, models and other
  generated game data out of Git, as required by CONTRIBUTING.md and .gitignore;
  document their generator and regeneration instructions instead. The user has
  explicitly authorized the rendered HTML/PNG reference gallery under
  `review/hand-gallery`; this exception excludes ROMs, extracted models/textures,
  raw capture files, executable copies and binary caches.

Before handing off work or preparing a commit/PR, compare the changes with the
inventory and ensure every changed area is covered. Updating the inventory is
part of completing the requested work, not a separate optional follow-up.

## What's new

[WHATS_NEW.md](WHATS_NEW.md) is the dated list of what changed for players
(owner decision, 2026-12-05). The inventory above says what exists and why;
this file says what changed and when, a line each.

- A change a player can notice gets one line in the same commit: a new,
  changed or removed setting, changed behaviour, pictures or sound, a fix for
  something a player could have met, a new download or platform. Add it with
  `python scripts/port/whats_new.py add "Added ... (FORK-NNN)"`, which puts it
  under today's date, or write it by hand in the same form.
- A line starts with Added, Changed, Fixed or Removed, says the change in a
  player's words (the setting's name as the menu shows it, never a function or
  file), stays on one line and ends with its inventory entries in brackets.
  Several commits on one feature in a day share one line: reword it instead of
  adding another.
- Tests, tooling, documentation, refactors, benchmarks, ports not yet shipped
  and inventory bookkeeping get no line. A commit that changes files under
  `src/`, `port/`, `include/` or the web app's sources without adding a line
  ends its message with `Changelog: none`; the commit-msg hook refuses it
  otherwise.
- Do not rewrite an earlier day's line except to correct an error. A feature
  that is later renamed or removed gets a new line on that day.
- The file merges with Git's union driver, so two branches' lines are both
  kept. If a date then appears twice, `python scripts/port/whats_new.py tidy`
  joins them. `python scripts/port/whats_new.py` checks the file; the
  pre-commit hook and CI run it.
- The game shows these lines too (FORK-117): each build compiles the list
  in, the file-select screen shows a What's New notice after an update, and
  Iron Sights > System > What's New lists them. A line is printable ASCII,
  since the game's fonts draw it, and reads well wrapped at 29 characters
  on the watch. Changing a line's wording makes it new again for every
  player, so reword a past line only to correct an error.
- CI quotes the lines added since the release before at the top of each
  release's notes (`whats_new.py since COMMIT`), so a line is read by players
  as written: check its wording before pushing.

## First-person hand and arm invariants

Before changing hands, arms, wardrobe materials or their render paths, read
[the arm rendering contracts](scripts/port/arm_rendering.md). Preserve native
pistol hand vertices, UVs, colors, retained triangles and original material/render
setup unless the user explicitly requests a hand redesign. Fit the added forearm
to that protected hand. Rifle forearm bulk must not alter the grip hand, wrist
join or watch. Keep stock hand rendering separate from generated-arm shading.
Keep native pistol hands and added sleeves in the same weapon depth layer;
preserving hand data alone does not prevent skin from painting over a cuff.
Match generated wrist skin to the native weapon's UVs and vertex shade; change
only skin-owned attributes, preserving clothing/watch mapping and geometry.

Run the ROM-free wardrobe and ADS regressions for these changes. When the local
ROM is available, compare native pistols with the stock audit reference and
review intermediate ADS poses, both hands and affected wardrobes. Generated
reference images stay local unless published by the versioned review-gallery
generator. Deliberate contract changes must
update the guide, regression checks and fork inventory together.

## Render review gallery

Keep `review/hand-gallery` fresh for changes to rendering inputs. Use
`python scripts/port/hand_gallery.py generate`, review changed images, and stage
the gallery alongside its source changes. `verify` checks freshness and image
integrity without a ROM. Install the clone's pre-commit hook with `install-hook`;
the hook never stages files automatically and rejects partially staged render
inputs. See `scripts/port/hand_gallery.md` for the capture and hook workflow.

The inputs are in two tiers. A change to a strict-tier file (`STRICT_FILES` in
the tool: the hand, arm and wardrobe code, the game files the arm contracts
name, `port/fast3d/`, the weapon icon files, the capture path and the tool
itself) still needs a fresh, reviewed gallery. A change only to other rendering
inputs may leave the gallery pending. Pending is opt-in per clone through the
local Git setting `midas.galleryDefer` (`install-hook --defer` sets it); a clone
that can render leaves it off, so its hook regenerates on any staleness. CI
runs `verify --allow-pending`. A new file that draws hands, arms or wardrobe
must be added to `STRICT_FILES` in the same change.

A clone with `midas.galleryDefer` set may also commit a strict-tier change on a
branch other than `main` (owner decision, 2026-11-16): its hook still checks
the staged gallery's images and HTML, then passes and prints that the gallery
is stale on that branch. On `main`, on a detached HEAD, or without the setting,
the hook is unchanged, and `verify` and CI still fail on a strict mismatch, so
such a branch reaches `main` only through a regeneration on a machine that can
render.

## Render performance

A change that adds or alters something drawn or computed every frame gets a
smoke benchmark and a profile before it is committed: a render pass or
post-process, a shader, first-person or HUD drawing, an effect, a per-frame
mesh or texture build, or renderer state handling. The weapon glint looked
free and cost more than half of a browser frame (FORK-087); nobody could have
known without measuring.

- Build the commit from before the change (`stock.py --ref <commit> --name
  before`) and run `bench.py run --smoke` with both builds, on a quiet machine.
  Take one profiled run of each (`--env GE_PROFILE=profile.txt --keep`) and
  read `bench_profile.py`'s differences table. For a change the browser build
  compiles, also check its Render ms with the browser runner.
- Put the before and after figures in the change's `FORK_CHANGES.md` entry. A
  cost beyond the runs' own range is either fixed or stated there as the
  feature's price, with the setting that turns it off.
- Never ask the GL driver a question in a per-frame path: `glGet*`,
  `glIsEnabled`, `glGetError`, `glReadPixels`, `glCheckFramebufferStatus`,
  `glGetUniformLocation` and their like make the driver, and in a browser the
  GPU process, finish everything first. Cache locations at link time. The
  state shadow (`port/fast3d/gfx_gl_shadow.inl`, FORK-088) answers the state
  queries it tracks from memory; a pass that needs another piece of state adds
  it there, and a run with `GE_GLSHADOW_CHECK=1` must report no mismatch.
- Documentation, tooling and gameplay-only changes need none of this. See
  [the benchmark guide](scripts/port/benchmarks.md#smoke-check-for-a-render-change).

## Load before play

A slightly longer load is better than a stall during play. Work done the first
time something is seen (reading or decoding a file, building or uploading a
texture, compiling a shader, making GL objects, anything that waits for the
driver) belongs to the stage load or the boot. Runway's shutter decoded 60 HD
textures in one 350 ms frame because the pack was read on first draw
(FORK-090); a per-frame benchmark cannot see that.

- Do new first-use work while loading: prefetch it in the stage load
  (`port/fast3d/hd_texture_prefetch.cpp`, the shader prewarm, the warm-up
  frames in `port/src/port_late_loads.c`), or record it on first use so later
  runs load it ahead (`tools/shaders_base.txt`,
  `port/fast3d/texture_packs/hd_stage_prefetch.json`). When neither can work,
  do it in the background and show the old result until it is ready. Never
  stall a frame of play for it.
- Run `python scripts/port/late_load_audit.py` (the stages a change affects,
  or all of them) for a change that adds an asset, texture, shader, pass, file
  read or GL object, or changes when one loads. Compare its report with one
  from the build before the change (`--env GE_LOAD_AHEAD=0` audits the old
  first-use behaviour of one executable). A new late load, or a costlier one,
  is fixed or recorded in the change's `FORK_CHANGES.md` entry with its reason.
- `ge: late load:` lines in a game log name work done during play. Treat a new
  one as a regression.
- Leaving work on first use needs a reason in the inventory: memory the 32-bit
  Windows build cannot spare, or behaviour the original game has on purpose
  (the CLASSIC Load Hitches row). See [the guide](scripts/port/late_loads.md).

## Iron Sights settings

Settings this fork adds live on the Iron Sights page, not on upstream's pages.
In both the Options folder (`src/game/front.c`) and the watch
(`port/src/port_watchpages.c`), Gameplay > Iron Sights opens the subsections
Aiming and Movement, Combat Feedback, Enemies, HUD Additions, System and Graphics. Put a new fork
setting in the subsection that fits its topic in both menus, or add a
subsection when none fits. Fork-owned rows and actions (About / Build Info,
Suspend Points) belong there too.

- A fork change to an upstream setting leaves that setting where upstream put
  it; describe the fork behavior in its help text and the inventory.
- Keep midas.ini key names and sections stable when moving rows, so existing
  configurations keep working.
- A key that is deliberately ini-only, or in only one menu, needs an entry with
  its reason in `scripts/port/settings_placement.py`.
- `python scripts/port/settings_placement.py` enforces this against
  `scripts/port/settings_upstream_keys.txt`, the option keys at the inherited
  baseline; the pre-commit hook runs it. Refresh that list only when
  `FORK_CHANGES.md` deliberately advances the baseline.
- Update help lines (`port/src/port_option_help.c`), `tools/midas_ini_help.txt`
  and any docs or audits that name the setting's menu path.
- Reset Settings (FORK-103) is the one fork row on upstream's pages (owner
  decision, 2026-11-29): every settings page in both menus ends with Reset
  This Page, and System > Reset Settings resets everything or one page. A
  setting added to a page goes in that page's list in
  `port/src/port_settings_reset.c`, and a new settings page gets a section
  there; `python scripts/port/settings_reset.py` (run by the pre-commit
  hook) fails until it does. A key that must never be reset (consent,
  hardware setup) goes in its `sResetNever` with the reason.

## Input idioms

Every interactive screen must work with each supported input: keyboard, mouse,
gamepad and browser touch. When adding or changing a menu row, list, prompt,
capture or watch page, check how each input confirms, cancels or backs out,
adjusts a value, scrolls, and unbinds or deletes. No screen may need an input
that another supported one cannot send, and none may wait on one without a way
out.

- In menus, browser touch sends only cursor motion and A on a tap; the watch
  adds one-step arrows and Select/Back. Anything else needs a native touch
  context (`port/web/touch.c`, `portWebTouchContext`) with an overlay control in
  `web/src/touch-controls.tsx`, and coverage in the touch fixture and audits.
- Prompts and help text name the control the current input actually has.
- Record any input deliberately left unsupported, and why, in `FORK_CHANGES.md`.

## Local build artifacts

Do not keep previous executables as rebuild backups. The user accepts losing
save-state compatibility when the executable changes. Obsolete local game
executables and suspend images associated with those old builds may be purged
without another confirmation; there is no need to archive them first.

Keep the current main executable. Match suspend images to obsolete executable
build fingerprints before purging them; leave unknown or current-build images
alone. This permission concerns build artifacts and suspend images, not normal
campaign saves (`Data/Saves`), profiles, settings, source files or other user data.
Audit executables are temporary: remove the copied executable when the audit
finishes. The audit's logs and captures follow the cleanup rule below.

Clean up temporary generated files before pushing. Before each push, delete
what the task generated outside Git and no longer needs: its audit, capture
and repro folders under `build_win` (logs, screenshots, frame dumps, copied
executables), hand-gallery capture folders (`build_win/hand-gallery-*`),
temporary isolated build or runtime directories, and scratch scripts. Delete
them outright: the Recycle Bin shares the drive and frees nothing. Keep the
main executable and the files beside it (DLLs, `.map`, link outputs,
`shiny_weapons.ini`), `build_win/Data`, `midas.ini`, saves and profiles, the
CMake build trees (`build_win`, `build_win/hd-prototype`), Sentry inputs
(`build_win/sentry-*`), and files the owner placed there (recordings,
screenshots). Leave alone what another session or running process may still
use. A finding a `FORK_CHANGES.md` entry relies on belongs in that entry's
text; if an entry names a capture folder, update the entry when the folder
is removed.

The user may play/debug the main Windows executable during development. Before
building or replacing an executable, check running game processes and their
resolved executable paths. Use a separate CMake binary directory and isolated
runtime directory when a build or audit could collide with a running instance
(for example `build_win/hd-prototype`). Keep the main executable, settings,
saves, logs and crash output untouched. Do not stop a user's game to make a
build succeed. Audit only task-owned processes and remove only their temporary
executable copies after they exit. This also applies to gallery regeneration;
pass its isolated executable rather than rebuilding an active player binary.

Every checkout builds into its own `build_win`. Never build a linked
worktree's sources in the main checkout's `build_win` (for example by
mounting the worktree over it in the container): make decides by file times,
so a shared tree links another session's newer objects, and a stale Reload
Speed object once removed every weapon delay (FORK-102). From a worktree, run
`python scripts/port/worktree_build.py`: it builds the worktree's own
`build_win` with the main tree's CMake options and the real commit stamp, and
rebuilds from clean when that tree was last built from another checkout.
`--install` then copies the game and the files the build writes beside it
into the main `build_win` for the owner to play, refusing while a game runs
from there. A worktree's gallery run passes its own executable.

## Repo-Local Guidance

- Minimize changes in upstream-owned files. Put new fork behavior in focused
  files under existing fork/platform directories, connected through small,
  explicit hooks. Preserve upstream layout and names; avoid unrelated formatting
  and broad refactors. Extract existing fork code when the boundary is clear and
  verification can establish equivalent behavior. Do not force separation that
  adds needless indirection or weakens rendering/ABI contracts. Document shared
  hooks and overlapping upstream behavior in `FORK_CHANGES.md` for later merges.
- When starting a job that should take more than a few minutes (a build,
  a play or comparison set, a mission smoke, a benchmark, a gallery
  regeneration, a CI wait), tell the owner roughly how long it should take
  and what the estimate rests on: the frames it plays (60 a second, divided
  among the jobs run at once), an earlier run of the same job, or the
  timings recorded in the inventory. Say so when an estimate turns out
  well wrong, and when two jobs share the machine and slow each other.
- Default delivery is direct to `main`: sync remote state, complete the requested
  work, run the relevant checks, then commit and push to `main`. Do not create a
  feature branch or pull request by default. Use a PR only when the user requests
  one or an external requirement makes it necessary, such as an upstream
  contribution or branch protection. Preserve unrelated work and never bypass
  protections or force-push to satisfy this preference.
- Web target work follows the accepted [plan](scripts/port/web_target_plan.md) and
  [milestone progress](scripts/port/web_target_progress.md). Read both before
  resuming; update only the relevant stable milestone block with changes,
  verification evidence, blockers and the next action before handing off.
- The native 64-bit port (and the macOS and Apple TV builds that depend on it)
  follows the accepted [64-bit plan](scripts/port/native_64bit_plan.md). Read it
  before resuming, keep the 32-bit and web builds working, do not reopen its
  recorded decisions, and update its milestone status table before handing off.
  The [64-bit Linux guide](scripts/port/linux_64bit.md) has the x86_64 images,
  the development and release builds, the package check and the known limits.
- The native macOS build (Apple Silicon, MAC-001 to MAC-006) follows the
  accepted [macOS plan](scripts/port/macos_plan.md). Read it before resuming,
  do not reopen its recorded decisions or the 64-bit plan's, keep every edit
  under `port/fast3d/` on its strict-tier branch, and update its milestone
  status table before handing off. The Apple TV build gets its own plan after
  it.
- macOS trees and their run output live under `build/mac/` (`headless`,
  `san`, `cmp`), never in `build_win` or `build/lp64`; a macOS configure is
  64-bit and arm64 only, and CMake refuses another. The check of a change on
  a Mac (MAC-001, [the macOS guide](scripts/port/macos.md)) is `cmake -S .
  -B build/mac/headless -G Ninja -DCMAKE_BUILD_TYPE=Debug
  -DGE_POINTER_BITS=64 -DGE_HEADLESS=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
  && cmake --build build/mac/headless`, then `lp64_diagnostics.py gate
  build/mac/headless`, `lp64_diagnostics.py narrowing --check
  build/mac/headless` and `lp64_boot.py --expect-run`; `bash
  scripts/port/macos_harnesses.sh` runs every harness and passes a `SKIP`
  line only from its list. CI's `macos-arm64-tests` job runs these without
  a ROM. Every macOS link runs `scripts/port/macos_link_check.py`: a 64-bit
  build's undefined weak references need `-Wl,-undefined,dynamic_lookup`
  on Mach-O, and the check fails the build on a strong undefined symbol,
  which that flag would otherwise leave to fail in play. On a clang tree
  `narrowing --check` reads clang's wording and holds its places to
  `scripts/port/lp64_narrowing_clang.txt` (clang lists places GCC's check
  cannot see; a new one is fixed, or read and given its line and reason),
  and `unprototyped` exits 2, since it needs GCC: run it and the other
  static checks in the x86_64 container as above. macOS-only code goes in
  `port/src/port_macos.c`; an edit to a shared file is behind `__APPLE__`
  or CMake's `APPLE` and still owes the Linux gate and `compare_win32.py`.
  A harness takes compiler- and linker-specific flags from the helpers in
  `scripts/port/harness_widths.sh`, never a GNU flag by name.
- The macOS window (MAC-002, [the macOS guide](scripts/port/macos.md#the-game-in-a-window)):
  its strict-tier half is on the branch `macos/strict` until the owner's
  laptop lands it, so until then the video tree builds only in that
  branch's working tree (`git worktree add ../Iron-Sights-macos-strict
  macos/strict`). The check there adds, to the headless lines above, `cmake
  -S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug
  -DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON &&
  cmake --build build/mac/video`, the gate and `narrowing --check` over
  `build/mac/video`, and `python3 scripts/port/audit_buffers.py
  --mission-smoke build/mac/video/IronSights --rom ROM --video --frames
  1800 --jobs 4 --output build/mac/smoke-video/missions.json` (20 `PASS`).
  SDL2 comes from `SDL2_MACOS_ROOT` (Homebrew's prefix by default); the
  link names that one library. An automated run on a Mac is hidden: the
  tools give a video case `SDL_VIDEODRIVER=cocoa`, `GE_WINDOW_HIDDEN=1` (a
  real Cocoa window that is created and never shown) and
  `SDL_MAC_BACKGROUND_APP=1`, and refuse them from `--env`;
  `audit_buffers.py --visible` and a hand-started game are the shown ones,
  and a run that shows a window on the owner's screen is announced first.
  A run with `GE_WINDOW` set keeps one pixel a point (no Retina), so its
  pictures and digests compare with Linux's; `GE_HIDPI=1` or `0`
  overrides for a measuring run. Strict-tier macOS work is committed on
  `macos/strict` only, which is merged with `main`, never rebased and
  never merged into `main` from a Mac; every edit under `port/fast3d/` is
  inside `#ifdef __APPLE__`, or FORK-093 says why not. A change to the
  window's code runs once under Xcode's Main Thread Checker with
  `GE_WINDOW_EXERCISE` (the guide has the line): window queries stay on
  the main thread.
- The native Windows x64 build (WIN64-001 to WIN64-004) follows the accepted
  [Windows x64 plan](scripts/port/windows_x64_plan.md). Read it before
  resuming, do not reopen its recorded decisions or the 64-bit plan's, keep
  the 32-bit Windows exe in `build_win` and the 64-bit one in `build_win64`,
  and update its milestone status table before handing off. CI's tests job
  also configures a MinGW x64 video tree (`build/lp64/gate-mingw`, with
  `cmake/mingw-x86_64.cmake`) and runs `lp64_diagnostics.py gate`,
  `narrowing --check` and `unprototyped --check` over it together with
  `build/lp64/gate` and `gate-video`, since the allowlists must match the
  trees' places exactly; `test_abi_probe.sh` compiles the layout probe with
  the x86_64 MinGW compiler too. On Windows, `lp64_play.py run --video`,
  `lp64_equiv.py run --video` and `audit_buffers.py --mission-smoke
  --video` run natively from Windows' Python on a `build_win64` or
  comparison exe: SDL's offscreen driver has no GL there, so each case opens
  a real 640x480 window (`SDL_VIDEODRIVER=windows`), and `SDL2.dll` is linked
  beside each case's copy (`run_copies.py`). The 64-bit headless tree does
  not link on Windows, so Windows runs are video runs.
- ROM data converters (LP64-004) are `port/src/romconv_*.c`, declared in
  `port/include/port_romconv.h`, `port_romconv_audio.h` and
  `port_romconv_stage.h`, with the file layouts they read in
  `port_romlayout.h`, `port_romlayout_audio.h` and `port_romlayout_stage.h`.
  CMake compiles that pattern only at 64 bits and in the 32-bit headless
  oracle build (`-DGE_LP64_ORACLE=ON`), never in a shipped 32-bit build, and
  with `-Werror=incompatible-pointer-types`. Call one from shared code only
  inside `#if IS_64_BIT` or `#ifdef GE_LP64_ORACLE`, leaving the existing code
  unedited in the other branch. The oracle build compares each converter with
  the in-place conversion it replaces; with the ROM, in the i686 container,
  configure `build/lp64/oracle` with `-DGE_HEADLESS=ON -DGE_LP64_ORACLE=ON`,
  build it, and run `python3 scripts/port/lp64_oracle.py --rom
  /rom/baserom.u.z64 --classes "animation tables,text banks,audio
  banks,music sequences,textures,fonts,models,backgrounds,collision
  tiles,setup files" --frames 1800 --fixed-tick
  build/lp64/oracle/IronSights`; it passes when each class reports `N files,
  0 differ` with N above zero. `scripts/port/lp64_census.py compare DIR32
  DIR64` compares what the missions load at both widths, from the folders of
  a 32-bit and a 64-bit `audit_buffers.py --mission-smoke ... --frames 1800
  --fixed-tick` run. `audit_buffers.py --mission-smoke EXECUTABLE --rom
  /rom/baserom.u.z64 --video --frames 1800 --jobs 4 --output
  build/lp64/smoke/NAME/missions.json` (LP64-006 Task 10) runs the 20 missions
  on a `GE_VIDEO` executable offscreen with what `lp64_play.py run --video`
  gives a case (`lp64_play_run.py`'s variables, a `HOME` and icon cache in each
  folder and its windowed `midas.ini`, imported, never copied), limits each to
  `lp64_play_run.timeout_seconds(frames)` instead of the headless 120 s, and
  passes a mission only with `ge: video: window + GL context up` and 30
  pictures or more; on the Mac always pass `--output` under `build/lp64/`
  (the default is `build_win/buffer-audit`). `scripts/port/lp64_boot.py --expect-run [--frames N]` is
  the normal boot check: it passes a 64-bit executable that runs N frames
  (600 by default), logs `ge: frame limit reached: frames=N` and exits 0;
  `--expect-stop NAME` remains for the test hook below. A 64-bit run, in the
  boot check or the mission smoke, fails on any `ge: lp64:` line outside the
  informational list (`INFORMATIONAL_PREFIXES` in `lp64_boot.py`); a new
  informational line is added there deliberately. One of them is `ge: lp64:
  peak POOL USED of SIZE bytes` (LP64-005 Task 13): a 64-bit build prints each
  pool's largest use (`portLp64PoolUse`, `port/include/port_lp64.h`) at each
  stage unload and at exit, never per frame. One pool is `high arena`
  (LP64-006 Task 11b): `portAllocHigh`'s 64 MB (`port/src/pcsched.c`), which
  only grows, so its line shows all it holds since the game started. At 64
  bits the models' converted display lists are its blocks, and
  `port/src/port_gdl_store.c` gives a block back when a later model load
  writes its image over the node record that pointed at it, then hands it to
  the next list it holds (`port/include/port_gdl_store.h` has the rule).
  Code that keeps a model list's address must not keep it past that model's
  image; a 32-bit build still takes a new block for every list of every load.
- `scripts/port/lp64_play.py` (LP64-005) runs named sets of 64-bit game runs
  and judges each by what its log shows: `python3 scripts/port/lp64_play.py
  run --rom /rom/baserom.u.z64 --set demos,stages,stops,menus,tours,attract
  --output build/lp64/play/NAME EXECUTABLE`, in the container of the
  executable's architecture. A case passes only with the exit status it
  expects, no sanitizer report, fatal signal, `ASSERTION FAULT` or failing
  `ge: lp64:` line, and every line that proves its subject ran (a demo's
  start and its exit at the measured tick, a stage's launch and background,
  a tour's rooms); the cases and their measured figures are in
  `lp64_play_cases.py`. `traces --expect scripts/port/lp64_demo_traces.txt
  DIR_REF DIR_NEW` compares each demo's per-tick trace with the i686 build's,
  whose two runs must first agree (`traces --reference-check`); a fix that
  makes a demo match lowers its line in that file. Runs are paced in real
  time, 60 retraces a second, so the sets take their frames' time. Never run
  them with `GE_FIXEDTICK` (a demo then advances one field a tick instead of
  at its recorded pace and ends at another tick) or `GE_NOSLEEP` (the frame
  limit, which counts retraces, then passes before the game has done
  anything); the tool refuses both from `--env`. A case marked
  `lockstep=True` runs with `GE_LOCKSTEP=1` instead (one retrace a game
  frame and a clock that counts them, `port/include/port_lockstep.h`);
  `--env` refuses `GE_LOCKSTEP`, and demos never run in lockstep.
- `lp64_play.py run --video [--shots N] ...` runs a `GE_VIDEO` executable
  offscreen (`SDL_VIDEODRIVER=offscreen`, Mesa's software GL; the dummy
  driver cannot make a GL context), with `SDL_AUDIODRIVER=dummy`,
  `GE_WINDOW=640x480` (windowed through a `midas.ini` holding `[display]
  fullscreen=windowed` that the tool writes in each case's folder, since
  `GE_WINDOW` sets only the windowed size; the file also holds
  `dead_bodies_kept=0`, because the cases and the pool budgets were measured
  with Rare's pools and a build that draws starts at 100, FORK-114),
  `GE_NOINPUT=1`, a `HOME` and
  `GE_ICON_CACHE_DIR` in each case's folder, and `GE_TICKHZ=60`: a video
  build's retrace pump runs at its `tickhz`, 120 in the shipped default
  `midas.ini`, and the cases' frames were measured at 60 retraces a second,
  so video runs count retraces at 60 like headless ones. At 60 the render
  thread is off and the pump waits for each picture, so a renderer slower
  than 60 pictures a second stretches a case's wall time (the emulated
  32-bit reference took 769 s for a demo case's 3,000 frames). On such a
  slow host, an emulated container in particular, add `--timeout-scale F`
  (at least 1), which multiplies every case's wall-clock limit and changes
  nothing else; `play.json` records it. With `--video`, `--env` refuses
  the variables the tool sets for a video case (those above). Each case
  must also log `ge: video: window + GL context up` and a picture count
  at least its `pictures` (30), read
  from the last frame-limit line's `gfxtasks=` or, for a case that ends
  itself such as the soak, the last once-a-second `gfx tasks submitted`
  heartbeat; a stop, which ends at its FATAL line, needs only the GL
  line. Its verdict names the pictures it drew. `--shots N` adds `GE_SHOT=N` (a screenshot every N
  pictures) and keeps each case's last screenshot as `DIR/CASE.bmp`, a
  ROM-derived picture that stays under `build/lp64/`; `--keep-shots` keeps
  every one in `DIR/CASE.shots/`. `--frames-scale K` runs each case for K
  times its frames (the sanitizer video runs use 3). The 32-bit video
  reference runs in its own image, `midas-lp64-i686-video`:
  `python3 scripts/port/lp64_env.py run --arch i686 --video -- sh -c 'cmake
  -S . -B build/lp64/ref-i686-video -DCMAKE_BUILD_TYPE=Debug -DGE_VIDEO=ON
  -DSDL2_LINUX_ROOT=/home/dev/sdl2-linux-i686
  -DCMAKE_CXX_FLAGS=-D_scheduler_h_ && cmake --build
  build/lp64/ref-i686-video -j"$(nproc)"'` (the `-D_scheduler_h_` keeps
  `src/sched.h`'s game definitions out of GCC 13's C++ `<chrono>` at 32
  bits; FORK-089 says why), built by `lp64_env.py build-images` from
  `scripts/port/lp64-i686-video.Dockerfile` with an empty build context.
  The `sound` set runs only with `--video`: each case records its mixed
  output to `DIR/CASE.wav` through `GE_AUDIO_CAPTURE` (refused from
  `--env`, on every set) and fails on an `audio frame skipped` line, on an
  audio health line counting a refusal (a log need not have one), or on
  a recording that is not 22,050 Hz stereo, at least 10 s long (by the bytes
  it holds) and peaking at 1,000 or more;
  `lp64_play.py sound DIR` prints each recording's length, peak and share of
  non-zero samples. Recordings are ROM-derived and stay under `build/lp64/`.
  `lp64_play.py peaks DIR...` prints, for each pool, the largest `ge: lp64:
  peak` share over the folders' logs with the case that had it, and any
  exhaustion lines. `--by-stage` prints each pool, stage and size with its
  largest peak and case, marked `ABOVE HALF`; a print belongs to the level
  of a `ge: load_bg_file levelid=` line logged since the print before it,
  else to level 0, the front end. `--budget FILE` checks the same against
  `scripts/port/lp64_budgets.txt` (LP64-006 Task 11) and prints `OK: N pool
  and stage pairs within budget`. `scripts/port/lp64_budgets.py` (standard
  library only, `--help`) writes that file from run folders' peaks: it keeps
  each line's larger peak, lists the persistent pools in every level,
  `--retire POOL:SIZE` drops a size the source no longer builds and
  `--withhold POOL:LEVEL:SIZE:REASON` marks a line `withheld:`; it refuses a
  line past half that is not withheld and any exhaustion line. At 64 bits
  every pool in every stage is at least twice its largest measured peak: a
  pool, stage and size that the file does not list, that is past half its
  size or that logs an exhaustion line fails, unless its line is marked
  `withheld:` with the
  reason. A pool that passes half is raised at 64 bits only, to twice its
  peak rounded up to its alignment, and its line updated. The vertex pool
  has a 64-bit floor of 512 KB a player in every stage
  (`PORT_DYN_VERTEX_MIN_PER_PLAYER`, `port/include/port_dyn.h`), because
  the owner's play used about 1.47 times the automated runs' peaks.
- `-DGE_COMPARE=ON` (LP64-006) configures a comparison build: the in-tree
  `tanf`, `atanf` and `cosf` (`port/src/port_compare_math.c`) and Arm's
  `sinf`, `expf` and `powf` (`port/src/port_compare_math_arm.c` and
  `port_compare_math_arm_sinf.c`, MIT, from optimized-routines; MAC-001), alike
  on every host, replace libm's (`test_lp64_compare.sh` pins the six sweep
  hashes), and the play harness (`PORT_PLAY_HARNESS`) is on at
  either width, a 32-bit video build included; with `GE_VIDEO` it also
  compiles the picture digest (`port/src/port_gfx_digest.cpp`), which wraps
  the renderer's table when `GE_GFXDIGEST` is set. `-DGE_COMPARE_LIBM=ON` keeps
  libm's maths. It is never shipped: `package_linux.py` and
  `package_windows.py` refuse it. Its trees are `build/lp64/cmp-i686`,
  `cmp-x64`, `cmp-a64` and their `-video` twins. Nothing in its pictures may
  follow the host's clock or the tree: it finishes Baked Lighting's trace
  during the stage load, times the console's messages by pictures, and
  draws a fixed build stamp (`port_baked_light.c`, `port_console.c`,
  `port_startup.c`, each under `#ifdef GE_COMPARE`).
- `scripts/port/lp64_equiv.py` (LP64-006) runs the comparison's 38 cases
  (`lp64_equiv_cases.py`: the `demos`, paced by their recordings; `solo`,
  `mp`, `menus` and `reload` in lockstep) on a comparison build:
  `python3 scripts/port/lp64_equiv.py run --rom /rom/baserom.u.z64 --set
  demos,solo,mp,menus,reload --repeat 2 --output build/lp64/equiv/RUN/ARCH
  EXECUTABLE` must print `OK: 38 of 38 cases ran` and `OK: 38 of 38 cases
  agree with themselves`; `compare --streams sim --expect
  scripts/port/lp64_equiv_expected.txt DIR...` then compares the builds
  (`lp64_equiv_compare.py`); it refuses a folder whose runs failed or did
  not repeat (its `equiv.json` records whether each case ran and agreed
  with itself), and `sensitivity` requires every stream to
  differ between two seeds. A demo is paced, so its `sim` stream is its
  playback only: the trace's `demo=K` lines (`port_simtrace.h`), keyed by
  the recording's tick and compared without `n` and `timer`, which the
  host's pace sets (`lp64_equiv_streams.py`'s `sim-demo`). The lockstep
  routes are `P` records only, forward and sidestep legs: a headless
  replay acts on nothing else, and nothing in a `P` record turns Bond, so
  each lockstep case keeps one facing and the demos are the cases that
  turn. A route with
  fire needs `moved` and at least `SHOT_FLOOR` (15) shots, except the
  cases `lp64_equiv_cases.py` lists as unarmed or without control. It
  refuses an executable that does not log `ge: compare: on` (with
  `--maths-off`, `ge: compare: on (libm)`), and `--env` refuses the
  variables it sets (`GE_LOCKSTEP`, `GE_FIXEDTICK`, `GE_NOSLEEP`,
  `GE_SIMTRACE`, `GE_GFXDIGEST`, `GE_GFXDIGEST_NODRAW`, `GE_AUDIO_LOCK`,
  `GE_AUDIO_CAPTURE`, `GE_SEED`, `GE_IRONSIGHTS_FONTS`). The streams (`CASE.sim`, and with
  `--video` `CASE.gfx` and `CASE.wav`) are ROM-derived and stay under
  `build/lp64/`. `lp64_equiv_expected.txt` lists the only differences
  allowed, each with its first tick and its cause; a listed difference that
  now matches fails. An `explained:` line may carry `sha256=HEX` after its
  tick, the hash of the newer build's normalised stream in a run made with
  `--video`, and then `headless-sha256=HEX`, the same for a run made
  without (a headless build's `sim` stream is not its video twin's), and
  `compare` fails a matching difference whose stream hashes otherwise than
  the pin of the newer folder's kind; a line pinned only for the other
  kind is judged by its first tick, and `compare` notes it (a line with
  no pin is judged so without a note). `lp64_equiv.py pins
  --streams S --expect FILE DIR...` prints the lines with fresh hashes of
  the folders' kind, keeps the other kind's, and never writes the file.
  The owner allowed these pins in the committed file (2026-11-23): its 12
  `i686:x64` and `i686:a64` lines carry a video pin (18 until LP64-007
  Task 12's 32-bit fix made the six cause-A lines match), the two Jungle
  `default` `sim` lines also carry a headless one, and
  a pin changes only after the stream's change is traced; the streams and
  every other hash list of ROM-derived output stay under `build/lp64/`.
  `compare` also prints which of the
  file's lines it did not exercise, and notes folders run at different
  commits: `equiv.json` records the checkout's commit, the executable's
  sha256 and the `--env` given. A video run fails a recording that peaks
  below 1,000, as the play harness's `sound` set does. `--profile all`
  (video only, `lp64_equiv_profile.py`) sets every fork option, with
  `font_style` at Iron Sights, never Enhanced,
  and `GE_IRONSIGHTS_FONTS=1` so that style loads, and no texture pack.
  `CASE.gfx` is the picture digest (`port_gfx_digest.h`): an `F` line a
  frame hashing what the renderer is asked to draw, by content, never by an
  address or a handle. The runner sets `GE_GFXDIGEST_NODRAW=1`, which skips
  the drawing, unless `--draw`; both give one digest. A demo's `gfx` is its
  playback too (`gfx-demo`: the `F` lines with `demo=K`, one a recording
  tick, without `n` and `tick`). Self-agreement and `sensitivity` judge
  `sim`, `gfx` and `snd`. `snd` is `CASE.wav` under the sound lock
  (`port_audio_lock.h`, compiled only in a comparison build): with
  `GE_AUDIO_LOCK` set, the audio pump mixes one frame of the game's frame
  size a game field and nothing by the SDL queue or the host's clock, logs
  `ge: audio: locked to game fields`, and frame k of the recording is field
  k + 1's; elsewhere the variable does nothing. A video run fails without
  that line, `compare --streams snd` refuses a recording made without it,
  and a demo's `snd` is never judged (the runner and `compare` print why):
  the host's pace sets a demo's fields a recording tick. `--env
  GE_GFXDIGEST_DETAIL=A-B` adds a `C` line a call for frames A to B, which
  names the call where two digests part.
  The pinned ticks of `walk` and `dam-twice` are measured again through `stepped(NAME)` when a front-end or watch change
  moves them. Set `saves` (Task 13, outside the 38) holds `saves-depot`, which walks folder 1 of a
  campaign `test_save_widths.sh` keeps (`MIDAS_SAVE_WIDTHS_KEEP=DIR`) to Depot, which only its twelve
  completed missions offer; `run --saves DIR` copies DIR into each of its runs and its route's
  recording runs, and a run that leaves one of DIR's files with other bytes fails.
  `scripts/port/lp64_equiv_pictures.py` (Task 8) checks drawn pixels
  beside the digest: `shots DIR_A DIR_B` compares each case's screenshot
  of two `run --video --draw --shots TICK` folders (and fails when the two
  ran other cases or ticks), `gallery --rom ROM
  --output DIR EXECUTABLE` runs the hand gallery's capture mode offscreen
  (its fixture and variables read from `hand_gallery.py`, imported, never
  edited, and `generate` never called) and writes the 216 captures' pixel
  hashes to `DIR/gallery.txt`, and `gallery-compare A B` counts those that
  differ. Pixels that differ under equal digests are the rasterizer's,
  recorded with their size; different digests are a defect or an
  explained difference. Its screenshots and hash lists are ROM-derived
  and stay under `build/lp64/`.
- Storage for a record or a display list is sized by `sizeof` of what it
  holds, never by a literal byte count or by filler members, and a member
  that overlays another record by position is pinned at both widths in the
  layout probe (`scripts/port/abi_probe/probe.c`). Records and commands that
  hold pointers grow at 64 bits. Sanitizer builds (`GE_SANITIZE`) poison the
  game's arenas (`port/include/port_poison.h`: the bank with a 32-byte
  poisoned gap after each block, the room heap, the music heap in whole
  16-byte lines, the graphics pool from each frame's start) and compile C
  with `-fno-common`, so a run of a block into the next and an overrun of a
  global array are reported; shipped builds keep their layout. They still do
  not see an overrun inside one block that its user carves up (the front
  end's gun barrel list, the synthesizer's parameter pool), up to 15 bytes
  past a music-heap request, or the tail of an 8-byte shadow unit shared
  with the previous block. `g_ModelHitEntries`
  (`src/game/objecthandler.c`) was 600 times 0x14 bytes for a 40-byte
  record, and the pause list `buffer_for_watch_static_DL`
  (`src/game/bondview.h`) was one `Gfx` and six `s32` fillers for three
  commands.
- Every place the C sources read a record through another type has one
  reviewed line in `scripts/port/lp64_overlays_reviewed.txt`:
  `python3 scripts/port/lp64_overlays.py list` finds six kinds (`index`,
  `offset`, `opaque`, `record`, `run`, `stored`; `--help` says what each
  covers and what the tool cannot see), and `check` fails on a site without a
  line or a line without a site. A line's verdict is `typed`, `same`,
  `overlay-64`, `dead` or `defect`, with its reason. A `same` names, by its
  message, a layout assertion in the probe (`scripts/port/abi_probe/`) that
  was seen failing at both widths when the bytes it pins drift. A reason that
  rests on what the stock ROM holds says `measured:` and gives the scanner
  command that measured it (`lp64_model_scan.py`, `lp64_setup_scan.py`);
  a scratch reader's figure is not a measurement. A type that a 64-bit build
  reaches only through pointers is judged over its real record and every
  member read through it anywhere, not only at the line that casts to it
  (R11, FORK-089's table). `scripts/port/lp64_pointer_types.txt` pins the
  list: `python3 scripts/port/lp64_pointer_types.py check build/lp64/gate
  build/lp64/gate-video` runs in CI after the trees' `ge_buildinfo`
  targets are built; run it on the machine or container that configured
  the tree (its compile commands hold that machine's paths), and a new
  pointer-only type fails it until the type has its row. A new member
  access through a listed view type is not caught: it updates that type's
  row and its probe assertion by hand. A `defect` line is temporary: its
  reason starts with its owner (`Task N:`, `strict:` or `undecided:`), and
  the fix takes the site off the list or changes its verdict in the same
  change. CI's tests step runs `check --no-defects`, which also fails while
  any `defect` line remains, naming each; run it before pushing a change to
  C or C++.
- At `GE_POINTER_BITS=64`, C and C++ that mix pointers with 32-bit integers do
  not compile: `CMakeLists.txt` gives 64-bit C `-Werror=int-conversion
  -Werror=pointer-to-int-cast -Werror=int-to-pointer-cast` and 64-bit C++
  `-Werror=int-to-pointer-cast` (C++ rejects the other two by itself) instead
  of `-w`, and switches off by name each other warning class the 64-bit build
  printed that has a `-W` option. The C log is clean; the C++ log keeps
  eleven warnings that have no option, in `port/fast3d` (the comment beside
  the flags lists the classes, with counts). CI's tests job
  configures a 64-bit headless tree (`build/lp64/gate`) and a 64-bit video
  tree (`build/lp64/gate-video`), builds only their `ge_buildinfo` target, and
  runs `python3 scripts/port/lp64_diagnostics.py gate build/lp64/gate
  build/lp64/gate-video`, which refuses an entry lacking those flags or
  carrying `-w`, `-Wno-error`, a `-Wno-` for a gated kind or a response file,
  then compiles every C and C++ file of both trees with its own flags and fails
  naming each file that does not compile. It also refuses an aarch64 tree's
  command (its compiler's `-dumpmachine`) without `-ffp-contract=off` as its
  last `-ffp-contract=`. Two more checks follow it on the same
  trees: `lp64_diagnostics.py narrowing --check` (implicit narrowing of a
  `uintptr_t`, `intptr_t` or `romptr_t`) and `unprototyped --check` (calls
  without a prototype to functions that take or return a pointer or 64-bit
  value, or that the tree does not define, such as `memset` or `strlen`,
  under either of GCC's wordings). Each compares its places with an
  exact-match allowlist, and a
  missing file allows none (`scripts/port/lp64_static_checks.py`): no
  narrowing place is allowed, so `lp64_narrowing_allowed.txt` exists only if
  one is deliberately allowed, with its reason; `lp64_unprototyped_allowed.txt`
  lists the remaining calls with theirs. Beside them, `python3
  scripts/port/lp64_casts.py check` holds the truncating casts to their
  allowlist and `lp64_overlays.py check --no-defects` (above) the reviewed
  reads; CI's tests step runs all four. `python3 scripts/port/lp64_lto.py
  check LOG...` (LP64-006 Task 15) holds the link-time type mismatches, a
  declaration that disagrees with its definition in another file, to
  `scripts/port/lp64_lto_allowed.txt` (`SYMBOL reason` a line): the logs'
  mismatched symbols must equal its symbols exactly, a missing file allows
  none, and it refuses a log without a finished link; `list LOG...` prints
  each mismatch with both declarations. The logs come from two scratch trees
  that nothing ships from, `build/lp64/lto` (with `-DGE_HEADLESS=ON`) and
  `build/lp64/lto-video` (`-DGE_VIDEO=ON`), each configured with
  `-DCMAKE_BUILD_TYPE=Debug -DGE_POINTER_BITS=64`, `-flto=auto
  -Wlto-type-mismatch` in `CMAKE_C_FLAGS`, `CMAKE_CXX_FLAGS` and
  `CMAKE_EXE_LINKER_FLAGS`, and `env;-u;MAKEFLAGS` as
  `CMAKE_C_LINKER_LAUNCHER` and `CMAKE_CXX_LINKER_LAUNCHER` (under make's
  jobserver GCC 13.3's `lto1` aborts in `jobserver_info::return_token`), and
  built with `LC_ALL=C cmake --build TREE --target ge -j"$(nproc)" >
  TREE/lto-build.log 2>&1`; CI's tests step runs those lines and the check
  (about a minute a tree at four jobs). Never add `-flto` to another tree or
  to the default flags. Allowlists are lowered as places are
  fixed and never raised without a reason. Run the
  same lines in the x86_64 or aarch64 container (GCC 13) before pushing a
  change to C, C++ or the build; `lp64_diagnostics.py sites [--messages]
  [FILE...]` lists the conversions of those trees as `file:line: kind`. A new
  warning class in the 64-bit log gets fixed, or a named `-Wno-` flag with its
  count in that comment; never `-w`.
- All ten ROM asset classes are converted at 64 bits: each entry of
  `port/src/port_lp64.c`'s table is 1. Each in-place conversion still starts
  with `portLp64RequireConverter` (`port/include/port_lp64.h`), so a 64-bit
  game stops with exit status 5, naming the class, only when an entry is set
  back to 0 or when a test driver is built with `GE_LP64_TEST_UNCONVERTED`
  naming a class (`test_lp64_address.sh` does, so that the stop and
  `lp64_boot.py --expect-stop "NAME"` stay tested); CMake never defines it.
  A 64-bit build has no compiled-in asset copy to fall back to, and the
  `GE_ROM*=0` switches are ignored there: it stops by name, with exit status
  1, on a file of one of these classes that the ROM does not serve and on a
  missing ROM segment. A converter that refuses a file logs `ge: lp64:
  cannot convert CLASS "FILE": ...`; the game then stops by name, except that
  a refused text bank is zeroed and the game carries on, and a refused model
  loads with empty tables (or stops by name if even those do not fit its
  room). A pool whose overrun is fatal
  (the music heap, the graphics buffer) stops it with exit status 6.
- The in-game updater (UPD-001 to UPD-004) follows the accepted
  [in-game update plan](scripts/port/self_update_plan.md). Read it before
  resuming, do not reopen its recorded decisions, never let it update a local,
  dirty or comparison build, and update its milestone status table before
  handing off.
- Fonts, sharp text rendering and other original game assets follow the
  accepted [open assets plan](scripts/port/open_assets_plan.md). Read it before
  resuming, keep its provenance rules (drawn from scratch, MIT, no ROM-derived
  data in the assets), and update its milestone status table before handing off.
- Pose Lab (FORK-113, [the guide](scripts/port/pose_lab.md)) is the
  development build for placing the first-person gun, hands and arms:
  `python scripts/port/pose_lab.py build` and `run` build and open it from
  its own tree, `build_win/pose-lab`, with its run folder
  `build_win/pose-lab-run`; keep both, as the owner's tools. It is never
  shipped (`-DGE_POSE_LAB=ON`; the packaging tools refuse it), and an
  ordinary build must draw the same with its hooks in place: the
  `PORT_POSE_LAB_F` and `PORT_POSE_LAB_V` macros expand to nothing there. A
  new lookup of a figure that places a hand, arm or ADS pose goes through
  them, and the figure is added to the lab (`tools/pose_lab/pose_lab.c`), so
  the lab can still show every figure. Its orbit camera turns what is drawn
  through the projection given to `portAdsBeginHandLayer`
  (`PORT_POSE_LAB_ORBIT` in `src/game/gunfire.c`), so anything new drawn
  with the first-person gun, hands or arms uses that projection, never one
  of its own. Its drag handles ask `adsDrawHands` for each hand's palm and
  elbow (`PORT_POSE_LAB_PROBE` in `port/src/ads_hands.c`, run from
  `PORT_POSE_LAB_HANDLES` in `gunfire.c`), so a change to how a generated
  arm's pose is worked out keeps that hook after the pose and before the
  drawing; `G_NOOP` tag `0x6B` in `port/fast3d/gfx_pc.cpp` is the lab's. A
  hook is added so that the ordinary build's object stays the same:
  compare its disassembly before and after. Figures from a lab export are applied
  as the guide says: table rows as they are, and a rule over guns (arm scale,
  elbow targets, roll) or a wrist scale only after asking the owner. After a
  change to the lab or its hooks run `bash scripts/port/test_pose_lab.sh`,
  `python scripts/port/test_pose_lab.py` and, with the ROM,
  `python scripts/port/pose_lab.py selftest`.
- Application icons (the Windows executable, window, Linux and Steam Deck menu,
  browser favicon, Home Screen and web app manifest), the link-preview image
  and the Steam library art all come from
  `python scripts/port/make_brand_art.py`. Change the design there, rerun it,
  and commit its outputs together with `scripts/port/brand-art.sha256`;
  `test_steam_art.py` fails if an output no longer matches the generator. A new
  place that shows an icon (a web app manifest, a Flatpak, a macOS `.icns`)
  gets a new output in the generator, never a separately drawn image.
- Text styles (Original, Enhanced, Iron Sights) follow the
  [font styles plan](scripts/port/font_styles_plan.md). Never bundle, commit or
  host the Enhanced pack's files; the game downloads them only after the
  player consents. Update its milestone status table before handing off.
- The immersive browser room follows its accepted
  [experience plan](scripts/port/web_room_plan.md) and WEB-007 through WEB-010 in
  the same progress file. Keep the game canvas/storage lifecycle intact; record
  model licenses and distinguish procedural stand-ins from approved final props.
- This is a C/C++ CMake game port. Bun runs development standards checks and the
  browser tooling subpackage under `web/`. Use `bun install --frozen-lockfile`
  inside `web/` for its tests/audit tooling; the repository root has no Bun package.
- `.githooks/pre-commit` runs `bun scripts/bright-builds-check.ts all`, the settings placement and reset checks, the `WHATS_NEW.md` check, then staged gallery verification. `.githooks/commit-msg` asks a commit that changes game files for its `WHATS_NEW.md` line or `Changelog: none`. Manual runs for installation, debugging or review are allowed; a commit hook rerun needs no separate confirmation.
- Source changes use the relevant `scripts/port/test_*.sh` checks. Wardrobe/render changes require the arm contracts and gallery workflow above. Documentation/rules-only changes need no game rebuild or render regeneration.
- A new `scripts/port/test_*.sh` that compiles code under `src/` or `port/` sources `harness_widths.sh` and runs at every width it offers, and every new harness is named in a workflow on a line without `--web` (or run by a harness that is); otherwise it goes on `HARNESS_WIDTH_EXEMPT` or `HARNESS_WORKFLOW_EXEMPT` in `scripts/port/test_harness_widths.sh` with its reason. `test_harness_widths.sh` fails, naming the harness, when neither holds, and when a list entry names no harness or gives no reason.
- Sound volume is not linear in loudness: the mixer squares each voice's volume (`src/libultrare/audio/env.c`), so two partial voices do not add up to one full voice. Verify audible changes by recording them, not by arithmetic: `GE_AUDIO_CAPTURE=<path.wav>` records the mixed output, and `scripts/port/audit_hit_sound.ps1` is a worked capture-and-measure audit.
- Performance work is measured, not estimated: `python scripts/port/bench/bench.py run` times fixed work across builds, including stock 1.0.2b from `scripts/port/bench/stock.py`. Build the commit from before a change with `stock.py --ref <commit> --name before`, measure before and after together in one session with a visible window on a quiet machine, and treat a difference inside the runs' own range as noise. See [the benchmark guide](scripts/port/benchmarks.md).
- Existing long files have a documented adoption baseline in `.bright-builds-rules-checks.tsv`; new source files remain checked. See `standards-overrides.md` before changing an exempt file.
- When a PR is needed, use the managed PR template together with [the preserved project checklist](scripts/port/project_pr_checklist.md), `CONTRIBUTING.md` and the fork inventory requirement.
- Standards maintenance and Windows setup: [Bright Builds workflow](scripts/port/bright_builds_rules.md). Managed file updates are reviewed manually and update `FORK_CHANGES.md`; unattended updates are disabled.

<!-- bright-builds-rules-managed:begin -->

# Bright Builds Rules

`AGENTS.md` is the entrypoint for repo-local instructions, not the complete Bright Builds Rules specification.

This managed block is owned upstream by `bright-builds-rules`. If this block needs a fix, open an upstream PR or issue instead of editing the managed text in a downstream repo. Keep downstream-specific instructions outside this managed block.

Before plan, review, implementation, or audit work:

1. Read the repo-local instructions in `AGENTS.md`, including any `## Repo-Local Guidance` section and any instructions outside this managed block.
1. Read `AGENTS.bright-builds.md`.
1. Read `standards-overrides.md` when present.
1. Read the local managed standards pages under `standards/` relevant to the task.
1. If you have not done that yet, stop and load those sources before continuing.

Use this routing map when deciding what to load next:

- For repo-specific commands, prerequisites, generated-file ownership, CI-only suites, or recurring workflow facts, use the local `AGENTS.md`, especially `## Repo-Local Guidance`.
- For the Bright Builds default workflow and high-signal cross-cutting rules used in most tasks, use `AGENTS.bright-builds.md`.
- For deliberate repo-specific exceptions to the Bright Builds defaults, use `standards-overrides.md`.
- To choose the right managed standards page, start with the local Bright Builds entrypoint `standards/index.md`.
- For business-logic structure, domain modeling, and functional-core versus imperative-shell decisions, use the managed standards page `standards/core/architecture.md`.
- For control flow, naming, function/file size, and readability rules, use the managed standards page `standards/core/code-shape.md`.
- For frontend visual defaults, theme defaults, and dark-mode decisions, use the managed standards page `standards/core/frontend-ui.md`.
- For sync, bootstrap, and pre-commit verification rules, use the managed standards page `standards/core/verification.md`.
- For the managed starter checks, run `bun scripts/bright-builds-check.ts all`; use its `--help` output for check-specific commands, exact-file exceptions, and trailing-slash `file-lengths` directory exceptions.
- For unit-test expectations, use the managed standards page `standards/core/testing.md`.
- For Rust or TypeScript/JavaScript-specific rules, use the matching managed standards page under `standards/languages/`.
- For TypeScript/JavaScript frontend framework and UI-library defaults, use `standards/languages/typescript-javascript.md`.
- Keep recurring repo-specific workflow facts, commands, and links in a `## Repo-Local Guidance` section elsewhere in this file.
- Record deliberate repo-specific exceptions and override decisions in `standards-overrides.md`.
- If instructions elsewhere in `AGENTS.md` conflict with `AGENTS.bright-builds.md`, follow the repo-local instructions and treat them as an explicit local exception.

<!-- bright-builds-rules-managed:end -->
