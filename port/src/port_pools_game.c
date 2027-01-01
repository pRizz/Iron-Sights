/* The game's own tables in the pool report (port_pools.h, FORK-146): props,
 * characters, visible rooms and the blocks that list each room's props. Told
 * a few times a second, which is enough for a peak; a table that runs out says
 * so where it does. */
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include "game/bg.h"
#include "game/chr.h"
#include "game/chrai.h"
#include "port_dead_bodies.h"
#include "port_pools.h"
#include "port_reinforcements.h"

#define FRAMES_BETWEEN 15
#ifdef VERSION_EU
#define VISIBLE_ROOMS 124 /* bg.c: dword_CODE_bss_8007FFA0's length */
#else
#define VISIBLE_ROOMS 204
#endif

extern s32 g_PortPropsInUse;       /* chrprop.c */
extern s32 g_BgNumberOfRoomsDrawn; /* bg.c: for the last player drawn */

static u32 charactersInUse(void)
{
    u32 used = 0;
    s32 i;

    for (i = 0; i < g_NumChrSlots; i++)
    {
        used += g_ChrSlots[i].model != NULL;
    }
    return used;
}

static u32 blocksInUse(void)
{
    const s32 blocks = BSS_8007161C_LEN;
    u32 used = 0;
    s32 i;

    for (i = 0; i < blocks; i++)
    {
        used += RoomPropListBlocks[i].propnums[0] != -2; /* initobjects.c: free */
    }
    return used;
}

void portPoolsGameFrame(void)
{
    const u32 prop = (u32) sizeof(PropRecord), character = (u32) sizeof(ChrRecord), room = (u32) sizeof(s_bound_info);
    const u32 block = (u32) sizeof(struct roomproplistblock);
    static u32 frames;

    if (frames++ % FRAMES_BETWEEN != 0 || g_ChrSlots == NULL || g_NumChrSlots <= 0)
    {
        return;
    }
    portPoolUse("props", (u32) g_PortPropsInUse * prop, (u32) (portDeadBodiesStageProps() + portReinforcementsStageProps()) * prop);
    portPoolUse("characters", charactersInUse() * character, (u32) g_NumChrSlots * character);
    portPoolUse("visible rooms", (u32) g_BgNumberOfRoomsDrawn * room, VISIBLE_ROOMS * room);
    if (RoomPropListBlocks != NULL) portPoolUse("room prop blocks", blocksInUse() * block, (u32) BSS_8007161C_LEN * block);
}
