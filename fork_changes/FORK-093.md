# FORK-093 — Native macOS build plan

**Status:** MAC-001 is done (2026-11-27, its eleven tasks below): the
headless 64-bit game builds with Apple clang, boots, plays its 20 missions
and its play sets, runs them under the sanitizers, and its simulation is
identical to the aarch64 Linux build's in all 38 comparison cases. It has
no window, picture, sound or input, and nothing on macOS is shipped.
MAC-002 ([its plan](../scripts/port/macos_mac_002.md), planned 2026-11-27, its
five recommendations accepted by the owner on 2026-11-28) was carried out
by 2026-11-28 ("MAC-002 as built" below has each task): the game
runs in a window on macOS with picture, sound and input, and its pictures,
simulation and sound match the aarch64 Linux build's. Its strict-tier half
was made on the branch `macos/strict`; the owner's laptop regenerated the
gallery there on 2026-12-05 (no image cell changed), ran the smoke
benchmark for the one change every build compiles (nothing beyond the
runs' range) and fast-forwarded `main` to the branch (Task 13's paragraph,
"The laptop's session"). The owner played it on 2026-12-05 ("the
game works very well") and found one fault, the system's arrow drawn over
the game, fixed the same day ("After the owner's session" below), and
decided that the render thread stays on for macOS. A Mac session then
rebuilt `main`'s macOS trees and reran the Mac's part of the task check
there ("The Mac's check on `main`" below), and MAC-002 is done. MAC-003
([its plan](../scripts/port/macos_mac_003.md), 2026-12-05, its four
recommendations accepted by the owner the same day) was built on
2026-12-05 and 2026-12-06 ("MAC-003 as built" below): its half outside
the strict tier went to `main` from the Mac, and its strict-tier half was
made on `macos/strict`; the owner's laptop regenerated the gallery there
on 2026-12-06 (no image cell changed) and fast-forwarded `main` to the
branch ("The laptop's session for MAC-003" below). The Mac rebuilt
`main` and checked it there the same day ("The Mac's check on `main` for
MAC-003" below). The owner's list for MAC-003 was through on 2026-12-07,
and MAC-004 (the app and disk image) was done the same day after its
owner's list. MAC-005 (crash reporting) was planned, accepted and built on
2026-12-07 ("MAC-005 as built" below) and was done the same day after its
owner's list, which sent one real event to Sentry ("MAC-005's owner's
list" below). MAC-006 was planned on 2026-12-07 ("MAC-006 planned"
below) and accepted the same day, with the oldest macOS widened to 11,
and was done the same day ("MAC-006 as built" below): every release since
`build-596.1-6df976a9405b` carries a Developer ID signed, notarized macOS
download, and the owner opened one. **The macOS plan is closed;** the
Apple TV build starts from
[its hand-over](../scripts/port/apple_tv_handover.md).
The owner chose the
audience, the graphics path and the outline on 2026-11-26, approved the
design on 2026-11-27 and accepted MAC-001's plan the same day.

**What it is.** [The macOS plan](../scripts/port/macos_plan.md) is the
project after the 64-bit port (FORK-089): a native Apple Silicon macOS build
that ends as a Developer ID signed, notarized download. It follows the
64-bit plan's form: why, goals, non-goals, anti-goals, constraints, what was
measured, approaches, design, verification, six milestones (MAC-001 to
MAC-006), decisions and a status table. `AGENTS.md` ("Repo-Local Guidance")
points to it, and `scripts/port/linux_64bit.md`'s last section now names it
instead of calling macOS a later milestone of the 64-bit plan.

**Why it differs from upstream.** The inherited baseline has no macOS
build. Upstream's open pull requests #42 and #95 add one and ship an ad-hoc
signed zip. Under the 64-bit plan's decision to write our own, they were
read for approach only and no code was taken.

**The owner's decisions.** A notarized download rather than self-build only
or an ad-hoc signed zip; OpenGL 4.1 core as the renderer already has it,
with ANGLE over Metal as the recorded fallback and a new backend rejected;
six milestones, Apple Silicon only. The plan's "Decisions" lists the calls
made in drafting that the owner accepted with the design.

**What was measured** (2026-11-26, `main` at 843c143, macOS 27.2.1, Apple M4
Max, Apple clang 21.0.0, in scratch trees outside the repository). The plan
gives each with its file reference or command:

- Apple clang configures the 64-bit headless tree as it is and fails 61 of
  361 compile steps, from six causes: `include/PR/os.h:1019-1033`'s libc
  redeclarations, the ELF section names of `port/include/asmsym.h`, the
  `#error` in `port/src/port_lp64.c`, `clock_nanosleep` in
  `port/src/pcsched.c`, `__errno_location` in `port/src/romdata.c`, and two
  redeclarations in `src/game/lv.c` and `src/game/spectrum.c`. A video tree
  fails 75 of 393: the same `os.h` lines in seven more C files, and seven
  renderer files where the game's headers come before libc++'s.
- An SDL2 probe on the Mac got an OpenGL "4.1 Metal" core context and none
  for 3.0 compatibility, which the renderer asks for first; its context list
  (`port/fast3d/gfx_sdl2.cpp:404-415`) then asks for 4.1 core. No shipped
  build has yet run that path.
- With no macOS code in the tree, save transfer would stop the game at
  startup (`port/fast3d/save_transfer.cpp:141-146` reads `/proc/self/exe`),
  and crash reporting, the downloads, the weapon icon worker and the file
  pickers exist only for Windows and Linux.
- SDL's offscreen driver cannot make a GL window on the Mac, so picture
  checks there need a real window.

**Constraints the plan carries.** Every edit under `port/fast3d/` is strict
tier: it is committed on a branch and reaches `main` through a gallery
regeneration on the owner's Windows laptop. A headless build compiles none
of those files, so MAC-001 lands on `main` from the Mac. The plan needs from
the owner an Apple Developer Program membership, a bundle identifier, a
Developer ID certificate and a notarization key.

**MAC-001's plan (2026-11-27).** [macos_mac_001.md](../scripts/port/macos_mac_001.md)
plans the first milestone in eleven tasks. The owner accepted it on
2026-11-27 with all seven of its recommendations: how its done condition
is read; which of clang's undefined-behaviour checks a sanitizer build
runs; Arm's MIT-licensed `sinf`, `expf` and `powf` for comparison builds
only; a macOS build-and-test job in CI from this milestone; clang's
narrowings read and listed; dynamic lookup with a link check for the weak
references; and no 32-bit harness half on macOS. Nothing was built when it
was accepted; "MAC-001 as built" below records its execution. It was
measured in a copy of the tree (`git archive` of 990f991) edited and built
outside the repository, then discarded:

- Seven guarded edits (a seventh site, `include/bstring.h:28`, appeared once
  `os.h` compiled) and two host functions (the executable's range from
  dyld, a sleep to an absolute time) build the headless game. The link also
  needs `-Wl,-map,` and `-Wl,-undefined,dynamic_lookup`: 705 weak
  references are undefined, which ELF resolves to null and Mach-O does not.
- That executable ran `lp64_boot.py --expect-run --frames 600` (`OK`), the
  mission smoke (20 of 20) and the headless play sets (`OK: 117 of 117
  cases`, 292 pool and stage pairs within budget).
- Clang prints 9,706 warnings in 19 classes where GCC's log is clean.
- `lp64_diagnostics.py narrowing --check` printed `OK` on the clang tree
  without reading it (it knows only GCC's wording); clang itself reports 33
  implicit narrowings of pointer-sized integers that GCC's check cannot
  see. `unprototyped` needs GCC's `-aux-info`.
- The sanitizer build boots; AddressSanitizer reported nothing; clang's
  undefined-behaviour checks report 43 source lines of six kinds that
  GCC's build never did, three of them in strict-tier files.
- 7 of the 46 harnesses pass as they are; Apple clang's acceptance of
  `-m32` is the main cause, and with the 32-bit half off 21 pass.
- macOS's `sinf`, `expf` and `powf` differ from glibc's (`3990ade5`,
  `027eb54f`, `e758d294` against `cc151db4`, `8be3a4cd`, `648805d1`). A
  macOS comparison build agreed with itself in 38 of 38 cases and with the
  aarch64 Linux build in 33; the other five matched once both builds were
  given one `sinf`, `expf` and `powf`.

**MAC-001 as built.** One paragraph a task, each with what ran on the
owner's Mac (macOS 27.2.1, Apple M4 Max, Apple clang 21.0.0) and in the
Linux containers of `scripts/port/lp64_env.py`.

- **Task 1, the harness helper and the two host functions.**
  `harness_widths` (`scripts/port/harness_widths.sh`) never offers 32 on an
  Apple compiler (`harness_apple_compiler`: its `-dumpmachine` names
  `-apple-`), because Apple clang accepts `-m32` for arm64 and can then
  build nothing with it; `test_harness_widths.sh` has the two cases, which
  printed `32 64` and `32` before the fix. `port/src/port_macos.c`
  (`port/include/port_macos.h`) holds `portMacImageRange`, the main
  executable's span from dyld's `LC_SEGMENT_64` commands with the slide
  applied and `__PAGEZERO` left out, and `portMacSleepUntil`, a sleep to an
  absolute `CLOCK_MONOTONIC` time that returns 0 or `EINTR` as Linux's
  `clock_nanosleep(..., TIMER_ABSTIME, ...)` does. It sleeps with
  `nanosleep` and reads the clock again until the target is reached, since
  `nanosleep` counts on another clock. Nothing calls them yet (Task 2).
  `CMakeLists.txt` globs `port/src/*.c`, so the same change keeps the file
  out of every build that is not macOS (it includes dyld's headers) and
  compiles it there with `-Wall -Wextra -Werror`; the plan had those lines
  in Task 2. `scripts/port/test_macos_host.sh` (driver
  `test_macos_host.c`, no game header) checks five things: the range holds
  `main` and a file-scope variable, it starts at or above 4 GB, a sleep
  reaches a future time, returns at once for a past one, and says `EINTR`
  when `SIGALRM` interrupts it and then finishes on retry. Off macOS it
  prints `test_macos_host: SKIP (not macOS)`. It is on
  `HARNESS_WORKFLOW_EXEMPT` until Task 10's macOS job names it.
  *Ran:* on macOS `test_macos_host: PASS (64-bit)` (it failed to link
  before `port_macos.c` existed) and `test_harness_widths: PASS`; in the
  x86_64 container the `SKIP` line, `test_harness_widths: PASS`, the gate
  on `build/lp64/gate` and `gate-video` (361 and 394 files compiled, 0
  failed), `narrowing --check` and
  `unprototyped --check` `OK`; in the aarch64 container `OK: ran 600
  frames`; `compare_win32.py commits HEAD WORKTREE` printed `identical in loaded code
  and data`.

- **Task 2, the headless game builds, links and boots.** `CMakeLists.txt`
  refuses a macOS configure that is not 64-bit ("macOS builds are 64-bit
  only: configure with -DGE_POINTER_BITS=64") or not arm64 ("macOS builds
  are Apple Silicon only"), links with `-Wl,-map,` in place of GNU ld's
  `-Wl,-Map=` and with `-Wl,-undefined,dynamic_lookup`, and runs
  `scripts/port/macos_link_check.py` on the executable after every link.
  The compile causes are fixed behind `__APPLE__`, so every other compiler
  sees the tokens it saw: `include/PR/os.h` and `include/bstring.h` take
  `<strings.h>` there, and `os.h` and `src/game/image.c` skip their
  `sprintf` declaration where macOS's `<stdio.h>` has made it a macro;
  `port/include/asmsym.h` has Mach-O section names (`__DATA,__data`,
  `__DATA,__const`); `src/game/lv.c` and `src/game/spectrum.c` share the
  browser build's `#define` in place of `#pragma weak A = B`, which Mach-O
  lacks; `port/src/romdata.c` reads `errno` through `__error()`;
  `port/src/port_lp64.c` fills its range from `portMacImageRange` and
  keeps its `#error` for any other platform; `port/src/pcsched.c`'s two
  `clock_nanosleep` calls have a `portMacSleepUntil` twin. Two things the
  plan did not foresee: `port_macos.c` compiled under the game's include
  path sees the game's short `include/string.h`, so it compares the
  segment name with `memcmp`; and clang's unknown `-Wno-discarded-qualifiers`
  is an error under that file's `-Werror`, so the flag became GCC-only in
  this task rather than the next (GCC's command lines are unchanged).
  *Why dynamic lookup.* A 64-bit build has no compiled-in assets, so 705
  weak references are undefined: 702 file symbols of
  `assets/obseg/obseg.h` and `portHealthWide`, `portMpHudWide` and
  `portInputPadDigMoveP1`, video-only functions the headless build tests
  for. ELF makes such a reference null at link time; Mach-O does so only
  with dynamic lookup, which would also let a strong undefined symbol
  through. `macos_link_check.py` reads `nm -m` and fails the build naming
  any strong one (`strong_lookups`, tested on any host by
  `test_macos_link_check.py`, which CI's tests step runs); a line it
  cannot classify counts as strong. The link prints one warning, `reducing
  alignment of section __DATA,__common from 0x8000 to 0x4000`: two common
  symbols of 0x8000 bytes (`sp_main`, `decompressdata.s_huftWorkspace`)
  whose alignment no source asks for.
  `scripts/port/test_pointer_bits.sh` gained case 0 for macOS (the refusal,
  the link line, the link check, `port_macos.c` compiled) and, since a Mac
  can no longer configure the default 32-bit tree, skips by name there the
  cases that read one (1, 1b, 6, 7's video half, 7b, 7d, 8d and the 32-bit
  halves of 7e); its Linux run is unchanged. Its canary cases still fail on
  macOS on clang's wording, which is Task 4's.
  *Ran, on macOS:* `build/mac/headless` builds with exit 0 and `OK: 705
  weak references, 0 strong`; `lp64_diagnostics.py gate`: `361 files
  compiled, 0 failed`; `lp64_boot.py --expect-run --frames 600`: `OK: ran
  600 frames` (the tool requires the `ge: lp64: address space OK` line);
  the mission smoke: 20 of 20 `PASS`; `test_macos_link_check.py`: 7 tests
  `OK`; `test_macos_host: PASS (64-bit)`. *In the containers:* x86_64, the
  gate on `build/lp64/gate` and
  `gate-video` (361 and 394 files compiled, 0 failed), `narrowing --check`
  and `unprototyped --check` `OK`, and all 43 `bash scripts/port/test_*.sh`
  lines of CI's tests step passed at the widths they ran before;
  `test_buffers.sh` ran there without `MIDAS_BUFFER_SANITIZE=1`, whose
  32-bit AddressSanitizer binary hangs under the Mac's i386 emulation
  (FORK-089), and with it at 64 bits in the aarch64 container (`OK`);
  aarch64, `OK: ran 600 frames`. `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data; .buildid differs` (exit 0; the
  identifier hashes debug information, which a header's new lines move).

- **Task 3, clang's warnings named.** A clean headless build printed 9,343
  compiler warnings in 18 classes where GCC's log is clean (the plan's
  nineteenth, 362 `unknown-warning-option`, went with Task 2's GCC-only
  flag). `CMakeLists.txt` now gives clang one `-Wno-` for each, with its
  count in the comment beside the flags, as the GCC classes have; the three
  `-Werror=` pointer checks are the same for both compilers, and GCC's
  command lines are unchanged (361 entries of the x86_64 gate tree still
  carry `-Wno-discarded-qualifiers`). Not read site by site, being
  spellings rather than possible defects: `microsoft-anon-tag` 8,148
  (anonymous struct members under `-fms-extensions`), `pointer-sign` 621,
  `empty-body` 217, `comment` 81, `pragma-pack` 46, `parentheses` 9. Every
  site of the other twelve was read before its class was switched off:
  - `macro-redefined` 82: idiom. `src/bondconstants.h:4764-4765` defines
    its own `ntohl` and `ntohs` over the macOS SDK's (`sys/_endian.h`) in
    41 files; the game's definition is the later one and wins in each,
    and only `src/game/chrai.c` uses them.
  - `implicit-enum-enum-cast` 29: idiom. 27 in `src/game/language.c`
    (text-bank indices returned as a `LEVELID`) and 2 in `propobj.c`.
  - `implicit-const-int-float-conversion` 29: idiom. `1.0f / UINT_MAX`
    and its macro forms, where 4294967295 becomes 4294967296.0f on every
    compiler.
  - `pointer-bool-conversion` 23: idiom. Decompiled `if (&x);` and
    `if (array)` statements with no effect; `initpathtablelinks.c:187,190`
    test `!(&g_CurrentSetup)`, always false, as decompiled.
  - `unused-value` 21: idiom. Decompiled `(0, x)` comma expressions and
    two `*pointnums++;`.
  - `switch` 13: idiom. Switches over an enumeration that name some of
    its values.
  - `format-security` 12: idiom. `sprintf(buffer, langGet(...))` in
    `mpmenu.c`, `options.c` and `gunfire.c`: the game's own text as the
    format, as in the original.
  - `tautological-constant-out-of-range-compare` 5: **two defects, in
    debug traces on every build, recorded and not fixed here.**
    `src/game/lightfixture.c:160-161` compares a `u8` opcode with
    `G_SETOTHERMODE_L`, `G_SETOTHERMODE_H`, `G_SETGEOMETRYMODE` and
    `G_CLEARGEOMETRYMODE`, which are negative constants (-71, -70, -73,
    -74), so the `lightdbg` dump never prints those four commands.
    `src/game/prop.c:839` writes `!isNotBoundPad(arg1->lookpad)`, which
    expands to `!arg1->lookpad < 10000` and is always true, so the
    `cctvprobe` trace reads `boundpads[lookpad - 10000]` for a pad that is
    not a bound pad. Neither fix is a macOS-only line.
  - `logical-not-parentheses` 2: `prop.c:839` again, and `src/joy.c:259`,
    `!(g_ControllerStates) & (1 << i)`, which the source's own comment
    calls a typo in the original game; kept as the original has it.
  - `non-literal-null-conversion` 2: idiom. `RMON_THREAD_ID` (0) passed as
    a thread pointer in `src/init.c`.
  - `shift-op-parentheses` 2: idiom. `x + width << 2` in
    `textrelated.c:800,816`, where the addition first is what is meant.
  - `parentheses-equality` 1: idiom. `if ((a == b))` in `propobj.c:8215`.

  *Ran:* the macOS build from clean has no compiler warning (its one
  remaining line is the linker's `__common` alignment) and `OK: 705 weak
  references, 0 strong`; gate `361 files compiled, 0 failed`; `OK: ran 600
  frames`; mission smoke 20 of 20. x86_64 container: gate 361 and 394
  files, 0 failed, `narrowing --check` and `unprototyped --check` `OK`,
  `test_pointer_bits.sh` and `test_headless_configure.sh` pass; aarch64:
  `OK: ran 600 frames`. `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data`.

- **Task 4, the harnesses run on macOS.** Of the 47 `scripts/port/test_*.sh`
  (the plan's 46 and `test_macos_host`), 22 passed on macOS before this
  task and 45 pass now; `test_web_touch` and `test_xwayland_pointer` print
  a `SKIP` line with its reason and exit 0. The harnesses change only
  where they name a flag a compiler or linker does not share, through
  helpers in `scripts/port/harness_widths.sh`, each tested with a stand-in
  compiler in `test_harness_widths.sh` (the tests failed before each
  helper existed). GCC's command lines keep the flags they had. By cause,
  with the macOS count after each:
  - *The linker's flag for dropping unreached code* (28 pass):
    `harness_gc_flags` prints `-ffunction-sections -fdata-sections
    -Wl,--gc-sections`, or `-Wl,-dead_strip` for Apple's linker, in the 16
    harnesses that named the GNU flags.
  - *Clang's default errors, which `-w` does not reach* (35 pass):
    `harness_quiet_flags` prints `-w`, and on clang also
    `-Wno-error=implicit-function-declaration -Wno-error=int-conversion`,
    in `test_ads`, `test_dyn`, `test_wardrobe`, `test_lp64_typed_reads`,
    `test_save_widths`, `test_start_input`, `test_upstream_merge`, and
    behind them `test_inputrec_headless` and `test_lp64_compare`. Where a
    command also names `-Werror=implicit-function-declaration`, the helper
    comes after it: GCC's `-w` silences that flag anyway, and on clang the
    later flag wins.
  - *The 32-bit flags and the named skips* (41 pass, 2 skip):
    `test_mema_order` and `test_monitor_script` loop over `harness_widths`
    instead of trying `-m32` themselves, which Apple clang accepts and
    cannot build; `test_headless_configure` configures the 64-bit tree on a
    Mac and says so; `harness_skip_unless_tool` skips `test_web_touch`
    without `emcc`; `test_xwayland_pointer` skips off Linux;
    `test_pointer_bits`'s canaries accept clang's wording (`error: ...
    [-Werror,-Wflag]`, or `[-Wflag]` for the conversion clang makes an
    error by itself) only from a clang compiler, and GCC's from GCC.
  - *What lay behind those* (45 pass, 2 skip):
    `harness_game_header_flags` replaces the bare
    `-Wno-builtin-declaration-mismatch` in `test_lp64_address`,
    `test_lp64_notice` and `test_romconv`: clang's name for that class is
    `-Wno-incompatible-library-redeclaration`, and their `-Wall -Wextra
    -Werror` compiles of the game's headers also need the three classes the
    game build switches off there (`microsoft-anon-tag`, `macro-redefined`,
    `pragma-pack`). The plan's `harness_known_flag` was dropped for it: GCC
    accepts an unknown `-Wno-` silently, so a probe cannot tell it that a
    flag is clang's. `harness_host_sources` adds `port/src/port_macos.c`
    to the four harnesses that link `pcsched.c` or `port_lp64.c`.
    `harness_weak_undefined` names `test_ads`'s two live weak references
    to Apple's linker (`-Wl,-U,_name`), keeping any other undefined symbol
    an error. `harness_wrap_flags` gives `test_lp64_notice` its refusing
    `malloc` without GNU ld's `--wrap` (`-Dmalloc=__wrap_malloc`, with
    `__real_malloc` defined under `__APPLE__` in `test_lp64_stops.c`).
    `test_lp64_address` drops `-pie` on a Mac (every executable is
    position-independent there, and clang calls the flag unused) and skips
    its one `-no-pie` case by name: Apple's linker cannot place an arm64
    image below 4 GB. `test_audio_buffers.c` defines `MAP_FIXED_NOREPLACE`
    as 0 where the system lacks it; it already checks the page it got.
  No harness was loosened on a difference in the game's code: every
  second-layer failure was a flag, a linker feature or a Linux-only
  constant. Three harnesses pass on macOS having said what they left out,
  as they do on any one-width host: `test_abi_probe` (its 32-bit layout
  half), `test_save_widths` (the other width's half and the cross-width
  reads) and `test_pointer_bits` (the cases that read a 32-bit tree, by
  number). The plan asked for one commit a cause; the causes overlap
  inside single files (`test_ads` has three), so this is one commit with
  the counts above.
  *Ran, on macOS:* all 47: 45 pass, 2 `SKIP` by name, 0 fail;
  `test_harness_widths: PASS`. *In the containers:* x86_64, all 43
  `bash scripts/port/test_*.sh` lines
  of CI's tests step pass at 32 and 64 bits as before (`test_buffers.sh`
  without `MIDAS_BUFFER_SANITIZE=1`, as in Task 2), the gate compiles 361
  and 394 files with 0 failed, and `narrowing --check` and `unprototyped
  --check` are `OK`; aarch64, the same 43 lines give 42 passes and one
  failure, `test_headless_configure.sh`, exactly as at the commit before
  this task (it configures the default 32-bit tree, which an Arm host
  cannot build), and `OK: ran 600 frames`. `compare_win32.py commits HEAD
  WORKTREE`: `identical in loaded code and data`.

- **Task 5, the static checks on clang.** `lp64_diagnostics.py narrowing
  --check` printed `OK: 0 narrowings in 0 files` on a clang tree without
  reading a line of it: its pattern knew only GCC's wording. Both static
  checks now ask the trees' compiler which it is first
  (`lp64_static_checks.tree_family`, by `--version`, clang before GCC
  because Apple's `cc` and `gcc` are clang). `narrowing` compiles a clang
  tree with `-Wshorten-64-to-32` and reads clang's line, "implicit
  conversion loses integer precision: 'SRC' (aka 'X') to 'DST'"; a GCC
  tree is run and read as before. A compiler that is neither exits 2
  ("neither GCC nor clang by its --version"), and so do GCC and clang
  trees given together: an `OK` never means that nothing was read.
  `unprototyped` exits 2 on a clang tree ("needs GCC's -aux-info: run it
  in the x86_64 or aarch64 container"); `port_macos.c`, the one file only
  clang compiles, is covered by its own `-Wall -Wextra -Werror`.
  `narrowing --check` compares a clang tree with
  `scripts/port/lp64_narrowing_clang.txt` (`path<TAB>count<TAB>reason`,
  exact match) and never with GCC's list: clang keeps a typedef's name
  through arithmetic and so lists places GCC's run shows only as `long
  unsigned int`. On `build/mac/headless` it lists 33 places in 19 files
  (the plan counted 18 files). Each was read: 26 are a difference of two
  addresses in one object, segment or table; 3 (`front.c`) a file size
  rounded up through `ALIGN64_V2`'s `uintptr_t` cast; 2 (`prop.c`) an AI
  list ID read in place from a pointer-sized field; 1 (`stan.c:2801`) a
  flag kept in one; 1 (`resample.c:132`) a float's bits passed through a
  pointer-typed parameter. **None carries a host address into 32 bits**,
  so nothing was fixed and nothing goes to the owner. The Linux check is
  no stricter than before: GCC still cannot see these 33.
  Tests (`test_lp64_static_checks.py`, where these checks' tests live; its
  stand-in compiler now answers `--version` and refuses the other
  compiler's flags): clang's wording is listed; `unsigned long` only with
  `--all`; `--check` reads the clang list and fails a place only GCC's
  list allows; `unprototyped` refuses a clang tree; an unknown compiler and
  mixed trees exit 2. All eight failed before the change.
  *Ran:* `test_lp64_static_checks.py` 34 tests and
  `test_lp64_diagnostics.py` 44 tests `OK` on macOS; `narrowing --check
  build/mac/headless`: `OK: 33 narrowings in 19 files, all allowed`;
  `unprototyped --check build/mac/headless`: exit 2 with the message; the
  macOS build, gate (361 files, 0 failed), `OK: ran 600 frames` and 20 of
  20 missions. In the x86_64 container, where the compiler is GCC 13: both
  test files `OK`, the gate 361 and 394 files with 0 failed, `narrowing
  --check` `OK: 0 narrowings in 0 files` and `unprototyped --check` `OK: 4
  unprototyped calls in 4 files`, as before; aarch64 `OK: ran 600 frames`;
  `compare_win32.py commits HEAD WORKTREE`: `identical in loaded code and
  data`.

- **Task 6, the sanitizers under clang** (the owner's decision 2). A
  `-DGE_SANITIZE=ON` tree builds and boots under Apple clang, and before
  this task its mission smoke failed 20 of 20, each log's first report at
  `src/game/stan.c:782`. Clang's undefined-behaviour checks are stricter
  than GCC's: with reports made non-fatal in a scratch tree, the 20
  missions logged 43 distinct source lines that GCC's build never
  reported, and AddressSanitizer reported nothing. Two of them were the
  fork's own and are fixed: `stan.c:3472-3473`, a debug trace that took a
  member's offset through a null pointer, uses `offsetof` on macOS, behind
  `__APPLE__`; every other build compiles the lines it compiled before
  (the correction below says why the guard). The other 41 are decompiled idioms in
  upstream-owned or strict-tier lines, so with `GE_SANITIZE` on a clang
  compiler `CMakeLists.txt` adds
  `-fno-sanitize=array-bounds,object-size,float-cast-overflow`, and
  `-fno-sanitize=pointer-overflow` for `src/game/model.c` alone; the
  comment beside the options has the sites. GCC's options do not change,
  and no AddressSanitizer report is switched off. The 41, re-measured
  after the fix:
  - `array-bounds`, 38 lines: 37 index past `struct coord2d[4]` where
    `rect4f.points` is used as a longer polygon (`stan.c` 18, `chrprop.c`
    10, `propobj.c` 9), and `gunfire.c:5455` (the compiler's numbering: the file has `#line`
    directives) indexes past `struct hand[2]`;
  - `object-size`, 1: `stan.c:782` reads a record wider than the object it
    is read through (`prefix = &stan_prefix`, as decompiled);
  - `float-cast-overflow`, 1: `bondview2.c:5505`, `(s8)(frac * 255)` with
    246.5 (GCC's `-fsanitize=undefined` has no such check);
  - `pointer-overflow`, 1: `model.c:5959`, `+= 1` on a null
    `uselessPointer`.

  **Correction (same day).** This task first committed the `offsetof` form
  for every build (2af7d4b), as its plan said, and that broke CI's Linux
  tests job: `lp64_pointer_types.py check` reported `no longer
  pointer-only: StandTile` (and the two records it embeds). GCC prints
  `<stddef.h>`'s `offsetof` macro with each piece on its own indented
  line, the tool looks only 40 characters behind a type name, so it missed
  `__builtin_offsetof (` and took the type for an object held by value.
  The tests job failed on the runs of 2af7d4b, 6b6c49d and 844f7de, and
  their `publish` job was skipped; the task check here had run the gate,
  the two static checks and the harness lines of that CI step, not its
  other lines. The fix guards the `offsetof` form with `__APPLE__`, so the
  trees that tool reads hold the original lines again. Before it was
  pushed, every line of CI's tests step ran in the x86_64 container on a
  snapshot (105 of 108 passed; the other three read Git's file list, which
  a snapshot lacks, and pass in the checkout: `lp64_casts.py check`,
  `test_lp64_overlays.py`, `lp64_overlays.py check --no-defects`), and
  `lp64_pointer_types.py check` printed `OK: 121 pointer-only types, as
  pinned`. Two ways not taken, for the record: taking the offsets from the
  trace's own pointers adds a `(StandTile *)` cast, a new site for
  `lp64_overlays.py`; widening the tool's look-behind fixes its reading of
  `offsetof` but also changes how it counts `ALBank_s` and `ALInstrument`,
  which needs FORK-089's R11 judgement. **That tool defect stands and is
  for the owner:** an `offsetof` of a pointer-only type from a system
  header's macro is misread on a GCC tree.

  **For MAC-002:** three of those sites are in strict-tier files and were
  not touched: `src/game/gunfire.c:5455` (compiler's numbering),
  `src/game/model.c:5959` and
  `src/game/bondview2.c:5505`. The same build also printed 78
  `deprecated-declarations` warnings, all `sprintf`: AddressSanitizer
  switches off the SDK's checked `sprintf` macro and the plain function is
  marked deprecated there, so that class is named for a clang sanitizer
  build too.
  *Ran, on the macOS sanitizer build (`build/mac/san`):* no compiler
  warning; `OK: 705 weak references, 0 strong`; `OK: ran 600 frames`; the
  mission smoke 20 of 20 `PASS` (20 `FAIL` before); `lp64_play.py run --set
  demos,stages,stops,menus,tours,attract --frames-scale 3`: `OK: 117 of
  117 cases`, with no sanitizer report in any log. No new report kind
  appeared beyond the mission smoke's. *Elsewhere:*
  x86_64 container, gate 361 and 394 files with 0 failed, `narrowing
  --check` and `unprototyped --check` `OK`, `test_pointer_bits.sh` passes,
  and all 43 harness lines of CI's tests step pass (`test_buffers.sh`
  as in Task 2); aarch64 `OK: ran 600 frames`; `compare_win32.py commits HEAD
  WORKTREE`: `identical in loaded code and data`.

- **Task 7, the play sets and the pool budgets.** No source changed. On
  the plain macOS build (`build/mac/headless`, at the tree of Task 6):
  `lp64_play.py run --set demos,stages,stops,menus,tours,attract`: `OK:
  117 of 117 cases`, paced in real time; `lp64_play.py peaks --budget
  scripts/port/lp64_budgets.txt`: `OK: 291 pool and stage pairs within
  budget`, with no pool past half its size and no exhaustion line (the
  plan's scratch run counted 292 pairs; the attract loop picks its demos
  at random, so the stages it visits differ from run to run);
  `lp64_play.py traces --expect scripts/port/lp64_demo_traces.txt` against
  an i686 reference: `OK: 14 demos, 14 identical, 0 differing as
  recorded`. The reference was built from the same tree in the x86 container
  (`build/lp64/ref-i686`, the default 32-bit headless tree) and run twice;
  `traces --reference-check` printed `OK: 14 demos agree with themselves`
  after one demo of the first run, `silo2`, was run again (its log had a
  torn line at tick 443, two streams cutting each other, which the tool
  names and refuses). Nothing in these runs showed a dependence on the 4 KB
  page the tree had always run on (macOS arm64 pages are 16 KB), and the
  demos ended at their measured ticks, which they do only at the right
  pace: `portMacSleepUntil` holds the game's 60 retraces a second.

- **Task 10, a macOS job in CI** (the owner's decision 4; done before
  Tasks 8 and 9, which waited on the owner's answer about a download and
  share nothing with it). `.github/workflows/windows-release.yml` gains
  `macos-arm64-tests` on GitHub's `macos-26` runner (Apple Silicon; the
  `macos-latest` image when this was written). It prints the image's
  macOS, Xcode and clang, installs Bash, Ninja and SDL2 with Homebrew (the
  system's Bash is 3.2 and the harnesses need 4; `test_start_input`
  compiles against SDL2), configures and builds `build/mac/headless` (the
  link check runs in the build), runs `lp64_diagnostics.py gate` and
  `narrowing --check` on it, `test_macos_host.sh`, every harness, and the
  game with no ROM. The `publish` job does not list it under `needs`: a
  red macOS job shows on the run and holds back no release.
  Two small scripts keep the job's logic out of the workflow file.
  `scripts/port/macos_harnesses.sh` runs every `scripts/port/test_*.sh`,
  shows a failing one with its exit status and carries on, and passes a
  `NAME: SKIP (reason)` line only when it is on its list of two
  (`test_web_touch` without `emcc`, `test_xwayland_pointer` off Linux), so
  a harness cannot start skipping its body unnoticed; a folder with no
  harness fails. `test_macos_harnesses.sh` tests it on fixture folders on
  any host (its nine checks failed before the runner existed), and CI's
  Linux tests step runs that too. `scripts/port/macos_no_rom.sh
  EXECUTABLE` runs a copy of the game in an empty folder with `GE_ROM`
  unset and `GE_NOINPUT=1` and requires exit status 3 and the line `ge:
  romdata: NO ROM`. `test_macos_host` left `HARNESS_WORKFLOW_EXEMPT`, which
  is empty again.
  Two things the rehearsal and the runner's toolchain brought.
  (1) Run in a fresh clone under the scratch folder, `narrowing --check`
  listed nothing and failed every allowlist line: macOS's `/tmp` is a
  symlink, CMake recorded the files through it, and
  `lp64_static_checks.relative` compared those with the repository's real
  path, so every place counted as outside the repository and was dropped.
  It now compares real paths on both sides
  (`test_a_tree_reached_through_a_symlink_is_still_read`, which failed
  first). The same silent drop was possible on Linux for a checkout
  reached through a symlink. (2) The runner's Xcode is not the Mac's, and
  a clang that lacks one of the 18 class names answers with
  `unknown-warning-option`, an error under `port_macos.c`'s `-Werror`; the
  clang list in `CMakeLists.txt` now starts with
  `-Wno-unknown-warning-option`, which silences nothing on the clang the
  classes were counted with.
  *Ran, before the push:* every command of the job in a fresh clone of the
  repository (no ROM, no `build/` folder) with a `PATH` holding only the
  system's folders and Bash, CMake, Ninja, SDL2's config tool, Python and
  Node: the build with `OK: 705 weak references, 0 strong`; gate `361
  files compiled, 0 failed`; `OK: 33 narrowings in 19 files, all allowed`;
  `test_macos_host: PASS (64-bit)`; `macos_harnesses: 46 passed, 2 skipped
  by name, 0 failed`; `macos_no_rom: OK (exit 3, ...)`. In the main tree:
  `test_lp64_static_checks.py` 35 tests `OK`, the macOS build with no
  compiler warning, `OK: ran 600 frames`, 20 of 20 missions. In the x86_64
  container: gate 361 and 394 files with 0 failed, `narrowing --check` and
  `unprototyped --check` `OK`, `test_lp64_static_checks.py` `OK`,
  `test_harness_widths: PASS`, `test_macos_harnesses: PASS`,
  `test_macos_host: SKIP (not macOS)`, `test_pointer_bits.sh` passes (the
  first container run of these stalled in `unprototyped` with every thread
  idle and was killed after 26 minutes; run again from a fresh snapshot it
  took 11 seconds, so that was the emulated container, not the change).
  aarch64: `OK: ran 600 frames`. `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data`.
  *The job's first run on GitHub* (run 46054927807, on 844f7de): `success`
  in 2 minutes 12 seconds on image `macos-26-arm64`: macOS 26.7.2 (25G332),
  Xcode 26.6 (17F113), Apple clang 21.0.0 (clang-2100.1.1.101), an older
  Xcode than the Mac's 27.2. The build printed no compiler warning and
  `OK: 705 weak references, 0 strong`; gate `361 files compiled, 0
  failed`; `OK: 33 narrowings in 19 files, all allowed`; `test_macos_host:
  PASS (64-bit)`; `macos_harnesses: 46 passed, 2 skipped by name, 0
  failed`; `macos_no_rom: OK (exit 3, ...)`. On that run `linux`,
  `linux-x86_64`, `windows`, `sentry-sdk` and `sentry-smoke` succeeded,
  `tests` failed on Task 6's `lp64_pointer_types` line (its correction is
  above) and `publish` was skipped. The run on the correction (46057656449,
  on 6e6dd06) passed in every job: `tests`, `macos-arm64-tests`, `linux`,
  `linux-x86_64`, `windows`, `sentry-sdk`, `sentry-smoke` and `publish`.
- **Task 8, one `sinf`, `expf` and `powf` for the comparison build** (the
  owner's decision 3; the owner allowed the download on 2026-11-27, "Yes,
  download"). A comparison build (`-DGE_COMPARE=ON`, never shipped) now
  takes these three from Arm's optimized-routines, MIT, instead of the C
  library: v26.07, commit `4be260a5117480382690c6d8c300bc784e927d76`
  (`math/sinf.c`, `sincosf.h`, `sincosf_data.c`, `expf.c`, `exp2f_data.c`,
  `powf.c`, `powf_common.h`, `powf_log2_data.c`, `math_errf.c` and the
  helpers of `math_config.h`; twelve text files with the licence, fetched
  into a scratch folder outside the repository). A shipped build's maths
  is untouched: CMake removes the new files from every build without
  `GE_COMPARE`, and `test_pointer_bits.sh` fails if a plain tree compiles
  or links one.
  *Step 1, the premise, measured before anything was written.* Arm's
  sources built alone with the sweep (`lp64_libm_sweep.c`, with
  `-fno-builtin -ffp-contract=off`) print glibc's hashes, `sinf cc151db4`,
  `expf 8be3a4cd`, `powf 648805d1`, on macOS (Apple clang 21) and in the
  aarch64 and x86_64 containers (GCC 13.3, glibc 2.39), in each of three
  configurations: Arm's default (rounding intrinsics on aarch64), without
  the intrinsics, and that with `WANT_ROUNDING` 0. macOS's own C library
  gives `3990ade5`, `027eb54f`, `e758d294`.
  *The code.* `port/src/port_compare_math_arm.c` (`expf`, `powf` and the
  tables they share), `port/src/port_compare_math_arm_sinf.c` (`sinf`) and
  `port/include/port_compare_math_arm.h` (the three compile-time refusals
  of `port_compare_math.c`: no x87, `FLT_EVAL_METHOD` 0, no fast-math; and
  the bit helpers). The plan named one file; in this tree's layout that
  was 645 lines and the plan keeps a new source file under 500, so it is
  two (405 and 201 lines) and a header. What was changed from Arm's: one
  configuration for every host (no rounding intrinsics, so aarch64 takes
  the same shift-and-subtract path as the others; `WANT_ROUNDING` 1; no
  errno; the 32-entry exp2 table; the unscaled powf tables), no
  `<math.h>` and no call into the C library, every helper and table
  static, powf's special cases moved into a helper, and the code that only
  raises a floating-point exception flag left out. Each statement that
  computes is Arm's, in Arm's order. CMake compiles the three maths files
  with `-ffp-contract=off` by name (`GE_COMPARE_MATH_SRC`); with
  `GE_COMPARE_LIBM` the new files define nothing. `tools/THIRD_PARTY_NOTICES.txt`
  has the entry and the MIT text ("comparison builds only, never
  shipped").
  *Tests, each failing first.* `test_lp64_compare.sh` pins all six sweep
  hashes and links the new files: with the pins alone it failed on macOS
  (`the sweep's sinf hash is 3990ade5, expected cc151db4`).
  `test_pointer_bits.sh` requires the comparison tree to compile and link
  the three maths files, the plain tree to do neither (with the files
  present and no CMake change: `FAIL: bits64 tree compiles or links
  port_compare_math_arm.c`), and the 32-bit video comparison tree to
  compile each with `-ffp-contract=off` (in the x86_64 container, on a
  snapshot whose CMake file gave the flag to `port_compare_math.c` alone:
  `FAIL: 32-bit video compare tree compiles port_compare_math_arm.c
  without -ffp-contract=off`). `test_compare_math.c` gains the
  check the other three have (within two ulp of the C library's double
  function over 100,000 inputs; `powf` over a non-negative base and an
  exponent in [-16, 16)) and one of exact special cases the sweep never
  reaches (17 `powf` pairs, the NaNs, `sinf` of each zero, `expf` at and
  past its limits); six deliberate faults in scratch copies of the files
  each failed it.
  *The port against Arm's originals, in scratch (not committed: the
  originals are not in the repository).* Bit for bit on macOS: `sinf` and
  `expf` over all 4,294,967,296 floats, 0 differ, against Arm's default
  configuration and against the one without intrinsics; `powf` over
  1,597,696 pairs of special values and 200,000,000 scrambled pairs, 0
  differ, against both.
  *Step 3, the Linux comparison builds did not move.* Headless comparison
  trees built from this change in the aarch64 container (native) and the
  x86_64 container (Rosetta 2), `lp64_equiv.py run --set
  demos,solo,mp,menus,reload --repeat 2` on each: `OK: 38 of 38 cases ran`
  and `OK: 38 of 38 cases agree with themselves` on both; `compare
  --streams sim --expect scripts/port/lp64_equiv_expected.txt`: `OK: 38
  cases, 38 streams, 38 identical, 0 as recorded`, so `x64:a64` still has
  no line. One run beyond the plan's: the aarch64 comparison build of the
  commit before this one (6e6dd06, the C library's three functions) ran
  the same 38 cases, and its streams are identical to this change's in
  all 38. The i686 lines of the expected file were not exercised, as the
  plan says: glibc's i686 functions had the hashes now pinned (FORK-089),
  and the 32-bit sweep is in the harness (below).
  *Ran.* macOS: the headless build with no compiler warning and `OK: 705
  weak references, 0 strong` (it compiles none of the maths files); gate
  `361 files compiled, 0 failed`; `OK: 33 narrowings in 19 files, all
  allowed`; `OK: ran 600 frames`; 20 of 20 missions; `macos_harnesses: 46
  passed, 2 skipped by name, 0 failed`; a macOS comparison tree
  (`build/mac/cmp`): gate `365 files compiled, 0 failed`, the six
  functions defined in the executable, `OK: ran 600 frames`. aarch64
  container: `OK: ran 600 frames`. `compare_win32.py commits HEAD
  WORKTREE`: `identical in loaded code and data`. x86_64 container (i686
  and x86_64 halves; Rosetta 2 and qemu), on a snapshot of the change:
  every line of CI's tests step, 108 lines, with the sanitized
  `test_buffers.sh` line run unsanitized (its 32-bit half hangs under the
  Mac's emulation, FORK-089). 103 passed, among them `test_lp64_compare.sh`
  at both widths (`lp64_libm_sweep (32-bit): sinf cc151db4 cosf 4c162bf1
  tanf e3ccc704 atanf f160154d expf 8be3a4cd powf 648805d1`, the same line
  at 64 bits, `test_compare_math: PASS` at both), `Pointer-bits configure
  checks passed` (with its 32-bit trees), gates of 361 and 394 files with 0
  failed, `OK: 0 narrowings`, `OK: 4 unprototyped calls in 4 files, all
  allowed`, `OK: 121 pointer-only types`, `OK: 15 mismatches, all
  allowed`, `test_harness_widths: PASS`. The five that failed there need
  Git, which a snapshot lacks, and pass in the checkout: `lp64_casts.py
  check` (`OK: 24 truncating casts in 11 files, all allowed`),
  `test_lp64_overlays.py`, `lp64_overlays.py check --no-defects` (`OK:
  1620 sites, all reviewed`), `hand_gallery.py verify --allow-pending`
  (`Gallery pending: strict inputs fresh`) and `test_distribution.py`'s
  `test_every_ci_build_folder_is_ignored_by_git` (its other tests passed
  in the container). A first run of those lines was spoiled from
  `test_distribution.py` on by this session, which replaced the
  snapshot's folder under it; the figures are the rerun's.
- **Task 9, the simulation matches the aarch64 Linux build.** No source
  changed. At 4d877cd, a headless comparison tree on macOS
  (`build/mac/cmp`, Apple clang, native) and one in the aarch64 container
  (GCC 13.3, glibc 2.39, native on the same Mac, built from an export of
  the same commit) each ran `lp64_equiv.py run --set
  demos,solo,mp,menus,reload --repeat 2`: `OK: 38 of 38 cases ran` and
  `OK: 38 of 38 cases agree with themselves` on both. `compare --streams
  sim --expect scripts/port/lp64_equiv_expected.txt` on the two folders:
  `OK: 38 cases, 38 streams, 38 identical, 0 as recorded`, 100,975 ticks
  in all, where the plan's measurement before Task 8 had 33 identical and
  5 different. `lp64_equiv.py sensitivity` on the macOS build: `OK: sim
  differs between seeds`. `scripts/port/lp64_equiv_expected.txt` gains no
  line, only a comment in its header that `a64:mac` has none (as `x64:a64`
  has none) and that a line for the pair would carry no hash pin. Only the
  `sim` stream of the default profile is judged: a headless build has no
  picture or sound, and those streams wait for MAC-002. The aarch64
  folder's record names no commit, since an export is not a checkout; the
  tool notes it.
  *Ran.* The seven `test_lp64_equiv*.py` files `OK`. macOS: the build with
  `OK: 705 weak references, 0 strong`, gate `361 files compiled, 0
  failed`, `OK: ran 600 frames`, 20 of 20 missions. x86_64 container:
  gates of 361 and 394 files with 0 failed, `narrowing --check` and
  `unprototyped --check` `OK`. aarch64: `OK: ran 600 frames`.
  `compare_win32.py commits HEAD WORKTREE`: `identical in loaded code and
  data`. The harnesses and the rest of CI's tests step were not rerun:
  the change is a comment in a data file and this text.
  *CI on Task 8's commit* (4d877cd, run 46073108133): `tests`,
  `macos-arm64-tests`, `linux`, `linux-x86_64`, `windows`, `sentry-sdk`
  and `sentry-smoke` succeeded. `publish` failed after its checksums
  passed, at `gh release create`, with `HTTP 403: Resource not accessible
  by integration`: GitHub refused the job's token, and no release was
  made for that commit. Task 8 changed no workflow file, and the cause is
  not known here. It did not recur: the runs on the next two commits
  (46073236837 on 4fde028, another session's, and 46073982716 on 36a280a,
  Task 9's) passed in every job, `publish` and `macos-arm64-tests`
  included.
- **Task 11, the guide and the close.** [The macOS
  guide](../scripts/port/macos.md) is new: what exists (the headless game),
  where it has run, what a developer needs, the build and its checks, the
  play sets, the sanitizer build, the comparison with Linux, what differs
  on macOS and what it lacks; it is finished in MAC-006. `AGENTS.md`
  ("Repo-Local Guidance") gains one paragraph: the `build/mac/` trees, the
  check of a change on a Mac, the link check, the clang forms of the
  static checks, where macOS code goes, and the harness helpers. The
  macOS plan's status table marks MAC-001 done, with its figures and the
  hand-over to MAC-002.
  *The closing runs,* at 36a280a (Task 9's commit, on top of another
  session's WIN64-001, 4fde028) with this task's text, on the Mac:
  - the headless build, no compiler warning, `OK: 705 weak references, 0
    strong`; gate `361 files compiled, 0 failed`; `OK: 33 narrowings in 19
    files, all allowed`; `OK: ran 600 frames`; 20 of 20 missions;
    `macos_no_rom: OK (exit 3, ...)`; `macos_harnesses: 46 passed, 2
    skipped by name, 0 failed` (the plan's 44 and 2, with
    `test_macos_host` and `test_macos_harnesses` added by Tasks 1 and 10);
    `test_macos_host: PASS (64-bit)`;
  - the play sets on it: `OK: 117 of 117 cases`; `OK: 291 pool and stage
    pairs within budget`; the 14 demos against the i686 reference of Task
    7 (made at 2af7d4b's tree, not rebuilt): `OK: 14 demos, 14 identical,
    0 differing as recorded`;
  - the sanitizer build (`build/mac/san`), no compiler warning: `OK: ran
    600 frames`, 20 of 20 missions, the play sets at three times their
    frames `OK: 117 of 117 cases` (`OK: 293 pool and stage pairs within
    budget`), and no AddressSanitizer or undefined-behaviour report in any
    log, under decision 2's checks;
  - the comparison build (`build/mac/cmp`) and the aarch64 container's, of
    the same commit: `OK: 38 of 38 cases ran` and `agree with themselves`
    on both, `OK: 38 cases, 38 streams, 38 identical, 0 as recorded`,
    `OK: sim differs between seeds`.
  In the containers: aarch64 `OK: ran 600 frames`; x86_64 gates of 361 and
  394 files with 0 failed, `OK: 0 narrowings`, `OK: 3 unprototyped calls
  in 3 files, all allowed` (4 before WIN64-001). Of the 110 lines of CI's
  tests step, run on a snapshot in the x86_64 container (the sanitized
  `test_buffers.sh` line unsanitized, as before), 100 passed; the five
  that need Git passed in the checkout (`OK: 24 truncating casts`,
  `test_lp64_overlays.py` `OK`, `OK: 1633 sites, all reviewed`, the
  gallery pending with its strict inputs fresh, and
  `test_every_ci_build_folder_is_ignored_by_git`). **Five were not run
  here:** WIN64-001's MinGW x64 gate (`build/lp64/gate-mingw`: its
  configure, its `ge_buildinfo` target and the three `lp64_diagnostics.py`
  lines that now name that tree) needs `x86_64-w64-mingw32-gcc`, which the
  Mac's `goldeneye` image, built before 4fde028's Dockerfile change, does
  not have; CI runs them. The same three checks on the two Linux trees
  alone are the figures above. `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data`.
  *For MAC-002, measured at the close and edited nowhere:* a macOS video
  tree (`-DGE_VIDEO=ON -DSDL2_LINUX_ROOT=/opt/homebrew`) configures, and 7
  of its 396 steps fail, where the macOS plan measured 75 of 393 in 14
  more files than the headless tree. The seven `port/src` files of that
  measurement compile now (Task 2's `os.h` guards were all they needed).
  The seven that remain are the renderer's, all strict tier:
  `port/fast3d/about.cpp`, `gfx_cc.cpp`, `gfx_opengl.cpp`, `gfx_pc.cpp`,
  `gfx_shiny.cpp`, `weapon_cache.cpp` and `hd_textures.cpp`. They fail
  because the game's `include/math.h` is found in front of libc++'s
  (`<cmath> tried including <math.h> but didn't find libc++'s`, then
  `fabsf`, `expf`, `acosf`, `lroundf`, `fmodf`, `fminf`, `atan2f` and
  `asinf` undeclared, unresolved using-declarations and an ambiguous
  `to_string`); the link, which would still take the Linux line, was not
  reached. Also handed over, each recorded in its task's paragraph above:
  the three sanitizer sites in strict-tier files that decision 2's
  switches cover (`src/game/gunfire.c:5455` by the compiler's numbering,
  `src/game/model.c:5959`, `src/game/bondview2.c:5505`); the two defects
  in debug traces that clang's warnings showed and no build fixes
  (`src/game/lightfixture.c:160-161`, `src/game/prop.c:839`); the 705
  undefined weak references, 702 of them asset symbols and three
  video-only functions (`portHealthWide`, `portMpHudWide`,
  `portInputPadDigMoveP1`) that a video build should define (not
  measured: no video tree links yet); and `lp64_pointer_types.py`'s misreading of `offsetof` on GCC
  trees, which Task 6's correction steps around and does not fix.
  `build/mac/` and the session's scratch folder (the downloaded Arm
  sources among them) were deleted at the close.
- **The final review and its fix pass.** One fresh reviewer read the
  eleven commits against the plan, its Review Focus and the executor's
  rulings: nothing critical, three important findings, each fixed with a
  test that failed first, and one question that a measurement answered.
  1. *`src/game/stan.c` had lost its line endings.* Task 6's two-line edit
     went through a tool that rewrites the whole file, and the commit
     turned 3,747 of its lines from CRLF to LF: a reformatting of an
     upstream-owned file that hid the edit in the diff, which neither the
     commit nor this entry said, and which Task 6's correction left in
     place. The file has its own endings again, written to the index
     unfiltered (`.gitattributes` would otherwise normalise it once more);
     against the commit before Task 6 it now differs by the five guarded
     lines and nothing else. `scripts/port/test_line_endings.py` (new, in
     CI's tests step) pins the 17 tracked files Git stores with CRLF or
     mixed endings and fails when one loses them or another gains them; it
     failed on `stan.c` first. No compiled byte depends on it (the Windows
     comparison below).
  2. *`test_web_touch.sh` could pass without its compiler off macOS.*
     Task 4's `harness_skip_unless_tool` skipped wherever `emcc` was
     missing, so CI's browser job (`web-pages.yml`), which runs that
     harness in the SDK image, would have printed `SKIP` and passed if the
     image ever lacked it. The helper now skips only on a Mac and returns 0
     elsewhere, so the harness fails on the missing tool as it did before
     Task 4 (`a missing tool is not skipped off macOS`, in
     `test_harness_widths.sh`, failed first).
  3. *The skip list saw one spelling.* `macos_harnesses.sh` matched only
     `NAME: SKIP (`, so the partial skips of four harnesses were held by
     nothing, and a harness that printed nothing passed. It now treats
     every line that speaks of skipping ("skip", "skipped", "SKIP", "did
     not run"; a line starting `ok: ` is a check's own name) as a skip
     line that must start with one of its 17 listed lines, shows the
     partial ones as `PART`, and fails a harness that prints nothing.
     `test_macos_harnesses.sh` gained seven checks, which failed first.
     This supersedes Task 10's "list of two": two harnesses still skip
     whole, and 15 listed lines are parts (`test_pointer_bits`' 32-bit and
     MinGW cases, `test_abi_probe`'s 32-bit and Windows x64 halves,
     `test_save_widths`' other width, `test_lp64_address`'s `-no-pie`
     case, `test_save_transfer`'s two Windows-only tests, and one game log
     line of `test_enhanced_fonts`). The plan named three skips; its
     as-built note now names the rest.
  *The question: are Task 8's three functions glibc's bits?* The plan's
  test was the sweep's 1,048,576 inputs, which passed. Compared in the
  containers with the C library itself, in scratch (a NaN counted as one
  value): against aarch64 glibc 2.39, `expf` is equal on all
  4,294,967,296 floats, `sinf` differs on 12 (six values and their
  negatives, |x| between 53 and 117, each by one unit in the last place),
  and `powf` is equal on 300,000,000 scrambled pairs and differs on 19 of
  about 940 million pairs chosen at its range edges. Against x86_64 glibc
  on a processor with FMA (the container's, under Rosetta 2): the same 12
  `sinf` inputs, 2 `expf` inputs and the same kind of `powf` pairs.
  Against i686 glibc: equal on all 14 of the differing inputs listed and
  on 20,000,000 scrambled pairs (not run over every float: 32-bit code is
  emulated here). The cause is fused multiply-adds: Arm's originals built
  with `-ffp-contract=fast` and their default aarch64 configuration equal
  aarch64 glibc on every float for `sinf` and `expf` and on all the `powf`
  pairs above, and built without fusing they equal this port. So glibc's
  hosts never agreed with each other on every input, only on those the
  sweep and the cases reach; the port, which must not fuse, follows the
  i686 results, and every comparison build now agrees on all of them. The
  Linux comparison streams did not move (Task 8's before-and-after run),
  and no line of the expected file was exercised again at i686: the
  reviewer advised an i686 `stage-jungle` run against its pins, which the
  plan leaves out and this session did not make. `port_compare_math_arm.c`
  and the guide say what was found. This went to the owner against
  decision 3, whose wording was "reproduce glibc's bits". **The owner
  accepted the functions as built (2026-11-27, "Accept as built"):** the
  comparison build's `sinf`, `expf` and `powf` are Arm's without fused
  multiply-adds, equal to glibc's on the sweep and on every input the 38
  cases reach, and not glibc's bits on the inputs counted above. The
  i686 `stage-jungle` run was still not made.
  *Left as the reviewer's minor notes, not acted on:* a NaN's sign is the
  host's in these functions; no `#pragma STDC FP_CONTRACT OFF` in the Arm
  files (flags alone prevent fusing); the Apple-Silicon-only refusal reads
  `CMAKE_SYSTEM_PROCESSOR`; clang's narrowing warning misses narrowings to
  16 or 8 bits, and `__APPLE__` branches are outside `unprototyped`;
  `macos_no_rom.sh` and `macos_harnesses.sh` have no deadline of their
  own; the two clang blocks in `CMakeLists.txt` would apply to a clang
  off macOS; and three text slips (`CMakeLists.txt`'s "Linux gcc only"
  beside the sanitizer options, "All eight failed" in Task 5's paragraph
  where seven tests were added, one `nanosleep` in the plan's Task 1).
  *Ran after the fix pass.* macOS: `test_line_endings.py` `OK`,
  `test_harness_widths: PASS`, `test_macos_harnesses: PASS`,
  `macos_harnesses: 46 passed, 2 skipped by name, 0 failed` with its 15
  `PART` lines, the headless build rebuilt with `OK: 705 weak references,
  0 strong`, gate `361 files compiled, 0 failed`, `OK: ran 600 frames`, 20
  of 20 missions. The play sets, the sanitizer sets and the comparison run
  were not repeated: the pass changed no compiled byte (line endings, a
  comment, shell and Python). x86_64 container, on a snapshot: gates of 361
  and 394 files with 0 failed, `narrowing --check` and `unprototyped
  --check` `OK`; of the 111 lines of CI's tests step, 100 passed
  (`test_harness_widths: PASS` and `test_macos_harnesses: PASS` among
  them), the six that need Git passed in the checkout (the five of the
  closing runs and `test_line_endings.py`), and the five MinGW x64 lines
  could not run, as above; `test_web_touch.sh`, which that image cannot
  run for want of `emcc`, now exits 127 there instead of printing `SKIP`.
  aarch64: `OK: ran 600 frames`. `compare_win32.py commits HEAD WORKTREE`:
  `identical in loaded code and data`. CI on the closing commit
  (`9a1e389`, run 46082375237) passed in every job, `tests`,
  `macos-arm64-tests` and `publish` among them, so the five MinGW x64
  lines ran there.

**MAC-002's plan (2026-11-27, documentation only).**
[`scripts/port/macos_mac_002.md`](../scripts/port/macos_mac_002.md) plans the
window, picture, sound and input in 13 tasks. It was measured on a scratch
copy of `main` at 567251f outside the repository; no source, tool or
workflow file changed, and nothing it describes is built. What the
measurements found, each with its command or file reference in the plan:

- The macOS video tree fails 7 of 396 steps, all C++ under `port/fast3d/`,
  because libc++'s `<cmath>` finds the game's `include/math.h`. Three
  lines in that header clear six; the seventh needs one cast in
  `hd_textures.cpp`, a strict-tier file. With a link line of SDL2 alone it
  links (`OK: 702 weak references, 0 strong`), and the gate compiles its
  393 files.
- With the executable's path taken from dyld instead of `/proc/self/exe`
  the game starts, gets Apple's OpenGL 4.1 core context and draws Dam
  correctly. The log holds three faults the Linux logs do not: the two sky
  programs' retained twins fail to link under the core profile, glad's
  loader logs 36 functions the context does not export, and a 3.0 request
  fails before the 4.1 one.
- A window created and never shown is drawn by the GPU on macOS. With a
  variable that keeps the game's window hidden and `cocoa` as the tools'
  video driver: 119 of 119 video play cases (the two sound cases among
  them), 318 pool and stage pairs within budget, 20 of 20 missions.
- A macOS video comparison build against the aarch64 Linux one, both at
  567251f: 38 of 38 simulation streams, 38 of 38 picture digests and 24 of
  24 sound streams identical.
- A sanitizer video build ran Dam with no report. The late-load audit and
  the smoke benchmark run on macOS as they are.
- Retina needs two edits, not one: `gfx_sdl2.cpp:396` tests an SDL
  enumerator with `#ifdef`, so no build has ever asked for a HiDPI window.
  With both, Dam is drawn at 3,456x2,234 and holds 120 pictures a second.
- At the tools' 60 Hz tick a shown window on the 120 Hz panel logs frames
  of 25 ms; at the shipped 120 Hz it does not.
- A defect in every build, read and not run: `gfx_sdl2.cpp:827` copies a
  screenshot row into a 4,096-pixel stack buffer whatever the drawable's
  width.

The owner accepted the plan's five recommendations on 2026-11-28 ("Accept
all five"): hidden windows for automated runs; the strict branch
`macos/strict` kept current by merging, never rebased, which the macOS
plan's "Landing" now says in place of "kept rebased"; Retina on without a
new setting; the screenshot row fixed for every build; the cost figures
as a first macOS baseline. The same change corrected the plan's count of
measurement runs that showed a window on the owner's screen (about ten,
not three). The scratch copy and its run folders were deleted; the
aarch64 reference run stayed under `build/lp64/` until the same cleanup.

**MAC-002 as built.** One paragraph a task. Each task is made and checked
in a second working tree on the branch `macos/strict`
(`git worktree add -b macos/strict ../Iron-Sights-macos-strict main`), at
that branch's tip; its files outside the strict tier are then committed on
`main`, `main` is merged into the branch, and its strict-tier files are
committed on the branch, which is pushed and never rebased. A paragraph
names both halves; the branch's own record of its commits is a paragraph
that existed only on the branch until the owner's laptop landed it
(2026-12-05). What ran
is on the owner's Mac (macOS 27.2.1, Apple M4 Max, Apple clang 21.0.0,
Homebrew SDL2 2.32.10) and in the containers of `scripts/port/lp64_env.py`.

- **Task 1, the video tree builds and links.** *On `main`:*
  `CMakeLists.txt` gives a macOS video build its own SDL2: the cache path
  `SDL2_MACOS_ROOT` (default `/opt/homebrew`) must hold
  `lib/libSDL2.dylib`, or the configure stops naming the variable and `brew
  install sdl2`; the game and `ge_save_transfer` include
  `${SDL2_MACOS_ROOT}/include/SDL2`, and the link names that one library
  and nothing of Linux's line (`SDL2 GL dl pthread`): macOS has no `libGL`,
  glad resolves every GL function through SDL, and `dlopen` and threads are
  in libSystem. `include/math.h` starts with `#include_next <math.h>` for
  `__APPLE__` C++ only, as `include/string.h` and `include/stdlib.h` do for
  every hosted C++ build: libc++'s `<cmath>` includes `<math.h>` expecting
  its own wrapper and found the game's, which `-I include` puts first, and
  six renderer files failed on `fabsf`, `acosf` and `expf` undeclared. C,
  and C++ on every other platform, read the file as before. The clang list
  names two C++ classes with their counts, counted by compiling every C++
  file without them: `macro-redefined` 13 (the game's `M_PI` family after
  the system's) and `null-character` 1 (`port/fast3d/gfx_sdl2.cpp:711`
  holds a NUL byte inside a character literal), with
  `unknown-warning-option` first as for C.
  `scripts/port/test_pointer_bits.sh` gained case 0b for macOS: a 64-bit
  video tree's link names `/lib/libSDL2.dylib` and neither `-lGL` nor
  `-ldl`, and a configure with `-DSDL2_MACOS_ROOT=/nonexistent` fails
  naming the variable (it read the Makefile generator's `link.txt`, as the
  harness's other cases do, not `build.ninja`; before the CMake change it
  failed with "macOS video link does not name libSDL2.dylib").
  *On `macos/strict`:* one line, `port/fast3d/hd_textures.cpp:252`, where
  `std::to_string` of a file time's count is ambiguous on libc++ (its file
  clock counts in `__int128`) and now takes a `static_cast<long long>`,
  the value's own type on 32-bit Windows and Linux and a `long` of the
  same width on 64-bit Linux, where the text it makes is the same. **On `main` alone the macOS
  video tree fails in exactly that one file** (`cmake --build ... -- -k 0`
  in the checkout: one `FAILED`, `call to 'to_string' is ambiguous`) until
  the branch lands.
  *Ran, at the branch's tip:* `build/mac/video` (`-DGE_POINTER_BITS=64
  -DGE_VIDEO=ON`, Ninja) builds with no compiler warning and `OK: 702 weak
  references, 0 strong`; `lp64_diagnostics.py gate`: `393 files compiled, 0
  failed`; `narrowing --check`: `OK: 33 narrowings in 19 files, all
  allowed`. The headless tree builds (`OK: 705 weak references, 0 strong`),
  `lp64_boot.py --expect-run --frames 600`: `OK: ran 600 frames`, and
  `macos_harnesses.sh`: `47 passed, 2 skipped by name, 0 failed`. In the
  x86_64 container the gate compiled `build/lp64/gate` and `gate-video`
  (361 and 402 files, 0 failed), `narrowing --check` `OK: 0 narrowings`,
  `unprototyped --check` `OK: 3 unprototyped calls in 3 files, all
  allowed`; in the aarch64 container `OK: ran 600 frames`.
  `compare_win32.py commits main WORKTREE` in the branch's tree, with both
  halves: `identical in loaded code and data; .buildid differs`.

- **Task 2, the game finds itself and starts.** *On `main`:*
  `portMacExecutablePath` (`port/src/port_macos.c`, `port_macos.h`): the
  running executable's real path, from `_NSGetExecutablePath` and
  `realpath`, NUL-terminated; it returns the length, or 0 with the buffer
  unchanged when the path does not fit or cannot be read. The header gained
  `extern "C"` for the renderer's C++. `port/src/main.c` takes the data
  root from it in an `__APPLE__` branch beside the `readlink` of
  `/proc/self/exe`, which the other platforms keep; `argv[0]` stays the
  fallback, and it was all macOS had (it worked only when the game was
  started by a full path). `scripts/port/test_macos_host.sh` gained three
  cases (driver `test_macos_host.c`): the path is absolute and names the
  test's own file (`st_dev` and `st_ino` equal); a 4-byte buffer returns 0
  and keeps its bytes; started through a symlink in a folder whose name has
  a space, it is the real file's path. They failed to compile before the
  function existed.
  *On `macos/strict`:* `port/fast3d/save_transfer.cpp` reads the restart
  path from the same function in an `__APPLE__` branch. Without it a macOS
  game stops at startup with `ge: save transfer: Cannot locate Iron Sights
  for restart.`, so **`main` alone still cannot start a macOS video game**
  (nor build one, Task 1).
  *Ran, at the branch's tip:* `test_macos_host: PASS (64-bit)` with eight
  cases. The game started twice in a visible 640x480 window (about 5 s
  each, `GE_FRAMES=300`, `GE_NOINPUT=1`, `SDL_AUDIODRIVER=dummy`, a
  `midas.ini` of `[display] fullscreen=windowed`): by its full path, exit
  0, `ge: video: window + GL context up`, `GL: version: 4.1 Metal - 91.7`
  and `ge: frame limit reached: frames=300 gfxtasks=145`; and by a relative
  path from another folder, exit 0, `gfxtasks=146`, its `ge: root:` line
  naming the executable's folder. The task check: the video tree builds
  (`OK: 702 weak references, 0 strong`), gate `393 files compiled, 0
  failed`, `OK: 33 narrowings in 19 files, all allowed`; the headless tree
  builds, `OK: ran 600 frames`, `macos_harnesses: 47 passed, 2 skipped by
  name, 0 failed`; the x86_64 gate 361 and 402 files, 0 failed, with both
  static checks `OK`; aarch64 `OK: ran 600 frames`; `compare_win32.py
  commits main WORKTREE`: `identical in loaded code and data`.

- **Task 3, the tools run the game in a hidden window** (the owner's
  decision 1). *On `main`:* `scripts/port/lp64_play_run.py` picks the SDL
  video driver by host, `host_video_driver(os_name, platform)`: `cocoa` on
  macOS, `windows` on Windows, `offscreen` elsewhere (SDL's offscreen
  driver makes no GL window on a Mac). `host_video_variables(platform)` is
  the set a video case gets; `VIDEO_VARIABLES` stays the module's name for
  the host's own. On macOS it adds `GE_WINDOW_HIDDEN=1` (the game creates
  its window and never shows it) and `SDL_MAC_BACKGROUND_APP=1`, SDL's own
  hint. The second is not in the plan: measured with `lsappinfo`, a hidden
  case kept the frontmost app where it was but was listed as a foreground
  app, with a Dock icon, for as long as it ran; with the hint it is
  `BackgroundOnly` and draws the same (Dam, 900 frames, 890 pictures, its
  screenshot read by eye). Linux's and Windows' sets are byte for byte
  what they were, which a test now pins. `lp64_play.py`, `lp64_equiv.py`
  and `audit_buffers.py` take the set unchanged, so each refuses `--env
  GE_WINDOW_HIDDEN` with `--video` on a Mac; `lp64_equiv_pictures.py`'s
  gallery mode takes the driver and the two macOS variables from the same
  set instead of naming `offscreen`, and keeps the gallery's own window
  size. Tests, each failing before its change: `test_run_copies.py` (the
  driver for each host, the hidden window, the background app, the Linux
  and Windows sets), `test_lp64_play_options.py` (`--env
  GE_WINDOW_HIDDEN=0` refused where the tool sets it; the case's
  environment is the host's set), `test_lp64_equiv_pictures.py` (the
  gallery's environment on a macOS and a Linux set).
  *On `macos/strict`:* `port/fast3d/gfx_sdl2.cpp` does not show its window
  when `GE_WINDOW_HIDDEN` is set, inside `#ifdef __APPLE__`.
  `port/src/port_console_env.h`, a list pasted by hand, is left alone.
  *Ran, at the branch's tip, every window hidden:* `lp64_play.py run
  --video --set demos,stages,stops,menus,tours,attract,sound`: `OK: 119 of
  119 cases` in 15 min 49 s; `peaks --budget`: `OK: 319 pool and stage
  pairs within budget`; `lp64_play.py sound`: `capture-dam` 27.80 s, peak
  16,103, and `capture-title` 27.80 s, peak 23,568, both 22,050 Hz stereo;
  `audit_buffers.py --mission-smoke --video --frames 1800 --jobs 4`: 20 of
  20 `PASS` in 2 min 32 s, each with its pictures (Dam 1,792). The play
  sets ran before the background-app hint was added and the mission smoke
  again after it (20 of 20); Task 4 reruns the play sets with it. The six
  changed or dependent Python tests pass on macOS and in the aarch64
  container. The task check: the headless tree, `OK: ran 600 frames`,
  `macos_harnesses: 47 passed, 2 skipped by name, 0 failed`; the x86_64
  gate 361 and 402 files, 0 failed, both static checks `OK`; aarch64 `OK:
  ran 600 frames`; `compare_win32.py commits main WORKTREE`: `identical in
  loaded code and data`.

- **Task 4, the core profile first, and a clean log.** *On `main`:*
  `scripts/port/lp64_play_judge.py` fails a video case whose log holds a
  render fault (`RENDER_FAULTS`): `Failed to compile`, `Failed to link` or
  `GL: could not find function`, the renderer's own reports
  (`port/fast3d/gfx_opengl.cpp`), after each of which the game carries on,
  so nothing else failed the case. A headless case is not judged by them.
  It applies on every host; the 20 Linux video logs kept under
  `build/lp64/smoke` hold none, and Task 5's aarch64 runs are judged by
  it. `test_lp64_play_video.py` has the four cases (three failed before the
  rule). With the rule and before the branch's edits, the macOS `sound` and
  `stops` sets failed 14 of 14, each naming `GL: could not find function:
  glVertexP2ui`.
  *On `macos/strict`, all inside `#ifdef __APPLE__`:* the context list of
  `port/fast3d/gfx_sdl2.cpp` is 4.1 core, then 3.2 core, and nothing else,
  so the 3.0 compatibility request no longer makes and destroys a window
  first. `gfx_opengl.cpp`'s loader counts the functions the context does
  not export instead of logging each as an error, and one line gives the
  count: `GL: 30 functions not exported by this context` (30, not the
  plan's 36: the packed-vertex family, `glVertexP2ui` to
  `glSecondaryColorP3uiv`; no file under `port/fast3d/` but glad names any
  of them). No retained twin is linked for a program with
  `opt_ge_sky_pixdiv`: its fragment shader reads `vGeSkyQ`, which only the
  interpreter's vertex shader writes; the compatibility profile links such
  a twin with the input unwritten and the core profile refuses it (`Failed
  to link the retained program ... 'vGeSkyQ' not written by vertex
  shader`, in 52 of the 119 logs before). The twin's program is 0, which
  means what a failed link meant, without the error: a retained build with
  it is refused and its list stays on the interpreter. Skipping was chosen
  over writing the varying: a twin that wrote a constant would draw a
  wrong texture divide if it were ever used, and it never is, because the
  sky and water are RDP triangles (`gfx_rdp_triangle`) drawn outside any
  room's display list, which is all the room cache captures.
  *Ran, at the branch's tip, hidden, now with the background-app hint of
  Task 3:* the play sets `OK: 119 of 119 cases` (15 min 49 s), `OK: 319
  pool and stage pairs within budget`, recordings 27.78 s peaking 16,103
  and 27.80 s peaking 22,400; the mission smoke 20 of 20. Over the 119
  logs: 0 lines of the three patterns, 119 `SDL: created GL4.1core
  context`, 0 `could not create`, 119 `GL: 30 functions not exported by
  this context`. The task check: video tree `OK: 702 weak references, 0
  strong`, gate 393 files, 0 failed, `OK: 33 narrowings in 19 files, all
  allowed`; headless `OK: ran 600 frames` and `macos_harnesses: 47 passed,
  2 skipped by name, 0 failed`; the x86_64 gate 0 failed with both static
  checks `OK`; aarch64 `OK: ran 600 frames`; `compare_win32.py commits
  main WORKTREE`: `identical in loaded code and data`.

- **Task 5, the same pictures, simulation and sound as aarch64 Linux.**
  *On `main`; no strict-tier file.* A macOS video comparison build
  (`build/mac/cmp-video`, `-DGE_COMPARE=ON -DGE_VIDEO=ON`) and the aarch64
  Linux one (`build/lp64/cmp-a64-video`, in its container, at `main`
  ee6c774, which the branch had merged) each ran `lp64_equiv.py run
  --video --set demos,solo,mp,menus,reload --repeat 2`: `OK: 38 of 38
  cases ran` and `OK: 38 of 38 cases agree with themselves` on both (about
  7 min 35 s each; the macOS runs hidden). `compare --expect
  lp64_equiv_expected.txt A64 MAC`: `sim` `38 streams, 38 identical`, `gfx`
  `38 identical`, `snd` `24 streams, 24 identical` (a demo's sound is
  never judged). So what the game asks the renderer to draw is the same on
  Apple's 4.1 core context as on Mesa's 3.0 compatibility one.
  **With every fork option on (`--profile all`), 11 of the 38 picture
  digests differed** (`facility3`, `bunker2`, `frigate1`, `frigate2`,
  `stage-bunker2`, `stage-statue`, `stage-archives`, `stage-streets`,
  `stage-depot`, `stage-caverns`, `stage-cradle`), with `sim` and `snd`
  identical. Traced: `GE_GFXDIGEST_DETAIL` named two calls of Bunker 2's
  frame 6, the vertices of a `draw_triangles` and of a `retained_build`;
  running that case with eight subsets of the profile's 70 keys, then with
  each key of the differing subset alone, on both hosts, left one key,
  `baked_lighting`. Its tracer (`port/src/port_baked_trace.c`) builds its
  tree by sorting each node's triangles by centroid with `SDL_qsort`,
  which is the host's `qsort`, and many centroids are equal (level
  geometry is full of axis-aligned quads): glibc's `qsort` is a merge sort
  and keeps equal keys in the order they came, macOS's does not. The trees
  differed, and with them which of two surfaces at one distance a ray
  hits. Routing the tracer's `powf`, `sinf` and `cosf` (which it calls
  through SDL, so through the host's C library even in a comparison build)
  to the in-tree functions changed nothing, which ruled the C library out;
  a stable sort on macOS made Bunker 2's digest Linux's.
  *The change:* `port/src/port_baked_sort.h` (new), `portBakeStableSort`,
  a bottom-up merge sort of triangle indices by centroid; under
  `#if defined(__APPLE__)` the tree build calls it, with working space
  allocated once a build, and the comparator the other builds give
  `SDL_qsort` is compiled out there (unused, it failed the harness's
  `-Werror`). Every macOS build takes it, shipped ones too, so a Mac's
  bake is a Linux build's; the other builds compile the tokens they had.
  `scripts/port/test_baked_trace.sh` (driver `test_baked_trace.c`) gained
  three cases on every host: equal keys keep their order; 1,000 triangles
  with seven distinct keys sort as a stable insertion sort does; an empty
  or single list is left alone. They failed before the header existed.
  The working space's allocation is one more `stored` site of
  `lp64_overlays.py` (a macOS-only line, which the scanner reads on every
  host): it has its reviewed line, and `test_lp64_overlays.py`'s pinned
  count of that kind is 294.
  **A finding left as it is:** the bake therefore depends on the host's
  `qsort` on the other builds too. Windows' is not glibc's, so a Windows
  bake may colour a few vertices otherwise than a Linux one; that pair is
  compared only under the default profile, where Baked Lighting is off. A
  stable sort for every build would change the Windows program and, where
  it moved a vertex, the pinned Linux streams, so it is the owner's call.
  *Ran, at the branch's tip with this change (a scratch working tree,
  since the branch's own tree held Task 6's work):* both macOS runs again,
  default and `--profile all`, `38 of 38` and agreeing with themselves;
  against the aarch64 runs of each profile, `sim` 38, `gfx` 38 and `snd`
  24 identical, twice, and no `a64:mac` line was written
  (`lp64_equiv_expected.txt`'s header now says so for `gfx` and `snd`).
  `lp64_equiv.py sensitivity --video` on the macOS build: `OK: sim, gfx
  and snd differ between seeds`.
  *The drawn pixels, by eye.* Both builds once more with `--draw --shots
  600` (two heavy stages, Control and Caverns, passed the aarch64
  container's time limit drawn in software and were run again with
  `--timeout-scale 4`). `lp64_equiv_pictures.py shots`: all 38 cases
  differ, as expected of two rasterizers, by 23,626 to 203,443 of 307,200
  pixels with a largest channel difference of 31 to 200. Read side by
  side at picture 1,200: the 24 lockstep cases show the same frame on both
  hosts and the same picture (level, sky, characters, the gun and hand,
  the HUD, the four-player split, the cast list); macOS's minified
  textures are a little sharper, and Mesa's pictures have faint lines
  along some surfaces' edges that macOS's lack. Nothing is missing or
  miscoloured on macOS. The 14 demos are paced, so a screenshot counted in
  pictures is another moment of the intro on each host; their pictures
  were read each on its own and rest on the digest, which is keyed by the
  recording's tick.
  *The hands, by eye.* `lp64_equiv_pictures.py gallery --keep-shots`
  (hidden): `OK: 216 captures ...; 108 of 108 cases repeat their pose
  between samples`. Twelve captures (the Blue and Snow wardrobes; PP7,
  AK47 and Klobb; hip and aimed, the fork's arms) were read beside the
  committed images of `review/hand-gallery`: hand, cuff, sleeve, watch and
  the support hand are as committed. Nothing was written to that folder
  and `hand_gallery.py generate` was not run.
  *The task check,* in the same scratch tree: the video tree `OK: 702
  weak references, 0 strong`, gate 393 files, 0 failed, `OK: 33 narrowings
  in 19 files, all allowed`; the mission smoke 20 of 20; the headless
  tree, `OK: ran 600 frames`, `macos_harnesses: 47 passed, 2 skipped by
  name, 0 failed`; the x86_64 gate 0 failed with both static checks `OK`,
  and `test_baked_trace: PASS` there at 32 and 64 bits; aarch64 `OK: ran
  600 frames`; `compare_win32.py commits main WORKTREE`: `identical in
  loaded code and data`.

- **Task 6, Retina** (the owner's decision 3). On a HiDPI display SDL
  measures the window, the mouse and the pointer warp in points and the GL
  drawable in pixels. The rule: sizes saved to `midas.ini` and positions
  given to SDL are points; sizes given to the renderer and compared with
  the framebuffer are pixels. *On `main`:* `port/src/video.c` sets
  `allow_hidpi` under `__APPLE__` unless `GE_WINDOW` is set, so a tool's
  run keeps one pixel a point and its pictures and digests do not change
  with the Mac's display; no setting and no ini key. `GE_HIDPI=1` or `0`
  (macOS only, not in the plan) says it outright for a measuring run: the
  benchmark sets `GE_WINDOW`, and Retina's cost is that run with
  `GE_HIDPI=1` against it without. `port/src/port_hidpi.c`
  (`port/include/port_hidpi.h`, new; CMake compiles the file only on
  macOS, under `-Wall -Wextra -Werror`) has `portHidpiToPixels` and
  `portHidpiToPoints`: a value scaled by the two sizes of one axis,
  rounded to nearest, unchanged when the sizes are equal or either is not
  positive. The header declares them with `int32_t`, the game's `s32`, so
  the renderer's C++ and a harness without game headers can include it.
  `port/src/input_pc.c` keeps everything in SDL's points and converts in
  the three functions that hand a position to the menus or take one from
  them (`portInputMouseWindowPos`, `portInputMouseWarp`,
  `portInputMousePark`), reading the window's two sizes once a poll on the
  main thread; the menus (`video.c`) go on measuring the window in the
  renderer's pixels. The Resolution list (`videoResBuild`,
  `portVideoResCurrent`) measures the window in points on macOS, as
  display modes, `window_width` and `set_dimensions` are: the drawable's
  pixel size would have added a bogus entry and matched none. The size
  saved to the ini (`remember_window_geometry`) and the window fitted to
  the display were already points. Every edit is inside `#if
  defined(__APPLE__)`. `portBmpPackRows`, an inline function in
  `port_hidpi.h`, repacks a screenshot's rows for a BMP file at any width
  with no row buffer (last row first, each row from its last pixel, the
  padding zeroed); nothing on `main` calls it yet. `scripts/port/test_hidpi.sh`
  (driver `test_hidpi.c`, new; every width the host offers; named in the
  workflow's tests step, and run by `macos_harnesses.sh`) has nine cases:
  100 of 640 points on 1,280 pixels is 200 and 0 stays 0; the last point
  maps inside the last pixel pair; equal sizes and a window with no size
  return the value; a 1.5 scale rounds to nearest; a negative position
  stays negative; to-points of to-pixels returns each of 1,728 points;
  rows of 1, 2, 3, 4, 4,096, 4,097 and 5,120 pixels are packed whole with
  a guard byte intact; an empty image is left alone. Each failed before
  its function existed.
  *On `macos/strict`:* `port/fast3d/gfx_sdl2.cpp`'s guard around
  `SDL_WINDOW_ALLOW_HIGHDPI` is true on macOS (the name is an enumerator,
  so `#ifdef` was false in every build and none ever asked for a HiDPI
  window; the other builds still compile nothing there); its screenshot
  calls `portBmpPackRows` in every build (decision 4: the 4,096-pixel row
  buffer on the stack was overrun by a wider drawable); and
  `port/fast3d/gfx_pc.cpp` sizes the first framebuffer from the drawable
  on macOS, as every later frame's is.
  *Ran, at the branch's tip.* Visible, 5 s: a `midas.ini` of
  `fullscreen=windowed`, 640 by 480, and no `GE_WINDOW` logged `SDL:
  window 640x480` and `SDL: drawable 1280x960`; hidden with `GE_WINDOW`
  set, `drawable 640x480`; with `GE_WINDOW` and `GE_HIDPI=1`, 1280x960
  (640x480 before the override existed); with `GE_HIDPI=0` alone, 640x480.
  A hidden Retina run's `GE_SHOT` screenshot is 1,280x960 and shows the
  whole picture (Dam's opening, read by eye). The pointer on a Retina
  menu, by hand, is on Task 13's list: this Mac could not reach a
  5,120-pixel screenshot end to end either (the game clamps a window to
  the display, 3,456 pixels).
  *Cost* (`bench.py run --smoke --resolution 1728x1117`, hidden, one
  session, three repeats; `off` and `on` are one executable without and
  with `GE_HIDPI=1`, so 1,728x1,117 against 3,456x2,234 pixels; run-to-run
  range 1 to 5%). Default preset, pictures a second and render ms a frame:
  `cradle-fight` 409 and 2.04 off, 348 and 2.39 on (-15%); `dam-walk` 610
  and 1.24, 574 and 1.30 (-6%); `temple-4p` 399 and 2.10, 287 and 3.06
  (-28%). Matched preset: 900 to 829, 1,299 to 1,245, 980 to 826. Retina
  costs at most about 1 ms of render a frame here, a long way inside a
  120 Hz frame's 8.3 ms, so it stays on with no setting; the Low Res row
  is the player's way to fewer pixels.
  *The task check:* video tree `OK: 702 weak references, 0 strong`, gate
  394 files, 0 failed, `OK: 33 narrowings in 19 files, all allowed`;
  mission smoke 20 of 20; the comparison builds again, default and
  `--profile all`, 38 of 38 each and `sim` 38, `gfx` 38, `snd` 24
  identical to the aarch64 runs of Task 5 under both; headless `OK: ran
  600 frames`, `macos_harnesses: 48 passed, 2 skipped by name, 0 failed`
  (`test_hidpi` is the 48th); the x86_64 gate 0 failed with both static
  checks `OK`, `test_hidpi` and `test_harness_widths` passing there at 32
  and 64 bits; aarch64 `OK: ran 600 frames`. `compare_win32.py commits
  HEAD WORKTREE` in the checkout, the half on `main`: `identical in loaded
  code and data`. In the branch's tree, with the screenshot change, it
  differs as decision 4 expects: by symbol, `gfx_sdl_maybe_screenshot` no
  longer exists as its own function and `gfx_sdl_swap_buffers_begin`, its
  one caller, is 5,344 bytes where it was 4,112 (without the 12 KB row
  array the compiler inlines it); no other function's size changed.

- **Task 7, fullscreen, and what a Mac user expects of a window.** *On
  `main`:* the in-game help line of the Display Mode row
  (`port/src/port_option_help.c`) reads "Windowed, Borderless (the Mac's
  own fullscreen), or exclusive Fullscreen." in the macOS build only,
  inside `#if defined(__APPLE__)`. `tools/midas_ini_help.txt` is left as
  it is: one data file is copied beside every build, so it cannot carry
  wording for one of them.
  *On `macos/strict`, all inside `#ifdef __APPLE__`
  (`port/fast3d/gfx_sdl2.cpp`):* Borderless, the default, is the system's
  own fullscreen there, SDL's desktop fullscreen
  (`SDL_SetWindowFullscreen(wnd, SDL_WINDOW_FULLSCREEN_DESKTOP)`), in
  place of the display-sized borderless window the other builds make,
  which leaves the macOS menu bar and Dock in place. The windowed size and
  position are kept and put back on leaving. A game that starts
  fullscreen makes its window at the windowed size and enters fullscreen
  once the window is shown, so there is a window to go back to, and logs
  `SDL: system fullscreen, window WxH, drawable WxH on display N`.
  `set_fullscreen` no longer calls `SDL_SetWindowFullscreen(wnd, 0)` on
  its way into borderless on macOS (there it would have left the
  fullscreen it was entering); it does so only out of exclusive.
  *Measured (visible, about 6 s each, Dam, `GE_NOINPUT=1`, silent):*
  started with `fullscreen=borderless` and with `fullscreen=fullscreen`
  (one mode, two spellings): `SDL: system fullscreen, window 1728x1084,
  drawable 3456x2168 on display 0`, exit 0, 442 and 451 pictures in 600
  retraces. That is the area below the camera housing, not the panel's
  3,456x2,234 the plan expected: the system keeps a fullscreen picture
  out from under the housing. A screenshot of it is 3,456x2,168 and shows
  the whole picture (read by eye). *Exclusive (Step 2):* started with
  `fullscreen=exclusive` at the desktop's own mode (`exclusive_width=1728`,
  `exclusive_height=1117`): `SDL: exclusive mode 1728x1117 @ 120Hz on
  display 0`, drawable 3,456x2,234 (the whole panel, the strip beside the
  housing included), exit 0, and `system_profiler` showed the display at
  3456 x 2234 afterwards. It entered, drew and left with the desktop as it
  was, so exclusive stays SDL's on macOS. An exclusive mode of another
  size, which changes the display's mode and may move the owner's other
  windows, was not run here; it is on Task 13's list.
  *The keys (Step 3).* A quit request reaches the game as `SDL_QUIT`,
  the event Command-Q sends: a hidden run sent `SIGTERM`, which SDL turns
  into that event, exited 0, logged `ge: video: render thread stop:
  joined` and `ge: midas.ini: saved window 640x480 at (100,100) display
  0`, and its `midas.ini` grew from 4 lines to 8. Option-Return is the
  game's own toggle (Alt+Enter on a Mac keyboard). Control-Command-F and
  the window's green button are answered by the system through the Window
  menu SDL makes ("Toggle Full Screen"); **a convention left half
  supported:** that route does not pass through the game, and SDL 2 does
  not mark the window fullscreen for it, so the picture follows but the
  Display Mode row may go on saying Windowed and the size saved at exit
  may be the fullscreen's. Telling would need an AppKit query, and the
  macOS plan keeps Objective-C out of the tree. No prompt or help line of
  the files read (`port_option_help.c`, `port_watchpages.c`,
  `port_input_prompt.c`, `front.c`, `video.c`, `input_pc.c`,
  `midas_ini_help.txt`) names Alt or the Windows key to the player.
  Changing mode during play, Option-Return, Command-Q by hand, Command-Tab,
  Mission Control and Command-H are on Task 13's list with what should
  happen.
  *The task check, at the branch's tip:* video tree `OK: 702 weak
  references, 0 strong`, gate 394 files, 0 failed, `OK: 33 narrowings in
  19 files, all allowed`; mission smoke 20 of 20; the comparison build 38
  of 38, agreeing with itself, and `sim` 38, `gfx` 38, `snd` 24 identical
  to the aarch64 runs; headless `OK: ran 600 frames`, `macos_harnesses: 48
  passed, 2 skipped by name, 0 failed`; the x86_64 gate 361 and 403 files,
  0 failed, both static checks `OK`; aarch64 `OK: ran 600 frames`.
  `compare_win32.py commits HEAD WORKTREE` in the checkout (the help
  line) and `commits macos/strict WORKTREE` in the branch's tree (the
  window code, against the branch as Task 6 left it): `identical in
  loaded code and data`, both.

- **Task 8, the render thread.** It stays on at the shipped 120 Hz tick;
  whether it stays for good was the owner's question after the session of
  Task 13, answered on 2026-12-05: it stays. *Step 1, as it was
  (visible, 60 s each: Dam, a 640x480 window,
  Retina, `GE_FRAMES=7200`, Xcode's `libMainThreadChecker.dylib`
  inserted):* 118 to 120 pictures a second once the stage had loaded,
  7,062 pictures, seven `ge: hitch:` lines (six frames of 25 to 28 ms at
  the title screen and the stage's first frame, 123.7 ms), and **two
  reports**: `Main Thread Checker: UI API called on a background thread:
  -[NSView bounds]` and `-[NSView convertRectToBacking:]`, both from
  `gfx_sdl_get_dimensions` in `gfx_start_frame`, the render thread's
  per-frame read of the drawable's size. The plan's measurement had none
  because Retina was off then: with HiDPI allowed SDL asks the view for
  its backing size. The sanitizer build (`build/mac/san-video`): the same
  two reports, no sanitizer report, 118 to 120 a second.
  *Step 2, on `macos/strict`, inside `#ifdef __APPLE__`
  (`port/fast3d/gfx_sdl2.cpp`):* the drawable's size and the window's
  position are read on the main thread (`mac_read_window_metrics`: at
  start-up, on every window event, and after each change the main thread
  makes itself: fullscreen, maximize, size, resolution) and kept in four
  atomics, which `gfx_sdl_get_dimensions` and the screenshot read on the
  render thread; and the display-change probe asks GL for its renderer
  only when this thread has a context current (with the render thread on
  it has none, and a GL call without one is an error on macOS). The same
  run again: **no report**, 118 to 120 a second, 7,066 pictures, seven
  hitch lines (the first frame 101.1 ms).
  *A test hook, on `main` (not in the plan):* `GE_WINDOW_EXERCISE=N`
  (`portMacWindowExercise`, `port/src/video.c`, called from the pump in
  `port/src/pcsched.c`, both inside `#if defined(__APPLE__)`): every N
  pumps the main thread changes the window as a player would, a larger
  size, the first size again, fullscreen, windowed again, while the
  render thread draws. It exists because the plan left resizing and
  fullscreen changes with the thread on to the owner's session, and a
  hang between the two threads is the failure this milestone's review
  names; unset it costs one `getenv`. *Ran (visible, 45 s, with the
  checker):* 14 changes, among them three trips into the system's
  fullscreen and back, exit 0, no report, no hang, 5,249 pictures; the
  rate returns to 118 to 120 after each change, and each fullscreen
  switch holds one picture for 574 to 598 ms, the system's own
  animation. Hidden, its screenshots follow the size (1,280x960, then
  1,600x1,200, then 1,280x960), so the atomics are refreshed. The
  sanitizer build, 60 s with the exercise and the checker: 14 changes, no
  report of either kind.
  *Step 3, the cost of going without (`GE_RENDERTHREAD=0`, the same 60
  s):* 120 pictures a second, 7,066 pictures, three hitch lines (the
  first frame 85.5 ms), `gl` 2.3 to 2.9 ms and `swap` 4.4 to 5.5 ms a
  frame against 2.7 to 3.2 and 5.1 to 5.6 with the thread, and the main
  thread idle 3 to 7% of the time against 96 to 98%. On this Mac at Dam
  both hold the display's 120 Hz; without the thread the main thread
  spends the frame waiting in the swap and has nothing in hand.
  A display change and the owner's hands are Task 13's.
  *The task check, at the branch's tip:* video tree `OK: 702 weak
  references, 0 strong`, gate 394 files, 0 failed, `OK: 33 narrowings in
  19 files, all allowed`; mission smoke 20 of 20; the comparison build 38
  of 38 and `sim` 38, `gfx` 38, `snd` 24 identical to the aarch64 runs;
  headless `OK: ran 600 frames`, `macos_harnesses: 48 passed, 2 skipped
  by name, 0 failed`; the x86_64 gate 0 failed, both static checks `OK`;
  aarch64 `OK: ran 600 frames`; `compare_win32.py`, `commits HEAD
  WORKTREE` in the checkout and `commits macos/strict WORKTREE` in the
  branch's tree: `identical in loaded code and data`, both.

- **Task 9, pacing and cost** (the owner's decision 5: macOS has no
  earlier build, so these figures are its first baseline). *On `main`,
  tools only; no strict-tier file.* `bench.py run --hidden` hides the
  window on a Mac too (`bench_plan.hidden_env`: `GE_WINDOW_HIDDEN=1` and
  `SDL_MAC_BACKGROUND_APP=1` for `darwin`, nothing elsewhere; it did
  nothing off Windows before), and `audit_buffers.py --mission-smoke
  --video --visible` leaves those two variables
  (`lp64_play_run.HIDDEN_VARIABLES`) out of a mission's environment, for
  the one pass a person can watch; `--visible` without `--video` is
  refused. `test_bench.py` and `test_audit_buffers.py` have the cases,
  each failing first.
  *Pacing in a shown window* (640x480, Dam, 60 s each, vsync on). At the
  shipped 120 Hz tick (render thread on, vsync lock on): 117 to 121
  pictures a second with Retina and 120 without, and ten `ge: hitch:`
  lines either way: eight or nine in the first seconds at the title
  screen (frames of 25 to 38 ms, and one load frame of 108 ms) and the
  stage's first frame (207 ms with Retina, 150 without); none after it.
  At `GE_TICKHZ=60` on the 120 Hz panel (render thread off, vsync lock
  off, as the code has it at a 60 Hz tick): 60 pictures a second, but 86
  hitch lines in 60 s without Retina, 58 of them Dam frames of 25 or 26
  ms, three retraces where two were due; 16 with Retina, whose longer
  frames happened to sit elsewhere in the beat; and **2 with `vsync=0`**
  (the first frame and one of 31 ms). *The cause* is in the shared pacing
  code, not in anything macOS's: at a 60 Hz tick the pump sleeps on its
  own 60 Hz grid (`port/src/pcsched.c`) while the swap waits for the next
  retrace of a 120 Hz display, the two clocks run free, and whenever a
  frame's swap lands just past a retrace it waits a whole one more. The
  vsync lock that ties them together is off at a 60 Hz tick and whenever
  the display is more than 1.35 times the tick, by design
  (`portVsyncLock`). So it is recorded, not fixed here: any 120 Hz
  display at `tickhz=60` should show it on any build. A player does not
  have it by default; `tickhz=120`, the default, or `vsync=0` avoids it.
  The tools' runs set 60 and are hidden, where it does not matter.
  *The smoke benchmark* (`bench.py run --smoke --resolution 1280x720`,
  three repeats, one session each; `base` is the build as it runs,
  `retina` the same with `GE_HIDPI=1` (2,560x1,440), `nothread` with
  `GE_RENDERTHREAD=0`; the game's logs confirm each). **Shown**, default
  preset, pictures a second (1% low; render ms a frame): `cradle-fight`
  379 (107; 1.88), `dam-walk` 583 (138; 1.09), `temple-4p` 394 (129;
  1.78). Retina: 329, 494, 298 (-13%, -15%, -24%; render 2.19, 1.32,
  2.36). Without the render thread: 411, 646, 413 (+8%, +11%, +5%), 1%
  lows 109, 188, 141. Matched preset: 754, 1,129, 853; Retina 716, 1,109,
  761; without the thread 794, 1,206, 901 with 1% lows 38 to 81% higher.
  Run-to-run range 1 to 3% (one cell 13%). So in an unpaced run the
  render thread costs 5 to 11% of the average and more of the lows on
  this Mac, the hand-off between two threads with nothing to wait for;
  paced at 120 Hz both hold the display's rate (Task 8). **Hidden**,
  default preset: `base` 453, 667, 434, Retina 387, 593, 355, without the
  thread 347, 447, 298; range 1 to 11% (one cell 19%). A hidden window on
  a Mac is 10 to 20% faster than a shown one with the render thread on,
  the reverse of Windows, and noisier; without the thread it is 23 to 33%
  slower than hidden `base`, so the thread's cost is read from the shown
  runs only. No figure needed `sample` to explain.
  *The late-load audit* (`late_load_audit.py --exe
  build/mac/video/IronSights --no-pack --env GE_WINDOW_HIDDEN=1 --env
  SDL_MAC_BACKGROUND_APP=1 --keep`, hidden, the 20 missions and 6 arenas
  in 1 min 37 s): no shader compiled during play in any stage; 24 stages
  with no frame over the 4 ms budget, and one frame each in Dam (51
  texture uploads in the frame the tour enters a room, 4.0 ms of an 8.8 ms
  frame) and Jungle (64 uploads, 4.9 ms of 8.3). An upload costs about 94
  microseconds on this Mac. Those are the game's own first-sight uploads
  of original textures, which no build prefetches, and the tour puts Bond
  in each room at once, harsher than play; they are recorded as the
  feature's cost on macOS, not changed. Compared with the same audit of
  the aarch64 Linux build at the same commit (in its container with
  `--video-driver offscreen`; about 75 minutes under software GL):
  `--compare` reports every stage, because the two tours, which are not
  paced, reload rooms a different number of times; by stage, kind and
  name, macOS logged one event Linux did not (a texture in Bunker 2) and
  Linux ten that macOS did not, out of 18,049 on macOS (10,124 rooms,
  6,791 uploads, 1,008 textures, 126 models). No kind of late load is
  macOS's own.
  **A late load that was macOS's own, fixed:** every macOS boot logged
  `ge: late load: uploads 4.3 ms during play (stage 90, tick 5): fmt 0 siz
  2 32x32` (10 of 10 hidden boots, 3.8 to 17.2 ms): Apple's driver spends
  that on the first texture upload of a run that makes a mipmap chain, and
  it was the title screen's first frame. *On `macos/strict`:*
  `port/fast3d/gfx_opengl.cpp` does the same calls on a scratch texture at
  the end of `gfx_opengl_init`, inside `#ifdef __APPLE__`, with a
  `glFinish`, so the cost is paid while the game starts: 0 of 10 boots
  log it afterwards.
  *One visible pass of the missions* (`audit_buffers.py --mission-smoke
  --video --visible --jobs 1`, 640x480 windows): 20 of 20 `PASS` in 10
  min 6 s, 1,789 to 1,792 pictures a mission against the hidden pass's
  1,787 to 1,792 (the furthest apart, Runway, 1,791 against 1,787).
  *The task check, at the branch's tip:* video tree `OK: 702 weak
  references, 0 strong`, gate 394 files, 0 failed, `OK: 33 narrowings in
  19 files, all allowed`; mission smoke 20 of 20; the comparison build 38
  of 38 and `sim` 38, `gfx` 38, `snd` 24 identical to the aarch64 runs;
  headless `OK: ran 600 frames`, `macos_harnesses: 48 passed, 2 skipped
  by name, 0 failed`; the x86_64 gate 0 failed, both static checks `OK`;
  aarch64 `OK: ran 600 frames`; `compare_win32.py commits macos/strict
  WORKTREE` in the branch's tree: `identical in loaded code and data`.
  The five changed or dependent Python tests pass on macOS and in the
  aarch64 container. The guide ([macos.md](../scripts/port/macos.md), "The
  game in a window") has the commands.

- **Task 10, the sanitizers, with a window.** *No source changed.*
  `build/mac/san-video` (`-DGE_SANITIZE=ON -DGE_VIDEO=ON`, at the branch's
  tip) ran, every window hidden: `audit_buffers.py --mission-smoke --video
  --frames 1800 --jobs 4`, 20 of 20 `PASS` in 2 min 32 s; and `lp64_play.py
  run --video --frames-scale 3 --set
  demos,stages,stops,menus,tours,attract`, `OK: 117 of 117 cases` in 44
  min 3 s. No log of either holds an AddressSanitizer or
  undefined-behaviour report, under the checks MAC-001's decision 2
  names, so no site was added to the comment beside `GE_SANITIZE` and
  `CMakeLists.txt` is unchanged. Task 8 ran the same build for 60 s in a
  shown window with the window exercise and Xcode's Main Thread Checker,
  also with no report.

- **Task 11, sound and input, as far as a session can check.** *No
  source changed.* *The real sound device (audible, 30 s, hidden):* Dam
  with `SDL_AUDIODRIVER` unset and `GE_AUDIO_CAPTURE` set logged `ge:
  audio: opened the default device on driver 'coreaudio': 22050 Hz, 2 ch,
  format 0x8010, 256-sample buffer` and `output device 1 of 1: 'MacBook
  Pro Speakers'`, no `audio frame skipped` line, and its recording is
  30.02 s at 22,050 Hz stereo, peaking at 15,200 with 92.6% of samples
  non-zero: `lp64_play.py sound`'s limits (10 s, peak 1,000) with room.
  *What the game calls the Mac's controls.* The bind screen takes a key's
  name from `SDL_GetScancodeName` (`port/src/video.c`); a probe on this
  Mac printed `Left Option`, `Right Option`, `Left Command` and `Right
  Command` for the keys other hosts call Alt and GUI, and `Left Ctrl`,
  `Left Shift`, `Return`, `Backspace` and `Delete` as elsewhere. The
  default binds name only keys spelled the same on a Mac (`Left Shift`,
  `Left Ctrl`). The aim action's default, `Mouse Right`, is the right
  button; a trackpad's two-finger click sends it. No prompt or help line
  names Alt or the Windows key (Task 7). `tools/gamecontrollerdb.txt` has
  317 `platform:Mac OS X` lines against 866 for Windows and 734 for
  Linux; a pad without one falls to SDL's own mappings.
  **A finding for MAC-003, not changed here:** on macOS
  `SDL_GetScancodeFromName("Left Alt")` is 0, so a bind spelled `Left Alt`
  or `Left GUI` in a `midas.ini` written on Windows or Linux is not read
  on a Mac, and one written there as `Left Option` is not read elsewhere.
  MAC-003 owns a `midas.ini` copied between platforms.
  *A pad:* none was connected (the log said `ge: input: player 1 =
  keyboard and mouse`); the owner's gamepad is on Task 13's list.

- **Task 12, CI, the harness list and the guide.** *On `main`:*
  [the macOS guide](../scripts/port/macos.md) says what exists on `main` (the
  headless game) and on `macos/strict` (the game in a window), and its
  closing list names what MAC-003 still lacks as the code has it today;
  its section "The game in a window" (added with Task 9) has the video
  tree, `SDL2_MACOS_ROOT`, the working tree and what is committed where,
  hidden and visible runs, the play sets and the comparison with
  `--video`, Retina and `GE_WINDOW`, fullscreen, the render thread and
  its check, and cost. `AGENTS.md` ("Repo-Local Guidance") gained the
  macOS window's paragraph: the video tree's lines of the check,
  `GE_WINDOW_HIDDEN`, the rule that an automated run on a Mac is hidden
  and a shown one is announced, `GE_WINDOW` and Retina, and where
  strict-tier macOS work is committed. `scripts/port/macos_harnesses.sh`'s
  list is unchanged: Task 1's case 0b skips nothing, and `test_hidpi`
  (Task 6) runs whole on a Mac.
  *On `macos/strict`:* the workflow's `macos-arm64-tests` job
  (`.github/workflows/windows-release.yml`) also configures and builds
  `build/mac/video` with `-DSDL2_MACOS_ROOT="$(brew --prefix)"` and runs
  the gate and the narrowing check over both trees. It runs nothing: the
  runner has no ROM and no display. The workflow file is not strict tier;
  the change is on the branch because on `main` alone that build fails in
  one file (Task 1), and it lands with the branch.

- **The whole-branch review, and its one fix** (2026-11-28; a fresh
  reviewer read the milestone's 21 commits and ran nothing). It found no
  leak into another build: with the Apple branches stripped, every shared
  C and C++ file differs from before only in the two changes the plan
  names (the `hd_textures.cpp` cast and the screenshot's rows) and their
  include. **A deadlock, found by reading and then reproduced:** after a
  window moves or changes size, SDL's Cocoa swap hands the GL context's
  update to the main thread's queue and waits for it; the swap is on the
  render thread, and the main thread sometimes waits for that thread
  without servicing its queue (the join at exit and on a live tick
  change). `GE_WINDOW_EXERCISE_QUIT=K` (on `main`, `port/src/video.c`,
  inside `#if defined(__APPLE__)`; it also stops a negative
  `GE_WINDOW_EXERCISE` from reading the environment every pump) quits as
  soon as the Kth change is asked for: 60 hidden runs of a resize and a
  quit **hung 10 times** (`ge: video: render thread stop: waiting (state
  pending=0 executing=1 completed=0)`, killed at 12 s). *On
  `macos/strict`:* `port/fast3d/gfx_sdl2.cpp` sets
  `SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH` to 1 before `SDL_Init`, inside
  `#if defined(__APPLE__)`, so the swap does not wait and the update
  still runs on the main thread a moment later: the same 60 runs, **0
  hung**. The visible exercise run under Xcode's checker again: exit 0,
  no report, 14 changes, and a screenshot between each pair of changes
  fills its buffer at the new size (1,600x1,200, 1,280x960, 3,456x2,168),
  but for one taken in the frame a resize landed.
  *Recorded, not changed:* the window's green button and
  Control-Command-F (Task 7): besides the Display Mode row, an
  Option-Return pressed while in that system-made fullscreen takes the
  fullscreen's size for the windowed one, so leaving gives a
  display-sized window; it is on the owner's list. On macOS the GL
  loader only counts the functions the context lacks, so one the
  renderer did call would not be named; the mission smoke does not apply
  the play judge's render-fault rule; no test ties the tracer's tree
  build to the stable sort (the `--profile all` comparison would catch a
  revert); `input_pc.c` asks SDL for the drawable's size each poll where
  the window code keeps a copy; a failed `SDL_SetWindowFullscreen` leaves
  the game believing it is fullscreen. On a Windows host
  `lp64_equiv_pictures.py`'s gallery mode now takes the `windows` driver
  from the play runs' set, a shown window, where it named `offscreen`,
  which has no GL there (Task 3 said only that the sets are unchanged).
  The guide's "macOS code is in one file" now names the two files
  MAC-002 added.
  **CI when this was written:** `main` has been red since another
  session's commit b9137b0 ("Keep HDR Output's launch verdict off the
  screen", `port/src/port_graphics.c`), whose change
  `scripts/port/test_graphics.c:126-130` still contradicts (`ASSERTION
  FAULT - noclipPopups == 1`, run by `test_ads.sh`): the `tests
  (harnesses)` leg and `macos_harnesses.sh` in `macos-arm64-tests` fail
  on it, on `main` and on the branch alike. It is not this milestone's
  and was left to its owner. The workflow was run once on the branch
  (`workflow_dispatch`, run 46203224208, at bfca8b3): on GitHub's
  `macos-26` runner the job's new steps passed (the video tree built,
  `OK: 702 weak references, 0 strong`; gate 363 and 395 files, 0 failed;
  `OK: 33 narrowings in 19 files, all allowed`) and the job then failed
  only on that harness.

- **Task 13, the whole check at the tip, and the hand-over.** *Step 1,
  at the branch's tip aa572a5, which held `main` at c3c39fb* (2 h 51 min,
  every macOS window hidden). The task check: the video tree `OK: 702
  weak references, 0 strong`, gate 398 files, 0 failed, `OK: 33 narrowings
  in 19 files, all allowed`; the mission smoke 20 of 20; the headless
  tree, `OK: ran 600 frames`; `macos_harnesses: 47 passed, 2 skipped by
  name, 1 failed`, the one being `test_ads` on another session's commit
  (the review's paragraph above; its owner fixed it on `main` later that
  day). The comparison, against aarch64 runs made at c3c39fb in a
  detached working tree of `main`: both builds `38 of 38` and agreeing
  with themselves under both profiles; `sim` 38, `gfx` 38 and `snd` 24
  streams identical under the default profile and under `--profile all`;
  `OK: sim, gfx and snd differ between seeds`. Task 3's play sets: `OK:
  119 of 119 cases`, `OK: 318 pool and stage pairs within budget`, the
  recordings 27.82 s peaking 16,103 and 27.77 s peaking 22,400. Task 10's
  sanitizer runs: 20 of 20 and `OK: 117 of 117 cases` at three times the
  frames (44 min 3 s), no report in any log. The quit-after-resize check:
  0 hung of 40, and 0 of 20 on the sanitizer build. *Verification 9, in
  the containers, at c3c39fb:* the x86_64 gate 365 and 407 files, 0
  failed, `OK: 0 narrowings`, `OK: 3 unprototyped calls in 3 files, all
  allowed`; aarch64 `OK: ran 600 frames`; the aarch64 video play sets
  (`--video --jobs 4 --timeout-scale 4`) `OK: 117 of 117 cases` in 43 min
  19 s; the x86_64 headless play sets (`--jobs 6 --timeout-scale 2`)
  `OK: 117 of 117 cases` in 16 min 59 s; the headless comparison builds
  `38 of 38` each and `compare --streams sim` for `x64:a64`: `38 streams,
  38 identical`. The Linux video play sets were run on aarch64 only and
  the x86_64 ones headless, as FORK-089's checkpoints ran them: an x86_64
  video run is translated and drawn in software at once.
  `compare_win32.py commits c3c39fb macos/strict` differs, as decision 4
  expects, and by symbol in one place: `gfx_sdl_maybe_screenshot` is
  inlined into `gfx_sdl_swap_buffers_begin` (4,112 to 5,344 bytes); no
  other function's size changes.
  *Then `main` moved,* and the branch was merged with it once more
  (cd389c5, holding 89249d8). A shorter check there: the video tree
  builds, `OK: 702 weak references, 0 strong`, gate 404 files, 0 failed;
  20 of 20 missions; the comparison against a fresh aarch64 run at
  89249d8, default profile, `sim` 38, `gfx` 38, `snd` 24 identical;
  `OK: ran 600 frames`; `macos_harnesses: 48 passed, 2 skipped by name, 1
  failed`, the one now `test_lp64_typed_reads`, which does not link since
  another session's c42f024 (`portHudReserveCount` undefined) and fails on
  `main` the same way.
  *CI on `main`:* green for each of this milestone's commits from
  ca3151b to 59489da (Tasks 1 to 9: every one that changed code or tools
  but the last). Red from a4cba3e (another session's) on: this
  milestone's later commits (the records of Tasks 10 to 12, and c3c39fb,
  the exercise hook's quit option) failed only in `tests (harnesses)` and
  `macos-arm64-tests`, on `test_ads`; `main`'s newest commits fail on
  other sessions' later work as well (an LTO mismatch in
  `port_number_locale.c`, a stale gallery for strict inputs,
  `test_lp64_typed_reads`). No failing step is in a file this milestone
  changed. `main` is not green, and that is left to those changes'
  owners.
  *Steps 2 and 3, the owner's:* the session's list (a mission with the
  gamepad and one with mouse-look, window and fullscreen changes with the
  render thread on, two displays, other apps, headphones, sleep, an
  unplugged display, Command-Q) and the render thread's question, with
  its figures and the recommendation to keep it, are in
  [the plan](../scripts/port/macos_mac_002.md), Task 13. Neither had
  happened at the hand-over; the session came on 2026-12-05 (the next
  paragraph), and the owner answered the question the same day: "Keep it
  on". The render thread stays on for macOS, recorded in the macOS
  plan's decisions; no code changed, since it was already on at the
  shipped 120 Hz tick, and `GE_RENDERTHREAD=0` still turns it off for a
  run.
  *Step 4:* the plan's Task 13 has the laptop's list and the table of
  every strict-tier file the branch changes with who compiles each
  change; [the macOS plan](../scripts/port/macos_plan.md)'s MAC-002 row says
  "Ready for the laptop". The run output under `build/mac/` and the
  scratch working trees were deleted; the branch's build trees are kept
  for the owner's session.
  *The laptop's session (2026-12-05), the hand-over's list,* at the
  branch's tip 63664e2, which held `main` as it then was (e02893d). It
  ran on the owner's Windows laptop (Intel Core i7-10870H,
  NVIDIA GeForce RTX 3070 Laptop GPU) in a linked worktree, the 32-bit
  Windows program built into the worktree's own `build_win` by
  `worktree_build.py`.
  *The gallery:* `hand_gallery.py generate --executable
  build_win/IronSights.exe` regenerated the 38 icons and captured the 108
  cases in two independent passes, all verified, and printed `Changed
  image cells: 0`. Only the manifest's two fingerprints and the page's
  copy of them changed, so there was no image to review, and `verify`
  passes. `main`'s own gallery was pending at e02893d for deferred inputs
  (commits made from the Mac since the laptop's regeneration at 8402d50),
  and this run clears that too. The gallery's captures and icons are
  written through the screenshot path decision 4 changed (`ge_shot_force`
  and `ge_weapon_icon_capture` in `gfx_sdl_maybe_screenshot`), so the
  unchanged pixels are also that change's check on Windows at the
  gallery's sizes.
  *The smoke benchmark for the screenshot's rows* (`stock.py --ref
  origin/main --name before`, then `bench.py run --smoke`: a shown
  1,920x1,080 window, three repeats, medians; "before" is `main` at
  e02893d, "after" the branch at 63664e2, both trees with the same CMake
  options; processor use across the machine 25% median, 30% highest):

  | Preset | Scenario | Average fps, before | after | Render ms, before | after | Draws, both |
  |---|---|---:|---:|---:|---:|---:|
  | default | cradle-fight | 560 | 560 (+0%) | 1.05 | 1.06 (+1%) | 245 |
  | default | dam-walk | 890 | 895 (+1%) | 0.55 | 0.55 (-0%) | 122 |
  | default | temple-4p | 659 | 657 (-0%) | 0.91 | 0.90 (-1%) | 187 |
  | matched | cradle-fight | 880 | 887 (+1%) | 0.90 | 0.91 (+1%) | 245 |
  | matched | dam-walk | 1298 | 1344 (+4%) | 0.51 | 0.49 (-4%) | 122 |
  | matched | temple-4p | 956 | 973 (+2%) | 0.92 | 0.92 (-0%) | 187 |

  No frame rate, frame time, Render ms or Game ms moved by more than its
  runs' own range (1 to 11% of the average frame rate). The one figure
  outside its range is Cradle's load under the default preset, 110 to
  104 ms, which is one frame's length a run and code the change does not
  touch.
  *The profile* (Cradle, default preset, one run of each with
  `GE_PROFILE`, 1,000 samples a second, read with `bench_profile.py`):
  493 and 484 pictures a second, 2% apart and inside the smoke runs' 3%
  range for that scenario; the render thread 1.98 and 2.05 ms of
  processor a frame, the difference in the system's and the driver's
  modules (`[ntdll.dll]` itself 0.884 and 0.946 ms);
  `gfx_sdl_swap_buffers_begin`, which now holds the screenshot's early
  return, 0.000 and 0.001 ms a frame inclusive, and
  `gfx_sdl_maybe_screenshot` drew no sample before. The change has no
  cost to fix or to state.
  *The browser build,* which compiles the same change (`web_build.py
  video` and the site at each commit, each served on its own port;
  `bench_web.py plan` and `bench-audit.mjs` in headless Chrome with
  ANGLE's Direct3D 11, a 1,280x960 canvas; the same three scenarios
  under both presets, one run a pass, the passes played after, before,
  before, after because the first session played reads high). Render ms a
  frame, each build's two passes:

  | Preset | Scenario | Before | After | Draws, both |
  |---|---|---:|---:|---:|
  | default | cradle-fight | 2.62, 2.68 | 2.70, 2.61 | 208 |
  | default | dam-walk | 1.48, 1.54 | 1.51, 1.55 | 94 |
  | default | temple-4p | 2.76, 2.77 | 2.84, 2.77 | 165 |
  | matched | cradle-fight | 2.04, 2.04 | 2.05, 2.02 | 208 |
  | matched | dam-walk | 1.19, 1.20 | 1.20, 1.20 | 94 |
  | matched | temple-4p | 2.11, 2.09 | 2.17, 2.10 | 165 |

  The first session played, "after", read up to 3% above the "before"
  pass that followed it; the second passes, played back to back, agree
  within 1% in five rows, and in the sixth (Cradle, default) "after" is
  3% lower. Game ms agrees within 0.03 ms in every row. No difference
  beyond the passes' own spread.
  *The 64-bit checks at the tip,* in the `goldeneye` container (x86_64,
  GCC 13): `lp64_diagnostics.py gate` over `build/lp64/gate`,
  `gate-video` and `gate-mingw`, 391, 434 and 432 files compiled, 0
  failed; `narrowing --check`, `OK: 0 narrowings in 0 files, all
  allowed`; `unprototyped --check`, `OK: 3 unprototyped calls in 3 files,
  all allowed`; `lp64_pointer_types.py check`, `OK: 121 pointer-only
  types`. On the host: `lp64_casts.py check`, `OK: 24 truncating casts in
  11 files, all allowed`; `lp64_overlays.py check --no-defects`, `OK:
  1661 sites, all reviewed`.
  The late-load audit was not run: no build but macOS gains an asset, a
  texture, a shader, a file read or a GL object from the branch. Run
  folders, the "before" tree and the gallery's capture folder were
  deleted afterwards. *Then* the gallery and this record were committed
  on the branch. `main` had moved meanwhile by one documentation commit
  from the Mac (0ca019e, MAC-003's plan, no rendering input), which was
  merged into the branch; `main` was then fast-forwarded to the branch
  and pushed. What is
  left of MAC-002 is the Mac's: rebuild `main`'s video tree, rerun the
  task check there, and mark the row Done.

- **After the owner's session (2026-12-05): the system pointer.** The
  owner played `build/mac/video/IronSights` from the branch's working
  tree and reported: "Session done; the game works very well; the only
  minor issue I'd fix is that right now I can see the macOS arrow cursor
  on the screen in addition to the red reticle during the main menu
  screens, and during gameplay". That is verification 13's result; the
  session wrote no log, so the pool peaks of Step 2 were not read from
  it, and no line of the list was reported one by one.
  *The cause.* The game already hid the arrow as on every platform:
  `portInputMouseUpdate` (`port/src/input_pc.c`) sets
  `SDL_ShowCursor(SDL_DISABLE)` each poll on the main thread. SDL 2.32.10
  hides it on macOS by giving the window a cursor rectangle with an
  invisible image, and macOS 27.2.1 draws its arrow all the same once the
  mouse really moves. Measured from a second process (the image of
  `NSCursor.currentSystemCursor` and `CGCursorIsVisible`, checked against
  screenshots taken with the pointer in them), a plain SDL window that
  only calls `SDL_ShowCursor(SDL_DISABLE)` shows the arrow at every place
  inside it, in a window and in the system's fullscreen, never captured,
  after a capture and a release, and after SDL's show and hide again.
  Moved by `CGWarpMouseCursorPosition` instead of a mouse event the
  pointer stays hidden, which is why the hidden and scripted runs of
  Tasks 6 to 9 never showed it. In the game the arrow came back the
  moment the mouse moved during Dam's opening camera. Captured, SDL adds
  the window server's own hide (`[NSCursor hide]`), which holds; `[NSCursor
  hide]` and `CGDisplayHideCursor` are the only two calls that hid the
  pointer in every case tried, and their count adds up across the two.
  *The fix,* all in files outside the strict tier and compiled only on
  macOS. `port/src/port_macos.c` (in a video build) gains
  `portMacPointerShouldHide`, the rule (the mouse feature is on, the
  game's window takes the keys, and the pointer is captured, or the game
  fills the screen the pointer is on, or the pointer is over the window),
  `portMacWindowIsFullScreen` and `portMacPointerOverWindow`, which ask
  AppKit through `objc_msgSend` for the window's fullscreen style and
  whether the game's window is the topmost one under the pointer, and
  `portMacPointerSetHidden`, which calls `CGDisplayHideCursor` or
  `CGDisplayShowCursor` once a change and keeps the state when the
  window server refuses. `input_pc.c` calls them at both ends of
  `portInputMouseUpdate` inside `#if defined(__APPLE__)`
  (`inputMacPointerUpdate`). *In a window* it takes SDL's mouse focus
  for "within the window's picture" (clear on the title bar) and asks
  the window server as well, because SDL's flag stays set when the
  pointer goes straight from the window onto something lying over it:
  measured with a window reaching under the Dock, SDL said 1 on the Dock
  and the window server 0. That question is a round trip, 28 us a call
  over 20,000 calls, so it is asked only in a window, in the menus, when
  it decides, and never while the mouse is captured. *In fullscreen* the
  pointer is hidden all over the screen the game fills (owner decision,
  2026-12-05). The first form of the fix showed it off the picture
  there too, and the owner saw the arrow again "briefly" when moving the
  mouse during a mission's opening camera: above the picture is the
  33-point strip beside the camera housing, which is the menu bar's
  window (the window server's, layer 24) and not the game's, and a free
  pointer nobody can see is soon pinned against the top edge. Sampled
  every 4 ms, the pointer was never drawn while shaken in the middle of
  the picture and was drawn only in that strip. So the menu bar still
  comes down up there, with no pointer to see; Option-Return leaves
  fullscreen and Command-Tab gives the pointer back. Fullscreen is SDL's
  flag (its borderless and exclusive modes) or AppKit's style, since
  SDL's flag stays clear when the green button or Control-Command-F did
  it (measured). On a Mac with more than one display the pointer shows
  again on a display the game is not on; that is asked as "within another
  display's bounds", because at a screen's last row the system's position
  rounds to one past the bounds (a pointer held at the left edge was
  drawn in 126 of 204 samples while the test was "within ours"). A system dialog (About, a save import, a
  fatal error) runs on the main thread and stops the polls, so an SDL
  event watch shows the pointer when the window loses the keys: without
  it an SDL message box opened with the pointer hidden, with it the
  pointer was drawn while the box was up. `CMakeLists.txt` links
  CoreGraphics and libobjc for the macOS video build. SDL's own state is
  left as it was, so nothing changes on another platform. No setting.
  *What ran,* at `macos/strict` merged with `main` 91c84cd plus this
  change. `test_macos_host.sh`, first failing on the missing functions
  and then on the rule's new argument, passes with eight new cases (the
  rule's five, no window twice, and the count touched once a change).
  With real mouse events posted by a second process, and
  `CGCursorIsVisible` sampled every 4 ms while the pointer glides to
  each place and stays there: in the system's fullscreen at the title
  screen, never drawn at the centre, in the strip, pinned at the top
  edge, at the left, right and bottom edges or a few points past any of
  them; in Dam, never drawn through the opening camera (where it was
  drawn before), in the strip during it, on capture and in play; in a
  640x480 window, never drawn while inside and drawn the whole time on
  the title bar, beside the window and on the Dock; drawn after the game
  quits in each run. Under Xcode's Main Thread Checker with
  `GE_WINDOW_EXERCISE=600` and the mouse moving: no report, and the
  pointer hidden through each change of the window. Two displays were
  not tried: this Mac had only its own. The owner then tried the cut
  scene again on this build: "the cursor stays hidden now; looks good". A game started from a background shell in a
  window does not come to the front on macOS 27 (the fullscreen one
  does), so the window run was brought forward by its process id; that
  is how macOS treats a program started that way, and is not changed
  here.
  The rest, hidden, run for each of the fix's two forms with the same
  figures: the video tree builds with `OK: 702 weak references,
  0 strong`, gate 425 files, 0 failed, `OK: 33 narrowings in 19 files,
  all allowed`; 20 of 20 missions; the headless tree `OK: 705 weak
  references, 0 strong` and `OK: ran 600 frames`; `macos_harnesses: 52
  passed, 2 skipped by name, 0 failed`. For the shared files
  (`input_pc.c`, `CMakeLists.txt`): the x86_64 Linux gate 391 and 434
  files, 0 failed, with its narrowing and unprototyped checks;
  `lp64_casts.py check` and `lp64_overlays.py check --no-defects` as
  before; `compare_win32.py commits HEAD WORKTREE` at `main` 91c84cd and
  again at 6c2343c `identical in loaded code and data; .buildid
  differs`. CI on `main` was green in every job for the first form
  (6c2343c) and for the second (494bc88), `macos-arm64-tests` among
  them; for the second, `tests (gate)` and `tests (harnesses)` first
  timed out fetching Ubuntu's package index before any test ran, and
  passed when rerun. The play sets
  and the comparison against Linux were not rerun: the change is reached
  only with a focused, shown window, which no tool run has.

**The Mac's check on `main` (2026-12-05, MAC-002's last step).** The
owner said the laptop had finished and asked for this check. `origin/main`
and `origin/macos/strict` were both at 14ca8a2, a merge whose first parent
is the laptop's gallery commit b7b9169; against the branch's tip that the
Mac had checked, 63664e2, it changes only documentation, this entry and
`review/hand-gallery`'s manifest and page (`git diff --name-only 63664e2
14ca8a2`), no source file. The main checkout and the branch's working
tree were fast-forwarded to it. Then, in the main checkout, which had no
macOS tree, with every run hidden: `build/mac/video` built from nothing
with `OK: 702 weak references, 0 strong`, gate 425 files, 0 failed, and
`OK: 33 narrowings in 19 files, all allowed`; the 20 missions `PASS`;
`build/mac/headless` built with `OK: 705 weak references, 0 strong` and
`OK: ran 600 frames`; `macos_harnesses: 52 passed, 2 skipped by name, 0
failed`. The link prints one linker warning (`reducing alignment of
section __DATA,__common`), not looked into here. It took under four
minutes. Not rerun: the comparison against aarch64 Linux, the Linux
gates and `compare_win32.py`, because no source file differs from the
tip they last ran at; CI's three workflows passed at 14ca8a2. So `main`
alone now builds and plays the macOS game in a window, and the macOS
plan's MAC-002 row says Done.

**MAC-003's plan (2026-12-05, documentation only).**
[`scripts/port/macos_mac_003.md`](../scripts/port/macos_mac_003.md) plans
the platform features in 11 tasks: the player's folder and its first-run
defaults, the no-ROM message, downloads, the weapon icon worker, the file
pickers, the four defects the 64-bit plan's review recorded, the About
dialog's platform line, and two things MAC-002 handed on. The owner asked
for the draft on 2026-12-05 ("Yes, draft it", in the MAC-002 session)
and accepted it the same day (the last paragraph here). It was measured
with copies of the video build MAC-002
left at `macos/strict` 63664e2 (which holds `main` e02893d), in a scratch
folder outside the repository, since deleted; no source, tool or workflow
file changed, and nothing it describes is built. The runs were hidden
except three that were not announced to the owner first, as the rules
ask: the no-ROM box shown for about 3 seconds, and two worker runs that
each put a second icon in the Dock for about 3 seconds. What the
measurements found, each with its file reference in the plan:

- A data root whose path has a space and non-ASCII letters runs: the
  root line, the default `midas.ini`, saves, 183 controller mappings and
  the 89 programs of the shader list.
- A root that does not exist is not made. The game then plays with
  `saves are memory-only` in its log and no `midas.ini`, and shows the
  player nothing. On Linux the AppImage's launcher makes the folder; an
  app bundle has no launcher, so the game must.
- A root made but empty plays without controller mappings and compiles
  18 programs during Dam's first frame (20.6 ms of a 99.1 ms frame): the
  late loads the packaged shader list prevents.
- With no ROM, SDL's message box (an `NSAlert`, 410x550) is on screen
  before any window, and the game waits in it; with `GE_NOMSGBOX=1` it
  exits 3. The text offers dragging a ROM onto the game, which nothing
  on macOS does.
- The system's `libcurl.4.dylib` (8.7.1), opened with `dlopen`, answers
  the entry points and option numbers `enhanced_fonts_http.cpp` uses: an
  HTTPS page came back with status 200. The game's own loader names
  `libcurl.so.4` and its guards say `__linux__`, so today macOS has no
  transport. The updater takes the same transport and stays off in a
  local build and without a macOS flavor (read, not run).
- The weapon icon worker, started by hand as `weapon_worker.cpp` starts
  it and from a folder with a space, exits 0 in 3 seconds with 38 of 38
  icons and a 12,779,712-byte cache that a normal run then reuses. While
  it runs it is a foreground app with a Dock icon. The code that starts
  it is compiled for Windows and Linux only and uses `/proc/self/exe`
  and `prctl`.
- `sysdir` (libSystem) names `~/Library/Application Support` without
  Objective-C. SDL's preference folder, where the icon cache lives,
  already has a space in its path.
- Export and Import find no zenity or kdialog on macOS and say so (read,
  not run). `test_posix_dialog.sh` and `test_save_transfer.sh` pass on
  macOS and cover none of the four recorded defects.

The plan puts four recommendations to the owner: build MAC-003 now on
`macos/strict`, on top of MAC-002's unlanded half and after a recorded
mark, so that one laptop session can land both milestones (the laptop
landed MAC-002's half later that day, and the plan's decision 1 has a
note saying so); make the file
pickers the system's own panels, called from C through `objc_msgSend`
as the pointer fix calls AppKit, in place of the macOS plan's drafting
call for `osascript`; name the platform and processor in the About
dialog of every build; and, of the four things MAC-002's row hands on,
take the two that are macOS-only (another platform's key names; the
green button's fullscreen) and leave the two that change shipped builds.
The macOS plan's milestone, status row and question point at it.

The owner accepted all four on 2026-12-05 ("I accept all four"), and the
plan, the macOS plan's decisions and its status row say so. The first was
overtaken the same day, before any task started: the laptop landed
MAC-002's half at 14ca8a2, so `macos/strict` starts level with `main`,
MAC-003's strict-tier work is what the branch gains after that commit,
and it gets a laptop session of its own. The second corrects the macOS
plan's drafting call for `osascript`; the third answers the question the
64-bit plan left about the About dialog; the fourth leaves two findings
that change shipped builds open with the owner.

**MAC-003 as built.** One paragraph a task, made and checked in the
`macos/strict` worktree as MAC-002's were; a task's files outside the
strict tier are committed on `main`, its strict-tier files on the branch.
What ran is on the owner's Mac (macOS 27.2.1, Apple M4 Max, Apple clang
21.0.0, Homebrew SDL2 2.32.10).

- **Task 1, the player's folder.** *On `main`:* a bundled macOS game
  keeps its data in `~/Library/Application Support/Iron Sights/`, and the
  game makes that folder itself: a bundle is signed, may sit where the
  player cannot write, and has no launcher script to make the folder, as
  the AppImage's `AppRun` does on Linux. Before, a root that did not
  exist was not made and the game played saving nothing. The new
  [`port/src/port_macos_data.c`](../port/src/port_macos_data.c) (plain C
  and libSystem, so the headless build compiles it too, under `-Wall
  -Wextra -Werror` like `port_macos.c`; `CMakeLists.txt` drops it from
  every other build) has `portMacBundleResources` (the bundle's
  `Contents/Resources/` when the executable is
  `<x>.app/Contents/MacOS/<name>`, reading no file),
  `portMacPlayerFolder` (the home, then the Application Support part as
  `sysdir` names it, then `Iron Sights/`) and `portMacMakeFolders` (every
  missing level, mode 0755, an `errno` on failure), declared in
  `port/include/port_macos.h`. `portInitRootDir` (`port/src/main.c`)
  takes, inside `#if defined(__APPLE__)` only: an absolute `GE_DATA_ROOT`;
  else the player's folder when the executable is in a bundle, the home
  from `HOME` or, when that is unset or relative, the password database;
  else the executable's folder, as before. The first two are made when
  missing, logging `ge: root: made <path>` (or `ge: root: could not make
  <path>: <reason>`) before the `ge: root:` line. The other platforms'
  lines are unchanged. The new
  [`scripts/port/macos_platform.py`](../scripts/port/macos_platform.py)
  makes a stand-in bundle (`bundle EXECUTABLE FOLDER`: the executable
  under `Contents/MacOS`, the four default files from `tools/` under
  `Contents/Resources`, until MAC-004's packager exists) and runs the
  platform cases (`check EXECUTABLE --rom ROM | --no-rom --work FOLDER`),
  each in its own folder under the work folder, hidden (lp64_play_run's
  video variables and `GE_NOMSGBOX=1`), with `HOME` and
  `GE_ICON_CACHE_DIR` folders whose names have a space, one with
  non-ASCII letters (`home é テスト`). With the ROM a run plays 300 frames
  in all: `GE_STAGE_AFTER`'s default two seconds of the title, then Dam
  (corrected in Task 2; this said 300 frames of Dam): a launch at once
  skips the title's save check, and no `Data/Saves` is written in 300
  frames. (a) the bundle under that home:
  the root is the player's folder, made once, with `midas.ini` and
  `Data/Saves` after the run, and a second run makes nothing; (b) the
  bundle with `GE_DATA_ROOT` naming a folder two levels from existing:
  that folder is the root and is made, and nothing is made under `HOME`;
  (c) the bare executable in a folder with a space: the root is beside it
  and nothing is made under `HOME`. `--no-rom` runs the folder-making
  halves of (a) and (b), which end at the no-ROM exit (status 3), for a
  runner with no ROM and no display; a later task adds a case by
  appending one entry to `CASES`.
  [`scripts/port/test_macos_platform.py`](../scripts/port/test_macos_platform.py)
  tests the tool's reading of logs, its choice of cases and its closing
  lines on fake logs, and its stand-in bundle; CI does not run it yet.
  `scripts/port/test_macos_host.c` and `.sh` gained the bundle's
  resources (a bundled path, a `.app` not third from the end, a build
  tree, a 4-byte buffer left unchanged), the player's folder for
  `/Users/José Ünï` and for a relative home, and the folders made three
  levels deep under a folder with a space, again when they exist, and
  `ENOTDIR` under a regular file. *On `macos/strict`:* nothing.
  *Ran, in the worktree:* `test_macos_host.sh` failed first (`no such
  file or directory: 'port/src/port_macos_data.c'`), then `test_macos_host:
  PASS (64-bit)`; `macos_platform.py check build/mac/video/IronSights
  --rom ... --work build/mac/platform` failed first on (a) and (b) (the
  root was `.../Iron Sights.app/Contents/MacOS/`, and nothing was made),
  then `macos_platform: OK (3 checks)`; `check --no-rom` with the video
  and with the headless executable, `macos_platform: OK (2 checks)` each;
  `test_macos_platform.py`, `OK` (22 tests); the video tree built, `OK: 702
  weak references, 0 strong`, `426 files compiled, 0 failed` and `OK: 33
  narrowings in 19 files, all allowed`; the headless tree built;
  `test_harness_widths.sh`, `PASS`.

- **Task 2, the first run's defaults.** *On `main`:* a bundled game copies
  the package's default files from `Contents/Resources/` into its root on
  every start, by the AppImage `AppRun`'s rule, kept the same on purpose:
  `gamecontrollerdb.txt` and `gamecontrollerdefault.txt` only when
  missing (a player may edit them), `midas_ini_help.txt` and
  `Data/shaders_base.txt` when missing or when their bytes differ (the
  package's own, so an update's copy replaces the old one). The tvOS
  build (FORK-123, TV-004 Task 7) refreshes the two controller files too,
  as no player reaches its root. Without them
  a bundle's first run read no controller mappings and had no shader
  list: in the plan's measurement Dam's first frame compiled 18 programs
  during play (`ge: hitch: 99.1 ms frame ... shaders 18 (20.6 ms)`); this
  task's own run without the copy, on the same Mac, logged `ge: hitch:
  134.5 ms frame ... shaders 32 (32.8 ms)`, and with it Dam's first frame
  was `99.2 ms` and named no shaders (rooms, models, textures and uploads
  are that frame's other costs, unchanged). `portMacSeedDefaults`
  ([`port/src/port_macos_data.c`](../port/src/port_macos_data.c),
  declared in `port/include/port_macos.h`) writes each copy under a
  `.copying` name and renames it, returns how many it copied, and -1
  (`ENOENT`, writing nothing) when the resources hold none of the four,
  or -1 with the `errno` of a copy that failed. `portInitRootDir`
  (`port/src/main.c`, `__APPLE__` only) calls it, through
  `portMacSeedRoot`, right after the `ge: root:` line and so before
  anything reads the root (the controller database in `input_pc.c`, the
  shader list in `gfx_pc.cpp`'s prewarm, both before the first frame),
  when the executable is in a bundle, the root is the player's folder or
  a `GE_DATA_ROOT`, and `GE_ICON_WORKER` is unset (the worker has a root
  of its own); it logs `ge: root: N default file(s) copied` or `ge: root:
  could not copy the default files from <resources>: <reason>`, and the
  game goes on. The bundle's layout, which MAC-004's packager follows:
  `Contents/Resources/gamecontrollerdb.txt`, `gamecontrollerdefault.txt`,
  `midas_ini_help.txt` and `Data/shaders_base.txt`. Three fixes from Task
  1's review: `portMacMakeRoot` returns early only for a directory, so a
  root that is a regular file is reported by the existing `could not
  make` line (the root always ends in `/`, so `stat` already failed with
  `ENOTDIR` there: the run logged `could not make .../a file/: Not a
  directory` before and after; the check no longer leans on that); a
  `GE_DATA_ROOT` too long for the buffer, which falls back to `argv0`,
  no longer makes or seeds that fallback (before, a bare `argv0` logged
  `ge: root: could not make : No such file or directory`; now only `ge:
  root: (cwd)`); and the platform tool's (c) runs under `--no-rom` too.
  [`scripts/port/macos_platform.py`](../scripts/port/macos_platform.py)
  gained (d): the stand-in bundle's first run logs `ge: root: 4 default
  file(s) copied` and leaves the four files in the player's folder with
  the package's bytes; with the ROM it also logs `mappings from
  gamecontrollerdb.txt` and `ge: shaders: N from shaders_base.txt` (N the
  list's own count, 89 today), and no `ge: hitch:` line after `GE_STAGE
  direct launch:` names shaders; its second run logs `0 default file(s)
  copied`. Without the ROM (d) checks the counts and the files.
  `test_macos_host.c` and `.sh` gained, in a folder whose name has a
  space: an empty root gets four files and no temporary name is left; a
  second call copies none; an edited `gamecontrollerdb.txt` is kept; a
  changed `Data/shaders_base.txt` in the resources replaces the root's;
  resources without the files give -1 and write nothing. *On
  `macos/strict`:* nothing. *Ran, in the worktree:* `test_macos_host.sh`
  failed first (`call to undeclared function 'portMacSeedDefaults'`),
  then `test_macos_host: PASS (64-bit)`; `test_macos_platform.py` failed
  first (`FAILED (errors=10)`), then `OK` (32 tests); `macos_platform.py
  check build/mac/video/IronSights --rom ... --work build/mac/platform`
  failed first on (d) (`None default file(s) copied, expected 4`, no
  mappings or shader-list line, and Dam's shader hitch above), then
  `macos_platform: OK (4 checks)`, with no `ge: late load:` line in any
  run; `check --no-rom` with the video and with the headless executable,
  `macos_platform: OK (4 checks)` each; the video tree built, `OK: 702
  weak references, 0 strong`, `426 files compiled, 0 failed` and `OK: 33
  narrowings in 19 files, all allowed`; the headless tree built.

- **Task 3, the messages a Mac player reads.** *On `main`:* the no-ROM
  message (`romdataInit`, `port/src/romdata.c`) on macOS says the ROM goes
  in "the game's Data folder" and names that folder's whole path, since a
  bundle's is in the player's Library and not beside the game, and drops
  "You can also drag one onto the game.", which is false on a Mac (MAC-004
  may give the bundle a way to take a dropped ROM). Its three messages
  (refused carts, a packed ROM, an empty folder) keep their other words.
  The box has two buttons, Show in Finder (the default, rightmost) and
  Quit: the new `portShowErrorBoxChoice(title, text, choice)` in
  `port/src/video.c` (`SDL_ShowMessageBox`, inside `portModalBegin` and
  `portModalEnd` as `portShowErrorBox`) returns 1 for the choice and 0 for
  Quit, a closed box or a box SDL could not show, and 0 at once under
  `GE_FRAMES` or `GE_NOMSGBOX`, as `portShowErrorBox` returns; a headless
  build's weak stub in `port/src/libultra_shim.c` returns 0. On 1 the game
  opens the folder with `portOpenFolder` (`port/fast3d/about.cpp`,
  unchanged; its weak no-op in `libultra_shim.c` serves a headless build),
  then exits 3 as before. The unwritable-folder message
  (`videoIniWritableCheck`, `video.c`) on macOS names the folder the game
  tried (`portRootPath("")`) instead of `C:\Games` and Windows' Controlled
  Folder Access, says settings and saves will not be kept, and its log line
  ends with that folder in brackets. Every edit is inside `#if
  defined(__APPLE__)`; `unifdef -U__APPLE__` of each of the three files
  before and after gives the same text, so the other platforms keep their
  words and their one-button box.
  [`scripts/port/macos_no_rom.sh`](../scripts/port/macos_no_rom.sh) runs
  the game in a folder whose name has a space, with `GE_NOMSGBOX=1`,
  `GE_WINDOW_HIDDEN=1` and `SDL_MAC_BACKGROUND_APP=1`, and on macOS also
  requires a line that is the folder's `Data` path and no "drag one onto
  the game". [`scripts/port/macos_platform.py`](../scripts/port/macos_platform.py)
  gained (e), without the ROM even when the check has one: the stand-in
  bundle exits 3, the player's `Data` folder exists afterwards, and the
  message names it on a line of its own and offers no dragged ROM (a
  headless build writes the same message and shows no box); and (f), with
  the ROM: the stand-in bundle whose player's folder (mode 0555) and
  `midas.ini` (0444, a windowed `[display]`) are read-only logs `ge:
  midas.ini: the game folder is not writable` naming that folder, and
  plays Dam to its frame limit; the run leaves `GE_WINDOW` out, which
  makes the game skip the check, and stays hidden, and the folder's modes
  are restored afterwards. A run's environment is now built by
  `run_environment`, which refuses to leave out `SDL_VIDEODRIVER`,
  `GE_WINDOW_HIDDEN`, `SDL_MAC_BACKGROUND_APP` or `GE_NOMSGBOX`. (f) also
  reaches `ge: root: could not copy the default files ... Permission
  denied`; no case reaches `ge: root: could not make`. *The box, seen
  (one visible run, announced, about 10 s, 2026-12-05):* the stand-in
  bundle with no ROM and `HOME` in the work folder showed the box before
  any window, as the process's only window, with a Show in Finder
  button; pressed by its name through System Events once the game was
  checked frontmost by its process id, the button opened a Finder window
  named Data, which the run closed, and the game exited 3. That the
  pointer is drawn over the box was not checked and is on the owner's
  list.
  [`scripts/port/test_romdata_damaged.c`](../scripts/port/test_romdata_damaged.c),
  which includes `romdata.c` without `libultra_shim.c`, gained stand-ins
  for the two functions, under `__APPLE__`, that fail the test if reached,
  as its `portShowErrorBox` does. *On `macos/strict`:* nothing.
  *Ran, in the worktree:* `test_macos_platform.py` failed first
  (`FAILED (errors=9)`), then `OK` (42 tests); `macos_no_rom.sh` with the
  headless executable failed first (`the message offers to take a dragged
  ROM, which a Mac cannot`), then `macos_no_rom: OK (exit 3, ...)` with
  the headless and with the video executable; `macos_platform.py check
  build/mac/headless/IronSights --no-rom` failed first on (e) (`the
  message offers to take a ROM dragged onto the game`); (f) alone with the
  video executable and the ROM failed first (`the line does not name
  .../Iron Sights/`), then passed; `check build/mac/video/IronSights --rom
  ... --work build/mac/platform`, `macos_platform: OK (6 checks)`; `check
  --no-rom` with the video and with the headless executable,
  `macos_platform: OK (5 checks)` each; the video tree built, `OK: 702
  weak references, 0 strong`, `426 files compiled, 0 failed` and `OK: 33
  narrowings in 19 files, all allowed`; the headless tree built, `OK: 705
  weak references, 0 strong`; `bright-builds-check.ts all`, `findings=0`;
  after `macos_harnesses.sh` failed on `test_romconv` (`Undefined symbols
  ... _portOpenFolder, _portShowErrorBoxChoice`), `test_romconv.sh`
  `PASS (64-bit)` on the Mac and `PASS (32-bit)` and `PASS (64-bit)` in
  the x86_64 container, and `macos_harnesses: 52 passed, 2 skipped by
  name, 0 failed`.

**MAC-003 Task 4 as built (CI).** The `macos-arm64-tests` job in
[`windows-release.yml`](../.github/workflows/windows-release.yml) gained
a step after the no-ROM stop check: `macos_platform.py check
build/mac/headless/IronSights --no-rom --work "$RUNNER_TEMP/mac
platform"` (the work folder has a space, as the player's does; the five
cases that need no ROM, (a) to (e), each stop at the no-ROM exit) and
`test_macos_platform.py`, which `macos_harnesses.sh` does not run (it runs
only `test_*.sh`). *The mark:* `git merge-base macos/strict main` prints
`368efa8`, a later commit of `main` than the mark 14ca8a2, and `git diff
--name-only main..macos/strict` prints nothing, as no strict-tier file
has been edited yet. *Ran, in the worktree:* the check command above with
the headless executable and a work folder with a space,
`macos_platform: OK (5 checks)`; `test_macos_platform.py`, `OK` (42
tests); the workflow parsed by Ruby's YAML loader. Not run: the job
itself on GitHub.

**MAC-003 Task 5 as built (downloads), the `main` half.** The download
transport itself, `port/fast3d/enhanced_fonts_http.cpp`, is strict tier:
its macOS branch (the system's libcurl, so that the Enhanced Fonts and HD
Textures downloads work there), the harness that tests it
(`test_http_transport.sh` and its driver) and that harness's workflow
line are on `macos/strict`, with their record. On `main`:
[`scripts/port/http_fixture.py`](../scripts/port/http_fixture.py), a
standard-library server on 127.0.0.1 at a port the system picks, written
whole to a port file, serving `/ok`, `/moved` (302 to `/ok`), `/missing`
(404), `/busy` (503, `Retry-After: 7`), `/big` (2 MiB) and `/slow` (a body
that never ends, until the client hangs up or the server stops), listing
each request's path in a log file when asked, and stopping with every
`/slow` answer on SIGTERM; it binds without Python's name lookup of the
address, which waited for DNS on the Mac. `macos_platform.py` was split
before its next case: the cases and how each reads the game's log, the
stand-in bundle and the fixture runner moved to
[`macos_platform_cases.py`](../scripts/port/macos_platform_cases.py),
leaving the command line, the runner and `CASES` in `macos_platform.py`;
its tests were split the same way, into `test_macos_platform.py` (16) and
[`test_macos_platform_cases.py`](../scripts/port/test_macos_platform_cases.py)
(26 moved, 5 new), which the `macos-arm64-tests` job now runs after the
first. Case (g), with the ROM: the stand-in bundle whose `midas.ini` has
`[updates] mode=automatic` and no download consent, run with
`GE_FONTPACK_BASE_URL` and `GE_HDPACK_BASE_URL` naming the fixture, plays
Dam to its frame limit, the fixture is asked for nothing (no pack is
fetched before the player consents) and the log has no `ge: update:`
line. The plan expected the updater's reason, `a local build never
updates`; on macOS the updater is not built at all (`CMakeLists.txt`
builds it, and with it `port_update_http.cpp`, for Windows and Linux only,
`NOT APPLE`), so the case requires its silence instead. (g) passes with
`main`'s transport, which has nothing on macOS, as with the branch's.
*A pack through the game, not checked:* no scripted run can press the
Enhanced Fonts or HD Textures row: `GE_MENU` opens the top OPTIONS page
but no Iron Sights subsection or download page, `GE_CURSOR` only parks
the pointer, and `GE_INPUTPLAY` replays a route recorded by hand. Nor
could a fixture pack built here install, since each file is checked
against a SHA-256 compiled into the game (`enhanced_font_masks.h`,
`hd_download_engine.h`), and the real packs are never fetched by a test.
Both downloads through the game are on the owner's list; no hook was
added. *Ran, in the worktree:* `test_macos_platform.py`, `OK` (16
tests); `test_macos_platform_cases.py`, `OK` (31 tests); `check
build/mac/video/IronSights --rom ... --work build/mac/platform`,
`macos_platform: OK (7 checks)` in 43 s, the fixture's log empty; (g)
alone with an executable built from `main`'s transport file, passed;
`bright-builds-check.ts all`, `findings=0`; `fork_inventory.py`, no
complaint.

**MAC-003 Task 6 as built (the weapon icon worker), the `main` half.**
The worker code itself, `port/fast3d/weapon_worker.cpp` and
`weapon_cache.cpp`, is strict tier, so it is on `macos/strict` with its
own record, together with cases (h) to (j) and their tests. On `main`:

- *The worker ends with its game.* `portMacDieWithParent()`
  ([`port_macos_data.c`](../port/src/port_macos_data.c)) stands in for the
  `PR_SET_PDEATHSIG` that the Linux worker uses, which macOS lacks. It
  makes a libdispatch process source (`DISPATCH_PROC_EXIT`) on the parent
  and `_exit(1)`s when the source fires. When `getppid()` is already 1 it
  exits at once, and it checks the parent again after the source starts,
  in case the parent died before then. `main`
  ([`main.c`](../port/src/main.c)) calls it first thing, inside `__APPLE__`,
  when `GE_ICON_WORKER` is set.
- *Hidden runs stay out of the Dock.* The worker was meant to have no Dock
  icon through `SDL_MAC_BACKGROUND_APP=1` in its environment. The platform
  check's new `lsappinfo` watch found that this is not enough. SDL reads
  the hint only to skip its own call that makes the app a regular one. An
  executable inside a `.app` bundle whose Info.plist lacks `LSUIElement`
  (the stand-in bundle has no Info.plist; a real one leaves the key out,
  because the game belongs in the Dock) registers as a `Foreground` app all
  the same, Dock icon included.

  Before the fix, case (a) alone listed the bundled game as `Foreground` on
  both of its runs. So **every stand-in-bundle run of this check since
  Task 1** has briefly put an IronSights icon in the owner's Dock: cases
  (a), (b), (d) to (g), and (h) to (j) on the branch. Each lasted a few
  seconds, without a window. Runs of a bare executable, such as the mission
  smoke and every `lp64_play_run` case, were not affected. The runs that
  found this showed such icons as well: the branch's first check run
  showed them for (h) to (j), and the red run of (a) for both of its runs.

  The fix is `portMacStayOutOfDock()`, which sets `LSUIElement` to `"1"` in
  the main bundle's info dictionary, the run-time way a program declares
  itself a UI-element app. `main` calls it before any SDL call, so before
  AppKit registers the app in `SDL_Init`, whenever
  `portMacHintIsTrue(getenv("SDL_MAC_BACKGROUND_APP"))`. That function
  reads the value the way SDL reads a boolean hint: unset, empty, starting
  with `0`, or `false` in any case is off; anything else is on. The hidden
  automated games and the worker, whose environment sets the variable,
  take this path. A player's game never has the variable and is untouched.
  CoreFoundation is now linked into both macOS trees (`CMakeLists.txt`).

  After the fix, every `lsappinfo` sample (one each 0.2 s) listed the
  bundled game and its worker as `UIElement`, and a bare copy as
  `BackgroundOnly`; no sample listed one as `Foreground`.
- *The check watches for it.*
  [`macos_platform.py`](../scripts/port/macos_platform.py) now starts each
  run with `Popen`. For a video build it samples `lsappinfo list`
  (read-only) every 0.2 s for the run's processes, found by the copied
  executable's path, which also catches the worker. A sample can miss a
  process that lives less than that. A run fails its case when any sample
  lists it as `Foreground`, when `ps` or `lsappinfo` cannot be asked (a
  case problem, not a traceback), or when it played to its frame limit and
  no sample listed it at all (a watch that saw nothing). A run that
  stopped before its window existed (no ROM, killed early) need not have
  been listed. The check tells a video build from a headless one by
  whether `otool -L` names `libSDL2` (only a video build links it), and
  never asks `lsappinfo` about a headless build, which has no app
  registration; CI's `--no-rom` step does not depend on it. `--cases a,h`
  runs only the named cases, and a letter that names no case is refused.
  [`macos_platform_cases.py`](../scripts/port/macos_platform_cases.py) has
  the helpers (`app_types`, `own_processes`, `listed_types`, `links_sdl`,
  `watch_problems`, `Watch`) and `strict_cases()`, which registers the entries
  of `macos_platform_strict_cases.py` when that file is there and none
  otherwise. That file lives on `macos/strict` until the branch lands, so
  `main`'s check runs 7 cases and the branch's runs 10.
- *Fixes carried from earlier reviews:*
  - `copyFile` writes through a temporary from `mkstemp("<dest>.XXXXXX")`,
    so two first runs against one root cannot share a temporary name.
  - The `Data/` folder name is copied as a string, not as a whole
    `PATH_MAX` buffer.
  - The shader-count test reads a fixture with a known count.
  - The fixture's stop (`stop_server`) kills a server that ignores SIGTERM
    and waits for it again, instead of raising `TimeoutExpired`.
  - The `http_fixture.py` docstring now names its callers as they stand.
  - A 130-character docstring line in `macos_platform.py` is rewrapped.
- *Tools keep the player's cache untouched.* A Mac game without
  `GE_ICON_CACHE_DIR` makes the player's
  `~/Library/Application Support/IronSights/IronSights` when it is missing
  and reads the weapon icon cache there (`portIconCacheInit`). `main` has
  no macOS worker (`native preparation available on Windows and Linux`).
  The branch adds one, but only for a run that is not diagnostic: every
  automated tool sets `GE_FRAMES`, and `portIconCacheInit` returns before
  preparing for such a run, so the mission smoke's logs have no
  `ge: icons:` line at all.
  - `audit_buffers.py --video` and `lp64_equiv.py --video` already gave
    each run its own `HOME` and `GE_ICON_CACHE_DIR`
    (`lp64_play_run.folder_environment`).
  - `bench.py` now does too, on macOS (`bench_plan.folder_env`, FORK-085).
  - `late_load_audit.py` now does so on macOS without `--video-driver` as
    well (FORK-090).

*What the branch's worker costs the game* (measured in the worktree with
both halves, since `main` alone has no macOS worker: hidden runs of a bare
copy at the shipped tick, 120, Dam after two seconds of the title, 2,400
frames):

- **The run that prepares in the background.** The worker lived from start
  to just after Dam's first frame. Ten title frames of 25.0 to 33.3 ms were
  logged as `ge: hitch:` lines, and Dam's first frame took 109.7 ms (gl
  49.0 ms).
- **The run with the ready cache.** Six title frames of 25.0 to 25.3 ms,
  and Dam's first frame took 91.7 ms (gl 26.3 ms).
- After `ready`, neither run logged a hitch.

So the branch's worker adds about 18 ms to Dam's first frame, which is
already a loading frame (`clock reset`), and a few title frames of up to
33 ms. No frame of play stalls. `GE_ICON_STAGE=1`, the in-process way, stays the
alternative and was not measured.

*Ran, in the worktree:*
- `test_macos_host.sh`, `test_macos_host: PASS (64-bit)`. It now also
  builds the new
  [`test_macos_host_process.c`](../scripts/port/test_macos_host_process.c):
  a child is gone within 1 s of its parent's `SIGKILL`; a child whose
  parent is already gone ends at once; the hint is read as SDL reads it;
  and the main bundle is marked `LSUIElement`.
- `test_macos_platform.py`, `OK` (22 tests).
- `test_macos_platform_cases.py`, `OK` (50 tests).
- `test_bench.py` and `test_late_load_audit.py`, `OK`.
- `check build/mac/video/IronSights --rom ...`:
  - without the strict file, `macos_platform: OK (7 checks)`;
  - with it (the branch's three cases, which need the branch's worker),
    `OK (10 checks)`;
  - `--no-rom` with the headless build, `OK (5 checks)`.
- The mission smoke, 20 `PASS`.
- `macos_harnesses.sh`, `53 passed, 2 skipped by name, 0 failed`.
- The video tree: `426 files compiled, 0 failed`,
  `OK: 33 narrowings in 19 files, all allowed`.
- The headless tree, `OK: 705 weak references, 0 strong`.

No process of any run was left behind, and a read-only listing of
`~/Library/Application Support/IronSights` was the same before and after
the platform runs and the smoke.

**MAC-003 Task 7 as built (the file panels), the `main` half.** The save
backup's Export and Import (FORK-092) choose their file in macOS's own
panels, `NSSavePanel` and `NSOpenPanel` (the macOS plan's Decision 2). The
one call that opens a panel is in `port/fast3d/save_transfer.cpp`, which is
strict tier, so it is on `macos/strict` with its own record. **On `main`
alone a Mac's Export and Import still end in the message "Install zenity
or kdialog to choose save backup files."** `main` has the panel code, its
tests and the test run's hook, and builds both macOS trees without the
branch's call:

- *The panels.* `portMacChooseFile`
  ([`port_macos_panel.c`](../port/src/port_macos_panel.c), new, 365 lines;
  the contract is in [`port_macos.h`](../port/include/port_macos.h)) makes
  an `NSSavePanel` or an `NSOpenPanel`, limits it to `.json` files
  (`setAllowedContentTypes:` with `[UTType typeWithFilenameExtension:]`; an
  Apple Silicon Mac is macOS 11 or later), sets the message, the start
  folder and, for Export, the suggested name with its extension shown, and
  runs it with `runModal`. It returns 1 with the chosen file's path
  (`fileSystemRepresentation`), 0 when the player cancelled, and -1 when
  no panel could be made, when OK came without a file, or when the path
  does not fit the caller's buffer.
  The save panel itself adds `.json` to a bare name and asks before
  replacing a file.
- *Why app-modal and not a sheet.* The game's loop is the process's main
  thread and waits in the panel, as it already waits in SDL's message
  boxes. The render thread never waits for the main thread
  (`SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH`, MAC-002), so it cannot deadlock
  with a modal loop. `runModal` is the panels' own app-modal run and
  needs nothing of the caller but to wait. A sheet on the game's window
  returns at once and answers through a completion block, so the game
  would need a modal loop of its own around it to wait as its callers
  expect. Whether the app-modal panel shows on a fullscreen game's own
  Space is one of the visible check's passes; if it does not, a sheet is
  the variant to weigh, and that is the owner's decision, not built.
- *No compiler checks these messages.* The build has no Objective-C
  compiler: AppKit is called through `objc_msgSend`, as `port_macos.c`
  calls it for the pointer, and a misspelt selector or a wrong argument
  type would be an exception that ends the game. So every message the
  file sends is a row of one table (20 rows: class, selector, class or
  instance method, and the type encoding the C call was written for), the
  senders take their selectors from the table, and `portMacPanelMissing`
  compares each row with the running system
  (`class_getClassMethod`/`class_getInstanceMethod`,
  `method_getTypeEncoding` without its stack offsets) before a panel is
  made. A mismatch logs `ge: mac panel: export panel not opened: this
  system has no [Class selector] as the game calls it` and returns -1,
  which the caller turns into a message box. AppKit reaches the game
  through SDL2's library; the link still names only `libobjc` and
  CoreGraphics.
- *The main thread only.* `portMacChooseFile` refuses, with a log line,
  when `pthread_main_np()` is 0. The file-select screen's buttons
  (`src/game/front.c`) and the hook below both call from the main thread.
- *The pointer and the keys.* The game sets the pointer's hide count each
  poll (MAC-002), and the poll does not run while the panel is up. The
  function shows the pointer before `runModal` (`portMacPointerSetHidden(0)`;
  the window's loss of the keys shows it too, through `input_pc.c`'s
  watch) and the first poll afterwards hides it again. When the panel
  closes, AppKit gives the keys back to the game's window; if the window
  is visible and has not got them, it is sent `makeKeyWindow`.
  `portMacPointerIsHidden` ([`port_macos.c`](../port/src/port_macos.c))
  is new: it reads what the game last set the count to, asking the window
  server nothing, for the hook's log line.
- *The log.* `ge: mac panel: export panel opening (pointer was hidden)`
  and `ge: mac panel: export panel closed: a file chosen`, `import`
  likewise, on stderr. The other endings are `cancelled`, and for the two
  refused answers, each with its own words (`portMacPanelResultText`),
  `OK without a file` and `the chosen file's path is too long for the
  game`. The first log had one line, `no path that fits`, for both
  (review, fix round 1).
- *The build.* `CMakeLists.txt` compiles the file with `-Wall -Wextra
  -Werror` for `APPLE AND GE_VIDEO` and removes it from every other build.
  The headless macOS tree has no window and no panel symbols.
- *A test run's hook.* `GE_SAVE_TRANSFER_PROBE=export` (or `=import`),
  macOS video builds only, beside `GE_WINDOW_EXERCISE`:
  `portMacSaveTransferProbe` (`port/src/video.c`, inside `__APPLE__` and
  `GE_SAVE_TRANSFER`) is called from the pump's existing `__APPLE__` block
  in `port/src/pcsched.c`, on the main thread between two frames. At
  frame 300 it calls `portSaveTransferRequest` once, as the screen's
  button does, and 120 frames after the request returns it logs `ge: save
  transfer probe: 120 frames on: window focused=1 fullscreen=0 pointer
  hidden=1` (the window's SDL flags and `portMacPointerIsHidden`). Unset,
  it costs one `getenv` at the first pump; it is not a setting and has no
  `midas.ini` key. No script can press the file-select screen's buttons,
  and the panel has to be seen over the game with the render thread on.
- *A panel is always visible.* `GE_WINDOW_HIDDEN` and
  `SDL_MAC_BACKGROUND_APP` hide the game's window, not a panel. So no
  tool's run sets the hook, the platform check has no case for it, and
  the check of the panel itself is a visible one that is announced first:
  [the guide](../scripts/port/macos.md) ("Save backups: the file panels")
  has its commands and what to look for.
- *Inputs.* A panel is the system's. Mouse and keyboard work it (Return
  saves or opens, Escape cancels, and Cancel is a button), so there is
  always a way out. A gamepad is deliberately left unsupported in the
  panel: macOS gives a pad no part in an AppKit panel, and the game's own
  loop, which reads the pad, is waiting. The pad still presses Export and
  Import and still works the game once the panel has closed. Browser
  touch does not reach a macOS build.

*Tests.* [`test_macos_panel.c`](../scripts/port/test_macos_panel.c) (new,
9 tests), built and run by
[`test_macos_host.sh`](../scripts/port/test_macos_host.sh) as a third
program. It opens no panel. It covers:
- the hook's reading of its variable (`export`, `import`, anything else);
- the rule for a panel's answer, `portMacPanelResult`: a cancel gives no
  path and leaves the buffer; a path that fits exactly is copied; one a
  byte too long, an empty one and none at all are refused;
- the log's words for each ending, `portMacPanelResultText`: the two
  refused answers are told apart (fix round 1);
- that a program without AppKit is told the first missing message,
  `[NSSavePanel savePanel]`;
- that with AppKit loaded (`dlopen`; no window, no app) every one of the
  20 rows is there with its types.

`test_macos_host.c` gains one test, that the pointer's state can be read.
Written test first: with a stand-in that returned -99 the first check
failed (`portMacSaveTransferProbeKind("export") == 1`), and the pointer
test failed to link for want of `_portMacPointerIsHidden`. Three mutants
of the finished file each failed a test: `runModal`'s return type as
`i`, a selector spelt `setNameFieldStringvalue:`, and the fit rule off by
one. Fix round 1's test failed first against the one old line (`FAILED
... portMacPanelResultText(-1, NULL), "OK without a file"`), and a mutant
that swaps the two refusals' words fails it.

*Ran, in the worktree (both halves; again, with the same lines, after
fix round 1):*
- `test_macos_host.sh`, `test_macos_host: PASS (64-bit)`.
- The video tree: `427 files compiled, 0 failed`,
  `OK: 33 narrowings in 19 files, all allowed`,
  `OK: 702 weak references, 0 strong`.
- The headless tree, `OK: 705 weak references, 0 strong`; `nm` shows no
  `portMacChooseFile` in it.
- `macos_harnesses.sh`, `53 passed, 2 skipped by name, 0 failed`.
- `check build/mac/video/IronSights --rom ...`, hidden, with the
  branch's cases: `macos_platform: OK (10 checks)`.
- One hidden run of the game through the visible scripts' own launch
  (the stand-in bundle, a windowed `midas.ini`, the Main Thread Checker
  loaded, `GE_RENDERTHREAD=1`, the hook **unset**): `render thread ON`,
  `frame limit reached: frames=900`, `render thread stop: joined`, exit 0.

*Seen on the owner's screen (2026-12-05, 23:52 to 23:57; the
controller's runs, announced, in the worktree with both halves).* No
process the implementer started set `GE_SAVE_TRANSFER_PROBE` or called
`portMacChooseFile`. Two task scripts, kept with the task's notes outside
Git, start the stand-in bundle **not hidden**, with `HOME` in a work
folder, the hook set, `GE_RENDERTHREAD=1` and a frame limit of 900. They
ask System Events only about the game's own process, and post Escape or
Return only in the script that has just read the game as frontmost; they
click nothing and type no path. Seven passes, each `PASS`:

- *The premise, four passes* (one script): the Export panel over a
  640x480 window and over the system's fullscreen, each also under
  Xcode's Main Thread Checker (loaded, by `lsof`). In each:
  - the log held `ge: mac panel: export panel opening`, and System Events
    listed the panel as a second window of the game's process, a dialog
    (windows, dialogs, sheets: 2,1,0);
  - Escape gave `closed: cancelled` and 1,0,0, with no `ge: save
    transfer:` line and no box after it;
  - the game ran on to frame 900 and exited 0, with `render thread stop:
    joined`;
  - 120 frames after the request the log held `window focused=1`;
  - the checker, where loaded, reported nothing.

  In fullscreen the log held `pointer was hidden` at the opening and
  `pointer hidden=1` afterwards. In the window the real pointer was
  elsewhere: `pointer was shown`, `pointer hidden=0`.
- *The Import panel* (the same script, a window): opened and cancelled
  with the same lines and counts.
- *An export, end to end* (the second script, a window): Return in the
  panel gave `closed: a file chosen` and `ge: save transfer: Save backup
  exported.`, and one file,
  `iron-sights-saves-2026-12-05T23-53-20.json`, in the work folder's
  home. The save transfer driver's `validate` (the game's own reader,
  built by the script) accepted it. A copy in the script of the checks
  `test_save_transfer.py` makes of an export also held: the format, the
  version and the SHA-256 of each of its 3 files
  (`Data/Devices/kbm.gedevice`, `Data/Saves/eeprom.bin`, `midas.ini`).
  `test_save_transfer.py` itself was not run on the file. The "Save
  backup exported" box was up (1,1,1: a sheet on the game's window),
  Return dismissed it (1,0,0), and `.save-transfer-folder` named the
  home.
- *A second export to a name that exists* (the second script): no script
  may type a name, so the home held an empty file under every name the
  game could suggest for 90 s (93 files). Return left the panel open and
  asking (2,1,1). Two Escapes left the question and the panel
  (`cancelled`). All 93 files were still empty, and no folder was
  remembered.

*Not seen, and on the owner's list*, because no script can see it:
- that the pointer is drawn while the panel is up, and hidden again over
  the game afterwards (the log's `pointer hidden=1` is the count the game
  set, not what was drawn);
- that the game's picture stays drawn behind the panel;
- that the fullscreen panel was on the game's own Space (System Events
  listed it as the fullscreen game's window, not where it was drawn);
- the suggested name and the start folder as the panel shows them;
- Replace in the panel's question;
- choosing a file in the Import panel, the confirmation and the restart;
- a pad's part, which is none in a panel.

The seven passes ran on the build from before the review's fixes (the
two refused answers' own words, and the Branch half's order of calls).
On the build with them, the windowed premise pass was run once more
(2026-12-06, 00:07, announced) and passed with the same lines and counts,
and with no preferences domain of the game's appearing; the panel
service's preferences were not written by that cancelled pass. No visible
pass reaches the two refused answers' new log lines or the message for
them; `test_macos_panel.c` covers the wording.

*What the passes left in the real home.* `HOME` moves the game's own
files into the work folder, but not what the system keeps through its
preferences, which do not read `HOME`. The export pass, which saved
through the panel, made the system's panel service add the run's work
folder to its Recent Places for save panels once
(`com.apple.appkit.xpc.openAndSavePanelService`, key
`NSOSPRecentPlaces`, written five seconds after the backup). That list is
a separate system process's, in its own preferences, and no variable of
the game's moves it; the folder it names has since been deleted. The
passes that cancelled the panel saved nothing. The passes made no
preferences domain of the game's: afterwards `defaults domains` listed no
`IronSights`, `~/Library/Preferences` held no file of that name, and
`~/Library/Application Support/IronSights` was untouched (the
controller's reading). The scripts now read `defaults domains` before the
game starts and after it ends, and fail a pass in which a domain of the
game's appears; they write and delete nothing in the real home.

**MAC-003 Task 9 as built (the About box's platform), the `main` half.**
The owner's decision 3: About / Build Info names the platform and the
processor a build was made for, in every build. On `main` this is the
name only: `portBuildPlatform()`
([`port_build_arch.h`](../port/include/port_build_arch.h), beside
`portBuildArchitecture()`) returns `Windows`, `Linux`, `macOS`, `Web`, else
`unknown`, from the compiler's predefined macros alone (no SDL call, no
`uname`), so every harness and tool can use it. Emscripten is tested first,
because it defines `__unix__` and its older releases `__linux__`; `_WIN32`
and `__APPLE__` with `__MACH__` come before `__linux__`, which neither
defines. Nothing on `main` calls it, so every tree builds and behaves as
before; the dialog's line is strict tier and on `macos/strict`. The test is
the existing
host-independent harness,
[`test_build_arch.sh`](../scripts/port/test_build_arch.sh): it now passes
the host's name, read from `uname -s` and not from the macros under test,
to `test_build_arch.c`, which requires it besides the architecture: macOS on
a Mac (`macos_harnesses.sh`, CI's macOS job), Linux in the containers and on
CI's Ubuntu at both widths. Its case for a Windows shell (MSYS2) has not
been run anywhere. A new case in
`test_macos_host.c` was left out: that file is at its length limit, and the
Mac's run of `test_build_arch.sh` already requires `macOS` and `aarch64`.
The About box is opened for the visible check by the existing `GE_ABOUT`
hook (`port/src/main.c`, after `videoInit`), so no test hook was added.
Checks, on the Mac: before the function, `test_build_arch.sh` failed to
compile (`call to undeclared function 'portBuildPlatform'`); after,
`test_build_arch: PASS (64-bit, macOS)`; in the aarch64 container
`test_build_arch: PASS (64-bit, Linux)`. `tc.sh video` (with the branch's
`about.cpp`): `427 files compiled, 0 failed`, `OK: 33 narrowings in 19
files, all allowed`; the headless build linked (`OK: 705 weak references,
0 strong`); `macos_harnesses.sh`: `53 passed, 2 skipped by name, 0
failed`; `tc.sh platform`: `macos_platform: OK (10 checks)`;
`fork_inventory.py` and `bright-builds-check.ts all` (`findings=0`)
passed.

**MAC-003 Task 10 as built (another platform's settings, and the green
button), the `main` half.** *A `midas.ini` from Windows or Linux.* SDL
names the Option and Command keys per platform, and on a Mac only once
its video has started: measured with SDL 2.32.10 on the Mac (a probe
built against `/opt/homebrew`, hidden as a background app),
`SDL_GetScancodeName` gives `Left Alt` and `Left GUI` before
`SDL_Init(SDL_INIT_VIDEO)` and `Left Option` and `Left Command` after, and
`SDL_GetScancodeFromName` reads only the names of the moment: `Left Alt`
and `Left GUI` before, `Left Option` and `Left Command` after, `Left
Windows` never. video.c reads `midas.ini` and the keyboard's record before
the window, so a Windows file's `Left Alt` was read but its `Left Windows`
(Windows' name for Command's place) was logged as an unknown key name; and
so was the Mac's own `Left Option` or `Left Command`, which the game
writes once SDL's video is up (the bind screen): a control bound to Option
on a Mac was lost at the next start. In
[`videoParseBindValue`](../port/src/video.c), inside `#if
defined(__APPLE__)`, a name SDL did not know is given to
`portMacModifierKey` ([`port_macos.c`](../port/src/port_macos.c), no
AppKit, so both trees have it), which reads exactly ten names, in any
case, as the Option and Command keys in their place: `Left Alt`, `Right
Alt`, `Left GUI`, `Right GUI`, `Left Windows` and `Right Windows` (other
platforms'), and `Left Option`, `Right Option`, `Left Command` and `Right
Command` (the Mac's own, controller's ruling R8), before and after SDL's
video starts; two compile-time assertions check
that SDL's scancodes for them are the numbers it returns. It only reads:
names are written as SDL gives them. CRLF line ends and `[data] rom=` with
a `C:\` path were already read (`iniTrim` and `romdataTrim` drop `\r`; the
path is tried and refused by name). Platform case (k)
([`macos_platform_settings_cases.py`](../scripts/port/macos_platform_settings_cases.py),
a new module, since `macos_platform_cases.py` would have passed 480 lines;
its tests in `test_macos_platform_settings_cases.py`, run by CI beside the
others) runs the stand-in bundle hidden with a `midas.ini` of CRLF lines:
the window off fullscreen, `msaa=4`, `low_res=480` and
`filtering=bilinear` (each not its default, all on the `ge: video:
config:` line), `[controls]` `l=Left Alt,Left Windows` and, written the
Mac's way, `a=Left Option,Right Command`, and `[data]`
`rom=C:\Games\ge.z64`. The game tries `GE_ROM` before `rom=`, so the case
leaves `GE_ROM` out and links the ROM into the folder's `Data`: it requires
no `unknown key name` line, the three values on the config line, `ge:
romdata: C:\Games\ge.z64: cannot open (midas.ini [data] rom=)` and the ROM
then found by the `./Data scan`. Before the fix it failed with `unknown
key name "Left Windows" for l`; with `Left Alt` alone it had passed, since
the read comes before SDL renames that key, so the brief's expected
failure was on the wrong name. With the six names read and the Mac's bind
added it failed with `unknown key name "Left Option" for a` and `"Right
Command" for a`. After the ten, `(k) a midas.ini from Windows: PASS`.
`test_macos_keys.c`, run by `test_macos_host.sh`, tests the ten names
(red on the Mac's four before they were added), the case, and that other
names, a part of a name, `""` and `NULL` give 0. A hidden round trip
(the stand-in bundle, `GE_WINDOW` left out so the game saves): a first
run with `[controls]` `a=Left Option,Right Command` read it with no
`unknown key name` line and moved it to `Data/Devices/kbm.gedevice` as
`a=Left Alt,Right GUI` (that move runs before SDL's video, so it writes
the names of that moment); a second run read the record with no such
line. A bind written after SDL's video starts (`Left Option`) comes only
from the bind screen, so that write is covered by the reading test and
by the owner's list (a control bound to Option survives a restart);
`test_start_input.c`, which compiles video.c, gains a stand-in for the
function on macOS.

*Open item for the owner, found here and not fixed (Step 2): a Mac's
`midas.ini` on Windows and Linux.* A Mac's file holds `Left Option` and
`Left Command` when the bind screen wrote them. Which builds read which
names at start-up (when the binds are read):

| names | macOS (SDL 2.32.10) | Linux (SDL 2.30.0) | Windows (SDL 2.30.11) |
|---|---|---|---|
| `Left Alt`, `Left GUI` | yes (SDL) | yes | yes, by inference |
| `Left Option`, `Left Command` | yes (this task) | no | no |
| `Left Windows` | yes (this task) | no | no, by inference |

The Mac's row is measured; Linux's from the aarch64 container's
`libSDL2-2.0.so.0` (its strings hold only `Left Alt`, `Left GUI`, `Right
Alt` and `Right GUI`; no SDL sources there or on the Mac); Windows' from
SDL's header (`SDL_keyboard.h`, 2.32.10 on the Mac: the name of
`SDL_SCANCODE_LGUI` is "Left GUI" under Linux but "Left Windows" under
Microsoft Windows) and the Mac's behaviour, not from its DLL (fetched by
CI; no copy here). So the Linux build logs a Mac's names and a Windows
file's `Left Windows` as unknown, and the Windows build the Mac's names.
Reading them there changes those builds and is left for the owner. If
Windows' SDL also renames `Left GUI` only once its video starts, a
Windows player's own `Left Windows` bind is lost at the next start as a
Mac's Option bind was; unchecked, without a Windows build. In the other
direction, a bind Windows wrote as `Menu` (its name for the Application
key) is probably read on a Mac as SDL's separate Menu key, silently, since
the alias table is asked only for names SDL does not know; not verified (no
Windows SDL here), and the laptop can check it. *Checked on the laptop
(2026-12-06), with the Windows build's SDL 2.30.11:* both guesses hold,
and the Windows row's two inferences are right. "The laptop's session
for MAC-003" below has the names SDL gave before and after its video
started and the game's run. Since FORK-122, the same day, the Windows
build reads `Left Windows`, `Right Windows` and `Menu` as the keys it
wrote them for; the table's other cells are as they were. *Closed on
2026-12-07 ([FORK-122](FORK-122.md)):* every build now reads all of these
names, and `Application` and `Menu` as the Application key, from one
table, `portKeyName` in `port/src/port_key_names.c`, asked before SDL, so
every cell of the table above is a yes. `portMacModifierKey` and its
`__APPLE__` block in `videoParseBindValue` are gone, folded into it;
`test_macos_keys.c` tests the same ten names through `portKeyName`, and
`test_start_input.c` needs no stand-in.

*The green button.* `portMacWindowToggleFullScreen`
([`port_macos_panel.c`](../port/src/port_macos_panel.c), a video build's)
sends the game's NSWindow `toggleFullScreen:`, what the green button and
Control-Command-F send. Its row in the panel file's message table is
checked where it is sent, apart from the panels' rows that
`portMacPanelMissing` checks, so a system without the message keeps its
save panels. It returns 1 when it sent the message and 0 when
not, saying why on a `ge: mac window:` line: off the main thread, when the
system cannot answer the message as the call is written, for `NULL`, and
for a window that is not shown, which the toggle would bring onto the
screen. The message is checked before the window, so
`test_macos_panel.c`'s `aMissingWindowIsLeftAlone`, which requires 0 and
the `no window` line, also shows that AppKit has the message with its
types (with the row's types made wrong, it fails). The window exercise
([`portMacWindowExercise`](../port/src/video.c)) takes
`GE_WINDOW_EXERCISE_SYSTEM=1`, a test run's variable and no setting: its
changes are then a size of 800x600 and the system's toggle twice, each
once, and it stops.

*The Display Mode across a quit (the controller's ruling).* A mode
changed by Option-Return, the Display Mode row or the console is saved by
the next ordinary save, as on Windows and Linux, never at exit. Only the
system's fullscreen, which a player who quits in it expects to come back
to, is kept across a quit: on macOS the exit saver writes `[display]
fullscreen` (`videoMacSaveDisplayMode`, in Port Options' words) only when
`portMacExitSavesDisplayMode` ([`port_macos.c`](../port/src/port_macos.c),
no AppKit) says the last change of the mode followed the system's
fullscreen, the mode differs from what the ini holds (what it held when the
exit saver was armed, or what the exit save or an ordinary save of the key
last wrote there), and it would not write `windowed` over a chosen
`exclusive`. The follow announces itself through
the hook `portMacFullscreenFollowed` (`port_macos.h`) just before it tells
video.c; `videoOnFullscreenChanged` and the `fullscreen` key's setter call
`portMacDisplayModeChanged`, which arms the exit save after the hook and
disarms it otherwise. On `main` the hook and the exit save exist and
nothing calls the hook, so the exit writes no mode: `main`'s behaviour is
that of 62f8e11. A rule that saved any changed mode at exit would lose a
chosen Exclusive to an Option-Return and a quit, which is why only the
follow's change is kept. `test_macos_display_mode.c`, run by
`test_macos_host.sh`, tests the rule without a window: nothing saved
without the follow, the follow's change saved (in and out), a later change
disarming it, the hook alone arming nothing, an unchanged mode not written
and `windowed` never written over `exclusive` (red against stand-ins that
saved nothing, then green). That the game follows the system is the
strict-tier half (`gfx_sdl2.cpp`, on `macos/strict`); `main` alone builds
and sends the toggle, and does not see the green button.
[`macos.md`](../scripts/port/macos.md) has the variable, the case and the
visible check's commands. A hidden run of the exercise with the variable,
under the Main Thread Checker (900 frames, `main`'s half alone, and 1,200
with the branch's): exit 0, `the system's fullscreen toggle not sent: the
window is not shown` twice, no checker line, `render thread stop:
joined`, and the hidden plain exercise the same. That `main` alone saves no
mode at exit: a tree of the working files with
`gfx_sdl2.cpp` as on `main` (a scratch tree, since removed) ran the
hidden plain exercise from `fullscreen=windowed` for 1,700 frames, so it
quit just after change 3 had put the game in fullscreen by Option-Return's
path (`gfx_sdl.set_fullscreen`): exit 0 and `midas.ini` still
`fullscreen=windowed`; the branch's build the same, with no `entered by the
window's own control` line. The same tree with a rule that saves any
changed mode put in `port_macos.c` for one run wrote `ge:
midas.ini: saved display mode fullscreen` and `fullscreen=fullscreen`, so
the run sees the fault. The visible check (`roundtrip`,
`quit-in-fullscreen` and `started-borderless`, each also under the
checker) is announced and run by the controller.

*The platform check's two fixes from Task 6's review.* An `otool` that
cannot be run, fails or does not answer in 30 s is now a refusal
(`Refusal`, `macos_platform: refused: otool -L could not read ...`,
exit 2) and not a traceback; and a `--cases` selection that leaves no
case to run (`--cases f --no-rom`) is refused the same way, making no
work folder, where it had printed `OK (0 checks)`. Both are unit-tested.

Checks, on the Mac: `tc.sh video` (the branch's tree): `427 files
compiled, 0 failed`, `OK: 33 narrowings in 19 files, all allowed`; the
headless build linked (`OK: 705 weak references, 0 strong`);
`macos_harnesses.sh`: `53 passed, 2 skipped by name, 0 failed` (the first
run failed `test_start_input` on the missing stand-in); `tc.sh platform`:
`macos_platform: OK (11 checks)`; `test_macos_platform.py` 25 tests,
`test_macos_platform_cases.py` 54, `test_macos_platform_strict_cases.py`
6 and `test_macos_platform_settings_cases.py` 13, all OK;
`fork_inventory.py` and `bright-builds-check.ts all` passed. With the
Display Mode rule above, again: `test_macos_host.sh` (with `test_macos_keys`,
`test_macos_display_mode` and `test_macos_panel`) `PASS (64-bit)`;
`test_start_input.sh` `PASS (64-bit)`; `tc.sh video` `427 files compiled,
0 failed`, `OK: 33 narrowings in 19 files, all allowed`; the headless
build `OK: 705 weak references, 0 strong`; `macos_harnesses.sh` `53
passed, 2 skipped by name, 0 failed`; `tc.sh platform` `OK (11 checks)`;
the four unit test files 25, 54, 6 and 13 OK; `fork_inventory.py` exit 0;
`bright-builds-check.ts all` `findings=0`.

*A correction to Task 10's commit on `main` (2026-12-06).* d3e9566 took the
worktree's whole copy of `.github/workflows/windows-release.yml`, and with it
two lines that belong to the branch's half: `bash
scripts/port/test_http_transport.sh` (Task 5) and `python3
scripts/port/test_macos_platform_strict_cases.py` (Task 6). Neither file is
on `main`, so CI's harness job and the macOS job failed there at that commit
and the release job was skipped. The next commit removes the two lines from
`main`; they stay on `macos/strict` with the files they run. Found by the
milestone's whole-branch review; no local check compared the workflows'
lines with the tree.

*The final review's fixes (Main half, 2026-12-06).* What the whole-branch
review of MAC-003 found, made in one pass:

- *The workflows' paths.* `test_harness_widths.sh` now also fails, naming
  the workflow, the line and the path, when a line of a file under
  `.github/workflows/` (comments aside) names a `scripts/port/` path the
  tree does not hold, or runs with `bash`, `sh`, `python3` or `python` a
  path that starts with one of the tree's folders and is not there
  (`workflow_path_problems`); a path from another checkout (`source/...`)
  is not the tree's and is left alone. It is the fault that broke `main`'s
  CI at d3e9566 (the correction above), which no check caught: the harness
  runs in CI's harness job and in `macos_harnesses.sh` before a push.
  Shown: a fixture tree with one missing harness and one missing tool
  fails by name (red before the function existed); on `main`'s tree as of
  d3e9566 the check names `windows-release.yml:93` and `:750`, the two
  lines e8b90ee removed; on `main` at e8b90ee and on the branch it passes;
  a scratch copy of the branch's workflow with one made-up harness line
  fails on that line (since removed).
- *The Display Mode the exit save compares with.* `video.c`'s
  `s_MacSavedFullscreen`, what the exit save takes the ini to hold, was set
  when the save was armed and by the exit save only, though an ordinary
  save (`portIniWriteStrs`: Port Options, the console) also writes
  `[display] fullscreen`. Started windowed, the green button in, an option
  saved (the ini now `fullscreen`), the green button out and a quit wrote
  nothing, and the game came back fullscreen; with Exclusive in the ini
  and the row set to Borderless, the stale "saved is exclusive" guard kept
  the windowed mode from being saved. `portIniWriteStrs` now sets it from
  what an ordinary save writes, through
  `portMacIniDisplayModeWritten` (`port_macos.c`, no AppKit): the value a
  `[display]` save writes for `fullscreen`, or `NULL`. The exit save's
  block moved above `portIniWriteStrs` unchanged, so the variable is
  declared before the hook. `test_macos_display_mode.c` gains three tests
  of the function and the two sequences above as a stand-in for
  `video.c`'s variable (the green button cannot be pressed in a hidden
  run): both red against a stand-in that saw no save, then green.
- *A bundled game whose player's folder cannot be named.* When
  `portMacBundledRoot` returns 0 for a bundled game (no home, or the
  folder's path does not fit or the system gives none), the game still
  plays from the executable's folder in the bundle, and now logs one line
  saying so: `ge: root: could not name the player's folder (CAUSE); using
  FOLDER`. No box, no refusal (the controller's ruling).
  `portMacPlayerFolder`'s comment names its third 0 return, the system
  giving no path.
- *Two platform cases* (`macos_platform_settings_cases.py`, both run
  without the ROM even when the check has one, unit-tested on fake logs):
  (l) a HOME holding a file named `Library`: the game logs `ge: root:
  could not make <the player's folder>/: Not a directory`, stops at the
  no-ROM exit (status 3), says it made nothing, and HOME and the folder
  beside the executable hold nothing new; (m) a HOME too long for the
  player's folder to fit: the line above, naming the bundle's
  `Contents/MacOS/`, which is the root, status 3, and nothing made under
  HOME. The check runs 13 cases on the branch with the ROM (10 on `main`)
  and 7 without it on both. Neither case looks in the owner's own home,
  which no check may read. *Open item for the owner (not changed here):*
  in case (l) the no-ROM message asks for the ROM in `<the player's
  folder>/Data`, a folder that cannot exist while `Library` is a file.
- *Smaller ones.* `portMacSeedDefaults`' failed copy is tested (the root's
  `Data` a file: -1 with `ENOTDIR`, the three files before it kept; red
  against a copy that went on past the failure); the default-file tests
  moved from `test_macos_host.c`, which the new test took past the
  628-line limit, into `test_macos_defaults.c`, which
  `test_macos_host.sh` builds and runs. `portMacStayOutOfDock`'s comment
  says what an immutable info dictionary would do (no fallback: a hidden
  run with a Dock icon) and that the platform check's `lsappinfo` watch is
  the guard. `portBuildPlatform`'s comment says that `__APPLE__` with
  `__MACH__` is true on iOS and tvOS too, which it names "macOS" until the
  Apple TV plan names them. In `port_macos.h` the system fullscreen
  comment sits on `portMacWindowToggleFullScreen`, and two long comment
  lines there and in `test_macos_panel.c` are wrapped. Task 10's record
  above says what the code does rather than its fix rounds.

Checks for this pass (the Main and Branch halves together, in the
worktree): `tc.sh video` `427 files compiled, 0
failed`, `OK: 33 narrowings in 19 files, all allowed`; the headless build
`OK: 705 weak references, 0 strong` and its gate `393 files compiled, 0
failed`; `test_macos_host.sh` `PASS (64-bit)`; `macos_harnesses.sh` `53
passed, 2 skipped by name, 0 failed`; `tc.sh platform` `macos_platform: OK
(13 checks)`; the headless `--no-rom` check `OK (7 checks)`;
`test_macos_platform.py` 25 tests, `test_macos_platform_cases.py` 54,
`test_macos_platform_settings_cases.py` 21 and
`test_macos_platform_strict_cases.py` 6, all OK; `test_harness_widths.sh`
`PASS`; `fork_inventory.py` and `whats_new.py` exit 0;
`bright-builds-check.ts all` `findings=0`.

*Task 11, the guide, the rules and the hand-over (2026-12-06,
documentation only).* [The macOS guide](../scripts/port/macos.md) gains
"Platform features": which half is where, the root's three cases and the
log lines for a folder made, not made or not named, the first run's
defaults, the messages, the stand-in bundle, the platform check with its
13 cases in a table (13 on the branch with the ROM, 10 on `main`, 7
without the ROM), the test hooks, and what a visible check needs; its
"What it lacks so far" now names what the macOS build lacks after
MAC-003. [The 64-bit rules](../scripts/port/native_64bit_rules.md)'
macOS sections gain the rules a later session keeps: the
`port_macos*.c` files; no automated run touches the player's folder or
the icon cache, and every run gives `GE_DATA_ROOT` or `HOME` and
`GE_ICON_CACHE_DIR` folders of its own; a new file in the root joins
`portMacSeedDefaults`, the stand-in bundle's list and the packager's; a
child process is hidden and out of the Dock before its first run and the
`lsappinfo` watch stays; a branch-only workflow line stays on the
branch; a commit for `main` from the worktree takes only its uncommitted
hunks; a box or panel is checked by a person with real mouse movement in
a window and in fullscreen; AppKit messages go through the panel file's
type-checked table, on the main thread.
[MAC-003's plan](../scripts/port/macos_mac_003.md) has its status (Ready
for the laptop), the owner's list (Task 11, Step 4, about 20 minutes with
the stand-in bundle, items 2 to 6 from the branch's build), the
hand-over to the laptop (its steps, four checks on Windows and in WSL,
and the table of strict-tier files confirmed against `git diff --stat
main macos/strict -- port/fast3d`: eight files) and the open items it
leaves with the owner. [The macOS plan](../scripts/port/macos_plan.md)'s
status row says Ready for the laptop, and its "Package" section has what
MAC-004 inherits. Checks, in the worktree: `fork_inventory.py` and
`whats_new.py` exit 0, `bright-builds-check.ts all` `findings=0`,
`test_harness_widths.sh` `PASS`; every relative link added to the guide,
the rules and the two plans names a file that exists.
*The whole check at the tip* (Task 11, Steps 1 and 2; 2026-12-06, 02:59
to 05:11, one after another on the Mac with nothing shown; `macos/strict`
at 3b5cc78, which holds `main` e89e739, the commit the Linux reference
trees were built from in the checkout). On the Mac, the branch's tree:
the video build with `OK: 702 weak references, 0 strong`, the gate (`427
files compiled, 0 failed`) and `OK: 33 narrowings in 19 files, all
allowed`; `macos_platform: OK (13 checks)` with the ROM from a work
folder whose path has a space, and `OK (7 checks)` with `--no-rom` on
the headless build; the 20 missions `PASS`; the headless build ran 600
frames and `macos_harnesses: 53 passed, 2 skipped by name, 0 failed`;
the play sets hidden, `OK: 119 of 119 cases` in 15 min 48 s, `OK: 319
pool and stage pairs within budget`, and both sound captures with
signal. The comparison build against aarch64 Linux, both run twice and
agreeing with themselves (`OK: 38 of 38 cases agree with themselves`
four times): under the default profile and under `--profile all`, `sim`
38, `gfx` 38 and `snd` 24 streams identical, none as recorded. *The
sanitizer build* (`build/mac/san-video`, AddressSanitizer without leak
detection and UndefinedBehaviorSanitizer stopping at the first report):
the platform check `OK (13 checks)` and the 20 missions `PASS`, and no
file of either run holds a sanitizer report. *The late-load audit* of
Dam and Runway (original textures, hidden): no shader compiled during
play and no kind of late load MAC-002 did not record (rooms, models,
textures, uploads); Runway no frame over the 4 ms budget, Dam one, as in
MAC-002's audit and at the same place (the frame the tour enters a room,
tick 544: 7.1 ms of a 14.1 ms frame here, 4.0 of 8.8 then; 1,542 late
events in Dam, 379 in Runway). *Linux, at `main` e89e739:* the x86_64
gate (`391` and `434 files compiled, 0 failed`, `0 narrowings`, `3
unprototyped calls in 3 files, all allowed`), the aarch64 headless boot
(600 frames), the play sets `OK: 117 of 117 cases` on aarch64 with video
(45 min) and on x86_64 headless (17 min), and the headless comparison
sets of the two, `sim` 38 streams identical. *The Windows program*
(`compare_win32.py commits e89e739 macos/strict`): different, as Tasks 8
and 9 say and no further. Of the two builds' 400 objects six differ:
`about.cpp.obj` in `_portAboutOpen` alone (the platform line) and
`port_whats_new.c.obj` in the list and the four functions that hold its
length (the branch's four lines of 2026-12-06 in `WHATS_NEW.md`);
`gfx_sdl2.cpp.obj`, `save_transfer.cpp.obj`, `weapon_worker.cpp.obj` and
`enhanced_fonts_http.cpp.obj` have the same code and the same non-debug
bytes, only debug line information differing. CI on `main` at e89e739:
its three workflows succeeded (the Windows builds and provenance with
the harness and macOS jobs that had failed at d3e9566, the browser build,
the standards checks). Not part of this check, and still owed: the
gallery's regeneration and the landing (the laptop), and the owner's
list.

**The laptop's session for MAC-003 (2026-12-06).** The hand-over's list
in [MAC-003's plan](../scripts/port/macos_mac_003.md) (Task 11), at the
branch's tip da2a1a2, which held `main` as it then was (d6ce6ec), on the
owner's Windows laptop as on 2026-12-05: a linked worktree, and the
32-bit Windows build from the worktree's own `build_win`
(`worktree_build.py`), with no game running.

- *The gallery.* `hand_gallery.py generate` with that executable: 108
  cases verified in each of two passes, 38 icons, `Changed image cells:
  0`, and `verify` passes. Only the manifest's two fingerprints and the
  page's copy of them changed, so there was no image to review.
- *No benchmark,* as the hand-over says, confirmed against `git diff main
  macos/strict -- port/fast3d` before landing: every line `gfx_sdl2.cpp`
  gains is inside `#ifdef __APPLE__`, `about.cpp`'s line runs when the
  dialog opens, and the other six files change macOS or Linux code. For
  the same reason no late-load audit was run: no build but macOS loads
  anything it did not.
- *The hand-over's check 1, About on Windows: made.* The real dialog,
  opened by `GE_ABOUT=1` in a run folder of its own and read through UI
  Automation, has `Platform: Windows i686` on the line after `Builder:
  Local build - no CI attestation`, with the other lines in the order
  they had. The executable holds the four What's New lines of
  2026-12-06 (found in its bytes; the What's New page was not opened).
- *Check 2, Linux's Export with a real zenity: in part.* WSL 2 with
  Ubuntu 24.04.1, WSLg and zenity 4.0.1. `posix_dialog.cpp`, compiled in
  the x86_64 container with a scratch caller, was given the game's own
  three argument lists (the export chooser, the import chooser and the
  Replace question) with `--timeout=3` added. Each started, zenity closed
  itself (exit 5), and `run` returned 3.9 to 4.1 s after it was called,
  having pumped about 80 times; a list with an option zenity does not
  have came back with exit 255 in 0.02 s, so an argument zenity 4 refused
  would have shown. zenity 4.0.1 says `--confirm-overwrite` is deprecated
  and ignored, as it did before this branch. `test_posix_dialog.sh` (the
  fake tools) passes with 12 cases at both widths in the container. *Not
  made:* the game itself under WSL with a name typed and a file chosen
  (the second question and its No, a plain Export's message, an Import).
  Those need a person at the dialogs.
- *Check 3, the Application and Windows keys' names on Windows: answered,
  without a key pressed.* A scratch program with the game's `SDL2.dll`
  (2.30.11) printed SDL's names before and after
  `SDL_Init(SDL_INIT_VIDEO)`:

  | scancode | before video | after video |
  |---|---|---|
  | 101, the Application key | `Application` | `Menu` |
  | 118, SDL's separate Menu key | `Menu` | `Menu` |
  | 227 and 231, the Windows keys | `Left GUI`, `Right GUI` | `Left Windows`, `Right Windows` |

  Before video `Menu` reads as 118 and `Left Windows` as no key; after
  it `Menu` reads as 101, and `Application`, `Left GUI` and `Right GUI`
  as no key. The game names a bind after its video has started and reads
  `Data/Devices/kbm.gedevice` before (`videoLoadConfig`). A run of the
  game from a folder of its own, with `dpad_up=Left Windows`,
  `dpad_down=Right Windows` and `l=Menu` written into that file, logged
  `ge: midas.ini: unknown key name "Left Windows" for dpad_up`, the same
  for `Right Windows`, and nothing for `Menu`. **So on Windows a bind to
  a Windows key is lost at the next start, with that log line, and a
  bind to the Application key is written as `Menu` and comes back as
  scancode 118, a key no PC keyboard sends: lost without a word.** A Mac
  reads a Windows file's `Menu` the same way, as Task 10's record
  guessed. Both are the Windows build as it was before this branch (the
  order of the read and the video's start is `main`'s), and reading the
  names changes a shipped build, so it was left with the owner beside
  decision 4's other direction. *The owner asked for the fix the same
  day: FORK-122 makes the Windows build read its own names; a Mac's
  reading of a Windows file's `Menu` is as it was (until 2026-12-07,
  when FORK-122's table became every build's).* Not done: the two
  keys were not pressed
  on the bind screen; that Windows' SDL gives them scancodes 101 and 227
  is SDL's own table.
- *Check 4, the window's place on Windows: at SDL's level only.* A
  scratch program with the same `SDL2.dll` made
  `gfx_sdl_set_dimensions`' two calls. A new size with a new place sends
  `SIZE_CHANGED`, and the window then reads the new size and the new
  place; that event is where the game remembers the window's geometry.
  A new place at an unchanged size sends neither `MOVED` nor
  `SIZE_CHANGED`, as on macOS. Leaving desktop fullscreen sends `MOVED`
  and `SIZE_CHANGED` with the place from before it. So another
  Resolution is remembered on Windows, and only a place the game sets
  without changing the size could go stale there. *Not made:* the game's
  own Video page, Alt-Enter and the place `midas.ini` saves were not
  looked at; nothing was checked on Linux.
- *64-bit and harnesses, at the tip, in the x86_64 container:* the gate
  `391`, `434` and `432 files compiled, 0 failed` (gate, gate-video,
  gate-mingw), `OK: 0 narrowings in 0 files, all allowed`, `OK: 3
  unprototyped calls in 3 files, all allowed`, `OK: 121 pointer-only
  types`; `test_http_transport.sh` and `test_build_arch.sh` pass at both
  widths, and `test_macos_platform_strict_cases.py` runs its 6 tests. On
  the host: `OK: 24 truncating casts in 11 files, all allowed` and `OK:
  1661 sites, all reviewed`.
- *The landing.* The gallery's commit was made on the branch, and `main`
  was fast-forwarded to the branch and pushed. Nothing was installed into
  the main checkout's `build_win`. The scratch programs, the run folders
  and the gate's trees were deleted. A Mac session's rebuild of `main`
  and its platform check there, and the owner's list, are what remain.

**The Mac's check on `main` for MAC-003 (2026-12-06).** The hand-over's
last step for a session on the Mac, at dbd9978: the commit the laptop
landed (0ab6e43, the branch's tip with the regenerated gallery) and the
laptop's fix for Windows' own key names on top of it (FORK-122, whose
edit to `port/src/video.c` is inside `_WIN32`). The checkout was
fast-forwarded and both macOS trees rebuilt there, everything hidden:
the video tree `OK: 702 weak references, 0 strong`, `428 files compiled,
0 failed` and `OK: 33 narrowings in 19 files, all allowed`; the headless
tree `OK: 705 weak references, 0 strong`, `394 files compiled, 0 failed`,
600 frames run; `test_macos_host: PASS (64-bit)` and `macos_harnesses:
54 passed, 2 skipped by name, 0 failed` (one more than at the branch's
tip: FORK-122's `test_key_names.sh`); the platform tool's four unit test
files `OK`; `macos_platform: OK (13 checks)` with the ROM, cases (a) to
(m), from a work folder whose path has a space, which is the first time
(h) to (j) ran from `main`'s tree, and `OK (7 checks)` with `--no-rom` on
the headless build; the 20 missions `PASS`; `OK: 24 truncating casts in
11 files, all allowed`. `hand_gallery.py verify`: 108 matrix cells and 38
icons verified. `fork_inventory.py`, `whats_new.py` and
`test_harness_widths.sh` pass, the last now with the branch's two
harness lines on `main` beside the files they run. CI on `main` had
succeeded at 0ab6e43 and at dbd9978 in all three workflows.
`macos/strict` was fast-forwarded to `main`: nothing is left on it that
`main` lacks. Not run again here: the play sets, the comparison with
Linux and the sanitizer build, which passed at the branch's tip
(3b5cc78) and whose sources the landing did not change apart from
FORK-122's Windows-only lines. Still owed: the owner's list.

**The wheel with Shift held (2026-12-07).** From the owner's list: the
weapon could not be changed while the Walk key was held. The default
binds are Mouse Wheel Up and Down for the weapon and Left Shift for Walk
(`port/src/joy_port.c`), and the one place the wheel reaches the binds,
`SDL_MOUSEWHEEL` in `port/src/input_pc.c`, read `wheel.y` alone. On a Mac
a Shift key turns the wheel sideways before the game sees it. Measured
on macOS 27 with a scratch program that builds a one-line scroll event in
memory (nothing posted, no window) and reads it as an `NSEvent`: without
a modifier `deltaX 0, deltaY +1` (and `-1` down); with the Shift flag
`deltaX +1, deltaY 0` (and `-1, 0`). SDL 2.32.10's
`Cocoa_HandleMouseWheel` sends `x = -deltaX`, `y = deltaY` and looks at
no modifier, so the game got `wheel.y` 0 and counted no notch. Now, on
macOS only, `input_pc.c` gives the event's `x`, `y` and whether a Shift
key is held (`SDL_GetModState`) to `portMacWheelNotches`
(`port/src/port_macos.c`, `port/include/port_macos.h`): `y` as it is, and
`-x` when `y` is 0 and Shift is held. Everything the wheel does goes
through that one call (`videoMouseWheel`: the binds, the sniper zoom's
notches, the menus' steps), so each gets the notch. Accepted with it: a
wheel tilted, or a trackpad swiped, sideways while Shift is held reads
as up or down; nothing in the game reads sideways scrolling. Other
platforms compile the line they had: `unifdef -U__APPLE__` gives the
same text of `input_pc.c` before and after, and `compare_win32.py
commits HEAD WORKTREE` says `identical in loaded code and data; .buildid
differs`. `scripts/port/test_macos_wheel.c`, built and run by
`test_macos_host.sh`, has five tests of the rule; with the function
still returning `y` it failed at `portMacWheelNotches(-1, 0, 1) == 1`,
and passes now. Checks, all hidden, in the checkout: the video tree `OK:
702 weak references, 0 strong`, `428 files compiled, 0 failed`, `OK: 33
narrowings in 19 files, all allowed`; the headless tree 600 frames run;
`macos_harnesses: 54 passed, 2 skipped by name, 0 failed`;
`macos_platform: OK (13 checks)` and `OK (7 checks)` with `--no-rom`;
the x86_64 gate `392` and `435 files compiled, 0 failed`, `OK: 3
unprototyped calls in 3 files, all allowed`; `OK: 24 truncating casts in
11 files, all allowed`; `0 defect lines`. `hand_gallery.py verify
--allow-pending`: `Gallery pending: strict inputs fresh; deferred inputs
changed since the last render` (`input_pc.c` is a deferred input; this
Mac cannot render the gallery). Not checked: the game with a real wheel
and Shift held, which no hidden run can do; the owner tries it. No
What's New line: the macOS build is not shipped.

**MAC-003 done (2026-12-07).** The owner tested the stand-in bundle at
the Mac from the owner's list (MAC-003's plan, Task 11, Step 4) and
reported that almost everything was tested and worked, with one fault,
the wheel with Shift held, which the paragraph above records and 798c7a8
fixes. Asked which items were skipped or differed, the owner answered
that all was fine and to mark the milestone Done.
[The macOS plan](../scripts/port/macos_plan.md)'s MAC-003 row and
[MAC-003's plan](../scripts/port/macos_mac_003.md) say Done from this
day, and [the guide](../scripts/port/macos.md) no longer says that a Mac
has yet to check `main` with the strict-tier half (it did on
2026-12-06). Not recorded: the list's items one by one, and a retry of
the wheel after the fix. The open items at the end of MAC-003's plan
stay with the owner. Documentation only; nothing was built or run for
this.

**The icon worker's sound (2026-12-07).** After the list the owner
reported Dam's music and a gun being cocked over the Legal screen on a
first start, not on the next. It was the weapon icon worker, heard on
every platform's code but found on the Mac; FORK-019, "The worker is
silent", has the cause and the rule (`port/src/audio_pc.c`: a process
with `GE_ICON_WORKER` set opens SDL's dummy sound driver). The platform
check gained case (n) for it in `macos_platform_strict_cases.py`, with
four unit tests of how it reads the log, and `macos_platform.py` now
orders its cases by letter. Checks in the checkout, all hidden and with
the dummy or the file-writing sound driver, so that nothing was played:
case (n) alone `FAIL` before the change and `PASS` after; the video tree
`OK: 702 weak references, 0 strong`, `428 files compiled, 0 failed`,
`OK: 33 narrowings in 19 files, all allowed`; the headless tree 600
frames run; `macos_harnesses: 54 passed, 2 skipped by name, 0 failed`;
`macos_platform: OK (14 checks)` with the ROM, (h) and (i) among them
preparing the icons with the real worker, and `OK (7 checks)` with
`--no-rom`; the x86_64 gate `392` and `435 files compiled, 0 failed`,
`OK: 3 unprototyped calls in 3 files, all allowed`; `OK: 24 truncating
casts in 11 files, all allowed`; `0 defect lines`. `compare_win32.py
commits HEAD WORKTREE` says the Windows program differs, as it must: of
its 401 objects two differ, `audio_pc.c.obj` (the rule, and an import of
`SDL_setenv`) and `port_whats_new.c.obj` (the day's line). No Windows or
Linux game was run with it. Not checked by ear: a first start on the Mac
with an empty icon cache.

**One commit waits on `macos/strict` (2026-12-07).** The side finding of
the paragraph above's fix, that a Linux or macOS game keeps no
`last-preparation.log`, is fixed on the branch in 99cc8ea
(`port/fast3d/weapon_worker.cpp`, strict tier; FORK-019 and this entry's
branch section have it, on the branch). `main` gets it when a laptop
session regenerates the gallery and lands the branch;
[the macOS plan](../scripts/port/macos_plan.md), "Needed from the
owner", says how. Until then `main`'s platform check has case (h)
without the log's requirement, and passes as it is. *Landed on
2026-12-07 ("The laptop's session for 99cc8ea" below): `main` has the
fix and case (h)'s requirement.*

**MAC-004 planned (2026-12-07).**
[Its plan](../scripts/port/macos_mac_004.md), for the app bundle and the
packager, was written at `main` 2c1eed9; nothing is built and no source
changed. The owner accepted its six recommendations the same day
("Accept all six") and chose the bundle identifier,
`io.github.prizz.iron-sights`. It has eight tasks
and no strict-tier file, and ends with six decisions (the bundle
identifier; which SDL2 is pinned; SDL2 as a library in the bundle; the
oldest macOS built for; a box in place of playing from inside the
bundle; CI's unsigned image kept as a workflow artifact). Measured for
it on the owner's Mac, in a scratch folder outside the repository since
deleted, every game run hidden with a `HOME` of its own and nothing
shown: `otool -L` of the video game names five system libraries and
Homebrew's SDL2 2.32.10 by its absolute path; the game's `minos` is
27.2, the building Mac's, and scratch trees with
`-DCMAKE_OSX_DEPLOYMENT_TARGET=11.0` and `26.0` build (431 steps in
6 s, `OK: 702 weak references, 0 strong`), the first running Dam for 300
frames; the game holds 421 debug-map paths of the build tree, which
`strip -S` removes, and 6 source paths under the builder's home, which
`-ffile-prefix-map` removes; the stand-in bundle with SDL2 copied to
`Contents/Frameworks` and the game's reference rewritten is killed at
start (status 137) until the library and the bundle are signed again,
and then, with an `Info.plist` and an ad hoc signature, plays 300 frames
with its data in a player's folder whose path has a space and an
accent, writes nothing in the bundle and leaves no defaults domain in
the real home; the same bundle given platform case (m)'s home plays
from `Contents/MacOS/`, leaves `midas.ini`, a save and a shader list
there, and then fails `codesign --verify --deep --strict` (`a sealed
resource is missing or invalid`); an `.icns` written by hand as ten PNG
entries is read back by `iconutil`; `hdiutil create -srcfolder` writes
a 3.4 MB image in 4 s on which the bundle verifies and from which,
attached read-only, the game plays, while `hdiutil makehybrid` gives
every file a `com.apple.FinderInfo` attribute that makes `codesign`
refuse the bundle. Not measured: building SDL2 from its source archive
(it needs a download), a hidden run of a bundle whose `Info.plist` has
no `LSUIElement`, and anything a person must open. Both scratch builds
printed one compiler warning that is not this plan's
(`port/src/port_mission_record_card.c:344`, a null character in a
character literal).

**MAC-004 Task 1 (2026-12-07): one macOS for every tree, and the release
tree.** `CMakeLists.txt` sets `GE_MACOS_DEPLOYMENT_TARGET` to 26.0 before
`project()` and, on a Mac host without a toolchain file, puts it in an empty
`CMAKE_OSX_DEPLOYMENT_TARGET` (forced, so a tree configured before the line
takes it); a non-empty `-D` or `MACOSX_DEPLOYMENT_TARGET` still wins. Every
macOS tree is so built for the oldest macOS a check runs on (GitHub's
`macos-26` runner) instead of the building Mac's own (it had been `minos
27.2`). Windows, Linux and the browser read nothing of it. The new
[`macos_build.py`](../scripts/port/macos_build.py) builds the release tree
the package is made from: SDL2 2.32.10 from its source archive, refused
unless its SHA-256 is `5f5993c5...a5165` (the digest GitHub shows for the
release's file), built shared for arm64 at the target with an absolute
install name, and the game against it (`GE_VIDEO=ON`,
`GE_ROMDATA_FALLBACK=OFF`), both with `-ffile-prefix-map` of their source
folders; then `dsymutil` into `symbols/IronSights.dSYM`, SDL's licence as
`SDL2-LICENSE.txt` and `macos-build.json` (versions, hashes, compiler,
Xcode, SDK, target; the prefix relative to the repository).
`test_macos_build.py` (11 tests, also in CI's tests job) checks the target
read from `CMakeLists.txt`, both argument lists, the pin and a changed
archive refused. Measured: SDL2 builds in 17 to 24 s with 36 warnings in its
own sources (deprecations and variable-length arrays), one
`libSDL2-2.0.0.dylib`, arm64, `minos 26.0`, linking only `/usr/lib` and
`/System/Library`, no path of the tree in its strings; the release game is
`minos 26.0`, prints `OK: 702 weak references, 0 strong` and FORK-093's
known linker alignment warning, has no `/Users/` string, and its dSYM's
UUID is the game's. Checks, at the tree holding Tasks 1 and 3 before either
was committed (the comparison at Task 1 alone): `build/mac/headless` and
`build/mac/video` rebuilt whole (the flag changed for every object) at
`minos 26.0` with only the
`port_mission_record_card.c:344` warning noted below, links `OK: 705` and
`OK: 702 ... 0 strong`; the video gate `428 files compiled, 0 failed` and
`OK: 33 narrowings in 19 files, all allowed`; the headless boot `OK: ran
600 frames`; `macos_harnesses: 54 passed, 2 skipped by name, 0 failed`;
`macos_no_rom: OK (exit 3, ...)`; the comparison build against aarch64
Linux, each `OK: 38 of 38 cases agree with themselves`, then `sim` and
`gfx` `38 identical` and `snd` `24 identical`, no line added to the
expected file; the Linux gate in the aarch64 container, `392` and `435
files compiled, 0 failed`, `OK: 0 narrowings`, `OK: 3 unprototyped calls
in 3 files, all allowed`; on the release tree, hidden, the 20 missions with
pictures (20 `PASS`), the play sets with pictures and sound (`OK: 119 of
119 cases`, `OK: 319 pool and stage pairs within budget`, two recordings
of 27.77 s), `macos_platform: OK (14 checks)`, and one run under Xcode's
Main Thread Checker with `GE_WINDOW_EXERCISE=480`, its data in a folder
of its own: no `Main Thread Checker:` line, and it ended at its frame limit
of 7,200; `compare_win32.py commits main WORKTREE`: `identical in loaded
code and data; .buildid differs`. What only a person sees with this SDL2
(the pointer, the green button, a panel) is on the owner's list (Task 8).

**MAC-004 Task 2 (2026-12-07): the icon.** `make_brand_art.py` writes
`port/mac/IronSights.icns`, which Task 4's bundle names: the generator's
desktop art (its tab art at 48 px and below) on a tile of 824 of 1024 px
with a 185 px corner radius, centred on a transparent square as Apple's icon
grid has it. The generator writes the container itself, so any platform can
regenerate it: ten entries, `ic07` to `ic14` as PNG and `ic04` and `ic05`
(16 and 32 px) in Apple's packed `ARGB` form. The plan's measurement had
used PNG in `icp4` and `icp5`, which `iconutil` reads back as coloured
noise; the plan now says so. FORK-059 has the generator's side. Checks:
`test_steam_art.py` (33 tests, one reading the ten entries and their
sizes); with Pillow 13.0.0 in a virtual environment under `build/mac`, every
earlier output regenerated byte for byte; `iconutil -c iconset` writes ten
images, 1024 px at the largest, the eight PNG ones identical to the
generator's pixels and the two packed ones differing only where partly
transparent. The Dock and Finder are the owner's (Task 8).

**MAC-004 Task 3 (2026-12-07): a bundled game never plays from inside its
bundle.** A bundled game given no absolute `GE_DATA_ROOT` whose player's
folder cannot be named (no home, or a path that does not fit) or made now
stops before it writes anything: `portInitRootDir` (`port/src/main.c`)
logs today's `ge: root: could not make <path>: <reason>` or `ge: root:
could not name the player's folder (<cause>)` (no longer `; using
<folder>`), then `ge: root: not playing from inside the application`,
shows one box, "Iron Sights cannot keep its settings and saves in
<folder>: <cause>." with one button, Quit (Return's default), and exits
with status 4. Until now it played from the bundle's `Contents/MacOS/` and
left `midas.ini`, a save and the shader list there, breaking the bundle's
seal, or, with a folder it could not make, wrote nowhere; and its no-ROM
box asked for a ROM in a folder that could not exist (MAC-003's open item,
closed). The decision is `portMacRootRefused` in `port_macos_data.c`; the
box is `portShowErrorBoxChoice` with no choice, which now shows Quit alone
(`video.c`, macOS only). `GE_NOMSGBOX` and `GE_FRAMES` skip the box. A bare
executable, and any run with `GE_DATA_ROOT`, are as before. The platform
check's cases (l) and (m) now run with the ROM when the check has it, so
that a game that played on is seen, and require status 4, the new line,
no root, nothing added to the bundle and nothing made in `HOME`. Checks:
`test_macos_host.sh` (two new tests: every combination of bundled, root
given, named and made) passes; cases (l) and (m) against the release tree
built before the change fail, the old game exiting 0 and adding six files
under `Contents/MacOS/` (`midas.ini`, `Data/Saves/eeprom.bin`,
`Data/shaders.txt` and their folders); after it, `macos_platform: OK (14
checks)` on `build/mac/video` with the ROM and `OK (7 checks)` with
`--no-rom`; `test_macos_platform_settings_cases.py` (25 tests); and the
task check in Task 1's paragraph. Not seen yet: the box itself, which
waits for a click no automated run may give; it is on the owner's list
(the plan's Task 8, item 8).

**MAC-004 Task 4 (2026-12-07): the bundle.**
[`package_macos.py`](../scripts/port/package_macos.py) `--build
build/mac/release --output build/mac/dist` makes `Iron Sights.app` from
the release tree and nothing else. It refuses an existing bundle and a
tree that is not a release tree: `package_linux.py`'s refusals by cache
option (comparison, Pose Lab, sanitizer, oracle, headless, compiled-in
assets, no video), a game that is not arm64 alone, a `build-info.json`
not naming `aarch64`, no `macos-build.json`, a game that does not link the
SDL2 that file records or a library whose hash differs (Homebrew's is so
refused), and a `minos` other than the target. The bundle holds exactly
the 15 files of `package_macos_checks.bundle_sources()`: `Info.plist`, the
game stripped with `strip -S` (its symbols stay in the tree's dSYM), the
pinned SDL2 in `Frameworks`, and in `Resources` the icon, the four
defaults `portMacSeedDefaults` copies, the four notices the Linux packages
carry, `build-info.json` and the packager's `build-inputs.json`; then
`_CodeSignature`. Both Mach-O files are pointed at
`@executable_path/../Frameworks/libSDL2-2.0.0.dylib` and signed ad hoc,
the library first and the bundle last (`--identifier
io.github.prizz.iron-sights`); nothing touches the bundle after that.
`Info.plist` has the identifier, the build number as both versions,
`LSMinimumSystemVersion` 26.0, the action games category,
`NSHighResolutionCapable`, `NSPrincipalClass` and one reason for the
Desktop, Documents and Downloads folders, and no `LSUIElement`.
[`package_macos_checks.py`](../scripts/port/package_macos_checks.py)'s
`bundle_problems` names each fault: the file list, architecture, an
`LC_RPATH`, `minos`, a link outside `/usr/lib`, `/System/Library` and the
bundled library, `/Users/` or the source root in the strings, the plist
key by key, the icon or a default changed, `codesign --verify --deep
--strict`, and a signature that is not ad hoc for the identifier.
`scripts/port/macos/START-HERE.txt` is the note Task 5 puts beside the
app. Checks: `test_package_macos.py` (24 tests, also in CI's tests job);
the bundle from `build/mac/release` (7.6 MB) with no problem; on copies, a
file added under `Resources`, a file made in `MacOS` and a default changed
after signing each named, with the broken seal; the video tree refused
(no `macos-build.json`, and with the release tree's record, for linking
another SDL2). Its first run, announced, hidden, with its own `HOME` and
the ROM: status 0, at its frame limit, listed by `lsappinfo` only as
`UIElement`, its data in that `HOME`, no domain, preferences file or saved
state added to the real home's, and the bundle verifying afterwards.

**MAC-004 Task 5 (2026-12-07): the disk image.** After the bundle,
`package_macos.py` stages it (`ditto`), a link `Applications` to
`/Applications` and `START-HERE.txt`, and writes
`Iron-Sights-macos-arm64.dmg` with `hdiutil create -volname "Iron Sights"
-srcfolder ... -fs HFS+ -format UDZO -imagekey zlib-level=9`, within 600 s,
saying first that `hdiutil` mounts a volume of that name, unlisted, for a
few seconds. Never `makehybrid` (a test reads both tools' code for it).
Beside the image it writes `SHA256SUMS-macos-arm64.txt`,
`macos-arm64-build-info.json` and `macos-arm64-build-inputs.json` (the
bundle's record with `signature: adhoc` and the image's format); no
`package.txt`, macOS having no updater (UPD-005 Task 4 later put one in the
bundle, [FORK-095](FORK-095.md)). It then runs `image_problems`:
`hdiutil verify`, the image attached `-nobrowse -readonly` under the
output's `image check` folder, its three entries and the link's target,
the note's bytes, `bundle_problems` of the app on the image, and a detach
in every case (forced the second time, naming the mount point if it
stays). Since UPD-005 it also holds the update archive beside the image to
that app, and the sums file to a right line for the image and for the
archive ([FORK-095](FORK-095.md)). Checks:
`test_package_macos.py` (30 tests: the `hdiutil create`
arguments, no `makehybrid` or `convert`, the sums text, the entries read
from a folder, an extra entry, a missing one and a wrong link named); the
image from `build/mac/release`, 3.2 MB in about 9 s for bundle and image,
`image_problems` empty and `hdiutil info` naming nothing attached
afterwards; and the same while that image was attached, read-only, under
a scratch folder: the new image was written and checked. On macOS 27.2
`hdiutil create`, `attach` and `detach` each print a deprecation notice
naming `diskutil image`; they still work.

**MAC-004 Task 6 (2026-12-07): the package check.** `package_macos.py
check IMAGE --rom ROM --work FOLDER` (`--no-rom` for CI) checks the
package as a player gets it, in order: `image_problems`; the image
attached read-only and unlisted under the work folder; from it
`macos_platform.py check --bundle APP --in-place` (cases (a) and (d), the
bundle where it is) and, with the ROM, the 20 missions with pictures run
from the bundle where it is (`audit_buffers.py --mission-smoke ... --video
--in-place`, each mission's temporary folder, `HOME` and icon cache under
`<work>/home of a player/` through `TMPDIR`); the bundle copied out with
`ditto`; the image detached; `macos_platform.py check --bundle` on that
copy; and the real home's traces of the identifier (its defaults domain,
preferences file and saved state) before and after, a new one failing. It
refuses to start when the runners' variables lack one that hides a run, and
ends `package_macos: OK (N checks)` or a FAIL line for each failure. For it,
`macos_platform.py check` takes `--bundle APP` in place of an executable:
each case runs a copy of the bundle made in its folder (`place_bundle` in
`macos_platform_cases.py`, used by every case in place of the stand-in),
case (c), the bare executable, is left out, and with `--in-place` only
cases (a) and (d) run; after a case's runs the bundle must hold the paths
it started with and pass `codesign --verify --deep --strict`.
`audit_buffers.py --mission-smoke --in-place` runs the executable where it
is, unlinked, and gives a bundled game the windowed `midas.ini` in the
player's folder under the mission's `HOME`, where it reads its settings.
Checks: `test_package_macos.py` (36 tests), `test_macos_platform.py` (with
nine new tests: the cases a bundle runs, path changes, where a case's game
is, a stand-in made without a bundle, the options refused), `test_audit_buffers.py` (two new), the cases'
own tests; the check of the image from `build/mac/release` with the ROM,
about 6 minutes: the image, `OK (2 checks)` on the image, 20 `PASS` from it,
`OK (13 checks)` on copies, every copy unchanged and verifying, nothing
added to the real home, `package_macos: OK (6 checks)`; with `--no-rom`, 10
s, `OK (2 checks)` and `OK (6 checks)`, `package_macos: OK (5 checks)`;
nothing left attached; and the stand-in path unchanged, `macos_platform:
OK (14 checks)` on `build/mac/video` with the ROM and `OK (7 checks)`
without.

**MAC-004 Task 7 (2026-12-07): CI.** After its existing steps,
`macos-arm64-tests` restores a cache of `build/mac/deps/downloads` keyed by
`macos_build.py`'s hash, sets `MIDAS_BUILD_TIME_UTC` and
`MIDAS_RELEASE_TAG` as the other release jobs do, builds the release tree
with `macos_build.py`, requires a clean checkout and a `build-info.json`
that says `ci`, not `dirty`, and `aarch64`, saves the cache, packages the
game, runs `package_macos.py check ... --no-rom`, and uploads the image,
its sums and its two JSON files as the artifact
`macos-arm64-package-unsigned`, kept 7 days (decision 6). `publish` is
unchanged: it neither waits for the job nor attaches the image. The tests
job runs `test_macos_build.py` and `test_package_macos.py`. Measured on
GitHub's `macos-26` runner, run 47895673641 for 24bd006: the job passed in
8 min 16 s (5 min 13 s before, at 178b004; the release tree takes 2 min
4 s with SDL2 downloaded, packaging 21 s, the check 11 s), so its
45-minute limit stays. Every no-ROM case ran there, none left to the
Mac: `package_macos: OK (5 checks)`, with the platform cases on the image
`OK (2 checks)` and on a copy `OK (6 checks)`. The artifact
`macos-arm64-package-unsigned` is 3,163,139 bytes. The runs for this
day's earlier commits had the job cancelled by the next push before it
ended.

**MAC-004 Task 8 (2026-12-07): the whole check, the guide and the rules.**
At `main` 24bd006, with the macOS trees `video`, `headless`, `release` and
`cmp-video` and the package deleted first and rebuilt (SDL2's built copy in
`build/mac/deps` kept, its hash checked), in 32 minutes, hidden: the video
tree `OK: 702 weak references, 0 strong`, its gate `428 files compiled, 0
failed`, `OK: 33 narrowings in 19 files, all allowed`; the 20 missions
`PASS`; the headless tree `OK: 705 weak references`, `OK: ran 600
frames`, `macos_harnesses: 54 passed, 2 skipped by name, 0 failed`; the
release tree `macos_platform: OK (14 checks)`; the package built and
`package_macos: OK (6 checks)` with the ROM (platform cases on the image
2, on a copy 13) and `OK (5 checks)` without; the comparison with aarch64
Linux (its tree built incrementally) `38 of 38 cases ran` and agree with
themselves on both, `38 identical` for `sim` and `gfx`, `24 identical` for
`snd`, none as recorded; the Linux gates `392` and `435 files compiled, 0
failed`, narrowing and unprototyped checks OK; `lp64_casts.py check` and
`lp64_overlays.py check --no-defects` OK; and `compare_win32.py` identical
in loaded code and data across 5e0d0f2 to ac4c048 (Task 1), ac4c048 to
4290197 (Task 3) and 4290197 to 24bd006, so for every commit of the plan.
[The macOS guide](../scripts/port/macos.md) gains "The package" (the
three commands, what each prints, the bundle's 15 files and the image's
three entries, what a tool's run of the real bundle must never do), the
stand-in bundle's paragraph no longer waits for the packager, and "What
it lacks so far" names the distribution signature instead of the bundle.
[The 64-bit rules](../scripts/port/native_64bit_rules.md) ("macOS trees
and checks") gain the package's rules: release trees in
`build/mac/release` with `build/mac/deps`; every packaged file on the
packager's list and checked against it; images by `hdiutil create
-srcfolder`, never `makehybrid`; nothing edits a signed bundle; a run of
the real identifier hidden, with its own `HOME`, leaving no defaults
domain. The macOS plan's "Package" notes how MAC-004 decided what MAC-003
left. **MAC-004 is done (2026-12-07):** the owner ran the list (the plan's
Task 8, Step 3) with the image made at 4171955 (build 873) and CI's
downloaded artifact of 24bd006, and reported every item passed; the
image and `build/mac/dist` were then deleted. Item 8, Task 3's box, was seen
by the owner the same day from the stand-in bundle with a home too long
to use: the log named both causes, the one box appeared with one Quit
button, and the game exited with status 4.

**MAC-005 planned (2026-12-07).**
[Its plan](../scripts/port/macos_mac_005.md), for crash reporting, was
written at `main` 8fda5f5; nothing is built and no source changed. The
owner accepted its five recommendations the same day ("Accept all
five"): the `native` backend; one adapter for Linux and macOS; symbols
uploaded from CI on every push to `main`; macro-only path maps in the
release tree, so that the dSYM keeps absolute source paths; and the
crash cases on every CI run. It has six
tasks and no strict-tier file: the pinned SDK built by `macos_build.py`;
one adapter for Linux and macOS (`reporting_linux.c` renamed
`reporting_posix.c`, `MIDAS_LINUX_CRASH` renamed `MIDAS_POSIX_CRASH`);
the SDK and its helper in the bundle; debug files and source context;
`test_sentry_macos.py`'s nine crash cases; and the guide with a list for
the owner. Measured for it on the owner's Mac, with the owner's leave to
fetch sentry-native's source at the pinned commit and sentry-cli
3.8.2's `sentry-cli-Darwin-universal` (SHA-256 `2d1b118f...b77db`, equal
to GitHub's digest for the asset), in `build/mac/sentry` and a scratch
folder, both since deleted, with a loopback receiver and nothing sent to
Sentry: the SDK at `740313523edd` configures with
`SENTRY_BACKEND=native` for macOS and builds its 130 steps with no
warning at `minos 26.0`, `libsentry.dylib` and `sentry-crash` linking
only CoreFoundation, Security and libSystem and opening the system's
`libcurl.4.dylib` at run time; a scratch program with
`reporting_linux.c`'s options, loading the SDK with `dlopen`, exited 139
after writing to address 1, and one 80,335-byte envelope reached the
receiver 0.13 s after the start: `fatal`, signal 11, the callback's
`extra`, no attachment, 395 images, the program's image named by its
`LC_UUID` as it is (`b97a5cd0-...-5ac4e457c7ea`, the dSYM's too) and the
crash frame inside it, but the leaf function's caller missing (the
helper follows frame records); no `sentry-crash` was left after a
healthy run or a crash; signed ad hoc with `-o runtime`, `dlopen`
refused the SDK for "different Team IDs", and with library validation
switched off by entitlement the crash was reported with no other
entitlement. `sentry-cli debug-files check` passes the game's dSYM DWARF
file (UUID `62F1B48C-...-25989EB3D335`, the release game's) and refuses
the `.dSYM` folder; `bundle-sources` on it bundles 314 Xcode headers and
none of the game's files, because MAC-004's `-ffile-prefix-map` leaves
compile units relative (`DW_AT_comp_dir` `build/mac/release`), while a
scratch file built with only `-fmacro-prefix-map` is bundled and its
stripped program names no path of its folder. The macOS plan's
milestone line, decisions and status table record the plan and its
acceptance.

**MAC-005 Task 1 (2026-12-07): the pinned SDK, built for macOS.**
`macos_build.py` checks out sentry-native at the commit
`sentry_config.json` pins, with `sentry_tools.checkout_source` (into
`build/mac/deps/sentry`), and builds it for arm64 at the deployment
target with the native backend, shared, curl opened at run time and
only macro paths mapped (`sentry_configure_args`). It copies
`libsentry.dylib` and `sentry-crash` beside the release game, gives the
library the install name `@executable_path/../Frameworks/libsentry.dylib`
and signs it ad hoc again (`install_name_tool` invalidates the linker's
signature), refuses any other install name, and adds `include/sentry.h`,
`Sentry-LICENSE.txt` and the two files' dSYMs under `symbols/`;
`macos-build.json` gains `sentry_version`, `sentry_commit`,
`sentry_backend` and the two files' SHA-256 values. The game is
configured with `MIDAS_SENTRY_INCLUDE_DIR`, which `sentry.cmake` does
not read on macOS until Task 2. CI's `macos-arm64-tests` caches the
SDK's checkout with SDL2's archive under one key that also hashes
`sentry_config.json`. Checked on the owner's Mac: seven new tests in
`test_macos_build.py` failed first and then passed with the others (18);
the release tree built in 6.8 s of wall time with the game already
built (the SDK's 114 steps with no compiler warning; the one linker
warning, the game's `__DATA,__common` alignment, is MAC-001's); `otool`
shows both files arm64 at `minos 26.0`, with no `LC_RPATH`, linking only
CoreFoundation, Security and libSystem, the library's own name the
bundle's; `codesign -v` passes on the library; each dSYM's UUID is its
file's (`1A85A1E1-...-FBEB564935FF` for the library, `FC75F237-...-
BA90F23AE9D7` for the helper); the SDK's dSYMs keep absolute source
paths. `strings -a` finds no path under the builder's home in either
file or in the game, but `nm -ap` finds 52, 58 and 421 debug-map
(`OSO`) entries naming the build trees, which `strip -S` removes: the
packager strips the game already, and Task 3 strips the SDK's files and
checks with `nm`. `test_sentry_tools.py` and `test_package_macos.py`
pass; `actionlint` reports the workflow's four existing shellcheck
findings and none from this change.

**MAC-005 Task 2 (2026-12-07): one adapter for Linux and macOS.**
`port/crash/reporting_linux.c` is now `port/crash/reporting_posix.c`
(`git mv`), and the macro `MIDAS_LINUX_CRASH` is `MIDAS_POSIX_CRASH` in
`port_crash.h`, `main.c`, `port_options.c`, `port_watchpages.c`,
`front.c` and `sentry.cmake`. The adapter's platform differences are
four functions under "Where the game is": `executablePath`
(`readlink("/proc/self/exe")` on Linux, `portMacExecutablePath` on
macOS), `sdkPath` (`lib/libsentry.so` beside the game on Linux,
`portMacSentryLibrary` on macOS), `handlerPath` (`sentry-crash` beside
the game on both) and `defaultEnvironment` (`macos-release` or
`macos-local` in place of the `linux-` names). The plan said the rename
and the macro would be the only edits other builds compile; that was
wrong for Linux. Linux compiles the four functions, whose Linux
branches do what the inline code did, except that a path too long for
its buffer now leaves reporting off where it was cut short before.
`portMacSentryLibrary` (`port_macos_data.c`, pure, beside
`portMacBundleResources`) writes `<x>.app/Contents/Frameworks/
libsentry.dylib` for a game in a bundle's `Contents/MacOS` and
`<dir>/libsentry.dylib` otherwise, and returns 0 when there is no folder
or the result does not fit; `test_macos_host.c` has four tests for it
(bundle, tree, one byte too small, no folder), which failed first and
then passed. `sentry.cmake` has an `APPLE` branch outside `EMSCRIPTEN`
with the same adapter and macro and none of Linux's GNU linker options
(`--build-id` is now Linux-only); `test_pointer_bits.sh` names the new
file. Checked:
`compare_win32.py commits HEAD WORKTREE` said `identical in loaded code
and data`. In the aarch64 Linux container the gate compiled 392 and 435
files with 0 failed, `narrowing --check` and `unprototyped --check` were
`OK`, the adapter compiled against the SDK's header with
`MIDAS_SENTRY_ENABLED`, and the 64-bit boot ran 600 frames. On the Mac
the headless, video and release trees built with no new warning (the
two each are the existing `-Wnull-character` in
`port_mission_record_card.c` and MAC-001's `__DATA,__common` alignment)
and their link checks said `OK: 705 weak references, 0 strong` (headless)
and `702` (video, release). The video and headless gates compiled 429
and 395 files with 0 failed, `narrowing --check` was `OK` (33 allowed),
the headless boot ran 600 frames, the video mission smoke passed all 20
missions, `macos_harnesses.sh` passed 54 with 2 skipped by name, and
`macos_platform.py check` passed its 14 cases. Run hidden with a
loopback `GE_SENTRY_DSN`, the release game logged `ge: crash reporting
preference=ON active=1`. The game's first crash on macOS, with
`--test-crash-reporting` against the probe's receiver, sent one envelope
in 0.2 s. Its event had `extra` `{stage: -1, menu: -1, frame: 0}`, the
tags `architecture: aarch64` and `build_dirty`, and a synthetic
`SIGSEGV` from the `signalhandler` mechanism. It named the game's image
`macho` by its `LC_UUID` as the debug ID (`29bec379-aa92-3210-8414-
a5c99b5b5897`, the dSYM's UUID by `dwarfdump --uuid`) with two frames
inside it, among 546 images. The game's own `ge: fatal signal 11`
backtrace followed in its standard error (`portCrashHandler`, the SDK's
`crash_signal_handler`, `_sigtramp`, `portCrashTestMode`, `main`), as on
Linux, and the game exited with status 139. `settings_placement.py` and
`settings_reset.py` pass: the Crash Reporting row is in both macOS menus,
and `crash_reporting` stays in `sResetNever`.

**MAC-005 Task 3 (2026-12-07): the bundle carries the reporter.**
`package_macos_checks.bundle_sources()` adds `MacOS/sentry-crash`,
`Frameworks/libsentry.dylib`, `Resources/Sentry-LICENSE.txt` and
`Resources/sentry-build.json`. The last holds the SDK's version, commit,
backend, `aarch64` and the SHA-256 of the two files as signed in the
bundle (`sentry_build_info`, checked by `reporter_record_problems`). The
packager refuses a tree whose two files are not the ones
`macos-build.json` records, or whose `minos` is not the target. It
strips the game and both SDK files with `strip -S`, points the game and
SDL2 at the bundled SDL2, signs the inner code (`SIGNED_INNER`: SDL2,
the SDK, the helper) one file at a time, writes `sentry-build.json`, and
signs the bundle last. The Mach-O checks cover the four files: the SDK
and helper may link nothing from the bundle, the SDK's install name must
be the bundle's, and `debug_map_problems` fails on any `OSO` entry `nm
-ap` finds (`strings -a` misses those, as Task 1 found). `bundle_problems`
verifies each inner file's signature with `codesign --verify --strict`
as well as the bundle's. The platform check's Dock watch
(`own_processes`) counts the helper beside the game with the game and its
icon worker. Checked: the eight new tests in `test_package_macos.py`
(`Reporter`, `ReporterRecord`) and one in `test_macos_platform_cases.py`
failed first and then passed with the rest. The release tree packaged
here had been rebuilt with Task 4's macro-only map, then uncommitted.
Its image is 3,537,991 bytes (3.2 MB before). In the bundle, `nm -ap`
finds no `OSO` entry and `strings -a` no path under the builder's home
in the game, the SDK or the helper, and `codesign --verify --strict
--deep` passes. `package_macos.py check ... --rom` said `package_macos:
OK (6 checks)` in 4 min 29 s: the 20 missions and both platform passes
(2 checks on the image, 13 on a copy) as before. Its 37 game runs all
logged `active=0`, because the `GE_NOINPUT` that every hidden run sets
(`lp64_play_run.host_video_variables`) leaves reporting off. So the
local release tree's compiled-in public DSN reached nothing, and the
helper never ran there. Run by hand against a loopback receiver, the
bundled game reported: one event and exit status 139, the image named
`29bec379-...-a5c99b5b5897` as in the tree (`strip -S` keeps
`LC_UUID`), and two frames inside it. *Corrected in Task 5:* this
paragraph said that no helper ran during play and that the native
backend starts `sentry-crash` only at a crash. Both were wrong. The SDK
starts it when reporting starts (`crash daemon started with PID ...`),
and it runs as long as the game. `ps` shows it with the bare name and
the game's pid as its first argument (`sentry-crash 70110 ...`), or as
`(sentry-crash)` before its arguments can be read, never with its path.
The watch here, and the `own_processes` match added for the Dock watch,
looked for the path, so they could not see it. Task 5 matches it by the
game's pid.

**MAC-005 Task 4 (2026-12-07): debug files and source context.** The
game's release tree is configured with `-fmacro-prefix-map=<root>/=`
(`macos_build.macro_map`) in place of `-ffile-prefix-map`, so `__FILE__`
stays relative while the dSYM keeps the absolute paths `sentry-cli`
reads; SDL2 keeps its file map. `sentry_config.json` pins
`sentry-cli-Darwin-universal` (3.8.2), and `sentry_tools.cli_asset`
chooses the asset by `sys.platform`, where `os.name` had handed a Mac the
Linux binary. `sentry_tools.py sources --debug-file F --work W --min N`
runs `debug-files bundle-sources` offline and fails unless the bundle
holds N of the tree's files under `src/` or `port/` (`source_count`).
`macos-arm64-tests` runs it on every run after the release tree is
built. On a push to `main` it then runs `upload` with the game's DWARF
file and the `symbols` folder (three dSYMs), with `SENTRY_AUTH_TOKEN`
from secrets. `upload` itself is unchanged. Checked: three new tests in
`test_sentry_tools.py` and one in `test_macos_build.py` failed first and
then passed with the rest. The release tree rebuilt with the new map,
and the first run downloaded the pinned macOS `sentry-cli` (28,680,352
bytes). `sources --min 300` found 701 of the tree's files in the game's
bundle, where MAC-004's relative paths gave none. `debug-files check`
calls all three dSYMs usable, each with its file's `LC_UUID` as the
debug ID (`29bec379-...` the game's, `1a85a1e1-...` the SDK's,
`fc75f237-...` the helper's). The package check of Task 3 ran on this
tree, and its strings check still found no path of the tree in the
bundle. `actionlint` reports only the workflow's four existing
shellcheck findings. No upload ran from the Mac: the first will be CI's,
on this commit's push.

**MAC-005 Task 5 (2026-12-07): the crash cases.** `scripts/port/
test_sentry_macos.py --image DMG --build TREE --output DIR` attaches the
image read-only and unlisted under DIR and starts the loopback
`Receiver` of `test_sentry_windows.py`. It runs nine cases: Linux's
`enabled`, `healthy`, `optout`, `toggle-off`, `override-off`,
`missing-sdk` (a copy without `Frameworks/libsentry.dylib`),
`symlink-cache` and `offline-retry`, plus `image`, which runs the app
from the attached image; the others run `ditto` copies in a folder with
a space. Each case has its own `HOME` and icon cache, and the
hidden-window variables without `GE_NOINPUT`, which would leave
reporting off. `GE_SENTRY_DSN` is the receiver's, and `dsn_problems`
refuses, before anything is made and before every game run, a DSN that
is missing or not the loopback one. A case must have the expected
uploads and exit status, and the adapter's `active=` line where the case
depends on it. The `symlink-cache` case's adapter refuses the linked
database before it logs that line, as on Linux. After each case, any
crash database must be the one under `<HOME>/Library/Application
Support/Iron Sights/Data/CrashReports`, and the bundle's file list and
`codesign --verify --strict --deep` verdict must be as before. No
helper the run started may be left after a 2 s grace, and none may be
listed as a Dock app while the game runs. The check matches the helper
as the game's child, or by the game's pid as its first argument
(`macos_platform_cases.helper_processes`, which the platform check's
`own_processes` now uses as well). The `enabled` event must have
`level: fatal`, an `iron-sights@` release, `extra` `{stage: -1, menu:
-1, frame: 0}`, `architecture: aarch64` and no attachment, and must name
the game's image by the tree dSYM's UUID (`dwarfdump --uuid`), with a
frame inside it. So must each later event. The real home's traces of
the identifier must be unchanged (`package_macos_checks.home_traces`).
DIR keeps `captured-event.json`, `results.json` and a zip of the logs.
The copies and the mount are removed. `test_test_sentry_macos.py` (18
tests, on any host) covers the UUID reading, the envelope's event, the
image and frame test, the case table, the environment, the DSN refusal
and the helper match. It failed first and then passed, also under
Python 3.12 in the aarch64 Linux container. Checked on the Mac:
`test_sentry_macos: OK (9 cases)` in 6.7 s of wall time. `enabled`,
`offline-retry` and `image` uploaded once each, and `healthy`,
`missing-sdk` and `symlink-cache` exited 0. The others exited 139.
The event was 112,132 bytes, with 546 images, and the game's debug ID
was `29bec379-aa92-3210-8414-a5c99b5b5897`. The helper was seen in the
three uploading cases, never listed by `lsappinfo`, and none was left.
The first runs failed for two reasons, both fixed. `symlink-cache`
expected an `active=0` line that the adapter never logs, and the
`image` case's folder had the mount point's name. A scratch copy that
expected the UUID with its last byte changed failed: `AssertionError:
("the game's debug ID is not the dSYM's UUID", '29bec379-...-
a5c99b5b5897', '29bec379-...-a5c99b5b5800')`. A scratch copy that did
not set `GE_SENTRY_DSN` refused to start, making no folder: `refusing to
start: GE_SENTRY_DSN is not set; the game would report to the DSN it
was built with`. The `tests` job runs `test_test_sentry_macos.py`, and
`macos-arm64-tests` runs the cases after the package check, with a
10-minute limit; `actionlint` reports only the four existing findings.

**MAC-005 as built (2026-12-07).** Tasks 1 to 5 are above, one paragraph
each. They were pushed to `main` as e728a48 (the SDK), 8d31a70 (one
adapter), 870335d (the bundle), 17d69b1 (debug files and source
context) and a2c37a4 (the crash cases). Task 6 adds the guides:
[the crash reporting guide](../scripts/port/crash_reporting.md#macos-builds)
gives macOS its queue, environments and payload, and
[the macOS guide](../scripts/port/macos.md#crash-reporting) adds how to
build, check source context and run the crash cases. It also corrects
the plan's four statements that other builds' compiled code would not
change: Linux's did, as Task 2 found. *The whole check at a2c37a4, on
the owner's Mac.* SDL2's and the SDK's build folders were removed and
rebuilt (283 and 114 steps). The video, headless and release trees were
cleaned with their `clean` targets and rebuilt (431, 397 and 431 steps).
The release tree's first `clean` failed, because SDL2's prefix had
already been removed, so its build checks were rerun after a second
`clean` that worked. The trees built with the two existing warnings,
`-Wnull-character` and the `__common` alignment. Their link checks said
`702`, `705` and `702` weak references with 0 strong. The video and
headless gates compiled 429 and 395 files with 0 failed, `narrowing
--check` was `OK` (33 allowed), the headless boot ran 600 frames, the
video mission smoke passed all 20 missions, `macos_harnesses.sh` passed
54 with 2 skipped by name, and `macos_platform.py check` passed its 14
cases. From the clean release tree, `sources --min 300` found 701
files, and the image was 3,537,971 bytes. `package_macos.py check ...
--rom` said `OK (6 checks)` in 4 min 30 s, and `test_sentry_macos.py`
said `OK (9 cases)`. Its event was 112,129 bytes with 546 images, the
game's debug ID was `6bc997f7-b4e0-34ac-901d-038765d705b4` (the
rebuilt game's `LC_UUID`), and the helper was seen in `enabled`,
`offline-retry` and `image`. `compare_win32.py commits dbedf0f HEAD`
said `identical in loaded code and data`; dbedf0f is the last commit
before MAC-005's first change to code, and b7d7fd5 before it changed
only documents. In the aarch64 Linux container the gate compiled 392
and 435 files with 0 failed, `narrowing --check` and `unprototyped
--check` were `OK`, the adapter compiled against the SDK's header, and
the boot ran 600 frames. *CI.* On 17d69b1 (run 47923267820) every job
passed, both Linux crash tests among them. `macos-arm64-tests` built
SDL2 and the SDK on the runner, `sources` found 701 files, and the
upload step's first run sent six files to the project, each `OK`: a
dSYM and a source bundle each for the game (`a5d9372b-...`), the SDK
(`dfc10cff-...`) and the helper (`283aad17-...`). The cached SDK
checkout meant the runner fetched only the pinned commit. 8d31a70's run
was cancelled when 17d69b1's started, so 17d69b1's run is the first CI
check of Task 2. b7d7fd5's earlier `publish` failure was an HTTP 403
from GitHub's releases API, before any MAC-005 code; later runs
published. On a2c37a4 (run 47924504547) every job passed. The `tests`
job ran `test_test_sentry_macos.py` on Ubuntu, and `macos-arm64-tests`
ran the crash cases on the runner: `OK (9 cases)`, an event of 111,902
bytes with 538 images. There the watch caught the helper in none of
the cases, which live 0.05 s to 2.5 s; a helper left after a case would
still fail it. What is left is the owner's list (the plan's Task 6,
Step 4).

**MAC-005's owner's list (2026-12-07).** The owner downloaded
`macos-arm64-package-unsigned` from run 47924504547 with `gh run
download`. Its image matched `SHA256SUMS-macos-arm64.txt`, and its
`build-info.json` named a2c37a4, CI build 882, clean, `aarch64`. The
older images at `/Volumes/Iron Sights` and `/Volumes/Iron Sights 1`
were detached first, so the command ran this image's game. Run from
the attached image with no `GE_SENTRY_DSN`, `--test-crash-reporting`
logged `ge: crash reporting preference=ON active=1` and `release=
iron-sights@a2c37a4...` from the player's folder. The daemon started
its curl transport, and the game printed its own `fatal signal 11`
backtrace and exited with 139. The queue in `~/Library/Application
Support/Iron Sights/Data/CrashReports` held no envelope afterwards, only
the run folder, `last_crash` (22:17:20 UTC) and the consent and
installation files, which is what the loopback runs leave after a sent
event. The owner said "It passed, the event shows in Sentry", naming
issue 7887720146 in the `iron-sights` project. That answered the list
as a whole (the menu row, the event with its source context, and no
event with the row off); this session did not see the event itself.
MAC-005 is done.

**MAC-006 planned (2026-12-07).** [Its plan](../scripts/port/macos_mac_006.md)
was drafted from measurements at `main` 11d83e9 and waits for the
owner's six decisions. The owner said the paid Apple Developer Program
membership is active. The Mac's keychain holds only an `Apple
Development` identity (Team ID `2QYZ88DN8A`), no Developer ID one. A
scratch copy of the clean release tree's package of a2c37a4 was signed
with that identity: SDL2, `libsentry.dylib` and `sentry-crash` one at a
time, then the bundle, all with `--options runtime` and no entitlements.
`codesign` verified it with the runtime flag and that Team ID. An image
of it passed the nine crash cases, and the copy passed the thirteen
platform cases and all 20 missions, hidden. So MAC-005's "different
Team IDs" refusal came only from mixing an ad hoc SDK with a
team-signed game, and the bundle needs no entitlement. `spctl` rejects
the copy (`origin=Apple Development`) and the unsigned image, and
`stapler validate` finds no ticket, as expected before Developer ID
signing and notarization. `notarytool` 1.1.4 is present with Xcode
27.2. Signing with a Developer ID, notarization and Gatekeeper on a
quarantined download wait for the owner's certificate and notary key
(the plan's "Needed from you").

**MAC-006 accepted (2026-12-07).** The owner accepted decisions 2 to 6
as recommended and asked for decision 1 to be widened: "can we widen our
supported macOS versions to allow for decently older versions of mac,
whatever is reasonable, say, perhaps up to 5 to 10 years old mac os /
OSX versions?". The answer is macOS 11 Big Sur (2020), the oldest macOS
an Apple Silicon Mac runs; older would need an Intel build, which the
macOS plan leaves out. Measured that day in a scratch tree,
`build/mac/target11`, since deleted: `macos_build.py`'s own argument
lists at target 11.0, with `-Wunguarded-availability` and
`-Wunguarded-availability-new` added, built SDL2 2.32.10, sentry-native
0.17.4 and the release game with zero availability warnings (SDL2 its
usual deprecation warnings, the SDK none, the game two unrelated ones),
and `vtool -show-build` gave `minos 11.0` for the game, the SDK's two
files and SDL2. The plan gained Task 0: `GE_MACOS_DEPLOYMENT_TARGET`
becomes 11.0, an unguarded call newer than the target becomes a build
error, and a `macos-arm64-oldest` job runs the package on GitHub's
oldest Apple Silicon image (first written as `macos-14`; it is
`macos-15`, since `macos-14` was retired on 2 November 2026, as Task 0
found). macOS 11 to 14 are checked by the
compiler and linker only, never run here, and the guide and release
notes will say so. Nothing is built yet.

**MAC-006 Task 0 (2026-12-07): macOS 11 as the oldest.**
`GE_MACOS_DEPLOYMENT_TARGET` in `CMakeLists.txt` is 11.0. A tree that
holds the value the line set before (`GE_MACOS_TARGET_APPLIED`, or 26.0
in a tree configured under MAC-004) takes the new one when it next
configures; an empty value is filled as before, and any other `-D`, or
`MACOSX_DEPLOYMENT_TARGET`, still wins (tried in scratch trees: an empty
one became 11.0, a `-D...=15.0` one stayed 15.0 across a reconfigure,
the owner's four trees moved from 26.0 to 11.0). Every macOS compile has
`-Werror=unguarded-availability`: the game through `add_compile_options`
in the `if(APPLE)` block, SDL2 (C and Objective-C) and the SDK (C and
C++) through `macos_build.AVAILABILITY`. `test_macos_build.py` expects
11.0 and the flag (21 tests). CI gained `macos-arm64-oldest` on
`macos-15`, GitHub's oldest Apple Silicon image (15.8.2; `macos-14`
arm64 was retired on 2 November 2026), which downloads the run's
unsigned package and a new one-day artifact, `macos-arm64-game-dsym`,
and runs the package check without a ROM and the crash cases; it builds
nothing. The packager and the package check needed no edit: both read
`deployment_target()`. **Validation** at 2ec132f with these edits, every
macOS tree rebuilt from clean (the release tree's `--target clean`
failed regenerating `build.ninja` after its SDL2 was removed, as in
MAC-005's whole check, and `macos_build.py` then rebuilt all 432
steps): no availability error; SDL2's generated `SDL_config.h` identical
to the 26.0 build's, so the error flag changed none of its feature
checks; `minos 11.0` on the headless, video and release games, the SDK's
two files, SDL2 and the four files in the bundle, and
`LSMinimumSystemVersion` 11.0. The only new warning is the video tree's
link against Homebrew's SDL2 (`building for macOS-11.0, but linking with
dylib ... built for newer version 26.0`), a development tree's. The
64-bit gate, the narrowing check, a 600-frame headless boot, the 20
missions hidden, `macos_harnesses.sh` (54 passed, 2 skipped by name),
the platform check (14), the package (3,552,992 bytes), its dSYM's
sources, the package check (`OK (6 checks)`, the 20 missions from the
image) and the nine crash cases all passed. `actionlint` reports only
the four shellcheck notes it reported before. **CI on 6ee1dc4** (run
47948728871) passed every job. `macos-arm64-tests` took 7 min 55 s on
`macos-26`; `macos-arm64-oldest` ran on image `macos-15-arm64`
20261130.0572, macOS 15.8.2 (24H232), Python 3.15.2, where the package
check without a ROM said `OK (5 checks)` and the crash cases `OK (9
cases)` (event 92,295 bytes, 444 images), the first run of the package
on a macOS older than 26. The job waited about 10 minutes for a runner
and then took 34 s.

**MAC-006 Tasks 1 and 2 (2026-12-07): signing and notarization in the
packager.** `package_macos.py --identity ID` (a keychain identity's SHA-1
or part of its name, or `MACOS_SIGNING_IDENTITY`) signs the three inner
files and then the bundle with `--options runtime --timestamp` and no
entitlements, and the image with `--timestamp`; without it the packager
signs ad hoc as before. `resolve_identity` reads `security find-identity
-v -p codesigning` and takes only a Developer ID Application certificate,
or an Apple Development one with `--development` (a local test). The
package check (`signature_form`, `signature_problems`,
`signature_kind_problems`) wants the bundle and its inner files all ad
hoc, or all one team's with the hardened runtime and a secure timestamp,
and the image of a team-signed bundle signed by that team; it allows
the stapled ticket, `Contents/CodeResources`, only in a team-signed
bundle. `macos-arm64-build-inputs.json` records `signature` (`adhoc`,
`development` or `developer-id`), `team_id`, `certificate_sha1` and
`notarized`, never the certificate's name. The new
`scripts/port/notarize_macos.py` zips an app with `ditto`, submits the
app or image with `notarytool submit --wait --timeout 30m --output-format
json`, fetches `notarytool log` on any status but Accepted, staples,
runs `stapler validate` and `spctl` (execute for the app, open with
`context:primary-signature` for the image), and fails unless the verdict
is `source=Notarized Developer ID`. Its credential is `--keychain-profile`
or the three `MACOS_NOTARY_*` variables; it refuses neither, names only
the missing variables, and hides every credential value in the lines it
prints. `package_macos.py --notarize` (Developer ID only) notarizes and
staples the app, makes the image from it, then signs, notarizes and
staples the image before its sums are written (decision 2). Tests:
`test_package_macos.py` 69 (25 new), `test_notarize_macos.py` 19, both
in CI's tests job. **Validation** at 6ee1dc4 with these edits: the ad hoc
package of the clean release tree is byte for byte the bundle and build
inputs Task 0's check made. Packaged with the Apple Development
identity (`--development`): every signature carries Team ID `2QYZ88DN8A`
and a secure timestamp, the four pieces of code the runtime flag, the
image none (an image takes none), no entitlements, the record
`development`; `spctl` rejects the app (`origin=Apple Development`), as
it should. That image passed the package check with the ROM (`OK (6
checks)`, the 20 missions from the image) and the nine crash cases
(event 112,153 bytes, 546 images), and `image_problems` passed again on
it and on the ad hoc image after the stapled-ticket allowance was added.
A copy with `sentry-crash` signed ad hoc is refused, `MacOS/sentry-crash:
the signature is not by team 2QYZ88DN8A`. Not yet run: a Developer ID
signature, a submission to Apple and stapling (Task 3, which needs the
owner's certificate and notary key).

**MAC-006's credentials (2026-12-07).** The owner asked how to make them
and whether any of it could be automated. `scripts/port/macos_signing_setup.sh`
is a seven-stage wizard (the `/wizard` skill's library, unedited, and
its stages) that the owner runs: the Developer ID Application
certificate through Xcode, or Apple's page as a fallback, waited for in
the keychain; the App Store Connect key moved to
`~/.appstoreconnect/private_keys` (mode 600, folder 700), its Key ID
read from the file name; `notarytool store-credentials iron-sights`,
checked with `notarytool history`; the certificate exported from
Keychain Access with a generated password pasted from the clipboard,
checked by importing it into a throwaway keychain that must show one
identity, the Developer ID one; the five secrets through `gh secret set`
on standard input; and the key's backup. No value is printed or written
into the repository, and no session saw one. It passed `bash -n` and
`shellcheck` (only the library's unused `RED`). The owner ran it on
2026-12-07 and said it was done. Checked after, without reading any
value: `security find-identity` lists `Developer ID Application: ...
(2QYZ88DN8A)`, SHA-1 `653FB3DE6430FF38ACF8445B8B512BA7F7EFC0CF`, twice
(the login keychain holds it once; the second listing is the same
certificate from the data protection keychain Xcode also writes to);
`notarytool history --keychain-profile iron-sights` answers "No
submission history."; `gh secret list` shows the five names, set at
01:11 UTC on 2026-12-08; the `.p12` is gone from the Desktop. A
scratch file signed with that SHA-1 carried the Developer ID authority
chain and a secure timestamp. `resolve_identity` had counted the two
listings as two identities and would have refused it ("matches
several"); it now takes one certificate listed twice as one identity
(`test_package_macos.py`, 70 tests).

**MAC-006 Task 3 (2026-12-07): the first notarized package, on the
Mac.** The release tree rebuilt at 8ec6dea (build 892, `dirty: false`)
was packaged with `--identity 653FB3DE...` (the Developer ID) `--notarize
--keychain-profile iron-sights`, in 56 s in all. Apple accepted both
submissions: the app's archive, `7171ef22-710f-4d2f-ac05-4ce3ee5ecf8d`,
created 01:13:35 UTC on 2026-12-08, and the image,
`3809d4df-ab60-468a-a72a-edb853cb0f38`, created 01:14:03, each about 20
to 25 s from upload to `Accepted`, with no issue in either. `stapler
validate` passed on both; `spctl` says `accepted`, `source=Notarized
Developer ID`, `origin=Developer ID Application: ... (2QYZ88DN8A)` for
the app (execute) and the image (open, primary signature). The stapled
app holds the ticket in `Contents/CodeResources`, which the package
check allowed. The image is 3,593,659 bytes, and its record says
`developer-id`, Team `2QYZ88DN8A`, `notarized: true`. The notarized
image passed the package check with the ROM (`OK (6 checks)`, the 20
missions from the image) and the nine crash cases (event 112,190 bytes,
546 images). A copy of the image given a Safari quarantine attribute
(`0083;...;Safari;...`) was `accepted` as notarized; the app copied out
of it with `ditto`, given the same attribute, was `accepted` as
notarized, its ticket validated and `codesign --verify --deep --strict`
passed. No entitlement and no game change was needed. A double-click by
a person on a browser download is the owner's list (Task 7).

**MAC-006 Task 4 (2026-12-07): CI signs and notarizes on `main`.** On a
push to `main`, after the ad hoc package and its checks, the
`macos-arm64-tests` job runs `scripts/port/macos_ci_keychain.sh import`
with `MACOS_DEVELOPER_ID_P12`, its password and `MACOS_NOTARY_KEY` from
step env: it decodes the `.p12` under `$RUNNER_TEMP`, makes a keychain
there with a random password (no lock for six hours), imports the
certificate for `/usr/bin/codesign` alone, sets its partition list so
codesign needs no dialog, puts it first in the user's search list,
refuses anything but one Developer ID Application identity, writes the
key to a `.p8` of mode 600, deletes the decoded `.p12`, and appends
`MACOS_SIGNING_IDENTITY` (the SHA-1) and `MACOS_NOTARY_KEY_PATH` to
`$GITHUB_ENV`. `package_macos.py --notarize` then packages into
`build/mac/player` with `MACOS_NOTARY_KEY_ID` and `MACOS_NOTARY_ISSUER_ID`
(step limit 70 minutes, decision 3's two 30-minute submissions), the
package check without a ROM and the crash cases run on the notarized
image, `macos_ci_keychain.sh cleanup` (an `always()` step) restores the
search list and removes the keychain and key, and the image, its sums,
build info and inputs are kept 30 days as `macos-arm64-player-package`
for `publish` (Task 5). The job's limit went from 45 to 120 minutes.
Pull requests and forks run none of these steps. `test_macos_ci_keychain.py`
(14 tests, in CI's tests job) runs the script against a stand-in
`security`: the refusals (a missing variable, named; a development or a
second identity; a wrong password; a second import), what reaches
`$GITHUB_ENV`, the key's mode, the `.p12` removed, no secret printed,
the search list, codesign alone, and cleanup restoring the list and
running twice. `actionlint` reports only its four earlier notes.
**CI on c0d9a5e** (run 47962588349) passed every job. On the `macos-26`
runner the import took 1 s (`imported the Developer ID identity
653FB3DE...`); packaging with `--notarize` took 64 s, Apple accepting the
app's archive (`9d930ead-7eac-4571-8306-fa0cab238198`, created 01:38:12
UTC on 2026-12-08) and the image (`7896c230-4b56-4690-9c1b-7d4c590db7f7`,
01:38:44), so `stapler validate` and `spctl` (`source=Notarized Developer
ID`) passed on the runner too; the signed package's check without a ROM
said `OK (5 checks)` in 11 s and its crash cases `OK (9 cases)` in 44 s;
cleanup ran; `macos-arm64-player-package` is 3,520,055 bytes. The job
took 11 min 8 s, and `macos-arm64-oldest` still passed. The job's log
holds no key text. Not yet seen: a pull request's run with these steps
skipped (none was opened; the `if:` on each step is the same test the
symbol upload already uses).

**MAC-006 Task 5 (2026-12-07): the release carries macOS.** The
`publish` job of `.github/workflows/windows-release.yml` now needs
`macos-arm64-tests` (decision 4: a release waits for the Mac package, as
it waits for Windows and Linux), downloads `macos-arm64-player-package`
into `dist/`, checks `sha256sum -c SHA256SUMS-macos-arm64.txt`, asserts
that `macos-arm64-build-info.json` names the release's commit with `ci`
true, `dirty` false and `aarch64`, attests `Iron-Sights-macos-arm64.dmg`
with the other packages, and releases the image, its sums, build info and
inputs (25 files where there were 21). The notes gain a macOS paragraph
(open the image, drag to Applications; macOS 11 or later on Apple
Silicon, no Intel; signed and notarized; the ROM in
`~/Library/Application Support/Iron Sights/Data`; run on macOS 15 and 27,
11 to 14 untested; no self-update, no suspend points), say that crash
reporting is on by default on macOS too, and keep the updater sentence
to Windows and Linux. `README.md` gains a **macOS (Apple Silicon)** line
after Linux. The image's `scripts/port/macos/START-HERE.txt` now says
macOS 11 or newer, signed and notarized (an ad hoc copy still needs Open
Anyway once), and crash reports on, with Iron Sights > System
> Crash Reporting to turn them off; updates and suspend points are still
absent. `crash_reporting.md`'s macOS section says the build is released.
`test_distribution.py` gains `test_publish_job_releases_macos` (the
needs, the download, the sums and build-info checks, the attestation and
the four release files), and the Linux publish test counts 25 files.
`WHATS_NEW.md`: "Added a macOS download for Apple Silicon Macs".
`crash_reporting.md`'s heading is now "macOS builds", so the links to its
old anchor, here and in the macOS guide, were changed with Task 6.
Before the push `test_distribution.py` passed but for its Mac-only `-m32`
error, which predates this change, `test_package_macos.py` and
`test_macos_build.py` passed, and `actionlint` reported only its four
earlier notes. **CI on 6df976a** (run 47965875352) passed all 14 jobs.
Its `publish` log has `Iron-Sights-macos-arm64.dmg: OK` and `Attestation
created for 10 subjects`. Release `build-596.1-6df976a9405b` ("Native
build 596.1 (6df976a94)", immutable, latest) holds 25 assets: the 21 of
`build-595.1-b2cb75369d87`, by name, plus `Iron-Sights-macos-arm64.dmg`
(3,565,822 bytes, sha256 `38d745e0...`), `SHA256SUMS-macos-arm64.txt`,
`macos-arm64-build-info.json` and `macos-arm64-build-inputs.json`. GitHub's
attestation API (no download) returns two attestations for the image's
digest: the SLSA provenance, whose 10 subjects include the image, from
`.github/workflows/windows-release.yml` at `refs/heads/main` in run
47965875352, and the release's own attestation, which lists it. The
notes carry the What's New line, the macOS paragraph and the crash
reporting sentence. The image has not been downloaded and opened from
the release; Task 3's local image and Task 4's CI image were checked the
same way.

**MAC-006 Task 6 (2026-12-07): the guide and the Apple TV hand-over.**
[The macOS guide](../scripts/port/macos.md#making-a-release) gains
"Making a release" (decision 6: this guide, not a new file): a table of
the four credentials and where each lives, the five secrets' names, the
wizard, the commands that sign, notarize and check a package on the Mac,
what the packager does (moved there from "The package", which now points
to it), what CI does on `main` and what `publish` checks and releases,
and what to do when the certificate expires (it was made on 2026-12-08
and expires on 2028-01-07, read from the keychain with `openssl x509
-enddate`; renew with the wizard, do not revoke for a renewal), when the
membership lapses, when the key leaks and when Apple refuses a
submission. "What it lacks so far" no longer lists the signature and
notarization, and names the updater as decision 5's. The links to
`crash_reporting.md`'s old anchor were changed to `#macos-builds`.
[`apple_tv_handover.md`](../scripts/port/apple_tv_handover.md) (new) says
what a tvOS build inherits (the 64-bit port and its rules, Apple clang's
warning list, the link check and the availability error, SDL2 2.32.10,
the POSIX and dyld shims, the Linux equivalence, Sentry's server side,
the team), what it does not (OpenGL, so ANGLE or Metal is its first
question; a file system the player can reach, so the ROM's way in is its
second; the Siri Remote; App Store signing with provisioning profiles;
the weapon icon worker and the native Sentry backend, which start
another process; AppKit's panels and the system's libcurl; the bundle
and package; suspend points and the updater), a table of which checks
carry over, and where to start. Nothing was built or run for tvOS; the
page says which of its statements are unmeasured. Documentation only:
the fork inventory check and the relative links were checked.

**The laptop's session for 99cc8ea (2026-12-07).** The macOS plan's
"Since 2026-12-07" item, on the owner's Windows laptop as on 2026-12-06:
a linked worktree and the 32-bit Windows build from its own `build_win`
(`worktree_build.py`), with no game running.

- *The merge.* `origin/main` (5f2e4d2) was merged into `macos/strict`
  (60e028b). One conflict, in `macos_platform_strict_cases.py`'s case
  (h): the branch's docstring (the kept log) and `main`'s
  `place_bundle` (the case runs from the disk image, MAC-005) were both
  kept; the rest of the case had merged by itself and uses `main`'s
  `icon cache` folder as before. `test_macos_platform_strict_cases.py`
  passes on the host.
- *The gallery.* `hand_gallery.py generate` with that executable: 108
  cases verified in each of two passes, `Changed image cells: 0`, and
  `verify` passes (108 matrix cells, 38 icons). Only the manifest's
  fingerprints and the page's copy of them changed. The regenerated
  gallery is in the merge commit.
- *No benchmark and no late-load audit:* `git diff main` at the merge
  touches one source file, `port/fast3d/weapon_worker.cpp`, whose new
  lines are all off Windows (`#ifndef _WIN32` or the POSIX fork path).
  The worker starts once, at a preparation.
- *64-bit and harnesses, in the x86_64 container (GCC 13):* the gate
  `392`, `435` and `433 files compiled, 0 failed` (gate, gate-video,
  gate-mingw), `OK: 0 narrowings in 0 files, all allowed`, `OK: 3
  unprototyped calls in 3 files, all allowed`, `OK: 121 pointer-only
  types`; `test_build_arch.sh` and `test_http_transport.sh` pass at both
  widths, the four `test_macos_platform*.py` files pass (three of them
  fail on the Windows host at `main` and at the merge alike, so they were
  run in the container), and `test_harness_widths.sh` passes. On the
  host: `OK: 24 truncating casts in 11 files, all allowed`, `OK: 1661
  sites, all reviewed`, and the inventory and `WHATS_NEW.md` checks.
- *The landing.* The merge and this record were committed on the branch,
  `macos/strict` was pushed, and `main` was fast-forwarded to it and
  pushed. Nothing was installed into the main checkout's `build_win`.
  *Not run here:* a Windows game's icon preparation (Windows compiles
  the text it had), and the Mac's rebuild and platform check of `main`,
  which MAC-006 Task 7 makes.

**MAC-006 as built (2026-12-07): the whole check and the owner's list.**
MAC-006's commits are 5b1e970 and 2ec132f (the plan and its acceptance),
6ee1dc4 (Task 0), c0a9102 (Tasks 1 and 2), 8ec6dea (the wizard), fbab04b
(Task 3's record), c0d9a5e and b2cb753 (Task 4), 6df976a and c6d74d4
(Task 5), 5f2e4d2 (Task 6), with dde1e2e (FORK-030's menu path) beside
them. The laptop's session above landed `macos/strict`, so `git log
origin/main..origin/macos/strict` was empty at `main` a916e8a, where the
Mac then ran Task 7's check. *The clean rebuild.* The video, headless
and release trees were cleaned with their `clean` targets, SDL2's and
the SDK's build folders and SDL2's prefix removed, and `macos_build.py`
and the two trees rebuilt (829 steps for SDL2, the SDK and the release
game; 432 and 398 for the video and headless games; 33 s in all on the
16-core Mac). No new warning: the games' `-Wnull-character` and
`__common` alignment, the video tree's link against Homebrew's SDL2
built for 26.0, and SDL2's own deprecation notes. `minos 11.0` on the
three games; the link checks said 702, 705 and 702 weak references, 0
strong. *MAC-002's task check:* the video and headless gates compiled 429
and 395 files with 0 failed, `narrowing --check` `OK: 33 narrowings in
19 files, all allowed`, the headless boot ran 600 frames, the video
mission smoke passed 20 of 20 in 151 s, `macos_harnesses.sh` passed 54
with 2 skipped by name; in the aarch64 Linux container the gate and
`narrowing` and `unprototyped --check` passed (`OK: 3 unprototyped calls
in 3 files, all allowed`) and the boot ran 600 frames (the laptop ran the
x86_64 container's gates at the merge). *The platform check:* `OK (14
checks)` with the ROM on the video game, case (h) now requiring
`last-preparation.log`, and `OK (7 checks)` without it on the headless
game. *The package.* From the clean release tree, `sources --min 300`
found 701 files; the ad hoc image was 3,549,413 bytes and passed the nine
crash cases (event 650760f1-..., 546 images, debug ID
`899491fc-c608-3870-ad82-bc891bc81d61`, the rebuilt game's). *The
release's own image:* the owner's download in `~/Downloads` had the same
sha256 (`8234d1f6...`) as `Iron-Sights-macos-arm64.dmg` on
`build-601.1-a916e8ae5efb`, the release from `main` a916e8a, and its
build info says commit a916e8a, build 904, `ci` true, `dirty` false; its
quarantine attribute names Chrome. Attached read-only, it passed
`package_macos.py check --rom` (`OK (6 checks)` in 267 s, the 20
missions from the image and 13 platform cases on a copy), and `spctl
--assess --type open --context context:primary-signature` said
`accepted`, `source=Notarized Developer ID`, `origin=Developer ID
Application: Peter Ryszkiewicz (2QYZ88DN8A)`. Its game's `LC_UUID`
(`04152B74-...`) is CI's, not the Mac's, so the crash cases, which match
the event to the tree's dSYM, were not run on it here; CI run 47976708517
on a916e8a ran them on that signed package (`OK (9 cases)`) after its
check without a ROM (`OK (5 checks)`), and `publish` released it after
`sha256sum -c`. *The Windows program.* `compare_win32.py commits 2ec132f
b2cb753` (Tasks 0 to 4) said `identical in loaded code and data`, and
`commits dde1e2e a916e8a` (Task 6, the laptop's landing and FORK-018's
workflow name) said the same with `.buildid` differing. `commits b2cb753
6df976a` differs (`.rdata` 64 bytes longer, and `.text`, `.data` and
`.reloc` moved with it): 6df976a's one file the Windows build reads is
`WHATS_NEW.md`, which `CMakeLists.txt` compiles into
`generated/port_whats_new_data.h` (FORK-117), and the line it added is
the player-visible "Added a macOS download for Apple Silicon Macs".
dde1e2e changes the Windows console line's menu path on purpose
(FORK-030) and was not compared. Each Windows build took about 61 s in
the x86_64 container. *The owner's list:* the owner tested the download
from the latest release on the Mac (Task 7, Step 3): "I tested the
download and it works." MAC-006 is done, and with
it the macOS plan. Not run: macOS 11 to 14 (no such Mac or runner), and
the picture, simulation and sound comparison with aarch64 Linux (MAC-002's
step 3), whose inputs no MAC-006 commit touched.

**Validation.** Through the plans' acceptance this entry was documentation
only, and the measurements above it were taken on scratch copies outside
the repository: they are the plans' inputs, not checks of a change. From
MAC-001 Task 1 each task's paragraph above names what ran for it, and
MAC-002's paragraphs do the same, each at the tip of `macos/strict`. The
pre-commit hook's standards and settings placement checks ran on each
commit.

**Rules for a change (2026-12-05):** AGENTS.md's paragraphs on the macOS
trees and checks and on the macOS window are now sections of
[the 64-bit rules](../scripts/port/native_64bit_rules.md#macos-trees-and-checks),
word for word; AGENTS.md keeps the plan's bullet and points there
(FORK-012).

**MAC-002's strict-tier half, on `macos/strict`.** This paragraph is the
branch's own record and existed only on it until the owner's laptop
regenerated the gallery and landed the branch on 2026-12-05 (Task 13's
paragraph above, "The laptop's session"); "MAC-002 as built" above
has each task's whole account and what ran. One line a commit: the file,
the change, and whether any build but macOS compiles it. The Mac's hook
passed these commits because `midas.galleryDefer` is set and the branch is
not `main`; `review/hand-gallery` was stale on the branch until the
laptop's commit and is never touched on the Mac.

- *Task 1, "Give libc++'s file time to to_string as a long long".*
  `port/fast3d/hd_textures.cpp:252`: `static_cast<long long>` on the file
  time's count. Every build compiles it; it is the value's own type on
  Windows and Linux, and `compare_win32.py commits main WORKTREE` with it
  said `identical in loaded code and data; .buildid differs`.

- *Task 2, "Start on macOS: the restart path without /proc".*
  `port/fast3d/save_transfer.cpp`: `portSaveTransferStartup` reads the
  executable's path from `portMacExecutablePath` (`port_macos.h`) in an
  `#ifdef __APPLE__` branch beside the `readlink` of `/proc/self/exe`, and
  includes that header under the same guard. Compiled only on macOS.

- *Task 3, "Keep the macOS window hidden when a tool asks".*
  `port/fast3d/gfx_sdl2.cpp`, `gfx_sdl_init`: inside `#ifdef __APPLE__`,
  `SDL_ShowWindow` is skipped when `GE_WINDOW_HIDDEN` is set, as it already
  is for `GE_WEAPON_ICON_EXPORT`; the `#else` branch is the line every
  other build had. Compiled only on macOS.

- *Task 4, "Ask macOS for the core profile first and link what it
  can".* Three edits, each inside `#ifdef __APPLE__` (or `#elif
  defined(__APPLE__)`), so no other build compiles them.
  `port/fast3d/gfx_sdl2.cpp`: the context list is 4.1 core, then 3.2 core.
  `port/fast3d/gfx_opengl.cpp`: `gl_load_proc` counts a function the
  context does not export and `gfx_opengl_init` logs `GL: N functions not
  exported by this context` once (30 on macOS 27.2.1); and
  `gl_ret_program_build` returns program 0, with no error, for a program
  with `opt_ge_sky_pixdiv`, whose retained twin the core profile cannot
  link.

- *Task 6, "Size the macOS framebuffer from the drawable".*
  `port/fast3d/gfx_sdl2.cpp`: the guard around `SDL_WINDOW_ALLOW_HIGHDPI`
  becomes `#if defined(SDL_WINDOW_ALLOW_HIGHDPI) || defined(__APPLE__)`
  (the name is an enumerator, so the other builds' guard stays false and
  they compile what they did); macOS only. `port/fast3d/gfx_pc.cpp`,
  `gfx_init`: inside `#ifdef __APPLE__` the first framebuffer and viewport
  take the drawable's size from `get_dimensions`; the `#else` branch is
  the code every other build had; macOS only.
  **Not macOS-only (decision 4):** `gfx_sdl2.cpp`'s screenshot repacks its
  rows with `portBmpPackRows` (`port_hidpi.h`) in place of the loop that
  copied each row through `uint8_t row[4096 * 3]` on the stack, which a
  drawable wider than 4,096 pixels overran in every build. The picture
  written is the same bytes, except that a row's padding (widths not a
  multiple of 4) is now zero where it was whatever the buffer held.
  `compare_win32.py commits main macos/strict` differs for this commit,
  and by symbol only here: `gfx_sdl_maybe_screenshot` is no longer a
  function of its own and `gfx_sdl_swap_buffers_begin`, its one caller, is
  5,344 bytes where it was 4,112 (without the 12 KB array the compiler
  inlines it); no other function changed size. The code that changed runs
  when a screenshot is taken; the per-frame part is the same early return,
  now inline. The landing rule asks the laptop session for a
  before-and-after smoke benchmark of this one change; it ran on
  2026-12-05 and shows nothing beyond the runs' own range (Task 13's
  paragraph, "The laptop's session", has the figures).

- *Task 7, "Use the system's fullscreen on macOS".*
  `port/fast3d/gfx_sdl2.cpp`, each edit inside `#ifdef __APPLE__` with the
  other builds' code in the `#else`: `set_borderless_fullscreen` has a
  macOS twin that enters and leaves SDL's desktop fullscreen and restores
  the windowed geometry; `set_fullscreen` leaves SDL fullscreen only out
  of exclusive there; `gfx_sdl_init` makes a window that starts
  fullscreen at its windowed size and enters fullscreen after it is
  shown, logging the mode, window and drawable. Compiled only on macOS;
  `compare_win32.py commits macos/strict WORKTREE` before the commit said
  `identical in loaded code and data`.

- *Task 8, "Read the macOS window's size on the main thread".*
  `port/fast3d/gfx_sdl2.cpp`, each edit inside `#ifdef __APPLE__` with the
  other builds' code in the `#else` where a line was replaced:
  `mac_read_window_metrics` reads the drawable's size and the window's
  position into four atomics on the main thread (at start-up, on every
  window event, and after the fullscreen, maximize, size and resolution
  calls); `gfx_sdl_get_dimensions` and the screenshot read the atomics;
  the display-change probe calls `glGetString` only with a context
  current on its thread. Compiled only on macOS; `compare_win32.py
  commits macos/strict WORKTREE` before the commit said `identical in
  loaded code and data`.

- *Task 9, "Warm the first texture upload at start-up on macOS".*
  `port/fast3d/gfx_opengl.cpp`: `gl_mac_warm_first_upload`, defined and
  called (at the end of `gfx_opengl_init`) inside `#ifdef __APPLE__`:
  a 32x32 scratch texture is uploaded, given a mipmap chain, finished and
  deleted, so Apple's driver pays its first-upload cost (about 4 ms)
  while the game starts and not in the title screen's first frame.
  Compiled only on macOS; `compare_win32.py commits macos/strict
  WORKTREE` before the commit said `identical in loaded code and data`.

- *Task 12, "Build the macOS video tree in CI".* Not a strict-tier
  file: `.github/workflows/windows-release.yml`, job `macos-arm64-tests`,
  gains a step that configures and builds `build/mac/video` with SDL2 from
  Homebrew's prefix, and its gate and narrowing steps take both trees. It
  is on the branch because the video tree builds only with the branch's
  `port/fast3d/` edits, and lands with them.

- *After the review, "Do not wait for the main thread in the macOS
  swap".* `port/fast3d/gfx_sdl2.cpp`, `gfx_sdl_init`: inside `#if
  defined(__APPLE__) && defined(SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH)`,
  `SDL_SetHint(SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH, "1")` before
  `SDL_Init`. Compiled only on macOS. The workflow's comment on the video
  build step no longer says a compiler warning fails it (only the link
  check's strong symbol does).

**MAC-003's strict-tier half, on `macos/strict`.** One line a commit, as
for MAC-002: the file, the change, and whether any build but macOS
compiles it. "MAC-003 as built" above has each task's whole account. It
existed only on the branch until the owner's laptop regenerated the
gallery and landed the branch on 2026-12-06 ("The laptop's session for
MAC-003" above).

- *Task 5, "Download on macOS through the system's libcurl".*
  `port/fast3d/enhanced_fonts_http.cpp`: the four guards of the libcurl
  transport (the `dlfcn.h` include, `busy_status` and `status_failure`,
  the libcurl block, and the two `platform_*transport` branches) gain
  `|| defined(__APPLE__)`, and inside `load_curl` an `#if
  defined(__APPLE__)` branch opens `/usr/lib/libcurl.4.dylib` by its full
  path (the system's own library, in the shared cache; a bare name could
  find a Homebrew or other libcurl first), the `#else` branch being the
  two Linux `dlopen` lines unchanged. So the Enhanced Fonts and HD
  Textures downloads work on macOS, which the plan's probe of 2026-12-05 found to be
  `libcurl/8.7.1 SecureTransport` on the owner's Mac. Compiled only on macOS: `unifdef -U__APPLE__` of the
  file before and after differs only in those five guard lines, each of
  which, with ` || defined(__APPLE__)` (and the brackets it needed)
  removed, is the old line; unifdef 2.12 leaves a line it cannot settle,
  such as `A || 0` with `A` unknown, as written. The updater, which takes
  the same stream transport (`port/src/port_update_http.cpp`), stays off
  on macOS: `CMakeLists.txt` builds it for Windows and Linux only (`NOT
  APPLE`), so neither its bridge nor any of its hooks is compiled there.
  [`scripts/port/test_http_transport.sh`](../scripts/port/test_http_transport.sh)
  with its driver
  [`test_http_transport.cpp`](../scripts/port/test_http_transport.cpp)
  compiles the transport at every width the host offers and runs it
  against [`http_fixture.py`](../scripts/port/http_fixture.py) on
  127.0.0.1 (no proxy; the fixture is stopped on every exit): `/ok` and
  `/moved` give the body through both transports, `/missing` fails `Server
  error 404`, `/busy` fails with `retry_after` 7, `/big` (2 MiB) fails the
  fetch `File too large` and streams whole, `/slow` ends within 2 s of the
  cancel flag through both, and a port bound, read and closed fails `No
  connection`. A Linux width that cannot load libcurl must have both
  transports empty and says so; on macOS an empty transport fails. CI's
  harness job runs it (`windows-release.yml`, after
  `test_enhanced_fonts.sh`), and `macos_harnesses.sh` runs it on macOS.
  *Ran, in the worktree:* before the change the harness failed on the
  Mac (`FAIL: macOS has both transports: a transport is empty`) and
  passed in the aarch64 container (14 checks, `PASS (64-bit)`); after it,
  `PASS (64-bit)` on the Mac (14 checks, under 2 s, no fixture process or
  temporary folder left), `PASS (64-bit)` in the aarch64 container, and
  in the x86_64 container `this host has no libcurl; required both
  transports empty` then `PASS (32-bit)`, and `PASS (64-bit)`.
  With the branch half in place `macos_harnesses.sh` gave `53 passed, 2
  skipped by name, 0 failed`; the video tree built (`426 files compiled,
  0 failed`, `OK: 33 narrowings in 19 files, all allowed`) and the
  headless tree linked (`OK: 705 weak references, 0 strong`).
- *Task 6, "Prepare the weapon icons on macOS".*
  `port/fast3d/weapon_worker.cpp`:
  - The file guard (`:4`) gains `|| defined(__APPLE__)`, and the Linux
    branch's `#elif defined(__linux__)` (`:188`) becomes `#elif
    defined(__linux__) || defined(__APPLE__)`.
  - `<sys/prctl.h>` moves into the `#else` of an `#if defined(__APPLE__)`
    that includes `port_macos.h`.
  - The worker's path comes from `portMacExecutablePath` under
    `__APPLE__`, with `readlink("/proc/self/exe")` in the `#else`.
  - On macOS the worker's environment drops any inherited
    `SDL_MAC_BACKGROUND_APP=` and sets `SDL_MAC_BACKGROUND_APP=1`. Through
    the `main` half's `portMacStayOutOfDock`, that keeps the worker out of
    the Dock (it is listed as `UIElement`) and away from the keys. The hint
    alone, without that function, left a worker in a bundle `Foreground`.
  - `prctl(PR_SET_PDEATHSIG)` stays in the `#else`. On macOS the worker's
    `main` calls `portMacDieWithParent`, because `GE_ICON_WORKER` is set.

  `port/fast3d/weapon_cache.cpp`: the guards of `prepare` and of the
  native preparation (`:361`, `:435`) gain `|| defined(__APPLE__)`. The
  About line for unsupported, "native preparation available on Windows and
  Linux", is no longer reached on macOS and is left as it is.

  Compiled only on macOS. `unifdef -U__APPLE__` of each file before and
  after differs only in those four guard lines, and each is the old line
  once ` || defined(__APPLE__)` is removed.

  [`scripts/port/macos_platform_strict_cases.py`](../scripts/port/macos_platform_strict_cases.py),
  registered by `macos_platform_cases.strict_cases`, adds three cases with
  the ROM, each with `GE_ICON_CACHE_DIR` in the case's folder (a name with
  a space):
  - (h) `GE_ICON_CACHE_FORCE=1` prepares in the foreground. The cache file
    `weapon-icons-v9-b6330846.cache` (the version, then the ROM's CRC-32)
    is written, and the next run logs `ge: icons: reusing validated cache`.
  - (i) `GE_ICON_CACHE_BACKGROUND=1` over 1,200 frames logs `ge: icons:
    background preparation ready`. `lsappinfo`, sampled every 0.2 s while
    they live (the `main` half's `Watch`), must list the game at least
    once, and no sample may list the game or its worker as `Foreground`.
  - (j) The game is killed with `SIGKILL` once its worker shows. A second
    later no process of the run is left. Until the kill, `lsappinfo` is
    sampled the same way and no sample may be `Foreground`. A killed game
    did not play, so it need not have been listed.

  Processes are found by the bundle copy's path in the case's folder, never
  by the bare name. Every case kills whatever of its own run is left.
  [`test_macos_platform_strict_cases.py`](../scripts/port/test_macos_platform_strict_cases.py)
  (6 tests) covers the name, the version and the judging of a background
  preparation. CI's `macos-arm64-tests` job runs it
  after `test_macos_platform_cases.py`.

  *Ran, in the worktree:*
  - Before the worker code (the `main` half only), (h) to (j) failed with
    `ge: icons: Weapon names (native preparation available on Windows and
    Linux)`.
  - With the worker code but before `portMacStayOutOfDock`, (h) and (j)
    passed and (i) failed: `Foreground`.
  - After the fix, (h), (i) and (j) passed. In (h) and (i) every sample
    listed the game and its worker as `UIElement` (printed by a scratch
    wrapper). (j) was not watched then; it is since review round 1, and
    with the watch it passed in `macos_platform: OK (10 checks)` with no
    `Foreground` sample. Whether its short-lived game was listed at all is
    not recorded.
  - With both halves, `macos_platform: OK (10 checks)`;
    `macos_harnesses.sh` gave `53 passed, 2 skipped by name, 0 failed`; the
    video tree built with `426 files compiled, 0 failed` and
    `OK: 33 narrowings in 19 files, all allowed`; the headless tree gave
    `OK: 705 weak references, 0 strong`; the mission smoke gave 20 `PASS`.
  - Step 4's cost figures are in the `main` half's Task 6 paragraph.
- *Task 7, "Choose save backups on macOS with the system's panels".*
  `port/fast3d/save_transfer.cpp`:
  - Under the file's existing `#ifdef __APPLE__` includes, `port_macos.h`'s
    comment names `portMacChooseFile`, and `<SDL_syswm.h>` is included for
    the game's `NSWindow`.
  - A new `chooseFileMac`, inside `#ifdef __APPLE__`, directly before
    `chooseFile`. It takes the `NSWindow` from `SDL_GetWindowWMInfo`
    (`SDL_SYSWM_COCOA`), lets the mouse go and shows SDL's cursor as
    `SDL_ShowMessageBox` does for a box, and calls the `main` half's
    `portMacChooseFile` with "Export Save" or "Import Save", the folder
    the Linux pickers start in (`startFolder()`: the last export's, else
    the home) and the suggested name. Afterwards it puts the cursor and
    the relative mode back as they were. The folder is read before SDL's
    state is changed, so that nothing between the change and its undoing
    can throw (review, fix round 1). A chosen path is returned and a
    cancel is the empty path.
  - -1 throws "The macOS file panel did not open, or returned a file the
    game cannot use.", which the existing code shows in its message box.
    -1 has several causes (no panel could be made, OK without a file, a
    path longer than the 4,096-byte buffer), the message is true of each,
    and the `main` half's log line names which. The first wording,
    "macOS could not open the file panel.", was false for a path too
    long (review, fix round 1).
  - *Keys typed into the panel.* SDL's application object hands every key
    AppKit dispatches to SDL's keyboard as well, a modal panel's
    included, and with text input on it feeds SDL's own text field. A
    name typed into the save panel would so queue key and text events
    for the game, and a typed grave would open the console once the panel
    closed. `chooseFileMac` turns `SDL_TEXTINPUT` off for the panel
    (`SDL_EventState`, restored after) and drops the queued
    `SDL_KEYDOWN` to `SDL_TEXTINPUT` events when it returns.
  - In `chooseFile`'s non-Windows branch, `#ifdef __APPLE__` returns
    `chooseFileMac(exporting, filename)` and the zenity and kdialog code
    is its `#else`, unedited. Nothing after the choice differs from
    Linux: Export writes the file and remembers its folder in
    `.save-transfer-folder`, Import validates, asks and restarts through
    MAC-002's `portMacExecutablePath`.

  Compiled only on macOS: `unifdef -U__APPLE__` of the file before and
  after gives the same text (275 lines, `cmp` silent).

  With this call the `main` half's panel is reached: Export and Import on
  a Mac open the system's panels and no longer end in "Install zenity or
  kdialog to choose save backup files."

  *Ran, in the worktree, with both halves (again, with the same lines,
  after fix round 1):* the video tree built
  (`427 files compiled, 0 failed`, `OK: 33 narrowings in 19 files, all
  allowed`, `OK: 702 weak references, 0 strong`); `macos_harnesses.sh`
  gave `53 passed, 2 skipped by name, 0 failed`; the hidden platform
  check gave `macos_platform: OK (10 checks)`. None of these opens a
  panel: a panel is on the screen whatever hides the game's window, so
  no automated run reaches this call.

  *Seen on the owner's screen (2026-12-05, 23:52 to 23:57, the
  controller's runs, announced, with both halves):* seven passes of the
  task's two scripts, each `PASS`. The `main` half's Task 7 paragraph has
  each pass's lines; in short:
  - *The premise* (one script): the Export panel over a 640x480 window
    and over the system's fullscreen, each also under Xcode's Main Thread
    Checker, and the Import panel over a window. The panel was a window
    of the game's process (windows, dialogs, sheets: 2,1,0), Escape was
    read as `cancelled`, the game ran on to its frame limit, exited 0 and
    joined the render thread, its window had the keys again 120 frames
    on, and the checker reported nothing.
  - *An export, end to end* (the second script): Return saved
    `iron-sights-saves-2026-12-05T23-53-20.json`. The save transfer
    driver's `validate` accepted it, and a copy in the script of the
    checks `test_save_transfer.py` makes of an export held (format,
    version, the SHA-256 of each of 3 files); that test itself was not
    run on the file. The box was dismissed with Return, and
    `.save-transfer-folder` named the folder.
  - *A second export to an existing name* (the second script): Return
    left the panel open and asking, two Escapes cancelled, and all 93
    placeholder files were still empty.

  *Not seen*, on the owner's list: the pointer drawn while the panel is
  up and hidden again afterwards; the picture behind the panel; that the
  fullscreen panel was on the game's own Space; the suggested name and
  start folder as shown; Replace; choosing a file to import, the
  confirmation and the restart; and that a key typed into the panel does
  not reach the game afterwards (the text input switch above is reasoned
  from SDL 2.32.10's source). The passes ran on the build from before
  fix round 1. On the build with the fixes the windowed premise pass was
  run once more (2026-12-06, 00:07, announced): PASS.

- *Task 8, "Fix four save transfer defects the 64-bit review recorded".*
  `port/fast3d/save_transfer.cpp`, `port/fast3d/posix_dialog.cpp` and
  `.h`, `scripts/port/test_posix_dialog.sh` and `.cpp`: the dialog
  runner's wait ends when the tool exits, a name typed without `.json`
  is asked about before an existing file of the longer name is replaced,
  a written export is no longer reported as failed, and one macro guards
  the X11 include and its use. Not macOS-only: the Linux builds compile
  these lines, no Windows build does; macOS compiles the runner (reached
  there only by the message box's fallback) and the third fix's line,
  and its panels are unchanged. [FORK-092](FORK-092.md) has the account
  and the checks.
- *Task 9, "Show the platform and processor in About".*
  `port/fast3d/about.cpp`: the dialog's text gains `Platform: <platform>
  <architecture>` after the `Builder:` line, from the `main` half's
  `portBuildPlatform()` and the existing `portBuildArchitecture()`
  (`port/include/port_build_arch.h`, now included), for example
  `Platform: macOS aarch64` and `Platform: Windows i686`. **In every
  build** (the owner's decision 3), so no `unifdef -U__APPLE__` sameness
  applies: the Windows, Linux, macOS and web dialogs all show it. Nothing
  else in the dialog moves: the blank line and `Weapon icons:` follow it
  as before, and the buttons and links are unchanged. The longest text
  the line can add is 26 bytes (the longest names have 7 letters each:
  `Windows` or `unknown`, `aarch64` or `unknown`), and the worst case of the whole text
  with an empty branch name is 527 of `text[2400]`'s 2,399 characters,
  leaving 1,872 for the branch name; `snprintf` truncates beyond that as
  before. [FORK-020](FORK-020.md) has the build identity's account.

  *Seen on the owner's screen (2026-12-06, about 00:47, the controller's
  announced run, by a task script kept outside Git):* the box, opened by
  the existing `GE_ABOUT` hook over a 640x480 window, was a dialog of the
  game's process; its text, read through System Events from that process
  only, held `Platform: macOS aarch64` right after the `Builder:` line,
  with the blank line and `Weapon icons:` after it; Escape closed it and
  the game ran on to its frame limit and exited 0. Not seen, and on the
  owner's list: the pointer over the box, and each link.

  *The Windows program.* `compare_win32.py commits main WORKTREE` says
  `different`: `.text` grows by 16 bytes, so what follows moves. Object
  by object (400 objects in each build, compared with `cmp`, then
  `llvm-objdump -d -r` by function and the non-debug sections' bytes),
  five differ:
  - `about.cpp.obj`: of its 9 functions only `_portAboutOpen` differs
    (`.text` 0xbf0 to 0xc00, `.rdata` 0x278 to 0x298: the format's new
    text and the two names).
  - `port_whats_new.c.obj`: Task 8's three `WHATS_NEW.md` lines, which
    every build compiles in (FORK-117): `.rdata` 0x3040 to 0x3160, and
    the four functions that hold the list's count (`_markNewest`,
    `_save`, `_load.part.0`, `_pushSection`). Task 8's own comparison
    said `identical` because it ran before its lines were added.
  - `weapon_worker.cpp.obj`, `enhanced_fonts_http.cpp.obj` and
    `save_transfer.cpp.obj` (Tasks 5 to 8): the same code and the same
    non-debug bytes; only debug line information differs.

  *Also ran:* in the x86_64 container `test_build_arch: PASS (32-bit,
  Linux)` and `PASS (64-bit, Linux)`, and the 64-bit gate; on the Mac
  the task check with both halves (`macos_platform: OK (10 checks)`, 20
  missions `PASS`, `53 passed, 2 skipped by name, 0 failed`).
- *Task 10, "Follow the macOS green button's fullscreen".*
  `port/fast3d/gfx_sdl2.cpp`, every line inside `#ifdef __APPLE__`
  (`unifdef -U__APPLE__` of the file before and after gives the same
  text, with its one literal NUL byte, in a character constant on the
  display probe's line, replaced by `@` on both sides first, since
  unifdef stops at it). The window's green button and Control-Command-F
  take it into the system's fullscreen and out without SDL, whose flags
  miss them. At each window event `mac_follow_system_fullscreen` reads
  where the system has the window (`portMacWindowIsFullScreen`, the
  NSWindow from `SDL_GetWindowWMInfo`); on a change it sets the game's
  fullscreen state as Option-Return would (`borderless_state` and
  `fullscreen_state`, the last windowed geometry kept for the way back),
  brings SDL's flags in line with `SDL_SetWindowFullscreen` (SDL's Space
  is already where the call asks, so nothing moves; Option-Return then
  leaves it as usual), logs `SDL: the system's fullscreen entered (or
  left) by the window's own control`, calls `portMacFullscreenFollowed`
  (`main`'s hook in `port_macos.h`, which nothing on `main` calls) and
  then the fullscreen callback, so `main`'s video.c sets the Display Mode
  to Borderless or Windowed and the hook arms its exit save for that
  change: a quit in the system's fullscreen keeps it, while a later
  Option-Return, Display Mode row or console change disarms it again
  (`portMacExitSavesDisplayMode`, FORK-093's Task 10 record). On the way
  out it does what `set_borderless_fullscreen(false)` does: after
  `SDL_SetWindowFullscreen(wnd, 0)` it sets the kept windowed size and
  place (`windowed_*`, when known) and calls `fit_window_to_display`, so
  a window that started fullscreen, or whose size AppKit or SDL recorded
  as the display's during the animation, comes back to its windowed
  frame, and `remember_window_geometry`, which runs next in the same
  event, keeps that frame (fix round 1). Each followed change also logs
  `SDL: system fullscreen follow: going in` (or `after the restore`)
  `, SDL reads WxH at (X,Y), windowed WxH at (X,Y)`: one line a change,
  from the window event, never a frame (fix round 2). And
  `gfx_sdl_set_dimensions` now calls `remember_window_geometry` after its
  change (inside its existing `#ifdef __APPLE__`): SDL sends no MOVED event
  for a place it set itself (its window already holds it) and no
  SIZE_CHANGED for an unchanged size, so a place the game set (the
  exercise's change 1, 800x600 at (120,120), the size it already had) was
  never kept: the way back from the system's fullscreen, and the ini, got
  the place from creation, (100,100). The first visible `roundtrip` showed
  it (fix round 2): the frame 120,88 before going in and 100,68 after
  leaving, both 800x632 points, which are the content's (120,120) and
  (100,100) under a 32-point title bar, while the run's `midas.ini` had
  saved `(100,100)` too; no cascade by AppKit was involved. A hidden plain
  exercise to 700 frames now saves `window 800x600 at (120,120)`. SDL's
  window event code is shared, so Windows and Linux probably keep the old
  place the same way; not checked there, and this change leaves them
  alone (an open item for the owner). SDL 2.32.10's Cocoa code sends no
  window event while the system animates (`windowDidResize` returns early
  in the transition, and the move and resize are sent at its end), and
  `SDL_SetWindowFullscreen` waits for a running transition before it
  returns, so the size is set after the animation; not measured, since a
  hidden window is never sent the toggle: the visible passes show it. A
  change the game made itself arrives with
  the state already set, and only the last value seen moves. With
  exclusive fullscreen chosen the state is not followed (the callback
  would call it exclusive). `remember_window_geometry` never keeps a size
  while the window is in the system's fullscreen, so its size is never
  saved as the window's. Only window events run it, not frames. Checks:
  the hidden window exercise with `GE_WINDOW_EXERCISE_SYSTEM=1` and with
  the plain exercise, under the Main Thread Checker (exit 0, no checker
  line; a hidden window is never sent the toggle); `tc.sh video`,
  `tc.sh platform` with 11 checks; the hidden plain exercise quitting in
  fullscreen by Option-Return's path leaves `fullscreen=windowed` in
  `midas.ini` and logs no `entered by the window's own control` line (fix
  round 1). The task check on this code with both halves: `macos_platform: OK (11
  checks)`, 20 missions `PASS`, `53 passed, 2 skipped by name, 0 failed`,
  the 64-bit gate, `test_start_input: PASS (64-bit)` in the x86_64
  container, and `compare_win32.py commits f2acf2e WORKTREE`: `identical
  in loaded code and data`.

  *Seen on the owner's screen* (announced runs, 2026-12-06,
  `visible-task-10-green.sh` from the session's workspace, the toggle
  sent by the game's own exercise, nothing clicked): `roundtrip`,
  `started-borderless` and `quit-in-fullscreen`, each also under the
  Main Thread Checker, all six `PASS` on this build. In the round trip
  System Events read `AXFullScreen` true then false, the frame
  `120,88,800,632` before going in and after leaving, and the game logged
  `going in, SDL reads 1728x1084 at (0,0), windowed 800x600 at (120,120)`
  and `after the restore, SDL reads 800x600 at (120,120)`; `midas.ini`
  kept 800x600 and Windowed. A game started in Borderless and taken out by
  the toggle came back as `800x600 at (100,100)`, saved 800x600 and
  Windowed. A quit in the system's fullscreen saved 800x600 and
  `fullscreen=fullscreen`. The checker reported nothing. On `main`'s
  build without this file's change (d3e9566) `quit-in-fullscreen` fails
  two checks: no `entered by the window's own control` line, and
  `fullscreen=windowed` saved. The first passes, on the code before the
  fixes above, are how the place kept from creation was found. What a
  person must still look at (the animation, no flicker, the pointer) is on
  the owner's list.
- *The final review's fixes (branch half).* `gfx_sdl2.cpp`'s
  `mac_follow_system_fullscreen` calls `portMacFullscreenFollowed` only
  inside the `if` that calls the fullscreen callback, so a follow before
  the callback is set leaves no announcement behind to arm the exit save
  at a later, unrelated change; and the comment on
  `remember_window_geometry` in `gfx_sdl_set_dimensions` says what the
  code does instead of naming a fix round. Both inside `#ifdef
  __APPLE__`: `unifdef -U__APPLE__` of the file before and after (its one
  literal NUL made `@` on both sides) is the same. In `save_transfer.cpp`
  one comment says why a `.json` name whose presence `fs::exists` cannot
  read is taken as absent (the question would claim a file that may not
  exist, and an export that cannot write says so); it is Linux code, so
  `unifdef -U__APPLE__ -U_WIN32 -D__linux__` differs by those two comment
  lines only and is the same with comments aside; `-D_WIN32` and
  `-D__APPLE__` are the same. The `#endif` before `chooseFile` is left as
  it was: a blank line on both sides of the macOS block changes either
  the Windows and Linux text or the macOS text by a blank line, which the
  review asked not to change. `WHATS_NEW.md`'s About line now cites
  FORK-020 with FORK-093; `whats_new.py embed`, what the game shows, is
  the same before and after. Checked with the Main half: see the
  paragraph before Validation.
- *After MAC-003, "Keep the weapon icon worker's log on Linux and
  macOS" (2026-12-07).* `port/fast3d/weapon_worker.cpp`, off Windows:
  the worker's stdout and stderr go to `worker.log` in its folder
  instead of `/dev/null`, and `keepLog` copies that file to
  `last-preparation.log` beside the cache (FORK-019, "The worker's log
  on Linux and macOS", has the reasons). With it on the branch: case
  (h) of the platform check requires the kept log
  (`macos_platform_strict_cases.py`, three unit tests), and the guide's
  row for (h). Checked in the branch's tree, hidden: case (h) `FAIL`
  before (`no last-preparation.log beside the cache`) and `PASS` after;
  the video tree `OK: 702 weak references, 0 strong`, `428 files
  compiled, 0 failed`, `OK: 33 narrowings in 19 files, all allowed`;
  the headless tree 600 frames run; `macos_harnesses: 54 passed, 2
  skipped by name, 0 failed`; `macos_platform: OK (14 checks)` and `OK
  (7 checks)` with `--no-rom`; the x86_64 gate `392` and `435 files
  compiled, 0 failed`, `OK: 3 unprototyped calls in 3 files, all
  allowed`; `OK: 24 truncating casts in 11 files, all allowed`; `0
  defect lines`; `compare_win32.py commits main WORKTREE`: `identical in
  loaded code and data; .buildid differs`; and on aarch64 Linux a video
  build's foreground preparation kept a 386-line log. No benchmark is
  owed: the worker is started once, at a preparation. *For the laptop:*
  merge `origin/main` into `macos/strict`, regenerate the gallery on the
  branch (no image should change: the file draws nothing), fast-forward
  `main` and push; on Windows `last-preparation.log` should be written
  as before, since Windows compiles the same text.

**`macos-arm64-oldest` removed (owner decision, 2026-12-11).** The job
that ran the unsigned package's check without a ROM and its crash cases
on GitHub's `macos-15` image (MAC-006 Task 0) is gone from
`.github/workflows/windows-release.yml`. GitHub seldom gave it a runner:
on 2026-12-11 it was cancelled after about 15 minutes without a step in
every run, and since the workflow's runs on a branch queue one behind
another (`concurrency`, no cancelling; they no longer do,
[FORK-139](FORK-139.md)), the run waiting for it held back
the next run on `main`. `publish` never needed it. The package is now run
only on `macos-26` and the owner's Mac; macOS 11 to 25 are held by the
compiler's availability errors and the packager's `minos` checks alone,
as `macos.md` says.

**MAC-007 (2026-12-11): HDR Output.** The plan listed HDR output as a
non-goal; the owner asked for it on a Mac with an XDR display, and it is the
plan's seventh milestone, added after the plan closed. What it does, what
was measured for it and its checks are in [FORK-082](FORK-082.md), "HDR
Output on macOS"; the guide's window section has the three things a later
change must keep. What it means for this entry's rules:

- **Files.** The AppKit calls are in a new macOS-only file,
  `port/src/port_macos_edr.c` (`port/include/port_macos.h`; `-Wall -Wextra
  -Werror`; `test_macos_edr.c` in `test_macos_host.sh`), with a table of
  the messages it sends, checked before any is sent, as the panel file
  has. `port_macos_panel.c` exports its check of one message
  (`portMacMessageIsThere`) for it. No Objective-C is compiled.
- **Edits under `port/fast3d/`** are inside `__APPLE__` (and not tvOS),
  with one exception: in `gfx_hdr_dxgi.cpp` the line that opens the
  presenter's stubs went from `#else` to `#elif !defined(__APPLE__) ||
  TARGET_OS_TV`, because a Mac's presenter functions are in
  `gfx_sdl2.cpp`, beside the window they act on. Windows compiles the
  branch above it and every other platform the stubs, as before.
- **Shared files outside the renderer:** the settings rows moved from four
  copies of a Windows test to two macros in `port_graphics_render.h`, and
  that header's HDR states gained `PORT_HDR_RESTART`, which only a Mac's
  renderer sets. A Windows or Linux build has the rows and notes it had.
  HDR Brightness (2026-12-12) added a third macro,
  `PORT_HDR_BRIGHTNESS_AVAILABLE`, true only on macOS, and one field,
  `hdr_brightness`, to the settings the renderer reads; every platform
  reads and saves the key, and only a Mac has its row or uses it.
- **Branch.** Made on `claude/hdr-mac-1693b0`, cut from `main` while
  `macos/strict` stood 212 commits behind it. The owner had it committed
  to `macos/strict` on 2026-12-12, once that branch had been brought up
  to `main` for the pipeline warm-up (FORK-134), which it now sits on.
  Its renderer files are strict tier and the gallery is pending on it
  (`midas.galleryDefer`): it reaches `main` through the laptop's
  regeneration, as the other strict-tier macOS work did.
- **Platform check:** case (o), HDR Output saved on, with HDR Brightness
  at 50% since 2026-12-12, in `macos_platform_strict_cases.py`; 15 cases
  with the ROM.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Tasks 6 to 8,
2026-12-29): the Mac build on SDL 3.4.18.** Made from the Windows laptop
over SSH, on a copy of the sources in a folder of its own on the Mac (M4
Max, macOS 27.2.1, Xcode 27.3); every run hidden, out of the Dock and with
folders of its own. Nothing is published and nothing installed.

- **SDL.** Every Mac tree links the SDL 3.4.18 that `macos_build.py`
  builds from the pinned source archive (SHA-256 checked, as the other
  builds pin it), without SDL's tests and examples; `--sdl-only` builds
  it under `build/mac/deps` and stops. `CMakeLists.txt` looks there
  (`SDL3_MACOS_ROOT`, in place of `SDL2_MACOS_ROOT` and Homebrew's
  prefix) and links `lib/libSDL3.dylib`; a release tree bundles
  `libSDL3.0.dylib` and `SDL3-LICENSE.txt`. Nothing comes from Homebrew
  but `bash`, `ninja` and `pkgconf`.
- **What Apple clang refused in upstream 1.1.0's code, each guarded for
  Apple and left as written elsewhere:** `port/include/port_game.h`
  declares `sprintf`, which Apple's `<stdio.h>` defines as a macro;
  `port/src/harness_level.c` declares `strchr` of `char`, where on Apple
  `<stdio.h>` brings in the game's `include/string.h` and its `strchr` of
  `unsigned char`; `port/src/crash_handlers.c` includes `<ucontext.h>`,
  which Apple's SDK refuses without `_XOPEN_SOURCE`. One edit is for
  every build and changes no program: `port/include/watch_internal.h`
  names `struct WatchContButtonPositions` before the two prototypes that
  take it, which clang otherwise reads as local to each. FORK-027 has the
  two guards in the original game's files. The Apple form `main` has in
  `src/game/stan.c`, for clang's sanitizer, is not on the branch: the
  debug block it sat in is gone with upstream's file.
- **The window.** `port/src/video_thread.c` takes the `NSWindow` for the
  system's fullscreen from SDL3's window property
  (`SDL_PROP_WINDOW_COCOA_WINDOW_POINTER`) where SDL2 had
  `SDL_GetWindowWMInfo`. The rest of the Mac's window code came across in
  UPS-002's `gfx_sdl3.cpp`.
- **Three faults the checks found, each fixed under `__APPLE__`:**
  1. *Pixels a point.* Upstream 1.1.0 sets `allow_hidpi` on every
     platform (`port/src/video.c`), which overrode the fork's rule that a
     run with `GE_WINDOW` set draws one pixel a point: the hand gallery
     refused its 1920 x 1080 captures, which came out 3840 x 2160. The
     block is compiled out on Apple, where the fork's rule stands.
  2. *The draw.* Upstream 1.1.0 streams vertices into a ring with
     `glBufferSubData`. Apple's OpenGL is drawn through Metal, and that
     call into a buffer a queued draw still reads waits for the GPU at
     every draw: Cradle took 10.3 ms a frame to draw against 1.4 ms.
     `GL_STREAM_DEFAULT` in `port/fast3d/gfx_opengl.cpp` is 0 on Apple
     (a `glBufferData` a draw, as before the merge) and 1 elsewhere;
     `GE_GLSTREAM=1` is the ring there too. The browser build is 0 as well
     since the owner's sitting (FORK-130). `GE_GLSTREAM=2` (the ring,
     mapped unsynchronized) measured about a fifth quicker than 0 and is
     left for a change of its own.
  3. *A pipeline made in play.* FORK-134 has it: upstream's solid-core
     pass asked for a second Metal pipeline the warm-up did not make.
  FORK-022 has a fourth, in a tool: the gallery's frame cap.
- **Tools and lists.** `package_macos.py`, `package_macos_checks.py`
  (`bundle_sources` names `libSDL3.0.dylib` and `SDL3-LICENSE.txt`),
  `macos_platform.py` and `macos_platform_cases.py` (a build is watched
  in the Dock when `otool -L` names `libSDL3`), `test_pointer_bits.sh`
  (the Mac video link names `libSDL3.dylib`; a missing `SDL3_MACOS_ROOT`
  is refused by name) and their tests name SDL3.
  `lp64_narrowing_clang.txt` lists 31 narrowings in 18 files, two fewer:
  clang no longer lists `src/music.c`'s two on the branch's sources.
  `harness_widths.sh` takes a Mac harness's SDL3 from the checkout's
  `build/mac/deps/sdl`. [The guide](../scripts/port/macos.md) and the
  rules page say SDL3.
- **Checked on the Mac.** `build/mac/headless` and `build/mac/video`
  build with the two warnings `main` has (the linker's `__DATA,__common`
  alignment; `-Wnull-character` in `port_mission_record_card.c`);
  `macos_link_check.py` `OK` (706 and 702 weak references, 0 strong).
  The gate compiles 450 and 503 files with 0 failed and `narrowing
  --check` passes. `lp64_boot.py --expect-run --frames 600` `OK`;
  `macos_no_rom.sh` `OK`; `macos_harnesses.sh` 71 passed, 2 skipped by
  name, 0 failed; `macos_platform.py check` `OK (16 checks)` with the ROM
  on the video build, the Dock watched, and `OK (7 checks)` without it on
  the headless one; the window exercise under the Main Thread Checker
  exits 0, and 40 of 40 quit runs joined the render thread. Mission
  smoke: 20 `PASS` headless and 20 `PASS` with video. Play sets: `OK: 117
  of 117 cases` headless and `OK: 119 of 119` with video; both sound
  captures have signal. `lp64_play.py peaks --budget` fails only on four
  FORK-146 tables that have no budget line, as on `main`.
  `test_macos_build.py`, `test_package_macos.py`,
  `test_macos_platform_cases.py` and `test_harness_widths.sh` pass.
- **Pictures.** The hand gallery of the branch's game beside `main`'s,
  both rendered on this Mac, hidden: `Changed cells: 0 of 146`.
- **Frame cost** (`bench.py run --smoke --hidden`, three repeats, `main`
  built against SDL2 then the branch, one session; hidden figures).
  Render ms, `main` then the branch. Default preset: Cradle 1.40, 1.46,
  1.43 against 1.33, 1.36, 1.38; Dam 1.29 against 1.27; Temple with four
  players 1.93 against 1.87. Matched preset: Cradle 0.73 against 0.66,
  Dam 0.44 against 0.43, Temple 0.57 against 0.52. Frames a second
  differ by less than the runs' own range of 3 to 11%. **Dam's load is
  longer:** 69 ms against 48 with the default preset and 51 against 30
  matched, about 21 ms, the rise the Windows game (UPS-002) and the
  browser build (UPS-004 Task 5) also show since the merge; Temple's is
  27 against 26. It is the stage's one figure worse than `main`'s and is
  stated as the merge's price, not traced. `GE_PROFILE` writes nothing on
  a Mac, so no profile was read.
- **Late loads** (`late_load_audit.py --no-pack`, 26 stages, a freshly
  built game, hidden, beside `main`'s on the same Mac): 16 stages log the
  same late events as `main`; the six arenas log 4 fewer late uploads
  each, Control and Facility 2 fewer, Surface 2 fewer and Surface 2 (the
  stage) 1 fewer; none logs more, and the branch logs no late pipeline
  where `main` logs five.
- **The package.** `macos_build.py` built the release tree (`sdl 3.4.18`,
  Apple clang 21.0.0, Sentry 0.17.4 at the pinned commit, no extra
  defines) and `package_macos.py` the image, 4,523,154 bytes, and the
  update archive, 4,476,197 (the published release's are 3,849,149 and
  3,792,948: SDL3's library is the larger). `package_macos.py check`
  `OK (6 checks)` with the ROM (the platform cases on the image and on a
  copy, the 20 missions from the image) and `OK (5 checks)` without;
  `rom_leak.py scan build/mac/dist` `OK: no ROM in 67 files`. The package
  is not published. *A condition of this Mac:* the tool's `xcrun
  --show-sdk-version` fails while the selected SDK is the Command Line
  Tools' (27.2), so the first run stopped after the link, writing no
  `macos-build.json`; with `SDKROOT` naming Xcode's SDK (27.3) it runs
  whole. `main`'s tool makes the same call; the tool is unchanged.
- **The comparison build** (`-DGE_COMPARE=ON`, the 38 cases twice, each
  run agreeing with itself) against the aarch64 container's on the same
  Mac: `sim` identical headless and with video under both profiles (38
  streams), `snd` identical under both (24), and `gfx` identical under
  the default profile (38). Under `--profile all` every case's `gfx`
  differs from its first picture in one call, the colour grade's
  settings: the profile turns HDR Output on with HDR Brightness at 100%,
  where a Mac's peak (`gfx_sdl_mac_edr_peak`, MAC-007) is 1 and Linux's
  is the profile's 1000 over 200. `main`'s two builds, made and run for
  this, differ in the same call with the same two digests, so the
  difference is older than the merge (since MAC-007, after which no
  record shows this comparison run under that profile). No `a64:mac`
  line was written and the guide's "all must be identical" was left: it
  is `main`'s to settle, by a fixed peak in a comparison build or a line.
- **Not done here.** A person's checks wait for the owner's sitting: the
  ROM and save panels, a dropped file, the system's fullscreen seen,
  HDR Output's brightness on the screen, the updater's dialogs, a
  controller's trigger effect, sound by ear, and the watch-raise speed
  after a fullscreen switch (the fault from the owner's Windows play).
  `test_sentry_macos.py` was not run (it downloads `sentry-cli`, which
  was not asked for). CI's macOS job has not run on the branch with
  these changes.
