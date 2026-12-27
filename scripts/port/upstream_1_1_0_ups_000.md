# UPS-000: SDL3 probes

The first milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md). Upstream's 1.1.0
needs SDL3 and supports it on Windows and Linux only. Before any upstream
code is merged, three small programs find out whether SDL3 can do, on the
browser, the Mac and Apple TV, what the fork's SDL2 code does there today.
None of them is the game, and none contains game code, ROM data or the
game's assets.

**Status:** in progress. Drafted on 2026-12-27 and accepted by the owner
the same day, who asked for it to be carried out ("Do step 2, then stop:
UPS-000: build and run the probes"); the decisions below are this plan's
recommendations. The owner allowed the two SDL3 downloads when asked.
Planned from the merge plan's measurements and a reading of
`cmake/emscripten.cmake`, `port/fast3d/gfx_sdl2.cpp`,
`port/web/lifecycle.c`, `port/web/audio_output.c`,
`scripts/port/web_asyncify_reviewed.txt`, `scripts/port/macos_build.py`,
`scripts/port/tvos_build.py`, `scripts/port/tvos/sdl2-scene.patch`,
`port/src/port_tvos.m` and `port/src/port_tvos_remote.c` on `main` at
`2f0e4b90`.

Where it stands: Tasks 1 and 2 are done. The browser probe is built, and
was run on the Windows laptop, in the owner's Chrome there and on the
owner's tablet; B1 to B8 are answered and no question marked **stops** has
been answered "no" ([What the probes found](#what-the-probes-found)). Still
to do: the Mac probe (Task 3) and the Apple TV probe (Task 4), neither
written, which need a session on the owner's Mac; and the closing record
(Task 5).

**Done when** every question in the three tables below has an answer of
"yes", "no" or "yes, with this change", each with its evidence, written
under [What the probes found](#what-the-probes-found); the merge plan's
"Not measured" paragraph and status table are updated from them; and every
"no" on a question marked **stops** has gone to the owner.

## What is being asked

Each question comes from something the fork does today. **Stops** marks a
question whose "no" has no known way round, so the merge plan waits for the
owner. A "no" on the others is recorded with its way round and UPS-004
plans for it.

### Browser

The browser build links without threads (`cmake/emscripten.cmake` has no
`-pthread`), pauses for the page only by direct calls (FORK-130), and plays
its sound through the fork's own output with SDL's as the fallback
(`port/web/audio_output.c`).

| # | Question | Why it is asked | A "no" |
|---|---|---|---|
| B1 | Does SDL3 build and link in the pinned `emscripten/emsdk:6.0.13` image with the game's own link options (`-sMODULARIZE=1 -sEXPORT_ES6=1`, `-sINVOKE_RUN=0`, `-sASYNCIFY=1 -sASYNCIFY_IGNORE_INDIRECT=1`, `-sASSERTIONS=0` with `asyncify-asserts`, `-sGLOBAL_BASE=268435456`, the memory sizes, WebGL 2 only, no threads)? | These are the options the shipped runtime is linked with. | **Stops.** |
| B2 | Can a program with its own loop, started by the page and never returning to it except through the fork's own `emscripten_sleep`, pump SDL3's events and draw? | The game runs its own loop; SDL3 also offers a callback form of `main`, and the question is whether it is required. | **Stops.** |
| B3 | With SDL3's own pausing turned off, does any SDL3 function on the frame path (event pump, swap, cursor, sound) pause for the page? Does 600 frames of swap by direct call followed by the fork's `emscripten_sleep(0)` run with no abort? | 14 lines of `web_asyncify_reviewed.txt` rest on SDL2's `SDL_HINT_EMSCRIPTEN_ASYNCIFY` being off, and name SDL2's internals. | **Stops** if SDL3 pauses under a pointer call with no switch. |
| B4 | Does SDL3 make a WebGL 2 context on the page's own canvas and leave the canvas's size to the page? | The page owns the canvas (`gfx_sdl2.cpp`, the `__EMSCRIPTEN__` paths). | **Stops.** |
| B5 | Do keyboard, mouse with pointer lock, wheel, touch, text input and a gamepad reach the program, and what device ID does each keyboard and mouse event carry? | Upstream's input code tells keyboards and mice apart by ID. | Recorded; the browser is treated as one keyboard and one mouse. |
| B6 | Has SDL3 public calls that reset the keyboard, set keyboard and mouse focus, and release a held mouse button? | `port/web/lifecycle.c` declares four SDL2-internal functions for this when the page pauses the game. | Recorded with the SDL3 internals that would be declared instead. |
| B7 | Does `SDL_CreateThread` succeed, and does an `SDL_AudioStream` play a tone without a thread? | Upstream's sound code runs a thread; the fork's fallback output is SDL's. | Recorded: the browser keeps a sound path of its own, as it has today. |
| B8 | Is every SDL3 function, hint and property that upstream's code names declared by the toolchain's SDL3 port, which is 3.4.2 where upstream pins 3.4.18? Does 3.4.18 build from source with the same toolchain? | Upstream's `port` and `src` name 703 distinct `SDL_` identifiers, 32 of them hints and properties. | Recorded with the names missing; UPS-004 pins the version. |

### Mac

| # | Question | Why it is asked | A "no" |
|---|---|---|---|
| M1 | Does SDL3 3.4.18 build from its source archive as an arm64 library at `GE_MACOS_DEPLOYMENT_TARGET`? | `macos_build.py` builds SDL2 2.32.10 this way for the release. | **Stops.** |
| M2 | Does an OpenGL 4.1 core context draw and swap from a thread that is not the main thread, with events pumped on the main thread? What is SDL3's form of `SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH`? | The fork's render thread. | **Stops.** |
| M3 | Can the program get the `NSWindow` behind an SDL3 window? | `SDL_syswm` is gone in SDL3; the fork uses the `NSWindow` for the fullscreen state, HDR Output and hiding the pointer. | **Stops.** |
| M4 | Does a default framebuffer asked for with float buffers come back as one, and do values above 1.0 show brighter on an HDR display? | HDR Output on the Mac (FORK-082) sets `SDL_GL_FLOATBUFFERS`. | **Stops** for HDR Output on the Mac only; the owner decides whether the merge goes on without it. |
| M5 | Does the system's fullscreen, entered by the program and by the green button, report its state to the program, and can the program leave it? | The fork shows the system's fullscreen as its "borderless" mode and follows the green button; SDL3 changed the fullscreen calls. | Recorded with what changes. |
| M6 | Do the window's size in points and in pixels both come back right on a Retina display? | `SDL_GL_GetDrawableSize` is gone in SDL3. | Recorded. |
| M7 | Does a window that is created hidden and never shown still draw, and does a read-back give a whole picture? | `GE_WINDOW_HIDDEN` on a Mac, which the gallery and the audits use. | Recorded; hidden runs on a Mac would need another way. |
| M8 | Do keyboard, mouse in relative mode, a controller with rumble, a DualSense trigger effect, the clipboard, a two-button message box and a dropped file all work? | The fork's input, adaptive triggers (FORK-127), paste (FORK-142), prompts and ROM set-up. | Recorded, each on its own. |

### Apple TV

| # | Question | Why it is asked | A "no" |
|---|---|---|---|
| T1 | Does SDL3 3.4.18 build as a static arm64 library for the `appletvsimulator` and `appletvos` SDKs at `GE_TVOS_DEPLOYMENT_TARGET`? | `tvos_build.py` builds SDL2 this way. | **Stops.** |
| T2 | Does a window appear on tvOS 27 with no patch to SDL? | An app built with the tvOS 27 SDK must use the scene life cycle; the first hunk of `sdl2-scene.patch` gives SDL2's window the app's scene. | Recorded; the patch is rewritten for SDL3's sources. |
| T3 | Does a message box raised before the window exists appear? | The patch's third hunk. | Recorded, as T2. |
| T4 | With SDL3's form of `SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` set, does a press of the remote's Menu go to tvOS and take the program to the Home screen, and with it clear reach the program as a key? | The patch's second hunk. | Recorded, as T2. |
| T5 | Does the program start through SDL3's entry point, and do the events for entering and leaving the background arrive? | The fork links `libSDL2main.a` and handles `SDL_APP_*` events (`port_tvos.m`). | **Stops** if no entry point works. |
| T6 | Does an OpenGL ES 3.0 context draw and swap, and can the program get the `UIWindow` and its layer? | tvOS has ES 3.0 and nothing else; HDR Output on Apple TV uses the layer (`port_tvos_hdr.m`). | **Stops** for the context; recorded for the layer. |
| T7 | Does a virtual joystick of gamepad type attach, take button and axis values and arrive as a gamepad? Does a real controller arrive as one, and the remote as keys? | The Siri Remote is presented to the game as a gamepad (`port_tvos_remote.c`, `SDL_JoystickAttachVirtualEx`). | Recorded; the remote would be read another way. |
| T8 | Does a tone play, stop when the program goes to the background and start again on return? | The fork silences sound in the background. | Recorded. |

## Decisions

Recommendations, for the owner to accept or change.

1. **Where the probes live:** `scripts/port/sdl3_probe/` on `main`, with
   one builder, `scripts/port/sdl3_probe.py` (`web`, `mac` and `tvos`
   commands). They touch no game source, so they need no branch. They are
   removed when UPS-004 is done, since the game's own builds then cover what
   they showed. Alternative: keep them as a standing check of each SDL3
   update.
2. **SDL3 version:** 3.4.18, upstream's pin, from its release archive with
   its SHA-256 recorded at the first download and checked after, as
   `macos_build.py` does for SDL2. The browser probe is built twice: with
   the toolchain's own port (3.4.2), which costs nothing to try, and with
   3.4.18 from source, so that B8 can say which the browser build should
   pin.
3. **What a probe is:** one C file per platform, with the Apple TV's entry
   in Objective-C where it must be, drawing a coloured triangle and playing
   a quiet two-second tone. Each question prints one line, `probe: B3: yes`
   or `probe: B3: no: <reason>`, so the record is the program's own output.
4. **Order:** the browser probe first, on the Windows laptop, since it
   needs only the Docker image already there. The Mac and Apple TV probes
   are built and run by a session on the owner's Mac. The three do not wait
   for each other.
5. **Who looks:** the questions a program can answer for itself are answered
   by its output. Those that need eyes, ears or hands are the owner's: the
   tone, brightness above 1.0 on an HDR display (M4), the green button
   (M5), controllers and the remote (M8, T4, T7), and the real Apple TV.
   The plan lists them for one sitting on each machine.
6. **The browser on the owner's tablet:** the browser probe is also opened
   in Chrome on the owner's iPad over the local network, since that browser
   is WebKit and the laptop's is not. B3, B4 and B5 are answered on both.
7. **A stop:** when a question marked **stops** is answered "no", work on
   the other probes goes on, nothing is merged, and the owner gets the
   question, the evidence and the ways round that were tried.

## Tasks

### Task 1: The list of names and the builder

- Write the list of every SDL3 function, type, hint and property that
  upstream's code names, from `upstream/main` (`port` and `src`), into
  `scripts/port/sdl3_probe/upstream_names.txt` with the command that made
  it.
- Write `sdl3_probe.py`: fetch and check the SDL3 archive, build SDL3 for
  the platform asked for into `build/sdl3-probe/<platform>`, build the
  probe against it, and for B8 report each listed name the built headers do
  not declare.
- Fetching the archive is a download from SDL's release page on GitHub;
  the session asks the owner before the first one, with its name and size.

### Task 2: The browser probe

- `probe_web.c` and a page that owns its canvas, built in the pinned image
  with the link options `cmake/emscripten.cmake` gives the game, copied
  from that file by the builder and not retyped.
- For B3, run the pause analysis that `web_build.py video` runs
  (`web_asyncify.py`) on the probe's link, and list each SDL3 function it
  reports. Run 600 frames with `asyncify-asserts` on.
- Serve the page on the laptop, hidden from the owner's work where the
  check allows, and answer B1 to B8. Then the tablet, with the owner.

### Task 3: The Mac probe

- `probe_mac.c` with the `NSWindow` parts in an Objective-C file, built
  against SDL3 made as `macos_build.py` makes SDL2.
- Answer M1 to M3, M6 and M7 from the program's output, hidden. M4, M5 and
  M8 are the owner's sitting.

### Task 4: The Apple TV probe

- `probe_tvos.m` as a tvOS app, built against static SDL3 for the
  simulator, then for the device. No patch is applied to SDL3 first; T2,
  T3 and T4 are asked of SDL3 as released.
- Answer T1, T2, T3, T5, T6 and T8 in the simulator from the program's
  output and a screenshot. T4 and T7 need the remote and a controller, and
  the real Apple TV is the owner's sitting.

### Task 5: The record

- Write each answer and its evidence under "What the probes found".
- Update the merge plan: its "Not measured" paragraph, the SDL3 version
  under "Left to the builder", and UPS-000's row in the status table.
- Update FORK-148 with what was found, and delete `build/sdl3-probe`.

## What the probes found

Filled in as each probe is run: the question, the answer, and the output
line, report or owner's sitting it rests on.

### Browser, on the Windows laptop (2026-12-27)

`python scripts/port/sdl3_probe.py web --sdl port` and `--sdl source` built
[the probe](sdl3_probe/probe_web.c) in the pinned image against the
toolchain's SDL3 port (3.4.2) and against the 3.4.18 release built from
source. Each was served from the laptop and run in the Claude desktop app's
browser pane, which is Chromium (it reports `WebGL 2.0 (OpenGL ES 3.0
Chromium)`). Both builds gave the same answers, and the lines quoted are the
3.4.18 build's.

| # | Answer | What it rests on |
|---|---|---|
| B1 | Yes | Both builds link with every `-s` option of `midas_web_target`, which the builder reads from `cmake/emscripten.cmake`, and run: `probe: B1: yes: SDL 3.4.18 (SDL-release-3.4.18-0-g829a65d76) linked with the game's options and ran`. |
| B2 | Yes, with this change | `probe: B2: yes: 600 frames of the program's own loop in 2877 ms`. The program keeps its own `main` by defining `SDL_MAIN_HANDLED` before `SDL3/SDL_main.h` and calling `SDL_SetMainReady()`; SDL3's callback form of `main` is not needed. |
| B3 | Yes | `SDL_HINT_EMSCRIPTEN_ASYNCIFY` is still there. SDL3's sources pause for the page in four places (`sleeps.txt`: the delay, the software framebuffer's update, the GL swap and the message box) and each is inside `if (emscripten_has_asyncify() && SDL_GetHintBoolean(SDL_HINT_EMSCRIPTEN_ASYNCIFY, true))`, in 3.4.2 and 3.4.18 alike. With the hint "0", 600 frames ran with the event pump called through a pointer, the swap called directly and the program's own `emscripten_sleep(0)` after it, under `asyncify-asserts`, with no abort. The control, the same build opened with `?sdlpause=1` so that the hint stays on, aborts at once with `RuntimeError: unreachable`, so a pause under a pointer call is caught. |
| B4 | Yes, with this rule | SDL3 makes the WebGL 2 context on the page's own canvas. Once the program sets a size with `SDL_SetWindowSize`, the canvas has those pixels and keeps them when the page changes its CSS size: `800x450 after SDL_SetWindowSize(800, 450), 800x450 after the page changed the CSS size to 480x270`, in Chromium and on the tablet. Creation is otherwise: a canvas that the page sizes by CSS gets that CSS size as the window's size, whatever was asked (`Emscripten_CreateWindow`, `external_size`). The tablet showed it, `788x443` where `960x540` was asked, and Chromium does the same at a viewport 768 pixels wide (`736x414`). The first laptop run could not show it, because its CSS size was the size asked. So the game sets its size after it creates the window, as `portWebResizeFramebuffer` does today. |
| B5 | Yes | Chrome on Windows: mouse motion, a button and the wheel (each with mouse id 0), a key (keyboard id 1), text input, and pointer lock: `SDL_SetWindowRelativeMouseMode -> 1`, `page: pointer lock on`, then `relative motion 0.0,1.7, page pointer lock 1`. The tablet: `finger down at 0.77,0.49, touch id 1`, and with it a mouse motion and a button that SDL3 makes from the touch, with mouse id 4294967295 (`SDL_TOUCH_MOUSEID`). The tablet's browser has no pointer lock API, and `SDL_SetWindowRelativeMouseMode` returns false there. SDL3's browser code sends every key and mouse event as one default keyboard and one default mouse (`SDL_emscriptenevents.c`), so upstream's per-device mice and keyboards have one of each. A gamepad arrives in Chrome: `page: the browser reports a gamepad: DualSense Wireless Controller`, then `gamepad added: DualSense Wireless Controller` and `gamepad button 0 down` from SDL3. No controller was tried on the tablet. |
| B6 | Yes | `SDL_ResetKeyboard` is public in SDL3. `SDL_SetKeyboardFocus`, `SDL_SetMouseFocus` and `SDL_SendMouseButton` are still internal and still defined by the static library (`internals.txt`), with new signatures: `bool SDL_SetKeyboardFocus(SDL_Window *)`, `void SDL_SetMouseFocus(SDL_Window *)`, `void SDL_SendMouseButton(Uint64 timestamp, SDL_Window *, SDL_MouseID, Uint8 button, bool down)`. Declared so, they link and work: `keyboard focus cleared 1, restored 1`. No button was held when the release was sent, so that call was run and not seen to release anything. |
| B7 | As expected | `SDL_CreateThread -> NULL: Threads are not supported on this platform`, so upstream's audio thread cannot run in the browser build as it is linked. An `SDL_AudioStream` plays without one: `352800 bytes queued at the start, 24 after 600 frames`. SDL3's output there is a `ScriptProcessorNode` on the main thread, as SDL2's is, so the fork's own output stays the first choice. |
| B8 | 3.4.18 | Of the 698 names upstream's code uses, the 3.4.2 headers lack one that is code and not a comment, `SDL_GAMEPAD_TYPE_STEAM` (`port/src/input_layouts.c:575` upstream); the 3.4.18 headers lack none. 3.4.18 builds for the browser with `emcmake` as released, with `-DSDL_PTHREADS=OFF`. The other eight or nine names reported missing are SDL2 names and SDL source file names in upstream's comments. |

Found on the way, for UPS-004:

- **More of the build reaches a pause on paper.** In the probe, 201 of
  1,030 functions reach a pause by direct calls and 62 of those are called
  through a pointer (`asyncify.txt`). Nearly all go through
  `SDL_ShouldInit > SDL_Delay`, which `SDL_CreateProperties`, `SDL_GetTicks`
  and much else now call. None of them pauses with the hint off, which is
  the reason the 14 reviewed lines give today, but the game's reviewed list
  will be longer, and more of the game's functions will be instrumented for
  a pause than with SDL2. FORK-130 measured what instrumenting costs, so
  UPS-004 measures the browser's Render ms on the game itself and, if it
  rose, looks at keeping SDL's delay out of the instrumented set.
- **A message box with choices needs SDL's pauses on.** With the hint off,
  SDL3 shows a message box as the browser's `alert`, which has one button.
  The fork's two-button boxes (`port/src/video.c`, `about.cpp`,
  `save_transfer.cpp`) need checking for whether the browser build reaches
  them.
- **SDL3 sets the page's title** to the window's title, as the probe's tab
  showed.
- **The size asked at creation is not kept** for a canvas the page sizes by
  CSS (B4). The game's page does size its canvas so, so the browser build
  sets the framebuffer's size after creating the window and does not read
  the creation size back as the one it asked for.
- **A touch also arrives as a mouse**, with mouse id `SDL_TOUCH_MOUSEID`
  (B5). `SDL_HINT_TOUCH_MOUSE_EVENTS` turns that off. UPS-004 checks which
  of the two `port/web/touch.c` and upstream's per-device input code expect.
- **The wheel's mouse id is not fixed.** It was 0 in Chrome, where the wheel
  was turned before relative mode was asked for, and 1 in the app's browser
  pane, where it was turned after. Nothing in the browser build may tell
  two mice apart by it.

### Browser, the owner's sitting (2026-12-27)

The 3.4.18 build, served by `sdl3_probe.py serve`. Each device's page sent
its lines back, so what is quoted here and in the table above is the
program's own output.

- **The owner's tablet**, an iPad on iPadOS 27 running Chrome, which is
  WebKit there, over https. Its page reports a secure context, the gamepad
  API, five touch points and no pointer lock API. B1, B2 (600 frames in
  4,958 ms), B3, B6 and B7 answered yes, as on the laptop. Its own B4 line
  said "no": the probe then asked that the canvas have the size asked at
  creation, and it had the CSS size (B4 above). The probe's B4 now rests on
  the size set after creation and prints all three sizes; by that reading
  the tablet's figures are a yes, and Chromium at a narrow viewport prints
  `B4: yes: ... canvas pixels 736x414 at creation (960x540 asked, CSS
  736x414), 800x450 after SDL_SetWindowSize(800, 450), 800x450 after the
  page changed the CSS size to 480x270`. A touch arrived (B5).
- **Chrome 159 on the laptop**, from `localhost`. The automated answers
  were those of the first run. Pointer lock works there: the page reported
  it on, relative motion arrived, and the page reported it off again (B5).
- **A controller, later the same day,** in Chrome on the laptop: the
  browser reported a DualSense once a button was pressed, SDL3 added it as
  a gamepad under the same name, and its buttons arrived (button 0, and in
  a second run button 13). No controller was tried on the tablet, so a
  gamepad on WebKit is not answered; B5 does not rest on it.
- **The tone.** The owner ran the probe with the tone and reported that
  test done. The probe's lines of that day do not say which run had the
  tone; the page prints it from now on.

**The sitting.** `python scripts/port/sdl3_probe.py serve` puts the built
probes on the laptop's network address for a set time: over http, and over
https with a throwaway certificate, since a browser may ask a secure context
of the gamepad API. The page now prints what the browser itself offers
(secure context, gamepad and pointer lock APIs, touch points, its name) and
when the browser sees a gamepad or changes pointer lock, so that the
browser's part can be told from SDL's. It sends each line back, and `serve`
keeps them in `build/sdl3-probe/sitting`, one file a device, so the record
is the program's own output and nothing is copied by hand. Served on
2026-12-27; the tablet reached it over https with the laptop's firewall as
it was.

### Mac and Apple TV

Not run. Neither probe is written: both are built and run on a Mac, and the
session that did the browser probe was on the Windows laptop.

## Not in this milestone

- Windows and Linux. Upstream supports SDL3 there, and what the fork adds
  on them (HDR Output through DXGI, the hidden window, the XWayland
  pointer) is put back in UPS-002 on upstream's own SDL3 code.
- Porting any of the game's files to SDL3. That is UPS-002 and UPS-004.
- Speed. A triangle says nothing about the game's frame; the browser's
  Render ms is measured in UPS-004 on the game itself.
- Upstream's SDL_GPU renderer.

## Left to the builder

- How the probe's page is served and driven (the browser tooling under
  `web/`, or a plain static server).
- Whether B3's analysis runs through `web_asyncify.py` as it is or needs
  the probe's link passed to it another way.
- Whether SDL3 3.4.18 builds for the browser with `emcmake` as released, or
  the toolchain's port is pointed at that version.
- The signing the Apple TV probe needs to run on the real device; the
  Apple TV plan's own notes say how the game's app is signed.
