# FORK-014 — Solo suspend points and restore/undo controls

**Status:** Implemented.

Added four manual slots per campaign folder, a separate quicksave and one
undo-load image. F6 opens Suspend Points, F5 quicksaves, F9 quickloads and F8
undoes a load; all actions are rebindable for keyboard/controllers. The watch's
Gameplay > Iron Sights page also opens the menu (FORK-044). Rows show mission,
difficulty, save date/time
and elapsed mission time. Manual overwrite requires confirmation. Loads first
preserve the running mission as an undo point, then resume gameplay immediately.
Compact three-second toasts identify saved/loaded manual slots, quicksave or
undo-load and their mission, fading over the last half-second. A new action
replaces the previous toast; the automatic pre-load undo capture is silent.
This replaces the initial full-screen restored-state confirmation/pause.
The fully opened watch can be saved; resuming a saved watch closes it through
the existing animation. Saving is solo-only, alive, outside cutscenes/demo
playback. Loading after death or from the title screen is supported. Campaign
saves, profiles and settings are not rolled back.

This is an exact-executable/ROM native memory-image format, with a generated
registry of owned engine sections, fixed game/asset arenas and converted live
ROM data, including its background conversion registry so later stage changes
remain coherent. Native host state, renderer objects, stacks, diagnostic heap
pointers, settings and campaign data are excluded. Link-map registration is embedded in
Windows/Linux executables at build time. ROM directory storage is stable across
processes, the original ROM fingerprint is retained before conversion, and the
Linux main arena requests the same fixed address as Windows. Loads validate all
headers, descriptors, sizes, build/ROM fingerprints and payload CRCs before
applying. Writes sync a temporary file, preserve a backup and atomically replace
the prior slot. Rendering is synchronized before replacing the world; graphics
caches, queued PCM and input/HUD presentation reset afterwards.
Menu keys are held out of ordinary gameplay bindings until released; closing
the slot menu waits for a fresh input sample, preventing Enter/confirm from also pausing or
switching weapons. No rewind, automatic checkpoint, thumbnails or cross-build
migration in this version.
Local images are ignored by Git.

The issue #4 investigation reproduced green/gray striped textures on Aztec smoke
after quickload. The saved texture bytes already contained frame display-list
commands: AR33 ADS transitions had exhausted the auxiliary frame pool
(FORK-017). Quickload's existing GPU-cache invalidation exposed those damaged
CPU pixels. The allocator fix prevents this overwrite; it does not change the
snapshot format or weaken exact-build compatibility. The opt-in
[effect audit](../port/src/port_state_effects_audit.c), called at the existing
save-command boundary, checks effect texture bytes before/after ADS and repeated
loads, then captures baseline and two restored sequences. Its
[isolated launcher](../scripts/port/audit_state_effects.ps1) supports stage/spawn,
tick rate, threaded rendering, MSAA and active effects at save time.
At the recorded Aztec camera, 60 Hz synchronous and 120 Hz threaded/MSAA-2
same-session runs passed all 24 captures and source-byte checks. The separate
fresh-process Dam/Facility native arm crash observed during that investigation
was subsequently fixed by FORK-036's arena-backed cache ownership registration;
the threaded fresh-process audit now passes. This does not change the snapshot
format or relax exact-build compatibility.

**64-bit builds (LP64-007 Task 5, 2026-11-24).** Suspend images record 32-bit
addresses, so 64-bit builds link [the stand-in](../port/src/port_state_unavailable.c)
instead of the save engine. `port_state.h` defines `PORT_STATE_AVAILABLE`, 0 when
`IS_64_BIT` and 1 otherwise (the browser build keeps 1 and its own message). At
64 bits Watch > Gameplay > Iron Sights draws the row as `Suspend Points:
unavailable` (`portStateRowLabel()`, an inline the watch page calls only inside
`#if !PORT_STATE_AVAILABLE`, so the 32-bit program keeps its bytes); choosing it,
or pressing a suspend key (F6, F5, F9, F8 or their binds), shows "Suspend points
are unavailable in 64-bit builds. Campaign saves work as usual." and logs it as a
`ge: suspend:` line, as `port_state.c`'s notices are logged. Nothing waits for
an answer and play continues. Before this change the stand-in's frame hook called
only `portGraphicsFrame()`, so at 64 bits the four suspend keys were never taken
and did nothing; it now calls joy_port.c's `portStateInput()`, as the 32-bit
frame does, which takes them and still runs `portGraphicsFrame()`. The four bind
rows and every `midas.ini` key stay. Not driven: a mouse click on the row (the
replay has no click record; a label click takes the watch's Z|A path, which calls
the same `portWatchActivateRow` as the pad's A) and browser touch (the browser
build is unchanged). FORK-089's LP64-007 Task 5 note has the runs.

**Sources:** [save engine/menu](../port/src/port_state.c),
[64-bit stand-in](../port/src/port_state_unavailable.c),
[API](../port/include/port_state.h), [registry generator](../scripts/port/embed_state_layout.py),
[CMake](../CMakeLists.txt), [frame integration](../src/boss.c),
[arena handling](../port/src/pcsched.c), [ROM loader](../port/src/romdata.c),
[input actions](../port/src/joy_port.c), [native input](../port/src/input_pc.c),
[watch pages](../port/src/port_watchpages.c), [render barrier](../port/src/video.c),
[native audio](../port/src/audio_pc.c), shared HUD panel/text helpers and aim gates,
[README](../README.md), [INI reference](../tools/midas_ini_help.txt),
[format/validation guide](../scripts/port/save_states.md), [.gitignore](../.gitignore).
**Checks:** ROM-free [codec/compatibility and input tests](../scripts/port/test_states.sh),
[layout tests](../scripts/port/test_state_layout.py), and existing ADS/HUD tests
passed. Windows and Linux builds passed; the main Windows executable was
rebuilt. The isolated [runtime audit](../scripts/port/audit_states.ps1) passed with
synchronous and threaded rendering: four manual slot restores, quickload,
undo-load, death recovery, watch-menu saves, fresh-process Dam/Facility and
title-screen restores, movement after restore, returning to a previously loaded
stage and restoring again, and damaged-file rejection without world changes.
Probes compare player/character records, mission time, equipped weapon and RNG
seeds at restore. Captures checked the slot menu and resumed gameplay. The toast
revision adds unit coverage for immediate resumption, labels, replacement and
real-time fade duration, and updates the runtime audit to resume without any
confirmation input and capture save/load notifications. Revision unit tests,
ADS/HUD tests, both builds and full Windows audits with synchronous/threaded rendering
passed; captures checked manual-save, quicksave and loaded-slot toasts with
gameplay visible. Linux was compile-checked; gameplay audits ran on Windows.
