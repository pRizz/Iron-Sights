# FORK-148 — Upstream 1.1.0 merge plan

**Status:** a plan, drafted on 2026-12-27 at the owner's request after a
read-only study of upstream's 1.1.0 release, and accepted by the owner the
same day with its recommendations ("Accept as recommended"). Documentation
and repository rules only: no upstream code is merged, the comparison
baseline in [FORK_CHANGES.md](../FORK_CHANGES.md) is unchanged at
`adfbbf81`, and the plan's own status table has UPS-000, the SDL3 probes,
done (2026-12-27), UPS-001, upstream's Cleanup commit, done on the
`upstream-1.1.0` branch (2026-12-27), UPS-002, upstream's Core commit,
done on the 32-bit Windows build there (2026-12-28), UPS-003 done there on Windows x64 and Linux
with the owner's play of the x64 game and the Linux packages built and
checked (2026-12-29), UPS-004, the browser, the Mac, Apple TV and the
aarch64 container on SDL3, done there with the owner's sittings
(2026-12-30), UPS-005, upstream's Rendering commit, done there with the
owner's play on Windows x64 (2026-12-30), UPS-006, upstream's
Input and sound commit, done there with the owner's play (2026-12-30),
UPS-007, upstream's Menus and options commit, done there with the owner's
play (2026-12-31), UPS-008, upstream's Gameplay commit, done there with the
owner's play (2026-12-31), UPS-009, upstream's Co-Op and split screen
commit, done there with the owner's play waived (2027-01-01), UPS-010,
upstream's Multiplayer commit, done there (2027-01-01), and
UPS-011, the release commit and the landing, done on 2027-01-01. The branch
is on `main` as the merge commit `524a8057`; [FORK-150](FORK-150.md) says what
the game is since. One of the plan's first nine questions had
no recommendation and is still open (below); the owner's tenth decision
came out of the probes.

**Inherited behaviour:** the fork's baseline was upstream from before 1.1.0
until the landing, and is 1.1.0 since. Upstream released it on 2026-12-24 as
nine commits on top of the older baseline, ending at
`9930e8cc922476274940f2c0f8b5c22e29961cbc`.

**Now:** [the plan](../scripts/port/upstream_1_1_0_merge_plan.md) records
what the study measured, the approaches weighed, a design, twelve milestones
(UPS-000 to UPS-011) and the owner's decisions with the alternatives not
taken. `AGENTS.md` names it among the accepted plans, and adds two rules for
sessions on other work: upstream 1.1.0 code reaches `main` only through the
`upstream-1.1.0` branch, and until that branch lands a change on `main` to
one of the ten files upstream broke up is kept small. Its main findings:

- A trial merge of `main` at `3e6c59f2` with upstream's tip, made in memory,
  conflicts in 137 files and 543 hunks; the Core commit (`9b25caee`) carries
  472 of them. Upstream broke up ten files the fork has changed heavily
  (`front.c`, `gfx_pc.cpp`, `input_pc.c`, `video.c` and others) and removed
  nearly every `TARGET_N64` path.
- Upstream's 64-bit build keeps pointers in 32-bit words and pins the
  game's memory below 2 GB. The 64-bit plan measured that a 64-bit ARM
  program on macOS cannot map memory there, so the fork's design (FORK-089)
  stays on every 64-bit build and upstream's is not taken.
- Upstream's input, video and sound code is SDL3 with no SDL2 path, and it
  supports Windows and Linux only. Every platform moves to SDL3, with
  probes on the browser, Apple TV and the Mac before any merge.
- Features both sides built (HDR, sharp text, the render thread, adaptive
  triggers, the on-screen keyboard, crash reports) are listed for the owner
  to choose between at their stages; the study did not read upstream's side
  of them.

The decisions, in short: merge in stages on a long-lived branch; keep the
fork's 64-bit design; SDL3 everywhere; ordinary work goes on on `main`;
upstream's SDL_GPU (Vulkan) renderer is built off in the first merged
release; 32-bit Windows stays a download; 64-bit and every platform are
restored after the Core commit before the next upstream commit is taken;
the benchmark tools keep their 1.0.2b stock build and gain a 1.1.0 one.

**Still open:** whether upstream's new settings (License to Kill and Dark
LTK, Cheat Hints, Skip Intro, the multiplayer Cheats page) are looked at for
pausing achievements, although the fair-play rule covers only settings the
fork adds (FORK-136). The plan asks it again before those stages.

**UPS-000 (SDL3 probes), done on 2026-12-27; its one stop decided by the owner:**
[its plan](../scripts/port/upstream_1_1_0_ups_000.md) was drafted and
accepted on 2026-12-27. It asks 24 questions of SDL3 on the browser, the
Mac and Apple TV (eight each), each traced to something the fork's SDL2
code does there today, and marks the ones whose "no" stops the merge for
the owner. Small programs that contain no game code answer them.

The browser probe is written and was run that day on the Windows laptop:
[probe_web.c](../scripts/port/sdl3_probe/probe_web.c) and its page, built by
[sdl3_probe.py](../scripts/port/sdl3_probe.py) in the pinned Emscripten
image with the link options it reads from `cmake/emscripten.cmake`, against
the toolchain's SDL3 port (3.4.2) and SDL3 3.4.18 built from source. The
builder also writes the pause analysis of `web_asyncify.py` on the probe's
link, every place SDL3's sources pause for the page, the SDL internals
`port/web/lifecycle.c` needs, and which of the 698 SDL names upstream uses
([the list](../scripts/port/sdl3_probe/upstream_names.txt)) the built
headers lack. What it found, in the app's browser pane (Chromium):

- SDL3 links with the game's browser options and runs the program's own
  loop; no question that stops the merge was answered "no".
- SDL3 keeps `SDL_HINT_EMSCRIPTEN_ASYNCIFY`, and each of the four places it
  pauses for the page is behind it. With it off, 600 frames ran under
  `asyncify-asserts` with the event pump called through a pointer; with it
  on, the same build aborts at once, so the check catches what it is for.
- The page keeps its canvas: the pixel size follows `SDL_SetWindowSize`
  and the CSS size stays the page's.
- The three SDL internals the page's pause needs are still defined, with
  new signatures; `SDL_ResetKeyboard` is public.
- There are no threads, so upstream's audio thread cannot run there; an
  audio stream plays without one.
- The browser build should pin 3.4.18 from source: 3.4.2 lacks
  `SDL_GAMEPAD_TYPE_STEAM`, which upstream's code uses.
- For UPS-004 to measure on the game: with SDL3, 201 of the probe's 1,030
  functions reach a pause on paper, mostly through `SDL_ShouldInit >
  SDL_Delay`, so more of the game would be instrumented than with SDL2.

For the owner's sitting `sdl3_probe.py serve` puts the built probes on the
laptop's network address for a set time, over http and over https with a
throwaway certificate, and keeps the lines each device's page sends back in
`build/sdl3-probe/sitting`; the page also prints what the browser itself
offers and sees. The owner ran the 3.4.18 build that day in Chrome on the
laptop and on an iPad (Chrome there, which is WebKit):

