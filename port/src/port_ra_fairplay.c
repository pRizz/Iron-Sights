/* RetroAchievements fair play: the one list of what pauses achievements
 * (port_ra_fairplay.h, FORK-136, RA-003). Pure. */
#include <stdio.h>

#include "port_ra_fairplay.h"

/* Each of these changes what happens in a mission, or starts one another
 * way than through the menus, when it is set for a run: cheats and
 * invisibility from the environment, a chosen spawn, weapon, stage or
 * random seed, guards that do not think or are sent in on a timer, rooms
 * forced on or off, the simulation's own stepping, and the fixes whose
 * switch brings the old collision back. A switch that only draws, logs,
 * measures or picks a renderer path is not here: it changes nothing an
 * achievement is earned by. The harness variables (GE_FRAMES, GE_BENCH,
 * recorded input and the rest) are portRaRunIsPlayers' list instead: with
 * one of those there is no client at all. */
static const char *const sDebugSwitches[] = {
    "GE_CHEATS",      "GE_INVIS",        "GE_SPAWNXYZ",   "GE_SPAWNWEAPON",          "GE_SPAWNLOOK",
    "GE_GOTO",        "GE_SEED",         "GE_NOAIGOV",    "GE_FORCEROOM",            "GE_ALLROOMS",
    "GE_NOVISCRIPT",  "GE_STAGE",        "GE_STAGE_AFTER", "GE_DIFF",                "GE_MENU",
    "GE_MP",          "GE_KILLBOND",     "GE_PLAYKILL",   "GE_FIXEDTICK",            "GE_TICKMAXSTEP",
    "GE_NOTICKCARRY", "GE_AGRATE",       "GE_AIMLAG",     "GE_AIMISO",               "GE_ANIM_ZERO",
    "GE_OBJTEST",     "GE_BENCH_WEAPON", "GE_LOADTOUR",   "GE_REINFORCEMENTS_EVERY", "GE_REINFORCEMENTS_FORCE",
    "GE_UNWEDGE_OFF", "GE_UNWEDGE_OLDB", "GE_WALLFIX_OFF",
};

/* The settings' names as the menus show them, by reason. */
static const char *const sNames[PORT_RA_FAIR_REASONS] = {
    "", "Co-Op", "Allow Noclip", "Unlock All", "Enemy Boxes", "Enemy X-Ray", "Explosive Rounds", "Ludicrous Sprint",
    "Reinforcements", "ADS Aim Assist", "Reload Speed", "Ammo Capacity", "Ammo Pickups",
    "Damage Cooldown", "Train Patch", "Cutscene Actions", "",
};

const char *portRaFairDebugSwitch(const char *(*get)(const char *name))
{
    size_t i;

    if (get == NULL) {
        return NULL;
    }
    for (i = 0; i < sizeof(sDebugSwitches) / sizeof(sDebugSwitches[0]); i++) {
        if (get(sDebugSwitches[i]) != NULL) {
            return sDebugSwitches[i];
        }
    }
    return NULL;
}

int portRaFairRaised(int value, int zero_is_most)
{
    return value > 1 || (value == 0 && zero_is_most);
}

int portRaFairPlay(const PortRaFairInput *input, const char *maybe_switch)
{
    if (maybe_switch != NULL && maybe_switch[0] != '\0') {
        return PORT_RA_FAIR_DEBUG_SWITCH;
    }
    if (input == NULL) {
        return PORT_RA_FAIR_ACTIVE;
    }
    if (input->coop != 0) {
        return PORT_RA_FAIR_COOP;
    }
    if (input->allow_noclip != 0) {
        return PORT_RA_FAIR_NOCLIP;
    }
    if (input->unlock_all != 0) {
        return PORT_RA_FAIR_UNLOCK_ALL;
    }
    if (input->enemy_boxes != 0) {
        return PORT_RA_FAIR_ENEMY_BOXES;
    }
    if (input->enemy_xray != 0) {
        return PORT_RA_FAIR_ENEMY_XRAY;
    }
    if (input->explosive_rounds >= 2) {
        return PORT_RA_FAIR_EXPLOSIVE_ROUNDS;
    }
    if (input->ludicrous_sprint != 0) {
        return PORT_RA_FAIR_LUDICROUS_SPRINT;
    }
    if (input->reinforcements != 0) {
        return PORT_RA_FAIR_REINFORCEMENTS;
    }
    if (input->aimbot != 0) {
        return PORT_RA_FAIR_AIMBOT;
    }
    if (input->fast_reload != 0) {
        return PORT_RA_FAIR_RELOAD_SPEED;
    }
    if (input->ammo_capacity != 0) {
        return PORT_RA_FAIR_AMMO_CAPACITY;
    }
    if (input->ammo_pickups != 0) {
        return PORT_RA_FAIR_AMMO_PICKUPS;
    }
    if (input->damage_cooldown != 0) {
        return PORT_RA_FAIR_DAMAGE_COOLDOWN;
    }
    if (input->train_patch != 0) {
        return PORT_RA_FAIR_TRAIN_PATCH;
    }
    if (input->cutscene_actions != 0) {
        return PORT_RA_FAIR_CUTSCENE_ACTIONS;
    }
    return PORT_RA_FAIR_ACTIVE;
}

