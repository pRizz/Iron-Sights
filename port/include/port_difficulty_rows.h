/* Where a mission's difficulty page draws its rows, for the fork's parts of
 * that page: the best times, the cheat badge and the line of settings under
 * the list (FORK-083, FORK-098).
 *
 * The page has two layouts. Four rows, Rare's, 30 apart. Or, while LTK
 * Difficulties (upstream 1.1.0's difficulty_presets) is on and 007 is
 * unlocked, six rows, 22 apart, with 007 last. front.c lays its own rows out
 * (portDiffRowY) and says which layout is up before anything here is used;
 * it checks that the two agree. */
#ifndef PORT_DIFFICULTY_ROWS_H
#define PORT_DIFFICULTY_ROWS_H

#include <ultra64.h>
#include <bondconstants.h>

/* The two rows LTK Difficulties adds, numbered as front.c numbers them. */
#define PORT_DIFFICULTY_LTK (DIFFICULTY_007 + 1)
#define PORT_DIFFICULTY_DARK_LTK (DIFFICULTY_007 + 2)

#define PORT_DIFFICULTY_ROW_Y0 180
#define PORT_DIFFICULTY_ROW_PITCH 30
#define PORT_DIFFICULTY_SIX_Y0 176
#define PORT_DIFFICULTY_SIX_PITCH 22

extern s32 g_portDifficultySixRows;   /* port_mission_times.c */

static inline s32 portDifficultyRowPitch(void)
{
    return g_portDifficultySixRows ? PORT_DIFFICULTY_SIX_PITCH : PORT_DIFFICULTY_ROW_PITCH;
}

/* The text line of a row: a difficulty, or one of the two added rows. */
static inline s32 portDifficultyRowY(s32 row)
{
    s32 slot = row;
    if (!g_portDifficultySixRows) return PORT_DIFFICULTY_ROW_Y0 + row * PORT_DIFFICULTY_ROW_PITCH;
    if (row == DIFFICULTY_007) slot = PORT_DIFFICULTY_DARK_LTK;
    else if (row > DIFFICULTY_007) slot = row - 1;
    return PORT_DIFFICULTY_SIX_Y0 + slot * PORT_DIFFICULTY_SIX_PITCH;
}

/* The line of settings under the list: clear of the last row's highlight. */
static inline s32 portDifficultyOptionsLineY(void)
{
    return g_portDifficultySixRows ? 304 : 295;
}

#endif
