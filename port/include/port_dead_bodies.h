/* Visual Dead Bodies Kept (FORK-114): dead guards stay where they fall.
 *
 * Rare fades a dead character over 1.5 seconds once its death animation ends
 * (chrlvTickDead) and frees it: its character slot, model slot and prop go
 * back to their pools, and scripts see that it no longer exists.
 *
 * Original keeps that: no body is kept. 100 (the default of a desktop
 * build), 500, 1000 and 5000 keep that many bodies in a solo mission. A body
 * is kept at the tick Rare would have freed it, and at
 * that tick it becomes, to the game, a character that no longer exists:
 * - its number is cleared and chrFindByLiteralId passes over it, so a script
 *   that waits for it to be gone (Rare's clone rule, a respawn of a fixed
 *   guard number) goes on as it always did;
 * - it leaves Reinforcements' tables (FORK-081) and its spawn clearance;
 * - its AI list, action tick and animation stop, and it leaves the rooms'
 *   prop lists, which are what collision, explosions and doors read;
 * - any item still attached to it but its hat is freed, as Rare frees them.
 * What stays is what is drawn: the character record, its posed model, its
 * prop (for the rooms it lies in) and its hat. When a mission holds its count,
 * the oldest body fades as Rare's would, or goes at once when it is out of
 * view. Blood on kept bodies is given up, oldest first, when a new stain
 * finds the stain store full.
 *
 * The pools that hold a body grow with the level, when the stage loads
 * (port_dead_bodies_pools.h): character slots, animated and plain model
 * slots, props, run-time hat slots, the stain store, and the frame's vertex
 * and display list buffers for the bodies drawn at once. At most 1000 kept
 * bodies are drawn in a frame, the nearest in view; the rest wait.
 *
 * Dead Bodies Shootable (on by default) lets a kept body take the player's
 * shots as a body in its death animation does: the impact sound, the puffs,
 * a blood stain, a hat knocked off, a hit in the accuracy figures; no damage,
 * no hit marker. A kept body never stops the bullet, and one shot marks three
 * of them at most, so a pile of bodies is not cover for a living guard.
 *
 * Multiplayer, demo playback and the title screen keep Original. The level is
 * read when a stage loads, so a change applies from the next mission start;
 * Dead Bodies Shootable is read as each shot is tested. */
#ifndef PORT_DEAD_BODIES_H
#define PORT_DEAD_BODIES_H

#include <ultra64.h>
#include "port_dead_bodies_pools.h"

#define PORT_DEAD_BODIES_ORIGINAL 0
#define PORT_DEAD_BODIES_MAX 4
/* 100 by default in a desktop build someone plays (the owner's choice,
 * 2026-12-05). Three kinds of build start at Original:
 * - one that draws nothing (no GE_VIDEO: the headless builds, which read no
 *   midas.ini) and the comparison build (GE_COMPARE): the setting is drawn
 *   only, and their pool budgets, traces and digests were measured with
 *   Rare's pools;
 * - the browser build (the owner's choice, the same day): a drawn body costs
 *   it three to six times what it costs the Windows build, and nothing was
 *   measured on a phone or tablet. A player there can still choose a count.
 * GE_DEAD_BODIES_LEVEL sets any build's level for an audit
 * (port_dead_bodies_audit.h). */
#define PORT_DEAD_BODIES_PLAYED_DEFAULT 1
#define PORT_DEAD_BODIES_DEFAULT_FOR(video, compare, browser) \
    (((video) && !(compare) && !(browser)) ? PORT_DEAD_BODIES_PLAYED_DEFAULT : PORT_DEAD_BODIES_ORIGINAL)
#ifdef __EMSCRIPTEN__
#define PORT_DEAD_BODIES_BUILD_BROWSER 1
#else
#define PORT_DEAD_BODIES_BUILD_BROWSER 0
#endif
#ifdef GE_VIDEO
#define PORT_DEAD_BODIES_BUILD_DRAWS 1
#else
#define PORT_DEAD_BODIES_BUILD_DRAWS 0
#endif
#ifdef GE_COMPARE
#define PORT_DEAD_BODIES_BUILD_COMPARES 1
#else
#define PORT_DEAD_BODIES_BUILD_COMPARES 0
#endif
#define PORT_DEAD_BODIES_DEFAULT \
    PORT_DEAD_BODIES_DEFAULT_FOR(PORT_DEAD_BODIES_BUILD_DRAWS, PORT_DEAD_BODIES_BUILD_COMPARES, \
                                 PORT_DEAD_BODIES_BUILD_BROWSER)