const char *portRaFairName(int reason, const char *maybe_switch)
{
    if (reason == PORT_RA_FAIR_DEBUG_SWITCH) {
        return maybe_switch != NULL ? maybe_switch : "";
    }
    if (reason <= PORT_RA_FAIR_ACTIVE || reason >= PORT_RA_FAIR_REASONS) {
        return "";
    }
    return sNames[reason];
}

int portRaFairNotice(int reason, const char *maybe_switch, char *title, size_t title_size, char *text,
                     size_t text_size)
{
    const char *name = portRaFairName(reason, maybe_switch);
    int n, m;

    if (title == NULL || text == NULL || title_size == 0 || text_size == 0) {
        return 0;
    }
    title[0] = '\0';
    text[0] = '\0';
    if (name[0] == '\0') {
        return 0;
    }
    if (reason == PORT_RA_FAIR_DEBUG_SWITCH) {
        n = snprintf(title, title_size, "%s is set", name);
        m = snprintf(text, text_size, "Start the game without it to earn achievements.");
    } else if (reason == PORT_RA_FAIR_COOP) {
        n = snprintf(title, title_size, "%s mission", name);
        m = snprintf(text, text_size, "Play a mission alone to earn achievements.");
    } else if (reason == PORT_RA_FAIR_REINFORCEMENTS) {
        /* the setting takes effect from the next mission, so turning it off is not enough */
        n = snprintf(title, title_size, "%s is on", name);
        m = snprintf(text, text_size, "Set it to Original and start a mission to earn achievements.");
    } else if (reason == PORT_RA_FAIR_NOCLIP || reason == PORT_RA_FAIR_TRAIN_PATCH
               || reason == PORT_RA_FAIR_CUTSCENE_ACTIONS) {
        /* held for the mission: turning it off is not enough */
        n = snprintf(title, title_size, "%s is on", name);
        m = snprintf(text, text_size, "Turn it off and start a mission to earn achievements.");
    } else if (reason == PORT_RA_FAIR_AMMO_CAPACITY || reason == PORT_RA_FAIR_AMMO_PICKUPS
               || reason == PORT_RA_FAIR_DAMAGE_COOLDOWN) {
        /* held for the mission: the setting may be back at Original already, so no "is" */
        n = snprintf(title, title_size, "%s above Original", name);
        m = snprintf(text, text_size, "Set it to Original and start a mission to earn achievements.");
    } else if (reason == PORT_RA_FAIR_RELOAD_SPEED) {
        n = snprintf(title, title_size, "%s above Original", name);
        m = snprintf(text, text_size, "Set it to Original or slower to earn achievements.");
    } else if (reason == PORT_RA_FAIR_AIMBOT) {
        n = snprintf(title, title_size, "%s at Aimbot", name);
        m = snprintf(text, text_size, "Set it to Heavy or lower to earn achievements.");
    } else {
        n = snprintf(title, title_size, "%s is on", name);
        m = snprintf(text, text_size, "Turn it off to earn achievements.");
    }
    if (n < 0 || (size_t) n >= title_size || m < 0 || (size_t) m >= text_size) {
        title[0] = '\0';
        text[0] = '\0';
        return 0;
    }
    return 1;
}
