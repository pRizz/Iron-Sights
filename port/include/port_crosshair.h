#ifndef PORT_CROSSHAIR_H
#define PORT_CROSSHAIR_H
#include <ultra64.h>

#define PORT_CROSSHAIR_SIZE_MIN 10
#define PORT_CROSSHAIR_SIZE_MAX 200
#define PORT_CROSSHAIR_SIZE_DEFAULT 100
#define PORT_CROSSHAIR_SIZE_STEP 5

/* [display] ads_crosshair (FORK-060): the always-on crosshair stays drawn,
 * at the aim point, while aiming down the sights; off by default */
s32 portCrosshairAds(void);
void portCrosshairAdsSet(s32 on);

/* [display] reticle_inner_ends, reticle_outer_ends (FORK-010): how each of the
 * red reticle's four arms ends by the centre gap and past the ring. The menu
 * and watch cursors are the same reticle. */
#define PORT_RETICLE_END_FLAT 0
#define PORT_RETICLE_END_ROUND 1
#define PORT_RETICLE_END_POINTED 2
#define PORT_RETICLE_INNER_DEFAULT PORT_RETICLE_END_POINTED
#define PORT_RETICLE_OUTER_DEFAULT PORT_RETICLE_END_FLAT
s32 portReticleEnd(s32 outer);
void portReticleEndSet(s32 outer, s32 style);
/* [display] reticle_weight (FORK-010): that reticle's stroke in hundredths of a
 * native pixel, one of PORT_RETICLE_WEIGHTS; any other value is the nearest. */
#define PORT_RETICLE_WEIGHTS { 30, 50, 67, 100, 150, 200 }
#define PORT_RETICLE_WEIGHT_DEFAULT 67
s32 portReticleWeight(void);
void portReticleWeightSet(s32 hundredths);
/* [display] always_crosshair_weight (FORK-010): the same steps for the small
 * cross of Always Crosshair and ADS Crosshair. Medium by default; 30 (Fine) is
 * the weight it had before the setting. */
#define PORT_CROSSHAIR_WEIGHT_DEFAULT 67
s32 portCrosshairWeight(void);
void portCrosshairWeightSet(s32 hundredths);
f32 portCrosshairWeightUnits(void);
/* [display] reticle_shading (FORK-010): Visual Reticle Shading. Original lights
 * the reticle's and the small cross's lines from above, as the original cursor
 * image is drawn; Off leaves each one flat colour. A value midas.ini cannot
 * name is the default. */
#define PORT_RETICLE_SHADING_OFF 0
#define PORT_RETICLE_SHADING_ORIGINAL 1
#define PORT_RETICLE_SHADING_DEFAULT PORT_RETICLE_SHADING_ORIGINAL
s32 portReticleShading(void);
void portReticleShadingSet(s32 style);
/* What a draw command carries: for the ring the inner style plus three times
 * the outer one, for it and the small cross nine more while the shading is on,
 * and the stroke in native pixels. */
f32 portReticleDrawCode(s32 ring);
f32 portReticleWeightUnits(void);
/* These keys for port_hud.c's option bridge; each returns 1 when the key is one of them. */
s32 portReticleOptionGet(const char *key, s32 *value);
s32 portReticleOptionSet(const char *key, s32 value);

s32 portCrosshairSize(void);
void portCrosshairSizeSet(s32 percent);
f32 portCrosshairSizeScale(s32 highHud);
s32 portCrosshairSizeFromFraction(f32 fraction);
s32 portCrosshairSizeOption(s32 option);
Gfx *portCrosshairSliderDraw(Gfx *g, f32 x, f32 y, f32 width, f32 previewX,
                             s32 rgb, s32 highHud);
/* Bounded pointer dragging shares the same value grid as pad/key input. */
s32 portCrosshairSliderPick(s32 option, f32 mx, f32 my, f32 x, f32 y, f32 width,
                            s32 held);
#endif
