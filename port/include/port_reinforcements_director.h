/* Reinforcements (FORK-081): the director's rules. The engine side is in
 * port_reinforcements_director.c; the level settings in port_reinforcements.h.
 *
 * Once Bond has been noticed (a guard saw him within Rare's 10-second memory,
 * or the alarm is on), the director keeps sending guards for 20 more seconds:
 * one per directorTicks while fewer than directorCap of its guards are alive
 * and Rare's 10 spare character slots stay free. Each comes from a waypoint
 * pad (so it starts on the navigation network) that:
 * - lies 600 to 6000 units from Bond across the floor and within 400 up or down,
 * - has a waypoint route to Bond's nearest waypoint of 2 to 14 steps,
 * - is off screen (its room not drawn, or out of the view) and
 * - has a free spot: the pad itself, or one of 20 around it (8 at 70 units,
 *   12 at 140) that a straight walk from the pad reaches, where a guard fits,
 *   off screen, with no living character within 60 units, no fallen one
 *   within 30 and Bond not within 300.
 * Of up to ten candidates tried, the one with the shortest route wins. The
 * guard wears the body and guns of the nearest placed soldier, gets Rare's
 * clone AI (run to Bond, then act as a standard guard) and never clones.
 *
 * Until 2026-12-03 a guard started only on the pad itself, and any character
 * within 60 units of it, living or fallen, ruled the pad out. Guards that
 * could not reach Bond stood on the pads, so a 10x soak stopped at 16 to 66
 * guards of its 80 (FORK_CHANGES.md, FORK-081). */
#ifndef PORT_REINFORCEMENTS_DIRECTOR_H
#define PORT_REINFORCEMENTS_DIRECTOR_H

#include <ultra64.h>
#include "port_reinforcements.h"

#define PORT_DIRECTOR_NOTICED_TICKS (20 * PORT_REINFORCEMENTS_TICKS)
#define PORT_DIRECTOR_TRY_TICKS PORT_REINFORCEMENTS_TICKS   /* one pad search a second at most */
#define PORT_DIRECTOR_MIN_DIST 600.0f
#define PORT_DIRECTOR_MAX_DIST 6000.0f
#define PORT_DIRECTOR_MAX_DY 400.0f
#define PORT_DIRECTOR_MIN_HOPS 2
#define PORT_DIRECTOR_MAX_HOPS 14
#define PORT_DIRECTOR_CANDIDATES 10
/* Room an added spawn keeps around it. Rare's own test (chrAdjustPosForSpawn)
 * is a 20-unit circle against standing characters only. */
#define PORT_SPAWN_CLEARANCE 60.0f
#define PORT_SPAWN_CLEARANCE_Y 200.0f
#define PORT_SPAWN_BOND_CLEARANCE 300.0f
/* A director guard may start beside a fallen character, not on it; a clone
 * keeps the full clearance from the fallen too. */
#define PORT_SPAWN_FALLEN_CLEARANCE 30.0f
/* The spots of a pad: index 0 is the pad, 1 to 8 a ring at 70 units, 9 to 20
 * a ring at 140. Neighbours on the inner ring are 54 units apart, so two
 * living guards never hold both; every other pair is 70 or more apart. */
#define PORT_DIRECTOR_PAD_SPOTS 21

/* The room an added spawn keeps from a character. */
static inline f32 portSpawnClearanceFrom(s32 directorSpawn, s32 fallen)
{
    return (directorSpawn && fallen) ? PORT_SPAWN_FALLEN_CLEARANCE : PORT_SPAWN_CLEARANCE;
}

/* A spot's offset from its pad across the floor. */
static inline void portDirectorSpotOffset(s32 spot, f32 *dx, f32 *dz)
{
    /* unit directions every 45 degrees, then every 30 */
    static const f32 ring8[8][2] = {
        { 1.0f, 0.0f }, { 0.7071f, 0.7071f }, { 0.0f, 1.0f }, { -0.7071f, 0.7071f },
        { -1.0f, 0.0f }, { -0.7071f, -0.7071f }, { 0.0f, -1.0f }, { 0.7071f, -0.7071f },
    };
    static const f32 ring12[12][2] = {
        { 1.0f, 0.0f }, { 0.866f, 0.5f }, { 0.5f, 0.866f }, { 0.0f, 1.0f },
        { -0.5f, 0.866f }, { -0.866f, 0.5f }, { -1.0f, 0.0f }, { -0.866f, -0.5f },
        { -0.5f, -0.866f }, { 0.0f, -1.0f }, { 0.5f, -0.866f }, { 0.866f, -0.5f },
    };
    *dx = *dz = 0.0f;
    if (spot >= 1 && spot <= 8)
    {
        *dx = ring8[spot - 1][0] * 70.0f;
        *dz = ring8[spot - 1][1] * 70.0f;
    }
    else if (spot >= 9 && spot < PORT_DIRECTOR_PAD_SPOTS)
    {
        *dx = ring12[spot - 9][0] * 140.0f;
        *dz = ring12[spot - 9][1] * 140.0f;
    }
}

/* Is the director sending? lastNoticed < 0: Bond has not been noticed. */
static inline s32 portDirectorActive(s32 lastNoticed, s32 now)
{
    return lastNoticed >= 0 && now - lastNoticed < PORT_DIRECTOR_NOTICED_TICKS;
}

/* May it send one now? lastSpawn < 0: it has not sent one this stage. */
static inline s32 portDirectorDue(const PortReinforcementRules *rules, s32 active, s32 living,
    s32 lastSpawn, s32 now, s32 freeChrs)
{
    if (rules->directorTicks <= 0 || !active || living >= rules->directorCap) return FALSE;
    if (freeChrs < portReinforcementsFreeChrsNeeded(TRUE)) return FALSE;
    return lastSpawn < 0 || now - lastSpawn >= rules->directorTicks;
}

/* A pad's offset from Bond: near enough to matter, far enough to be unseen. */
static inline s32 portDirectorPadInRange(f32 dx, f32 dy, f32 dz)
{
    const f32 flat = dx * dx + dz * dz;
    if (dy > PORT_DIRECTOR_MAX_DY || dy < -PORT_DIRECTOR_MAX_DY) return FALSE;
    return flat >= PORT_DIRECTOR_MIN_DIST * PORT_DIRECTOR_MIN_DIST
        && flat <= PORT_DIRECTOR_MAX_DIST * PORT_DIRECTOR_MAX_DIST;
}

/* waypointFindRoute's step count from the pad to Bond's waypoint. */
static inline s32 portDirectorRouteInRange(s32 hops)
{
    return hops >= PORT_DIRECTOR_MIN_HOPS && hops <= PORT_DIRECTOR_MAX_HOPS;
}

/* Is something at this offset from a spawn point too close to it? */
static inline s32 portSpawnTooClose(f32 dx, f32 dy, f32 dz, f32 radius)
{
    if (dy > PORT_SPAWN_CLEARANCE_Y || dy < -PORT_SPAWN_CLEARANCE_Y) return FALSE;
    return dx * dx + dz * dz < radius * radius;
}

#endif
