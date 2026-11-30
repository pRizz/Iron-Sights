/* Debug Aim Assist Cone (FORK-109): the overlay. What it shows and its
 * layout rules are in port_ads_aim_assist_debug.h; the setting and the view
 * come from port_ads_aim_assist.c. */
#include <string.h>
#include <str.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "game/player.h"
#include "game/bondview.h"
#include "game/textrelated.h"
#include "port_hud.h"
#include "port_ads_aim_assist_debug.h"

/* bondview.c: how much wider than 4:3 this frame's 3D view is. The overlay is
 * 2D, drawn in the centred 4:3 band's coordinates. */
extern f32 g_bondviewSceneWideFactor;

#define DEBUG_CONE_COLOR 0x40e0ffd0u
#define DEBUG_HOLD_COLOR 0x40e0ff60u
#define DEBUG_CONE_LIT_COLOR 0x60ff60e0u /* a raise now would take someone, or a target is held */
#define DEBUG_HOLD_LIT_COLOR 0x60ff6080u
#define DEBUG_FREE_COLOR 0x60ff60e0u /* the centre is inside the free zone */
#define DEBUG_PULL_COLOR 0xffb030e0u /* the pull is turning the view */
#define DEBUG_STROKE 0.6f
#define DEBUG_DOT_RADIUS 1.5f
#define DEBUG_LABEL_SCALE 0.45f
#define DEBUG_LABEL_ALPHA 0x90u /* faint: the label is read once, the ring watched */

/* The label's size at its scale. textMeasure adds a line's height only at a
 * newline. */
static void aimAssistDebugLabelSize(const char *text, s32 *width, s32 *height)
{
    char line[32];

    strncpy(line, text, sizeof(line) - 2);
    line[sizeof(line) - 2] = '\0';
    strcat(line, "\n");
    *width = *height = 0;
    portTextScale(DEBUG_LABEL_SCALE);
    textMeasure(height, width, line, ptrFontBankGothicChars, ptrFontBankGothic, 0);
    portTextScale(1.0f);
}

/* One ring and its label, in the ring's colour. */
static Gfx *aimAssistDebugRing(Gfx *gdl, f32 x, f32 y, f32 coneDeg, f32 perTanX, f32 perTanY, u32 color,
                               const char *label)
{
    f32 radiusY;
    s32 width, height, left, top;

    if (coneDeg <= 0.0f) return gdl;
    radiusY = portAimAssistDebugOffset(coneDeg, perTanY);
    gdl = portHudEllipse(gdl, x, y, portAimAssistDebugOffset(coneDeg, perTanX), radiusY, 0.0f, DEBUG_STROKE, color);
    if (ptrFontBankGothicChars == NULL || ptrFontBankGothic == NULL) return gdl;
    aimAssistDebugLabelSize(label, &width, &height);
    portAimAssistDebugLabelAt(x, y - radiusY, width, height, &left, &top);
    return portHudLabel(gdl, label, left, top, DEBUG_LABEL_SCALE, (color & 0xffffff00u) | DEBUG_LABEL_ALPHA, width + 8);
}

static Gfx *aimAssistDebugBox(Gfx *gdl, const struct PortAimAssistDebugBox *box, u32 color)
{
    const f32 width = box->right - box->left, height = box->bottom - box->top;

    gdl = portHudPanel(gdl, box->left, box->top, width, DEBUG_STROKE, color);
    gdl = portHudPanel(gdl, box->left, box->bottom - DEBUG_STROKE, width, DEBUG_STROKE, color);
    gdl = portHudPanel(gdl, box->left, box->top, DEBUG_STROKE, height, color);
    return portHudPanel(gdl, box->right - DEBUG_STROKE, box->top, DEBUG_STROKE, height, color);
}

Gfx *portAimAssistDebugDraw(Gfx *gdl)
{
    struct PortAimAssistDebugView view;
    struct PortAimAssistDebugBox box;
    f32 x, y, perTanX, perTanY;
    u32 color;

    if (!portAimAssistDebugView(&view)) return gdl;
    if (g_CurrentPlayer == NULL || g_CurrentPlayer->mpmenuon || g_CurrentPlayer->bonddead) return gdl;

    x = g_CurrentPlayer->c_screenleft + g_CurrentPlayer->c_halfwidth;
    y = g_CurrentPlayer->c_screentop + g_CurrentPlayer->c_halfheight;
    perTanX = g_CurrentPlayer->c_recipscalex * g_bondviewSceneWideFactor;
    perTanY = g_CurrentPlayer->c_recipscaley;
    gdl = aimAssistDebugRing(gdl, x, y, view.holdConeDeg, perTanX, perTanY,
                             portAimAssistDebugRingLit(&view, TRUE) ? DEBUG_HOLD_LIT_COLOR : DEBUG_HOLD_COLOR,
                             PORT_AIM_ASSIST_DEBUG_HOLD_LABEL);
    gdl = aimAssistDebugRing(gdl, x, y, view.coneDeg, perTanX, perTanY,
                             portAimAssistDebugRingLit(&view, FALSE) ? DEBUG_CONE_LIT_COLOR : DEBUG_CONE_COLOR,
                             PORT_AIM_ASSIST_DEBUG_CONE_LABEL);
    if (!view.hasTarget && !view.wouldTake) return gdl;

    box = portAimAssistDebugBoxFor(&view.sight, x, y, perTanX, perTanY);
    color = view.pulling ? DEBUG_PULL_COLOR : DEBUG_FREE_COLOR;
    if (view.hasFreeZone) gdl = aimAssistDebugBox(gdl, &box, color);
    return portHudEllipse(gdl, box.x, box.y, DEBUG_DOT_RADIUS, DEBUG_DOT_RADIUS, 0.0f, 0.0f, color);
}
