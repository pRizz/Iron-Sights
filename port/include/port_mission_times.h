#ifndef PORT_MISSION_TIMES_H
#define PORT_MISSION_TIMES_H
#include <ultra64.h>

/* Returns true only for a measured record in the selected campaign: a
 * 1023-second cap that a harder completion left on an easier difficulty
 * reads --:-- (FORK-098). */
s32 portMissionBestTimeText(s32 mission, s32 folder, s32 difficulty, char *text, s32 size);
/* FORK-115: the Reinforcements level whose times the page shows. It is the
 * row's setting, so the page shows the times the next run races: a
 * Relentless level's own records (port_reinforcement_records.h), or at
 * Original the save's best and the Headshots Only records as before. */
s32 portMissionTimesLevel(void);
/* A time cell's text at that level, record PORT_MISSION_RECORD_*: TRUE for
 * a shown time, else "--:--". */
s32 portMissionTimesCellText(s32 mission, s32 folder, s32 difficulty, s32 record, char *text, s32 size);
/* cellDifficulty and cellRecord name the highlighted time cell, or -1. */
Gfx *portMissionBestTimesDraw(Gfx *dl, s32 mission, s32 folder, s32 highestDifficulty,
    s32 cellDifficulty, s32 cellRecord);
/* FORK-098: the cursor is over a shown best time (stock or Headshots Only)
 * of an unlocked difficulty; names it. */
s32 portMissionTimesCellHit(f32 cursorX, f32 cursorY, s32 mission, s32 folder, s32 highestDifficulty,
    s32 *difficulty, s32 *record);
/* FORK-098: the cursor is over the two time columns (x 269 to 393) on the
 * unlocked rows that can hold a time (Agent's cell top to the last unlocked
 * row's cell bottom; 007 has none). Off a shown time that picks nothing, so
 * an empty cell never starts a mission; everywhere else the stock height
 * bands pick a difficulty across the page, Agent above the list and the
 * last unlocked row below it. */
s32 portMissionTimesColumnsHit(f32 cursorX, f32 cursorY, s32 highestDifficulty);
/* The right edge of a highlighted difficulty row:
 * the stock time cell's hit area begins there (port_mission_times.c checks
 * it), past the widest cheat badge, CHEAT UNLOCKED, which the stock box's
 * 0xF0 cut through. The time cells have their own boxes (FORK-098). */
#define PORT_MISSION_TIMES_ROW_RIGHT 269
#endif
