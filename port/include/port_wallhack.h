/* Wallhack (FORK-110): two cheats that show enemies through cover. Both are
 * off by default, on Gameplay > Iron Sights > Enemies, and drawn only: they
 * change nothing a guard or a round does.
 *
 * Who is marked: a character holding a weapon who is not dying or dead, as
 * Auto-Aim picks its targets, and in multiplayer every other living player.
 *
 * Enemy Boxes ([display] enemy_boxes) draws a box in the HUD around each of
 * them in front of the camera, whether or not the game draws them:
 *
 * - green while a straight line from the eye reaches their chest, red while
 *   the level, an object or a door is in the way, and always red for one in
 *   a room the game is not drawing;
 * - the bottom edge is their health: as thick as 12% of the box's height
 *   (6 at most) at full health, thinning to a hairline as they take damage.
 *   It thickens downward, so it never covers the feet;
 * - the distance in metres under that edge (100 game units: a guard stands
 *   185 tall).
 *
 * A character the game draws gets the box of their drawn figure. One it does
 * not draw (their room is not in view) has no posed figure, so their box is a
 * standing figure's at their position.
 *
 * Enemy X-Ray ([display] enemy_xray) draws the marked characters the game is
 * drawing a second time, after the rooms, as a red-tinted ghost wherever
 * something covers them (port_wallhack_xray.c and the renderer's span,
 * gfx_xray.inl). A character in a room the game is not drawing has no figure
 * to draw; Enemy Boxes marks those. */
#ifndef PORT_WALLHACK_H
#define PORT_WALLHACK_H

#include <ultra64.h>

#define PORT_WALLHACK_BOXES_DEFAULT 0
#define PORT_WALLHACK_XRAY_DEFAULT 0

#define PORT_WALLHACK_MAX_MARKS 48
#define PORT_WALLHACK_NEAR 20.0f             /* nearer the eye than this, no box */
#define PORT_WALLHACK_UNITS_PER_METRE 100.0f
#define PORT_WALLHACK_STROKE 0.6f
#define PORT_WALLHACK_MIN_SIZE 3.0f          /* a far box is still this wide and tall */
#define PORT_WALLHACK_HEALTH_SHARE 0.12f     /* the health edge at full health, of the box's height */
#define PORT_WALLHACK_HEALTH_MAX 6.0f
#define PORT_WALLHACK_SEEN_COLOR 0x60ff60d0u
#define PORT_WALLHACK_HIDDEN_COLOR 0xff5040d0u

/* The renderer's X-ray span (G_NOOP 0x6A): the low bits say which pass the
 * figures that follow are drawn in. */
#define PORT_WALLHACK_XRAY_TAG 0x6A000000u
#define PORT_WALLHACK_XRAY_END 0u
#define PORT_WALLHACK_XRAY_MARK 1u  /* where a figure is what shows: no ghost there */
#define PORT_WALLHACK_XRAY_GHOST 2u /* where something covers it */

/* A figure's extent as tangents off the view's centre: x right, y up. */
struct PortWallhackExtent
{
    f32 left, right, bottom, top;
};

/* A box on screen: y runs down. */
struct PortWallhackBox
{
    f32 left, right, top, bottom;
};

struct PortWallhackMark
{
    struct PortWallhackExtent extent;
    f32 distance; /* game units from the eye */
    f32 health;   /* 1 unhurt, 0 dead */
    s32 seen;     /* a straight line from the eye reaches the chest */
};

/* The share of health left: damage counts up to maxDamage. */
static inline f32 portWallhackHealth(f32 damage, f32 maxDamage)
{
    f32 health;

    if (maxDamage <= 0.0f) return 1.0f;
    health = 1.0f - damage / maxDamage;
    if (health < 0.0f) return 0.0f;
    return health > 1.0f ? 1.0f : health;
}

static inline s32 portWallhackMetres(f32 units)
{
    return (s32) (units / PORT_WALLHACK_UNITS_PER_METRE + 0.5f);
}

/* A drawn figure: its view-space bounds at `depth` in front of the eye. */
static inline s32 portWallhackExtentDrawn(f32 left, f32 right, f32 bottom, f32 top, f32 depth,
                                          struct PortWallhackExtent *extent)
{
    if (depth < PORT_WALLHACK_NEAR) return FALSE;
    extent->left = left / depth;
    extent->right = right / depth;
    extent->bottom = bottom / depth;
    extent->top = top / depth;
    return TRUE;
}

/* A figure the game does not draw: its feet and head in view space (x right,
 * y up, depth in front of the eye) and half its width. */
