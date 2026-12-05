/* Reinforcement records (FORK-115), kept beside the save in
 * Data/Saves/reinforcementrecords.ini:
 *
 *     [reinforcement_records]
 *     version=1
 *     f1_m00_d0_r2_best=5712,34,...   folder 1, Dam, Agent, Relentless: the
 *                                     fastest run at that level
 *     f1_m00_d0_r2_hs=...             the fastest Headshots Only run there
 *     f1_m00_d0_r2_count0=7,3,2,120   its normal runs: attempts,
 *                                     completions, deaths, kills
 *     f1_m00_d0_r2_count1=...         the same for Headshots Only runs
 *
 * rN is the Reinforcements setting's stored number (2 Relentless, 3 2x, 4
 * 5x, 5 10x). The lines are missionstats.ini's (port_mission_stats_file.h):
 * fields are only ever appended, and an unknown or out-of-range key is
 * ignored.
 *
 * See port_reinforcement_records.h for the rules. */
#include <stdio.h>
#include <string.h>
#include <fr.h>
#include "game/file2.h"
#include "port_mission_stats.h"
#include "port_mission_stats_file.h"
#include "port_reinforcement_records.h"

#define LEVELS_FILE "Data/Saves/reinforcementrecords.ini"
#define LEVELS_VERSION 1

extern const char *portRootPath(const char *name);   /* main.c */
extern save_data *fileGetSaveForFoldernum(u32 folder);

typedef struct LevelEntry {
    PortMissionCounts counts[PORT_MISSION_MODES];
    PortMissionRun records[PORT_MISSION_RECORDS];
} LevelEntry;

static LevelEntry levelEntries[PORT_MISSION_STATS_FOLDERS][PORT_MISSION_STATS_MISSIONS]
    [PORT_MISSION_STATS_DIFFICULTIES][PORT_REINFORCEMENT_RECORD_LEVELS];
static s32 levelsLoaded = FALSE;
static const PortMissionCounts noLevelCounts;
static const PortMissionRun noLevelRun;

/* The entry of a folder, mission, difficulty and level, or NULL. */
static LevelEntry *maybeLevelEntry(s32 folder, s32 mission, s32 difficulty, s32 level)
{
    const s32 index = portReinforcementRecordsLevelIndex(level);
    if (index < 0 || folder < 0 || folder >= PORT_MISSION_STATS_FOLDERS
        || mission < 0 || mission >= PORT_MISSION_STATS_MISSIONS
        || difficulty < 0 || difficulty >= PORT_MISSION_STATS_DIFFICULTIES) return NULL;
    return &levelEntries[folder][mission][difficulty][index];
}

static void levelsParseLine(const char *line)
{
    int folder, mission, difficulty, level, offset = 0;
    char kind[16];
    s32 f[PORT_MISSION_RUN_FIELDS];
    LevelEntry *maybeEntry;
    if (sscanf(line, "f%d_m%d_d%d_r%d_%15[a-z0-9]=%n", &folder, &mission, &difficulty, &level, kind, &offset) != 5
        || offset == 0) return;
    maybeEntry = maybeLevelEntry(folder - 1, mission, difficulty, level);
    if (maybeEntry == NULL) return;
    if (!strcmp(kind, "count0") || !strcmp(kind, "count1")) {
        PortMissionCounts *counts = &maybeEntry->counts[kind[5] - '0'];
        if (!portMissionStatsParseFields(line + offset, f, PORT_MISSION_COUNT_FIELDS)) return;
        counts->attempts = f[0]; counts->completions = f[1]; counts->deaths = f[2]; counts->kills = f[3];
    } else if (!strcmp(kind, "best") || !strcmp(kind, "hs")) {
        if (!portMissionStatsParseFields(line + offset, f, PORT_MISSION_RUN_FIELDS) || f[0] <= 0) return;
        portMissionStatsRunFromFields(
            &maybeEntry->records[kind[0] == 'h' ? PORT_MISSION_RECORD_HEADSHOTS : PORT_MISSION_RECORD_BEST], f);
    }
}

static void levelsKeep(PortMissionRun *kept, const PortMissionRun *run)
{
    if (portReinforcementRecordsReplaces(kept, run->frames)) *kept = *run;
}

/* A run takes its level's any-run record and, when it was Headshots Only,
 * that column's too. */
