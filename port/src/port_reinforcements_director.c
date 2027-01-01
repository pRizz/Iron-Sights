/* Reinforcements (FORK-081): the director. Rules and thresholds are in
 * port_reinforcements_director.h; the level settings in port_reinforcements.h.
 * GE_REINFORCEMENTS_LOG=1 logs each guard it sends (pad, spot, route steps,
 * distance from Bond and the outfit it copied), each search that finds no
 * pad with the reasons, and a status line every 5 seconds.
 * GE_REINFORCEMENTS_FORCE=1 sends without Bond being noticed, and
 * GE_REINFORCEMENTS_EVERY=N (audits) sends one every N ticks at any level
 * that sends at all. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondaicommands.h>
#include <bondtypes.h>
#include "game/bondview.h"
#include "game/chr.h"
#include "game/chraction.h"
#include "game/chrai.h"
#include "game/math_atan2f.h"   /* include/math.h leaves atan2f undeclared */
#include "game/objecthandler.h"
#include "game/player.h"
#include "game/propobj.h"
#include "game/stan.h"
#include "memp.h"
#include "port_reinforcements.h"
#include "port_reinforcements_director.h"
#include "port_model_hit_pool.h"

extern s32 g_GlobalTimer;
extern s32 chrGetNumFree(void);
extern s32 chrIsPosOffScreen(coord3d *pos, StandTile *tile);
extern PropRecord *chrSpawnAtCoord(s32 bodynum, s32 headnum, coord3d *pos, StandTile *stan, f32 angle,
    AIListRecord *ailist, s32 spawnflags);
extern PropRecord *hatCreateForChr(ChrRecord *chr, s32 modelnum, u32 flags);
extern s32 waypointFindRoute(waypoint *from, waypoint *to, waypoint **arr, s32 arrlen);
extern u32 randomGetNext(void);

#define ROUTE_MAX 32
#define CANDIDATE_MAX 96

/* What a placed soldier wore: copied while it is alive, kept once it falls. */
typedef struct SourceGear
{
    s8 seen;
    s16 body;
    s16 modelR, modelL;   /* prop model numbers, -1 for none */
    s16 itemR, itemL;
    s8 dual;
    s16 hat;              /* -1 for none */
    coord3d placedAt;
} SourceGear;

static SourceGear sourceGear[PORT_REINFORCEMENTS_MAX_SLOTS];
static u8 slotDirector[PORT_REINFORCEMENTS_MAX_SLOTS];
static s32 lastNoticed = -1, lastSpawn = -1, lastTry = -1;

static s32 logEnabled(void)
{
    static s32 cached = -1;
    if (cached < 0)
    {
        const char *env = getenv("GE_REINFORCEMENTS_LOG");
        cached = env != NULL && env[0] == '1';
    }
    return cached;
}

void portReinforcementsDirectorReset(void)
{
    s32 i;
    for (i = 0; i < PORT_REINFORCEMENTS_MAX_SLOTS; i++)
    {
        sourceGear[i].seen = FALSE;
        slotDirector[i] = FALSE;
    }
    lastNoticed = lastSpawn = lastTry = -1;
}

void portReinforcementsDirectorChrFreed(s32 slot)
{
    if (slot >= 0 && slot < PORT_REINFORCEMENTS_MAX_SLOTS) slotDirector[slot] = FALSE;
}

static s32 slotCount(void)
{
    return g_NumChrSlots < PORT_REINFORCEMENTS_MAX_SLOTS ? g_NumChrSlots : PORT_REINFORCEMENTS_MAX_SLOTS;
}

static void noteGear(s32 slot, ChrRecord *chr)
{
    SourceGear *gear = &sourceGear[slot];
    PropRecord *right = chrGetEquippedWeaponProp(chr, GUNRIGHT);
    PropRecord *left = chrGetEquippedWeaponProp(chr, GUNLEFT);
    PropRecord *hat = chr->handle_positiondata_hat;
    if (!gear->seen) gear->placedAt = chr->prop->pos;
    gear->seen = TRUE;
    gear->body = chr->bodynum;
    gear->modelR = right ? right->weapon->obj : -1;
    gear->itemR = right ? right->weapon->weaponnum : -1;
    gear->modelL = left ? left->weapon->obj : -1;
    gear->itemL = left ? left->weapon->weaponnum : -1;
    gear->dual = right && left && right->weapon->dualweapon == left->weapon && left->weapon->dualweapon == right->weapon;
    gear->hat = hat ? hat->obj->obj : -1;
}