- The automated answers were the same on both as in the first run.
- Pointer lock works in Chrome; the tablet's browser has no pointer lock,
  and a touch arrives there, both as a touch and as a mouse SDL3 makes from
  it.
- At creation SDL3 gives a canvas that the page sizes by CSS that CSS size
  as the window's size, whatever was asked; a size set afterwards with
  `SDL_SetWindowSize` is kept. The tablet showed it and Chromium at a
  narrow viewport confirmed it. The probe's canvas answer was changed to
  rest on the size set afterwards, since that is how the game sets it.
- A controller arrives in Chrome: the browser reported a DualSense and
  SDL3 added it and sent its buttons. None was tried on the tablet.
- The owner ran the probe with the tone and reported that test done.

That answers the browser's eight questions. The browser probe's builds and
the sitting's reports were local, under the ignored `build/sdl3-probe` on
the laptop, and are removed; the answers and the lines they rest on are in
UPS-000's plan.

The Mac and Apple TV probes were written and run the same day by a session
on the owner's Mac: [probe_mac.c](../scripts/port/sdl3_probe/probe_mac.c)
with its sitting and its AppKit part beside it, and
[probe_tvos.m](../scripts/port/sdl3_probe/probe_tvos.m), a tvOS app. The
builder's `mac` and `tvos` commands
([sdl3_probe_apple.py](../scripts/port/sdl3_probe_apple.py)) build SDL3
3.4.18 from the checked archive with the configure lines `macos_build.py`
and `tvos_build.py` give SDL2, apply no patch, and run the Mac's probe with
its window hidden and Apple TV's in the tvOS simulator, which is left as it
was found. What they found:

- On the Mac no question that stops the merge was answered "no". SDL3
  builds as an arm64 library at the release's deployment target; an OpenGL
  4.1 context draws and swaps on a second thread, and
  `SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH` keeps its name (a control run with it
  off hangs after a resize, so the test catches what the hint is for); the
  `NSWindow` comes from `SDL_PROP_WINDOW_COCOA_WINDOW_POINTER`; points and
  pixels are both right on the Retina display; a window never shown draws a
  whole picture; and a framebuffer asked for with `SDL_GL_FLOATBUFFERS`
  comes back float and keeps values above 1.0.
- On Apple TV SDL3 builds static for both SDKs and starts with no patch: it
  has scene support of its own, so a window appears on tvOS 27 and a
  message box shows before any window, which leaves two of the three hunks
  of `sdl2-scene.patch` with nothing to be rewritten for. The program
  starts through `SDL3/SDL_main.h`, the background's events arrive (each
  twice), a virtual joystick of gamepad type arrives as a gamepad, and a
  tone stops in the background and goes on after it.
- **One stop: OpenGL ES on Apple TV.** SDL3's CMake build turns its OpenGL
  ES code off for tvOS with no option to turn it on, and tvOS has no other
  OpenGL; the probe built so cannot make a context. Built with
  `SDL_VIDEO_OPENGL_ES` and `SDL_VIDEO_OPENGL_ES2` defined on the compiler's
  command line, as SDL3's own Xcode configuration defines them, and with no
  file of SDL3 changed, it makes an ES 3.0 context and draws, on a second
  thread too. That is recorded as "yes, with this change". Asked whether
  the merge goes on with it, the owner answered "Go on with it" on
  2026-12-27, which is the merge plan's decision 10.

The owner held the Mac's sitting that day (`mac --sitting`, every step
answered), which answers the Mac's eight questions with no stop:

- The system's fullscreen, entered by the program and by the green button,
  reports its state through SDL3's two events and can be left by the
  program.
- Keyboard, mouse in relative mode, a DualSense with rumble and a trigger
  effect, the clipboard, a two-button message box and a dropped file all
  work, and the tone was heard.
- Brightness above 1.0 shows on the HDR display, once the layer's switch
  is set with frames on the screen. At the first run the owner saw the
  half drawn at 2.0 no brighter and the screen's headroom stayed at 1.20:
  the probe had set the switch before its first frame was shown, where the
  game sets it in play. The step was changed to set it 1.5 seconds after
  the picture shows and to time the headroom, and run alone
  (`mac --sitting hdr`) the headroom rose from 1.20 to 4.00, the figure
  FORK-082 measured through SDL2 on this Mac, and the owner saw it
  brighter. That the switch does nothing before the first frame is left
  for UPS-004 to check on a game started with HDR Output saved on.

