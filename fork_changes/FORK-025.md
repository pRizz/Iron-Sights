# FORK-025 — Immersive browser room

Room rendering performance, 2026-11-04: the CRT canvas texture now holds raw
sRGB bytes (`NoColorSpace`) and `crt.frag.glsl` decodes them with Three.js's
`sRGBTransferEOTF`. In Chrome/ANGLE D3D11, each upload into the previous sRGB
texture cost about 5 ms of GPU time against about 0.6 ms for the whole scene;
RGBA uploads cost almost nothing. `loading-screen.ts` exports `crtScreenKey`, and
`scene.ts` repaints/uploads the CRT only when that key changes instead of at a
fixed 15 Hz, so the static NO SIGNAL screen uploads once. `room.tsx` raises the idle,
reduced-motion and preparing cap from 30 to 60 fps and paces it with a carried
deadline. The old strict `now - previous < 1000/30` test skipped
frames that arrived a fraction early, so high-refresh displays drew about 27 fps.
`scene.ts` compiles programs with `renderer.compileAsync` before the first frame. The
floating cartridge's shadow updates every frame; it previously updated every
third frame. `artwork.ts`
decodes the label image before upload. Filtering the CRT texture before decoding
changes only text-edge antialiasing on the screen; the rest of the reduced-motion
room is pixel-identical. Unlike before, the static screen no longer re-uploads
unchanged pixels.

`web/tools/room-benchmark.mjs` measures room frame pacing in headed Chrome on the
host GPU (occlusion throttling disabled, 1536x864 at 1.25x by default). It reports
rAF main-thread work, timer-query GPU time, long-animation-frame blocking, idle
and pointer-hover scenarios. With a ROM it also measures one cold-shader-cache and
several warm-cache insertion/flight runs, attributing frame gaps to startup stages.
`room-benchmark-compare.mjs` prints a before/after table; reports stay in ignored
`build/web-room/benchmark`. On the RTX 3070 Laptop host (medians of three runs),
idle went from 24-28 to 60 fps with p95 frames from 36.7 to 16.8 ms and GPU time from about
6.7 to 2.6 ms per frame. The first 2.5 s worst frame fell from 210 to 97 ms, and
warm-cache insertion went from 23 to 51 fps. Cold-cache insertion/flight improved only from
roughly 9-15 to 13-25 fps. Native `portWebPrepareShaders` then linked about
87 programs synchronously for about 7 s, blocking the page for 85-140 ms per
program. That native compilation, not the room, was the cold-cache stutter; the
parallel shader preparation below replaces it.
Rare 0.2-1.4 s idle gaps occurred before and after; traces show rAF stops for the
whole page, so they are browser/host pauses rather than room work.
Validation: TypeScript, 200 Bun tests, Prettier, production assembly and exact
public-artifact verification; Chrome ROM-free room audit (59.6 fps SwiftShader
idle), actual-ROM insertion/handoff/reload/power and Exit Game/return audits.

Parallel browser shader preparation, 2026-11-04: `portWebPrepareShaders`
(`port/web/shader_prewarm.inl`) no longer links its 87 listed programs one at a
time. Where the context offers `KHR_parallel_shader_compile` (enabled explicitly
in `port/web/shader_parallel.inl`), it keeps a window of eight programs issued
without any status query and refills it as programs finish. It polls
`GL_COMPLETION_STATUS_KHR`, yields between polls with real completed counts, and
bounds each finish slice to about 8 ms. Only completed programs get their
compile-status checks, attribute/uniform lookups and load. Issuing all 87 at
once removed the per-program waits but queued the room's own WebGL frames behind
the whole list in Chrome's shared GPU process (single blocks of 130-760 ms);
the window removes those. Without the extension, the previous sequential path
remains. To allow this, `gfx_opengl_create_and_load_new_shader` in
`port/fast3d/gfx_opengl.cpp` is split into `gfx_opengl_shader_build_begin`
(sources, compile, attach, link) and `gfx_opengl_shader_build_finish` (status
checks, attribute/uniform lookups, load). Desktop calls both back to back.
Since FORK-130's third round (2026-12-18) the batch also builds each
listed program's retained twin, the program the level reflection's cube
draws a captured room with: `gl_ret_program_build` is split the same way
(`gl_ret_program_issue`, `gl_ret_program_finish`), a finished program's
twin is issued into the same window of eight, and none is made for a sky
or water program, whose twin WebGL refuses to link. They were compiled in
play at the cube's first use of each, 11 to 85 ms a time. Startup shader
preparation went from 120-128 ms to 207-256 with the browser's shader
cache warm and from 1.0 s to 2.1 in a new profile; `GE_WEB_TWINS=0`
leaves them out. The
only desktop difference is that the compile-status checks now run after
`glLinkProgram` instead of after each compile, with the same fatal error
report. Shader sources, the program pool, rendering and desktop prewarm
scheduling are unchanged. The browser batch is included at the end of
`gfx_opengl.cpp` (FORK-027 hook pattern). The final `total/total` progress is
still reported. The native log names the window, issue time and longest finish
slice.
`room-benchmark.mjs` on the same RTX 3070 Laptop host, before → after (cold cache
is one run each, warm is the median of three): cold insertion went 13 → 48 fps
(p95 frame 640 → 20 ms), powering 22 → 60 fps and TV flight 12 → 150 fps
(p95 107 → 17 ms). Cold select-to-handoff fell from 8.0 to 3.1 s, and cold
graphics preparation from about 7.1 s to about 1.3-1.5 s. A separate probe of
four fresh-profile cold starts measured 0-2 ms of long-animation-frame blocking
during preparation; issuing all 87 at once had measured 130-490 ms. Warm
insertion went 51 → 65 fps. Single 110-190 ms gaps remain at the preparation
boundaries; they come from runtime startup before and after preparation, which
the baseline also has. `startup-audit.mjs` used to slow preparation by
delaying each zero-ms native yield 80 ms, which assumed one yield per program.
In the room, preparation now finishes inside the cinematic, so the audit holds
those yields until the TV is fitted and then delays them 400 ms. It still
exercises the fitted-screen wait, F2 and Resume startup. Validation: optimized
Wasm via `web_build.py` with the logo-policy audit; Chrome `startup-audit.mjs`,
`room-game-audit.mjs` and `room-exit-audit.mjs` on the actual ROM; 201 Bun
tests; Prettier; the web prototype tests; Bright Builds checks; and a two-pass
gallery regeneration with zero changed image cells, plus `verify`. Desktop was
rebuilt by the gallery and captured unchanged. Reports stay in ignored
`build/web-room/benchmark/parallel-*.json`. Firefox and Safari were not measured;
without the extension they keep the sequential path.

