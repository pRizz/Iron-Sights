/* Mission Status Mark (FORK-147): the mark's state and animation. No game
 * state and no drawing, so the HUD harness runs it as it is. */
#include <math.h>
#include <ultra64.h>
#include "port_mission_mark.h"

#define MARK_PI 3.14159265358979323846f

/* 0 before `from`, 1 after `to`, straight between. */
static f32 markSpan(f32 t, f32 from, f32 to)
{
    const f32 x = (t - from) / (to - from);
    return x < 0 ? 0 : x > 1 ? 1 : x;
}

static f32 markEaseOut(f32 x)
{
    const f32 y = 1.0f - x;
    return 1.0f - y * y * y;
}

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

f32 portMissionMarkPresence(const PortMissionMarkState *state)
{
    if (state->kind == PORT_MISSION_MARK_NONE) return 0;
    return markEaseOut(markSpan(state->age, 0.0f, PORT_MISSION_MARK_GLIDE)) * (state->fade > 0 ? state->fade : 0);
}

/* The circle is drawn round from the top, then the check's two strokes; the
 * finished mark flashes white, swells a little and sends a ring outward. */
static void markReady(PortMissionMarkFrame *f, f32 t)
{
    f->ring = markEaseOut(markSpan(t, 0.0f, 0.40f));
    f->strokes = markSpan(t, 0.40f, 0.52f) + markEaseOut(markSpan(t, 0.52f, 0.72f));
    if (t <= 0.72f) return;
    f->flash = 1.0f - markSpan(t, 0.72f, 1.10f);
    f->pingScale = 1.0f + 0.8f * markEaseOut(markSpan(t, 0.72f, 1.20f));
    f->pingAlpha = 1.0f - markSpan(t, 0.72f, 1.20f);
    f->scale = 1.0f + 0.14f * sinf(MARK_PI * markSpan(t, 0.72f, 0.98f));
}

/* A gentle thud (owner request): the whole mark drops in half as large again,
 * lands with a small give, a short sway and a faint ring. */
static void markFailed(PortMissionMarkFrame *f, f32 t)
{
    const f32 drop = markSpan(t, 0.0f, 0.16f);
    f32 settle;
    f->scale = 1.5f - 0.5f * drop * drop;
    f->alpha = markSpan(t, 0.0f, 0.10f);
    if (t <= 0.16f) return;
    settle = 1.0f - markSpan(t, 0.16f, 0.42f);
    f->scale = 1.0f - 0.05f * sinf(MARK_PI * markSpan(t, 0.16f, 0.34f));
    f->flash = 0.6f * settle;
    f->pingScale = 1.0f + 0.6f * markEaseOut(markSpan(t, 0.16f, 0.60f));
    f->pingAlpha = 0.7f * (1.0f - markSpan(t, 0.16f, 0.60f));
    f->dx = 0.05f * settle * sinf((t - 0.16f) * 60.0f);
    f->dy = 0.03f * settle * sinf((t - 0.16f) * 45.0f);
}

PortMissionMarkFrame portMissionMarkFrame(const PortMissionMarkState *state)
{
    const f32 t = state->age / 60.0f;
    PortMissionMarkFrame f;
    f.kind = state->kind;
    f.ring = 1;
    f.strokes = 2;
    f.scale = f.alpha = f.pingScale = 1;
    f.flash = f.pingAlpha = f.dx = f.dy = 0;
    if (f.kind == PORT_MISSION_MARK_NONE) {
        f.alpha = 0;
        return f;
    }
    if (f.kind == PORT_MISSION_MARK_READY) markReady(&f, t);
    else markFailed(&f, t);
    /* At rest from 2.9 s, so it does not crowd an otherwise empty corner. */
    f.alpha *= 1.0f - (1.0f - PORT_MISSION_MARK_REST) * markSpan(t, 2.3f, 2.9f);
    f.alpha *= state->fade < 0 ? 0 : state->fade;
    return f;
}
