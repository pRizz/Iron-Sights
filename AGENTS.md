# Repository instructions

These instructions apply throughout this repository.

## Maintain the fork inventory

Whenever you add, modify, remove, or replace something in this repository,
update the fork inventory as part of the same change. This applies
to gameplay, rendering, settings, fixes, documentation, assets and asset
generation, tests, tooling, build configuration, and repository rules.

The inventory is [FORK_CHANGES.md](FORK_CHANGES.md), which holds the
comparison baseline and one line an entry, and [fork_changes](fork_changes/),
which holds each entry as its own file, `fork_changes/FORK-NNN.md` (owner
decision, 2026-12-05; it had been one 2.8 MB file). Open only the entries a
change touches. The list gives each number and title; to find an entry by a
setting or a file name, search `fork_changes/` for the files that match, not
for their lines.

- Read the relevant inventory entries before changing an existing feature.
- Update an existing entry's file when refining or fixing that feature. Add a
  new, stable `FORK-NNN` entry for a separate addition:
  `python scripts/port/fork_inventory.py new "Title"` takes the next unused
  number, starts the file and lists it. After changing an entry's title, its
  first line, run `fork_inventory.py index`.
- Never write an entry's text into `FORK_CHANGES.md`: the list under its
  Inventory heading is written by the tool. Links in an entry are relative
  to `fork_changes/` (`../scripts/port/x.py`, `FORK-044.md`).
- Wrap prose at about 78 characters (`fork_inventory.py wrap FILE` wraps a
  line over 100) and keep a file under 350,000 bytes, so that a search hit
  stays small and GitHub shows and searches the page; the check refuses a
  line over 400 characters and a table row over 2,000. An entry that
  outgrows a file keeps pages in `fork_changes/FORK-NNN/`, each linked from
  the entry, as FORK-089 does. `python scripts/port/fork_inventory.py` checks this, the
  list and every relative link; the pre-commit hook and CI run it.
- Two branches that each add an entry conflict in `FORK_CHANGES.md`'s list:
  run `fork_inventory.py index`, which rewrites the list, and stage the file.
  Two that took the same number conflict in its file: the later one takes
  the next number.
- A branch from before the split conflicts in `FORK_CHANGES.md` over the
  whole old text when it meets `main`. Do not settle that by hand: merge
  `origin/main` into the branch and run
  `python scripts/port/fork_inventory.py adopt HEAD` (`adopt MERGE_HEAD` when
  merging the branch into `main`; in a rebase, at each commit that stops,
  `adopt REBASE_HEAD REBASE_HEAD~1`). It writes the entries the branch added
  as files, merges a change the branch made inside an entry into that
  entry's file, and rewrites the list. Then run `whats_new.py tidy` and
  stage `FORK_CHANGES.md`, `fork_changes` and `WHATS_NEW.md`. It refuses,
  writing nothing, a number `main` has since taken and a change to FORK-089,
  which is on pages; it marks a conflict inside an entry for settling by
  hand.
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
  document their generator and regeneration instructions instead. There is no
  exception: the rendered review gallery that was once committed under
  `review/hand-gallery` is made locally now (owner decision, 2026-12-20).

Before handing off work or preparing a commit/PR, compare the changes with the
inventory and ensure every changed area is covered. Updating the inventory is
part of completing the requested work, not a separate optional follow-up.

## What's new

[WHATS_NEW.md](WHATS_NEW.md) is the dated list of what changed for players
(owner decision, 2026-12-05). The inventory above says what exists and why;
this file says what changed and when, a line each.

- A player-visible change gets one line in the same commit: a new,
  changed or removed setting, changed behaviour, pictures or sound, a fix for
  something a player could have met, a new download or platform. Add it with
  `python scripts/port/whats_new.py add "Added ... (FORK-NNN)"`, which puts it
  under today's date and makes each entry a link to its file
  (`([FORK-NNN](fork_changes/FORK-NNN.md))`). A line written by hand, or
  merged from a branch without its links, gets them from `whats_new.py tidy`.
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
  player, so reword a past line only to correct an error. The entries' links
  are not part of the wording: the game and the release notes read a line
  without them.
- CI quotes the lines added since the release before at the top of each
  release's notes (`whats_new.py since COMMIT URL`, each entry linked to
  its file at the release's commit), so a line is read by players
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
reference images stay local. Deliberate contract changes must
update the guide, regression checks and fork inventory together.

## Hand and arm picture review

