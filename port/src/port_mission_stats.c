/* Mission records (FORK-098), kept beside the save in
 * Data/Saves/missionstats.ini:
 *
 *     [mission_stats]
 *     version=1
 *     f1_m00_d0_count0=7,3,2,120     folder 1, Dam, Agent, normal runs:
 *                                    attempts, completions, deaths, kills
 *     f1_m00_d0_count1=...           the same for Headshots Only runs
 *     f1_m00_d0_best=5712,34,120,... the run behind the stock best time
 *     f1_m00_d0_hs=...               the run behind the Headshots Only one
 *
 * A record's fields are PortMissionRun's in order. A missing trailing field
 * reads 0 and an extra one is ignored, so fields are only ever appended; a
 * changed meaning bumps the version. An unknown or out-of-range key is
 * ignored. Erasing a folder clears its lines and copying one copies them
 * (file2.c, beside the Headshots Only records).
 *
 * See port_mission_stats.h for the rules. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>   /* stat / mkdir: Data/Saves */
#ifdef _WIN32
#include <direct.h>     /* _mkdir */
#endif
#include <fr.h>
#include "game/file2.h"
#include "port_headshots_only.h"
#include "port_mission_stats.h"
#include "port_mission_stats_file.h"
#include "port_reinforcement_records.h"   /* FORK-115: follows the folder */
#include "port_save.h"   /* UPS-002: which save the game uses, and midas.sav's cap and mark */

#define STATS_FILE "Data/Saves/missionstats.ini"
#define STATS_VERSION 1

extern const char *portRootPath(const char *name);   /* main.c */
extern save_data *fileGetSaveForFoldernum(u32 folder);

typedef struct Entry {
    PortMissionCounts counts[PORT_MISSION_MODES];
    PortMissionRun records[PORT_MISSION_RECORDS];
} Entry;

static Entry entries[PORT_MISSION_STATS_FOLDERS][PORT_MISSION_STATS_MISSIONS][PORT_MISSION_STATS_DIFFICULTIES];
static s32 statsLoaded = FALSE;
static const PortMissionCounts noCounts;
static const PortMissionRun noRun;

static s32 statsInRange(s32 folder, s32 mission, s32 difficulty)
{
    return folder >= 0 && folder < PORT_MISSION_STATS_FOLDERS
        && mission >= 0 && mission < PORT_MISSION_STATS_MISSIONS
        && difficulty >= 0 && difficulty < PORT_MISSION_STATS_DIFFICULTIES;
}

void portMissionStatsRunToFields(const PortMissionRun *run, s32 *f)
{
    f[0] = run->frames; f[1] = run->kills; f[2] = run->shots;
    f[3] = run->head; f[4] = run->body; f[5] = run->limb; f[6] = run->other; f[7] = run->hits;
    f[8] = run->weaponRight; f[9] = run->weaponLeft;
    f[10] = run->reinforcements; f[11] = run->headshotsOnly; f[12] = run->date;
    f[13] = run->health; f[14] = run->armor;
}

void portMissionStatsRunFromFields(PortMissionRun *run, const s32 *f)
{
    run->frames = f[0]; run->kills = f[1]; run->shots = f[2];
    run->head = f[3]; run->body = f[4]; run->limb = f[5]; run->other = f[6]; run->hits = f[7];
    run->weaponRight = f[8]; run->weaponLeft = f[9];
    run->reinforcements = f[10]; run->headshotsOnly = f[11]; run->date = f[12];
    run->health = f[13]; run->armor = f[14];
}

s32 portMissionStatsParseFields(const char *text, s32 *f, s32 max)
{
    s32 i;
    for (i = 0; i < max; i++) f[i] = 0;
    for (i = 0; *text && *text != '\n' && *text != '\r'; i++) {
        char *end;
        long value = strtol(text, &end, 10);
        if (end == text || value < 0 || value > 0x7fffffffL) return FALSE;
        if (i < max) f[i] = (s32)value;
        text = end;
        if (*text == ',') text++;
        else if (*text && *text != '\n' && *text != '\r') return FALSE;
    }
    return i > 0;
}

