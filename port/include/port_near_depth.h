#ifndef PORT_NEAR_DEPTH_H
#define PORT_NEAR_DEPTH_H
#include <ultra64.h>

/* Near Depth (FORK-101): bg.c's bgLevelRender, at the start of each world
 * view. Emits G_NOOP tag 0x69 with bit 0 set while Dam's under-the-truck
 * intro camera is on screen, and clear otherwise. While it is set the
 * renderer (gfx_pc.cpp) compresses depth so that surfaces closer than the
 * near plane keep their order instead of all clamping to the same depth.
 * GE_NEAR_DEPTH sets the compression (0.2 by default; 1 turns it off). */
Gfx *portNearDepthTag(Gfx *gdl);

#endif