/* One pass over the guards: copy living soldiers' outfits, count the
 * director's guards and whether any guard has seen Bond recently. */
static s32 scanGuards(s32 *living)
{
    s32 i, noticed = FALSE;
    *living = 0;
    for (i = 0; i < slotCount(); i++)
    {
        ChrRecord *chr = &g_ChrSlots[i];
        if (chr->model == NULL || chr->prop == NULL || chrIsDead(chr)) continue;
        if (slotDirector[i]) (*living)++;
        if (chrSawTargetRecently(chr)) noticed = TRUE;
        if (portReinforcementsSlotIsSource(i) && chrGetEquippedWeaponProp(chr, GUNRIGHT) != NULL) noteGear(i, chr);
    }
    return noticed;
}

static f32 flatDistSq(coord3d *a, coord3d *b)
{
    const f32 dx = a->f[0] - b->f[0], dz = a->f[2] - b->f[2];
    return dx * dx + dz * dz;
}

/* Bond's waypoint: nearest across the floor, heavily penalising other floors. */
static waypoint *nearestWaypoint(coord3d *pos)
{
    waypoint *node = g_CurrentSetup.pathwaypoints, *best = NULL;
    f32 bestScore = 0.0f;
    if (node == NULL || g_CurrentSetup.pads == NULL) return NULL;
    for (; node->padID >= 0; node++)
    {
        PadRecord *pad = &g_CurrentSetup.pads[node->padID];
        const f32 dy = pad->pos.f[1] - pos->f[1];
        const f32 score = flatDistSq(&pad->pos, pos) + dy * dy * 16.0f;
        if (best == NULL || score < bestScore)
        {
            best = node;
            bestScore = score;
        }
    }
    return best;
}

/* Collision a spot is tested against, as chrAdjustPosForSpawn tests its own:
 * what blocks the walk from the pad, and what a guard standing there hits. */
#define SPOT_WALK_CD (CDTYPE_OBJS | CDTYPE_DOORS | CDTYPE_PATHBLOCKER)
#define SPOT_FIT_CD (CDTYPE_OBJS | CDTYPE_DOORS | CDTYPE_PLAYERS | CDTYPE_CHRS | CDTYPE_PATHBLOCKER)
#define SPOT_RADIUS 20.0f

/* A free spot at a pad, or -1: the pad itself, then the two rings around it
 * (port_reinforcements_director.h). It makes the tests chrSpawnAtCoord makes
 * on a position, so the spawn that follows takes the spot as given. */
static s32 chooseSpot(PadRecord *pad, coord3d *spot, StandTile **stan)
{
    s32 i;
    for (i = 0; i < PORT_DIRECTOR_PAD_SPOTS; i++)
    {
        StandTile *tile = pad->stan;
        f32 dx, dz;
        portDirectorSpotOffset(i, &dx, &dz);
        spot->f[0] = pad->pos.f[0] + dx;
        spot->f[1] = pad->pos.f[1];
        spot->f[2] = pad->pos.f[2] + dz;
        /* the walk from the pad also finds the spot's own floor tile */
        if (i > 0 && !stanTestLineUnobstructed(&tile, pad->pos.f[0], pad->pos.f[2], spot->f[0], spot->f[2],
                SPOT_WALK_CD, 0.0f, 1.0f, 0.0f, 1.0f)) continue;
        if (stanTestVolume(&tile, spot->f[0], spot->f[2], SPOT_RADIUS, SPOT_FIT_CD, 0.0f, 1.0f) >= 0) continue;
        if (!chrIsPosOffScreen(spot, tile) || !portReinforcementsDirectorSpotClear(spot)) continue;
        *stan = tile;
        return i;
    }
    return -1;
}