Startup stage track, 2026-11-04: the stage gauge restarts at every stage, so it
never showed how far the whole startup had come. A second row under it now does:
six segments (Saves, Download, Runtime, Cartridge, Graphics, Start), with
finished stages green, the current stage gold and pending stages outlined, plus
"Stage N of 6" and the stage name. `STARTUP_STAGES`/`stageTrack` in
`web/src/startup-progress.ts` map every label the engine, app and native runtime
report to a stage. "Ready to play", which the room shows only after start, counts
as complete. Unknown labels and "Startup paused" hide the row. It is a stage
count, not a weighted overall percentage: stage durations vary too much between
cold and cached launches (download size, 0.1-1.5 s of graphics preparation), and
Compiling WebAssembly and Starting GoldenEye cannot be measured. A skipped stage
such as a cached download just counts as passed, so the row never goes back. The
TV loading screen (`room/loading-screen.ts`) paints the row between the gauge
and its footer. `MissionProgress` adds it to the startup screen and the standard
launcher's bar, with a screen-reader "Startup stage N of 6" text. The room
canvas exposes `data-room-loading-stage`. `startup-ui-audit.mjs` asserts 2/6
during the held download, 3/6 during the held compile, and an empty value once
loading ends. `startup-audit.mjs` asserts stage 3 on the remembered-ROM startup
screen, whose no-overflow checks at 1440x900, 390x844 and 844x390 still pass.
This is a display-only change with no native or gallery inputs. Validation:
stage-order and CRT-track unit tests, all 207 Bun tests, TypeScript, Prettier
on the changed files, and Chrome `startup-ui-audit`, `startup-audit` (actual ROM)
and `launcher-ui-audit`. Screenshots of the TV, the startup screen at three sizes
and the phone launcher bar were reviewed; they are private in
`build/web-startup/{ui-stages,stages-audit,stage-shots}`.

Room transitions use 0.9-second cartridge insertion, 0.3-second power-on,
1.3-second TV flight and 1.5-second return to the room. The return camera retains
its 0.3-second crossfade hold and completes its retreat within the shared phase
duration, avoiding a camera snap when interaction resumes. This replaces the
earlier 1.9/0.9/2.8/3.1-second sequence. Slow idle cartridge rotation, easing,
reduced-motion fades and the real engine-readiness gate remain intact. Sources:
`web/src/room/flow.ts`, `cinematic.ts` and their boundary/endpoint regressions.
Validation: 167 Bun tests, TypeScript, scoped Prettier, production assembly and
exact public-artifact verification pass. Edge room checks pass responsive,
reduced-motion and fallback behavior; actual-ROM entry/Exit Game audits pass
normal and reduced motion, warm power resume and exact save preservation using
the existing local optimized runtime. Native sources are unchanged and the
gallery freshness check passes. Private evidence: `build/web-room/faster-timings-*`.

**Import** and **Export** now belong to GoldenEye's four-campaign
Files screen, as clarified by the owner. The web action area has two rows
and three columns: Import/Export at left, Copy/Options in the middle and
Erase/Exit Game at right (FORK-034). This replaces
the earlier upper-right room toolbar, whose component/styles are removed; the
room returns to its canvas-only presentation. Native labels and cursor actions
use small `GE_WEB` hooks in `src/game/front.c`, `port/web/runtime.c` and
`port/web/lifecycle.c`; `web/src/engine.ts` and `web/src/runtime-types.ts` carry
the typed callback/metric boundary.
Accessible transparent browser targets follow the measured native bounds and
the 4:3 menu band, preserving direct file-picker gestures on touch devices.
Their hover state remains transparent so the native menu supplies the same
highlight as Copy, Options, Erase and Exit Game. Browser context menus are
suppressed on these targets while ordinary browser UI keeps its own menu.
The scoped focus hook in `web/src/capture.ts` permits focus on these game-menu
targets; real window blur/visibility loss still pauses the game.
`web/src/capture.test.ts` covers that scoped exception and unrelated focus pause.
They are absent outside the idle Files screen, including copy/erase/exit modals.
Desktop native builds now share the six-button layout through FORK-034's
`GE_SAVE_TRANSFER` adapter; browser callbacks and accessible targets stay web-only.

Both actions reuse the portable JSON codec: all campaigns, profiles and settings
travel without a ROM. Import confirms full replacement and restart. The backup
is staged as `.pending-save-restore.json` in the existing IDBFS mount, outside the
export allowlist; the running game's campaign files and cached EEPROM stay
intact. A fresh runtime validates/applies the marker before native startup,
then clears it durably. Failed staging rolls back the marker; failure during
application stops initialization for safe retry. The ordinary live-file restore
guard, database/mount/lock identities and existing backup format remain intact.
Legacy F2 backup and restart/restore controls remain available.

