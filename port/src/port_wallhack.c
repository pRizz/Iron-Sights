/* Wallhack (FORK-110): the two settings, each player's marks for the frame
 * and the Enemy Boxes drawing. The rules are in port_wallhack.h, the scan
 * that fills the marks in port_wallhack_scan.c and Enemy X-Ray's second
 * drawing in port_wallhack_xray.c. */
#include <stdio.h>
#include <string.h>
#include <str.h>
#include <ultra64.h>
#include <bondconstants.h>
#include "game/player.h"
#include "game/bondview.h"
#include "port_hud.h"
#include "port_wallhack.h"

extern s32 get_cur_playernum(void);
/* bondview.c: how much wider than 4:3 this frame's 3D view is. The boxes are
 * 2D, drawn in the centred 4:3 band's coordinates. */
extern f32 g_bondviewSceneWideFactor;

#define WALLHACK_PLAYERS 4
#define WALLHACK_LABEL_SCALE 0.4f
#define WALLHACK_LABEL_GAP 1.0f

static s32 wallhackBoxes = PORT_WALLHACK_BOXES_DEFAULT;
static s32 wallhackXray = PORT_WALLHACK_XRAY_DEFAULT;
static struct PortWallhackMark wallhackMarks[WALLHACK_PLAYERS][PORT_WALLHACK_MAX_MARKS];
static s32 wallhackCounts[WALLHACK_PLAYERS];

s32 portWallhackOptionGet(const char *key, s32 *value)
{
    if (strcmp(key, "enemy_boxes") == 0) *value = wallhackBoxes;
    else if (strcmp(key, "enemy_xray") == 0) *value = wallhackXray;
    else return FALSE;
    return TRUE;
}

s32 portWallhackOptionSet(const char *key, s32 value)
{
    /* Read each frame: either shows or hides at once. */
    if (strcmp(key, "enemy_boxes") == 0) wallhackBoxes = value != 0;
    else if (strcmp(key, "enemy_xray") == 0) wallhackXray = value != 0;
    else return FALSE;
    return TRUE;
}

s32 portWallhackBoxesOn(void)
{
    return wallhackBoxes;
}

s32 portWallhackXrayOn(void)
{
    return wallhackXray;
}

static s32 wallhackPlayer(void)
{
    const s32 player = get_cur_playernum();

    return player >= 0 && player < WALLHACK_PLAYERS ? player : -1;
}

void portWallhackClearMarks(void)
{
    const s32 player = wallhackPlayer();

    if (player >= 0) wallhackCounts[player] = 0;
}

void portWallhackAddMark(const struct PortWallhackMark *mark)
{
    const s32 player = wallhackPlayer();

    if (player < 0 || wallhackCounts[player] >= PORT_WALLHACK_MAX_MARKS) return;
    wallhackMarks[player][wallhackCounts[player]++] = *mark;
}

/* The box's four edges, the bottom one as thick as the health left. It
 * thickens downward, away from the figure's feet. */
static Gfx *wallhackDrawBox(Gfx *gdl, const struct PortWallhackBox *box, f32 edge, u32 color)
{
    const f32 width = box->right - box->left, height = box->bottom - box->top;

    gdl = portHudPanel(gdl, box->left, box->top, width, PORT_WALLHACK_STROKE, color);
    gdl = portHudPanel(gdl, box->left, box->bottom - PORT_WALLHACK_STROKE, width, edge, color);
    gdl = portHudPanel(gdl, box->left, box->top, PORT_WALLHACK_STROKE, height, color);
    return portHudPanel(gdl, box->right - PORT_WALLHACK_STROKE, box->top, PORT_WALLHACK_STROKE, height, color);
}

/* The distance, centred under the box's bottom edge, which ends at `under`. */
static Gfx *wallhackDrawDistance(Gfx *gdl, const struct PortWallhackBox *box, f32 under, f32 distance, u32 color)
{
    char text[16];
    s32 width, height, left;

    snprintf(text, sizeof(text), "%dm", (int) portWallhackMetres(distance));
    portHudLabelSize(text, WALLHACK_LABEL_SCALE, &width, &height);
    /* Text cannot start left of the 4:3 band: a box across that edge keeps
     * its number at the edge, one wholly in a wide view's left margin has none. */
    if (width <= 0 || box->right < 0.0f) return gdl;
    left = (s32) ((box->left + box->right - width) * 0.5f + 0.5f);
    if (left < 0) left = 0;
    return portHudLabel(gdl, text, left, (s32) (under + WALLHACK_LABEL_GAP + 0.5f), WALLHACK_LABEL_SCALE, color,
                        width + 8);
}

Gfx *portWallhackDraw(Gfx *gdl)
{
    const s32 player = wallhackPlayer();
    struct PortWallhackBox view, box;
    f32 x, y, halfWidth, perTanX, perTanY;
    s32 i;

    if (!wallhackBoxes || player < 0 || wallhackCounts[player] == 0) return gdl;
    if (g_CurrentPlayer == NULL || g_CurrentPlayer->mpmenuon || g_CurrentPlayer->bonddead) return gdl;

    x = g_CurrentPlayer->c_screenleft + g_CurrentPlayer->c_halfwidth;
    y = g_CurrentPlayer->c_screentop + g_CurrentPlayer->c_halfheight;
    halfWidth = g_CurrentPlayer->c_halfwidth * g_bondviewSceneWideFactor;
    perTanX = g_CurrentPlayer->c_recipscalex * g_bondviewSceneWideFactor;
    perTanY = g_CurrentPlayer->c_recipscaley;
    view.left = x - halfWidth;
    view.right = x + halfWidth;
    view.top = g_CurrentPlayer->c_screentop;
    view.bottom = y + g_CurrentPlayer->c_halfheight;
    for (i = 0; i < wallhackCounts[player]; i++)
    {
        const struct PortWallhackMark *mark = &wallhackMarks[player][i];
        const u32 color = portWallhackColor(mark->seen);
        f32 edge;

        if (!portWallhackBoxFor(&mark->extent, x, y, perTanX, perTanY, &view, &box)) continue;
        edge = portWallhackHealthEdge(box.bottom - box.top, mark->health);
        gdl = wallhackDrawBox(gdl, &box, edge, color);
        gdl = wallhackDrawDistance(gdl, &box, box.bottom - PORT_WALLHACK_STROKE + edge, mark->distance, color);
    }
    return gdl;
}