The owner held Apple TV's sitting on the real Apple TV that day (`tvos
--gles define --sitting --device`), with its remote and a DualSense. The
simulator could not answer the remote's Menu: the press never reached the
probe there.

- A window appears with no patch, and OpenGL ES 3.0 draws with the two
  definitions (`GL OpenGL ES 3.0 Metal - 105`).
- The remote and the DualSense each arrive as a gamepad, beside the virtual
  one.
- **The remote's Menu stays in the program with the hint set.** With the
  hint clear it reaches the program as the remote's button b. Set, it
  reached the program too, and the program was still in the foreground three
  seconds later. SDL3's view, like SDL2's, passes a press on to UIKit only
  while text input is active, so the second hunk of `sdl2-scene.patch` is
  still needed, rewritten for SDL3. That is recorded and is not a stop.
- Not asked on the real Apple TV: a message box before the window, the
  background's events and the tone, which rest on the simulator; and whether
  the game's `remote` term still matches the remote as SDL3 reports it
  (vendor 05ac, product 0004, 8 buttons, 6 axes).

The built probes, the simulator's screenshots and the sittings' lines were
local, under the ignored `build/sdl3-probe` on the Mac, and were not
committed. That folder is deleted now that the sittings are held; the lines
the answers rest on are quoted in UPS-000's plan.

When the merge is carried out, each stage's changes get their own entries
and the baseline advance gets one of its own, as FORK-026 and
[FORK-118](FORK-118.md) did. This entry stays the record of the plan.

**UPS-001 (Cleanup), done on 2026-12-27:** [its plan](../scripts/port/upstream_1_1_0_ups_001.md)
was written at the start of the stage. Upstream's first 1.1.0 commit,
`15c5ec45`, removes the launcher, the N64 link scripts and makefiles and
other unused files, trims the Makefile to asset preparation, adds upstream's
guides under `docs/` and updates eight helper scripts; it changes no source
the game is compiled from.

- The `upstream-1.1.0` branch was created from `main` at `7e6909a9` and
  pushed. The merge is `84789c94`; `b6305332` adds
  `scripts/port/_binutils.py`, unchanged from upstream's next commit, since
  five of the Cleanup commit's scripts already import it.
- Settled by hand: `.gitignore` (both sides' lines), `scripts/port/ai_lint.py`
  (upstream's form with `IronSights.exe`), `scripts/port/record_shaders.sh`
  (the fork's line); `scripts/port/make_icon.py` stays deleted.
- Kept although upstream deleted them, because fork tooling uses them:
  `ge007.u.sha1`, `ge007.e.sha1` and `ge007.j.sha1` (`rom_leak.py`, and
  through it the Mac and Apple TV packagers), `scripts/port/nat_test.sh`
  (`test_native_tool_launchers.py`) and `tools/Mods_README.txt`
  (`package_release.ps1`). The fork never changed the three checksum
  records, so Git removed them without a conflict; they were found by
  searching the fork for each deleted file's base name.
- `tools/GELauncher.cs`, the optional launcher, is deleted on the branch,
  as upstream deleted it (owner decision, 2026-12-27; `0659c7e1`). The
  merge had kept the fork's copy until the owner decided. Nothing built,
  shipped or tested it. Its options dialog edited `midas.ini`; its mission,
  difficulty, cheat and debug pickers set environment variables that the
  game still reads when they are set by hand. On the branch FORK-001,
  FORK-002, FORK-072 and FORK-084 say so and its file-length exception is
  gone; on `main` the file and those entries stand until the branch lands.
- Checked: `compare_win32.py commits origin/main upstream-1.1.0` reported
  the two 32-bit Windows executables identical in loaded code and data, and
  the files are the same byte for byte; the game's source folders differ by
  nine deleted makefiles; CI on the branch at `b6305332`, started by hand,
  passed `tests (link)`, `tests (gate)`, `tests (harnesses)`,
  `macos-arm64-tests` and the browser `build`, its packaging and publishing
  jobs skipped, and passed them again at `0659c7e1`, after the launcher's
  deletion. No game was run, and no package other than the compared
  executable was built.

**UPS-002 (Core on 32-bit Windows), plan accepted on 2026-12-27, its twelve
tasks and the owner's play done on 2026-12-28, one fault open:**
[its plan](../scripts/port/upstream_1_1_0_ups_002.md)
covers upstream's second commit, `9b25caee`, on the 32-bit Windows build
only. Upstream's Core commit is merged on the branch (`0be4ad3b`,
2026-12-27); `main` has none of it.

- The owner's play (2026-12-28, build 1368 of `ca1d565e`, from
  `build_win\upstream-1.1.0-play`): the owner tested most of what the
  driven play could not reach and found it working, so UPS-002 is done on
  the 32-bit Windows build. One fault is open: after a switch from full
  screen to a window and back, Bond's watch-raise animation at a pause
  felt about twice as fast. It is not reproduced or traced, and whether
  `main`'s game does it is not known; the play's log shows frames after
  the switch on which the pacer waited 0.0 ms. Closed on 2026-12-30:
  it is the original game's behaviour (UPS-005's last item below).
- The driven play (2026-12-28, `ca1d565e` on the branch): the owner
  pressed the step written as their own play, so the session drove the
  branch's game hidden with the harness's switches beside a copy of
  `main`'s. Four faults of the merge were found and fixed: a suspend point
  loaded in a newly started game crashed (upstream's heap-backed portal
  cache and Co-Op tables were in the image); a suspend point was sometimes
  refused as damaged (upstream's sound thread wrote the sound state while
  it was summed); the legal screen's pictures and the Nintendo and
  GoldenEye logos were scrambled (both sides had repaired the same inline
  pictures, so they were converted twice; the earlier record that the
  logos drew right was wrong); and a build with the achievements client
  did not compile or link. Dam finished into Facility and the front end
  from boot match `main`'s game in log lines and pictures, and
  `audit_states.ps1` passes all six steps in seven runs. The owner also
  played Dam once from the play folder, on the build before the fixes: 53
  seconds, the save imported and written, a clean exit. Not done: any
  input device, a visible window, sound by ear, the watch's settings
  pages, the fork's key actions, CI on the branch.
- The merge (Task 4): the 32-bit Windows game builds, links and starts
  hidden; runs of up to 8,400 frames end at the frame limit; the logos,
  the gunbarrel, the file select and the fork's carried Options folder
  draw. The eight broken-up files that survive are upstream's text, and
  the fork's changes to them are the ledger's rows: 649 pending, 194
  carried in `src/game/ups_menus_front.c` and `ups_menus_options.c`, 4
  back. The fork's files that call SDL2 are left out of the build by
  `GE_UPS_SDL2_PENDING`, with stand-ins in `port/src/ups_pending.c` (and,
  until Task 5, `port/fast3d/ups_pending_gfx.cpp`); the stage is not done
  while it exists. The fork's hit marker, HUD vector and weapon export commands are
  `0x70` to `0x72`, since upstream took `0x4d` to `0x4f`. Two settings
  checks hold three findings about upstream's new watch pages until the
  menus are put back.
- Not verified by the merge: any other platform's build, the harnesses as
  a set, a mission, sound, input. Upstream's own commit draws the cast
  intro's characters as stretched bands, and so did the branch until
  Task 5.
- The window and the renderer (Task 5, `fdb9d356` on the branch): the
  fork's 317 changes to `gfx_pc.cpp`, `video.c` and `gfx_sdl2.cpp` are on
  the files upstream broke them into, 203 placed by a tool and 111 by
  hand, 3 not needed; the ledger has 332 pending, 318 back, 194 carried.
  `gfx_sdl3.cpp` has the fork's code on SDL3's names, `gfx_hdr_dxgi.cpp`
  is on SDL3 and built again, the fork's shader text is in upstream's
  `gfx_cc_glsl.cpp`, and the 19 PERF markers of the two files are back
  with their code. `gfx_roomcache.inl` had lost the fork's changes in the
  merge and has them again. Five of upstream's own stand-ins in
  `port_pending.c` returned 0, which drew the intro's 3D as bands and no
  mission at all; they give the baseline's values until upstream's Co-Op
  commit. The 32-bit Windows game builds with no warning and draws the
  intro, the cast, Dam and Facility hidden, with no GL state mismatch.
  Nothing was timed, no picture was compared with `main`'s game, and no
  Apple, browser or 64-bit code was compiled; Task 11 measures the stage.
- Input, start-up, the save and the menus (Tasks 6 to 8, `cc0e0850` on
  the branch): the ledger's last 332 pending rows are settled, 287 back
  (196 by the tool), 10 not needed and 35 parked for UPS-003, so it reads
  605 back, 194 carried, 35 parked, 13 not needed. The fork's input
  changes are on upstream's split input files and `port_trigger_sdl.c`
  calls SDL3. Its crash text, stall report and Sentry hand-off follow
  upstream's handlers in `crash_handlers.c`. A fork file,
  `port/src/port_save_guard.c`, sets a damaged `midas.sav` aside as
  `midas.sav.damaged` and reads its `.bak` (the stage's decision 3;
  `test_save_guard.sh`). The mission records and the save backup follow
  upstream's text save (FORK-098, FORK-034, each with a paragraph on the
  branch). The fork's changes to what upstream's `front.c` and
  `options.c` still hold are back, sharing `src/game/ups_menus.h` with
  the carried menus. The three held settings findings stay held until
  upstream's Menus commit brings the pages' option rows (UPS-007).
  Checked hidden on the 32-bit Windows build: from boot, the file select,
  Options, Dam and Facility with no GL state mismatch, a damaged save
  restored from its backup, and the stall report. Not checked: any input
  device, a Sentry report, a completed mission's record, a backup made in
  the game, any other platform's build, any timing.
- The fork's own SDL2 files, the tools and the stage's verification
  (Tasks 9 to 12, `d2fc1dbe` on the branch, 2026-12-28): every fork file
  the Windows game compiles calls SDL3, and `GE_UPS_SDL2_PENDING` and
  `port/src/ups_pending.c` are gone, so the save transfer, ROM setup and
  the updater are built again. The fork's `puff.c` is built and
  upstream's `port/src/port_puff.c`, a second `puff()` with five
  arguments and no caller, is left out of the video build. Pose Lab and
  Rumble Lab use Dear ImGui's SDL3 backend, downloaded with the owner's
  yes. The Windows packagers, the audit scripts and the benchmark tools
  follow `SDL3.dll`. The fork's actions are numbered after upstream's 28.
  `tools/shaders_base.txt` has 23 more programs, for upstream's
  solid-core translucent pass, which the late-load audit found compiled
  during play. The carried menus' 62 names that upstream's files also
  define are declarations, so the headless sanitizer build links.
  Checked hidden on the 32-bit Windows build against `main`'s game, built
  in the same session: the hand gallery changes 0 of 146 cells; the smoke
  benchmark's render and game times are level (Dam 0.53 to 0.51 ms and
  0.30 to 0.29 ms; hidden runs, and the frame rate doubles only because
  a hidden window's swap and event pump cost less under SDL3); the
  late-load audit's 20 missions have the same late events and no shader
  compiled during play; `pool_stress.py`'s 66 runs pass with the pools
  as full as FORK-146 records; the sanitizer mission smoke passes all 20
  missions; 169 of 185 harnesses and Python tests pass in the container
  at the 32-bit width, 11 of the rest failing on `main` there too and
  five waiting for UPS-003, UPS-004 or UPS-007. A mission loads 8 to 130
  ms longer in the audit, which a profile puts in upstream's
  `bgPadOverlapBuild`, run once in the loading frame; it is left as
  upstream's. Sound from a paced Dam run agrees with `main`'s second by
  second within 3% for the first 19 seconds, after which the two fights
  differ. Not checked: any input device, visible play, sound by ear, the
  Import and Export dialogs, anything at 64 bits, any other platform,
  CI. The owner plays the branch's game from
  `build_win\upstream-1.1.0-play` in the main checkout, a folder of its
  own with copies of the settings and saves (the stage's decision 2).
- [What the merge left for later](../scripts/port/upstream_1_1_0_ups_002_lists.md):
  27 places where the fork's 64-bit work meets upstream's, for UPS-003,
  and 26 notes on features both sides built and on what does nothing
  until it is put back; Task 5 struck three, amended two and added 19,
  Tasks 6 to 8 amended two and added 20, and Tasks 9 to 12 struck two
  and added 20.

- Measured, in memory: 120 conflicted files and 470 hunks against the
  branch with `main` merged in; 847 fork hunks (8,035 added lines) in the
  nine files upstream broke up, which 118 of the inventory's 148 entries
  name.
- Found: upstream's Core commit has no Options menu, watch settings pages,
  on-screen keyboard or multiplayer set-up menu. It leaves out 325 of the
  baseline's functions behind stand-ins, and its fifth and eighth commits
  bring 266 of them back. The plan asks the owner whether the fork carries
  its present menus through those stages (recommended, after a trial),
  parks them, or takes upstream's Menus commit earlier.
- Found: the render thread is the baseline's on both sides; upstream's
  crash report is a local file that can stay beside Sentry; the save file
  is text and treats a file it cannot parse as empty; upstream's 64-bit
  layer compiles to nothing at 32 bits.
- Decided by the owner with the plan: the fork carries its menus through;
  the branch's game is played from a folder of its own, so the owner's
  saves are not split between two files; a fork guard for a damaged save;
  both crash reports kept; downloads asked for one at a time.
- Done on the branch (2026-12-27): `main` merged in (`dcaf044e`); the
  put-back ledger, `scripts/port/upstream_putback.tsv`, 847 rows, one for
  each fork hunk in the nine broken-up files, with its tool
  `upstream_putback.py` and `test_upstream_putback.py` (`7452b7ce`,
  `ccfd4bc2`); SDL3's MinGW package, 3.4.18, in the `Dockerfile` beside
  SDL2 (`0e4645d7`). The image was not rebuilt; the package was downloaded
  with the owner's yes, checked against both checksums and built against
  in the container.
- The trial of the carried menus passed, in a scratch tree since deleted:
  upstream's Core commit built unchanged for 32-bit Windows, then again
  with the fork's menu code beside it (304 functions). It compiled with two
  errors, both the fork's 64-bit changes to shared headers, linked after
  180 duplicated objects were made declarations and 28 functions lost
  `static`, and ran hidden with the Options sheet open. 21 fork functions
  it calls live in other fork files. Not shown: any page but the sheet's
  Gameplay section, and the menus with the fork's other files in place.

**UPS-003 (Core at 64 bits), plan accepted on 2026-12-28, done on the
branch on Windows x64 and Linux x86_64 on 2026-12-29 with the owner's
play and the Linux packages built and checked:**
[its plan](../scripts/port/upstream_1_1_0_ups_003.md) covers the fork's
64-bit design under upstream's Core commit, for Windows x64 and Linux,
with those builds moved to SDL3. For it two 64-bit trees of the branch
(`ca1d565e`) were configured and compiled without linking in the
`goldeneye` container, then removed; nothing on the branch was changed.

- At 64 bits the branch is neither design: the merge took upstream's
  text where both sides had changed a line. Display-list commands are
  upstream's 8 bytes at every width (16 at 64 bits on `main`), which
  compiles; upstream's test for a pointer in its pinned window comes
  before the fork's; and five loaders call the fork's converter and
  upstream's widening both.
- `lp64_diagnostics.py gate`: 60 files fail in each tree, the same 60,
  of 446 (headless Linux x86_64) and 517 (MinGW x64 with video). 39
  stop at one assertion in `objecthandler.h`; with it set aside for the
  measurement 38 fail, in eight groups the plan lists. `lp64_casts.py
  check` reports 66 truncating casts over its allowlist in 20 files,
  and `lp64_overlays.py check` 181 unreviewed sites and 89 stale lines.
- The `goldeneye` image has no SDL3 for Linux, and every checkout on
  the laptop builds in it, so the plan has the branch use an image of
  its own name until the landing.
- Not measured: anything linked or run at 64 bits, the errors behind
  each file's first, and the 32-bit Linux build.
- The owner accepted the plan with its six recommendations on
  2026-12-28, and Tasks 1 to 3 were done on the branch (`fc72789d`) the
  same day. The branch has an image of its own, `goldeneye-ups`, with
  SDL3 3.4.18 for Linux at both widths beside SDL2, and its tools use
  it. Upstream's 64-bit layer is behind one switch,
  `PORT_UPSTREAM_LP64`, 0 in every build, joined to ten of its
  thirteen width tests (three wait for the sound bank's converter,
  one is not about the design). At 64 bits the host-pointer test is
  the fork's, nothing is pinned, and a display-list word is as wide
  as a pointer, so `sizeof(Gfx)` is 16; at 32 bits the lines are
  upstream's.
- Checked: `compare_win32.py` found the 32-bit Windows game identical
  in loaded code and data before and after. The gate fails on 57
  files where 60 did, in the headless and MinGW x64 trees, and on 58
  of 565 in the Linux video tree, configured for the first time; none
  is on a line the tasks wrote. Nothing was linked or run at 64
  bits, four 64-bit harnesses still fail on what Tasks 4 to 6 cover,
  and CI was not started on the branch.
- The image build fetched more than the owner had been asked about:
  Docker reused none of the laptop's layers, so the base recipe's
  Ubuntu packages (about 590 MB) and the two SDL2 archives came down
  again. [The record](../scripts/port/upstream_1_1_0_ups_003.md#what-was-done)
  lists every download.
- Tasks 4 to 6 were done on the branch (`05d6f04e`) the same day.
  The three 64-bit trees compile: 447, 566 and 519 files, 0 failed,
  where 57, 58 and 57 failed. The fork's types are back where those
  trees needed them (model storage, the monitor scripts, the
  animation tables, the menu and text functions UPS-002 parked), and
  at 64 bits each asset class goes through the fork's converter
  alone, the music bank and sequence table from a new
  `port/src/audio_bnkf_lp64.c`. The switch is now joined to twelve
  of upstream's thirteen width tests (Tasks 1 to 3 joined nine, not
  the ten said above), and replacing a ROM texture from a file is
  compiled at 64 bits again: the note above that it is the 32-bit
  build's in both designs was wrong.
- The converter oracle passes for ten asset classes, 0 files
  differing. Its first run found the three menu models' inline
  pictures written word-reversed by the fork's 64-bit converter,
  which the game would have reversed again; fixed. The fork's bounds
  check on such a picture, lost in UPS-002's logo fix, is back. The
  overlay review of 181 sites found two more 64-bit faults, in the
  weapon icon's width and a projectile audit, both fixed. Upstream's
  Windows soft reset is switched off in a 64-bit build until Task 7,
  and a cart without the game's sound banks stops a 64-bit game by
  name.
- Checked: the narrowing, prototype, cast (58 in 19 files, each with
  its reason), overlay (1,763 sites) and pointer-type (124) checks
  and the layout probe at three widths pass; 71 of 73 harness
  scripts pass, the other two waiting for Task 9 and UPS-004.
- The 32-bit Windows game is no longer identical before and after: 5
  of 487 objects differ, each explained in the record (the menu and
  text functions' pointer types in four, the inline picture check in
  the fifth). Built from the worktree, it toured Dam and Facility and
  opened eleven menu screens hidden, each run exiting cleanly.
- Tasks 7 to 9 were done on the branch (`766c8865`, 2026-12-28 and 29).
  The Windows x64 and Linux x86_64 games link and run. Three faults
  from the first runs are fixed (the renderer's display-list command
  was 8 bytes at 64 bits, a segment's base lost its upper half, and
  upstream's pinned-window check ran in the fork's builds), upstream's
  Windows soft reset works at Win64, and a sixth stand-in in
  `port_pending.c` stops every multiplayer player starting on one pad.
  The plan's item for suspend points at 64 bits was wrong: this
  fork's 64-bit builds have none.
- Missions and memory: on the x64 game the play sets pass (54 of 54
  stages, the other sets 94 of 94 after that fix), the mission smoke
  20 of 20 at both widths and under the sanitizers, the pool stress
  test 66 runs with room memory fullest at 61%, the oracle for ten
  classes, the load census equal across widths, and a save from each
  width loads at the other. `lp64_budgets.txt` lists upstream's
  larger graphics, vertex and music pools.
- The comparison builds: the digest wrapper hashes upstream's five
  new renderer entries, the sound lock holds on upstream's sound
  thread, and the widths agree in 97 of 100 streams with video,
  Jungle's three as recorded. Jungle's pins are new because the
  streams changed with upstream 1.1.0: against `main`, 17 of 21
  lockstep cases differ, all by two upstream changes, shown by a
  scratch build with both put back. Automatic fire in live play is
  two thirds as fast (the fire cycle's cadence), and the solo
  Shoot-Through Fix is off by default. Both are left as upstream has
  them, for the owner to know.
- Two faults `main` has were found. Its video comparison run fails
  bunker2 since FORK-146's refusal line (fixed on the branch), and
  `lp64_play.py peaks --budget` fails on the four tables FORK-146
  added, which `lp64_budgets.txt` does not list (not fixed).
- Tasks 10 to 12 (`760e407c`, 2026-12-29): the Linux build and
  package tools, the release workflow and its test job are on SDL3,
  with the Mac test job and one Apple TV menu test skipped on the
  branch alone. A local run of CI's link leg, never run on the branch
  before, found its type list stale and one 64-bit fault behind it,
  fixed. CI on the branch passes its three test legs at `cde721c5`, on its second run.
- Measured beside `main`'s x64 game, hidden: render time is up 0.02
  to 0.06 ms a frame in three of six cells, beyond the runs' range
  (not traced, by the owner's decision of 2026-12-29: "We are ok not
  investigating the render-time rise"),
  with the profile showing the display-list walk level; loading is
  longer (Dam 131 to 315 ms), which is upstream's own work at load;
  no stage has a new late load; the hand gallery from the x64 game is
  the same as the 32-bit game's in all 146 cells. The 32-bit game
  differs from the step's start in one object.
- Not done in Tasks 7 to 12: a Linux package (its downloads were not
  ones the plan names; built afterwards, below), a visible benchmark
  run, anything on clang or a Mac.
- The owner played the x64 game from
  `build_win64\upstream-1.1.0-play` on 2026-12-29 and reported no
  fault ("lgtm"). The play's log shows about two minutes: the intro,
  the file select and Runway at 120 frames a second, and a clean
  exit. Three things in it were checked against the pre-merge game
  and are not the merge's: the gun barrel walk at 30 frames a second,
  the wallet model's late load on the way into the file select, and
  two `midas.ini` controls no longer read. The watch-raise fault of
  UPS-002 was not tried on the x64 game.
- The Linux packages were built and checked on the laptop on
  2026-12-29 (`0db9e9e3`), the owner allowing the downloads: the
  x86_64 AppImage runtime, a fetch of the Sentry SDK's pinned commit
  and one Ubuntu package into two release images made from the
  laptop's existing ones. The first 32-bit Linux release build on the
  branch failed in the icon cache's two files, a fault of the move to
  SDL3, fixed under `#ifdef __linux__` so that the 32-bit Windows
  program is unchanged (FORK-019). Each architecture's tarball,
  AppImage and Steam Deck zip pass `test_sentry_linux.py` and the ROM
  scan, and each tarball's game plays Dam in a container without
  network (FORK-031). None is published, and none was tried on a
  Linux desktop or a Steam Deck.

