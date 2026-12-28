/* Mission records (FORK-098): per campaign folder, mission and difficulty
 * (Agent to 00 Agent), the run behind each best time and how often the
 * mission was played, kept in Data/Saves/missionstats.ini beside the save.
 *
 * The N64 save holds only a best time, in whole seconds, and when a harder
 * difficulty is completed it fills every easier one that has no time with
 * its 1023-second cap (file2.c fileUnlockStageInFolderAtDifficulty), so a
 * real 17:03+ completion and an implied one read alike. This file's
 * completions tell them apart: a capped time shows only where one was
 * recorded here.
 *
 * A run also keeps the health and armor Bond ended it with (2026-12-05),
 * which the debrief shows for every solo run and the record card for the
 * run behind a best time.
 *
 * Runs are recorded under the stock save's rule (not 007, no cheats), only
 * in solo play outside demo playback. Harness runs (GE_NOINISAVE or
 * GE_WINDOW) read the file but never write it. */
#ifndef PORT_MISSION_STATS_H
#define PORT_MISSION_STATS_H

#include <ultra64.h>

#define PORT_MISSION_STATS_FOLDERS 4
#define PORT_MISSION_STATS_MISSIONS 20      /* SP_LEVEL_DAM .. SP_LEVEL_MAX - 1 */
#define PORT_MISSION_STATS_DIFFICULTIES 3   /* Agent, Secret Agent, 00 Agent */
#define PORT_MISSION_STATS_UNTIMED 1023     /* the stock save's cap */

/* UPS-002 (FORK-148): upstream 1.1.0's save, midas.sav, keeps a best time up to 59:59 and marks
 * "completed, no time kept" apart (port_save.h PORT_SAVE_TIME_MAX, PORT_SAVE_TIME_NONE). The stock
 * save has one value for both, its cap of 1023. These follow whichever save the game uses
 * (port_mission_stats.c), so a time of 17:03 or more is a time again under midas.sav. */
s32 portMissionStatsSaveCap(void);      /* the longest time the save keeps */
s32 portMissionStatsUntimedMark(void);  /* its mark for a completion with no time */

/* Whether a shown time is that mark (the stock save: any time at its cap). */
static inline s32 portMissionStatsIsUntimed(s32 seconds)
{
    return seconds >= portMissionStatsUntimedMark();
}

/* The seconds to print for a shown time; the mark prints as the stock cap, "17:03" before its
 * "+": under midas.sav it is only ever a completion brought over from the stock save. */
static inline s32 portMissionStatsPrintSeconds(s32 seconds)
{
    return portMissionStatsIsUntimed(seconds) ? PORT_MISSION_STATS_UNTIMED : seconds;
}
#define PORT_MISSION_VITAL_FULL 1000        /* a full health or armor bar, in a run's units */

/* Which runs a record or a count covers. */
enum {
    PORT_MISSION_MODE_NORMAL,      /* counts: runs without Headshots Only */
    PORT_MISSION_MODE_HEADSHOTS,   /* Headshots Only runs (FORK-083) */
    PORT_MISSION_MODES
};

/* Which best time a record backs: the stock column (any run, as the save
 * keeps it) or the Headshots Only column. */
enum {
    PORT_MISSION_RECORD_BEST,
    PORT_MISSION_RECORD_HEADSHOTS,
    PORT_MISSION_RECORDS
};

/* One completed run, as the debrief counts it. frames is 0 for none. */
typedef struct PortMissionRun {
    s32 frames;            /* the mission timer, 60 a second */
    s32 kills;
    s32 shots;             /* shot register 0 */
    s32 head, body, limb;  /* registers 1 to 3 */
    s32 other;             /* registers 4 and 5, the debrief's Others */
    s32 hits;              /* the debrief Accuracy's hits: 1 to 6 */
    s32 weaponRight;       /* weapon of choice, ITEM_IDS */
    s32 weaponLeft;
    s32 reinforcements;    /* PORT_REINFORCEMENTS_* (FORK-081) */
    s32 headshotsOnly;
    s32 date;              /* YYYYMMDD local, 0 unknown */
    /* What Bond ended the run with, in thousandths of a full bar. A
     * completed run's health is never 0: 0 is a record from before these
     * were kept, and its armor is then unknown too. */
    s32 health;
    s32 armor;
} PortMissionRun;

/* Every run started on one mission and difficulty in one mode. */
typedef struct PortMissionCounts {
    s32 attempts;      /* runs that reached the stage's end, by any exit */
    s32 completions;   /* runs the save recorded */
    s32 deaths;        /* runs that ended with Bond dead */
    s32 kills;         /* over every run */
} PortMissionCounts;

/* The debrief's note on the run just played. */
typedef struct PortMissionDebriefNote {
    s32 valid;          /* the run was recorded */
    s32 record;         /* PORT_MISSION_RECORD_* it is compared with */
    s32 newBest;
    s32 hadPrevious;    /* a best time stood before the run */
    s32 deltaFrames;    /* run minus that best (negative is faster) */
    s32 deltaWhole;     /* the best was whole seconds: deltaFrames is too */
} PortMissionDebriefNote;

/* The save's packed seconds for a run of these frames (file2.c: 0 is
 * stored as 79, the cap is 1023, or 59:59 in midas.sav). */
