/* Weapon strip placement (FORK-009): solo above the ammo counters, split-screen
 * on their row. Private to test_hud.c. */
#include "../../port/src/port_hud_strip.c"

static s16 stripLeft, stripTop, stripWidth = 320, stripHeight = 220;
static s32 stripWide, stripSmallHud, stripHealthWide = 1, stripHealthEdges = 1;
static f32 stripSlide = 1.0f, stripHealthSlide = 1.0f, stripFactor = 4.0f / 3.0f;
s16 viGetViewLeft(void) { return stripLeft; }
s16 viGetViewTop(void) { return stripTop; }
s16 viGetViewWidth(void) { return stripWidth; }
s16 viGetViewHeight(void) { return stripHeight; }
s32 hudLayoutWide(void) { return stripWide; }
f32 portHudSlide(void) { return stripSlide; }
f32 portFrameWideFactor(void) { return stripFactor; }
s32 portHudScaleOn(void) { return stripSmallHud; }
s32 portHealthIsWide(void) { return stripHealthWide; }
s32 healthAnchorsToEdges(void) { return stripHealthEdges; }
f32 portHealthSlide(void) { return stripHealthSlide; }

/* One in Co-Op, where each player's view is a whole solo frame (game_viewlayout.c). */
static s32 stripCoop;
s32 portViewPlayerCount(void) { return stripCoop ? 1 : playerCount; }

static s32 stripNear(f32 a, f32 b) { return a - b < 0.01f && b - a < 0.01f; }

/* The cards, and their +N counts when drawn, stay inside the free gap. */
/* The cards, and their +N counts when drawn, stay inside lo..hi. */
static void stripInside(const HudStripLayout *l, s32 count, f32 lo, f32 hi)
{
    const f32 cardsEnd = l->x + l->slots * PORT_HUD_STRIP_PITCH - 2 * PORT_HUD_STRIP_SCALE;
    const f32 label = l->labels && l->slots < count ? LABEL : 0;
    assert(l->slots >= 1 && l->x - label >= lo - 0.05f && cardsEnd + label <= hi + 0.05f);
}

