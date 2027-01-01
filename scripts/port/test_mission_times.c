/* Exercise packed campaign times through the actual inherited save codec. */
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
extern int strcmp(const char *, const char *);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wimplicit-function-declaration"
#pragma GCC diagnostic ignored "-Wincompatible-pointer-types"
#pragma GCC diagnostic ignored "-Woverflow"
#include "../../src/game/file2.c"
#pragma GCC diagnostic pop
#include "../../port/src/port_mission_times.c"
#include "test_headshots_records.c"   /* FORK-083 */
#include "test_mission_stats.c"       /* FORK-098 */
#include "test_reinforcement_records.c"   /* FORK-115 */

s32 portUnlockAll(void) { return 1; }

/* Upstream 1.1.0's save, midas.sav (FORK-148): off for the stock-save cases, which use the packed
 * codec above, and on in testMidasSave, where file2.c keeps its times here as port_save.c does. */
static s32 midasSave;
static u16 midasTimes[4][SP_LEVEL_MAX][DIFFICULTY_MAX];
s32 portSaveActive(void) { return midasSave; }
s32 portSaveTimeGet(s32 folder, s32 level, s32 diff) { return midasTimes[folder][level][diff]; }
void portSaveTimeSet(s32 folder, s32 level, s32 diff, s32 seconds) { midasTimes[folder][level][diff] = (u16) seconds; }
void osSyncPrintf(const char *fmt, ...)
{
    va_list args; va_start(args, fmt); vfprintf(stderr, fmt, args); va_end(args); abort();
}

static void testRecordedTimes(void)
{
    /* Arrange: distinct packed records for every mission and standard difficulty. */
    s32 mission, difficulty;
    char text[8], expected[8];
    for (mission = SP_LEVEL_DAM; mission < SP_LEVEL_MAX; mission++) {
        for (difficulty = DIFFICULTY_AGENT; difficulty <= DIFFICULTY_00; difficulty++) {
            const s32 seconds = 1 + mission * 47 + difficulty * 31;
            fileSetDifficultyStageTime(&saves[0], mission, difficulty, seconds);
            snprintf(expected, sizeof(expected), "%02d:%02d", seconds / 60, seconds % 60);
            /* Act / Assert: the selected mission/difficulty reads its own record. */
            assert(portMissionBestTimeText(mission, FOLDER1, difficulty, text, sizeof(text)));
            assert(strcmp(text, expected) == 0);
        }
    }
    fileSetDifficultyStageTime(&saves[1], SP_LEVEL_DAM, DIFFICULTY_AGENT, 59);
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER2, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(strcmp(text, "00:59") == 0);
    fileSetDifficultyStageTime(&saves[0], SP_LEVEL_DAM, DIFFICULTY_AGENT, 1022);
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(strcmp(text, "17:02") == 0);
}

static void testUnavailableTimes(void)
{
    /* Arrange: one empty campaign and one time at the save's 1023 s cap. */
    char text[8];
    s32 mission, difficulty;
    fileSetDifficultyStageTime(&saves[0], SP_LEVEL_DAM, DIFFICULTY_SECRET, 1500);
    /* Act / Assert: the cap with no recorded completion is what a harder
     * completion leaves on an easier difficulty, so it reads unplayed
     * (FORK-098; test_mission_stats.c shows a recorded one reading 17:03+);
     * Unlock All and 007 never manufacture a time. */
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_SECRET, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
    for (mission = SP_LEVEL_DAM; mission < SP_LEVEL_MAX; mission++)
        for (difficulty = DIFFICULTY_AGENT; difficulty <= DIFFICULTY_007; difficulty++) {
            assert(!portMissionBestTimeText(mission, FOLDER3, difficulty, text, sizeof(text)));
            assert(strcmp(text, "--:--") == 0);
        }
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_007, text, sizeof(text)));
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER4, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(!portMissionBestTimeText(-1, FOLDER1, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(!portMissionBestTimeText(SP_LEVEL_MAX, FOLDER1, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER_INVALID, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, MAX_FOLDER_COUNT, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, -1, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
}

static void testBoundedOutput(void)
{
    /* Arrange */
    char text[8] = "!";
    /* Act / Assert */
    assert(!portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, text, 0));
    assert(text[0] == '!');
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, text, 1));
    assert(text[0] == '\0');
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, text, 4));
    assert(strcmp(text, "17:") == 0);
}

/* The mission records under midas.sav: a time past the stock cap is a time, and a completion
 * with no time kept has a mark of its own (port_mission_stats.h). */
