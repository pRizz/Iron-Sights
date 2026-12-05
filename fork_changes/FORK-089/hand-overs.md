# FORK-089 — Native 64-bit port: the later hand-overs

A page of [FORK-089](../FORK-089.md), the native 64-bit port's entry, which lists the pages in order.

**LP64-006 hand-over to LP64-007** (written at the final review's fix wave
from the review, the controller's ledger and the task notes above, and
completed at Task 17 on 2026-11-24; each patch is under
`scripts/port/lp64_patches/`, whose `README.md` says what it changes and the
commit it applies to):

- *The owner's questions* (eight; each would change the shipped 32-bit program
  or the 64-bit one's behaviour). The owner answered on 2026-11-24 (LP64-007
  decision 12): yes to 2, 4, 6 except `fabsf`, and 7, which LP64-007 Task 12
  applied in its one commit, "Apply the owner's yes answers to the 32-bit
  program" (pushed with 9de2822 and published in `build-416.1-9de2822ae91e`;
  the task 12 note above); no for now to 3 and 5; 1 and 8 still unanswered,
  since Task 10's session could not play mouse-look under WSLg. Open: 1, 3, 5,
  8 and `fabsf`.
  1. *Jungle's special-portal walk.* The 32-bit program walks Jungle's 59
     portals as ordinary ones (link order; Task 6). Fix at 32 bits:
     `portal-end-32bit.patch`. Its price at 64 bits in late loads: the
     laptop's real-x86 comparison counted 456 room loads at 32 bits against
     1,324 at 64 bits over the same 44 rooms (Task 17 Step 2); on the Mac, one
     Jungle `late_load_audit.py --no-pack --video-driver offscreen --keep` of
     the native aarch64 video build reported `1324 / 42.9` (room loads / ms,
     43 of 44 rooms toured before the mission ended, 1,663 late events), the
     costliest room load 0.78 ms in its kept `late.txt`; none is among the 25
     costliest late events, which are all texture uploads (13.5 to 20.5 ms)
     (Task 17 Step 3). *Open*: unanswered.
  2. *`image.c`'s scratch buffer.* The 32-bit program packs an odd-width 4-bit
     texture's last pixel with stack leftovers; the 64-bit one zeroes them
     (Task 8, cause A). Fix at 32 bits: `t8-zero-stack-buffers.patch`.
     *Applied* (LP64-007 Task 12, by hand as `#ifndef TARGET_N64`).
  3. *The display-list leak at 32 bits.* A 32-bit build still takes a new
     high-arena block for every list of every load (Task 11b). No patch: the
     store does not work at 32 bits as it stands, because 32-bit suspend
     images and compiled-in models hold list addresses the store would give
     back. *Open*: no for now (2026-11-24).
  4. *Save-record padding at 32 bits.* The 32-bit program stores whatever
     memory holds in a folder record's two padding bytes, which the checksum
     covers; the 64-bit one stores zeros (Task 13). Fix at 32 bits:
     `save-padding-32bit.patch`. *Applied* (LP64-007 Task 12).
  5. *The envelope's `ratel` conversion on Arm.* A positive overflow would
     part aarch64 from x86 (none was seen; Task 14). Fix, aarch64 only, never
     compiled: `t14-env-ratel.patch`. *Open*: no for now (2026-11-24).
  6. *Task 15's prototypes.* Corrections whose prototype changes the 32-bit
     program, kept as 64-bit-only guards or not applied: `t15-atan2f.patch`,
     `t15-fabsf.patch` (strict tier, `bondview2.c`), `t15-strlen.patch`,
     `t15-tanf.patch`. *Applied* but `fabsf` (LP64-007 Task 12, by hand:
     f60ed4f's 64-bit guards removed); `t15-fabsf.patch` is *open*, strict
     tier, and `fabsf` stays in `lp64_unprototyped_allowed.txt` and
     `lp64_lto_allowed.txt`.
  7. *Task 16's three fixes at 32 bits.* OP17's own map, the empty-hand guard
     and the index-0 payload bound, applied at 64 bits only:
     `t16-op17-32bit.patch`, `t16-chraction-32bit.patch`,
     `t16-index0-32bit.patch`. *Applied* at both widths (LP64-007 Task 12).
  8. *The synthesizer's parameter pool.* At the default `GE_SNDSCALE` of 2
     both widths now hold 256 records (0x80 updates); bunker2's demo drops
     updates at both widths in a comparison video build, as many a run as the
     host's pace gives it and the same at both widths in each round
     (`ge: compare: synthesizer updates dropped N`: 24 on `cmp-i686-video` and
     `cmp-a64-video` in the fix wave's first round, 34 on both in its second,
     and 34 in each of the 16 bunker2 runs of its comparison passes on x86_64
     and aarch64); no other case drops any. Raise it at both widths, at 64
     bits only (`synth-raise-64bit.patch`, Task 11's 0x124), or leave it as
     the original game has it. *Open*: unanswered.
- *Decided:* the owner accepted on 2026-11-23 that demo sound is not compared
  across widths in LP64-006 (14 of 38 cases, because a demo's fields per
  recording tick follow the host's pace). The owner also allowed, on
  2026-11-23, the sha256 pins of the comparison's explained streams in
  `scripts/port/lp64_equiv_expected.txt`; without them the whole-stream check
  would lapse when the run folders are deleted.
- *What real x86 hardware confirmed* (the owner's laptop, an Intel Core
  i7-10870H, i686 and x86_64 native in Docker on WSL 2; Task 17 Step 2): the
  nine `i686:x64` video pins of both profiles
  (`OK: 38 cases, 100 streams, 96 identical, 4 as recorded` and
  `95 identical, 5 as recorded`), so real x86 and Rosetta 2 give the same
  stream for each pinned difference; every libm line, so the 25 lines once
  marked `host:` are `explained:` and the file has no `host:` line; and late
  loads by kind and name in 25 of the 26 stages, Jungle the one that differs
  (owner question 1). *Not run there:* aarch64 (no Arm build on the laptop, so
  the nine `i686:a64` lines were not exercised there), a GPU (every video run
  of the milestone, the laptop's included, drew with Mesa's llvmpipe through
  SDL's offscreen driver), and the play sets (`lp64_play.py`), which ran only
  on the Mac.
- *What this plan added to the play harness in a 64-bit video build*
  (`PORT_PLAY_HARNESS` is 1 in every 64-bit build and in every comparison
  build, 0 in a shipped 32-bit video build; `port/include/port_playlog.h`):
  lockstep (`GE_LOCKSTEP`, `port_lockstep.c`, its branches in `pcsched.c` and
  `libultra_shim.c`), the simulation trace (`GE_SIMTRACE`, `port_simtrace.c`,
  with the `demo=` accessor in `src/game/ramromreplay.c`), the lines Task 11
  added to the older soak (`GE_SOAK`, `port_soak.c`: each lap's mappings on
  Linux and, at 64 bits, the high arena's use and the display-list store's
  counts, Tasks 11 and 11b) and the render thread's stop lines (`video.c`).
  The picture digest, the sound lock, the synthesizer's drop count and the
  in-tree maths compile only with `-DGE_COMPARE=ON`, which the packagers
  refuse. Whether a shipped 64-bit package keeps the harness is LP64-007's
  decision, as LP64-005's hand-over left it.
- *What this plan did not do* (its plan's section of that name, carried
  forward): no equivalence claimed beyond the 21 solo stages, the 14 demos,
  `temple-4p`, the menu and watch walk and one reload under two profiles (the
  other twelve arenas and seven scenarios run in LP64-005's sets and are not
  compared); no soak laps for Cuba or the arenas; no 64-bit run on a GPU; no
  change to the 32-bit game except Task 8's renumbering of Explosive Rounds'
  rows (d1170ef, six `.text` bytes), the 32-bit build staying the reference
  where it behaves oddly; no change to a shipped build's maths, sound timing
  or frame pacing; no comparison of the Windows executable with the Linux
  ones; no edit of `hand_gallery.py`, its template or the gallery; none of
  LP64-005's open owner items (`GE_KILLBOND`, `indy_commands.c`, the replayed
  pad reaching the watch rows, the five defects kept at 32 bits,
  `-D_scheduler_h_`); and not fix wave C's two damaged-ROM paths, the
  inherited unbounded reads, harnesses on macOS, `A_PAN`, `clang`, GCC 14 or
  Windows x64.
- *Pointers for LP64-007:*
  - *A pool raised past half* (decision 8's ratchet, `AGENTS.md`'s budget
    paragraph): before it lands, check the raise for a change in any
    comparison stream (`sim`, `gfx`, `snd`, a demo's sound included, which the
    comparison does not judge) and in the
    `ge: compare: synthesizer updates dropped N` counts, not only for a `gfx`
    difference from the i686 digest as Task 11 Step 6's rule says. The
    synthesizer raise changed only a demo's sound and was withheld at the
    final review (I1) for that reason.
  - *`lp64_lto.py` on clang:* a compiler that prints no `-Wlto-type-mismatch`
    tag gives a log with no mismatch lines, which `check` passes as 0 against
    0; the check is GCC 13.3's (Task 15, and the allowlist's header).
  - *`lp64_budgets.py --write`* moves a comment placed among the data lines to the header.
  - *`lp64_env.py build-images`* calls `os.getuid`, which Windows lacks, so
    the laptop built `midas-lp64-i686-video` with its `docker build` line
    (Task 17 Step 2).
  - *A container without usable Git* (the laptop's) leaves `equiv.json`
    without a commit, and `compare`'s commit note then reads `(not recorded)`.
  - *The `goldeneye` image* lacks the 64-bit `libsdl2-dev` that
    `cmp-x64-video` needs; the laptop added a layer (Task 17 Step 2), not
    committed.
  - *A demo's sound.* A replay mode that delivers a recording's own vsync
    counts in lockstep would make the 14 demos' `snd` judgeable (final review,
    recommendation 3; the decision above).
  - *Budgets at exactly half.* 47 lines of `scripts/port/lp64_budgets.txt` sit
    at exactly half (the size is twice the peak), and room memory follows the
    host's pace (Jungle's tour 202,624 bytes in one run, 239,360 in the next).
    On a host with another pace, the laptop first, `peaks --budget` may fail
    such a line by a few bytes with nothing wrong: read it as the ratchet
    decision 8 sets, raise that pool at 64 bits to twice the new peak and
    update its line (`lp64_budgets.py`), unless the run also shows an
    exhaustion line. Plain `peaks` still marks at 80 percent
    (`lp64_play_peaks.py`), and one name, `texture pool`, covers several
    pools, so a gun pool that surfaces may read as a false budget failure.
  - *`portPlaySleepMs` on Windows* (`port/src/port_playlog.c`): weak, which
    PE/COFF does not give, and its Windows branch was never compiled (Task 1,
    ledger).
  - *The aarch64 gate reads the machine from the host compiler*
    (`scripts/port/lp64_diagnostics.py`, `machine_query`): a macOS clang
    command with `-arch`, `--target` or the `arm64` spelling is read as the
    host's and has no test (Task 14, ledger).
  - *`FTOFIX32` reads its argument three times* (`include/PR/gu.h`): safe only
    because its one runtime user (`mtxutil.c:27-28`) passes plain array reads
    (Task 14, ledger).
  - *`atan2f` and `tanf`* (`port_projectile_arc_audit.c`, `sky.c`): the
    corrected `atan2f` call was never executed at 64 bits, and `tanf`'s run on
    Surface is inferred; neither path is reached by the cases (Task 15, ledger
    and FORK-089's Task 15 note).
  - *Part-cache forgetting* (`port/src/port_gdl_store.c`, rule 4): unit-tested
    only (Task 11b, ledger).
  - *32-bit pixels.* 16 of 22 cases have no 32-bit pixel comparison; the six
    sampled i686 drawn runs stopped at their limit under emulation, and a real
    x86 host could draw all 22 (Task 8, ledger).
  - *Uploads in `tex`* (`port/src/port_gfx_digest.cpp`): an upload reaches the
    digest on the frame it happens, so if a demo's `gfx` differs between
    builds in `tex` only, on a slower host, check upload timing first (Task 7,
    ledger).
  - *The renderer's trigonometry* (`port/fast3d/`, strict tier): hosted C++
    that may fuse into libm's `sincosf` or fold `std::tan`, outside the
    in-tree maths; and `sinf`, `expf` and `powf` are libm's, swept on 2^20
    inputs (`scripts/port/lp64_libm_sweep.c`) where an exhaustive sweep would
    settle decision 2 (Task 4, ledger).
  - *Routes do not turn* (`scripts/port/lp64_equiv_cases.py`): a headless
    replay acts on `P` records only, so each lockstep case keeps one facing
    and only the demos turn; turning needs an input-recording change (Task 5,
    ledger and `AGENTS.md`). `is_ramrom_flag` in recording mode has no test
    (`src/boss.c`; Task 5).
  - *The demos' headless-against-video difference* (fix round 1 of the close):
    `dam1` and `silo2` differ inside their playback, in props, from ticks 250
    and 412, between a headless and a video run of one build; not traced.
    dam1's first differing record is a dropped weapon prop
    (`M n=375 ... type=4`) with low-bit position differences, while the seed,
    players, guards' hash and `timer` agree. Leads, unconfirmed: `objDrop`
    (`src/game/propobj.c`) places an on-screen prop through `getsubmatrix` and
    `currentPlayerGetViewToWorldMtxf`, and the on-screen decision
    (`posIsOnScreen`: `getROOMID_isRendered`, `camIsPosInScreen`) and the held
    weapon's matrices (`chrRenderHeldWeapon`, called from `chrTick`) rest on
    the rooms drawn and the viewport, which may differ between the two kinds.
  - *`compare` reads `record['video']` unguarded*
    (`scripts/port/lp64_equiv_compare.py`, `compare_folders` and `pin_lines`):
    an `equiv.json` written before the field existed raises `KeyError`, and
    nothing refuses folders of mixed kinds in one comparison, which judges
    each newer folder by its own kind's pin. Fixed by LP64-007 Task 8 Step 1
    (above).
  - *`test_start_input`'s 32-bit half* (`scripts/port/test_start_input.sh`) is
    skipped in CI, which has no i386 SDL2 headers (Task 12 ruling).
  - *The 32-bit halves of the typed-read tests expect SIGSEGV*
    (`test_lp64_typed_chraction.c`, `test_lp64_typed_ob.c`): Linux; macOS
    raises SIGBUS, so run them in the containers (Task 16; the files'
    comments). (Changed by LP64-007 Task 12: with its fixes applied at both
    widths, both halves expect a clean exit.)
- *Kept deferred* (by the final review; the fix wave's changes noted):
  - Task 1 (`scripts/port/test_playlog_*.c`, `port/src/port_playlog.c`): the
    gun line is once a pass, not a tick; the hurt test asserts damage above 0,
    not the constant; `GE_PLAYSTALL` and `GE_PLAYHURT` accept a negative tick.
  - Task 2 (`port/src/port_lockstep.c`, `src/music.c`): `musicFadeTick` and
    the pump run on idle pumps (deterministic: the streams agree at every
    width); `portLockstepRetrace` counts when no send succeeded; the tick-rate
    line prints the ignored `GE_TICKHZ`; the C tests' output carries the
    pump's lines; demo FATAL, ignored `GE_TICKHZ` and render thread off have
    no ROM-free test.
  - Task 3 (`port/src/port_simtrace.c`, `scripts/port/lp64_equiv_streams.py`):
    `trackProps` subtracts before the range check; `%u` accepts a negative
    range; the CLI parses file A twice; the `M` line's `%02x` is tied to the
    reader; `Difference.a/.b` formats.
  - Task 4 (`scripts/port/package_*.py`, `port/include/port_playlog.h`,
    `test_compare_math.c`, `port/src/main.c`): the packagers duplicate a
    nine-line helper; a long comment line in `port_playlog.h`; no exhaustive
    `sinf` sweep; no NaN or infinity inputs in `test_compare_math.c`; `main.c`
    declares the log function inline. (`test_pointer_bits.sh`'s log name:
    fixed in the fix wave.)
  - Task 5 (`scripts/port/lp64_equiv*.py`): `sim-demo` drops `G` and `M`
    detail lines silently; `run` never checks the tick count against the frame
    limit; `LOW_FLOORS` is empty; long lines; no test for 1 to 14 shots.
  - Task 6 (FORK-089's Task 6 note, the plan row): `GE_ROOMLIST`
    (`src/game/bg.c`) used without saying why; the plan row omits the
    emulation caveat for `tanf`; the wording "shipped builds keep libm's
    tanf".
  - Task 7 (`port/src/port_gfx_digest.cpp`,
    `scripts/port/lp64_equiv_streams.py`): `w_select_texture_fb` leaves
    `tiles[0]` (unreachable today); `read_gfx` accepts a file ending in `C`
    lines; the content-naming test compares from the second line; a long
    comment line, and `port_gfx_digest.cpp` (498 lines) and
    `test_gfx_digest.cpp` (497) to split before either is next edited.
  - Task 8 (`port/src/port_console.c`, `scripts/port/lp64_equiv_pictures.py`,
    `test_startup_stamp.sh`): `conClock`'s `180ull`; `capture_environment`
    patches `subprocess` through `unittest.mock`; 29e0ab5 is not bisectable;
    `shots` refuses unequal `--shots` even with a shared `--tick`; `FAIL:` on
    stdout; word-splitting in `test_startup_stamp.sh`. (The bake wait now has
    a 120 s deadline and a FATAL line in comparison builds; it still spins.)
  - Task 9 (`scripts/port/lp64_equiv_streams.py`,
    `port/src/port_audio_lock.c`): owed and forced frame balance untested;
    `FRAME_SAMPLES = 368` hard-coded in the reader; a duplicated wav fixture;
    forked scenarios print nothing.
  - Task 10 (`scripts/port/audit_buffers.py`): it imports the play modules at
    load; the failure reason's expression and a timeout hiding a refusal; no
    per-mission wall time.
  - Task 11 (`port/src/port_lp64_budget.c`, `port/src/port_lp64_synth.c`,
    `scripts/port/lp64_play_peaks.py`): plain `peaks` marks at 80 percent;
    `smapsNote` drops mappings past 8,192; `portLp64SynthParamGive` clamps at
    0; the by-stage test never checks its exit status; `portLp64StageBudget`
    has no unit test; one name `texture pool` for several pools.
  - Task 11b (`port/src/port_gdl_store.c`): the `heldBelow` name; the
    `gdlForgetParts` comment. (The header's frame-rule sentence: corrected in
    the fix wave.)
  - Task 12 (`scripts/port/test_harness_widths.sh`): an exempt entry can go
    stale silently; `runs_both_widths` is textual; `fixture_problems` changes
    global lists; `AGENTS.md` names one way to pass and the check needs bash
    4.3; "under emulation" without the emulator's name. (A commented-out
    workflow line: fixed in the fix wave.)
  - Task 13 (`scripts/port/test_save_widths.sh`, `lp64_play_run.py`): the
    eeprom line on stderr; `--saves` with `--video` and a `midas.ini` in DIR
    fails without naming the cause. (`-w` silencing the `-Werror`: removed in
    the fix wave.)
  - Task 14 (`include/PR/gu.h:44`): an Arm target with a 4-byte `long` (no planned target).
  - Task 15 (`.github/workflows/windows-release.yml`, the plan): the tests
    step has no `timeout-minutes` though it holds two LTO builds; amendment 3
    narrowed by amendment 7. (`&array`, the CMake counts, `list`'s empty
    second side and documenting `check`'s match by symbol: done in the fix
    wave.)
  - Task 16 (`src/game/ob.c`): done in the fix wave (the guard on ordinary
    lines, the blank lines back, a length exception).

**LP64-005 hand-over to LP64-006** (assembled at the close from the plan's
Task 15, the controller's ledger of the milestone's reviews and the notes
above, each checked against `main` after the landing; an item that is
LP64-007's says so):

- *Demo traces.* All fourteen demos trace identically to the i686 build for
  every tick (`scripts/port/lp64_demo_traces.txt` holds fourteen `identical`
  lines and no `differs-from` line), on the plain and sanitizer aarch64 and
  the plain x86_64 headless executables, and on the x86_64 video executable
  (the close's runs). Nothing else is compared with the 32-bit build:
  pictures, sound and input recordings are LP64-006's.
- *Covered by fixtures only* (Task 7's census of the play folders, not
  repeated at the close): model node opcodes 0, 3, 5, 6, 7, 11, 14, 15, 16,
  17, 19 and 20 and setup prop record types 0, 15, 16, 31 and 41, which no run
  loads. That census was taken before the strict batch landed; LP64-006 reruns
  it on the landed code.
- *Pools.* Raised in this milestone: only room memory in multiplayer Statue,
  to twice its peak at 64 bits (839,200 bytes; Task 13, decision 10). Largest
  shares at the close, over the plain headless and plain video folders: room
  memory 68.2 percent (`tour-aztec`), texture pool 53.1 (`soak`, video), music
  heap 44.0, graphics buffer 40.4, vertex pool 21.5, room memory's largest
  request 17.6, stage bank 9.5 (`mp-statue-4p`); the figures are in the close
  note above. No run printed a `ge: lp64: pool` line. Final sizes are
  LP64-006's soak.
- *Recordings* (`sound` set with video on aarch64, at the close): plain, Dam
  97.48 s peaking at 16,041 with 96.7 percent of samples non-zero and the
  title 47.28 s, 23,567, 90.8 percent; sanitizer, Dam 220.63 s, 17,923, 98.0
  percent and the title 52.53 s, 21,736, 91.4 percent; all 22,050 Hz stereo.
  Their lengths follow wall time (Task 10), so a length comparison with the
  32-bit build waits for LP64-006's capture that does not depend on it.
- *What video ran on.* SDL's offscreen driver and Mesa's software GL
  (llvmpipe) in the containers: aarch64 native, x86_64 translated by Rosetta
  2, i686 emulated by qemu-i386. No GPU, no real x86 hardware. Every judged
  video pass except the render-thread ones ran with the render thread off
  (`GE_TICKHZ=60`); a shipped video build runs it by default.
- *The render thread's exit stall.* `watch-inventory` with `GE_RENDERTHREAD=1`
  stalled once during exit in the fix wave (after the pool-peak lines, before
  standard output was flushed; `portRenderThreadStop`'s join in
  `port/src/video.c` is the likely place), killed at 1,080 s and not
  reproduced in three reruns at the case's frames and one at eight times its
  frames then; at the close it did not recur in 243 render-thread runs (108
  and 27 plain, 79 and 29 sanitizer), `watch-inventory` among them three
  times, so it was not investigated further; no debugger is in the images and
  none was installed. Its cause is open.
- *`weapons-dam` varies from run to run* (found at the close): on the plain
  aarch64 headless executable it failed once of four runs (no shot logged with
  the dual Spectre, the 29th change, before the 30th), passed in three reruns
  and on the other executables; its shot counts before that change were 116 to
  121 across those runs, so the game's state there depends on the run, as the
  case's docstring says of its totals. Measured in the close's fix round on
  the same executable: 10 of 10 runs alone and 11 of 12 under a load of six,
  so with the full pass and its three reruns 24 of 26 runs passed in all; the
  one new failure was the same window (change 29 at tick 4578, no shot while
  the trigger was held from 4620, the M16 at 4698 where passing runs change at
  4728). The game's clock follows retraces while the route counts pad reads,
  so 8 to 12 of 5,100 retraces passed without a game frame and Bond first drew
  at tick 1158 to 1161; neither figure singles out the failing run. Why the
  dual Spectre fired nothing there is not found (infinite ammo rules out an
  empty gun); the first step is logging player 0's gun state at each change
  and held trigger. A fix to the case or the game reruns the input set on the
  plain and sanitizer aarch64 and plain x86_64 headless executables and with
  video. A judge that needs every weapon to fire is exposed to it. The owner
  accepted this miss against decision 6 on 2026-11-20, so finding its cause is
  LP64-006's first item, not a condition of LP64-005's close. *Corrected while
  planning LP64-006 (2026-11-21):* the i686 build misses the case too (2 of 6
  runs under load), a later aarch64 failure was at change 13, and changes 29
  and 30 are a pair of Golden Guns and the silver PP7 by
  `src/bondconstants.h`, not the dual Spectre and the M16; the plan's Task 1
  starts from that.
- *The play harness in a 64-bit video build* (LP64-007):
  `port/include/port_playlog.h` compiles `GE_PLAYKILL`, `GE_PLAYLOG` and
  `GE_MENU=briefing` into every build the play sets run, a 64-bit build with
  video included; LP64-007 decides whether a shipped 64-bit build keeps them.
- *Checks that do not exist yet.* LP64-006 should link once with
  `-flto -Wlto-type-mismatch` (a text scan finds 51 extern declarations that
  disagree with their definitions, none a 64-bit defect by that scan; one is
  known to the overlay review, `port/src/animdata.c:66` declaring
  `intptr_t animation_table_ptrs2[]` for `src/game/initanitable.c:220`'s
  `struct ModelAnimation *animation_table_ptrs2[]`, which no lister sees).
  Pointer arithmetic that adds a difference of two unsigned 32-bit values
  cannot be found by text search. Reads through the wrong member of a union
  have no standing check: the union scan of FORK-089's paragraph was a scratch
  script, not committed, covering no Windows-only or browser-only source and
  following helpers one level.
- *Inherited at both widths, not in any stock run's loads:* `OP17` is
  converted with the Group record's map
  (`port/src/romconv_model_records.c:185`; the in-place pass does the same)
  while `model.c` reads it as `ModelRoData_Op17Record` (hit part, radius
  squared, position at 8), so the halfword swap of bytes 12 to 19 would
  scramble `pos.y` and `pos.z`; not verified by running.
  `chrGetEquippedWeaponProp(...)->chr` is not NULL-checked at
  `src/game/chraction.c` 1261, 1633 and 1777. Since "Take no answer from the
  absent host as no file at 64 bits" the inherited index-0 load (`ob.c` to
  `resource_load_from_indy`) runs before every setup stop at 64 bits and reads
  two bytes one past a bank allocation.
- *Tooling left with their limits.* The four test drivers that stub the peak
  hooks (`scripts/port/test_audio_synth.c`, `test_lp64_poison.c`,
  `test_mema_order.c`, `test_memory_banks.c`) must be updated when a pool hook
  is added. The frame-end check's per-frame cost stays unmeasured until a
  64-bit build on a GPU (LP64-007). The late-load comparison by kind and name
  (Task 14) used a scratch reader that is not committed; the 32-bit comparison
  on real hardware has to rebuild it or commit one.
- *Wording left in accepted plans.* `native_64bit_lp64_003.md`, `_004.md` and
  `_005.md` say x86_64 "runs under emulation"; on this Mac it is translated by
  Rosetta 2, close to native speed. The plans are left unedited; the notes say
  which host ran what.
- *From the plan's "What this plan does not do":* no claim that the 64-bit
  game behaves like the 32-bit one beyond the fourteen demo traces; no GPU or
  real x86 hardware; no final pool sizes; the nine cut level ids, Citadel and
  solo Temple and Complex keep stopping by name (decision 4, the `stops` set);
  fix wave C's stop for a missing ROM segment and its zeroing of a compressed
  text bank stay verified by reading (both need a damaged ROM image; LP64-007
  Task 7 added fixtures for both); the inherited reads unbounded at both
  widths (an animation's stream length and entries offset, a sequence's
  address and lengths, the end of an AI list, a glyph's extent, a wave of an
  unknown type, a crafted `G_TEXRECT` tail in a model list) are for LP64-007's
  hardening and upstream (Task 7 bounded them in the converters, except
  whether an inflated sequence fits its track buffer, which its note
  explains); the 32-bit special-portal walk's link-order dependence
  (`sub_GAME_7F0B37EC`) is a 32-bit matter; the test harnesses on macOS (10 of
  33 pass) and `test_audio_buffers.c`'s Linux `mmap` flags are the macOS
  project's; sound runs only in a video build; `A_PAN` is not defined, `aPan`
  not compiled or tested; `clang`, GCC 14 and Windows x64 were not built.

**For the owner, at LP64-005's close** (each item is open unless it says
otherwise; several are recorded at more length in the notes above):

- *Decision 2, answered:* the owner confirmed on 2026-11-20 ("Keep the fix")
  that the two 64-bit arms in `mp_respawn_handler`'s intro walk stay; the
  32-bit walk keeps the inherited mis-step (entry 16 under "Inherited at 32
  bits, for the owner").
- *Five inherited defects kept at 32 bits behind `#if IS_64_BIT`* (entries 10
  to 13 and 16, "Inherited at 32 bits, for the owner"): by the coordinator's
  ruling at fix round 1 of the overlay review's fifth batch, where decision 13
  would have allowed a few-line fix at both widths; each entry gives that fix.
- *`indy_commands.c`:* `indycommHostCheckFileExists` returns an unwritten
  variable when no host answers, fixed at 64 bits only ("Take no answer from
  the absent host as no file at 64 bits"); six sibling `strncpy` copies in
  that file are not bounded (Task 7's note).
- *Replayed pad input reaches the fork's watch rows* during an attract demo
  (inherited, both widths). Only bunker2 acts on a row today (the device row,
  then a row that opens the bind list; the device assignment is no longer
  armed during playback since Task 11's fix round 1). Option, preset,
  crosshair, layout, bind-mode and resolution rows would write the player's
  `midas.ini` if a demo pressed them (none does); a pad's bind row would start
  a capture with the device assignment's wall-clock shape (100 ms settle, 10 s
  timeout). Not fixed.
- *`GE_KILLBOND`* (`src/game/bondview2.c`) counts one tick per player call, so
  with two players it fires at about half the asked tick or not at all; the
  one-line fix (`if (get_cur_playernum() == 0) ticks++;`) changes the shipped
  Windows program, so it waits for the owner. The play sets use `GE_PLAYKILL`
  instead.
- *Decision 11's recording-length comparison is unmet on this Mac* (Task 10):
  peaks and non-zero shares are within a factor of two of the 32-bit
  reference, lengths are not, because the dummy audio driver's frame count
  follows wall time.
- *Whether CMake should carry `-D_scheduler_h_`* for a 32-bit video build
  under GCC 13 (today the reference passes it as `CMAKE_CXX_FLAGS`; the
  shipped builds do not use it).
- *`tours` with video under the sanitizers*, asked of the fix wave: answered,
  26 of 26 there and again at the close.
- *The render-thread exit stall* above, for the owner to watch for on the
  laptop, where a shipped build runs the thread.
- *The review gallery after the close:* "Check in CI that no reviewed site is
  still a defect" edits `.github/workflows/windows-release.yml`, a
  deferred-tier gallery input, so `hand_gallery.py verify` reports the gallery
  pending (strict inputs fresh) and CI's `verify --allow-pending` passes; one
  regeneration on the laptop (only `review/hand-gallery/index.html` and
  `manifest.json` expected to change) clears it. CI and the fresh gallery were
  seen on 925c38f, the landed commit; the commits after it change one CI line,
  its test and the record.
- *`weapons-dam`'s miss, accepted:* decision 6 asks every set to pass on the
  plain aarch64 headless executable, and in the full pass (six cases at once,
  `--timeout-scale 2`) `weapons-dam` failed once, no shot with the dual
  Spectre (change 29), the other 145 cases passing; it then passed three
  reruns, and measured again it passed 10 of 10 runs alone and 11 of 12 under
  a load of six, the one failure the same window. The cause is found only as
  far as this: the game's clock follows retraces, not the route's ticks, so
  its state at a route tick varies from run to run; why that one window had no
  shot is not found. Asked either to accept the miss against decision 6 or to
  have it investigated before LP64-006 starts, the owner accepted it on
  2026-11-20 ("Accept the miss"): LP64-005 stays Done, and the investigation
  is LP64-006's first item (the hand-over's `weapons-dam` bullet).
- *The branch `lp64/play-strict`, deleted:* its head 909e4a8 is contained in
  `main`, and with the owner's agreement on 2026-11-20 ("Delete it") it was
  deleted locally and on the remote. The dated notes above that say "on the
  branch `lp64/play-strict`, not on `main`" describe their own dates; that
  work is on `main` now.