static void testStripLayout(void)
{
    const s32 savedCount = playerCount;
    f32 blocks[2][2] = {{200, 260}, {20, 80}}, lo, hi;
    HudStripLayout l;

    /* The widest gap, with the blocks in either order, clipped to the range. */
    portHudStripGap(3, 317, blocks, 0, &lo, &hi); assert(stripNear(lo, 3) && stripNear(hi, 317));
    portHudStripGap(3, 317, blocks, 2, &lo, &hi); assert(stripNear(lo, 80) && stripNear(hi, 200));
    blocks[0][0] = -20; blocks[0][1] = 400;
    portHudStripGap(3, 317, blocks, 1, &lo, &hi); assert(stripNear(hi - lo, 0));
    portHudStripFit(&l, 9, lo, hi, 160); assert(l.slots == 0);
    /* The counts are drawn only where they cost no card. */
    portHudStripFit(&l, 9, 0, 120, 60); assert(l.slots == 3 && !l.labels && stripNear(l.x, 3.3f));
    portHudStripFit(&l, 9, 0, 101, 50.5f); assert(l.slots == 2 && l.labels);
    portHudStripFit(&l, 2, 0, 120, 60); assert(l.slots == 2 && l.labels); /* a cap costs none */

    /* An arc's reach toward the centre: its end's inner corner when the rows
     * cross it, the slanted end or the inner ring when they are under or
     * over that corner, nothing when they are under the whole arc. */
    assert(stripNear(phsArcReach(24, 43, 220), 320.14f) && stripNear(phsArcReach(14, 33, 119), 320.14f));
    assert(phsArcReach(2, 9, 119) > ARC_VIEW_X);
    assert(phsArcReach(8, 15, 119) > 320.14f && phsArcReach(8, 15, 119) < 384.2f);
    assert(phsArcReach(31, 43, 136) > 400 && phsArcReach(31, 43, 136) < 410);

    /* Solo with the arcs at the window's edges keeps its place: five cards
     * centred, 36 units up, the name row under them. */
    playerCount = 1; currentLeft = ITEM_UNARMED; stripWide = 1;
    stripLeft = 0; stripTop = 10; stripWidth = 320; stripHeight = 220;
    assert(portHudStripTopInset(0) == 36 && portHudStripTopInset(1) == 43);
    l = portHudStripLayout(9, 1);
    assert(l.slots == 5 && l.labels && stripNear(l.x, 65.5f) && stripNear(l.y, 187));
    assert(stripNear(l.captionY, 200.4f) && stripNear(l.left, 4) && stripNear(l.right, 316));
    l = portHudStripLayout(3, 0);
    assert(l.slots == 3 && stripNear(l.y, 194));
    /* Arcs in the 4:3 band end 64 units either side of the centre: three cards between them. */
    stripHealthEdges = 0;
    l = portHudStripLayout(9, 1);
    assert(l.slots == 3 && !l.labels && stripNear(l.x, 103.3f) && stripNear(l.y, 187));
    stripInside(&l, 9, 160 - 62.03f, 160 + 62.03f);
    stripHealthEdges = 1;

    /* Two players: on the counters' row, the name above, centred between the
     * arcs, which a two-player view always draws about its centre. */
    playerCount = 2; stripTop = 120; stripHeight = 119;
    assert(portHudStripTopInset(0) == 26 && portHudStripTopInset(1) == 33);
    l = portHudStripLayout(9, 1);
    assert(l.slots == 3 && !l.labels && stripNear(l.x + 56.7f, 160) && stripNear(l.y, 239 - 26));
    assert(stripNear(l.captionY, l.y - 7) && stripNear(l.left, 160 - 58.61f) && stripNear(l.right, 160 + 58.61f));
    stripInside(&l, 9, l.left, l.right);
    stripHealthWide = 0; /* Health 4:3 draws the arcs closer together */
    l = portHudStripLayout(9, 1);
    assert(l.slots == 2 && !l.labels && stripNear(l.x + 37.8f, 160));
    stripInside(&l, 9, 160 - 44.2f, 160 + 44.2f);
    stripHealthWide = 1;

    /* Four players have the counter at the left of each view; Wide slides it
     * and the arcs outward. */
    playerCount = 4; stripLeft = 161; stripWidth = 159;
    l = portHudStripLayout(9, 1);
    assert(l.slots == 2 && !l.labels && stripNear(l.left, 161 + 53.5f) && stripNear(l.right, 161 + 135.81f));
    assert(stripNear(l.x, l.left));
    stripInside(&l, 9, l.left, l.right);
    l = portHudStripLayout(1, 1); /* one weapon: centred in the view */
    assert(l.slots == 1 && stripNear(l.x + 18.9f, 161 + 79.5f));
    stripSlide = 0.5f; /* part way through the counter's slide between 4:3 and Wide */
    l = portHudStripLayout(9, 1);
    assert(l.slots == 1 && stripNear(l.left, 161 + 80 - 13.25f));
    stripInside(&l, 9, l.left, l.right);
    stripSlide = 1.0f; stripSmallHud = 1; /* HUD Scale halves the counter about the right corner */
    l = portHudStripLayout(9, 1);
    assert(l.slots == 1 && stripNear(l.left, 161 + 93) && stripNear(l.x, l.left));
    stripSmallHud = 0;
    currentLeft = ITEM_WPPK; /* a left gun's counter overlaps the right gun's here */
    l = portHudStripLayout(9, 1);
    assert(l.slots == 2 && stripNear(l.left, 161 + 53.5f));
    currentLeft = ITEM_UNARMED;
    /* Counter and arcs all in the 4:3 band leave no room between them: one
     * card, clear of the counter, and no counts. */
    stripWide = 0; stripHealthEdges = 0;
    l = portHudStripLayout(9, 1);
    assert(l.slots == 1 && !l.labels && stripNear(l.left, 161 + 80) && stripNear(l.x, l.left));
    assert(portHudStripLayout(0, 1).slots == 0);
    stripHealthEdges = 1;

    /* A Co-Op player of four has the solo strip: the frame is solo's. */
    {
        HudStripLayout solo;
        stripLeft = 0; stripTop = 10; stripWidth = 320; stripHeight = 220;
        playerCount = 1;
        solo = portHudStripLayout(9, 1);
        playerCount = 4; stripCoop = 1;
        l = portHudStripLayout(9, 1);
        assert(l.slots == solo.slots && stripNear(l.x, solo.x) && stripNear(l.y, solo.y) && stripNear(l.captionY, solo.captionY));
        stripCoop = 0;
    }

    /* Two cards show the selected weapon first, then the next. */
    assert(phStripStart(9, 4, 2) == 4 && phStripStart(9, 8, 2) == 7 && phStripStart(9, 4, 5) == 2);
    playerCount = savedCount; stripLeft = stripTop = 0; stripWidth = 320; stripHeight = 220;
}
