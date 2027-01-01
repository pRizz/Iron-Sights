/* Campaign records beside the inherited difficulty list and completion marks:
 * the stock best times under a red checkmark heading, then (FORK-083) the
 * Headshots Only records (port_headshots_records.c) under the crosshair mark.
 * Each shown time is its own target (FORK-098): it opens that time's record
 * card (port_mission_record_card.c), while only the difficulty names start
 * the mission. With the Reinforcements row at a Relentless level (FORK-115)
 * both columns show that level's own records; the row below the list names
 * the level, so the columns carry no label of their own. */
#include <stdio.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <fr.h>
#include "game/file2.h"
#include "game/textrelated.h"
#include "game/front.h"
#include "game/image_bank.h"
#include "game/othermodemicrocode.h"
#include "game/bondwalk2.h"
#include "assets/image_externs.h"
#include "port_difficulty_rows.h"
#include "port_mission_times.h"
#include "port_save.h"              /* the LTK rows' own times */
#include "port_mission_stats.h"    /* FORK-098: implied completions */
#include "port_headshots_only.h"   /* FORK-083: the headshot records column */
#include "port_headshots_menu.h"
#include "port_reinforcement_records.h"   /* FORK-115: a level's own times */
#include "port_reinforcements.h"

s32 portMissionBestTimeText(s32 mission, s32 folder, s32 difficulty, char *text, s32 size)
{
    s32 seconds;
    if (size <= 0) return 0;
    snprintf(text, size, "--:--");
    if (mission < SP_LEVEL_DAM || mission >= SP_LEVEL_MAX
        || folder < FOLDER1 || folder >= MAX_FOLDER_COUNT
        || difficulty < DIFFICULTY_AGENT || difficulty > DIFFICULTY_00) return 0;
    /* Zero is unplayed. The save caps times at 1023 s, so 1023 is a
     * completion of 17:03 or slower: "17:03+", as the Mission Timer's BEST.
     * A harder completion leaves the same cap on each easier difficulty
     * without a time; that reads unplayed unless the mission records saw a
     * completion here (FORK-098). */
    seconds = portMissionStatsShownSeconds(folder, mission, difficulty);
    if (seconds <= 0) return 0;
    {   /* UPS-002: the mark follows the save in use (port_mission_stats.h) */
        const s32 shown = portMissionStatsPrintSeconds(seconds);
        snprintf(text, size, "%02d:%02d%s", shown / 60, shown % 60, portMissionStatsIsUntimed(seconds) ? "+" : "");
    }
    return 1;
}

s32 portMissionTimesLevel(void)
{
    const s32 level = portReinforcementsSetting();
    return portReinforcementRecordsLevelIndex(level) >= 0 ? level : PORT_REINFORCEMENTS_ORIGINAL;
}

s32 portMissionTimesCellText(s32 mission, s32 folder, s32 difficulty, s32 record, char *text, s32 size)
{
    const s32 level = portMissionTimesLevel();
    if (level != PORT_REINFORCEMENTS_ORIGINAL)
        return portReinforcementRecordsTimeText(folder, mission, difficulty, level, record, text, size);
    if (record == PORT_MISSION_RECORD_HEADSHOTS)
        return portHeadshotsBestTimeText(folder, mission, difficulty, text, size);
    return portMissionBestTimeText(mission, folder, difficulty, text, size);
}

/* Two time columns between the difficulty names (and cheat-target badges,
 * which end near x 238) and the dossier paper's edge at x 388: the stock
 * records first, then the Headshots Only ones. */
#define TIMES_X 300
#define HEADSHOT_TIMES_X 362
#define HEADING_ICON_Y 149.0f
/* the checkmark's bottom point sits 4.2 units left of its texture's centre;
 * the heading puts that point over the column's centre */
#define CHECK_TIP_OFFSET_X 4.2f
/* reach about 9: the mark spans about the 18-unit square around the
 * checkmark heading */
