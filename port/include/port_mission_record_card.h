/* Mission records (FORK-098): a best time's record card on the difficulty
 * page, and the debrief's note on the run just played. */
#ifndef PORT_MISSION_RECORD_CARD_H
#define PORT_MISSION_RECORD_CARD_H

#include <ultra64.h>

/* The card takes the difficulty list's place while open. Any confirm off
 * the previous tab, or B, closes it (front.c interface_menu08_difficulty). */
void portMissionRecordCardOpen(s32 folder, s32 mission, s32 difficulty, s32 record);
void portMissionRecordCardClose(void);
s32 portMissionRecordCardIsOpen(void);
Gfx *portMissionRecordCardDraw(Gfx *dl);

/* The debrief's note, right-aligned on its STATISTICS heading's line (the
 * heading ends at headingRightX): NEW RECORD and the time gained, or the
 * time short of the best, shrunk to clear the Headshots Only badge. */
Gfx *portMissionRecordDebriefDraw(Gfx *dl, s32 headingRightX, s32 y);

#endif
