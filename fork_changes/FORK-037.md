# FORK-037 — Private browser hitch diagnostics

**Status:** Scripted and manual local diagnostics with synchronized cross-app
reproduction and a lower Chrome-load mitigation lead; root cause not yet
isolated and no backend workaround validated.
This adds no shipped runtime behavior, settings or asset changes.

The browser tooling now offers a repeatable menu/Dam timing audit with movement,
ADS and firing. It records bounded frame gaps, browser long tasks, selected
WebGL call times, game/audio counters, native logs, save synchronization and
aggregate audio output into ignored local JSON. Durations, Chrome/Edge selection,
an optional mission invulnerability control and disabled-probe comparison are
runner-only options. It does not write ROM bytes, raw sound or screenshots and
is not packaged into the public site. The investigation record explains why
these diagnostics are needed and distinguishes measured intervals at SDL swap
from an unproven GPU/driver cause. This extends the existing browser audit
surface in FORK-024 and audio continuity work in FORK-026 without changing them.
An optional browser-level CDP controller now keeps rolling main/compositor/GPU
traces after each stable phase, saves gzip streams and per-incident reports,
and retries data-losing phases with a larger buffer. Timing marks align frame,
native, audio, focus and save events. The reports record build/browser/renderer,
canvas, focus, trace loss, CPU samples and nearby thread activity, and reject
software rendering as hardware evidence. This remains private tooling only.
An audit-only `MIDAS_HITCH_SWAP_YIELD=0` option disables SDL's post-swap
Asyncify yield to compare pacing on the same build (since FORK-130's fourth
round, 2026-12-19, the pause after the swap is the renderer's own and SDL's
is off; the option's `SDL_EMSCRIPTEN_ASYNCIFY=0` takes the renderer's away
as it took SDL's). Reports include that option
and the browser time origin for correlation with host counters. Headed gameplay
capture retries a trusted pointer-lock gesture and logs failures; the focus
probe also records pointer-lock errors. No shipped game setting changes.
The private runner can select Chrome's `gl` or `d3d11` ANGLE backend in its
temporary browser and records the requested backend alongside the actual WebGL
renderer. It can vary scripted pointer-move event counts from zero to 128 per
gameplay pass, with timing marks around each move. These are diagnostic options,
not site or saved game settings.
An optional headed manual phase allows physical mouse play after scripted Dam
entry. A bounded 100 ms count ring records the frequency of locked pointer
events without coordinates or raw inputs, alongside the existing frame timing.
This observer is armed only for the private manual audit and does not change
ordinary game sessions.

**Sources:** [runner](../web/tools/hitch-audit.mjs),
[audit browser launcher](../web/tools/browser-choice.mjs),
[browser probe](../web/tools/hitch-observer.mjs),
[CDP controller](../web/tools/hitch-cdp-trace.mjs),
[ROM-free CDP smoke](../web/tools/hitch-cdp-trace.test.mjs),
[audio probe](../web/tools/hitch-audio-worklet.js),
[script entrypoint](../web/package.json), [run instructions](../web/README.md),
[investigation](../scripts/port/web_hitch_investigation.md),
[WEB-006](../scripts/port/web_target_progress.md).
**Validation:** Optimized isolated web build, assembled site and exact public
artifact verification passed. Private actual-ROM Chrome, Edge and minimal-probe
Chrome audits reached normal menus and Dam. Multi-second frame gaps and audio
queue underruns recurred; memory did not grow and no save sync overlapped a
captured gameplay hitch. A later short audit passed on the combined main source
after its Files/context-menu change. The private traces remain in ignored
`build/web-hitches/`.
The ROM-free CDP stream/compression/mark test passes. Headless and headed Chrome
156 lossless menu and Dam traces on the same local runtime reproduce 1–6 s gaps;
first Dam traces with data loss are superseded by larger-buffer retries. The
headed Dam retry overlaps a long browser-main task and native swap interval,
without an identified long GPU task. The root cause remains unresolved.
A final short actual-ROM menu/Dam smoke passes the completed no-incident path
without trace loss; its 10-second windows do not change the longer findings.
Matched 10-second-menu/roughly-120-second-Dam headed Chrome comparisons on one
optimized NVIDIA/ANGLE build reproduced multi-second gaps with SDL's swap yield
enabled and disabled. The toggle is diagnostic, not a verified mitigation.
Concurrent private Windows counters found example gaps without sustained CPU,
disk, paging, DPC or interrupt saturation. The first Windows Performance
Recorder attempt failed under this session's profiling policy; the user later
captured a synchronized elevated ETW trace. A lossless headed Chrome/Dam trace
recorded a 2.0355-second gap while the user observed a Codex Desktop spinner
freeze. Streaming ETW analysis found reduced Chrome, Codex and DWM CPU activity
and a sharp drop in DWM-Core events during the gap, while other system work
continued. The shared graphics presentation cause remains to be isolated;
this evidence does not establish a driver fault. The ETW trace and analysis
stay private under ignored `build/web-hitches/`. Web tests, ROM-free CDP smoke,
typecheck, exact site verification and repository standards checks passed for
the earlier audit implementation; this documentation update has its own checks.
Installed headed Chrome/RTX 3070 runs on one optimized build confirmed the
requested hardware ANGLE backends. Two roughly one-minute OpenGL Dam runs had
worst gaps of 0.93 and 0.25 seconds; interleaved D3D11 runs had 7.19 and
5.04 seconds. The first D3D11 run lost pointer lock late, while the repeated
run remained focused. A longer OpenGL run had a 1.28-second gap and audio
queue-dry reports, so it did not eliminate the symptom. Scripted samples
initially suggested a backend mitigation; a matched longer D3D11 run had
five gaps of at least 500 ms, worst 2.45 seconds, without focus loss or
sustained host CPU/paging pressure. A D3D11 run without scripted pointer
motion still had four gaps of at least 500 ms, so those hitches do not require
pointer movement; a 32-step sample did not show a dose response. Streaming ETW
provider counts identified DWM drawing and
present submission falling sharply while vertical sync events continued. A
read-only mouse path review found fixed per-tick scalars and a bounded browser
diagnostics ring, not a growing game-side mouse queue.
A ROM-free synthetic-event check confirmed that the manual probe emits counts
and timing only. A five-second actual-ROM headed manual-mode smoke reached Dam,
recorded its phase/build/backend metadata and completed without input or focus
errors. The user then played two manual 120-second sessions and reported
Codex Desktop freezes in both. D3D11 recorded 8,995 locked pointer events,
four Dam gaps of at least 500 ms and a worst gap of 7.05 seconds. OpenGL
recorded 8,025 events, four such gaps and a worst gap of 5.93 seconds.
Both backends had severe freezes without sustained CPU/disk/paging saturation;
OpenGL is not a reliable workaround in manual play. Mouse-event rates before
the largest stops ranged from below to above the run median, without a clear
threshold. The manual traces remain local and ignored.
WPA 11.8 was installed locally with user approval for trace inspection. Its
exporter exhausted practical free memory on the roughly 1 GB synchronized
ETL, so that export was stopped; the unchanged trace remains available for
streaming analysis. A shorter 441 MiB WPR capture overlapped a 543 ms OpenGL
game gap, with a 524 ms Chrome renderer wait and browser long task while DWM
and Dxg present events continued. The user noticed a Codex freeze but could
not map it to that gap. Host paging was elevated, unlike the earlier
multi-second shared freeze. WPAExporter also strained memory on the smaller
ETL, while low-memory ETW CPU/scheduler readers completed. A short WPR capture
of a multi-second shared freeze remains useful if the symptom recurs.
After the user closed regular Chrome windows, a five-minute no-game Codex
interval had no reported freeze. Matched two-minute manual Dam runs on both
D3D11 and OpenGL then recorded about 8,000 locked mouse events each, no Dam
gap of at least 100 ms and no perceived game/Codex freeze. Earlier runs with
48 Chrome processes had four gaps of at least 500 ms per backend; the new
runs had 23–25 Chrome processes and about 1 GB more median available RAM.
Closing extra Chrome windows is a reversible mitigation lead, not a validated
root-cause fix; longer play and, if needed, a synchronized recurrence are
still required. The new private evidence remains ignored by Git.
Startup repair (2026-12-19): the runner had stopped at startup since the
browser's icon stage; FORK-019 has the cause and the shared start the
runner now calls, and the runner's file was formatted whole with Prettier.
Two default headless Chrome runs on the runtime built from commit
`12176e5b` completed: 60 s of menu with no gap of 100 ms (worst 53 and
47 ms) and 122 s of scripted play with none either. The mission ended
early in both, as the README says it can: in the first the game released
the mouse 28 s into the scripted play and loaded Bond's body model, as
when he dies, so only 35 s and 28 s of the two play phases were in Dam
(`damSamples` 142 and 113, four a second). A run with
`MIDAS_HITCH_INVULN=1` and a 60 s play phase stayed in Dam throughout (251
samples in 63 s). A temporary copy with a 300 ms main-thread stall in its
second pass reported one gap of 300 ms in Dam; the same short run without
it reported none.
