# FORK-123 — Apple TV build

**Status:** The plan was accepted by the owner on 2026-12-07, all seven
decisions as recommended. TV-001 is done (2026-12-08): Task 1 (the toolchain
file), Task 2 (the simulator helper), Task 3 (the harnesses), Task 4 (the
missions and play sets), Task 5 (the sanitizers), Task 6 (the comparison),
Task 7 (CI's tvOS build step) and Task 8 (the close) are done, so the
headless game builds for the tvOS simulator and the Apple TV from `main`,
and in the simulator, through `scripts/port/tvos_sim.py`, it passes the
20-mission smoke and the 117 play cases, its sanitizer build the smoke with
no report, and its simulation matches the aarch64 Linux build's; CI builds
both tvOS trees on every push. Players get nothing. TV-002, the app in the
simulator, has its detailed plan, [apple_tv_tv_002.md](../scripts/port/apple_tv_tv_002.md),
accepted by the owner on 2026-12-08 with its three decisions as
recommended. Its Tasks 1 (SDL2 for tvOS with the scene patch), 2 (the
video tree links for tvOS), 3 (the game starts as a tvOS app) and 4 (ES
3.0, and the screen is SDL's framebuffer) are done, so the game draws its
title, menus and missions in the simulator, and 5 (the tools run the app
in the simulator) is done, and 6 (the comparison): its simulation,
picture digests and sound match aarch64 Linux's, its hands match the
gallery and its sanitizer build runs clean, but in the simulator large
polygons near the camera draw wrong, recorded unexplained for TV-004 by
the owner's choice (2026-12-08). Task 7 (the app, its icons and a run by
hand) is done: `tvos_build.py app` and `run` make the app and run it in the
simulator. Task 8 (CI builds the tvOS video trees, on the strict
branch) is done. Task 9's steps 1 and 2 are done (2026-12-09): the full
task check passed at the branch's tip, and the laptop regenerated the
gallery (no image changed) and landed `tvos/strict` on `main` the same
day, and its step 3, the Mac's check on `main`, passed: **TV-002 is done
(2026-12-09).** The game with its picture and sound builds for tvOS from
`main`, runs as an app in the simulator, and matches aarch64 Linux's
simulation, picture digests and sound there; the picture fault near the
camera is left to TV-004. TV-003 (player data, input and what tvOS lacks)
is next: its detailed plan,
[apple_tv_tv_003.md](../scripts/port/apple_tv_tv_003.md), drafted on
2026-12-09 at `main` a33c07e, was accepted by the owner the same day
with its four decisions as recommended. Its Task 1 (the root on tvOS) is
done, Task 2 (the ROM in the app), Task 3 (the store), Task 4 (the
storage check), Task 5 (the remote), Task 6 (Menu and the
background; Menu reaching the Home screen is not yet seen), Task 7 (the
rows and boxes tvOS cannot honour), Task 8 (every screen with the
remote and with a controller) and Task 9 (icons, downloads and the
strict-tier prompts; its download walk in the simulator ran with the
owner's permission on 2026-12-09: the Enhanced pack, 186 files, and the
150 MB HD pack downloaded with the remote's Select into the caches root,
switched the text style and Texture Pack, were kept by a relaunch, and
the HD index (1039 textures) and the stage prefetches read from the pack
with no late load; a mission drawn with the pack was not seen, since with
no icon cache the in-process icon stage turns a `GE_STAGE` run into the
title). Task 10's first two steps are done, and the laptop
regenerated the gallery (no image changed) and landed `tvos/strict` on
`main` (2026-12-09); its step 3, the Mac's check on `main`, passed the
same day, so TV-003 is done. TV-004, on the owner's Apple TV
([apple_tv_tv_004.md](../scripts/port/apple_tv_tv_004.md)), is done
(2026-12-11): the laptop landed `tvos/strict` on `main` and the Mac's
task check on `main` passed. TV-005, the builder's guide and CI, has its
plan, [apple_tv_tv_005.md](../scripts/port/apple_tv_tv_005.md), drafted
on 2026-12-11; its three decisions were accepted as recommended the same
day, and it is done: the builder's guide,
[tvos.md](../scripts/port/tvos.md), and CI's simulator app and ROM scan of
every player package, on `main` with CI green at d5ac18c4. The Apple TV
plan is done; players still get no Apple TV download, by its decision 1.

**Inherited behaviour:** Upstream Project Midas has no Apple TV build. The
64-bit plan (FORK-089) named "the owner's Apple TV and self-building
developers" as its first target, with no App Store distribution
(2026-11-15), and the macOS plan (FORK-093) ended with
[the Apple TV hand-over](../scripts/port/apple_tv_handover.md).

**Now:** [The Apple TV plan](../scripts/port/apple_tv_plan.md) follows the
macOS plan's form: why, goals, non-goals, anti-goals, constraints, what
was measured, approaches, design, verification, five milestones (TV-001
headless on the tvOS simulator, TV-002 the app in the simulator, TV-003
player data, input and what tvOS lacks, TV-004 on the owner's Apple TV,
TV-005 the builder's guide and CI), seven decisions for the owner, what
is left to the builder, what is needed from the owner, and a status
table. Its recommendations: self-build only, as decided; OpenGL ES 3 as
the browser build uses it, with ANGLE as the fallback; SDL2 2.32.10 with
a pinned patch for UIKit's scene life cycle; the builder's ROM copied
into the app on their Mac and nowhere else; saves and settings in the
system's preferences, which survive a cache purge; crash reporting off on
tvOS; tvOS 17 as the oldest.

*What was measured (2026-12-07, `main` e81d798, the owner's Mac, Xcode
27.2 with the tvOS 27.2 SDK, simulator SDK and runtime; scratch folders
outside the repository; no Apple TV).* The SDK still ships OpenGL ES 2
and 3, deprecated since tvOS 12, and marks `fork`, `vfork`, the `exec`
family and `posix_spawn` unavailable; it has no AppKit and no libcurl.
SDL2 2.32.10 from the pinned archive builds static for the tvOS device
and simulator (266 steps, about 15 s each) with UIKit video, OpenGL ES,
Metal, MFi and HIDAPI joysticks and Core Audio. Compiled for tvOS with
`-fsyntax-only`, the macOS headless and video trees' commands fail in
seven files for three causes: `fork` and `exec` in `weapon_worker.cpp`,
`posix_dialog.cpp` and `save_transfer.cpp`; SDL's Cocoa window handle in
`save_transfer.cpp`, `gfx_sdl2.cpp`, `input_pc.c` and `video.c`; Core
Graphics cursor calls in `port_macos.c`; the renderer compiles. A probe
built with SDL2 for the Apple TV 4K (4th generation) simulator stopped at
launch in UIKit's check for scene life cycle adoption, which the 27 SDK
enforces and SDL2 2.32.10 lacks; an `Info.plist` scene manifest alone
did not pass it. A scratch copy of SDL2 that attaches its window to the
connected window scene, with a scene delegate in the probe, drew an
OpenGL ES 3.0 context (`OpenGL ES 3.0 APPLE-24.0.2`, the simulator's
"Apple Software Renderer", GLSL ES 3.00) at 3840 x 2160, with the
`uikit` video and `coreaudio` audio drivers. SDL's preference path there
was under `Library/Caches`. The simulator was shut down and the probe
uninstalled afterwards; the probe's three crash reports are in
`~/Library/Logs/DiagnosticReports`.

*Accepted (2026-12-07).* The owner accepted all seven recommendations
and named the device: an Apple TV 4K, model A2843 (third generation,
128 GB), on tvOS 27.2.1, with PS5 DualSense controllers to pair. The
plan's status, decisions, input, verification and owner sections say
so, and `AGENTS.md` gained a bullet pointing at the plan, in place of
the macOS bullet's "gets its own plan after it".

*TV-001 planned (2026-12-07, `main` e1881f6).*
[TV-001's plan](../scripts/port/apple_tv_tv_001.md) has eight tasks: a
tvOS toolchain file (`cmake/tvos.cmake`, tvOS 17, no bundle), a
simulator helper (`scripts/port/tvos_sim.py`), the five places the
harnesses start the game, the missions and play sets, the sanitizers,
the simulation comparison with aarch64 Linux, a CI link step and the
close; three decisions for the owner (an environment variable for the
harnesses, keeping `-undefined dynamic_lookup`, the CI step now), all
three accepted as recommended on 2026-12-07. Its
measurements, on scratch trees from the unedited checkout: every one of
the 395 headless C files compiles for tvOS, so the parent plan's three
headless failures were its syntax-only run's artefact, and the Core
Graphics cursor calls are video-only (moved to TV-002); the configure
stops only at `CMakeLists.txt:69`, the Apple Silicon check, because a
cross build leaves `CMAKE_SYSTEM_PROCESSOR` empty; with it set the
simulator and device trees link (`OK: 705 weak references, 0 strong`,
`platform TVOSSIMULATOR` and `TVOS`, `minos 17.0`), adding only the
linker's `-undefined dynamic_lookup is deprecated` warning to macOS's.
Through `xcrun simctl spawn` the 600-frame boot exits 0 with every arena
above 4 GB, Dam runs 1,800 frames in 30 s, four Dam runs at once pass
in one simulator, and the game's root and save are beside the
executable. `simctl spawn` starts the child in the device's data folder,
passes only `SIMCTL_CHILD_` variables, passes an exit status through,
turns a signal into 128 + n with a line of its own, and ends the child
when it is terminated (Task 2 found that a SIGKILL does not always end
it: see below). The `GE_COMPARE` and `GE_SANITIZE` trees build and
boot 600 frames (the latter with the tvOS simulator's ASan runtime and
no report). The simulator was shut down afterwards.

*TV-001 Task 1 (2026-12-07): the toolchain file.*
[`cmake/tvos.cmake`](../cmake/tvos.cmake) is the one way into tvOS. It
sets the system (`tvOS`), the processor and architecture (`arm64`, so
`CMakeLists.txt`'s Apple Silicon check passes unchanged), the oldest tvOS
(`GE_TVOS_DEPLOYMENT_TARGET 17.0`, the plan's decision 7, set there
alone), the SDK from `GE_TVOS_SDK` (`appletvsimulator` by default or
`appletvos`; anything else stops the configure), and no app bundle, so
the headless game is a bare `IronSights` as on macOS. `CMakeLists.txt`
gains a refusal of `GE_VIDEO=ON` on tvOS, which names TV-002, and two
comments: the macOS target block leaves the toolchain build alone, and
tvOS takes the Apple checks, `-Werror=unguarded-availability` included,
against tvOS 17. No source file changed.
[`test_tvos_cmake.py`](../scripts/port/test_tvos_cmake.py) configures
five cases without building and reads `build.ninja`: the simulator and
the device at 17.0 with no bundle, another SDK name refused, the video
build refused, and a configure without the toolchain file still macOS
11.0; it skips off macOS, and CI runs it from Task 7. Before the
toolchain file the four tvOS cases failed and the macOS case passed;
after it all five pass. The task check: `build/tvos/headless` (simulator)
and `build/tvos/device` build with exit 0, each `OK: 705 weak references,
0 strong`, `platform TVOSSIMULATOR` and `TVOS` with `minos 17.0`; their
warnings are macOS's (`null-character` at
`port_mission_record_card.c:344` and the `__DATA,__common` alignment)
plus the linker's `-undefined dynamic_lookup is deprecated on tvOS`
(`-simulator`), kept by TV-001's decision 2. The 64-bit gate over the
tvOS tree: `395 files compiled, 0 failed`; narrowing `OK: 33 narrowings
in 19 files, all allowed`. `build/mac/headless` rebuilt, `OK: ran 600
frames`, and `test_macos_build.py` passed. The Linux gate in the aarch64 container:
`build/lp64/gate` 392 and `gate-video` 435 files compiled, 0 failed;
narrowing `OK: 0`, unprototyped `OK: 3 unprototyped calls in 3 files, all
allowed`. `compare_win32.py commits HEAD WORKTREE`: `identical in loaded
code and data`.

*TV-001 Task 2 (2026-12-08): the simulator helper.*
[`scripts/port/tvos_sim.py`](../scripts/port/tvos_sim.py) `run [--device
NAME_OR_UDID] -- COMMAND` picks the newest tvOS runtime's newest Apple TV
4K at its own resolution (or the device named), boots it only if it is
shut down and waits for `simctl bootstatus -b` (180 s at most), runs
COMMAND with `IRONSIGHTS_TVOS_SIMULATOR` set to its UDID (TV-001's
decision 1), and shuts it down afterwards only if it booted it, after a
failure or Ctrl-C too; the status is COMMAND's (127 when it cannot
start, 2 for a simulator error). For the harnesses (Task 3) it has four
functions that do nothing while the variable is unset: `launch(child)`
gives `xcrun simctl spawn UDID <absolute path>` and refuses an executable
whose `vtool -show-build` platform is not `TVOSSIMULATOR`;
`environment(env, cwd)` gives the host's variables, without stale
`SIMCTL_CHILD_` ones, plus `SIMCTL_CHILD_<NAME>` for each variable the
harness set or changed, a value naming a file relative to the child's
folder made absolute; `status(code, text)` turns 128 + n into -n when
simctl's `Child process terminated with signal n` line names that n; and
`end(child)` kills any process running exactly the child's resolved path
(from `ps`) and waits until none is left, 10 s at most. `end` comes from
a correction to the measurement: terminating `simctl spawn` ends the
child, but a SIGKILL of it, which Python's timeout and the play
harness's watchdog send, left the child running, adopted by the
simulator's `launchd_sim`, in 4 of 10 kills at delays from 0.5 to 8 s
(at 1, 4, 6 and 1 s), and for 40 s when watched;
TV-001's plan records the correction, and Task 3's harnesses call `end`
after each run. [`test_tvos_sim.py`](../scripts/port/test_tvos_sim.py)
has 25 cases with `simctl`, `vtool` and `ps` faked (device choice, the
three functions, `end`, and the state rule: a shut-down simulator is
booted, waited for and shut down after, also when the command fails or
Ctrl-C arrives; a running one is left running) and 5 live cases with a
probe built for the simulator: exit 5 gives 5, SIGSEGV gives -11, six
runs killed by a 2 s timeout leave no process once ended, a relative
path reaches the child absolute, and a macOS build is refused. Before
the helper the tests failed to load; after it all 30 pass in 18 s on the
Mac with the simulator shut down before and after and no probe process
left, and in the aarch64 container 25 pass and the 5 live ones skip.
With `end` replaced by a no-op the live timeout case failed in both of
two runs. CI's tests job runs it. The task check (steps 1, 2 and 4; step
3 waits for Task 3): both tvOS trees `OK: 705 weak references, 0
strong`; `build/mac/headless` `OK: ran 600 frames`;
`test_macos_build.py` and `test_tvos_cmake.py` pass; the Linux gate in
the aarch64 container: `build/lp64/gate` 392 and `gate-video` 435 files
compiled, 0 failed, narrowing `OK: 0`, unprototyped `OK: 3 unprototyped
calls in 3 files, all allowed`; `compare_win32.py commits HEAD WORKTREE`:
`identical in loaded code and data`.

*TV-001 Task 3 (2026-12-08): the harnesses start the game through the
helper.* The five places that start the game, `lp64_boot.py`'s
`run_one`, `audit_buffers.py`'s mission smoke, `lp64_equiv.py`'s build
check and `lp64_play_run.py`'s `run_case` and `recording_tick` (which
`lp64_play.py` and `lp64_equiv.py` run), go through
`scripts/port/tvos_sim.py`: four call `tvos_sim.run_child` (new), which
is `subprocess.run` of `launch(child)` with `environment(env, cwd)` and
`end(child)` after it, a timeout's included; `recording_tick` reads the
child's output as it comes, so it calls `launch` and `environment` for
its `Popen` and `end` after its kill. Each status that is judged passes
through `tvos_sim.status` with the run's log. With
`IRONSIGHTS_TVOS_SIMULATOR` unset every function returns what it was
given, so the argv, environment and status are as before; every
existing harness test passes unchanged. With it set, the copy in the
run's temporary folder runs in the simulator, so its root, saves and
shots stay in that folder; `lp64_boot.py`'s verdict names the simulator
(`OK: ran 600 frames (..., tvOS simulator <udid>)`) and
`audit_buffers.py`, `lp64_play.py` and `lp64_equiv.py` print `Running
each child in the tvOS simulator <udid>` first (`tvos_sim.where` and
`announce`, new). An executable not built for the simulator stops the
harness with `SimulatorError` ("is built for MACOS, not the tvOS
simulator") and a Python traceback. The tests use
[`tvos_sim_testkit.py`](../scripts/port/tvos_sim_testkit.py) (new), a
stand-in simulator: a fake `xcrun` first on `PATH` that, as `simctl
spawn` does, runs the child in a folder of its own with only the
`SIMCTL_CHILD_` variables, turns a signal into 128 + n with simctl's
line, and records each spawn. `test_lp64_boot.py` gains three cases (the
copy spawned with `GE_ROM` and `GE_FRAMES`, the report naming the
simulator, a SIGSEGV read as `killed by signal 11`),
`test_audit_buffers.py` one (two missions, each its own linked copy, with
`GE_STAGE` and `GE_ROM`), `test_lp64_equiv.py` two (the build check and
the case, and a route of steps' recording run and its case), and
`test_tvos_sim.py` two (`run_child` ends a timed-out child and passes
the timeout on; `where`). Before the call sites changed, the five
spawn and report cases failed (the crash case passes on the host as
well); after, `test_lp64_boot`, `test_audit_buffers`, `test_lp64_equiv`,
`test_tvos_sim`, the seven `test_lp64_play*`, `test_lp64_budgets`,
`test_run_copies`, the three other `test_lp64_equiv_*` and
`test_lp64_oracle` pass on the Mac, and nine of them in the aarch64
container. The task check: steps 1, 2 and 4 as for Task 2 (`OK: 705 weak
references, 0 strong` twice, `OK: ran 600 frames` for
`build/mac/headless`, `test_macos_build.py` and `test_tvos_cmake.py`
pass); step 3, `tvos_sim.py run -- lp64_boot.py --expect-run --frames
600 build/tvos/headless/IronSights`, printed `OK: ran 600 frames
(build/tvos/headless/IronSights, tvOS simulator 89A12043-...)` in 18 s,
with the simulator shut down before and after and no copy left running;
step 5 as for Task 2 (`0 failed` for both Linux trees, narrowing `OK: 0`,
unprototyped `OK: 3`, `identical in loaded code and data`).

*TV-001 Task 4 (2026-12-08, `main` f03d787): the missions and the play
sets in the simulator.* With no change to any file, through
`tvos_sim.py run` on the Apple TV 4K (4th generation) simulator, tvOS
27.2: `audit_buffers.py --mission-smoke build/tvos/headless/IronSights
--frames 1800 --fixed-tick --jobs 4` gave 20 `PASS` in 2 min 41 s
(macOS: 151 s); `lp64_play.py run --set
demos,stages,stops,menus,tours,attract` gave `OK: 117 of 117 cases` in
15 min 53 s (macOS: about 16 minutes); `lp64_play.py peaks --budget
scripts/port/lp64_budgets.txt` over its output gave `OK: 290 pool and
stage pairs within budget`. The simulator was shut down before and after
each run, with no copy left running. With no failure there was nothing
to fix. The task check: steps 1 to 4 as for Task 3 (both tvOS trees `OK:
705 weak references, 0 strong`, `OK: ran 600 frames` in the simulator
and for `build/mac/headless`, `test_macos_build.py` passes); step 5 was
not run, since the task changed no file it compiles or compares (its
last run, for Task 3 at the same sources, passed). The runs' outputs, outside Git,
were deleted afterwards; the figures above are what they showed.

*TV-001 Task 5 (2026-12-08, `main` d65a68a): the sanitizers in the
simulator.* With no change to any file, `build/tvos/sanitize`
(`-DGE_SANITIZE=ON` with `cmake/tvos.cmake`, which implies headless)
built in 6 s: `OK: 705 weak references, 0 strong`, `platform
TVOSSIMULATOR`, `minos 17.0`, linking
`@rpath/libclang_rt.asan_tvossim_dynamic.dylib`; its warnings were
`null-character` and the `dynamic_lookup` deprecation, without macOS's
alignment warning. Every file compiles with `-fsanitize=address`,
`-fsanitize=undefined` and `-fno-sanitize-recover=all`, and with
MAC-001 Task 6's clang exclusions (`-fno-sanitize=array-bounds,
object-size,float-cast-overflow`, and `pointer-overflow` for
`src/game/model.c`), as on macOS. In the simulator, through
`tvos_sim.py run`: the 600-frame boot `OK: ran 600 frames` in 17 s, and
`audit_buffers.py --mission-smoke --frames 1800 --fixed-tick --jobs 4`
20 `PASS` in 2 min 36 s, no log holding `runtime error`,
`AddressSanitizer`, `ERROR:` or `SUMMARY:`: the reports the macOS
sanitizer smoke gives, which are none. That the sanitizers were armed:
the same executable run in the simulator with `ASAN_OPTIONS=help=1`
printed `Available flags for AddressSanitizer:`. The task check: steps 1
to 4 as for Task 4; step 5 not run, for the same reason. The smoke's
output, outside Git, was deleted afterwards; the tree is kept.

*TV-001 Task 6 (2026-12-08, `main` 0ce1a05): the simulation matches the
aarch64 Linux build.* With no source change, `build/tvos/cmp`
(`-DGE_COMPARE=ON` with `cmake/tvos.cmake`, headless; `OK: 705 weak
references, 0 strong`, `platform TVOSSIMULATOR`, `minos 17.0`) ran
`lp64_equiv.py run --set demos,solo,mp,menus,reload --repeat 2` in the
simulator through `tvos_sim.py run`, and `build/lp64/cmp-a64` (GCC 13,
the aarch64 container on the same Mac, the same checkout) ran it there,
at the same time: each `OK: 38 of 38 cases ran` and `OK: 38 of 38 cases
agree with themselves`, in 3 min 40 s and 3 min 48 s (the latter with
its build). Both `equiv.json` files record commit 0ce1a05. `compare
--streams sim --expect scripts/port/lp64_equiv_expected.txt` on the two
folders: `OK: 38 cases, 38 streams, 38 identical, 0 as recorded`,
100,975 ticks in all, the count MAC-001 Task 9 compared for `a64:mac`.
`scripts/port/lp64_equiv_expected.txt` gains no line, only a header
comment that `a64:tvos` has none and that a line for the pair would
carry no pin. Only the `sim` stream of the default profile is judged: a
headless build has no picture or sound, and those streams wait for
TV-002. `test_lp64_equiv_expect.py`, `test_lp64_equiv_compare.py` and
`test_lp64_equiv.py` pass with the edited file. The task check: steps 1
to 4 as for Task 4; step 5 not run, since only a comment in a text file
changed. The run folders, ROM-derived, were deleted afterwards
(`build/tvos/equiv` and `build/lp64/equiv/tv001`); the trees are kept.

*TV-001 Task 7 (2026-12-08): CI keeps both tvOS trees linking* (TV-001's
decision 3). `.github/workflows/windows-release.yml`'s
`macos-arm64-tests` job gains the step "Build the headless game for the
tvOS simulator and the Apple TV", after the macOS headless build, with a
10-minute limit: `test_tvos_cmake.py`, then `build/tvos/headless` and
`build/tvos/device` configured from `cmake/tvos.cmake` and built, each
build ending in its link check, so a change that breaks tvOS fails the
job; nothing runs in a simulator (TV-005). The image's identification
step also prints `xcodebuild -showsdks`, so the log names the tvOS SDKs
it had. On the owner's Mac (Xcode 27.2: `appletvos27.2`,
`appletvsimulator27.2`) the step's commands passed in 6 s on existing
trees: `test_tvos_cmake.py` `OK`, both `OK: 705 weak references, 0
strong`. The workflow parses, and `test_hand_gallery.py`,
`test_lp64_overlays_check.py` and `test_ci_dependencies.py`, which read
it, pass; `test_distribution.py`'s workflow cases pass too, while its
`test_runtime_inline_model_texels` fails on the Mac with or without the
change (it compiles with `gcc -m32`, which Apple clang cannot; CI runs
it on Ubuntu). Run 614 (a8117e6) first found no macOS runner (GitHub's
arm64 capacity notice); its second attempt had one, Xcode 26.6 on macOS
26.7.2 with `appletvos26.5` and `appletvsimulator26.5`, and the four tvOS
cases passed, but the macOS case failed: the image's CMake 4 names no
`-isysroot` for a plain macOS configure, leaving the compiler's default
SDK, where the Mac's CMake 3.27 names `MacOSX.platform`. The case now
takes either, and refuses any `AppleTV` in that configure's flags; with
Homebrew's CMake 4.3.0 first on PATH it failed as on CI before the change
and passes after, still passes with CMake 3.27.9, and both tvOS trees
built with CMake 4.3.0 (`TVOSSIMULATOR` and `TVOS`, `minos 17.0`). The
identification step prints `cmake --version` too. Run 615 (f9fb98d)
passed `macos-arm64-tests`, the tvOS step in 46 s (CMake 4.5.1: `Ran 5
tests`, `OK`, both trees `OK: 705 weak references, 0 strong`), and
published release 615.1; its `macos-arm64-oldest` (macos-15) found no
runner, as run 614 had, and nothing else needs it. Run 610's publish had
failed creating its release with HTTP 403 ("Resource not accessible by
integration") with the workflow's permissions unchanged since run 609
published; run 615's publish passed, so it is taken as GitHub's.

*TV-001 Task 8 (2026-12-08, `main` dcadd9f): the close.* The full task
check from clean trees and Tasks 4 to 6's commands once more, at the
final commit, with no file changed. `build/tvos/headless`, `device`,
`sanitize` and `cmp` were cleaned with `cmake --build X --target clean`
and rebuilt in 13 s together: each `OK: 705 weak references, 0 strong`,
`platform TVOSSIMULATOR` (`TVOS` for `device`), `minos 17.0`. The task
check: step 3 `OK: ran 600 frames` in the simulator; step 4
`build/mac/headless` `OK: 705 weak references, 0 strong`, `OK: ran 600
frames`, `test_macos_build.py` 21 tests `OK`; step 5 in the aarch64
container: 392 and 435 files compiled, 0 failed, `OK: 0 narrowings`,
`OK: 3 unprototyped calls in 3 files, all allowed`, and
`compare_win32.py commits HEAD WORKTREE` `identical in loaded code and
data`. In the simulator, through one `tvos_sim.py run`: Task 4's mission
smoke 20 `PASS` in 2 min 31 s and play sets `OK: 117 of 117 cases` in
15 min 49 s, `peaks --budget` `OK: 292 pool and stage pairs within
budget` (Task 4's run counted 290 at the same game sources: the pairs a
run sees vary, as FORK-093's 291 to 293 do); Task 5's sanitizer boot `OK:
ran 600 frames` in 10 s and smoke 20 `PASS` in 2 min 32 s, no log
holding `runtime error`, `AddressSanitizer`, `ERROR:` or `SUMMARY:`;
Task 6's comparison run `OK: 38 of 38 cases agree with themselves` in
3 min 34 s. The aarch64 Linux comparison run, alongside in the
container, agreed with itself too, and `lp64_equiv.py compare --streams
sim --expect scripts/port/lp64_equiv_expected.txt` gave `OK: 38 cases,
38 streams, 38 identical, 0 as recorded`. The simulator was shut down
before and after. The simulator runs and the container's shared the
machine, 26 minutes in all. The runs' outputs (`build/tvos/smoke`,
`play`, `equiv` and `build/lp64/equiv`), outside Git, were deleted
afterwards; the trees are kept.

TV-002 planned (2026-12-08, `main` at b80c631). The plan,
[apple_tv_tv_002.md](../scripts/port/apple_tv_tv_002.md), rests on
measurements in a scratch copy of the tree, nothing in the repository
written. With seven stubs (the three process uses, the four Cocoa window
reads and the Core Graphics cursor call kept off tvOS) the video tree
compiled and linked for the simulator in 6 s and for the Apple TV, `OK:
702 weak references, 0 strong`, against SDL2 2.32.10 built static with the
scene patch and the 15 frameworks its `sdl2.pc` names plus `objc`. In an
app bundle with a scene delegate it booted, read the ROM through `GE_ROM`
and wrote `midas.ini` under a `GE_DATA_ROOT` on the Mac. Four causes stood
between that and a picture, three settled there: SDL must start the game
(`SDL_main.h` included before `main`), the context list needs `{ 3, 0,
SDL_GL_CONTEXT_PROFILE_ES }` (then `OpenGL ES 3.0 APPLE-24.0.2`, the Apple
Software Renderer, a 1920 x 1080 window with a 3840 x 2160 drawable, Core
Audio at 22,050 Hz, the Siri Remote as a controller), and glad must load
the ES functions (`gladLoadGLES2Loader`; the desktop loader left
`glDepthRangef` null and crashed in `gfx_opengl_init`). The fourth is not
settled: SDL draws into framebuffer 1, the renderer assumes 0 for the
screen, and the game's frames (343 calls each, GL errors 0x0506, 0x0502,
0x0500) stayed black, also with the screen buffer moved to SDL's and with
the render thread, MSAA and the state shadow off; a probe clearing to teal
through the same SDL2 showed, so the plan's Task 4 starts there. `simctl
spawn` ran the bundle's executable without installing it, 120 frames to
exit 0, and a bare copy did the same once its `Info.plist` was embedded
with `-sectcreate`; without it the child stopped with signal 5, so the
harnesses' one-file copies carry over. The simulator renders in software:
about 550 ms a frame at 3840 x 2160. One crash report of the signal-5 run
was left by the system in
`~/Library/Logs/DiagnosticReports/IronSights-2026-12-08-125414.ips`; the
simulator was shut down after each run with nothing installed, and the
scratch folder was deleted. The owner accepted the plan the same day,
its three decisions as recommended: the 38 comparison cases' picture
digests without drawing, the mission smoke and the comparison's
screenshots drawn at 1080p, and the drawn play sets left to the device in
TV-004; a layered Home screen icon from the generator's parts and a Top
Shelf image; the bundle identifier `io.github.prizz.iron-sights`, the
macOS app's, with `--bundle-id` and `GE_TVOS_BUNDLE_ID` for other
builders.

TV-002 Task 1 (2026-12-08): SDL2 for tvOS. `scripts/port/tvos_build.py
sdl --sdk appletvsimulator|appletvos` builds the pinned SDL2 2.32.10
(`macos_build.py`'s version, URL and SHA-256, reusing the macOS build's
download when it is there) as static arm64 libraries at the toolchain
file's `GE_TVOS_DEPLOYMENT_TARGET`, into `build/tvos/deps/<sdk>`, with
source paths mapped and `-Werror=unguarded-availability`. First it applies
`scripts/port/tvos/sdl2-scene.patch`: in `UIKit_CreateWindow` the new
window takes the app's connected window scene, waiting up to 2 s for it,
because an app built with the tvOS 27 SDK shows no window outside a scene.
`patch --dry-run` runs first, so a patch that does not apply whole changes
nothing and fails the build; an archive with another hash is refused before
it is unpacked; `tvos-sdl.json` records the archive's and the patch's
hashes, the SDK and the target, and a prefix whose record matches is
reused. Each SDK built in about 16 s; `SDL_uikitwindow.m.o` is platform 8
(simulator) or 3 (Apple TV), `minos 17.0`, and holds the scene code, and
neither library names the home folder. `python3
scripts/port/test_tvos_build.py`: 14 tests pass, the patch applied whole to
the pinned archive among them (skipped where the archive is not fetched);
it joins CI's tests job.

TV-002 Task 2 (2026-12-08): the video tree links for tvOS. `CMakeLists.txt`
no longer refuses `GE_VIDEO=ON` on tvOS: it takes SDL2 from `SDL2_TVOS_ROOT`
(default `build/tvos/deps/<GE_TVOS_SDK>`, refused with the `tvos_build.py sdl`
line when `lib/libSDL2.a` is missing), links `libSDL2main.a` and
`libSDL2.a` with the 13 frameworks SDL2's `sdl2.pc` names (GameController
and CoreHaptics weak) and `objc`, and leaves `port_macos_panel.c` (AppKit's
panels) out of tvOS. What tvOS does not have is kept to its platform with
`<TargetConditionals.h>`'s `TARGET_OS_TV`, each giving the failure its
caller already handles: `port_macos.c`'s Core Graphics cursor call does
nothing; the Cocoa window reads in `input_pc.c`, `video.c` and
`gfx_sdl2.cpp` give no window (no system fullscreen); `video.c`'s save
transfer probe, a macOS panel test, reads as unset; `weapon_worker.cpp`
starts no icon worker (icons fall back to names, logged `ge: icons: no
worker on tvOS`); `posix_dialog.cpp` starts no helper; `save_transfer.cpp`
says save backup files cannot be chosen on Apple TV and, after an import,
asks the player to reopen the app rather than restarting it. The four
`port/fast3d/` files were on the strict branch `tvos/strict`, not on `main`,
so `main` configured the tvOS video build but did not compile it until the
branch landed. `scripts/port/test_tvos_guards.py` (new, in CI's tests job)
fails a file that names `TARGET_OS_TV` or `TARGET_OS_OSX` before including
the header, or tests either with `#ifdef` or `defined()`;
`test_tvos_cmake.py` now configures the video build against a stand-in
SDL2 prefix (static SDL2, UIKit and OpenGL ES linked, no dylib, no panel
file) and checks the refusal without one. Checked in the strict branch's
working tree: both video trees link, `OK: 702 weak references, 0 strong`,
platform TVOSSIMULATOR and TVOS, `minos 17.0`; TV-001's check (both
headless trees `OK: 705 weak references, 0 strong`, `OK: ran 600 frames` in
the simulator and on macOS, `test_macos_build.py` passes); the macOS video
tree's mission smoke 20 `PASS`; the eight touched macOS objects disassemble
the same before and after; the aarch64 gate 392 and 435 files with 0
failed, 0 narrowings, 3 unprototyped calls allowed; `compare_win32.py`
identical in loaded code and data.

TV-002 Task 3 (2026-12-08): the game starts as a tvOS app. The tvOS video
build compiles `port/src/port_tvos.m` (new; CMake enables Objective-C for
it alone, with ARC and `-Wall -Wextra -Werror`): `IronSightsSceneDelegate`,
the scene delegate UIKit's scene life cycle needs, holding only the window
property, as SDL2 puts its window in the scene itself.
`port/tvos/Info.plist.in` (new) is filled in for the tree as
`<build>/tvos/Info.plist` (the identifier from `GE_TVOS_BUNDLE_ID`, default
`io.github.prizz.iron-sights` as decided; the platform from
`GE_TVOS_SDK`; `MinimumOSVersion` from `GE_TVOS_DEPLOYMENT_TARGET`; device
family 3, arm64, indirect input events, one scene naming the delegate) and
embedded in the executable's `__TEXT,__info_plist` section, so a bare
executable runs under `simctl spawn`. `port/src/main.c` includes
`SDL_main.h` before `main` in the tvOS video build, so SDL2main's `main`
starts UIKit and calls the game's as `SDL_main`, and on every tvOS build
makes the root the working folder, since a launched app's is its bundle and
a spawned one's the simulated device's data folder. `test_tvos_cmake.py`
reads the configured plist and the link line, and checks the headless build
has neither. In the simulator the spawned bare executable, with `GE_ROM`, a
scratch `GE_DATA_ROOT` and `GE_FRAMES=120`, started SDL under UIKit (no
`SDL_main.h` complaint, no signal 5), made its root and stopped at the
context list, which has no OpenGL ES entry until Task 4; nothing was
written in the simulator's data folder. Checked in the strict branch's
working tree: both tvOS video trees and both headless trees link with 0
strong references; `OK: ran 600 frames` in the simulator and on macOS; the
macOS video smoke 20 `PASS` in 2 min 32 s; `main.c`'s macOS objects (both
trees) disassemble the same before and after; the aarch64 gate 392 and 435
files with 0 failed, 0 narrowings, 3 unprototyped calls allowed;
`compare_win32.py` identical in loaded code and data.