static void statsParseLine(const char *line)
{
    int folder, mission, difficulty, offset = 0;
    char kind[16];
    s32 f[PORT_MISSION_RUN_FIELDS];
    Entry *entry;
    if (sscanf(line, "f%d_m%d_d%d_%15[a-z0-9]=%n", &folder, &mission, &difficulty, kind, &offset) != 4
        || offset == 0) return;
    folder -= 1;
    if (!statsInRange(folder, mission, difficulty)) return;
    entry = &entries[folder][mission][difficulty];
    if (!strcmp(kind, "count0") || !strcmp(kind, "count1")) {
        PortMissionCounts *counts = &entry->counts[kind[5] - '0'];
        if (!portMissionStatsParseFields(line + offset, f, PORT_MISSION_COUNT_FIELDS)) return;
        counts->attempts = f[0]; counts->completions = f[1]; counts->deaths = f[2]; counts->kills = f[3];
    } else if (!strcmp(kind, "best") || !strcmp(kind, "hs")) {
        if (!portMissionStatsParseFields(line + offset, f, PORT_MISSION_RUN_FIELDS) || f[0] <= 0) return;
        portMissionStatsRunFromFields(&entry->records[kind[0] == 'h' ? PORT_MISSION_RECORD_HEADSHOTS : PORT_MISSION_RECORD_BEST], f);
    }
}

static void statsLoad(void)
{
    char line[256];
    FILE *file;
    if (statsLoaded) return;
    statsLoaded = TRUE;
    memset(entries, 0, sizeof(entries));
    file = fopen(portRootPath(STATS_FILE), "r");
    if (file == NULL) return;
    while (fgets(line, sizeof(line), file) != NULL) statsParseLine(line);
    fclose(file);
}

void portMissionStatsPreload(void)
{
    statsLoad();
    portReinforcementRecordsPreload();   /* FORK-115: read with the stage load too */
}

s32 portMissionStatsWritesAllowed(void)
{
    return getenv("GE_NOINISAVE") == NULL && getenv("GE_WINDOW") == NULL;
}

void portMissionStatsWriteFields(FILE *file, const char *key, const s32 *f, s32 count)
{
    s32 i;
    fprintf(file, "%s=", key);
    for (i = 0; i < count; i++) fprintf(file, i ? ",%d" : "%d", (int)f[i]);
    fputc('\n', file);
}

/* The run ends before the save is written, so on a new install the folder
 * may not exist yet (libultra_shim.c makes it for eeprom.bin the same way). */
void portMissionStatsEnsureDir(void)
{
    static const char *const dirs[] = { "Data", "Data/Saves" };
    s32 i;
    for (i = 0; i < 2; i++) {
        struct stat st;
        if (stat(portRootPath(dirs[i]), &st) == 0) continue;
#ifdef _WIN32
        _mkdir(portRootPath(dirs[i]));
#else
        mkdir(portRootPath(dirs[i]), 0755);
#endif
    }
}

static void statsSave(void)
{
    s32 folder, mission, difficulty, i;
    FILE *file;
    if (!portMissionStatsWritesAllowed()) return;
    portMissionStatsEnsureDir();
    file = fopen(portRootPath(STATS_FILE), "w");
    if (file == NULL) {
        fprintf(stderr, "ge: mission stats: cannot write %s\n", portRootPath(STATS_FILE));
        return;
    }
    fprintf(file, "[mission_stats]\nversion=%d\n", STATS_VERSION);
    for (folder = 0; folder < PORT_MISSION_STATS_FOLDERS; folder++)
        for (mission = 0; mission < PORT_MISSION_STATS_MISSIONS; mission++)
            for (difficulty = 0; difficulty < PORT_MISSION_STATS_DIFFICULTIES; difficulty++) {
                const Entry *entry = &entries[folder][mission][difficulty];
                s32 f[PORT_MISSION_RUN_FIELDS];
                char key[32];
                for (i = 0; i < PORT_MISSION_MODES; i++) {
                    const PortMissionCounts *c = &entry->counts[i];
                    if (c->attempts || c->completions || c->deaths || c->kills) {
                        f[0] = c->attempts; f[1] = c->completions; f[2] = c->deaths; f[3] = c->kills;
                        snprintf(key, sizeof(key), "f%d_m%02d_d%d_count%d", (int)folder + 1, (int)mission, (int)difficulty, (int)i);
                        portMissionStatsWriteFields(file, key, f, PORT_MISSION_COUNT_FIELDS);
                    }
                }
                for (i = 0; i < PORT_MISSION_RECORDS; i++) {
                    if (entry->records[i].frames <= 0) continue;
                    portMissionStatsRunToFields(&entry->records[i], f);
                    snprintf(key, sizeof(key), "f%d_m%02d_d%d_%s", (int)folder + 1, (int)mission, (int)difficulty, i ? "hs" : "best");
                    portMissionStatsWriteFields(file, key, f, PORT_MISSION_RUN_FIELDS);
                }
            }
    fclose(file);
}