Focused sources are [browser targets](../web/src/file-save-actions.tsx),
[styles](../web/src/file-save-actions.css), [backup handlers](../web/src/app.tsx),
[game stage](../web/src/player.tsx),
[browser dialogs](../web/src/save-transfer-dialogs.tsx),
[staging/persistence](../web/src/persistent-files.ts),
[actual-game audit](../web/tools/file-menu-save-audit.mjs),
[launcher audit](../web/tools/room-save-audit.mjs) and
[live-game lifecycle audit](../web/tools/room-exit-audit.mjs).
The native Files/Exit audit clicks now use direct screen coordinates, without
the former edge-sweep resynchronization workaround (FORK-024). Moving the transfer
column left left that audit clicking Options at the old Exit Game position, so it
failed waiting for the room while the product worked. It now clicks Exit Game at
its current position, fails if the click opens nothing or No does not return to
Files, and requires the audio tap to have heard the game before room silence counts.
The actual-game Files audit checks transparent hovered targets and scoped
context-menu cancellation alongside the existing save transfer flow.
The real IDBFS regression passes staged import/reload, marker exclusion/cleanup,
quota-failure rollback, failed application/retry, exact campaign/profile
replacement and the live-file guard. The retained launcher audit passes
confirmation/cancel, invalid-data
preservation and exact reload while asserting the room has no transfer toolbar.
Actual optimized-game Edge checks pass direct and native-cursor export, import
confirmation/cancel, invalid-data preservation, exact campaign/profile reload,
imported HUD preference and phone/tablet bounds. Touch-mode checks pass the same
flow with controls clear of the action area. Chrome's native Exit Game audit
passes return-to-room, warm power resume and legacy save management. The touch
fixture also exercises the actual browser targets and direct file-picker gesture
without a ROM (`web/tests/touch-driver.tsx`, `web/tools/touch-ui-audit.mjs`).
WebKit's touch-end gesture opens the picker directly; compatibility clicks are
suppressed to avoid double activation. Edge/WebKit fixture acceptance covers
touch import, single export activation and hiding the targets outside Files.
Native controller/cursor import opens a small Choose backup file prompt to
obtain the browser gesture; direct pointer/touch targets open the picker
immediately. Its confirmation UI is extracted into the focused dialogs module.
Current publication is tracked in WEB-003. Physical Safari
acceptance is not claimed; the older broad Windows WebKit room fade-marker
limitation remains separate from these save-transfer checks.
The save audit waits for the export button to become visible and enabled before
starting its download-event timeout, including after reload. Click/download
promises are observed together. This prevents slow engine initialization from
consuming the download deadline; Edge passes with the reload's Wasm response
deliberately held for 32 seconds, and the focused WebKit save audit passes.
Private timing evidence is `build/web-room/opacity-slow-save`.

The controller GLB's generator label now identifies Iron Sights. Regenerated it
from the same pinned/hash-checked sources and updated the public allowlist and
model digest table. Geometry, texture bytes, source authors and CC BY 4.0
attribution remain unchanged; the console GLB is byte-identical. This supersedes
the old Project Midas generator label without changing prop appearance.

The ROM dialog and retained launcher no longer show the former marketing
tagline. Outside clicks/taps dismiss the idle dialog, while padding clicks and
drags beginning inside leave it open; the existing validation guard remains.
Native dialog focus restoration is preserved. Panel/backdrop use a 160 ms
crossfade through discrete top-layer/display transitions, removed under reduced
motion. The dialog fits portrait and short landscape viewports.

Fullscreen startup, retained launcher progress and in-TV startup share a dark
watch/HUD treatment: beveled panels, compact capitals, gold headings and segmented
green gauges. [Shared theme](../web/src/mission-theme.ts),
[accessible meter](../web/src/mission-progress.tsx) and [styles](../web/src/mission.css)
keep DOM/CRT palette and progress presentation consistent. Real percentages and
indeterminate native progress semantics remain; reduced motion holds the activity
indicator still. Existing scanlines/interlacing, blue idle no-signal, loading stages,
startup pause/retry, attribution/build time and storage/game lifecycle stay intact.
The [ROM dialog](../web/src/room/rom-dialog.tsx), [dialog CSS](../web/src/room.css),
[startup panel](../web/src/startup-screen.tsx), [startup CSS](../web/src/startup.css),
[launcher](../web/src/player.tsx) and [CRT painter](../web/src/room/loading-screen.ts)
own the presentation. The accepted room plan and WEB-010 record scope/verification.
The room paints during active cartridge checking beneath the dialog fade, and
stage/percentage changes invalidate the CRT immediately rather than waiting for
its normal 15 Hz texture refresh. This closes a fast-selection gap in initial
loading feedback; an idle open dialog still suspends room rendering.

Validation: browser type checking, 146 unit tests, production assembly and exact
site allowlist/Wasm digest verification passed. Edge room checks cover outside
mouse/touch dismissal, inside/drag guards, fade entry/exit, focus restoration and
reduced motion. Actual-ROM first/cached startup checks pass uninterrupted loading
feedback, overlapping preparation/insertion, fitted-screen hold and interrupted
handoff recovery. Remembered-ROM loading panels fit 1440×900, 390×844 and 844×390;
indeterminate progress has no percentage value and stops animating under reduced
motion. Captures/traces remain private under `build/web-ui-refresh`.

Current first-visit startup prepares the native game as soon as a valid ROM and
runtime are available, overlapping cartridge insertion, power and flight.
`room/loading-screen.ts` draws real download/initialization stages and progress
into the TV texture. Existing CRT noise/scanlines gain subtle alternating fields;
reduced motion disables these animations. `flow.ts` holds a screen-fitted phase
until preparation completes. The first game frames wait behind the cinematic;
handoff resumes the same instance and waits for fresh graphics before fading.
The room keeps rendering, capped at 60 fps while preparing (30 fps before the
2026-11-04 performance pass), replacing the prior
static-TV hold. Actual pauses offer Resume startup within the room, including an
interruption during handoff. The game canvas/storage lifecycle stays intact.
Chrome and audio-enabled Linux WebKit pass deliberately slowed actual-ROM
first/cached startup, overlapping preparation/insertion, fitted-screen progress,
F2 and handoff focus recovery, and native Upright settings checks. Edge passes
the room/fallback and native Exit Game/warm-power/save-management regressions.