**UPS-004 (SDL3 on the Mac, Apple TV and the browser), plan accepted on
2026-12-29 with its recommendations; Tasks 1 to 10 done:**
[its plan](../scripts/port/upstream_1_1_0_ups_004.md) covers the three
builds upstream does not have, the aarch64 development container, and
the new save file in the browser's storage and the Apple TV store.

- Measured on the branch at `34de3c9e`, every file compiled for syntax
  against SDL3 3.4.18's headers, the browser's tree in the pinned
  toolchain image on the laptop and the Mac's and Apple TV's on the
  owner's Mac over SSH in a scratch folder: 3 of 455 files fail in the
  browser tree, 24 of 572 in the Mac's and 36 of 498 in Apple TV's.
- Seven causes on the Apple trees, four of them upstream's new lines
  that Apple's compiler refuses (`port_game.h`'s `sprintf` alone is 21
  files) and three the fork's own SDL2 includes and window call.
- Found by reading: the browser's own sound output (FORK-041) is not
  connected on the branch, since upstream's sound code now calls
  SDL3's audio streams and the fork's layer renamed SDL2's queue
  calls.
- For the plan, nothing was linked or run, nothing was downloaded, and
  nothing on the branch was changed.
- **Tasks 1 to 5, the browser build on SDL3 (2026-12-29),** on the
  branch at `4a87a7a8`. The build links SDL 3.4.18, built from the
  pinned archive by `web_build.py` (FORK-024). Upstream 1.1.0 mixes
  sound on a thread a page cannot run, so the browser keeps a pump
  of its own on the game's thread, feeding the fork's worklet output
  (FORK-041). The pause check passes with 143 functions reaching a
  pause and 13 called through a pointer, all reviewed (`main`: 163,
  23): SDL3's delay is told to the link as never pausing with its
  hint off, `main`'s `setjmp` is left out of the browser build and
  the second player's window is compiled out there (FORK-130). The
  page keeps, backs up and restores `midas.sav`, and a backup from
  `main`'s build is taken over into it.
