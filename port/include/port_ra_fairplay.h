/* RetroAchievements fair play (FORK-136, RA-003): whether achievements are
 * active, or paused and why.
 *
 * Owner decision, 2026-12-20 (scripts/port/retro_achievements_plan.md):
 * achievements stay active with aiming down sights, sprint, leaning, Suspend
 * Points and the original game's cheat menu, as on an emulator in casual
 * mode, and pause, with a notice that says why, while a feature that plays
 * the game for the player is on, or one that makes a mission easier than the
 * original beyond those (2026-12-23). A setting that makes it harder never
 * pauses. This file is that list, in one place, and nothing else decides it;
 * scripts/port/ra_fairplay_reviewed.txt holds the decision for every setting.
 *
 * Pure: no game, no rcheevos, no file. port_ra_game.c reads the settings and
 * port_ra_play.c acts on the answer. */
#ifndef PORT_RA_FAIRPLAY_H
#define PORT_RA_FAIRPLAY_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* What pauses achievements, as the game holds it now: a Co-Op mission, then the settings. */
typedef struct PortRaFairInput {
    int coop;             /* a Co-Op mission is loaded: teammates who come back after a death */
    int allow_noclip;     /* Allow Noclip: the Noclip bind flies through walls; now or earlier in this mission */
    int unlock_all;       /* Unlock All: every mission, difficulty and cheat without earning it */
    int enemy_boxes;      /* Enemy Boxes: a box around each guard, through walls */
    int enemy_xray;       /* Enemy X-Ray: guards drawn through walls */
    int explosive_rounds; /* Explosive Rounds: 0 Off, 1 Visual (drawn only), 2 Explosive */
    int ludicrous_sprint; /* Ludicrous Sprint: sprint at five times the speed */
    int reinforcements;   /* Reinforcements: above Original as set, or in the mission as it was loaded */
    int aimbot;           /* ADS Aim Assist at Aimbot: the sights lock onto anyone on screen */
    int fast_reload;      /* Reload Speed: 2x and faster, and Instant */
    int ammo_capacity;    /* Ammo Capacity: above Original, now or earlier in this mission */
    int ammo_pickups;     /* Ammo Pickups: above Original, now or earlier in this mission */
    int damage_cooldown;  /* Damage Cooldown: above Original, now or earlier in this mission */
    int train_patch;      /* Train Patch: a longer bomb timer on Train; now or earlier in this mission */
    int cutscene_actions; /* Cutscene Actions: shots and doors while a mission opens; now or earlier in it */
} PortRaFairInput;

enum {
    PORT_RA_FAIR_ACTIVE = 0, /* achievements are active */
    PORT_RA_FAIR_COOP,       /* not a setting: the mission is played in Co-Op */
    PORT_RA_FAIR_NOCLIP,
    PORT_RA_FAIR_UNLOCK_ALL,
    PORT_RA_FAIR_ENEMY_BOXES,
    PORT_RA_FAIR_ENEMY_XRAY,
    PORT_RA_FAIR_EXPLOSIVE_ROUNDS,
    PORT_RA_FAIR_LUDICROUS_SPRINT,
    PORT_RA_FAIR_REINFORCEMENTS,
    PORT_RA_FAIR_AIMBOT,
    PORT_RA_FAIR_RELOAD_SPEED,
    PORT_RA_FAIR_AMMO_CAPACITY,
    PORT_RA_FAIR_AMMO_PICKUPS,
    PORT_RA_FAIR_DAMAGE_COOLDOWN,
    PORT_RA_FAIR_TRAIN_PATCH,
    PORT_RA_FAIR_CUTSCENE_ACTIONS,
    PORT_RA_FAIR_DEBUG_SWITCH, /* a GE_ variable that changes play is set for this run */
    PORT_RA_FAIR_REASONS
};

/* The name of the first debug switch set in the environment that changes
 * play (GE_CHEATS, GE_INVIS, GE_STAGE and their like), or NULL. get is
 * getenv, or a test's stand-in. A switch lasts the whole run, so the answer
 * does too. A run a harness drives is not a player's at all
 * (portRaRunIsPlayers, port_ra_core.h) and never gets this far. */
const char *portRaFairDebugSwitch(const char *(*get)(const char *name));

/* Why achievements are paused, or PORT_RA_FAIR_ACTIVE. A debug switch comes
 * first, since nothing in the menus can lift it; then Co-Op, which pauses for
 * the whole mission (owner decision, 2026-12-31) and which no setting lifts;
 * then the settings in the order above. Explosive Rounds pauses only at Explosive: Visual draws the
 * blasts and changes nothing a guard feels. Reinforcements pauses above
 * Original (owner decision, 2026-12-23): it sends guards the mission does not
 * have, and a mission loaded with it numbers its props differently, which
 * achievements that read a prop by its number would misread. ADS Aim Assist
 * pauses at Aimbot, and Reload Speed, Ammo Capacity, Ammo Pickups and Damage
 * Cooldown above Original (owner decisions, 2026-12-23). Upstream 1.1.0's
 * Train Patch and Cutscene Actions pause while on (owner decision,
 * 2026-12-31). Allow Noclip, the two ammo settings, Damage Cooldown and those
 * two hold for the mission (port_ra_hold.h). */
int portRaFairPlay(const PortRaFairInput *input, const char *maybe_switch);

/* 1 when a setting kept as a multiplier is above Original: 2 and up, and 0
 * where ZERO_IS_MOST says that it stands for Unlimited or Instant. Ammo
 * Pickups' and Damage
 * Cooldown's 0 is None. 1 is Original and a negative value is a divisor. */
int portRaFairRaised(int value, int zero_is_most);

/* The setting's name as the menus show it ("Enemy X-Ray"), "Co-Op", the switch's own
 * name for PORT_RA_FAIR_DEBUG_SWITCH, "" for PORT_RA_FAIR_ACTIVE. */
const char *portRaFairName(int reason, const char *maybe_switch);

/* The notice's two lines for a reason: what happened, and what lifts it.
 * Allow Noclip, Train Patch, Cutscene Actions, Reinforcements, the two ammo
 * settings and Damage Cooldown have their own second line, since putting them back is not enough before
 * the next mission.
 * Returns 0, with both empty, for PORT_RA_FAIR_ACTIVE or a reason out of
 * range, or when a line does not fit. */
int portRaFairNotice(int reason, const char *maybe_switch, char *title, size_t title_size, char *text,
                     size_t text_size);

#ifdef __cplusplus
}
#endif

#endif
