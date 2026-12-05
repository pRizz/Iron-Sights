/* Relentless Bosses (FORK-119): the game hooks. The rules are in
 * port_boss_toughness.h; the setting is beside Reinforcements'
 * (port_reinforcements.c).
 *
 * A side table per character slot holds the health and armour a boss was
 * given on top of its script's, for its script's health comparisons. Slots
 * are cleared when the stage loads and when a character's slot is freed.
 * GE_REINFORCEMENTS_LOG=1 prints the stage's multiple, each amount a boss is
 * given and the first health comparison each boss's script makes. */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "boss.h"
#include "game/chr.h"
#include "port_boss_toughness.h"

extern f32 get_007_health_mod(void); /* file.c */

static s32 stageMultiple = 1;
static f32 slotAddedHealth[PORT_REINFORCEMENTS_MAX_SLOTS];
static f32 slotAddedArmour[PORT_REINFORCEMENTS_MAX_SLOTS];
static u8 slotCompareLogged[PORT_REINFORCEMENTS_MAX_SLOTS];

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

static void clearSlot(s32 slot)
{
    slotAddedHealth[slot] = 0.0f;
    slotAddedArmour[slot] = 0.0f;
    slotCompareLogged[slot] = FALSE;
}

/* The slot of a boss this stage multiplies, or -1. */
static s32 bossSlot(ChrRecord *chr)
{
    s32 slot;
    if (stageMultiple <= 1 || chr == NULL || g_ChrSlots == NULL) return -1;
    if (!portBossToughnessIsBoss(bossGetStageNum(), chr->bodynum)) return -1;
    slot = (s32)(chr - g_ChrSlots);
    return (slot >= 0 && slot < g_NumChrSlots && slot < PORT_REINFORCEMENTS_MAX_SLOTS) ? slot : -1;
}

void portBossToughnessBeginStage(s32 stageLevel)
{
    s32 i;
    stageMultiple = portBossToughnessMultiple(portRelentlessBossesSetting(), stageLevel);
    for (i = 0; i < PORT_REINFORCEMENTS_MAX_SLOTS; i++) clearSlot(i);
    if (logEnabled() && stageMultiple > 1)
    {
        fprintf(stderr, "[reinforcements] bosses: %dx health and armour\n", stageMultiple);
    }
}

void portBossToughnessChrFreed(s32 slot)
{
    if (slot >= 0 && slot < PORT_REINFORCEMENTS_MAX_SLOTS) clearSlot(slot);
}

s32 portBossToughnessStageMultiple(void)
{
    return stageMultiple;
}

/* guard_set_health_total: the amount sets the boss's health, so what it adds
 * replaces what an earlier command added. chrSetMaxDamage applies 007 mode's
 * health slider after this, so the added health is kept in those units. */
f32 portBossToughnessHealth(ChrRecord *chr, f32 amount)
{
    const s32 slot = bossSlot(chr);
    if (slot < 0) return amount;
    slotAddedHealth[slot] = portBossToughnessAdded(stageMultiple, amount) * get_007_health_mod();
    if (logEnabled())
    {
        fprintf(stderr, "[reinforcements] boss chr %d body %d slot %d: health %.1f -> %.1f\n",
            chr->chrnum, chr->bodynum, slot, amount, portBossToughnessScaled(stageMultiple, amount));
    }
    return portBossToughnessScaled(stageMultiple, amount);
}

/* guard_set_armour: the amount is added to the boss's armour (chrAddHealth). */
f32 portBossToughnessArmour(ChrRecord *chr, f32 amount)
{
    const s32 slot = bossSlot(chr);
    if (slot < 0) return amount;
    slotAddedArmour[slot] += portBossToughnessAdded(stageMultiple, amount) * get_007_health_mod();
    if (logEnabled())
    {
        fprintf(stderr, "[reinforcements] boss chr %d body %d slot %d: armour %.1f -> %.1f\n",
            chr->chrnum, chr->bodynum, slot, amount, portBossToughnessScaled(stageMultiple, amount));
    }
    return portBossToughnessScaled(stageMultiple, amount);
}

/* if_chr_health_less_than and if_chr_health_greater_than: the health a
 * boss's script compares with (Trevelyan's 9 on Cradle). */
f32 portBossToughnessCompare(ChrRecord *chr, f32 scriptValue)
{
    const s32 slot = bossSlot(chr);
    f32 line;
    if (slot < 0) return scriptValue;
    line = portBossToughnessHealthLine(scriptValue, slotAddedHealth[slot], slotAddedArmour[slot]);
    if (logEnabled() && !slotCompareLogged[slot])
    {
        slotCompareLogged[slot] = TRUE;
        fprintf(stderr, "[reinforcements] boss chr %d body %d slot %d: health compared with %.1f, not %.1f (has %.1f)\n",
            chr->chrnum, chr->bodynum, slot, line, scriptValue, chr->maxdamage - chr->damage);
    }
    return line;
}
