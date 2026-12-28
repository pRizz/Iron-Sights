#include <ultra64.h>
#include <memp.h>
#include "model.h"
#include "initunk_005520.h"
#include "objecthandler.h"
#include "memp.h"

#ifndef TARGET_N64
/* Reinforcements (FORK-081): room for the stage's added guards and their guns.
 * model.c's level-reset search skips the same spare slots. */
#include "port_reinforcements.h"
/* Visual Dead Bodies Kept (FORK-114): a kept body holds its animated model
 * and, for its hat, a plain one. */
#include "port_dead_bodies.h"
#define MODEL_SPARE_SLOTS          (30 + portReinforcementsExtraModels(portReinforcementsStageExtraChrs()) + portDeadBodiesStageSlots())
#define ANIM_MODEL_SPARE_SLOTS     (10 + portReinforcementsExtraAnimModels(portReinforcementsStageExtraChrs()) + portDeadBodiesStageSlots())
#else
#define MODEL_SPARE_SLOTS          30
#define ANIM_MODEL_SPARE_SLOTS     10
#endif

/* PORT: retail sized a spare slot's rwdata for the biggest model retail can
 * build - 0x8c records is Bond's body plus a head (the DEBUG builds'
 * "increase OISAVESIZE" warning fires at the same 140). A mod is not bound by
 * that: Goldfinger's gunbarrel Bond is two whole character models bolted
 * together (CsoloZ 79 nodes + CgalorepilotZ 82 as the "head") = 198 records,
 * no slot fits it, and modelmgrInstantiateModelWithAnim returns NULL into
 * callers that never check. The extra room costs ~33 KB of the stage bank on
 * a 64 MB arena, so take it.
 * rwdata is counted in words of sizeof(record), and the DLCOLLISION and
 * HEAD records hold pointers, so a model needs up to twice the words on x64
 * (Bond in the gun barrel is 99 on N64, 153 on x64): scale by pointer size. */
#define MODEL_SPARE_RWDATALEN      (0x80 * (sizeof(void *) / 4))
#define ANIM_MODEL_SPARE_RWDATALEN (0x200 * (sizeof(void *) / 4))

/* PORT: the spare (run-time) model slots this stage. Every model made after
 * the setup is placed - a gun handed to a guard, a dropped gun, a spawned
 * prop - takes one of these: setup slots carry no rwdata of their own, so
 * modelmgrInstantiateModel never reuses them outside the level reset. Rare's 30. */
#define PORT_MODEL_SPARE_SLOTS MODEL_SPARE_SLOTS


void modelmgrResetSlotCounts(void)
{
    g_MaxAnimModelSlots = 0;
    g_MaxModelSlots = 0;
}


void modelmgrSetLevelResetting(bool resetting) 
{
    g_ModelIsLvResetting = resetting;
}

//this may be a file split

/**
 * NTSC address 0x7F005540.
*/
void modelmgrAllocateModelSlots(s32 numobjs)
{
    s32 i;

    g_MaxModelSlots = numobjs + PORT_MODEL_SPARE_SLOTS;
    
    g_ModelSlots = mempAllocBytesInBank(g_MaxModelSlots * sizeof(struct ModelSlot), MEMPOOL_STAGE);

    for (i = 0; i < g_MaxModelSlots; i++)
    {
        MODEL_SLOT_OBJ(g_ModelSlots[i]) = 0;

        if (i < numobjs)
        {
            MODEL_SLOT_RWDATA(g_ModelSlots[i]) = NULL;
        }
        else
        {
            MODEL_SLOT_RWDATA(g_ModelSlots[i]) = mempAllocBytesInBank(MODEL_SPARE_RWDATALEN * sizeof(union ModelRwData *), MEMPOOL_STAGE);
            g_ModelSlots[i].unk02 = MODEL_SPARE_RWDATALEN;
        }
    }
}


/**
 * NTSC address 0x7F005540.
*/
void modelmgrAllocateAnimModelSlots(s32 numanimated)
{
    s32 temp_t6;
    s32 i;

    g_MaxAnimModelSlots = numanimated + ANIM_MODEL_SPARE_SLOTS;

    // mips2c says: g_AnimModelSlots = mempAllocBytesInBank(temp_t6 * 0xC0, 4);
    // however, the pointer is incremented by 0xbc in the loop below.
#if IS_64_BIT
    /* LP64-004: the N64's 4 spare bytes a slot leave the bank at 4 mod 8
     * after an odd count of 264-byte slots; keep them, rounded to 16 as the
     * 32-bit 0xC0 stride keeps the bank */
    g_AnimModelSlots = mempAllocBytesInBank((g_MaxAnimModelSlots * (4 + sizeof(struct AnimModelSlot)) + 0xF) & ~0xFu, MEMPOOL_STAGE);
#else
    g_AnimModelSlots = mempAllocBytesInBank(g_MaxAnimModelSlots * (4 + sizeof(struct AnimModelSlot)), MEMPOOL_STAGE);
#endif

    for (i = 0; i < g_MaxAnimModelSlots; i++)
    {
        MODEL_SLOT_OBJ(g_AnimModelSlots[i]) = 0;

        if (i < numanimated)
        {
            MODEL_SLOT_RWDATA(g_AnimModelSlots[i]) = NULL;
        }
        else
        {
            MODEL_SLOT_RWDATA(g_AnimModelSlots[i]) = mempAllocBytesInBank(ANIM_MODEL_SPARE_RWDATALEN * sizeof(union ModelRwData *), MEMPOOL_STAGE);
            g_AnimModelSlots[i].unk02 = ANIM_MODEL_SPARE_RWDATALEN;
        }
    }
}
