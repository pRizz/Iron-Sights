# FORK-026 — Upstream 1.0.2b integration

**Status:** Implemented; local acceptance passes.

Merged upstream `9062f9f120b7f64d39e5db59500ed50e8e7a6686` into the fork
based on `dde3aaa63b8aeb427d9212f0521ae12e8b98cd3f`. This deliberately advances
the comparison baseline from 1.0.1 `6be5920beed453b6a81fdf9935fb9851928b718d`
to 1.0.2b. The original fork history is retained by a merge, rather than copied
or squashed upstream patches.

The imported audio retry/pacing rewrite, high-tick aiming/zoom/effect fixes,
collision fixes, startup swirl fix, controller improvements, Project64 EEPROM
import, optional Weapon FOV/HUD Scale/armor pickup HUD, setting help, FPS display,
fast watch and new watch up/down controls are **upstream work**. Their inherited
source, changelog, ABI guide, launcher/settings documentation and expanded
dependency notices remain attributed to upstream. The browser's supported
campaign-backup boundary does not gain raw EEPROM upload UI from that import.

Fork resolutions preserve ADS/sprint, calibrated hands/arms, vector sights,
feedback HUD, mission/cheat hints, suspend points, fonts and web lifecycle/storage:

- Existing fork action IDs 21–25 retain their meanings; upstream watch up/down
  append at 26/27 in both action tables. Keyboard defaults are Up/Down.
- Optional Weapon FOV retains upstream hip-fire presentation and projectile
  placement. Its projection blends back to the world projection during ADS,
  preserving the fork's fully raised sight calibration and watch face mapping.
  The near-depth hand/sleeve pass receives the same selected gun projection,
  retaining its XY aim correction instead of overwriting it with the world view.
  Weapon FOV remains off by default. HUD Scale scales vector sight strokes
  around the same aim point; it remains off by default.
- The vector sight path supersedes upstream's sprite/texel construction; no
  ROM-derived target table is embedded. Enhanced font upload remains before
  upstream's dynamic ordinary-texture buffer allocation.
- Audio uses upstream retry/pacing instead of the former permanent-failure flag.
  Browser metrics report retry failures, and pause/resume/suspend restore clear
  queue, field/clock credits, stall tracking and drift trim before restarting.
  Instrumentation records one execution per mixer frame.
  SDL's browser fallback retains the pre-merge 512-sample period through
  `port/web/audio_config.h`; upstream's new 256-sample native period gives only
  5.3 ms at a 48 kHz Web Audio context and caused audio-block discontinuities.
  FORK-041 supersedes ScriptProcessor as the normal browser output.
  Native device timing stays upstream-owned. Private real-ROM audio-quality
  tooling records rendered samples in an AudioWorklet, downstream of the output,
  rather than treating nonzero callback samples as continuity proof.
  It checks idle Dam, Watch, pause silence and sound recovery; WAV evidence stays
  local. ROM-free continuity-metric regressions run with the web unit suite.
  The audit asserts native Watch state and holds its P-key pulse across input
  polls so a same-tick key-down/up pair cannot silently skip that coverage.
- The fork's uppercase `README.md` supersedes upstream's lowercase filename,
  avoiding a Windows case collision while retaining fork setup and identity.
  The fork's mission timer stays off by default with cheat/best-time detail;
  other deliberate fork defaults remain unchanged.

**Sources:** [upstream changelog](../CHANGELOG.md),
[upstream ABI guide](../docs/port/abi-and-portability.md),
[input](../port/src/input_pc.c), [actions](../port/src/joy_port.c),
[audio](../port/src/audio_pc.c), [gun projection](../src/game/gunfire.c),
[browser audio period](../port/web/audio_config.h),
[audio quality audit](../web/tools/audio-quality-audit.mjs),
[render-thread probe](../web/tools/audio-quality-worklet.js),
[continuity metrics](../web/tools/audio-quality.mjs),
[continuity regression](../web/tools/audio-quality.test.mjs),
[sight policy](../port/src/port_sight.c), [renderer](../port/fast3d/gfx_pc.cpp),
[settings](../port/src/video.c), [option help](../port/src/port_option_help.c),
[INI help](../tools/midas_ini_help.txt), [notices](../tools/THIRD_PARTY_NOTICES.txt),
[integration regression](../scripts/port/test_upstream_merge.c),
[regression runner](../scripts/port/test_upstream_merge.sh),
[arm contracts](../scripts/port/arm_rendering.md),
[visual audit](../scripts/port/audit_ads.ps1),
[native CI](../.github/workflows/windows-release.yml).
**Validation:** Native Windows build and optimized Wasm build pass; strict Wasm
callback compilation passes 274/274 C units. ROM-free ADS, wardrobe, HUD, mission
cheat, suspend, image-bank and collision checks pass. New integration checks cover
Weapon FOV/ADS/watch projection and vector sight visibility/colour/HUD scale;
ADS tests lock action IDs and exercise upstream watch navigation. Actual-ROM
native suspend write/restore/relaunch passes. Windows and Linux video builds
pass. Fresh Clang recovery reproduces all 205 generated declarations exactly.
The final gallery passes two independent processes for 72 views and 35 icons,
with zero changed image cells. Weapon FOV at wide FOV 110 passes PP7/AR33
raise/lower and dual-PP7 captures; wrist joins and sight alignment were reviewed.
Edge passes real-ROM insertion/flight, Dam movement/audio/watch/focus, durable
reload and cached automatic startup, plus native Exit Game/retreat/warm resume
and save-management restart. Chrome passes uninterrupted cutscene-to-control,
watch/capture/focus recovery, loading UI and first/cached shader preparation
before graphics. Linux Firefox passes actual campaign/profile/settings backup,
reload/restore, ROM recall/removal, Dam capture/audio/focus/watch. TypeScript,
119 browser unit tests, Python tooling checks and artifact allowlist/hash policy
pass. Safari remains experimental. Private evidence is in `build/merge` and
`build_win/hand-gallery-337riqu0`; local checks are not a publication claim.
Audio follow-up: the 48 kHz Chrome comparison found 34 sample jumps above 0.15
over 12 seconds in the 256-sample build, all on 128-sample render boundaries.
The pre-merge and restored 512-sample builds had zero such jumps. Final Chrome
has no silent gaps; Edge's final run has two isolated 128-sample silent quanta
(2.7 ms each), with zero large sample jumps. Watch/pause/resume checks
pass in both browsers, including exactly silent paused output. TypeScript and 130 web unit tests
pass; optimized Wasm and native Windows builds pass. Fresh independent gallery
passes change no image cells. Private evidence is in `build/web-audio`.
Startup repair (2026-12-19): the quality audit had stopped at startup since
the browser's icon stage; FORK-019 has the cause and the shared start the
audit now calls. On the runtime built from commit `12176e5b`, three
headless Chrome runs passed: no gaps or jumps in 12 s of idle Dam (peak
0.217 to 0.218), Watch peak 0.185 to 0.205, paused output exactly zero and
0.211 to 0.224 after resuming. With the page's pause made to do nothing the
audit failed on "Paused output was not silent".
