/* Visual Dead Bodies Kept (FORK-114): the game hooks. The settings are in
 * port_dead_bodies.c, the rules in port_dead_bodies.h, the pool sizes in
 * port_dead_bodies_pools.h.
 *
 * A side table per character slot says what a body is: died (its death
 * animation ended, and Rare's 1.5 seconds before the free are running), kept,
 * or fading (released, on its way out). Kept bodies wait oldest first in a
 * ring. The audits (GE_DEAD_BODIES_LOG, GE_DEAD_BODIES_KILL) are in
 * port_dead_bodies_audit.c. */
#include <string.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include <snd.h>
#include "game/chr.h"
#include "game/chraction.h"
#include "game/chrai.h"
#include "game/frametiming.h"
#include "game/lv.h"
#include "game/model.h"
#include "game/propobj.h"
#include "game/vtxstore.h"
#include "port_dead_bodies.h"
#include "port_dead_bodies_audit.h"
#include "port_reinforcements.h"

extern s32 g_StageNum;
extern s32 getPlayerCount(void);
extern s32 get_is_ramrom_flag(void);
extern PropRecord *getCurrentPlayerProp(void);
extern u32 g_PortHwChrsTicked;                                      /* chr.c */
extern void sub_GAME_7F050DE8(Model *model);                       /* propobj.c: frees a model's stains */
extern s16 word_CODE_bss_8007A0F0;                                 /* vtxstore.c: the stain store's free vertices */

/* Slots the tables cover: Reinforcements' own bound, which already allows for
 * every body slot. A character past it is never kept. */
#define TABLE_SLOTS PORT_REINFORCEMENTS_MAX_SLOTS

#define HEAD_SLOT 4 /* the head's place among a guard body's Switches, as chr.c reads it */

/* BODY_LEAVING is the one tick between the two halves of keeping a body: what
 * scripts can see is done in the action tick that would have freed it, and
 * the rest at its next chrTick, since the rest of the first tick still
 * updates its animation, which puts it back in its rooms' prop lists. */
enum { BODY_NONE, BODY_DIED, BODY_LEAVING, BODY_KEPT, BODY_FADING };

static s32 stageCount;    /* bodies this stage keeps; 0 at Original */
static u8 slotState[TABLE_SLOTS];
static u8 slotDraw[TABLE_SLOTS];                 /* chosen for this frame while over the drawn limit */
static u32 keptBits[(TABLE_SLOTS + 31) / 32];    /* kept or fading: no longer a character to the game */
static PortDeadBodiesQueue kept;
static s32 fadingCount;
static s32 drawnThisFrame, drawnLastFrame, overDrawn;
static s32 bloodCursor;
static s32 shotsMarked;   /* hits recorded on kept bodies this stage (GE_DEAD_BODIES_LOG) */
static f32 nearest[PORT_DEAD_BODIES_MOST];       /* reordered by the selection */
static f32 nearestDist[PORT_DEAD_BODIES_MOST];
static s16 nearestSlot[PORT_DEAD_BODIES_MOST];

/* Reinforcements (FORK-081) add their own share after this feature's. */
_Static_assert(MAX_PROPS == PORT_PROPS_STOCK + PORT_DEAD_BODIES_MOST_PROPS + PORT_REINFORCEMENTS_MOST_PROPS, "chrai.h's prop pool holds the largest level");
_Static_assert(HAT_SLOTS_LEN == PORT_HAT_SLOTS_STOCK + PORT_DEAD_BODIES_MOST_SLOTS + PORT_REINFORCEMENTS_MOST_HATS, "chrai.h's hat slots hold the largest level");
_Static_assert(MAX_PROPS < 32767, "prop numbers are stored in 16 bits");
_Static_assert(TABLE_SLOTS < 32767, "the ring stores slot numbers in 16 bits");

static s32 slotOf(ChrRecord *chr)
{
    s32 i;
    if (chr == NULL || g_ChrSlots == NULL) return -1;
    i = (s32)(chr - g_ChrSlots);
    return (i >= 0 && i < g_NumChrSlots && i < TABLE_SLOTS) ? i : -1;
}

static void setKeptBit(s32 slot, s32 on)
{
    if (on) keptBits[slot >> 5] |= 1u << (slot & 31);
    else keptBits[slot >> 5] &= ~(1u << (slot & 31));
}

