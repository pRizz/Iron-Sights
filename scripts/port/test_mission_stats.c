/* Included by test_mission_times.c after test_headshots_records.c: the mission
 * records (FORK-098) with the inherited save codec. Implied completions (the
 * cap a harder difficulty leaves on easier ones) against recorded ones, the
 * run kept behind each best time, the debrief's comparison, the counts, the
 * Data/Saves/missionstats.ini round trip with unknown and short lines,
 * the ending health and armor a run keeps, folder erase and copy, and the difficulty page's time cells and names. */
#include "../../port/src/port_mission_stats.c"

static PortMissionRun statsRun(s32 frames, s32 kills, s32 headshotsOnly)
{
    PortMissionRun run;
    memset(&run, 0, sizeof(run));
    run.frames = frames;
    run.kills = kills;
    run.shots = 40;
    run.head = 5; run.body = 10; run.limb = 3; run.other = 2; run.hits = 21;
    run.weaponRight = 6; run.weaponLeft = 6;
    run.reinforcements = 1;
    run.headshotsOnly = headshotsOnly;
    run.date = 20261128;
    run.health = 625; run.armor = 500;
    return run;
}

static void statsReload(void)
{
    statsLoaded = FALSE;
}

/* What the game does for a completed run: the stage end counts it, the
 * save writes the stock time (and the headshot record), then the record. */
static PortMissionDebriefNote statsComplete(s32 mission, s32 difficulty, const PortMissionRun *run)
{
    const s32 previous = run->headshotsOnly ? portHeadshotsRecordGet(FOLDER1, mission, difficulty)
                                            : portMissionStatsShownSeconds(FOLDER1, mission, difficulty);
    portMissionStatsRunEnded(FOLDER1, mission, difficulty, run, FALSE);
    fileCheckSaveStageDifficultyTime(&saves[0], mission, difficulty, run->frames / 60);
    if (run->headshotsOnly) portHeadshotsMissionComplete(FOLDER1, mission, difficulty, run->frames / 60);
    return portMissionStatsRunCompleted(FOLDER1, mission, difficulty, run, previous);
}

/* A harder completion's fill (file2.c fileUnlockStageInFolderAtDifficulty's loop). */
static void statsFillEasier(s32 mission, s32 difficulty)
{
    s32 i;
    for (i = difficulty - 1; i >= DIFFICULTY_AGENT; i--)
        fileCheckSaveStageDifficultyTime(&saves[0], mission, i, 99999999);
}

