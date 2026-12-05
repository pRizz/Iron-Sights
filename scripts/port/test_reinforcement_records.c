/* Included by test_mission_times.c after test_mission_stats.c: the
 * reinforcement records (FORK-115) with the inherited save codec. The level
 * rules, the run kept for each level's two columns, the debrief's comparison,
 * the counts, the page's text and time cells at a level, the
 * Data/Saves/reinforcementrecords.ini round trip, the cells filled from
 * mission records made before the store, and folder erase and copy. */
#include "../../port/src/port_reinforcements.c"
#include "../../port/src/port_reinforcement_records.c"

#define LEVEL_R PORT_REINFORCEMENTS_RELENTLESS
#define LEVEL_2X PORT_REINFORCEMENTS_RELENTLESS_2X
#define LEVEL_5X PORT_REINFORCEMENTS_RELENTLESS_5X
#define LEVEL_10X PORT_REINFORCEMENTS_RELENTLESS_10X

static PortMissionRun levelRun(s32 frames, s32 kills, s32 headshotsOnly, s32 level)
{
    PortMissionRun run = statsRun(frames, kills, headshotsOnly);
    run.reinforcements = level;
    return run;
}

static void levelsReload(void)
{
    levelsLoaded = FALSE;
}

static void levelHeadshotsStage(s32 on)
{
    portHeadshotsOnlyOptionSet("headshots_only", on);
    portHeadshotsOnlyBeginStage(TRUE, FALSE);
}

/* What the game does for a completed run (port_mission_stats_game.c): the
 * stage end counts it for its level too, before the save and the stock
 * record, and the level's record follows them. */
static PortMissionDebriefNote levelComplete(s32 mission, s32 difficulty, const PortMissionRun *run)
{
    PortMissionDebriefNote note;
    levelHeadshotsStage(run->headshotsOnly);
    portReinforcementRecordsRunEnded(FOLDER1, mission, difficulty, run, FALSE);
    note = statsComplete(mission, difficulty, run);
    if (portReinforcementRecordsLevelIndex(run->reinforcements) >= 0)
        note = portReinforcementRecordsRunCompleted(FOLDER1, mission, difficulty, run);
    levelHeadshotsStage(FALSE);
    return note;
}

static s32 levelFrames(s32 mission, s32 difficulty, s32 level, s32 record)
{
    return portReinforcementRecordsRecord(FOLDER1, mission, difficulty, level, record)->frames;
}

static void testLevelRules(void)
{
    PortMissionRun kept = levelRun(600, 1, FALSE, LEVEL_R), none;
    PortMissionDebriefNote note;
    memset(&none, 0, sizeof(none));
    /* Only the four Relentless levels have a place: not Original, the
     * retired More or a number no build stores. */
    assert(portReinforcementRecordsLevelIndex(PORT_REINFORCEMENTS_ORIGINAL) == -1);
    assert(portReinforcementRecordsLevelIndex(PORT_REINFORCEMENTS_RETIRED_MORE) == -1);
    assert(portReinforcementRecordsLevelIndex(LEVEL_R) == 0);
    assert(portReinforcementRecordsLevelIndex(LEVEL_10X) == PORT_REINFORCEMENT_RECORD_LEVELS - 1);
    assert(portReinforcementRecordsLevelIndex(PORT_REINFORCEMENTS_MAX + 1) == -1);
    assert(portReinforcementRecordsLevelIndex(-1) == -1);
    /* Only a faster run replaces a kept one. */
    assert(portReinforcementRecordsReplaces(&none, 600));
    assert(portReinforcementRecordsReplaces(&kept, 599));
    assert(!portReinforcementRecordsReplaces(&kept, 600));
    assert(!portReinforcementRecordsReplaces(&none, 0));
    /* The debrief's comparison is always in frames. */
    note = portReinforcementRecordsCompare(PORT_MISSION_RECORD_HEADSHOTS, 500, 0);
    assert(note.valid && note.newBest && !note.hadPrevious && note.deltaFrames == 0
        && note.record == PORT_MISSION_RECORD_HEADSHOTS);
    note = portReinforcementRecordsCompare(PORT_MISSION_RECORD_BEST, 500, 530);
    assert(note.newBest && note.hadPrevious && note.deltaFrames == -30 && !note.deltaWhole);
    note = portReinforcementRecordsCompare(PORT_MISSION_RECORD_BEST, 530, 500);
    assert(!note.newBest && note.hadPrevious && note.deltaFrames == 30);
    /* An older mission record fills its level only while it backs its time. */
    assert(portReinforcementRecordsSeedIndex(&kept, TRUE) == 0);
    assert(portReinforcementRecordsSeedIndex(&kept, FALSE) == -1);
    assert(portReinforcementRecordsSeedIndex(&none, TRUE) == -1);
    kept.reinforcements = PORT_REINFORCEMENTS_RETIRED_MORE;
    assert(portReinforcementRecordsSeedIndex(&kept, TRUE) == -1);
    /* Whole seconds, at least one for a real run. */
    assert(portReinforcementRecordsSeconds(0) == 0);
    assert(portReinforcementRecordsSeconds(30) == 1);
    assert(portReinforcementRecordsSeconds(125 * 60 + 59) == 125);
}

