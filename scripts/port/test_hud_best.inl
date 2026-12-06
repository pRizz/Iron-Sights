/* Included by test_hud.c: which best time the Mission Timer shows (FORK-115).
 * It is the one the debrief compares the run with: the stage's Relentless
 * level's own record, else the Headshots Only record in that mode, else the
 * stock best. The stores are stubbed; test_mission_times covers them. */
static s32 bestStageLevel, bestStageHeadshots;
static s32 bestHeadshotsSeconds[3][3];
static s32 bestLevelFrames[PORT_MISSION_RECORDS];
static s32 bestLevelAsked = -1;

s32 portReinforcementsStageLevelNow(void) { return bestStageLevel; }
s32 portHeadshotsOnlyStageOn(void) { return bestStageHeadshots; }
s32 portHeadshotsRecordGet(s32 folder, s32 mission, s32 difficulty)
{ return folder == 0 ? bestHeadshotsSeconds[mission][difficulty] : 0; }
s32 portHeadshotsRecordShown(s32 folder, s32 mission, s32 difficulty)
{ return portHeadshotsRecordGet(folder, mission, difficulty) > 0; }
s32 portReinforcementRecordsShownFrames(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record)
{
    (void)mission; (void)difficulty;
    bestLevelAsked = level;
    return folder == 0 ? bestLevelFrames[record] : 0;
}

static void testMissionBestCategory(void)
{
    s32 capped = -1;
    /* Arrange: Dam Secret Agent has a stock best, a Headshots Only record
     * and records at the stage's level; Facility Agent holds the save's cap. */
    bestTimes[0][DIFFICULTY_SECRET] = 123;
    bestTimes[1][DIFFICULTY_AGENT] = 1023;
    completedTimes[1][DIFFICULTY_AGENT] = 1;
    bestHeadshotsSeconds[0][DIFFICULTY_SECRET] = 150;
    bestLevelFrames[PORT_MISSION_RECORD_BEST] = 1023 * 60 + 30;
    bestLevelFrames[PORT_MISSION_RECORD_HEADSHOTS] = 1300 * 60;

    /* Act / Assert: Original, normal: the stock best, and its cap. */
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 123 && !capped);
    assert(portHudMissionBest(LEVELID_FACILITY, DIFFICULTY_AGENT, &capped) == 1023 && capped);
    assert(bestLevelAsked == -1);
    /* Original, Headshots Only: that column's record, none where it has none. */
    bestStageHeadshots = 1;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 150 && !capped);
    assert(portHudMissionBest(LEVELID_FACILITY, DIFFICULTY_AGENT, &capped) == 0 && !capped);
    /* A Relentless level: its own record for the run's mode, in whole
     * seconds and never capped, even at 17:03 or past it. */
    bestStageLevel = PORT_REINFORCEMENTS_RELENTLESS_5X;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 1300 && !capped);
    assert(bestLevelAsked == PORT_REINFORCEMENTS_RELENTLESS_5X);
    bestStageHeadshots = 0;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 1023 && !capped);
    assert(portHudMissionBestSeconds(LEVELID_DAM, DIFFICULTY_SECRET) == 1023);
    /* a level with no record has no best, whatever the stock one */
    bestLevelFrames[PORT_MISSION_RECORD_BEST] = 0;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 0 && !capped);
    /* the retired More level (a stored 1) is not a Relentless one */
    bestStageLevel = PORT_REINFORCEMENTS_RETIRED_MORE;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 123);
    /* 007, another stage and another folder still have none */
    bestStageLevel = PORT_REINFORCEMENTS_RELENTLESS_5X;
    bestLevelFrames[PORT_MISSION_RECORD_BEST] = 600;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_007, &capped) == 0);
    assert(portHudMissionBest(LEVELID_TITLE, DIFFICULTY_AGENT, &capped) == 0);
    selected_folder_num = 1;
    assert(portHudMissionBest(LEVELID_DAM, DIFFICULTY_SECRET, &capped) == 0);

    selected_folder_num = 0;
    bestStageLevel = 0;
    bestTimes[0][DIFFICULTY_SECRET] = 0;
    bestTimes[1][DIFFICULTY_AGENT] = 0;
    completedTimes[1][DIFFICULTY_AGENT] = 0;
}
