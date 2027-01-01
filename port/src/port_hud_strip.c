/* Where the weapon strip (FORK-009) sits in a view. Solo: centred above the
 * ammo counters, with the selected weapon's name under the cards. A
 * split-screen view is half as tall, so there the cards share the ammo
 * counters' row, in the widest gap the counters leave, with the name above.
 * In every view the strip stays between the health and armour arcs. A Co-Op
 * player's view is a whole solo frame drawn into their part of the window, so
 * portViewPlayerCount is 1 there and the strip takes the solo place. */
#include <math.h>
#include <ultra64.h>
#include <bondtypes.h>
#include <bondconstants.h>
#include <fr.h>
#include "game/gun.h"
#include "game/options.h"
#include "game/player.h"
#include "port_hud.h"
#include "port_hud_strip.h"

extern f32 portFrameWideFactor(void); /* video.c: the window's width over 4:3 */

/* gunfire.c generate_ammo_total_microcode: the right gun's ammo icon is
 * centred this far from the view's right edge and the left gun's this far
 * from its left edge; three and four players use the QUAD figures. */
#define AMMO_SIDE_X 59
#define AMMO_QUAD_RIGHT_X 109
#define AMMO_QUAD_LEFT_X 43
/* Half a counter's width: its icon, three digits on each side, and a gap. */
#define AMMO_HALF 30.0f
/* The counters' digits are centred this far above the view's bottom. */
#if defined(VERSION_EU)
#define AMMO_ROW 28
#else
#define AMMO_ROW 18
#endif
/* Split-screen: the cards' top above the view's bottom. The cards end two
 * units above the player's name in the corner. */
#define SPLIT_TOP (AMMO_ROW + 8)
/* The name row, under the cards solo and above them in split-screen. */
#define CAPTION_ROW 7
#define VIEW_MARGIN 3.0f
/* A +N overflow count beside the cards. */
#define LABEL (18 * PORT_HUD_STRIP_SCALE)
/* A card's height, and the name row under it with its space (solo). */
#define CARD_ROWS 12.0f
#define CAPTION_UNDER 7.5f
/* The health and armour arcs (glass2.c hudMakeDamageSegments): rings of these
 * radii that end at 142 degrees, under bondviewRenderGaugeBars' projection of
 * 800 units to a view's side and 600 to its top. */
#define ARC_INNER 520.0f
#define ARC_OUTER 624.0f
#define ARC_END_SIN 0.61566f
#define ARC_END_COS -0.78801f
#define ARC_VIEW_X 800.0f
#define ARC_VIEW_Y 600.0f
#define ARC_GAP 2.0f

s32 portHudStripTopInset(s32 caption)
{
    /* The row is reserved whenever names can show, so the cards do not move
     * when the name fades or a gadget is equipped. */
    return (portViewPlayerCount() >= 2 ? SPLIT_TOP : PORT_HUD_WEAPON_BOTTOM) + (caption ? CAPTION_ROW : 0);
}

void portHudStripGap(f32 lo, f32 hi, f32 (*blocks)[2], s32 n, f32 *gapLo, f32 *gapHi)
{
    f32 cursor = lo;
    s32 i;
    if (n == 2 && blocks[1][0] < blocks[0][0]) {
        const f32 start = blocks[0][0], end = blocks[0][1];
        blocks[0][0] = blocks[1][0]; blocks[0][1] = blocks[1][1];
        blocks[1][0] = start; blocks[1][1] = end;
    }
    *gapLo = *gapHi = lo;
    for (i = 0; i <= n; i++) {
        const f32 end = i == n || blocks[i][0] > hi ? hi : blocks[i][0];
        if (end - cursor > *gapHi - *gapLo) { *gapLo = cursor; *gapHi = end; }
        if (i < n && blocks[i][1] > cursor) cursor = blocks[i][1];
    }
}

static s32 phsCards(f32 room, s32 count)
{
    const s32 cards = room < 0 ? 0 : (s32)(room / PORT_HUD_STRIP_PITCH);
    const s32 most = count < 5 ? count : 5;
    return cards > most ? most : cards;
}

void portHudStripFit(HudStripLayout *layout, s32 count, f32 lo, f32 hi, f32 centre)
{
    const f32 pitch = PORT_HUD_STRIP_PITCH, space = 2 * PORT_HUD_STRIP_SCALE;
    const s32 labelled = phsCards(hi - lo - 2 * LABEL, count), plain = phsCards(hi - lo + space, count);
    f32 half;
    /* The counts are drawn only where they cost no card. */
    layout->labels = labelled >= plain;
    layout->slots = layout->labels ? labelled : plain;
    /* Centred as solo always was, the space after the last card included. */
    half = layout->slots * pitch * 0.5f;
    if (layout->labels && layout->slots < count) half += LABEL;
    if (centre > hi - half) centre = hi - half;
    if (centre < lo + half) centre = lo + half;
    layout->x = centre - layout->slots * pitch * 0.5f;
}

/* How near the view's centre an arc comes between two heights above the
 * view's bottom, in the projection's units; beyond the view's side when the
 * arc ends above them. */
