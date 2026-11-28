#ifndef PORT_SKY_GROUND_H
#define PORT_SKY_GROUND_H
#include <ultra64.h>

/* Dark Ground (FORK-086): sky.c, just before the fill rectangle that paints
 * the view below the horizon on a stage without a water plane. On Dam it sets
 * the fill colour to near-black, so the T-junction cracks in Rare's room
 * meshes show dark instead of the sky's navy (which Tone Mapping turns cyan).
 * Elsewhere it leaves the sky colour sky.c set. GE_DARK_GROUND=0 turns it off
 * for comparison captures. */
Gfx *portSkyGroundFill(Gfx *gdl, s32 stagenum);

#endif
