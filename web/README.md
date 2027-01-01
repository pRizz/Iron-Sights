# Browser launcher and tooling

This subpackage supplies a SolidJS launcher, ROM validation, the versioned save-backup
codec, storage adapters, tests and private runtime/menu audits. The launcher is
[live on Pages](https://prizz.github.io/Iron-Sights/), with deployment/update
preservation verified. See [browser compatibility and measured limits](../scripts/port/web_compatibility.md);
Safari remains experimental by the user's decision.

The Iron Sights rename changes the project path, not the Pages origin. Keep the
deployed storage identifiers stable (`project-midas-ads:rom`, remember preference,
`/midas-ads-user`, user-files lock and `project-midas-saves` backup format) so ROMs,
campaign saves and settings remain available. These internal keys are not network
paths. With a private ROM, run `node tools/rename-storage-audit.mjs ../baserom.u.z64`
against the assembled site at `http://127.0.0.1:4179/Iron-Sights/` to verify old/new
paths, exact exported save bytes and remembered-ROM autostart.
The immersive room revision is tracked separately in the
[accepted room plan](../scripts/port/web_room_plan.md) and WEB-007 through WEB-010.
Its entrypoint fills the viewport; F2 opens the retained launcher, saves and
About controls, Alt+Enter toggles fullscreen, and Enter or P acts as Start
(including opening and closing the watch). Existing saved bindings are respected.
The idle opening room also exposes **Import Save** and **Export Save**. These use
the portable JSON backup for campaign saves, profiles and settings, excluding
the ROM. Import asks before replacing local data. After the game has started,
Import opens the existing restart/restore options to protect the live save cache.
Run `MIDAS_BROWSER=msedge node tools/room-save-audit.mjs http://127.0.0.1:4177/Iron-Sights/`
(or `MIDAS_BROWSER=webkit`) for direct export/import, cancel/invalid-file protection,
campaign/profile/settings byte preservation, reload and responsive shortcut checks.
A validated remembered ROM starts immediately on normal page loads. The native
Exit Game confirmation returns through a reverse TV transition to the room;
its power switch resumes the paused game. To restore a backup after startup,
open F2 and choose **Restart to manage saves**. This reloads with controls open
and holds automatic startup until Play or closing controls. Save restoration
still occurs before the native game starts, so its cached EEPROM stays coherent.
Download and startup stages appear centrally; graphics preparation completes
before the logos animate. Another tab's save lock opens a centered retry dialog.
Cutscene/watch transitions keep keyboard play live; a small capture control
appears if the browser needs a mouse gesture. Real focus loss still pauses.
See [room implementation and prop provenance](src/room/README.md) for local
checks, original prop models and candidate-source decisions.
See the [runtime runbook](../scripts/port/web_runtime.md) and
[milestone tracker](../scripts/port/web_target_progress.md).

Touch controls (WEB-011) auto-enable on coarse touchscreens and touch devices
without Pointer Lock. The launcher checkbox saves an explicit override. The touch
overlay omits browser Pause and Options; Start/Watch opens the native pause menu.
Focus-loss pause/resume does not need mouse capture. Use the
analog left thumbstick and drag any free screen area to look. **Touch layout** defaults to
**N64 controller**: blue circular A, green circular B, red circular Start and a
gray rectangular Z on the right send native controller buttons. Start, B and A
share one vertical column on phones and tablets, with A at the bottom. Hold/drag
right Z to shoot and turn, or hold the second Z above the left stick while the
right finger looks. Left Z does not turn the camera. Either trigger can remain
held when the other is released. Tap the gray rounded rectangular R to toggle ADS, and use the
gadget icon to cycle gadgets; it appears only when a usable gadget is available.
Keys and documents do not enable it. A cycles weapons. R spans both columns above Start
and Z and keeps a highlighted border while aiming. Buttons, labels, gaps and
the stick grow on tablet-sized screens, up to 150% of the phone button sizes.
Start opens the watch; A/B also navigate its native menus. **Modern actions** retains
Fire/Use/Reload/Crouch/Watch and the More tray for weapon/gadget selection, zoom,
sprint and detonation. The layout choice is saved separately from game files;
switching releases held controls and Aim. Safe-area
insets and proportional canvas fitting apply in portrait and landscape. Pausing,
focus loss, cancelled touches, rotation, mode changes and room return clear input.
All controller buttons and the stick stay hidden during startup, mission selection,
briefings and cutscenes. Drag the cursor and tap to select; taps can skip permitted
intros. A tapped Options slider opens its edit with − / +, Done and Cancel
buttons; a sideways drag also steps it. The engine's live-input permission triggers a 240 ms control fade when
gameplay starts, including after later cutscenes. Reduced motion skips the fade.
The in-mission watch keeps its navigation buttons; each arrow contact moves one
item even when held. Context changes release held
actions and cancel old menu gestures. Larger shared insets
leave at least 28/36/40 CSS pixels on the left/right/bottom, with extra protection
for device safe areas. Narrow phones keep the stick and menu arrows separate
from the right-side buttons. Touch-enabled startup defaults Mouse Auto Aim to
On when unset, preserving saved choices. Mobile render resolution uses the full
device pixel ratio. A one-time migration
upgrades the previous 960×540 default; explicit quality settings remain. The
page then sizes the framebuffer to fill the game stage, so the picture covers
the screen and follows rotation and browser-chrome changes. Portrait shows the
full width at 4:3, the narrowest shape the game draws without stretching. Only real buttons and the stick claim touch areas; transparent
control groups and helper/status text pass gestures through. Look and cursor
movement follow their pointer IDs even if capture fails or a drag crosses a
button. During gameplay, swiping from A/B/R/Start, Gadget or other discrete action
buttons looks without activating them; a short tap activates on release. A drag
stays a look gesture even if it returns to its origin. Fire and continuous
Sprint/Zoom controls retain immediate holds; watch-menu arrows retain navigation.
Pre-mission menu/Files instructions sit near the safe top, remain for five
seconds, then fade out over 350 ms. Missions and the in-mission watch have no
helper instructions, including look and movement labels.
App status hints also fade; reduced motion uses a shorter 80 ms opacity fade.
Physical iPad performance and Safari acceptance remain device checks.

`bun run test:touch` builds a ROM-free Solid fixture and verifies actual
multi-pointer capture/cancellation and layout at the native boundary. The Pages
workflow also runs the synthetic Wasm bridge regression. For private real-ROM
mobile-viewport acceptance, use `MIDAS_BROWSER=chrome bun run audit:touch ../baserom.u.z64 ../build/web-touch/game http://127.0.0.1:4177/Iron-Sights/`.
`bun run test:stage http://127.0.0.1:4177/Iron-Sights/` is the ROM-free rotation
check: on the assembled site the game stage must cover the visible window after
a phone or tablet turns either way, the browser's bar hides or the page goes
fullscreen, including turns for which the page hears no event and the state
Chrome on an iPad is left in, where the browser keeps the page laid out at the
old size (`tools/stale-viewport.mjs` models both). In touch play the stage, the
room, the startup screen and dialogs take the visible viewport's box and the
page widens itself to the window when the layout is narrower. The real-ROM audit above repeats those turns with the game
running and requires the framebuffer and the controls to follow.
`MIDAS_SLIDER_Y=180 node tools/touch-slider-audit.mjs ../baserom.u.z64` opens
Iron Sights > Graphics and edits Clarity with held finger taps, −/+, Done, Cancel
and clamped drags, reading the saved value from `midas.ini`. Without
`MIDAS_SLIDER_Y` it only saves `sheet.png` for locating the row.
`MIDAS_LIST_Y=235 MIDAS_BIND_Y=80 MIDAS_DEVICE_Y=59 MIDAS_WEAPON_Y=137 MIDAS_SAVEAS_Y=160 node tools/touch-options-audit.mjs ../baserom.u.z64`
scrolls and closes the Max FPS list, cancels and unbinds a rebind row, cancels
Input Device's wait, hold-drags a 007 bar, scrolls and closes a multiplayer
weapon list, skips a Player Options seat that waits and steps its panel with the on-screen
D-pad, types and saves a weapon set name through the phone-keyboard field
(`MIDAS_SAVEAS_Y=160`), and answers the Erase prompt by tap. It reads native state
through the matching `../build/web/video/ProjectMidas.map`; unset rows only save
their sheet screenshots, and `MIDAS_ONLY=name,erase` runs those steps alone.
`node tools/touch-coopwatch-audit.mjs ../baserom.u.z64` starts Dam in Co-Op with
two stand-in controllers and has player 1 open Co-Op's pause watch by touch,
change its page, equip a weapon and leave it with Start and with B. Its pictures
show whether there were two views: read them.
`node tools/touch-mpsetup-audit.mjs ../baserom.u.z64` opens the multiplayer
setup's pages by touch: Random Arenas, with what it saved read back, the Music
and Cheats pages, and the character picker's head row by the on-screen D-pad.
Set `MIDAS_TOUCH_WATCH_MAP=../build/web/video/ProjectMidas.map` for Chromium-only
read-only verification that all four watch arrows move one item and never repeat
while held. The map must match the locally assembled runtime under test.
The audit defaults to DPR 2; set `MIDAS_DPR=3` for a 3× screen or `MIDAS_TABLET=1`
for the 1024×768 iPad viewport. It checks requested versus actual canvas/WebGL
dimensions, cursor-only menus into Dam, hidden intro controls, the engine-ready
fade, watch navigation, restored controls and retained resolution
after rotation, and records a local rendered-frame-rate sample.
Desktop WebKit emulation needs a simulated touch-capability property and cannot
establish physical iOS support. Its mobile viewport driver also needs an explicit
resize event after changing emulated orientation and uses single-pointer drags;
Chromium verifies simultaneous contacts. Keep ROMs, screenshots and backups local.

For audio changes, run `MIDAS_BROWSER=chrome bun run audit:audio ../baserom.u.z64 ../build/web-audio/current http://127.0.0.1:4177/Iron-Sights/`
(or `MIDAS_BROWSER=msedge`). The private real-ROM audit reaches Dam, records a
12-second mono WAV and continuity/queue metrics on the audio render thread,
then checks Watch, pause silence and resumed sound. It requires AudioWorklet
and measures a quiet reference scene; its sample-jump threshold is not a general
gunshot/music classifier. Nonzero output samples alone do not prove that the
browser met playback deadlines. Normal browser output is an AudioWorklet queue
(`port/web/audio_output.js`); the audit fails if it did not reach that path. The
512-sample SDL period configured separately from native audio applies only to
the fallback without AudioWorklet.

For audio across screen transitions, run
`MIDAS_BROWSER=chrome bun run audit:audio-transitions ../baserom.u.z64 ../build/web-audio-transition/current http://127.0.0.1:4177/Iron-Sights/`.
It records the rendered output from the menus through Dam's start with deliberate
60, 150 and 600 ms main-thread stalls, then reports silent gaps, stale-buffer
replays and hard edges against frame stalls and long tasks. It fails on any replay
or hard gap, or a fault from the 60 ms stall. `MIDAS_AUDIO_FORCE_SDL=1` exercises
the SDL fallback and skips those checks. The WAV and report stay local.

For stray geometry, run
`MIDAS_BROWSER=chrome bun run audit:render-flash ../baserom.u.z64 ../build/web-render-flash/current http://127.0.0.1:4177/Iron-Sights/`.
It fires repeatedly at a fixed Dam position for 150 seconds, compares each frame with
its neighbours and fails on a one-frame flash of at least 100 grid cells. For a
glitch that scripted play misses, set `MIDAS_FLASH_MANUAL=1` and `MIDAS_HEADED=1`:
play in the window it opens and press F8 right after the glitch to save the last 180
frames, with Bond's position and heading. Expect a brief hitch on each F8.
`MIDAS_FLASH_TRACE_DRAWS=1` adds vertex data for draws reaching the camera plane.

To measure performance, `bun run audit:bench` plays the benchmark suite's
scenarios in the browser build and saves each run's frame log; the planning and
the numbers come from `scripts/port/bench/bench_web.py`. See
[the benchmark guide](../scripts/port/benchmarks.md#the-browser-build).

For recurring browser freezes, run the private long-session audit against a
completed, locally assembled site and a local ROM:

```sh
MIDAS_BROWSER=chrome bun run audit:hitches ../baserom.u.z64 ../build/web-hitches/current http://127.0.0.1:4177/Iron-Sights/
```

Serve the assembled site with `node tools/serve-site.mjs 4177 /Iron-Sights/`.
The default capture spends 60 seconds in the menu, then runs scripted movement,
ADS and firing for at least 120 seconds after entering Dam. If Bond dies, later
samples belong to the menu. Set `MIDAS_HITCH_MENU_SECONDS` and
`MIDAS_HITCH_GAME_SECONDS` to change either duration (1–600 seconds). Use
`MIDAS_BROWSER=msedge` to compare installed Edge. The ignored output directory
contains `trace.json` and a per-phase `summary.json`: timestamped frame gaps, long tasks,
selected WebGL calls, save synchronization, game/audio counters, native logs and
quarter-second audio render summaries. It does not store ROM bytes, screenshots
or raw sound. Set `MIDAS_HITCH_INVULN=1` for a long combat sample that retains
enemies but prevents Bond from dying; label that run separately from ordinary
gameplay. The audio probe passes samples through an AudioWorklet; its timing
and possible effect on performance should be checked against an uninstrumented
run before treating small differences as regressions. Set `MIDAS_HITCH_AUDIO=0`
and `MIDAS_HITCH_WEBGL=0` to disable both probes for that comparison; frame,
native-log and game-counter sampling remain. Keep private logs local.
Set `MIDAS_HITCH_SWAP_YIELD=0` to disable SDL's Asyncify yield after WebGL
swap for a diagnostic comparison. This affects only the audit page and is not
a game setting. Record the option with each run; the report includes it and a
browser `performance.timeOrigin` for aligning frame timestamps with host logs.
The headed runner retries the trusted gameplay capture gesture if pointer lock
does not arrive on the first attempt.
For a graphics-backend comparison in the audit's temporary Chrome process,
set `MIDAS_HITCH_ANGLE_BACKEND=gl` or `d3d11`. Confirm the actual hardware
renderer in each summary; this does not change the user's normal browser.
`MIDAS_HITCH_MOUSE_STEPS` controls pointer-move events per gameplay pass
(0–128, default 4). Zero keeps movement, ADS and firing but skips pointer
motion. The runner marks the start and end of each scripted pointer move.
For a user-driven mouse comparison, set `MIDAS_HITCH_MANUAL=1` with
`MIDAS_HEADED=1` and a bounded `MIDAS_HITCH_GAME_SECONDS`; CDP tracing must
be off. The runner enters playable Dam, announces readiness in the terminal,
then records while the user plays in its temporary window. It stores only
100 ms bins of pointer-move counts while locked, alongside the usual frame
and native timing logs. It does not store mouse coordinates or raw input.

For browser main/compositor/GPU traces, use `MIDAS_HITCH_CDP=1` with
`MIDAS_BROWSER=chrome`. Run once headless and once with `MIDAS_HEADED=1`, using
separate output directories and the same assembled site. Each phase starts
tracing after the menu or playable Dam is ready, keeps a rolling Chrome buffer,
and stops two seconds after the first frame gap of at least 500 ms. The search
cap is 60 seconds (`MIDAS_HITCH_TRACE_SECONDS` can shorten it). If the buffer
loses data, that phase retries for up to 30 seconds with a larger buffer.
`menu.cdp.json.gz` and `gameplay.cdp.json.gz` (or `-retry`) are Chrome trace
streams; adjacent `.report.json` files contain build/browser/GPU/canvas/focus
metadata, trace track checks, frame-gap counts and nearby browser activity.
`accepted` rejects data loss, missing timing marks/tracks, focus loss, wrong
mission stage and software rendering as hardware evidence. Traces contain
browser timing and CPU profiler data, but no screenshots, resource contents,
ROM bytes or raw audio. They remain ignored under `build/web-hitches/` and are
never included in the site. Run `bun run test:hitch-cdp` for the ROM-free CDP
stream/compression/timing smoke test.

Mouse capture requests unaccelerated browser movement, with an automatic
compatibility retry if raw input is unsupported. No motion clamp or smoothing
is applied. For an intermittent mouse snap, press F2 immediately afterward and
choose **Download mouse diagnostics** in the player toolbar. The session-only
report contains the latest bounded movement/timing/heading/scaling samples and
build identity; paused frame history freezes until resume. It contains no key,
ROM/save or world-position data and is never uploaded automatically.

`MIDAS_BROWSER=chrome bun run audit:mouse ../baserom.u.z64 ../build/web-mouse/game http://127.0.0.1:4177/Iron-Sights/`
checks known movement with and without a 250 ms hitch, no subsequent replay,
Watch recapture and exported diagnostics. Set `MIDAS_MOUSE_FALLBACK=1` to test
unsupported-raw fallback; use `MIDAS_BROWSER=msedge` for Edge. Controlled browser
injection does not reproduce hardware acceleration or prove a physical snap's
cause.

```sh
bun install --frozen-lockfile
bun run typecheck
bun run test
bunx playwright install chromium firefox webkit
bun run test:sampler
bun run test:storage
# After `python scripts/port/web_build.py files` from the repository root:
bun run test:filesystem
bun run dev
bun run build
bun run verify:site
# Pages builds set MIDAS_SITE_URL (for example https://prizz.github.io/Iron-Sights/)
# for the canonical and link-preview tags; verify:site requires them when it is set.
# Serve ../build/web-site on 127.0.0.1:4176, then:
bun run test:launcher
bun run audit:launcher ../baserom.u.z64 ../build/web-ui/game
```

With the video prototype built and its output directory served locally:

```sh
bun run audit:runtime ../baserom.u.z64 ../build/web-audit
bun run audit:menus ../baserom.u.z64 ../build/web-audit/menu
```

On PowerShell, `$env:MIDAS_BROWSER = 'msedge'` selects installed Edge instead of
Playwright Chromium. Captures, console logs and runtime reports remain under the
ignored build directory. Never point the HTTP server at the repository root or
upload these private ROM-derived captures as CI artifacts.
The runtime audit measures keyboard/mouse motion, real audio samples, focus
pause/input reset and watch release/recovery. It waits for stable gameplay,
since the first stage frames precede camera/intro initialization. The menu audit
requires visual review of its local screenshots. Serve a completed build; do not
relink its files during an audit. Installed Chrome is selected with `chrome`.
Input/focus measurements enable the existing invisible/invulnerable diagnostics
and a fixed seed through the prototype's private audit query, isolating them
from enemy impulses. Normal launches keep ordinary gameplay.

`node tools/serve-site.mjs 4176 /Iron-Sights/` serves only the assembled site
for local/container audits. Launcher audits also accept `MIDAS_BROWSER=firefox`
or `webkit`; `MIDAS_HEADED=1` uses a display server. The ROM-free
`node tools/capability-audit.mjs <preview-url>` reports initialization and graphics
capabilities. A WebKit run is engine evidence, not macOS Safari certification.

The dev server serves the existing `build/web/video` runtime through an explicit
allowlist. The static build assembles `build/web-site` with a content-versioned
runtime directory, a Wasm size/digest manifest and the game's actual generated
build metadata. It includes no private diagnostic captures. Assembly checks
the selected CMake source set and rejects compiled ROM fallback/icon flags or
the inherited initialized logo. The web logo source is generated without
texture/vertex bytes; runtime fills its 38 backing arrays from the player ROM.
`verify:site` checks an exact public file allowlist and the assembled Wasm digest.
The site carries port/runtime/frontend licenses in `THIRD_PARTY_NOTICES.txt`.

`.github/workflows/web-pages.yml` uses the pinned SDK and locked Bun dependencies,
builds/tests PRs without publishing, and uploads/deploys successful `main` runs.
Its deploy job alone has Pages write/OIDC permissions. The game builder forwards
only explicit public GitHub provenance fields into Docker. No ROM is needed in CI.
Local URLs and the stable browser storage identities remain separate from each
content-versioned runtime directory; an active game owns its already-loaded
Wasm and virtual filesystem across site updates.

The test fixtures contain synthetic bytes, never a ROM or extracted assets.
Validation accepts only the original 12 MiB US ROM, including byte-swapped file
formats, by checking the normalized SHA-256. The backup codec allows campaign
EEPROM, profiles, device bindings, settings and custom controller layouts. It
rejects ROM/suspend paths, traversal, duplicate paths, oversized data, damaged
checksums and unsupported schema versions. Native profile names, including dots,
punctuation and valid Unicode, retain the native 23-byte filename limit.
The ROM store snapshots original bytes into a separate IndexedDB Blob and
survives reload. Backends that reject Blob preparation with `DataCloneError`,
`UnknownError` or `NotSupportedError` retry the immutable snapshot as bytes in
the same schema-1 row; recall reconstructs a Blob. Quota/permission/abort errors
remain visible failures. Its real-browser test verifies failed-transaction preservation
and deletion. A Web Lock prevents concurrent save writers. The serialized sync
queue retains pending changes after errors and exposes retry/status. These
adapters now back the actual launcher. A private real-ROM audit creates campaign,
profile and settings files and compares downloaded backups across fresh launches.
The IDBFS adapter also passes a ROM-free fixture through real C stdio saves, reload,
successive writes, backup replacement and failed-sync/partial-write rollback.
The launcher UX audit tests invalid drop/import, confirmed restore and cancel,
download, storage-protection rejection, fullscreen, cross-tab locking and retry,
damaged remembered-ROM removal, preference reload and an aborted IDBFS write.
Failed restoration preserves memory files and durable files; Retry commits the
preserved snapshot. The failure tests inject errors; they do not exhaust the
host browser's quota.

For an actual deployed update check, set `MIDAS_WAIT_FOR_DEPLOY=1` and run
`audit:launcher` against the live site. Wait for `READY_FOR_DEPLOY_UPDATE`, then
push the reviewed next change. The private audit keeps the watch animating,
requires a new deployed runtime and continued frames, then verifies recovery,
ROM recall and unchanged save backups after reload. It fails after 15 minutes
without an update. Captures/backups remain in the ignored local output directory.

Dependencies are pinned in `package.json` and `bun.lock`. SolidJS, Vite, MysticUI
(exact GitHub commit) and its documented Tailwind 3 setup implement the accepted
launcher design. The TypeScript
configuration skips dependency declaration checks because Bun and Vite declare
incompatible `ImportMeta.hot`/environment interfaces; repository source still
uses strict type checking.

New launcher sources and assembly tools use the exact pinned Prettier version
and `web/.prettierrc.json`; run `bunx prettier --check` on changed frontend files.