The earlier centered-feedback slice shipped in `ce782cb`; acceptance history is
WEB-010. `startup-screen.tsx`/`startup.css` retain centered download/initialization
feedback for remembered-ROM launches that skip the room, plus actionable errors.
Progress uses actual download percentages and completed graphics-preparation
counts; unknown work remains indeterminate on either surface.
`engine.ts` paints before entering Wasm and keeps feedback until graphics begin.
Real pauses during preparation expose **Resume startup**, so an F2/focus
interruption cannot strand initialization behind its progress screen.
The existing native incremental prewarm of 87 known shader programs stalled
visible browser logos because a single compile can exceed its 3 ms budget.
Browser-only preparation in `port/fast3d/gfx_pc.cpp`, `port/src/main.c` and
`port/web/lifecycle.c` now finishes that list before animation, yielding and
reporting each completed program. `room.tsx` now animates the CRT during that
preparation. Desktop scheduling/rendering is unchanged.

`UserFilesInUse` distinguishes another tab's save-writer lock. Startup failures
now open an accessible centered dialog with explanation, Retry and controls;
no scrolling is needed, and retry can acquire the lock after the other tab closes.
The save protection itself is unchanged. `player.css` removes the game canvas's
gold focus outline while keeping UI keyboard-focus indicators.
`capture.ts` replaces its 100 ms gameplay-arrival pause with a live mouse-free
state and a small capture affordance. Cutscene/watch transitions keep keyboard
play running; click/key gestures can capture the mouse. Real focus loss, manual
pause and unexpected pointer release still pause, including focus loss during a
pending capture request. `capture.test.ts` covers those boundaries.

The private startup observer/report/audit records actual program progress,
frame counters, browser focus and GL stalls. In comparable Edge/SwiftShader
cold samples, the first eight logo seconds improve from about 8-11 graphics fps
to 57-60 fps; observed long stalls move behind approximately 7 seconds of cold
preparation, or 0.92 seconds on a cached reload. This moves startup work before
animation rather than claiming to eliminate compilation or establish hardware
performance. Traces remain under `build/web-startup/{baseline-sources,prepared}`.
Actual control-transition audits pass in Edge and isolated Linux Firefox. The
full Edge room/Dam/audio/watch/focus/capture/reload audit, Chrome launcher
campaign/profile/settings/backup/ROM removal, and repeated native Exit Game/warm
resume pass. Existing private game audits now navigate by exported native stage/
control counters instead of assuming fixed logo timing or a false Resume overlay.
`startup-ui-audit.mjs` holds real download/compilation to test progress and F2;
the Pages workflow runs it without a ROM. The gallery's two independent passes
reproduce all 72 views and 35 icons with zero changed image cells; its source
fingerprint/HTML are refreshed. Optimized Wasm, 272 strict callback compilations,
logo/spike and gallery regressions pass. All 119 unit tests, strict TypeScript,
formatting and exact artifact checks pass. Edge and Windows WebKit pass loading/
compilation/F2, centered-lock/retry and room/fallback checks. Chrome also passes
reduced-motion cutscene/control/watch/focus acceptance. The final startup audit
asserts preparation finishes before graphics, with loading feedback throughout.
No private captures or ROM data are added; Safari remains experimental.

Source `ce782cb` passed Pages `40223366320`, Windows builds/provenance
`40223366337` and Bright Builds `40223366331`, deploying clean runtime
`653be0dbfb70c828`. Public Wasm size/digest/MIME, frontend chunks, models and
artwork match the exact artifact. The live Edge UI audit passes progress/F2 and
centered save-lock recovery; live Chrome traces prove preparation finishes before
graphics and loading remains visible for both first and remembered-ROM startup.
Live Edge also passes reduced-motion startup interruption/resume, the complete
Dam cutscene/control/watch transition, capture and real focus/Escape pauses.
Evidence is private in `build/web-startup/published-{ui,startup,control}` and
`build/web-room/public-artifact-report.json`. This documentation records acceptance.

**Status:** Refined desktop room and cinematic are implemented, verified and
published on GitHub Pages. Safari remains experimental.

The licensed console/controller, background-drag cartridge pivoting, proportional
game presentation and screen-fitted TV-flight endpoint shipped directly on main
in `ed459f2`/`69842af`. Pages `40164551815`, Windows builds/provenance `40164551755`
and Bright Builds `40164551825` passed. Publication acceptance is tracked in WEB-010.

The lifecycle follow-up on `main` makes native EXIT GAME return to a paused
browser room with a reverse TV transition. `port/src/video.c` routes only web
quit requests through `port/web/lifecycle.c`; desktop SDL_QUIT/atexit behavior
remains inherited. `engine.ts`/`app.tsx` pause and release input/audio, flush saves
and retain the live native instance and its save-writer lock. `flow.ts`,
`cinematic.ts`, `scene.ts` and `room.tsx` rebuild the room over the paused
framebuffer, crossfade and reverse the flight/power sequence. The inserted
cartridge's power switch resumes that same instance; handoff waits for new
graphics tasks, without a second `main` call or new game canvas. Reduced motion
uses a short fade. Explicit exit cannot automatically re-enter the game.

Ordinary fresh page loads now auto-start a successfully validated remembered ROM
without constructing the room or fetching prop GLBs. `rom-manager.ts` reports
restore success; `session.ts` makes entry decisions explicit and waits for engine
readiness. F2 holds startup while controls are open. Storage controls add
**Restart to manage saves**, which flushes and reloads into `?controls=1` so
backup restoration remains available before native EEPROM initialization. Closing
controls removes the query and allows startup. This supersedes the earlier fresh
returning-player power prompt; room power resume remains after explicit exit.