const PortMissionCounts *portMissionStatsCounts(s32 folder, s32 mission, s32 difficulty, s32 mode)
{
    if (!statsInRange(folder, mission, difficulty) || mode < 0 || mode >= PORT_MISSION_MODES) return &noCounts;
    statsLoad();
    return &entries[folder][mission][difficulty].counts[mode];
}

const PortMissionRun *portMissionStatsRecord(s32 folder, s32 mission, s32 difficulty, s32 record)
{
    if (!statsInRange(folder, mission, difficulty) || record < 0 || record >= PORT_MISSION_RECORDS) return &noRun;
    statsLoad();
    return &entries[folder][mission][difficulty].records[record];
}

s32 portMissionStatsCompleted(s32 folder, s32 mission, s32 difficulty)
{
    const Entry *entry;
    if (!statsInRange(folder, mission, difficulty)) return FALSE;
    statsLoad();
    entry = &entries[folder][mission][difficulty];
    return entry->counts[PORT_MISSION_MODE_NORMAL].completions > 0
        || entry->counts[PORT_MISSION_MODE_HEADSHOTS].completions > 0
        || entry->records[PORT_MISSION_RECORD_BEST].frames > 0;
}

s32 portMissionStatsSaveCap(void)
{
    return portSaveActive() ? PORT_SAVE_TIME_MAX : PORT_MISSION_STATS_UNTIMED;
}

s32 portMissionStatsUntimedMark(void)
{
    return portSaveActive() ? PORT_SAVE_TIME_NONE : PORT_MISSION_STATS_UNTIMED;
}

/* The column's time in the save or headshots.ini, as stored. */
static s32 statsStoredSeconds(s32 folder, s32 mission, s32 difficulty, s32 record)
{
    save_data *maybeSave;
    if (record == PORT_MISSION_RECORD_HEADSHOTS) return portHeadshotsRecordGet(folder, mission, difficulty);
    maybeSave = fileGetSaveForFoldernum(folder);
    return maybeSave != NULL ? fileGetSaveStageDifficultyTime(maybeSave, mission, difficulty) : 0;
}

s32 portMissionStatsShownSeconds(s32 folder, s32 mission, s32 difficulty)
{
    s32 seconds;
    if (!statsInRange(folder, mission, difficulty)) return 0;
    seconds = statsStoredSeconds(folder, mission, difficulty, PORT_MISSION_RECORD_BEST);
    if (seconds <= 0) return 0;
    if (portMissionStatsIsUntimed(seconds)) {
        /* the cap a harder completion leaves on an easier difficulty */
        return portMissionStatsCompleted(folder, mission, difficulty) ? portMissionStatsUntimedMark() : 0;
    }
    return seconds;
}

s32 portMissionStatsRecordBacksShown(s32 folder, s32 mission, s32 difficulty, s32 record)
{
    const PortMissionRun *run = portMissionStatsRecord(folder, mission, difficulty, record);
    const s32 stored = statsStoredSeconds(folder, mission, difficulty, record);
    return run->frames > 0 && stored > 0 && portMissionStatsRecordSeconds(record, run->frames) == stored;
}

