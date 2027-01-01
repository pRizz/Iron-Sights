# 64-bit, macOS and Windows x64: rules for a change

These are the detailed rules for work on the native 64-bit port, the macOS
build and the Windows x64 build. They were bullets of
[AGENTS.md](../../AGENTS.md) until 2026-12-05 and were moved here word for
word, so that a session on other work does not load them (FORK-012). They
bind as AGENTS.md does. AGENTS.md keeps the rules that every C, C++ or
build change must follow and says which section here to read before which
work. A new rule of this kind is added here.

The plans these rules serve are the [64-bit plan](native_64bit_plan.md), the
[macOS plan](macos_plan.md) and the [Windows x64 plan](windows_x64_plan.md);
the [64-bit Linux guide](linux_64bit.md) and the [macOS guide](macos.md)
have the images, builds and runs.

## macOS trees and checks

macOS trees and their run output live under `build/mac/` (`headless`,
`san`, `cmp`), never in `build_win` or `build/lp64`; a macOS configure is
64-bit and arm64 only, and CMake refuses another. The check of a change on
a Mac (MAC-001, [the macOS guide](macos.md)) is `cmake -S .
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
the `port/src/port_macos*.c` files (`port_macos.c`, `port_macos_data.c`,
`port_macos_panel.c`), each compiled under `-Wall -Wextra -Werror` and
kept under 500 lines; an edit to a shared file is behind `__APPLE__`
or CMake's `APPLE` and still owes the Linux gate and `compare_win32.py`.
A harness takes compiler- and linker-specific flags from the helpers in
`scripts/port/harness_widths.sh`, never a GNU flag by name.

No automated run on a Mac reads or writes the player's folder,
`~/Library/Application Support/Iron Sights`, or the weapon icon cache,
`~/Library/Application Support/IronSights`: every run gives `GE_DATA_ROOT`
or `HOME`, and `GE_ICON_CACHE_DIR`, folders of its own under its work
folder (`macos_platform.py`, `lp64_play_run`, `bench.py` and
`late_load_audit.py` do), and a new tool that starts the game on a Mac
does the same. A new file the game expects in its root joins
`portMacSeedDefaults` (`port/src/port_macos_data.c`), the stand-in
bundle's list (`DEFAULT_FILES` in `scripts/port/macos_platform_cases.py`)
and the packager's list, in the same change. A child process the game
starts is hidden and kept out of the Dock (`SDL_MAC_BACKGROUND_APP=1` in
its environment, honoured through `portMacStayOutOfDock`) before it is
first run; the platform check's `lsappinfo` watch, which fails a run
listed as a Foreground app, stays on for every video case.
`test_harness_widths.sh` fails on a workflow line that names a
`scripts/port/` path the tree lacks. (Until 2026-12-20 strict-tier macOS
work lived on the branch `macos/strict`, with rules here for committing
from its working tree; the branch is retired with the gallery gate,
FORK-022.)

The package (MAC-004, "The package" in [the macOS guide](macos.md)) is
made only from a release tree, which lives in `build/mac/release` with
its pinned SDL3 built in `build/mac/deps` beside it, both by
`macos_build.py`; a development tree links that same SDL3 (FORK-148,
UPS-004: `macos_build.py --sdl-only`; nothing comes from Homebrew) and is
never packaged. Every file the package carries is on the packager's list
(`bundle_sources` in `scripts/port/package_macos_checks.py`), and the
check compares the bundle with that list, so a file joins the bundle by
joining the list in the same change. An image is made with `hdiutil
create -srcfolder`, never `makehybrid`, whose files carry a Finder
attribute that codesign refuses. Nothing edits a bundle after it is
signed: the packager signs the library, then the bundle, last, and a
change after that is a new bundle from the release tree. A run of a
bundle with the real identifier (`io.github.prizz.iron-sights`) is hidden,
has a `HOME` of its own, attaches an image with `-nobrowse`, never goes
through `open` or Launch Services, and leaves no defaults domain,
preferences file or saved state of the identifier in the real home;
`package_macos.py check` reads them before and after and fails on a new
one.

## The macOS window

The macOS window (MAC-002, [the macOS guide](macos.md#the-game-in-a-window)):
macOS work is committed to `main` like any other (owner decision,
2026-12-20: the hand gallery gate that kept edits under `port/fast3d/` on
the branch `macos/strict` until the owner's laptop regenerated the gallery
is retired, FORK-022). The check adds, to the headless lines above, `cmake
-S . -B build/mac/video -G Ninja -DCMAKE_BUILD_TYPE=Debug
-DGE_POINTER_BITS=64 -DGE_VIDEO=ON -DCMAKE_EXPORT_COMPILE_COMMANDS=ON &&
cmake --build build/mac/video`, the gate and `narrowing --check` over
`build/mac/video`, and `python3 scripts/port/audit_buffers.py
--mission-smoke build/mac/video/IronSights --rom ROM --video --frames
1800 --jobs 4 --output build/mac/smoke-video/missions.json` (20 `PASS`).
SDL3 comes from `SDL3_MACOS_ROOT` (the checkout's `build/mac/deps/sdl` by
default, built by `macos_build.py --sdl-only`); the link names that one
library. An automated run on a Mac is hidden: the
tools give a video case `SDL_VIDEODRIVER=cocoa`, `GE_WINDOW_HIDDEN=1` (a
real Cocoa window that is created and never shown) and
`SDL_MAC_BACKGROUND_APP=1`, and refuse them from `--env`;
`audit_buffers.py --visible` and a hand-started game are the shown ones,
and a run that shows a window on the owner's screen is announced first.
A run with `GE_WINDOW` set keeps one pixel a point (no Retina), so its
pictures and digests compare with Linux's; `GE_HIDPI=1` or `0`
overrides for a measuring run. Every macOS edit under `port/fast3d/` is
inside `#ifdef __APPLE__`, or FORK-093 says why not. A change to the
window's code runs once under Xcode's Main Thread Checker with
`GE_WINDOW_EXERCISE` (the guide has the line): window queries stay on
the main thread. The system pointer over the game is hidden by the window
server's count (`portMacPointerSetHidden`, set each poll in
`input_pc.c`), not by `SDL_ShowCursor` alone, which macOS 27 does not
honour once the mouse moves: a change to the mouse's capture, to window
focus, to fullscreen or to a system dialog keeps the pointer hidden over
the picture of a game in a window and all over the screen of a
fullscreen one (owner decision, 2026-12-05), and shown everywhere else,
and is checked with real mouse movement, since a warped pointer and a
hidden window never show the arrow. Each box or panel the game adds or
first reaches on macOS is checked by a person, announced, with real mouse
movement, in a window and in fullscreen: the pointer is drawn while it is
up and hidden again over the game afterwards. A script that drives a
visible check posts a key only to a process it has just read as frontmost
by its process id and types no path into a panel. AppKit is called from C
through `objc_msgSend` (there is no Objective-C compiler), on the main
thread only; a new AppKit message is a row of the type-checked table in
`port/src/port_macos_panel.c`, compared with the running system before it
is sent (`portMacPanelMissing`, and `test_macos_host.sh` against AppKit),
so that a wrong selector or type is a message and not a crash.