#define HEADSHOT_HEADING_RING 6.6f
#define MARK_RED 0xB40000FFu   /* the checkmark's red (front.c draws it 0xB4,0,0) */
/* A time cell, from its row's text line: its highlight box (the rows' box
 * height) and its hit area, which meets the next column's and, with six rows,
 * the next row's. */
#define CELL_BOX_HALF 27
#define CELL_HIT_HALF 31
/* the row highlight ends where the stock cell's hit area begins */
_Static_assert(PORT_MISSION_TIMES_ROW_RIGHT == TIMES_X - CELL_HIT_HALF, "row edge meets the time cell");
#define CELL_BOX_TOP (-2)
#define CELL_BOX_BOTTOM 15
#define CELL_HIT_TOP (-6)
#define CELL_HIT_BOTTOM 22
#define CELL_HIT_TOP_SIX (-3)
#define CELL_HIT_BOTTOM_SIX (PORT_DIFFICULTY_SIX_PITCH + CELL_HIT_TOP_SIX)
/* The time columns: the two cells' hit areas side by side, from the stock
 * column's left edge to the Headshots Only column's right edge. */
#define COLUMNS_LEFT (TIMES_X - CELL_HIT_HALF)
#define COLUMNS_RIGHT (HEADSHOT_TIMES_X + CELL_HIT_HALF)
_Static_assert(TIMES_X + CELL_HIT_HALF == HEADSHOT_TIMES_X - CELL_HIT_HALF, "the time cells meet");

s32 g_portDifficultySixRows;

static f32 cellHitTop(s32 row)
{
    return (f32)(portDifficultyRowY(row) + (g_portDifficultySixRows ? CELL_HIT_TOP_SIX : CELL_HIT_TOP));
}

static f32 cellHitBottom(s32 row)
{
    return (f32)(portDifficultyRowY(row) + (g_portDifficultySixRows ? CELL_HIT_BOTTOM_SIX : CELL_HIT_BOTTOM));
}

