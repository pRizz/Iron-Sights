/* The pop-up that tells the player, once, that the in-game updater moved a Mac's
 * app (FORK-095 UPD-007; the rules and the words are port_update_notice.c's). It is
 * asked for once a launch, at the first frame of the front end that has all of
 * these: the legal screen was drawn, so this start is confirmed and will not be
 * rolled back; no run is in progress, as one writes the state it read at its start
 * back at its end; and the fonts are loaded. It takes no input and holds nothing.
 *
 * Drawn from src/boss.c over every screen but the console, with the HUD's panel and
 * label: two rectangles and at most 1 + LINES lines of text, and nothing at all
 * while nothing is shown. Off a Mac no state names a move, so it is never shown.
 * Game thread only. */
#include <stdio.h>
#include <string.h>
#include <ultra64.h>
#include <bondtypes.h>
#include "fr.h"
#include "game/lv.h" /* g_GlobalTimerDelta */

#include "port_hud.h"
#include "port_mission_clock.h"
#include "port_update.h"
#include "port_update_app.h"
#include "port_update_files.h"
#include "port_update_notice.h"
#include "port_update_run.h"

Gfx *portUpdateNoticeRender(Gfx *g); /* src/boss.c's hook */

/* In the look of the achievements' cards (port_ra_game.c), and in their column:
 * MARGIN from the view's right edge, and TOP under its top, which is the row under
 * the Suspend Points notice. The text is larger than theirs, as the menus' view is
 * 440 units wide and a mission's 320; on the legal screen the longest body then
 * ends above the copyright lines. */
#define WIDTH 312
#define MARGIN 8
#define TOP 24
#define INSET 7         /* the text, from the panel's left edge */
#define HEADING_SCALE 0.8f
#define TEXT_SCALE 0.75f
#define TEXT_Y 16
#define TEXT_PITCH 11
#define LINES 6
#define MEASURED 60     /* portHudLabelSize measures 62 characters at most */
#define PANEL 0x10171a00u
#define ACCENT 0xb8de8600u
#define TEXT 0xf2ffdc00u

static int sLegalScreen;     /* it was drawn in this launch */
static int sAsked;
static float sTime = -1.0f;  /* of the pop-up's, in 60ths of a second of drawn frames; -1 with none */
static char sBody[256];
static char sText[sizeof(sBody)];  /* the body cut into sLine, for a panel with sRoom */
static const char *sLine[LINES];
static int sLines;
static s32 sRoom;

/* ---- asking for it -------------------------------------------------------- */

static int fontsLoaded(void)
{
    s32 width, height;

    portHudLabelSize("A", TEXT_SCALE, &width, &height);
    return width > 0;
}

/* Records that the player is told of the place in the state: 0 when it cannot be,
 * and then the next start tells again. Under the lock, as another copy of the game
 * may be writing the same file, and then it cannot be. */
static int recordTold(const struct PortUpdatePaths *paths, const char *place)
{
    struct PortUpdateState state;
    int written;

    if (!portUpdateLock(paths->lock)) {
        return 0;
    }
    portUpdateStateRead(paths->state, &state);
    snprintf(state.move_told, sizeof(state.move_told), "%s", place);
    written = portUpdateStateWrite(paths->state, &state);
    portUpdateUnlock();
    return written;
}

static void ask(void)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    const struct PortUpdateState *state = portUpdateUiState();
    const char *runsFrom = portUpdateUiRunsFrom();
    struct PortUpdatePaths paths;

    if (env == NULL || env->bundle == NULL || runsFrom == NULL || !portUpdatePaths(env, &paths) ||
        !portUpdateNoticeOwed(state->moved_to, state->move_told, env->bundle)) {
        return;
    }
    if (portUpdateExists(paths.journal)) {
        return;  /* it could not be ended: this start may still be rolled back */
    }
    if (!recordTold(&paths, state->moved_to)) {
        portUpdateAppNote("the state in %s was not written: the next start tells of the move again", paths.state);
    }
    portUpdateNoticeBody(sBody, sizeof(sBody), portUpdateNoticePlace(runsFrom),
                         portUpdateNoticeOldDeletable(state->moved_from));
    portUpdateAppNote("told the player of the move to %s", state->moved_to);
    sTime = 0.0f;
}

void portUpdateNoticeLegalScreen(void)
{
    sLegalScreen = 1;
}

void portUpdateNoticeFrame(void)
{
    if (sAsked || !sLegalScreen || !portUpdateUiInFrontEnd() || portUpdateUiBusy() || !fontsLoaded()) {
        return;
    }
    sAsked = 1;
    ask();
}

/* ---- drawing it ----------------------------------------------------------- */

static int measure(const char *line)
{
    s32 width, height;

    if (strlen((const unsigned char *) line) > MEASURED) {
        return 0x7fff;
    }
    portHudLabelSize(line, TEXT_SCALE, &width, &height);
    return width;
}

/* Once for each width of the panel, not each frame. */
static void layOut(s32 room)
{
    if (room == sRoom) {
        return;
    }
    sRoom = room;
    snprintf(sText, sizeof(sText), "%s", sBody);
    sLines = portUpdateNoticeWrap(sText, room, measure, sLine, LINES);
}

static Gfx *drawCard(Gfx *g, s32 x, s32 y, s32 width, u32 alpha)
{
    const s32 left = x + INSET, room = width - INSET - 5;
    s32 height, i;

    layOut(room);
    height = TEXT_Y + TEXT_PITCH * sLines + 2;
    /* The achievements' column (FORK-136), drawn after this one, starts under it. */
    portHudReserveTopWide(y + height);
    /* Opaque, unlike theirs: the legal screen's first line is behind the heading. */
    g = portHudPanel(g, x, y, width, height, PANEL | alpha);
    g = portHudPanel(g, x, y, 2, height, ACCENT | alpha);
    g = portHudLabel(g, portUpdateNoticeHeading(), left, y + 3, HEADING_SCALE, ACCENT | alpha, room);
    for (i = 0; i < sLines; i++) {
        g = portHudLabel(g, sLine[i], left, y + TEXT_Y + TEXT_PITCH * i, TEXT_SCALE, TEXT | alpha, room);
    }
    return g;
}

Gfx *portUpdateNoticeRender(Gfx *g)
{
    s32 available, width;
    int alpha;

    if (sTime < 0.0f || !portUpdateUiInFrontEnd() || !fontsLoaded()) {
        return g;
    }
    alpha = portUpdateNoticeAlpha((int) sTime);
    /* By the tick's own length: file select runs at the display's rate, not at 60. */
    sTime = portUpdateNoticeAdvance(sTime, g_GlobalTimerDelta);
    available = viGetViewWidth() - 2 * MARGIN;
    width = available < WIDTH ? available : WIDTH;
    if (alpha == 0 || width <= 32) {
        return g;
    }
    return drawCard(g, viGetViewLeft() + viGetViewWidth() - width - MARGIN, viGetViewTop() + TOP, width, (u32) alpha);
}
