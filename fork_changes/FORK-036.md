# FORK-036 — Buffer and memory-safety audit

**Status:** Repository-wide audit completed with targeted fixes and explicit
remaining risks; this is not a whole-program memory-safety guarantee.

The repository-wide [audit record](../scripts/port/buffer_audit.md) separates
confirmed defects, defensive gaps and tool/runtime coverage. The reproducible
[inventory](../scripts/port/audit_buffers.py) classifies tracked engine, platform,
renderer, audio, web, tooling, generated and vendor sources and records sites
for unbounded text, memory operations, allocation, binary I/O and fixed arrays.
Reports are ignored local artifacts; lexical matches do not establish defects.
Cppcheck used actual Linux/Windows video compilation databases (287/288 units).
Parser gaps and untriaged legacy candidates remain documented rather than
being reported as clean. The audit preserves upstream/N64 layout and the
hand/arm contracts; it adds no new settings or geometry changes.

Native bank allocation and resize now use checked remaining capacity, validate
bank indices and fail diagnostically rather than wrap or spin. Both high-arena
alignment paths reject wraparound. Model conversion validates complete node
metadata before reading fields, and audio preflights DMEM spans, short-list
diagnostics, predictor indices and derived resampler/history accesses.
Capacity-preserving shader helpers replace unbounded appends. The renderer
checks vertex/triangle, matrix and light limits in release builds and copies
only the eight bytes actually owned by ambient lights. Native token buffers,
character exhaustion, visible-room insertion/diagnostics and multiplayer
ammo-slot indices are bounded; a missing Files controller return is supplied.

The fresh-process arm failure found during issue #4 was a separate ownership
gap: restored high-arena bytes did not restore their model-header/cache owners.
Arm/grip state and explicitly selected arena-backed texture/crosshair symbols
now travel with the world; host heap copies, settings, files and GPU state stay
process-owned (FORK-014/FORK-017). The headless adapter supplies the missing
no-device stubs needed to link and run the sanitizer target.

**Sources:** [bank guards](../port/src/port_memp.c), [bank API](../port/include/port_memp.h),
[engine hooks](../src/memp.c), [high mappings](../port/src/pcsched.c),
[model conversion](../port/src/romfile_model.c), [audio spans](../port/include/port_audio_bounds.h),
[audio interpreter](../port/src/audio_pc.c), [shader text](../port/fast3d/shader_text.h),
[shader builder](../port/fast3d/gfx_opengl.cpp), [graphics spans/light
copy](../port/fast3d/gfx_memory.h),
[renderer hooks](../port/fast3d/gfx_pc.cpp), [tokens](../src/token.c),
[characters](../src/game/chr.c), [ammo](../src/game/prop.c), [visibility](../src/game/bg.c),
[Files controller](../src/game/front.c), [snapshot
ownership](../scripts/port/embed_state_layout.py),
[headless defaults](../port/src/headless_stubs.c), [weak adapters](../port/src/libultra_shim.c).

**Validation:** [ROM-free regression runner](../scripts/port/test_buffers.sh)
executes real implementations under optional 32-bit ASan/UBSan, including
10,000 malformed model inputs, overflow/one-past/canary cases and
[audit-tool tests](../scripts/port/test_audit_buffers.py). The
[Windows workflow](../.github/workflows/windows-release.yml) runs it with sanitizers.
The report records successful all-20-mission headless startup samples and the
sanitizer exclusions. Existing ADS, wardrobe, HUD, suspend, merge, campaign
backup and HD-texture checks passed; backup/HD codecs also ran in both native
word sizes under ASan/UBSan. Native Aztec ADS/quickload effect checks passed all
24 captures and source-byte checks; representative fire/smoke was inspected.
Fresh-process Dam restoration from Facility passed with threaded rendering.
Windows/Linux video and optimized Wasm builds passed, along with 176 browser
unit tests. The reference gallery regenerated all 72 views and 35 icons with
repeated samples and an independent second pass: zero changed image cells.
The final executable passed full synchronous suspend checks (all slots,
quick/undo/death, watch save, cross-mission/title restore and truncated-image
rejection) and threaded fresh-process Dam/Facility restoration.
The final 120 Hz threaded/MSAA-2 Aztec effect audit and a fresh Facility-process
restore of that Aztec snapshot each passed all 24 captures and texture-byte
checks; a restored fire/smoke capture was visually reviewed.

**Leak detection (2026-11-07, on `91640bc`):** the original samples ran with
`detect_leaks=0`. `audit_buffers.py --mission-smoke --leaks` now runs them with
LeakSanitizer and the checked-in [suppressions](../scripts/port/lsan_suppressions.txt),
and fails a mission on a leak report as well as ASan/UBSan output. A
[renderer run](../scripts/port/leak_audit_video.sh) covers a `GE_VIDEO=ON` plus
`GE_SANITIZE=ON` i686 build under Xvfb and Mesa softpipe in
`midas-linux-release`; that configuration links without `headless_stubs.c`.
The headless sanitizer target had stopped linking because the FORK-048 hit-map
probe sets the renderer's `ge_shot_force`; `headless_stubs.c` now defines it.
No run reported a leak: all 20 headless missions, a 14,000-frame title with two
attract-demo stage changes, multiplayer, settings writes, a console command and
the hit-map debrief headless; title, Dam (render thread off and on), Facility,
Aztec, Frigate, Cradle, two-player Temple, the hit-map debrief and the
in-process icon stage with the renderer; and 17 ROM-free suites built with
ASan/UBSan/LSan wrappers. The suppressions file therefore has no active entry;
it records why the deliberate never-freed singletons (they stay reachable)
need none and how a future third-party entry must be scoped. LSan sees only
orphaned heap blocks at exit, not reachable caches that grow, GL objects or the
mmap'd arenas, and MinGW has no LSan. The [audit
record](../scripts/port/buffer_audit.md#leak-detection)
lists the method, rerun commands, runs and gaps. The gallery fingerprint was
regenerated for the stub change with zero changed image cells. The audit-tool
tests cover the leak option and verdict.

On the `upstream-1.1.0` branch (FORK-148, UPS-003 Task 10, 2026-12-29)
`scripts/port/leak_audit_video.sh`'s header names `lib/libSDL3.so.0` as
the library the executable's folder must hold. The mission smoke under the
sanitizers passes 20 of 20 on the branch's headless Linux x86_64 game
(FORK-089); the leak audit with video was not run there.
