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

/* The health and armor a run ended with, as percents of a full bar: on the
 * card when its record holds them, and on the debrief for any solo run. */
#define PORT_MISSION_HEALTH_LABEL "Health:"
#define PORT_MISSION_ARMOR_LABEL "Armor:"
/* The stock debrief's two free rows under Kill total (lineHeight is its
 * line pitch). */
Gfx *portMissionRecordDebriefVitalsDraw(Gfx *dl, s32 lineHeight);
/* The hit map's debrief (FORK-048) stacks its counts in those rows and has
 * no room for two more above the page's foot: there both go on the Accuracy
 * line, right of its value. rightX gets the line's right edge, which the
 * figures keep clear of, or stays as it was when nothing is drawn. */
Gfx *portMissionRecordDebriefVitalsLine(Gfx *dl, s32 *rightX);

#endif
