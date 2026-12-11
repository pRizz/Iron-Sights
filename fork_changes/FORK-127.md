# FORK-127 — DualSense adaptive triggers

**Status:** Designed on 2026-12-11 and approved by the owner; being built
on branch `claude/dualsense-trigger-feedback-1c9294`, not yet on `main`.
The design is [adaptive_triggers_design.md](../scripts/port/adaptive_triggers_design.md).
The build plan is [adaptive_triggers_plan.md](../scripts/port/adaptive_triggers_plan.md).
Built so far: the core module and its tests (Tasks 1 and 2). Nothing calls
it yet, so the game behaves as before.

**Inherited behaviour:** Upstream drives a controller's rumble motors only
(`portInputRumble` in `port/src/input_pc.c`, `SDL_GameControllerRumble`).
A DualSense's fire trigger is free, and fires once its pull passes
`[input] trigger_threshold` (10% of the pull by default), like any pad's.

**Now (planned):** with a DualSense connected directly through SDL, the
trigger bound to fire gets Sony's "adaptive trigger" effects:
- a Weapon effect (resistance, then a break) whose pull depends on the
  weapon class, with the shot fired at the break instead of at
  `trigger_threshold`;
- a rattle at the gun's rate of fire while an automatic weapon, or a
  dual-wield hold of both guns, keeps firing;
- a slack trigger whenever the gun cannot fire (empty, reloading, switching,
  between a slow gun's shots, locked controls);
- the effect cleared whenever play stops and on quit.

Effects go through `SDL_GameControllerSendEffect` everywhere, plus Apple's
`GCDualSenseAdaptiveTrigger` on macOS and Apple TV, whose status reports the
break exactly (owner decision, 2026-12-11). Three rows on Iron Sights >
Combat Feedback, defaulting to on: Adaptive Triggers, Trigger Break Point,
Automatic Rattle. The browser build, Steam Input and Linux without hidraw
access keep today's behaviour.

**Sources:** [port_trigger_feel.h](../port/include/port_trigger_feel.h)
and [port_trigger_feel.c](../port/src/port_trigger_feel.c) hold the
weapon classes (`portTrigClassForItem`), the settings' effect on each
class's pull (`portTrigWeaponFx`, `portTrigRattleFx`) and the 11-byte
DualSense effect block (`portTrigEncodeDs5`), and each pad's state
(`portTrigPadUpdate`): the effect wanted, whether to send it, and the fire
point. The fire point is a latch: it fires at the break and re-arms only
when the trigger is let back below the pull's start. A finger already past
the break never fires a gun whose break it did not feel: after play
resumes, after a reload or draw it was pulled through, or after a switch to
a gun with another pull. A hold that broke a felt break stays down through
the gun's slack between shots, so automatic fire continues. The rest of the planned
sources are listed in the design.

**Validation:** `bash scripts/port/test_trigger_feel.sh` (ROM-free; run
by the Windows release workflow) checks the classes, strengths, break
shifts, rattle and the encoded bytes; on the Mac it runs the 64-bit half
only. Still to come: the design lists the unit tests and the owner's
hardware checks (DualSense on Windows, macOS and Apple TV).