Lifecycle verification: 112 unit tests, strict TypeScript, optimized Wasm and all
272 strict callback compilations pass. Both native gallery capture passes produce
zero changed image cells; the source fingerprint/HTML are refreshed, integrity
and eight gallery tests pass. Edge's actual native No/Yes confirmation, reverse
flight, frozen frames/silent audio/released input, physical warm power resume,
repeated exit, unchanged save files and management restart pass. The same native
exit cycle passes isolated Linux Firefox and Chrome with reduced motion. The
full Edge launcher audit passes
Dam/audio/capture/focus/watch, campaign/profile/settings reload, actual backup
restore and ROM removal. The room gameplay audit verifies cached auto-start and
no prop downloads after reload. Windows WebKit's ROM-free room/fallback checks
pass; actual Safari remains experimental. New `room-exit-audit.mjs` and the Linux
helper's `exit` mode keep private evidence under `build/web-room/exit-*`; no ROM
or private captures enter Git.

Lifecycle source `ea804df` passed Pages `40167224238`, Windows builds/provenance
`40167224278` and Bright Builds `40167224228`, then deployed clean runtime
`04853c2b485e431a`. The public Wasm size/digest/MIME, frontend graph, models and
artwork match the artifact. Live Edge passes native Exit Game/reverse/warm-resume,
repeated exit, stable saves and management restart. Live Chrome passes normal
Dam movement/audio/watch/focus/capture and unchanged save backups after cached
auto-start, without loading room props. WEB-010 records final acceptance and
private evidence locations. This documentation update persists those results.

The user requested a canvas-only initial experience with realistic room props,
a CRT, rotating cartridge ROM selection and an animated insertion/power/TV
transition. Its original returning-player power prompt is superseded by the
cached auto-start behavior above; explicit exit still presents the inserted prop.
This replaces the initial visible launcher presentation introduced by FORK-024;
its storage/game interfaces and retained HTML controls remain authoritative.
F2 opens controls, Alt+Enter toggles fullscreen and P remains the native watch.
The upper-right Exit fullscreen overlay button is removed at the owner's
request; Alt+Enter and the browser's Escape behavior provide fullscreen exit.
The retained launcher's Fullscreen control remains available. The launcher UI
audit checks the overlay is absent and Alt+Enter exits fullscreen.
The [room plan](../scripts/port/web_room_plan.md), WEB-007 through WEB-010 in
[progress](../scripts/port/web_target_progress.md), AGENTS routing and the documented
chrome override persist scope for later sessions. Candidate models are tracked
with their licenses; the console download currently requires authentication.

`web/src/room/` now contains a pinned Three.js scene and pure transition module.
The full-window entrypoint shows an original CRT, cables and cartridge with
licensed console/controller models, a blue signal screen, wood floor, hover targets,
insertion, red power switch/LED and TV camera flight. F2 reveals the retained
Solid launcher without remounting the game canvas; Alt+Enter requests fullscreen
on the shared container. Errors/save failures reopen controls. Room rendering
pauses while hidden or covered and is disposed after game graphics begin.
Reduced motion suppresses idle movement/flicker and substitutes a short fade.
The initial `props.ts` box stand-ins were superseded by shaped prop modules.
The procedural console/controller are now replaced by Swayne's console and
Marshle's controller, both CC BY 4.0. `models.ts` loads only local, self-contained
GLBs; `console.ts` retains the physical switch and places the red power LED at
the front center between the controller sockets, replacing its incorrect
player-one-port location. An original gray controller plug seats flush at the
measured player-one socket center/face/rim radius. Its rounded shell has a
sculpted thumb recess and a smaller rounded gray cable collar before the black
strain relief. `controller-plug.ts` owns these procedural details, using the
owner's real-plug photo only as a shape reference. The cable starts inside the
relief and follows its axis before bending toward the floor. The model-local
attachment keeps the plug/cable aligned with console placement. Other cables
retain their curves. Geometry regressions compare the seating ring with the
actual licensed GLB's rim vertices and check normals/transformed cable alignment.
The refined plug passes TypeScript, all 146 unit tests, production assembly/
allowlist and Edge's interaction, responsive, reduced-motion, framing and
context-loss room audit. Front/side neutral-light and powered/unpowered room
captures were visually reviewed under ignored `build/web-room/plug-detail` and
`console-details`. Native/gallery inputs are unchanged; gallery verification
passes without regeneration. Sources include
[plug geometry](../web/src/room/controller-plug.ts) and its
[actual-model regressions](../web/src/room/controller-plug.test.ts).
The procedural additions leave the licensed GLBs and their hashes unchanged;
`MODELS.md` includes them in the runtime modification notice. `controller.ts`
uniformly fits the controller. The CRT/cartridge remain original.

The front-detail correction passes TypeScript, 144 unit tests, site assembly/
allowlist and Edge room interaction/responsive/framing/fallback checks. Powered
and unpowered console closeups are visually reviewed in ignored
`build/web-room/console-details`; native rendering inputs do not change.

The Joseph Rohm candidate remains optional and is not claimed as shipped. Native
GLSL CRT effects include restrained tracking/noise, scanlines and a power-on
phosphor line. Reduced motion disables those temporal effects. `cinematic.ts`
aligns the cartridge over the slot before descent and eases the TV approach;
the room crossfades only after game graphics begin. Idle room drawing is capped
(now 60 fps; originally 30), static geometry is batched without absorbing interactive/LED parts,
and stationary shadows are reused. Tests cover transform preservation and the
keyframe endpoints. Context/chunk/image failures retain the standard launcher.
F2 can close an idle ROM/error modal to reach those controls, including when a
damaged remembered ROM restores before the first key gesture. Busy validation
and backup-confirmation dialogs remain protected. A direct browser regression
covers the modal-to-controls route rather than relying on cache timing.
Sustained slow room frames reduce its pixel ratio to 75%, then 50%, with smaller
shadows; isolated hitches and the game renderer/settings are unaffected.