static void testImpliedCompletions(void)
{
    char text[8];
    PortMissionRun run = statsRun(100 * 60, 12, FALSE);
    /* A 00 Agent completion fills Agent and Secret Agent with the cap. */
    statsComplete(SP_LEVEL_SILO, DIFFICULTY_00, &run);
    statsFillEasier(SP_LEVEL_SILO, DIFFICULTY_00);
    assert(fileGetSaveStageDifficultyTime(&saves[0], SP_LEVEL_SILO, DIFFICULTY_AGENT) == 1023);
    assert(portMissionBestTimeText(SP_LEVEL_SILO, FOLDER1, DIFFICULTY_00, text, sizeof(text)));
    assert(strcmp(text, "01:40") == 0);
    assert(!portMissionBestTimeText(SP_LEVEL_SILO, FOLDER1, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(strcmp(text, "--:--") == 0);
    assert(!portMissionBestTimeText(SP_LEVEL_SILO, FOLDER1, DIFFICULTY_SECRET, text, sizeof(text)));
    assert(portMissionStatsShownSeconds(FOLDER1, SP_LEVEL_SILO, DIFFICULTY_SECRET) == 0);
    /* The stock completion status is untouched: the fill still unlocks. */
    assert(fileGetSaveStageCompletedForDifficulty(&saves[0], SP_LEVEL_SILO, DIFFICULTY_AGENT));

    /* A real completion slower than the cap is recorded: 17:03+. */
    run = statsRun(1100 * 60, 3, FALSE);
    statsComplete(SP_LEVEL_SILO, DIFFICULTY_AGENT, &run);
    assert(portMissionBestTimeText(SP_LEVEL_SILO, FOLDER1, DIFFICULTY_AGENT, text, sizeof(text)));
    assert(strcmp(text, "17:03+") == 0);
    assert(portMissionStatsRecordBacksShown(FOLDER1, SP_LEVEL_SILO, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST));
    assert(portMissionStatsRecord(FOLDER1, SP_LEVEL_SILO, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST)->frames == 1100 * 60);
    /* A faster run on Secret Agent replaces its implied cap. */
    run = statsRun(200 * 60, 3, FALSE);
    statsComplete(SP_LEVEL_SILO, DIFFICULTY_SECRET, &run);
    assert(portMissionBestTimeText(SP_LEVEL_SILO, FOLDER1, DIFFICULTY_SECRET, text, sizeof(text)));
    assert(strcmp(text, "03:20") == 0);
}

static void testKeptRuns(void)
{
    PortMissionRun run = statsRun(95 * 60 + 30, 20, FALSE);
    PortMissionDebriefNote note;
    const PortMissionRun *kept;

    /* The first completion: a new best with nothing to compare. */
    note = statsComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.valid && note.newBest && !note.hadPrevious && note.record == PORT_MISSION_RECORD_BEST);
    kept = portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 95 * 60 + 30 && kept->kills == 20 && kept->weaponRight == 6 && kept->date == 20261128);
    assert(portMissionStatsRunHasVitals(kept) && kept->health == 625 && kept->armor == 500);

    /* The same second, 0.25 s faster: the save keeps 95 s, the record the
     * run, with the health and armor it ended with. */
    run = statsRun(95 * 60 + 15, 21, FALSE);
    run.health = 1000; run.armor = 0;
    note = statsComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(note.newBest && note.hadPrevious && !note.deltaWhole && note.deltaFrames == -15);
    assert(kept->frames == 95 * 60 + 15 && kept->kills == 21 && kept->health == 1000 && kept->armor == 0);

    /* Slower: no record, the debrief says how far off. */
    run = statsRun(99 * 60, 22, FALSE);
    note = statsComplete(SP_LEVEL_DAM, DIFFICULTY_AGENT, &run);
    assert(!note.newBest && note.deltaFrames == 99 * 60 - (95 * 60 + 15));
    assert(kept->frames == 95 * 60 + 15 && kept->health == 1000);

    /* A best set before the records: compared in whole seconds, and a
     * slower run never becomes the record behind it. */
    fileSetDifficultyStageTime(&saves[0], SP_LEVEL_FACILITY, DIFFICULTY_SECRET, 90);
    run = statsRun(100 * 60, 9, FALSE);
    note = statsComplete(SP_LEVEL_FACILITY, DIFFICULTY_SECRET, &run);
    assert(!note.newBest && note.deltaWhole && note.deltaFrames == 10 * 60);
    assert(!portMissionStatsRecordBacksShown(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_RECORD_BEST));
    run = statsRun(80 * 60 + 40, 9, FALSE);
    note = statsComplete(SP_LEVEL_FACILITY, DIFFICULTY_SECRET, &run);
    assert(note.newBest && note.deltaWhole && note.deltaFrames == -10 * 60);
    assert(portMissionStatsRecordBacksShown(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_RECORD_BEST));

    /* A Headshots Only run backs both columns when it is the fastest. */
    portHeadshotsOnlyOptionSet("headshots_only", 1);
    portHeadshotsOnlyBeginStage(TRUE, FALSE);
    run = statsRun(70 * 60, 15, TRUE);
    note = statsComplete(SP_LEVEL_FACILITY, DIFFICULTY_SECRET, &run);
    assert(note.record == PORT_MISSION_RECORD_HEADSHOTS && note.newBest && !note.hadPrevious);
    assert(portMissionStatsRecordBacksShown(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_RECORD_HEADSHOTS));
    assert(portMissionStatsRecordBacksShown(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_RECORD_BEST));
    assert(portMissionStatsRecord(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_RECORD_BEST)->headshotsOnly);
    portHeadshotsOnlyOptionSet("headshots_only", 0);
    portHeadshotsOnlyBeginStage(TRUE, FALSE);
}

static void testCounts(void)
{
    const PortMissionCounts *normal = portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, PORT_MISSION_MODE_NORMAL);
    const PortMissionRun failed = statsRun(30 * 60, 4, FALSE);
    /* three completed Dam Agent runs so far */
    assert(normal->attempts == 3 && normal->completions == 3 && normal->deaths == 0 && normal->kills == 63);
    portMissionStatsRunEnded(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, &failed, TRUE);
    assert(normal->attempts == 4 && normal->completions == 3 && normal->deaths == 1 && normal->kills == 67);
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_FACILITY, DIFFICULTY_SECRET, PORT_MISSION_MODE_HEADSHOTS)->completions == 1);
    /* out of range reads empty */
    assert(portMissionStatsCounts(FOLDER4 + 1, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 0);
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_007, 0)->attempts == 0);
    assert(portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, 2)->frames == 0);
}