PortMissionDebriefNote portMissionStatsCompare(s32 record, s32 runFrames, s32 previousSeconds,
    const PortMissionRun *previousRecord)
{
    PortMissionDebriefNote note;
    memset(&note, 0, sizeof(note));
    note.valid = TRUE;
    note.record = record;
    if (previousSeconds <= 0) {
        note.newBest = TRUE;
        return note;
    }
    if (record != PORT_MISSION_RECORD_HEADSHOTS && portSaveActive() && portMissionStatsIsUntimed(previousSeconds)) {
        /* UPS-002: midas.sav held no time for the earlier completion, so the save takes this
         * run's and there is nothing to measure it against */
        note.newBest = TRUE;
        return note;
    }
    note.hadPrevious = TRUE;
    if (previousRecord->frames > 0
        && portMissionStatsRecordSeconds(record, previousRecord->frames) == previousSeconds) {
        note.deltaFrames = runFrames - previousRecord->frames;
        note.newBest = runFrames < previousRecord->frames;
    } else {
        /* the best predates its record (or its record was replaced): the
         * save's whole seconds */
        const s32 runSeconds = portMissionStatsRecordSeconds(record, runFrames);
        note.deltaFrames = (runSeconds - previousSeconds) * 60;
        note.deltaWhole = TRUE;
        note.newBest = runSeconds < previousSeconds;
    }
    return note;
}

void portMissionStatsRunEnded(s32 folder, s32 mission, s32 difficulty, const PortMissionRun *run, s32 bondDead)
{
    PortMissionCounts *counts;
    if (!statsInRange(folder, mission, difficulty)) return;
    statsLoad();
    counts = &entries[folder][mission][difficulty].counts[run->headshotsOnly ? PORT_MISSION_MODE_HEADSHOTS : PORT_MISSION_MODE_NORMAL];
    counts->attempts++;
    if (bondDead) counts->deaths++;
    counts->kills += run->kills;
    statsSave();
}

static void statsKeepRecord(s32 folder, s32 mission, s32 difficulty, s32 record, const PortMissionRun *run)
{
    PortMissionRun *kept = &entries[folder][mission][difficulty].records[record];
    const s32 stored = statsStoredSeconds(folder, mission, difficulty, record);
    const s32 keptBacks = kept->frames > 0 && portMissionStatsRecordSeconds(record, kept->frames) == stored;
    const s32 runBacks = stored > 0 && portMissionStatsRecordSeconds(record, run->frames) == stored;
    if (portMissionStatsReplaces(kept, keptBacks, run->frames, runBacks)) *kept = *run;
}

PortMissionDebriefNote portMissionStatsRunCompleted(s32 folder, s32 mission, s32 difficulty,
    const PortMissionRun *run, s32 previousSeconds)
{
    PortMissionDebriefNote note;
    const s32 record = run->headshotsOnly ? PORT_MISSION_RECORD_HEADSHOTS : PORT_MISSION_RECORD_BEST;
    memset(&note, 0, sizeof(note));
    if (!statsInRange(folder, mission, difficulty) || run->frames <= 0) return note;
    statsLoad();
    note = portMissionStatsCompare(record, run->frames, previousSeconds,
        &entries[folder][mission][difficulty].records[record]);
    entries[folder][mission][difficulty].counts[run->headshotsOnly ? PORT_MISSION_MODE_HEADSHOTS : PORT_MISSION_MODE_NORMAL].completions++;
    /* the stock best counts every run, as the save does */
    statsKeepRecord(folder, mission, difficulty, PORT_MISSION_RECORD_BEST, run);
    if (run->headshotsOnly) statsKeepRecord(folder, mission, difficulty, PORT_MISSION_RECORD_HEADSHOTS, run);
    statsSave();
    return note;
}

/* Clears one folder, or copies another into it (from < 0 clears). */
static void statsSetFolder(s32 to, s32 from)
{
    if (from < 0) memset(entries[to], 0, sizeof(entries[to]));
    else memcpy(entries[to], entries[from], sizeof(entries[to]));
}

void portMissionStatsFolderErased(s32 folder)
{
    if (folder < 0 || folder >= PORT_MISSION_STATS_FOLDERS) return;
    statsLoad();
    statsSetFolder(folder, -1);
    statsSave();
    portReinforcementRecordsFolderErased(folder);   /* FORK-115 */
}

void portMissionStatsFolderCopied(s32 from, s32 to)
{
    if (from < 0 || from >= PORT_MISSION_STATS_FOLDERS || to < 0 || to >= PORT_MISSION_STATS_FOLDERS
        || from == to) return;
    statsLoad();
    statsSetFolder(to, from);
    statsSave();
    portReinforcementRecordsFolderCopied(from, to);   /* FORK-115 */
}
