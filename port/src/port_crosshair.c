/* Always-on crosshair sizing and the shared menu/watch slider presentation. */
#include <string.h>
#include <str.h>
#include "port_crosshair.h"
#include "port_hud.h"

extern s32 portOptGet(s32 option);
extern s32 portOptSetValue(s32 option, s32 value);
extern const char *portOptKey(s32 option);

static s32 sCrosshairSize = PORT_CROSSHAIR_SIZE_DEFAULT;
static s32 sCrosshairAds = 0;
static s32 sReticleEnds[2] = { PORT_RETICLE_INNER_DEFAULT, PORT_RETICLE_OUTER_DEFAULT };
static s32 sReticleWeight = PORT_RETICLE_WEIGHT_DEFAULT;
static s32 sCrosshairWeight = PORT_CROSSHAIR_WEIGHT_DEFAULT;
static s32 sReticleShading = PORT_RETICLE_SHADING_DEFAULT;

s32 portCrosshairAds(void)
{
    return sCrosshairAds;
}

void portCrosshairAdsSet(s32 on)
{
    sCrosshairAds = on != 0;
}

s32 portReticleEnd(s32 outer)
{
    return sReticleEnds[outer != 0];
}

/* A style midas.ini cannot name is the default, as a missing key is. */
void portReticleEndSet(s32 outer, s32 style)
{
    if (style < PORT_RETICLE_END_FLAT || style > PORT_RETICLE_END_POINTED)
        style = outer ? PORT_RETICLE_OUTER_DEFAULT : PORT_RETICLE_INNER_DEFAULT;
    sReticleEnds[outer != 0] = style;
}

s32 portReticleWeight(void)
{
    return sReticleWeight;
}

/* The menu's steps are the only weights: a hand-written value takes the nearest. */
static s32 weightStep(s32 hundredths)
{
    static const s32 steps[] = PORT_RETICLE_WEIGHTS;
    s32 best = steps[0], i;
    for (i = 1; i < (s32)(sizeof(steps) / sizeof(steps[0])); i++)
    {
        const s32 near = hundredths > steps[i] ? hundredths - steps[i] : steps[i] - hundredths;
        const s32 held = hundredths > best ? hundredths - best : best - hundredths;
        if (near < held) best = steps[i];
    }
    return best;
}

void portReticleWeightSet(s32 hundredths)
{
    sReticleWeight = weightStep(hundredths);
}

s32 portCrosshairWeight(void)
{
    return sCrosshairWeight;
}

void portCrosshairWeightSet(s32 hundredths)
{
    sCrosshairWeight = weightStep(hundredths);
}

f32 portCrosshairWeightUnits(void)
{
    return (f32)sCrosshairWeight / 100.0f;
}

s32 portReticleShading(void)
{
    return sReticleShading;
}

void portReticleShadingSet(s32 style)
{
    if (style < PORT_RETICLE_SHADING_OFF || style > PORT_RETICLE_SHADING_ORIGINAL)
        style = PORT_RETICLE_SHADING_DEFAULT;
    sReticleShading = style;
}

f32 portReticleDrawCode(s32 ring)
{
    return (f32)((ring ? sReticleEnds[0] + 3 * sReticleEnds[1] : 0) + 9 * sReticleShading);
}

f32 portReticleWeightUnits(void)
{
    return (f32)sReticleWeight / 100.0f;
}

s32 portReticleOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "reticle_weight") == 0) { *value = portReticleWeight(); return 1; }
    if (strcmp(key, "always_crosshair_weight") == 0) { *value = portCrosshairWeight(); return 1; }
    if (strcmp(key, "reticle_inner_ends") == 0) { *value = portReticleEnd(0); return 1; }
    if (strcmp(key, "reticle_outer_ends") == 0) { *value = portReticleEnd(1); return 1; }
    if (strcmp(key, "reticle_shading") == 0) { *value = portReticleShading(); return 1; }
    return 0;
}

s32 portReticleOptionSet(const char *key, s32 value)
{
    if (strcmp(key, "reticle_weight") == 0) { portReticleWeightSet(value); return 1; }
    if (strcmp(key, "always_crosshair_weight") == 0) { portCrosshairWeightSet(value); return 1; }
    if (strcmp(key, "reticle_inner_ends") == 0) { portReticleEndSet(0, value); return 1; }
    if (strcmp(key, "reticle_outer_ends") == 0) { portReticleEndSet(1, value); return 1; }
    if (strcmp(key, "reticle_shading") == 0) { portReticleShadingSet(value); return 1; }
    return 0;
}

s32 portCrosshairSize(void)
{
    return sCrosshairSize;
}

void portCrosshairSizeSet(s32 percent)
{
    if (percent < PORT_CROSSHAIR_SIZE_MIN) percent = PORT_CROSSHAIR_SIZE_MIN;
    if (percent > PORT_CROSSHAIR_SIZE_MAX) percent = PORT_CROSSHAIR_SIZE_MAX;
    sCrosshairSize = percent;
}

f32 portCrosshairSizeScale(s32 highHud)
{
    return ((f32)sCrosshairSize / 100.0f) * (highHud ? 0.5f : 1.0f);
}

s32 portCrosshairSizeFromFraction(f32 fraction)
{
    const s32 steps = (PORT_CROSSHAIR_SIZE_MAX - PORT_CROSSHAIR_SIZE_MIN)
        / PORT_CROSSHAIR_SIZE_STEP;
    if (!(fraction >= 0.0f)) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;
    return PORT_CROSSHAIR_SIZE_MIN
        + (s32)(fraction * steps + 0.5f) * PORT_CROSSHAIR_SIZE_STEP;
}

s32 portCrosshairSizeOption(s32 option)
{
    const char *maybeKey = portOptKey(option);
    return maybeKey && strcmp(maybeKey, "always_crosshair_size") == 0;
}

Gfx *portCrosshairSliderDraw(Gfx *g, f32 x, f32 y, f32 width, f32 previewX,
                             s32 rgb, s32 highHud)
{
    const f32 fraction = (f32)(sCrosshairSize - PORT_CROSSHAIR_SIZE_MIN)
        / (PORT_CROSSHAIR_SIZE_MAX - PORT_CROSSHAIR_SIZE_MIN);
    const f32 scale = portCrosshairSizeScale(highHud);
    const f32 thumb = x + width * fraction;
    const u32 color = ((u32)(rgb < 0 ? PORT_HUD_RETICLE_RED : rgb) << 8) | 220;
    g = portHudPanel(g, x, y - 1, width, 2, 0x557066ff);
    g = portHudPanel(g, x, y - 1, width * fraction, 2, 0x9bc19eff);
    g = portHudPanel(g, thumb - 2, y - 4, 4, 8, 0xd1e2ccff);
    return portHudReticle(g, previewX, y, scale, scale, color, FALSE);
}

s32 portCrosshairSliderPick(s32 option, f32 mx, f32 my, f32 x, f32 y, f32 width,
                            s32 held)
{
    s32 value;
    if (!held || !portCrosshairSizeOption(option)
        || width <= 0 || mx < x - 3 || mx > x + width + 3 || my < y - 6 || my > y + 6)
        return FALSE;
    value = portCrosshairSizeFromFraction((mx - x) / width);
    if (portOptGet(option) != value) portOptSetValue(option, value);
    return TRUE;
}