static void levelsKeepRun(LevelEntry *entry, const PortMissionRun *run)
{
    levelsKeep(&entry->records[PORT_MISSION_RECORD_BEST], run);
    if (run->headshotsOnly) levelsKeep(&entry->records[PORT_MISSION_RECORD_HEADSHOTS], run);
}

/* The mission records already name the level each of their runs was played
 * at: one made at a Relentless level, before this store kept its own, fills
 * that level's cell. Done on every load; a filled cell only changes for a
 * faster run, so it settles at once. */
static void levelsSeed(void)
{
    s32 folder, mission, difficulty, record;
    for (folder = 0; folder < PORT_MISSION_STATS_FOLDERS; folder++)
        for (mission = 0; mission < PORT_MISSION_STATS_MISSIONS; mission++)
            for (difficulty = 0; difficulty < PORT_MISSION_STATS_DIFFICULTIES; difficulty++)
                for (record = 0; record < PORT_MISSION_RECORDS; record++) {
                    const PortMissionRun *run = portMissionStatsRecord(folder, mission, difficulty, record);
                    const s32 index = portReinforcementRecordsSeedIndex(run,
                        run->frames > 0 && portMissionStatsRecordBacksShown(folder, mission, difficulty, record));
                    if (index >= 0) levelsKeepRun(&levelEntries[folder][mission][difficulty][index], run);
                }
}

static void levelsLoad(void)
{
    char line[256];
    FILE *file;
    if (levelsLoaded) return;
    levelsLoaded = TRUE;
    memset(levelEntries, 0, sizeof(levelEntries));
    file = fopen(portRootPath(LEVELS_FILE), "r");
    if (file != NULL) {
        while (fgets(line, sizeof(line), file) != NULL) levelsParseLine(line);
        fclose(file);
    }
    levelsSeed();
}

void portReinforcementRecordsPreload(void)
{
    levelsLoad();
}

static void levelsWriteEntry(FILE *file, const LevelEntry *entry, const char *prefix)
{
    s32 f[PORT_MISSION_RUN_FIELDS], i;
    char key[48];
    for (i = 0; i < PORT_MISSION_MODES; i++) {
        const PortMissionCounts *c = &entry->counts[i];
        if (!c->attempts && !c->completions && !c->deaths && !c->kills) continue;
        f[0] = c->attempts; f[1] = c->completions; f[2] = c->deaths; f[3] = c->kills;
        snprintf(key, sizeof(key), "%s_count%d", prefix, (int)i);
        portMissionStatsWriteFields(file, key, f, PORT_MISSION_COUNT_FIELDS);
    }
    for (i = 0; i < PORT_MISSION_RECORDS; i++) {
        if (entry->records[i].frames <= 0) continue;
        portMissionStatsRunToFields(&entry->records[i], f);
        snprintf(key, sizeof(key), "%s_%s", prefix, i == PORT_MISSION_RECORD_HEADSHOTS ? "hs" : "best");
        portMissionStatsWriteFields(file, key, f, PORT_MISSION_RUN_FIELDS);
    }
}

static void levelsSave(void)
{
    s32 folder, mission, difficulty, index;
    FILE *file;
    if (!portMissionStatsWritesAllowed()) return;
    portMissionStatsEnsureDir();
    file = fopen(portRootPath(LEVELS_FILE), "w");
    if (file == NULL) {
        fprintf(stderr, "ge: reinforcement records: cannot write %s\n", portRootPath(LEVELS_FILE));
        return;
    }
    fprintf(file, "[reinforcement_records]\nversion=%d\n", LEVELS_VERSION);
    for (folder = 0; folder < PORT_MISSION_STATS_FOLDERS; folder++)
        for (mission = 0; mission < PORT_MISSION_STATS_MISSIONS; mission++)
            for (difficulty = 0; difficulty < PORT_MISSION_STATS_DIFFICULTIES; difficulty++)
                for (index = 0; index < PORT_REINFORCEMENT_RECORD_LEVELS; index++) {
                    char prefix[32];
                    snprintf(prefix, sizeof(prefix), "f%d_m%02d_d%d_r%d", (int)folder + 1, (int)mission,
                        (int)difficulty, (int)index + PORT_REINFORCEMENTS_RELENTLESS);
                    levelsWriteEntry(file, &levelEntries[folder][mission][difficulty][index], prefix);
                }
    fclose(file);
}