static Gfx *portMissionTimeLabel(Gfx *dl, char *text, s32 columnCenterX, s32 y)
{
    s32 height, width, x;
    textMeasure(&height, &width, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    x = columnCenterX - width / 2;
    dl = microcode_constructor(dl);
    return frontPrintText(dl, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold,
        0x000000ff, viGetX(), viGetY(), 0, 0);
}

/* The stock completion checkmark as the stock column's heading. The port no
 * longer draws it on each completed row (front.c keeps that for N64): the
 * times say the same. */
static Gfx *portMissionCheckHeading(Gfx *dl, f32 x, f32 y)
{
    struct sImageTableEntry *image = &mainfolderimages[IMAGE_CHECK];
    f32 xypos[2], halfedxy[2];
    xypos[0] = x;
    xypos[1] = y;
    halfedxy[0] = image->width * 0.5f;
    halfedxy[1] = image->height * 0.5f;
    texSelect(&dl, image, 4, 0, 0);
    display_image_at_position(&dl, xypos, halfedxy, image->width, image->height, 0, 0, 1,
        0xB4, 0, 0, 0xFF, image->level > 0, 0);
    return dl;
}

static s32 cellShown(s32 mission, s32 folder, s32 difficulty, s32 record)
{
    char text[8];
    return portMissionTimesCellText(mission, folder, difficulty, record, text, sizeof(text));
}

s32 portMissionTimesCellHit(f32 cursorX, f32 cursorY, s32 mission, s32 folder, s32 highestDifficulty,
    s32 *difficulty, s32 *record)
{
    static const s32 centres[PORT_MISSION_RECORDS] = { TIMES_X, HEADSHOT_TIMES_X };
    s32 row, column;
    *difficulty = -1;
    *record = -1;
    /* 007 is never recorded */
    for (row = DIFFICULTY_AGENT; row <= highestDifficulty && row <= DIFFICULTY_00; row++) {
        if (cursorY < cellHitTop(row) || cursorY >= cellHitBottom(row)) continue;
        for (column = 0; column < PORT_MISSION_RECORDS; column++) {
            if (cursorX < (f32)(centres[column] - CELL_HIT_HALF) || cursorX >= (f32)(centres[column] + CELL_HIT_HALF))
                continue;
            if (!cellShown(mission, folder, row, column)) return FALSE;
            *difficulty = row;
            *record = column;
            return TRUE;
        }
    }
    return FALSE;
}

s32 portMissionTimesColumnsHit(f32 cursorX, f32 cursorY, s32 highestDifficulty)
{
    /* 007 is never recorded: its row keeps its stock band across the page */
    s32 lastTimed = highestDifficulty;
    if (lastTimed < DIFFICULTY_AGENT) lastTimed = DIFFICULTY_AGENT;
    if (lastTimed > DIFFICULTY_00) lastTimed = DIFFICULTY_00;
    /* the LTK rows hold a time too, though it opens no card */
    if (g_portDifficultySixRows) lastTimed = PORT_DIFFICULTY_DARK_LTK;
    return cursorX >= (f32)COLUMNS_LEFT && cursorX < (f32)COLUMNS_RIGHT
        && cursorY >= cellHitTop(DIFFICULTY_AGENT) && cursorY < cellHitBottom(lastTimed);
}

Gfx *portMissionBestTimesDraw(Gfx *dl, s32 mission, s32 folder, s32 highestDifficulty,
    s32 cellDifficulty, s32 cellRecord)
{
    s32 difficulty, rows = highestDifficulty + 1;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return dl;
    if (rows < 1) rows = 1;
    if (rows > DIFFICULTY_MAX) rows = DIFFICULTY_MAX;
    if (cellDifficulty >= DIFFICULTY_AGENT && cellDifficulty < rows && cellRecord >= 0) {
        /* the box the difficulty rows get, under the time */
        const s32 centre = cellRecord == PORT_MISSION_RECORD_HEADSHOTS ? HEADSHOT_TIMES_X : TIMES_X;
        const s32 y = portDifficultyRowY(cellDifficulty);
        dl = microcode_constructor_related_to_menus(dl, centre - CELL_BOX_HALF, y + CELL_BOX_TOP,
            centre + CELL_BOX_HALF, y + CELL_BOX_BOTTOM, 0x32);
    }
    /* the icon headings first: each text label below resets the combiner */
    dl = portMissionCheckHeading(dl, (f32)TIMES_X + CHECK_TIP_OFFSET_X, HEADING_ICON_Y);
    dl = portHeadshotsMarkDraw(dl, (f32)HEADSHOT_TIMES_X, HEADING_ICON_Y, HEADSHOT_HEADING_RING, MARK_RED);
    for (difficulty = DIFFICULTY_AGENT; difficulty < rows; difficulty++) {
        char text[8];
        const s32 y = portDifficultyRowY(difficulty);
        portMissionTimesCellText(mission, folder, difficulty, PORT_MISSION_RECORD_BEST, text, sizeof(text));
        dl = portMissionTimeLabel(dl, text, TIMES_X, y);
        /* 007 is never recorded, so its row reads --:-- in both columns */
        portMissionTimesCellText(mission, folder, difficulty, PORT_MISSION_RECORD_HEADSHOTS, text, sizeof(text));
        dl = portMissionTimeLabel(dl, text, HEADSHOT_TIMES_X, y);
    }
    /* The LTK rows (upstream 1.1.0): each keeps a best time of its own, and
     * like 007 nothing of the fork's (FORK-148). */
    for (difficulty = PORT_DIFFICULTY_LTK; g_portDifficultySixRows && difficulty <= PORT_DIFFICULTY_DARK_LTK; difficulty++) {
        char text[16];
        const s32 y = portDifficultyRowY(difficulty);
        if (!portPresetTimeText(folder, mission, difficulty - PORT_DIFFICULTY_LTK + 1, text, sizeof(text), 0))
            snprintf(text, sizeof(text), "--:--");
        dl = portMissionTimeLabel(dl, text, TIMES_X, y);
        dl = portMissionTimeLabel(dl, "--:--", HEADSHOT_TIMES_X, y);
    }
    return dl;
}
