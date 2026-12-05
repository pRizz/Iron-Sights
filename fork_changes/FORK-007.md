# FORK-007 — Optional combat feedback

**Status:** Implemented.

Added default-on **Hit Markers** and **Damage Direction** HUD settings. Confirmed
character damage produces a thin white hit marker; headshots use gold.
Directional red damage arcs point toward the source and track the player's view
as it turns. Fixed the initial left/right reversal and replaced blocky lines
and segmented arcs with smooth strokes/curves. Feedback state is per player,
uses simulation time, and hides when gameplay controls are unavailable.
FORK-043 adds the separate Hit Sounds setting from the same character-damage hook.
FORK-106 adds Kill Markers: the hit that kills shows the marker in red and
holds it longer, and the hooks pass `portHudHit` whether the hit killed.

**Sources:** [HUD state/rendering](../port/src/port_hud.c),
[character damage](../src/game/chraction.c), [explosions](../src/game/explosion.c),
[player damage](../src/game/bondwalk2.c), [PC overlay renderer](../port/fast3d/gfx_pc.cpp).
**Checks:** [HUD tests](../scripts/port/test_hud.sh) cover source direction across
headings, player isolation and timing; [HUD audit](../scripts/port/audit_hud.ps1)
covers white/gold feedback, solo and split-screen views.
