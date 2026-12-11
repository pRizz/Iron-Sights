/* Reinforcements (FORK-081): how many guards the level sends after Bond.
 *
 * Rare's only general reinforcement is the clone: a guard running the
 * standard guard AI (chraidata.c m_TryCloneSendOrRunToBond) that hears Bond
 * before Bond has seen it spawns one copy of itself beside it, which runs to
 * Bond while the original holds its post. Only guards whose setup sets the
 * clone flag do it (Archives, Runway, Surface 1, Bunker 1 and Bunker 2), and
 * each one keeps a single clone. Every spawn needs 3 free character slots,
 * and the pool holds the level's placed guards plus 10.
 *
 * Original keeps all of that. Relentless and its multiples (2x, 5x, 10x):
 * - let any placed guard with a soldier's body clone too (never named
 *   characters, civilians, scientists, invincible characters or clones);
 * - keep up to 3 living clones per guard, the next one at most every 4
 *   seconds while gunfire is still heard;
 * - let a guard Bond has already seen call one more clone while it is off
 *   screen, so the clone never pops into view;
 * - add 24 character slots times the multiple, with matching model slots, at
 *   stage load. A clone Rare would not have made only spawns while 10 slots
 *   stay free, so level scripts keep the room they always had for their own
 *   spawns.
 *
 * Clones need a guard that hears Bond before Bond sees it, which open levels
 * such as Dam rarely give. These levels therefore also run a director
 * (port_reinforcements_director.c): once a guard has seen Bond or the alarm is
 * on, it sends a guard every 10 seconds, up to 8 of its own alive, from a
 * waypoint pad Bond cannot see that has a route to him. The multiple is the
 * director's: 2x sends one every 5 seconds up to 16 alive, 5x every 2 seconds
 * up to 40, 10x every second up to 80. Clones stay at 3 a guard at every
 * multiple: they spawn beside their guard, where there is no room for more.
 *
 * Every added spawn, clone or director guard, keeps 60 units clear of other
 * characters, which Rare's spawn test alone does not.
 *
 * Each added slot also brings room for its guard's gear: plain models for two
 * guns and a hat (below), and gun records, hat records and props
 * (port_reinforcements_pools.h). Without them a spawn past Rare's 30 run-time
 * guns came unarmed.
 *
 * The level is read when a stage loads, so a change applies from the next
 * mission start. Demo playback and multiplayer keep Original.
 *
 * The setting's stored numbers never change meaning. 1 was "More" (2 clones a
 * guard every 8 seconds, a director guard every 20 seconds up to 4, 12
 * slots), removed on 2026-12-03 at the owner's request: a stored 1 reads as
 * Relentless, and a mission record made at More keeps its name. */
#ifndef PORT_REINFORCEMENTS_H
#define PORT_REINFORCEMENTS_H

#include <ultra64.h>
#include <bondconstants.h>
#include "port_dead_bodies_pools.h"
#include "port_reinforcements_pools.h"

#define PORT_REINFORCEMENTS_ORIGINAL 0
#define PORT_REINFORCEMENTS_RETIRED_MORE 1   /* reads as Relentless; old records only */
#define PORT_REINFORCEMENTS_RELENTLESS 2
#define PORT_REINFORCEMENTS_RELENTLESS_2X 3
#define PORT_REINFORCEMENTS_RELENTLESS_5X 4
#define PORT_REINFORCEMENTS_RELENTLESS_10X 5
#define PORT_REINFORCEMENTS_MAX PORT_REINFORCEMENTS_RELENTLESS_10X
#define PORT_REINFORCEMENTS_DEFAULT PORT_REINFORCEMENTS_ORIGINAL

/* Rare's pool margin and spawn headroom (initguards.c, chrSpawnAtCoord). */
#define PORT_REINFORCEMENTS_UPSTREAM_SPARE_CHRS 10
#define PORT_REINFORCEMENTS_UPSTREAM_FREE_CHRS 3
/* g_GlobalTimer ticks per second */
#define PORT_REINFORCEMENTS_TICKS 60
/* Relentless's own figures; a multiple scales the slots and the director. */
#define PORT_REINFORCEMENTS_BASE_CHRS 24
#define PORT_REINFORCEMENTS_BASE_DIRECTOR_CAP 8
#define PORT_REINFORCEMENTS_BASE_DIRECTOR_TICKS (10 * PORT_REINFORCEMENTS_TICKS)
/* Side-table size; a slot past it is never a reinforcement source. 10x adds
 * 240 slots to the level's placed guards and Rare's 10: 512 holds those.
 * Visual Dead Bodies Kept (FORK-114) adds a slot for each body it keeps, and
 * a spawn takes the lowest free slot, so with bodies lying in the low ones
 * the living guards are in the high ones; the tables cover them all. */
