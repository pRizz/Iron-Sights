# Browser build milestone progress

The user accepted [the browser build plan](web_target_plan.md) on 2026-10-24.
Implementation proceeds through its six technical gates. Each block owns its
status and evidence; update the relevant block and append dated session notes
inside it. Preserve earlier evidence and describe superseded decisions explicitly.
Append any new milestones at the end with a new stable ID. Do not add a shared
current-status table or rewrite unrelated blocks.

## WEB-001 | 2026-10-24 | Portability spike

**Status:** Complete. Root core compile/link, pointer/layout strategy, private-ROM
runtime smoke and native regression/gallery validation passed.

**Completion:** Emscripten compiles/links the game core; pointer classification,
data layout and memory strategy have demonstrated solutions.

**Starting paths:** `CMakeLists.txt`, `port/src/pcsched.c`,
`port/include/port_hostptr.h`, `port/src/segments.c`,
`port/src/ucode_dl_stubs.c`, `port/src/main.c`.

**Evidence:** `python scripts/port/web_spike.py all --jobs 4` built and ran both
ROM-free probes with the pinned Emscripten 6.0.13 image. The tested engine ABI
contracts passed. Compact allocation reproduced segment-word/host-pointer
overlap; the high-data-base experiment avoided that overlap with final linear
capacity 434896896 bytes versus 181272576 compact. These are synthetic Node/Wasm
capacity measurements, not browser gameplay or resident/peak game memory.
The initial normalized compile-only survey compiled 246/257 real headless game units,
with 11 failures; exit 1 correctly reports those failures. Logs and JSON are
local under `build/web-spike`. See the [runbook](web_target_spike.md) for the
normalization policy, exact measurements and failed source groups. The full
game had not linked or run in Wasm at that initial survey checkpoint. The root
build and runtime evidence below supersede that limitation.

The real root core now compiles and links at final Wasm optimization levels 0
and 2, with linker warnings fatal. Both passed the private stock-ROM smoke in
Dam for 360 scheduler pumps (62 and 59 submitted graphics tasks respectively).
Startup segment/host-address contracts passed. Linear capacity remained
536870912 bytes. These are core runtime/capacity results, not browser rendering
or resident/peak browser memory measurements.

**Next action:** Continue WEB-002 browser sampler/input/audio acceptance. Keep
the high data base as the initial correctness layout; compact addressing and
resident-memory optimization require separate measured work.

**Session notes:**

- 2026-10-24: Accepted scope and handoff files created. Source inspection found
  native high-address allocation, nested blocking scheduler waits, incomplete
  ES support and PE/ELF-specific suspend metadata. These are investigation
  targets, not reproduced Wasm failures. Existing unrelated staged standards
  adoption was preserved; refreshed `origin/main` matched local HEAD `cdd6b5f`.
- 2026-10-24: Pushed standards adoption `bc6a949` and accepted plan `761b6e0`.
  Added `web_spike.py`, `web_spike_audit.py`, the SDK image pin, standalone CMake
  probe, runbook and tooling tests. No native sources, build configuration or
  render inputs were changed by this slice. The ordinary root Wasm build fails
  on x86 SSE flags; the diagnostic survey exposes four declaration failures,
  two anonymous-field failures, four assembler failures and the native
  `execinfo.h` dependency. Production pointer layout and full linking remain
  open. Continue with the next action above; no Pages deployment or browser
  gameplay is claimed.
- 2026-10-24 verification: seven tooling unit tests and Python compilation
  passed; both Wasm probes repeated their measurements on rerun. The pinned
  Markdown formatter, local links and whitespace checks passed. The compile
  survey's exit 1 is an observed portability failure, not a passed build.
- 2026-10-24 runtime work: added a root Emscripten configuration, Wasm section
  metadata, linear-memory arenas, Asyncify yielding and browser suspend stubs.
  The initial full core link validated the local ROM but trapped on legacy
  function signature mismatches. Recovered 205 game declarations from Clang AST
  definitions, with three hosted functions declared separately. Corrected the
  vertex callback and watch wrappers' return types and legacy call arguments.
  `scripts/port/web_build.py core --smoke --rom baserom.u.z64` is the current
  reproducible build/smoke entrypoint; outputs stay in `build/web/core`.
  This work is uncommitted, and full core runtime/native/gallery verification
  is pending. The high data base is the initial correctness strategy; compact
  pointer encoding remains a later optimization rather than a gameplay change.
- 2026-10-24 runtime validation: the earlier startup trap was resolved with
  authoritative function declarations and callback/return corrections. Further
  Dam testing found GCC object-order dependence in the texture bank reset;
  snapshots now enumerate real objects and sizes. Corrected the positioned-joint
  callback's extra argument. Added strict texture/DMA bounds, SDK symbol isolation,
  CMake presets, a fast `--link-opt 0` iteration mode and a reproducible
  [runtime runbook](web_runtime.md). The core smoke now sets environment fields
  in `preRun` and requires Dam's explicit frame-limit report; implicit exit zero
  does not count as success. Eight declaration-tool tests and the native/Wasm
  image-bank mutation/reset regression passed. Full optimized root core link and
  private ROM smoke passed. Native ADS/wardrobe/HUD/state checks and a full
  Windows build passed. The gallery regenerated all 72 views and 35 icons,
  repeated each sample and verified a second independent process pass: zero
  changed image cells. Representative native pistol/rifle ADS references were
  visually reviewed; gallery freshness/integrity and seven gallery tests passed.
  A fresh Clang AST scan reproduced all 205 generated declaration records and
  their header exactly. The SDK-configured web preset passed configuration.
  The updated survey entrypoint also passed its ordinary root build and
  compiled all 259/259 selected units, with zero failures. Its current JSON
  records `root_cmake_build_returncode`; the old native-prefixed field belonged
  to the initial pre-platform survey and has been replaced.
- 2026-12-19 core link repaired: `web_build.py core` had failed at link with
  ten duplicate symbols since 2026-10-30, when `port/src/headless_stubs.c`
  gained the option and input adapters that `port/web/headless.c` already
  defined; no workflow builds `core`. The browser-only file is removed and
  the core uses the shared stubs, as the native headless builds do. The core
  links again and its private-ROM smoke reached Dam's 360-frame limit;
  `web_build.py video`, the 32-bit Windows build and the 64-bit gate pass
  (FORK-024 has the list and the CI finding).

## WEB-002 | 2026-10-24 | Playable prototype

**Noise uniform state, 2026-11-01:** A follow-up audit found that the immediate
GL renderer advanced `frame_count` each frame and changed `noise_scale` with
the render target, but uploaded those uniforms only when a shader was loaded
or restored. The retained path already refreshed them per draw. A headed Chrome
probe kept both uniforms active in the private audit shaders and read their GPU
values before each draw. In the opening/menu sequence, eight of 2,233 baseline
samples carried an older frame count across two four-frame program-reuse spans;
after a per-program, changed-value sync immediately before drawing, zero of
3,110 samples were stale, including those spans. The probe resumed a browser
pause during its final run; it reported no page or WebGL error. The ordinary
Dam shaders sampled earlier did not use noise, so this does not explain the
previous Dam reservoir or sky patches. The optimized Wasm/site build, 181
browser tests, typecheck, ten WebGL sampler cases and Bright Builds checks
passed. The native build and two independent gallery passes verified 72 views
and 35 icons with zero changed image cells; gallery integrity and workflow
tests passed. Private ROM-derived probe data stays ignored under
`build/web-flicker/`. Next action: continue browser acceptance of the gate
cutscene, other GPUs and noise effects in missions that use alpha dithering.

**Dam texture flicker fix, 2026-10-31:** Headed Chrome on an NVIDIA RTX 3070
Laptop GPU through ANGLE/D3D11 reproduced one-frame black reservoir patches
during the aerial cutscene and flat blue sky patches during scripted firing.
Framebuffer readback confirmed the reservoir defect before presentation. A
matched-camera replay linked both reservoir drops to HUD caption start times:
`uWebBorder0` on the following textured scenery draw changed from `[0,0,0]`
to `[1,1,0]` for the bad frame, then reverted. A caption-disabled control had
no drops. The renderer now synchronizes border uniforms from the draw's cached
sampler even when texture parameters do not change, flushing queued triangles
before the update. In the same camera, the two baseline reservoir pixel drops
at video 19.730 and 22.732 seconds became zero over the 18-25 second interval;
the location caption still rendered. A scripted movement/aim/firing capture
removed all three large one-frame sky patch anomalies from its baseline (peak
tile scores 46.9-59.8 before, 39.4 after, with the remaining peak at a HUD
transition). The game canvas remained 839x471 with no page error. The
gate/mountain-wall symptom was not separately isolated. A final build without
the temporary audit hooks reached gameplay with no page error, and a 515-frame
scan of its guard/gate segment found no isolated one-frame wall anomaly; its
largest changes span adjacent frames during the camera/HUD transition. Private
ROM-derived captures and reports remain ignored under `build/web-flicker/`.
The optimized Wasm and site builds, browser unit tests (181 pass), typecheck,
site artifact verification, Bright Builds checks and gallery workflow tests
(9 pass) passed. Two independent gallery passes verified 72 views and 35 icons
with zero changed image cells; gallery integrity verification passed. Next
action: check the gate cutscene and other GPUs during broader browser acceptance.

**Shared buffer audit, 2026-10-30:** The repository-wide audit adds checked
memory-bank/high-mapping arithmetic, model-record spans, audio DMEM/history
checks, capacity-preserving shader text and renderer/engine index guards.
The optimized SDL2/WebGL Wasm target builds successfully; all 176 browser unit
tests pass. Native sanitizer startup samples cover all 20 solo missions, and
Windows effect/restore captures provide separate native evidence. The
[audit report](buffer_audit.md) records remaining raw command writers, trusted
ROM decoders and static-analysis gaps. Next action: validate shared guards in
actual browser gameplay and continue issue #3 investigation; native captures
do not establish browser flicker acceptance.

**Shared frame-buffer guard, 2026-10-30:** The native issue #4 investigation
reproduced AR33 ADS auxiliary-data overflow into effect textures on Aztec.
Shared non-N64 allocation now has a 256 KiB/player/half floor and checks bounds
before writing. Optimized Wasm compilation passed alongside native allocator,
ADS, wardrobe, HUD and suspend regressions. Actual smoke/quickload captures ran
on Windows at 60/120 Hz; browser flicker issue #3 remains unconfirmed by this
fix. Next action: include this capacity change in browser gameplay validation;
do not treat native captures as browser acceptance evidence.

**ADS mouse defaults, 2026-10-30:** Desktop and web now leave the optional
dedicated ADS action unbound. Ordinary Aim retains its right-mouse default
and Hold remains the initial aim-control setting. A keyboard-device marker
removes the former middle-mouse ADS default once while preserving other custom
keys and subsequent intentional rebindings. Touch retains its semantic ADS
action. The new mission-start onboarding and HUD menu toggle are desktop-only;
their INI fields remain portable without consuming displays in the browser.
Optimized Wasm compilation, exact-artifact verification, touch-bridge and
menu-pointer checks pass. Windows captures and saved-device migration checks
also pass; the native hint quota remains outside browser rendering.
Next action: retain the shared default/migration policy across targets.

**Status:** Complete. Optimized SDL2/WebGL 2 prototype reaches normal menus and
playable Dam; repeated Chrome/Edge input/audio/focus/watch checks pass.

**Completion:** A supplied ROM reaches the menu and playable Dam with correct
rendering, sound, mouse and keyboard; focus loss recovers safely.

**Starting paths:** `src/boss.c`, `port/src/pcsched.c`, `port/src/romdata.c`,
`port/src/video.c`, `port/src/audio_pc.c`, `port/src/input_pc.c`,
`port/fast3d/gfx_opengl.cpp`, `port/fast3d/gfx_sdl2.cpp`.

**Evidence:** The pinned SDK built the actual video source set. Private local
Edge 156 (Windows, headless SwiftShader) loaded/rendered Dam and continued past
720 pumps/713 graphics tasks after a Resume gesture. Its runtime log sampled
57 fps / 57 ticks per second after startup, with substantial shader/load hitches.
Linear memory grew to 730726400 bytes. These are one local software-rendered
baseline, not a supported-browser matrix or hardware performance promise.
Local screenshots/logs stay under `build/web-audit/edge`; they are not published.
GLSL ES rejected an integer `mix` factor; explicit float conversion fixed shader
compilation. Startup and continued character simulation no longer trap.

**Next action:** Continue WEB-003 game persistence and its launcher integration.
Broader browser/mission and performance acceptance remains WEB-006.

**2026-10-25 Enter/Start extension:** Enter/Return already had the browser Start
binding, but the inherited Return-only watch suppression prevented its full
Start behavior. Web builds now bypass that suppression through its existing
platform hook; native builds retain the same rule. Saved bindings are not
rewritten. Enter is excluded from mouse-recapture gestures like P, and the
browser hints document Enter/P watch control. TypeScript and 138 unit tests pass;
the private `audit:start` checks normal Enter menu navigation, Enter watch
open/close, P interoperability, held-key edges, Alt+Enter isolation and HTML
Resume activation without leaking Enter into the game. Chrome 155 and Edge 156
pass that actual-ROM audit. Optimized Wasm/native Windows builds, native ADS
regression and independent native gallery refresh pass with zero changed image
cells. Private evidence is under `build/web-mouse`. Next action: retain these
Start/menu/capture boundaries in future input changes.

**Session notes:**

- 2026-10-24 after `e3f7b5e`: implemented WebGL transparent-border sampling in
  language-aware GLSL, per-program/per-draw border uniforms (including retained
  draws), explicit mirror-clamp extension negotiation and mip generation only
  after real texture upload. Ten ROM-free GPU cases passed for point/linear
  edges/corners; the next real-ROM run had no WebGL sampler/mipmap warnings.
  Desktop shader precision is highp; native shader precision stays unchanged.
- 2026-10-24 active input audit: real keyboard input moved Bond about 88 units
  before exposing a float/integer callback mismatch in the collision walker.
  Corrected the callback's three float parameters and added a typed threshold
  adapter. Native and Wasm synthetic-geometry regressions pass. A new optional
  `web_build.py --callback-types` audit enables/fails function-pointer warnings
  despite the inherited `-w`; it additionally found enum/index and debug-thread
  entrypoint type mismatches, now adapted explicitly. All 270/270 video target
  units passed this stricter declaration audit. Runtime input/audio/focus checks
  are being rerun; audio measurements taken after the trap were inconclusive.
  New read-only runtime counters/player-coordinate exports and a QA-only Web
  Audio analyser allow measured checks. These changes are currently uncommitted.
- 2026-10-24 prototype verification: all 271/271 video units passed the strict
  callback audit, including the new focus adapter. The optimized Edge 156 build
  moved Bond 443 units, turned 1.2 degrees, produced Web Audio peak 0.21, held
  simulation at zero steps on focus loss and resumed 31 steps during the next
  half-second interval; idle drift was 1.19 units (below the 5-unit stuck-key
  threshold). The watch released capture, continued animation and recovered
  gameplay capture. Canvas size is 960x540. Earlier silent measurements came
  from tick-1 direct launch bypassing menu initialization, not a broken browser
  audio device; a 120-tick startup delay preserves real initialization. The page
  distinguishes menu releases from unexpected lock loss and resets input before
  requesting capture. Browser-only P opens/closes the watch; Return confirms.
  Native ADS/wardrobe/HUD/state/image-bank/collision regressions passed, as did
  native/Wasm collision checks, 17 Python tooling tests and eight gallery tests.
  The full Windows rebuild and two complete native gallery passes reproduced
  all 72 views/35 icons with zero changed image cells; pistol/rifle ADS reviewed.
  Ten GPU sampler cases passed in Edge and Playwright Chromium. Playwright's
  Windows headless shell did not produce the required focus change in its first
  runtime audit; installed Chrome is being checked separately. Its full bundled
  Chromium executable failed to launch with `spawn UNKNOWN` on this host.
- 2026-10-24 completion: installed Chrome 155 passed the optimized audit (443
  units of motion, 1.2-degree turn, audio peak 0.22, zero unfocused steps,
  31 resumed steps, idle drift 0.60 and watch capture recovery). Edge's normal
  startup/menu navigation rendered 780 frames without a runtime error; local
  screenshots of the file/mission menus were reviewed. The successful Dam
  screenshots and native pistol/rifle gallery references were also reviewed.
  These observations complete the prototype gate; they do not claim full
  missions, hardware performance, Firefox or Safari compatibility.
- 2026-10-24 repeat-check correction: the preceding completion conclusion was
  premature. SDL queued automatic pointer requests that could collide with the
  page's Resume request. Web capture now has one owner: the page's gesture calls
  a C entrypoint that updates SDL focus/relative mode; automatic native capture
  requests are disabled only on web. Intentional releases notify the page first,
  and the page waits for confirmed capture. Three consecutive fast-link audits
  passed after this correction. The focus-motion audit now uses the existing
  invisibility/invulnerability diagnostics to isolate input from enemy impulses;
  normal menu/game launches do not enable them. Optimized repeat checks follow.
- 2026-10-24 final completion: the corrected source passed three consecutive
  fast-link audits, then two optimized Edge 156 audits and one optimized Chrome
  155 audit. Optimized runs measured 435 units of motion, a 1.2-degree turn,
  audio peak about 0.22, zero unfocused steps, 31 resumed steps, 0.70–1.32 units
  idle drift, continued watch animation and recovered capture. No browser API
  capture request was rejected. The strict audit again passed all 271 units.
  The final native rebuild/gallery repeated both full passes with zero changed
  cells; settled pistol/rifle ADS and the browser watch/menu views were reviewed.

## WEB-003 | 2026-10-24 | Save persistence and backups

**Timestamped export filenames, 2026-10-30:** Windows, Linux (zenity/kdialog)
and web exports now suggest `iron-sights-saves-YYYY-MM-DDThh-mm-ss.json` in local
time. Files and legacy web storage controls share the formatter; UTC backup
metadata and the portable envelope remain unchanged. Windows/Linux builds,
Windows Save-dialog review, web type/format/build/artifact checks and all 36
backup boundary tests pass. An actual Edge download verifies the local filename
against the UTC metadata from the same instant; manual formatter checks cover
zero padding and a year boundary. Linux interactive pickers remain unverified
on this Windows host. The required native gallery refresh reproduces all
72 views and 35 icons across two independent passes with zero changed image
cells. Next action: retain this filename format in future save
transfer changes.

**Desktop interoperability, 2026-10-30:** FORK-034 extends the Files-screen
Import / Export layout to Windows and Linux using the unchanged
version-1 backup envelope. Desktop imports stage until process restart, then
apply before settings/profile/EEPROM initialization, with pre-image/journal
recovery. The browser codec and storage identities are unchanged. Host/i686
storage regressions, Windows driver tests, both native video builds and the
actual web-codec/native-driver round trip pass with exact binary/settings bytes
and UTF-8 profile names. Native release CI runs storage checks; Pages CI runs the
codec interoperability audit. Actual-ROM Windows acceptance passes export parsed
in the real browser codec, invalid/canceled imports with unchanged local data,
full-replacement confirmation and automatic restart with exact EEPROM/profile/INI
bytes and marker cleanup. Widescreen and 4:3 Files layouts were reviewed; Linux
interactive picker acceptance remains unverified on this Windows host.
Windows-specific tests also cover non-ASCII filename aliases and recovery after
partial replacement hits a read-only file. The 72-view/35-icon gallery refresh
passes both independent runs with zero changed image cells; web backup boundary,
type/format, packaging, gallery workflow and standards checks pass. Next action:
verify main's release/Pages CI and retain Linux picker acceptance as a manual
platform check. See `scripts/port/save_transfer.md` for usage and verification.

**Files-layout refinement, 2026-10-30:** Moves Import/Export to the left of
Copy/Options, with Erase/Exit Game at right, and removes Save from the visible
transfer labels on both desktop and web. Browser accessibility names keep the
save context; targets continue to follow native measured positions and widths.
Widescreen/4:3 native captures and actual-game Edge direct/native-cursor and
touch-mode checks pass, including cancel/invalid preservation, restart, exact
EEPROM/profile reload, imported settings and responsive hit targets. Optimized
native/Wasm builds, production assembly/allowlist, type checks and the ROM-free
menu-pointer regression pass. Both independent gallery runs reproduce all
72 views/35 icons with zero changed image cells; staged freshness is verified.
Next action: verify the main release/Pages workflows after publication.

