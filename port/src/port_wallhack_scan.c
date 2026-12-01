/* Wallhack (FORK-110): the game side of the marks. Says who is marked and,
 * for Enemy Boxes, measures each marked character for the current player once
 * a frame. The rules are in port_wallhack.h and the drawing in
 * port_wallhack.c. */
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "game/bondview.h"
#include "game/chr.h"
#include "game/chrai.h"
#include "game/matrixmath.h"
#include "game/player.h"
#include "port_projectile_arc.h"
#include "port_wallhack.h"

extern s32 get_cur_playernum(void);
extern s32 portWallhackBoxesOn(void);

/* An armed character who is not dying, as Auto-Aim picks them
 * (chrpropUpdateAutoaimTarget), or another living player. */
s32 portWallhackMarks(PropRecord *maybeProp)
{
    ChrRecord *chr;

    if (maybeProp == NULL || maybeProp->chr == NULL) return FALSE;
    chr = maybeProp->chr;
    if (maybeProp->type == PROP_TYPE_VIEWER)
    {
        const s32 player = getPlayerPointerIndex(maybeProp);

        if (player < 0 || player == get_cur_playernum()) return FALSE;
        return g_playerPointers[player] != NULL && !g_playerPointers[player]->bonddead;
    }
    if (maybeProp->type != PROP_TYPE_CHR) return FALSE;
    if (chr->actiontype == ACT_DIE || chr->actiontype == ACT_DEAD) return FALSE;
    return chrGetEquippedWeaponProp(chr, GUNRIGHT) != NULL || chrGetEquippedWeaponProp(chr, GUNLEFT) != NULL;
}

static f32 wallhackHealthOf(PropRecord *prop)
{
    if (prop->type == PROP_TYPE_VIEWER)
    {
        const f32 health = g_playerPointers[getPlayerPointerIndex(prop)]->bondhealth;

        return health < 0.0f ? 0.0f : (health > 1.0f ? 1.0f : health);
    }
    return portWallhackHealth(prop->chr->damage, prop->chr->maxdamage);
}

/* A character the game draws this frame: their figure's bounds, and whether
 * a straight line reaches Auto-Aim's point on them. Call it where the arc is
 * predicted, right after propsTick. */
static s32 wallhackMeasureDrawn(PropRecord *prop, struct PortWallhackMark *mark)
{
    coord3d aim;
    coord2d xBounds, yBounds; /* left and right, bottom and top */

    if (!chrGetOnscreenRenderBounds(prop, &aim, &xBounds, &yBounds)) return FALSE;
    if (!portWallhackExtentDrawn(xBounds.f[0], xBounds.f[1], yBounds.f[0], yBounds.f[1], -aim.z, &mark->extent))
    {
        return FALSE;
    }
    mtx4TransformVecInPlace(currentPlayerGetViewToWorldMtxf(), &aim);
    mark->seen = !portProjectileArcSightBlocked(bondviewGetCurrentPlayersPosition(), &aim);
    return TRUE;
}

/* One the game does not draw: a standing figure where they are. */
static s32 wallhackMeasureStanding(PropRecord *prop, struct PortWallhackMark *mark)
{
    const ChrRecord *chr = prop->chr;
    coord3d feet = prop->pos, head;

    feet.y = chr->ground;
    head = feet;
    head.y += chr->chrheight;
    mtx4TransformVecInPlace(camGetWorldToScreenMtxf(), &feet);
    mtx4TransformVecInPlace(camGetWorldToScreenMtxf(), &head);
    mark->seen = FALSE;
    return portWallhackExtentStanding(feet.x, feet.y, -feet.z, head.x, head.y, -head.z, chr->chrwidth, &mark->extent);
}

static void wallhackMeasure(PropRecord *prop)
{
    const coord3d *eye = bondviewGetCurrentPlayersPosition();
    const f32 dx = prop->pos.x - eye->x, dy = prop->pos.y - eye->y, dz = prop->pos.z - eye->z;
    struct PortWallhackMark mark;

    if (!wallhackMeasureDrawn(prop, &mark) && !wallhackMeasureStanding(prop, &mark)) return;
    mark.distance = sqrtf(dx * dx + dy * dy + dz * dz);
    mark.health = wallhackHealthOf(prop);
    portWallhackAddMark(&mark);
}

void portWallhackScan(void)
{
    PropRecord *player = getCurrentPlayerProp();
    s32 i;

    portWallhackXrayReset();
    portWallhackClearMarks();
    if (!portWallhackBoxesOn() || player == NULL) return;
    bondviewUpdateGuardTankFlagsRelated(player, FALSE); /* the player's own tank is not in the way */
    for (i = 0; i < g_NumChrSlots; i++)
    {
        PropRecord *prop = g_ChrSlots[i].model != NULL ? g_ChrSlots[i].prop : NULL;

        if (prop != NULL && prop->chr == &g_ChrSlots[i] && portWallhackMarks(prop)) wallhackMeasure(prop);
    }
    bondviewUpdateGuardTankFlagsRelated(player, TRUE);
}