- Two faults found and fixed there: the file screen's Import Save and
  Export Save never showed, since UPS-002 had carried the function
  that tells the page beside dead copies of `front.c`'s variables;
  and SDL3's borderless mode took the browser's fullscreen over the
  page's buttons when `midas.ini` had no `fullscreen=windowed`.
- Checked in headless Chrome on the laptop: the web app's type check,
  320 unit tests and eight site tests, and with the builder's ROM the
  launcher's game audit, the file screen's save audit (with a mouse
  and with a touch screen) and the two sound audits. Render ms over
  the three smoke scenarios is 7 to 12% lower than `main`'s build,
  played twice each in opposite order. The 32-bit Windows game is
  identical in loaded code and data and the 64-bit gate passes.
- Not verified: a tablet, a phone, a real touch screen or a
  controller, and the sound by ear. Nothing was downloaded and
  nothing is deployed.
- **Tasks 6 to 8, the Mac on SDL3 (2026-12-29),** on the branch at
  `c9e597c2`, made from the laptop over SSH with every run hidden. Every
  Mac tree links the SDL 3.4.18 that `macos_build.py` builds from the
  pinned archive; nothing comes from Homebrew. Upstream's lines that
  Apple clang refuses are guarded for Apple (FORK-093, FORK-027).
  Three faults were found and fixed under `__APPLE__`: upstream's
  HiDPI line overrode the fork's one pixel a point in a tool's run;
  upstream's vertex ring made the draw seven times slower on Apple's
  OpenGL (Cradle 10.3 ms against 1.4), so Apple keeps the per-draw
  upload; and upstream's solid-core pass asked for a Metal pipeline
  in play (52.6 ms on Bunker 1), which the warm-up now makes
  (FORK-134). The hand gallery's frame cap was raised (FORK-022).