**Files hover refinement, 2026-10-31:** The browser Import/Export hit targets
stay transparent on hover, leaving the native menu to show the same highlight
used by Copy/Options and Erase/Exit Game. The actual-ROM browser Files audit
checks both hover backgrounds and preserves the export/import, restart and
responsive-target checks. TypeScript, 176 web tests, scoped formatting,
production site assembly and exact artifact verification pass. Next action:
verify the Pages build after publication.

**Files-heading alignment, 2026-10-30:** Anchors the SELECT FILE left edge at x=40
menu pixels, roughly ten pixels inside the leftmost folder, while retaining
desktop/web sizing and vertical placement. Native widescreen/4:3 and browser
desktop/phone captures were reviewed. Optimized Windows/Wasm builds, production
assembly/allowlist, ROM-free pointer checks and the actual-game Edge Files
transfer/restart/responsive-target audit pass. Both gallery runs reproduce all
72 views/35 icons without changed image cells; staged freshness is verified.
Next action: verify the main release/Pages workflows after publication.

**Save audit initialization timing, 2026-10-27:** The room-save audit now waits
for the export button's visibility and file-readiness before starting the
download-event timeout; click/download promises are observed together. Pages
run `40459633568` exhausted that timeout after reloading, where the audit had
skipped its initial readiness assertion. Edge passes the complete save flow with
the reload's Wasm response deliberately delayed 32 seconds, and focused WebKit
save checks pass. Formatting passes; private timing evidence is
`build/web-room/opacity-slow-save`. Product save behavior and storage identities
are unchanged. Next action: rerun publication checks with this timing correction.

**Native Files-screen save transfer, 2026-10-27:** The owner clarified that the
two direct Import Save / Export Save buttons belong beside Copy, Erase, Options
and Exit Game in GoldenEye's four-campaign Files screen. The web action area is
two rows/three columns; the earlier room toolbar/component/styles are removed.
Native labels/cursor actions have small `GE_WEB` hooks; accessible browser hit
targets follow their measured bounds and the native 4:3 menu band, preserving a
direct file-picker gesture. Desktop native builds now expose six actions through
FORK-034; the accessible browser targets and callback remain web-only.
Import confirms replacement of all campaign/profile/settings files and restart.
A private pending marker uses the existing IDBFS mount but stays outside exports;
the fresh runtime applies it before native startup and removes it in the same
transaction. The live EEPROM cache/files and ordinary restore guard stay intact.
Real IDBFS checks pass live-file preservation, staging-quota rollback, failed
application/retry, exact campaign/profile/settings reload and marker cleanup.
Retained launcher acceptance passes cancel/invalid/restore/reload and no room
toolbar. Optimized actual-game Edge checks pass native placement, direct/native-
cursor export, confirmation/cancel, invalid-file protection, safe restart, exact
campaign/profile reload and preservation of an imported Automatic HUD setting.
Touch-mode checks pass the same flow and phone/tablet target bounds without N64
control overlap. Chrome's native Exit Game/room retreat/warm power resume and
legacy management restart pass. All 155 browser unit tests, type/site checks,
Windows/optimized Wasm builds, native HUD/ADS/upstream checks, and the unchanged
107-image gallery refresh/freshness/eight workflow tests pass.
Edge/WebKit ROM-free fixtures also pass the actual browser target's touch-end
file-picker gesture, single export activation and menu-only visibility; this
corrects WebKit's suppressed compatibility-click path without waiting for a
native frame to invoke the picker.
Native controller/cursor import uses an explicit Choose backup file prompt;
direct browser pointer/touch buttons retain immediate picking. The focused
`web/src/save-transfer-dialogs.tsx` preserves the shared confirmation/cancel flow.
Sources/evidence are FORK-025, `web/tools/file-menu-save-audit.mjs`,
`build/file-menu-*` and `build/web-files`. Next action: publish through main and
verify CI/Pages, preserving the existing browser/device acceptance limits.
Actual Safari remains experimental; the older broad WebKit room fade-marker
limitation is separate from focused save-transfer checks.

**Status:** Complete. Actual campaign/profile/settings reload and backup restore
pass through the launcher, alongside storage failure/retry and concurrent-tab checks.

**Completion:** Campaign saves, profiles and settings survive fresh launches;
backup export/import round-trips and failures preserve existing data.

**Starting paths:** `port/src/libultra_shim.c`, `port/src/main.c`,
`port/src/video.c`, `web/src/persistent-files.ts` and `web/src/rom-storage.ts`.

**Evidence:** `web/src/backup.ts` defines a version-1 backup envelope with
allowlisted relative paths, file/total limits, exact 512-byte EEPROM validation,
canonical base64 and per-file SHA-256. Synthetic unit tests round-trip binary
campaign/text settings and reject traversal, ROM/suspend files, duplicates,
truncation, damage and unsupported versions. A real SDK filesystem fixture now
tests C writes through IDBFS, reload, transaction sequencing and backup rollback.
The earlier synthetic checkpoint is superseded by the real-game launcher
evidence below. Actual host quota exhaustion is not claimed.

**Decisions:** Use the stable IDBFS mount `/midas-ads-user` with `/user` as its
runtime alias; this isolates the game from other projects on the same Pages
origin. Hold the origin-scoped Web Lock `project-midas-ads:user-files` for the
writer session. Use a separate IndexedDB database `project-midas-ads:rom`, schema
version 1, for the original ROM Blob. Keep these identities stable across app
deployments and perform explicit migrations for future schema changes.

**Next action:** Preserve these storage identities during WEB-005 deployment and
verify an actual deployed update. Keep suspend images disabled.

**Session notes:**

- 2026-10-24: added a separate original-ROM IndexedDB Blob adapter and the named
  Web Lock. ROM-free real-browser integration passed original-byte preservation
  after working-buffer mutation/reload, aborted-write preservation, deletion,
  second-tab rejection and lock transfer. Three queue tests passed serialization
  of writes during a transaction, dirty-data retention/error reporting/retry and
  burst coalescing. Strict TypeScript checking passed. These adapters are not yet
  wired to IDBFS or game writes; actual campaign durability remains unverified.
- 2026-10-24 filesystem adapter: mount/restore precedes `/user` alias creation.
  Successful writable closes/renames/deletes schedule serialized synchronization;
  monotonic modification times preserve successive writes within one millisecond.
  Validate campaign/backup boundaries before persistence, retain dirty data on
  failure, and prohibit import after the game starts because its EEPROM cache
  would otherwise overwrite imported data. Replacement restores the prior memory
  snapshot on failure. The video target links/exports IDBFS. The separate
  `web_build.py files` CMake target builds a tiny ROM-free SDK fixture; it passed
  real C stdio save/reload, writes during sync, profile/backup round trip,
  injected sync and partial memory-write failure rollback, durable prior-file
  preservation after reload and the running-game import guard. These tests use
  synthetic bytes, not an actual campaign or a real quota exhaustion event.
- 2026-10-24 completion: the actual launcher in Edge 156 and Chrome 155 created
  a 512-byte campaign EEPROM, device bindings, `Web.Audit!.geprofile` and settings
  changed through the native console, then reproduced all backup bytes after
  fresh page initialization. Chrome additionally restored that actual backup
  through confirmation and reproduced its files exactly. Forgetting the real
  remembered ROM and reloading disabled Play while preserving all save files.
  The native profile filename policy now retains valid punctuation/Unicode with
  its 23-byte limit. The ROM-free launcher audit passed invalid backup rejection,
  cancel/restore/export, denied storage protection, second-writer rejection and
  lock transfer/retry. An injected quota-style abort of the real IDBFS transaction
  rolled back memory files, retained durable data, exposed a save error and
  recovered with Retry. Storage/IDBFS fixture reruns and 62 unit tests passed.
- 2026-11-06 Enhanced fonts (FORK-052 FONT-4): files the game downloads into
  `Data/FontPacks/gepd` on request also schedule the IDBFS sync
  (`web/src/font-pack-paths.ts`), so they survive a reload, but stay out of
  save backups. `test:filesystem` gained that case (write as `.part`, rename,
  reload, absent from the snapshot, delete, reload) and passed in Edge.

## WEB-004 | 2026-10-24 | Browser launcher

**Localized build time, 2026-10-29:** The loading screen formats its baked build
instant using the browser's locale and time zone, including a zone label. The
`time` element's `datetime` and tooltip preserve the original ISO UTC value;
runtime manifests and native build metadata remain UTC. `web/src/build-time.ts`
owns presentation, with tests for daylight saving, date rollover, locale and
non-hour zones, plus missing/invalid timestamps. All 176 Bun tests, TypeScript,
optimized Wasm compilation, production assembly and exact site verification
pass. Edge's actual-ROM first/cached startup audit passes on retry, including
localized loading text, preserved ISO metadata/tooltips and content bounds at
desktop, portrait-phone and landscape-phone sizes. The initial run sampled one
progress-label gap during the visible insertion animation. Native wide/4:3
captures fit; both gallery passes preserve all 72 views/35 icons unchanged.
Private evidence: `build/build-time/browser-retry`. No timestamp blockers.
Next action: publish the checked change on main and verify clean build provenance.

**Project favicon, 2026-10-26:** `web/index.html` now reuses the inherited native
Project Midas icon from `port/win/ProjectMidas.ico`. Vite emits the existing
multi-resolution ICO with a hashed relative URL, keeping `/Iron-Sights/` paths
working without a second checked-in image. The frontend manifest parser permits
only that explicit non-code source; artifact verification compares the emitted
bytes and HTML link, and the launcher audit requests it beneath the project path.
The audit server has an ICO image MIME mapping. TypeScript, 152 web tests
(including 17 manifest checks), production assembly, exact-artifact verification
and Chrome's launcher audit under `/Iron-Sights/` pass; the browser verifies the
favicon response, MIME type and exact inherited bytes. Next action: publish on
main and confirm the favicon after a browser tab reload.

**Iron Sights launcher icons, 2026-11-08:** The inherited icon is replaced by
generated `web/icons/favicon.ico` (16/32/48) and `web/icons/apple-touch-icon.png`
(opaque 180 px), from `scripts/port/make_brand_art.py --icons-only`. An
`apple-mobile-web-app-title` of "Iron Sights" is added. iOS had shown a letter
tile because it had no touch icon beneath `/Iron-Sights/`. The manifest
allowlist, site verifier and launcher audit now check both icons' links, names,
MIME types and exact committed bytes. 228 web tests, TypeScript, assembly,
`verify:site` and the launcher audit (system Chrome, `/Iron-Sights/`) pass.
Next action: after publishing, add the site to an iPhone Home Screen and confirm
the sight icon and label.

**Search and link previews, 2026-11-08:** A Lighthouse baseline of the deployed
site scored 100 for accessibility, best practices and SEO. It gives no
performance score, because the WebGL canvas is never counted as Largest
Contentful Paint. On mobile: first contentful paint 1.4 s, speed index 4.7 s,
JavaScript boot-up 6.4 s. The page gains a descriptive title and description,
Open Graph and Twitter tags, and a generated 1200x630 preview image. It also
gains a `<noscript>` description with a statement of non-affiliation, and a
web app manifest that keeps `display: browser`, so iOS storage is not split.
Canonical and absolute image URLs come from `MIDAS_SITE_URL`, which the Pages
workflow sets. `verify:site` checks them, the manifest and the generated images'
digests, and the launcher audit loads them under `/Iron-Sights/`. 242 web tests,
assembly, verification and the launcher audit pass, and local Lighthouse scores
are unchanged. Next action: after deployment, paste the link into a chat app to
check the preview, try Android's Add to Home screen, and, if the owner wants
it, register the site in Google Search Console. Later the same day, the owner
chose `display: standalone`. The manifest and launcher audit now use it. It
mainly enables app installation in Android and desktop Chrome/Edge, and app mode
on iOS 18 and earlier. iOS 26 already opens every Home Screen site as a web app
by default ("Open as Web App"), with storage separate from Safari's, and the
owner's Home Screen copy already did. Next action: confirm installation on
Android and in desktop Chrome, and on an iPhone confirm ROM picking, touch
controls, and save import and export in the Home Screen app.

**Status:** Complete for the local desktop launcher. First/repeat launch,
storage/error flows and normal Dam capture/audio/focus/watch checks pass.

**Completion:** First/repeat launch, remembered ROM, staged loading, Play/Resume,
fullscreen, storage controls and recoverable errors work without ROM uploads.

**Starting paths:** New SolidJS/TypeScript launcher; existing ROM validation and
build provenance interfaces.

**Evidence:** `web/` has pinned Bun/SolidJS/Vite/TypeScript/Playwright dependencies,
strict source type checking and a private prototype audit. ROM parsing recognizes
three byte orders without mutating stored originals, checks exact size before
reading and validates normalized SHA-256. Combined ROM/backup tests: 33 passed.
Private local validation also accepted the user's real ROM in all three byte
orders, using in-memory swapped copies.
The initial codec checkpoint exposed tests/typechecking/auditing without a
frontend. The local build and accepted browser flows below supersede that
limitation. Deployed-site acceptance remains WEB-005.

**Next action:** Keep the validated-ROM and engine-readiness gates aligned across
both Play controls when extending the launcher. Deployment and compatibility
acceptance are recorded in the completed WEB-005/WEB-006 blocks below.

**Session notes:**

- 2026-10-24: pushed prototype/storage checkpoint `9e725cb`; both Windows
  builds/provenance and Bright Builds workflows passed. Added a SolidJS page,
  typed engine/ROM/capture controllers, file/drop selection, remembered-ROM
  preference, engine download/initialization stages, save status and retry,
  backup download/confirmed restore, storage protection and fullscreen controls.
  The engine restores IDBFS before Play; saves can be backed up without starting
  a mission. These flows are implemented, not yet accepted by browser tests.
  The static build passes TypeScript and Vite (84 kB JS / 49 kB CSS before gzip).
  MysticUI follows the managed Solid default and its official README setup,
  pinned to `d36017757708ed01ef2b3b47beb14f294726411c`; Tailwind 3.4.19, PostCSS
  8.5.31 and Autoprefixer 10.6.1 are exact pins. Its unused particle dependency's
  install script remains blocked; the selected button builds without it.
  Assembly allowlists runtime/config files, hashes an immutable runtime path,
  verifies the downloaded Wasm digest, and uses the game's generated build-info
  metadata rather than attributing an old binary to the current frontend HEAD.
  No Pages deployment exists yet; the compiled-logo follow-up remains WEB-005.

- 2026-10-24 completion: the assembled site passed real-ROM launch/reload/removal,
  native campaign/profile/settings durability, normal-menu Dam startup, nonzero
  Web Audio, capture, focus pause/resume, watch release/recovery and independent
  save backup checks in Edge 156 and Chrome 155. Outgoing requests were GET only;
  no page errors occurred. Private evidence stays under `build/web-ui`.
  Reviewed the launcher, Dam, watch and repeat-launch screenshots. The ROM-free
  UI audit additionally passed invalid drop/import, confirmed restore/cancel,
  export, declined protection, fullscreen enter/exit, concurrent-tab retry,
  damaged-ROM removal, preference reload and IDBFS failure/retry. Manifest
  metadata is validated before rendering provenance links. Main startup repairs
  missing default settings after an empty restore and surfaces fatal startup
  errors. The page uses component-specific CSS and pinned Prettier 3.9.10;
  strict TypeScript, 62 unit tests, storage/IDBFS tests, scoped formatting and
  Bright Builds checks passed. Static output is 86 kB JS / 49 kB CSS before gzip.
  No game/render source changed in this launcher slice, so the committed native
  gallery remains current. Commands are in `web/README.md`; deployment is next.

- 2026-10-24 launcher follow-up: `web/src/player.tsx` replaces the central
  Choose ROM action and drop instructions with Play and loaded-ROM copy after
  validation, including remembered ROMs restored on refresh. Play stays disabled
  until the engine is ready and uses the existing startup handler. The private
  launcher audit now checks selection, central-button startup, remembered-ROM
  refresh and the return to Choose ROM after forgetting/reloading. TypeScript,
  scoped Prettier, production assembly/allowlist, Bright Builds and Edge launcher
  UX checks passed. The Edge actual-ROM audit passed central Play startup,
  remembered-ROM refresh/removal, campaign/profile/settings durability and Dam
  audio/capture/focus/watch recovery with no page errors or upload requests.
  The repeat-launch screenshot was reviewed; private evidence is under
  `build/web-ui/central-play`. No engine or native render inputs changed.

## WEB-005 | 2026-10-24 | GitHub Pages deployment

**Status:** Complete. Main CI builds/deploys the ROM-free site; real deployed
update, continued gameplay and unchanged reloaded user files pass.

**Packaging decision:** The inherited always-linked `assets/rarewarelogo.c`
contains initialized logo textures/vertices even with `GE_ROMDATA_FALLBACK=OFF`.
Web now replaces those payloads with ROM-populated backing arrays; native builds
retain the original source. The optional generated weapon-icon pack remains
disabled. Source-selection and binary-payload checks gate assembly/publication.

**Completion:** PR builds verify without publishing; successful `main` runs
deploy the site. Production base paths work, active sessions continue and
deployment updates preserve user files.

**Starting paths:** `.github/workflows/windows-release.yml`, existing provenance
and packaging tools, new web build/deployment workflow and packaging entrypoint.

**Evidence:** The replacement generator creates 38 uninitialized arrays,
removing 23,496 bytes of texture/color/vertex payload from compiled web sources.
All 38 original arrays matched the corresponding private ROM bytes. Five
generator/binary-policy tests and native/Wasm synthetic endian/bounds/atomicity
tests passed. The final Wasm excludes original payload signatures for all 32
substantial texture/vertex arrays in both byte orders. Tiny color constants are
covered by source/BSS checks rather than ambiguous four-byte binary matching.
The packaging policy rejects the original logo, compiled ROM fallback/icons
and initialized generated arrays. Strict TypeScript and 67 unit tests passed.
The optimized build and strict callback audit pass all 272 selected sources,
including the generated logo. The auditor now labels generated sources in the
build tree; ten tooling tests pass. Native ADS/wardrobe/HUD/state/image-bank/
collision/logo checks pass. The full native rebuild and two gallery passes
reproduced all 72 views/35 icons with zero changed image cells; representative
pistol/rifle ADS reviewed, freshness and eight gallery tests passed. The assembled
site passes exact file/digest verification and rejects an injected extra file.
Actionlint 1.7.12 validates the new workflow. The final project-path artifact
passed Edge's ROM-free UX and real-ROM launcher audit, including ROM-backed logo
initialization, normal Dam, audio/capture/focus/watch, campaign/profile/settings
reload, actual backup restore and ROM removal without save loss. An audit race
was fixed by waiting for Play readiness after restoring saves; configuration
downloads may still be finishing when save data is already available.
Pages is configured for Actions at `https://prizz.github.io/Project-Midas-ADS/`
with HTTPS enforced. Commit `2360bc8` passed Browser build and Pages run
`40145610255`, Windows builds/provenance `40145610266` and Bright Builds
`40145610338`. The live manifest identifies that clean commit and its GitHub
Actions build truthfully. Its private live-site audit has reached Dam, created
real user files and is keeping the watch animating while awaiting a second
deployment. The opt-in `MIDAS_WAIT_FOR_DEPLOY=1` audit compares runtime versions,
requires continued native frame logging and then checks recovery/reloaded files.
Deployed update acceptance remains pending.
The Linux Playwright 1.64.1 image additionally passed the production project-path
UI audit, ROM storage, C/IDBFS filesystem and all ten GPU sampler cases against
the assembled local artifact, with container networking disabled.

**Next action:** Preserve the deployment/storage contracts while completing
WEB-006 compatibility and mission/effect coverage.

**Session notes:**

- 2026-10-24 completion: `e4a81be` passed Browser build and Pages run
  `40146369375`. The live audit observed runtime `d18363106e416351` at `2360bc8`
  change to `721967491085aad2` at `e4a81be` after 511 seconds. Native watch frame
  logging advanced from 2,820 to 32,820 while the deployment changed. Closing the
  watch recovered gameplay capture. Fresh initialization then recalled the ROM
  and exactly reproduced campaign/profile/settings backup files. Actual backup
  restore and forgetting the ROM preserved saves. No page errors or upload
  requests occurred. Private evidence stays in `build/web-ui/live-update`.

## WEB-006 | 2026-10-24 | Browser compatibility and polish