void portDeadBodiesStageBegin(void)
{
    const s32 level = portDeadBodiesStageLevel(portDeadBodiesAuditLevel(portDeadBodiesSetting()), getPlayerCount(),
        get_is_ramrom_flag() != 0, g_StageNum == LEVELID_TITLE);
    stageCount = portDeadBodiesCount(level);
    memset(slotState, 0, sizeof(slotState));
    memset(slotDraw, 0, sizeof(slotDraw));
    memset(keptBits, 0, sizeof(keptBits));
    kept.head = 0;
    kept.count = 0;
    fadingCount = 0;
    drawnThisFrame = 0;
    drawnLastFrame = 0;
    overDrawn = FALSE;
    bloodCursor = 0;
    shotsMarked = 0;
    portDeadBodiesAuditStage(stageCount);
}

s32 portDeadBodiesStageCount(void) { return stageCount; }
int portDeadBodiesStageSlots(void) { return portDeadBodiesSlotsFor(stageCount); }
int portDeadBodiesStageProps(void) { return PORT_PROPS_STOCK + PORT_DEAD_BODIES_PROPS_PER_BODY * portDeadBodiesStageSlots(); }
int portDeadBodiesHatSlots(void) { return PORT_HAT_SLOTS_STOCK + portDeadBodiesStageSlots(); }
s32 portDeadBodiesVtxBytes(void) { return PORT_DEAD_BODIES_VTX_BYTES * portDeadBodiesDrawnFor(stageCount); }
s32 portDeadBodiesGfxBytes(void) { return PORT_DEAD_BODIES_GFX_BYTES * portDeadBodiesDrawnFor(stageCount); }
s32 portDeadBodiesBloodVertices(void) { return portDeadBodiesBloodVerticesFor(stageCount); }
s32 portDeadBodiesBloodBatches(void) { return portDeadBodiesBloodBatchesFor(stageCount); }

s32 portDeadBodiesSlotKept(s32 slot)
{
    return slot >= 0 && slot < TABLE_SLOTS && slotState[slot] >= BODY_LEAVING;
}

s32 portDeadBodiesChrKept(ChrRecord *chr)
{
    return portDeadBodiesSlotKept(slotOf(chr));
}

s32 portDeadBodiesAuditCounts(s32 *fading, s32 *drawn, s32 *shots)
{
    *fading = fadingCount;
    *drawn = drawnLastFrame;
    *shots = shotsMarked;
    return kept.count;
}

void portDeadBodiesDied(ChrRecord *chr)
{
    const s32 slot = slotOf(chr);
    if (stageCount <= 0 || slot < 0 || chr->prop == NULL || chr->prop->type != PROP_TYPE_CHR) return;
    slotState[slot] = BODY_DIED;
}

/* What Rare's free silences: the character's four sound handles. */
static void stopSounds(ChrRecord *chr)
{
    s32 hand;
    for (hand = 0; hand < 2; hand++)
    {
        ALSoundState *first = chr->field_160[hand].ptr_SEbuffer1;
        ALSoundState *second = chr->field_160[hand].ptr_SEbuffer2;
        if (first != NULL && sndGetPlayingState(first) != 0) sndDeactivate(first);
        if (second != NULL && sndGetPlayingState(second) != 0) sndDeactivate(second);
    }
}

/* Rare's free takes every attached item with the character. A body keeps
 * its hat; a gun it could not drop would hold one of the 30 run-time gun
 * slots for as long as the body lies there. */
static void freeItemsButHat(ChrRecord *chr)
{
    PropRecord *child = chr->prop->child;
    while (child != NULL)
    {
        PropRecord *next = child->prev;
        if (child != chr->handle_positiondata_hat)
        {
            ObjectRecord *obj = child->obj;
            objDetach(child);
            objFreePermanently(obj, TRUE);
        }
        child = next;
    }
    chr->weapons_held[GUNRIGHT] = NULL;
    chr->weapons_held[GUNLEFT] = NULL;
}

/* Out of the rooms' prop lists (collision, explosions, doors and the tank
 * read those), keeping prop->rooms, which is what says where it is drawn.
 * chrpropDeregisterRooms would clear that too. */
static void leaveRoomLists(PropRecord *prop)
{
    s32 i;
    for (i = 0; i < PROPRECORD_STAN_ROOM_LEN && prop->rooms[i] != 0xff; i++)
    {
        chrpropDeregisterRoom(prop, prop->rooms[i]);
    }
}

/* The oldest kept body goes: with Rare's fade while it is in view, at once
 * otherwise or when too many are already fading. */