static inline s32 portMissionStatsSaveSeconds(s32 frames)
{
    const s32 cap = portMissionStatsSaveCap();
    s32 seconds = frames / 60;
    if (seconds == 0) return 0x4f;
    return seconds > cap ? cap : seconds;
}

/* headshots.ini's seconds for a run of these frames (FORK-083). */
static inline s32 portMissionStatsHeadshotsSeconds(s32 frames)
{
    s32 seconds = frames / 60;
    if (seconds < 1) return 1;
    return seconds > PORT_MISSION_STATS_UNTIMED ? PORT_MISSION_STATS_UNTIMED : seconds;
}

/* The column's seconds for a run of these frames. */
static inline s32 portMissionStatsRecordSeconds(s32 record, s32 frames)
{
    return record == PORT_MISSION_RECORD_HEADSHOTS ? portMissionStatsHeadshotsSeconds(frames)
                                                   : portMissionStatsSaveSeconds(frames);
}

/* A health or armor bar (bondhealth, bondarmour: 0 to 1) in a run's units.
 * Any health or armor left is at least 1, so only none reads 0. */
static inline s32 portMissionStatsVitalUnits(f32 bar)
{
    s32 units;
    if (!(bar > 0.0f)) return 0;
    if (bar >= 1.0f) return PORT_MISSION_VITAL_FULL;
    units = (s32)(bar * PORT_MISSION_VITAL_FULL + 0.5f);
    if (units < 1) return 1;
    return units >= PORT_MISSION_VITAL_FULL ? PORT_MISSION_VITAL_FULL - 1 : units;
}

/* The percent shown for a run's units: only a full bar reads 100 and only
 * an empty one 0. */
static inline s32 portMissionStatsVitalPercent(s32 units)
{
    s32 percent;
    if (units <= 0) return 0;
    if (units >= PORT_MISSION_VITAL_FULL) return 100;
    percent = (units + 5) / 10;
    if (percent < 1) return 1;
    return percent > 99 ? 99 : percent;
}

/* Whether a record holds its run's ending health and armor. */
static inline s32 portMissionStatsRunHasVitals(const PortMissionRun *run)
{
    return run->health > 0;
}

/* Whether a run replaces the kept record. A record is only ever the run
 * behind its column's time: the run must be it, and it replaces a kept one
 * that is not, or a slower one of the same second. */
static inline s32 portMissionStatsReplaces(const PortMissionRun *kept, s32 keptBacksShown,
    s32 frames, s32 runBacksShown)
{
    return runBacksShown && (kept->frames <= 0 || !keptBacksShown || frames < kept->frames);
}

/* The debrief's comparison of a run with the best that stood before it
 * (previousSeconds, 0 for none): in frames when the kept record was the
 * run behind that best, else in whole seconds. */
PortMissionDebriefNote portMissionStatsCompare(s32 record, s32 runFrames, s32 previousSeconds,
    const PortMissionRun *previousRecord);

/* The store: read at the first stage load (boss.c) or on first use, and
 * every write saves the file. */
void portMissionStatsPreload(void);
const PortMissionCounts *portMissionStatsCounts(s32 folder, s32 mission, s32 difficulty, s32 mode);
const PortMissionRun *portMissionStatsRecord(s32 folder, s32 mission, s32 difficulty, s32 record);
/* A completion of this difficulty was recorded in any mode. */
s32 portMissionStatsCompleted(s32 folder, s32 mission, s32 difficulty);
/* The record whose time is the column's shown best (stock or headshots). */
s32 portMissionStatsRecordBacksShown(s32 folder, s32 mission, s32 difficulty, s32 record);
/* The stock column's best time: the save's, except a 1023 cap with no
 * recorded completion (an easier difficulty filled by a harder one). */
s32 portMissionStatsShownSeconds(s32 folder, s32 mission, s32 difficulty);

/* A run ended (any exit): counts an attempt, a death and its kills. */
void portMissionStatsRunEnded(s32 folder, s32 mission, s32 difficulty, const PortMissionRun *run, s32 bondDead);
/* The save recorded the run (file.c end_of_mission_briefing, after the
 * stock and Headshots Only writes). previousSeconds is the column's best
 * before the run (portMissionStatsShownSeconds, or the headshots record),
 * 0 for none. Returns the debrief's note. */
PortMissionDebriefNote portMissionStatsRunCompleted(s32 folder, s32 mission, s32 difficulty,
    const PortMissionRun *run, s32 previousSeconds);
void portMissionStatsFolderErased(s32 folder);
void portMissionStatsFolderCopied(s32 from, s32 to);

/* The game's side (port_mission_stats_game.c). */
void portMissionStatsStageEnd(s32 stage, s32 allComplete);   /* bossReturnTitleStage */
void portMissionStatsStageExit(s32 stage);   /* bossRunTitleStage: any exit not yet counted */
void portMissionStatsMissionRecorded(void);                  /* end_of_mission_briefing */
const PortMissionDebriefNote *portMissionStatsDebriefNote(void);
/* The health and armor the run just played ended with, in a run's units:
 * every solo run, recorded or not. FALSE when there is none to show. */
s32 portMissionStatsDebriefVitals(s32 *health, s32 *armor);
/* The hit map probe's debrief fixture (port_hitmap_probe.c). */
void portMissionStatsDebriefNoteSet(const PortMissionDebriefNote *note);

#endif