**On the `upstream-1.1.0` branch (FORK-148, UPS-004), 2026-12-29:** the
browser build links SDL 3.4.18 in place of the toolchain's SDL2 port, with
upstream 1.1.0's Core commit under it. What changed and what was checked
is in FORK-024 (the build, the page, the save `midas.sav`, fullscreen),
FORK-041 (the sound's pump, kept on the game's thread) and FORK-130 (the
pauses and the Render ms beside `main`). Nothing is deployed from the
branch. The owner played it in Chrome on the laptop and on an iPad on
2026-12-29 and 30. Four faults came of it, each changed on the branch:
fences drew black (FORK-057), upstream's vertex ring and its high-density
window slowed the iPad (FORK-130), and a finger did not move the menu cursor
(FORK-028), which the owner then confirmed works. They did not say how the
iPad's speed compares with the published game after the last change, nor
report on a controller or the sound by ear.

**Pauses by direct calls (FORK-130), 2026-12-19:** the link instrumented
1,842 of the runtime's 3,727 functions for Asyncify's pauses, the
display-list interpreter among them, because it must assume a pause under
any call through a pointer. The game pauses in six kinds of place, all
reached from `main` by direct calls once the swap is called by name, so the
link now says pointer calls never pause (`-sASYNCIFY_IGNORE_INDIRECT=1`; 167
functions instrumented; `web_build.py video --asyncify-indirect` for the
old link). Headless Chrome on ANGLE's Direct3D 11, four scenarios, 12
sessions: Render ms -29 to -35% (Dam 1.39 to 0.99, four-player Temple 2.34
to 1.53), Game ms -7 to -9%, loads 3 to 10% shorter, draws and pictures the
same, the runtime 0.86 MB smaller. `scripts/port/web_asyncify.py` runs in
every `web_build.py video` and fails when a function called through a
pointer can reach a pause without a line in
`scripts/port/web_asyncify_reviewed.txt`; 17,941 recorded pauses are on
stacks of direct calls, and the launcher, room-exit, control and touch
audits (with frame pacing) pass. Emscripten's assertions are off in the
shipped runtime at the owner's word (2026-12-19), with the check that
traps a pause through an uninstrumented function kept: Render ms -33 to
-40% in all and loads 19 to 28% shorter; `web_build.py video --assertions`
links with them, to reproduce an abort. Only this browser
and machine were measured. `icon-stage-audit` misses the "Starting
GoldenEye" label in about half its runs on the runtime before as well;
that is not this change's.

**Outlined text and border flags (FORK-130's fifth round), 2026-12-19:**
an outlined glyph's ring of copies (32 at 1280x960) was 42 to 68% of the
triangles drawn in a frame; the copies after the first are now written
from the first's two triangles (`GE_TEXT_RING=0` for the old path, all
builds), and a program is not sent border flags it already holds
(`GE_WEB_BORDER=0`, browser only). Headless Chrome, 64 runs: Render ms -5
to -8% single-player and -19% in four-player Temple, draws and pictures
the same, both check modes 0 mismatches. Only this browser and machine
were measured. Next action: a play of the site in a real browser, then
the leads in
`fork_changes/FORK-130/experiments-2026-12-19-b.md`.

**Retained twins at startup (FORK-130), 2026-12-18:** the parallel shader
batch built the interpreter's programs only, so the level reflection's cube
compiled each program's retained twin in play at its first use: on Streets
five compiles in the first seconds, 285 to 300 ms in all and 85 ms the
longest. The batch now issues each finished program's twin into the same
window of eight (`GE_WEB_TWINS=0` leaves them out). Headless Chrome on
ANGLE's Direct3D 11, four scenarios, sessions in the order old, new, new,
old: no shader compiles in play; the slowest frame's work 178 to 16-19 ms on
Streets and 96 to 15 on Jungle; Render ms and Game ms unchanged but for the
stalls' share; Depot's and Cradle's loads 80 to 100 ms shorter. Startup
shader preparation is 207-256 ms where it was 120-128 with the browser's
shader cache warm, and 2.1 s where it was 1.0 in a new profile.
`0000000001080108 10000200` joined `tools/shaders_base.txt`: a new profile's
first mission compiled it in play. The room cache was measured in the
browser and loses on Streets and four-player Temple (+26% and +13% Render
ms), so its default stays off. The runner keeps each run's game log and a
hash of each `GE_SHOT` frame; a browser `GE_SHOT` frame was black until the
capture read `GL_RGBA`. Only this browser and machine were measured. Next
action: confirm the longer cold start is acceptable on a phone, where
compiling is slower, and act on the profile's leads in
`fork_changes/FORK-130/experiments-2026-12-18.md`.

