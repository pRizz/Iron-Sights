/* Visual Snow Impacts (FORK-144): the game hooks and the drawing. The rules
 * are in port_snow_impacts.h, the setting and the motion in
 * port_snow_impacts.c.
 *
 * The puffs are drawn after Rare's debris with the smoke's own texture and
 * display list (globalDL_0x000, loaded with the global bank at boot, so a
 * first puff loads nothing). Each hit is one group for the renderer's depth
 * sort, as a smoke prop is. */
#include <math.h>
#include <string.h>
#include <ultra64.h>
#include <PR/gbi.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include <assets/oddtextures.h>
#include "game/bgfog.h"
#include "game/bondview.h"
#include "game/cheat.h"
#include "game/dyn.h"
#include "game/explosion.h"
#include "game/frametiming.h"
#include "game/image.h"
#include "game/image_bank.h"
#include "game/lv.h"
#include "game/matrixmath.h"
#include "port_snow_impacts.h"

extern s32 get_is_ramrom_flag(void);
extern float fabsf(float); /* the tree's math.h declares it for one compiler only */

/* A puff starts this far off the surface, clear of it. */
#define SNOW_STANDOFF 1.0f
/* how far a piece's colour is taken from the smoke texture's grey to its tint, of 255 */
#define SNOW_WHITEN 190
/* Vertices are tenths of a unit from the puff's origin. */
#define SNOW_VTX_SCALE 10.0f
/* The smoke texture is 56 texels a side (oddtextures.c). */
#define SNOW_TC (55 << 5)
/* A piece is drawn nearer the camera by up to this many of its radii (never
 * more than half way), at the same size on screen, so the ground it sits on
 * does not cut it in half. Rare's smoke does the same with a fixed 100. */
#define SNOW_PULL_RADII 5.0f
/* Past this the fixed-point matrix cannot hold the view-space position
 * (Rare's debris uses the same bound). */
#define SNOW_MATRIX_MAX 20000.0f
/* One puff's share of the frame pools, with room to spare: a matrix and
 * PORT_SNOW_BITS quads, and the commands that draw them. A frame short of
 * either skips the puffs it cannot hold. */
#define SNOW_VTX_BYTES ((s32) (sizeof(Mtx) + PORT_SNOW_BITS * 4 * sizeof(Vtx)) + 1024)
#define SNOW_GFX_CMDS (PORT_SNOW_BITS + 8 + 64)
#define SNOW_QUADS_A_LOAD 4

/* G_DXLU_GROUP_EXT (gfx_pc.cpp), as explosion.c's PORT_DXLU_GROUP: mode 1
 * opens a group sorted as one unit at its mean depth, 0 closes it. */
#define SNOW_DXLU_GROUP(gdl, mode) do { (gdl)->words.w0 = (u32) 0x49 << 24; (gdl)->words.w1 = (mode); (gdl)++; } while (0)

/* The hole explosionCreateBulletImpact just made, drawn at
 * PORT_SNOW_HOLE_SCALE about its centre. A corner keeps at least one unit of
 * its offset, so a small-scale room's hole does not close up. */
static void shrinkNewestHole(void)
{
    const s32 slot = (g_NumImpactEntries + BULLET_IMPACT_BUFFER_LEN - 1) % BULLET_IMPACT_BUFFER_LEN;
    Vtx *vtx = g_BulletImpactBuffer[slot].vertex_list;
    s32 axis, i;

    for (axis = 0; axis < 3; axis++)
    {
        const f32 centre = (vtx[0].v.ob[axis] + vtx[1].v.ob[axis] + vtx[2].v.ob[axis] + vtx[3].v.ob[axis]) * 0.25f;

        for (i = 0; i < 4; i++)
        {
            const f32 offset = (f32) vtx[i].v.ob[axis] - centre;
            f32 scaled = offset * PORT_SNOW_HOLE_SCALE;

            if (offset >= 1.0f && scaled < 1.0f) scaled = 1.0f;
            if (offset <= -1.0f && scaled > -1.0f) scaled = -1.0f;
            vtx[i].v.ob[axis] = (s16) (centre + scaled + (centre + scaled >= 0.0f ? 0.5f : -0.5f));
        }
    }
}

/* The shade of the snow that was hit: the mean of its triangle's corners. */
static void hitTint(const HitThing *hit, u8 out[3])
{
    const Vertex *a = hit->vtx0;
    const Vertex *b = hit->vtx1;
    const Vertex *c = hit->vtx2;

    if (a == NULL || b == NULL || c == NULL)
    {
        portSnowTint(255, 255, 255, out);
        return;
    }
    portSnowTint((a->r + b->r + c->r) / 3, (a->g + b->g + c->g) / 3, (a->b + b->b + c->b) / 3, out);
}

/* Whether a hit on this texture is a snow hit now. Demo playback keeps Rare's
 * impacts: the dust they leave out draws from the game RNG, which recorded
 * input expects. */
static s32 snowHit(s32 texturenum)
{
    if (!portSnowImpactsEnabled() || get_is_ramrom_flag()) return FALSE;
    if (texturenum < 0) return FALSE;
    return portSnowTexture(texturenum, g_Textures[texturenum].hitTexture == HIT_SNOW);
}