`pivot.ts` adds primary-pointer background dragging only for the floating
cartridge. Direct cartridge selection remains clickable, six pixels distinguish
dragging from clicking, pitch is bounded to 60 degrees and yaw follows horizontal
movement. Pointer capture and cancellation handle leaving the canvas, lost focus,
controls/dialogs and transitions; a completed drag cannot activate a prop.
Manual tilt/yaw ease into slot alignment. Reduced motion permits direct dragging.
`framing.ts` and `cinematic.ts` fit the camera to the 2.35-by-1.7 screen and 42-degree
field of view, face it head-on and contain all corners at the end of the flight.
This replaces the fixed destination that approached too far into the screen.

`presentation.ts`, `player.tsx` and the player/room styles replace viewport
stretching with a centered canvas fitted to the actual framebuffer ratio, and
mouse mapping uses the same visible element bounds. Native resolution changes
are observed. Absolute positioning and deferred, deduplicated size writes avoid
WebKit resize-observer feedback.

**Stage-filling framebuffer (2026-11-11).** The page now also chooses the render
resolution: 150 ms after the game stage settles on a new size (window resize,
rotation, browser chrome, Controls, fullscreen), `presentation.ts` asks the
running game for a framebuffer of the stage's size through
`portWebResizeFramebuffer` (`port/web/lifecycle.c`, `SDL_SetWindowSize`; the
renderer already follows `SDL_WINDOWEVENT_SIZE_CHANGED`). The scale is the full
device pixel ratio for touch play (FORK-028) and CSS pixels for a mouse, as
SDL's own browser window used before. The renderer widens the view for shapes
wider than 4:3 but stretches taller ones (a portrait legal screen came out
vertically stretched), so the requested height is at most three quarters of the
width. Landscape phones and desktop windows of 4:3 or wider are covered
completely; a portrait phone gets its full width at 4:3 (390x293 CSS pixels on
a 390x844 phone, up from the 390x219 16:9 strip) with bars above and below.
Otherwise bars appear only for the moment before the new size arrives, during
which the old framebuffer stays contained rather than stretched. The export
returns 0, and the page asks again every
250 ms, until SDL has a window and the first-start icon stage (FORK-019) has
ended. This fixes two faults in the earlier arrangement. On a desktop browser,
SDL's resizable window read the canvas's CSS size, which `presentation.ts`
itself derived from the framebuffer's aspect, so the aspect never changed after
startup: a 1280x720 window could keep a stale 1024x700 framebuffer with bars on
every side. On touch the framebuffer was fixed at a startup 16:9 fit, which
pillarboxed landscape phones and left portrait a thin strip after rotation.
`gfx_sdl2.cpp` makes every browser window non-resizable and skips the display
fit unconditionally, replacing the touch-only `GE_WEB_FIXED_FRAMEBUFFER` flag
(the launcher no longer sets it). An older runtime without the export keeps the
contained presentation. `presentation.test.ts` covers the size rule;
`touch-game-audit.mjs` now requires the framebuffer to fill the stage (4:3 at
full width in portrait) at start, after rotating to portrait and after a tablet
resize, replacing its check that rotation kept the starting resolution.

**Cost of the full landscape picture (2026-12-05).** The 2360x1364 landscape
framebuffer the next paragraph's fix gives the owner's iPad is more than its
GPU draws 60 times a second with Tone Mapping on, which the owner met as slow
play. FORK-120 has the measurements, the frame pacing that keeps the game to
what the page shows, and the notice; the stage and framebuffer rules here are
unchanged, and a limit on the touch framebuffer was tried and rejected there.

**Stage on what is visible (2026-11-29).** The owner reported that on mobile
web, after turning the device, the canvas no longer filled the screen and stayed
smaller. The framebuffer rule above was not at fault: it follows the stage. The
cause was measured on the owner's iPad (iPadOS 27.2.1, Chrome 158, which is a
WKWebView) by a diagnostics script on a LAN preview of the site. After a turn to
landscape that browser keeps the page laid out at its portrait size:
`documentElement.clientWidth`, `innerWidth`, the fixed box, `100dvw`, `100svw`
and `visualViewport.width` all stayed 820 in a window 1180 wide, over a layout
1042 tall of which 682 was visible. Only `outerWidth` (1180) and
`visualViewport.height` (682) were right; `screen.width` never turns there. The
page was 820 wide with the browser's own background beside it, the dark bar the
owner saw, and it could be dragged up and down by the 360 pixels the layout was
too tall.

Until this change touch play sized the stage from `min(innerWidth,
visualViewport.width)` by `min(innerHeight, visualViewport.height)`
(`touch-viewport.ts`), which gave the right height on that iPad and the clamped
width. A first attempt the same day made the stage the browser's fixed box, on
the theory that those readings were stale at the `resize` event. Emulation
showed that fault only when it was fed stale readings; on the iPad the bar
stayed and the stage became 1042 tall. It was never pushed.

