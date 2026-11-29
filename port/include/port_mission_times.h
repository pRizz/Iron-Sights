#ifndef PORT_MISSION_TIMES_H
#define PORT_MISSION_TIMES_H
#include <ultra64.h>

/* Returns true only for a measured record in the selected campaign: a
 * 1023-second cap that a harder completion left on an easier difficulty
 * reads --:-- (FORK-098). */
s32 portMissionBestTimeText(s32 mission, s32 folder, s32 difficulty, char *text, s32 size);
/* cellDifficulty and cellRecord name the highlighted time cell, or -1. */
Gfx *portMissionBestTimesDraw(Gfx *dl, s32 mission, s32 folder, s32 highestDifficulty,
    s32 cellDifficulty, s32 cellRecord);
/* FORK-098: the cursor is over a shown best time (stock or Headshots Only)
 * of an unlocked difficulty; names it. */
s32 portMissionTimesCellHit(f32 cursorX, f32 cursorY, s32 mission, s32 folder, s32 highestDifficulty,
    s32 *difficulty, s32 *record);
/* FORK-098: the cursor is in the difficulty names' band, from the paper's
 * left margin (the page's entry snap puts the cursor at x 106) to the row
 * highlight's right edge, over the unlocked rows. Only there do the stock
 * height bands pick a difficulty. */
s32 portMissionDifficultyNameHit(f32 cursorX, f32 cursorY, s32 highestDifficulty);
/* The right edge of a highlighted difficulty row and of the names' band:
 * the stock time cell's hit area begins there (port_mission_times.c checks
 * it), past the widest cheat badge, CHEAT UNLOCKED, which the stock box's
 * 0xF0 cut through. The time cells have their own boxes (FORK-098). */
#define PORT_MISSION_TIMES_ROW_RIGHT 269
#endif