#define PORT_REINFORCEMENTS_OWN_SLOTS 512
#define PORT_REINFORCEMENTS_MAX_SLOTS (PORT_REINFORCEMENTS_OWN_SLOTS + PORT_DEAD_BODIES_MOST_SLOTS)

typedef struct PortReinforcementRules
{
    s32 extraChrs;      /* character slots added at stage load */
    s32 clonesPerGuard; /* living clones one guard may have (0: Rare's rule) */
    s32 cooldownTicks;  /* least time between one guard's clones */
    s32 afterSeen;      /* a seen guard off screen may still call one */
    s32 directorTicks;  /* director: least time between its guards (0: off) */
    s32 directorCap;    /* director: most of its guards alive at once */
} PortReinforcementRules;

/* A stored value as a level: the retired More reads as Relentless. */
static inline s32 portReinforcementsClamp(s32 level)
{
    if (level <= PORT_REINFORCEMENTS_ORIGINAL) return PORT_REINFORCEMENTS_ORIGINAL;
    if (level == PORT_REINFORCEMENTS_RETIRED_MORE) return PORT_REINFORCEMENTS_RELENTLESS;
    return level > PORT_REINFORCEMENTS_MAX ? PORT_REINFORCEMENTS_MAX : level;
}

/* How many times Relentless's director a level runs; 0 at Original. */
static inline s32 portReinforcementsMultiple(s32 level)
{
    switch (portReinforcementsClamp(level))
    {
        case PORT_REINFORCEMENTS_RELENTLESS: return 1;
        case PORT_REINFORCEMENTS_RELENTLESS_2X: return 2;
        case PORT_REINFORCEMENTS_RELENTLESS_5X: return 5;
        case PORT_REINFORCEMENTS_RELENTLESS_10X: return 10;
        default: return 0;
    }
}

/* The name a level was played under, for a mission record: the retired More
 * keeps its own. NULL at Original and for a number no build has stored. */
static inline const char *portReinforcementsRecordName(s32 level)
{
    switch (level)
    {
        case PORT_REINFORCEMENTS_RETIRED_MORE: return "More";
        case PORT_REINFORCEMENTS_RELENTLESS: return "Relentless";
        case PORT_REINFORCEMENTS_RELENTLESS_2X: return "Relentless 2x";
        case PORT_REINFORCEMENTS_RELENTLESS_5X: return "Relentless 5x";
        case PORT_REINFORCEMENTS_RELENTLESS_10X: return "Relentless 10x";
        default: return NULL;
    }
}

static inline PortReinforcementRules portReinforcementRulesFor(s32 level)
{
    PortReinforcementRules rules = { 0, 0, 0, 0, 0, 0 };
    const s32 multiple = portReinforcementsMultiple(level);
    if (multiple <= 0) return rules;
    rules.extraChrs = PORT_REINFORCEMENTS_BASE_CHRS * multiple;
    rules.clonesPerGuard = 3;
    rules.cooldownTicks = 4 * PORT_REINFORCEMENTS_TICKS;
    rules.afterSeen = 1;
    rules.directorTicks = PORT_REINFORCEMENTS_BASE_DIRECTOR_TICKS / multiple;
    rules.directorCap = PORT_REINFORCEMENTS_BASE_DIRECTOR_CAP * multiple;
    return rules;
}

/* The level a stage plays at: Original for multiplayer (no placed guards)
 * and demo playback, whose recorded input expects Rare's guards. */
static inline s32 portReinforcementsStageLevel(s32 setting, s32 placedGuards, s32 demo)
{
    return (placedGuards <= 0 || demo) ? PORT_REINFORCEMENTS_ORIGINAL : portReinforcementsClamp(setting);
}

/* Spare model slots for the added characters: one animated model each, and
 * plain models for up to two guns and a hat. */
static inline s32 portReinforcementsExtraAnimModels(s32 extraChrs) { return extraChrs; }
static inline s32 portReinforcementsExtraModels(s32 extraChrs)
{
    return extraChrs * (PORT_REINFORCEMENTS_GUNS_PER_CHR + PORT_REINFORCEMENTS_HATS_PER_CHR);
}

/* The run-time gear pools for the added characters
 * (port_reinforcements_pools.h): gun records searched, hat records added and
 * props added to the free list. */
static inline s32 portReinforcementsWeaponSlotsFor(s32 extraChrs)
{
    return PORT_WEAPON_SLOTS_STOCK + extraChrs * PORT_REINFORCEMENTS_GUNS_PER_CHR;
}
static inline s32 portReinforcementsHatSlotsFor(s32 extraChrs) { return extraChrs * PORT_REINFORCEMENTS_HATS_PER_CHR; }
static inline s32 portReinforcementsPropsFor(s32 extraChrs) { return extraChrs * PORT_REINFORCEMENTS_PROPS_PER_CHR; }

