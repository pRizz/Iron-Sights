/* Enemy X-Ray (FORK-110): the game side. The game draws a room's characters
 * before that room's walls, and the rooms one after another, so a character
 * cannot be shown "where something covers them" at the time they are drawn:
 * what covers them may not be drawn yet. Instead each marked character's
 * opaque drawing is remembered (chr.c), and once every room's opaque geometry
 * and props are down (bg.c) the remembered figures are drawn twice more inside
 * the renderer's X-ray span (gfx_xray.inl):
 *
 * 1. mark: every figure, writing nothing but a stencil mark where the figure
 *    is the surface that shows;
 * 2. ghost: every figure again, tinted, only where something nearer is in
 *    the depth buffer and no figure has marked the pixel.
 *
 * The mark pass is what keeps a far arm from ghosting over the same guard's
 * visible chest. Neither pass writes depth. A figure is the model list the
 * character's tick built (body, held weapons, hat), which stays valid until
 * the character's own translucent pass later in the frame frees it. */
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "game/bg.h"
#include "game/bgfog.h"
#include "game/bondview.h"
#include "game/dyn.h"
#include "game/model.h"
#include "game/objecthandler.h"
#include "port_wallhack.h"

#define XRAY_MAX_FIGURES 32
#define XRAY_GFX_ROOM 1024 /* display list commands a figure must have room for, or it is left out */

struct XrayFigure
{
    PropRecord *prop;
    ModelHitEntry *list;
    ModelRenderData data;
};

static struct XrayFigure xrayFigures[XRAY_MAX_FIGURES];
static s32 xrayCount;

void portWallhackXrayReset(void)
{
    xrayCount = 0;
}

void portWallhackXrayNote(PropRecord *prop, const ModelRenderData *data, ModelHitEntry *list)
{
    s32 i;

    if (!portWallhackXrayOn() || data->flags != 1 || list == NULL || xrayCount >= XRAY_MAX_FIGURES) return;
    if (!portWallhackMarks(prop)) return;
    for (i = 0; i < xrayCount; i++)
    {
        if (xrayFigures[i].prop == prop) return; /* in two drawn rooms: once is enough */
    }
    xrayFigures[xrayCount].prop = prop;
    xrayFigures[xrayCount].list = list;
    xrayFigures[xrayCount].data = *data;
    xrayCount++;
}

static Gfx *xrayDrawFigures(Gfx *gdl, u32 pass)
{
    s32 i;

    gDPNoOpTag(gdl++, PORT_WALLHACK_XRAY_TAG | pass);
    for (i = 0; i < xrayCount; i++)
    {
        ModelRenderData data = xrayFigures[i].data;

        if (dynGetFreeGfx2(gdl) < XRAY_GFX_ROOM) break;
        data.gdl = gdl;
        drawjointlist(&data, xrayFigures[i].list);
        gdl = data.gdl;
    }
    return gdl;
}

Gfx *portWallhackXrayPass(Gfx *gdl)
{
    if (xrayCount == 0) return gdl;
    /* As bg.c sets up before a room's characters; it restores its own state
     * right after this call. */
    gSPMatrix(gdl++, osVirtualToPhysical((void *) currentPlayerGetProjectionMatrix()),
              (G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION));
    gdl = bgScissorCurrentPlayerViewDefault(fogRenderClearFogMode(gdl));
    sub_GAME_7F073FC8(0); /* no drop shadows: each character's next drawing sets its own again */
    gdl = xrayDrawFigures(gdl, PORT_WALLHACK_XRAY_MARK);
    gdl = xrayDrawFigures(gdl, PORT_WALLHACK_XRAY_GHOST);
    gDPNoOpTag(gdl++, PORT_WALLHACK_XRAY_TAG | PORT_WALLHACK_XRAY_END);
    xrayCount = 0;
    return gdl;
}
