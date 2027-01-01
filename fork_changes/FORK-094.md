# FORK-094 — Native Windows x64 build

**Status:** WIN64-001 (build and boot) is done on `main` (4fde028, CI
passed); WIN64-002 (plays and matches) is done on `main` (1f3ea6f, CI
passed); WIN64-003 (crash reporting and tooling) is done on `main`
(7ca2347, CI passed, its `sentry-sdk` job building the x64 runtime);
WIN64-004 (package, release and hand-over) is done: the first x64 zip was
published in release `build-442.1-9352f2162b26` (9352f21), and every push
since publishes one beside the x86 zip; the owner closed the milestone
after their session, leaving its gamepad, windowed and HDR-on parts
untested. The Windows x64 plan is done. No x64 zip is released yet. The plan was drafted on
2026-11-27 at the owner's request and accepted the same day with all five
recommendations; [WIN64-001's plan](../scripts/port/windows_x64_win64_001.md)
and [WIN64-002's](../scripts/port/windows_x64_win64_002.md) were accepted under
the owner's standing instruction to take sensible recommendations;
[WIN64-003's](../scripts/port/windows_x64_win64_003.md) and
[WIN64-004's](../scripts/port/windows_x64_win64_004.md) when they asked to start
each, WIN64-004 after being told its push publishes the zip.

**What it is.** [The Windows x64 plan](../scripts/port/windows_x64_plan.md)
proposes a native 64-bit Windows executable from the 64-bit source that
already ships for x86_64 Linux (FORK-089), ending with
`Iron-Sights-windows-x64.zip` beside the 32-bit zip. It follows the 64-bit
and macOS plans' form: why, goals, non-goals, anti-goals, constraints, what
was measured, approaches, design, verification, four milestones (WIN64-001
to WIN64-004), the owner's decisions and a status table. `AGENTS.md`'s
Repo-Local Guidance points to it, and the 64-bit plan's "Windows x64 is out
of scope" call now notes that the owner lifted it for this plan.

**WIN64-001: build and boot (current behavior).**

- *Build.* `cmake/mingw-x86_64.cmake` builds `GE_POINTER_BITS=64` for
  Windows into `build_win64` (README step 6). The old refusal of Windows x64
  is replaced by a width check: CMake refuses `GE_POINTER_BITS=64` with the
  i686 toolchain and 32 with the x86_64 one (`test_pointer_bits.sh` case 5a
  to 5c). At 64 bits the Windows link drops `-m32`, the fixed 0x10000000
  image base and `--disable-dynamicbase`, so MinGW links a dynamic-base,
  high-entropy image; the 32-bit line is unchanged. The SDL2 MinGW default
  folder follows the width (`GE_MINGW_TRIPLE`). On Windows, include
  directories go on the command line instead of `@` response files, so the
  compile gate can read them. The manifest's `processorArchitecture` is
  `*`, which Windows resolves to the process's own architecture; with
  `x86` the 64-bit exe stopped before `main` with `0xC000007B`. The
  `goldeneye` image (`Dockerfile`) gains the x86_64 MinGW packages, in a
  layer that refreshes the package lists first, because the cached lists
  named archives the mirror had dropped.
- *Addresses.* `port_lp64.c` takes the executable's range from its PE
  headers (`GetModuleHandleW`, `SizeOfImage`) on Windows. In `pcsched.c`,
  64-bit Windows allocations use `VirtualAlloc` with no hint and refuse a
  mapping below 4 GB, and the memp arena takes its fixed 0x20000000 hint
  only at 32 bits, so at 64 bits it goes through `portAllocHighOrExit` and
  the address check lists it.
- *Crash handler.* `port/include/port_win_context.h` names the registers,
  the address type and print format, the stack walk's machine and the PE
  offsets by width, so `main.c`'s SEH dump, first-chance reporter, stall
  watchdog and watchpoints serve both widths. At 64 bits the frame walks
  use the unwind tables (`RtlLookupFunctionEntry`, `RtlVirtualUnwind`),
  because MinGW x64's RBP points into its frame, not at the saved RBP, and
  system DLLs keep no frame pointer; the SEH dump prints all 16 integer
  registers. At 64 bits `main` installs no `SIGSEGV`, `SIGILL` or `SIGFPE`
  handler: MinGW-w64's x64 start-up runs `main` inside an SEH scope whose
  filter calls such a handler before Windows reaches the unhandled-exception
  filter, so `portCrashHandler`'s `_exit(139)` pre-empted the dump (and
  would pre-empt Sentry, WIN64-003).
- *A call through a null pointer* (2026-12-09, for
  [issue 29](https://github.com/pRizz/Iron-Sights/issues/29)). A player's
  x64 build crashed at the start of every mission, with `rip` 0, an
  execute fault, and no frame in the SEH dump, the first-chance lines or
  Sentry (IRON-SIGHTS-6: ten events from one player's Quadro P1000 laptop,
  every build since 2026-12-04). `portUnwindStack` stopped at RIP 0 before
  its own leaf rule could read the caller from the top stack slot. It now
  takes RIP 0 as the first frame, so the walk goes on from that caller.
  The dumps also name the faulting thread: its id, `main` or `not main`,
  and its description where Windows has one (`GetThreadDescription`,
  looked up at start-up with the main thread's id). An access
  violation's kind prints as READ, WRITE or EXECUTE; an execute fault
  used to print as a WRITE. `--test-crash-null-call` (reporting_win.c)
  crashes through a null pointer, so the walk can be checked. On a
  64-bit build of the change, that test's dumps print `EXECUTE of address
  0` on `thread ... (main)`, and the walk symbolizes with `addr2line` to
  `portCrashTestMode` (the call is a tail jump, so the test's own function
  has no frame), `main` and the CRT start-up, where before it printed
  none. `--test-crash-reporting` still prints its WRITE and frames. The
  crash itself is not yet understood. Sentry's dumps place the game's main
  thread in `portRenderWaitCompletion`, not in the fault. The reporter's
  build, with every Iron Sights setting on, the HD download and
  `GE_HDR_FORCE=1`, played Dam without a fault on the owner's RTX 3070
  laptop.
- *The caller in the Sentry report* (2026-12-20, issue 29). The fix
  above reached only the player's own `crash.log`: Sentry's handler walks
  the stack itself, and the player's four reports from builds with it
  (to 2026-12-18) still gave the crashed thread no frame and no name. The
  latest says the menu was `MENU_RUN_STAGE` with stage -1 (a mission
  starting or running: the stage reported is the pending one, -1 in
  ordinary play, which this entry first misread as a start), the render thread was waiting in the NVIDIA OpenGL driver's
  `SwapBuffers` and the main thread in SDL's window procedure. Now the
  report's `on_crash` hook (`crashContext`, reporting_win.c), which runs
  on the crashing thread, adds to the report's extra data: `pools`, how full each of the game's
  fixed pools is (FORK-146, on Linux and macOS too), `thread` (the
  dumps' thread line, `portCrashThreadLabel`), `code`, `access` (such as
  `EXECUTE of 0x0`) and `frames`, up to 12 frames as `module+0xoffset`
  from `portCrashFrameText` (main.c, declared in `port_crash.h`). At 64
  bits that is the dumps' unwind walk; at 32 bits it is the faulting
  address and, when that is 0, the return address at the top of the stack,
  since Sentry follows the 32-bit frame chain (that stack read has its
  line in `lp64_overlays_reviewed.txt`). An `IronSights.exe` offset
  resolves with `addr2line` against that build's exe at its ImageBase
  plus the offset (`objdump -p` gives it: 0x140000000 at 64 bits and
  0x10000000 at 32 in the trees tested). CI also uploads that exe's
  symbols to Sentry.
  `--test-crash-null-call-thread` makes the same crash on a thread named
  `ge-test-crash`. `test_sentry_windows.py` runs both null-call modes and
  checks the extra data. On both widths' builds of the change it passed
  every case. Its x64 reports gave `thread N (main)` and
  `thread N (not main, ge-test-crash)`, `EXECUTE of 0x0`, and frames that
  `addr2line` resolved to `portCrashTestMode`'s call line, `main` and the
  CRT start-up, or to `testCrashThread`. The 32-bit reports gave the same
  thread lines and the same caller lines.
- *Where a freeze was* (2026-12-26). The stall watchdog's report said only
  that the game froze: 100 of them from 22 players since 2026-11-03, one
  player's on 16 releases, with the stack only in that player's own log. Now
  the watchdog walks the main thread and the render thread
  (`port/crash/stall_win.c`; a thread asks to be watched with
  `portStallWatchThread`, which `portRenderThreadProc` in video.c calls),
  prints the render thread's stack in `crash.log` after the main thread's
  three samples, and sends both. The report has them as Sentry stack traces,
  whose addresses Sentry resolves with the release's uploaded symbols, and as
  text in its extra data (`main`, `ge-render`), with `stuck`, `why` (`frames
  frozen`, or `tasks frozen, frames alive`), `seconds` since launch, stage,
  menu, frame and the pools. `stuck` is the thread Sentry is told to show
  first and group by: the render thread when it is still on a job, since the
  main thread then only waits for it, otherwise the main thread. Freezes with
  different stacks should therefore become separate Sentry issues, no longer
  all IRON-SIGHTS-3; that grouping and Sentry's own resolving of the
  addresses are not yet seen on a real report. A thread is stopped only while
  its stack is read. When the watchdog fires, and what it does then, is
  unchanged.
  `--test-stall-reporting` now freezes the game for the watchdog to find (exit
  status 3, about 8 seconds) where it used to send the report itself.
  `test_sentry_windows.py` checks that report's threads, addresses and text;
  all 11 cases pass on both widths' builds. Sentry's helper,
  `sentry-crash.exe`, leaves about 3 s after the watchdog ends the game, so
  the suite's cleanup waits for it (CI's faster runner met it). With Dam
  played hidden from a scratch folder and one thread suspended from outside
  the game, the render thread or the main thread at each width, all four
  freezes were reported within 0.1 s of the dump, in 23 to 24 KB, and
  `addr2line` resolved the frames to the wait (`paceSleepMs`,
  `portPumpEvents`, `osRecvMesg`, `bossMainloop`) and to the stuck place
  (`gfx_sp_tri1` under `gfx_run` and `portRenderThreadProc`). At 32 bits a
  walk ends early in a DLL that keeps no frame pointers, as SDL2.dll does
  while the render thread is idle.
- *Slow is not frozen* (2027-01-01). The first ten freeze reports with stacks
  (2026-12-27 to 2027-01-01, seven players) showed mostly games that were
  probably slow, not stuck, and that the watchdog had closed: four were
  compiling shaders in the driver during the first frame (IRON-SIGHTS-J, K, M,
  R), three were in `CreateProcessW`, starting the game again after an in-game
  update (Q), one waited in `glFinish` for a loading frame (H) and one read
  the Enhanced fonts from disk as Options opened (N). The tenth waited in the
  driver's `SwapBuffers` (P), which nothing here changes. The watchdog allows
  about 4 s without a frame and 16 s without a drawing task, and the shader
  prewarm builds every listed program in one frame. Now such work is a *slow
  step* (`portSlowStepBegin`, `PortSlowStepScope` in
  `port/include/port_modal.h`): it names itself and the longest it may take,
  the watchdog waits that long and no longer, and a step that begins or ends
  counts as progress. The steps: each shader and each room shader (60 s), a
  stage's load and each loading frame (60 s), the restart into an update (60
  s) and each Enhanced font file read (30 s). A step past its time is reported
  as before and named (`overdue` in the extra data, `past its time` in
  `crash.log`). A real freeze inside a stage's load is therefore found after
  60 s where it took 4; in play nothing changes. The prewarm still runs in one
  go, since spreading it over frames would let the title run on behind the
  load's black screen. Only Windows has the watchdog; elsewhere the calls are
  empty. No setting and no per-frame cost in play beyond one test, so no
  benchmark.
  Validation: with a temporary 250 ms wait added to each of the 95 programs,
  the old watchdog closed the game 7.7 s after launch with the render thread
  off and 19.7 s with it on, the two kinds of report seen; with the slow steps
  both runs finished the prewarm and were running after 51 s. With Dam played
  hidden and one thread suspended from outside, the main thread's freeze was
  still reported after 6.9 s and the render thread's after 19.0 s.
  `--test-stall-slow-step` holds a step for 9 s, which must not end the game,
  then one that never returns, which must; `test_sentry_windows.py` runs it as
  its twelfth case. That the players' own machines were only slow is inferred
  from the stacks, not shown.
  On the `upstream-1.1.0` branch (FORK-148) the watchdog is in
  `port/src/crash_handlers.c`; a slow step there also counts as progress of
  upstream's loader count.
- *The stage in a report* (2027-01-01). Every crash and freeze report said
  `stage: -1`: the reporters and `crash.log` read `g_MainStageNum`, the stage
  asked for next, which is -1 in play. They now read `g_StageNum`, the one
  loaded, on Windows, Linux and macOS. A freeze made on Dam now reports stage
  33. A crash before launch gives 90, the title screen, which the Linux and
  macOS crash tests now expect.
- *Profiler.* At 64 bits `port_profile.c` compiles a stand-in that says
  `GE_PROFILE` is not available yet (WIN64-003); it tests `_WIN64`, since
  `bench/stock.py` compiles the file into stock trees.
- *Gates.* CI's tests job installs the x86_64 MinGW compilers
  (`ci_dependencies.py`'s tests profile, with their win32 alternatives) and
  the SDL2 MinGW package, configures `build/lp64/gate-mingw` and runs the
  three `lp64_diagnostics.py` checks over it with the Linux gate trees.
  `test_abi_probe.sh` compiles and links the layout probe with the x86_64
  MinGW compiler (its static assertions; the run-time checks need Windows).
  The overlay review (`lp64_overlays_source.py`) no longer treats `_WIN32`
  as undefined at 64 bits; its 15 newly visible sites have verdicts
  (13 `typed`, 2 `dead` in the 32-bit profiler).
- *Windows ABI findings.* MinGW lays bitfields out by Microsoft's rules at
  both widths, so `struct image_entry` and `Gsetcolor` are 12 bytes on
  Windows, not 8 (the shipped 32-bit exe included). `Gsetcolor` is unused on
  a PC. `chrprop.c`'s guard-shot impact check stepped `g_Textures` by 8
  bytes, so on Windows it read another texture's `hitSound` and could
  spark on water or snow or skip the effect elsewhere; it now reads the
  field, which on Linux is the same byte and nibble, and its two reviewed
  overlay lines are gone. The probe asserts 12 bytes under `_WIN32` and 8
  elsewhere. The N64 read this nibble as `hitTexture` (IDO packs bitfields
  from the top bit, as `chrprop.c`'s impact-sound comment says, and
  `romdataImageTableApply` takes `hitTexture` from bits 24 to 27 of an
  entry's first word); every PC build read `hitSound` there. A follow-up
  change makes the check read `hitTexture`, with a PORT comment. A scan of
  the stock ROM's table (cdata+0x28570, 2,698 entries; output kept out of
  Git) found the two fields differ only for textures 653 to 655 (`hitSound`
  HIT_GLASS, `hitTexture` HIT_GLASS_XLU), and none is HIT_WATER or HIT_SNOW
  in one field but not the other (8 entries are in both), so the check's
  result is unchanged for every stock texture: no stock gameplay, picture
  or comparison stream changes, and the pins in
  `lp64_equiv_expected.txt` stand. Only a modded table whose two fields
  disagree on water or snow sees the N64's behaviour now. The probe's
  run-time `hitSound` nibble check stays, its comment saying no site
  depends on it.
- *Smaller fixes for the MinGW tree.* `include/string.h`'s PC block
  prototypes `strcmp` (and `_stricmp` on Windows), which also removes the
  `port_build_time.c` line from `lp64_unprototyped_allowed.txt`;
  `audio_pc.c` prototypes `memmove`, which MinGW's SDL headers do not
  declare. `lp64_boot.py` copies `SDL2.dll` beside the executable it runs.
  The 64-bit warning comment in `CMakeLists.txt` lists the MinGW tree's two
  extra macro-redefinition warnings, which have no option.

**WIN64-002: plays and matches.**

- *The run tools on Windows.* `lp64_play.py run --video`, `lp64_equiv.py
  run --video` and `audit_buffers.py --mission-smoke --video` run natively
  from Windows' Python. SDL's offscreen driver cannot make a GL context on
  Windows ("Could not initialize OpenGL / GLES library"), so
  `lp64_play_run.py` sets `SDL_VIDEODRIVER=windows` there
  (`host_video_driver`) and each case opens a real 640x480 window on the
  desktop, input off; elsewhere it stays `offscreen`. `run_copies.py`'s one
  executable copy carries `SDL2.dll` and links it beside each case's copy.
  Windows runs are video runs: the 64-bit headless tree does not link on
  Windows.
- *Windows logs in order.* The Windows C runtime buffers a redirected
  stderr, unlike glibc, so a harness run's `ge:` lines (stderr) came out
  late, out of order with stdout's `load_bg_file` lines and once split
  mid-line by the frame-limit line; `lp64_play.py peaks` then put 27 of 341
  pool and stage pairs in the wrong level. `portDirectLaunchLog`
  (`port/src/main.c`) now makes a redirected stderr unbuffered on Windows,
  as the direct-launch log already was. A pool use is printed at a stage
  unload and at exit, never per frame.
- *Streams byte for byte.* The simulation trace (`port_simtrace.c`) and
  the picture digest (`port_gfx_digest.cpp`) open their files `"wb"`: in
  text mode a Windows build wrote CRLF lines, which the stream readers
  refused (`rooms=0:811c9dc5` with a trailing CR). Linux is unchanged.
- *Maths.* `lp64_libm_sweep.c` built with MinGW x64 and the comparison
  build's three maths files prints the six pinned hashes (`sinf cc151db4`,
  `cosf 4c162bf1`, `tanf e3ccc704`, `atanf f160154d`, `expf 8be3a4cd`,
  `powf 648805d1`). With MinGW's own C library, `tanf` and `atanf` match
  and four differ: `sinf 902caeb5`, `cosf e4754375`, `expf 30a1a4f5`,
  `powf 1c4c5c98`. Shipped builds keep their C library's maths (the plan's
  anti-goal), so a shipped 64-bit Windows build computes those four
  otherwise than a shipped Linux build, as the 32-bit Windows build always
  has. `test_compare_math.c` fails under MinGW only in its reference:
  MinGW's double `sin` is far off for huge arguments
  (`sinf(0x1.59d074p+67)`); it is not one of the gates.

- *WIN64-002 evidence* (2026-11-27, on the owner's laptop with its RTX 3070
  Laptop GPU, Windows 11; the tree is 4fde028 with this change):
  - The play sets `demos,stages,stops,menus,tours,attract,sound` on
    `build_win64/IronSights.exe`, natively with `--video`: `OK: 119 of 119
    cases` (about 45 minutes at 7 jobs), and `lp64_play.py peaks --budget
    scripts/port/lp64_budgets.txt` over their logs: `OK: 320 pool and stage
    pairs within budget`. The two sound recordings are 22,050 Hz stereo,
    30 s, peaks 15,027 and 22,392. Before the stderr change the same sets
    also passed 119 of 119 but the budget check failed 27 of 341 pairs.
  - `audit_buffers.py --mission-smoke --video --frames 1800 --jobs 4`: 20 of
    20 missions pass.
  - The comparison (verification 4 and 5): `build/lp64/cmp-win64-video`
    (MinGW x64) and the Linux `build/lp64/cmp-x64-video`, each `lp64_equiv.py
    run --video --repeat 2` over the 38 cases: both `OK: 38 of 38 cases ran`
    and `agree with themselves`, and `compare --streams sim,gfx,snd --expect
    scripts/port/lp64_equiv_expected.txt` prints `OK: 38 cases, 100
    streams, 100 identical, 0 as recorded`, so no `x64:win64` line is
    needed; a comment in that file says so. The Linux run's executable
    predates the stderr and `"wb"`
    changes, neither of which changes a Linux build's behaviour.
  - Drawn pixels: `--draw --shots 1800` on six cases (Dam, Facility,
    Surface, Jungle, Cradle, 4-player Temple) on both builds; under equal
    digests 70,017 to 150,228 of 307,200 pixels differ, largest channel
    difference 46 to 144, which is NVIDIA's GL against Mesa's llvmpipe.
    Side by side, Cradle and Temple 4-player show the same geometry,
    guards, HUD and split screens, with filtering and edge differences
    only. The Linux drawn runs passed their screenshot tick but hit the
    harness's 445 s limit before the end (llvmpipe drew about 8 pictures a
    second); only their screenshots were used.
  - `bench.py run --smoke` (32-bit `build_win/IronSights.exe` as w32 and
    `build_win64/IronSights.exe` as w64, both built from this tree, visible
    window, quiet machine), average fps and render ms, w32 to w64:
    default preset cradle-fight 541 to 607 (+12%), render 1.43 to 1.33 ms;
    dam-walk 872 to 996 (+14%), 0.76 to 0.69 ms; temple-4p 654 to 693
    (+6%), 1.30 to 1.26 ms. Matched preset cradle-fight 696 to 749 (+8%);
    dam-walk 1161 to 1249 (+8%); temple-4p 816 to 866 (+6%). Run-to-run
    range 1 to 6%. The 64-bit exe is faster in every cell, as on Linux
    (FORK-089).
  - `late_load_audit.py` on every stage (26) with each exe (2 minutes
    each, the machine otherwise idle), then `--compare` by kind and name:
    19 of 26 stages logged the same late events. Jungle logged 1,648
    against 829 on the 32-bit exe, its room loads: the 64-bit special-portal
    walk marks Jungle's portals as the N64 does, the 32-bit one applies only
    the first record (the `i686:x64 stage-jungle` lines of
    `lp64_equiv_expected.txt`). Basement, Caves, Complex, Library and Temple
    logged the title screen's `PlegalpageZ` late on the 64-bit exe (stage 90,
    which LP64-006 Task 11 traced to that screen's timing) and one 8x12
    upload fewer; Stack one 8x12 upload more. No mission or arena gained a
    late load of its own.
  - `compare_win32.py commits HEAD WORKTREE`: `.text`, `.rdata`, `.data`,
    `.reloc` and `/4` differ. A per-function comparison of the two
    disassemblies with addresses removed names only `_main`, where
    `portDirectLaunchLog` is inlined; the trace's `"wb"` is a string in
    `.rdata`, and the picture digest is compiled only into comparison
    builds.
  - The run folders (`build/lp64/play/win64-*`, `build/lp64/equiv/win64-*`,
    `build/lp64/smoke/win64`), the Windows comparison tree
    `build/lp64/cmp-win64-video`, the audits' and benchmark's output and the
    scratch maths sweep were deleted after these figures were taken; the
    commands above rebuild them.
  - The ROM-free tests of the run tools pass in the container
    (`test_run_copies.py`, with new tests for the DLL link and the driver
    choice, the `test_lp64_play*.py`, `test_lp64_equiv*.py`,
    `test_audit_buffers.py` and `test_late_load_audit.py` files).

**WIN64-003: crash reporting and tooling.**

- *Sentry x64.* `sentry_tools.py build` and `stage` take `--arch x86` (the
  default, so the 32-bit CI job is unchanged) or `--arch x64` (`-A x64`, its
  own build folder); `sentry-build.json` records the architecture and
  `stage` refuses a runtime of another one. CI's `sentry-sdk` job builds and
  caches both, the x64 runtime as the `sentry-msvc-x64` artifact, which
  WIN64-004's job will package. `reporting_win.c` needed no width change (it
  loads `sentry.dll` from the exe's folder by name); it now sets the
  `architecture` tag from `portBuildArchitecture()` (`i686` or `x86_64`), as
  `reporting_linux.c` does, so the 32-bit exe's events gain it too.
  `test_sentry_windows.py` expects the image `arch` and tag the exe's PE
  machine implies.
- *Profiler at 64 bits.* `port_profile.c` samples a 64-bit exe again
  (WIN64-001 had a stand-in). Sample words are pointer-sized at 64 bits
  (96 MB of samples) and stay 32-bit at 32 bits. The walk unwinds with
  `RtlVirtualUnwind`, finding each function's unwind entry by a binary
  search of its module's own exception directory, from a module list the
  sampler refreshes while no thread is suspended; `RtlLookupFunctionEntry`
  is not called there, since it takes the loader's function-table lock,
  which a suspended thread loading a DLL may hold, and the sampler starts
  while DLLs load. A function without an entry is a leaf, its return
  address on top of the stack. The file stays `# ge-profile 1`.
  `bench_profile.py` reads the exe's PE header for its machine and
  preferred image base, rebases each address in the exe from its `M` line
  to that base, names symbols with the matching container `nm`, drops the
  i686 compiler's leading underscore so 32-bit and 64-bit runs compare row
  by row, and sets the pump aside under either spelling.
- *Tooling.* `audit_mission_cheats.ps1` copies `SDL2.dll` from the exe's own
  folder. `audit_states.ps1` and `audit_state_effects.ps1` read the exe's PE
  machine and refuse a 64-bit exe by name (no suspend points at 64 bits)
  before making any folder. `hand_gallery.py generate --executable`
  refuses a 64-bit Windows exe by name: the references are the 32-bit
  exe's pictures. That check lives in the new `scripts/port/pe_machine.py`
  (tested by `test_pe_machine.py`, run in CI's tests job), so the gallery
  tool stays within its recorded length baseline with one import line.
  `bench/stock.py --arch x64 --ref <commit>` builds a
  64-bit ref with the x86_64 toolchain and SDL, and refuses `--arch x64`
  for the stock 1.0.2b baseline. `late_load_audit.py`, `soak.py` and
  `bench.py` already took `build_win64` (WIN64-002 ran two of them).
- *WIN64-003 evidence* (2026-11-27, the owner's laptop, Windows 11 with
  MSVC 19.40 from Visual Studio 2022 Community):
  - `sentry_tools.py build --arch x64` built the pinned SDK (0.17.4,
    7403135) with `-A x64` in a few minutes; `stage --arch x64` copied it
    into `build_win64`, configured with `MIDAS_SENTRY_INCLUDE_DIR`.
    `test_sentry_windows.py --build build_win64` passed all nine cases
    against its loopback receiver (enabled, opt-out, missing SDK, override
    off, healthy, toggle off, read-only toggle off, watchdog, offline
    retry); the captured fatal event names its image `arch: x86_64`, has
    the tag `architecture: x86_64` and a 7-frame stack, and `crash.log`
    held the in-process handler's dump.
  - One profiled `bench.py` run of dam-walk with each exe
    (`--env GE_PROFILE=profile.txt`): 7,808 samples from the 32-bit exe,
    7,600 from the 64-bit one; `bench_profile.py` named the 64-bit stacks
    through `nvoglv64.dll`, `SDL2.dll` and `msvcrt.dll` back to
    `bossMainloop`, `lvlRender`, `gfx_run` and `portRenderThreadProc`. Render
    thread 1.29 ms a frame at 32 bits, 1.13 ms at 64; game thread 0.45 and
    0.30 ms beside 0.84 and 0.83 ms waiting in the pump. The difference
    table also shows the 64-bit walk's reach: the swap's driver time
    (`gfx_sdl_swap_buffers_begin`, 0.39 ms inclusive) is charged to its
    caller at 64 bits and lost at 32.
  - The state audits refused `build_win64/IronSights.exe` with their
    message; `audit_mission_cheats.ps1 -Executable
    build_win64/IronSights.exe` ran and wrote its screenshot;
    `hand_gallery.py generate --executable build_win64/IronSights.exe`
    stopped with its message; `stock.py --ref HEAD --name win64check --arch
    x64` built a PE32+ x86-64 ref with its `SDL2.dll` (deleted with
    `--clean`), and `stock.py --arch x64` alone stopped at the baseline.
  - `lp64_overlays.py check --no-defects`: 1633 sites, all reviewed (the
    64-bit leaf read `*(const DWORD64 *) context->Rsp` is `typed`, the
    32-bit `sWords` line is gone with its cast, and the frame-pointer read
    is `dead` under `#ifndef _WIN64`); `lp64_casts.py check`: 24 truncating
    casts, all allowed. On a MinGW gate tree configured as CI's,
    `lp64_diagnostics.py gate` compiled 392 files with 0 failures and
    `narrowing --check` found 0 narrowings. `compare_win32.py commits HEAD
    WORKTREE`: `identical in loaded code and data; .buildid differs` (its
    README configuration has no Sentry header, so it does not compile the
    new tag; the released 32-bit exe, built with one, gains that call). The
    tests of the Sentry tool, the profile reader, the gallery, `pe_machine`,
    the overlays, the benchmark and the distribution pass in the container.
  - Not done here: an event in the real Sentry project and symbolicated
    with uploaded debug files, which needs CI's upload token and a package;
    WIN64-004's Windows x64 job uploads them, and the owner checks the
    event.

**WIN64-004: package, release and hand-over.**

- *Package.* `package_windows.py --arch x86|x64` (x86 the default) takes its
  names from a table of two targets, as `package_linux.py` does: the x64
  zip is `Iron-Sights-windows-x64.zip`, written beside
  `SHA256SUMS-windows-x64.txt` and `windows-x64-build-info.json` so both
  targets' files fit in one release (the x86 names are unchanged). Every
  `.exe` and `.dll` packed must be the target's PE machine and
  `sentry-build.json` the target's architecture; the packager refuses
  otherwise. `release_inputs.py --arch` names the compiler and build folder
  (`build_win64`) and records the architecture. `ci_dependencies.py` has a
  `windows-x64` profile: the x86_64 MinGW packages and ccache, their win32
  alternatives, and a ccache key from the x86_64 compilers.
- *CI and release.* `windows-release.yml` gains `windows-x64` (the
  `windows` job's steps with the x86_64 toolchain, `-DGE_POINTER_BITS=64`,
  the `sentry-msvc-x64` artifact, the x64 exe's debug-file upload, `stage
  --arch x64`, `package_windows.py --arch x64`, `release_inputs.py --arch
  x64`, and a `windows-x64-player-package` artifact) and
  `sentry-smoke-x64` (`test_sentry_windows.py` on the x64 zip, ROM-free, on
  the Windows runner). `publish` needs both, checks the x64 checksum file
  and that its build info names the release's commit and `x86_64`, attests
  the x64 zip beside the others, and attaches it with its checksum, build
  info and build inputs. The release notes say which Windows zip to choose.
- *Texts.* The README's download section names the x64 zip and what it
  lacks, and its build step no longer says the x64 build lacks Sentry and
  the profiler (stale since WIN64-003). `START-HERE.txt`, shared by both
  zips, says which is which and where `build-info.json` names the
  architecture. The watch already says "Suspend points are unavailable in
  64-bit builds".
- *WIN64-004 evidence* (2026-11-27, the owner's laptop): `package_windows.py
  --arch x64 --build build_win64` built the zip; extracted, its five PE
  files (`IronSights.exe`, `SDL2.dll`, `sentry.dll`, `sentry-crash.exe`,
  `sentry-wer.dll`) are all machine 0x8664 and its inner `SHA256SUMS.txt`
  verifies; `test_sentry_windows.py --package` passed its nine cases on the
  zip; `lp64_boot.py --expect-run --frames 600` passed the extracted exe,
  and `audit_buffers.py --mission-smoke --video` passed 20 of 20 on it
  (verification 10). The tests of the packager (31, with new ones for the
  x64 names, the machine refusals and the Windows half of the publish
  job), the dependency profiles, the gallery, the overlays check, the
  Sentry tool and `pe_machine` pass in the container. CI on 9352f21 passed
  every job, `windows-x64` and `sentry-smoke-x64` included, and `publish`
  released `build-442.1-9352f2162b26` with `Iron-Sights-windows-x64.zip`
  (15,224,648 bytes), `SHA256SUMS-windows-x64.txt`,
  `windows-x64-build-info.json` and `windows-x64-build-inputs.json` beside
  the x86 zip; the downloaded zip matched its checksum, `gh attestation
  verify` passed it, and the README's latest-download link resolves.
  - The real Sentry project, with the owner's permission ("Yes, send it"):
    the released zip's exe (CI's build of 9352f21), extracted into an
    isolated folder and run once with `--test-crash-reporting`,
    `GE_SENTRY_ENVIRONMENT=windows-x64-check` and `GE_SENTRY_DEBUG=1`,
    crashed with 0xC0000005, and `sentry-crash.exe` sent the native-stack
    envelope (20,436 bytes) to the project's ingest, which answered `HTTP/1.1
    200 OK`; the event is `cf3a5f62a4494567ce6497b036c02b94`, level fatal,
    release `iron-sights@9352f21...`, tag `architecture: x86_64`. The owner
    saw it symbolicated and had it read in their Chrome: issue
    IRON-SIGHTS-7, titled `testCrashFault`, its stack `testCrashFault
    (reporting_win.c:250)`, `portCrashTestMode (reporting_win.c:264)`,
    `main (main.c:976)`, `__tmainCRTStartup (crtexe.c:272)`,
    `WinMainCRTStartup (crtexe.c:162)`, then `KERNEL32.DLL` and `ntdll`, with
    the tag and device architecture `x86_64`, the `build_run` of CI run
    46090571572 and `build_dirty: false`. This is the real-Sentry half of
    verification 6. The folder was deleted afterwards.
  - The owner's play session (verification 11, first part): the released
    zip of build-443.1 (c7bd037, x86_64, CI, clean), extracted into
    `Downloads`, played fullscreen with keyboard and mouse-look through Dam
    and Facility, both ending `all_objectives_complete=1`, HDR off at the
    end (`hdr_output=0`), the owner's texture pack in `Data/TexturePacks`.
    `lp64_play.py peaks --budget` over its `ge_direct.log`: 27 of 28 pool
    and level pairs within budget; Facility's vertex pool peaked at
    143,024 of 262,144 bytes (the measurements' largest was 98,016). As
    the 64-bit rule asks, and as the owner's Dam did in LP64-007 Task 10,
    Facility's one-player vertex pool is raised at 64 bits to 286,048
    bytes (`port_lp64_budget.c`, `lp64_budgets.txt`); Dam's 143,920 of
    289,248 stayed under half. On the raised build the seven play cases
    that visit Facility pass and `peaks --budget` over them gives `OK: 25
    pool and stage pairs within budget`, Facility's pool printing 286,048.
    That raise was then superseded by a floor (the next item).
  - *The 64-bit vertex pool floor* (after WIN64-004, the owner's ruling
    "Yes, raise all"). Both owner sessions used about 1.47 times the
    automated runs' largest vertex peak (Dam 144,624 against 98,912,
    Facility 143,024 against 98,016), and scaled so, Bunker 1, Silo, Runway
    and one more stage would pass half of 256 KB; a full pool stops the
    game ("Frame data buffer exhausted", `port_dyn.c`). So every stage's
    vertex pool at 64 bits is at least 512 KB a player
    (`PORT_DYN_VERTEX_MIN_PER_PLAYER` in `port/include/port_dyn.h`, read by
    `portDynVertexCapacity`); 32-bit builds keep 256 KB. The Caverns, Dam
    and Facility rows of `port_lp64_budget.c` (LP64-006 Task 11, LP64-007
    Task 10 and the item above) fall below the floor and are gone, and
    each vertex pool line of `lp64_budgets.txt` keeps its peak and case at
    its stage's new size (524,288, 1,048,576 or 2,097,152 bytes for one,
    two or four players). The cost is 512 KB more of the stage bank a
    player (two frame buffers of 256 KB more each). `test_dyn.sh` checks the floor at both widths.
    Checked on the owner's laptop: `test_dyn.sh` passes at 32 and 64 bits;
    the play sets on the floored `build_win64` pass 119 of 119 and `peaks
    --budget` gives `OK: 319 pool and stage pairs within budget`; the 38
    comparison cases on a Windows x64 comparison build of the commit before
    (3d09320) and of the change, `--video --repeat 2` each, both agree with
    themselves, and `compare --streams sim,gfx,snd` of the two prints `OK:
    38 cases, 100 streams, 100 identical, 0 as recorded`, so the floor
    changes no simulation, picture or sound; `compare_win32.py commits HEAD
    WORKTREE`: `identical in loaded code and data`. The trees and run
    folders were deleted afterwards.
    The log's late loads are HD texture uploads from the owner's pack and
    the front end's, kinds the late-load audit found alike at both widths.
    Not covered by the log: a gamepad (none was used: "no pad pressed
    anything during the intro"), a switch to windowed, and HDR on. The
    owner closed WIN64-004 without them ("Skip them, close it"), so those
    three stay untested on the x64 build. CI on 0e6b432 passed every job
    and published `build-446.1-0e6b43252098` with the raised pool. The local package and
  its extracted copy were deleted.

**Why it differs from upstream.** The inherited baseline builds Windows only
as a 32-bit program, and so does this fork today.

**Owner's decisions (2026-11-27, "Accept the plan with your
recommendations").** A second Windows download beside the 32-bit zip, which
stays the default and keeps suspend points; the x64 zip ships without
suspend points, as every 64-bit build does; four milestones; the 64-bit
plan's Windows x64 non-goal lifted; and a `build_win64` tree beside
`build_win`, so `build_win/IronSights.exe` stays 32-bit.

**What was measured** (2026-11-27, `main` at 990f914, on the owner's laptop
with its RTX 3070 Laptop GPU, in a throwaway copy of the `goldeneye` image
with Ubuntu's x86_64 MinGW-w64 GCC 13 added, building from `git archive`
in the container; the scratch toolchain file, script and patch were under
the ignored `build/win64-probe/`). The plan gives each with its file
reference:

- With the refusal commented out, 3 of 356 headless and 3 of 389 video
  compile steps fail, all in the port layer: the crash handler
  (`port/src/main.c`, x86-32 `CONTEXT` registers and an EBP walk), the
  profiler (`port/src/port_profile.c`) and the `#error` off Linux in
  `port/src/port_lp64.c`. No file in `src/` or `port/fast3d/` failed.
- The Windows link options (`CMakeLists.txt:136-138`) carry `-m32`, a fixed
  0x10000000 image base and `--disable-dynamicbase` at every width. Without
  them, and with the three files patched, the video tree links a PE32+
  x86-64 executable; the headless tree does not link on Windows.
- The manifest's `processorArchitecture="x86"`
  (`port/win/ProjectMidas.manifest`) stops the 64-bit exe before `main`
  with `0xC000007B`. With `amd64` it booted 600 front-end frames from an
  isolated folder, exit 0, on the RTX 3070, with every checked address above
  4 GB, but logged the memp arena at 0x20000000: `port/src/pcsched.c`
  tests `_WIN32` before `IS_64_BIT` there and never checks it.
- Crash reporting, the profiler's samples, packaging, CI and several tools
  are x86 or `build_win` only, read in the code and not run.

**Validation.** The plan's probe (above) was its input, not a check; its
run folder (`build_win/win64-probe-run`) and scratch trees were deleted.
WIN64-001, on the owner's laptop (RTX 3070 Laptop GPU) and in the rebuilt
`goldeneye` image, on the tree merged with `main` at 97bd75d:

- `build_win64/IronSights.exe` is a PE32+ x86-64 executable; the video
  build prints the 11 known C++ warnings and the two MinGW ones.
  `lp64_boot.py --expect-run --frames 600` passes it (`OK: ran 600
  frames`), and its log has `ge: lp64: address space OK: memp arena
  000002758AAE0000, high arena 000002758EAE0000, ROM image ..., executable
  image 00007FF627520000, ...`: every region, the memp arena included, is
  above 4 GB (verification 2).
- `--test-crash-reporting` prints the full SEH dump at 64 bits; its unwind
  backtrace symbolizes with `addr2line` to `testCrashFault`
  (`reporting_win.c:247`), `portCrashTestMode`, `main` and
  `__tmainCRTStartup`, and `StackWalk64` gives the same frames. Before the
  signal-handler change the same test exited 139 after only the
  first-chance lines. `GE_STALLTEST=1` makes the watchdog print three
  samples walking through `ntdll.dll` and `KERNELBASE.dll` into the game's
  `main`, then exit 3.
- The three `lp64_diagnostics.py` checks pass over `build/lp64/gate`,
  `gate-video` and `gate-mingw` together; `lp64_pointer_types.py check`
  (121 types), `lp64_overlays.py check --no-defects` (1633 sites, all
  reviewed) and `lp64_casts.py check` pass. `test_abi_probe.sh` passes its
  32-bit, 64-bit and MinGW x64 halves, and the MinGW-built probe, run
  natively on the laptop, passes its run-time checks too (`ABI probe OK
  (64-bit)`). (A scratch compile with the i686 MinGW compiler fails only
  the assertion written for i686 Linux's demo header; that half is not
  part of the test.) Verification 1.
- `compare_win32.py commits HEAD WORKTREE` (HEAD 97bd75d) reports `.text`
  differing only in `chraiDefaultWeaponFireHandler` (1351 bytes, the
  `chrprop.c` fix), with the `.reloc` and `/4` bytes that follow from it,
  and `.rsrc` (the manifest). Before the `chrprop.c` fix an earlier
  comparison named `portFirstChanceAV` too, which an ordering change in its
  32-bit branch had caused; that branch now matches its old code exactly.
  Verification 7.
- In the container: `test_pointer_bits.sh` (cases 1 to 8d, 5a to 5c
  included), `test_lp64_address.sh`, `test_lp64_notice.sh`,
  `test_audio_synth.sh`, `test_hit_sound.sh`, `test_build_time.sh`,
  `test_harness_widths.sh`, `test_mema_order.sh`,
  `test_lp64_typed_reads.sh`, and the Python tests of the overlay,
  static-check, diagnostics, boot, dependency, comparison and gallery tools
  pass.
- CI on 4fde028 (WIN64-001 rebased onto `main`) passed every job; the
  tests job's MinGW gate tree logged `build/lp64/gate-mingw: 392 files
  compiled, 0 failed`.
- Not run in WIN64-001: a mission or play set on the 64-bit Windows exe
  (WIN64-002), Sentry (WIN64-003), and the Linux play
  sets; the Linux code paths changed only by the field read in
  `chrprop.c`, the `strcmp` prototype and `audio_pc.c`'s `memmove`
  prototype. No benchmark or late-load audit: nothing here runs per frame
  or loads anything.

**Rules for a change (2026-12-05):** AGENTS.md's sentences on the MinGW x64
gate tree and on running the harnesses from Windows' Python are now a
section of
[the 64-bit rules](../scripts/port/native_64bit_rules.md#windows-x64-trees-and-runs),
word for word; AGENTS.md keeps the plan's bullet and points there
(FORK-012).

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Tasks 10 and 11,
2026-12-29) the Windows x64 game is built from upstream 1.1.0's files with
SDL3 (`-DSDL3_MINGW_ROOT=.../SDL3-3.4.18/x86_64-w64-mingw32`), in the
worktree's `build_win64`, with no warning. The text above describes `main`,
and still names `SDL2.dll` and `crash.log` where the branch has `SDL3.dll`
and upstream's dated crash logs.

- Package. `package_windows.py --arch x64` made
  `Iron-Sights-windows-x64.zip` (20,270,257 bytes) from that tree with
  `SDL3.dll`, `SDL3-LICENSE.txt`, the Sentry files and
  `rcheevos-LICENSE.txt`. The README's x64 row and build line name SDL3.
  It was made locally and not published; CI's Windows jobs run on `main`
  alone.
- Checked on the final game, hidden (FORK-089 has the 64-bit runs): the
  mission smoke 20 of 20; the load census the same as the 32-bit game's
  for all 20 missions; the hand gallery's 108 views and 38 icons compared
  with the 32-bit branch game's on the same machine, 0 of 146 cells
  differing; a `midas.sav` from each width loaded by the other.
- Cost, measured beside `main`'s x64 game (built at 6ad60551 with this
  tree's flags; `main`'s own `build_win64` exe is a month old):
  `bench.py run --smoke --hidden`, 1920x1080, fixed tick, unpaced, median
  of three, on the NVIDIA laptop. These are hidden runs; only hidden
  figures compare with them.

  | Preset, scenario | Render ms | Game ms | Draws | Load ms |
  |---|---:|---:|---:|---:|
  | default, Cradle | 0.83 to 0.89 | 0.30 to 0.30 | 245 to 238 | 86 to 104 |
  | default, Dam | 0.51 to 0.53 | 0.30 to 0.28 | 122 to 125 | 131 to 315 |
  | default, Temple 4p | 0.68 to 0.70 | 0.71 to 0.75 | 187 to 155 | 52 to 55 |
  | matched, Cradle | 0.80 to 0.79 | 0.27 to 0.26 | 245 to 238 | 40 to 62 |
  | matched, Dam | 0.44 to 0.49 | 0.24 to 0.22 | 122 to 125 | 78 to 204 |
  | matched, Temple 4p | 0.63 to 0.69 | 0.53 to 0.55 | 187 to 155 | 30 to 30 |

  Each cell is `main`'s figure, then the branch's. The runs' own range of
  average frame rate was 0% to 5%.
  - Render time is up by 0.02 to 0.06 ms in three cells beyond the runs'
    range (Dam +5% and +11%, matched Temple +8%), and level or down in the
    others. One profiled run of each game (matched Dam and Temple) had it
    the other way, 0.46 to 0.43 ms and 0.65 to 0.60, with the display-list
    walk (`gfx_run_dl`) at 0.421 to 0.417 and 0.630 to 0.577 ms a frame
    and the game thread at 0.254 to 0.227. No function of the renderer
    stands out in the differences table. Not traced further; UPS-005
    replaces this renderer's back end.
  - Average frame rate is not comparable between the two: 295 to 467
    frames a second on `main`'s game and 517 to 1,481 on the branch's.
    The profile puts the whole gap in the buffer swap of a hidden window,
    1.65 ms a frame under SDL2 and 0.10 ms under SDL3
    (`gfx_sdl_swap_buffers_begin`). A visible run was not made.
  - Upstream's sound runs on its own thread, 0.20 to 0.23 ms a frame
    there with the dummy sound driver.
  - Loading is longer on single-player stages: Dam 131 to 315 ms and 78
    to 204, Cradle 86 to 104 and 40 to 62; Temple is level. This is
    upstream 1.1.0's own work at load (the pad overlap table, noted for
    the 32-bit game in UPS-002), not work moved into play.
  - Four-player Temple draws its four views at the same places in both
    games (pictures at frame 1,200 looked at). The branch labels a view
    `P1` where `main`'s says `PLAYER 1`, and its radar marks are shaped
    differently, which is likely where the 32 fewer draw calls go; not
    traced to its cause, and left for the Multiplayer stage.
- Late loads. `late_load_audit.py` toured the 26 stages on each game; no
  shader compiled in play on either. `--compare` finds 18 stages with the
  same late events by kind and name and 8 where the branch has fewer:
  five fewer 8x8 uploads and one fewer 8x12 upload in each of six
  multiplayer arenas, and one fewer 32x32 upload on Surface 1 and 2. No
  stage has a new late load.
  Both audits ran beside other jobs, so their timings (frames over
  budget, load milliseconds) are not recorded here; the stage's record on
  `main` has what a quiet rerun gave.
- The owner's play folder is `build_win64\upstream-1.1.0-play` in the main
  checkout: this game, `SDL3.dll` and the files the build writes beside
  it, with a copy of the saves, settings, packs and ROM from the 32-bit
  play folder of UPS-002, and without the Sentry runtime. A hidden run
  from a copy of it loaded the save and settings and played Dam.
