/* Pose Lab (FORK-113): the lab's side of port/src/ads_hands.c, which includes
 * this only in a lab build, just before adsHipGrip. It uses that file's
 * private record and functions, so it is not a header for anything else. */
#ifndef ADS_HANDS_LAB_H
#define ADS_HANDS_LAB_H

static AdsHipGrip adsHipGrip(s32 item);
static Gfx *adsDrawHands(Gfx *gdl, s32 item, const Mtxf *gun, s32 beforeGun);

/* The lab's figures for a hip fit, where it has changed them. */
static void adsPoseLabHip(AdsHipGrip *hip)
{
    f32 behind = (f32)hip->behind;
    PORT_POSE_LAB_V(hip->item, POSE_LAB_HIP_SUPPORT, &hip->support);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_CANT, &hip->cant);
    PORT_POSE_LAB_V(hip->item, POSE_LAB_HIP_ELBOW, &hip->elbow);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_BEHIND, &behind);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_TILT, &hip->tilt);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_GIRTH, &hip->girth);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_WRIST_DEPTH, &hip->wristDepth);
    PORT_POSE_LAB_F(hip->item, POSE_LAB_HIP_WRIST_WIDTH, &hip->wristWidth);
    hip->behind = behind != 0.0f;
}

/* Run a gun's lookups once, so the lab knows the game's own figures for it
 * before the gun is drawn. A gun without generated arms has none here. */
void portAdsPoseLabPrime(s32 item)
{
    coord3d trigger, support;
    if (!portAdsHandGrips(item, &trigger, &support)) return;
    (void)adsHipGrip(item);
    (void)adsArmScale(item);
    (void)adsElbow(TRUE, 1.0f, adsShoulderedGrip(item));
    (void)adsElbow(FALSE, 1.0f, adsShoulderedGrip(item));
}

/* The lab's drag handles, once a frame from the gun pass, after the hand
 * layer's projection is loaded: a mark at which the renderer notes where the
 * pass lands in the window (G_NOOP 0x6B, gfx_pc.cpp), then the probes. A
 * probe is both of adsDrawHands's passes with the lab's figure as it is, or
 * one unit along x, y or z; PORT_POSE_LAB_PROBE takes each hand's pose and
 * skips its mesh, so a probe draws nothing and writes no display list. */
void *portAdsPoseLabHandles(void *list, int item, int hand, const float *gun)
{
    Gfx *gdl = list;
    Gfx unused[2];
    s32 step;
    if (!portPoseLabActive() || hand != GUNRIGHT) return gdl;
    gDPNoOpTag(gdl++, 0x6B000000u);
    for (step = 0; portPoseLabProbeBegin(item, step); step++) {
        (void)adsDrawHands(unused, item, (const Mtxf *)gun, TRUE);
        (void)adsDrawHands(unused, item, (const Mtxf *)gun, FALSE);
        portPoseLabProbeEnd();
    }
    return gdl;
}

#endif