static void testMidasSave(void)
{
    char text[8];
    PortMissionRun run;
    PortMissionDebriefNote note;
    memset(&run, 0, sizeof(run));
    midasSave = 1;
    /* Arrange / Act / Assert: 20:00 reads as 20:00, with no "+" */
    fileSetDifficultyStageTime(&saves[2], SP_LEVEL_DAM, DIFFICULTY_AGENT, 1200);
    assert(portMissionStatsShownSeconds(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_AGENT) == 1200);
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER3, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(strcmp(text, "20:00") == 0);
    /* exactly the stock cap is a time too */
    fileSetDifficultyStageTime(&saves[2], SP_LEVEL_DAM, DIFFICULTY_SECRET, 1023);
    assert(portMissionBestTimeText(SP_LEVEL_DAM, FOLDER3, DIFFICULTY_SECRET, text, sizeof(text)));
    assert(strcmp(text, "17:03") == 0);
    /* the save keeps up to 59:59, and a run's seconds follow it */
    fileSetDifficultyStageTime(&saves[2], SP_LEVEL_DAM, DIFFICULTY_00, 5000);
    assert(portMissionStatsShownSeconds(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_00) == PORT_SAVE_TIME_MAX);
    assert(portMissionStatsSaveSeconds(1200 * 60) == 1200 && portMissionStatsSaveSeconds(5000 * 60) == PORT_SAVE_TIME_MAX);
    /* the game's "completed, no time", left on an easier difficulty, reads unplayed (FORK-098) */
    fileSetDifficultyStageTime(&saves[2], SP_LEVEL_FACILITY, DIFFICULTY_AGENT, 99999999);
    assert(fileGetSaveStageDifficultyTime(&saves[2], SP_LEVEL_FACILITY, DIFFICULTY_AGENT) == PORT_SAVE_TIME_NONE);
    assert(portMissionStatsShownSeconds(FOLDER3, SP_LEVEL_FACILITY, DIFFICULTY_AGENT) == 0);
    assert(!portMissionBestTimeText(SP_LEVEL_FACILITY, FOLDER3, DIFFICULTY_AGENT, text, sizeof(text)));
    /* a first timed run over that mark is a new best with nothing to measure it against */
    note = portMissionStatsCompare(PORT_MISSION_RECORD_BEST, 600 * 60, PORT_SAVE_TIME_NONE, &run);
    assert(note.newBest && !note.hadPrevious);
    assert(portMissionStatsIsUntimed(PORT_SAVE_TIME_NONE) && !portMissionStatsIsUntimed(PORT_SAVE_TIME_MAX));
    assert(portMissionStatsPrintSeconds(PORT_SAVE_TIME_NONE) == 1023 && portMissionStatsPrintSeconds(1200) == 1200);
    midasSave = 0;
    /* the stock save again: its cap is its mark */
    assert(portMissionStatsIsUntimed(1023) && portMissionStatsSaveSeconds(5000 * 60) == 1023);
}

/* The difficulty page's two layouts (FORK-148): four rows, or six while LTK Difficulties is on. */
static void testDifficultyLayouts(void)
{
    const s32 mission = SP_LEVEL_DAM;
    s32 row, slot, difficulty, record;
    s32 order[6] = { DIFFICULTY_AGENT, DIFFICULTY_SECRET, DIFFICULTY_00, PORT_DIFFICULTY_LTK, PORT_DIFFICULTY_DARK_LTK, DIFFICULTY_007 };
    /* Four rows: Rare's places, and the settings line where it was. */
    g_portDifficultySixRows = 0;
    for (row = DIFFICULTY_AGENT; row <= DIFFICULTY_007; row++) assert(portDifficultyRowY(row) == 180 + row * 30);
    assert(portDifficultyOptionsLineY() == 295);
    assert(!portMissionTimesColumnsHit((f32)TIMES_X, (f32)(portDifficultyRowY(DIFFICULTY_007) + 6), DIFFICULTY_007));
    /* Six rows: in the page's order, evenly spaced, 007 last and the line below it. */
    g_portDifficultySixRows = 1;
    for (slot = 0; slot < 6; slot++) assert(portDifficultyRowY(order[slot]) == 176 + slot * 22);
    assert(portDifficultyOptionsLineY() > portDifficultyRowY(DIFFICULTY_007) + 14);
    for (slot = 0; slot < 6; slot++) {
        const f32 y = (f32)(portDifficultyRowY(order[slot]) + 6);
        const s32 opens = portMissionTimesCellHit((f32)TIMES_X, y, mission, FOLDER1, DIFFICULTY_007, &difficulty, &record);
        /* a time opens its own row's card; the two LTK rows and 007 have none */
        if (order[slot] <= DIFFICULTY_00 && opens) {
            assert(difficulty == order[slot] && record == PORT_MISSION_RECORD_BEST);
        } else {
            assert(!opens && record == -1);
        }
        assert(opens || order[slot] != DIFFICULTY_AGENT);
        assert(portMissionTimesColumnsHit((f32)TIMES_X, y, DIFFICULTY_007) == (order[slot] != DIFFICULTY_007));
    }
    g_portDifficultySixRows = 0;
}

int main(void)
{
    s32 slot;
    for (slot = 0; slot < SAVESLOTMAX; slot++) saves[slot].completion_bitflags = SAVEFLAG_DORESET;
    saves[0].completion_bitflags = FOLDER1;
    saves[1].completion_bitflags = FOLDER2;
    saves[2].completion_bitflags = FOLDER3;
    testRecordedTimes();
    testDifficultyLayouts();   /* while every row has a time */
    testUnavailableTimes();
    testBoundedOutput();
    testHeadshotsRecords();
    testMissionStats();
    testReinforcementRecords();
    testMidasSave();
    puts("Mission best-time checks passed: packed records, folders, sentinel, 007, Unlock All, bounded output, Headshots Only records, mission records and reinforcement records.");
    return 0;
}