s32 portSnowImpactNoSpark(s32 texturenum)
{
    return snowHit(texturenum);
}

void portSnowImpactHole(s32 texturenum)
{
    if (!snowHit(texturenum) || cheatIsActive(CHEAT_PAINTBALL)) return;
    shrinkNewestHole();
}

s32 portSnowImpactPuff(const HitThing *hit, const coord3d *pos)
{
    const coord3d *eye = bondviewGetCurrentPlayersPosition();
    coord3d normal, start;
    f32 len;
    u8 tint[3];

    if (!snowHit(hit->texturenum)) return FALSE;
    len = sqrtf(hit->normal.x * hit->normal.x + hit->normal.y * hit->normal.y + hit->normal.z * hit->normal.z);
    if (len < 1.0e-4f) return TRUE;
    normal.x = hit->normal.x / len;
    normal.y = hit->normal.y / len;
    normal.z = hit->normal.z / len;
    /* the side the shot came from */
    if ((eye->x - pos->x) * normal.x + (eye->y - pos->y) * normal.y + (eye->z - pos->z) * normal.z < 0.0f)
    {
        normal.x = -normal.x;
        normal.y = -normal.y;
        normal.z = -normal.z;
    }
    start.x = pos->x + normal.x * SNOW_STANDOFF;
    start.y = pos->y + normal.y * SNOW_STANDOFF;
    start.z = pos->z + normal.z * SNOW_STANDOFF;
    hitTint(hit, tint);
    portSnowImpactsAdd(&start, &normal, tint);
    return TRUE;
}

void portSnowImpactsTick(void)
{
    portSnowImpactsAdvance(g_ClockTimer);
}

typedef struct SnowView {
    const Mtxf *viewToWorld;
    const coord3d *eye;
    f32 phase;
} SnowView;

/* One piece as a camera-facing quad turned by its rot, as Rare's smoke part. */
static void bitQuad(Vtx *vtx, const PortSnowPuff *puff, const PortSnowBitView *bit, const SnowView *view, const u8 tint[3])
{
    const f32 dx = bit->pos.x - view->eye->x;
    const f32 dy = bit->pos.y - view->eye->y;
    const f32 dz = bit->pos.z - view->eye->z;
    const f32 dist = sqrtf(dx * dx + dy * dy + dz * dz);
    const f32 pull = dist * 0.5f < bit->size * SNOW_PULL_RADII ? dist * 0.5f : bit->size * SNOW_PULL_RADII;
    const f32 closer = dist > 0.0f ? (dist - pull) / dist : 0.0f;
    const f32 c = cosf(bit->rot) * bit->size * closer;
    const f32 s = sinf(bit->rot) * bit->size * closer;
    const f32 (*m)[4] = view->viewToWorld->m;
    /* the quad's two half-diagonals: the camera's right and up, turned */
    const f32 px[3] = { m[0][0] * c + m[1][0] * s, m[0][1] * c + m[1][1] * s, m[0][2] * c + m[1][2] * s };
    const f32 py[3] = { m[1][0] * c - m[0][0] * s, m[1][1] * c - m[0][1] * s, m[1][2] * c - m[0][2] * s };
    const f32 centre[3] = { view->eye->x + dx * closer - puff->origin.x, view->eye->y + dy * closer - puff->origin.y,
                            view->eye->z + dz * closer - puff->origin.z };
    static const s16 tc[4][2] = { { SNOW_TC, 0 }, { 0, 0 }, { 0, SNOW_TC }, { SNOW_TC, SNOW_TC } };
    const f32 signX[4] = { -1.0f, 0.0f, 1.0f, 0.0f };
    const f32 signY[4] = { 0.0f, -1.0f, 0.0f, 1.0f };
    s32 i, axis;

    for (i = 0; i < 4; i++)
    {
        for (axis = 0; axis < 3; axis++)
        {
            vtx[i].v.ob[axis] = (s16) ((centre[axis] + px[axis] * signX[i] + py[axis] * signY[i]) * SNOW_VTX_SCALE);
        }
        vtx[i].v.flag = 0;
        vtx[i].v.tc[0] = tc[i][0];
        vtx[i].v.tc[1] = tc[i][1];
        vtx[i].v.cn[0] = tint[0];
        vtx[i].v.cn[1] = tint[1];
        vtx[i].v.cn[2] = tint[2];
        vtx[i].v.cn[3] = bit->alpha;
    }
}

/* The puff's matrix: its origin in view space, vertices in tenths. FALSE
 * when it is too far for the fixed-point matrix. */
static s32 puffMatrix(const PortSnowPuff *puff, Mtx *out)
{
    coord3d origin = puff->origin;
    Mtxf mtxf;

    matrix_4x4_set_identity_and_position(&origin, &mtxf);
    matrix_scalar_multiply(1.0f / SNOW_VTX_SCALE, (f32 *) &mtxf);
    matrix_4x4_multiply_homogeneous_in_place(camGetWorldToScreenMtxf(), &mtxf);
    if (fabsf(mtxf.m[3][0]) > SNOW_MATRIX_MAX || fabsf(mtxf.m[3][1]) > SNOW_MATRIX_MAX
        || fabsf(mtxf.m[3][2]) > SNOW_MATRIX_MAX)
    {
        return FALSE;
    }
    matrix_4x4_f32_to_s32(mtxf.m, (s32 (*)[4]) out);
    return TRUE;
}

