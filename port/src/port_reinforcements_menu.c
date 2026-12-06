/* Reinforcements (FORK-081) on each mission's difficulty page: a row under
 * the best times that shows the setting, so it can be raised for any
 * mission without visiting the options. Pointing at it highlights it like a
 * difficulty; the confirm press (A, Start or Z on a pad, Enter, a mouse click
 * or a tap) moves it to the next level, Original after Relentless 10x. It writes
 * the same midas.ini key as Gameplay > Iron Sights > Enemies. */
#include <stdio.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <fr.h>
#include "game/textrelated.h"
#include "game/front.h"
#include "port_reinforcements.h"
#include "port_reinforcements_menu.h"
#include "port_mission_options_line.h"

extern s32 portOptFind(const char *key);
extern void portOptStep(s32 i, s32 dir);
extern const char *portOptValueText(s32 i);

/* Under the best times, just short of a difficulty pitch below the 007 row
 * so its highlight clears the cheat footer below (FORK-083 moved it up from
 * 300 when Headshots Only took the line's left end), ending clear of the
 * dossier's tabs. The line's text size is shared with that row
 * (port_mission_options_line.h). */
#define ROW_RIGHT_X PORT_OPTIONS_LINE_RIGHT_X
#define ROW_Y PORT_OPTIONS_LINE_Y
#define ROW_PAD_X PORT_OPTIONS_LINE_PAD_X
#define ROW_LABEL "Reinforcements: "
#define VALUE_RED 0xA00000FFu   /* the dossier's emphasis red, as the cheat badges */

static void rowText(char *text, s32 size)
{
    const s32 opt = portOptFind("reinforcements");
    const char *value = opt >= 0 ? portOptValueText(opt) : "Original\n";
    snprintf(text, size, ROW_LABEL "%s", value);
}

static s32 rowLeftX(void)
{
    char text[48];
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return ROW_RIGHT_X;
    rowText(text, sizeof(text));
    return ROW_RIGHT_X - portMissionOptionsLineWidth(text);
}

s32 portReinforcementsMenuHit(f32 cursorX, f32 cursorY)
{
    return cursorX >= (f32)(rowLeftX() - ROW_PAD_X) && cursorX < (f32)(ROW_RIGHT_X + ROW_PAD_X)
        && cursorY >= (f32)(ROW_Y - 2) && cursorY < (f32)(ROW_Y + 15);
}

void portReinforcementsMenuStep(void)
{
    const s32 opt = portOptFind("reinforcements");
    if (opt >= 0) portOptStep(opt, 1);
}

Gfx *portReinforcementsMenuDraw(Gfx *dl, s32 highlighted)
{
    const s32 opt = portOptFind("reinforcements");
    const char *value = opt >= 0 ? portOptValueText(opt) : "Original\n";
    /* a level above Original reads in red */
    const u32 valueColor = portReinforcementsSetting() != PORT_REINFORCEMENTS_ORIGINAL ? VALUE_RED : 0x000000ffu;
    s32 x = rowLeftX(), labelX;
    if (!ptrFontZurichBoldChars || !ptrFontZurichBold) return dl;
    if (highlighted)
    {
        /* the same box the difficulty rows get */
        dl = microcode_constructor_related_to_menus(dl, x - ROW_PAD_X, ROW_Y - 2, ROW_RIGHT_X + ROW_PAD_X, ROW_Y + 15, 0x32);
    }
    labelX = x;
    dl = portMissionOptionsLineText(dl, &labelX, ROW_LABEL, 0x000000ffu);
    x += portMissionOptionsLineWidth(ROW_LABEL);
    return portMissionOptionsLineText(dl, &x, value, valueColor);
}