## Windows x64 trees and runs

CI's tests job
also configures a MinGW x64 video tree (`build/lp64/gate-mingw`, with
`cmake/mingw-x86_64.cmake` and without the RetroAchievements client, whose
files use MinGW's own `math.h` and would change what `unprototyped
--check` counts) and runs `lp64_diagnostics.py gate`,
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

## ROM data converters

ROM data converters (LP64-004) are `port/src/romconv_*.c`, declared in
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
pool's largest use (`portPoolUse`, `port/include/port_pools.h`; before
FORK-146 `portLp64PoolUse`, in `port_lp64.h`) at each stage unload and at
exit, never per frame. A 32-bit build prints them as `ge: pool peak`. The
frame pools grow (`port/include/port_dyn.h`), so a level that needs more than
`lp64_budgets.txt` gives prints a size the budget does not list and fails
its check. One pool is `high arena`
(LP64-006 Task 11b): `portAllocHigh`'s 64 MB (`port/src/pcsched.c`), which
only grows, so its line shows all it holds since the game started. At 64
bits the models' converted display lists are its blocks, and
`port/src/port_gdl_store.c` gives a block back when a later model load
writes its image over the node record that pointed at it, then hands it to
the next list it holds (`port/include/port_gdl_store.h` has the rule).
Code that keeps a model list's address must not keep it past that model's
image; a 32-bit build still takes a new block for every list of every load.

## The play harness

`scripts/port/lp64_play.py` (LP64-005) runs named sets of 64-bit game runs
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

## The play harness with video and sound

`lp64_play.py run --video [--shots N] ...` runs a `GE_VIDEO` executable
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

## Comparison builds

`-DGE_COMPARE=ON` (LP64-006) configures a comparison build: the in-tree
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

## The equivalence runner

`scripts/port/lp64_equiv.py` (LP64-006) runs the comparison's 38 cases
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
differ between two seeds. The `coop` set, outside the 38, plays Dam with
two Co-Op players and Silo with four (FORK-148). The `modes` set, also outside
the 38, plays a match of each of upstream 1.1.0's modes, one in a mirrored
arena. A demo is paced, so its `sim` stream is its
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

## Storage sizes and sanitizer builds

Storage for a record or a display list is sized by `sizeof` of what it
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

## Reviewed overlays and pointer-only types

Every place the C sources read a record through another type has one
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
pointer-only type fails it until the type has its row. `gate-video` is
configured with `-DGE_RETROACHIEVEMENTS=ON` (since 2026-12-26), so the
client's files (FORK-136) are scanned and its `RaCall` is on the list;
over a video tree without the switch the check says `no longer
pointer-only: RaCall`, which means the tree lacks the client, not that
the line should go. A type in code that only another tree compiles (the
MinGW tree's Windows-only files, a macOS or Apple TV tree's, a test or
study build's) is not scanned and is judged by hand. A new member
access through a listed view type is not caught: it updates that type's
row and its probe assertion by hand. A `defect` line is temporary: its
reason starts with its owner (`Task N:`, `strict:` or `undecided:`), and
the fix takes the site off the list or changes its verdict in the same
change. CI's tests step runs `check --no-defects`, which also fails while
any `defect` line remains, naming each; run it before pushing a change to
C or C++.

## The 64-bit diagnostics gate

At `GE_POINTER_BITS=64`, C and C++ that mix pointers with 32-bit integers do
not compile: `CMakeLists.txt` gives 64-bit C `-Werror=int-conversion
-Werror=pointer-to-int-cast -Werror=int-to-pointer-cast` and 64-bit C++
`-Werror=int-to-pointer-cast` (C++ rejects the other two by itself) instead
of `-w`, and switches off by name each other warning class the 64-bit build
printed that has a `-W` option. The C log is clean; the C++ log keeps
eleven warnings that have no option, in `port/fast3d` (the comment beside
the flags lists the classes, with counts). CI's tests job
configures a 64-bit headless tree (`build/lp64/gate`) and a 64-bit video
tree (`build/lp64/gate-video`, with `-DGE_RETROACHIEVEMENTS=ON`, so the
client's and rcheevos' files are held to the gate and the checks after
it), builds only their `ge_buildinfo` target, and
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

## Asset classes and named stops

All ten ROM asset classes are converted at 64 bits: each entry of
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
