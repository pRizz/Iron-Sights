# FORK-123 — Apple TV build plan

**Status:** Accepted by the owner on 2026-12-07, all seven decisions as
recommended. Documentation only: nothing is built for tvOS in the
repository. TV-001's plan is accepted (2026-12-07) and not started.

**Inherited behaviour:** Upstream Project Midas has no Apple TV build. The
64-bit plan (FORK-089) named "the owner's Apple TV and self-building
developers" as its first target, with no App Store distribution
(2026-11-15), and the macOS plan (FORK-093) ended with
[the Apple TV hand-over](../scripts/port/apple_tv_handover.md).

**Now:** [The Apple TV plan](../scripts/port/apple_tv_plan.md) follows the
macOS plan's form: why, goals, non-goals, anti-goals, constraints, what
was measured, approaches, design, verification, five milestones (TV-001
headless on the tvOS simulator, TV-002 the app in the simulator, TV-003
player data, input and what tvOS lacks, TV-004 on the owner's Apple TV,
TV-005 the builder's guide and CI), seven decisions for the owner, what
is left to the builder, what is needed from the owner, and a status
table. Its recommendations: self-build only, as decided; OpenGL ES 3 as
the browser build uses it, with ANGLE as the fallback; SDL2 2.32.10 with
a pinned patch for UIKit's scene life cycle; the builder's ROM copied
into the app on their Mac and nowhere else; saves and settings in the
system's preferences, which survive a cache purge; crash reporting off on
tvOS; tvOS 17 as the oldest.

*What was measured (2026-12-07, `main` e81d798, the owner's Mac, Xcode
27.2 with the tvOS 27.2 SDK, simulator SDK and runtime; scratch folders
outside the repository; no Apple TV).* The SDK still ships OpenGL ES 2
and 3, deprecated since tvOS 12, and marks `fork`, `vfork`, the `exec`
family and `posix_spawn` unavailable; it has no AppKit and no libcurl.
SDL2 2.32.10 from the pinned archive builds static for the tvOS device
and simulator (266 steps, about 15 s each) with UIKit video, OpenGL ES,
Metal, MFi and HIDAPI joysticks and Core Audio. Compiled for tvOS with
`-fsyntax-only`, the macOS headless and video trees' commands fail in
seven files for three causes: `fork` and `exec` in `weapon_worker.cpp`,
`posix_dialog.cpp` and `save_transfer.cpp`; SDL's Cocoa window handle in
`save_transfer.cpp`, `gfx_sdl2.cpp`, `input_pc.c` and `video.c`; Core
Graphics cursor calls in `port_macos.c`; the renderer compiles. A probe
built with SDL2 for the Apple TV 4K (4th generation) simulator stopped at
launch in UIKit's check for scene life cycle adoption, which the 27 SDK
enforces and SDL2 2.32.10 lacks; an `Info.plist` scene manifest alone
did not pass it. A scratch copy of SDL2 that attaches its window to the
connected window scene, with a scene delegate in the probe, drew an
OpenGL ES 3.0 context (`OpenGL ES 3.0 APPLE-24.0.2`, the simulator's
"Apple Software Renderer", GLSL ES 3.00) at 3840 x 2160, with the
`uikit` video and `coreaudio` audio drivers. SDL's preference path there
was under `Library/Caches`. The simulator was shut down and the probe
uninstalled afterwards; the probe's three crash reports are in
`~/Library/Logs/DiagnosticReports`.

*Accepted (2026-12-07).* The owner accepted all seven recommendations
and named the device: an Apple TV 4K, model A2843 (third generation,
128 GB), on tvOS 27.2.1, with PS5 DualSense controllers to pair. The
plan's status, decisions, input, verification and owner sections say
so, and `AGENTS.md` gained a bullet pointing at the plan, in place of
the macOS bullet's "gets its own plan after it".

*TV-001 planned (2026-12-07, `main` e1881f6).*
[TV-001's plan](../scripts/port/apple_tv_tv_001.md) has eight tasks: a
tvOS toolchain file (`cmake/tvos.cmake`, tvOS 17, no bundle), a
simulator helper (`scripts/port/tvos_sim.py`), the five places the
harnesses start the game, the missions and play sets, the sanitizers,
the simulation comparison with aarch64 Linux, a CI link step and the
close; three decisions for the owner (an environment variable for the
harnesses, keeping `-undefined dynamic_lookup`, the CI step now), all
three accepted as recommended on 2026-12-07. Its
measurements, on scratch trees from the unedited checkout: every one of
the 395 headless C files compiles for tvOS, so the parent plan's three
headless failures were its syntax-only run's artefact, and the Core
Graphics cursor calls are video-only (moved to TV-002); the configure
stops only at `CMakeLists.txt:69`, the Apple Silicon check, because a
cross build leaves `CMAKE_SYSTEM_PROCESSOR` empty; with it set the
simulator and device trees link (`OK: 705 weak references, 0 strong`,
`platform TVOSSIMULATOR` and `TVOS`, `minos 17.0`), adding only the
linker's `-undefined dynamic_lookup is deprecated` warning to macOS's.
Through `xcrun simctl spawn` the 600-frame boot exits 0 with every arena
above 4 GB, Dam runs 1,800 frames in 30 s, four Dam runs at once pass
in one simulator, and the game's root and save are beside the
executable. `simctl spawn` starts the child in the device's data folder,
passes only `SIMCTL_CHILD_` variables, passes an exit status through,
turns a signal into 128 + n with a line of its own, and ends the child
when it is killed. The `GE_COMPARE` and `GE_SANITIZE` trees build and
boot 600 frames (the latter with the tvOS simulator's ASan runtime and
no report). The simulator was shut down afterwards.

**Sources:** `scripts/port/apple_tv_plan.md` (new),
`scripts/port/apple_tv_tv_001.md` (new), `AGENTS.md`,
`scripts/port/apple_tv_handover.md` and `scripts/port/macos_plan.md`
(link to it).

**Validation:** Documentation only. The measurements above are the plan's
inputs, taken on scratch copies; nothing in the repository was built for
tvOS. `fork_inventory.py` and the relative links were checked.
