/* Tracer Strength (FORK-062). gunfire.c's tracer draw (sub_GAME_7F061E18)
 * asks for a look and applies it to the strip it builds; at 100% it draws the
 * native strip untouched. */
#include <math.h>
#include <string.h>
#include <str.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "port_tracers.h"

/* Above 100%, with s = percent / 100:
 *   width     s                          (6 world units at 100%)
 *   length    1 + (s - 1) / 2, at most 2 (the streak is 20% of the path at 100%)
 *   minimum   (s - 1) * 1.5 px of a 1080-line screen, as a fraction of height
 *   maximum   s * 20 px of a 1080-line screen
 *   glow      2.5 times the core, alpha 90 * (s - 1) up to 160, at most 2.5
 *             times the core's maximum
 * The width is in the world, so the minimum keeps a far tracer visible and
 * the maximum stops a near one covering the screen: the player's own tracer
 * starts at the muzzle, about 20 units from the eye, and a guard's shot that
 * misses may pass beside it. Without it, at 200% the glow there was wider than
 * the screen is tall. */
#define TRACER_LENGTH_MAX 2.0f
#define TRACER_MIN_PX_PER_STEP 1.5f
#define TRACER_MAX_PX_PER_STRENGTH 20.0f
#define TRACER_REFERENCE_LINES 1080.0f
#define TRACER_GLOW_WIDTH 2.5f
#define TRACER_GLOW_ALPHA_PER_STEP 90.0f
#define TRACER_GLOW_ALPHA_MAX 160.0f
#define TRACER_MODEL_PER_WORLD 10.0f
/* The native bullet tracer's numbers (CapBeamLengthAndDecideIfRendered). */
#define TRACER_MAX_PATH 10000.0f
#define TRACER_MIN_SPEED_PATH 500.0f
#define TRACER_SPEED_PER_PATH 0.2f
#define TRACER_MAX_STREAK 3000.0f

static s32 clampStrength(s32 percent)
{
    return percent < PORT_TRACER_STRENGTH_MIN ? PORT_TRACER_STRENGTH_MIN
         : percent > PORT_TRACER_STRENGTH_MAX ? PORT_TRACER_STRENGTH_MAX : percent;
}

void portTracerLookFor(s32 percent, PortTracerLook *out)
{
    const f32 extra = (f32) clampStrength(percent) / 100.0f - 1.0f;
    const f32 length = 1.0f + extra * 0.5f;
    const f32 alpha = TRACER_GLOW_ALPHA_PER_STEP * extra;

    out->width = 1.0f + extra;
    out->length = length > TRACER_LENGTH_MAX ? TRACER_LENGTH_MAX : length;
    out->minWidth = extra * TRACER_MIN_PX_PER_STEP / TRACER_REFERENCE_LINES;
    out->maxWidth = extra > 0.0f ? (1.0f + extra) * TRACER_MAX_PX_PER_STRENGTH / TRACER_REFERENCE_LINES : 0.0f;
    out->glowWidth = extra > 0.0f ? TRACER_GLOW_WIDTH : 0.0f;
    out->maxGlowWidth = out->maxWidth * out->glowWidth;
    out->glowAlpha = (u8) (alpha > TRACER_GLOW_ALPHA_MAX ? TRACER_GLOW_ALPHA_MAX : alpha);
    out->coreAlpha = 0xff;
}

f32 portTracerMinWidthScale(f32 radius, f32 depth, f32 tanHalfFovY, const PortTracerLook *look)
{
    /* The screen spans 2 * depth * tan(fov / 2) world units vertically. */
    const f32 minRadius = look->minWidth * (depth > 0.0f ? depth : 0.0f) * tanHalfFovY * TRACER_MODEL_PER_WORLD;

    if (radius <= 0.0f || minRadius <= radius) return 1.0f;
    return minRadius / radius;
}

/* Half-width in model units that a full width of `fraction` of the screen's
 * height has at `depth`: the screen spans 2 * depth * tan(fov / 2) vertically. */
static f32 screenRadius(f32 fraction, f32 depth, f32 tanHalfFovY)
{
    return fraction * (depth > 0.0f ? depth : 0.0f) * tanHalfFovY * TRACER_MODEL_PER_WORLD;
}