/* Why the last pad search found nothing (GE_REINFORCEMENTS_LOG). */
static s32 searchInRange, searchOnScreen, searchNoSpot, searchBadRoute;

/* Where the next guard starts. */
typedef struct Start
{
    waypoint *point;
    coord3d pos;
    StandTile *stan;
    s32 spot;   /* 0: on the pad */
    s32 hops;
} Start;

/* Co-Op: a living teammate nearer the pad than a guard may come to Bond. The
 * sight tests are the current player's alone, so a pad beside another player
 * is refused by distance. */
static s32 besideTeammate(coord3d *pos)
{
    s32 i;
    for (i = 0; i < getPlayerCount(); i++)
    {
        struct player *other = g_playerPointers[i];
        if (other == NULL || other == g_CurrentPlayer || other->prop == NULL || other->bonddead) continue;
        if (flatDistSq(pos, &other->prop->pos) < PORT_DIRECTOR_MIN_DIST * PORT_DIRECTOR_MIN_DIST) return TRUE;
    }
    return FALSE;
}

/* The best pad for the next guard and a free spot at it; FALSE for none. */
static s32 chooseStart(coord3d *bond, Start *best)
{
    waypoint *candidates[CANDIDATE_MAX];
    waypoint *route[ROUTE_MAX];
    waypoint *target = nearestWaypoint(bond), *node;
    s32 count = 0, tried = 0, i;
    best->point = NULL;
    searchInRange = searchOnScreen = searchNoSpot = searchBadRoute = 0;
    if (target == NULL) return FALSE;
    for (node = g_CurrentSetup.pathwaypoints; node->padID >= 0 && count < CANDIDATE_MAX; node++)
    {
        PadRecord *pad = &g_CurrentSetup.pads[node->padID];
        if (pad->stan == NULL || besideTeammate(&pad->pos)) continue;
        if (portDirectorPadInRange(pad->pos.f[0] - bond->f[0], pad->pos.f[1] - bond->f[1], pad->pos.f[2] - bond->f[2]))
        {
            candidates[count++] = node;
        }
    }
    for (i = count - 1; i > 0; i--)
    {
        const s32 j = (s32)(randomGetNext() % (u32)(i + 1));
        node = candidates[i];
        candidates[i] = candidates[j];
        candidates[j] = node;
    }
    searchInRange = count;
    for (i = 0; i < count && tried < PORT_DIRECTOR_CANDIDATES; i++)
    {
        PadRecord *pad = &g_CurrentSetup.pads[candidates[i]->padID];
        Start start;
        if (!chrIsPosOffScreen(&pad->pos, pad->stan)) { searchOnScreen++; continue; }
        start.spot = chooseSpot(pad, &start.pos, &start.stan);
        if (start.spot < 0) { searchNoSpot++; continue; }
        tried++;
        start.hops = waypointFindRoute(candidates[i], target, route, ROUTE_MAX) - 1;
        if (!portDirectorRouteInRange(start.hops)) { searchBadRoute++; continue; }
        if (best->point == NULL || start.hops < best->hops)
        {
            start.point = candidates[i];
            *best = start;
        }
    }
    return best->point != NULL;
}

static SourceGear *nearestGear(coord3d *pos)
{
    SourceGear *best = NULL;
    f32 bestDist = 0.0f;
    s32 i;
    for (i = 0; i < PORT_REINFORCEMENTS_MAX_SLOTS; i++)
    {
        SourceGear *gear = &sourceGear[i];
        if (!gear->seen) continue;
        if (best == NULL || flatDistSq(&gear->placedAt, pos) < bestDist)
        {
            best = gear;
            bestDist = flatDistSq(&gear->placedAt, pos);
        }
    }
    return best;
}