In touch play the stage now takes `visualViewport`'s box, its offset and its
size, read again on every window, viewport, orientation, fullscreen and layout
signal, wherever that box is not the browser's own fixed box.
`touch-viewport.ts` publishes it on the page's root
(`--touch-view-left/top/width/height` on `.experience`) and the stage
(`touch.css`), the room layer, the startup screen, modal dialogs, the hint and
the phone-keyboard button (`room.css`, `startup.css`, `style.css`, `touch.css`)
all place themselves by it. Each rule's fallback is what it was before, the
browser's own fixed box (`position: fixed; inset: 0`; the stage's `height:
100dvh` is gone), which is what mouse play, a pinch zoom and a missing
`visualViewport` get, and also touch play wherever the two boxes agree within
half a pixel (`fillsLayout`, against a hidden fixed element the module adds):
nothing is published there, so layout places every screen in the same frame
as the window changes. What is visible cannot be wider than the page, so the
page is widened, but only under a layout made for another window, one taller
than the whole window (`layoutIsForeign`: `documentElement.clientHeight` above
`outerHeight`, 1042 against 820 on the iPad). Then, when `outerWidth` is wider
than both what is visible and the layout, on a coarse pointer, a hidden element
of that width is added to the
body (`.view-widener`), and when `visualViewport` then reports more width the
element is kept at exactly that much. It is dropped when the layout is itself
wide enough and it never exceeds the visible width, so the page does not pan
sideways. A trial that shows nothing more after one second and at least 12
drawn frames is undone (a zoomed desktop window, a browser that reports
`outerWidth` in other units), as is one under which a zoom begins, and that
window width is not tried again until the window has another width, so the
next turn tries once more. Both bounds are needed: one second alone could be
outlasted by a game stall, which would leave the bar for the session, and a
count of 60 frames alone never ended within 30 s in CI, whose software-drawn
room makes fewer than two frames a second (ebaa4f04 failed the Pages build
there). The
bound ends a trial and never sets the stage's size. `presentation.ts` is unchanged and follows the
stage. On the iPad: a turn to landscape gave a 1180x682 stage and a 2360x1364
framebuffer about 0.3 s after the turn, and a turn upright gave 820x1042 and
1640x1230 with the element removed, and the owner confirmed that the picture
fills the screen. With the overlays' rules added, the room layer and its canvas
and the startup screen read 1180x682 in landscape and 820x1042 upright there,
the hint sat centred at the top of the visible box, and the owner confirmed the
room and the loading screen fit. A dialog was not opened on the device.

The two conditions above (publish only a box that differs, widen only under a
foreign layout) came after those device checks, on 2026-11-30. Until then the
box was published whenever touch play had a reading, and any wider `outerWidth`
on a coarse pointer began a trial. The commit with the 12-frame bound
(308b88bd) failed the Pages build in `test:room`, where the ROM dialog opened
at a 390x844 touch window was not inside the window. Readings in Edge at that
size showed two things the page did in a window the browser had laid out
correctly: the browser's window was 522 wide there (`outerWidth`; a desktop
window has a minimum width), so a trial widened the page to 522 for its second
at each change, and the published box is written a frame after the window
changes, so a screen placed by it trails the window by that frame. With the
conditions the same readings show no published box and no added width, and
the dialog inside the window at both sizes. The overlays' rules were therefore
never published from ebaa4f04 or 308b88bd; they are published with this
correction. The owner deferred a second iPad check of this build (2026-11-30),
so on the device the conditions rest on its earlier readings (a 1042-tall
layout in a window 820 tall, a visible box 682 tall), not on a run of this
build.

Where the layout is taller than what is visible the page can still be dragged
by a touch that starts outside those screens; none does while one of them
covers the visible box.