f32 portTracerEndScale(f32 radius, f32 depth, f32 tanHalfFovY, const PortTracerLook *look)
{
    const f32 scale = portTracerMinWidthScale(radius, depth, tanHalfFovY, look);
    const f32 maxRadius = screenRadius(look->maxWidth, depth, tanHalfFovY);

    if (radius <= 0.0f || look->maxWidth <= 0.0f || radius * scale <= maxRadius) return scale;
    return maxRadius / radius;
}

f32 portTracerGlowWiden(f32 coreRadius, f32 depth, f32 tanHalfFovY, const PortTracerLook *look)
{
    const f32 maxRadius = screenRadius(look->maxGlowWidth, depth, tanHalfFovY);

    if (coreRadius <= 0.0f || look->maxGlowWidth <= 0.0f || coreRadius * look->glowWidth <= maxRadius) return look->glowWidth;
    return maxRadius > coreRadius ? maxRadius / coreRadius : 1.0f;
}

f32 portTracerViewDepth(f32 view[4][4], const f32 point[3])
{
    const f32 depth = -(point[0] * view[0][2] + point[1] * view[1][2] + point[2] * view[2][2] + view[3][2]);
    return depth > 0.0f ? depth : 0.0f;
}

s32 portTracerClipToView(f32 view[4][4], f32 start[3], const f32 delta[3], f32 *length)
{
    /* Depth is linear along the streak: depth(t) = startDepth + t * rate. */
    const f32 startDepth = -(start[0] * view[0][2] + start[1] * view[1][2] + start[2] * view[2][2] + view[3][2]);
    const f32 rate = -(delta[0] * view[0][2] + delta[1] * view[1][2] + delta[2] * view[2][2]);
    f32 from = 0.0f;
    f32 to = *length;
    s32 i;

    if (rate > 0.0f)
    {   /* moving away: skip the part still too near */
        const f32 enter = (PORT_TRACER_NEAR_DEPTH - startDepth) / rate;
        if (enter > from) from = enter;
    }
    else if (rate < 0.0f)
    {   /* coming towards the camera: stop before it is too near */
        const f32 leave = (PORT_TRACER_NEAR_DEPTH - startDepth) / rate;
        if (leave < to) to = leave;
    }
    else if (startDepth < PORT_TRACER_NEAR_DEPTH)
    {
        return FALSE;
    }
    if (to <= from) return FALSE;

    for (i = 0; i < 3; i++) start[i] += delta[i] * from;
    *length = to - from;
    return TRUE;
}

f32 portTracerTanHalfFov(f32 fovyDegrees)
{
    const f32 half = fovyDegrees * (3.1415927f / 360.0f);
    const f32 c = cosf(half);
    return c > 0.0001f ? sinf(half) / c : 10000.0f;
}

static void stripCorner(Vtx *v, const f32 right[3], const f32 *maybeFlare, f32 side)
{
    s32 i;
    for (i = 0; i < 3; i++)
    {
        v->v.ob[i] = (s16) ((maybeFlare != NULL ? maybeFlare[i] : 0.0f) + right[i] * side);
    }
}

void portTracerShapeStrip(Vtx *vtx, const f32 right[3], const f32 flare[3], f32 startScale, f32 endScale)
{
    stripCorner(&vtx[0], right, NULL, startScale);
    stripCorner(&vtx[1], right, NULL, -startScale);
    stripCorner(&vtx[2], right, flare, 0.9f * endScale);
    stripCorner(&vtx[3], right, flare, -0.9f * endScale);
}

void portTracerGlowStrip(Vtx *glow, const Vtx *core, const f32 right[3], const f32 flare[3],
                         f32 startScale, f32 endScale, f32 startWiden, f32 endWiden, u8 alpha)
{
    s32 i;

    for (i = 0; i < 4; i++)
    {
        glow[i] = core[i];
        glow[i].v.cn[3] = (u8) ((core[i].v.cn[3] * alpha) / 255);
    }
    portTracerShapeStrip(glow, right, flare, startScale * startWiden, endScale * endWiden);
}

/* The model matrix for one end: the native one (the camera's, with ten model
 * units to a world unit and its origin at `origin`) with the origin's camera
 * position and the homogeneous element multiplied by 1 / scale. Returns the
 * factor for the end's corners. */
