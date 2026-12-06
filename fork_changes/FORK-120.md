# FORK-120 — Browser frame pacing: the game keeps to the frames the page shows, and a slow-picture notice on touch

**Status:** implemented on 2026-12-05 after the owner reported slow play in
Chrome on an iPad, and checked as listed under Validation. The cause was
measured on that iPad, and the owner played the final build there from a
LAN preview the same day, said it was good and asked for it to be committed:
in landscape the page showed 36 to 40 frames a second and the game submitted
the same, where it had shown 11 to 20 against about 50 submitted.

**The report.** In Chrome on the owner's iPad (iPadOS 27.2.1, Chrome 158,
which is a WKWebView) the corner frame counter read about 50 while play felt
like 5 to 10 frames a second. Upright was fine and landscape was slow, and a
reload did not cure it. Safari's desktop web app on a computer was fine.

**What was measured.** A diagnostics script on a LAN preview of the site
(not in the repository) counted the game's frames from its WebGL calls and
the page's rendering updates from `requestAnimationFrame`, once a second:

| Case on the iPad | Framebuffer | Game frames a second | Page updates a second |
| --- | --- | --- | --- |
| Owner's settings, landscape | 2360x1364 | 47 to 51 | 11 to 20, gaps of 80 to 140 ms |
| Owner's settings, upright | 1640x1230 | 55 | 60 |
| Fresh settings, landscape | 2360x1364 | 60 | 60 |
| Owner's settings, landscape, device pixel ratio forced to 1.5 | 1770x1023 | 60 | 60 |

The owner's settings had Tone Mapping and Baked Lighting on, with the
Vibrant Look's Glow, Clarity, Sharpen and Auto Exposure; touch play starts
with both off (FORK-082), which is why a fresh profile did not show it. The
stage and framebuffer did not change between turns (no resize loop: the
resize, style and allocation counters were zero while it was slow), so the
orientation listeners of FORK-025 were not the cause. What they did change
on 2026-11-29 is that landscape after a turn gets the whole 1180x682 window
at the full device pixel ratio, where it had kept a narrower stage; that is
when this picture became more than this GPU draws 60 times a second with
Tone Mapping on, and why it read as a regression.

**Cause.** The pump (`portPumpEvents`, `port/src/pcsched.c`) paces the
browser game with a timer (`emscripten_sleep`). A browser draws WebGL in
another process and returns from every call at once, so a GPU that cannot
keep up never slowed that timer. The game went on submitting about 50
frames a second; the browser showed the 11 to 20 it could finish, and the
frames nobody saw were still drawn, taking the GPU's time from the ones
shown. The frame counter (`g_PortStatFps`, frames submitted) was right
about the game and wrong about the screen.

**Now.** `port/web/frame_pace.c` replaces the pump's timed sleep in a
browser build that draws (`GE_VIDEO` under `__EMSCRIPTEN__`; the headless
browser build keeps `emscripten_sleep`). After the same timed sleep, a pump
that follows a submitted frame (`g_PortGfxTasksSubmitted` moved since the
last pump) also needs one rendering update of the page since the last pump
that needed one, and waits for the next when there has been none. The
signal is `requestAnimationFrame`, which a browser holds back while its GPU
is behind. So the game submits no more frames than the page shows, the
frame counter reads what is shown, and no frame is drawn to be thrown away.

- The update may come before the frame is finished, so a game slower than
  the display never waits and is not held to every second refresh; only a
  game ahead of the page waits.
- A hidden page gets no rendering updates and is not waited for, and no wait
  lasts longer than 100 ms (`PACE_SHOWN_TIMEOUT_MS`), so a browser that
  stops its updates slows the game to 10 frames a second at worst and never
  stops it.
- `GE_WEB_FRAME_GATE=0` in the game's environment turns the wait off (the
  timer alone, as before). It is for the audits; no setting or page control
  sets it.
- Native builds are unchanged: the one edit in `pcsched.c` is inside the
  pump's `__EMSCRIPTEN__` branch. The benchmarks and the frame-limited
  audits run with `GE_NOSLEEP` or lockstep and never reach it.
- Exports for the page and the audits: `portWebPaceMetric` (0 rendering
  updates seen, 1 pumps that waited, 2 waits that ended at the timeout, 3
  milliseconds waited) and `portWebToneMapping`.

**The notice.** Pacing makes slow play honest, not fast. In touch play the
page now says why, once a page load: "The picture is updating slowly on
this device. Turning Tone Mapping off may help: Gameplay > Iron Sights >
Graphics." (`web/src/slow-picture-notice.ts`, fed once a second from the
animation-frame monitor in `web/src/capture.ts`). It shows when, for five
seconds in a row of live play on a visible, focused page, the game
submitted fewer than 40 frames a second and its pump spent at least a
quarter of the time waiting for the page, with Tone Mapping on. A game that
is slow by its own work waits for nothing and gets no notice, nor does a
stall of two seconds or more, a pause, a menu or a cutscene. It stays 15
seconds, goes at a pause, takes no input (`role="status"`,
`pointer-events: none`), and shares the top right corner with the hitch
notice (FORK-038) in one column (`.play-notices`, `web/src/player.css`), so
the two never cover each other. Mouse play gets none: desktop browsers start
with Tone Mapping on and were measured with it (FORK-082).

**Decided with the owner.** A first fix the same day also limited the touch
framebuffer to 1920x1080 pixels. The owner rejected a fixed limit, since a
newer iPad should play at its full resolution, and from the alternatives
(an automatic resolution scale, a browser-only setting, the notice) chose
the notice alone. The limit was removed before any commit; touch play still
renders at the stage's full device pixel ratio (FORK-025).