A change to the code that draws the first-person hands, arms, wardrobe or
weapon icons, or any change meant to alter those pictures, is reviewed by
rendering the gallery before and after it on the machine in use (owner
decision, 2026-12-20). `python scripts/port/hand_gallery.py review` builds the
last commit in its own tree, renders 108 views and 38 icons from it and from
the working tree, and writes the cells that changed, each before and after,
to `build/hand-gallery/after/changes.html`. Look at every changed cell: one
the change was not meant to alter is a regression. Put the number of changed
cells, and which, in the change's `FORK_CHANGES.md` entry.
[The guide](scripts/port/hand_gallery.md) lists the files this covers and the
tool's other commands.

- The pictures stay local, in the ignored `build/hand-gallery`. Never commit
  them: they are rendered from the builder's ROM, and one machine's differ
  from another's in every cell (a Mac's and an NVIDIA laptop's by a step or
  two of 255), so `compare` refuses two galleries from different renderers.
- Nothing gates a commit on the gallery. The fingerprint, its strict and
  deferred tiers, `midas.galleryDefer`, the strict-tier branches and CI's
  `verify` were retired on 2026-12-20: of 290 commits that refreshed the
  gallery, 13 changed a picture, all on purpose, and no record shows it
  catching a regression (FORK-022). A change to `port/fast3d/` or another
  rendering file needs no gallery; its own checks and the render performance
  rules below still apply.
- The gallery shows three guns on a plain scene with the HUD off. It cannot
  show text, menus, HDR or a level's lighting; check those in the game.

## Render performance

A change that can alter what every frame costs gets a smoke benchmark and a
profile before it is committed (owner decision, 2026-12-20; the rule had
covered everything drawn or computed every frame). That is a change that adds
or alters a render pass or post-process, a shader, a mesh or texture built or
uploaded every frame, or code that every draw or every triangle goes through
(the triangle path, the draw and flush paths, renderer state handling). The
weapon glint looked free and cost more than half of a browser frame
(FORK-087); nobody could have known without measuring.

- A mark or HUD element drawn from a fixed number of triangles through an
  existing path (a reticle, an indicator, a panel, text) needs no benchmark.
  Its `FORK_CHANGES.md` entry gives how its triangles and draw calls changed
  and, when they rose, what that comes to at the inventory's per-triangle
  figure (FORK-111), with the setting that turns it off. When unsure which
  kind a change is, measure it.
- Build the commit from before the change (`stock.py --ref <commit> --name
  before`) and run `bench.py run --smoke --hidden` with both builds in one
  session, on a machine as quiet as the owner's use allows (a visible run
  only when the owner frees it, under "Local build artifacts").
  Take one profiled run of each (`--env GE_PROFILE=profile.txt --keep`) and
  read `bench_profile.py`'s differences table.