static f32 endMatrix(f32 view[4][4], const f32 origin[3], f32 scale, f32 out[4][4])
{
    f32 at[3];
    f32 weight = scale > 0.0f ? 1.0f / scale : 1.0f;
    s32 i, j;

    for (j = 0; j < 3; j++)
    {
        f32 size;

        at[j] = origin[0] * view[0][j] + origin[1] * view[1][j] + origin[2] * view[2][j] + view[3][j];
        size = at[j] < 0.0f ? -at[j] : at[j];
        /* the weight is an element too, hence at least 1 */
        if (size < 1.0f) size = 1.0f;
        if (weight * size > PORT_TRACER_MATRIX_LIMIT) weight = PORT_TRACER_MATRIX_LIMIT / size;
    }

    for (i = 0; i < 3; i++)
    {
        for (j = 0; j < 3; j++) out[i][j] = view[i][j] / TRACER_MODEL_PER_WORLD;
        out[i][3] = 0.0f;
        out[3][i] = at[i] * weight;
    }
    out[3][3] = weight;
    return scale > 0.0f ? scale * weight : 0.0f;
}

s32 portTracerEndMatrices(f32 view[4][4], const f32 start[3], const f32 end[3],
                          f32 *startScale, f32 *endScale, f32 startOut[4][4], f32 endOut[4][4])
{
    if (*startScale == 1.0f && *endScale == 1.0f) return FALSE;
    *startScale = endMatrix(view, start, *startScale, startOut);
    *endScale = endMatrix(view, end, *endScale, endOut);
    return TRUE;
}

void portPelletBeamInit(BeamRecord *beam, s32 item, const coord3d *start, const coord3d *end, f32 random01)
{
    f32 dx = end->x - start->x;
    f32 dy = end->y - start->y;
    f32 dz = end->z - start->z;
    f32 len = sqrtf(dx * dx + dy * dy + dz * dz);
    f32 speedPath;

    memset(beam, 0, sizeof(*beam));
    beam->unk00 = -1;
    if (len <= 0.0f) return;

    beam->pos = *start;
    beam->delta.x = dx / len;
    beam->delta.y = dy / len;
    beam->delta.z = dz / len;
    if (len > TRACER_MAX_PATH) len = TRACER_MAX_PATH;

    speedPath = len < TRACER_MIN_SPEED_PATH ? TRACER_MIN_SPEED_PATH : len;
    beam->unk00 = 0;
    beam->item_id = (s8) item;
    beam->unk1c = len;
    beam->unk20 = TRACER_SPEED_PER_PATH * speedPath;
    beam->unk24 = beam->unk20 > TRACER_MAX_STREAK ? TRACER_MAX_STREAK : beam->unk20;
    beam->unk28 = (2.0f * random01 - 1.0f) * beam->unk20;
    if (beam->unk1c <= beam->unk28) beam->unk00 = -1;
}

void portPelletBeamAdvance(BeamRecord *beam, f32 fields)
{
    if (beam->unk00 < 0) return;
    beam->unk28 += beam->unk20 * fields;
    if (beam->unk1c <= beam->unk28)
    {
        beam->unk00 = -1;
        return;
    }
    if (beam->unk00 < 127) beam->unk00++;
}

s32 portPelletSameDirection(const coord3d *a, const coord3d *b, const coord3d *hit)
{
    f32 ax = hit->x - a->x, ay = hit->y - a->y, az = hit->z - a->z;
    f32 bx = hit->x - b->x, by = hit->y - b->y, bz = hit->z - b->z;
    const f32 la = sqrtf(ax * ax + ay * ay + az * az);
    const f32 lb = sqrtf(bx * bx + by * by + bz * bz);

    if (la <= 0.0f || lb <= 0.0f) return FALSE;
    return (ax * bx + ay * by + az * bz) / (la * lb) >= 0.9961947f; /* cos 5 degrees */
}