#define PORT_DEAD_BODIES_SHOOTABLE_DEFAULT 1

/* Kept bodies one shot marks at most (a shot holds 10 hits in all). */
#define PORT_DEAD_BODIES_SHOT_HITS 3

/* Frame data one drawn body may take: matrices for its joints and hat from
 * the vertex buffer, and display list commands, in 8-byte commands (a 64-bit
 * build's are 16 bytes; dyn.c scales them as it scales the buffer). Dam's
 * soldiers were measured at 1344 and 1792 bytes a body (303 drawn, against
 * the same run with none drawn). */
#define PORT_DEAD_BODIES_VTX_BYTES 2048
#define PORT_DEAD_BODIES_GFX_BYTES 2560

/* Blood: Rare's stain store holds 1000 vertices in 40 batches on PC. Its
 * counters are 16 bits, so it cannot hold a stain for every body of the
 * larger levels; the oldest kept stains make room instead. */
#define PORT_DEAD_BODIES_BLOOD_VERTICES_MOST 30000
#define PORT_DEAD_BODIES_BLOOD_BATCHES_MOST 4000

static inline s32 portDeadBodiesClamp(s32 level)
{
    if (level <= PORT_DEAD_BODIES_ORIGINAL) return PORT_DEAD_BODIES_ORIGINAL;
    return level > PORT_DEAD_BODIES_MAX ? PORT_DEAD_BODIES_MAX : level;
}

/* The bodies a level keeps. */
static inline s32 portDeadBodiesCount(s32 level)
{
    switch (portDeadBodiesClamp(level))
    {
        case 1: return 100;
        case 2: return 500;
        case 3: return 1000;
        case 4: return PORT_DEAD_BODIES_MOST;
        default: return 0;
    }
}

/* The level a stage plays at: Original for multiplayer, demo playback (its
 * recorded input expects Rare's pools) and the title screen. */
static inline s32 portDeadBodiesStageLevel(s32 setting, s32 players, s32 demo, s32 title)
{
    return (players != 1 || demo || title) ? PORT_DEAD_BODIES_ORIGINAL : portDeadBodiesClamp(setting);
}

static inline s32 portDeadBodiesSlotsFor(s32 count)
{
    return count > 0 ? count + PORT_DEAD_BODIES_FADING : 0;
}

static inline s32 portDeadBodiesDrawnFor(s32 count)
{
    return count < PORT_DEAD_BODIES_DRAWN_MOST ? count : PORT_DEAD_BODIES_DRAWN_MOST;
}

static inline s32 portDeadBodiesBloodVerticesFor(s32 count)
{
    const s32 want = count * 100;
    return want < PORT_DEAD_BODIES_BLOOD_VERTICES_MOST ? want : PORT_DEAD_BODIES_BLOOD_VERTICES_MOST;
}

static inline s32 portDeadBodiesBloodBatchesFor(s32 count)
{
    const s32 want = count * 4;
    return want < PORT_DEAD_BODIES_BLOOD_BATCHES_MOST ? want : PORT_DEAD_BODIES_BLOOD_BATCHES_MOST;
}

/* The kept bodies, oldest first: character slot numbers in a ring. */
typedef struct PortDeadBodiesQueue
{
    s16 slots[PORT_DEAD_BODIES_MOST];
    s32 head;
    s32 count;
} PortDeadBodiesQueue;

/* The i-th oldest, or -1. */
static inline s32 portDeadBodiesQueueAt(const PortDeadBodiesQueue *queue, s32 i)
{
    if (i < 0 || i >= queue->count) return -1;
    return queue->slots[(queue->head + i) % PORT_DEAD_BODIES_MOST];
}

