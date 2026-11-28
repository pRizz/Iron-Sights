/* Dark Ground (FORK-086): Dam's room meshes have T-junctions whose middle
 * vertex sits off the edge it should meet, so thin strips of floor at wall
 * feet and along the road belong to no triangle. Through them the player sees
 * what sky.c drew below the horizon: on a stage without a water plane, one
 * fill rectangle in the sky colour (Dam's is navy, which Tone Mapping turns
 * vivid cyan). Nothing on Dam is meant to show below the horizon - its water
 * and valley floor are room geometry - so the fill there is near-black, and
 * the cracks read as shadow. The clouds above the horizon are drawn after the
 * fill and cover its upper part as before. */
#include <stdlib.h>
#include <ultra64.h>
#include "bondconstants.h"
#include "fr.h"
#include "port_sky_ground.h"

/* the 8-bit colour of Dam's ground: dark enough to hide a crack, a touch
 * above black so it does not read as a hole in the picture */
enum { PORT_SKY_GROUND_GREY = 8 };

static s32 portSkyGroundEnabled(void)
{
    static s32 enabled = -1; /* GE_DARK_GROUND=0 turns it off */
    if (enabled < 0)
    {
        const char *e = getenv("GE_DARK_GROUND");
        enabled = e == NULL || e[0] != '0';
    }
    return enabled;
}

Gfx *portSkyGroundFill(Gfx *gdl, s32 stagenum)
{
    if (stagenum != LEVELID_DAM || !portSkyGroundEnabled())
    {
        return gdl;
    }
    return viSetFillColor(gdl, PORT_SKY_GROUND_GREY, PORT_SKY_GROUND_GREY, PORT_SKY_GROUND_GREY);
}