/* The level's fog on a puff, by the curve the port gives props
 * (fogGetPropDistColor, which reads only the prop's depth): the puff's tint
 * and the share of its colour the tint gives. FALSE when the fog hides it,
 * which happens only with Distance Fading on, as for a prop. */
static s32 puffFog(const PortSnowPuff *puff, const SnowView *view, u8 tint[3], s32 *whiten)
{
    const f32 (*m)[4] = view->viewToWorld->m;
    const u8 lit[3] = { puff->r, puff->g, puff->b };
    PropRecord at;
    rgba_f32 fog;
    s32 kind;

    memset(&at, 0, sizeof(at));
    /* how far in front of the camera, which looks down its -z */
    at.zDepth = -((puff->origin.x - view->eye->x) * m[2][0] + (puff->origin.y - view->eye->y) * m[2][1]
                  + (puff->origin.z - view->eye->z) * m[2][2]);
    kind = fogGetPropDistColor(&at, &fog);
    if (kind == 0) return FALSE;
    *whiten = portSnowFog(lit, fog.rgba, kind == 1 ? fog.rgba[3] : 0.0f, SNOW_WHITEN, tint);
    return TRUE;
}

static Gfx *puffDraw(Gfx *gdl, const PortSnowPuff *puff, const SnowView *view)
{
    PortSnowBitView bits[PORT_SNOW_BITS];
    Mtx *mtx;
    Vtx *vtx;
    u8 tint[3];
    s32 whiten;
    s32 count = 0;
    s32 i, first;

    if (!puffFog(puff, view, tint, &whiten)) return gdl;
    for (i = 0; i < PORT_SNOW_BITS; i++)
    {
        if (portSnowBitView(puff, &puff->bits[i], view->phase, &bits[count])) count++;
    }
    if (count == 0) return gdl;

    mtx = dynAllocateMatrix();
    if (!puffMatrix(puff, mtx)) return gdl;
    vtx = dynAllocateVertices(count * 4);
    for (i = 0; i < count; i++)
    {
        bitQuad(&vtx[i * 4], puff, &bits[i], view, tint);
    }

    SNOW_DXLU_GROUP(gdl, 1);
    gDPSetEnvColor(gdl++, 0, 0, 0, whiten);
    gSPMatrix(gdl++, osVirtualToPhysical(mtx), G_MTX_MODELVIEW | G_MTX_LOAD | G_MTX_NOPUSH);
    for (first = 0; first < count; first += SNOW_QUADS_A_LOAD)
    {
        const s32 quads = count - first < SNOW_QUADS_A_LOAD ? count - first : SNOW_QUADS_A_LOAD;

        gSPVertex(gdl++, osVirtualToPhysical(&vtx[first * 4]), quads * 4, 0);
        for (i = 0; i < quads; i++)
        {
            gSP2Triangles(gdl++, i * 4, i * 4 + 1, i * 4 + 2, 0, i * 4, i * 4 + 2, i * 4 + 3, 0);
        }
    }
    SNOW_DXLU_GROUP(gdl, 0);
    return gdl;
}

Gfx *portSnowImpactsDraw(Gfx *gdl)
{
    SnowView view;
    s32 i;

    if (portSnowImpactsLive() == 0) return gdl;
    view.viewToWorld = currentPlayerGetViewToWorldMtxf();
    view.eye = bondviewGetCurrentPlayersPosition();
    view.phase = portRenderFieldPhase();

    gSPClearGeometryMode(gdl++, G_CULL_BOTH | G_FOG);
    gSPSegment(gdl++, SPSEGMENT_GETITLE, osVirtualToPhysical((void *) pGlobalimagetable));
    gSPDisplayList(gdl++, &globalDL_0x000);
    /* Rare's smoke is the texture's grey times the tint. Snow is drawn most of
     * the way from that grey to the tint (each puff sets how far, in the
     * environment colour's alpha), so it is pale with a little shading. */
    gDPSetCombineLERP(gdl++, SHADE, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL0, 0, SHADE, 0,
                      SHADE, TEXEL0, ENV_ALPHA, TEXEL0, TEXEL0, 0, SHADE, 0);
    gDPSetColorDither(gdl++, G_CD_NOISE);
    for (i = 0; i < PORT_SNOW_PUFFS; i++)
    {
        const PortSnowPuff *puff = portSnowImpactsPuff(i);

        if (!puff->live) continue;
        if (dynGetFreeVtx() < SNOW_VTX_BYTES || dynGetFreeGfx(gdl) < SNOW_GFX_CMDS) break;
        gdl = puffDraw(gdl, puff, &view);
    }
    gDPSetColorDither(gdl++, G_CD_BAYER);
    return gdl;
}
