/* The fork's own part of the frontend: the state upstream's front.c keeps for the fork's rows and
 * notices, the small paper text its mission pages add, what the browser's touch overlay asks about
 * the screen that is up, and the soak audit's launch. The hooks themselves are in front.c. */
#include <ultra64.h>
#include <bondgame.h>
#include <bondconstants.h>
#include <stdio.h>
#include <fr.h>
#include "bondview.h"
#include "file2.h"
#include "front.h"
#include "textrelated.h"
#include "language.h"
#include "model.h"
#include "menu_internal.h"
#include "port_front_hooks.h"

/* FORK-138: the cursor is on a row whose press opens the system's web
 * browser. The menu that knows says so each frame, before frontDrawCursor,
 * which shows the system's hand pointer there in the reticle's place. */
s32 port_front_over_link = FALSE;
s32 port_filesel_whatsnew_selected = FALSE; /* FORK-117: the What's New notice clicked: menu change at the end of the tick */
/* The Erase prompt's two answers as last drawn (x0 y0 x1 y1, indexed like
 * folder_selected_for_deletion_choice: 0 confirm, 1 cancel), so a pointer
 * press can pick one; valid only once drawn for the folder being asked about. */
s32 port_erase_box[2][4];
s32 port_erase_box_valid = FALSE;
/* Reinforcements (FORK-081): the cursor is on the difficulty page's row */
s32 port_reinforcements_highlight = FALSE;
/* Headshots Only (FORK-083): likewise, on its row */
s32 port_headshots_highlight = FALSE;
/* Mission records (FORK-098): the best-time cell under the cursor, or -1 */
s32 port_record_cell_difficulty = -1;
s32 port_record_cell_record = -1;

/** One line of `scale` text on a page's paper, at (x, y). */
Gfx *portFrontPaperText(Gfx *dl, const char *text, s32 x, s32 y, f32 scale, s32 color)
{
    char line[136];
    snprintf(line, sizeof(line), "%s\n", text);
    portTextScale(scale);
    dl = microcode_constructor(dl);
    dl = frontPrintText(dl, &x, &y, line, ptrFontZurichBoldChars, ptrFontZurichBold, color, viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    return dl;
}

/* A stable footer leaves the filmstrip pictures and their hit areas intact.
 * Both rows sit centered in the paper strip below the grid's film edge. */
Gfx *portFrontMissionCheatSummary(Gfx *dl, s32 mission)
{
    PortMissionCheatInfo info;
    char summary[128];
    char requirement[96];
    const s32 x = 43, y = viGetY()-18;
    if (!portMissionCheatInfo(mission, selected_folder_num, &info)) return dl;
    portMissionCheatSummary(mission, &info, summary, sizeof(summary));
    portMissionCheatRequirement(&info, get_highest_unlocked_difficulty_for_level(mission), requirement, sizeof(requirement));
    dl = portFrontPaperText(dl, summary, x, y, 0.5f, portMissionCheatColor(&info));
    return portFrontPaperText(dl, requirement, x, y+7, 0.5f, 0x000000ff);
}

/* 1 on a screen whose values are set by holding A while the cursor moves
 * (the 007 mode sliders): the browser touch overlay then holds A for as long
 * as a finger rests, instead of tapping it on release. */
s32 portMenuHoldDrag(void)
{
    return current_menu == MENU_007_OPTIONS;
}

/* 1 on a screen driven only by each player's pad, with no cursor to point
 * at its rows (multiplayer Player Options, Health, Teams, the character
 * picker): the touch overlay then shows a D-pad with A, B and Start. */
s32 portMenuPadOnly(void)
{
    return current_menu == MENU_MP_CONTROL_STYLE || current_menu == MENU_MP_HANDICAP
        || current_menu == MENU_MP_TEAMS || current_menu == MENU_MP_CHAR_SELECT;
}

/* 1 while a drop-down list is up and taking input: an Options folder row's,
 * or multiplayer setup's (weapon slot, Load Set, Load Settings, a limit's
 * values). The touch overlay shows its scroll and close buttons only then. */
s32 portMenuPickListOpen(void)
{
    return portSheetListTakesInput() || portWsetListTakesInput();
}

extern s32 portSoakNextStage(void);          /* port_soak.c */
extern void portSoakFrontTick(void);

/* GE_SOAK: launch the soak's next stage with the direct-launch recipe below. */
void portSoakLaunchTick(void)
{
    s32 stage;

    portSoakFrontTick();
    stage = portSoakNextStage();
    if (stage < 0)
    {
        return;
    }
    selected_folder_num = FOLDER1;
    set_selected_difficulty(DIFFICULTY_AGENT);
    set_solo_and_ptr_briefing(stage);
    frontChangeMenu(MENU_RUN_STAGE, TRUE);
}