void portPelletDecorativeEnd(const coord3d *from, const coord3d *to, f32 radius01, f32 turn01, coord3d *out)
{
    f32 d[3] = { to->x - from->x, to->y - from->y, to->z - from->z };
    const f32 len = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    f32 u[3], v[3], n[3], ulen, r, a, nlen;
    s32 i;

    *out = *to;
    if (len <= 0.0f) return;
    for (i = 0; i < 3; i++) d[i] /= len;

    /* u: perpendicular to the shot (crossed with whichever axis it is least along). */
    if ((d[1] < 0.0f ? -d[1] : d[1]) < 0.9f) { u[0] = d[2]; u[1] = 0.0f; u[2] = -d[0]; }
    else                     { u[0] = 0.0f; u[1] = -d[2]; u[2] = d[1]; }
    ulen = sqrtf(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
    for (i = 0; i < 3; i++) u[i] /= ulen;
    v[0] = d[1] * u[2] - d[2] * u[1];
    v[1] = d[2] * u[0] - d[0] * u[2];
    v[2] = d[0] * u[1] - d[1] * u[0];

    /* Uniform over the cone's disc: sqrt for the radius. */
    r = sqrtf(radius01 < 0.0f ? 0.0f : radius01 > 1.0f ? 1.0f : radius01) * PORT_DECORATIVE_PELLET_CONE_TAN;
    a = turn01 * 6.2831853f;
    for (i = 0; i < 3; i++) n[i] = d[i] + r * (cosf(a) * u[i] + sinf(a) * v[i]);
    nlen = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    out->x = from->x + n[0] / nlen * len;
    out->y = from->y + n[1] / nlen * len;
    out->z = from->z + n[2] / nlen * len;
}

/* Game shell. */
static s32 tracerStrength = PORT_TRACER_STRENGTH_DEFAULT;
static s32 shotgunTracers = PORT_SHOTGUN_TRACERS_DEFAULT;
static s32 decorativePellets = PORT_DECORATIVE_PELLETS_DEFAULT;

s32 portTracerOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "shotgun_tracers") == 0)
    {
        *value = shotgunTracers;
        return TRUE;
    }
    if (strcmp(key, "decorative_pellets") == 0)
    {
        *value = decorativePellets;
        return TRUE;
    }
    if (strcmp(key, "tracer_strength") != 0) return FALSE;
    *value = tracerStrength;
    return TRUE;
}

s32 portTracerOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "shotgun_tracers") == 0)
    {
        shotgunTracers = value != 0;
        return TRUE;
    }
    if (strcmp(key, "decorative_pellets") == 0)
    {
        decorativePellets = value != 0;
        return TRUE;
    }
    if (strcmp(key, "tracer_strength") != 0) return FALSE;
    tracerStrength = clampStrength(value);
    return TRUE;
}

s32 portShotgunTracersEnabled(void) { return shotgunTracers; }
s32 portDecorativePelletsEnabled(void) { return shotgunTracers && decorativePellets; }

s32 portTracerLookKind(s32 item, s32 kind, PortTracerLook *out)
{
    portTracerLookFor(PORT_TRACER_STRENGTH_MIN, out);
    /* The lasers' beams keep their own look. */
    if (item == ITEM_LASER || item == ITEM_WATCHLASER) return FALSE;
    portTracerLookFor(tracerStrength, out);
    if (item != ITEM_SHOTGUN && item != ITEM_AUTOSHOT) return tracerStrength != PORT_TRACER_STRENGTH_MIN;

    /* Only Shotgun Tracers draws these; five at once read best thinner, and
     * enemies' lighter still, with the fake ones fainter than the real shot. */
    if (kind == PORT_TRACER_KIND_ENEMY || kind == PORT_TRACER_KIND_DECORATIVE)
    {
        out->width *= PORT_ENEMY_PELLET_WIDTH;
        out->minWidth *= PORT_ENEMY_PELLET_WIDTH;
        out->maxWidth *= PORT_ENEMY_PELLET_WIDTH;
        out->maxGlowWidth *= PORT_ENEMY_PELLET_WIDTH;
        out->glowAlpha = (u8) (out->glowAlpha * PORT_ENEMY_PELLET_GLOW);
        if (kind == PORT_TRACER_KIND_DECORATIVE) out->coreAlpha = PORT_DECORATIVE_PELLET_ALPHA;
        return TRUE;
    }
    out->width *= PORT_PELLET_TRACER_SCALE;
    out->maxWidth *= PORT_PELLET_TRACER_SCALE;
    out->maxGlowWidth *= PORT_PELLET_TRACER_SCALE;
    out->glowAlpha = (u8) (out->glowAlpha * PORT_PELLET_TRACER_SCALE);
    return TRUE;
}

s32 portTracerLook(s32 item, PortTracerLook *out)
{
    return portTracerLookKind(item, PORT_TRACER_KIND_PLAYER, out);
}