static void testLevelRuns(void)
{
    PortMissionRun run = levelRun(200 * 60 + 30, 40, FALSE, LEVEL_5X);
    PortMissionDebriefNote note;

    /* The first 5x completion: its level's record and no other level's. */
    note = levelComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.valid && note.newBest && !note.hadPrevious && note.record == PORT_MISSION_RECORD_BEST);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 200 * 60 + 30);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS) == 0);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_10X, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_SECRET, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 0);
    /* The stock save still takes it, as any run. */
    assert(portMissionStatsShownSeconds(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT) == 200);

    /* Slower at the same level: the debrief says how far off, in frames. */
    run = levelRun(210 * 60, 41, FALSE, LEVEL_5X);
    note = levelComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(!note.newBest && note.hadPrevious && !note.deltaWhole && note.deltaFrames == 570);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 200 * 60 + 30);

    /* A Headshots Only run, the fastest yet: both columns, compared with
     * the Headshots Only one, which was empty. */
    run = levelRun(190 * 60, 30, TRUE, LEVEL_5X);
    note = levelComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.record == PORT_MISSION_RECORD_HEADSHOTS && note.newBest && !note.hadPrevious);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS) == 190 * 60);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 190 * 60);
    assert(portReinforcementRecordsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST)->headshotsOnly);

    /* A faster normal run takes the any-run column alone. */
    run = levelRun(180 * 60, 50, FALSE, LEVEL_5X);
    note = levelComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.record == PORT_MISSION_RECORD_BEST && note.newBest && note.deltaFrames == -600);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 180 * 60);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS) == 190 * 60);

    /* A faster run at Original touches no level; its note is the stock one. */
    run = levelRun(100 * 60, 9, FALSE, PORT_REINFORCEMENTS_ORIGINAL);
    note = levelComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.valid && note.newBest && note.record == PORT_MISSION_RECORD_BEST);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 180 * 60);
    assert(portMissionStatsShownSeconds(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT) == 100);
    /* An invalid note for a run that has no level. */
    assert(!portReinforcementRecordsRunCompleted(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, &run).valid);
}

static void testLevelCounts(void)
{
    const PortMissionCounts *normal = portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_MODE_NORMAL);
    const PortMissionCounts *headshots = portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_MODE_HEADSHOTS);
    const PortMissionRun died = levelRun(20 * 60, 6, FALSE, LEVEL_5X);
    /* three normal 5x runs and one Headshots Only run so far */
    assert(normal->attempts == 3 && normal->completions == 3 && normal->deaths == 0 && normal->kills == 131);
    assert(headshots->attempts == 1 && headshots->completions == 1 && headshots->kills == 30);
    portReinforcementRecordsRunEnded(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, &died, TRUE);
    assert(normal->attempts == 4 && normal->completions == 3 && normal->deaths == 1 && normal->kills == 137);
    /* the Original run counted for no level; out of range reads empty */
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_R, 0)->attempts == 0);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, PORT_REINFORCEMENTS_ORIGINAL, 0)->attempts == 0);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_007, LEVEL_5X, 0)->attempts == 0);
    assert(portReinforcementRecordsCounts(FOLDER4 + 1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, 0)->attempts == 0);
    assert(portReinforcementRecordsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, 2)->frames == 0);
}