- Checked on the Mac, hidden: the gate (450 and 503 files), the
  narrowing list, 71 harnesses, the platform cases, the mission
  smoke 20 of 20 headless and with video, the play sets 117 and 119.
  The hand gallery beside `main`'s Mac game: 0 of 146 cells changed.
  Render ms is level with `main`'s game (Cradle 1.33 to 1.38 against
  1.40 to 1.46 ms); Dam loads about 21 ms longer (69 against 48 ms),
  as the other builds do since the merge, not traced. The late-load
  audit logs fewer late events than `main`'s in 10 of 26 stages and
  more in none. The release package was built and checked (`OK (6
  checks)`, no ROM in its 67 files) and is not published.
- **Tasks 9 and 10, Apple TV and the aarch64 container
  (2026-12-29).** The Apple TV app links a static SDL 3.4.18 with
  OpenGL ES put back and the Menu patch written again for SDL3
  (`scripts/port/tvos/sdl3-menu.patch`), under SDL3's own scene
  delegate, with a life-cycle handler that takes SDL3's repeated
  events once (FORK-123). The tools' bare runs in the simulator
  never started, SDL3 waiting for a scene; a category in the fork's
  `port_tvos.m` gives such a run SDL's delegate without scenes. In
  the simulator the app starts, keeps the store and returns from
  the Home screen. Its video mission smoke passes 19 of 20:
  Frigate draws 29 of the 30 pictures asked in Apple's software
  renderer, about one picture behind `main`'s build run beside it.
  The aarch64 image has SDL3 (`midas-lp64-arm64-ups`); its gate
  passes and `x64:a64` is identical in every stream under both
  profiles. `lp64_equiv_expected.txt`'s `i686:a64` and libm lines
  follow the branch's streams (FORK-089).
- Found and left: `main`'s Mac comparison build differs from Linux's
  under `--profile all` in the colour grade's peak, on `main` as on
  the branch; `macos_build.py`'s SDK query fails on this Mac while
  the Command Line Tools' SDK is selected; a multiplayer log line
  prints uninitialised cheat names on the branch.