TV-002 Task 4 (2026-12-08): ES 3.0, and the screen is SDL's framebuffer.
On `tvos/strict`: `gfx_sdl2.cpp` asks tvOS for an OpenGL ES 3.0 context
alone, and `gfx_opengl.cpp` loads it with glad's ES loader, as the browser
does. SDL on UIKit draws into a framebuffer object of its own (1 in the
simulator), not 0, so `port/fast3d/gfx_gl_screen.inl` (new, compiled on
tvOS only) sits between glad's pointers and the driver, below the state
shadow (FORK-088): a bind of 0 binds SDL's framebuffer, a binding query
that would answer it answers 0, and `GL_BACK` or `GL_FRONT` read from it
is its colour attachment, so the renderer's passes are unchanged and the
shadow records 0 for the screen. SDL presents whatever renderbuffer is
bound, so `gfx_opengl_screen_before_swap()` binds SDL's colour
renderbuffer again just before the swap. ES 3.0 has no
`GL_CLAMP_TO_BORDER`, so the grown-glyph wrap is `GL_CLAMP_TO_EDGE` on
tvOS, as in the browser (but without the browser's shader border until
2026-12-19: "Stray pixels beside text" below), and the `GE_SHOT`
screenshot reads `GL_RGBA` and
packs it to RGB, the one format ES guarantees. The renderer's ES path
(`gl_es`, read from the context: GLSL ES, no `noperspective` shading, no
mip LOD bias) is the browser's, unchanged, but for precision: since Task 6
tvOS's shaders declare `highp` in both stages, the browser's fragment
precision and GLSL ES's vertex default (its comments on `tvos/strict`
blame `mediump` for the near polygons; Task 6 step 3 below found
`highp` did not mend them). In
the simulator the legal screen matched the macOS reference's, and at
1920 x 1080 the gun barrel, Select File, the folder menu, the Dam briefing
and Dam's intro camera drew whole by eye; `GE_GLSHADOW_CHECK=1` reported
no mismatch, and the render thread on and off both draw. The simulator
renders in software: at the default 3840 x 2160 drawable a Dam frame took
about 40 s, at 1920 x 1080 (`SDL_VIDEO_HIGHDPI_DISABLED=1`) about 9 s.
Checked in the strict branch's working tree: both tvOS video trees link
with 0 strong references; the macOS objects of `gfx_opengl.cpp` and
`gfx_sdl2.cpp` disassemble the same before and after;
`test_tvos_guards.py` passes; the aarch64 gate 392 and 435 files with 0
failed, 0 narrowings, 3 unprototyped calls allowed; `compare_win32.py`
identical in loaded code and data.