static void giveGear(ChrRecord *chr, SourceGear *gear)
{
    PropRecord *right = NULL, *left = NULL, *hat = NULL;
    if (gear->modelR >= 0) right = chrGiveWeapon(chr, gear->modelR, gear->itemR, 0);
    if (gear->modelL >= 0) left = chrGiveWeapon(chr, gear->modelL, gear->itemL, 0x10000000);
    if (gear->dual && right && left) propweaponSetDual(left->weapon, right->weapon);
    if (gear->hat >= 0) hat = hatCreateForChr(chr, gear->hat, 0);
    if (logEnabled() && ((gear->modelR >= 0 && right == NULL) || (gear->modelL >= 0 && left == NULL)
            || (gear->hat >= 0 && hat == NULL)))
    {
        fprintf(stderr, "[reinforcements] t=%d director guard refused:%s%s%s\n", g_GlobalTimer,
            gear->modelR >= 0 && right == NULL ? " right gun" : "", gear->modelL >= 0 && left == NULL ? " left gun" : "",
            gear->hat >= 0 && hat == NULL ? " hat" : "");
    }
}

static void sendGuard(coord3d *bond)
{
    Start start;
    PadRecord *pad;
    SourceGear *gear;
    PropRecord *prop;
    f32 angle;
    if (!chooseStart(bond, &start))
    {
        if (logEnabled())
        {
            fprintf(stderr, "[reinforcements] t=%d no pad: %d in range, %d on screen, %d without a free spot, %d bad route\n",
                g_GlobalTimer, searchInRange, searchOnScreen, searchNoSpot, searchBadRoute);
        }
        return;
    }
    pad = &g_CurrentSetup.pads[start.point->padID];
    gear = nearestGear(&pad->pos);
    if (gear == NULL) return;
    /* facing Bond, in atan2's -pi..pi as chrSpawnAtPad gives a pad's look */
    angle = atan2f(bond->f[0] - start.pos.f[0], bond->f[2] - start.pos.f[2]);
    portReinforcementsSetDirectorSpawn(TRUE);
    prop = chrSpawnAtCoord(gear->body, -1, &start.pos, start.stan, angle,
        ailistFindById(GAILIST_STANDARD_CLONE), 0);
    portReinforcementsSetDirectorSpawn(FALSE);
    if (prop == NULL || prop->chr == NULL)
    {
        if (logEnabled())
        {
            fprintf(stderr, "[reinforcements] t=%d spawn refused at pad %d spot %d (%d route steps), %d free slots\n",
                g_GlobalTimer, start.point->padID, start.spot, start.hops, chrGetNumFree());
        }
        return;
    }
    giveGear(prop->chr, gear);
    portReinforcementsMarkDirectorGuard(prop->chr);
    {
        const s32 slot = (s32)(prop->chr - g_ChrSlots);
        if (slot >= 0 && slot < PORT_REINFORCEMENTS_MAX_SLOTS) slotDirector[slot] = TRUE;
        if (logEnabled())
        {
            fprintf(stderr, "[reinforcements] t=%d director sent slot %d (body %d, gun %d) from pad %d spot %d: %d route steps, %.0f from Bond, %d free slots\n",
                g_GlobalTimer, slot, gear->body, gear->itemR, start.point->padID, start.spot, start.hops,
                sqrtf(flatDistSq(&prop->pos, bond)), chrGetNumFree());
        }
    }
    lastSpawn = g_GlobalTimer;
}

/* Hit entries no guard on screen holds (port_model_hit_pool.h). */
static s32 hitEntriesFree(void)
{
    const ModelHitEntry *entry;
    s32 count = 0;
    for (entry = g_ModelHitFreeList; entry != NULL && count < PORT_MODEL_HIT_ENTRIES; entry = entry->next) count++;
    return count;
}

/* Run-time guns and hats in use: held, or lying on the floor. */
static s32 gunsInUse(void)
{
    s32 i, count = 0;
    for (i = 0; i < MAX_WEAPON_SLOTS; i++) count += g_WeaponSlots[i].prop != NULL;
    return count;
}

static s32 hatsInUse(void)
{
    s32 i, count = 0;
    for (i = 0; i < MAX_HAT_SLOTS; i++) count += g_HatSlots[i].prop != NULL;
    return count;
}

