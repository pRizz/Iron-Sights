/* Relentless Bosses (FORK-119): at Reinforcements' Relentless 2x, 5x and 10x
 * the four bosses a mission ends on get that many times the health and armour
 * their scripts give them.
 *
 * Rare gives a boss its health and armour with two script commands
 * (guard_set_health_total, guard_set_armour), and 007 mode's enemy health
 * slider already multiplies both. This multiplies the same two amounts, for
 * these characters only:
 *
 *   Aztec     Jaws           50 health, 50 armour
 *   Jungle    Xenia          10 health, 40 armour
 *   Egyptian  Baron Samedi   20 and 20, then 50 and 100, then 50 and 300
 *   Cradle    Trevelyan      17 health, 2 armour
 *
 * (an ordinary guard has 4 health). A boss is a body in its own mission, so
 * Xenia on the Train, where she only flees, is left alone, as is every named
 * character whose mission is a hostage scene or a chase (Train, Caverns,
 * Control) and Silo's Ourumov, whom the player cannot kill: he leaves after
 * 30 seconds or when his armour is gone.
 *
 * Trevelyan's script also compares his health with a fixed 9: above it he
 * keeps running from stop to stop, taking about one hit a stop, and at 9 or
 * less he goes down to the platform for the last fight. Left alone, that line
 * would put all the added health into the chase and none into the fight. A
 * boss's health comparisons are therefore raised by the health and armour it
 * was given on top of its script's, so the chase still takes the 10 damage it
 * always did and the fight has the rest: 28 at 2x, 85 at 5x, 180 at 10x.
 * None of the other three bosses' scripts compare their health.
 *
 * Relentless itself (the 1x level) and Original leave bosses as they are.
 * The level and the setting are read when a stage loads. */
#ifndef PORT_BOSS_TOUGHNESS_H
#define PORT_BOSS_TOUGHNESS_H

#include <ultra64.h>
#include <bondconstants.h>
#include "port_reinforcements.h"

#define PORT_RELENTLESS_BOSSES_DEFAULT 1

/* Is this body, in this stage, a boss the setting covers? */
static inline s32 portBossToughnessIsBoss(s32 stage, s32 body)
{
    switch (stage)
    {
        case LEVELID_AZTEC: return body == BODY_Jaws;
        case LEVELID_JUNGLE: return body == BODY_Xenia;
        case LEVELID_EGYPT: return body == BODY_Baron_Samedi;
        case LEVELID_CRADLE: return body == BODY_Trevelyan_Janus;
        default: return FALSE;
    }
}

/* How many times its script's health and armour a boss gets: the stage's
 * Reinforcements multiple while the setting is on, never less than 1. */
static inline s32 portBossToughnessMultiple(s32 settingOn, s32 stageLevel)
{
    const s32 multiple = settingOn ? portReinforcementsMultiple(stageLevel) : 0;
    return multiple > 1 ? multiple : 1;
}

/* A script's health or armour amount as the boss gets it. */
static inline f32 portBossToughnessScaled(s32 multiple, f32 amount)
{
    return amount * (f32)multiple;
}

/* What that adds to the script's own amount. */
static inline f32 portBossToughnessAdded(s32 multiple, f32 amount)
{
    return amount * (f32)(multiple - 1);
}

/* The health a script's comparison is made against: its own figure and all
 * the boss was given on top, so the damage it takes to cross the line is the
 * script's. */
static inline f32 portBossToughnessHealthLine(f32 scriptValue, f32 addedHealth, f32 addedArmour)
{
    return scriptValue + addedHealth + addedArmour;
}

/* Setting (port_reinforcements.c, beside Reinforcements'). */
s32 portRelentlessBossesSetting(void);

/* Game hooks (port_boss_toughness.c). */
struct ChrRecord;
void portBossToughnessBeginStage(s32 stageLevel);   /* portReinforcementsBeginStage */
void portBossToughnessChrFreed(s32 slot);           /* portReinforcementsChrFreed */
s32 portBossToughnessStageMultiple(void);
f32 portBossToughnessHealth(struct ChrRecord *chr, f32 amount);       /* guard_set_health_total */
f32 portBossToughnessArmour(struct ChrRecord *chr, f32 amount);       /* guard_set_armour */
f32 portBossToughnessCompare(struct ChrRecord *chr, f32 scriptValue); /* if_chr_health_less/greater_than */

#endif