static inline s32 portWallhackExtentStanding(f32 feetX, f32 feetY, f32 feetDepth, f32 headX, f32 headY, f32 headDepth,
                                             f32 halfWidth, struct PortWallhackExtent *extent)
{
    const f32 depth = (feetDepth + headDepth) * 0.5f;
    f32 feetTanX, feetTanY, headTanX, headTanY, side;

    if (feetDepth < PORT_WALLHACK_NEAR || headDepth < PORT_WALLHACK_NEAR) return FALSE;
    feetTanX = feetX / feetDepth;
    feetTanY = feetY / feetDepth;
    headTanX = headX / headDepth;
    headTanY = headY / headDepth;
    side = halfWidth / depth;
    extent->left = (feetTanX < headTanX ? feetTanX : headTanX) - side;
    extent->right = (feetTanX > headTanX ? feetTanX : headTanX) + side;
    extent->bottom = feetTanY < headTanY ? feetTanY : headTanY;
    extent->top = feetTanY > headTanY ? feetTanY : headTanY;
    return TRUE;
}

/* The box of an extent on screen, kept at least PORT_WALLHACK_MIN_SIZE each
 * way and cut to the view. FALSE when none of it is in the view. `perTan` is
 * the screen distance of 45 degrees. */
static inline s32 portWallhackBoxFor(const struct PortWallhackExtent *extent, f32 centreX, f32 centreY, f32 perTanX,
                                     f32 perTanY, const struct PortWallhackBox *view, struct PortWallhackBox *box)
{
    const f32 half = PORT_WALLHACK_MIN_SIZE * 0.5f;
    f32 middle;

    box->left = centreX + extent->left * perTanX;
    box->right = centreX + extent->right * perTanX;
    box->top = centreY - extent->top * perTanY;
    box->bottom = centreY - extent->bottom * perTanY;
    if (box->right - box->left < PORT_WALLHACK_MIN_SIZE)
    {
        middle = (box->left + box->right) * 0.5f;
        box->left = middle - half;
        box->right = middle + half;
    }
    if (box->bottom - box->top < PORT_WALLHACK_MIN_SIZE)
    {
        middle = (box->top + box->bottom) * 0.5f;
        box->top = middle - half;
        box->bottom = middle + half;
    }
    if (box->right <= view->left || box->left >= view->right) return FALSE;
    if (box->bottom <= view->top || box->top >= view->bottom) return FALSE;
    if (box->left < view->left) box->left = view->left;
    if (box->right > view->right) box->right = view->right;
    if (box->top < view->top) box->top = view->top;
    if (box->bottom > view->bottom) box->bottom = view->bottom;
    return TRUE;
}

/* How thick the box's bottom edge is drawn for a share of health. */
static inline f32 portWallhackHealthEdge(f32 boxHeight, f32 health)
{
    f32 full = boxHeight * PORT_WALLHACK_HEALTH_SHARE;

    if (full > PORT_WALLHACK_HEALTH_MAX) full = PORT_WALLHACK_HEALTH_MAX;
    if (full < PORT_WALLHACK_STROKE) full = PORT_WALLHACK_STROKE;
    if (health < 0.0f) health = 0.0f;
    if (health > 1.0f) health = 1.0f;
    return PORT_WALLHACK_STROKE + (full - PORT_WALLHACK_STROKE) * health;
}

static inline u32 portWallhackColor(s32 seen)
{
    return seen ? PORT_WALLHACK_SEEN_COLOR : PORT_WALLHACK_HIDDEN_COLOR;
}

s32 portWallhackOptionGet(const char *key, s32 *value);
s32 portWallhackOptionSet(const char *key, s32 value);
s32 portWallhackXrayOn(void);

struct PropRecord;
/* Whether a prop is one the wallhack marks (port_wallhack_scan.c). */
s32 portWallhackMarks(struct PropRecord *maybeProp);
/* lv.c, once a player's props have ticked: this player's marks for the frame
 * and a fresh X-ray list (port_wallhack_scan.c). */
void portWallhackScan(void);
/* The scan's results for the current player (port_wallhack.c). */
void portWallhackClearMarks(void);
void portWallhackAddMark(const struct PortWallhackMark *mark);
/* bondview2.c, after the HUD: the boxes (port_wallhack.c). */
Gfx *portWallhackDraw(Gfx *gdl);

struct ModelRenderData;
struct ModelHitEntry;
/* chr.c, where a character's opaque figure is drawn: remembers it for the
 * X-ray pass (port_wallhack_xray.c). */
void portWallhackXrayNote(struct PropRecord *prop, const struct ModelRenderData *data, struct ModelHitEntry *list);
void portWallhackXrayReset(void);
/* bg.c, after the rooms' opaque geometry and props: the remembered figures
 * again, where something covers them. */
Gfx *portWallhackXrayPass(Gfx *gdl);

#endif
