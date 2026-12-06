/* Reinforcement records (FORK-115): each Relentless level's own best times.
 *
 * The stock save and the Headshots Only records (FORK-083) keep one best
 * time per mission and difficulty whatever the Reinforcements level
 * (FORK-081), so a Relentless run only ever showed where it beat every
 * Original one. This store keeps, per campaign folder, mission, difficulty
 * (Agent to 00 Agent) and level above Original (Relentless, 2x, 5x and 10x),
 * in Data/Saves/reinforcementrecords.ini beside the save:
 * - two records, each the fastest run of its column at that level: any run,
 *   as the stock column counts every run, and Headshots Only runs;
 * - the counts of every run started at that level, per mode.
 *
 * A level is exact: a 10x run counts for 10x alone. A record is the run
 * itself, so its time is the run's frames (hundredths on the record card)
 * with no 1023-second cap. Original keeps the save's best and the Headshots
 * Only records as before, and those still count runs at every level. The
 * retired More level (a stored 1) has no entry: it was easier than
 * Relentless.
 *
 * Runs are recorded under the mission records' rule (FORK-098): solo play
 * outside demo playback, Agent to 00 Agent, no cheats. Harness runs
 * (GE_NOINISAVE or GE_WINDOW) read the file but never write it.
 *
 * It is a file of its own because a build from before FORK-115 rewrites
 * missionstats.ini from the keys it knows, which would drop these. */
#ifndef PORT_REINFORCEMENT_RECORDS_H
#define PORT_REINFORCEMENT_RECORDS_H

#include <ultra64.h>
#include "port_mission_stats.h"
#include "port_reinforcements.h"

/* Relentless, 2x, 5x and 10x */
#define PORT_REINFORCEMENT_RECORD_LEVELS (PORT_REINFORCEMENTS_MAX - PORT_REINFORCEMENTS_RELENTLESS + 1)
/* The page's mm:ss holds no more. */
#define PORT_REINFORCEMENT_RECORD_MOST_SECONDS (99 * 60 + 59)

/* A level's place in the store, -1 for Original, the retired More and a
 * number no build has stored. The level is a run's or the setting's
 * PORT_REINFORCEMENTS_* as it is, never clamped: an old More run is not a
 * Relentless one. */
static inline s32 portReinforcementRecordsLevelIndex(s32 level)
{
    if (level < PORT_REINFORCEMENTS_RELENTLESS || level > PORT_REINFORCEMENTS_MAX) return -1;
    return level - PORT_REINFORCEMENTS_RELENTLESS;
}

/* Whether a run of these frames replaces the kept record. */
static inline s32 portReinforcementRecordsReplaces(const PortMissionRun *kept, s32 frames)
{
    return frames > 0 && (kept->frames <= 0 || frames < kept->frames);
}

/* The debrief's comparison of a run with the record kept before it (0 for
 * none): always in frames, since a record here is always a run. */
static inline PortMissionDebriefNote portReinforcementRecordsCompare(s32 record, s32 runFrames, s32 keptFrames)
{
    PortMissionDebriefNote note = { 0, 0, 0, 0, 0, 0 };
    note.valid = TRUE;
    note.record = record;
    note.hadPrevious = keptFrames > 0;
    note.deltaFrames = note.hadPrevious ? runFrames - keptFrames : 0;
    note.newBest = !note.hadPrevious || runFrames < keptFrames;
    return note;
}

/* A mission record (FORK-098) made before this store existed fills its
 * level's cell when it is still the run behind its column's time. Returns
 * the level's index, or -1. */
static inline s32 portReinforcementRecordsSeedIndex(const PortMissionRun *run, s32 backsShown)
{
    if (!backsShown || run->frames <= 0) return -1;
    return portReinforcementRecordsLevelIndex(run->reinforcements);
}

/* A record's whole seconds as the page and the Mission Timer show them. */
static inline s32 portReinforcementRecordsSeconds(s32 frames)
{
    const s32 seconds = frames / 60;
    if (frames <= 0) return 0;
    return seconds < 1 ? 1 : seconds;
}

/* The store. level is PORT_REINFORCEMENTS_*; record PORT_MISSION_RECORD_*;
 * mode PORT_MISSION_MODE_*. Out of range reads empty. */
void portReinforcementRecordsPreload(void);
const PortMissionRun *portReinforcementRecordsRecord(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record);
const PortMissionCounts *portReinforcementRecordsCounts(s32 folder, s32 mission, s32 difficulty, s32 level, s32 mode);
/* The frames of a record the game shows, else 0: the save must also hold
 * the difficulty's stock completion, as for the Headshots Only records, so
 * a replaced or reset save never shows stale times. */
s32 portReinforcementRecordsShownFrames(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record);
/* "mm:ss" for a shown record ("99:59+" past that), else "--:--" and FALSE. */
s32 portReinforcementRecordsTimeText(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record,
    char *text, s32 size);

/* A run ended at a level above Original (any exit): its attempt, death and
 * kills. Nothing for a run at Original. */
void portReinforcementRecordsRunEnded(s32 folder, s32 mission, s32 difficulty, const PortMissionRun *run, s32 bondDead);
/* The save recorded the run: its completion and, when it is the fastest of
 * its level, the record. Returns the debrief's note against the level's
 * column, invalid for a run at Original. */
PortMissionDebriefNote portReinforcementRecordsRunCompleted(s32 folder, s32 mission, s32 difficulty,
    const PortMissionRun *run);
/* Called by the mission records' own hooks (port_mission_stats.c). */
void portReinforcementRecordsFolderErased(s32 folder);
void portReinforcementRecordsFolderCopied(s32 from, s32 to);

#endif