- The runs must draw the change. When no smoke route exercises it, measure
  with it on: an `--env` switch, a weapon (`GE_BENCH_WEAPON`), or two presets
  that differ only in its setting ([the guide](scripts/port/benchmarks.md#smoke-check-for-a-render-change)).
  When it cannot be put in a route at all, run no benchmark for it: the entry
  says it was not timed and why, and gives its triangle and draw-call change.
  A run that never draws the change is not its measurement; do not record one
  as if it were. Three ten-minute sessions for the red reticle, on routes
  that never draw it, showed only that the rest of the frame was untouched
  (FORK-010).
- Check the browser runner's Render ms as well only for a change the browser
  build compiles that adds or alters a shader, a render pass or GL state
  handling, where WebGL differs most from desktop GL. Other changes need no
  browser run.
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
  The one exception is the GPU pass timer (`GE_GPUPROF`, `bench.py --gpu`,
  FORK-130), which reads its timer queries each frame and so exists only in
  a measuring run; a new pass names its section there (`gl_gpuprof_mark`).
- A place where code is restructured for speed, in the original game's files
  as much as the fork's, carries `/* PERF(FORK-NNN): what changed, why, and
  the switch that restores the old path */` (owner decision, 2026-12-11), and
  its entry names the file. It keeps the old path behind a harness switch and
  a check mode that works both out and counts the differences, as
  `GE_GLSHADOW_CHECK` does, and its pictures are compared with the old path's
  ([the guide](scripts/port/benchmarks.md#comparing-pictures)). One that
  changes a picture at all goes to the owner with a side-by-side before it
  lands. `python scripts/port/perf_markers.py` checks the markers; the
  pre-commit hook and CI run it.
- Documentation, tooling and gameplay-only changes need none of this. The
  driver-query and `PERF` rules above hold for every change, benchmarked or
  not. See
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
In the Options folder (`port/src/menu_sheet.c`) Iron Sights is the fourth row of
the folder's own list (owner decision, 2026-12-23; it had been Gameplay's
fourth page), and on the watch (`port/src/port_watchpages.c`), whose face has
no free slot, it is Gameplay > Iron Sights. In both it opens the subsections
Aiming and Movement, Combat Feedback, Enemies, Challenges, HUD Additions, System and Graphics. Put a new fork
setting in the subsection that fits its topic in both menus, or add a
subsection when none fits. Fork-owned rows and actions (About / Build Info,
Suspend Points) belong there too.

- A fork change to an upstream setting leaves that setting where upstream put
  it; describe the fork behavior in its help text and the inventory.
- Achievements (FORK-136) is the one fork page outside Iron Sights (owner
  decision, 2026-12-23): the row after Iron Sights in the Options folder's
  own list, above the Get rows, and the last page of Gameplay on the watch.
  Its
  tables keep the `_is_` and `sIs` names the placement check goes by. A
  second such page needs the owner's say.
- Keep midas.ini key names and sections stable when moving rows, so existing
  configurations keep working.
- A key that is deliberately ini-only, or in only one menu, needs an entry with
  its reason in `scripts/port/settings_placement.py`.
- `python scripts/port/settings_placement.py` enforces this against
  `scripts/port/settings_upstream_keys.txt`, the option keys at the inherited
  baseline; the pre-commit hook runs it. Refresh that list only when
  `FORK_CHANGES.md` deliberately advances the baseline.
- Update help lines (`port/src/port_option_help.c`), `tools/midas_ini_help.txt`
  and any docs or audits that name the setting's menu path. Write a path from
  Iron Sights on (Iron Sights > System > Fog), which is true in both menus;
  name Options or the watch's Gameplay before it only where one menu is meant.
- Reset Settings (FORK-103) is the one fork row on upstream's pages (owner
  decision, 2026-11-29): every settings page in both menus ends with Reset
  This Page, and System > Reset Settings resets everything or one page. A
  setting added to a page goes in that page's list in
  `port/src/port_settings_reset.c`, and a new settings page gets a section
  there; `python scripts/port/settings_reset.py` (run by the pre-commit
  hook) fails until it does. A key that must never be reset (consent,
  hardware setup) goes in its `sResetNever` with the reason.
- Every setting this fork adds has a line in
  `scripts/port/ra_fairplay_reviewed.txt` saying whether it pauses
  achievements (FORK-136), and why. It pauses when it plays the game for the
  player or makes a mission easier than the original beyond what is already
  allowed; one that makes it harder never does (owner decision, 2026-12-23).
  Ask the owner when that does not settle it.
  `python scripts/port/ra_fairplay.py`, run by the pre-commit hook and CI,
  fails until the line is there.
- Every setting this fork adds has a line in
  `scripts/port/pool_stress_settings.txt` saying whether the
  [pool stress test](scripts/port/pool_stress.md) (FORK-146) plays with it,
  and why (owner decision, 2026-12-26). It does when the setting adds
  guards, effects, things the game's own code draws, sounds, or something
  kept in the game's memory; its heaviest value then goes in `STRESS` in
  `scripts/port/pool_stress.py`, and the stress test is run on the machine
  with the ROM before the push (`python scripts/port/pool_stress.py`, ten
  minutes, or the levels it affects). Look at a run's picture
  (`--keep --env GE_SHOT=1500`) to see that the setting is really drawn.
  `python scripts/port/pool_stress_settings.py`, run by the pre-commit hook
  and CI, fails until the line is there.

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
executables), hand-gallery folders (`build/hand-gallery`),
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
executable copies after they exit. This also applies to a gallery run;
pass its isolated executable rather than rebuilding an active player binary.

Keep the game's windows out of the owner's way (owner decision, 2026-12-11).
The owner often uses the machine while a session's audits, captures and
benchmarks run, and a window that opens over their work interrupts them.
Start the game hidden wherever the tool allows: `bench.py run --hidden`,
`audit_buffers.py` and `late_load_audit.py` without `--visible`, the hand
gallery and Pose Lab captures (hidden already; the gallery's on Windows and
a Mac, not yet on Linux), and `GE_WINDOW_HIDDEN=1` for
a run started by hand (the game makes its window and never shows it; on
Windows it still draws and its `GE_SHOT` pictures are whole). A new harness that starts the
game hides its window by default and offers a visible mode, as
`late_load_audit.py` does (`--visible`). Run visible only when the owner
has said the machine is free, or a check needs the window seen.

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
  review, a CI wait), tell the owner roughly how long it should take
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
- CI on `main` (FORK-139): a push starts a release run of about 20 minutes,
  16 of them the macOS job, and a browser run of about 9. A newer push
  cancels the older run's builds and tests, so the older run ends
  "cancelled" and publishes nothing: watch the newest run, and report a
  commit's CI from the run that contains it. A publish or a Pages deploy
  that has begun is never cancelled. When no runner takes a job (the macOS
  arm64 job above all; GitHub gives up after 15 minutes),
  `retry-unclaimed-jobs.yml` runs it again, up to three times. Re-run by
  hand only after that, and only on the newest run: a re-run of an older
  run cancels the newer run's jobs.
- The `download-stats` branch (FORK-145) belongs to the nightly
  `download-stats.yml` job, which writes each release file's download
  count and the README's chart there. Never edit, rebase, merge or delete
  it by hand, and never treat it as a stale branch: its history is the
  only record of each night's count. Change the chart or the counting in
  `scripts/port/download_stats.py` and `download_stats_chart.py` on
  `main`; the next run redraws from the stored figures.
- Web target work follows the accepted [plan](scripts/port/web_target_plan.md) and
  [milestone progress](scripts/port/web_target_progress.md). Read both before
  resuming; update only the relevant stable milestone block with changes,
  verification evidence, blockers and the next action before handing off.
- The browser build reaches every pause of the game by direct calls
  (FORK-130): its link instruments for a pause only the functions that get
  to one without a call through a pointer, which keeps the renderer's inner
  loops uninstrumented. A new wait in code the browser build compiles
  (`emscripten_sleep`, an `EM_ASYNC_JS` function, anything that pumps
  events) must not sit under a callback, a function table or a `gfx_wapi`
  or `gfx_rapi` entry; make the call direct, as `gfx_run`'s call of the swap
  is. `scripts/port/web_asyncify.py`, run by every `web_build.py video`,
  fails on a function that is called through a pointer and can reach a
  pause until `scripts/port/web_asyncify_reviewed.txt` says where it can
  wait and why none of those pauses. Never review a real pause away.
  The shipped runtime is linked without Emscripten's assertions (owner
  decision, 2026-12-19), so an abort in it says little:
  `web_build.py video --assertions` is the build to reproduce one with.
- The native 64-bit port (and the macOS and Apple TV builds that depend on it)
  follows the accepted [64-bit plan](scripts/port/native_64bit_plan.md). Read it
  before resuming, keep the 32-bit and web builds working, do not reopen its
  recorded decisions, and update its milestone status table before handing off.
  The [64-bit Linux guide](scripts/port/linux_64bit.md) has the x86_64 images,
  the development and release builds, the package check and the known limits.
- The native macOS build (Apple Silicon, MAC-001 to MAC-006) follows the
  accepted [macOS plan](scripts/port/macos_plan.md). Read it before resuming,
  do not reopen its recorded decisions or the 64-bit plan's, and update its
  milestone status table before handing off.
- The Apple TV build (TV-001 to TV-005) follows the accepted
  [Apple TV plan](scripts/port/apple_tv_plan.md). Read it before resuming,
  do not reopen its recorded decisions or the 64-bit and macOS plans', never
  let a ROM reach anything but the builder's own install, and update its
  milestone status table before handing off.
- The Android build (AND-001 to AND-006, FORK-151) follows the accepted
  [Android plan](scripts/port/android_plan.md). Read it before resuming, do
  not reopen its recorded decisions or the 64-bit plan's, never let a ROM or
  the release signing key reach Git, a log, a CI artifact or an APK, never
  install the Android SDK or accept its licence for the owner, and update
  its milestone status table before handing off. Android defines
  `__linux__`: read every Linux branch a change touches for whether it
  means Android too.
- The native Windows x64 build (WIN64-001 to WIN64-004) follows the accepted
  [Windows x64 plan](scripts/port/windows_x64_plan.md). Read it before
  resuming, do not reopen its recorded decisions or the 64-bit plan's, keep
  the 32-bit Windows exe in `build_win` and the 64-bit one in `build_win64`,
  and update its milestone status table before handing off.
- The detailed rules for those three builds are in
  [the 64-bit rules](scripts/port/native_64bit_rules.md), moved out of this
  file word for word on 2026-12-05 so that a session on other work does not
  carry them (FORK-012). They bind as this file does. Read the section named
  here before the work beside it. A new rule of this kind goes there, with a
  line here only when a session on other work must know it.
  - A build, check or run on a Mac, a macOS tree, or code under `__APPLE__`:
    [macOS trees and checks](scripts/port/native_64bit_rules.md#macos-trees-and-checks)
    and [The macOS window](scripts/port/native_64bit_rules.md#the-macos-window).
  - A `build_win64` or MinGW x64 tree, or a game or harness run from
    Windows' Python:
    [Windows x64 trees and runs](scripts/port/native_64bit_rules.md#windows-x64-trees-and-runs).
  - `port/src/romconv_*.c`, a ROM file layout, the oracle build, the load
    census, the mission smoke, `lp64_boot.py` or a `ge: lp64:` log line:
    [ROM data converters](scripts/port/native_64bit_rules.md#rom-data-converters)
    and [Asset classes and named stops](scripts/port/native_64bit_rules.md#asset-classes-and-named-stops).
  - `lp64_play.py`, its cases, a pool's size or budget, or a 64-bit run with
    video or sound:
    [The play harness](scripts/port/native_64bit_rules.md#the-play-harness)
    and [The play harness with video and sound](scripts/port/native_64bit_rules.md#the-play-harness-with-video-and-sound).
  - A `GE_COMPARE` build, `lp64_equiv.py`, its expected differences, the
    picture digest or the sound lock:
    [Comparison builds](scripts/port/native_64bit_rules.md#comparison-builds)
    and [The equivalence runner](scripts/port/native_64bit_rules.md#the-equivalence-runner).
  - A sanitizer build, or the size of a record, a pool or a display list:
    [Storage sizes and sanitizer builds](scripts/port/native_64bit_rules.md#storage-sizes-and-sanitizer-builds).
  - A read of a record through another type, or a type a 64-bit build
    reaches only through pointers:
    [Reviewed overlays and pointer-only types](scripts/port/native_64bit_rules.md#reviewed-overlays-and-pointer-only-types).
  - A file that does not compile at 64 bits, a new warning there, an
    allowlist, or a link-time type mismatch:
    [The 64-bit diagnostics gate](scripts/port/native_64bit_rules.md#the-64-bit-diagnostics-gate).
- Whatever a change is for, its C, C++ and build edits keep the 64-bit
  builds working:
  - Size storage for a record or a display list by `sizeof` of what it
    holds, never by a literal byte count or by filler members. Records and
    commands that hold pointers grow at 64 bits.
  - Do not mix pointers with 32-bit integers, and give a function that takes
    or returns a pointer its prototype: at `GE_POINTER_BITS=64` these fail
    the build or CI's gate. A new warning class there is fixed, or named
    with a `-Wno-` flag and its count; never `-w`.
  - A new read of a record through another type gets its reviewed line in
    `scripts/port/lp64_overlays_reviewed.txt`. Allowlists are lowered as
    places are fixed and never raised without a reason.
  - Call a ROM converter from shared code only inside `#if IS_64_BIT` or
    `#ifdef GE_LP64_ORACLE`, leaving the existing code unedited in the other
    branch.
  - Nothing in a comparison build's pictures may follow the host's clock or
    the build tree: give such a thing a fixed form under `#ifdef GE_COMPARE`.
  - A harness takes compiler- and linker-specific flags from the helpers in
    `scripts/port/harness_widths.sh`, never a GNU flag by name.
  - Never add `-flto` to a tree or to the default flags.
  - Before pushing, run `lp64_diagnostics.py gate`, `narrowing --check` and
    `unprototyped --check` over `build/lp64/gate` and `build/lp64/gate-video`
    in the x86_64 or aarch64 container (GCC 13), and `lp64_casts.py check`
    and `lp64_overlays.py check --no-defects`;
    [The 64-bit diagnostics gate](scripts/port/native_64bit_rules.md#the-64-bit-diagnostics-gate)
    has the lines.
- Upstream's 1.1.0 release is merged (FORK-150; its
  [plan](scripts/port/upstream_1_1_0_merge_plan.md) is FORK-148). Do not
  reopen that plan's recorded decisions. Two of upstream's designs stay in the
  tree switched off: its Vulkan renderer (`GE_GPU`), which is a plan of its
  own if the owner wants it, and its 64-bit layer, whose place the fork's
  takes. Where both sides have a feature, FORK-150 says which one answers.
  Later upstream work is merged on a branch, one upstream commit at a time,
  and never copied piecemeal into `main`.
- The in-game updater (UPD-001 to UPD-004, and UPD-005 to UPD-008 for
  macOS) follows the accepted
  [in-game update plan](scripts/port/self_update_plan.md). Read it before
  resuming, do not reopen its recorded decisions, never let it update a local,
  dirty or comparison build, and update its milestone status table before
  handing off.
- RetroAchievements support (RA-000 to RA-005, with RA-X64, RA-MAC and RA-TV
  before RA-005; FORK-136) follows the accepted
  [RetroAchievements plan](scripts/port/retro_achievements_plan.md). Read it
  before resuming and do not reopen its recorded decisions; the browser
  build has no achievements for now (owner decision, 2026-12-23). Casual
  mode only:
  never enable hardcore or offer it. Never type, store or log a player's
  password, and never write the login token to a log, a crash report or
  `midas.ini`. Never copy RetroAchievements' trigger logic or code-note text
  into the repository, a test or a committed report; a read of an address the
  memory map does not cover fails and is never answered with zeros or a
  made-up value. There are two exceptions (owner decisions, 2026-12-21),
  both in `port/src/port_ra_memmap_us.c`. One is a row of the console's level
  memory, a record that only one level has or the player's record where
  another level puts it: its members read 0 while that level is not loaded
  (`RA_OTHER_LEVEL`). The other is one byte of the console's main thread
  stack, which holds what a texture decode left and no state of the game:
  it reads 0 until a level has been loaded and 1 after (`raMainStackByte`).
  A third needs the owner's say. Never
  start the client in a harness run or a comparison build; the one exception
  is a study build's report run (`scripts/port/ra_coverage.py`), which logs
  in with the owner's stored login and so is run only by the owner or with
  the owner's say. The Windows, Linux and macOS releases have the client
  since RA-005 (2026-12-26): each release tree's configure line carries
  `-DGE_RETROACHIEVEMENTS=ON`, and never `GE_RA_TEST` or `GE_RA_STUDY`,
  which the packagers refuse. A new release tree gets the switch only with
  the owner's say, and a package that has it carries `rcheevos-LICENSE.txt`.
  Update its milestone status table before handing off.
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
- `.githooks/pre-commit` runs `bun scripts/bright-builds-check.ts all`, the settings placement and reset checks, the achievements fair-play check (`scripts/port/ra_fairplay.py`), the pool stress settings check (`scripts/port/pool_stress_settings.py`), the `WHATS_NEW.md` check, the fork inventory check (`scripts/port/fork_inventory.py`) and the PERF marker check (`scripts/port/perf_markers.py`). `.githooks/commit-msg` asks a commit that changes game files for its `WHATS_NEW.md` line or `Changelog: none`. Manual runs for installation, debugging or review are allowed; a commit hook rerun needs no separate confirmation.
- Source changes use the relevant `scripts/port/test_*.sh` checks. Hand, arm, wardrobe and weapon icon changes require the arm contracts and the picture review above. Documentation/rules-only changes need no game rebuild or render.
- A new `scripts/port/test_*.sh` that compiles code under `src/` or `port/` sources `harness_widths.sh` and runs at every width it offers, and every new harness is named in a workflow on a line without `--web` (or run by a harness that is); otherwise it goes on `HARNESS_WIDTH_EXEMPT` or `HARNESS_WORKFLOW_EXEMPT` in `scripts/port/test_harness_widths.sh` with its reason. `test_harness_widths.sh` fails, naming the harness, when neither holds, and when a list entry names no harness or gives no reason.
- Sound volume is not linear in loudness: the mixer squares each voice's volume (`src/libultrare/audio/env.c`), so two partial voices do not add up to one full voice. Verify audible changes by recording them, not by arithmetic: `GE_AUDIO_CAPTURE=<path.wav>` records the mixed output, and `scripts/port/audit_hit_sound.ps1` is a worked capture-and-measure audit.
- Performance work is measured, not estimated: `python scripts/port/bench/bench.py run` times fixed work across builds, including stock 1.0.2b from `scripts/port/bench/stock.py`. Build the commit from before a change with `stock.py --ref <commit> --name before`, measure before and after together in one session, hidden (`--hidden`) unless the owner has freed the machine for a visible run, and treat a difference inside the runs' own range as noise. Say in the entry whether the figures are hidden or visible runs: only figures of the same kind compare. See [the benchmark guide](scripts/port/benchmarks.md).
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