static void testRoundTrip(void)
{
    FILE *f = fopen(portRootPath("Data/Saves/missionstats.ini"), "a");
    const PortMissionRun *kept;
    assert(f != NULL);
    /* unknown folders, difficulties and kinds, a malformed list, a record
     * with no time, a short record (missing fields read 0), a long one
     * (extra fields ignored) and a whole record of the 13 fields written
     * before the ending health and armor were kept */
    fputs("f9_m00_d0_count0=1,1,1,1\nf1_m00_d3_count0=1,1,1,1\nf1_m00_d0_extra=5\n"
          "f1_m03_d0_count0=1,x\nf1_m04_d0_best=0,1,2\njunk\n"
          "f1_m05_d1_best=600,7\nf1_m06_d2_hs=660,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16\n"
          "f1_m07_d0_best=700,1,2,3,4,5,6,7,8,9,10,0,20261128\n", f);
    fclose(f);
    statsReload();
    kept = portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 95 * 60 + 15 && kept->kills == 21 && kept->shots == 40 && kept->hits == 21
        && kept->reinforcements == 1 && kept->date == 20261128);
    assert(portMissionStatsRunHasVitals(kept) && kept->health == 1000 && kept->armor == 0);
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 4);
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM + 3, DIFFICULTY_AGENT, 0)->attempts == 0);
    assert(portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM + 4, DIFFICULTY_AGENT, 0)->frames == 0);
    kept = portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM + 5, DIFFICULTY_SECRET, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 600 && kept->kills == 7 && kept->shots == 0 && kept->date == 0);
    assert(!portMissionStatsRunHasVitals(kept));
    kept = portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM + 6, DIFFICULTY_00, PORT_MISSION_RECORD_HEADSHOTS);
    assert(kept->frames == 660 && kept->date == 12 && kept->health == 13 && kept->armor == 14);
    kept = portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM + 7, DIFFICULTY_AGENT, PORT_MISSION_RECORD_BEST);
    assert(kept->frames == 700 && kept->date == 20261128 && !portMissionStatsRunHasVitals(kept) && kept->armor == 0);
    assert(portMissionStatsRecord(FOLDER1, SP_LEVEL_DAM + 6, DIFFICULTY_00, PORT_MISSION_RECORD_BEST)->frames == 0);
    /* the recorded 17:03+ completion survives the reload */
    assert(portMissionStatsShownSeconds(FOLDER1, SP_LEVEL_SILO, DIFFICULTY_AGENT) == 1023);
}

/* Bond's bars in a run's units and the percent shown for them. */
static void testVitals(void)
{
    assert(portMissionStatsVitalUnits(1.0f) == 1000 && portMissionStatsVitalUnits(2.5f) == 1000);
    assert(portMissionStatsVitalUnits(0.0f) == 0 && portMissionStatsVitalUnits(-0.25f) == 0);
    assert(portMissionStatsVitalUnits(0.625f) == 625 && portMissionStatsVitalUnits(0.125f) == 125);
    /* any health left is kept apart from none, and a hurt Bond from a whole one */
    assert(portMissionStatsVitalUnits(0.0001f) == 1 && portMissionStatsVitalUnits(0.9999f) == 999);
    assert(portMissionStatsVitalPercent(1000) == 100 && portMissionStatsVitalPercent(0) == 0);
    assert(portMissionStatsVitalPercent(625) == 63 && portMissionStatsVitalPercent(124) == 12);
    assert(portMissionStatsVitalPercent(1) == 1 && portMissionStatsVitalPercent(4) == 1);
    assert(portMissionStatsVitalPercent(995) == 99 && portMissionStatsVitalPercent(999) == 99);
    assert(portMissionStatsVitalPercent(-3) == 0 && portMissionStatsVitalPercent(1200) == 100);
}