const PortMissionRun *portReinforcementRecordsRecord(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record)
{
    const LevelEntry *maybeEntry = maybeLevelEntry(folder, mission, difficulty, level);
    if (maybeEntry == NULL || record < 0 || record >= PORT_MISSION_RECORDS) return &noLevelRun;
    levelsLoad();
    return &maybeEntry->records[record];
}

const PortMissionCounts *portReinforcementRecordsCounts(s32 folder, s32 mission, s32 difficulty, s32 level, s32 mode)
{
    const LevelEntry *maybeEntry = maybeLevelEntry(folder, mission, difficulty, level);
    if (maybeEntry == NULL || mode < 0 || mode >= PORT_MISSION_MODES) return &noLevelCounts;
    levelsLoad();
    return &maybeEntry->counts[mode];
}

s32 portReinforcementRecordsShownFrames(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record)
{
    const s32 frames = portReinforcementRecordsRecord(folder, mission, difficulty, level, record)->frames;
    save_data *maybeSave;
    if (frames <= 0) return 0;
    maybeSave = fileGetSaveForFoldernum(folder);
    if (maybeSave == NULL || fileGetSaveStageDifficultyTime(maybeSave, mission, difficulty) == 0) return 0;
    return frames;
}

s32 portReinforcementRecordsTimeText(s32 folder, s32 mission, s32 difficulty, s32 level, s32 record,
    char *text, s32 size)
{
    s32 seconds;
    if (size <= 0) return FALSE;
    snprintf(text, size, "--:--");
    seconds = portReinforcementRecordsSeconds(
        portReinforcementRecordsShownFrames(folder, mission, difficulty, level, record));
    if (seconds <= 0) return FALSE;
    if (seconds > PORT_REINFORCEMENT_RECORD_MOST_SECONDS) {
        snprintf(text, size, "99:59+");
        return TRUE;
    }
    snprintf(text, size, "%02d:%02d", seconds / 60, seconds % 60);
    return TRUE;
}

static s32 levelsMode(const PortMissionRun *run)
{
    return run->headshotsOnly ? PORT_MISSION_MODE_HEADSHOTS : PORT_MISSION_MODE_NORMAL;
}

void portReinforcementRecordsRunEnded(s32 folder, s32 mission, s32 difficulty, const PortMissionRun *run, s32 bondDead)
{
    LevelEntry *maybeEntry = maybeLevelEntry(folder, mission, difficulty, run->reinforcements);
    PortMissionCounts *counts;
    if (maybeEntry == NULL) return;
    levelsLoad();
    counts = &maybeEntry->counts[levelsMode(run)];
    counts->attempts++;
    if (bondDead) counts->deaths++;
    counts->kills += run->kills;
    levelsSave();
}

PortMissionDebriefNote portReinforcementRecordsRunCompleted(s32 folder, s32 mission, s32 difficulty,
    const PortMissionRun *run)
{
    LevelEntry *maybeEntry = maybeLevelEntry(folder, mission, difficulty, run->reinforcements);
    const s32 record = run->headshotsOnly ? PORT_MISSION_RECORD_HEADSHOTS : PORT_MISSION_RECORD_BEST;
    PortMissionDebriefNote note;
    memset(&note, 0, sizeof(note));
    if (maybeEntry == NULL || run->frames <= 0) return note;
    levelsLoad();
    note = portReinforcementRecordsCompare(record, run->frames, maybeEntry->records[record].frames);
    maybeEntry->counts[levelsMode(run)].completions++;
    levelsKeepRun(maybeEntry, run);
    levelsSave();
    return note;
}

void portReinforcementRecordsFolderErased(s32 folder)
{
    if (folder < 0 || folder >= PORT_MISSION_STATS_FOLDERS) return;
    levelsLoad();
    memset(levelEntries[folder], 0, sizeof(levelEntries[folder]));
    levelsSave();
}

void portReinforcementRecordsFolderCopied(s32 from, s32 to)
{
    if (from < 0 || from >= PORT_MISSION_STATS_FOLDERS || to < 0 || to >= PORT_MISSION_STATS_FOLDERS
        || from == to) return;
    levelsLoad();
    memcpy(levelEntries[to], levelEntries[from], sizeof(levelEntries[to]));
    levelsSave();
}