TV-002 Task 5, steps 1 and 2 (2026-12-08): `scripts/port/tvos_sim.py`'s
`environment` leaves the host's display variables (`SDL_VIDEODRIVER`,
`GE_WINDOW_HIDDEN`, `SDL_MAC_BACKGROUND_APP`) out of a simulator child's
environment, since SDL there has UIKit alone; the tools' other video
variables (`GE_WINDOW`, `GE_NOINPUT`, `GE_TICKHZ`, the run's `HOME` and
icon cache) go through. `test_audit_buffers.py` checks it with a video
mission under `FakeSimulator`. Measured in the simulator: a tool run gets
a 1920 x 1080 drawable (`GE_WINDOW` keeps one pixel a point); at
`GE_TICKHZ=60` the render thread is off and a mission frame takes 1.7 to
2.3 s, also with four at once, so a mission's 1,800 frames take about an
hour; with `GE_RENDERTHREAD=1` Dam's 4,200 frames drew 34 pictures in 82 s.
The owner chose the render thread on (decision 1, amended 2026-12-08):
in the simulator `scripts/port/audit_buffers.py` gives a mission with
video `GE_RENDERTHREAD=1` (`SIMULATOR_VIDEO_VARIABLES`; a host run leaves
the choice to the game), and the task check's video smoke runs 10,000
frames, since at 6,000 Frigate drew 23 pictures. Two tests in
`test_audit_buffers.py` check the variable in the simulator and its
absence on the host. The task check: the simulator's video smoke 20
`PASS` in 14 min 34 s, 34 (Frigate) to 142 pictures, each with the GL
line (Frigate's margin over the 30 is small); TV-001's steps 1 to 4 (both
headless trees `OK: 705 weak references, 0 strong`, `OK: ran 600 frames`
in the simulator and on macOS, `test_macos_build.py` passes); both video
trees `OK: 702 weak references, 0 strong`, `TVOSSIMULATOR` and `TVOS`,
`minos 17.0`; the macOS video smoke 20 `PASS` in 2 min 32 s. Step 5 was
not rerun: no C, C++ or build file changed since Task 4's run.

TV-002 Task 6, steps 1 and 2 (2026-12-08): the tvOS simulator video
comparison build matches the aarch64 Linux one. The 38 cases twice
through the helper (no drawing, 506 s) gave `OK: 38 of 38 cases agree
with themselves`, and against Linux's video build at `main` 9bdd16c
`sim`, `gfx` and `snd` were 38, 38 and 24 identical, so
`scripts/port/lp64_equiv_expected.txt` has no line for `a64:tvos`, only
its header. Three causes made a run differ from itself at frame 1 first,
each traced in the digest's `GE_GFXDIGEST_DETAIL` call lines:
- The window's size: the simulator gives every window the screen, so in
  a comparison build on tvOS `gfx_sdl2.cpp` reports the size asked for
  (`GE_WINDOW`, 640 x 480) and reads screenshots at it
  (`#if TARGET_OS_TV && defined(GE_COMPARE)`, on `tvos/strict`).
- A controller: the simulator gives the game one ('Gamepad', not marked
  a Siri Remote), and the walk's watch page drew its button names, 276
  triangles against 280. `tvos_sim.py` gives each child
  `SDL_JOYSTICK_MFI=0` (`CHILD_DEFAULTS`; a harness may set it), as a
  host tool run has no controller.
- A shared root folder: `run_copies.py` placed each case's executable as
  a hard link of one copy, and the game takes its root folder from the
  realpath of its executable, which on macOS may name any of a hard
  link's names. In about 1 run in 25 a case took another running case's
  folder and read its `Data/shaders.txt`, prewarming a shader there.
  On macOS each case now gets an APFS clone (`clonefile(2)` through
  ctypes, which opens no file for writing, so the ETXTBSY race stays
  gone); other hosts keep the hard link. `test_run_copies.py` checks
  both.

Step 5: `build/tvos/sanitize-video` (`-DGE_VIDEO=ON -DGE_SANITIZE=ON`,
ASan's `libclang_rt.asan_tvossim_dynamic.dylib`, `OK: 702 weak
references, 0 strong`) in the simulator: the 120-frame spawned run made
the ES 3.0 context and exited 0; Dam (`GE_STAGE=dam GE_STAGE_AFTER=1`,
render thread on, a 1920 x 1080 drawable) reached its 1,800 frames in
24 s having drawn 9 pictures, and at 10,000 frames (101 s) 24, each
exiting 0 with no sanitizer report and no GL error. At the 3840 x 2160
drawable an ASan picture of Dam took 60 to 80 s. Step 4's gallery capture
(`scripts/port/lp64_equiv_pictures.py`, `run_capture`) now starts the game
through `tvos_sim` as the play runs do (`launch`, `environment`, `end`),
so under `tvos_sim.py run` it runs in the simulator without the host's
display variables; `test_lp64_equiv_pictures.py` checks it under
`FakeSimulator`.

Steps 3 and 4 (2026-12-08). The drawn comparison, `--draw --shots 600
--timeout-scale 30`, ran the 38 cases on Linux's video build in 3,717 s
and in the simulator in 5,874 s (`mediump`), then again with `highp`
(`tvos/strict` 38c817b) beside the gallery in 5,112 s. The 24 lockstep
cases drew the same frames on both; the 14 paced demos fail drawn with
`demo=1 again`, as on every host, and were read by their screenshots
alone. Read beside Linux's at picture 1200, the simulator draws large
polygons near the camera as one flat colour or not at all; the rest of
each picture matches:
- Surface: the near snow is a flat lavender wedge, the fog's colour,
  over the lower left third; Surface 2 the same in its dark red fog.
- Streets: the column filling Linux's picture is missing; the street
  behind it shows.
- The walk: the near water is missing over the lower half; the rock
  and sky behind show.
- Bunker 2: the near wall on the left half is two dark red wedges.
- Silo: a flat blue triangle in the top left corner.
- Depot: the near crate's side is black below its top edge.
- Train: the lowest fifth of the picture is black.
- Temple, four players: each view has a flat dark wedge near the camera.
- Control, Statue and the other lockstep cases: no difference seen.
The first run, with `mediump`, also had Control and Statue wrong. The
pictures are ROM-derived and were not kept: run the
drawn set on both (TV-002 Task 6 step 3) and read picture 1200.

What was tried, in scratch builds, two hours by the owner's leave:
- The digests match, so the game sends the same triangles; macOS with
  `GL_DEPTH_CLAMP` off (the tvOS ES 3.0 has none, so the
  `gl_Position.z *= 0.3` workaround applies) draws the same views whole.
- Near clipping is not it: about 2 of 635 triangles a frame have a
  vertex behind the eye and none one in front of the near plane;
  clipping those on the CPU, or clamping each vertex's depth to the
  near plane after the workaround, left the pictures wrong.
- In runs started in Surface (`GE_STAGE=surface GE_STAGE_AFTER=1`,
  render thread off, picture 600), vertex fog (`GE_NOPIXFOG=1` or
  `GE_PIXFOG_PASSTHRU=1`), the per-pixel fog taken from
  `gl_FragCoord.z`, or the fog's `vGeZw` varying scaled by 1/256 each
  removed the flat wedge, which suggests the software renderer
  overflowing a varying. But the scaling in the lockstep cases (render
  thread on) left Surface's, Streets', the walk's and Bunker 2's
  picture 1200 byte for byte as before, and Bunker 2's wedges show
  with vertex fog too. Why the two runs differ is not known.
TV-004 reads a real Apple TV first; if it shows the fault, start from
the lockstep cases with `GE_NOPIXFOG=1`.

The gallery (step 4), through the helper on `build/tvos/cmp-video`:
`OK: 216 captures`, 108 of 108 cases repeating their pose between
samples, in 1,097 s; the twelve captures (Blue and Snow wardrobes; PP7,
AK47 and Klobb; regular and aiming down sights) match
`review/hand-gallery` by eye. Nothing was written there.

TV-002 Task 7 (2026-12-08): the app. `scripts/port/tvos_build.py app
--sdk appletvsimulator [--tree build/tvos/video]` writes
`build/tvos/app/IronSights.app`: the game and the four files the build
writes beside it (package_linux.py's list), `Assets.car` compiled by
`xcrun actool` from `port/tvos/Assets.xcassets` (the layered icon and Top
Shelf images that `make_brand_art.py` now draws, FORK-059), and the tree's
Info.plist with actool's `CFBundleIcons` and `TVTopShelfImage` keys, signed
ad hoc. The bundle identifier is `--bundle-id`, else `GE_TVOS_BUNDLE_ID`,
else the tree's `io.github.prizz.iron-sights` (decision 3). It refuses a
file of a ROM's 12 MiB or with a ROM's SHA-1 (`ge007.{u,e,j}.sha1`), and
the `appletvos` SDK until TV-004 signs for a device. `tvos_build.py run
--rom ROM [--seconds 90]` boots the simulator if it is shut down, installs
the app, launches it (`simctl launch --stdout --stderr` into
`build/tvos/run/console.log`) with `GE_ROM`, a data root of
`build/tvos/run/root` and the loopback `GE_SENTRY_DSN`, saves the
simulator's screenshot to `shot.png`, terminates the app, saves the Home
screen's to `home.png`, uninstalls it (terminating and uninstalling after
a failure too) and shuts the simulator down if it booted it. Two
measurements set its waits:
- An app draws at the simulator's 3840 x 2160 (`SDL_VIDEO_HIGHDPI_DISABLED`
  did not lower a launched app's drawable, unlike a spawned executable's),
  a title frame in 0.1 to 0.5 s; at 60 s the title stage was between
  screens or on the Nintendo logo, at 90 s on the Rareware logo, so 90 s
  is the default.
- After the app had run, shutting the simulator down straight after
  `simctl uninstall` returned brought the app back at the next boot, even
  once `simctl get_app_container` no longer found it; 30 s later it stayed
  gone. `run` waits for the container to go (30 s at most), then 30 s.
The check: the run's screenshot at 90 s showed the Rareware logo drawn (no
launch blur), the Home screen showed the icon beside Settings, and after
the run a fresh boot's `simctl listapps` had no `iron-sights`.
`test_tvos_build.py` (25 tests: the bundle's files, the order actool then
codesign, the Info.plist keys and bundle identifier, the ROM refusals, the
device SDK refused, the run's order, the uninstall after a failure, the
wait, the child's variables) and `test_steam_art.py` (41) pass.

TV-002 Task 8 (2026-12-09): on `tvos/strict` (d8d80a6), the macOS job's
step "Build the video game for the tvOS simulator and the Apple TV"
builds SDL2 for both SDKs with `tvos_build.py sdl` from the pinned
archive the release step has restored, then `build/tvos/video` and
`build/tvos/video-device` with their link checks. The two SDL2 prefixes
are cached under `tvos-sdl-` and the hash of `macos_build.py`,
`tvos_build.py`, the scene patch and `cmake/tvos.cmake`, saved only on a
push to `main`. Its timeout is 20 minutes. From scratch on the Mac the
step's work took 47 s (SDL2 17 s and 16 s, each tree 7 s). The check:
run 48238648617, dispatched on the branch, ran the step in 3 min 12 s
with no cache, and the macOS job passed. That run's `tests (harnesses)`
job failed only at the hand gallery's check ("stale for strict rendering
inputs"), as AGENTS.md expects on the strict branch until the laptop
regenerates it; every tvOS test in it passed.

TV-002 Task 9 step 1 (2026-12-09): the full task check in `W` at
`tvos/strict` d8d80a6 (`main` 04cad2b merged), the four tvOS trees built
from clean (`cmake --build --target clean`). Step 1: the headless and
device trees `OK: 705 weak references, 0 strong`, the simulator's boot
`OK: ran 600 frames` in 17 s, macOS's headless boot the same and
`test_macos_build.py`'s 21 tests OK. Step 2: both video trees
`OK: 702 weak references, 0 strong` (7 s and 6 s); `vtool` reads
`platform TVOSSIMULATOR` or `TVOS` and `minos 17.0` for all four. Step 3:
the simulator's video mission smoke at 10,000 frames, 20 `PASS`, in
877 s. Step 4: macOS's video smoke at 1,800 frames, 20 `PASS`, in 152 s;
the five macOS objects built from the branch's six edited strict-tier
files (`gfx_opengl.cpp`, `gfx_sdl2.cpp`, `weapon_worker.cpp`,
`posix_dialog.cpp`, `save_transfer.cpp`; the headless tree builds none of
them, and `gfx_gl_screen.inl` is new and included only under
`TARGET_OS_TV`) disassemble the same with those files as at the merge
base and as on the branch, and the branch's rebuild matched itself.
Step 5: the aarch64 gate, 392 and 435 files compiled, 0 failed;
narrowing `OK: 0`, unprototyped `OK: 3 ... all allowed`;
`compare_win32.py` identical in loaded code and data, for the worktree
against HEAD and for the merge base against the branch (`.buildid`
differs).

TV-002 Task 9's laptop list (2026-12-09, the Windows laptop): `main`
(9016d9a) merged into `tvos/strict` without conflict, the worktree's own
`build_win` built by `worktree_build.py` (1 min 28 s), and
`hand_gallery.py generate` with that executable: `Changed image cells: 0`,
only `inputs_sha256` and `strict_inputs_sha256` moved, as expected of
edits that compile only for tvOS; `hand_gallery.py verify` passed. The
gallery was committed on the branch ("TV-002 Task 9: the laptop's gallery,
tvos/strict lands on main (FORK-123)"), and `main` was fast-forwarded
to it and pushed: that commit is the landing for step 3. The 64-bit gate
and `compare_win32.py` were not rerun on the laptop: the merge brought in
only `main`'s FORK-125 (the browser's touch controls: a new setting in
`port/src/` and `src/game/front.c`, and `port/web/`), no strict-tier or
tvOS file; step 3 rebuilds the tvOS and macOS trees from `main` with it.

TV-002 Task 9 step 3 (2026-12-09), the Mac's check on `main` at 7ec301b
(the landing 1fe395b and one later web commit), in the main checkout,
the four tvOS trees built from clean: the headless and device trees
`OK: 705 weak references, 0 strong`, the simulator's boot and macOS's
headless boot `OK: ran 600 frames`, `test_macos_build.py` OK; both video
trees `OK: 702 weak references, 0 strong`, all four `minos 17.0` on
their platform; the simulator's video smoke at 10,000 frames 20 `PASS`
in 874 s; macOS's video smoke at 1,800 frames 20 `PASS` in 152 s; the
five macOS objects of the edited strict-tier files disassemble the same
with those files as at 9016d9a (`main` before the landing) and as on
`main`. CI's runs on 1fe395b (48344243019) and 7ec301b (48347179670)
passed every job, the gate, harness and both macOS jobs included; the
first saved the tvOS SDL2 cache and the second used it.

TV-003 planned (2026-12-09, `main` at a33c07e): one run of the app and a
reading of the code. A run to the title writes `midas.ini` (2,796
bytes), `Data/Saves/eeprom.bin` (512) and `Data/shaders.txt` (234). On a
device the root would be the read-only app bundle: `portInitRootDir`
has no tvOS branch and the simulator works only through `run`'s
`GE_DATA_ROOT`. The files that must survive are about 7 KB in a typical
root, all written by `fopen` (16 calls through `portRootFopen`, 43 other
accesses in 13 files), so the plan mirrors them into the system's
preferences (500 KB allowed on tvOS, 400 KB used at most) from a root in
`Library/Caches`, with no file call changed. The Siri Remote reaches the
game as a controller with A (click), B (Menu, a pulse), X (Play/Pause)
and the left stick (touch surface), and no Start: alone it cannot open or
close the watch. Its four decisions: what the remote does in play, Exit
Game on tvOS, error boxes as the system's alert, and an NSURLSession
transport for the downloads.

TV-003 Task 1 (2026-12-09): the root on tvOS. CMake defines `GE_TVOS=1`
for every tvOS tree and no other, the one name shared C and C++ code
tests for tvOS. MAC-003's bundled-game path now serves the tvOS app too:
built with `GE_TVOS`, `portMacBundleResources` takes the flat bundle
`<x>.app/<name>` and gives `<x>.app/`, and `portMacPlayerFolder` gives
`<home>/Library/Caches/Iron Sights/` (the system's caches folder, the
one a tvOS app may write), so `portInitRootDir` makes that root, copies
the four default files from the bundle into it and refuses a root it
cannot make, with no edit to `main.c`. A bare executable (a harness's
copy) keeps its own folder as its root. The plan named
`portTvosRootDir` and `portTvosCopyDefaults` in `port_tvos.m`; the
existing path does both, in plain C, in the headless trees too. The
check: `test_tvos_root.c` (run by `test_macos_host.sh`, compiling
`port_macos_data.c` with `GE_TVOS` on the Mac: a flat bundle, a bare
executable, a macOS bundle refused, the caches folder, a relative home)
and two `test_tvos_cmake.py` cases (`GE_TVOS` in a tvOS tree, not in a
macOS one), each seen failing first; the app installed in the simulator
and launched with `GE_ROM` and no `GE_DATA_ROOT` wrote `midas.ini`,
`Data/Saves/eeprom.bin` and the four default files under its container's
`Library/Caches/Iron Sights/`. The task check: the four tvOS trees
`OK: 705` / `702 weak references, 0 strong`, both boots `OK: ran 600
frames`, the tests pass, `port_macos_data.c`'s two macOS objects
disassemble the same before and after, the aarch64 gate 0 failed (392
and 435 files), narrowing and unprototyped OK, `compare_win32.py`
identical.

TV-003 Task 2 (2026-12-09): the ROM in the app. A tvOS app has no folder
a player can put a file in, so the builder's ROM comes with the install
(the Apple TV plan's decision 4). `tvos_build.py run` now copies the app
under `build/tvos/stage/<random>/`, puts the ROM at
`IronSights.app/Data/rom.z64`, signs the copy ad hoc, installs the copy
and removes it when the run ends, after a failure too (`stage()`); it
sets no `GE_ROM` and no `GE_DATA_ROOT` (the game's root is its own
`Library/Caches`), and after the uninstall it fails if a file of a ROM's
size is left under the simulator's folder. `app` still refuses a ROM,
so the app it writes never holds one. On tvOS `romdata.c` scans the
app's own `Data/` after the root's (`ROMSRC_BUNDLE`, logged as "the
app's Data scan"), finding the bundle as Task 1 does, through
`portMacExecutablePath` and `portMacBundleResources` rather than
`SDL_GetBasePath`, so the headless tvOS trees have it too; and its
no-ROM box on tvOS says to install again with
`tvos_build.py run --rom` and offers no Show in Finder. The new code is
all under `GE_TVOS` and the root's scan is left as it was: a first form
that shared one scan function changed the macOS objects and the
Windows executable's layout, so it was undone. The check: five new
`test_tvos_build.py` cases (the staged copy holds the ROM and is signed,
it is removed after use and after a failure, ROM-sized files are found,
a run installs the copy without `GE_ROM`, a run fails when a ROM-sized
file is left), seen failing first, 31 in all; `tvos_build.py run --rom`
logged `ROM = …/IronSights.app/Data/rom.z64 (the app's Data scan)` and
a root under `Library/Caches/Iron Sights/`, its screenshot at 90 s
showed the Rareware logo, the stage folder was empty and no ROM-sized
file was left. The task check: the four tvOS trees and both macOS ones
link with `0 strong`, both boots `OK: ran 600 frames`, `romdata.c`'s
two macOS objects disassemble the same, the aarch64 gate 0 failed,
narrowing and unprototyped OK, `compare_win32.py` identical in loaded
code and data (the build stamp differs).

TV-003 Task 3's storage research (2026-12-09):
[apple_tv_storage_research.md](../scripts/port/apple_tv_storage_research.md)
answers where a tvOS app can keep a player's files, from Apple's
documentation, the tvOS 27.2 SDK headers and Apple staff answers: on a
device only `NSUserDefaults` is local, persistent and writable (the
header: a warning at 512 KB, the process ended at 1 MB); files live in
`Library/Caches` or `tmp`, which tvOS may purge; iCloud key-value storage
(1 MB, 1024 keys) and CloudKit need a paid account and a provisioning
profile; iCloud Documents, GameKit saved games and GameSave are not on
tvOS; nor is AVFoundation's offline video download
(`AVAssetDownloadURLSession`), and Netflix offers downloads on no TV
device (added 2026-12-09 at the owner's question). It was asked for when the
store's set was bounded at about 950 KB
in the worst case (about 420 KB with every record slot filled at
realistic figures, about 6 KB today), past the plan's 400 KB.

TV-003 Task 3 (2026-12-09): the store. tvOS may empty the app's
`Library/Caches`, so `port/src/port_tvos_store.m` keeps the files a
player must not lose in the app's defaults, one value each under
`store/<path in the root>`: `midas.ini`, `gamecontrolleruser.txt`,
`Data/Saves/<file>`, `Data/Devices/*.gedevice`,
`Data/Profiles/*.geprofile` and `*.gestats`, `Data/MatchSettings/*.gemp`
and `Data/WeaponSets/*.gewset`. At start (`portInitRootDir`, for a
bundled tvOS game whose root GE_DATA_ROOT did not give) it writes each
stored file that is missing and stores each file whose stored copy is
missing or differs, the copy on disk winning, and logs `ge: store:
restored N, pushed M, K bytes`; a background scan every 2 s stores a
file once two scans in a row see the same size and time, and removes
the stored copy of a file two scans find missing; the scene delegate
(`port_tvos.m`) flushes every change at once when the scene resigns or
goes to the background, and so does `atexit`. The bound (Step 1, from
each writer's format): about 948 KB at worst, of which
`reinforcementrecords.ini` can be 472 KB (960 records),
`missionstats.ini` 115 KB, the 50 `.gemp` files 205 KB, the 32 profiles
66 KB and the 32 layouts 33 KB; `.gedevice` files have no count limit
(one per controller model); about 420 KB with every record slot filled
at realistic figures. That passes the plan's 400 KB, so the owner was
asked; after the storage research above the owner chose (2026-12-09)
compression and a priority: each value is the file compressed with
LZFSE (the records file compressed 2.3 to 2.9 times in a test); the
400 KB `STORE_LIMIT` counts compressed bytes; the record files
(`missionstats.ini`, `reinforcementrecords.ini`, `headshots.ini`,
`whats_new_seen.txt`) are stored only while 128 KB (`RECORDS_RESERVE`)
stays free for the rest; a file that would pass its limit is not
stored, its earlier copy is kept and `ge: store: full` is logged once
for that version; and tvOS's own warning
(`NSUserDefaultsSizeLimitExceededNotification`, posted at 512 KB; the
app is ended at 1 MB) is logged. An iCloud key-value mirror, which needs
the paid account's signing, waits for TV-004. The check:
`test_tvos_store.sh` (ROM-free, `test_tvos_store.m` built for macOS
against Foundation, in CI's macOS job; on `HARNESS_WIDTH_EXEMPT`, being
Objective-C only the 64-bit tvOS app compiles) with ten cases, each seen
failing first (restore writes missing files, the disk copy wins at
start, a new file is pushed, a removal is mirrored, files outside the
set are ignored, an unstable file waits, a flush pushes an unscanned
change, values are compressed, the limit keeps earlier copies, records
leave room for saves); in the simulator the app was run, its
`Library/Caches/Iron Sights` deleted and the app run again, which
logged `ge: store: restored 2, pushed 0, 1896 bytes` and brought back
`midas.ini` and `Data/Saves/eeprom.bin`. The task check: the four tvOS
trees and both macOS ones link with `0 strong`, both boots `OK: ran 600
frames`, `main.c`'s two macOS objects disassemble the same, the aarch64
gate 0 failed, narrowing and unprototyped OK, `compare_win32.py`
identical in loaded code and data.

TV-003 Task 4 (2026-12-09): the storage check.
`tvos_build.py check-storage --rom ROM` installs the staged app, writes
`Data/Saves/storage-check.txt` (a fixed text the game never writes) into
the app's `Library/Caches/Iron Sights`, runs the game with
`GE_FRAMES=600` (it ends itself after about 10 s, and its exit flushes
the store), deletes the container's `Library/Caches` as tvOS may, runs
it again, and prints `OK: restored N files` when the marker is back
with the same bytes and the second run's `ge: store: restored` has N of
at least 1; the runs' consoles are kept as
`build/tvos/run/storage-first.log` and `storage-second.log`, read
through `simctl launch --console-pty` (with `--console` the game's
stderr, where its log goes, was not in the output). Run in the
simulator: `OK: restored 3 files` (the marker, `midas.ini`,
`Data/Saves/eeprom.bin`; the first run `pushed 1`, the marker, at start,
and the exit flush stored the rest, 2,002 bytes). Run once against a
scratch build with the restore turned off by hand, it failed (the
marker did not come back). That failed run found a gap: `end_app`, the
uninstall after a failure, did not wait for the uninstall, and the
simulator's next boot brought the app back, as TV-002 Task 7 had found
after a passing run; `end_app` now waits as `wait_uninstalled` does (the
app was uninstalled by hand with the wait; a run forced to fail after
the fix left it gone after a reboot). `app_simctl` now returns simctl's
output and takes a timeout. The check: four `CheckStorage` cases in
`test_tvos_build.py` (the order, a marker that differs, no restore, the
uninstall after a failure) and the two failure cases now expecting the
waited uninstall, each seen failing first, 34 in all. The task check,
with the simulator's video mission smoke (878 s, 20 missions PASS): the
four tvOS trees and both macOS ones link with `0 strong`, both boots
`OK: ran 600 frames`, the tests pass, the aarch64 gate 0 failed,
narrowing and unprototyped OK, `compare_win32.py` identical.

TV-003 Task 5 (2026-12-09): the remote. Step 1, in the simulator: SDL
opens no Siri Remote controller there; the simulator's remote arrives as
keys (`SDL_uikitview.m`: the arrows, Select as Return, Menu as Escape,
Play/Pause as Pause), and its `Gamepad` (vendor 05AC, product 0004) is a
full extended pad. On a device SDL (tvOS 14 and later) reads the remote
through its physical input profile, as vendor 05AC product 0004 like
every profile controller, with Select a, Menu b (a 250 ms pulse that
cannot be held) and Play/Pause x, no Start and no right stick; that is
read from SDL's source, not measured. The owner chose (2026-12-09) to
give the simulator's remote keys their meaning, write the layout from
SDL's source, test it without a device and confirm it on the Apple TV at
TV-004. `port/src/port_remote.c` (plain C, no SDL; `port_remote.h`)
holds the remote's rules: its shape (`portRemoteShape`: Apple's vendor
ID, no right stick, no Start), the names of its controls (Select, Menu,
Play/Pause, Touch Surface), its prompts ("Press Select"; an unbind line
without Delete), Menu ending a binding capture (it cannot be held, so
it ends the capture as Escape does on a keyboard), the keys' controls
and their minimum hold. `tools/gamecontrollerdefault.txt` gains the
match term `remote` and the layout `Apple Remote | remote, n64 |
stick_x=leftx+; stick_y=lefty-; z=a; b=b; start=x; menu_accept=a;
menu_back=b`: the N64's one-stick play, the touch surface moving and
turning, the click firing, Menu as B (use, and back in menus) and
Play/Pause as Start. `input_pc.c` matches the term on every platform
(`inputIsRemote`, through `SDL_GameControllerGetVendor`, `HasAxis` and
`HasButton`, SDL 2.0.14; the game already needs 2.0.18 for
`HasRumble`), names the remote's controls through a fourth pad style
and ends a capture on Menu. On tvOS, where SDL opens no remote,
`port/src/port_tvos_remote.c` turns the remote's keys into a virtual
controller of the remote's shape (`SDL_JoystickAttachVirtualEx`: vendor
05AC, product 0004, buttons a, b and x, the left stick, named `Siri
Remote (keys)`), attached at the first such key, so a device whose
remote SDL opens never shows it; those keys leave the keyboard's binds
(`video.c`) and make player 1's prompts the pad's. A press stays down
for at least 100 ms and at least two game ticks
(`PORT_REMOTE_MIN_HOLD_MS`, `PORT_REMOTE_MIN_HOLD_TICKS`, settled from
`portInputMouseTickConsume`): SDL releases a swipe's arrow at the next
event pump, and the game reads the stick from each tick's last sample,
so a press settled by polls or by time alone was often never seen; a
hold of six ticks crossed the whole screen in the simulator, whose ticks
are about 400 ms apart, and wall time keeps a tap the same length at 60
ticks a second. The two value rows that step only on the D-pad
(`front.c`) need no change: Select opens their lists. The prompts change
only under `GE_TVOS`: the binding sheet's "Press A" reads "Press
Select" for a remote (`front.c`), and its unbind line and the watch's
(`port_watchpages.c`) drop Delete. The check: `test_remote_layout.sh`
(ROM-free, at every width `harness_widths.sh` offers, in CI's harness
job) with 14 cases, each seen failing first (the term matches the remote
only, the line carries it, Play/Pause is Start, Menu is menu back,
Select is menu accept, the touch surface is the stick, the remote's
control names, Menu cancels a capture, the keys' controls, a tap lasts
two slow ticks, a tap lasts the minimum time at full speed, a held key
stays down until released, the arrows push the touch surface, the
remote's prompts). In the simulator, through its remote: SDL took the
virtual remote's mapping `Siri Remote (keys),a:b0,b:b1,x:b2,leftx:a0,
lefty:a1`; an arrow tap moves the Files screen's crosshair a short step
(about a twelfth of the screen) in each direction and Down moves the
folder's highlight; Select opens a folder; Play/Pause leaves the title
and opens a folder (player 1's samples carried Start, 0x1000); Menu
backs out of mission select to the folder and from the folder to Files
(B, 0x4000). The simulator draws a menu frame only every 6 s on screen
changes while the game runs on, so a screenshot taken soon after a
press shows the screen before it. The task check: the four tvOS trees and
both macOS ones link with `0 strong`, both boots `OK: ran 600 frames`,
the tests pass, the aarch64 gate 0 failed, narrowing and unprototyped
OK. Of the four shared files' macOS objects only `input_pc.c`'s
differs (the term and the pad style are every platform's). Windows'
exe differs (`compare_win32.py`): of its 401 objects four differ, and
in `front.c`, `video.c` and `port_watchpages.c` only the debug
sections (their lines moved), so its code and data change only in
`input_pc.c`, with three more SDL imports.

TV-003 Task 6 (2026-12-09): Menu, the Home screen and leaving the
foreground. tvOS expects the remote's Menu to leave an app only at its top
level, and a suspended app gets no time. `port/src/port_tvos_life.c` (plain
C, no SDL; `port_tvos_life.h`) holds the rules: the game waits while it is
in the background (from SDL_APP_DIDENTERBACKGROUND until
SDL_APP_WILLENTERFOREGROUND or DIDENTERFOREGROUND; resigning active alone,
as under a passing overlay, does not wait), leaving the foreground
(SDL_APP_WILLENTERBACKGROUND) asks once for a Start press, and Menu may reach
the Home screen only on the title and logo screens (the legal screen to
the GoldenEye logo) and on an idle Files screen (no Copy or Erase armed,
no erase question, no dialog). `input_pc.c`'s event watch forwards the
four events to `port_tvos.m` (`port_tvos.h`). The wait runs in the
scheduler's event pump (`pcsched.c`, beside the web build's pause), not in
the event: UIKit ends an app that blocks its background notification for
about 5 s. `portTvosWaitInBackground` logs `ge: tvos: background`, pauses
the sound device (`portAudioSetPaused`, `audio_pc.c`), waits for the
render thread to finish its frame, pumps SDL's events every 50 ms until
the foreground, then resumes the sound and logs `ge: tvos: foreground`.
Leaving presses player 1's Start: `input_pc.c`'s pad merge holds it
for two game ticks (`PORT_TVOS_START_TICKS`, settled beside the remote's
keys) when play owns the controls (`portStageRunning`, not a replay,
`portPlayerControlsLive(0)`: the watch and the pause menu closed, Bond
alive, the controls not locked), so the game's own Start opens the watch,
or the pause menu in multiplayer; a leave that finds play not live (an
intro camera, a menu) is dropped. A first version opened the watch in
`bondview2.c`, a strict-tier gallery input; the commit hook refused it, and
the press through the pad leaves that file untouched. `front.c` sets the Home permission
each menu frame (`portTvosAllowHomeMenu`, which sets
`SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` on a change and logs it).
SDL's view keeps every press from UIKit unless text input is on, so the
hint alone never let Menu leave: `sdl2-scene.patch` gains a hunk for
`SDL_uikitview.m` that passes a press of the remote's Menu (press type 5)
to UIKit while the hint is on, with no key for the game, and sends its
release the same way; a press that went to the game ends there whatever
the hint is by then. The patch changes SDL's record, so `tvos_build.py
sdl` rebuilds both SDKs. Exit Game is hidden on tvOS (decision 2: tvOS
apps do not quit themselves): the Files screen neither draws it nor acts
on it. The check: `test_tvos_life.sh` (ROM-free, at every width
`harness_widths.sh` offers, in CI's harness job) with 11 cases, each seen
failing first, and `test_tvos_build.py`'s two patch tests (two files,
both plans named; the pinned archive takes the Menu hunk), seen failing
on the old patch. In the simulator, in Dam at `GE_LOWRES=240` (full size
drew a frame every 6 s): Home during play and a return show the watch
open (in both versions), in the same process, with no frame drawn between `ge: tvos:
background` and `ge: tvos: foreground` and the app at 4.5% CPU while
away; Home during the intro camera returns to the intro with the watch
closed; Menu on the watch stays in the game (B has no page to go back to
there, as on the N64); the Files screen shows no Exit Game. Not shown: Menu
reaching the Home screen. The simulator tool's Menu is a keyboard Escape
(press type 2041, 2000 plus its HID usage), not the remote's Menu; passed
to UIKit in a trial build it did not leave, so the patch counts the
remote's Menu only. The simulator's own remote is in Device Hub, which
needs the owner's approval to drive; the check is left to the owner or
TV-004 on the Apple TV. The task check: the four tvOS trees and both macOS ones link with `0
strong`, both boots `OK: ran 600 frames`, the tests pass, the aarch64 gate
0 failed, narrowing and unprototyped OK, casts and overlays OK. The four
shared files' macOS objects are unchanged (`DISASSEMBLY: NO DIFFERENCE`).
Windows' exe differs (`compare_win32.py`): four objects differ only in
their debug sections, and the new `port_tvos_life.c` adds an object
holding only GCC's 20-byte `.rdata$zzz` ident, which moves the MinGW
runtime's pseudo-relocation calls by 20 bytes (17 bytes of `.text`); no
game code changes.

TV-003 Task 7 (2026-12-09): the rows and boxes tvOS cannot honour. A tvOS
app has one full-screen window, no file manager, no keyboard player and
no way to quit, so `#ifndef GE_TVOS` leaves out of both menus (`front.c`
and `port_watchpages.c`) Display Mode and Resolution (Video), Mute in
Background (Audio) and the Custom Texture Packs page (System), whose only
action is Open Folder; the Custom page is left out whole, since without
the folder it says only where packs would go. What's New loses its Full
List button (`port_whats_new.c`'s sheet action is NULL; the watch's
What's New page has one button fewer, `PW_WHATSNEW_BUTTONS`). Crash
Reporting goes by the build: `scripts/port/sentry.cmake` no longer turns
on `MIDAS_POSIX_CRASH` for tvOS, so there is no reporter, no Crash
Reporting row in either menu and no consent question (decision 6 of the
Apple TV plan), and `CMakeLists.txt` leaves out `GE_SAVE_TRANSFER`. The
keyboard is never a player on tvOS: `input_pc.c`'s assignment ignores
keys and clicks (the simulator's remote keys drive the remote's virtual
controller, Task 5), player 1's view is the pad, and the watch's device
picker starts at the first controller (`firstDevice`, Mouse and Keyboard
not listed when a controller is). Error boxes (decision 3) use SDL's
system alert: `video.c` brackets `portShowErrorBox` and
`portShowErrorBoxChoice` with `portTvosAlertBegin` and
`portTvosAlertEnd` (`port_tvos.m`), which turn on
`SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` for the alert, so the remote
reaches it, and put back the Home permission after. SDL makes the alert
its own window, which the tvOS 27 SDK shows only in a window scene; with
none, the box never showed and the game waited on it. A third hunk in
`sdl2-scene.patch` (`SDL_uikitmessagebox.m`) gives that window the app's
scene, waiting up to 2 s for one. The check: `test_tvos_build.py`'s
patch tests (three files; the pinned archive puts the alert window in the
scene before it is shown), seen failing on the old patch;
`settings_placement.py` and `settings_reset.py` pass unchanged. In the
simulator: the folder's Video, Audio, System and What's New pages and the
watch's Video page show none of the rows; player 1's Input Device reads
Gamepad; the log has no crash or consent line. An error box, forced by a
read-only `GE_DATA_ROOT` (on tvOS the root itself) instead of a scratch
build, showed and was answered with the simulator tool's Return, after
which the game went on to the Rare logo. The remote's own Select on an
alert is left to TV-004, as Task 6's Menu is. The watch's device picker
and its Audio, System and What's New pages were checked by the build
only.

TV-003 Task 8 (2026-12-09): every screen with the remote and with a
controller. The plan's table (in
[apple_tv_tv_003.md](../scripts/port/apple_tv_tv_003.md), Task 8) lists
each screen, how the remote and a controller reach and leave it, and its
result. The remote's walk ran in the app in the simulator through the
simulator tool's remote, with a scratch data root whose `midas.ini` pins
player 1 to the remote: the logos, the Files screen, the mode, mission
and difficulty screens, the briefing, play, the watch's tabs, the abort
and the report, the Options sheets, a bind capture, the on-screen
keyboard, a Yes / No box, the folder's credits and the multiplayer setup.
Three failed and were fixed. The on-screen keyboard's TYPE WITH KEYBOARD
row raised tvOS's own keyboard, which the remote's presses never reach,
so nothing could be typed and neither Select nor Menu left it;
`front.c` leaves the row out on tvOS (`PORT_OSK_ROWS` 5). A Yes / No box
picks by pointing or by the D-pad or C buttons, and the remote has no
D-pad while one swipe moves the crosshair past an answer's small box; on
tvOS a fresh push of the stick left or right steps the answer once
(`portRemoteDlgStep` in `port_remote.c`, called from `portDlgTick`). The
bind rows' help and the capture's hint named Delete and a keyboard; on
tvOS they name no key (`portRemoteHelpFor`, `portRemoteUnbindHint`;
`port_option_help.c` asks `portRemoteHelpFor` first under `GE_TVOS`). A
controller's bind capture has no cancel, but any press adds a bind and
ends it. The controller's walk is the play harness's 29 `input` cases
(the watch's tabs, the pause, the front end, the briefing, the abort,
weapons, walking and firing, strafing and respawns) in the headless
simulator tree, all OK. The device-assign capture, the multiplayer
seating, the cheat menu and the end credits were checked by reading: the
simulator's software GL draws a menu frame in 0.4 s to 5.3 s, so a 10 s
capture is a few frames there. On a sheet one short press of the
simulator's arrow keys moves the crosshair about 2.6 rows; the device's
touch surface is left to TV-004. The check:
`test_remote_layout.sh`'s `tvos_box_steps_on_a_fresh_push` and
`tvos_bind_help_names_no_key`, seen failing first; in the simulator, a
Left on "Reset All Binds?" moved the pick from No to Yes and Select reset
the binds. `port_remote.c`'s Task 8 code is under `GE_TVOS` (the
harness builds it so), as Task 2's scan is, so the other builds' objects
stay as they were: the four tvOS trees and both macOS ones link with `0
strong`, both boots `OK: ran 600 frames`, the tests pass, the aarch64
gate 0 failed, narrowing and unprototyped OK, casts and overlays OK; the
shared files' macOS objects are unchanged (`DISASSEMBLY: NO DIFFERENCE`)
and `compare_win32.py` reports `identical in loaded code and data`.

TV-003 Task 9 (2026-12-09): icons, downloads and the strict-tier
prompts. The weapon icons: tvOS starts no worker process, so
`weapon_cache.cpp` builds them in the game's own process there, as the
browser does. In the simulator the in-process stage made 5 of 38 icons
in 22 s and then gave up on icon 7, whose repeat capture differed; a
second run gave up after 6 s on icon 1. The icon changes from run to
run, so the give-up follows the simulator's software renderer; no cache
is written, the HUD keeps the weapons' names and About says the
preparation failed and will be retried. The device is checked at TV-004.
The downloads (decision 4): `port_tvos_http.m` fetches through
`NSURLSession` (`portTvosHttpGet`: the body streamed to a sink, a
`cancelled` callback polled every 100 ms, Retry-After kept on 429, 502,
503 and 504, the player's reasons "No connection", "Timed out", "Secure
link failed", "Server error N", "File too large" and "Cancelled"), and
`enhanced_fonts_http.cpp` makes it tvOS's `Transport` (with its 1 MiB
cap) and `StreamTransport`, which the Enhanced fonts and the HD textures
use. `test_tvos_http.sh` runs eight cases against a loopback server
(`tvos_http_fixture.py`): the whole body, a redirect, a busy answer with
and without Retry-After, a missing file, a refused sink, a cancel and a
closed port. They pass on macOS, and the same test built for the tvOS
simulator passed there against the same server. The walk in the app (the
Enhanced pack after the player's consent, then HD textures) is not run
yet: it downloads files and consents for the player, which waits for the
owner. About on tvOS is the system alert with one Close button and no
links, its help line no longer promises links (`portRemoteHelpFor`), and
it names the platform tvOS (`portBuildPlatform` under `GE_TVOS`, with a
tvOS case in `test_build_arch.sh`); it had said macOS. The end credits'
skip hint names Play/Pause when player 1's prompts follow the remote
(`portRemoteSkipPrompt`, from `bondview2.c`): in the simulator it read
"Press Play/Pause to Skip" and two presses of Play/Pause skipped the
ending. The About alert first never showed: `W`'s SDL was built before
Task 7's third patch hunk (the alert's window takes the scene), and was
rebuilt from the pinned archive for both SDKs. On `main`:
`port_tvos_http.m` and `.h`, the tests, `port_remote.c`, `port_build_arch.h`
and `CMakeLists.txt`; on `tvos/strict`: `weapon_cache.cpp`,
`enhanced_fonts_http.cpp` and `about.cpp` (inside `__APPLE__ &&
TARGET_OS_TV`) and `bondview2.c` (inside `GE_TVOS && GE_VIDEO`). The
skip prompt's cast drops `const` for the text calls; its line in
`lp64_overlays_reviewed.txt` is on `tvos/strict` with the site. The task
check in `W`: the four tvOS trees and both macOS ones link with `0
strong`, both boots `OK: ran 600 frames`, the tests pass (with
`test_tvos_http.sh` and `test_build_arch.sh`), the aarch64 gate 0 failed,
narrowing and unprototyped OK, casts and overlays OK, and
`compare_win32.py` reports `identical in loaded code and data`. Of the
shared files' macOS objects only `about.cpp`'s differed, because About
compiles in whether the tree is modified (`PORT_BUILD_DIRTY`) and the
check builds the before side from a clean stash; compiled with the same
build-info header, the file before and after the edit gives the same
object.

TV-003 Task 10 (2026-12-09): CI and the hand-over. CI's macOS job runs
`test_tvos_store.sh` and `test_tvos_http.sh`, and every harness through
`macos_harnesses.sh`; the tests job runs `test_remote_layout.sh`. The run
dispatched on `tvos/strict` (51ca04be) failed twice where the Mac's
checks had passed: on the busy macOS runner the HTTP fixture took over
5 s to start (the harness now waits 30 s and stops if the server exits),
and `test_lp64_overlays.py` pins the count of stored-pointer sites, which
the skip prompt's cast raises from 294 to 295 (the pin moves on the
branch with the site). The run dispatched after both fixes (4e1c089)
passed every job but for the gallery's freshness for strict inputs,
which the laptop's regeneration settles. The full task check in `W` at 51ca04be, the four
tvOS trees built from clean: all four and both macOS trees link with `0
strong`, both boots `OK: ran 600 frames`, the tests pass, the
simulator's video mission smoke 20 `PASS` in 856 s, the aarch64 gate 0
failed, narrowing and unprototyped OK, casts and overlays OK, and
`compare_win32.py` identical in loaded code and data both for the
worktree and for `main` b0e16a0 against the branch. Of the four strict
files' macOS objects between `main` and the branch only `about.cpp`'s
differed, by its build stamp, as in Task 9.

TV-003's final review (2026-12-09), by a fresh reviewer over the whole
branch, found no critical issue and five important ones; four were
fixed. A purge of `Library/Caches` while the game ran would have been
mirrored into the store, removing every stored copy: the restore now
leaves a `.store-root` marker in the root, outside the stored set, and a
scan or flush that finds it gone writes the stored files back and
removes nothing (`purge_while_running_restores`,
`purge_before_flush_keeps_copies`). `tvos_build.py` installed outside its
cleanup, never checked for a ROM after a failure, and a killed run left
its staged copy: one `installed()` context now covers the install,
prints any ROM-sized file left after a failure, `stage()` sweeps stale
copies and refuses to pass when one cannot be removed, and SIGTERM
unwinds as an exit (five new tests). Task 5 had built the remote's code
into every platform, so the Windows exe changed: everything but the
layout's `remote` term is now under `GE_TVOS`. The term is still parsed
everywhere, since `tools/gamecontrollerdefault.txt` is shared and an
unknown term would let the remote's layout match any pad, and off tvOS
a layout with the term never matches. macOS's `input_pc.o` is now 9
instructions longer than before TV-003 (255 at the branch's tip) with no
new export, and the Windows exe loses Task 5's three SDL imports. Task 6's
and Task 9's steps that were not fully seen are unticked with what is
open (Task 9's download walk then ran the same day and is ticked). Left to
TV-004: whether the Siri Remote takes player 1 ahead of a
controller on a device (slots fill in arrival order), with Menu reaching
the Home screen, the remote's Select on an alert, the touch surface's
precision, the icon stage, and a purge while the app is suspended.

TV-003 Task 10's laptop list (2026-12-09, the Windows laptop):
`tvos/strict` at dbc71fa already had `main` (cef5e39) merged, so nothing
new was merged. The worktree's own `build_win` built by
`worktree_build.py` (1 min 6 s), and `hand_gallery.py generate` with that
executable: `Changed image cells: 0`, only `inputs_sha256` and
`strict_inputs_sha256` moved, as expected of the branch's edits to
`about.cpp`, `enhanced_fonts_http.cpp`, `weapon_cache.cpp` and
`bondview2.c`, each under a tvOS guard; `hand_gallery.py verify` passed.
The gallery was committed on the branch ("TV-003 Task 10: the laptop's
gallery, tvos/strict lands on main (FORK-123)"), and `main` was
fast-forwarded to it and pushed: that commit is the landing for Task 10
step 3. The 64-bit gate and `compare_win32.py` were not rerun on the
laptop: the Mac ran both on the branch at 51ca04be, CI's run on 4e1c089
passed every job but the gallery's, and the branch since changed only
FORK-123 and this plan's text.

TV-003 Task 10 step 3 (2026-12-09), the Mac's check on `main` at
7409699 (the landing a4c3527 and the download walk's record), in the
main checkout: the four tvOS trees built from clean
(`OK: 705 weak references, 0 strong` headless and device, 702 both video
trees), the simulator's boot and macOS's headless boot `OK: ran 600 frames`,
the host tests and the store, remote, background, HTTP and platform-name
harnesses passing, the simulator's video smoke at 10,000 frames 20 `PASS` in
861 s, the 64-bit gate (395 and 438 files, 0 failed, narrowing and
unprototyped within their allowlists), the casts and overlays checks and the
overlay pin test, `hand_gallery.py verify`, and `compare_win32.py` over the
landing (cef5e39 to 7409699): identical in loaded code and data, only
`.buildid` differing. CI's runs on a4c3527 and 7409699
passed every workflow (native builds, browser build, Bright Builds
checks).

TV-004 planned (2026-12-09), from read-only queries at `main` 0d4940e,
nothing installed on the Apple TV: the Apple TV 4K (AppleTV14,1) runs
tvOS 27.2.1 (24K157), is paired over the local network with Developer
Mode on and its developer disk image services available, so Xcode 27.2
(27B52) can install on it; its display is 3840 x 2160. The Mac's login
keychain has an Apple Development identity, and Xcode an account, but no
profile covers tvOS or this Apple TV. `devicectl` can install, launch
with variables and a console, copy files from the app's container, take a
screenshot and uninstall; it cannot press the remote. Found while
planning: on tvOS the in-process icon stage takes any harness run without
an icon cache, so the plan's Task 3 checks whether the simulator's smoke
played each mission. Its four decisions (how the tvOS profile is made, a
check copy beside the owner's, the 20 missions on the device, the
default resolution if 4K cannot keep 60 frames a second) were accepted
as recommended the same day, and the plan is executed natively.

TV-004 Task 1 (2026-12-09), signing for the Apple TV: `tvos_build.py
profile --device UDID [--check]` builds a small tvOS project kept in
`scripts/port/tvos/profile/` with `xcodebuild -allowProvisioningUpdates
-allowProvisioningDeviceRegistration`, so Xcode registers the Apple TV
and makes a development profile with the account it already has; the
first run registered it and made "tvOS Team Provisioning Profile: *"
(tvOS, wildcard, expiring 2027-12-10), which also serves the check app.
`app --sdk appletvos` no longer refuses: it makes the app from
`build/tvos/video-device` into `build/tvos/app-device`, or with `--check`
the check app `io.github.prizz.iron-sights.check` into
`build/tvos/app-check` (decision 2: automated runs never install or
uninstall the owner's copy, whose saves an uninstall would delete), and
signs it with the one Apple Development identity and the installed
profile `choose_profile` picks (tvOS, the app's identifier or the team's
wildcard, the device listed, not expired; the exact app before a
wildcard, then the latest expiry), embedded with the entitlements it
grants. A staged copy of a signed app is signed again after the ROM goes
in. The team comes from the public certificate's organizational unit.
Nothing secret is read. Both apps pass `codesign --verify --deep
--strict`. The signing is in `tvos_sign.py`, which keeps
`tvos_build.py` under the 628-line limit; `test_tvos_sign.py`'s 17 cases
(profile choice, entitlements, the identity, the device and check apps, a
staged copy removed when signing fails), `test_tvos_build.py`,
`test_tvos_cmake.py`, `test_tvos_sim.py`,
`test_audit_buffers.py` and `test_run_copies.py` pass. No game file
changed, so the trees and smokes were not rerun for this task.

TV-004 Task 2 (2026-12-09), install and the device runner:
`tvos_device.py` wraps `xcrun devicectl` (install, launch with
`DEVICECTL_CHILD_` variables and `--console`, copy from and to the app's
data container, screenshot, uninstall, the list of apps), each call with
a deadline and a `DeviceError` naming the call and the device.
`tvos_build.py install` puts the owner's copy, with the ROM, on the Apple
TV over any earlier one, so its saves stay, and refuses the check app;
`device-run` takes only the check app, launches it with
`GE_TVOS_LOG=device.log` and crash reports sent nowhere, screenshots it,
fetches its log and named root files into `build/tvos/device-run/`
(only its own files there are replaced: the first run, writing
`build/tvos/device/`, emptied TV-001's headless tree of that name, which
was configured again), and
uninstalls it with its data, after a failure too. `GE_TVOS_LOG`, a
harness variable in `port/src/port_tvos.m` called from `main.c` before
the root is chosen (inside `#if defined(GE_TVOS) && defined(GE_VIDEO)`),
appends the game's stderr to that file in the app's `Library/Caches`,
unbuffered. First run on the Apple TV 4K (A15): the ROM read from the
app's bundle, the root in the app's `Library/Caches`, OpenGL ES 3.0
through Metal on the "Apple A15 GPU", a 3840 x 2160 drawable at 60 Hz,
the 38 weapon icons prepared in process in 7,739 ms (the simulator's
stage gives up on a repeat capture), the intro's cast roll drawn at 60
s; the check app uninstalled. The owner's copy is installed on the Apple
TV and stays. `test_tvos_device.py`'s 13 cases pass then (CI runs it). The task check: the
four tvOS trees built (`OK: 705 weak references, 0 strong` headless and
device, 702 both video trees), the boots in the simulator and on macOS
`OK: ran 600 frames`, `test_macos_build.py`, macOS's `main.c` object the
same before and after (`otool -tV`), the 64-bit gate (395 and 438 files,
0 failed, narrowing and unprototyped within their allowlists), the casts
and overlays checks, and `compare_win32.py commits HEAD WORKTREE`:
identical in loaded code and data, only `.buildid` differing.

TV-004 Task 3 (2026-12-09), harness runs reach their stage: the smoke's
verdict is `audit_buffers.mission_verdict`, which now also fails a run
whose log has `ge: icons: preparing in process` ("icon stage took the
run"); `test_audit_buffers.py`'s `IconStageTests` pin it. Rerun on `main`
in the simulator, all 20 missions fail that way: from TV-003 Task 9 on,
the in-process icon stage played first in every smoke run (in the
simulator it gives up after about 6 s), so the simulator's 20 `PASS`
since then did not show each mission played. The fix, on `tvos/strict`:
a scripted run on tvOS skips the icons, as on other platforms, unless it
sets `GE_ICON_STAGE`, `GE_ICON_CACHE_FORCE` or
`GE_ICON_CACHE_BACKGROUND`; from `W` the smoke gave 20 `PASS` with no
icon stage (`port/fast3d/weapon_cache.cpp`, its tvOS branch of
`inProcess`, committed on `tvos/strict`). Until the branch lands, `main`'s simulator smoke fails.

TV-004 Task 4 (2026-12-09 and 10), first look on the device. `device-run
--push FILE` copies a local file into the game's root before launch, so
a drawn case's route and the comparison profile's `midas.ini` reach the
Apple TV (the disk copy wins over the stored one at start). A launch
the Apple TV refuses now ends the run at once and says why: one that is
asleep refuses every launch ("System is asleep - foreground app launch
forbidden"), and the run says to wake it with its remote; no devicectl
command wakes it. The screenshot is taken only while the app still runs,
since once it ends the screen is the owner's Home screen.
`test_tvos_device.py` has 17 cases (push before launch, the asleep
refusal named, no screenshot after a refusal or after the app ended).
On the device (2026-12-10), the icon stage with no harness variables
and 120 s: `ge: icons: prepared 38/38`, `cache write complete`, ready
after 7,704 ms, then the intro's gunbarrel on the screen; with
`midas.ini`'s defaults the render thread runs (`auto; tickhz=120`), and
the audio queue never ran dry (59 frames over its cap dropped in 10 s).
The writable folders, probed by a scratch app signed as the check app:
`Documents` refuses a write and `Library/Application Support` refuses
its folder; `Library/Preferences`, `Library/Caches` and `tmp` take a
file written, read back and deleted (`apple_tv_storage_research.md`'s
table). The game builds on none of the three beyond Caches: Preferences
is the defaults' own folder and its purging is not documented. An app
with no scene manifest never reaches `didFinishLaunching` on tvOS 27, so
the probe ran from `main()`; the game keeps SDL's scene manifest.
The nine cases TV-002 Task 6 found drawn wrong near the camera in the
simulator (Surface, Surface 2, Streets, the walk, Bunker 2, Silo, Depot,
Train, Temple with four players), each played on the Apple TV with its
route and the comparison profile's `midas.ini` pushed, picture 1200
read beside the macOS comparison build's: each the same view, the near
geometry drawn whole (the trees in both Surfaces, Streets' column, the
walk's water, Bunker 2's wall, the crate and ceiling, all four Temple
views), none of the simulator's flat wedges or black bands; the wider
16:9 view at 3840 x 2160 and the GPU's sampling differ, as expected. So
the fault is the simulator's, not the game's or the Apple TV's. A
first try had the Siri Remote attached: the game took it as player 1's
controller and, with no pad pressed during the intro, gave player 1 to
keyboard and mouse, so the route's pad records led elsewhere (Streets'
picture 1200 looked down the street). `device-run` now hides the Remote
from a run that replays a route (`GE_INPUTPLAY`), as the simulator's
runs hide their controller (`tvos_sim.CHILD_DEFAULTS`,
`SDL_JOYSTICK_MFI=0`), unless the run sets `SDL_JOYSTICK_MFI` itself;
`test_tvos_device.py` has 20 cases. A drawn case runs in lockstep, one
frame a field, so on the Apple TV it plays slower than real time when a
4K frame takes longer than 1/60 s (the owner saw it at about half speed);
Task 6 measures the frame time of real-time play. The task check: the
three test files pass (40, 20 and 29 cases); the run with no harness
variables (from `W`'s check app, 120 s) printed `GL: renderer: Apple A15
GPU`, saved its screenshot and ended `uninstalled; no check app left`;
TV-003's check was not rerun, as no C, C++ or build file changed since
Task 3's.

TV-004 Task 5 (2026-12-10), storage on the device. The store logs `ge:
store: the system warned at its limit (N bytes stored)` when tvOS posts
`NSUserDefaultsSizeLimitExceededNotification` (at 512 KB; it ends the
app at 1 MB), and `portTvosStoreLimitWarned()` reports it; the observer
is registered once from `portTvosStoreRestore`, replacing the log-only
one `portTvosStoreStart` had. For checks only, `GE_TVOS_PURGE=start`
removes the stored files and the store's marker from the root before
the restore at start, and `GE_TVOS_PURGE=resume` does so when the scene
returns to the foreground (`portTvosStoreForeground`, called from the
scene delegate's `sceneWillEnterForeground:`), as tvOS emptying
`Library/Caches` while the app was away would; the next scan finds the
marker gone and restores them. The purge takes only what the store
keeps: the bundle's default files are read at boot and copied again by
a real start. `test_tvos_store.m` has `limit_notification_is_logged`,
`purge_on_resume_restores`, `purge_at_start_restores` and
`foreground_without_purge_keeps_files`. `tvos_build.py check-storage
--device UDID` with an Apple TV's UDID (8-16 hex digits; a simulator's
has the 8-4-4-4-12 form) runs `tvos_device_storage.py` (new, beside
`tvos_build.py`, which is near the file-length limit): the check app
600 frames, then again with the marker pushed, then with
`GE_TVOS_PURGE=start`, then with `GE_TVOS_PURGE=resume` while Settings
(`com.apple.TVSettings`) is brought over it and the check app back
(`tvos_device.activate`, a launch without `--terminate-existing`); it
fails when the marker does not come back, when a purge restored
nothing, or on the limit warning. `device_run` and the storage check
share `check_app`, which installs the check app and uninstalls it after
a failure too. Its tests are `test_tvos_device_storage.py` (new, 8
cases, in CI's tests job beside the others; `test_tvos_build.py` keeps
40 under the file-length limit); `test_tvos_device.py` has 21. On the
Apple TV: `OK: restored 3 files (purge at start); the store
holds 2619 bytes`, `OK: restored 5 files (purge on resuming)` (the log:
`background`, `GE_TVOS_PURGE=resume removed 5 files`, `foreground`, `the
root was emptied; restored 5 files`), no limit warning, the check app
uninstalled. The task check: the tvOS video trees (simulator and Apple
TV) built (`OK: 702 weak references, 0 strong`); `test_tvos_store.sh`
`PASS`; the simulator's `check-storage` `OK: restored 2 files`, the
simulator left shut down. The 64-bit gate, the Windows comparison and the
macOS objects were not rerun: only the tvOS video trees compile the
changed files (`port_tvos_store.m`, `port_tvos.m`).

TV-004 Task 6 (2026-12-10), frame time and the 20 missions on the Apple
TV. `tvos_build.py device-bench --rom ROM --device UDID [--lowres 0|1080]
[--repeats 3]` and `device-smoke` install the check app once, run
`tvos_device_bench.py` (new) and uninstall it after a failure too
(`on_apple_tv`, shared with the storage check). The bench runs each of
`cradle-fight`, `dam-walk` and `temple-4p` as `bench.py` does: its route
and `bench_plan.ini_text` with `low_res` pushed into the game's root,
`bench_plan.run_env` without `GE_ROM` and `GE_WINDOW` (the bundle's ROM,
the television's screen), the route replayed with `GE_INPUTPLAY` (the
plan's `GE_INPUTREC` records), the Remote hidden, and `bench.csv` fetched
and read by `bench_metrics`. The smoke runs the 20 missions 10,000 frames
each with the simulator smoke's variables, each with its own log, judged
by `audit_buffers.mission_verdict`. Its tests are
`test_tvos_device_bench.py` (new, 7 cases, in CI's tests job);
`tvos_build.py`'s docstring was condensed to keep it at the file-length
limit. Both ran with `W`'s check app, which has the icon stage fix.

On the Apple TV 4K (A15, 3840 x 2160, presenting at the screen's 60 Hz
whatever `vsync` says), the median of three runs each (frame time median /
99th percentile / frames over 16.7 ms of 3,600):

| Scenario | `low_res=0` (4K) | `low_res=1080` |
|---|---|---|
| `cradle-fight` | 47.5 / 66.8 ms / 3,600 | 17.1 / 42.0 ms / 2,567 |
| `dam-walk` | 62.8 / 67.4 ms / 3,599 | 16.9 / 33.9 ms / 2,392 |
| `temple-4p` | 109.1 / 133.4 ms / 3,600 | 30.1 / 39.7 ms / 3,598 |

Runs of one scenario agreed within a few percent at 1080 (4K's `dam-walk`
ran 50 to 67 ms). A single-player frame at 1080 lands on the refresh, so
the 16.7 ms count also takes frames a hair over it; a further run of each
counted frames over 20 ms, a refresh truly missed: 7.1 % in `dam-walk`
(2.9 % over 33.4 ms) and 36.4 % in `cradle-fight` (13.2 % over 33.4 ms).
Decision 4's rule (1080 under 1 % over 16.7 ms in every scenario) was
not met, so the choice went back to the owner, who chose 1080 (owner
decision, 2026-12-10): on tvOS `[display] low_res` defaults to 1080
(`port/src/video.c`, under `GE_TVOS`; levels drawn at 1080 lines and
scaled to 4K, the menus native), still settable in `midas.ini`, and
Reset Settings returns it there; `tools/midas_ini_help.txt` says so. The
Resolution row stays hidden. A fresh install on the Apple TV logged `ge:
video: config: ... low_res=1080`; the other builds compile the
unchanged `0`, so the 64-bit gate and the Windows comparison were not
rerun. `device-smoke`: 20 of 20 `PASS` in 1,703 s. The task check: the
four tvOS tool test files pass (40, 21, 8 and 7 cases); no C, C++ or
build file changed.

TV-004 Task 7 (2026-12-10), the owner's session at the television, in
progress. Step 1: the owner played Dam to its end with the DualSense
before the session; the watch and its prompts were still to be
confirmed. Found at the start: a copy installed before decision 4 keeps
`low_res=0`, which its `midas.ini` saved at its first run, so it draws
levels at 4K until Video's Reset This Page (recorded; no migration made
yet). With the DualSense waking after the remote, the remote kept
player 1 (step 5). Step 2, the remote, found three faults, each fixed and
tried by the owner on the television:

- A light touch on the touch surface selected in menus and fired in a
  mission: SDL turns each touch into a left mouse click
  (`SDL_touch.c`'s touch-to-mouse), which the menus and the fire bind
  read, and the intro's guess then named player 1 keyboard and mouse.
  `portInputInit` sets `SDL_HINT_TOUCH_MOUSE_EVENTS` to `0` on tvOS
  (`port/src/input_pc.c`), so only a click selects or fires.
- The clickpad's ring did nothing. A logged run showed the second-
  generation remote's SDL map (`a:b1,b:b2,x:b3,dpup:b7,dpdown:b4,
  dpleft:b5,dpright:b6,leftx:a4,lefty:a5~`): a ring press is its d-pad
  and also raw button 0, which the map leaves out, and only the centre
  click is `a`. The owner asked for the ring as the N64's C buttons:
  the Apple Remote layout binds `c_up=dpup`, `c_down=dpdown`,
  `c_left=dpleft` and `c_right=dpright` (`tools/gamecontrollerdefault.txt`),
  so in play it looks up and down and sidesteps and on the watch it
  turns pages and moves through rows, as the watch reads C. The menu
  pointer reads only the stick, so `frontUpdateControlStickPosition`
  (`src/game/front.c`, under `GE_TVOS`) takes the ring's push from
  `portInputRemoteRingP1` (`input_pc.c`), worked out by
  `portRemoteRingPointer` (`port/src/port_remote.c`, 60 of the 70 a
  stick may give). `portRemoteButtonName` names the ring Clickpad Up,
  Down, Left and Right.
- The new layout never reached the television: the root's copy of
  `gamecontrollerdefault.txt` was made at the first run and kept, by
  MAC-003's rule that a player may edit the controller files (FORK-093).
  No player reaches the root on an Apple TV, so on tvOS both controller
  files are refreshed when an update's bytes differ, as the ini help and
  the shader list are (`port/src/port_macos_data.c`); a saved layout
  lives in its own file. The next launch logged `ge: root: 1 default
  file(s) copied` and the copy taken from the device had the new line.

With these the owner walked step 2 with the remote alone (the controller
off): the Files screen, a mission moved with the touch surface, looked
and sidestepped with the ring and fired with the centre click, the
watch opened with Play/Pause and worked with the ring, and every screen
left with Menu; all worked. The owner then found the remote given no
Auto-Aim: with no pad press during the intro, the intro's guess makes
keyboard and mouse player 1, and `portMouseBlocksAutoAim`
(`port/src/video.c`) takes Auto-Aim from a mouse player unless Mouse
Auto Aim is on. An Apple TV has no mouse player, so on tvOS it never
blocks Auto-Aim, on every install whatever that setting saved (a new
default would not have reached a copy that saved `mouse_auto_aim=0`);
the Mouse Auto Aim row stays and does nothing there, which
`tools/midas_ini_help.txt` says. The owner confirmed Auto-Aim with the
remote on the television; the macOS tree's `video.c` was compiled to
check the other branch.

Step 3: Menu went to the Home screen from the idle Files screen and from
the title, and the game came back where it was each time (`ge: tvos:
background` and `foreground`); in a mission Menu stayed in the game.
Step 4: the owner's copy launched with `GE_DATA_ROOT=/System` (an
absolute root starts no store, so the saves were safe) showed the
settings box, and the remote's Select closed it; the game carried on.

Step 5 found a fault: the remote, always connected first, held player 1,
and a DualSense woken after the intro became player 2, which no menu
answers, so its presses did nothing. The owner chose (2026-12-10) that a
controller takes player 1 from the remote when it connects: on a
hotplug, `inputTvosPlayer1` (`port/src/input_pc.c`, under `GE_TVOS`)
asks `portRemoteP1Taker` (`port/src/port_remote.c`) and moves a
controller that arrives while the remote holds player 1 into slot 0
through the intro claim's pass 0, the remote taking the first free slot;
when player 1 is left empty the remote takes it back. An explicit `pad1=`
pin keeps player 1. The final review (Task 8) found two holes, fixed the
same day: a remote press during the intro could still claim player 1
back from the controller, so a controller taking player 1 now settles the
intro's claim; and with two controllers the remote kept player 2, the
second controller becoming player 3. `portRemoteP1Taker` became
`portRemoteYieldTo`, by which an arriving controller swaps slots with the
remote whenever the remote holds a lower one (closing both and reopening
each in the other's slot), and `portRemoteP1Refill`, by which an empty
player 1 goes to another controller before the remote; slots pinned with
`padN=` keep their pads. On the television, before those fixes: with the DualSense on at launch
it took player 1, with it turned off the remote took player 1 back, and
woken again it took player 1 (`'DualSense Wireless Controller' takes
player 1 (the Apple TV's remote yields it to a controller)`).

Step 6: in a mission the owner went to the Home screen for 649 s; the
game came back with the watch open and the mission there (`ge: tvos:
background` and `foreground`, the waiting frame 648,854 ms), and the
sound resumed (`the device is consuming audio again`). Step 7: the
Enhanced pack was already installed from an earlier run (`ge: enhanced
fonts: 186 of 186 files installed`); its sheet and the style switch were
not reported this time. HD Textures downloaded with the remote's Select
(`hd: 1039 textures ... from the HD download`), and Dam drew with it,
the owner seeing sharper textures; its prefetch read 115 of 115 images
(60 MB) in 299 ms. Not as planned: two `ge: late load` lines in Dam
with the pack, HD uploads of 10.3 ms (512 x 512, tick 476) and 8.7 ms
(960 x 960, tick 537), and four on the title and file screens (stage
90), among them a 34.6 ms model; recorded for TV-004's close, not fixed
here. Step 1's prompts naming the DualSense's buttons were not
confirmed.

The ring's pointer call in `front.c` is compiled only with `GE_VIDEO` as
well as `GE_TVOS`, as the other remote calls are: Task 8's check found
the headless tvOS trees, which have no `input_pc.c`, failing their link
check on `portInputRemoteRingP1` (fixed 2026-12-10; both then
`OK: 705 weak references, 0 strong`).

The owner also asked whether ADS already slows a controller's look: it
does, as inherited, since look speed scales by the field of view over
the base one (`sub_GAME_7F07FF74`, `src/game/bondview2.c`) and ADS
narrows the view by the weapon's `portAdsWeaponFovScale` (0.75 for most
guns, 0.875 the grenade launcher, 1.0 the shotguns and rocket
launcher, 0.9 with two guns). FORK-126's ADS Sensitivity multiplies the
stick on top of that slower base.

The checks: `test_remote_layout.sh` (the ring's binds and pointer push, and
player 1's hand-over, each tested red, then green) and `test_macos_host.sh`, which now also builds
`test_macos_defaults.c` with `GE_TVOS` (an update's layouts replace the
root's, red, then green); the device tree built. The changed C is under
`GE_TVOS` or in files only Apple builds compile, so the 64-bit gate was
not rerun.

The weapon icons' first run, off screen (2026-12-10, on
`tvos/icon-stage-overlay`; FORK-019 has the design and the shared code).
On a fresh install the in-process icon stage showed every gun on black,
white, black and white for about 8 seconds. Now the renderer blanks the
window while the stage runs, a native view (`port_tvos_progress.m`) says
"Preparing weapon icons N/38" over a bar, the game reads no input under
it, and the remote's Menu reaches the Home screen meanwhile. In the
simulator (whose software renderer fails the stage on a repeat capture,
as at TV-003): at 8 s the screenshot showed the black screen, "Preparing
weapon icons 0/38" and the bar; the log had `Menu goes to the Home
screen` and `icon progress shown`; the stage failed at icon 1 after
6.4 s, and in a 240 s run `icon progress hidden` followed the fade and
the intro's Rareware logo was on the screen. A 90 s run ended still
fading (frames of 0.3 to 9 s there); a run of `main` at `baa8deb8`
(23:07, before this change) also ended in Dam after its stage failed,
so the simulator needs the longer run. A
first run clashed with another session's launch on the same simulator
and went to the background; it was repeated. The simulator, device and
macOS trees build; `test_tvos_build.py`, `test_tvos_cmake.py`,
`test_tvos_guards.py`, `test_audit_buffers.py`, `test_tvos_life.sh` and
`test_icon_progress.sh` pass; the macOS tree's 64-bit gate (435 files)
and narrowing check pass.
On the Apple TV (2026-12-11, `tvos_build.py device-run`, the check app
installed fresh and removed after each run; the render thread was on):
at 4 s the screenshot showed "Preparing weapon icons 12/38" with the bar
a third full; a 60 s run made 38/38 in 7,632 ms, wrote the cache, hid
the screen and was in the intro's credits at 60 s. The owner watched:
no flicker, and presses during the stage did nothing; they heard Dam's
music near the stage's end, now muted to the title (FORK-019).

TV-004 Task 8 (2026-12-10 and 11), the close. The full task check, from
TV-001's to TV-004's, ran on `main` at baa8deb8 and on `tvos/strict` at
c9777a1c (macOS in task-owned trees under `build/mac-check`). On the branch
every step passed: the four tvOS trees (`OK: 705 weak references, 0
strong` headless and device, 702 both video trees), the simulator's and
macOS's boots (`OK: ran 600 frames`), the simulator's video smoke at
10,000 frames in 875 s, macOS's at 1,800 frames, the 64-bit gate in the
aarch64 container, the tvOS, store, remote-layout, build, device and audit
tests, the simulator run (its first try timed out on the screenshot, as
another session's run had started on the same simulator; alone it passed,
its 90 s picture Dam with the rifle and hand at the hip), the storage
check, and a 60 s run of the check app on the Apple TV, uninstalled after.
On `main` three steps failed, each understood: the headless trees' link
(`portInputRemoteRingP1`, fixed in 66a2b12a; the branch's run, taken
after, links) and the simulator's mission smoke (`icon stage took the
run` in every mission: the skip, 76c7d24b, is on the branch only).
`compare_win32.py` was left out: the range holds deliberate Windows
changes. CI on `main` passed at baa8deb8 after two fixes: that link, and
the comparison profile lacking Look and ADS Sensitivity (FORK-126).

The final review (one fresh reviewer over c348d379..800dda48) found no
critical fault and three important ones. Two are fixed: a remote press
during the intro could claim player 1 back from a controller, and with
two controllers the remote kept player 2 (Task 7's step 5 above). The
third, Hip-Fire Arms on by default owing its benchmark, profile and gallery
(FORK-075), is the laptop's. Its six minor findings were fixed the same
day, at the owner's request. `tvos_sign.profile_problem` refuses a
profile whose `DeveloperCertificates` do not include the signing
identity's certificate (matched by SHA-1; the installed wildcard profile
still signs both apps). The check app's cleanup is
`tvos_device.remove_check_app`, which `tvos_build.check_app` calls: a
devicectl failure there now says the check app may still be installed
with its ROM, and to uninstall it (the move keeps `tvos_build.py` under
the line limit). Mouse Auto-Aim's row is left out of both menus on tvOS
(`#ifndef GE_TVOS` in `front.c` and `port_watchpages.c`), where
`portMouseBlocksAutoAim` never takes Auto-Aim; its midas.ini key stays.
`test_tvos_menu_rows.py` (new, in CI) reads both menus' tables as the
tvOS build and the others compile them, and checks that row and the
display mode rows. `video.c`'s comment on `low_res` now says the 3D
Resolution row still offers every choice on tvOS; only the window
Resolution row is hidden. The two font-download findings (a round's
busy answers waiting only for the first Retry-After, and a file served
beside a busy answer resetting the backoff; a Windows failure or cancel
told only after WinHTTP's blocking reads end) are fixed in FORK-052, on
`tvos/strict`, since they are under `port/fast3d/`. Each fix had its
test fail first; `test_tvos_sign.py` (18 cases), `test_tvos_device.py`
(22), `test_tvos_build.py`, `test_tvos_device_storage.py` and
`test_tvos_menu_rows.py` (5) pass. At the
television (2026-12-11), the build at d5410883, made fresh with `app
--sdk appletvos` (`install` takes `build/tvos/app-device`, which a check
of the check app does not remake; an earlier try ran the bundle from
22:33 and tested nothing), logged the DualSense taking player 1 at launch
and no intro claim when the owner pressed the remote's clickpad during
the intro; the DualSense stayed player 1. Two controllers at once are not
yet seen on the device.

TV-004 Task 8's laptop list (2026-12-11, the Windows laptop): `main`
merged into `tvos/strict` (3e7fea2, with the branch's 38afadc font-download
fixes and `main`'s e9a1244), the worktree's own `build_win` built by
`worktree_build.py`, and `hand_gallery.py generate` with that executable:
`Changed image cells: 0`, weapon icons included, only `inputs_sha256` and
`strict_inputs_sha256` moved; `hand_gallery.py verify` passed, and again
after the benchmark switch below. Hip-Fire Arms' benchmark and profile
are in FORK-075: the plan's `GE_SPAWNWEAPON=rcp90` never put an SMG in
hand, so `GE_BENCH_WEAPON` (FORK-085) was added and the setting measured
off against on with the ZMG: about 0.4 to 0.6 ms a frame, recorded as
the feature's price. The 64-bit gate (x86_64 container: gate, gate-video,
gate-mingw; narrowing, unprototyped, pointer types) and `lp64_casts.py`,
`lp64_overlays.py` were run for the switch's C. The gallery was committed
on the branch ("TV-004 Task 8: the laptop's gallery and Hip-Fire Arms'
benchmark, tvos/strict lands on main (FORK-123)"), and `main` was
fast-forwarded to it and pushed: that commit is the landing for Task 8
step 3.

TV-004 Task 8 step 3 (2026-12-11, the Mac): the full task check on
`main` at d52bf4d8 (the landing cafb26bf and two later commits that touch
no tvOS file), from clean tvOS trees and task-owned macOS trees under
`build/mac-check`, every step passing. The four tvOS trees: `OK: 705
weak references, 0 strong` headless and device, 702 both video trees;
the simulator's and macOS's boots `OK: ran 600 frames`; the simulator's
video smoke 20 `PASS` at 10,000 frames in 876 s (no run taken by the
icon stage, as on `main` it now has the branch's skip) and macOS's 20
`PASS` at 1,800 frames in 151 s; `test_macos_build.py`,
`test_tvos_cmake.py` (11), `test_tvos_store.sh`,
`test_remote_layout.sh` (both widths), `test_tvos_build.py`,
`test_tvos_device.py` (22), `test_tvos_sign.py` (18),
`test_tvos_device_storage.py`, `test_tvos_menu_rows.py` (5) and
`test_audit_buffers.py` (29); the simulator run (the ROM read from
`IronSights.app/Data/rom.z64`, the root in the app's
`Library/Caches/Iron Sights/`, its 90 s screenshot at 3840 x 2160) and
`check-storage` (`OK: restored 3 files`); the check app on the Apple TV
for 60 s (`GL: renderer: Apple A15 GPU`, the intro's credits drawn in its
screenshot) ending `uninstalled; no check app left`, `devicectl device
info apps` then listing only the owner's copy; the simulator shut down
as found. The 64-bit gate in the aarch64 container (398 and 442 files, 0
failed; 0 narrowings and 3 unprototyped calls, all allowed), the 24
truncating casts and 1,662 overlay sites all allowed or reviewed.
`compare_win32.py` was left out, as at step 1: the landing holds
deliberate Windows changes (the font download, Hip-Fire Arms on by
default). CI on `main` passed every job at cafb26bf, the landing. TV-004
is done; two things are still to see at the television, for the owner's
next session there: two controllers at once, and a fresh install's icon
stage silent until the title.

TV-005 Task 1 (2026-12-11): `scripts/port/rom_leak.py` (new) holds what a
ROM is, moved out of `tvos_build.py`: a file of a cartridge's size (12
MiB, any name or byte order) or with a region's SHA-1 (`ge007.*.sha1`).
`rom_leak.py scan PATH...` hashes every file under its paths, opening
zips, tars (plain, gzip, bzip2, xz), disk images (`hdiutil`, read-only,
macOS only) and type-2 AppImages (`unsquashfs` at the payload after the
ELF runtime's section table), recursively to depth 6, by name or by
magic. A file that looks like an archive it cannot open (a `.7z`, a
`.deb`, a disk image off macOS, an AppImage without squashfs-tools) fails
the scan naming it, as do a missing path and a scan of no files; it
prints `OK: no ROM in N files` or each `ROM:` and `NOT SCANNED:` line
and exits 1. `tvos_build.refuse_rom` is now that scan of the bundle, so
an app with an unopenable package is refused too. Every file is hashed,
not only ROM-sized ones (as `refuse_rom` did): a ROM is always
ROM-sized, but hashing all keeps the hash test meaningful, at about 0.5 s
for the tvOS app and the macOS disk image together. `test_rom_leak.py`
(new, 14 cases, in CI's host tests) passes on the Mac with the AppImage
case skipped, and in the `midas-linux-release` image (which has
squashfs-tools) with the disk image case skipped; `test_tvos_build.py`
(40) passes unchanged. Scans of `build/tvos/app`, `app-device`,
`app-check` (28 files) and `build/mac/dist` with its disk image (50 with
the app) print `OK`; a zip holding a copy of the US ROM under another
name failed, naming `pkg.zip!pkg/Data/game.bin` (the copy deleted after).
`hdiutil` warns on macOS 27 that `attach -mountpoint` is deprecated in
favour of `diskutil image attach`; it still works, and is kept as the
form CI's older macOS 26 runner is sure to have.

TV-005 Task 2 (2026-12-11): `scripts/port/tvos_no_rom.py` (new) checks
that the tvOS game with no ROM stops by name in the simulator, as
`macos_no_rom.sh` does on the Mac: `GE_ROM` left out, `GE_NOINPUT=1`,
`GE_NOMSGBOX=1` and crash reports sent nowhere. The headless build is
copied into an empty folder first, since spawned in place it makes its
`Data` folder beside the build (seen on the first try), and must exit 3
logging `ge: romdata: NO ROM`; the app is installed, launched with
`simctl launch --console-pty`, must log the line and end within 90 s,
and is terminated and uninstalled after, a failure too. `simctl launch`
returned 0 when the app had exited 3, so the app's status is not judged.
It boots the simulator if it is off and shuts down one it booted. Both
printed `OK: stopped without a ROM` in 13 s, the simulator left shut
down. `tvos_sim_testkit.py`'s stand-in `xcrun` now records `simctl
install`, `launch`, `terminate` and `uninstall`, a launch printing
`FAKE_LAUNCH_OUTPUT` and exiting `FAKE_LAUNCH_EXIT`; `test_tvos_no_rom.py`
(new, 6 cases) uses it, and its other users (`test_tvos_sim.py`,
`test_lp64_boot.py`, `test_audit_buffers.py`, `test_lp64_equiv.py`,
`test_lp64_equiv_pictures.py`) pass unchanged. The game's no-ROM
message on tvOS tells the player to install again with
`tvos_build.py run --rom`, which is the simulator's command; the device's
is `install` (for the guide, Task 4).

TV-005 Task 3 (2026-12-11): CI's `macos-arm64-tests` makes the tvOS
simulator app from its video tree (`tvos_build.py app --sdk
appletvsimulator`), scans it with `rom_leak.py`, and runs
`tvos_no_rom.py` on the headless build and the app in a booted
simulator; nothing is uploaded for tvOS. The runner identification step
now lists the simulator runtimes: `macos-26` has tvOS 26.2, 26.4 and 26.5
(with Xcode 26.6), so the simulator check runs on every push (decision
1). Each job that keeps a player package scans exactly what it uploads,
just before the upload (decision 2): the two Windows jobs `dist`, the two
Linux jobs their tarball, AppImage, Steam Deck zip, checksums and build
record inside their release image (which has squashfs-tools), and the
macOS job its unsigned and, on `main`, signed disk image with their
records; a ROM there fails the job and so holds back `publish`.
`test_rom_leak.py` also runs in the macOS job's host tests, where its
disk image case runs, and `test_tvos_no_rom.py` in the host tests. A
dispatch of the change on a branch (run 48845227687) passed the macOS
job: the app scanned `OK: no ROM in 8 files` and both stops `OK` in about
1.5 minutes. The package jobs and `publish` run only for `main`, so no
branch dispatch can run the package scans, and the planned red dispatch
(a 12 MiB file in the Windows `dist`, run 48845232858) never reached its
job; the scans are first run by `main`'s own run after this commit, and
the scanner's failure is shown by `test_rom_leak.py` and the zipped-ROM
check of Task 1. Both runs' `macos-arm64-oldest` and the red run's
`macos-arm64-tests` were cancelled after 15 minutes without a step, as
on e9a1244e: no runner was given in time.

TV-005 Task 4 (2026-12-11): `scripts/port/tvos.md` (new) is the
builder's guide, in `macos.md`'s order: where it has run, what a builder
needs (a Mac on Apple silicon with Xcode, an Apple account with a team in
Xcode, the Apple TV paired and in Developer Mode, their own ROM), the
build (`sdl`, the device video tree, `profile`, `app`), install and
update (installing over keeps the saves; deleting the app deletes them;
renewing the profile), where the data is (the caches folder and the
preferences store, with what survives an update, a purge and a
deletion), playing (the remote's layout, Menu and the Home screen, what
tvOS hides, `low_res` 1080), the simulator and the device checks, the ROM
(`rom_leak.py`), and what it lacks. It says only what a check ran: the
free account's seven-day profiles and a `Release` build are named as
untried. `README.md`'s Apple TV paragraph links the guide; its
generated "Coming soon" badge and the release notes' button are left as
they are for the owner to decide at TV-005's close.
`tvos_build.py`'s docstring points to the guide.

TV-005 Task 5 (2026-12-11): a second checkout from the guide alone. A
fresh agent, given only a clean clone of `main` at 495cd818, the guide,
the ROM's path and the Apple TV's UDID (and SDL2's archive placed in the
clone, so no download), built and installed the app over the owner's
copy (decision 3) with every command passing at the first try and no
macOS prompt: `sdl` 15 s, the device video tree 6 s on 16 cores (`OK:
702 weak references, 0 strong`), `profile` 4 s, `app` 3 s, `install`
2 s, and the app listed on the Apple TV. It reported ten gaps in the
guide, all fixed: how to check a ROM, which row of `devicectl list
devices` holds the UDID, quoting the ROM's path, the three expected build
warnings, what `app` checks and that it prints nothing when they pass,
`app --device`, how the team is chosen, telling builds apart (the
version is always 1.0 (1); About / Build Info shows the commit), what an
update reruns, and where `sdl` puts its download. A second pass over the
changed steps answered all ten and found four smaller gaps (byte-swapped
dumps, several identities, `profile` on update, the installed-app check's
empty output), also fixed. The clone was deleted.

TV-005 Task 6 (2026-12-11), the close. Verification 7: `compare_win32.py
commits 8cbdcc99 ce12c7ce` built both 32-bit Windows executables (63 s,
60 s): `identical in loaded code and data`. macOS's whole check, in the
task-owned tree `build/mac-check` at ce12c7ce: `OK: 705 weak references, 0
strong`, the gate `401 files compiled, 0 failed`, `OK: 33 narrowings in
19 files, all allowed`, `OK: ran 600 frames`, 20 missions PASS,
`macos_harnesses: 60 passed, 2 skipped by name, 0 failed`, and
`macos_no_rom: OK (exit 3, ...)`. The build printed two warnings that
predate TV-005: the null character in `port_mission_record_card.c:344`
(FORK-093 notes it) and the linker reducing `__DATA,__common`'s
alignment. The 64-bit gate in the aarch64 container over `build/lp64/gate`
and `gate-video` (`442 files compiled, 0 failed` for the video tree, `OK:
0 narrowings`, `OK: 3 unprototyped calls in 3 files, all allowed`),
`lp64_casts.py check` (`OK: 24 truncating casts in 11 files, all
allowed`) and `lp64_overlays.py check --no-defects` passed. Verification
6: `test_rom_leak.py` (14, the disk image case run), `test_tvos_build.py`
(40, among them the refusal of a ROM-sized file and of a ROM's hash in
an app) and `test_tvos_no_rom.py` (6) pass on the Mac. On `main` the
package jobs' scans passed in their first run (0f276232, run
48851450497): Windows `OK: no ROM in 25 files`, Windows x64 24, Linux
1,216 and Linux x86_64 1,132 (inside their tarball, AppImage and Steam
Deck zip), the macOS job's unsigned package 23 and signed 24, and the
simulator app 8, with both no-ROM stops `OK`. That run's
`macos-arm64-oldest` waited for a `macos-15` runner after every other job,
`publish` among them, had passed; it was cancelled, and the job removed
at the owner's word (FORK-093). CI on `main` passed at d5ac18c4 (run
48857123905). `tvos/strict` holds no commit beyond `main`, so the laptop
has nothing of TV-005's. Still to see at the owner's next session at the
television, from TV-004: two controllers at once, and a fresh install's
icon stage silent until the title.

TV-005's final review (one fresh reviewer over 8cbdcc99..2e782f9a) found
no critical fault and four important ones, all fixed. `rom_leak.py` now
fails an archive or a folder given to it that holds no files, though
other files in the scan pass (an empty disk image mount or AppImage
extraction had passed beside a package's records). In a folder given to
the scan it follows a link out of the folder, as `upload-artifact`
does: a link to a file is scanned as that file under the link's name, a
link to a folder outside or to nothing fails; links inside a package
(a disk image's `/Applications`) are still skipped (5 tests).
`tvos_no_rom.check_app` installs inside its cleanup and reuses
`tvos_build.end_app` and `wait_uninstalled`, so an app is never left
from a timed-out install, and a shutdown straight after the uninstall
cannot bring it back (2 tests; the fake `xcrun` answers
`get_app_container` and can fail an install). The real check in the
simulator passed again in 43 s and left it shut down. README's Apple TV
paragraph no longer says the work is unfinished; the "coming soon"
buttons and a What's New line for the guide are listed in the Apple TV
plan as the owner's to decide. Six minor findings were recorded, not
fixed. The owner decided both the same day: the Apple TV buttons now open the
guide and say a Mac and an Apple developer account are needed, and
What's New has a line for the Apple TV (FORK-124).

TV-006 (2026-12-12, at the owner's request, after the plan was done):
HDR Output on the Apple TV. The plan's non-goal "HDR" was lifted by the
owner for it, and its decisions 8 (the game asks the television for an
HDR mode) and 9 (highlights are taken to reach a fixed 4 times white)
are the owner's of that day. What it is, why it is not the Mac's route,
the probe on the Apple TV and every measurement are in
[FORK-082](FORK-082.md) under "HDR Output on Apple TV". For this entry:
the tvOS build now shows the Graphics rows HDR Output and HDR Brightness
(tvOS 26 or later; before that the row says it is unavailable); the app
links IOSurface, AVKit and CoreMedia as well; `port/src/port_tvos_hdr.m`
is its sixth Objective-C file; and `tvos_build.py device-bench` and
`device-smoke` take `--ini K=V`, a `[display]` line for the run's
`midas.ini`, which is how both ran with HDR Output on
(`tvos_device_bench.py`; 3 new cases in `test_tvos_device_bench.py`).
`device-bench` runs one after another measure their order: the Apple TV
slows by about 40% under them and two idle minutes restore it
([FORK-082](FORK-082.md)); [the guide](../scripts/port/tvos.md) says
how to space runs.
Made on `macos/strict` (2026-12-20), since its renderer files were strict
tier; the gate was retired that day ([FORK-022](FORK-022.md)) and the
branch merged with `main` to land there. HDR Output starts on in a new install since that day
(the owner's word; [FORK-082](FORK-082.md), "HDR Output on by default"),
and `device-bench` writes `hdr_output=0` unless `--ini` gives the key, so
its baseline is still measured without it (a fourth new case in
`test_tvos_device_bench.py`). The row's help line on tvOS says what to
set when the picture looks blown out, which the owner saw with Match
Dynamic Range off and an SDR Format.
Since 2027-01-01 HDR Output waits while a first launch makes its weapon
icons: OpenGL ES cannot read a half-float picture back as bytes, so with it
on the icon stage gave up on all 38 and the HUD kept names
([FORK-019](FORK-019.md)). `gl_hdr_sync`'s tvOS branch asks
`portIconStageActive()`. The owner saw the same lines work on their Apple TV
in the `upstream-1.1.0` branch's app (2026-12-30); from `main` the device
tree compiles and links, and nothing was installed or run on a device.

The guide for an AI agent (2026-12-19, owner's request): `tvos.md` now
opens with a tip that recommends building with an AI coding agent,
most of all for a builder who has never built software, and gives a
prompt to paste into one. A new section, "With an AI agent", tells the
agent the job (What you need, Build, Install and update, in order) and
when it is done (the app listed on the Apple TV and the builder saying
the game started), how to work (check before asking, run the commands
itself, hand the builder one step at a time, build while the builder
works, say before `brew install` and `profile` change something of
theirs), a table of whose step each is, and what is the builder's alone:
the ROM (asked for, used where it lies, never downloaded), passwords and
codes (a `sudo` command goes to the builder's own Terminal), and removing
the installed game. "What you need" gained a check for each requirement
the Mac can answer for (the source and its clone, `uname -m`,
`xcodebuild -version`, the tvOS SDK, CMake, Ninja, Python, the count of
Apple Development identities and how to make one in Xcode, which has not
been walked) and what to do with a ROM whose SHA-1 matches no release.
"Build" gained a table of what each command's output ends with, and a new
section, "When a command fails", lists the tools' messages (`tvos_sign.py`'s
identity count and `no tvOS profile signs`, `tvos_device.py`'s `no answer
in N s` and `failed (N)`, `remove_staged`'s staged copy) with what each
means and what to do, one retry, and takes over the expired-profile and
deadline paragraph from "Install and update". No command changed.
A fresh agent, given the guide alone and told to stop before `profile`
(no ROM, no account, nothing installed), ran every check and the first
three Build commands in this worktree with Xcode 27.3: `sdl` 18 s, the
configure 1 s, the build 6 s, `OK: 702 weak references, 0 strong` and the
three expected warnings, each ending as the new table says. It found
that Xcode 27.3's device list heads the column Fidelity, not Reality,
and showed the owner's paired Apple TV as `available (paired)`, not
`connected`; the guide now names both, and says that the commands have
not been tried from that state. Its other gaps were answered in the
guide: the requirements with no check (Developer Mode, the ROM's path),
building before the builder's steps are done, telling the owner from
the builder, the pairing sentence, and saying before the account or the
Mac is changed. `profile`, `app` and `install` were not run again for
this change, and no agent other than Claude has been tried.

Stray pixels beside text (2026-12-19). The owner saw, on the Apple TV with
Fonts on Enhanced, a dark partial pixel under digits such as 0 and 9 on the
mission debrief. A smooth-sampled glyph is drawn on a quad half a ROM texel
larger than its texture on each side (`gfx_dp_texture_rectangle`,
`GE_TX_BORDER`), which is right only where everything outside the texture is
transparent. Desktop GL has `GL_CLAMP_TO_BORDER` for that, and the browser,
which has not, clamps to the edge and fades the sample out past the texture in
its fragment shader (`port/web/sampler.glsl`, FORK-024). TV-002 Task 4 gave
tvOS the browser's clamp without its shader, so a glyph's outer row of texels
was repeated across the grown part of the quad. Read with the game's own mask
code, 23 of the Enhanced pack's 186 masks have ink on their bottom row, 89 on
their left column, 13 on their right and 9 on their top; all ten Zurich Bold
digits have partial ink (34 to 166 of 255) on the bottom row, which is the
dot. The same path draws the Original fonts with 2D Filtering on and the
fork-drawn HD glyphs (FORK-100), which were not captured.
tvOS now samples the border in the shader as the browser does, but only in the
programs that draw a grown glyph. `GE_SHADER_BORDER` (`port/web/sampler.h`) is
defined for the browser and for tvOS, and every piece of the border that was
compiled for the browser alone is compiled under it: the sampler source and
its uniforms' locations and per-draw flags in `gfx_opengl.cpp`, and the
per-draw restore in `gfx_pc.cpp` (FORK-024's hook). `port/web/sampler.cpp` is
built for tvOS too, its WebGL-only functions under `__EMSCRIPTEN__`, and
`midas_shader_border` (`cmake/shader_border.cmake`, new) writes the shader's
header for both builds; the browser's lines in `cmake/emscripten.cmake` call
it. `GE_BORDER_PROGRAMS`, defined for tvOS alone, adds the rest: a grown
glyph's draw looks its program up with `SHADER_OPT_TEX_BORDER` (bit 16 of the
options, `gfx_cc.h`; added at the lookup beside the clamp bits, so the mask
that strips bits 16 to 27 from a combiner's options never meets it), a
combiner keeps those programs in slots 16 to 31 of its table, and the
generator gives the sampler source to such a program only. Every other
program's fragment shader is the text it was before the change. The browser
still gives the border to every program; its code is the same after
preprocessing, and was not built here. No setting; input is unchanged.

The grown glyphs' program, `0000000001081000 10010001`, is in
`tools/shaders_base.txt` (92 programs now), so tvOS compiles it in the load
with the rest. It is the only one the tvOS simulator recorded over the front
end, Dam, the watch, the debrief with its closer look and four-player Temple,
each with Original, Enhanced and Iron Sights fonts; another, if a screen not
walked there has one, is compiled at its first draw and listed in that
install's `Data/shaders.txt` from then on. A build without
`GE_BORDER_PROGRAMS` passes over such a line when it reads the lists
(`gfx_shader_prewarm_load`): there it would be a second copy of a plain
program. `record_shaders.sh` merges, so a new recording keeps the line.

`scripts/port/test_glyph_border.py` (new, 8 cases, in CI's tests job) holds
it: the grown glyph's wrap may fall back to the edge only under
`GE_SHADER_BORDER`, every piece of the shader border is under that guard, the
guard is defined for the browser and tvOS, the border option shares its bit
with no other, the shipped list holds a grown-glyph program, and a build
without glyph programs skips them in the lists. Three cases failed before the
first change, naming tvOS's bare `GL_CLAMP_TO_EDGE`, and two before the list
and its skip were there.

Seen before the change on a Mac: one macOS build with a scratch switch (since
removed) for tvOS's wrap, at the Dam debrief at 1920 x 1080 with Enhanced
fonts, drew a dark dot under the 8 and 0 of "80" that the border clamp does
not; in the text lines above the hit map 20,060 pixels differed, every one
darker with the edge wrap. In the tvOS simulator (OpenGL ES 3.0, Apple
Software Renderer, 3840 x 2160) the legal screen with Enhanced fonts showed
gray stubs under each digit of "(c) 1997" before the change and none after it:
above the build lines 6,348 pixels differ, every one darker after it. On the
Apple TV 4K itself, the check app at the Dam debrief (`GE_HITMAP_PROBE`, the
owner's Enhanced pack pushed into the app's root, the app and its data removed
afterwards) drew a dark dot under each 0 of "00:00" with the build from before
the change and none with this one; in the text above the hit map 1,815 pixels
differ and every one is lighter with the change. Neither log has a `ge: late
load:` line. In the simulator the two pictures of the settled legal screen are
the same, byte for byte, with the border in glyph programs only and with
`GE_BORDER_PROGRAMS=0`, and a run with `GE_GLSHADOW_CHECK=1` reported no
mismatch.

Cost, measured on the Apple TV 4K (A15) with `tvos_device_bench.bench_run`,
the bench's three scenarios, 3,600 frames a run, on the television's own
screen; mean frame time, with the range of the runs. The Apple TV warms
through a session, and the same build's Temple went from 21 to 23 ms in a
first run after rest to 29 to 31 ms a few runs later, so only runs taken in
alternation compare. The first version gave the border to every program, as
the browser does, and that cost more than the runs' range (three runs each at
`low_res=1080`, one at 4K):

| Scenario | Before | Border in every program |
|---|---|---|
| `cradle-fight`, 1080 | 20.29 ms (20.13 to 20.54) | 20.96 ms (20.41 to 21.35) |
| `dam-walk`, 1080 | 20.16 ms (19.67 to 20.64) | 21.55 ms (20.95 to 22.09) |
| `temple-4p`, 1080 | 29.83 ms (29.53 to 30.08) | 31.68 ms (31.38 to 32.02) |
| `dam-walk`, 4K | 67.35 ms | 73.21 ms |
| `cradle-fight`, 4K | 65.27 ms | 69.20 ms |

Temple's frames over 33.4 ms went from a median 290 of 3,600 to 783. Three
variants of one install, in alternation on Temple at 1080, placed the cost:
with the border's arithmetic left out of the shader but every per-draw call
kept, 29.67 ms (29.29 to 30.02); with a test of the border's flags around the
arithmetic, 31.44 ms (30.33 to 32.11); with the arithmetic on every sample,
31.89 ms (31.50 to 32.24). So the cost is the arithmetic, which the 3-point
filter (tvOS's default) runs four times a texture, and a run-time test does
not remove it; that test was not kept. With the border in glyph programs only,
alternating installs of the two apps on a warmed Apple TV, Temple at 1080 took
29.65, 30.71 and 30.75 ms before the change and 30.93, 30.56 and 31.14 ms with
it, inside the runs' range, and in another session `cradle-fight` took 20.21
and 20.46 ms before and 19.15 and 20.79 ms with it, `dam-walk` 17.57 and 19.89
ms before and 18.73 and 19.48 ms with it, and `dam-walk` at 4K 68.11 ms before
and 69.00 ms with it; in that session `GE_BORDER_PROGRAMS=0` took Temple from
28.57 to 30.80 ms and from 30.71 to 32.20 ms in the runs that followed each.
`/* PERF(FORK-123) */` in `gfx_opengl.cpp` marks the generator's choice, and
`GE_BORDER_PROGRAMS=0` gives the border to every program again. A screen of
text itself costs more than before, as its glyphs now run the border's
arithmetic: not measured on the Apple TV; in the simulator's software renderer
the legal screen, about 350 glyph draws, went from a median 265 ms of GL time
a frame to 389 ms. The browser pays for the border in every program still;
whether glyph programs alone would help there was not measured.

Not run: a `GE_PROFILE` run on the Apple TV (the device bench fetches none;
the three variants above stand in for it), `late_load_audit.py` (the macOS and
Windows builds compile none of this), the browser build and
`compare_win32.py`. The 64-bit gate (401 and 452 files, 0 failed), narrowing,
unprototyped and pointer types passed in the aarch64 container, and
`lp64_casts.py check` and `lp64_overlays.py check --no-defects` on the host;
`test_tvos_guards.py`, `test_tvos_cmake.py`, `test_tvos_build.py`,
`test_tvos_sim.py`, `test_hand_gallery.py`, `test_bench.py`,
`test_package_macos.py`, `test_late_load_audit.py`, `test_enhanced_fonts.sh`,
`test_open_fonts.sh`, `test_harness_widths.sh`, `perf_markers.py`, the
standards check and the browser's GPU test of the sampler
(`web/tools/sampler-audit.mjs`, 10 cases, in headless Chrome) pass; the macOS
video tree and both tvOS video trees build. The work was made on
`tvos/strict` (2026-12-19), not on `main`: it changes what were strict-tier
files, so the gallery was stale there and it waited for a laptop session
to regenerate it ([the plan](../scripts/port/apple_tv_plan.md), the
owner's list). That gate was retired on 2026-12-20
([FORK-022](FORK-022.md)); the work goes to `main` inside `macos/strict`,
below.

Merged into `macos/strict` (2026-12-20, the owner's word), so that the
Apple TV build with HDR Output has it too. The owner had seen the fault in
that build's menus with Enhanced fonts: marks at the right of the "o" and
under the "g" of "Damage Direction", which a screenshot of their Apple TV
showed, a dark stub under the "g" and a faint mark right of the "o". That
build had never held this work. The merge met FORK-130's fifth round, which
had since given `portWebSamplerFind` and `portWebSamplerSync` a per-program
record of the flags last sent: the calls in `gfx_opengl.cpp` keep those
signatures under `GE_SHADER_BORDER`, so tvOS now skips an equal send as the
browser does (`GE_WEB_BORDER=0` and `=check` work there too), and
`port/web/sampler.cpp` includes `<stdio.h>` and `<string.h>` for every
build, where the browser alone had them. On the merged tree:
`test_glyph_border.py` (8 cases), the seven tvOS tests, the 63 Mac
harnesses and the 64-bit gate (401 and 452 files, 0 failed) pass; the macOS
tree and both tvOS trees build. In the tvOS simulator the legal screen with
Enhanced fonts has no stub under the digits of "(c) 1997". A simulator run
with `GE_WEB_BORDER=check` logged no mismatch, but it drew only 7 pictures
and never reached the 200,000 skipped sends at which the check reports its
count, so that says little. The owner then looked at the menus on their
Apple TV with this build installed: the text is clean, no marks. Not
measured on the merged tree: frame time on the Apple TV. One gallery
regeneration on the laptop for `macos/strict` was then to land this with
the Mac and Apple TV HDR work; the gate was retired the same day instead
([FORK-022](FORK-022.md)).

The Mac platform check was not run after that merge, and it failed when it
next was (2026-12-20, case (d): `no line: ge: shaders: 95 from
shaders_base.txt`, the game having logged 94). The shared list holds this
work's one border program (`0000000001081000 10010001`), which every build
but tvOS skips in `gfx_shader_prewarm_load`, and the check counted every
line. `base_shader_count` in
[macos_platform_cases.py](../scripts/port/macos_platform_cases.py) now
leaves out a line whose options have `SHADER_OPT_TEX_BORDER`; its new test
failed before (2, expected 1) and the file's 56 tests and the check's 16
cases pass. The game was right and is unchanged.

The daily update (2026-12-21, at the owner's request, outside the plan's
milestones): `scripts/port/tvos_update.py` keeps a builder's Apple TV at
`main`'s tip. The owner asked for a job that installs the latest build
every day at 04:00 and does nothing when the Apple TV already has it,
and chose `main`'s tip over the newest CI release, so a commit CI has
not passed can reach the Apple TV. `run` asks the remote for the tip
(`git ls-remote`, four tries, since a Mac that has just woken may have
no network yet); when that is the commit it last installed and the
Apple TV still reports that build it does nothing; otherwise it moves
its own checkout to the tip, runs the guide's Build commands there and
then `tvos_build.py install`, checks that the Apple TV reports the new
build, and records the commit and the build. `schedule` writes and
loads a launchd agent that runs it under `caffeinate` at `--at` (04:00
unless given), every day or on `--days` (`mon,fri`), by the Mac's clock
and time zone; `unschedule` and `status` are its other commands. The
owner then asked for 09:00 on Mondays and Fridays, which is what their
Mac runs (`--at 09:00 --days mon,fri`, one `StartCalendarInterval` time
for each weekday).

The app's build number, added with it at the owner's question: until
now every build's `CFBundleVersion` was 1, so the Apple TV could not
say which it had (the guide's "What it lacks" said so, TV-005).
`tvos_build.py app` now sets it to the tree's build number, the commit
count `build_info.py` writes to `generated/build-info.json` and About /
Build Info shows, and leaves 1 for a tree without one (a shallow clone
counts 0). `CFBundleShortVersionString` stays 1.0; a commit cannot go
in either, tvOS taking only dotted integers. `devicectl device info
apps` gives it as `bundleVersion` (`tvos_device.build_of`). The count
is not the commit: a branch as many commits long, or the tip's tree
with changes, carries the same number, so the job tests its record and
the number together.

- Its checkout is a linked worktree beside the main checkout
  (`Iron-Sights-tv-update`), never a builder's working tree, and a run
  refuses one with local changes. Its fetch moves the shared
  `origin/main`.
- The record is the checkout's `build/tvos/update/installed.json`: the
  commit, its build number, the Apple TV and the time. A run is up to
  date when the record's commit is the tip and the Apple TV reports the
  record's build, so a build installed by hand with another number is
  replaced at the next run; a record from before the number was kept
  counts as out of date once.
- launchd and not cron: a cron job has no login keychain for `codesign`
  and skips a time the Mac slept through, and the owner's MacBook sleeps
  when idle; launchd runs the missed job at the next wake. The agent
  holds the paths of the ROM, the checkout and the tools' folders, since
  launchd gives a job none of the shell's `PATH`.
- A run skips, exiting 0 with a line in its log, when the remote or the
  Apple TV does not answer, and when Iron Sights is running on an Apple
  TV that is awake. A failed step exits 1 with the end of the build's
  log and posts a notification.
- `tvos_device.py` gained `info`, `running` and `screen_on`. Measured on
  the owner's Apple TV 4K (tvOS 27.2.1): `devicectl device info
  displays` gives `backlightState` `activeOn` when the owner had it
  awake and `off` after the owner slept it, its one display saying `off`
  both times; `info processes` lists Iron Sights whether it is in front,
  in the background or on a sleeping Apple TV, so the process list alone
  cannot tell a game in play. The job therefore counts the game as in
  use only when `backlightState` is not `off`.
- An install wakes the sleeping Apple TV. The owner saw the television
  come on, at the Home screen, around the two installs below, and it
  stayed on; the Apple TV went on reporting `off` through it, so
  `screen_on` is false there. Which part of the install wakes it was not
  separated. The queries alone (`displays`, `processes`, `apps`, 90 s
  of them) were sent with the television already on, so they showed only
  that the reading stays `off`; the three sent right after the owner
  slept it drew no report of a wake. The Mac cannot sleep it again:
  `devicectl` has no command for it, and the owner's Shortcut "Sleep
  Apple TV", run with `shortcuts run`, ends `This action cannot be run
  because a required app is missing`. It sleeps by tvOS's own Sleep
  After. Not done: sleeping it from the Mac by another route.
- Not timed as a render change: no game file changed.

Seen on the owner's Mac and Apple TV (2026-12-21): the first `run`, with
the Apple TV asleep and Iron Sights left open on it, made the checkout,
built `main` ff7de604 (731 build steps, 38 s with ccache warm from the
other trees; build 1136, not dirty) and installed it, the stage left
empty; a second `run` printed `up to date: ff7de604f is on the Apple TV`
in 2 s and ran no build; with the record deleted, the same job started
by launchd from a temporary agent (bootstrapped, kickstarted, booted
out) signed and installed again and exited 0, so `codesign`, the
remote and `devicectl` work from an agent. Not seen: a run at 04:00
itself, a run the Mac slept through, a first build without ccache, and
a skip for a game in play.

With the build number (2026-12-21): the Apple TV reported build 1 for
the app the job had installed; the same tree's app made again by the
changed `app` (`CFBundleVersion` 1137, its signature verifying) and
installed by hand, it reported 1137, and `devicectl device info apps`
lists `1.0` and `1137`.

**Sources:** `scripts/port/tvos_update.py` (new),
`scripts/port/test_tvos_update.py` (new, 25 cases, in CI's tests job),
`scripts/port/tvos_device.py`, `scripts/port/test_tvos_device.py` (4 new
cases, 26), `scripts/port/tvos_build.py` (`build_version`),
`scripts/port/test_tvos_build.py` (2 new cases, 42),
`scripts/port/tvos.md` ("Updating on a schedule"),
`port/src/port_tvos_hdr.m` (new, TV-006),
`port/include/port_tvos_hdr.h` (new, TV-006), `cmake/tvos.cmake` (new), `CMakeLists.txt`,
`scripts/port/test_tvos_cmake.py` (new), `scripts/port/tvos_sim.py`
(new), `scripts/port/test_tvos_sim.py` (new),
`.github/workflows/windows-release.yml` (its tests job),
`scripts/port/tvos_sim_testkit.py` (new), `scripts/port/run_copies.py`,
`scripts/port/test_run_copies.py`, `scripts/port/lp64_equiv_pictures.py`,
`scripts/port/test_lp64_equiv_pictures.py`,
`scripts/port/tvos_build.py` (new), `scripts/port/test_tvos_build.py`
(new), `port/src/port_tvos_store.m` (new), `port/include/port_tvos_store.h`
(new), `port/src/port_tvos.m`, `port/src/port_tvos_progress.m` (new),
`port/src/main.c`,
`scripts/port/test_tvos_store.sh` (new), `scripts/port/test_tvos_store.m`
(new), `scripts/port/test_harness_widths.sh`,
`.github/workflows/windows-release.yml`,
`scripts/port/apple_tv_storage_research.md` (new), `port/src/romdata.c`,
`port/include/romdata.h`, `scripts/port/test_tvos_root.c` (new),
`scripts/port/test_macos_host.sh`, `port/src/port_macos_data.c`,
`port/include/port_macos.h`, `scripts/port/apple_tv_tv_003.md` (new),
`scripts/port/tvos_brand_art.py` (new), `port/tvos/Assets.xcassets`
(new, generated), `scripts/port/make_brand_art.py`,
`scripts/port/brand-art.sha256`, `scripts/port/test_steam_art.py`,
`scripts/port/tvos/sdl2-scene.patch` (new),
`scripts/port/tvos/profile/` (new: `Profile.xcodeproj`, `Profile/main.m`,
`Profile/Info.plist`), `scripts/port/tvos_sign.py` (new),
`scripts/port/test_tvos_sign.py` (new), `scripts/port/test_tvos_menu_rows.py` (new),
`scripts/port/apple_tv_tv_005.md` (new),
`scripts/port/rom_leak.py` (new), `scripts/port/test_rom_leak.py` (new),
`scripts/port/tvos.md` (new), `README.md`,
`scripts/port/tvos_no_rom.py` (new), `scripts/port/test_tvos_no_rom.py` (new),
`scripts/port/tvos_sim_testkit.py`,
`scripts/port/tvos_device.py` (new),
`scripts/port/test_tvos_device.py` (new),
`scripts/port/tvos_device_storage.py` (new),
`scripts/port/test_tvos_device_storage.py` (new),
`scripts/port/tvos_device_bench.py` (new),
`tools/midas_ini_help.txt`,
`scripts/port/test_tvos_device_bench.py` (new),
`scripts/port/test_macos_defaults.c`,
`scripts/port/test_tvos_guards.py` (new), `port/src/port_tvos.m` (new),
`port/tvos/Info.plist.in` (new), `port/src/main.c`, `port/src/port_macos.c`,
`port/src/input_pc.c`, `port/src/video.c`, `port/src/port_remote.c` (new),
`port/include/port_remote.h` (new), `port/src/port_tvos_remote.c` (new),
`port/include/port_tvos_remote.h` (new), `tools/gamecontrollerdefault.txt`,
`src/game/front.c`, `port/src/port_watchpages.c`,
`scripts/port/test_remote_layout.sh` (new),
`scripts/port/test_remote_layout.c` (new), `port/src/port_option_help.c`,
`port/src/port_tvos_life.c`, `port/src/port_tvos_http.m` (new),
`port/include/port_tvos_http.h` (new), `scripts/port/test_tvos_http.sh`
(new), `scripts/port/test_tvos_http.m` (new),
`scripts/port/tvos_http_fixture.py` (new), `port/include/port_build_arch.h`,
`scripts/port/test_build_arch.sh`; on `tvos/strict`:
`port/fast3d/weapon_cache.cpp`, `port/fast3d/enhanced_fonts_http.cpp`,
`port/fast3d/about.cpp`, `src/game/bondview2.c`,
`scripts/port/lp64_overlays_reviewed.txt`, `scripts/port/test_lp64_overlays.py`
(new), `port/include/port_tvos_life.h` (new), `port/include/port_tvos.h`
(new), `port/src/pcsched.c`, `port/src/audio_pc.c`,
`scripts/port/test_tvos_life.sh` (new), `scripts/port/test_tvos_life.c`
(new), `scripts/port/sentry.cmake`, `port/src/port_whats_new.c`, and on
`tvos/strict`
`port/fast3d/gfx_sdl2.cpp`, `port/fast3d/gfx_opengl.cpp`,
`port/fast3d/gfx_gl_screen.inl` (new), `port/fast3d/save_transfer.cpp`,
`port/fast3d/weapon_worker.cpp`, `port/fast3d/posix_dialog.cpp`,
`scripts/port/lp64_equiv_expected.txt` (its header), `scripts/port/lp64_boot.py`,
`scripts/port/audit_buffers.py`, `scripts/port/lp64_play_run.py`,
`scripts/port/lp64_play.py`, `scripts/port/lp64_equiv.py` and their
tests `test_lp64_boot.py`, `test_audit_buffers.py`, `test_lp64_equiv.py`,
`scripts/port/apple_tv_plan.md`
(new), `scripts/port/apple_tv_tv_001.md` (new),
`scripts/port/apple_tv_tv_002.md` (new), `AGENTS.md`,
`scripts/port/apple_tv_handover.md` and `scripts/port/macos_plan.md`
(link to it); for the stray pixels beside text,
`port/web/sampler.h`, `port/web/sampler.cpp`, `port/fast3d/gfx_opengl.cpp`,
`port/fast3d/gfx_pc.cpp`, `port/fast3d/gfx_cc.h`, `port/fast3d/gfx_cc.cpp`,
`tools/shaders_base.txt`, `cmake/shader_border.cmake` (new),
`cmake/emscripten.cmake`, `scripts/port/test_glyph_border.py` (new).

**Validation:** The plan's measurements were taken on scratch copies.
From TV-001 Task 1, `python3 scripts/port/test_tvos_cmake.py`, from Task
2 `python3 scripts/port/test_tvos_sim.py`, and each task's check as the
paragraphs above record them; `fork_inventory.py`
and the relative links were checked.

**For the achievements client (RA-TV, 2026-12-24,
[FORK-136](FORK-136.md)).** Two of this entry's pieces grew. The
request code has a second entry beside the download,
`portTvosHttpRequest` (`port/src/port_tvos_http.m`): a GET or a POST
with the caller's User-Agent and content type that hands back the
status and keeps an error answer's body; `portTvosHttpGet` is
unchanged, and `test_tvos_http.sh` has 12 cases for the new entry
beside the download's 8. The store's set has one private file,
`Data/RetroAchievements/login.ini` (`kPrivateFiles` in
`port/src/port_tvos_store.m`), written back with mode 600 into a
folder of mode 700, and one more entry, `portTvosStoreForget`, which
removes a private file and its stored copy at once under the store's
lock (a logout; never a save). `test_tvos_store.sh` now compiles
`port/src/port_ra_login.c` with the store for the login's eleven
cases, which are in `scripts/port/test_tvos_store_login.m` with the
shared helpers in `test_tvos_store.h`. The
achievements' badge pictures stay in the caches folder only, as the
packs do. FORK-136's "Apple TV (RA-TV)" has the checks. The daily
update's configure line has `-DGE_RETROACHIEVEMENTS=ON` since the
owner marked RA-TV done on 2026-12-24 (`build_steps` in
`scripts/port/tvos_update.py`; `test_tvos_update.py` has 26 cases
with the one that pins it), so the job's installs on the owner's
Apple TV have the client from the second install after that change.

**On the `upstream-1.1.0` branch (FORK-148, UPS-002 Task 5):** upstream
1.1.0 moved the text of the shaders out of `gfx_opengl.cpp` into
`gfx_cc_glsl.cpp`, which writes them for each of its renderers. The
generator's choice between the browser's border sampler and the plain one
moved there with its `PERF(FORK-123)` marker; the other three markers stay in
`gfx_opengl.cpp`. The fork's additions there are written only for the
browser, Apple TV and a draw that asks for them, so that desktop GL's text
stays as upstream writes it; no check has compared the two texts yet. The
text above still names the files as `main` has them; it is brought up to
date when the branch lands.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Task 9, 2026-12-29):
the Apple TV build on SDL 3.4.18.** Built and run in the tvOS simulator on
the owner's Mac (M4 Max, Xcode 27.3), from the Windows laptop over SSH.
Nothing was installed on the Apple TV and nothing signed for it.

- **SDL.** `tvos_build.py sdl` builds a static SDL 3.4.18 for
  `appletvos` and `appletvsimulator` from the pinned archive (the macOS
  build's copy when it is there). SDL's own CMake turns OpenGL ES off
  for tvOS, so the tool puts `-DSDL_VIDEO_OPENGL_ES=1` and
  `-DSDL_VIDEO_OPENGL_ES2=1` on the compiler's line. It applies
  `scripts/port/tvos/sdl3-menu.patch` whole or stops: one hunk in
  `SDL_uikitview.m`, written again for SDL3, which passes a press of the
  remote's Menu on to UIKit while the game asks for it (TV-003 Task 6).
  SDL2's `sdl2-scene.patch` is unused and stays until the landing.
  `CMakeLists.txt` and `cmake/tvos.cmake` take `SDL3_TVOS_ROOT` and link
  `lib/libSDL3.a`; there is no `SDL2main`, `<SDL3/SDL_main.h>` giving the
  entry point.
- **The scene delegate.** SDL3 has its own, `SDLUIKitSceneDelegate`,
  which UIKit connects whatever the manifest names, so
  `port/tvos/Info.plist.in` names it and the fork's
  `IronSightsSceneDelegate` is gone from `port/src/port_tvos.m`. What
  that delegate did on the way to the background, keeping every changed
  save at once, is done from the life-cycle events.
- **Life-cycle events.** SDL3 sends each twice, from its scene delegate
  and from the application's notification. `portTvosLifeEvent`
  (`port_tvos_life.c`) takes an event that repeats the one before it as
  nothing and says so by its result; without that a second Start press
  could close the watch the first had opened. `test_tvos_life.c` has 13
  cases.
- **The remote** (`port_tvos_remote.c`): SDL3's names for the virtual
  joystick, the pad's buttons and the clock. The remote's shape (which
  press is which button) is held by the source and its tests only; no
  remote was pressed.
- **A tool's run of the bare executable.** The mission smoke, the play
  sets and the comparison runs start the video game in the simulator
  with `xcrun simctl spawn`, not as an app. SDL3 starts the game's
  `main` when a scene connects, and a process the system did not launch
  as an app is never given a scene: every mission sat in UIKit's run
  loop until its 953 s limit, with an empty log. `port_tvos.m` now has a
  category on `SDLUIKitSceneDelegate` whose `getSceneDelegateClassName`
  gives no name when the main bundle's path does not end in `.app`;
  `SDL_RunApp` then takes its delegate without scenes, which starts
  `main` once the application has launched, as SDL2 did. The test is
  the path because the bare executable has the app's `Info.plist`, scene
  manifest and all, embedded in it. The app takes the name SDL's own
  method gives. No file of SDL's is changed for it;
  `test_tvos_cmake.py` has a case for the category (15 cases).
- **Checked in the simulator** (Apple's software renderer, hidden runs,
  a bundle identifier of its own, `io.github.prizz.iron-sights.ups004`):
  the four trees build with the two linker warnings `main` has
  (`-undefined dynamic_lookup` deprecated on tvOS; the `__DATA,__common`
  alignment), `OK: 706` and `702 weak references, 0 strong`.
  `tvos_build.py app` builds the app; `rom_leak.py scan` `OK: no ROM in 8
  files`; `tvos_no_rom.py` `OK: stopped without a ROM` for the headless
  game and the app. `lp64_boot.py` `OK: ran 600 frames`; the headless
  mission smoke 20 `PASS`. `tvos_build.py run --rom` starts the app on a
  3840 x 2160 drawable with OpenGL ES 3.0 and the log's `ge: tvos: Menu
  stays in the game`. Its screenshot at 90 s shows "Preparing weapon
  icons": the log has that stage failing on a repeat capture after 31 s
  and beginning again. `main`'s record of 2026-12-10 has the simulator's
  renderer failing the stage too and needing a longer run to reach the
  title. `check-storage` `OK:
  restored 3 files`: the first start pushed 1 value of 92 bytes and the
  second restored 3 files of 2,446 bytes in all, against the store's
  400 KB. A trip to the Home screen and back logged one `leaving the
  foreground: the store was flushed`, one `in the background: the store
  was flushed`, `background` and `foreground`, and the screenshot after
  it shows Dam's opening shot drawn whole. `test_tvos_build.py`, `test_tvos_cmake.py`, `test_tvos_guards.py`,
  `test_tvos_sim.py`, `test_tvos_no_rom.py`, `test_tvos_sign.py`,
  `test_tvos_device.py`, `test_tvos_update.py`, `test_tvos_life.sh`,
  `test_tvos_store.sh` and `test_tvos_http.sh` pass on the Mac.
- **The video mission smoke in the simulator** (10,000 frames, four at
  a time; `main`'s record has it at 20 `PASS`): 19 `PASS`, twice, with
  Frigate at 29 of the 30 pictures asked. Apple's software renderer
  takes about 7 s a picture there. Frigate alone on `main`'s build and
  the branch's, started together: 18 pictures against 17, twice, so the
  branch is about one picture behind. The cause was not traced; its
  longer load is one candidate. Single runs were no guide: `main`'s
  build drew 33 and then 19 with the Mac in other use. Nothing gates
  on this run, which CI does not make.
- **Shared with the Mac** (FORK-093): the per-draw `glBufferData` in
  place of upstream's ring, and the HiDPI block compiled out, are under
  `__APPLE__` and so hold here too. The ring was not timed on an Apple
  TV or in the simulator.
- **Not done.** Nothing ran on the Apple TV: the remote, HDR Output, the
  sound, the store on the device, the weapon icons' stage (which a
  device completes and the simulator does not) and the frame cost wait
  for the owner's sitting, with the app under the bundle identifier
  above. The simulator's video play sets and an `a64:tvos` comparison
  were not run. CI's tvOS steps have not run on the branch with these
  changes.

**The owner's sitting (UPS-004 Task 11, 2026-12-29).** The branch's app
under its own bundle identifier was installed and played on the Apple TV.
One fault was named: the weapon icons' screen stood at 0 and was skipped.
A first change, for a cause seen in the simulator, did not help. The
installer made for the second try started the game and kept its log, which
named the real one: HDR Output's half-float picture cannot be read back as
bytes (FORK-019). HDR Output now waits until the icons are made. The owner
has not tried that build yet.
