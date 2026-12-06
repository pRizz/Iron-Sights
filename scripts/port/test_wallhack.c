/* Included by test_ads.c (through test_reload_speed.c, after
 * test_ads_aim_assist.c, whose aimAssistWithin compares): the wallhack
 * (FORK-110). Enemy Boxes' rules, each player's marks and the two settings.
 * The scan and the X-ray pass need the game and the renderer; their checks
 * are runs of the game, recorded in FORK_CHANGES.md. */
#include "../../port/src/port_hud_label.c"
#include "../../port/src/port_wallhack.c"

f32 g_bondviewSceneWideFactor = 1.0f; /* bondview.c */

/* What the HUD's drawing asks of the game, as fixtures: room in the display
 * list and no font loaded, so rectangles are written and no text is. */
struct fontchar *ptrFontBankGothicChars;
struct font *ptrFontBankGothic;
s32 dynGetFreeGfx2(Gfx *gdl) { (void) gdl; return 100000; }
void portTextScale(f32 scale) { (void) scale; }
void textMeasure(s32 *height, s32 *width, char *text, struct fontchar *chars, struct font *font, s32 lineheight) { *height = *width = 0; }
Gfx *microcode_constructor(Gfx *gdl) { return gdl; }
Gfx *textRender(Gfx *gdl, s32 *x, s32 *y, char *text, struct fontchar *chars, struct font *font, u32 colour, s32 width,
                s32 height, u32 yOffset, s32 lineheight) { return gdl; }
s16 viGetX(void) { return 320; }
s16 viGetY(void) { return 240; }
s16 viGetViewLeft(void) { return 0; }
s16 viGetViewWidth(void) { return 320; }

static void testWallhackSettings(void)
{
    const s32 boxes = portOptFind("enemy_boxes"), xray = portOptFind("enemy_xray");
    s32 value = -1;

    assert(boxes >= 0 && portOptCategoryOf(boxes) == PORTOPT_CAT_GAMEPLAY);
    assert(xray >= 0 && portOptCategoryOf(xray) == PORTOPT_CAT_GAMEPLAY);
    assert(strcmp(portOptLabel(boxes), "Enemy Boxes\n") == 0 && strcmp(portOptLabel(xray), "Enemy X-Ray\n") == 0);
    assert(portJoyPortOptionGet("enemy_boxes", &value) && value == PORT_WALLHACK_BOXES_DEFAULT && value == 0);
    assert(portJoyPortOptionGet("enemy_xray", &value) && value == PORT_WALLHACK_XRAY_DEFAULT && value == 0);
    assert(!portWallhackBoxesOn() && !portWallhackXrayOn());
    assert(portJoyPortSetOption("enemy_xray", "1") && portWallhackXrayOn() && !portWallhackBoxesOn());
    assert(portJoyPortOptionSet("enemy_boxes", 7) && portJoyPortOptionGet("enemy_boxes", &value) && value == 1);
    assert(portJoyPortOptionSet("enemy_xray", 0) && portJoyPortOptionSet("enemy_boxes", 0));
    assert(!portWallhackOptionGet("ads_aim_assist", &value) && !portWallhackOptionSet("ads_aim_assist", 1));
}