static void testLevelText(void)
{
    char text[8];
    PortMissionRun run;
    /* A level's time, and none for a level, column or difficulty without one. */
    assert(portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "03:00") == 0);
    assert(portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS, text, sizeof(text)));
    assert(strcmp(text, "03:10") == 0);
    assert(!portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_10X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
    assert(!portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_007, LEVEL_5X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(!portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST, text, 0));

    /* Past the save's 17:03 cap the time is still the run's; past the
     * page's mm:ss it reads 99:59+. */
    run = levelRun(1023 * 60 + 30, 5, FALSE, LEVEL_10X);
    levelComplete(SP_LEVEL_FACILITY, DIFFICULTY_SECRET, &run);
    assert(portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, LEVEL_10X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "17:03") == 0);
    run = levelRun(1500 * 60, 5, FALSE, LEVEL_10X);
    levelComplete(SP_LEVEL_FACILITY, DIFFICULTY_00, &run);
    assert(portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_00, LEVEL_10X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "25:00") == 0);
    run = levelRun(7000 * 60, 5, FALSE, LEVEL_2X);
    levelComplete(SP_LEVEL_FACILITY, DIFFICULTY_00, &run);
    assert(portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_00, LEVEL_2X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "99:59+") == 0);

    /* Shown only beside the save's own completion of that difficulty. */
    headshotsClearSave(&saves[0]);   /* a replaced or reset save */
    assert(fileGetSaveStageDifficultyTime(&saves[0], SP_LEVEL_DAM, DIFFICULTY_AGENT) == 0);
    assert(portReinforcementRecordsShownFrames(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 0);
    assert(!portReinforcementRecordsTimeText(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 180 * 60);
    fileSetDifficultyStageTime(&saves[0], SP_LEVEL_DAM, DIFFICULTY_AGENT, 100);
    assert(portReinforcementRecordsShownFrames(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 180 * 60);
}

static void testLevelPage(void)
{
    char text[8];
    s32 difficulty, record;
    /* At Original the page keeps the stock and Headshots Only columns. */
    assert(portMissionTimesLevel() == PORT_REINFORCEMENTS_ORIGINAL);
    assert(portMissionTimesCellText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "01:40") == 0);
    assert(portMissionTimesCellText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, PORT_MISSION_RECORD_HEADSHOTS, text, sizeof(text)));
    assert(strcmp(text, "03:10") == 0);   /* headshots.ini's, from the 5x run */

    /* With the row at a level both columns are that level's. */
    portReinforcementsOptionSet("reinforcements", LEVEL_5X);
    assert(portMissionTimesLevel() == LEVEL_5X);
    assert(portMissionTimesCellText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "03:00") == 0);
    assert(portMissionTimesCellText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, PORT_MISSION_RECORD_HEADSHOTS, text, sizeof(text)));
    assert(strcmp(text, "03:10") == 0);
    assert(portMissionTimesCellHit(300.0f, 186.0f, SP_LEVEL_DAM, FOLDER1, DIFFICULTY_00, &difficulty, &record));
    assert(difficulty == DIFFICULTY_AGENT && record == PORT_MISSION_RECORD_BEST);
    assert(portMissionTimesCellHit(362.0f, 186.0f, SP_LEVEL_DAM, FOLDER1, DIFFICULTY_00, &difficulty, &record));
    assert(record == PORT_MISSION_RECORD_HEADSHOTS);

    /* A level without a record shows none and opens nothing, whatever the
     * stock column holds. */
    portReinforcementsOptionSet("reinforcements", LEVEL_10X);
    assert(!portMissionTimesCellText(SP_LEVEL_DAM, FOLDER1, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
    assert(!portMissionTimesCellHit(300.0f, 186.0f, SP_LEVEL_DAM, FOLDER1, DIFFICULTY_00, &difficulty, &record));
    /* the retired More reads as Relentless when set (FORK-081) */
    portReinforcementsOptionSet("reinforcements", PORT_REINFORCEMENTS_RETIRED_MORE);
    assert(portMissionTimesLevel() == LEVEL_R);
    portReinforcementsOptionSet("reinforcements", PORT_REINFORCEMENTS_ORIGINAL);
}

static void testLevelRoundTrip(void)
{
    FILE *f = fopen(portRootPath("Data/Saves/reinforcementrecords.ini"), "a");
    const PortMissionRun *kept;
    assert(f != NULL);
    /* unknown folders, difficulties, levels (More and one past 10x) and
     * kinds, a record with no time, a short record and a long count */
    fputs("f9_m00_d0_r2_best=600\nf1_m00_d3_r2_best=600\nf1_m00_d0_r1_best=600\nf1_m00_d0_r6_best=600\n"
          "f1_m00_d0_r2_extra=5\nf1_m09_d0_r2_best=0,1,2\njunk\nf1_m00_d0_best=600\n"
          "f1_m07_d1_r3_best=600,7\nf1_m08_d2_r2_count0=2,1,1,9,99\n", f);
    fclose(f);
    levelsReload();
    kept = portReinforcementRecordsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 180 * 60 && kept->kills == 50 && kept->shots == 40 && kept->hits == 21
        && kept->reinforcements == LEVEL_5X && !kept->headshotsOnly && kept->date == 20261128);
    kept = portReinforcementRecordsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS);
    assert(kept->frames == 190 * 60 && kept->headshotsOnly);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_MODE_NORMAL)->attempts == 4);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_MODE_HEADSHOTS)->completions == 1);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_STATUE, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 0);
    kept = portReinforcementRecordsRecord(FOLDER1, SP_LEVEL_SURFACE2, DIFFICULTY_SECRET, LEVEL_2X, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 600 && kept->kills == 7 && kept->shots == 0 && kept->date == 0);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_BUNKER2, DIFFICULTY_00, LEVEL_R, 0)->attempts == 2);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_BUNKER2, DIFFICULTY_00, LEVEL_R, 0)->kills == 9);
    assert(levelFrames(SP_LEVEL_FACILITY, DIFFICULTY_00, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 7000 * 60);
}

