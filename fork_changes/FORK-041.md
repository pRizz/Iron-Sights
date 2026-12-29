# FORK-041 — Browser audio output on the render thread

**Status:** Implemented; real-ROM browser acceptance recorded below.

Browser audio no longer plays through SDL's ScriptProcessor, which runs on the
game's main thread. Its queue cannot play while that thread is busy, so any long
frame or level load made the browser replay a stale 1024-sample buffer: the
buzz heard at screen transitions and Dam's start. A larger C-side queue cannot
fix this, because that queue is only read on the blocked thread.

`port/web/audio_output.js` (linked with `--pre-js`) now plays mixer frames from
an AudioWorklet queue at 22,050 Hz, with the browser resampling to the device.
The queue depth is how long the game thread can stall without an audible fault:
80 ms target in gameplay and 200 ms in menus and cutscenes, where level loads
happen. Trimming back to the gameplay target renders fewer frames, so no sound is
cut. A stall longer than the queue fades out over 5.8 ms, then fades back in after
30 ms is queued, instead of looping or clicking. Upstream pacing in
`port/src/audio_pc.c` stays in charge; `port/web/audio_config.h` redirects its
queued-audio SDL calls to `port/web/audio_output.c`, with small `#ifndef` and
`__EMSCRIPTEN__` hooks for the web target, queue cap and floor. Native audio is
unchanged, including its 256-sample period and 41 ms target. The AudioContext
stays at `Module.SDL2.audioContext`, which touch input resumes. Before the page
may play, frames drain on the wall clock as SDL's silence timer did.

Without AudioWorklet (for example a non-secure origin), or if its module fails to
load, the output falls back to SDL's ScriptProcessor at the FORK-026 512-sample
period; that path keeps the old stall behavior. Gameplay trades about 10–15 ms
more latency for this: the median queue is 101 ms against 67 ms plus a 21 ms
ScriptProcessor buffer before.

The transition audit records the rendered output from the menus through Dam's
start and adds deliberate 60, 150 and 600 ms stalls. The QA audio observer and
hitch probe now tap whichever node feeds the speakers, since no ScriptProcessor
exists on the normal path. `linux-game-audit.sh` gains `audio` and `transitions`
modes. WAVs and reports stay in ignored local directories.

**Sources:** [render-thread output](../port/web/audio_output.js),
[device calls](../port/web/audio_output.c), [queue settings](../port/web/audio_config.h),
[pacing hooks](../port/src/audio_pc.c), [target and metrics](../port/web/audio_bridge.inl),
[link options](../cmake/emscripten.cmake), [unit tests](../web/tools/audio-output.test.mjs),
[transition audit](../web/tools/audio-transition-audit.mjs),
[fault metrics](../web/tools/audio-quality.mjs),
[QA observer](../web/tools/audio-observer.mjs).
**Validation:** On the same Windows host, installed Chrome on the previous build
replayed stale audio for 80–91 ms during Dam's 97–99 ms load task and 37–40 ms
during a 52 ms menu task. Forced stalls gave 43 ms (60 ms stall), 128 ms plus a
hard 66 ms gap (150 ms) and 587 ms (600 ms) of replay. With this change, Chrome
and Edge have zero replays and zero hard gaps across the menus and Dam's start;
the 60 and 150 ms stalls produce no fault and the 600 ms stall a faded 372–398 ms
gap. Three Chrome runs and one Edge run of the quality audit have zero silent gaps
and sample jumps, with exactly silent pause. Linux Firefox on software rendering
has zero replays and hard gaps, plus soft gaps during its slower startup (worst
stall 4.6 s). Linux WebKit's touch audit passes with a running 22,050 Hz context
and nonzero output; Linux WebKit's desktop launcher flow stopped before audio with
Play disabled, in launcher code this change does not touch. Chrome launcher, room
and touch game audits pass. Chrome and Edge `room-exit-audit` runs measure a 0.56
output peak before exit and exactly zero in the returned room, including with
reduced motion in Chrome. A forced-fallback Chrome run confirms the
SDL path still plays, with its old replay faults. Native buffer tests pass, and
two-pass gallery regeneration changes zero image cells. These runs are not
physical listening tests, and physical Safari and iOS remain experimental.

