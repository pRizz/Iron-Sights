# FORK-127 — DualSense adaptive triggers

**Status:** Designed on 2026-12-11 and approved by the owner; not built.
The design is [adaptive_triggers_design.md](../scripts/port/adaptive_triggers_design.md).
The build plan is [adaptive_triggers_plan.md](../scripts/port/adaptive_triggers_plan.md).
No game code has changed yet.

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

**Sources:** the design document above. The planned sources are listed
there.

**Validation:** none yet; the design lists the unit tests and the owner's
hardware checks (DualSense on Windows, macOS and Apple TV).