static void testLevelSeed(void)
{
    PortMissionRun run;
    /* Arrange: mission records as a build before this store left them. The
     * run behind Runway's best was at 2x; Surface's at the retired More;
     * Bunker's 2x record no longer backs the save's time; Silo's was a
     * Headshots Only run at Relentless. */
    run = levelRun(50 * 60, 8, FALSE, LEVEL_2X);
    statsComplete(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, &run);
    run = levelRun(55 * 60, 8, FALSE, PORT_REINFORCEMENTS_RETIRED_MORE);
    statsComplete(SP_LEVEL_SURFACE1, DIFFICULTY_AGENT, &run);
    run = levelRun(60 * 60, 8, FALSE, LEVEL_2X);
    statsComplete(SP_LEVEL_BUNKER1, DIFFICULTY_AGENT, &run);
    fileSetDifficultyStageTime(&saves[0], SP_LEVEL_BUNKER1, DIFFICULTY_AGENT, 30);
    levelHeadshotsStage(TRUE);
    run = levelRun(65 * 60, 8, TRUE, LEVEL_R);
    statsComplete(SP_LEVEL_SILO, DIFFICULTY_AGENT, &run);
    levelHeadshotsStage(FALSE);
    assert(levelFrames(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 0);

    /* Act: the store loads. */
    levelsReload();

    /* Assert: each record still behind its time fills its own level. */
    assert(levelFrames(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 50 * 60);
    assert(levelFrames(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_HEADSHOTS) == 0);
    assert(levelFrames(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_SURFACE1, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_BUNKER1, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_SILO, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_BEST) == 65 * 60);
    assert(levelFrames(SP_LEVEL_SILO, DIFFICULTY_AGENT, LEVEL_R, PORT_MISSION_RECORD_HEADSHOTS) == 65 * 60);
    /* a cell with its own faster run keeps it */
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 180 * 60);
}

static void testLevelFolders(void)
{
    /* The mission records' hooks carry the levels with the folder. */
    portMissionStatsFolderCopied(FOLDER1, FOLDER3);
    assert(portReinforcementRecordsRecord(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST)->frames == 180 * 60);
    assert(portReinforcementRecordsCounts(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, 0)->attempts == 4);
    portMissionStatsFolderErased(FOLDER1);
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 0);
    assert(portReinforcementRecordsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, 0)->attempts == 0);
    levelsReload();
    assert(levelFrames(SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_BEST) == 0);
    assert(levelFrames(SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST) == 0);
    assert(portReinforcementRecordsRecord(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, PORT_MISSION_RECORD_HEADSHOTS)->frames == 190 * 60);
    assert(portReinforcementRecordsRecord(FOLDER3, SP_LEVEL_RUNWAY, DIFFICULTY_AGENT, LEVEL_2X, PORT_MISSION_RECORD_BEST)->frames == 50 * 60);
    /* copying a folder onto itself and out-of-range folders do nothing */
    portReinforcementRecordsFolderCopied(FOLDER3, FOLDER3);
    portReinforcementRecordsFolderCopied(FOLDER3, FOLDER4 + 1);
    portReinforcementRecordsFolderErased(-1);
    assert(portReinforcementRecordsCounts(FOLDER3, SP_LEVEL_DAM, DIFFICULTY_AGENT, LEVEL_5X, 0)->attempts == 4);
}

static void testReinforcementRecords(void)
{
    char dir[400];
    snprintf(sHeadshotsRoot, sizeof(sHeadshotsRoot), "/tmp/midas-reinforcement-records-%d/", (int)getpid());
    snprintf(dir, sizeof(dir), "mkdir -p %sData/Saves && rm -f %sData/Saves/*.ini", sHeadshotsRoot, sHeadshotsRoot);
    assert(system(dir) == 0);
    statsReload();
    headshotsReload();
    levelsReload();
    headshotsClearSave(&saves[0]);
    headshotsClearSave(&saves[2]);
    portReinforcementsOptionSet("reinforcements", PORT_REINFORCEMENTS_ORIGINAL);

    testLevelRules();
    testLevelRuns();
    testLevelCounts();
    testLevelText();
    testLevelPage();
    testLevelRoundTrip();
    testLevelSeed();
    testLevelFolders();

    headshotsClearSave(&saves[0]);
    headshotsClearSave(&saves[2]);
    snprintf(dir, sizeof(dir), "rm -rf %s", sHeadshotsRoot);
    assert(system(dir) == 0);
}