- Not verified: anything a person must see or hear on the Mac,
  anything on the Apple TV itself. CI's `Native builds and
  provenance`, started by hand on the branch, passes whole at
  `8d700a56` after two fixes there: the Mac job built SDL3 after a
  test that needs it, and the Apple-only `strchr` cast lacked its
  line in `lp64_overlays_reviewed.txt`.
  Downloads, asked first: the Sentry SDK's pinned commit on the Mac,
  and for the aarch64 image apt's lists (37.6 MB) and four packages
  (368 kB). Nothing is published or installed.
- **UPS-004 Task 11, the first sittings (2026-12-29):** the owner played
  the branch on their Mac, which passed, in Chrome on the laptop and an
  iPad, and on their Apple TV under a bundle identifier of its own. Three
  faults, changed on the branch at `17104f84`: fences and railings
  drew solid black on every platform (a line upstream added only in a later
  commit), upstream's vertex ring slowed the browser build on Apple
  devices, and one stray pixel made the weapon icons' stage give up. The
  first is checked in pictures on Windows, the Mac and Chrome.
- **UPS-004 Task 11, the second try (2026-12-30):** the Apple TV still
  skipped its icons, and the iPad was faster but slow, its menu cursor dead.
  The stray pixel was the wrong cause: HDR Output's half-float picture cannot
  be read back as bytes on OpenGL ES, so HDR Output now waits for the icons.
  On the iPad, upstream's high-density window made SDL3 draw four times the
  pixels with the pointer on another scale; the browser build no longer asks
  for it. Both are on the branch at `527cc01a`; the touch audit passes at an
  iPad's and a phone's size.
- **UPS-004 Task 11, the third try (2026-12-30):** the Apple TV made all 38
  icons and passes. A finger still did not move the iPad's menu cursor: the
  page sent SDL a `mousemove`, and SDL3 listens to pointer events alone. The
  touch audit had missed it, since its taps press the row already
  highlighted; it now reads the game's cursor under a dragged finger. The
  change is on the branch at `19d88bfc`, and the owner confirmed it.
- **UPS-004's close on the branch (2026-12-30):** the Mac game, the Apple TV
  app and the browser build are on SDL 3.4.18. The owner has played missions
  on the Mac, in the browser and, by their word, on the Apple TV in the run
  before the icon fix, which they take as the evidence. Not settled: how
  the iPad's speed compares with the published game, and the watch-raise
  fault of UPS-002. The plan's Task 12 has the check of each verification item and
  what is left for UPS-005.

**UPS-005 (upstream's Rendering commit), accepted on 2026-12-30** with its
recommendations ([its plan](../scripts/port/upstream_1_1_0_ups_005.md)). A
trial merge of
`172bc0d3`, made in a throwaway worktree, has six conflicted files; the
32-bit Windows game built and ran hidden and the Linux x86_64 tree compiled.
Found on the way: `skip_intro` and `hdr_paper_white` are answered by
upstream's code on the branch, so Skip Intro (FORK-121) does nothing there,
which a run beside `main`'s game showed, and HDR Paper White (FORK-082)
does not keep its value over a restart. Tasks 1 to 7 are done on the branch:

- Both settings answer to the fork's code, and a new check,
  `option_owners.py`, fails when upstream's code would answer a fork key
  first.
- The commit is merged with the Vulkan renderer built nowhere. 52 frames of
  four hidden benchmark routes, without font files, are the same before and
  after it, pixel for pixel.
- The watch's Tweaks and Fixes pages had opened empty on the branch since
  UPS-002, a fault of upstream's. It is mended, with a check.
- HD Font and Fonts work side by side: a letter the player's file has is
  drawn from it, any other as Fonts says. A damaged font file, which could
  overrun the stack in upstream's font library, is refused at loading, with
  a harness in CI (`test_port_fonts.sh`).
- VSync's VRR choice was plain On until a setting was changed, a fault of
  upstream's, now fixed.
- Pictures of fences and of shot glass are the same before and after. The
  hidden smoke benchmark is inside its own range, and without font files no
  stage loads anything new late. With them a stage sends 16 to 49 more
  letters when first drawn, 1 to 2 ms in all on the three stages timed.
- The 64-bit checks pass, every platform builds, and the branch's CI passes;
  the plan's Task 7 has each platform's checks.
- The owner played the x64 game on 2026-12-30 (build 1445 of `fb21fcef`)
  and found it good but for the fast watch raise of UPS-002, which they met
  again. That is the original game's own: each opening of the watch in a
  mission is a tenth faster than the last, up to 1.7 times, until the next
  level load. The raise takes 80 ticks at the first opening and 48 from the
  seventh, the same on the branch and on `main`'s game. Nothing was
  changed. HDR Paper White on an HDR picture and VRR on a VRR display are
  still unseen.

**UPS-006 (upstream's Input and sound commit), accepted on 2026-12-30** with
its recommendations
([its plan](../scripts/port/upstream_1_1_0_ups_006.md)). Done on the
branch at `ced19cc0`, with the owner's play on Windows x64 with a DualSense
the same night, which found no fault. Both trigger
systems are kept, one at a time, and the fork's row is shown as Trigger
Break (FORK-127). Reload Feel follows the new Rumble Strength (FORK-128).
The gyro's While Aiming counts Aim Down Sights (FORK-003). All of it was
tried with a made-up controller (FORK-149) before the owner's play. The 64-bit
checks, the harnesses and the branch's CI pass, and every platform builds
and passes its checks.

Before the tasks, the plan was measured. A trial merge of
`002c4b4a`, made in a throwaway worktree and removed, has eight conflicted
files, builds for 32-bit and 64-bit Windows and passes the 64-bit gate over
both Linux trees; one hidden picture each of the title and Dam is the
branch's, byte for byte. Found on the way:

- Upstream and FORK-127 would both write a DualSense's trigger. The plan
  recommends keeping both, one at a time, through the fork's sender, with
  upstream's starting Off as the fork's does.
- By upstream's note the game's rumble has been far too short at high frame
  rates, and `main` has the same line. Upstream's repair is taken with the
  stage.

**UPS-007 (upstream's Menus and options commit), accepted on 2026-12-31** with
its recommendations
([its plan](../scripts/port/upstream_1_1_0_ups_007.md)). Merged on the
branch at `bf307e85` and checked on every platform. The owner played it on
Windows x64 the same day, tried most of its list and found no fault. The fork's pages are on upstream's six menu files, and of the
carried menu code only the multiplayer set-up is left, for UPS-010. The
Options folder's Achievements and Updates rows had been missing on the
branch since UPS-002, because their build switches named files that upstream
split. The switches are now set for the whole build.

Before the tasks, the plan was measured. A trial merge of `d3a70df8`, made in
a throwaway worktree and removed, has four conflicted files, and its 24
changed files compile for 32-bit Windows; it was not linked or run. Found on the way:

- The branch's carried menu code can go but for the multiplayer set-up, 66
  functions that wait for UPS-010. 40 names of menu state are defined on
  both sides, which compiles and would silently disagree, so the set-up has
  to use upstream's.
- Upstream's License to Kill and Dark LTK rows and the fork's times, badge
  and foot line (FORK-081, FORK-083, FORK-098) meet on a mission's
  difficulty page. The plan recommends keeping the fork's and making room.
- The plan recommends Skip Intro (FORK-121) on upstream's Tweaks page, and
  that License to Kill, Dark LTK, Cheat Hints and Skip Intro do not pause
  achievements.

**UPS-008 (upstream's Gameplay commit), accepted on 2026-12-31** with its
recommendations ([its plan](../scripts/port/upstream_1_1_0_ups_008.md)).
Merged on the branch and checked on every platform at `11274764`, and closed
on the owner's play the same day.

- **Guards' scripts run half as often,** at the N64's pace. The governor for
  it looked guards up in the wrong array, on `main` as on the branch, so it
  had never paced one. With the old lookup put back every play case equals
  the game from before the merge, so nothing else about play changed.
- **Automatic fire** stays at upstream's rate, two thirds of the published
  game's, for guards too: a round every 6 fields and not 4 for the ZMG, AR33
  and RC-P90, measured in hidden runs.
- **The Shoot-Through Fix** starts off, as upstream has it.
- **Train Patch and Cutscene Actions** pause achievements for the mission
  they were used in (FORK-136).
- **The multiplayer scenario list** had shown one scenario and picked another
  on the branch. The merge mends it, and the five scenarios that cannot be
  played yet are greyed by `port/src/port_pending.c`.
- `option_owners.py` no longer counts a value the achievements code reads
  back as a second owner of the key.

**UPS-009 (upstream's Co-Op and split screen commit), done on the branch on
2027-01-01** ([its plan](../scripts/port/upstream_1_1_0_ups_009.md)). Accepted
on 2026-12-31 with its recommendations; the owner waived their play of it.
The merge commit is `8740d4dc`, with `61c7ebff` after it.

- Co-Op for two to four players can be picked in the scenario list. It was
  started from the menus, won, lost and aborted by script, on copies of the
  save.
- Achievements pause in Co-Op (FORK-136), aim assist never picks a teammate
  (FORK-109), Reinforcements keeps guards away from every living player
  (FORK-081), and the weapon strip sits where it does for one player.
- Touch had no control but Start in the split-screen pause menus. It has the
  watch's arrows, Select and Back now (FORK-028). `main` has the fault in
  multiplayer.
- A Co-Op win counts in the save as upstream has it. The fork's own records
  take no Co-Op run. The plan had said that Headshots Only's record does,
  which was wrong.
- One player's game is identical before and after the merge in all 38 play
  cases, in state, pictures and sound, and its frames cost the same.
- The hand gallery's repeat check refuses on the branch, before this merge
  too: one view of 108 repeats with 58 pixels off by one step of 255. With
  that let pass, 0 of 146 cells changed. The check is not mended.

**UPS-010 (upstream's Multiplayer commit), done on the branch on 2027-01-01**
([its plan](../scripts/port/upstream_1_1_0_ups_010.md)). The owner asked for
the plan and its work in one go; their play is offered. The merge commit is
`c6c27a6f`.

- King of the Hill, Pad Intentions, Capture the Flag and Swop 'n' Pop play at
  two to four players, with up to four teams and mirrored arenas, at both
  widths.
- A mirrored level is undone at 64 bits without writing to tables that the
  stage's memory has already given back (FORK-089).
- The fork's weapon strip calls the carried flag Flag (FORK-009), and a swap
  of bodies takes Damage Cooldown's and Ammo Pickups' counts along (FORK-044,
  FORK-143).
- Upstream's Cheats page replaces seven saved cheat switches. It lasts until
  the game is closed, and does not pause achievements (FORK-136).
- The new pages work by pad, mouse and touch (FORK-028).
- The branch has no stand-in for a later commit any more, and no carried menu
  code.
- The branch had drawn every object with a black tint since UPS-002, by a
  stand-in of upstream's. This commit's own function puts it right. But for
  that, one player's game is identical before and after the merge in all 38
  play cases, in state, pictures and sound, and its frames cost the same.
- Eight full matches of the new modes were then played by script, hidden,
  with the owner's settings. All ended with their scores. Statue's three
  shaders that were made during play are made ahead now (FORK-057 on the
  branch).

**Sources:** `scripts/port/upstream_1_1_0_ups_010.md`,
`scripts/port/upstream_1_1_0_ups_009.md`,
`scripts/port/upstream_1_1_0_ups_008.md`,
`scripts/port/upstream_1_1_0_ups_007.md`,
`scripts/port/upstream_1_1_0_ups_006.md`,
`scripts/port/upstream_1_1_0_ups_005.md`,
`scripts/port/upstream_1_1_0_ups_004.md`,
`scripts/port/upstream_1_1_0_ups_003.md`,
`scripts/port/upstream_1_1_0_ups_002.md`,
`scripts/port/upstream_1_1_0_ups_001.md`,
`scripts/port/upstream_1_1_0_merge_plan.md`,
`scripts/port/upstream_1_1_0_ups_000.md`, `scripts/port/sdl3_probe.py`,
`scripts/port/sdl3_probe_apple.py`, `scripts/port/sdl3_probe/`,
`AGENTS.md`.

**Validation:** the figures come from `git diff`, `git grep` and `git
merge-tree --write-tree` between `adfbbf81`, `origin/main` and
`upstream/main` on 2026-12-26 and 2026-12-27, and from `emcc --show-ports`
in the pinned `emscripten/emsdk:6.0.13` image, which lists an SDL3 port at
3.4.2. Nothing was built or run for the plan itself. What it did not measure
is listed in the plan under "What was measured". UPS-000's browser probe was
built and run as described above; its output lines are quoted in UPS-000's
plan. Its Mac and Apple TV probes were built and run on the owner's Mac on
2026-12-27 (macOS 27.2.1, Xcode 27.3, the tvOS 27.2 simulator): `python3
scripts/port/sdl3_probe.py mac`, and `tvos` with `--gles cmake` and `--gles
define` and each `--scene` value, every run ending with status 0; their
lines are quoted in UPS-000's plan too. The two sitting modes were started
with nothing shown, to see that they start. The owner then ran the Mac's
sitting; its lines are quoted in UPS-000's plan. The changed brightness step
was run with nothing shown, and then by the owner on the screen. The owner's
first tries at the simulator's sitting answered nothing: the builder asked
for a Simulator app, which Xcode 27 does not have, and the probe then showed
no step on the screen and counted a keyboard's Y as the remote's Menu. The
sitting now opens Device Hub, writes each step on the television's screen,
counts only what can be Menu and prints its lines as they come; that was
checked in the simulator with a screenshot, and at the owner's next try the
steps showed. The simulator cannot answer the remote's Menu: the press never
reached the program, since SDL's view (SDL2's as SDL3's) passes a remote's
press on only while no keyboard is attached and the simulator always has the
Mac's. A step now ends as unanswered after 60 seconds, which was run in the
simulator. The owner then ran the sitting on the real Apple TV, which built,
signed, installed, ran and uninstalled the device's app for the first time;
the session checked that the probe is no longer installed there. `python
scripts/port/fork_inventory.py` passes.