/* Bodies a soldier wears: a clone of one is just another guard. Named
 * characters, Bond's outfits, civilians and scientists are left out. */
static inline s32 portReinforcementsSoldierBody(s32 body)
{
    switch (body)
    {
        case BODY_Jungle_Commando:
        case BODY_St_Petersburg_Guard:
        case BODY_Russian_Soldier:
        case BODY_Russian_Infantry:
        case BODY_Janus_Special_Forces:
        case BODY_Janus_Marine:
        case BODY_Russian_Commandant:
        case BODY_Siberian_Guard_1_Mishkin:
        case BODY_Naval_Officer:
        case BODY_Siberian_Special_Forces:
        case BODY_Helicopter_Pilot:
        case BODY_Siberian_Guard_2:
        case BODY_Arctic_Commando:
        case BODY_Moonraker_Elite_1_Male:
        case BODY_Moonraker_Elite_2_Female:
            return TRUE;
        default:
            return FALSE;
    }
}

/* What a guard is to the reinforcement rules. */
typedef struct PortReinforcementGuard
{
    s32 placed;        /* set up by the level, not spawned */
    s32 isClone;       /* made by a clone command */
    s32 cloneFlag;     /* the level's own clone flag (CHRFLAG_CLONE) */
    s32 invincible;
    s32 soldierBody;
} PortReinforcementGuard;

static inline s32 portReinforcementsEligible(const PortReinforcementRules *rules,
    const PortReinforcementGuard *guard)
{
    if (rules->clonesPerGuard <= 0 || !guard->placed || guard->isClone || guard->invincible) return FALSE;
    return guard->cloneFlag || guard->soldierBody;
}

/* May this guard call another clone now? Both sides of the cooldown are
 * g_GlobalTimer ticks; lastClone < 0 means it has not called one yet. */
static inline s32 portReinforcementsCloneDue(const PortReinforcementRules *rules,
    s32 livingClones, s32 lastClone, s32 now)
{
    if (livingClones >= rules->clonesPerGuard) return FALSE;
    return lastClone < 0 || now - lastClone >= rules->cooldownTicks;
}

/* Free character slots a spawn needs: Rare's 3, or for a clone Rare would
 * not have made, the 10 that Rare's pool kept spare for the level. */
static inline s32 portReinforcementsFreeChrsNeeded(s32 extraClone)
{
    return extraClone ? PORT_REINFORCEMENTS_UPSTREAM_SPARE_CHRS : PORT_REINFORCEMENTS_UPSTREAM_FREE_CHRS;
}

/* Settings (port_reinforcements.c). */
s32 portReinforcementsOptionGet(const char *key, s32 *value);
s32 portReinforcementsOptionSet(const char *key, s32 value);
s32 portReinforcementsSetting(void);

/* Game hooks (port_reinforcements_game.c). */
struct ChrRecord;
s32 portReinforcementsBeginStage(s32 placedGuards);   /* returns the slots to add */
s32 portReinforcementsStageExtraChrs(void);
s32 portReinforcementsStageLevelNow(void);   /* the level the stage latched */
void portReinforcementsMarkPlaced(struct ChrRecord *chr);
void portReinforcementsChrFreed(struct ChrRecord *chr);
s32 portReinforcementsCloneCheck(struct ChrRecord *self, void *ailist, s32 *slotOpen);
s32 portReinforcementsTreatAsUnseen(struct ChrRecord *self, void *ailist);
s32 portReinforcementsMayClone(struct ChrRecord *chr);
void portReinforcementsCloneBegin(struct ChrRecord *chr);
void portReinforcementsCloneEnd(struct ChrRecord *chr, void *cloneprop);
s32 portReinforcementsSpawnBesideSeen(struct ChrRecord *chr);
s32 portReinforcementsFreeChrsForSpawn(void);
struct coord3d;
s32 portReinforcementsSpawnClear(struct coord3d *pos);   /* chrSpawnAtCoord's added test */
s32 portReinforcementsDirectorSpotClear(struct coord3d *pos);   /* the same test, asked before a director spawn */
/* For the director (port_reinforcements_director.c). */
PortReinforcementRules portReinforcementsStageRules(void);
s32 portReinforcementsSlotIsSource(s32 slot);   /* a placed guard whose outfit it may copy */
void portReinforcementsMarkDirectorGuard(struct ChrRecord *chr);
void portReinforcementsSetDirectorSpawn(s32 on);
void portReinforcementsDirectorTick(void);       /* lv.c, once per frame after propsTick */
void portReinforcementsDirectorReset(void);
void portReinforcementsDirectorChrFreed(s32 slot);

#endif