`web/tools/stage-rotation-audit.mjs` (`bun run test:stage URL`, run by the
Pages workflow, ROM-free) requires the stage, and the room layer or startup
screen over it, to cover the visible window, the controls' variables to match
it where they are published and the canvas to sit whole and centred in it: at
a 390x844 start, after turns both ways (after which it requires no published
box and no added width, the window being one the browser laid out), after
turns and a browser-bar height change for which the page
hears no event, in fullscreen (with turns where the browser lets a fullscreen
window be resized: Edge does, the Chromium that CI installs does not, and there
only the fullscreen fill is checked), under a model of the iPad's state
(`tools/stale-viewport.mjs`: the layout stays at the emulated size while
`outerWidth` and `visualViewport` report another window, with the visible width
limited to the page's own) in both directions, with the ROM dialog opened in
that state and required whole and centred, with a window width that shows
nothing more (a window 820 by 600 over the 1042-tall layout, reporting 1640
wide), and after a desktop resize. `touch-game-audit.mjs` now also
requires the stage to cover the window and the controls to cover the stage at
every step, turns back to the starting shape, repeats a bar change and both
turns without events, runs the iPad model (a 1400x600 window over a 1024x768
layout rendered 2800x1200) and requires the corner lifts (FORK-028) to be
unchanged after each round trip. Its added steps at first measured as soon as
the window changed and failed 2 runs in 5; a looped run showed the page right
each time, about 150 ms later, and each step now waits for the stage to reach
the window and the picture the stage. `touch-viewport.test.ts` covers the
visible box, the two conditions and the widening steps. Validation of the
build with the conditions, in Edge (Chromium) on Windows
against a fresh `web_build.py video` build and the assembled site: `test:stage`
4 runs of 4 (one on the fresh build), the real-ROM audit 3 runs of 3 at phone size and 2 of 2 with
`MIDAS_TABLET=1` (lifts 0 and 36 throughout, the iPad model rendered
2800x1200), `test:touch`, `test:launcher`, `test:room`,
`test:startup`, the typecheck and 284 unit tests pass. No audit covers the hint
or the phone-keyboard button in the iPad's state. On hardware it was seen only
on the one iPad in Chrome. Not verified: Safari on an iPad or iPhone, any
Android browser, a Home Screen launch, a phone (a second device loaded the
first preview and its result was not reported), and Playwright's WebKit, which
is not installed on this machine. No per-frame work is added, so there is no
benchmark for this change. The first push (a94e379f) failed the Pages build
in this audit, at `page.setViewportSize` inside fullscreen (`To resize
minimized/maximized/fullscreen window, restore it to normal state first`), so
nothing was published from it; the audit now skips the turn there, and the
stage fix was published from c5d4f5d3.

**Safe-area text inset (2026-11-15).** The stage-filling canvas runs under an
iPhone's notch and rounded corners, which clipped the show_fps counter in the
top-left corner. The canvas still fills the stage; only the text moves.
`safe-area.ts` reads `env(safe-area-inset-*)` (the page sets
`viewport-fit=cover`) through a hidden fixed probe. It reports how far each
inset reaches into the canvas's bounds, as a fraction of the canvas width or
height, through `portWebSetSafeArea` (`port/web/lifecycle.c`). It reports again
whenever the canvas, window or orientation changes, and once the game starts.
`portWebSafeAreaTopLeft` turns the left and top fractions into HUD units. x
uses the larger of the wide frame's unit (window height / viY) and the
stretched frame's (window width / viX), so text clears the inset in either
mapping. The first version moved only the FPS counter, which then ran into the
mission clock. The shared top-left corner layout (FORK-015,
`portHudSafeArea` in `port/src/port_mission_clock.c`) now applies the inset to
the counter, the Wide HUD clock beside it and the console's notices together;
the Debug Position readout starts no nearer the edge than the inset
(FORK-084) and below the corner's text.
A canvas that does not reach the inset, and every desktop or Android browser
without one, gets no offset; native builds take one only from the
`GE_HUD_SAFE` audit variable. `safe-area.test.ts` covers the inset-to-canvas
rule, and `web_build.py video` compiles and exports the bridge. Not yet checked
on a physical iPhone or in a WebKit device emulation.

`tools/prepare-room-models.mjs` verifies pinned acquisition hashes and regenerates
the console-only GLB (203,896 bytes) and controller GLB (1,204,348 bytes).
`tools/model-geometry.mjs` preserves normalized vertex attributes when isolating
the console's existing switch; a regression prevents overbright packed colors.
The controller retains its source mesh, normals, UVs and unchanged PNG. Both props
are exact size/hash additions to `room-assets.ts`; `MODELS.md` records authors,
CC BY links, redistribution sources, changes and output hashes. Site assembly
includes that notice alongside the cartridge artwork notice. No external model
or texture download occurs at runtime. GLB texture ImageBitmaps are closed at
teardown, and model-load failures retain the standard launcher.

The user's later artwork request supersedes the original text-only cartridge
label. Their supplied AVIF is copied unchanged to
`web/public/room/cartridge-art.avif`; UV cropping and a material mask select the
printed label. [Artwork provenance](../web/src/room/ARTWORK.md) records the source,
size, hash and explicit user request. It is not ROM-extracted data. Site assembly
includes Three.js/artwork notices, and `tools/room-assets.ts` records exact
size/hash checks for the approved images and model GLBs. A lossless PNG copy
with identical decoded pixels is also explicitly hashed/allowlisted for backends
without AVIF decoding (observed in Windows WebKit); capable browsers use AVIF.
A lazy scene chunk
keeps Three.js out of the initial launcher bundle; `tools/frontend-files.ts`
validates the Vite chunk graph, with tests for traversal/non-code/dangling paths.

New ROM-free scene and private actual-ROM audits cover viewport/controls,
selection, insertion/flight, cached-cartridge power startup and stable saves;
the previous launcher audits now explicitly enter F2 controls. The Pages workflow
also runs the room audit under the production project prefix. The first refined
preview passed TypeScript, 94 unit tests, formatting and assembly/allowlist.
Edge and Chrome passed the
ROM-free room checks; Edge passed actual-ROM insertion/handoff/audio/reload/power
startup. The retained launcher's full Dam audio/capture/focus/watch/campaign/profile/
settings/backup regression passed in Edge. Private captures stay in build/.
The refined scene also passes actual-ROM insertion/flight/audio/reload/power
startup in Chrome and isolated Linux Firefox, including verified room GPU-context
release. The initial renderer had 307 draws/177,510 triangles; batching/reduced
subdivision brought the tested scene to 86/52,710. An isolated Edge sample reached
28 fps at the then-intentional 30 fps idle cap (raised to 60 fps on
2026-11-04), with about 1.2 ms average JS render
submission after warm-up; this is software-host evidence, not a hardware promise.
The first refined launcher was about 98 kB JS (35 kB gzip) plus a lazy 603 kB scene
(154 kB gzip), versus the original single 654 kB bundle. Vite's scene-chunk size
advisory remains visible. Native game/render source and ROM storage identity
are unchanged. WEB-007 through WEB-010 record the completed preview acceptance
and optional future hardware/Safari/model work.

The licensed-model/framing follow-up passes 104 unit tests, TypeScript, exact
artifact checks and repeatable model regeneration. Room/drag/framing/failure
audits pass in Edge, Chrome, Windows WebKit and Linux Firefox; the actual-ROM
handoff/reload/power audit passes Edge and Linux Firefox with native proportional
sizing in wide/portrait windows, controls and fullscreen. Edge additionally
verifies normal Dam movement/audio/P watch/focus/capture and the full viewport.
The retained launcher's backup/quota/tab-lock audit passes. An idle Edge sample
records 38 draws/30,500 triangles and about 28 fps at full scale. The current
launcher is about 100 kB JS (36 kB gzip), the lazy scene 668 kB (172 kB gzip), plus
1,408,244 bytes of model GLBs. These are local software-host measurements; the
scene chunk still has Vite's size advisory. `room-framing-check.mjs` renders the
actual production scene at the fitted endpoint in landscape and portrait;
`presentation-check.mjs` checks actual canvas bounds/ratio/background. Captures
and reports stay private in `build/web-room/framing-*`. No native render/gallery
input or storage identity changed.

PR #1 merged as `b38a21c`; the first main Pages run caught the remembered-ROM
modal/F2 race and withheld deployment. Repair `08a07d8` passed all main workflows:
Pages `40160374496`, Windows builds/provenance `40160374470` and Bright Builds
`40160374431`. The live runtime `faad72845829175b` identifies that clean source;
public Wasm size/hash/MIME and frontend/artwork files were verified. The actual
published room passes insertion/flight, normal Dam movement/audio/P watch/focus/
capture, durable reload, GPU teardown and physical returning power-switch startup.
A separate active session kept advancing across deployment, then preserved every
campaign/profile/settings backup byte after reload, restore and ROM removal.
Private evidence remains in `build/web-room/published-room`, `live-update-final`
and `public-artifact-report.json`. The plan, compatibility notes and stable
milestone blocks persist these final results for later sessions.
