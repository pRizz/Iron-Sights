/* Near Depth (FORK-101): one of Dam's six intro cameras sits on the ground
 * under the truck as it drives over. The world's projection has its near
 * plane at 10, and the renderer draws with GL depth clamping, so every
 * surface closer than that gets the same depth: the rear wheel and the
 * chassis lose to whatever draws after them, along a line that sweeps across
 * the truck (stock 1.0.2b does the same). For that shot only, this tells the
 * renderer to compress depth (gfx_pc.cpp, tag 0x69), which keeps those
 * surfaces in order. Every other camera, stage and frame is unchanged. */
#include <stdio.h>
#include <stdlib.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "port_near_depth.h"

extern s32 bossGetStageNum(void);                        /* boss.c */
extern enum CAMERAMODE g_CameraMode;                     /* bondview.c */
extern struct SetupIntroCamera *ptr_random06cam_entry;   /* bondview.c: the intro camera chosen */
extern s32 g_SetupIntroCameraCount;                      /* bondview.c */

/* Dam's intro cameras in setup order (UsetupdamZ.c `intro`): the first sits
 * on the ground under the truck (y -59.89, pitched about 26 degrees up); the
 * log line below names the one each run chose */
enum { PORT_NEAR_DEPTH_DAM_TRUCK_CAMERA = 0 };

static s32 portNearDepthEnabled(void)
{
    static s32 enabled = -1; /* GE_NEAR_DEPTH=1 turns it off; the renderer reads the amount */
    if (enabled < 0)
    {
        const char *e = getenv("GE_NEAR_DEPTH");
        enabled = e == NULL || atof(e) < 1.0;
    }
    return enabled;
}

/* the setup-order index of the chosen intro camera: records link back to
 * the one before them, the first to none */
static s32 portIntroCameraIndex(const struct SetupIntroCamera *camera)
{
    s32 index = -1;
    while (camera != NULL && index < 64)
    {
        camera = camera->prev;
        index++;
    }
    return index;
}

Gfx *portNearDepthTag(Gfx *gdl)
{
    static const struct SetupIntroCamera *logged = NULL;
    const s32 index = portIntroCameraIndex(ptr_random06cam_entry);
    s32 on;

    if (ptr_random06cam_entry != NULL && ptr_random06cam_entry != logged)
    {
        logged = ptr_random06cam_entry;
        printf("ge: intro camera %d of %d (stage %d)\n", (int) index, (int) g_SetupIntroCameraCount,
               (int) bossGetStageNum());
    }
    on = portNearDepthEnabled() && g_CameraMode == CAMERAMODE_INTRO && bossGetStageNum() == LEVELID_DAM
         && index == PORT_NEAR_DEPTH_DAM_TRUCK_CAMERA;
    gDPNoOpTag(gdl++, 0x69000000u | (on ? 1u : 0u));
    return gdl;
}