static s32 propsFree(void)
{
    const PropRecord *prop;
    s32 count = 0;
    for (prop = g_FreeProps; prop != NULL && count < MAX_PROPS; prop = prop->prev) count++;
    return count;
}

/* GE_REINFORCEMENTS_LOG: every 5 seconds, how many guards the director and
 * the level hold and what room is left. */
static void logStatus(const PortReinforcementRules *rules, s32 living)
{
    static s32 lastStatus = -1;
    s32 i, alive = 0, onScreen = 0, unarmed = 0;
    if (lastStatus >= 0 && g_GlobalTimer >= lastStatus && g_GlobalTimer - lastStatus < 5 * PORT_REINFORCEMENTS_TICKS) return;
    lastStatus = g_GlobalTimer;
    for (i = 0; i < g_NumChrSlots; i++)
    {
        ChrRecord *chr = &g_ChrSlots[i];
        if (chr->model == NULL || chr->prop == NULL) continue;
        if (!chrIsDead(chr)) alive++;
        if (chr->prop->flags & PROPFLAG_ONSCREEN) onScreen++;
        if (!chrIsDead(chr) && chrGetEquippedWeaponProp(chr, GUNRIGHT) == NULL && chrGetEquippedWeaponProp(chr, GUNLEFT) == NULL) unarmed++;
    }
    fprintf(stderr, "[reinforcements] t=%d status: director %d of %d alive, chrs %d alive %d on screen %d unarmed, %d of %d slots free, %d of %d hit entries free, stage bank %d bytes left\n",
        g_GlobalTimer, living, rules->directorCap, alive, onScreen, unarmed, chrGetNumFree(), g_NumChrSlots,
        hitEntriesFree(), PORT_MODEL_HIT_ENTRIES, (s32)mempGetBankSizeLeft(MEMPOOL_STAGE));
    fprintf(stderr, "[reinforcements] t=%d pools: %d of %d run-time guns in use, %d of %d run-time hats in use, %d props free\n",
        g_GlobalTimer, gunsInUse(), MAX_WEAPON_SLOTS, hatsInUse(), MAX_HAT_SLOTS, propsFree());
}

/* GE_REINFORCEMENTS_FORCE=1 (audits): the director sends without Bond being
 * noticed, so a soak can start where no guard sees him. */
static s32 forced(void)
{
    static s32 cached = -1;
    if (cached < 0) cached = getenv("GE_REINFORCEMENTS_FORCE") != NULL;
    return cached;
}

/* GE_REINFORCEMENTS_EVERY=N (audits): the level's own interval gives way to N
 * ticks, so a soak that needs thousands of guards (Visual Dead Bodies Kept,
 * FORK-114) gets them in minutes. */
static s32 forcedTicks(void)
{
    static s32 cached = -1;
    if (cached < 0)
    {
        const char *env = getenv("GE_REINFORCEMENTS_EVERY");
        cached = env != NULL && atoi(env) > 0 ? atoi(env) : 0;
    }
    return cached;
}

void portReinforcementsDirectorTick(void)
{
    PortReinforcementRules rules = portReinforcementsStageRules();
    PropRecord *bond;
    s32 living;
    if (rules.directorTicks > 0 && forcedTicks() > 0) rules.directorTicks = forcedTicks();
    if (rules.directorTicks <= 0 || g_ChrSlots == NULL || g_CurrentPlayer == NULL || g_CurrentPlayer->bonddead) return;
    bond = getCurrentPlayerProp();
    if (bond == NULL) return;
    if (scanGuards(&living) || alarmIsActive() || forced()) lastNoticed = g_GlobalTimer;
    if (logEnabled()) logStatus(&rules, living);
    if (!portDirectorDue(&rules, portDirectorActive(lastNoticed, g_GlobalTimer), living, lastSpawn,
            g_GlobalTimer, chrGetNumFree())) return;
    if (lastTry >= 0 && g_GlobalTimer - lastTry < (forcedTicks() > 0 ? forcedTicks() : PORT_DIRECTOR_TRY_TICKS)) return;
    lastTry = g_GlobalTimer;
    sendGuard(&bond->pos);
}
