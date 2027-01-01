/* The line of fork settings under the difficulty rows of each mission's
 * difficulty page: Headshots Only (FORK-083) from the left margin and
 * Reinforcements (FORK-081) ending at the right.
 *
 * Both rows draw at one text size. It is worked out from the widest text
 * each row can show, so the line fits in every text style and does not
 * change size as a setting is stepped: "Reinforcements: Relentless 10x"
 * at full size ran into "Headshots Only: ON". */
#ifndef PORT_MISSION_OPTIONS_LINE_H
#define PORT_MISSION_OPTIONS_LINE_H

#include <ultra64.h>
#include "port_difficulty_rows.h"

/* From the "DIFFICULTY:" heading's x to just short of the dossier's tabs,
 * under the 007 row and clear of the cheat footer below. */
#define PORT_OPTIONS_LINE_LEFT_X 55
#define PORT_OPTIONS_LINE_RIGHT_X 370
#define PORT_OPTIONS_LINE_Y portDifficultyOptionsLineY()
#define PORT_OPTIONS_LINE_PAD_X 4   /* a row's highlight box past its text */
#define PORT_OPTIONS_LINE_GAP 8     /* kept between the two highlight boxes */

/* The widest text of each row. */
#define PORT_OPTIONS_LINE_LEFT_WIDEST "Headshots Only: OFF\n"
#define PORT_OPTIONS_LINE_RIGHT_WIDEST "Reinforcements: Relentless 10x\n"

/* The text size at which rows of these full-size widths fit the line with
 * their boxes and the gap: 1 when they fit as they are. */
static inline f32 portMissionOptionsLineFit(s32 leftWidest, s32 rightWidest)
{
    const s32 room = PORT_OPTIONS_LINE_RIGHT_X - PORT_OPTIONS_LINE_LEFT_X
        - 2 * PORT_OPTIONS_LINE_PAD_X - PORT_OPTIONS_LINE_GAP;
    const s32 need = leftWidest + rightWidest;
    if (need <= room) return 1.0f;
    return (f32)room / (f32)need;
}

/* The line's text size in the current text style. */
f32 portMissionOptionsLineScale(void);
/* A row's width at that size. */
s32 portMissionOptionsLineWidth(const char *text);
/* Draws text at that size from x at the line's y; returns the display list. */
Gfx *portMissionOptionsLineText(Gfx *dl, s32 *x, const char *text, u32 color);

#endif