static void releaseOldest(void)
{
    const s32 slot = portDeadBodiesQueuePop(&kept);
    ChrRecord *chr;
    if (slot < 0) return;
    chr = &g_ChrSlots[slot];
    slotState[slot] = BODY_FADING;
    fadingCount++;
    chr->act_dead.allowfade = 0;
    if (fadingCount > PORT_DEAD_BODIES_FADING || chr->prop == NULL || !(chr->prop->flags & PROPFLAG_ONSCREEN))
    {
        chr->act_dead.allowfade = CHRLV_TICK_DEAD_CHECK;
    }
    if (bloodCursor > 0) bloodCursor--;
}

/* The tick Rare would have freed it: to the game it stops existing. */
static void leave(ChrRecord *chr, s32 slot)
{
    stopSounds(chr);
    portReinforcementsChrFreed(chr);
    chr->chrnum = -1;
    chr->fadealpha = 0xFF;
    slotState[slot] = BODY_LEAVING;
    setKeptBit(slot, TRUE);
}

/* Its next tick: it joins the kept bodies, and the oldest makes room. */
static void keep(ChrRecord *chr, s32 slot)
{
    freeItemsButHat(chr);
    leaveRoomLists(chr->prop);
    while (kept.count >= stageCount) releaseOldest();
    portDeadBodiesQueuePush(&kept, slot);
    slotState[slot] = BODY_KEPT;
}

s32 portDeadBodiesTickDead(ChrRecord *chr)
{
    const s32 slot = slotOf(chr);
    if (slot < 0 || slotState[slot] != BODY_DIED) return FALSE;
    if (chr->act_dead.allowfade < 0)
    {
        chr->act_dead.allowfade = 0;
        return TRUE;
    }
    chr->act_dead.allowfade += g_ClockTimer;
    if (chr->act_dead.allowfade >= CHRLV_TICK_DEAD_CHECK) leave(chr, slot);
    return TRUE;
}

static s32 inView(PropRecord *prop, ChrRecord *chr)
{
    if (chr->chrflags & CHRFLAG_HIDDEN) return FALSE;
    return posIsOnScreen(prop, &prop->pos, getinstsize(chr->model), 1) != 0;
}

s32 portDeadBodiesTick(PropRecord *prop, s32 *visible)
{
    ChrRecord *chr = prop->chr;
    const s32 slot = slotOf(chr);
    if (slot < 0 || slotState[slot] < BODY_LEAVING) return 0;
    g_PortHwChrsTicked--; /* not a character the console's pace has to carry */
    if (slotState[slot] == BODY_LEAVING) keep(chr, slot);
    if (slotState[slot] == BODY_FADING)
    {
        chr->act_dead.allowfade += g_ClockTimer;
        if (chr->act_dead.allowfade >= CHRLV_TICK_DEAD_CHECK) return 2;
        chr->fadealpha = (u8)((CHRLV_TICK_DEAD_CHECK - chr->act_dead.allowfade) * 0xFF / CHRLV_TICK_DEAD_CHECK);
    }
    *visible = (!overDrawn || slotDraw[slot]) && drawnThisFrame < portDeadBodiesDrawnFor(stageCount)
        && inView(prop, chr) && !portDeadBodiesAuditHidden();
    if (*visible) drawnThisFrame++;
    return 1;
}

void portDeadBodiesChrFreed(ChrRecord *chr)
{
    const s32 slot = slotOf(chr);
    if (slot < 0 || slotState[slot] == BODY_NONE) return;
    if (slotState[slot] == BODY_FADING) fadingCount--;
    if (slotState[slot] == BODY_KEPT) portDeadBodiesQueueRemove(&kept, slot);
    slotState[slot] = BODY_NONE;
    slotDraw[slot] = FALSE;
    setKeptBit(slot, FALSE);
}

/* More bodies are kept than may be drawn: choose the nearest of those in
 * view for the next frame's ticks. */
static void chooseNearest(s32 limit)
{
    PropRecord *bond = getCurrentPlayerProp();
    s32 i, count = 0;
    f32 cutoff;
    for (i = 0; i < kept.count; i++)
    {
        const s32 slot = portDeadBodiesQueueAt(&kept, i);
        ChrRecord *chr = &g_ChrSlots[slot];
        f32 dx, dy, dz;
        slotDraw[slot] = FALSE;
        if (bond == NULL || chr->prop == NULL || !inView(chr->prop, chr)) continue;
        dx = chr->prop->pos.f[0] - bond->pos.f[0];
        dy = chr->prop->pos.f[1] - bond->pos.f[1];
        dz = chr->prop->pos.f[2] - bond->pos.f[2];
        nearestDist[count] = dx * dx + dy * dy + dz * dz;
        nearest[count] = nearestDist[count];
        nearestSlot[count] = (s16)slot;
        count++;
    }
    cutoff = count > limit ? portDeadBodiesNearestCutoff(nearest, count, limit) : 3.0e38f;
    for (i = 0; i < count; i++) slotDraw[nearestSlot[i]] = nearestDist[i] <= cutoff;
}