static f32 phsArcReach(f32 low, f32 high, f32 height)
{
    const f32 innerEnd = height * 0.5f * (1.0f + ARC_END_COS * ARC_INNER / ARC_VIEW_Y);
    const f32 outerEnd = height * 0.5f * (1.0f + ARC_END_COS * ARC_OUTER / ARC_VIEW_Y);
    f32 across;
    if (high < outerEnd) return 2 * ARC_VIEW_X;
    if (high < innerEnd) /* only the slanted end is in reach */
        return ARC_END_SIN * (2.0f * high / height - 1.0f) * ARC_VIEW_Y / ARC_END_COS;
    if (low <= innerEnd) return ARC_END_SIN * ARC_INNER;
    across = (2.0f * low / height - 1.0f) * ARC_VIEW_Y / ARC_INNER; /* the inner ring at the lower height */
    return across >= 1.0f ? 2 * ARC_VIEW_X : ARC_INNER * sqrtf(1.0f - across * across);
}

/* The room between the two arcs for a strip between those heights: the
 * projection's cases are bondviewRenderGaugeBars'. */
static void phsBetweenArcs(f32 low, f32 high, f32 *lo, f32 *hi)
{
    const s32 players = portViewPlayerCount();
    const f32 width = viGetViewWidth(), height = viGetViewHeight();
    const f32 centre = viGetViewLeft() + width * 0.5f;
    f32 reach = phsArcReach(low, high, height) * width * 0.5f / ARC_VIEW_X, out = 0.0f;
    if (healthAnchorsToEdges() && players != 2 && (players < 3 || portHealthIsWide())) {
        /* Each arc slides to its edge of the window. */
        out = width * 0.5f * (portFrameWideFactor() - 1.0f) * portHealthSlide();
    } else if (players >= 2) {
        /* Split-screen holds the pair's shape to a screen's, at least as wide as drawn. */
        const f32 shape = width / height / (320.0f / 220.0f) * (4.0f / 3.0f)
            / (portHealthIsWide() ? 21.0f / 9.0f : 16.0f / 9.0f);
        if (shape > 1.0f) reach /= shape;
    }
    if (centre - out - reach + ARC_GAP > *lo) *lo = centre - out - reach + ARC_GAP;
    if (centre + out + reach - ARC_GAP < *hi) *hi = centre + out + reach - ARC_GAP;
}

/* An ammo counter's span: HUD Scale halves it about its corner of the view,
 * and HUD Layout Wide then slides it toward the window's edge. */
static void phsCounter(f32 block[2], f32 centre, f32 corner, f32 slide)
{
    const f32 size = portHudScaleOn() ? 0.5f : 1.0f;
    const f32 x = corner + (centre - corner) * size + slide;
    block[0] = x - AMMO_HALF * size;
    block[1] = x + AMMO_HALF * size;
}

HudStripLayout portHudStripLayout(s32 count, s32 caption)
{
    const s32 width = viGetViewWidth(), quad = portViewPlayerCount() >= 3;
    const s32 top = portHudStripTopInset(caption);
    const f32 left = viGetViewLeft(), right = left + width;
    const f32 bottom = viGetViewTop() + viGetViewHeight();
    HudStripLayout layout;
    f32 blocks[2][2], slide, lo = left + VIEW_MARGIN, hi = right - VIEW_MARGIN;
    s32 n = 0;
    if (portViewPlayerCount() < 2) {
        /* The counters are under the strip here, so only the arcs narrow it. */
        phsBetweenArcs(top - CARD_ROWS - (caption ? CAPTION_UNDER : 0), top, &lo, &hi);
        portHudStripFit(&layout, count, lo, hi, left + width * 0.5f);
        layout.y = bottom - top;
        layout.captionY = layout.y + 17 * PORT_HUD_STRIP_SCALE + 1.5f;
        layout.left = left + 4;
        layout.right = right - 4;
        return layout;
    }
    slide = hudLayoutWide() ? width * 0.5f * (portFrameWideFactor() - 1.0f) * portHudSlide() : 0.0f;
    /* The right gun's counter keeps its room while a weapon switch hides it,
     * so the strip stays where it is. Three and four players have it at the
     * left of the view, and Wide slides it left there. */
    phsCounter(blocks[n++], right - (quad ? AMMO_QUAD_RIGHT_X : AMMO_SIDE_X), right, quad ? -slide : slide);
    if (getCurrentPlayerWeaponId(GUNLEFT) != ITEM_UNARMED)
        phsCounter(blocks[n++], left + (quad ? AMMO_QUAD_LEFT_X : AMMO_SIDE_X), left, -slide);
    phsBetweenArcs(SPLIT_TOP - CARD_ROWS, top, &lo, &hi);
    portHudStripGap(lo, hi, blocks, n, &layout.left, &layout.right);
    portHudStripFit(&layout, count, layout.left, layout.right, left + width * 0.5f);
    if (!layout.slots && count > 0) {
        /* No card fits between the arcs and the counters (four players with
         * both in the 4:3 band): one card alone, clear of the counters. */
        portHudStripGap(left + VIEW_MARGIN, right - VIEW_MARGIN, blocks, n, &layout.left, &layout.right);
        portHudStripFit(&layout, 1, layout.left, layout.right, left + width * 0.5f);
        layout.labels = 0;
    }
    layout.y = bottom - SPLIT_TOP;
    layout.captionY = layout.y - CAPTION_ROW;
    return layout;
}