**Browser benchmark (FORK-085), 2026-11-15:** the benchmark suite now runs in
the browser build (`bench_web.py plan`, `bun run audit:bench`,
`bench_web.py collect`; see [the guide](benchmarks.md#the-browser-build)).
`pcsched.c` counts an unpaced run's event-loop yield as pacer sleep, in the
browser build only. First baseline, headless Chromium 157 on ANGLE/Direct3D 11
at `bf052df`: a single-player frame costs 10.7-13.0 ms of processor time at
default settings and 9.1-11.1 ms with the Graphics features off, nearly all of
it in the renderer, five to eight times the Windows build's renderer time for
the same frames. Render time ranged by 0-4% between repeats. Only this one
browser and machine were measured.

**Browser profile (FORK-087), 2026-11-15:** `MIDAS_BENCH_PROFILE=1` records a
Chromium CPU profile of each benchmark run. On Dam with the Graphics features
off, WebGL `getParameter` takes 6.50 ms of the 10.14 ms frame: the weapon glint
draw queries twelve pieces of GL state on every call. Four-player Temple, with
no gun drawn, spends none.

**GL state answered from memory (FORK-088), 2026-11-15:** the renderer now
records the state it sets and answers its own queries from that record
(`gfx_gl_shadow.inl`; `GE_GLSHADOW=0` restores driver queries). Same runtime,
headless Chromium 157: renderer time per frame fell from 9.87 to 1.83 ms on
Dam and from 11.64 to 3.08 ms on Cradle at default settings, and a
single-player frame now costs 2.0-3.7 ms of processor time in all. Only this
browser and machine were measured; phones were not. Next action: confirm on a
phone and in Firefox and Safari when one is available.

**Graphics in the browser (FORK-082), 2026-11-15:** Tone Mapping, the Looks,
Auto Exposure and Baked Lighting now run in the browser, on by default in
desktop browsers and off by default on touch devices (no phone measured).
Bringing them up fixed four gaps that the first build, compiled with them off,
hid:
- the Graphics hotkeys and the bake's frame slice never ran, because the
  browser's `portStateFrame` stub skipped the native suspend-point frame they
  lived in; they now run from `portGraphicsFrame`;
- under the default 2x MSAA the grade's copy failed with
  `GL_INVALID_OPERATION` (WebGL resolves only between identical formats), so
  the scene went black;
- F11 belongs to the browser, so Compare defaults to F8 there;
- browsers that ran the first build saved both settings off, and desktop
  browsers drop that pair once.
The bake runs in 4 ms slices (4-7 s per level).

Evidence: private real-ROM captures, `bun run audit:graphics <rom> <out>
[origin] [cases]`, in headless Chrome on ANGLE D3D11 (RTX 3070):
- Vibrant, Noir and the build's defaults rendered graded on Dam, Surface and
  Facility, with the bake finished before control;
- F3 saved and F8 split the view;
- there were no WebGL or page errors;
- GL submit time rose by about 0.5-2 ms per frame at 1280x960.

Also passing: web typecheck, the 265 web tests, and the native settings,
state, ADS, trace, HUD and wardrobe tests.

Next action: measure Graphics on a phone (GPU time at full pixel density, the
bake's slices on a slower CPU) before turning it on for touch, and check
Safari and Firefox.

**Weapon strip icons in the browser, 2026-11-07:** The first launch with a
cartridge now prepares the weapon strip icons inside the game before the
title (FORK-019's in-process icon stage), as a seventh startup step, Preparing
weapon icons, with 0-38 progress; the cache persists in IndexedDB with the
saves but stays out of backups, and later launches skip the step. The startup
audits count seven steps. Evidence: a private actual-ROM Chrome audit
(`bun run audit:icon-stage <rom> <out> <origin>`; first launch 12.8-15.7 s of
icon stage, reload without it, icons in the first Dam mission), 222 web tests,
TypeScript, site verification and the startup, launcher, room, storage,
filesystem, touch and sampler audits. Next action: measure the step in Safari
and Firefox and on a phone; if it is too slow there, consider spreading alpha
recovery across frames.

**Start step after the icons, 2026-12-19:** After the icon stage the page
took its startup screen down in the frame the game reported Starting
GoldenEye, so the step was never painted and the icon stage audit, which
sampled the page every 50 ms, failed about half its runs. `engine.start()`
now keeps that step up until the title has drawn three frames
(`web/src/startup-wait.ts`), and the audit reads every change of the status
line with the game's frame count. Evidence: the audit failed on the old page
with 0 game frames under the step and passed ten runs in a row on the new
one; 312 web tests, TypeScript, the startup UI audit and the actual-ROM
startup audit pass (FORK-019).

**Audits past the icon stage, 2026-12-19:** Five private actual-ROM audits
(audio quality, audio transitions, hitches, mouse, Start) closed the
controls at frame 240, which a new profile reaches in the middle of the
icon stage; the page then showed Startup paused and its startup screen
covered Resume game, so each timed out. They now share
`web/tools/audit-startup.mjs`, which presses Resume startup and waits for
the stage to end, and the shared Dam navigation no longer takes the stage's
Dam for the mission. Evidence: all five failed before and passed twice in a
row after, and each still fails on a fault put into the page; the crosshair
and launcher audits passed unchanged; 312 web tests and TypeScript pass
(FORK-019).

**First weapon strip hitch, 2026-11-07:** On mobile web, the first mission
after the icons were prepared paused for a few hundred ms just as the strip
appeared: its two icon shaders were not in `tools/shaders_base.txt`, because
missions with text names never use them, so the browser compiled them
mid-frame. Both are now listed and compiled behind the startup screen.
Evidence: `bun run audit:strip-hitch <rom> <out> <origin> [cpu-throttle]`
(private, actual ROM, Chrome, fresh profile, 4x CPU throttle) served the
same build with only that file swapped. The frame where the player gets control
took 120 and 330 ms with the old list and 27 ms in both runs with the new one.
Unrelated 300-900 ms present stalls at random points mid-mission appear in
every configuration; the CPU profile (`MIDAS_PROFILE=1`) shows no script
running in them. `bun run audit:soak <rom> <out> <origin> [stages:frames:laps]`
is the browser's growth soak (FORK-055). A later recording over the fork's
own screens (FORK-057) found one more missing program, first used when
raising a gun to its sights, and added it. Next action: confirm on a phone.

**Game context menu, 2026-10-31:** Right-click still reaches the native main
menu's back action while the browser context menu is canceled on the game
stage and Files transfer targets. The surrounding page retains normal browser
menus. The actual-ROM Files audit checks canceled context-menu events on the
canvas and both targets, plus uncanceled events outside the game. The native
menu-pointer audit right-clicks from the mode menu back to Files and reopens
it, passing 34 cursor samples in Chromium. TypeScript, 176 web tests,
production site assembly and exact artifact verification pass.
Next action: verify the Pages build after publication.

**Recurring hitch investigation, 2026-10-31:** An isolated optimized Wasm/site
build and private scripted Chrome/Edge runs reproduced multi-second menu and
Dam stalls with audio queue underruns on an NVIDIA/ANGLE host. The new bounded
timing audit records RAF gaps, long tasks, selected WebGL calls, native hitch/
audio logs, Wasm memory, save syncs and audio render summaries without ROM or
raw audio data. A minimal-probe run also reproduced the stalls. Linear memory
stayed at 512 MiB; save syncs were outside the captured hitch windows. Native
timers often place the elapsed interval in SDL swap, sometimes in renderer idle;
this does not yet identify the browser/driver or scheduling root cause. The
[investigation](web_hitch_investigation.md) records counts, limits and private
trace locations. Next action: capture a short browser main/compositor/GPU trace
around a reproduced hitch and compare headed hardware behavior before changing
render or audio architecture. After syncing the later Files/context-menu change,
the combined optimized site and a short menu/Dam audit also pass; that brief run
does not replace the longer performance samples.

**Browser-wide hitch traces, 2026-10-31:** The private audit now optionally
streams browser-level Chrome CDP traces to ignored gzip files with timing-marked
menu and Dam phases, a 500 ms incident trigger, two-second aftermath, 60-second
search cap, and larger-buffer 30-second data-loss retry. ROM-free stream,
compression and timing alignment passed. On the same completed local runtime,
lossless NVIDIA/ANGLE headless traces captured 1.17 s menu and 1.03 s Dam gaps;
headed traces captured 3.18 s and 6.05 s. Both first Dam traces lost data and
were superseded by lossless retries; the first headless Dam search had no gap.
The headed Dam retry overlaps a 5.89 s browser-main task and 6.73 s native swap,
with audio queue exhaustion. Compositor/GPU tracks remained active with short
events. This is evidence for a presentation/scheduling investigation, not a
driver-root-cause finding. [The investigation](web_hitch_investigation.md)
records all limits and private paths. Next action: isolate the browser-main
task and SDL swap/yield interaction before attempting a runtime fix.
A final 10-second actual-ROM menu/Dam smoke on the completed runner exercised
the no-incident trace path without data loss; it found no qualifying gap in
that short window.

**Swap-yield and host triage, 2026-10-31:** The private audit now records an
optional SDL post-swap Asyncify-yield toggle, browser time origin, pointer-lock
errors and headed capture retries. Matched headed Chrome/Dam runs on the same
optimized NVIDIA/ANGLE build had 10 gaps ≥250 ms in 125 s with the default
yield (worst 8.00 s) and 9 in 122 s with it disabled (worst 2.96 s). Disabling
the yield moved long native intervals from swap to renderer idle but did not
eliminate freezes; this single pair cannot establish an improvement. Concurrent
one-second Windows counters found several multi-second gaps without sustained
CPU, disk, page-read, DPC or interrupt saturation, although available memory
was often below 1 GB. The user reported a coincident frozen Codex Desktop
spinner and game-audio glitch, which raises the priority of host/browser
presentation analysis. This session could not start Windows Performance
Recorder (`0xc5585011`, system profiling policy), so no ETW root-cause claim is
made. [The investigation](web_hitch_investigation.md) records timestamps,
counts, limits and local evidence. Next action: obtain a short elevated
CPU/GPU/desktop-composition/audio trace around an exactly marked synchronized
freeze, then decide whether a browser or host mitigation is justified.

**Synchronized Windows trace, 2026-10-31:** The user ran the WPR general,
GPU, desktop-composition and audio profiles from elevated PowerShell during a
headed Chrome/Dam audit and confirmed that the game and Codex Desktop spinner
froze together. A lossless browser trace marked a 2.0355-second Dam gap at
21:40:21.530 UTC on the same optimized NVIDIA/ANGLE build, without focus loss
or a long renderer-main task. ETW showed Chrome, Codex and DWM CPU activity
fall sharply while other system work continued; DWM-Core event volume also
collapsed for the gap, then recovered. Nearby counters showed about 2.35 GB
available memory and no sustained CPU/disk/paging saturation. This favors a
shared graphics presentation/composition stall for this incident, without
identifying its owner or proving a driver fault. [The investigation](web_hitch_investigation.md)
records the timing, private trace locations and ETW reader caveat. Next action:
inspect GPU queues, presents and wait chains in Windows Performance Analyzer,
then run a single-variable browser graphics-backend comparison if warranted.

**Graphics backend and mouse-motion triage, 2026-10-31:** The audit can now
select ANGLE/OpenGL or D3D11 in its temporary Chrome process and vary scripted
pointer-move steps, recording the requested setting and actual renderer. Four
headed Dam runs on the same optimized RTX 3070 build alternated OpenGL and
D3D11 for about a minute each. OpenGL had worst gaps of 0.93 and 0.25 s;
D3D11 had 7.19 and 5.04 s. The first D3D11 run lost pointer lock late, but
its first two gaps and the entire repeated D3D11 run preceded or avoided that
loss. A further 122.7-second OpenGL run had one 1.28-second Dam gap and native
audio queue-dry reports despite low paging/CPU nearby. The scripted runs
suggested a backend mitigation lead, later superseded by manual captures.
Its matched 122.0-second D3D11 run had five gaps
≥500 ms, worst 2.45 s, without focus loss or sustained paging/CPU pressure.
A D3D11 run with no scripted pointer motion still had four gaps ≥500 ms,
while 32 events per pass did not increase severity in a short sample. Mouse
motion is not required for these hitches; the manual captures below test
physical movement. Streaming ETW
event names show DWM drawing/presents nearly stopping while vertical sync
continued during the shared Chrome/Codex freeze. A read-only input-path review
found only per-tick scalar mouse accumulation and a bounded diagnostics ring;
it found no growing game-side mouse queue. [The investigation](web_hitch_investigation.md)
records counts, host limits and private evidence. Next action: inspect ETL
present queues/waits and test both backends under physical play before
recommending a browser workaround or changing the game renderer.

**Manual physical-mouse captures, 2026-10-31:** A private headed audit mode
records only 100 ms counts of locked mouse events, frame gaps, native timing
and host counters. A ROM-free count check and five-second actual-ROM smoke
passed. The user played roughly two minutes each on D3D11 and OpenGL,
reporting Codex Desktop freezes in both. D3D11 had four Dam gaps ≥500 ms,
worst 7.05 s; OpenGL also had four, worst 5.93 s. Both large D3D11 stops
coincided with Codex freezes. The first followed 183 mouse events in one
second, the second 67 (near the run median of 66); OpenGL's 5.93 s stop
followed 14 (below its median of 59). Native logs place the large intervals
in swap, while nearby host samples show no sustained CPU/disk/paging
saturation. The user's OpenGL Codex freezes affected more than one stop;
exact event pairing was not marked. OpenGL is not a reliable workaround for
normal play, and no mouse-count threshold or game-side growing queue was
found. [The investigation](web_hitch_investigation.md) records private paths,
focus caveats and timing. WPA 11.8 was installed locally, but a full export
of the existing roughly 1 GB ETL raised memory use enough that it was stopped;
the ETL remains intact. The short capture and lower Chrome-load comparison
below supersede that next action.

**Short synchronized OpenGL interval, 2026-10-31:** The user completed an
85-second manual OpenGL Dam run with a 45-second WPR recording. The worst Dam
gap was 543 ms, and the user noticed a Codex freeze but could not time it.
The ETL covers the game gap. Its 524 ms Chrome renderer main-thread wait
overlapped a browser long task, while DWM drawing and Dxg presents continued.
The host had about 1.25 GB available and elevated page reads nearby, unlike
the earlier multi-second freeze with about 2.35 GB available and negligible
paging. This shorter run does not reproduce the earlier presentation-collapse
signature or settle whether resource pressure contributes to it. The finalized
441 MiB ETL caused WPAExporter to exceed 2 GB working set, so it was stopped;
low-memory ETW readers completed. [The investigation](web_hitch_investigation.md)
records timing and private evidence.

**Background Chrome load comparison, 2026-10-31:** With the game and regular
Chrome windows closed, a five-minute ordinary Codex interval produced no
reported freeze; available RAM ranged 2.71–3.48 GB. Page reads briefly
spiked without a freeze, so paging alone is insufficient. The user then
played matched two-minute physical-mouse Dam runs on both hardware backends,
with the same build, canvas, probe settings and roughly 8,000 locked mouse
events per run. Both new runs had **zero** Dam gaps ≥100 ms and no perceived
game/Codex freeze. Earlier, with regular Chrome open, each backend had four
Dam gaps ≥500 ms, worst 7.05 s on D3D11 and 5.93 s on OpenGL. Median free
RAM during play rose from 1.61–1.90 GB to 2.73–2.75 GB; Chrome process count
fell from 48 to 23–25. The D3D11 closed run lost pointer lock for its final
13 seconds, but its first 107 seconds were clean; OpenGL briefly lost and
regained lock without a hitch. [The investigation](web_hitch_investigation.md)
has counts, audio and host caveats. Closing extra Chrome windows is a
reversible **mitigation lead**, not a proven fix or root cause. Next action:
observe a longer normal play session with those windows closed. If a
multi-second shared freeze recurs, capture a short synchronized WPR interval
under the lower load and use low-memory ETW readers to compare the present
and scheduler signature with the original trace.

**In-game hitch notice, 2026-10-31:** FORK-038 uses the existing player frame
monitor to show one brief warning during active play after a one-second gap or
two 500 ms gaps within a minute. It ignores page hiding, focus loss, pause and
initial play warmup, then shows at most once per page session. The wording
suggests closing extra tabs or apps as a possible mitigation without claiming
to measure memory or identify the cause. No extra frame loop or resource probe
is used. Web tests, typecheck, site assembly and exact artifact verification,
Prettier and repository standards checks pass. Next action:
observe whether the warning is useful in a longer normal play session.

**Absolute menu pointer, 2026-10-27:** Investigation reproduced the reported
drift: the inherited ignored-warp fallback accumulated physical deltas around
native menu snaps, leaving offsets up to 88 menu pixels until an edge sweep.
Free browser menus now take absolute physical coordinates on real motion or a
fresh click. Controller snaps remain virtual while the mouse is stationary;
first motion after focus reset is latched. The frontend skips its native warp
handoff only for free browser pointers. An ungranted legacy capture request
also stays absolute in menus, preserving saved preferences and the existing
captured-gameplay/native input paths. FORK-024 owns the change.

The ROM-free C policy regression runs in Pages CI. A private actual-ROM audit
observes a digest-matched native linker map without changing game state and
checks direct positioning/clicks throughout Files/mode/mission/difficulty/
briefing, the rightmost mission, native back/forward, resize, reentry, F2 and
fullscreen. Existing Files, Exit and crosshair audits drop their compensating
edge sweeps/offset loops. Earlier debug lock settings passed 32 baseline samples, as did
optimized Edge and Chrome at double pixel density with the alternate setting.
Captured gameplay preserves the measured 2.6-degree turn for the same input,
including across a deliberate 250 ms hitch, with no replay; Watch recapture and
diagnostic export pass. Direct slider dragging, backup/reload and native-cursor
Files import/export and Exit Game No/Yes, room return/warm resume and save
management restart pass. Native Start/HUD/ADS/upstream checks, 155 browser unit
tests, TypeScript, public allowlist/digest and standards checks pass. The Windows
build and both gallery passes reproduce all 107 images unchanged; freshness and
eight gallery workflow tests pass. Evidence: `build/web-menu-pointer`,
`build/menu-pointer-*`.
Next action: publish through main/CI/Pages and verify the live runtime identity.

**Restored Always health/armor default, 2026-10-27:** At the owner's request,
shared native/Wasm HUD defaults and the first-run INI writer again use
`always_health=1` (Health Display: Always) on all platforms. This supersedes the
temporary Automatic default in `2680157`. Explicit saved Automatic choices stay
intact; the browser bootstrap adds no override. HUD/ADS/upstream regressions,
Windows/optimized Wasm builds, 155 browser unit tests and type/site checks pass.
An isolated first-run Windows INI and HUD capture verify Always; actual web
import/restart retains an explicit Automatic choice. The two-pass gallery
reproduces all 107 images unchanged; freshness/integrity and eight gallery tests
pass. Evidence is `build/file-menu-*`, `build/web-files` and
`build_win/health-default-first-run-*`; next action: publish through main/CI/Pages.

**Status:** Desktop preview acceptance complete. Chrome/Edge and Linux Firefox
are tested; Safari remains experimental by the user's explicit decision. Final
controller-fallback publication and live-site acceptance are verified.

**Completion:** Mission/effect coverage, browser support matrix and performance
results are recorded. Optional icons/offline support and browser suspend points
have explicit implementation or deferral decisions.

**Starting paths:** Shared renderer/game code, browser launcher, local audit
tooling and `scripts/port/save_states.md` for snapshot design constraints.

**Evidence:** Windows WebKit (Playwright 1.64.1) exposes WebGL 2, Web Locks and
Pointer Lock and initializes the launcher/saves without a page error. This is
WebKit automation, not actual macOS Safari acceptance. Playwright Firefox fails
to launch on this Windows host with `spawn UNKNOWN`, as did the bundled full
Chromium earlier; installed Chrome/Edge work. An isolated Linux browser image
was tested instead: Firefox 157 initializes successfully under Xvfb with Mesa
llvmpipe and no page errors. Its headless Linux run had no WebGL 2 and showed the
intended graphics-availability error. The browser image is pinned to
`mcr.microsoft.com/playwright:v1.64.1-noble@sha256:d65108d1a8095d8b0c4a5e32bf1807a40a5ce90ff0c78473e1116b1c243235e8`.
The [compatibility notes](web_compatibility.md) now record the eight-mission
matrix, measured limits, tested environments and explicit feature deferrals.

**Session notes:**

- 2026-10-24: Firefox 157's full ROM-free launcher UX passes under Linux Xvfb
  after replacing a thrown Web Locks callback error with direct caller rejection;
  Gecko reported the throw globally despite the request promise's catch. Its
  real-ROM audit reaches normal Dam, creates campaign/profile/settings files and
  initializes the ROM-backed logo, but audio output is not yet demonstrated in
  the isolated Linux environment. Continue investigating the sound backend.
- 2026-10-24: Windows WebKit's full ROM-free launcher UX passes after adding an
  IndexedDB byte fallback for backends that cannot prepare Blob/File storage.
  Blob remains the preferred original-ROM representation. Only clone/unsupported/
  unknown preparation errors retry as bytes; quota/permission/abort failures
  remain failures. The fallback snapshots the immutable original Blob, uses the
  same schema-1 row key and reconstructs a Blob on recall. Browser integration
  verifies original bytes after immediate working-buffer mutation and reload.
  This is compatible with existing Blob rows and needs no destructive migration.
  Actual WebKit ROM/gameplay acceptance is next; real macOS Safari is unverified.
- 2026-10-24: an explicit PulseAudio Unix socket/null sink resolved the isolated
  Firefox host-audio limitation. The standalone oscillator and then the complete
  actual-ROM launcher audit passed: normal Dam, audio, capture/focus/watch,
  profile/settings/campaign durability, backups and ROM recall/removal. Its
  analyser measured peak 0.113 with a running AudioContext. WebKit's actual ROM
  cache now works, but missing Gamepad API support exposed a real early return
  before the keyboard/console event watch was installed. A web-only fallback is
  implemented; optimized build, negative gamepad-path audit and native gallery
  verification are in progress. Native gamepad-init behavior remains unchanged.
- 2026-10-24: added a private stage-query whitelist and mission audit. The first
  Edge sweep passed Dam, Facility, Surface 2, Jungle, Frigate, Caverns, Cradle and
  Egypt for spawning, short movement, ADS, firing, continued graphics and audio,
  without shader/GL/runtime errors. Reviewed representative scenes, ADS and fired
  weapon images. Samples ran roughly 49–60 graphics tasks per second, 19–31 s to
  stable gameplay, and 730726400-byte linear capacity throughout. These are short
  local SwiftShader observations, not completed missions or resident-memory/
  hardware benchmarks. Evidence remains private under `build/web-compat`.
- 2026-10-24 final local acceptance: the optimized gamepad fallback passes all
  272 strict callback checks. With the Gamepad API deliberately removed, Edge's
  full actual-ROM audit observes the fallback log and passes native profile/
  settings edits, audio, capture/focus/watch, durable saves, backups and ROM
  recall/removal. Firefox repeats its full real-ROM audit on this build through
  the checked-in audio/container helpers. Native ADS/wardrobe/HUD/state/image-bank/
  collision checks pass. Both native gallery passes reproduce all views/icons
  with zero changed image cells; freshness/integrity and eight gallery tests pass.
  WebKit now accepts native profile/settings input, confirming the input repair,
  but its Windows runner lacks Web Audio and cannot complete capture recovery.
  It is not advertised as accepted gameplay. The user explicitly chose to keep
  actual Safari experimental. About/build chrome and the root README link the
  browser preview and compatibility notes. Icons, offline support, suspend points
  and threading remain explicitly deferred as documented; no new scope is implied.
- 2026-10-24 publication acceptance: compatibility commit `2c890b2` passed Pages
  run `40148810530`, Windows builds/provenance `40148810523` and Bright Builds
  `40148810562`. The live manifest identifies clean commit
  `2c890b2445ba357231f126bf594a3ac0fae3b542`, runtime `6521ef4a7a8c672b`, and GitHub
  Actions provenance. With Gamepad API support deliberately removed, the actual
  published site passes the complete real-ROM launch/audio/capture/focus/watch/
  campaign/profile/settings/backup/ROM-recall-and-removal audit without page
  errors or uploads. Private evidence is in `build/web-ui/final-published`.

**2026-10-25 audio continuity follow-up:** The upstream 1.0.2b merge reduced
SDL's device period from 512 to 256 samples. At Chrome's 48 kHz Web Audio rate,
that leaves only 5.3 ms for a main-thread ScriptProcessor callback. Nonzero
callback/analyser output had hidden render-thread discontinuities. A private
AudioWorklet capture measured 34 jumps above 0.15 over 12 seconds, all on
128-sample render boundaries. The pre-merge build and browser-only 512-sample
restoration have zero such jumps. The final Chrome capture has no silent gaps;
Edge has two isolated 128-sample silent quanta (2.7 ms each) and zero large
sample jumps. Both browsers pass Watch and pause/resume audio checks, with
exactly silent paused output. Native audio retains upstream's 256-sample period.
The quality audit writes private WAV/JSON/log evidence under `build/web-audio`;
its continuity-metric tests run in the web unit suite (130 tests pass).
The Watch audit explicitly checks native control state and holds P across an
input poll; a zero-duration synthetic tap can otherwise miss the native input.
Optimized Wasm and native Windows builds pass. Two independent gallery passes
change zero image cells. This fixes browser scheduling tolerance without
changing mixer synthesis, campaign storage or input policy.

**2026-11-02 transition audio stalls:** The user reported audio glitches at
screen transitions and Dam's start. A new real-ROM audit recording the output from
the menus into Dam found exact 1024-sample replays inside main-thread long tasks:
80–91 ms during Dam's 97–99 ms load and 37–40 ms during a 52 ms menu task.
FORK-041 moves playback to an AudioWorklet queue at 22,050 Hz, 80 ms deep in
gameplay and 200 ms elsewhere, fading on underrun. Chrome and Edge now have zero
replays and hard gaps; forced 60 and 150 ms stalls produce no fault and a 600 ms
stall gives a faded 372–398 ms gap, where the old build replayed for 587 ms. The
quality audit passes in Chrome and Edge. Linux Firefox and Linux WebKit pass as
recorded in FORK-041. Private evidence is under `build/web-audio-stall`.
`room-exit-audit` had failed since the Files transfer column moved, because it
clicked Options at Exit Game's old position; the product's exit path was fine.
With current coordinates it passes in Chrome and Edge, and in Chrome with reduced
motion: 0.56 output peak before exit, exactly zero in the room. Next action:
confirm the audio by ear on the Pages build.

**2026-11-02 stray firing polygons:** The user reported flat polygons flashing
across the screen in Dam. Scripted walking never showed them; a hindsight capture
(press F8 after the glitch) caught them on the user's first tries, and they then
reproduced by firing at the captured position. A WebGL draw trace showed a tiny
object straddling the camera plane, and logging identified NaN casings. FORK-042
records the cause, a Clang-folded `frac * 0.0f`, and the fix: 6 large flashes in
11,887 frames before, none in 14,623 after, and none in 8,992 native frames. Depth
clamp and mipmap experiments were ruled out. Private evidence is under
`build/web-render-flash`. The 21 other Clang uninitialized-variable warnings were then
reviewed, with verdicts in FORK-042: none needs a change. Next action: confirm the fix
by eye on the Pages build.

**2026-12-19 flash audit repaired:** `render-flash-audit.mjs` had not got past
startup since the icon stage of 2026-11-07: it closed the controls while that
stage still ran, which pauses the start, and clicked a Resume game button the
startup screen covers. It now presses the page's Resume startup and waits for
the startup screen to come down. Its scenario also ran the PP7 dry after a
minute and judged Bond's slaps, which today's window-filling picture measures
at up to 161 cells against the limit of 100; it now fires with infinite ammo
for the whole run and fails a run with too few flashes. Four runs in a row
passed (largest 48 cells), and it failed with the casing fault put back (1,900
cells). FORK-042 has the figures. The other audits with that start were
repaired the same day ("Audits past the icon stage" in this block).

**2026-10-25 mouse snap investigation:** The user reports intermittent jumps
during normal keyboard/mouse play without a capture/focus transition. Measured
40 browser movement counts turn Bond about 2.6 degrees both normally and across
a deliberately blocked 250 ms main thread, including an eight-tick catch-up.
Native latch/accumulator inspection finds no duplicate application in that
case. The exact physical-mouse incident remains unconfirmed.

A concrete platform mismatch is corrected: the SDL path's native raw-input
hints did not request browser `unadjustedMovement`. Capture now requests it,
retries compatible capture only for `NotSupportedError`, preserves terminal
permission errors and ignores intermediate error events until the owned
request settles. No clamp, smoothing or altered mouse sensitivity is added.
F2 offers a bounded, session-only mouse diagnostic JSON with arrival/event
times, deltas, heading, frame gaps, scaling, request mode and runtime identity;
frame history freezes on pause. The recorder uses preallocated motion storage
and samples frames at most about 60 Hz. Source ownership is FORK-024.
Unit tests and a real-ROM hitch/Watch/diagnostic-export audit cover the change;
browser captures remain private under `build/web-mouse`. Physical reproduction
with a trace is the next step if raw input does not resolve the reported snap.
Local acceptance: TypeScript, 137 unit tests, exact public-artifact verification
and standards checks pass. Chrome 155 and Edge 156 pass raw capture, simultaneous
keyboard movement/known mouse input, hitch conservation, no delayed replay,
Watch recapture and bounded report export. Edge also passes forced unsupported
raw fallback. Narrow toolbar bounds pass at 390 px; Chrome's separate real
focus/Escape and cutscene-to-control regression passes. No native/render input
changes are made; the existing gallery remains fresh.

**2026-11-06 iOS background audio follow-up:** The owner reported game audio
1–2 s behind every action on iPhone and iPad after backgrounding; only quitting
the browser recovered it. FORK-041 now builds a new AudioContext and processor
on the first gesture after the page was hidden or WebKit interrupted the
context, and logs the old context's latency and queued frames. Unit tests and a
local real-ROM Chrome hide/resume check pass, with audio continuing through the
new context; physical iOS confirmation is pending.

**Next action:** Preserve the published storage/deployment contracts and use
the render-thread quality audit for future audio changes. Future
macOS Safari/hardware-GPU/full-mission testing and optional enhancements require
separate follow-up scope; the accepted desktop preview milestones are complete.

## WEB-007 | 2026-10-24 | Immersive viewport and controls

**Status:** Complete and published in the desktop preview. The full-viewport
room replaces the initial visible launcher; F2 retains access to its controls.

**Completion:** Full-viewport entrypoint, retained controls on F2, Alt+Enter,
stable game canvas and tested transition decisions.

**2026-10-25 fullscreen cleanup:** Removed the upper-right Exit fullscreen
overlay button and its unused styles. Alt+Enter and browser Escape behavior
remain the exit routes; the retained launcher still offers Fullscreen. The
launcher UI audit now verifies the overlay is absent and exits with Alt+Enter.

**Evidence:** [Room plan](web_room_plan.md) records realistic props, returning
power-switch interaction, vertical turntable spin and P retaining the watch.
AGENTS routes later sessions here; the chrome exception is documented.
`web/src/app.tsx` retains the Solid shell/game canvas and adds F2 controls,
Alt+Enter fullscreen and post-interaction hints. `web/src/room/flow.ts` has six
pure transition tests; all 73 package tests and strict TypeScript pass.
Edge/Chrome ROM-free room audits cover viewport, physical cartridge hover/click,
keyboard selection, invalid ROM, stable canvas through F2, fullscreen, portrait,
reduced motion and graphics-context fallback. The production project prefix
works. Existing Edge launcher UX and actual-ROM Dam/save regressions pass with
F2 entry. Opening controls pauses/releases gameplay; closing requires Resume.

**Next action:** Preserve these canvas/storage boundaries in future room work.
WEB-010 records the final publication and update-preservation evidence.

**Framing refinement:** `presentation.ts` now fits the actual native framebuffer
to a centered black game stage in viewport, controls and fullscreen. Resizing
does not alter the buffer or mouse-coordinate bounds. DOM/native-game audits
cover wide and portrait windows, fullscreen and F2 toggles. The canvas is removed
from layout flow and size writes are deferred/deduplicated after WebKit exposed
resize-observer feedback in the initial implementation.

**2026-11-11 stage-filling framebuffer:** Reported regression: the game no
longer covered the browser window, and on a phone it stopped filling the screen
after rotation. A Playwright probe of the assembled 2026-11-09 site with the
real ROM measured the causes. Desktop Chrome kept a stale framebuffer after
resizing (1280x720 window, 1024x700 framebuffer, 1053x720 canvas with side
bars), because SDL's resizable window read the CSS size that `presentation.ts`
derived from the framebuffer's own aspect. A 844x390 DPR-3 phone rendered
2080x1170 (16:9) into a 693x390 box, and portrait showed a 390x219 strip. The
page now asks the game for a stage-sized framebuffer (`portWebResizeFramebuffer`,
FORK-025) at full DPR for touch and CSS pixels for a mouse, at least 4:3 wide
because taller framebuffers stretch the game's screens; every browser window is
non-resizable for SDL. `touch-game-audit.mjs` checks the framebuffer fills
the stage at start, in portrait and at tablet size.

**2026-11-29 rotation on a tablet:** Reported by the owner on mobile web: after
turning the device the canvas no longer filled the screen and stayed smaller.
Measured on the owner's iPad (iPadOS 27.2.1, Chrome 158) through a LAN preview
with a diagnostics script: after a turn to landscape Chrome keeps the page laid
out at its portrait size, 820x1042 in a window 1180 wide with 682 visible, and
only `outerWidth` and `visualViewport.height` report the truth. A first fix
that day (stage as the browser's fixed box) rested on a guess that emulation
could not test, did not help on the iPad and was not pushed. In touch play the
stage now takes `visualViewport`'s box, and the page widens itself to
`outerWidth` when the layout is narrower than the window, keeping only as much
as becomes visible (FORK-025, FORK-028). With that build the iPad gave a
1180x682 stage and a 2360x1364 framebuffer in landscape and 820x1042 upright
again, and the owner confirmed it. The corner clearance now also measures again
when the overlay or canvas box changes. New ROM-free `bun run test:stage` (in
the Pages workflow) and the extended real-ROM `touch-game-audit.mjs` cover
turns both ways, turns without events, a browser-bar height change, fullscreen
and a model of the iPad's state; they pass in Edge on Windows at phone and
tablet size with `test:touch`, `test:launcher`, `test:room`, `test:startup`,
the typecheck and 280 unit tests. Not checked: Safari on an iPad or iPhone,
Android, a Home Screen launch, a phone. The stage fix was published from
c5d4f5d3 (a94e379f failed the Pages build in the new audit's fullscreen step).
A follow-up the same day gave the room, the startup screen, modal dialogs, the
hint and the phone-keyboard button the same visible box, counts the widening
trial in frames so a game stall cannot end it, and fixed a measuring race in
the real-ROM audit's new steps. On the iPad the room and the startup screen
then read 1180x682 in landscape and the owner confirmed they fit; a dialog was
not opened there. That follow-up was never published: ebaa4f04 failed the
Pages build in `test:stage` (a 60-frame trial where CI draws under two frames
a second) and 308b88bd in `test:room` (the touch ROM dialog outside a 390x844
window). On 2026-11-30 the page was made to step in only where the browser's
layout is wrong: the box is published only when it differs from the browser's
own fixed box, and the page is widened only under a layout taller than the
whole window (1042 against 820 on the iPad). `test:stage` now also requires a
normally laid-out window to get neither. With that build, in Edge on Windows:
`test:stage`, `test:room`, `test:launcher`, `test:startup`, `test:touch`, the
real-ROM audit 5 runs of 5 (3 phone, 2 tablet), the typecheck and 284 unit
tests pass. The owner deferred an iPad check of this build, so on the device
it rests on the earlier readings.

**Next action:** After the Pages publication, turn the iPad both ways in play
and in the room in Chrome (the 2026-11-30 conditions have not run on it) and
open the ROM dialog in landscape; then turn an iPhone and an Android
phone both ways in play and in the room, in Safari and from a Home Screen
launch, and confirm the picture and the room fill the screen with the controls
in their corners.

**2026-11-15 safe-area text inset:** Reported on an iPhone: with show_fps on, the
counter was cut off in the top-left corner under the notch/rounded corner. The
canvas keeps filling the stage. `safe-area.ts` sends the safe-area insets'
share of the canvas to `portWebSetSafeArea`, and the FPS counter moves in by
that much (FORK-025). Bun tests, the typecheck and `web_build.py video` pass;
a device check is still open.

**2026-11-15 Debug Position:** the new in-game Debug Position readout
(FORK-084) and the `show_input` row start no nearer the edge than the same
inset. In a wide frame the readout already starts past it and stays put.
`web_build.py video` compiles it; not seen on a device.

Follow-up the same day: the moved counter overlapped the mission timer. The
top-left text now shares one layout (FORK-015): counter, clock and console
notices take the inset together, and subtitles, objective alerts and debug
readouts stack below. Native captures with a simulated inset (`GE_HUD_SAFE`)
show no overlaps.

**Next action:** On a physical iPhone, in landscape both ways and in portrait,
confirm the counter, the mission timer and the Debug Position readout clear
the notch and the rounded corners.

## WEB-008 | 2026-10-24 | Room scene and assets

**Rendering performance, 2026-11-04:** the owner reported laggy idle frames and a
stuttering TV zoom. The CRT texture switches to raw sRGB bytes decoded in its
shader, because Chrome/ANGLE sRGB canvas uploads cost about 5 ms of GPU each. It repaints
only when its content key changes. The idle/preparing cap rises from 30 to a
deadline-paced 60 fps, programs compile asynchronously before the first frame,
and artwork decodes before upload. The new `room-benchmark.mjs` (headed Chrome,
RTX 3070 Laptop, three runs) measured idle 24-28 to 60 fps, p95 frames 36.7 to 16.8
ms and GPU time 6.7 to 2.6 ms. Warm-cache insertion went from 23 to 51 fps.
Cold-cache insertion/flight remains limited by native shader preparation (about
87 synchronous links over about 7 s), improving only from about 9-15 to 13-25 fps.
TypeScript, 200 Bun tests, assembly/allowlist, Chrome ROM-free room and actual-ROM
handoff/exit audits pass. Reports: ignored `build/web-room/benchmark`.
Next action (done below): move the browser shader prewarm to KHR_parallel_shader_compile, so
cold-cache preparation no longer blocks the cinematic. That is a native/gallery-input change.

**Parallel shader preparation, 2026-11-04:** `portWebPrepareShaders` now issues
listed programs without status queries through `KHR_parallel_shader_compile`,
eight at a time. It polls `GL_COMPLETION_STATUS_KHR` between yields and finishes
only completed programs, in slices of about 8 ms (FORK-025). Issuing all 87 at
once was tried first and left 130-490 ms blocks, because the room's frames queued
behind the work in Chrome's GPU process. Same-host `room-benchmark.mjs`: cold
insertion 13 → 48 fps, powering 22 → 60 fps, flight 12 → 150 fps, cold
select-to-handoff 8.0 → 3.1 s, preparation about 7.1 → 1.3-1.5 s. Startup,
room-game and room-exit audits pass in Chrome; the gallery reproduces unchanged.
Next action: confirm Firefox/Safari behavior (sequential fallback without the
extension) during a later publication check.

**Controller plug refinement, 2026-10-25:** `controller-plug.ts` replaces the
undersized/off-center cylinder with a rounded shell seated on the licensed
console's measured player-one socket center, face plane and rim radius. Adds a
sculpted thumb recess and smaller rounded gray cable collar before the black
strain relief, using the owner's photo as a shape reference without bundling it.
The controller cable exits along the plug axis before bending to the floor.
The pinned licensed GLBs remain unchanged. Actual-model rim/geometry regressions
pass, and neutral-light front/side plus powered/unpowered room closeups are
reviewed locally. TypeScript, 146 unit tests, production assembly/allowlist and
Edge room interaction/responsive/framing/reduced-motion/context-loss checks pass.
Native/gallery inputs are unchanged; gallery freshness verification passes.
Next action: preserve the measured fit and normal Pages publication gates;
evidence stays private under `build/web-room/plug-detail` and `console-details`.

**Console front details, 2026-10-25:** `console.ts` moves the powered red LED
from player one's socket to the front center, between the sockets. Adds an
original gray cylindrical plug with black strain relief; the controller cable
starts at the same model-local exit transformed into the room. Other cable
curves, switch interaction and power lifecycle remain intact. The licensed GLBs
and their hashes are unchanged; `MODELS.md` records the runtime additions.
TypeScript, 144 unit tests and production assembly/allowlist pass. Edge powered/
unpowered closeups confirm LED position and a continuous plug/cable connection
(`build/web-room/console-details`). The Edge room interaction, responsive,
reduced-motion, framing and context-loss fallback audit passes. Next action:
preserve the licensed props and normal publication gates.

**Status:** Published baseline complete; the requested licensed console/controller
replacements are implemented and visually verified locally. Publication is WEB-010.

**Requested refinement:** `codex/room-models-and-framing` vendors Swayne's CC BY
4.0 console and Marshle's CC BY 4.0 controller. `MODELS.md` records pinned public
redistributions, original attribution, source/output hashes and modifications.
The deterministic preparation script keeps only the console, isolates its actual
power switch, preserves normalized vertex colors and packages the controller's
unchanged mesh/normals/UVs/PNG. Regeneration twice reproduces the same outputs:
203,896-byte console and 1,204,348-byte controller. These supersede the procedural
console/controller and ship no unrelated cartridge. Runtime cable/LED details
are refined by the follow-up above.
Final room/returning/insertion captures were reviewed in `build/web-room/framing-*`.

**Completion:** Visually reviewed room/CRT/console/cartridge, hover/click targets,
candidate asset inspection and attribution with explicit stand-in tracking.

**Evidence:** Candidate links/licenses are in the room plan. The console's official
download endpoint requires authentication (HTTP 401); the TV has a public GLB.
The inspected TV is only 100 triangles with plain materials and does not supply
the requested realistic CRT. Its 9,292-byte local GLB/hash and candidate licenses
are recorded in `web/src/room/README.md`; neither candidate is shipped.
Landscape, portrait, insertion, flight and inserted-cartridge captures were
visually reviewed under `build/web-room`. The user's subsequent explicit request
replaces the text-only label with their supplied 1000x1000 AVIF. Its unchanged
68,421 bytes, SHA-256, label UV rectangle and separate artwork notice are in
`web/src/room/ARTWORK.md`. Build verification checks the exact public image.

**Next action:** Preserve the licensed-model/asset provenance. The authenticated
candidate remains an optional future replacement, not a preview dependency.

**Continuation:** The first desktop preview shipped refined original procedural props.
The completed pass adds shaped console/cartridge bodies, detailed controls,
glass/screen effects and room materials, reviewed in the complete insertion/TV
sequence. This is an original reconstruction, not the Joseph Rohm candidate.
The refined modules replace `props.ts` with shaped console/cartridge shells,
recessed ports/vents/switches, a three-prong controller, curved physical CRT glass,
native screen shaders and deterministic surface grain/reflection lighting.
The supplied label remains unchanged. Windows WebKit's AVIF decoder failure
motivated a lossless PNG retry: 588,603 bytes, identical decoded RGBA data,
separately hashed/allowlisted and documented in ARTWORK.md. Neither earlier
candidate, ROM-extracted assets nor local diagnostic captures were shipped.

## WEB-009 | 2026-10-24 | Cartridge onboarding and game handoff

**Faster room transitions, 2026-10-29:** Accepted timings are 0.9 seconds for
insertion, 0.3 for power-on, 1.3 for TV flight and 1.5 for return. The return
camera derives its travel time from the shared phase duration after the existing
0.3-second crossfade hold, so it reaches its starting pose before interaction
resumes. Slow idle rotation, easing, reduced motion and readiness gating are
preserved. Validation: 167 Bun tests, TypeScript, scoped Prettier, production
assembly and exact public-artifact verification pass. Edge ROM-free room checks
and actual-ROM entry/Exit Game audits pass normal and reduced motion, physical
warm power resume, stable canvas and exact saves with the existing local optimized
runtime. Native/gallery inputs are unchanged and gallery verification passes.
Private evidence: `build/web-room/faster-timings-*`. No known blockers.
Next action: deliver on main and check the clean Pages build/publication.

**Status:** Desktop interaction/handoff acceptance complete. Edge, Chrome and
Linux Firefox pass; published-site acceptance is recorded in WEB-010.

**Requested refinement:** Background dragging now pivots the floating cartridge,
with bounded pitch, pointer capture/cancellation and suppression of the release
click. Direct cartridge selection remains intact; a browser regression ends a
background drag over the cartridge without opening its dialog. Insertion eases
manual tilt/yaw into alignment; returning users still click the physical switch.
The camera endpoint now derives from the screen dimensions, aspect and field of
view. Four unit-tested ratios and actual production-scene landscape/portrait
captures contain every screen corner, with one axis flush and no overshoot.
The actual-ROM audit checks projected corners before GPU teardown, then normal
Dam/audio/P watch/focus/capture, native canvas sizing, reload and switch startup.
Evidence: `framing-final-game`, `framing-final-ui` and `framing-firefox-game`.
Chrome also passes actual reduced-motion handoff/reload/power startup with the
licensed props and native sizing checks in `framing-reduced-game`.

**Exit/startup follow-up, 2026-10-25:** Implemented directly on `main`. Native
Files-screen Exit Game now pauses the live browser instance, releases input and
audio, flushes saves and reverses the camera/power sequence into the room. The
paused game remains visible while room assets reconstruct; a crossfade precedes
retreat. The inserted cartridge and physical power switch resume the same native
instance, without a second `main` call or replacement canvas, and handoff waits
for new graphics tasks. The save-writer lock stays held. Native desktop quit is
unchanged. Reduced motion uses the short fade route.

Fresh page loads auto-start a validated remembered ROM after engine readiness,
without loading the room or prop GLBs. Explicit exit stays in the room. F2 and
**Restart to manage saves** retain pre-start backup restoration: the latter
flushes and reloads into `?controls=1`, holding startup until Play or closing
controls. The query is removed when controls close. `session.ts` tests entry
decisions; 112 unit tests and strict TypeScript pass. Edge and isolated Linux
Firefox pass actual native No/Yes, reverse transition, paused frames, silent
audio, released input, physical warm power resume, repeated exit, stable saves
and management restart. Chrome passes that cycle with reduced motion. The full Edge launcher actual-ROM audit also passes
Dam/audio/capture/watch/focus, campaign/profile/settings reload, actual backup
restore and remembered-ROM removal. Evidence: `lifecycle-game`,
`lifecycle-saves-fixed`, `exit-final-edge`, `exit-firefox` and `exit-reduced-chrome`.

The optimized Wasm and all 272 strict callback compilations pass. The native
gallery's two independent capture passes reproduce all views/icons with zero
changed image cells; source fingerprint/HTML are refreshed, verify and eight
gallery tests pass. Desktop game rendering is unchanged. Publication acceptance
is recorded in WEB-010; earlier fresh cached-cartridge power requirements below
are historical and are superseded by this follow-up.

**Completion:** First/repeat ROM flows, insertion/power/flight, loading/errors and
actual-game handoff with audio, capture/watch and durable saves.

**Evidence:** Existing ROM/storage/game interfaces are accepted in WEB-003/004.
The private `web/tools/room-game-audit.mjs` passes first selection, eased insertion,
power/TV flight, stable game-canvas handoff, actual native startup and nonzero
audio after a menu gesture, identical save files after reload, an already-inserted
returning cartridge and startup through the physical power-switch raycast target.
No page errors or non-GET requests occurred. The room RAF/resources are disposed
after the game's first graphics tasks. Private evidence is `build/web-room/game`;
the retained launcher's full normal Dam/save audit is `build/web-room/shell-game`.
The final-artwork flow also passed against the production prefix in
`build/web-room/game-final`, and its inserted-cartridge screenshot was reviewed.
One initial audit incorrectly paused via F2 before waiting for native frame 240;
the audit now waits for startup frames before opening controls. That test failure
was not evidence of an engine startup failure.

**Next action:** Preserve the verified handoff/storage/capture contracts; use
the private cinematic/gameplay audits for future changes.

**Continuation acceptance:** Edge and Chrome and isolated Linux Firefox passed
actual-ROM selection/insertion/flight/audio, unchanged reloaded save files and
the physical returning power switch. The room WebGL context is confirmed lost
after handoff and the game canvas remains the same node. Edge additionally
passed normal-menu Dam movement, P watch, focus freeze/recovery and capture after
the cinematic; Chrome passed the actual reduced-motion/fade route. Evidence is
in `build/web-room/polish-*-game`, `final-edge-game` and `final-reduced-game`.
The gameplay audit samples sound before deliberately pausing; its earlier
post-pause sample correctly saw a suspended context and was fixed in the audit.
Future runs can enable `MIDAS_ROOM_GAMEPLAY=1` or `MIDAS_REDUCED_MOTION=1`.

## WEB-010 | 2026-10-24 | Immersive compatibility and publication

**Parallel shader preparation acceptance, 2026-11-04:** The WEB-008 parallel
prewarm passes the actual-ROM Chrome `startup-audit.mjs`, `room-game-audit.mjs`
and `room-exit-audit.mjs` locally. The startup audit now holds the zero-ms
preparation yields until the TV is fitted, then delays them 400 ms. Its old
80 ms per yield no longer outlasted the cinematic. Evidence:
`build/web-startup/parallel-audit`, `build/web-room/{game,exit}-parallel`.
Not yet published; Firefox/Safari unmeasured. Next action: normal Pages
publication gates after push.

**Startup stage track, 2026-11-04:** The owner asked for a secondary bar that
tracks the whole startup. Instead of an invented weighted percentage, a
six-segment stage row (Saves, Download, Runtime, Cartridge, Graphics, Start)
sits under the stage gauge on the TV, the startup screen and the launcher bar
(FORK-025). `startup-ui-audit.mjs` (2/6, 3/6, cleared) and the actual-ROM
`startup-audit.mjs` (stage 3, viewport fit) pass in Chrome, as does
`launcher-ui-audit.mjs`. Evidence: `build/web-startup/{ui-stages,stages-audit,stage-shots}`.
Next action: publication gates with the parallel shader change.

**Shared crosshair-size control, 2026-10-26:** Gameplay > HUD and the watch HUD
page gain a 10%-200% always-on crosshair size slider with a live vector preview.
Both menus label it **Always Crosshair Size** to make its scope explicit, with
space reserved for the longer label. The browser audit uses the updated track
coordinates; its formatting and syntax checks pass. Native ADS/HUD regressions
and main-menu/watch layout captures pass for this label refinement.
The default 100% preserves current sizing. The shared C implementation composes
with HUD Scale and wide/split viewports, preserves the scope/aim/cursor sizes,
and saves through the existing INI/backup path without changing storage IDs.
Windows, Linux i386 and optimized Wasm builds pass, along with native ADS/HUD/
Start/upstream checks, browser type checking, 152 unit tests and exact public
artifact verification. Native menu/watch/gameplay captures review the minimum,
default, maximum and custom colour/High HUD Scale. The final two-pass gallery
reproduces all 107 PNGs unchanged. A private real-ROM browser audit exercises
pointer input and save export/reload with read-only virtual-cursor observation.
Edge's real-ROM acceptance passes pointer drag through 100%/200%/10%, live
preview captures, backup export and remembered-ROM reload with 10% retained.
Synthetic frontend keyboard presses were not reliably observed; stepping/clamps
are covered by native value regressions rather than claimed as hardware UI tests.
Next action: deliver on main and check release/Pages workflows.
Evidence remains under `build/crosshair-size`
and `build_win/sight-audit-*`; storage identifiers and Safari's experimental
status are unchanged.

**Reference-audit cleanup, 2026-10-26:** Browser package/plugin and controller
generator labels now use Iron Sights. The licensed controller is regenerated
from the same pinned sources; only generator metadata changes, with unchanged
geometry/texture/attribution and an updated allowlist/digest table. README media
uses an Iron Sights filename. Native Linux/Deck players now use `IronSights`
alongside Windows `IronSights.exe`; the deployed Wasm artifact names and browser
storage/backup contracts stay stable. This supersedes the earlier Linux filename
decision below. The optional native launcher, AI linter and Natalya rig now find
current builds; the Deck launcher is a separately checked-in shell file.
Windows, Linux i386 and optimized Wasm builds pass; the deployed Wasm filenames
remain unchanged. All 148 browser tests, type checking and exact public allowlist/
digest checks pass. Edge room and startup audits pass, including prop loading,
portrait/reduced-motion/failure paths and room handoff. Native launcher discovery,
seven shell subprocess cases, five distribution tests and native Start/upstream
checks pass. The current Windows ZIP's executable/help/checksums verify. Both
independent gallery passes reproduce all 107 images byte-for-byte; native/room
visual review and eight gallery workflow tests pass. Next action: deliver through
main and verify CI/Pages. Application icon redesign is deferred; Safari stays
experimental. Diagnostics are private under `build/reference-cleanup`,
`build/web-room/audit` and `build_win/hand-gallery-sa3sq9ti`.

**Windows filename and remaining branding, 2026-10-26:** Windows CMake output,
packaging/attestation, first-launch worker/crash reporting, audit/icon/shader/gallery
tools and current instructions now use `IronSights.exe`. The `ge` target, Linux/
Wasm artifacts and browser storage identities stay stable. Credits now lead with
Iron Sights and explicitly retain the Project Midas fork attribution alongside
all original contributors/artwork/testers. Prototype/support/contribution headings
use Iron Sights. Native Windows/optimized Wasm builds, 146 browser tests, type/site
checks and Edge startup recovery pass. Five distribution tests reject a stale
old executable; the actual local ZIP's name, instructions and all checksums pass.
The renamed native helper prepares 35 images; the two-pass gallery reproduces
all 107 images unchanged. Credits fit with original/enhanced fonts; native Start/
HUD/upstream and eight gallery workflow checks pass. Evidence is private under
`build/ironsights-exe*` and `build_win/font-audit-Credits-*`.
Next action: deliver through main and verify the Windows release/attestation and
Pages workflows. Actual Safari remains experimental.

**Iron Sights rename and Classic navigation, 2026-10-26:** The accepted identity
is Iron Sights, a fork of Project Midas, at `pRizz/Iron-Sights` and
`https://prizz.github.io/Iron-Sights/`. Visible browser/native startup/About/window/
icon-preparation branding, metadata, source/release links, ZIP names, docs,
repo-specific badges and CI project-path checks use the new identity. Historical
engine artifact/target names stay stable. The deployed ROM database, remember
preference, user-files mount/lock and backup codec identities stay unchanged;
the Pages origin also stays unchanged, requiring no migration layer. The private
real-ROM rename audit passes exact campaign/settings exports across the old/new
paths, old-format backup restore, ROM recall and automatic startup at the new
path. Classic is now beside Video and Audio in the Audio Visual hub; Windows UI
review verifies entry/back and Video 2/2 without its former Classic tab.
Windows/optimized Wasm builds, type checking, 146 browser tests, native Start/HUD/
ADS/upstream checks, five distribution tests, site policy verification and Edge
launcher/startup checks pass. The two-pass gallery reproduces all 107 images
unchanged; only its title/fingerprint change. Evidence is private under
`build/iron-sights` and `build_win/iron-sights-menu-audit`.
The GitHub rename retains repository identity `R_kgDOVO_XrA`; its homepage and
workflow-based Pages configuration now use the new URL with HTTPS enforced.
Next action: push main and verify CI/Pages at the new URL. Actual Safari remains
experimental.

**Shared presentation defaults and Start behavior, 2026-10-26:** All platforms
now default the solo HUD, health/armor layout and multiplayer HUD to Wide, MSAA
and anisotropy to 2x, and 2D filtering to ON. The browser bootstrap's former
`msaa=1` override is replaced by 2x; explicit saved values remain intact. Desktop
Return now shares web Start/watch behavior through the existing small hook.
Video pagination and About labeling/help are repaired in the shared native UI
(FORK-029/FORK-020). Windows and optimized Wasm builds, 146 browser unit tests,
type checking, site verification and Edge's actual-ROM Enter/P/held-key/fullscreen/
Resume checks pass. Native load/save checks cover all six defaults and explicit
older settings; a ROM-free native SDL regression covers Return eligibility,
rebinding and blanked input. Windows menu review covers both Video pages, Classic,
Wide solo layouts and About/help. Native synthetic gameplay key presses were not
reliably observed, so that UI path is not claimed as verified. The gallery's two
independent passes reproduce the updated 72 views/35 icons; visual comparisons
cover the filtering change. Evidence stays private under `build/ui-defaults`
and `build_win/options-audit-20261026`.
Next action: deliver through main/CI/Pages; retain actual Safari as experimental.

**ROM dialog and loading presentation, 2026-10-26:** Removed the former tagline
from ROM selection/retained launcher; outside clicks/taps dismiss the idle modal,
with inside/drag guards and native focus restoration. A 160 ms panel/backdrop
fade respects reduced motion. Shared theme/meter components style fullscreen,
launcher and CRT loading as watch/HUD panels with segmented green gauges and
gold labels; real progress/indeterminate semantics, scanlines and startup recovery
remain. Type checking, 146 unit tests, site allowlist and ROM-free Edge startup
checks pass. Extended room checks pass fade entry/exit, focus, padding/drag guards
and portrait/landscape touch dismissal/reduced motion. The room paints active
cartridge checking beneath the fade and repaints stage/percentage changes
immediately, fixing a fast-selection gap found by the startup trace. Actual-ROM
first/cached startup checks pass continuous loading feedback, preparation during
insertion, fitted-screen hold and interrupted handoff recovery. Remembered-ROM
loading panels fit 1440×900, 390×844 and 844×390; indeterminate progress omits its
value and stops animating under reduced motion. Captures were visually reviewed;
evidence is private under `build/web-ui-refresh`. Standards and gallery freshness
verification pass; no native/runtime or render-gallery inputs changed.
Next action: monitor clean-source CI/Pages after delivery through the normal main
gates. Actual Safari remains experimental pending a Mac test environment.

**Enhanced font stroke preservation, 2026-10-25:** Shared font preparation now
preserves authored horizontal strokes with bounded ink overhang instead of
squeezing them into native glyph widths. A small renderer hook extends only
matching enhanced glyph quads/UVs; native advances, kerning, wrapping, vertical
metrics and font fallback remain. Bank Gothic `I` retains its 11-texture-pixel
source stroke (previously 7); 99 masks across both font families are corrected.
Dash/underscore fitting and kerning-aware fringe trimming keep native spacing
clear; independent tests check all 17,298 supported ordered glyph pairs.
Ten font tests and deterministic mask/provenance regeneration pass, as do native
Windows/optimized Wasm builds, ADS/wardrobe regressions, TypeScript, 146 browser
unit tests and site allowlist/logo audits. Native wide/4:3 toast and video/
difficulty-menu captures are reviewed, including original-font fallback with
zero enhanced uploads. Edge renders the actual-ROM failed-objective toast and
both menu pages without page errors; rotated tab lettering is reviewed too.
Both independent gallery passes reproduce 72 views/35 icons unchanged; integrity,
eight workflow tests and Bright Builds checks pass. Evidence remains private
under `build/font-stroke-audit`.
The isolated Bunker audit also logs the transient GL `0x0502` diagnostic present
in the pre-change `build/hud-layout/web-before` capture; neither browser menu
audit logs it. No JavaScript page errors occur in the three current audits.
Next action: preserve authored stroke widths/native spacing when updating fonts,
and verify normal main/Pages publication gates.

**Objective typography and clock spacing, 2026-10-25:** Actual-ROM native/Edge
captures reproduce the taller initial capital in sentence-case objective text:
Bank Gothic's lowercase glyphs are small capitals. The toast description now
normalizes only its display copy to lowercase, retaining original localized
strings and native two-byte glyph codes. The heading keeps larger capitals.
The optional mission clock moves from the overlapping gadget/ammo rows into
its own top-left area; measured line heights reserve room for Best Time and
the objective panel. Dialogue temporarily takes priority over the clock.
Fork-owned `port_mission_clock.c` holds layout/rendering behind small native
hooks, shared unchanged by Wasm. The HUD audit supports whitelisted gadgets
and delayed equipment selection after opening mission AI, with isolated logs.
HUD/ADS regressions, native Windows/optimized Wasm builds, 146 browser unit tests,
type checking and site allowlist/logo audits pass. Native wide/4:3 and Edge
captures check Bunker's watch magnet with elapsed/cheat/best rows; browser checks
also cover half-size HUD, Ammo On Screen off and no saved best time. Matched
Edge pixel bounds show a five-screen-pixel raised initial before the change,
and uniform top/bottom bounds afterward. Existing clock lookup/format/color
helpers are verified unchanged after extraction. Private evidence stays under
`build/hud-layout`. Both independent gallery passes reproduce 72 views/35 icons
unchanged; only source fingerprint metadata changes. Gallery integrity, eight
workflow tests and Bright Builds checks pass.
Next action: preserve the uniform small-cap copy/clock clearance and normal
main/Pages publication gates.

**Weapon-caption shadow, 2026-10-25:** The selected weapon-icon caption replaces
its enlarged one-HUD-unit drop shadow with a one-framebuffer-pixel right/down
offset, applied only to a scoped glyph run after aspect/HUD projection. Shared
encoding/projection lives in `port/fast3d/hud_text_offset.h`, connected by small
HUD/renderer hooks. Foreground layout, font size and caption fading are retained;
browser CSS scaling still scales the complete framebuffer. HUD/ADS regressions
and native/optimized Wasm builds pass, as do TypeScript, 146 browser unit tests
and site allowlist/logo checks. Matched 1600x900 before/after and actual
1920x1080/3840x2160 drawable captures are visually reviewed; the isolated capture
overrides SDL's initial display clamp and verifies BMP dimensions. Edge renders
the actual-ROM icon caption using a validated private icon cache without page
errors. Both gallery passes reproduce 72 views/35 icons unchanged; integrity and
eight workflow tests pass. Evidence stays private under `build/text-shadow`.
Next action: preserve scoped offset/reset behavior and normal main/Pages gates.

**Throwing-knife ADS, 2026-10-25:** Shared C presentation adds Butt Centered
(default) and Tip Centered under Gameplay > General Settings > Knife ADS,
persisted as `[display] knife_ads=0/1` in the existing native/browser settings.
The simple style translates the stock pose; the advanced style centers the tip,
keeps its grip visible and flips to the stock blade grip before native release.
Raise/lower, regrip and recovery are simulation-time driven; native throw/ammo/
trajectory behavior remains authoritative. Focused port files own behavior,
temporary knife-only matrix copies and private real-throw auditing.
ADS/wardrobe/HUD regressions, Windows/optimized Wasm builds, all 278 strict
callback compilations, five Linux metadata/distribution tests and 146 browser
unit tests pass. Native simple/tip raise/lower was reviewed in wide/4:3; the 4:3
samples include HFOV 110, alternate weapon FOV and 120 Hz. Wide captures cover
committed/interrupted throws; a no-reserve native check confirms clean
last-knife auto-switching.
All 20 existing firearm captures pass. Edge renders both actual-ROM styles;
touch-accept on the native General Settings page changes the mode and the saved
Tip Centered selection survives a cached-ROM reload. Both independent gallery
passes reproduce 72 views/35 icons unchanged; integrity and eight workflow tests
pass. Evidence stays private under `build/knife-ads`. Next action: preserve the
calibrated references and verify normal main/Pages publication.

**Startup attribution, 2026-10-25:** The shared native legal screen now names
Project Midas ADS as a fork of Project Midas, preserving original game credits.
Build number, short commit/modified status and baked UTC build time appear in
the footer. A focused port helper keeps the upstream hook small. Returning-player
browser loading copy uses the same attribution and the manifest's build time.
Native Windows/optimized Wasm builds, all five Linux metadata/distribution tests,
browser type checking, 144 unit tests and site allowlist/logo-policy checks pass.
Native/Edge wide and 4:3 startup captures were reviewed. The remembered-ROM audit
verifies timestamp equality with the runtime manifest and content bounds at
desktop/portrait-phone/landscape-phone sizes; short-view spacing prevents clipping.
Startup download/retry checks and the eight gallery workflow tests pass. Both
independent gallery passes reproduce all 72 views and 35 icons without changed
image cells; only source fingerprint metadata changes. Private evidence is under
`build/startup-attribution`. Next action: verify the normal main/Pages publication.

**Closer long-gun ADS, 2026-10-25:** The fork-owned pose data in `joy_port.c`
moves 12 unscoped long-gun ADS origins 20% closer along view Z, so gun and grip
hands appear larger together. The 0.052 hand scale/2.5 arm-body multiplier remain
intact. Sight heights/pitches, world FOV, hip fire, pistol poses and sniper scope
distance are retained. ADS/wardrobe regressions and the native build pass.
All 20 weapons were captured in wide/4:3; the wide run includes 220 transition
frames. Sight openings remain centered in the reviewed sheets, and selected
both-hand/transition crops show no new near-plane artifacts or joint gaps. The
larger KF7 receiver leaves less trigger hand visible at the bottom frame edge.
KF7 FOV 110/120 Hz and 4:3 AR33 checks pass with optional weapon FOV enabled,
including 11 transition frames each. Optimized Wasm, logo/site policy, gallery
integrity and eight workflow tests pass. Both independent gallery passes reproduce
72 views: only the expected 24 long-gun ADS stock/fork views change across six
outfits; the other 48 views and all 35 icons remain byte-identical. Changed
outfit/control views were reviewed. `ads_alignment.md` records distances and
evidence is private under `build/ads-proximity`. Next action: maintain the
calibrated sight references and verify the normal main/Pages publication.

**Shared rifle ADS proportions, 2026-10-25:** The requested thicker hands/arms
use the existing fork-owned `ads_hands.c` profile on desktop and web. Grip scale
0.045→0.052 enlarges hands, wrist/cuff and watch together by about 16%; body bulk
2.3→2.5 makes the forearm about 26% wider/deeper overall. Grip anchors, watch
proportions, native pistol/chop/icon transforms and source UV/material data stay
intact. The arm guide and ADS regression adopt the deliberate size change.
ADS/wardrobe regressions, native Windows and optimized Wasm builds, logo policy
and site allowlist pass. A native 20-gun/220-transition audit and Jungle/Snow KF7
raise/lower samples were visually reviewed; private evidence is indexed by
`build/ads-thickness/*-audit.log`. Both independent gallery passes reproduce all
72 views. All 12 changed six-outfit KF7/Klobb ADS views were reviewed; the other
60 views and all 35 icons remain byte-identical. Gallery integrity and its eight
workflow tests pass. No upstream-owned source file changed. Next action: confirm
the proportions during ordinary play on physical mobile/desktop hardware;
retain the normal Pages publication checks.

**CRT startup refinement, 2026-10-25:** First-visit native preparation now starts
as soon as ROM/runtime validation permits, overlapping insertion and TV flight.
Real byte/program progress and indeterminate stages render on the CRT through
`room/loading-screen.ts`, with restrained interlacing/scanlines and reduced-motion
support. A fitted-screen phase waits for slow work; the game's initial frames
wait for the cinematic, then fresh frames drive handoff. Room drawing continues
at a capped preparation rate, superseding the static-TV hold described below.
Remembered-ROM launches retain full-page progress. Startup interruptions resume
inside the room without losing the cinematic; errors retain centered recovery.

`browser-settings.ts` extracts the bootstrap configuration and explicitly supplies
Upright when the key is absent, preserving explicit choices. Upstream 1.0.2b's
array already defaults Upright; the fork's partial INI omitted its override bit
and exposed the original N64 Reverse setting. Touch pitch also respects this
choice (WEB-011). No upstream-owned source changes were needed.

**Local verification:** 144 unit tests, TypeScript, optimized Wasm, synthetic C
touch bridge, exact public artifact and standards pass. Edge's held-download/
compilation audit verifies actual CRT feedback, no first-visit full-page takeover,
F2 and centered save-lock/retry; its room/fallback audit passes. Chrome's slowed
real-ROM startup proves native preparation overlaps insertion, progress remains
visible through the fitted zoom and handoff waits for readiness; first/cached
startup traces are private in `build/web-startup/mobile-*`. Final Chrome checks
also pass F2/resume during preparation and focus-loss/resume during handoff, and
verify native-written Upright settings on first and cached starts. Edge's native
Exit Game/reverse-flight/warm-power/save-management cycle passes. Native gallery
regeneration changes zero image cells and freshness/integrity pass. WEB-011
records mobile focus/gameplay evidence. Audio-enabled Linux WebKit also passes
the slowed first/cached startup, fitted CRT wait, preparation/handoff interruption
recovery and native Upright settings checks (`mobile-webkit`). These are browser
automation results, not physical iPhone/Safari acceptance.

**Next action:** Confirm the reporting iPhone's controls and first-launch CRT
flow on hardware; retain Safari/mobile experimental status until that evidence.

**Publication test correction:** Source `7ce7722` passed standards and Windows
builds/provenance. Pages `40246378150` correctly withheld deployment when the
launcher backup audit expected the old partial INI to remain byte-identical
after initialization. The audit now checks byte-preserving restore, the exact
missing-Upright-key migration on initialization and stable files afterward.
The corrected launcher audit passes Edge and Linux Chromium. The remaining
Linux Chromium room/startup/touch/storage/IDBFS/sampler sequence also passes
(`build/web-startup/mobile-ci-regressions.log`); no production change was needed.

**iPhone ROM picker follow-up, 2026-10-25:** Removed extension-based HTML `accept`
filters from both `web/src/app.tsx` and `web/src/room/rom-dialog.tsx`. iOS Files
can disable an unfamiliar `.z64` despite its presence in that list. Both pickers
now allow selection and defer to the unchanged size/header/normalized SHA-256
validator. Chooser regressions assert no filter and reject invalid contents;
synthetic tests cover misleading names and MIME types. TypeScript, all 122 unit
tests, production assembly/allowlist and scoped formatting pass. Edge launcher
and desktop WebKit room audits pass chooser invocation and invalid-file rejection,
alongside their existing storage/room checks. The diagnosis is consistent with
[the iOS mixed-extension filter report](https://github.com/mdn/browser-compat-data/issues/26043).
Actual iPhone/iCloud selection and mobile gameplay remain unverified;
desktop WebKit automation cannot reproduce Apple's native Files picker.
Next action: confirm `.z64` selection from iCloud on the reporting iPhone after
deployment. No native or Wasm source/render input changed.

**Upstream 1.0.2b integration, 2026-10-25:** Integrated pinned upstream
`9062f9f120b7f64d39e5db59500ed50e8e7a6686`; FORK-026/027 record ownership,
conflict decisions and the deliberate baseline advance. Browser shader prewarm
and audio pause/metrics move into private platform includes. Audio pause/resume
now resets upstream's field/clock/stall/drift pacing state. ROM storage, save
schema, room flow, input capture, loading surface and multi-tab ownership retain
their existing behavior. Optimized Wasm and 274/274 strict callback units pass;
TypeScript and all 119 browser unit tests pass. Real-ROM Edge room/Dam/audio,
reload/remembered startup, native Exit Game/retreat/warm resume and save-management
restart pass. Chrome passes loading UI, first/cached shader preparation before
graphics, uninterrupted cutscene/control/watch and real focus/capture recovery.
Linux Firefox passes campaign/profile/settings backup, reload/restore, ROM
recall/removal and Dam capture/audio/focus/watch. Windows/Linux native builds and
the independent 72-view/35-icon gallery pass with zero changed image cells.
Private evidence is `build/merge` and `build_win/hand-gallery-337riqu0`.
Next action: preserve these contracts on future work; verify main CI and the
published artifact after pushing this integration. Safari remains experimental.

**Status:** Desktop compatibility, packaging and Pages publication pass. Actual
Safari remains explicitly experimental.

**Startup/feedback follow-up, 2026-10-25:** Implemented and locally verified on
main. A centered loading surface covers download and runtime initialization,
including remembered-ROM launches. Download percentages use actual bytes;
graphics preparation uses completed program counts; other stages are indeterminate.
Real pauses during preparation expose **Resume startup**; Chrome's reduced-motion
audit interrupts preparation through F2, resumes and completes the natural Dam
cutscene/watch/focus checks (`control-startup-paused`).
The native browser path prepares the existing 87-program shader list before
visible logos and yields between programs. The room holds its final TV frame
without drawing during preparation. Native desktop scheduling/rendering is unchanged.

Cold Edge/SwiftShader traces show the initial logo sequence improving from
roughly 8-11 graphics fps to 57-60 fps. A cold main-to-first-frame preparation
sample takes 6.97 s, versus 0.92 s after cache warm-up. The work moves behind
progress; no hardware-GPU or overall compilation-elimination claim is made.
Evidence is private in `build/web-startup/baseline-sources` and `prepared`.

The canvas's gold focus outline is removed; UI controls retain focus indicators.
Startup failures, especially another tab's save-writer lock, open a centered
accessible retry dialog. The protection remains, with recovery after closing the
other tab. Cutscene/watch arrivals no longer trigger the capture monitor's
100 ms false pause: keyboard play stays live, with a small capture affordance
when needed. Actual focus loss, manual pause and unexpected pointer release still
pause, including capture rejection after a focus event. Unit regressions cover
those distinctions. Actual Dam cutscene/control/watch/focus acceptance passes
in Edge and isolated Linux Firefox (`control-edge-fixed`, `control-firefox`).
The Edge room/game/reload, Chrome full launcher saves/backup/ROM removal and
repeated native Exit Game/warm-resume audits pass (`room-game-edge-final`,
`launcher-game-chrome-final`, `exit-edge-final`). Menu audits now use native
stage/control counters and Files initialization instead of fixed logo timing or
expecting an artificial Resume overlay.

Optimized Wasm and all 272 strict callback compilations pass; logo/spike and
eight gallery regressions pass. Both native gallery captures reproduce every
view/icon with zero changed image cells; source fingerprints/HTML are refreshed.
119 unit tests, strict TypeScript, scoped formatting and exact public-artifact
verification pass. Edge and Windows WebKit pass loading/compilation/F2,
centered-lock/retry and room/fallback checks. Chrome reduced-motion cutscene/
control/watch/focus acceptance also passes (`control-reduced-chrome`); the final
startup audit proves all listed programs finish before graphics and loading stays
visible until then (`final-startup-proof`). The ROM-free feedback audit is part
of Pages CI. Safari remains experimental.

**Startup publication acceptance:** Direct-main source
`ce782cb561ee121daa27171df21028b0779de58c` passed Pages `40223366320`, Windows
builds/provenance `40223366337` and Bright Builds `40223366331`. The live manifest
reports clean Actions runtime `653be0dbfb70c828`. Public Wasm is 3,920,098 bytes,
SHA-256 `49c91ddd60012af64578dd6397734f7a8a62d527b5b20b7ac5fc23005a0f269c`;
size/digest/MIME/validation, frontend chunks, models and artwork match the artifact.
Live Edge passes download/compilation/F2, centered other-tab warning and retry.
Live Chrome verifies first and remembered-ROM startup: every listed program is
prepared before graphics, and loading stays visible throughout initialization.
Live Edge also passes reduced-motion F2 interruption/Resume startup, a complete
natural Dam cutscene/control/watch transition without false pause, and capture/
real focus/Escape recovery. No page errors occurred. Evidence is private in
`build/web-startup/published-ui`, `published-startup`, `published-control` and
`build/web-room/public-artifact-report.json`. The startup/feedback follow-up is
complete; preserve these contracts in later changes.

**Requested refinement:** Local acceptance passes with 104 unit tests, strict
TypeScript, assembly/allowlist and deterministic model regeneration. The model
GLBs are exact size/hash additions with embedded resources only; third-party
notices include complete credits/change records. Edge, Chrome, Windows WebKit
and Linux Firefox pass room/drag/framing/fallback checks; Edge and Linux Firefox
pass actual-ROM handoff, proportionate viewport/fullscreen/control sizing,
durable reload and physical switch startup. Edge also passes normal Dam movement,
P watch and capture/focus after the cinematic. Existing Edge launcher backup/
quota/tab-lock checks pass. Private evidence is `build/web-room/framing-*`.
An idle Edge sample shows 38 draws/30,500 triangles and about 28 fps at full scale;
this remains software-host evidence. The launcher is about 100 kB JS (36 kB gzip),
the lazy scene 668 kB (172 kB gzip), plus 1,408,244 bytes of model GLBs. Vite's
scene-size advisory remains. These changes shipped directly in `ed459f2` and
`69842af`; Pages `40164551815`, Windows builds/provenance `40164551755` and Bright
Builds `40164551825` all passed.

**Delivery correction, 2026-10-25:** The owner requested direct-to-main delivery.
The rule is persisted in AGENTS/CONTRIBUTING and the local standards overrides.
PR #2 was opened before that request; it is superseded by direct-main delivery
of the verified commits, with normal push-triggered CI/Pages acceptance retained.

**Lifecycle publication acceptance, 2026-10-25:** Source `ea804df` was committed
and pushed directly to main. Pages `40167224238`, Windows builds/provenance
`40167224278` and Bright Builds `40167224228` passed. The public manifest reports
clean Actions source `ea804dfefe1d0b763b99ebfe61b38f71e2632f18` and runtime
`04853c2b485e431a`. Public Wasm (3,918,950 bytes), SHA-256, MIME and validation,
frontend chunks, both model GLBs and artwork hashes match the exact artifact.
The live Edge audit passes native Exit Game No/Yes, reverse flight, frozen
frames, silent audio/released input, physical warm power resume, repeated exit,
identical save backups and management restart. The separate live Chrome audit
passes first insertion/flight, normal Dam movement/audio/P watch/focus/capture,
stable canvas, GPU teardown and unchanged saves after a reload that automatically
starts without room/prop downloads. No page errors occurred. Private evidence is
`published-exit`, `published-autostart` and `public-artifact-report.json` under
`build/web-room`. The requested lifecycle follow-up is complete; the checks in
WEB-009 and experimental Safari status remain applicable.

**Completion:** Keyboard/reduced-motion/responsive/failure paths, production
allowlist and browser verification, measured scene cost and verified deployment.

**Evidence:** Prior desktop acceptance is WEB-006, not acceptance of this new scene.
Three.js 0.186.1 and types 0.186.0 are exact pins. The first scene was bundled
with the frontend (approximately 654 kB JS / 176 kB gzip, 52 kB CSS); the supplied
AVIF adds 68,421 bytes. Vite flags the JS chunk above 500 kB; code splitting and
hardware frame-cost measurement were follow-ups at that checkpoint. The
continuation below records the completed code splitting and software metrics.
Assembly adds dependency/artwork notices, explicitly hashes the artwork and
retains the existing exact artifact/Wasm verifier. The workflow adds the ROM-free
room audit under `/Project-Midas-ADS/`; no ROM is supplied to CI. Local screenshots
are in ignored `build/web-room`; no native gallery input changed.

**Next action:** Maintain the accepted preview. Actual macOS Safari,
hardware-GPU performance measurements and optional candidate-model replacements
remain future scope; no accepted room milestone depends on them.

**Continuation evidence:** 94 unit tests and strict TypeScript pass. Dynamic
scene loading leaves about 98 kB initial JS (35 kB gzip) plus a 603 kB scene
(154 kB gzip); the Vite scene-size advisory remains, while the shell is usable
without that chunk. A tested parser validates the complete Vite output graph
before allowing dynamic chunks into the exact public artifact. Static batching
and lower subdivision reduce the sampled scene from 307 draws/177,510 triangles
to 86/52,710. Idle drawing was then intentionally capped at 30 fps (60 fps since
the 2026-11-04 performance pass in WEB-008). An isolated Edge
1440x900/SwiftShader sample measured 28 fps and about 1.2 ms mean JS render
submission after shader warm-up; this is not GPU-timer or hardware evidence.
The updated audit records metrics, verifies no drawing behind F2 controls and
tests failed-chunk recovery. Initial PNG-fallback/source equality is verified;
the final cross-browser and publication results follow. Linux Chromium's
ROM-free production-prefix room audit passes, as does Linux Firefox's scene and
actual-ROM flow. No native render/gallery input changed.
Edge, Firefox and Windows WebKit now pass the final room UI/fallback checks.
WebKit uses the lossless PNG; this remains WebKit automation, not macOS Safari
acceptance. Forced AVIF-fetch failure also verifies PNG retry in a capable
browser. The standard launcher stays available after a missing scene chunk,
and failed-room return is disabled rather than exposing a blank canvas.
Resource-stressed Linux software samples were slow despite batching, so a tested
room-only quality controller reduces pixel ratio to 75% then 50% after eight
net slow frame intervals over 80 ms. Fast frames reduce the score; it ignores
isolated hitches and does not
change the game canvas. The final adaptive checks and publication results follow.
Final Chrome and Linux Firefox adaptive room audits pass. The sampled Chrome
run retained full resolution at 28 fps; the constrained Linux Firefox sample
engaged 75% scale and measured 5.3 fps, so it is functional software-host
acceptance rather than a smooth hardware-performance claim. Published users
should keep browser hardware acceleration enabled. Windows WebKit room-only
checks pass with PNG retry; actual Safari/gameplay status remains experimental.

**Publication race repair:** PR #1 and its checks passed, and merge `b38a21c`
passed the main Windows/standards workflows. Pages run `40159647626` then caught
a fast-cache race in the launcher audit: a damaged ROM's modal could appear
before F2 and block the Forget-ROM controls. Deployment was correctly withheld.
F2 now closes an idle ROM/error modal and opens controls; active validation and
backup-confirmation modals remain guarded. The room audit explicitly exercises
this route. Repair `08a07d8` passed local browser checks and all main workflows.

**Publication acceptance:** Clean source
`08a07d82c107365c7999dda104fd475058d96179` passed Pages `40160374496`, Windows
builds/provenance `40160374470` and Bright Builds `40160374431`. The live manifest
reports Actions provenance and runtime `faad72845829175b`. Public Wasm size
(3,918,755 bytes), SHA-256, MIME type and validation match that manifest; all
frontend chunks load, and both artwork files match their recorded hashes.
The published site's real-ROM audit passes insertion/flight, normal Dam with
movement/audio/P watch/focus/capture, stable game canvas, room GPU teardown,
unchanged save files after reload and physical returning power-switch startup.
No page error or upload request occurred. Private evidence is
`build/web-room/published-room` and `public-artifact-report.json`.

A separate game left running across deployment from `03aa3b6`/runtime
`91ba238318cd2da6` continued from graphics frame 2,400 to 22,020 over 334.6 seconds.
After reload into the new room, campaign/profile/settings backup bytes remained
identical; actual restore and ROM removal also passed. Evidence is private in
`build/web-room/live-update-final`. WEB-007 through WEB-010 are complete for the
accepted desktop preview. Later documentation-only publication refreshes do not
change the accepted feature behavior.

## WEB-011 | 2026-10-25 | Touch controls

**Hide Touch With Controller, 2026-12-08:** Issue 11 asked for the touch
controls to go away while a controller is used. Iron Sights > HUD
Additions > Hide Touch With Controller (`[display]
touch_hide_with_controller`, default on): a press on player 1's controller
hides every touch control, and the first tap on the screen, a key press or
unplugging the controller brings them back; the waking tap does nothing
else. Native prompts and the corner ammo follow. Sources: `port/web/touch.c`,
a one-line hook in `port/src/input_pc.c`, `touch-controls.tsx` and the gated
rows (FORK-125). Verification: the touch bridge regression in the pinned
emsdk image and the Chrome touch fixture audit with a new controller step
pass. Not yet tried on a phone or tablet with a real controller. Next action:
pair a controller with the owner's tablet after Pages publication.

**A link the game asks for, 2026-12-05:** What's New's Full List on GitHub
(FORK-117) is the first thing in the game that opens a web page. The game
calls `Module.onOpenLink` (`port/src/port_whats_new_ui.c`); the page opens
the tab itself and, when the browser refuses, shows a link in `.link-notice`
for 30 seconds (`open-link.ts`, `engine.ts`, `player.tsx`). The notice sits
above the touch controls' surface (z-index 9 over 8), which would otherwise
take its taps for the game. Verification: 300 unit tests and TypeScript
pass; the real-ROM `whats-new-link-audit.mjs` passes in headless Edge with a
mouse (a click opens the tab; a refused tab leaves a working link). Not
run: the touch layout, a tap or a gamepad, and WebKit, whose rule for a tab
opened a frame after a tap is the one the owner's tablet follows. Next
action: try the button on the tablet from a LAN preview.

**Frame pacing and slow-picture notice, 2026-12-05:** The owner reported slow
play in Chrome on an iPad in landscape while the frame counter read about 50.
Measured on the device: with Tone Mapping and Baked Lighting on, the
2360x1364 landscape picture is more than its GPU draws, and the timer-paced
game went on submitting about 50 frames a second while the page showed 11 to
20. The game now also waits for a rendering update of the page after each
submitted frame (`port/web/frame_pace.c`, the pump in `port/src/pcsched.c`),
so it submits no more than is shown, and touch play with Tone Mapping on is
told once when that is slow (`slow-picture-notice.ts`, `capture.ts`,
`player.tsx`). A fixed limit on the touch framebuffer was tried and rejected
by the owner; no setting was added (FORK-120). Verification: 296 unit tests
and TypeScript pass; the real-ROM `touch-game-audit.mjs` (Edge, tablet and
phone sizes) passes with a new step that holds the page to 15 updates a
second: the game follows at 15.0 with the wait on and stays at 59.8 with it
off (`MIDAS_FRAME_GATE=0`), free play is 60 either way, and the notice
appears only with Tone Mapping on; `test:stage` passes. The owner then
played the final build on the iPad from the LAN preview and said it was good:
in landscape the page showed 36 to 40 frames a second and the game submitted
the same, where it had shown 11 to 20. Blocker: none. Not recorded on the
device: whether the notice appeared, and landscape with Tone Mapping off in
this build. Next action: after Pages publication, try the published site on
the iPad once, and a phone when one is at hand.

**Touch Controls Opacity, 2026-11-14:** The owner asked for a setting to fade
the floating controls: Iron Sights > HUD Additions > Touch Controls
Opacity (`[display] touch_controls_opacity`, 25/35/50/75/100, default 50).
During gameplay the buttons and stick rest at that strength; the one under a
finger shows at 80% or the setting, whichever is more; menus and the watch keep
full strength. The entry fade no longer holds its final frame (it pinned the
stick at full strength). Sources: `touch-opacity.ts`, `touch-controls.tsx`,
`touch.css`, `port/web/touch.c` and the gated rows (FORK-080). Verification:
6 new unit tests (262 total), TypeScript, the Edge touch fixture audit with a
new opacity step, and the touch bridge regression in the pinned emsdk image
pass. Not yet seen on a physical phone or with the real ROM in the browser.
Next action: try 50% on a phone after Pages publication and adjust the default
or the 80% touched strength if needed.

**Double-Tap Fire, 2026-11-14:** The owner asked for shooting by double tap
on mobile, on by default. A quick still tap on the look area, then a second
touch within 300 ms and 48 CSS pixels, holds Fire until that finger lifts
and keeps aiming as it drags; a single tap never fires. The browser-only
toggle is Iron Sights > Aiming and Movement > Double-Tap Fire
(`[display] touch_double_tap_fire`). Sources: `touch-double-tap.ts`,
`touch-controls.tsx`, `port/web/touch.c` and the gated rows (FORK-079).
Verification: 6 new unit tests, TypeScript, the Chrome touch fixture audit
with a new double-tap step, and the touch bridge regression in the pinned
emsdk image pass. Not yet seen on a physical phone or with the real ROM in
the browser. Next action: try it on a phone after Pages publication and
tune the timing if it fires by accident or feels slow.

**Portrait keeps the corner controls at rest, 2026-11-11:** The owner reported
that on an upright iPhone the bottom-right controls rose over the full-width
4:3 picture to clear the ammo, which looked strange. In a portrait window
(taller than wide) the corner clearance no longer lifts either corner and
reports no corner covered, so the controls stay in the bottom corners and the
ammo keeps its normal place; landscape keeps the lift. Sources:
`touch-hud-clearance.ts` (`isPortrait`, the `portrait` argument of
`createCornerClearance().update`) and `touch-controls.tsx` (FORK-028).
Verification: the clearance unit tests (portrait and landscape), all 250 web
unit tests, TypeScript, and the Edge touch fixture audit with a new upright
390x844 step pass. Not yet seen on a physical iPhone or with the real ROM in
the browser. Next action: check an upright iPhone after Pages publication.

**Corner ammo clear of the buttons, 2026-11-08:** The owner reported that on an
iPad the bottom-right buttons hid the ammo counts and bullet icon. A 4:3 iPad's
HUD reaches the corners, which phones' 4:3 band avoids. The ammo keeps its place
(dropped 6 native pixels while touch controls cover its corner) and the renderer
reports where it drew; in gameplay the overlay raises the buttons over each
corner until they clear it, and they only rise once settled. A first version
that lifted the ammo instead was replaced at the owner's request before it was
pushed. Sources: `touch-hud-clearance.ts`, `touch-controls.tsx`, `touch.css`,
`port/web/touch.c`, `hud_touch_clearance.h`, `gfx_pc.cpp` and tags in
`gunfire.c` (FORK-028). Verification: `test_hud.sh`, the touch bridge regression
(host gcc, emsdk image not available locally), 226 unit tests, TypeScript and
the Edge touch fixture audit pass. Not yet seen on a physical iPad or with the
real ROM in the browser. Next action: check the raised buttons and lowered ammo
on an iPad after Pages publication.

**Stick-overdrag sprint, 2026-11-04:** Dragging the move stick past 0.7 of its
width from the centre (the ring's edge is 0.5) holds Walk / Sprint until the
finger comes back inside 0.6; the stick brightens while it sprints. The native
side holds the bind only while the Sprint setting is on. Sources:
`touch-input.ts`, `touch-controls.tsx`, `touch.css`, `port/web/touch.c` and
`runtime-types.ts` (FORK-028). Verification: Wasm bridge regression, touch unit
tests, TypeScript and the Edge touch UI fixture audit pass. Not yet checked on a
real phone or with the real ROM in the browser. Next action: play-test the
threshold on a phone and adjust the two constants if it engages too easily or
too late.

**Options folder sliders by touch, 2026-11-04:** A user reported that Music
Volume and other slider rows could not be changed on mobile. Tapping one opened
the native locked edit, but only D-pad/C, stick or wheel changed it, and the menu
cursor surface sends none of those. A new value-edit touch context (native 4)
shows − / +, Done and Cancel while an Options folder edit is open; a sideways
drag steps once per 18 CSS pixels and a tap still keeps the edit. Touch steps
reach the edit through a web-only hook and clamp at the scale ends rather than
wrapping like the D-pad. Cancel/B now also restores a deferred Video row's pending
pick. Sources: `port/web/touch.c`/`.h`, `src/game/front.c`, `touch-*.ts(x)`,
`touch.css`, the bridge/unit/fixture tests and `touch-slider-audit.mjs`
(FORK-028). Verification: Wasm bridge regression, 156 unit tests, TypeScript,
Edge touch fixture, Edge real-ROM slider audit (55 via −/+, clamp at 100 and 0,
Cancel restore) and zero-change gallery regeneration pass. Evidence:
`build/web-touch/slider`. A read-only audit of the other settings controls found
further touch gaps (keyboard/mouse bind capture has no touch cancel, unbind needs
Delete or a hold, sheet pick lists longer than 13 rows cannot scroll, the
Erase-folder confirm cannot reach Yes); they are not fixed in this change.
Next action: confirm on a physical phone after Pages publication; decide which
of those gaps to fix next.

**Remaining Options folder touch gaps, 2026-11-04:** The owner asked to fix the
audited gaps. Three more native contexts follow the value edit: an open pick list
(5) shows ▲ / ▼ (three rows per tap through the step queue, clamped like the
wheel) and Cancel; a bind row's capture (6) shows Unbind (the screen's Delete key
through `portWebTouchUnbind`) and Cancel (B); Input Device's wait (7) shows a
Cancel that ends the wait at once instead of the ten-second timeout. Capture and
wait hide the cursor surface. The Files screen's Erase prompt now lets a pointer
press on Cancel or Confirm answer with that word (desktop mouse included); a press
elsewhere keeps the Cancel default. A touch Left/Right held past about 0.3 s moves
a watch volume bar like a held D-pad; every other watch screen keeps one step per
contact. Sources: `port/web/touch.c`/`.h`, `src/game/front.c`,
`src/game/options.c`, `touch-*.ts(x)`, the bridge/unit/fixture tests and the new
`touch-options-audit.mjs` (FORK-028). Verification: Wasm bridge regression, 201
unit tests, TypeScript, the Edge touch fixture and the Edge real-ROM Options audit
(Max FPS scrolls to its last row and closes; Move Forward cancels, re-arms and
unbinds; Input Device's wait cancels in 65 ms; Erase answers a stray tap with
Cancel, and taps on Confirm and Cancel with those) pass, with a zero-change gallery
regeneration. Evidence: `build/web-touch/options3`. Not covered by a real-ROM run:
the in-mission watch volume hold (bridge test only) and gamepad bind captures.
007-mode sliders and the multiplayer setup's left/right rows were not audited.
Next action: confirm on a physical phone after Pages publication.

**Menus beyond the Options folder, 2026-11-04:** The owner asked for the
remaining UI/UX recommendations and an input-idioms rule (now in AGENTS.md). 007
mode's sliders get a hold context (8): a resting finger holds A, so a drag sets a
bar. Multiplayer setup's drop-downs share the list context's scroll and Cancel.
Pad-only screens (Player Options, Health, Teams, character picker) get a pad
context (9) with an on-screen D-pad, A, B and Start; Player Options' seating skips
on Cancel. The rebind prompt names the touch buttons, the Erase prompt's boxes are
finger-sized, and the Input Device hint mentions a connected controller.
Verification: bridge regression, 201 unit tests, TypeScript, Edge fixture and the
Edge real-ROM `touch-options-audit.mjs` (007 drag to 1000% and ~250%, weapon list
scroll 1 → 9 and close, Player Options seat skip and Down, Erase boxes apart) pass;
zero-change gallery. Evidence: `build/web-touch/options7`. Not done: a phone
keyboard for Save As names (needs a focused input from a gesture and a text path);
Health still leaves only when every player confirms. Next action: physical-phone
check after Pages publication, including iOS Safari.

**Phone keyboard for name entry, 2026-11-04:** The owner asked for the phone's
own keyboard in the name keyboards without it covering what is typed. A text
context (10) adds a Phone keyboard button; its tap focuses a field docked to the
top of the visual viewport (title, name, Done, Cancel) outside the overlay's
gesture surface. Whole-name rewrites cross as character codes and keep the native
rules; Done/Cancel apply on the next tick. Verification: bridge regression, 206
unit tests, TypeScript, Edge fixture and the Edge real-ROM audit (saved "Touch
Set" from the field) pass on top of 042cf22. Evidence: `build/web-touch/options9`. Blocker: the soft
keyboard's real layout needs iOS Safari and Android Chrome. Next action: device
check after Pages publication.

**Button look gestures and left Z, 2026-10-29:** The owner selected tap activation
versus swipe-only look. Discrete gameplay buttons activate on release within a
10-pixel slop; swipes look and never activate after returning to their origin.
Fire/Sprint/Zoom remain immediate holds; menu/watch controls retain navigation.
Per-contact gestures handle failed capture, cancellation, context changes,
disappearing gadgets and removed More controls without stale activation.
The extra left Z in both layouts sits above the stick beside Gadget, expanding
when Gadget is absent. It fires without moving the camera; either Fire contact
can release independently. Modern Watch clears the row on short landscapes.
TypeScript and 173 unit tests pass; the production site and exact public allowlist
verify with the current local runtime. Edge fixtures pass swipe-vs-tap actions,
dual Fire ownership, left-Z aim isolation, lifecycle resets and responsive bounds
through 1366×1024; Windows WebKit passes the same checks. Reviewed phone/tablet
captures. Modern More lifts above left Z on narrow screens to avoid overlap.
Edge's actual-ROM audit holds left Fire while the right finger swipes from R to
turn, with movement active and the aim latch unchanged. Watch navigation,
focus/audio and responsive checks also pass. Native render inputs are unchanged;
gallery freshness/integrity and standards checks pass. Evidence:
`build/left-z-*.log`, `build/web-touch/left-z-*`.
Next action: deliver main and check Pages publication. Physical iPad/Safari
acceptance remains a device check.

**Quiet mission HUD and available gadgets, 2026-10-29:** Removed the in-mission
movement/watch banner, Drag to look and MOVE labels; watch/cinematic contexts
also suppress helper instructions. Pre-mission menus/Files retain their
five-second hints and fade. The primary gadget shortcut appears only when the
live inventory contains an item on next-inventory's usable-gadget whitelist.
The read-only browser query excludes guns/keys/documents and tank/non-gameplay
contexts. Inventory loss releases only the gadget action, preserving other held
contacts; unknown/older runtimes hide the shortcut. Bridge regressions cover
empty/non-gadget inventory, gains/removals and guarded contexts; TypeScript and
168 unit tests pass. Edge/Windows WebKit fixtures pass conditional visibility,
held-input release, quiet mission/watch and retained five-second menu hints.
Optimized Wasm/site builds and exact artifact verification pass. Edge's actual
Agent Dam audit verifies the quiet HUD and shortcut visibility against the live
getter (Dam does carry a usable gadget), plus all four watch directions,
movement/fire, audio, focus recovery and responsive bounds. Both gallery passes
reproduce all 107 PNGs unchanged; standards/freshness checks pass. Evidence:
`build/mission-ui-*.log`, `build/web-touch/mission-ui-*`.
Next action: deliver main and check Pages publication. No known blockers;
physical iPad/Safari acceptance remains a device check.

**Touch usability refinement, 2026-10-29:** Menu/Files hints now last five seconds;
shared helper text fades out over 350 ms (80 ms with reduced motion), including
app status hints and look/stick labels. The left shortcut now cycles gadgets
through next-inventory; A still cycles weapons. R spans both columns above Start
and Z. Controls grow with the shorter viewport dimension above 600 CSS pixels,
capped at 150% phone sizing, with a proportionally larger stick.
Watch directions use a single digital edge per contact and no duplicate analog
stick input; held/duplicate downs cannot repeat through the watch list.
TypeScript, 167 unit tests and the Wasm bridge regression pass. Edge and Windows
WebKit fixtures pass five-second deadlines/fades, ownership/reset, gadget action,
R geometry and responsive targets through 1366×1024; phone/tablet captures were
reviewed. Production Wasm compilation, ROM-free logo policy and exact assembled
artifact verification pass. Edge's actual-ROM audit verifies all four directions
move one tab/briefing item and stay stable during 1.2-second browser touch holds,
using a read-only heap observer and the matching local linker map. Movement,
fire/look, Watch, five-second hint/fade, focus recovery, audio and phone/tablet
rotation also pass. The two-pass gallery changes zero images; integrity and
standards checks pass. Physical iPad/Safari acceptance remains a device check.
Private evidence:
`build/web-touch/refinement-*`, `build/touch-refinement-*.log`.
Next action: deliver main and check Pages publication.

**N64 R presentation, 2026-10-28:** Replaced the N64 layout's Aim label with a
gray 64×48 rounded rectangular R, matching Z's translucent controller finish.
The existing ADS toggle/pressed state and transition resets remain; a highlighted
border marks latched aiming. The wider first grid column keeps R separate from
Start; narrow phones retain R above the Start/B/A column. Modern actions retains
its Aim button. Sources: `touch-controls.tsx`, `touch.css`, the N64 fixture audit
and player guides; inventory: FORK-028. TypeScript, scoped formatting, production
assembly/allowlist and Chromium/Windows WebKit touch fixtures pass. Reviewed
320-pixel portrait and 844-pixel landscape captures; the existing toggle/reset
checks pass with R. Native rendering inputs are unchanged. Evidence:
`build_win/mobile-r-*.log`, `build/web-touch/ui` and `mobile-r-webkit`.
Next action: publish main through the automatic Pages workflow.

**Cursor-only startup and cinematic HUD, 2026-10-28:** Both layouts now hide every
controller button and the stick throughout startup, Files/mission selection,
briefings and cutscenes. The full cursor/tap surface remains, including native
intro skipping. A browser-only `portWebTouchContext` query combines the existing
stage, fully open watch and live-input predicates. Gameplay controls fade in over
240 ms when the engine grants control; reduced motion removes the animation.
The in-mission watch retains its navigation buttons. Context changes release
held actions/Aim and remount the menu surface so an old gesture cannot select
or skip after a transition. Cinematics suppress helper text. This supersedes
earlier references below to A/Start/arrows on premission screens.
Sources: `port/web/touch.c`/`.h`, `touch-context.ts`, `touch-controls.tsx`,
`touch.css`, runtime types, context/bridge tests and touch fixtures/audits.
Verification: synthetic Wasm tests cover all stage/watch/live combinations;
163 browser unit tests, TypeScript, Chromium/Windows WebKit fixtures, formatting
and production assembly/allowlist pass. Fixtures cover hidden controls in both
layouts, transition cleanup, watch access, fade and reduced motion. Chrome's
actual-ROM audit reaches Dam using only cursor taps, observes zero controller
buttons in navigation/cinematic contexts, then verifies the gameplay fade,
movement/look/fire, watch, hints, focus resume, audio and rotation. Private evidence:
`build/web-touch/mobile-context-*` and `build_win/mobile-context-*.log`.
Gallery regeneration changes zero image cells; freshness/integrity pass.
Next action: publish main/Pages and confirm the transition on physical iPhone;
browser emulation does not establish physical iOS support.

**Full gesture surface and temporary hints, 2026-10-28:** Reproduced dead input
space outside the old look rectangle and within transparent button groups. The
gameplay look surface now fills the viewport; group wrappers, instructional text
and app status messages pass pointer input through to the gesture surface.
Only actual buttons and the stick own control hit areas. Menu panning receives
the same free space. Per-contact movement routes at document capture phase,
remaining independent of the DOM target when native capture is unavailable.
Release/cancel/focus cleanup and native input bindings remain unchanged.
Top instructions move to eight pixels below the safe top; gameplay, look and
stick hints hide after five seconds, menus/Files after three. Semantic context
memoization prevents ordinary playing snapshots from restarting their timer.
The actual-game audit caught that restart before the memoization fix. Generic
mobile app instructions no longer duplicate the overlay; status/error messages
retain their own lifecycle and never intercept gestures. Sources include
`touch-controls.tsx`, `touch-menu.tsx`, `touch-contacts.ts`, `touch-hints.ts`,
`touch.css`, App/room message styling and `touch-surface-audit.mjs`.
Verification: the new sampled hit test fails on the previous build (113 dead
sample points in its first wide gameplay case) and passes after the fix for both
layouts in gameplay, menus and Files at phone/wide sizes. Chromium's real
multi-contact stream keeps walking while repeated right drags start at the top,
bottom and N64 grid gaps. Chromium/Windows WebKit also pass non-primary and
uncaptured cross-button look/menu drags, input release/reset, top placement,
three/five-second deadlines, timer cleanup and repeated playing snapshots.
TypeScript, 161 unit tests, formatting and production assembly/allowlist pass.
Chrome's real-ROM audit passes bottom-edge look while walking/firing, native
A/Start navigation, Watch, real five-second hint dismissal, focus pause/Resume,
audio and rotation. Evidence is `build_win/mobile-look-*.log` and
`build/web-touch/mobile-look-*`. Native gallery freshness is unchanged.
Next action: confirm the main/Pages publication on physical iPhone hardware;
browser emulation does not establish physical Safari/OS interruption behavior.

**Mobile overlay cleanup, 2026-10-28:** Removed the browser Pause and Options
buttons from both touch layouts in gameplay and menus. Start/Watch remains the
native pause control, and focus-loss pause/Resume retains its existing lifecycle.
This supersedes earlier references below to the top Pause/Options buttons.
The N64 Start/B/A buttons share a vertical centerline at every viewport size,
ordered top to bottom. Aim sits beside Start in landscape/tablet layouts and
above it on narrow phones; Z stays upright beside the column. Shared safe-area
offsets leave at least 28/36/40 CSS pixels on the left/right/bottom, including
the stick, weapon cycle, menu arrows and Modern tray. At 320 pixels a 96-pixel
stick and raised menu arrows avoid overlapping the right-side buttons. Modern
Watch is inset at the upper left, clear of the weapon cycle and More tray.
Sources are `web/src/touch-controls.tsx`, `touch.css`, the Player/app wiring,
touch fixture/audits and the player guides. Existing game input, storage and
desktop capture behavior remain unchanged. TypeScript, all 161 browser unit
tests, formatting, production assembly/allowlist and Chromium/Windows WebKit
fixtures pass. The fixtures check hidden Pause/Options, vertical Start/B/A,
insets and non-overlap at 320/390/568/844/1024 CSS-pixel widths, including a
280-pixel-high landscape viewport. Chrome's assembled actual-ROM audit passes
Files cursor/taps, native A/Start navigation to Dam, movement/look/fire, Start
watch, focus-loss pause/Resume, audio and portrait/tablet rotation. The audit
now uses Start as well as A when advancing to briefing/mission start, avoiding
an A-only briefing stall. Private evidence is `build/web-touch/mobile-layout-*`
and `build_win/mobile-controls-*.log`. Native gallery freshness is unchanged.
Next action: confirm the main/Pages publication on physical hardware;
physical iPhone/iPad/Android safe-area and browser-chrome acceptance remains
separate from browser emulation.

**Mobile defaults and Files controls, 2026-10-28:** Replaced the special upper
N64 docking on Files with hidden right-side N64/Modern menu controls. Cursor/tap,
directional controls, Pause/Options and save transfers remain accessible; screen
transitions reset held actions and Aim. Added 10 CSS pixels to the existing
safe-area-aware right/bottom offsets, tightening only narrow-phone N64 column
spacing. Touch-enabled startup defaults Mouse Auto Aim to On only when unset.
Initial mobile render dimensions fit 16:9 inside the visible viewport at full
device pixel ratio. Exactly 960x540 migrates once; custom dimensions, saved aim
choices and quality settings are retained. Browser preference bookkeeping follows
successful file synchronization. The SDL browser path skips desktop window-fit
clamping of physical pixels against CSS bounds and disables SDL resizability,
which otherwise replaces requested framebuffer dimensions with CSS dimensions.
Frontend presentation still handles resizing. Native presentation is unchanged.
Verification: optimized Wasm/Windows builds, 161 browser unit tests, type checking,
production assembly/allowlist and Edge/WebKit touch fixtures pass. Chrome actual-ROM
acceptance measures a 2048x1152 canvas/WebGL buffer at 1024x576 CSS presentation
(DPR 2), reaches Dam through Files cursor/taps, and verifies restored controls,
movement/look/fire, Watch, pause/options, audio and rotation retaining resolution.
Windows WebKit passes the same menu/game/rotation checks at 1387x780 (DPR 2),
with its existing single-pointer and unavailable-Web-Audio limits. Local headless
gameplay samples measured about 58 rendered fps in Chrome and 17 in WebKit;
these are test-host observations, not physical iPad performance. Edge's real-ROM
save-transfer audit passes direct import/export, cancel/invalid preservation,
restart and exact campaign/profile reload. Private evidence is
`build/web-touch/mobile-retina-{game,webkit}` and `mobile-files-saves`.
The native gallery regenerated and verified with zero changed image cells.
Desktop launcher storage/settings/fullscreen checks and standards checks pass.
This locally verified change is ready for the normal main/Pages publication flow.
Next action: confirm sharpness, performance and real safe-area/browser-chrome
behavior on physical iPad hardware after publication; retain experimental status
for physical Safari until that evidence exists.

**Upright Z target, 2026-10-27:** The N64 Z button is now a much larger upright
rectangle at the right edge, retaining the gray translucent fill and drag-to-
fire/look behavior. Wider layouts use an 80-pixel-wide, 160–240-high Z with A/B
and Start/Aim beside it. Phones up to 420 CSS pixels use a 72-pixel-wide Z beside
a vertical column of the other buttons, preserving separate left-stick space.
This supersedes the former 104×48 horizontal Z. The original upper docking on
Files is superseded by the hidden right-side controls described above.
Edge/WebKit touch acceptance passes upright size, 320/390/844/1024 viewport bounds
and input/release behavior; Edge checks also exercise both ends of Z. Chrome's
optimized actual-ROM touch audit passes menus/Dam, movement, firing/drag look,
watch, pause/options, audio and phone/tablet bounds. Evidence is
`build/file-menu-touch-*` and `build/web-files/touch-game`; next action: publish
through main, retaining physical iPhone/iPad acceptance as a separate limit.

**Translucent N64 buttons, 2026-10-27:** Replaced the opaque A/B/Z/Start color
fills with 50% alpha, retaining the existing highlights, solid white labels,
controller colors, shapes and hit areas. This is confined to `web/src/touch.css`;
input behavior and native render inputs do not change. The background rule wins
over generic hover styling to preserve transparency while hovered or held.
Edge/WebKit control checks and production assembly/allowlist pass; Chrome's
actual-ROM touch audit passes and its game captures show the translucent buttons
with solid labels. Private evidence is `build/web-touch/opacity-{edge,webkit,game}`.
Native gallery freshness is unchanged. Next action: confirm readability and
visibility on physical iPhone/iPad hardware within the existing preview limits.

**N64 controller layout, 2026-10-27:** Added a saved Touch layout selector beside
the touch-control toggle. N64 controller is the default, with blue circular A,
green circular B, red circular Start and gray rectangular Z on the right.
The existing native button bridge supplies their actual N64 bits; no runtime
enum, engine, desktop or render inputs change. Left analog movement, right
drag-to-look, Z-and-drag firing, toggle Aim and weapon switching remain.
Modern actions retains the previous bespoke controls and More tray. Both layouts
retain menu navigation and browser Pause/Options. Switching layouts clears
contacts and latched input; both preferences persist independently of game files.
TypeScript, 154 unit tests, the synthetic Wasm button bridge, production site
assembly/allowlist and Edge/WebKit fixture checks pass. The fixtures cover native
button IDs, colors/shapes, menu mode, independent inputs, switching while held,
preference reload and 320/390/844/1024-pixel layouts. Private fixture evidence is
`build/web-touch/n64-{edge,webkit}`. Chrome actual-ROM acceptance also passes
native A menus into Dam, simultaneous movement/look/Z, Aim, Start watch,
Pause/Resume, Options, audio and portrait/tablet bounds. Evidence is private under
`build/web-touch/n64-game`, using the assembled frontend and existing optimized
runtime. Standards and unchanged native gallery freshness pass. Next action:
confirm reach/interruptions on physical iPhone/iPad/Android; desktop WebKit
automation remains distinct from physical-device support.

**iPhone gesture corrections, 2026-10-26:** Added a menu gesture surface that
forwards SDL cursor motion without a mouse press. Native Accept is pulsed on
stationary release only; moving more than 10 CSS pixels cancels selection for
the whole gesture. Added non-passive touch/gesture cancellation on the overlay
to supplement CSS zoom prevention without restricting launcher zoom. Extended
the active overlay's hit area so gaps between controls cannot bypass that guard.
Centralized contact cleanup at document capture phase, including owner capture
loss, an empty-touch-stream fallback for missing pointer terminals, stale-owner recovery
and explicit capture release. Hiding/pagehide now also clears the overlay state.
The previous element-only release path could latch both the stick owner and
movement after a missed terminal event; the exact physical-iPhone interruption
is not reproduced. Focused sources are `touch-contacts.ts`, `touch-menu.tsx`,
`touch-controls.tsx`, `touch-input.ts`, `touch.css` and the fixture/audit; `player.tsx`
passes the existing canvas. No engine or rendering inputs change.
TypeScript, 148 unit tests, production assembly/allowlist and Chromium/WebKit
fixture checks pass. Regressions cover repeated Fire taps and stable page scale,
non-passive touchend prevention, pan-out-and-back without selection, tap-up
selection, missing pointer terminals, descendant capture loss, document releases,
stick reuse, multi-contact independence and retained phone/tablet layouts.
Private fixture captures remain under `build/web-touch/ui`.
Chrome real-ROM touch acceptance passes menus into Dam, simultaneous movement,
look and Fire, Watch, manual/focus Pause/Resume, Options, audio and layouts;
private evidence is `build/web-touch/iphone-fixes-final`. This uses the existing
optimized runtime with the rebuilt frontend. Standards checks report zero
findings. Next action: confirm repeated firing, menu panning and interruption
recovery on a physical iPhone.

**Primary weapon switch, 2026-10-25:** Added an accessible gun-icon Switch weapon
button above the movement stick, using the existing next-weapon action on all
touch devices. More retains Weapon + and Weapon −. Shared stick sizing keeps
the button separated from movement; the More grid uses three columns below
361 CSS pixels to avoid overlap. Gameplay-only actions remain hidden in menus.
Changes stay in `touch-controls.tsx`, `touch.css` and the existing pointer audit;
no native, storage or render inputs change. TypeScript, 144 unit tests, production
assembly/allowlist and Edge/WebKit fixture checks pass, including repeated
press/release, retained More buttons and 320/390/1024-pixel layouts. Private
screenshots are `build/web-touch/weapon-ui-{edge,webkit}`. Next action: confirm
thumb reach on physical phones/tablets; the existing device-preview limits apply.

**Focus and look correction, 2026-10-25:** Canvas-only blur from touching an
on-screen button no longer becomes Ready to continue. Window blur and hidden-page
events still pause/reset input. Touch pitch now follows mouse Upright/Reverse
policy, including the explicit Upright bootstrap fix in WEB-010. The unit focus
regression and synthetic C bridge check both behaviors. Chrome and audio-enabled
Linux WebKit actual-ROM audits inject canvas blur on every control press and
pass touch menus into Dam, movement, Watch, manual Pause/Resume, Options, audio
and portrait/tablet layouts. Chrome additionally passes simultaneous movement,
look and Fire, plus window-blur pause. Evidence is private under
`build/web-touch/focus-{chrome,webkit}`. Physical iOS remains experimental.

**Status:** Implemented; automated acceptance passes. Physical-device preview
remains experimental.

User-approved extension to the desktop preview: on-screen controls for iPhone,
iPad and Android without keyboard/mouse. Added a browser-only virtual input
adapter and small controller/movement hooks, analog movement, drag-to-look,
multi-pointer actions, toggle ADS, fire-and-drag turning, watch/menu navigation
and pause/options. Touch mode has a
saved override, bypasses Pointer Lock, respects safe areas and resets on
cancellation/focus/mode/room transitions. Native input and storage remain intact.
Visible/layout viewport bounds contain controls during rotation/browser chrome
changes; touch gestures resume the SDK's suspended audio context. Source
ownership and paths are FORK-028.

**Verification:** 127 unit tests, TypeScript, site allowlist/Wasm digest and the
synthetic Wasm touch bridge pass. Edge and Windows WebKit ROM-free UI checks
cover pointer ownership/cancellation, menu mode, toggle Aim, More/Pause/Options
and portrait/tablet bounds. Chrome real-ROM acceptance enters Dam using only
touch menus, verifies simultaneous movement/look/fire, Watch, manual and focus
pause/resume, Options, sound and layout. The desktop control-transition audit
also passes genuine tab-focus and cutscene/control transitions. Optimized Wasm
and 275/275 strict-callback translation units pass. Native ADS, HUD, wardrobe,
upstream-merge and state regressions pass. The native gallery regenerated in an
isolated checkout with zero changed image cells; staged freshness verifies.
Private evidence is under `build/web-touch`; ROMs and captures are not published.
The Pages workflow now includes the touch bridge and ROM-free UI regressions.

**Limits / next action:** Physical iPhone/iPad/Android testing is still needed
for device performance, OS interruptions and real safe-area/browser-chrome
behavior. Desktop WebKit requires simulated touch capability and resize events;
its driver cannot establish physical iOS support or simultaneous touch gameplay.
Windows WebKit exposes no Web Audio API; Linux WebKit provides an audio-enabled
additional test host and passes the real-ROM menu, movement, Watch,
Pause/Resume, Options, audio and layout integration checks. Continue with
physical-device acceptance and tune controls
from that evidence without changing campaign storage or desktop capture policy.

- 2026-11-06 touch-cancel check under load: one CI run (42279844036, audits run
  side by side) read stale stick movement right after a CDP `touchCancel`. The
  controls cannot re-apply movement after a handled cancel, and locally neither
  the failure nor an early CDP acknowledgement reproduced (throttled and loaded
  runs, a 600-round probe). The audit now waits for each expected state after a
  dispatched touch instead of reading once; see FORK-028.