void portDeadBodiesFrame(void)
{
    const s32 limit = portDeadBodiesDrawnFor(stageCount);
    drawnLastFrame = drawnThisFrame;
    drawnThisFrame = 0;
    portDeadBodiesAuditFrame();
    if (stageCount <= 0) return;
    overDrawn = kept.count > limit;
    if (overDrawn) chooseNearest(limit);
}

/* chrFindByLiteralId's search without the kept bodies. Spawns take the lowest
 * free slot and bodies stay in theirs, so the living end up past thousands of
 * bodies; a word of 32 kept slots is passed in one test. */
ChrRecord *portDeadBodiesFindLiteral(s32 chrnum)
{
    s32 i;
    for (i = 0; i < g_NumChrSlots; i++)
    {
        if (i < TABLE_SLOTS && (i & 31) == 0 && keptBits[i >> 5] == 0xffffffffu)
        {
            i += 31;
            continue;
        }
        if (portDeadBodiesSlotKept(i)) continue;
        g_PortHwWork[PORTHW_CHRFIND_STEPS]++;
        if (g_ChrSlots[i].model != NULL && g_ChrSlots[i].chrnum == chrnum) return &g_ChrSlots[i];
    }
    return NULL;
}

s32 portDeadBodiesTakesShot(ChrRecord *chr, struct ShotData *shot)
{
    const s32 slot = slotOf(chr);
    s32 i, marked = 0;
    if (!portDeadBodiesShootableSetting() || slot < 0 || slotState[slot] != BODY_KEPT) return FALSE;
    for (i = 0; i < (s32)(sizeof(shot->hits) / sizeof(shot->hits[0])); i++)
    {
        PropRecord *prop = shot->hits[i].prop;
        if (prop != NULL && prop->type == PROP_TYPE_CHR && portDeadBodiesChrKept(prop->chr)) marked++;
    }
    return marked < PORT_DEAD_BODIES_SHOT_HITS;
}

/* A hit is being recorded: a living or falling character stops the bullet as
 * always; a kept body (the only dead one tested) is marked and lets it by. */
s32 portDeadBodiesShotStops(ChrRecord *chr)
{
    if (chr->actiontype != ACT_DEAD) return TRUE;
    shotsMarked++;
    return FALSE;
}

/* Give a body's stained vertex copies back to the store, with the walk Rare
 * frees a character's stains with. Guards share their body's file, and a walk
 * puts the model's own head into the file's head slot as it goes: without
 * that it meets the head of whichever guard was walked last, and writes that
 * head's vertices over this one's records, its display list pointer among
 * them (FORK-114). This runs while a shot is being dealt out, and the shot's
 * other hits find their records through the heads' parents, so those go back
 * as they were. */
static s32 freeBlood(Model *model)
{
    ModelNode *slot = model->obj->Switches[HEAD_SLOT];
    ModelFileHeader *head = slot != NULL ? modelGetNodeRwData(model, slot)->HeadPlaceholder.ModelFileHeader : NULL;
    ModelNode *first = head != NULL ? head->RootNode : NULL;
    ModelNode *parent = first != NULL ? first->Parent : NULL;
    ModelNode *node;
    const s32 before = word_CODE_bss_8007A0F0;

    sub_GAME_7F050DE8(model);
    for (node = first; node != NULL; node = node->Next) node->Parent = parent;
    return word_CODE_bss_8007A0F0 > before;
}

/* The stain store is full: the oldest kept body that still has a stain gives
 * it up. FALSE when no kept body has one. */
static s32 freeOldestBlood(void)
{
    s32 n;
    for (n = 0; n < kept.count; n++)
    {
        const s32 at = (bloodCursor + n) % kept.count;
        Model *model = g_ChrSlots[portDeadBodiesQueueAt(&kept, at)].model;
        if (model != NULL && freeBlood(model) > 0)
        {
            bloodCursor = at + 1;
            return TRUE;
        }
    }
    return FALSE;
}

s32 portDeadBodiesBloodMakeRoom(void)
{
    return stageCount > 0 && freeOldestBlood();
}