static void testFolders(void)
{
    portMissionStatsFolderCopied(FOLDER1, FOLDER2);
    assert(portMissionStatsCounts(FOLDER2, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 4);
    portMissionStatsFolderErased(FOLDER1);
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 0);
    assert(!portMissionStatsCompleted(FOLDER1, SP_LEVEL_SILO, DIFFICULTY_AGENT));
    statsReload();
    assert(portMissionStatsCounts(FOLDER1, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 0);
    assert(portMissionStatsCounts(FOLDER2, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->attempts == 4);
    assert(portMissionStatsRecord(FOLDER2, SP_LEVEL_DAM, DIFFICULTY_AGENT, 0)->frames == 95 * 60 + 15);
}

static void testPageTargets(void)
{
    s32 difficulty, record;
    /* Folder 2 holds Dam's records now; give the save Dam Agent's time. */
    headshotsClearSave(&saves[1]);
    fileSetDifficultyStageTime(&saves[1], SP_LEVEL_DAM, DIFFICULTY_AGENT, 95);
    /* the stock time cell of Agent's row */
    assert(portMissionTimesCellHit(300.0f, 186.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_00, &difficulty, &record));
    assert(difficulty == DIFFICULTY_AGENT && record == PORT_MISSION_RECORD_BEST);
    /* an empty cell, the headshot column without a record, 007's row */
    assert(!portMissionTimesCellHit(300.0f, 216.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_00, &difficulty, &record));
    assert(difficulty == -1);
    assert(!portMissionTimesCellHit(362.0f, 186.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_00, &difficulty, &record));
    assert(!portMissionTimesCellHit(300.0f, 276.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_007, &difficulty, &record));
    /* a locked row */
    fileSetDifficultyStageTime(&saves[1], SP_LEVEL_DAM, DIFFICULTY_SECRET, 120);
    assert(!portMissionTimesCellHit(300.0f, 216.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_AGENT, &difficulty, &record));
    assert(portMissionTimesCellHit(300.0f, 216.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_SECRET, &difficulty, &record));
    assert(difficulty == DIFFICULTY_SECRET);

    /* The time columns (x 269 to 393) over the rows that can hold a time pick
     * nothing off a shown time; everything else keeps the stock height bands
     * across the page (Agent above the list, the last unlocked row below). */
    assert(!portMissionTimesColumnsHit(268.5f, 186.0f, DIFFICULTY_00));
    assert(portMissionTimesColumnsHit(269.0f, 186.0f, DIFFICULTY_00));
    assert(portMissionTimesCellHit(269.0f, 186.0f, SP_LEVEL_DAM, FOLDER2, DIFFICULTY_00, &difficulty, &record));
    assert(portMissionTimesColumnsHit(392.5f, 186.0f, DIFFICULTY_00));
    assert(!portMissionTimesColumnsHit(393.0f, 186.0f, DIFFICULTY_00));
    /* the cell tops and bottoms: Agent's from y 174, the last timed row's to
     * its cell's bottom (Secret's 232, 00's 262) */
    assert(!portMissionTimesColumnsHit(300.0f, 173.5f, DIFFICULTY_00));
    assert(portMissionTimesColumnsHit(300.0f, 174.0f, DIFFICULTY_00));
    assert(portMissionTimesColumnsHit(300.0f, 216.0f, DIFFICULTY_00));   /* an empty --:-- */
    assert(portMissionTimesColumnsHit(362.0f, 231.5f, DIFFICULTY_SECRET));
    assert(!portMissionTimesColumnsHit(362.0f, 232.0f, DIFFICULTY_SECRET));
    assert(portMissionTimesColumnsHit(300.0f, 261.5f, DIFFICULTY_00));
    assert(!portMissionTimesColumnsHit(300.0f, 262.0f, DIFFICULTY_00));
    /* 007 has no times: its row and below stay its band */
    assert(!portMissionTimesColumnsHit(300.0f, 276.0f, DIFFICULTY_007));
    assert(!portMissionTimesColumnsHit(300.0f, 262.0f, DIFFICULTY_007));
    /* Agent alone: only its own cells */
    assert(!portMissionTimesColumnsHit(300.0f, 202.0f, DIFFICULTY_AGENT));
    /* the names and margins never */
    assert(!portMissionTimesColumnsHit(106.0f, 186.0f, DIFFICULTY_00));
    assert(!portMissionTimesColumnsHit(30.0f, 216.0f, DIFFICULTY_00));
    headshotsClearSave(&saves[1]);
}

static void testMissionStats(void)
{
    char dir[300];
    snprintf(sHeadshotsRoot, sizeof(sHeadshotsRoot), "/tmp/midas-mission-stats-%d/", (int)getpid());
    snprintf(dir, sizeof(dir), "mkdir -p %sData/Saves && rm -f %sData/Saves/missionstats.ini %sData/Saves/headshots.ini",
        sHeadshotsRoot, sHeadshotsRoot, sHeadshotsRoot);
    assert(system(dir) == 0);
    statsReload();
    headshotsReload();
    headshotsClearSave(&saves[0]);
    headshotsClearSave(&saves[1]);

    testImpliedCompletions();
    testKeptRuns();
    testCounts();
    testRoundTrip();
    testVitals();
    testFolders();
    testPageTargets();

    headshotsClearSave(&saves[0]);
    snprintf(dir, sizeof(dir), "rm -rf %s", sHeadshotsRoot);
    assert(system(dir) == 0);
}