/* FALSE when the ring is full: the caller releases the oldest first. */
static inline s32 portDeadBodiesQueuePush(PortDeadBodiesQueue *queue, s32 slot)
{
    if (queue->count >= PORT_DEAD_BODIES_MOST) return FALSE;
    queue->slots[(queue->head + queue->count) % PORT_DEAD_BODIES_MOST] = (s16)slot;
    queue->count++;
    return TRUE;
}

/* The oldest, taken off; -1 when empty. */
static inline s32 portDeadBodiesQueuePop(PortDeadBodiesQueue *queue)
{
    const s32 slot = portDeadBodiesQueueAt(queue, 0);
    if (slot < 0) return -1;
    queue->head = (queue->head + 1) % PORT_DEAD_BODIES_MOST;
    queue->count--;
    return slot;
}

/* Take one slot out wherever it is, keeping the order of the rest. */
static inline s32 portDeadBodiesQueueRemove(PortDeadBodiesQueue *queue, s32 slot)
{
    s32 i, found = FALSE;
    for (i = 0; i < queue->count; i++)
    {
        const s32 at = (queue->head + i) % PORT_DEAD_BODIES_MOST;
        if (!found && queue->slots[at] == slot) { found = TRUE; continue; }
        if (found) queue->slots[(at + PORT_DEAD_BODIES_MOST - 1) % PORT_DEAD_BODIES_MOST] = queue->slots[at];
    }
    if (found) queue->count--;
    return found;
}

/* The keep-th smallest of n distances (keep from 1 to n), for choosing the
 * nearest bodies; it reorders the array. */
static inline f32 portDeadBodiesNearestCutoff(f32 *dist, s32 n, s32 keep)
{
    s32 lo = 0, hi = n - 1;
    const s32 want = keep - 1;
    while (lo < hi)
    {
        const f32 pivot = dist[lo + (hi - lo) / 2];
        s32 i = lo, j = hi;
        while (i <= j)
        {
            while (dist[i] < pivot) i++;
            while (dist[j] > pivot) j--;
            if (i <= j)
            {
                const f32 swap = dist[i];
                dist[i] = dist[j];
                dist[j] = swap;
                i++;
                j--;
            }
        }
        if (want <= j) hi = j;
        else if (want >= i) lo = i;
        else break;
    }
    return dist[want];
}

/* Settings (port_dead_bodies.c). */
s32 portDeadBodiesOptionGet(const char *key, s32 *value);
s32 portDeadBodiesOptionSet(const char *key, s32 value);
s32 portDeadBodiesSetting(void);
s32 portDeadBodiesShootableSetting(void);

/* Game hooks (port_dead_bodies_game.c). */
struct ChrRecord;
struct PropRecord;
struct ShotData;
void portDeadBodiesStageBegin(void);            /* dynInitMemory: latches the stage's level */
s32 portDeadBodiesStageCount(void);
s32 portDeadBodiesVtxBytes(void);               /* added to each half of the frame's buffers */
s32 portDeadBodiesGfxBytes(void);
s32 portDeadBodiesBloodVertices(void);          /* added to the stain store */
s32 portDeadBodiesBloodBatches(void);
void portDeadBodiesDied(struct ChrRecord *chr); /* chrlvTickDie: its death animation ended */
s32 portDeadBodiesTickDead(struct ChrRecord *chr);              /* chrlvTickDead: TRUE holds Rare's fade */
s32 portDeadBodiesTick(struct PropRecord *prop, s32 *visible);  /* chrTick: 0 not kept, 1 kept, 2 free it now */
void portDeadBodiesChrFreed(struct ChrRecord *chr);             /* chrpropCleanupForRemoval */
void portDeadBodiesFrame(void);                 /* lv.c, once a frame after propsTick */
s32 portDeadBodiesSlotKept(s32 slot);
s32 portDeadBodiesChrKept(struct ChrRecord *chr);
struct ChrRecord *portDeadBodiesFindLiteral(s32 chrnum);        /* chrFindByLiteralId while bodies are kept */
s32 portDeadBodiesTakesShot(struct ChrRecord *chr, struct ShotData *shot);  /* chrTestHit, for ACT_DEAD */
s32 portDeadBodiesShotStops(struct ChrRecord *chr);             /* chrTestHit: FALSE for a kept body it marks */
s32 portDeadBodiesBloodMakeRoom(void);          /* vtxstore_allocate: the stain store is full */

#endif
