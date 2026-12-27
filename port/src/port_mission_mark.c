/* Mission Status Mark (FORK-147): the mark's state. No game state and no
 * drawing, so the HUD harness runs it as it is. The mark has no entrance
 * (owner decision, 2026-12-27): it is drawn whole and at rest from its first
 * frame. Until then the check drew itself and flashed and the cross landed
 * with a thud; `git show 68b6180f:port/src/port_mission_mark.c` has them. */
#include <ultra64.h>
#include "port_mission_mark.h"

void portMissionMarkAdvance(PortMissionMarkState *state, s32 target, f32 dt)
{
    if (dt < 0) dt = 0;
    if (state->kind == PORT_MISSION_MARK_NONE) {
        state->kind = target;
        state->age = 0;
        state->fade = 1;
        return;
    }
    state->age = state->age + dt < PORT_MISSION_MARK_SETTLED ? state->age + dt : PORT_MISSION_MARK_SETTLED;
    if (state->kind == target) {
        state->fade = state->fade + dt / PORT_MISSION_MARK_FADE < 1 ? state->fade + dt / PORT_MISSION_MARK_FADE : 1;
        return;
    }
    state->fade -= dt / PORT_MISSION_MARK_FADE;
    if (state->fade > 0) return;
    state->kind = target;
    state->age = 0;
    state->fade = 1;
}

f32 portMissionMarkDock(PortMissionMarkState *state, s32 card, f32 dt)
{
    const f32 target = card ? 1.0f : 0.0f;
    const f32 step = (dt > 0 ? dt : 0) / PORT_MISSION_MARK_GLIDE;
    if (state->kind == PORT_MISSION_MARK_NONE || state->age <= 0) state->dock = target;
    else if (state->dock < target) state->dock = state->dock + step < target ? state->dock + step : target;
    else state->dock = state->dock - step > target ? state->dock - step : target;
    return state->dock * state->dock * (3.0f - 2.0f * state->dock);
}

/* The mark is whole at once, so its row makes room at once; both go with
 * its fade as it leaves. */
f32 portMissionMarkPresence(const PortMissionMarkState *state)
{
    if (state->kind == PORT_MISSION_MARK_NONE) return 0;
    return state->fade > 0 ? state->fade : 0;
}

PortMissionMarkFrame portMissionMarkFrame(const PortMissionMarkState *state)
{
    PortMissionMarkFrame f;
    f.kind = state->kind;
    /* At rest from the first frame, so it does not crowd an otherwise empty corner. */
    f.alpha = f.kind == PORT_MISSION_MARK_NONE ? 0 : PORT_MISSION_MARK_REST * portMissionMarkPresence(state);
    return f;
}
