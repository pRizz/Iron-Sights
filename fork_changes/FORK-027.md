# FORK-027 — Small upstream hooks and focused fork modules

**Status:** Implemented.

Repo guidance now prefers focused fork/platform files and small explicit hooks
in upstream-owned code, preserving upstream layout and names and avoiding
unrelated formatting/refactors. Separation is conditional on a clear boundary
and equivalent behavior; it must not add needless indirection or weaken ABI or
render contracts. This is fork-local guidance outside the managed standards.

Applied that rule during FORK-026: PC sight policy moves from `gunfire.c` into
`port/src/port_sight.c`, using the existing fork HUD interface; the original N64
path stays in place. Browser shader preparation moves from `gfx_pc.cpp` into
`port/web/shader_prewarm.inl`; SDL browser pause/metric functions move from
`audio_pc.c` into `port/web/audio_bridge.inl`. These two private includes retain
access to renderer/audio static state without exposing engine internals through
new public APIs. Their narrow include sites are intentional shared-file hooks.
The browser's parallel shader batch follows the same pattern:
`port/web/shader_parallel.inl` is included at the end of `gfx_opengl.cpp`
(FORK-025) and reuses that file's split shader build/finish steps. Since FORK-130's third round it reuses the retained twin's split
steps as well (`gl_ret_program_issue`, `gl_ret_program_finish`).
The native audio-reset hook stays beside upstream pacing state; small metrics
hooks remain at validation, command execution and first nonzero output.
The common CMake port-source glob picks up the sight module automatically.

**Sources:** [agent guidance](../AGENTS.md), [contributing](../CONTRIBUTING.md),
[sights](../port/src/port_sight.c), [HUD interface](../port/include/port_hud.h),
[browser shader helper](../port/web/shader_prewarm.inl),
[browser shader batch](../port/web/shader_parallel.inl),
[browser audio bridge](../port/web/audio_bridge.inl).
**Validation:** FORK-026 build, sight/projection, native render and browser
lifecycle checks cover these boundaries. No unrelated game subsystem is split.
