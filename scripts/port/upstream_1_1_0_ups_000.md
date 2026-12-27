# UPS-000: SDL3 probes

The first milestone of the
[upstream 1.1.0 merge plan](upstream_1_1_0_merge_plan.md). Upstream's 1.1.0
needs SDL3 and supports it on Windows and Linux only. Before any upstream
code is merged, three small programs find out whether SDL3 can do, on the
browser, the Mac and Apple TV, what the fork's SDL2 code does there today.
None of them is the game, and none contains game code, ROM data or the
game's assets.

**Status:** done on 2026-12-27: every question is answered, one stop was
decided by the owner (T6), and one "no" is recorded with no stop (T4).
Drafted on 2026-12-27 and accepted by the owner the same day, who
asked for it to be carried out ("Do step 2, then stop: UPS-000: build and
run the probes"); the decisions below are this plan's recommendations. The
owner allowed each SDL3 download when asked, the Mac's included.
Planned from the merge plan's measurements and a reading of
`cmake/emscripten.cmake`, `port/fast3d/gfx_sdl2.cpp`,
`port/web/lifecycle.c`, `port/web/audio_output.c`,
`scripts/port/web_asyncify_reviewed.txt`, `scripts/port/macos_build.py`,
`scripts/port/tvos_build.py`, `scripts/port/tvos/sdl2-scene.patch`,
`port/src/port_tvos.m` and `port/src/port_tvos_remote.c` on `main` at
`2f0e4b90`.

Where it stands: Tasks 1 to 5 are done, and the record is under
[What the probes found](#what-the-probes-found). The browser probe was
run on the Windows laptop, in the owner's Chrome there and on the owner's
tablet; B1 to B8 are answered, none of them a stop. The Mac and Apple TV
probes were written and run on the owner's Mac the same day, the Mac's with
its window hidden and Apple TV's in the tvOS simulator. M1, M2, M3, M6 and
M7 and T1, T2, T3 and T5 are answered yes, with M4's first half, T7's
virtual gamepad and T8 by its queue.

**One stop, decided by the owner: T6.** SDL3 as its CMake build makes it
has no OpenGL ES on Apple TV, which is the only OpenGL there. Built with
two compile definitions added and no file of SDL3 changed, it has, and
draws. Asked whether the merge goes on with that, the owner answered "Go on
with it" on 2026-12-27.

The owner held the Mac's sitting the same day. M5 and every part of M8 are
answered yes. M4's second half came back "no" at first, with a probe that
set its switch before its first frame was shown; with the switch set as the
game sets it, once frames are on the screen, the screen's headroom rose
from 1.20 to 4.00 and the owner saw the half drawn at 2.0 brighter. So M4
is yes, and M1 to M8 are all answered with no stop.

The owner held Apple TV's sitting on the real Apple TV the same day, with
its remote and a DualSense. T2, T6 and the virtual gamepad are answered yes
there too, and the remote and the DualSense each arrive as a gamepad (T7).
**T4 is "no" with the hint set:** Menu reached the program and did not go to
the Home screen, so the second hunk of `sdl2-scene.patch` is still needed,
rewritten for SDL3; that is recorded and is not a stop. With the hint clear
Menu reaches the program, as the remote's button b. The simulator could not
answer T4. Not asked on the real Apple TV: T3, the background's events (T5)
and the tone (T8), which rest on the simulator. `build/sdl3-probe` was
deleted from the Mac once the sittings were held.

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
- Update FORK-148 with what was found, and delete `build/sdl3-probe` once
  the sittings no longer need the built probes.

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

### Mac (2026-12-27)

`python3 scripts/port/sdl3_probe.py mac` builds SDL3 3.4.18 from the checked
archive with the configure line `macos_build.py` gives SDL2
(`sdl_configure_args`: a shared arm64 library at deployment target 11.0,
with `-Werror=unguarded-availability`), which took about 20 seconds. It then
builds [the probe](sdl3_probe/probe_mac.c), whose AppKit part is
[probe_mac_window.m](sdl3_probe/probe_mac_window.m), and runs it twice: the
run, and a control with the dispatch hint off. Both keep the window hidden
and set `SDL_HINT_MAC_BACKGROUND_APP`, so nothing showed on the owner's
screen, nothing took the keyboard and the tone was too quiet to hear. The
Mac is arm64 on macOS 27.2.1 with Xcode 27.3 and a built-in XDR display at
scale 2.

| # | Answer | What it rests on |
|---|---|---|
| M1 | Yes | `builder: M1: build/sdl3-probe/mac/prefix/lib/libSDL3.0.dylib is arm64, minos 11.0, 2908704 bytes`, then `probe: M1: yes: SDL 3.4.18 (SDL-release-3.4.18-0-g829a65d76) loaded and started, video driver cocoa, audio driver coreaudio`. |
| M2 | Yes | `probe: M2: yes: GL 4.1 Metal - 91.7; 180 frames drawn and swapped on a second thread with events pumped on the main thread; SDL_HINT_MAC_OPENGL_ASYNC_DISPATCH is "1" (the same name) and 0 of 20 waits after a resize, the main thread servicing nothing, got no frame; the triangle's pixel is 90,90,75`. The context is made on the main thread, released there and made current on the second thread. The hint keeps its name and its string, `SDL_MAC_OPENGL_ASYNC_DISPATCH`. The control is the same program with the hint "0": `probe: note: control: with SDL_MAC_OPENGL_ASYNC_DISPATCH=0, 12 of 20 waits after a resize got no frame in 2000 ms while the main thread serviced nothing` (15, 9 and 12 of 20 in three runs), so the test catches the hang the hint is there to prevent. |
| M3 | Yes | `probe: M3: yes: SDL_PROP_WINDOW_COCOA_WINDOW_POINTER is an NSWindow titled "SDL3 probe", content view SDL3View, layer 1, fullscreen 0, scale 2.0, screen headroom 1.20 of 16.00, pointer over it 0`. `SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL)` gives the `NSWindow`, and the Objective-C file reads from it what the fork reads today: the fullscreen bit of its style mask, its content view's layer, its screen's headroom and whether the pointer is over it. |
| M4 | Yes, with the switch set once frames are shown | `probe: M4a: yes: asked with SDL_GL_FLOATBUFFERS alone, the back buffer's component type is GL_FLOAT with 16 red bits; a clear to 2.0, 1.5, 0.25 reads back 2.00, 1.50, 0.25; SDL_GL_GetAttribute(SDL_GL_FLOATBUFFERS) -> 0, value 0`. The framebuffer comes back float and keeps values above 1.0. At the sitting's second run: `probe: M4b-headroom: yes: float back buffer 1; the switch was set 1500 ms after the scene was shown, on a _NSOpenGLViewBackingLayer behind a SDL3View: taken 1, still set 1; the screen's headroom was 1.20 before and at most 4.00 in 3.1 s (it first rose after 0.1 s; -1 is never), of 16.00 at most`, then `probe: M4b: yes: the owner pressed y for whether the right half (2.0) is brighter than the left (1.0); screen headroom 4.00 of 16.00 then`. The first run, which set the switch before a frame was shown, was a "no": see "The Mac's sitting" below. |
| M5 | Yes | `probe: M5a: yes: SDL_SetWindowFullscreen(true) -> 1, SDL_EVENT_WINDOW_ENTER_FULLSCREEN 1, the NSWindow in the system's fullscreen 1, SDL_WINDOW_FULLSCREEN 1; then (false): SDL_EVENT_WINDOW_LEAVE_FULLSCREEN 1, the NSWindow in fullscreen 0, the flag 0`, and `probe: M5b: yes: after the green button: the NSWindow in the system's fullscreen 1, SDL_EVENT_WINDOW_ENTER_FULLSCREEN 1, SDL_WINDOW_FULLSCREEN 1; the program's SDL_SetWindowFullscreen(false) then: SDL_EVENT_WINDOW_LEAVE_FULLSCREEN 1, the NSWindow in fullscreen 0`. `SDL_SetWindowFullscreen` now takes a bool and enters the system's fullscreen; the two events report it however it was entered, and the `NSWindow`'s own state agrees. |
| M6 | Yes | `probe: M6: yes: SDL_GetWindowSize 640x480 and SDL_GetWindowSizeInPixels 1280x960 (pixel density 2.0); the NSView has 640x480 points and 1280x960 pixels at scale 2.0; without SDL_WINDOW_HIGH_PIXEL_DENSITY 640x480 points are 640x480 pixels`. `SDL_GetWindowSizeInPixels` takes the place of `SDL_GL_GetDrawableSize`, and the window must ask for `SDL_WINDOW_HIGH_PIXEL_DENSITY`, as it asks for `SDL_WINDOW_ALLOW_HIGHDPI` today. |
| M7 | Yes | `probe: M7: yes: SDL_WINDOW_HIDDEN 1, NSWindow visible 0, activation policy 2 (2 is none: no Dock icon, no focus); read back 1280x960: 835584 pixels of background, 393216 of the triangle, 0 other`. The whole back buffer was read after 60 frames, and every pixel of it is the background or the triangle. |
| M8 | Yes, each part | Keyboard: `probe: M8-keyboard: yes: 1 key down event(s), the last scancode 17 from keyboard id 1`. Mouse: `probe: M8-mouse: yes: SDL_SetWindowRelativeMouseMode -> 1, relative motion -24,-5 from mouse id 0`. Controller: `probe: M8-controller: yes: gamepad "DualSense Wireless Controller", type ps5, button 0 down`. Rumble: `probe: M8-rumble: yes: SDL_RumbleGamepad -> 1, the owner pressed y`. Trigger: `probe: M8-trigger: yes: SDL_SendGamepadEffect with the 47-byte DualSense report -> 1, the owner pressed y`. Clipboard: `probe: M8-clipboard: yes: SDL_HasClipboardText 1, SDL_GetClipboardText gave 21 bytes and the pasteboard's own text is 21 bytes`. Message box: `probe: M8-box: yes: SDL_ShowMessageBox -> 1, the button pressed was Yes`. Dropped file: `probe: M8-drop: yes: SDL_EVENT_DROP_FILE arrived with a path ending .vcf`. |

M1 to M8 are all answered, and no question marked **stops** is answered
"no" on the Mac.

Found on the way, for UPS-002 and UPS-004:

- **The float attribute cannot be read back.** On the 4.1 core context
  `SDL_GL_GetAttribute(SDL_GL_FLOATBUFFERS)` fails, though the buffer is
  float: SDL3 answers it only where the context lists
  `GL_ARB_color_buffer_float` (`SDL_video.c`). The fork does not read it
  back today; code that wants to know asks GL for the back buffer's
  component type, as the probe does.
- **Nine listed names are not declared**, the same on the Mac as in the
  browser's 3.4.18 build: `SDL_GameControllerGetBindForButton`,
  `SDL_GetDisplayDPI`, `SDL_GetDisplayMode`,
  `SDL_HINT_VIDEO_HIGHDPI_DISABLED` and `SDL_HINT_WINDOWS_DPI_AWARENESS`,
  which are SDL2 names, and `SDL_H`, `SDL_audioresample`, `SDL_hidapi_ps5`
  and `SDL_rawinputjoystick`, which are not functions. This Mac's clone has
  no `upstream/main` ref, so where upstream uses them was not looked at
  here; the browser record found them in comments.
- **A hidden run stays out of the way** with `SDL_HINT_MAC_BACKGROUND_APP`:
  the process has no Dock icon and takes no focus (M7's activation policy).
- **The layer's switch does nothing when set before the first frame.** Set
  straight after the render thread was started, it was taken and the
  screen's headroom stayed at 1.20; set 1.5 seconds after the picture
  showed, it raised the headroom within a tenth of a second (M4). Whether
  SDL2 behaves the same was not measured: FORK-082 measured only the late
  setting. UPS-004 checks a game started with HDR Output saved on, which
  wants the switch from its first frame.

**The Mac's sitting (2026-12-27).** The owner ran it in Terminal on the
Mac, with a DualSense:

    cd ~/Repos/Iron-Sights && python3 scripts/port/sdl3_probe.py mac --sitting

Every step was answered and none skipped. M5 and M8 are in the table above,
and the tone was heard: `probe: tone: yes: an audible tone was queued 1, the
owner pressed y`. The mouse's id was 0 and the keyboard's 1, on a Mac with
one of each.

**M4's second half was "no" at that run, and yes at the next.** At the first
run the owner saw the right half no brighter than the left (`probe: M4b: no:
the owner pressed n for whether the right half (2.0) is brighter than the
left (1.0); float back buffer 1, the layer took the request 1, screen
headroom 1.20 of 16.00 while shown`), and the probe's own reading agrees:
the screen's headroom was 1.20 when the key was pressed, the value it has
with nothing above white on it. The fork's record of HDR Output on this Mac
(FORK-082) measured the same layer switch, through SDL2, raising the
headroom from 1.20 to 4.00 within 1.5 seconds, set 1.5 seconds after the
window showed. The probe did one thing otherwise: it set the switch straight
after starting its render thread, before a frame had been shown. It did not
read the switch again afterwards, so its line cannot say whether the layer
kept it. SDL3's Cocoa code sets up the window, the view and the float pixel
format as SDL2's does (`SDL_cocoawindow.m`, `SDL_cocoaopengl.m`, read side
by side with the SDL2 2.32.10 sources the Mac release builds from), which is
no proof either way. So that "no" was taken as the probe's and not yet
SDL3's.

The step now does what the game does: it shows the two halves for 1.5
seconds, sets the switch, and watches the screen's headroom for up to eight
seconds, printing `probe: M4b-headroom:` with the layer's class, whether
the switch is still set and when the headroom rose, before it asks what the
owner sees. Run unseen it prints `the switch was set 100 ms after the scene
was shown, on a _NSOpenGLViewBackingLayer behind a SDL3View: taken 1, still
set 1`, with the headroom at 1.20 as it must be for a window that is not
shown. The owner ran that step alone the same day:

    cd ~/Repos/Iron-Sights && python3 scripts/port/sdl3_probe.py mac --sitting hdr

The headroom rose from 1.20 to 4.00, first within a tenth of a second of
the switch, and the owner saw the right half brighter; the two lines are in
the table's M4 row. That is the figure FORK-082 measured through SDL2 on
this Mac, so HDR Output's two needs of the window, a float framebuffer and
the layer's switch, both hold through SDL3. Its lines were kept in
`build/sdl3-probe/mac/sitting-hdr.txt`, local, until that folder was
deleted. No SDL2 control was built, since the answer is yes.

The sitting's window is titled "SDL3 probe" and makes a sound at its last
step. Its title and the Terminal say what each step wants; a step waits
three minutes and S skips it. The steps, in order:

1. M4b: after a few seconds, is the right half of the window brighter
   than the left? Y or N.
2. M5a: the program enters the system's fullscreen and leaves it by itself.
3. M5b: click the green button (or press Control-Command-F); the program
   then leaves fullscreen by itself.
4. M8: click in the window and move the mouse; the pointer is released
   again by itself.
5. M8: press a button on the controller; then Y or N for whether it
   rumbled, and for whether the right trigger went stiff.
6. M8: press Command-V. Only the length of what is pasted is printed.
7. M8: press either button of the message box.
8. M8: drag any file from the Finder onto the window. Only its extension is
   printed.
9. The tone: Y or N for whether it was heard.

The lines were kept in `build/sdl3-probe/mac/sitting.txt`, local, until
that folder was deleted.

### Apple TV, in the simulator (2026-12-27)

`python3 scripts/port/sdl3_probe.py tvos` builds SDL3 3.4.18 with the
configure line `tvos_build.py` gives SDL2 (`sdl_configure_args`: a static
arm64 library for `appletvsimulator`, then `appletvos`, at deployment target
17.0), with no patch; the two took about 40 seconds. It builds [the
probe](sdl3_probe/probe_tvos.m) as an app, signs it ad hoc and runs it in
the tvOS 27.2 simulator of an Apple TV 4K, which was already booted and is
left so. No window that shows the simulator was opened. The builder sends
the app to the background by launching TV Settings, brings it back, takes
screenshots that stay local, runs the app again for the message box and
uninstalls it. A run takes about a minute.

Two builds were run. `--gles cmake`, the default, is SDL3 as its CMake build
makes it. `--gles define` is the same source and the same configure line
with two compile definitions added (T6). Where a line is quoted without
saying which, both builds printed it.

| # | Answer | What it rests on |
|---|---|---|
| T1 | Yes | `builder: T1: build/sdl3-probe/tvos/appletvsimulator-cmake/lib/libSDL3.a for appletvsimulator is arm64, minos 17.0, 3631464 bytes` and `builder: T1: build/sdl3-probe/tvos/appletvos-cmake/lib/libSDL3.a for appletvos is arm64, minos 17.0, 3601792 bytes`. The probe links against the simulator's and runs; the device's was built, linked into an app and signed at the owner's own run of the command, and that app ran on the real Apple TV (its sitting, below). |
| T2 | Yes | `probe: T2: yes: with no patch the UIWindow is there, in a window scene 1 (activation state 0, 0 is foreground active), hidden 0, key 1, 1920x1080 points and 3840x2160 pixels; 1 scene(s) connected`, and the screenshots show the picture filling the screen. SDL3 3.4.18 has scene support of its own (`SDLUIKitSceneDelegate`), so the patch's first hunk has nothing to be rewritten for. |
| T3 | Yes | `probe: T3: yes: with no patch and no SDL window, the alert "SDL3 probe" is presented in a window of the app's scene (activation state 0), hidden 0, key 1, level 2000`, and the screenshot shows the box with its two buttons. The patch's third hunk has nothing to be rewritten for. |
| T4 | **No** with the hint set, as released; yes with it clear, as the remote's button. Recorded: the patch's second hunk is still needed | On the real Apple TV (its sitting, below). Hint clear: `probe: T4-clear: yes: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS clear the press reached the program as gamepad button 1 (b) from "Remote"`. Hint set, with Menu pressed twice: `probe: event: with the hint set the press reached the program as gamepad button 1 (b) from "Remote"`, then `probe: T4-set: no: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS set the press reached the program and it was still in the foreground 3 s later`, and no background event came. `SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS` keeps its name and sets `controllerUserInteractionEnabled` on SDL3's view controller, but SDL3's view passes a press on to UIKit only while text input is active (`SDL_uikitview.m`, `pressesBegan`), as SDL2's does without the patch. The simulator could not answer it (below). |
| T5 | Yes | `probe: note: main was called through SDL3's entry point, mode ""`, then `probe: T5: yes: main ran through SDL_main.h and SDL_RunApp; the background's events arrived in this order: did-foreground x2, will-background x2, did-background x2, will-foreground x2, did-foreground x2`. `SDL3/SDL_main.h` supplies the entry point in the header, so there is no `libSDL2main.a` to link. Each event arrives twice (below). |
| T6 | No as released; yes, with this change. **A stop, decided by the owner: the merge goes on with the change** | As released: `builder: T1: ... CMake's SDL_OPENGLES is forced off (not in the cache); UIKit_GL_CreateContext is not defined`, and `probe: T6: no: no window with an OpenGL ES 3.0 context: OpenGL support is either not configured in SDL or not available in current SDL video driver (uikit) or platform`. With `-DSDL_VIDEO_OPENGL_ES=1 -DSDL_VIDEO_OPENGL_ES2=1` added to the compiler flags: `probe: T6: yes: GL OpenGL ES 3.0 APPLE-24.0.2; 258 frames drawn and swapped in 3 s into framebuffer 1 (SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER); the triangle's pixel is 90,90,74; SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER is a UIWindow whose root view is a SDL_uikitopenglview with a CAEAGLLayer`, and `probe: note: T6: 20 of 20 frames drawn and swapped on a second thread with events pumped on the main thread`. The screenshot shows the triangle. See "The stop" below. |
| T7 | Yes: the virtual gamepad, a real controller, and the remote, which arrives as a gamepad on a device and nowhere as keys | `probe: T7-virtual: yes: SDL_AttachVirtualJoystick -> id 4, opened 1, values set 1; it arrived as a gamepad 1, its button 0 as SDL_GAMEPAD_BUTTON_SOUTH 1 and its axis 0 as SDL_GAMEPAD_AXIS_LEFTX at 12345 1`. It is described by an `SDL_VirtualJoystickDesc` of type `SDL_JOYSTICK_TYPE_GAMEPAD`, and SDL3 names it a gamepad of standard type. On the real Apple TV (its sitting, below): `probe: event: gamepad added: "Remote", type standard, id 3; vendor 05ac, product 0004, 8 buttons, 6 axes` and `probe: event: gamepad added: "DualSense Wireless Controller", type ps5, id 4; vendor 054c, product 0ce6, 17 buttons, 6 axes`, with their buttons and a stick arriving as gamepad events. The remote as keys was seen nowhere: on a device SDL opens it as a controller, as SDL2 does, and in the simulator its presses did not arrive. |
| T8 | Yes by the queue, in the simulator; not answered by ear | `probe: T8: yes: bytes queued: 10584000 at the start, 10059712 three seconds later; 9789376 when paused on the way to the background and 9789376 on return; 9682880 after the return and 9416640 1.5 s later`. The stream is paused in the handler of the background's first event, as the fork silences its sound there, and nothing left the queue while the app was away. The tone of this run is too quiet to hear. The sitting's is audible, but the real Apple TV's sitting never went to the background (T4), so nothing stopped or started it there, and whether the owner heard it was asked and not answered. |

T2, T3, T5, T7 and T8 are answered by SDL3 exactly as released: where the
context cannot be made, the probe asks them of a window that SDL's own
renderer draws (`probe: note: without OpenGL the window is drawn by SDL's
"metal" renderer`), and the answers are the same in both builds.

**The stop: OpenGL ES on Apple TV (T6).** SDL3's CMake build turns its
OpenGL ES code off for tvOS and gives no option to turn it on:
`dep_option(SDL_OPENGLES "Include OpenGL ES support" ON "SDL_VIDEO;NOT
VISIONOS;NOT TVOS;NOT WATCHOS" OFF)` in its `CMakeLists.txt`. The code is
still in the release. SDL3's own Xcode configuration turns it on for the
same platform (`include/build_config/SDL_build_config_ios.h` defines
`SDL_VIDEO_OPENGL_ES` and `SDL_VIDEO_OPENGL_ES2`), and the CMake build
compiles every file of `src/video/uikit`, so defining those two macros on
the compiler's command line is enough: no file of SDL3 is changed, and the
app links `OpenGLES` itself. That is the one way round tried, and it works
in the simulator and, at the owner's sitting, on the real Apple TV (`GL
OpenGL ES 3.0 Metal - 105`, 166 frames in 3 s). What it costs is a
build setting that SDL's CMake build does not offer and SDL's CMake tests
do not cover, to be carried in `tvos_build.py` and looked at again with
each SDL3 update. tvOS has no other OpenGL, so the only other way is a
renderer that is not OpenGL: upstream's SDL_GPU one, which the merge plan
builds off in the first merged release and which no probe has tried.

**The owner's decision (2026-12-27):** asked "Should the merge go on with
SDL3's OpenGL ES turned on for Apple TV by two compile definitions?", the
owner answered "Go on with it". UPS-004 carries the two definitions in
`tvos_build.py`, and the real Apple TV's sitting is still the first time
they run on the device.

Found on the way, for UPS-004:

- **Each background event arrives twice.** SDL3 sends them from its scene
  delegate (`SDL_uikitappdelegate.m`, `sceneDidBecomeActive` and its
  neighbours) and again from the application's notifications
  (`SDL_uikitevents.m`), the two a millisecond apart at most. The handler
  in `port_tvos.m` must do nothing the second time.
- **SDL3 supplies the scene delegate.** The answers were the same with no
  scene manifest in the app's `Info.plist`, with one naming SDL3's delegate
  and with one naming a delegate of the app's own, which was never
  connected (`--scene none`, `sdl` and `own`). The fork's Info.plist names
  `IronSightsSceneDelegate` today, so UPS-004 looks at what that class does
  and whether anything still needs it.
- **The simulator already has a gamepad.** `probe: event: gamepad added:
  "Gamepad", type standard, id 3` arrives before the virtual one is
  attached, though the Mac had no controller. What it is was not found
  out: FORK-123 calls it a full extended pad, at the sitting it reported
  vendor 05ac, product 0004, 15 buttons and 19 axes, and nothing arrived
  through it.
- **The link line comes from `sdl3.pc`.** A static SDL3 needs CoreMedia,
  CoreVideo, AVFoundation, CoreBluetooth, Metal, QuartzCore, GameController
  and a weak CoreHaptics among others; the builder reads them from the
  installed `sdl3.pc`.

**Apple TV's sittings.** Both use the build with OpenGL ES
compiled in, since the probe's sitting draws with it. Each first prints T2,
T6 and the virtual gamepad again. The television's screen then says what to
do, in three steps, with the last input that arrived written under the
step; the same lines are printed in Terminal as they come:

- Step 1, a blue screen: press Menu (Back on the newer remote) once. The
  hint is clear, so the press should reach the program, and the screen
  turns green.
- Step 2, a green screen: press Menu once more. The hint is set, so the
  press should go to tvOS and the Home screen should show; open "SDL3
  probe" again, and the screen is grey. If the press stays in the program
  the screen turns grey by itself after three seconds, and T4 is "no".
- Step 3, a grey screen: press the remote's other buttons, then a
  controller's buttons, and move a stick. Listen for the tone stopping at
  the Home screen and starting again on the way back. Control-C in
  Terminal ends the sitting.

Only an input that can be the remote's Menu answers the first two steps: a
gamepad's button, or the keys Escape, Menu and AC Back. Any other key is
shown as "not Menu: not counted". A step that gets no such input in 60
seconds is printed as `unanswered`, and the next one begins.

In the simulator, which cannot answer T4 (below) and is kept for looking
at the steps, about three minutes, in Terminal on the Mac:

    cd ~/Repos/Iron-Sights && python3 scripts/port/sdl3_probe.py tvos --gles define --sitting --minutes 4

This opens Xcode's Device Hub, which shows the simulator and its remote in
Xcode 27; there is no Simulator app in it. Menu is pressed on Device Hub's
remote and not as the keyboard's Escape: TV-003 found that UIKit does not
leave the app on a keyboard Escape, so only the remote can answer the green
screen. The lines are kept in `build/sdl3-probe/tvos/sittings/simulator.log`.

On the real Apple TV, about five minutes, with the Apple TV awake and the
remote and a controller to hand:

    cd ~/Repos/Iron-Sights && python3 scripts/port/sdl3_probe.py tvos --gles define --sitting --minutes 5 --device <the Apple TV's UDID>

`xcrun devicectl list devices` prints the UDID. The probe is installed
under its own identifier, `io.github.prizz.iron-sights.sdl3probe`, signed
with the Mac's Apple Development identity and the wildcard tvOS profile
already installed, run, and uninstalled with its data when the time is up
or at Control-C. The lines are kept in
`build/sdl3-probe/tvos/sittings/device.log`. The command has to be run by
the owner at the Mac: this session reached the Mac over SSH, where the
login keychain is locked, so signing the device's app failed there
(`errSecInternalComponent`). The owner ran it; what it found is under
"Apple TV, the real Apple TV's sitting" below.

**The owner's first tries in the simulator (2026-12-27), which answered
nothing.** The first ended before the probe ran: the builder asked for a
Simulator app by name, and Xcode 27 has none. The second ran, but the
probe then wrote its steps only to a log that was printed at the end, so
the screen showed a colour and no instruction. The owner pressed Y as a
guess, and the probe counted any key as the remote's Menu: its lines
`T4-clear: yes ... as a key, scancode 28 (Y)` and `T4-set: no` are answers
to a keyboard's Y and are not recorded as T4's. What that run does show is
that a Mac keyboard's keys reach the program in the simulator, each with a
keyboard id (`key down, scancode 28 (Y), keyboard id 2244768`). The probe
now writes the step on the screen, counts only an input that can be Menu,
prints its lines as they come, and keeps a sitting's lines apart from the
automated runs' folders, which each run empties.

**The simulator cannot answer T4.** At the third try the steps showed, and
the owner pressed Back on Device Hub's remote several times with the hint
clear: no event reached the program. Its lines hold only a keyboard's keys
(`key down, scancode 44 (Space)`, `81 (Down)`, `80 (Left)`, each with a
keyboard id), and whether those were the remote's other buttons or the Mac's
keyboard is not known: the owner was asked and did not say. The likely
reason is in SDL's own view: it sends a remote's press on as a key only
while no keyboard is attached (`SDL_uikitview.m`, `if (!SDL_HasKeyboard())`
in SDL3 and `if (!SDL_HasGCKeyboard())` in SDL2 2.32.10), and the simulator
always has the Mac's: `probe: note: sitting: 1 keyboard(s) attached,
SDL_HasKeyboard 1` before any key was pressed. So this is read as the
simulator's and not as a difference between SDL2 and SDL3. Device Hub's
remote was not driven under SDL2 either (FORK-123), so there is no SDL2 run
to set beside it. TV-003 already found that only the real Apple TV shows
Menu leaving the game. A step of the sitting now ends as `unanswered` after
60 seconds, with a countdown on the screen, so the sitting no longer stands
still: `probe: T4-clear: unanswered: in 60 s nothing that can be the
remote's Menu reached the program and it did not go to the background`. The
simulator's sitting is left out from here on, and T4, T7's remote and
controller and T8 by ear are the real Apple TV's.

### Apple TV, the real Apple TV's sitting (2026-12-27)

The owner ran the device's command in Terminal at the Mac, against the
paired Apple TV 4K (3rd generation) with its remote and a DualSense, and
worked the three steps written on the television's screen. That run built
the device's app, signed it with the Mac's Apple Development identity,
installed it, ran it and uninstalled it, which was the first time the
device's part of the builder ran; the session checked afterwards that the
probe is not installed on the Apple TV. The build is `--gles define`: SDL3
3.4.18 with the two compile definitions and no patch. The lines were kept in
`build/sdl3-probe/tvos/sittings/device.log`, local and not committed, and
are quoted here.

| # | On the real Apple TV | What it rests on |
|---|---|---|
| T1 | Yes | The device's static library is linked into the app that ran. |
| T2 | Yes | `probe: T2: yes: with no patch the UIWindow is there, in a window scene 1 (activation state 0, 0 is foreground active), hidden 0, key 1, 1920x1080 points and 3840x2160 pixels; 1 scene(s) connected` |
| T5 | The entry point yes; the background's events not asked | `probe: note: main was called through SDL3's entry point, mode "sitting"`, and `probe: event: did-foreground at 670 ms` and `at 673 ms`, twice as in the simulator. The app never went to the background. |
| T6 | Yes, with the two definitions | `probe: T6: yes: GL OpenGL ES 3.0 Metal - 105; 166 frames drawn and swapped in 3 s into framebuffer 1 (SDL_PROP_WINDOW_UIKIT_OPENGL_FRAMEBUFFER_NUMBER); the triangle's pixel is 90,90,74; SDL_PROP_WINDOW_UIKIT_WINDOW_POINTER is a UIWindow whose root view is a SDL_uikitopenglview with a CAEAGLLayer` |
| T7 | Yes: the virtual gamepad, the DualSense and the remote each arrive as a gamepad | `probe: T7-virtual: yes: SDL_AttachVirtualJoystick -> id 5, opened 1, values set 1; it arrived as a gamepad 1, its button 0 as SDL_GAMEPAD_BUTTON_SOUTH 1 and its axis 0 as SDL_GAMEPAD_AXIS_LEFTX at 12345 1`; `probe: event: gamepad added: "Remote", type standard, id 3; vendor 05ac, product 0004, 8 buttons, 6 axes`; `probe: event: gamepad added: "DualSense Wireless Controller", type ps5, id 4; vendor 054c, product 0ce6, 17 buttons, 6 axes`; then `gamepad button 12 (dpdown) from "Remote" down`, `gamepad button 0 (a) from "DualSense Wireless Controller" down`, `gamepad axis 1 moved on "DualSense Wireless Controller"`, and its two shoulders and its left stick's click. |
| T4 | Hint clear: yes, as the remote's button b. Hint set: **no** | `probe: note: sitting: 0 keyboard(s) attached, SDL_HasKeyboard 0`. Clear: `probe: event: gamepad button 1 (b) from "Remote" down (Menu hint clear)` and `probe: T4-clear: yes: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS clear the press reached the program as gamepad button 1 (b) from "Remote"`. Set: `probe: event: gamepad button 1 (b) from "Remote" down (Menu hint set)` twice, `probe: event: with the hint set the press reached the program as gamepad button 1 (b) from "Remote"`, and `probe: T4-set: no: with SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS set the press reached the program and it was still in the foreground 3 s later`. |
| T3, T8 | Not asked | The sitting raises no box, and nothing took the app to the background. |

**T4: Menu stays in the program with the hint set, and that is recorded, not
a stop.** It is what the source says. SDL3's view passes a press on to UIKit
only while text input is active, in `pressesBegan`, `pressesEnded` and
`pressesCancelled` (`SDL_uikitview.m`), and those are the three methods the
second hunk of `sdl2-scene.patch` changes in SDL2, whose lines read the
same. So that hunk is still needed, carried over to SDL3's file, and it is
the only one of the patch's three that is. SDL3 with the hunk was not built
or run: T4 is asked of SDL3 as released. One difference was read on the way.
SDL3 turns off the system gesture of a controller's buttons when the
controller is found (`SDL_mfijoystick.m`), where SDL2 2.32.10 does so when
it is opened, and only behind `ENABLE_MFI_SYSTEM_GESTURE_STATE`. For a
remote the game has opened that should come to the same; whether it matters
to the hunk is for the Apple TV stage to see on the device.

With the hint clear Menu reached the program as button b of the gamepad
"Remote", and not as a key, which is what the question's wording asks. That
is how the game takes it on a device: SDL opens the remote as a controller
there (`port_tvos_remote.c`), and with a remote opened neither SDL2 nor SDL3
sends a key for its presses (`scancodeFromPress`). Where no remote is opened
the keys read the same in both: the arrows, Return for Select, Escape for
Menu and Pause for Play/Pause.

**T7: the remote's shape was not asked.** The game tells the remote by its
shape: Apple's vendor ID, no right stick and no Start (`port_remote.c`).
SDL3 reports the remote as "Remote", vendor 05ac and product 0004, with 8
buttons and 6 axes on its joystick. The probe did not print whether SDL3's
gamepad has a right stick or a Start button for it, and FORK-123's
description of the remote under SDL2 on a device is read from SDL2's source,
not measured. SDL3 gives it product 4 on the same branch as SDL2, the
physical input profile. So whether the game's `remote` term still matches is
not answered here; it is the Apple TV stage's to check on the game.

**Not asked on the real Apple TV.** T3, since the sitting raises no box; and
the background's events (T5) and the tone stopping and starting (T8), since
the sitting leaves for the Home screen only through Menu with the hint set,
which stayed in the program, and it did not ask for the TV button. These
rest on the simulator. The sitting's tone is audible; whether the owner
heard it was asked and not answered. The log's last line, `App terminated
due to signal 9`, is the builder ending the app at Control-C.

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
