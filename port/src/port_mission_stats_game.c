/* Mission records (FORK-098): the game's side. Each solo stage end gathers
 * the run as the debrief counts it and counts the attempt: a completion or a
 * scripted end through bossReturnTitleStage, and a death or a watch abort,
 * which go straight to bossRunTitleStage, from there. When the save records the run
 * (end_of_mission_briefing), the run becomes a completion and, if it is the
 * run behind a best time, that time's record. The debrief reads the note
 * left for the run just played, and the health and armor Bond ended any
 * solo run with. A run at a Relentless level is also counted
 * and kept under that level (FORK-115, port_reinforcement_records.c), and its
 * note compares it with the level's own best. */
#include <stdio.h>
#include <time.h>
#include <ultra64.h>
#include <bondconstants.h>
#include <bondtypes.h>
#include "game/front.h"
#include "game/player.h"
#include "game/bondview.h"
#include "game/bondinv.h"
#include "game/gun.h"
#include "port_headshots_only.h"
#include "port_mission_stats.h"
#include "port_reinforcement_records.h"
#include "port_reinforcements.h"

extern s32 get_is_ramrom_flag(void);   /* ramromreplay.c */
extern s32 get_curplay_killcount(void);   /* gunfire.c */

static PortMissionRun pendingRun;
static s32 pendingValid;
static s32 pendingFolder, pendingMission, pendingDifficulty;
static s32 pendingPrevious;   /* the compared column's best before the run */
static PortMissionDebriefNote debriefNote;
static s32 exitCounted;   /* bossReturnTitleStage counted this stage's exit */
/* the health and armor the last solo stage ended with, for its debrief */
static s32 endedValid, endedHealth, endedArmor;

static s32 todayDate(void)
{
    const time_t now = time(NULL);
    const struct tm *local = localtime(&now);
    if (local == NULL) return 0;
    return (local->tm_year + 1900) * 10000 + (local->tm_mon + 1) * 100 + local->tm_mday;
}

static void gatherRun(PortMissionRun *run)
{
    s32 right = 0, left = 0;
    run->frames = getMissiontimer();
    run->kills = get_curplay_killcount();
    run->shots = get_curplayer_shot_register(0);
    run->head = get_curplayer_shot_register(1);
    run->body = get_curplayer_shot_register(2);
    run->limb = get_curplayer_shot_register(3);
    run->other = get_curplayer_shot_register(4) + get_curplayer_shot_register(5);
    run->hits = run->head + run->body + run->limb + run->other + get_curplayer_shot_register(6);
    /* the stage unload stores the debrief's weapon of choice after this
     * (lv.c set_favorite_weapon_for_every_player); ask the same question */
    bondinvGetWeaponOfChoice(&right, &left);
    run->weaponRight = right;
    run->weaponLeft = left;
    run->reinforcements = portReinforcementsStageLevelNow();
    run->headshotsOnly = portHeadshotsOnlyStageOn();
    run->date = todayDate();
    run->health = endedHealth;
    run->armor = endedArmor;
}

/* Bond's bars as the stage ends: the debrief shows them for any solo run,
 * one the records do not take included (cheats, 007, an abort, a death). */
static void gatherVitals(void)
{
    endedValid = gamemode == GAMEMODE_SOLO && getPlayerCount() == 1 && !get_is_ramrom_flag()
        && g_CurrentPlayer != NULL;
    if (!endedValid) return;
    endedHealth = g_CurrentPlayer->bonddead ? 0 : portMissionStatsVitalUnits(g_CurrentPlayer->bondhealth);
    endedArmor = portMissionStatsVitalUnits(g_CurrentPlayer->bondarmour);
}

void portMissionStatsStageEnd(s32 stage, s32 allComplete)
{
    s32 mission;
    pendingValid = FALSE;
    debriefNote.valid = FALSE;
    exitCounted = TRUE;
    gatherVitals();
    /* the stock save's rule (end_of_mission_briefing), in solo play only */
    if (gamemode != GAMEMODE_SOLO || getPlayerCount() != 1 || get_is_ramrom_flag()
        || briefingpage < 0 || stage == LEVELID_CUBA || g_AppendCheatSinglePlayer
        || selected_difficulty < DIFFICULTY_AGENT || selected_difficulty > DIFFICULTY_00
        || selected_folder_num < 0 || selected_folder_num >= PORT_MISSION_STATS_FOLDERS) return;
    if (mission_folder_setup_entries[briefingpage].stage_id != stage) return;
    mission = mission_folder_setup_entries[briefingpage].mission_num;
    if (mission < 0 || mission >= PORT_MISSION_STATS_MISSIONS) return;
    gatherRun(&pendingRun);
    pendingFolder = selected_folder_num;
    pendingMission = mission;
    pendingDifficulty = selected_difficulty;
    pendingPrevious = pendingRun.headshotsOnly
        ? portHeadshotsRecordGet(pendingFolder, pendingMission, pendingDifficulty)
        : portMissionStatsShownSeconds(pendingFolder, pendingMission, pendingDifficulty);
    pendingValid = allComplete != 0;
    portMissionStatsRunEnded(pendingFolder, pendingMission, pendingDifficulty, &pendingRun,
        g_CurrentPlayer != NULL && g_CurrentPlayer->bonddead);
    portReinforcementRecordsRunEnded(pendingFolder, pendingMission, pendingDifficulty, &pendingRun,
        g_CurrentPlayer != NULL && g_CurrentPlayer->bonddead);   /* FORK-115: its level's counts */
    fprintf(stderr, "ge: mission stats: folder %d stage %d difficulty %d ended in %d frames (complete %d, kills %d, health %d, armor %d)\n",
        pendingFolder, pendingMission, pendingDifficulty, pendingRun.frames, allComplete != 0, pendingRun.kills,
        pendingRun.health, pendingRun.armor);
}

void portMissionStatsStageExit(s32 stage)
{
    if (!exitCounted) portMissionStatsStageEnd(stage, FALSE);
    exitCounted = FALSE;
}

void portMissionStatsMissionRecorded(void)
{
    if (!pendingValid) return;
    pendingValid = FALSE;
    if (briefingpage < 0 || mission_folder_setup_entries[briefingpage].mission_num != pendingMission
        || selected_folder_num != pendingFolder || selected_difficulty != pendingDifficulty) return;
    debriefNote = portMissionStatsRunCompleted(pendingFolder, pendingMission, pendingDifficulty,
        &pendingRun, pendingPrevious);
    if (portReinforcementRecordsLevelIndex(pendingRun.reinforcements) >= 0) {
        /* a Relentless run races its own level's best (FORK-115) */
        debriefNote = portReinforcementRecordsRunCompleted(pendingFolder, pendingMission, pendingDifficulty,
            &pendingRun);
    }
    fprintf(stderr, "ge: mission stats: recorded, new best %d, delta %d frames%s\n",
        debriefNote.newBest, debriefNote.deltaFrames, debriefNote.deltaWhole ? " (whole seconds)" : "");
}

const PortMissionDebriefNote *portMissionStatsDebriefNote(void)
{
    return &debriefNote;
}

void portMissionStatsDebriefNoteSet(const PortMissionDebriefNote *note)
{
    debriefNote = *note;
}

s32 portMissionStatsDebriefVitals(s32 *health, s32 *armor)
{
    if (!endedValid) return FALSE;
    *health = endedHealth;
    *armor = endedArmor;
    return TRUE;
}