**Background recovery (2026-11-06):** On iPhone and iPad, after the browser or
Home Screen web app sat in the background, all game audio played 1–2 s behind
every action until the browser was quit. A reused iOS context can come back with
that much delay, and a reset of the queue cannot remove it, so the output now
marks its context stale when the page is hidden, or when WebKit reports an
`interrupted` context. The next keydown, mousedown, pointerup or touchend then
disconnects the node, closes the context, and builds a new 22,050 Hz context and
processor inside that gesture, which may start it at once. A processor load
still pending for the old context is dropped. Until a gesture arrives, the old
context keeps playing or draining on the wall clock as before. Each rebuild logs
the old context's state, base and output latency, and its queued frames to the
browser console, so a device trace can show where the delay was. The same path
runs on desktop browsers, where the bug has not been seen; the rebuild adds a
single short gap after the first input on return.
**Background recovery validation:** Unit tests cover a rebuild after hiding, a
plain gesture that keeps the context, a single rebuild after an interruption,
and a processor load that the rebuild supersedes. A scratch real-ROM Chrome check
of a local build hid the page in Dam for 3 s and then pressed Resume game. That
click closed the old context and started a new running one; output peaked at
0.24 and 0.18 afterward (0.19 before), with no underruns. The check simulated
hiding in-page; it could not reproduce the iOS delay itself, so the fix awaits a
physical iPhone/iPad play-test.

**Transition audit startup (2026-12-19):** The transition audit had stopped
at startup since the browser's icon stage; FORK-019 has the cause and the
shared start the audit now calls. Two headless Chrome runs on the runtime
built from commit `12176e5b` passed, each recording about a minute from the
title through Dam's start: zero replays and zero hard gaps, no fault from
the 60 and 150 ms stalls, and a faded 405 and 395 ms gap from the 600 ms
stall. With AudioWorklet hidden from the game but not declared to the
audit, it failed on "Unexpected browser audio output", with replays in its
report.

**On the `upstream-1.1.0` branch (FORK-148, UPS-004 Tasks 2 and 3):** upstream
1.1.0 took the mixing of sound off the game's thread: a thread of its own,
`ge-audio` (`portAudioThread` in `port/src/audio_pc.c`), mixes frames by the
wall clock into an SDL3 audio stream. A page's runtime has no threads, so
the browser build keeps a pump of its own on the game's thread, as it had
before the merge. `port/web/audio_bridge.inl`, which had held the metrics
and the queue target around upstream 1.0's pump, is that pump now: the
fields due since the last call, the adaptive target, the trim, the stall
watch that reopens the output, and the pause. Each frame is mixed by
upstream's `portAudioRenderFrame` and queued to the worklet. Its hooks in
`audio_pc.c` are all under `__EMSCRIPTEN__`: the pump is called from
`portAudioFieldTick` (once a field, from `pcsched.c`) and from
`portAudioWaitFrames`, `portAudioThreadStart` starts no thread,
`portAudioStateReset` resets the pump, and the file includes the `.inl`
after `portAudioRenderFrame`. `port/web/audio_output.c` and `.h` have calls
of their own (`portWebAudioOpen`, `Close`, `Pause`, `Queue`, `Queued`,
`Clear`, `Underruns`, `OnRenderThread`) where they had renamed SDL2's queue
calls, and the output without a worklet is an SDL3 audio stream.
`port/web/audio_config.h` keeps only the queue's targets, and
`port/web/audio_output.js` is unchanged. The page still finds the game's
sound context at `Module.SDL2.audioContext`; on SDL3's own output, which
keeps its context at `Module.SDL3`, `audio_output.c` gives the page that
name. Checked in headless Chrome on this laptop (2026-12-29), on the
stage's final runtime. `web/tools/audio-quality-audit.mjs`: the output ran
on the render thread, twelve seconds of Dam had a peak of 0.225 with no
gap and no jump, the queue stood at its 7,056-byte target with one
underrun, the watch played, a pause was silent and the sound came back.
`web/tools/audio-transition-audit.mjs` passes: of its three forced stalls
(60, 150 and 600 ms) only the longest left a fault, one soft silence of
396 ms. Not checked: the sound by ear, a tablet or a phone, and SDL3's own
output, which no run reached.