**Known limits.**
- The notice reads the frame rate, not the GPU. A browser that halves its
  rendering updates for another reason (iOS Low Power Mode shows 30) gives
  the same reading, and the notice then names Tone Mapping without cause.
  It appears only with Tone Mapping on, once, and says "may".
- With Tone Mapping off and a picture still too heavy (Baked Lighting,
  future passes) the game is paced and honest, and nothing is said.
- Whether Tone Mapping or Baked Lighting is the larger share of the iPad's
  cost was not separated on the device.
- Seen in passing and not fixed: a page loaded in landscape and then turned
  upright once reported a stage 1180 wide in a window 820 wide on the iPad
  (the root stayed 1180x682 while `visualViewport` was 820x1042). It was
  not reproduced on purpose and belongs to FORK-025's stage rule.

**Input idioms.** The notice is passive on every input; nothing waits on
it. **Late loads.** None added: no asset, texture, shader, pass, file read
or GL object.

**Sources:** [pacing](../port/web/frame_pace.c), the pump hook in
[pcsched.c](../port/src/pcsched.c), [build list](../cmake/emscripten.cmake),
[notice rule](../web/src/slow-picture-notice.ts) and its
[tests](../web/src/slow-picture-notice.test.ts), [capture hook](../web/src/capture.ts),
[player notice](../web/src/player.tsx), [styling](../web/src/player.css),
[runtime types](../web/src/runtime-types.ts), the audit step
[frame-pace-audit.mjs](../web/tools/frame-pace-audit.mjs) run by
[touch-game-audit.mjs](../web/tools/touch-game-audit.mjs), and the probe's
environment option in [native-game-audit.mjs](../web/tools/native-game-audit.mjs).

**Validation:**
- *The pacing, with the real ROM.* `touch-game-audit.mjs` gained a step
  that routes the page's animation-frame callbacks through one loop held to
  15 a second, as a browser holds them while its GPU is behind, during live
  play on Dam (Edge, touch emulation, the assembled site of runtime
  `39352b1c25e109cb`). Frames a second, tablet 1024x768 at pixel ratio 2
  and phone 844x390:

  | Run | Free play | Page held to 15 | After release |
  | --- | --- | --- | --- |
  | Tablet, wait on | 60.1 | 15.0 (15 waits a second, 680 ms waited, no timeout) | 59.6 |
  | Phone, wait on | 52.1 | 15.0 (15 waits a second, 588 ms waited, no timeout) | 58.0 |
  | Tablet, `MIDAS_FRAME_GATE=0` (the wait off) | 59.9 | 59.8 while the page showed 15 | not measured |

  The last row is the behaviour before this change on the same runtime.
  Free play made no waits in any run (that browser gave about 280 rendering
  updates a second), so on a machine that keeps up the wait costs nothing
  measurable: 60.1 against 59.9.
- *The notice, same step.* With Tone Mapping off (touch's start) seven
  seconds of held play showed no notice; after F3 turned it on, the notice
  appeared within 12 seconds, alone in its column, and its screenshot was
  read. The rest of the audit (menus, HUD, actions, watch, audio, rotation
  and tablet bounds) passed at both sizes, with the wait on and off.
- *Unit tests.* `bun test` in `web/`: 296 pass, among them 8 for the notice
  rule (five slow seconds, a full frame rate, a game slow by its own work,
  Tone Mapping off and then on, a good second and a pause, a stall, one
  read a second, a runtime without the counters) and 2 for the capture hook
  (touch shows it once and a pause clears it; mouse play and an older
  runtime show none). `tsc --noEmit` and Prettier on the changed files pass.
- *Other audits.* `test:stage` (stage rotation, with the room over it)
  passes against the same site.
- *On the iPad.* The cause's figures above. A trial of the wait made in the
  diagnostics script (the page's short timers held for a rendering update)
  brought the frame counter in line with the picture, by the owner's
  account, at about half the rate this implementation reaches, since the
  trial held two timers a frame. The owner also found the game smooth at
  pixel ratio 1.5.
- *The final build on the iPad.* The owner played runtime
  `39352b1c25e109cb` from the LAN preview, with the settings stored there
  from the slow session, and said it was good. The diagnostics script's
  readings of that session, a line a second: upright at 1640x1230 the page
  showed 58 to 60 and the game submitted 59 to 60 (42 to 45 for three
  seconds); after the turn to landscape at 2360x1364 the page showed 36 to
  40 and the game submitted the same 36 to 40, with the longest gap between
  updates about 30 ms, for the 25 seconds played. Before the change the
  same picture showed 11 to 20 with gaps of 80 to 140 ms. Not recorded:
  whether the notice appeared in that session (the rate sat just under its
  40), and landscape with Tone Mapping turned off in this build.
- *Render benchmark and profile.* Not run, and it would measure nothing:
  `bench_web.py` plays unpaced (`GE_NOSLEEP`), which skips the pump branch
  this change is in, and no draw call, pass, shader or renderer state
  changed. The paced figures above are the measurement.
- *Review gallery.* Regenerated with this worktree's Windows executable,
  since `port/src/pcsched.c` is among its deferred inputs: 0 of 108 image
  cells changed, the manifest's source fingerprint updated.
- *Checks.* `whats_new.py` and `bun scripts/bright-builds-check.ts all`
  (no findings) pass.
- *Not run.* No native harness, benchmark or 64-bit gate: the one edit to a
  shared file is inside the pump's `#if defined(__EMSCRIPTEN__)` branch, so
  native builds compile the same code as before. Safari and Firefox were
  not tried.
