/* The record lines shared by Data/Saves/missionstats.ini (FORK-098,
 * port_mission_stats.c) and Data/Saves/reinforcementrecords.ini (FORK-115,
 * port_reinforcement_records.c): "key=" and a comma list of non-negative
 * integers. A run is PortMissionRun's fields in order and a count is
 * PortMissionCounts'. Fields are only ever appended: a missing trailing one
 * reads 0 and an extra one is ignored. */
#ifndef PORT_MISSION_STATS_FILE_H
#define PORT_MISSION_STATS_FILE_H

#include <stdio.h>
#include <ultra64.h>
#include "port_mission_stats.h"

#define PORT_MISSION_RUN_FIELDS 15
#define PORT_MISSION_COUNT_FIELDS 4

void portMissionStatsRunToFields(const PortMissionRun *run, s32 *f);
void portMissionStatsRunFromFields(PortMissionRun *run, const s32 *f);
/* Up to max comma-separated integers; the rest read 0. FALSE for a
 * malformed list or a negative value. */
s32 portMissionStatsParseFields(const char *text, s32 *f, s32 max);
void portMissionStatsWriteFields(FILE *file, const char *key, const s32 *f, s32 count);
/* Harness runs (GE_NOINISAVE or GE_WINDOW) read the files but never write. */
s32 portMissionStatsWritesAllowed(void);
/* Makes Data/Saves when a run ends before the save has been written. */
void portMissionStatsEnsureDir(void);

#endif