static void testWallhackRules(void)
{
    const struct PortWallhackBox view = { 0.0f, 320.0f, 0.0f, 240.0f };
    struct PortWallhackExtent extent;
    struct PortWallhackBox box;

    /* Health is what is left of the damage a character can take. */
    assert(portWallhackHealth(0.0f, 4.0f) == 1.0f && portWallhackHealth(1.0f, 4.0f) == 0.75f);
    assert(portWallhackHealth(9.0f, 4.0f) == 0.0f && portWallhackHealth(-1.0f, 4.0f) == 1.0f);
    assert(portWallhackHealth(1.0f, 0.0f) == 1.0f);
    assert(portWallhackMetres(1190.0f) == 12 && portWallhackMetres(40.0f) == 0 && portWallhackMetres(50.0f) == 1);

    /* A drawn figure 40 wide and 180 tall, 1000 ahead and 100 right of the
     * centre: tangents, then a box right of and across the screen's middle. */
    assert(portWallhackExtentDrawn(80.0f, 120.0f, -90.0f, 90.0f, 1000.0f, &extent));
    assert(aimAssistWithin(extent.left, 0.08f, 0.0001f) && aimAssistWithin(extent.top, 0.09f, 0.0001f));
    assert(portWallhackBoxFor(&extent, 160.0f, 120.0f, 200.0f, 200.0f, &view, &box));
    assert(aimAssistWithin(box.left, 176.0f, 0.01f) && aimAssistWithin(box.right, 184.0f, 0.01f));
    assert(aimAssistWithin(box.top, 102.0f, 0.01f) && aimAssistWithin(box.bottom, 138.0f, 0.01f));
    assert(!portWallhackExtentDrawn(80.0f, 120.0f, -90.0f, 90.0f, PORT_WALLHACK_NEAR - 1.0f, &extent));

    /* One the game does not draw: feet and head 1000 ahead, 185 apart, 20
     * each side. Behind the eye, nothing. */
    assert(portWallhackExtentStanding(0.0f, -100.0f, 1000.0f, 0.0f, 85.0f, 1000.0f, 20.0f, &extent));
    assert(aimAssistWithin(extent.left, -0.02f, 0.0001f) && aimAssistWithin(extent.right, 0.02f, 0.0001f));
    assert(aimAssistWithin(extent.bottom, -0.1f, 0.0001f) && aimAssistWithin(extent.top, 0.085f, 0.0001f));
    assert(!portWallhackExtentStanding(0.0f, -100.0f, -500.0f, 0.0f, 85.0f, -500.0f, 20.0f, &extent));
    assert(!portWallhackExtentStanding(0.0f, -100.0f, 1000.0f, 0.0f, 85.0f, 5.0f, 20.0f, &extent));

    /* Far away the box keeps a least size; off the view there is none; one
     * across the view's edge is cut to it. */
    assert(portWallhackExtentDrawn(-1.0f, 1.0f, -5.0f, 5.0f, 30000.0f, &extent));
    assert(portWallhackBoxFor(&extent, 160.0f, 120.0f, 200.0f, 200.0f, &view, &box));
    assert(aimAssistWithin(box.right - box.left, PORT_WALLHACK_MIN_SIZE, 0.001f));
    assert(aimAssistWithin(box.bottom - box.top, PORT_WALLHACK_MIN_SIZE, 0.001f));
    assert(portWallhackExtentDrawn(1900.0f, 1940.0f, -90.0f, 90.0f, 1000.0f, &extent));
    assert(!portWallhackBoxFor(&extent, 160.0f, 120.0f, 200.0f, 200.0f, &view, &box));
    assert(portWallhackExtentDrawn(780.0f, 900.0f, -90.0f, 90.0f, 1000.0f, &extent));
    assert(portWallhackBoxFor(&extent, 160.0f, 120.0f, 200.0f, 200.0f, &view, &box));
    assert(aimAssistWithin(box.left, 316.0f, 0.01f) && box.right == 320.0f);

    /* The health edge: a hairline when nearly dead, thicker with health, 12%
     * of a small box and never more than the cap on a large one. */
    assert(portWallhackHealthEdge(40.0f, 0.0f) == PORT_WALLHACK_STROKE);
    assert(aimAssistWithin(portWallhackHealthEdge(40.0f, 1.0f), 4.8f, 0.001f));
    assert(portWallhackHealthEdge(40.0f, 0.5f) > PORT_WALLHACK_STROKE);
    assert(portWallhackHealthEdge(40.0f, 0.5f) < portWallhackHealthEdge(40.0f, 1.0f));
    assert(portWallhackHealthEdge(200.0f, 1.0f) == PORT_WALLHACK_HEALTH_MAX);
    assert(portWallhackHealthEdge(2.0f, 1.0f) == PORT_WALLHACK_STROKE);
    assert(portWallhackHealthEdge(40.0f, 7.0f) == portWallhackHealthEdge(40.0f, 1.0f));
    assert(portWallhackColor(TRUE) == PORT_WALLHACK_SEEN_COLOR && portWallhackColor(FALSE) == PORT_WALLHACK_HIDDEN_COLOR);
    assert(PORT_WALLHACK_SEEN_COLOR != PORT_WALLHACK_HIDDEN_COLOR);
}

/* Each player's marks are their own, and the boxes draw only with the
 * setting on, marks to draw and the player alive and out of the menu. */
static void testWallhackMarksAndDraw(void)
{
    static Gfx list[2048];
    struct PortWallhackMark mark = { { -0.02f, 0.02f, -0.09f, 0.09f }, 1200.0f, 0.5f, TRUE };
    s32 i;

    selectPlayer(0);
    g_CurrentPlayer->c_screenleft = 0.0f;
    g_CurrentPlayer->c_screentop = 0.0f;
    g_CurrentPlayer->c_halfwidth = 160.0f;
    g_CurrentPlayer->c_halfheight = 120.0f;
    g_CurrentPlayer->c_recipscalex = 200.0f;
    g_CurrentPlayer->c_recipscaley = 200.0f;
    g_CurrentPlayer->mpmenuon = 0;
    g_CurrentPlayer->bonddead = 0;
    portWallhackClearMarks();
    assert(portWallhackDraw(list) == list); /* off, and nothing marked */
    portWallhackAddMark(&mark);
    assert(wallhackCounts[0] == 1 && portWallhackDraw(list) == list); /* still off */
    assert(portJoyPortOptionSet("enemy_boxes", 1));
    assert(portWallhackDraw(list) > list && portWallhackDraw(list) < list + 2048);
    g_CurrentPlayer->bonddead = 1;
    assert(portWallhackDraw(list) == list);
    g_CurrentPlayer->bonddead = 0;
    g_CurrentPlayer->mpmenuon = 1;
    assert(portWallhackDraw(list) == list);
    g_CurrentPlayer->mpmenuon = 0;

    /* A mark behind the view's edge draws nothing; the list is capped. */
    portWallhackClearMarks();
    mark.extent.left = 5.0f;
    mark.extent.right = 5.1f;
    portWallhackAddMark(&mark);
    assert(portWallhackDraw(list) == list);
    for (i = 0; i < PORT_WALLHACK_MAX_MARKS + 8; i++) portWallhackAddMark(&mark);
    assert(wallhackCounts[0] == PORT_WALLHACK_MAX_MARKS);

    /* Player 2 has none of player 1's, and a player number out of range none at all. */
    selectPlayer(1);
    portWallhackClearMarks();
    assert(wallhackCounts[1] == 0 && wallhackCounts[0] == PORT_WALLHACK_MAX_MARKS);
    currentPlayer = 7;
    portWallhackAddMark(&mark);
    portWallhackClearMarks();
    assert(portWallhackDraw(list) == list && wallhackCounts[0] == PORT_WALLHACK_MAX_MARKS);
    selectPlayer(0);
    portWallhackClearMarks();
    assert(portJoyPortOptionSet("enemy_boxes", PORT_WALLHACK_BOXES_DEFAULT));
}

static void testWallhack(void)
{
    testWallhackSettings();
    testWallhackRules();
    testWallhackMarksAndDraw();
    puts("Wallhack checks passed: both settings, health, distance, drawn and standing extents, the box's least size and cut to the view, the health edge, per-player marks, and the gates on drawing.");
}
