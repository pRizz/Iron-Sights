/* ADS Aim Assist (FORK-109): the game side. Finds the current player's
 * target among the characters drawn this frame, by Auto-Aim's own choice of
 * characters (chrpropUpdateAutoaimTarget, chrprop.c) and a straight line of
 * sight to a part of each, and answers the two gates that need the game: the
 * weapon and multiplayer's No Auto Aim. The rules are in
 * port_ads_aim_assist.h and each player's state in port_ads_aim_assist.c. */
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "game/bondview.h"
#include "game/chr.h"
#include "game/chrai.h"
#include "game/gun.h"
#include "game/matrixmath.h"
#include "game/player.h"
#include "port_ads_aim_assist.h"
#include "port_headshots_only.h"
#include "port_projectile_arc.h"

extern s32 get_cur_playernum(void);
extern s32 portCoopActive(void); /* front.c */
extern s32 portVideoOptionGet(const char *key, s32 *out);

s32 portAimAssistBlockedForAll(void)
{
    s32 noAutoAim = 0;

    if (getPlayerCount() < 2) return FALSE;
    return portVideoOptionGet("mp_no_auto_aim", &noAutoAim) && noAutoAim;
}

s32 portAimAssistWeapon(void)
{
    return bondwalkItemCheckBitflags(getCurrentPlayerWeaponId(GUNRIGHT), WEAPONSTATBITFLAG_HAS_AUTO_AIM) != 0;
}

/* Auto-Aim's targets: a character or another player, holding a weapon. */
static s32 aimAssistCandidate(PropRecord *maybeProp)
{
    if (maybeProp == NULL) return FALSE;
    if (maybeProp->type == PROP_TYPE_VIEWER)
    {
        if (maybeProp->obj == NULL) return FALSE;
        if (!portAimAssistPlayerAllowed(portCoopActive(), getPlayerPointerIndex(maybeProp) == get_cur_playernum())) return FALSE;
    }
    else if (maybeProp->type != PROP_TYPE_CHR)
    {
        return FALSE;
    }
    return chrGetEquippedWeaponProp(maybeProp->chr, GUNRIGHT) != NULL
        || chrGetEquippedWeaponProp(maybeProp->chr, GUNLEFT) != NULL;
}

/* Where a living, drawn character is, in view space: x right, y up and the
 * eye looking down -z. FALSE when it is dying, flagged against Auto-Aim or
 * not in front of the eye. */
static s32 aimAssistBody(PropRecord *prop, struct PortAimAssistBody *body)
{
    coord3d aim;
    coord2d xBounds, yBounds; /* left and right, bottom and top */

    if (!chrGetOnscreenRenderBounds(prop, &aim, &xBounds, &yBounds)) return FALSE;
    body->x = aim.x;
    body->y = aim.y;
    body->depth = -aim.z;
    body->left = xBounds.f[0];
    body->right = xBounds.f[1];
    body->bottom = yBounds.f[0];
    body->top = yBounds.f[1];
    return TRUE;
}

/* GE_AIMASSIST_DBG=1: what the scan's sight lines cost, every 30 scans that
 * tried one. */
static void aimAssistLogCost(u64 spent, s32 lines)
{
    extern char *getenv(const char *);
    extern void portConLogf(const char *fmt, ...);
    static s32 enabled = -1;
    static u64 total, worst;
    static s32 count, lineCount;

    if (enabled < 0) enabled = getenv("GE_AIMASSIST_DBG") != NULL;
    if (!enabled || lines == 0) return;
    total += spent;
    lineCount += lines;
    if (spent > worst) worst = spent;
    if (++count < 30) return;
    portConLogf("ge: aim-assist: scan cost mean=%.3f ms worst=%.3f ms over %d scans, %d sight lines\n",
                (double) total / (count * 46875.0), (double) worst / 46875.0, count, lineCount);
    total = worst = 0;
    count = lineCount = 0;
}

/* The first part of a body that a straight line from the eye reaches, or -1:
 * the level, objects and doors hide a part; other characters do not. The
 * body's points are this frame's, so the frame's own view puts them in the
 * world. */
static s32 aimAssistPartSeen(const struct PortAimAssistBody *body, s32 *lines)
{
    const s32 headOnly = portHeadshotsOnlyStageOn();
    PropRecord *player = getCurrentPlayerProp();
    s32 seen = -1;
    s32 part;

    bondviewUpdateGuardTankFlagsRelated(player, FALSE); /* the player's own tank is not in the way */
    for (part = 0; part < PORT_AIM_ASSIST_PARTS && seen < 0; part++)
    {
        coord3d point;

        if (!portAimAssistPartTried(headOnly, part)) continue;
        portAimAssistPartPoint(body, part, &point.x, &point.y);
        point.z = -body->depth;
        mtx4TransformVecInPlace(currentPlayerGetViewToWorldMtxf(), &point);
        (*lines)++;
        if (!portProjectileArcSightBlocked(bondviewGetCurrentPlayersPosition(), &point)) seen = part;
    }
    bondviewUpdateGuardTankFlagsRelated(player, TRUE);
    return seen;
}

void portAimAssistScan(void)
{
    const s32 first = portAimAssistPartFirst(portHeadshotsOnlyStageOn());
    struct PortAimAssistWanted wanted;
    struct PortAimAssistSight best = { 0 };
    PropRecord *maybeBest = NULL;
    PropRecord **iter;
    f32 bestSq = 0.0f;
    s32 lines = 0;
    u64 start;

    portAimAssistWanted(&wanted);
    if (!wanted.any) return;
    start = osGetTime();
    for (iter = g_LastOnScreenProp - 1; iter >= &g_OnScreenPropList[0]; iter--)
    {
        PropRecord *prop = *iter;
        const s32 kept = prop != NULL && prop == wanted.kept;
        struct PortAimAssistBody body;
        struct PortAimAssistSight sight;
        f32 angleSq;
        s32 part;

        if ((!kept && !wanted.pickNew) || !aimAssistCandidate(prop) || !aimAssistBody(prop, &body)) continue;
        sight = portAimAssistSightFor(&body, first);
        if (!portAimAssistInCone(sight.yawDeg, sight.pitchDeg, kept ? wanted.holdConeDeg : wanted.coneDeg)) continue;
        angleSq = portAimAssistAngleSq(sight.yawDeg, sight.pitchDeg);
        if (!kept && maybeBest != NULL && angleSq >= bestSq) continue;
        part = aimAssistPartSeen(&body, &lines);
        if (part < 0) continue;
        maybeBest = prop;
        best = portAimAssistSightFor(&body, part);
        bestSq = angleSq;
        if (kept) break; /* the kept target stays while a part of it can be seen */
    }
    aimAssistLogCost(osGetTime() - start, lines);
    portAimAssistReport(maybeBest, &best);
}
