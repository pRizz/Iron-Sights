/* Room Seams (FORK-086): bg.c brackets each room's opaque display list with
 * this tag so the renderer (gfx_pc.cpp, gfx_seam_grow.h) can cover the
 * level's seams. The tag names the room and the stage: the renderer learns
 * which of the room's edges no other triangle shares on its first draw, and
 * forgets every room when the stage changes. Translucent room lists, props,
 * characters, guns and hands are outside the span and render unchanged.
 *
 * Off by default since 2026-11-28: the grown backing copies stuck out past
 * door jambs and silhouettes wherever the background was more than 16 units
 * behind them (walls by doors, Dam's intro under the truck). Dam's cracks are
 * now hidden by a dark ground instead (port_sky_ground.c). GE_SEAM_GROW set
 * above 0 emits the tag again, and the renderer then grows by that amount. */
#include <stdlib.h>
#include <ultra64.h>
#include "port_room_seams.h"

extern s32 bossGetStageNum(void); /* boss.c */

static s32 portRoomSeamsEnabled(void)
{
    static s32 enabled = -1;
    if (enabled < 0)
    {
        const char *e = getenv("GE_SEAM_GROW");
        enabled = e != NULL && atof(e) > 0.0;
    }
    return enabled;
}

Gfx *portRoomSeamsTag(Gfx *gdl, s32 on, s32 room)
{
    /* w1: 0x68 | stage (bits 11-18) | room (bits 1-10) | on (bit 0) */
    const u32 stage = (u32) bossGetStageNum() & 0xFFu;
    const u32 index = (u32) room & 0x3FFu;
    if (!portRoomSeamsEnabled())
    {
        return gdl;
    }
    gDPNoOpTag(gdl++, 0x68000000u | (stage << 11) | (index << 1) | (on ? 1u : 0u));
    return gdl;
}
