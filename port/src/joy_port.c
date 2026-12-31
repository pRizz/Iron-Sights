/**
 * joy_port.c - the "Port" input suite: actions beyond the N64 pad (Reload, Use,
 * Walk/Run, Previous/Next Weapon, Previous/Next Inventory, Crouch, ...).
 *
 * How it is built:
 *   - This file owns the action table (midas.ini [controls] keys and defaults), the
 *     per-poll edge/hold state, and the game-side meaning of every action. It has
 *     NO SDL dependency: video.c parses the key names into scancodes with the same
 *     machinery as the N64 binds and calls portJoyPortPoll() once per pad poll with
 *     one "down" byte per action.
 *   - One-shot actions are LATCHED on the press edge (poll layer) and consumed by
 *     the game tick that acts on them (portJoyPortTake). A latch older than 0.25s
 *     of real time is dropped, so a press made in a menu, while dead or during a
 *     cutscene never fires later.
 *   - Held actions (walk/run) are plain levels.
 *
 * Game semantics. Everything is per pad: the keyboard is pad 0 (a split-screen
 * player's own keyboard feeds its slot the same way, video.c videoGetPadKbm
 * via portJoyPortPollPad), and a controller with a launcher custom map
 * (midas.ini padN_reload=b2 ...) feeds its own slot, so player N reads pad N.
 * All actions are gated by
 * portBondControlsLive() in bondview2.c, so nothing fires during pause, the
 * watch, death, cutscenes or locked controls.
 *   reload         attempt_reload_item_in_hand(GUNRIGHT/GUNLEFT): what a B tap does
 *                  when nothing is there to use, without the use.
 *   use            injects the game's own B tap (moveData.btap in
 *                  bondviewProcessInput), so tank enter/exit, doors and every other
 *                  B use path work, and suppresses only the lv.c "nothing to use ->
 *                  reload" fallback for that tap.
 *   walk / sprint  the Walk / Sprint bind (Left Shift) multiplies on-foot
 *                  forward/sideways speed by 1.5 with [display] sprint=1
 *                  (default), or by 0.5 with sprint=0. [display]
 *                  ludicrous_sprint=1 (default 0) makes the sprint 5x.
 *                  Aiming and crouching prevent sprinting; ADS keeps its own
 *                  half-speed movement.
 *                  Applied in MoveBond before knockback, for all input devices.
 *   sprint_toggle  click to sprint (the controller layouts' left stick click):
 *                  the same boost as a held Walk / Sprint, latched until the
 *                  player stops moving, presses again, aims or crouches
 *                  (port_sprint_toggle.h). Nothing while Sprint is off.
 *   prev/next weapon  moveData.weaponBackOffset / weaponForwardOffset in
 *                  bondviewProcessInput, exactly the A-tap / A+Z paths (gun.c
 *                  backstep_/advance_through_inventory), so the MP golden-gun lock
 *                  and the gadget->last-gun snap-back behave as on N64.
 *   prev/next inventory  walks the watch's own item list
 *                  (bondinvCountTotalItemsInInv / bondinvGetTextbyInvIndex) from the
 *                  equipped index to the next/previous entry in the scroll
 *                  WHITELIST (sInvScrollItems: gadgets with a real in-hand use; keys,
 *                  documents and tapes are skipped) and equips it with the animated
 *                  switch request. While a whitelisted item is in the right hand its
 *                  name is drawn in the left-hand ammo slot (portJoyPortGadgetHudName,
 *                  gunfire.c generate_ammo_total_microcode).
 *   detonate       remote mines in hand: moveData.detonating, the vanilla A+B chord
 *                  as one press (portJoyPortDetonate at the use-tap site in
 *                  bondviewProcessInput). [input] detonate_use_reload=1 (default)
 *                  lets use / reload fire it too while mines are held.
 *   crouch_toggle  press: moveData.crouchDown when standing, crouchUp when squatting
 *                  -> currentPlayerAdjustCrouchPos(-2/+2), the aim-mode + stick-down
 *                  duck without needing aim mode.
 *   crouch_hold    squat while held, stand on release (a release that lands while
 *                  controls are not live is remembered and done on the next live
 *                  tick).
 *
 * Harness: GE_JOYPORT_AUTO="<action>:<poll>[,<action>:<poll>...]" presses an
 * action for one poll at that poll count (headless proof, no keyboard);
 * GE_JOYPORT_DBG=1 logs every action with the state it changed.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ultra64.h>
#include <str.h>
#include "port_input.h"
#include "port_joyport.h"
#include "game/bondview.h"
#include "game/bondinv.h"
#include "game/gun.h"
#include "game/player.h"
#include "game/chrai.h"
#include "game/lv.h"
#include "port_ads.h"
#include "port_knife_ads.h"
#include "port_wardrobe.h"
#include "port_hud.h"
#include "port_hit_sound.h"
#include "port_hitmap.h"
#include "port_ads_accuracy.h"
#include "port_ads_aim_assist.h"
#include "port_wallhack.h"
#include "port_gun_kick.h"
#include "port_tracers.h"
#include "port_reload_speed.h"
#include "port_ammo_capacity.h"
#include "port_ammo_pickups.h"
#include "port_knockback.h"
#include "port_damage_cooldown.h"
#include "port_indestructible_props.h"
#include "port_number_format.h"
#include "port_noclip.h"
#include "port_lean.h"
#include "port_fog.h"
#include "port_debug_pos.h" /* FORK-084 */
#include "port_skip_intro.h" /* FORK-121 */
#ifdef GE_RETROACHIEVEMENTS
s32 portRaOptionGet(const char *key, s32 *value); /* port_ra_game.c (FORK-136): the Achievements page's settings */
s32 portRaOptionSet(const char *key, s32 value);
#endif
#include "port_graphics.h" /* FORK-082 */
#include "port_explosive_rounds.h"
#include "port_snow_impacts.h"
#include "port_reinforcements.h"
#include "port_headshots_only.h"
#include "port_dead_bodies.h"
#include "port_projectile_arc.h"
#include "port_sprint_toggle.h"
#include "port_sprint_feedback.h"
#include "port_pose_lab.h" /* FORK-113: no effect outside a lab build */
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
extern s32 portWebTouchOptionGet(const char *key, s32 *out); /* port/web/touch.c, FORK-079 */
extern s32 portWebTouchOptionSet(const char *key, s32 value);
#endif
#include "joy.h"
#include <os_extension.h>

/* port_console.c: same output as the fprintf(stderr, ...) this replaced,
 * plus a silent copy in the tilde console ring (spec section 7). */
extern void portConLogf(const char *fmt, ...);

/* ---- action table --------------------------------------------------------- */

/* The actions are PORT_ACTIONS in port_joyport.h: the PORTACT_* ids, their
 * midas.ini keys, default keys and whether each is a latched press or a held
 * level. Append-only: the pad-map rows of the input layer and the launcher's
 * BindDefs index the table by position. Notes on the rows:
 *
 *   defaults        the owner's keyboard layout: use on E replaces B in play,
 *                   the wheel replaces A (wheel UP = previous, DOWN = next); the
 *                   N64 a/b/analog/dpad slots ship unbound (video.c sBindInfo)
 *   run             retired with Always Walk; the slot stays because the table
 *                   is indexed
 *   walk_toggle     retired (was CapsLock); flips nothing
 *   watch_prev/next the watch (pause) menu's page left / right, the L / R
 *                   trigger role, as a Port bind because the mouse-bound aim
 *                   (R) is muted while the watch is up. SDL's "," is the list
 *                   separator, hence "Comma" (video.c sSepKeyNames)
 *   watch_objectives pause straight onto the watch's Briefing (objectives)
 *                   page; again = close
 *   detonate        remote mines: the N64's A+B as one button. use / reload
 *                   also trigger it while mines are held (sDetonateUseReload)
 *   zoom_in/out     appended because the C buttons that zoom on N64 are not
 *                   bound on a modern pad. HELD levels, not taps. Unbound by
 *                   default: the C buttons still zoom on the shipped keyboard
 *                   layout, so a default would give one key two jobs. Lean
 *                   stays on the Move input in aim mode, as on N64; Leaning
 *                   (FORK-073) has its own lean_left / lean_right below
 *   menu_accept/back menu-only. Nothing in play takes them, so an unclaimed
 *                   press expires by itself. Unbound: use and the gadget
 *                   buttons already do both jobs, these exist so a player can
 *                   move them separately
 *   mouse_unlock    keyboard only; F1 has always been this key and is now just
 *                   a default. It must work on every menu, so video.c reads the
 *                   key directly (portVideoMouseUnlockPressed); it is listed
 *                   here only so the ini and rebind code treat it as a bind
 *   classic_toggle  keyboard default Tab. Like mouse_unlock it skips the latch
 *                   machinery: video.c takes the edge off the key
 *                   (portVideoClassicTogglePressed), bondview2.c acts on it
 *   watch_up/down   the vertical twin of watch_prev / watch_next, injected as
 *                   D-pad up / down edges while the watch is open. The arrow
 *                   keys are free on the shipped layout (look_* ship unbound)
 *                   and nothing outside the watch takes these presses
 *   gyro_recenter   GYRO AIMING (input_gyro.c): re-average the pad's still rate
 *                   into its bias. Unbound; taken by the input poll, not a
 *                   player's tick, and never a cutscene skip
 *   screenshot      (Murk 2026-11-01) the main window to Data/Screenshots
 *   pause           (Murk 2026-11-01, GitHub #108) Escape's job as a bind: open
 *                   / close the watch, or the MP pause menu. Unbound: binding
 *                   Return here makes Return pause while start=Return stays the
 *                   menus' confirm
 *   chat            (proto 80, netchat.c) open the online text chat line,
 *                   default T, no pad default. Taken by netChatTick, a
 *                   spectator's too. Index 26: past the 16 the usercmd carries,
 *                   so it never goes on the wire
 *
 * The fork's rows, after upstream's:
 *
 *   aim_down_sights unbound: Aim (Mouse Right) already supplies ADS
 *   suspend_points, quicksave, quickload, undo_load
 *                   F6, F5, F9 and F8. No suspend points in the browser, where
 *                   undo_load ships unbound and F8 is Graphics Compare's
 *   noclip          (FORK-072) flies only with Allow Noclip on. N is free on the
 *                   shipped layout; pads ship unbound
 *   noclip_up/down  held rise / fall while flying. Space is free in play;
 *                   crouch_hold (Left Ctrl) already falls, so down ships unbound
 *   lean_left/right (FORK-073) held stock lean, with Leaning on. Z and C are free
 *                   on the shipped layout (Q / E are gadgets and use)
 *   sprint_toggle   (FORK-006) click-to-sprint. Shift already holds Walk /
 *                   Sprint; the controller layouts bind the left stick click
 *   toggle_tone_mapping ... graphics_look_next
 *                   (FORK-082) the Graphics page's toggles, in port_graphics.h
 *                   PORT_GFX_KEY_* order; keyboard F-keys, pads ship unbound.
 *                   F2-F4, F7 and F11 are free on the shipped layout. The
 *                   browser keeps F2 (the launcher's Controls; HDR Output does
 *                   not exist there) and F11 (its fullscreen), so Compare takes
 *                   F8 there. Every Graphics slider in play: Home / End pick
 *                   it, Page Up / Page Down step it, Insert is the next Look
 *                   (those five only act in the console otherwise)
 *   achievement_challenges
 *                   (FORK-136, GE_RETROACHIEVEMENTS builds only) opens the
 *                   achievement challenges under way into cards and closes
 *                   them (port_ra_game.c takes it). H is free on the shipped
 *                   layout. It is the last, so every action before it keeps
 *                   its number in every build
 */
static const struct {
    const char *name;    /* midas.ini key */
    const char *defkeys; /* default value (same syntax as the N64 binds) */
    s32 oneshot;         /* 1 = latched press, 0 = held level */
} sPortActs[PORTACT_COUNT] = {
#define X(id, name, defkeys, oneshot) [PORTACT_##id] = { name, defkeys, oneshot },
    PORT_ACTIONS(X)
#undef X
};

/* [input] detonate_use_reload (default ON): with remote mines in the right
 * hand a use or reload press DETONATES instead of using / reloading - the
 * two keys a mine has no other job for. Off = only the detonate bind. */
static s32 sDetonateUseReload = 1;

/* [input] mine_switch_on_trigger (default OFF = vanilla): 0 = throwing the
 * last remote mine switches to the detonator as soon as the trigger is let go
 * (gunfire.c, Rare's autoadvance_on_deplete_all_ammo). 1 = the hand stays on
 * the empty mine slot - A+B / the detonate bind still set the mines off - and
 * only the next trigger press switches to the detonator. Per player:
 * padN_mine_switch_on_trigger (sPadMineSwitchOwn), online the owner's userinfo
 * (portMineSwitchOnTrigger below). */
static s32 sMineSwitchOnTrigger = 0;

/* [input] shoot_next_prev (default ON): the N64's A+Z chord for the port
 * binds. While next_weapon (or next_inventory) is held, each shoot tap steps
 * BACK one weapon (gadget) and does not fire, so a layout with no
 * prev_weapon / prev_inventory bind (Standard) can still go back.
 * bondviewProcessInput reports shoot each tick (portJoyPortShootChord). */
static s32 sShootNextPrev = 1;
static s32 sAimMode = 1; /* [display] aim_mode: 1 = ADS, 0 = red reticle */
static s32 sDualAds = PORT_DUAL_ADS_DEFAULT; /* [display] dual_ads (FORK-108): ADS with a gun in each hand */
static s32 sSprint = 1;  /* [display] sprint: the Walk bind sprints instead */
static s32 sLudicrousSprint = 0; /* [display] ludicrous_sprint: sprint at 5x, not 1.5x */
static s32 sShootPrev[8];   /* shoot was down last tick */
static s32 sShootTap[8];    /* shoot went down this tick */
/* [input] no_aim_crouch (default OFF = vanilla): 1 = aim + down no longer
 * crouches (bondview2.c); the crouch binds still do. */
static s32 sNoAimCrouch = 0;
/* [input] cutscene_actions (default OFF = vanilla): 1 = shoot and use work
 * during the intro cameras, as the 2.x control styles' second pad always did,
 * and those two no longer skip them (bondview2.c portCutsceneActionsLive). */
static s32 sCutsceneActions = 0;
static s32 joyPortPad(void);

/* Per pad: the keyboard feeds pad 0 (video.c portJoyPortPoll) and a controller
 * with a launcher custom map feeds its own slot (input_pc.c
 * portJoyPortPadDown), both OR-ed into sPending. libultra_shim commits once per
 * pad poll (portJoyPortPollCommit), and consumers index by get_cur_playernum(),
 * so player N is pad N. */
#define PORT_PADS 8   /* 0-3 physical; 4-7 the virtual pads of online seats 4-7 (joy.h JOY_SEATS) */
static u8  sPending[PORT_PADS][PORTACT_COUNT];  /* "down" bits gathered this poll */
static u8  sPrevDown[PORT_PADS][PORTACT_COUNT];
static u8  sHeld[PORT_PADS][PORTACT_COUNT];
static u32 sLatchPoll[PORT_PADS][PORTACT_COUNT]; /* poll count of the latched press; 0 = none */
/* osGetTime at the latched press. Staleness is judged in real time rather than
 * poll count, because the render-thread pump free-spins and would expire
 * presses before any tick could take them. It is the full 64-bit osGetTime: the
 * u32 osGetCount wraps every 91.6s and would make a stale latch look fresh
 * again. */
static OSTime sLatchCount[PORT_PADS][PORTACT_COUNT];
/* Presses outstanding per one-shot: every edge increments and portJoyPortTake
 * hands them out one per call, so a fast wheel flick becomes several weapon
 * steps instead of losing presses between 60 Hz ticks. Capped so a stuck pump
 * cannot bank a burst; staleness is judged from the newest edge. */
#define PORT_LATCH_MAX_PENDING 8
static u8  sLatchN[PORT_PADS][PORTACT_COUNT];
static u32 sPollCount;
static s32 sAlwaysWalk[PORT_PADS];    /* per pad, so one player's Walk Toggle
                                       * cannot flip it for all.
                                       * 0 = Always Run (walk = hold Walk), 1 = Always Walk */
/* Per-player overrides of the global settings: [input] padN_always_walk /
 * padN_detonate_use_reload, where -1 = no key (follow the global) and 0 / 1 =
 * this player's own answer. It is a tri-state so the order of keys in midas.ini
 * cannot matter: the global key skips any pad that has its own. */
static s32 sPadAlwaysWalkOwn[PORT_PADS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static s32 sPadDetonateOwn[PORT_PADS]   = { -1, -1, -1, -1, -1, -1, -1, -1 };
/* padN_look_updown, same sense as the global [display] look_updown (1 =
 * upright, 0 = reverse). Read in options.c (portPlayerLookUpright) with two or
 * more players only, so a multiplayer pick never turns a solo game upside down. */
static s32 sPadLookOwn[PORT_PADS]       = { -1, -1, -1, -1, -1, -1, -1, -1 };
/* padN_look_ahead: Rare's Look Ahead per player, read in options.c
 * (portPlayerLookAhead) with two or more players only, like look_updown above.
 * -1 = follow the global. */
static s32 sPadLookAheadOwn[PORT_PADS]  = { -1, -1, -1, -1, -1, -1, -1, -1 };
/* padN_auto_aim: Rare's Auto-Aim per player, read by front.c
 * copy_aim_settings_to_playerdata when the Multiplayer Options row is PP. */
static s32 sPadAutoAimOwn[PORT_PADS]    = { -1, -1, -1, -1, -1, -1, -1, -1 };
/* padN_mine_switch_on_trigger: -1 = follow the global, as detonate above */
static s32 sPadMineSwitchOwn[PORT_PADS] = { -1, -1, -1, -1, -1, -1, -1, -1 };
static s32 sDbg = -1;

static s32 joyPortDbg(void)
{
    if (sDbg < 0) {
        sDbg = getenv("GE_JOYPORT_DBG") != NULL;
    }
    return sDbg;
}

s32 portJoyPortBindCount(void)
{
    return PORTACT_COUNT;
}

const char *portJoyPortBindName(s32 i)
{
    return (i >= 0 && i < PORTACT_COUNT) ? sPortActs[i].name : NULL;
}

const char *portJoyPortBindDefault(s32 i)
{
    return (i >= 0 && i < PORTACT_COUNT) ? sPortActs[i].defkeys : "";
}

s32 portJoyPortAlwaysWalk(void)
{
    return sAlwaysWalk[0]; /* ini / Port Options value = pad 0's; the bind is per pad */
}

/** Always Walk is retired: walk is the held Walk / Sprint bind. sAlwaysWalk stays
  * 0, the always_walk / padN_always_walk
 * keys from older midas.ini files or profiles are accepted and ignored, and the
 * PORTACT_* entries stay because the table is append-only. */
static void joyPortSetAlwaysWalkAll(s32 v)
{
    (void) v;
    (void) sPadAlwaysWalkOwn;
}

/* "auto" (or anything not a number) = no answer of their own */
static s32 joyPortOwnValue(const char *value)
{
    return (value[0] >= '0' && value[0] <= '9') ? (atoi(value) != 0) : -1;
}

/** midas.ini keys this module owns besides the binds; returns 1 when consumed. */
s32 portJoyPortSetOption(const char *key, const char *value)
{
#ifdef GE_VIDEO
    extern s32 portMissionHintsOptionSet(const char *, s32);
    if (portMissionHintsOptionSet(key, atoi(value))) return 1;
#endif
    if (portKnifeAdsOptionSet(key, atoi(value))) return 1;
    if (portAdsHandsOptionSet(key, atoi(value))) return 1;
    if (portHudOptionSet(key, atoi(value))) return 1;
    if (portHitSoundOptionSet(key, atoi(value))) return 1;
    if (portHitMapOptionSet(key, atoi(value))) return 1;
    if (portAdsAccuracyOptionSet(key, atoi(value))) return 1;
    if (portAimAssistOptionSet(key, atoi(value))) return 1; /* FORK-109 */
    if (portWallhackOptionSet(key, atoi(value))) return 1; /* FORK-110 */
    if (portGunKickOptionSet(key, atoi(value))) return 1;
    if (portTracerOptionSet(key, atoi(value))) return 1;
    if (portReloadSpeedOptionSet(key, atoi(value))) return 1;
    if (portAmmoCapacityOptionSet(key, atoi(value))) return 1; /* FORK-099 */
    if (portAmmoPickupsOptionSet(key, atoi(value))) return 1; /* FORK-135 */
    if (portKnockbackOptionSet(key, atoi(value))) return 1; /* FORK-137 */
    if (portDamageCooldownOptionSet(key, atoi(value))) return 1; /* FORK-143 */
    if (portIndestructiblePropsOptionSet(key, atoi(value))) return 1; /* FORK-141 */
    if (portNumberFormatOptionSet(key, atoi(value))) return 1; /* FORK-100 */
    if (portNoclipOptionSet(key, atoi(value))) return 1;
    if (portLeanOptionSet(key, atoi(value))) return 1;
    if (portFogOptionSet(key, atoi(value))) return 1;
    if (portDebugPosOptionSet(key, atoi(value))) return 1; /* FORK-084 */
    if (portSkipIntroOptionSet(key, atoi(value))) return 1; /* FORK-121 */
#ifdef GE_RETROACHIEVEMENTS
    if (portRaOptionSet(key, atoi(value))) return 1; /* FORK-136 */
#endif
    if (portGraphicsOptionSet(key, atoi(value))) return 1; /* FORK-082 */
    if (portExplosiveRoundsOptionSet(key, atoi(value))) return 1;
    if (portSnowImpactsOptionSet(key, atoi(value))) return 1; /* FORK-144 */
    if (portReinforcementsOptionSet(key, atoi(value))) return 1;
    if (portHeadshotsOnlyOptionSet(key, atoi(value))) return 1;
    if (portDeadBodiesOptionSet(key, atoi(value))) return 1;
    if (portProjectileArcOptionSet(key, atoi(value))) return 1;
    if (portSprintFeedbackOptionSet(key, atoi(value))) return 1;
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    if (portWebTouchOptionSet(key, atoi(value))) return 1; /* FORK-079 */
#endif
    if (strcmp(key, "sprint") == 0) {
        sSprint = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "ludicrous_sprint") == 0) {
        sLudicrousSprint = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "aim_mode") == 0) {
        sAimMode = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "dual_ads") == 0) {
        sDualAds = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "always_walk") == 0) {
        joyPortSetAlwaysWalkAll(atoi(value) != 0);
        return 1;
    }
    if (strcmp(key, "detonate_use_reload") == 0) {
        sDetonateUseReload = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "mine_switch_on_trigger") == 0) {
        sMineSwitchOnTrigger = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "shoot_next_prev") == 0) {
        sShootNextPrev = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "no_aim_crouch") == 0) {
        sNoAimCrouch = atoi(value) != 0;
        return 1;
    }
    if (strcmp(key, "cutscene_actions") == 0) {
        sCutsceneActions = atoi(value) != 0;
        return 1;
    }
    /* padN_<the same two>: input_pc.c's padN_ arm is asked first and turns
     * these down (they are not pad controls), so they arrive here */
    if (strncmp(key, "pad", 3) == 0 && key[3] >= '1' && key[3] <= '4' && key[4] == '_') {
        const s32 pad = key[3] - '1';

        if (strcmp(key + 5, "always_walk") == 0) {
            return 1;   /* retired with always_walk - accepted, ignored */
        }
        if (strcmp(key + 5, "detonate_use_reload") == 0) {
            sPadDetonateOwn[pad] = joyPortOwnValue(value);
            return 1;
        }
        if (strcmp(key + 5, "look_updown") == 0) {
            sPadLookOwn[pad] = joyPortOwnValue(value);
            return 1;
        }
        if (strcmp(key + 5, "look_ahead") == 0) {
            sPadLookAheadOwn[pad] = joyPortOwnValue(value);
            return 1;
        }
        if (strcmp(key + 5, "auto_aim") == 0) {
            sPadAutoAimOwn[pad] = joyPortOwnValue(value);
            return 1;
        }
        if (strcmp(key + 5, "mine_switch_on_trigger") == 0) {
            sPadMineSwitchOwn[pad] = joyPortOwnValue(value);
            return 1;
        }
    }
    {   /* [input] playerN_profile: who is sitting where (port_profiles.c) */
        extern s32 portProfileIniKey(const char *key, const char *value);

        return portProfileIniKey(key, value);
    }
}

s32 portJoyPortDetonateUseReload(void)
{
    return sDetonateUseReload;
}

s32 portJoyPortMineSwitchOnTrigger(void)
{
    return sMineSwitchOnTrigger;
}

s32 portJoyPortShootNextPrev(void)
{
    return sShootNextPrev;
}

s32 portJoyPortNoAimCrouch(void)
{
    return sNoAimCrouch;
}

s32 portJoyPortCutsceneActions(void)
{
    return sCutsceneActions;
}

/** bondviewProcessInput, every tick before the trigger is used: `held` = this
 * player's shoot button is down. Returns 1 while next weapon or next gadget
 * is held with the chord on, so the caller holds fire (vanilla drops the
 * trigger while A is held). */
s32 portJoyPortShootChord(s32 held)
{
    s32 pad = joyPortPad();

    if (pad < 0) {
        return 0;
    }
    sShootTap[pad] = held && !sShootPrev[pad];
    sShootPrev[pad] = held;
    /* sPrevDown, not sHeld: next_weapon / next_inventory are one-shots, and
     * sHeld is only kept for held actions (portJoyPortPollCommit) */
    return sShootNextPrev && (sPrevDown[pad][PORTACT_NEXT_WEAPON] || sPrevDown[pad][PORTACT_NEXT_INV]);
}

/* the chord: a shoot tap while this next action is held = one step back */
static s32 joyPortChordBack(s32 pad, s32 act)
{
    return sShootNextPrev && sShootTap[pad] && sPrevDown[pad][act];
}

/** What is in force for one player: `which` is a PORTJOY_PADOPT_* (port_joyport.h).
 * LOOK_UPDOWN, LOOK_AHEAD and AUTO_AIM answer the player's OWN value or -1 for none; the
 * global they fall back to lives in options.c (portPlayerLookUpright /
 * portPlayerLookAhead). */
s32 portJoyPortPadOptGet(s32 pad, s32 which)
{
    if (pad < 0 || pad >= PORT_PADS) {
        return 0;
    }
    if (which == PORTJOY_PADOPT_ALWAYS_WALK) {
        return sAlwaysWalk[pad];
    }
    if (which == PORTJOY_PADOPT_LOOK_UPDOWN) {
        return sPadLookOwn[pad];
    }
    if (which == PORTJOY_PADOPT_LOOK_AHEAD) {
        return sPadLookAheadOwn[pad];
    }
    if (which == PORTJOY_PADOPT_AUTO_AIM) {
        return sPadAutoAimOwn[pad];
    }
    if (which == PORTJOY_PADOPT_MINE_SWITCH) {
        return (sPadMineSwitchOwn[pad] >= 0) ? sPadMineSwitchOwn[pad] : sMineSwitchOnTrigger;
    }
    return (sPadDetonateOwn[pad] >= 0) ? sPadDetonateOwn[pad] : sDetonateUseReload;
}

/** ...and set it as that player's OWN answer: live, and [input] padN_<key>
 * in midas.ini (portVideoIniSetKey comes back in through portJoyPortSetOption). */
void portJoyPortPadOptSet(s32 pad, s32 which, s32 v)
{
    extern s32 portVideoIniSetKey(const char *key, const char *value);
    char key[40];

    if (pad < 0 || pad >= PORT_PADS) {
        return;
    }
    snprintf(key, sizeof(key), "pad%d_%s", (int) pad + 1,
             (which == PORTJOY_PADOPT_ALWAYS_WALK) ? "always_walk" : (which == PORTJOY_PADOPT_LOOK_UPDOWN) ? "look_updown"
             : (which == PORTJOY_PADOPT_LOOK_AHEAD) ? "look_ahead" : (which == PORTJOY_PADOPT_AUTO_AIM) ? "auto_aim"
             : (which == PORTJOY_PADOPT_MINE_SWITCH) ? "mine_switch_on_trigger" : "detonate_use_reload");
    portVideoIniSetKey(key, v ? "1" : "0");
}


/** Port Options bridge (port_options.c): the same keys as integers. */
s32 portJoyPortOptionGet(const char *key, s32 *out)
{
#ifdef GE_VIDEO
    extern s32 portMissionHintsOptionGet(const char *, s32 *);
    if (portMissionHintsOptionGet(key, out)) return 1;
#endif
    if (portKnifeAdsOptionGet(key, out)) return 1;
    if (portAdsHandsOptionGet(key, out)) return 1;
    if (portHudOptionGet(key, out)) return 1;
    if (portHitSoundOptionGet(key, out)) return 1;
    if (portHitMapOptionGet(key, out)) return 1;
    if (portAdsAccuracyOptionGet(key, out)) return 1;
    if (portAimAssistOptionGet(key, out)) return 1; /* FORK-109 */
    if (portWallhackOptionGet(key, out)) return 1; /* FORK-110 */
    if (portGunKickOptionGet(key, out)) return 1;
    if (portTracerOptionGet(key, out)) return 1;
    if (portReloadSpeedOptionGet(key, out)) return 1;
    if (portAmmoCapacityOptionGet(key, out)) return 1; /* FORK-099 */
    if (portAmmoPickupsOptionGet(key, out)) return 1; /* FORK-135 */
    if (portKnockbackOptionGet(key, out)) return 1; /* FORK-137 */
    if (portDamageCooldownOptionGet(key, out)) return 1; /* FORK-143 */
    if (portIndestructiblePropsOptionGet(key, out)) return 1; /* FORK-141 */
    if (portNumberFormatOptionGet(key, out)) return 1; /* FORK-100 */
    if (portNoclipOptionGet(key, out)) return 1;
    if (portLeanOptionGet(key, out)) return 1;
    if (portFogOptionGet(key, out)) return 1;
    if (portDebugPosOptionGet(key, out)) return 1; /* FORK-084 */
    if (portSkipIntroOptionGet(key, out)) return 1; /* FORK-121 */
#ifdef GE_RETROACHIEVEMENTS
    if (portRaOptionGet(key, out)) return 1; /* FORK-136 */
#endif
    if (portGraphicsOptionGet(key, out)) return 1; /* FORK-082 */
    if (portExplosiveRoundsOptionGet(key, out)) return 1;
    if (portSnowImpactsOptionGet(key, out)) return 1; /* FORK-144 */
    if (portReinforcementsOptionGet(key, out)) return 1;
    if (portHeadshotsOnlyOptionGet(key, out)) return 1;
    if (portDeadBodiesOptionGet(key, out)) return 1;
    if (portProjectileArcOptionGet(key, out)) return 1;
    if (portSprintFeedbackOptionGet(key, out)) return 1;
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    if (portWebTouchOptionGet(key, out)) return 1; /* FORK-079 */
#endif
    if (strcmp(key, "sprint") == 0) {
        *out = sSprint;
        return 1;
    }
    if (strcmp(key, "ludicrous_sprint") == 0) {
        *out = sLudicrousSprint;
        return 1;
    }
    if (strcmp(key, "aim_mode") == 0) {
        *out = sAimMode;
        return 1;
    }
    if (strcmp(key, "dual_ads") == 0) {
        *out = sDualAds;
        return 1;
    }
    if (strcmp(key, "detonate_use_reload") == 0) {
        *out = sDetonateUseReload;
        return 1;
    }
    if (strcmp(key, "mine_switch_on_trigger") == 0) {
        *out = sMineSwitchOnTrigger;
        return 1;
    }
    if (strcmp(key, "shoot_next_prev") == 0) {
        *out = sShootNextPrev;
        return 1;
    }
    if (strcmp(key, "no_aim_crouch") == 0) {
        *out = sNoAimCrouch;
        return 1;
    }
    if (strcmp(key, "cutscene_actions") == 0) {
        *out = sCutsceneActions;
        return 1;
    }
    return 0;
}

s32 portJoyPortOptionSet(const char *key, s32 v)
{
#ifdef GE_VIDEO
    extern s32 portMissionHintsOptionSet(const char *, s32);
    if (portMissionHintsOptionSet(key, v)) return 1;
#endif
    if (portKnifeAdsOptionSet(key, v)) return 1;
    if (portAdsHandsOptionSet(key, v)) return 1;
    if (portHudOptionSet(key, v)) return 1;
    if (portHitSoundOptionSet(key, v)) return 1;
    if (portHitMapOptionSet(key, v)) return 1;
    if (portAdsAccuracyOptionSet(key, v)) return 1;
    if (portAimAssistOptionSet(key, v)) return 1; /* FORK-109 */
    if (portWallhackOptionSet(key, v)) return 1; /* FORK-110 */
    if (portGunKickOptionSet(key, v)) return 1;
    if (portTracerOptionSet(key, v)) return 1;
    if (portReloadSpeedOptionSet(key, v)) return 1;
    if (portAmmoCapacityOptionSet(key, v)) return 1; /* FORK-099 */
    if (portAmmoPickupsOptionSet(key, v)) return 1; /* FORK-135 */
    if (portKnockbackOptionSet(key, v)) return 1; /* FORK-137 */
    if (portDamageCooldownOptionSet(key, v)) return 1; /* FORK-143 */
    if (portIndestructiblePropsOptionSet(key, v)) return 1; /* FORK-141 */
    if (portNumberFormatOptionSet(key, v)) return 1; /* FORK-100 */
    if (portNoclipOptionSet(key, v)) return 1;
    if (portLeanOptionSet(key, v)) return 1;
    if (portFogOptionSet(key, v)) return 1;
    if (portDebugPosOptionSet(key, v)) return 1; /* FORK-084 */
    if (portSkipIntroOptionSet(key, v)) return 1; /* FORK-121 */
#ifdef GE_RETROACHIEVEMENTS
    if (portRaOptionSet(key, v)) return 1; /* FORK-136 */
#endif
    if (portGraphicsOptionSet(key, v)) return 1; /* FORK-082 */
    if (portExplosiveRoundsOptionSet(key, v)) return 1;
    if (portSnowImpactsOptionSet(key, v)) return 1; /* FORK-144 */
    if (portReinforcementsOptionSet(key, v)) return 1;
    if (portHeadshotsOnlyOptionSet(key, v)) return 1;
    if (portDeadBodiesOptionSet(key, v)) return 1;
    if (portProjectileArcOptionSet(key, v)) return 1;
    if (portSprintFeedbackOptionSet(key, v)) return 1;
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    if (portWebTouchOptionSet(key, v)) return 1; /* FORK-079 */
#endif
    if (strcmp(key, "sprint") == 0) {
        sSprint = v != 0;
        return 1;
    }
    if (strcmp(key, "ludicrous_sprint") == 0) {
        sLudicrousSprint = v != 0;
        return 1;
    }
    if (strcmp(key, "aim_mode") == 0) {
        sAimMode = v != 0;
        return 1;
    }
    if (strcmp(key, "dual_ads") == 0) {
        sDualAds = v != 0;
        return 1;
    }
    if (strcmp(key, "always_walk") == 0) {
        joyPortSetAlwaysWalkAll(v != 0);
        return 1;
    }
    if (strcmp(key, "detonate_use_reload") == 0) {
        sDetonateUseReload = v != 0;
        return 1;
    }
    if (strcmp(key, "mine_switch_on_trigger") == 0) {
        sMineSwitchOnTrigger = v != 0;
        return 1;
    }
    if (strcmp(key, "shoot_next_prev") == 0) {
        sShootNextPrev = v != 0;
        return 1;
    }
    if (strcmp(key, "no_aim_crouch") == 0) {
        sNoAimCrouch = v != 0;
        return 1;
    }
    if (strcmp(key, "cutscene_actions") == 0) {
        sCutsceneActions = v != 0;
        return 1;
    }
    return 0;
}

/* ---- harness: GE_JOYPORT_AUTO ------------------------------------------- */

#define AUTO_MAX 16
static s32 sAutoAct[AUTO_MAX];
static u32 sAutoPoll[AUTO_MAX];
static s32 sAutoCount = -1;

static void joyPortAutoParse(void)
{
    const char *e;
    sAutoCount = 0;
    e = getenv("GE_JOYPORT_AUTO");
    while (e != NULL && *e != '\0' && sAutoCount < AUTO_MAX) {
        char name[32];
        s32 n = 0, i;
        while (*e != '\0' && *e != ':' && *e != ',' && n < (s32) sizeof(name) - 1) {
            name[n++] = *e++;
        }
        name[n] = '\0';
        if (*e == ':') {
            e++;
            for (i = 0; i < PORTACT_COUNT; i++) {
                if (strcmp(name, sPortActs[i].name) == 0) {
                    sAutoAct[sAutoCount] = i;
                    sAutoPoll[sAutoCount] = (u32) atoi(e);
                    sAutoCount++;
                    break;
                }
            }
            if (i == PORTACT_COUNT) {
                portConLogf("ge: GE_JOYPORT_AUTO: unknown action \"%s\"\n", name);
            }
            while (*e != '\0' && *e != ',') e++;
        }
        if (*e == ',') e++;
    }
}

/* ---- poll layer (called by video.c once per pad poll) ------------------- */

/**
 * video.c, keyboard: down[i] = 1 if any key bound to action i is held this
 * poll. Gathered into pad 0's pending set; the edge/latch work happens in
 * portJoyPortPollCommit.
 */
#define joyPortSpectating() 0

void portJoyPortPoll(const u8 *down)
{
    s32 i;
    if (joyPortSpectating()) {
        if (down[PORTACT_CHAT]) {
            sPending[0][PORTACT_CHAT] = 1;   /* a spectator chats too (netchat.c) */
        }
        return;
    }
    for (i = 0; i < PORTACT_COUNT; i++) {
        if (down[i]) {
            sPending[0][i] = 1;
        }
    }
}

/** video.c, a split-screen player's own keyboard: portJoyPortPoll for pad `pad`. */
void portJoyPortPollPad(s32 pad, const u8 *down)
{
    s32 i;

    if (pad < 0 || pad >= PORT_PADS) {
        return;
    }
    for (i = 0; i < PORTACT_COUNT; i++) {
        if (down[i]) {
            sPending[pad][i] = 1;
        }
    }
}

/** input_pc.c, a controller's custom map: action `act` is held on pad `pad` this poll. */
void portJoyPortPadDown(s32 pad, s32 act)
{
    if (joyPortSpectating() && act != PORTACT_CHAT) {
        return;
    }
    if (pad >= 0 && pad < PORT_PADS && act >= 0 && act < PORTACT_COUNT) {
        sPending[pad][act] = 1;
    }
}

/**
 * libultra_shim osContGetReadData, once per pad poll after every source
 * has merged: edge-latches the one-shots, tracks the held levels per pad,
 * flips the walk mode, fires GE_JOYPORT_AUTO (pad 0), clears the pending
 * sets. Runs under GE_NOINPUT too (the harness must still fire).
 */
void portJoyPortPollCommit(void)
{
    s32 pad, i;

    sPollCount++;
    if (sAutoCount < 0) {
        joyPortAutoParse();
    }
    for (i = 0; i < sAutoCount; i++) {
        if (sAutoPoll[i] == sPollCount) {
            sPending[0][sAutoAct[i]] = 1;
            if (joyPortDbg()) {
                portConLogf("ge: joyport: AUTO press %s at poll %u\n", sPortActs[sAutoAct[i]].name, sPollCount);
            }
        }
    }
    { /* GE_INPUTREC / GE_INPUTPLAY (inputrec.c): pad 0's actions down this poll */
        extern void portInputRecActions(u8 *down, s32 count);
        portInputRecActions(sPending[0], PORTACT_COUNT);
    }
    for (pad = 0; pad < PORT_PADS; pad++) {
        for (i = 0; i < PORTACT_COUNT; i++) {
            u8 d = sPending[pad][i];
            if (sPortActs[i].oneshot) {
                if (d && !sPrevDown[pad][i]) {
                    sLatchPoll[pad][i] = sPollCount;
                    sLatchCount[pad][i] = osGetTime();
                    if (sLatchN[pad][i] < PORT_LATCH_MAX_PENDING) {
                        sLatchN[pad][i]++;
                    }
                }
            } else {
                sHeld[pad][i] = d;
            }
            sPrevDown[pad][i] = d;
            sPending[pad][i] = 0;
        }
        /* walk_toggle is retired with Always Walk: its latch is drained so it
         * cannot bank, and flips nothing */
        if (sLatchPoll[pad][PORTACT_WALK_TOGGLE] != 0) {
            sLatchPoll[pad][PORTACT_WALK_TOGGLE] = 0;
            sLatchN[pad][PORTACT_WALK_TOGGLE] = 0;
        }
    }
}

/** Consume a fresh latched press of a one-shot action on a pad (1 = fired). */
#define joyPortReplayHeld(pad, act, held) 0
#define joyPortReplaying() 0

static s32 joyPortHeld(s32 pad, s32 act)
{
    s32 h;
    if (joyPortReplayHeld(pad, act, &h)) {
        return h;
    }
    return sHeld[pad][act];
}

static s32 portJoyPortTake(s32 pad, s32 act)
{
    u32 p = sLatchPoll[pad][act];
    if (joyPortReplaying()) {
        return 0;
    }
    if (p == 0 || sLatchN[pad][act] == 0) {
        sLatchPoll[pad][act] = 0;
        sLatchN[pad][act] = 0;
        return 0;
    }
    /* REAL-TIME staleness (see sLatchCount): 0.25s at 46875 counts/ms.
     * 64-bit, so an old latch never wraps back to fresh. Judged
     * from the newest edge: a burst is either fresh or dropped whole. */
    if (osGetTime() - sLatchCount[pad][act] > 250ull * 46875ull) {
        sLatchPoll[pad][act] = 0;
        sLatchN[pad][act] = 0;
        return 0; /* stale: pressed while nobody could act on it */
    }
    if (--sLatchN[pad][act] == 0) {
        sLatchPoll[pad][act] = 0; /* drained: one press per call */
    }
    return 1;
}

/* the same for a pad number handed in from outside: out of range = no press */
static s32 portJoyPortTakePad(s32 pad, s32 act)
{
    if (pad < 0 || pad >= PORT_PADS) {
        return 0;
    }
    return portJoyPortTake(pad, act);
}

/* one step from a pair of actions on the menu pad: +1 = `pos` pressed, -1 =
 * `neg`, 0 = neither (both are taken, so neither lingers) */
static s32 portJoyPortStepPair(s32 neg, s32 pos)
{
    s32 n, p;
    s32 pad = joyPortPad();
    if (pad < 0) {
        return 0;
    }
    n = portJoyPortTake(pad, neg);
    p = portJoyPortTake(pad, pos);
    return p ? 1 : (n ? -1 : 0);
}

/** Drop every banked press of a menu-only action. In play nothing takes
  * menu_accept / menu_back, but some layouts
 * share buttons with use / next_inventory, so a press must not wait and then
 * confirm or close the MP pause menu that opens a moment later. */
static void joyPortDrop(s32 pad, s32 act)
{
    sLatchPoll[pad][act] = 0;
    sLatchN[pad][act] = 0;
}

/* ---- game side ------------------------------------------------------------ */
/* FORK-082: the Graphics hotkeys (anywhere, menus included), the HDR report
 * and Baked Lighting's frame slice; every frame from portStateInput, and in
 * the browser (no suspend points) from port/web/state.c's portStateFrame */
void portGraphicsFrame(void)
{
    s32 x;
    for (x = 0; x < PORT_GFX_KEY_COUNT; x++) {
        if (portJoyPortTake(0, PORTACT_TOGGLE_TONE_MAPPING + x)) portGraphicsHotkey(x);
    }
    portGraphicsTick();
    portBakeTick();
}

void portStateInput(void)
{
    static s32 stickHeld;
    extern void portStateRequest(s32 slot, s32 load);
    extern void portStateMenuOpen(void);
    extern s32 portStatePaused(void);
    extern s32 portStateMenuInput(s32 key);
    s32 nav = 0, axis = 0, x, y, accept, back;
    u16 pressed;
    if (portJoyPortTake(0, PORTACT_STATE_MENU)) portStateMenuOpen();
    if (portJoyPortTake(0, PORTACT_QUICKSAVE)) portStateRequest(4, 0);
    if (portJoyPortTake(0, PORTACT_QUICKLOAD)) portStateRequest(4, 1);
    if (portJoyPortTake(0, PORTACT_UNDO_LOAD)) portStateRequest(5, 1);
    portGraphicsFrame(); /* FORK-082 */
    if (!portStatePaused()) { stickHeld=0; return; }
    pressed=joyGetButtonsPressedThisFrame(0,ANY_BUTTON);
    x=joyGetStickX(0); y=joyGetStickY(0);
    if (x > 40) axis=4; else if (x < -40) axis=3;
    else if (y > 40) axis=1; else if (y < -40) axis=2;
    if (pressed&U_JPAD) nav=1;
    else if (pressed&D_JPAD) nav=2;
    else if (pressed&L_JPAD) nav=3;
    else if (pressed&R_JPAD) nav=4;
    else if (axis && !stickHeld) nav=axis;
    stickHeld=axis!=0;
    if (nav) portStateMenuInput(nav);
    accept=portJoyPortTake(0,PORTACT_USE)|portJoyPortTake(0,PORTACT_MENU_ACCEPT);
    back=portJoyPortTake(0,PORTACT_MENU_BACK)|portJoyPortTake(0,PORTACT_PREV_INV)|portJoyPortTake(0,PORTACT_NEXT_INV);
    if (accept || (pressed&A_BUTTON)) portStateMenuInput(5);
    else if (back || (pressed&(B_BUTTON|START_BUTTON))) portStateMenuInput(6);
}

extern s32 portBondControlsLive(void);  /* bondview2.c: the mouse-look permission predicate */
extern int bondinvGetCurEquippedItem(void);
extern void bondinvSetCurEquippedItem(int current_item);
extern s32 bondinvGetTextbyInvIndex(s32 index);

/**
 * The PHYSICAL pad that drives player p (player N = pad N), -1 if none.
 * Port-Netplay: in a netgame the one physical pad (slot 0, merged by the
 * shim) is relocated to whatever SEAT this machine plays (net.c
 * netInjectPads), so the local seat reads pad 0's Port actions and every
 * remote seat - a replica driven from the wire - reads none. Without this a
 * client at seat 1-3 lost its reload/use/wheel binds and applied them to
 * its local sim of the host's pawn instead (same family as the F33 mouse
 * seat fix in bondview2.c). Offline / in the lobby: identity.
 */
static s32 joyPortPhysPad(s32 p)
{
    return (p >= 0 && p < PORT_PADS) ? p : -1;
}

/* the PHYSICAL pad only: remote seats have none (twin-stick reads must never
 * touch this machine's controller for another player's pawn) */
static s32 joyPortPhysPadStrict(s32 p)
{
    return (p >= 0 && p < PORT_PADS) ? p : -1;
}


/** The pad of the player whose tick this is (player N = pad N), -1 if none. */
static s32 joyPortPad(void)
{
    return joyPortPhysPad(get_cur_playernum());
}

static s32 joyPortPermitted(void)
{
    return portBondControlsLive();
}

static f32 sAdsBlend[PORT_PADS];
static s32 sAdsBlendDual[PORT_PADS]; /* sAdsBlend is the two-gun blend (FORK-108) */
static s32 sAdsNormalAim[PORT_PADS];
static PortSprintToggle sSprintToggle[PORT_PADS]; /* sprint_toggle latch, per pad */
static u8 sSprintBoost[PORT_PADS]; /* the move scale applied the sprint boost since last taken */
/* Wheel steps survive polls between simulation ticks, unlike held zoom keys. */
static s32 sAdsWheelNotches;
static OSTime sAdsWheelTime;

void portStateResetInput(void)
{
    memset(sPending, 0, sizeof(sPending));
    memset(sHeld, 0, sizeof(sHeld));
    memset(sLatchPoll, 0, sizeof(sLatchPoll));
    memset(sLatchN, 0, sizeof(sLatchN));
    memset(sAdsBlend, 0, sizeof(sAdsBlend));
    portKnifeAdsReset();
    memset(sAdsNormalAim, 0, sizeof(sAdsNormalAim));
    memset(sSprintToggle, 0, sizeof(sSprintToggle));
    memset(sSprintBoost, 0, sizeof(sSprintBoost));
    sAdsWheelNotches = 0;
}

#define PORT_ADS_PHANTOM_PITCH -0.002f
#define PORT_ADS_ROCKET_ROLL 0.575f /* about 33 degrees */

/* Sight height above the bore and eye distance, in view units. A small
 * muzzle-up pitch reveals the front sight above the rear of each gun;
 * portAdsWeaponPose keeps the muzzle at the same height below the aim point. */
typedef struct {
    s32 item;
    f32 sightHeight;
    f32 distance;
    f32 pitch;
    f32 sightX; /* view units right of the muzzle axis the sight tip sits; 0 = on it */
} AdsPose;
static const AdsPose sAdsPoses[] = {
    /* Pistols sit low enough that the topmost point of each sight just
     * touches the centered shot ray, like the plated PP7s below. */
    { ITEM_WPPK,          1.55f, 33.5f, -0.025f },
    { ITEM_WPPKSIL,       1.49f, 33.5f, -0.025f },
    { ITEM_TT33,          2.01f, 33.5f, -0.025f },
    /* Unscoped long guns sit 20% closer; preserve their calibrated sight ray.
     * Klobb, ZMG, shotgun and grenade launcher sit about 8% closer again. */
    { ITEM_SKORPION,      2.7f, 26.5f, -0.035f },
    { ITEM_AK47,         4.65f, 33.6f, -0.045f },
    /* Extra muzzle-up pitch: look along the top of the ZMG, not straight down it.
     * The rear fins' tops sit level with the shot ray (ADS Crosshair's arms). */
    { ITEM_UZI,           3.41f, 29.5f, -0.090f },
    /* The ring's centre on the shot ray (ADS Crosshair). */
    { ITEM_MP5K,          6.11f, 33.6f, -0.040f },
    /* Same sight geometry as the D5K; compensate for its longer muzzle node. */
    { ITEM_MP5KSIL,       5.31f, 33.6f, -0.040f },
    /* Less pitch raises the rear sight block between the front sight's ears. */
    { ITEM_SPECTRE,       6.4f, 33.6f, PORT_ADS_PHANTOM_PITCH },
    /* Raise the AR33's square aperture and the RC-P90's sight tip onto the
     * centered shot ray. The AR33 also needs clearance above its receiver. */
    { ITEM_M16,          6.85f, 48.0f, -0.060f },
    { ITEM_FNP90,        9.85f, 38.4f, -0.030f },
    /* More muzzle-up pitch keeps the muzzle sight clear of the red shells on top.
     * Like the rocket launcher, the shotguns stay at their hip depth (WeaponStats
     * PosZ) without ADS zoom: their spread needs no magnified sight picture. */
    { ITEM_SHOTGUN,       2.6f, 19.5f, -0.090f },
    { ITEM_AUTOSHOT,      1.8f, 19.0f, -0.140f },
    { ITEM_SNIPERRIFLE,  10.7f, 70.0f, -0.035f },
    /* The Magnum's front sight tip sits right of its muzzle axis and stood
     * below the shot ray; centre its tip on the ray (ADS Crosshair). */
    { ITEM_RUGER,         3.92f, 36.0f, -0.030f, 0.075f },
    { ITEM_GOLDENGUN,     1.56f, 33.5f, -0.025f },
    /* The plated PP7 models' sight tips stand taller than the PP7's; lower
     * them so the top of the tip just touches the centered shot ray. */
    { ITEM_SILVERWPPK,    1.56f, 33.5f, -0.025f },
    { ITEM_GOLDWPPK,      1.62f, 33.5f, -0.025f },
    { ITEM_LASER,         6.7f, 36.0f, -0.045f },
    /* Held well below the aim point, muzzle only a little up, so the
     * Projectile Arc (FORK-069) and its ring show past it; it no longer
     * sights down the barrel. */
    { ITEM_GRENADELAUNCH, 26.0f, 36.5f, -0.060f },
    /* Stack the near (-3,200,25) and far (-3,190,399) pins on the centered
     * ray at the launcher's own hip depth (WeaponStats PosZ -14.5), so it does
     * not travel forward; portAdsWeaponRoll cants it onto the right shoulder. */
    { ITEM_ROCKETLAUNCH, 6.143f, 14.5f, -0.026732f },
    /* Sightless items, turned by portAdsItemRotation. The watch face sits
     * below the aim point, where the beam leaves it. The taser has no muzzle
     * node: from its model origin, the prongs straddle the aim point with
     * their tips level with it. */
    { ITEM_WATCHLASER,    8.0f, 27.0f, -0.030f, 1.2f },
    { ITEM_TASER,        13.6f, 36.0f, 0.0f, -6.2f },
};

/* An item's row: the table's, or the one Pose Lab (FORK-113) is trying. */
static s32 joyPortAdsPose(s32 item, AdsPose *row)
{
    s32 i;
    for (i = 0; i < sizeof(sAdsPoses) / sizeof(sAdsPoses[0]); i++)
    {
        if (sAdsPoses[i].item == item)
        {
            *row = sAdsPoses[i];
            PORT_POSE_LAB_F(item, POSE_LAB_SIGHT_HEIGHT, &row->sightHeight);
            PORT_POSE_LAB_F(item, POSE_LAB_SIGHT_DISTANCE, &row->distance);
            PORT_POSE_LAB_F(item, POSE_LAB_SIGHT_PITCH, &row->pitch);
            PORT_POSE_LAB_F(item, POSE_LAB_SIGHT_X, &row->sightX);
            return TRUE;
        }
    }
    return FALSE;
}

s32 portAdsWeaponPose(s32 item, const coord3d *muzzle, coord3d *pose)
{
    AdsPose row;
    {
        if (joyPortAdsPose(item, &row))
        {
            pose->x = -muzzle->x * 0.1f - row.sightX;
            /* This model's sights sit at X=-3, off the root/muzzle axis. */
            if (item == ITEM_ROCKETLAUNCH) pose->x = -0.3f;
            pose->y = -muzzle->y * 0.1f - row.sightHeight;
            if (row.pitch != 0.0f)
            {
                extern float sinf(float);
                extern float cosf(float);
                pose->y = -(muzzle->y * cosf(row.pitch)
                    - muzzle->z * sinf(row.pitch)) * 0.1f - row.sightHeight;
            }
            pose->z = -row.distance;
            {
                /* Roll the origin about the view axis with the gun, so
                 * sights on that axis stay centered (gunfire.c). */
                const f32 roll = portAdsWeaponRoll(item);
                if (roll != 0.0f)
                {
                    extern float sinf(float);
                    extern float cosf(float);
                    const f32 x = pose->x, y = pose->y;
                    pose->x = x * cosf(roll) - y * sinf(roll);
                    pose->y = x * sinf(roll) + y * cosf(roll);
                }
            }
            return TRUE;
        }
    }
    return FALSE;
}

/* Cant about the sight line: the rocket tube rests on the right shoulder,
 * as if the head tilts behind its stacked pins. Others are held upright. */
f32 portAdsWeaponRoll(s32 item)
{
    f32 roll = item == ITEM_ROCKETLAUNCH ? PORT_ADS_ROCKET_ROLL : 0.0f;
    PORT_POSE_LAB_F(item, POSE_LAB_ROLL, &roll);
    return roll;
}

/* ADS orientation (XYZ radians, matrix_4x4_set_rotation_around_xyz) for the
 * items gunfire.c turns by a native hip rotation. The taser faces the camera
 * (a quarter turn) with its prongs tipped 0.5 radian towards the target; the
 * watch laser rolls its arm 0.35 radian, keeping the hand below the aim point. */
static coord3d portAdsItemRotation(s32 item)
{
    const coord3d taser = {1.5707963f, 1.0707963f, 1.5707963f};
    const coord3d watch = {0.0f, 0.0f, 0.35f};
    const coord3d none = {0.0f, 0.0f, 0.0f};
    return item == ITEM_TASER ? taser : item == ITEM_WATCHLASER ? watch : none;
}

void portAdsBlendRotation(s32 item, coord3d *angles, f32 blend)
{
    const f32 tau = 6.2831853f;
    const coord3d target = portAdsItemRotation(item);
    s32 k;
    if (blend <= 0.0f) return; /* hip fire keeps the native angles exactly */
    for (k = 0; k < 3; k++)
    {
        f32 angle = angles->f[k] - target.f[k];
        while (angle > tau * 0.5f) angle -= tau;
        while (angle < -tau * 0.5f) angle += tau;
        angles->f[k] = target.f[k] + angle * (1.0f - blend);
    }
}

/* ADS field of view as a fraction of the default. The shouldered rocket
 * launcher and the spread-firing shotguns keep the normal view, and the
 * grenade launcher zooms half as much. */
f32 portAdsWeaponFovScale(s32 item)
{
    switch (item) {
    case ITEM_ROCKETLAUNCH: case ITEM_SHOTGUN: case ITEM_AUTOSHOT: return 1.0f;
    case ITEM_GRENADELAUNCH: return 0.875f;
    default: return 0.75f;
    }
}

f32 portAdsWeaponPitch(s32 item)
{
    AdsPose row;
    return joyPortAdsPose(item, &row) ? row.pitch : 0.0f;
}

static s32 sHandGalleryCase;
s32 portHandGalleryActive(void)
{
#ifdef GE_VIDEO
    static s32 enabled=-1;
    if(enabled<0) {const char *value=getenv("GE_HAND_GALLERY");enabled=value && *value;}
    /* Pose Lab (FORK-113) shows its guns on the same fixture. */
    return enabled || portPoseLabActive();
#else
    return FALSE;
#endif
}
#ifdef GE_POSE_LAB
/* FORK-113: in the lab the panel, not the gallery's case number, picks these. */
s32 portHandGalleryStock(void) {return portPoseLabActive() ? portPoseLabView()->stock : portHandGalleryActive() && !(sHandGalleryCase&1);}
#else
s32 portHandGalleryStock(void) {return portHandGalleryActive() && !(sHandGalleryCase&1);}
#endif
/* Cases 0-71 keep the original order (stock/fork, regular/ADS, gun, wardrobe)
 * and timeline; 72-107 add stock/fork with Hip-Fire Arms (FORK-075) per gun
 * and wardrobe. The pistol's level reflection (FORK-058) changes with game
 * time, so a reordered timeline can split a case's two samples across a change. */
#ifdef GE_POSE_LAB
s32 portHandGalleryHipArms(void) {return portPoseLabActive() ? portPoseLabView()->hipArms : portHandGalleryActive() && sHandGalleryCase>=72;}
#else
s32 portHandGalleryHipArms(void) {return portHandGalleryActive() && sHandGalleryCase>=72;}
#endif

#ifdef GE_VIDEO
static s32 joyPortHandGalleryWardrobe(void)
{
    return sHandGalleryCase<72 ? sHandGalleryCase/12 : (sHandGalleryCase-72)/6;
}
static void joyPortHandGallery(void)
{
    static const s32 weapons[3]={ITEM_WPPK,ITEM_AK47,ITEM_SKORPION};
    static s32 configured=-1,samples,advance;
    static f32 time;
    s32 item,aiming;
    if(!portHandGalleryActive() || get_cur_playernum()!=0 || !joyPortPermitted()) return;
    if(advance) {sHandGalleryCase++;time=0;samples=advance=0;}
    if(sHandGalleryCase==108) {portConLogf("ge: hand-gallery complete cases=108 samples=216\n");exit(0);}
    item=sHandGalleryCase<72 ? weapons[(sHandGalleryCase/4)%3] : weapons[(sHandGalleryCase-72)/2%3];
    aiming=sHandGalleryCase<72 && (sHandGalleryCase/2)%2;
    sHeld[0][PORTACT_AIM_DOWN_SIGHTS]=aiming;
    g_CurrentPlayer->bondtype=portWardrobeCuff(joyPortHandGalleryWardrobe());
    if(configured!=sHandGalleryCase) {
        bondinvSetAllGunsFlag(TRUE);
        currentPlayerEquipWeaponWrapper(GUNLEFT,ITEM_UNARMED);
        currentPlayerEquipWeaponWrapper(GUNRIGHT,item);
        configured=sHandGalleryCase;
    }
    time+=g_GlobalTimerDelta;
    if(getCurrentPlayerWeaponId(GUNRIGHT)==item) g_CurrentPlayer->hands[GUNRIGHT].weapon_ammo_in_magazine=get_ptr_item_statistics(item)->MagSize;
    if(time>=120 && getCurrentPlayerWeaponId(GUNRIGHT)==item
        && g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state==GUN_ANIM_STATE_IDLE
        && g_CurrentPlayer->hands[GUNRIGHT].weapon_current_animation==0
        && portAdsBlend()==(aiming?1.0f:0.0f)) {
        extern int ge_shot_force;
        portConLogf("ge: hand-gallery capture case=%d sample=%d item=%d wardrobe=%d ads=%d stock=%d hip=%d\n",
            sHandGalleryCase,++samples,item,joyPortHandGalleryWardrobe(),aiming,portHandGalleryStock(),portHandGalleryHipArms());
        ge_shot_force=1;if(samples==2) advance=1;
    }
}
#ifdef GE_POSE_LAB
/* Pose Lab's fixture (FORK-113): the gun, wardrobe and ADS blend the panel
 * asks for, on the gallery's still scene. Returns whether the lab is running,
 * in which case the ADS tick takes its blend from the panel. */
extern void portAdsPoseLabPrime(s32 item); /* ads_hands.c */
static s32 joyPortAdsWeapon(void);
static void joyPortPoseLabPrime(void)
{
    s32 i;
    for (i = 0; i < portPoseLabItemCount(); i++) {
        const s32 item = portPoseLabItemAt(i)->id;
        AdsPose row;
        portPoseLabPrimeBegin(item);
        (void)joyPortAdsPose(item, &row);
        (void)portAdsWeaponRoll(item);
        portAdsPoseLabPrime(item);
        portPoseLabPrimeEnd();
    }
}
static s32 joyPortPoseLab(s32 pad)
{
    static s32 configured = -1, primed;
    PortPoseLabView *view;
    if (!portPoseLabActive()) return FALSE;
    if (get_cur_playernum() != 0 || !joyPortPermitted()) return TRUE;
    if (!primed) {
        joyPortPoseLabPrime();
        currentPlayerSetFadeFrac(0.0f, 0.0f); /* the lab skips the mission's intro (bondview2.c): no fade in after it */
        primed = TRUE;
    }
    hudmsgsSetOff(1); /* the fixture's cheats announce themselves about a second in; the scene shows no message */
    portPoseLabTick();
    view = portPoseLabView();
    if (view->blend < 0.0f) view->blend = 0.0f;
    if (view->blend > 1.0f) view->blend = 1.0f;
    sHeld[0][PORTACT_AIM_DOWN_SIGHTS] = view->blend > 0.0f;
    g_CurrentPlayer->bondtype = portWardrobeCuff(view->wardrobe);
    if (configured != view->item) {
        bondinvSetAllGunsFlag(TRUE);
        currentPlayerEquipWeaponWrapper(GUNLEFT, ITEM_UNARMED);
        currentPlayerEquipWeaponWrapper(GUNRIGHT, view->item);
        configured = view->item;
    }
    if (getCurrentPlayerWeaponId(GUNRIGHT) == view->item) {
        g_CurrentPlayer->hands[GUNRIGHT].weapon_ammo_in_magazine = get_ptr_item_statistics(view->item)->MagSize;
    }
    sAdsBlend[pad] = joyPortAdsWeapon() ? view->blend : 0.0f;
    sAdsBlendDual[pad] = FALSE;
    return TRUE;
}
#endif
/* GE_HIP_DUAL_AUDIT=<item> (FORK-075): with one gun settled, take up the
 * second and later put it away, capturing every 4 ticks through both switches
 * so the support arm's slide can be reviewed. Exits when done. */
static s32 joyPortHipDualAudit(void)
{
    static s32 item=-1;
    static f32 time,next;
    if(item<0) {const char *value=getenv("GE_HIP_DUAL_AUDIT");item=value && *value ? atoi(value) : 0;}
    if(!item || get_cur_playernum()!=0 || !joyPortPermitted()) return item>0;
    if(time==0) {
        bondinvSetAllGunsFlag(TRUE);
        currentPlayerEquipWeaponWrapper(GUNLEFT,ITEM_UNARMED);
        currentPlayerEquipWeaponWrapper(GUNRIGHT,item);
    }
    time+=g_GlobalTimerDelta;
    if(time>=120 && time-g_GlobalTimerDelta<120) currentPlayerEquipWeaponWrapper(GUNLEFT,item);
    if(time>=260 && time-g_GlobalTimerDelta<260) currentPlayerEquipWeaponWrapper(GUNLEFT,ITEM_UNARMED);
    if(time>=110 && time>=next) {
        extern int ge_shot_force;
        portConLogf("ge: hip-dual-audit: capture t=%.0f left=%d\n",time,(int)get_itemtype_in_hand(GUNLEFT));
        ge_shot_force=1;next=time+4;
    }
    if(time>=400) {portConLogf("ge: hip-dual-audit: complete\n");exit(0);}
    return TRUE;
}
static s32 sAdsAuditTransitions;
/* GE_ADS_AUDIT=1 captures all guns; an item ID captures just that gun. */
static void joyPortAdsAudit(void)
{
    s32 knifeAim;
    if (portKnifeAdsAudit(joyPortPermitted(), &knifeAim)) {
        const char *transitions = getenv("GE_ADS_AUDIT_TRANSITIONS");
        sAdsAuditTransitions = transitions && *transitions;
        sHeld[0][PORTACT_AIM_DOWN_SIGHTS] = knifeAim;
        return;
    }
    static s32 enabled = -1;
    static s32 index;
    static f32 time;
    static s32 equipped;
    static s32 captured;
    static s32 count;
    static s32 dual;
    static s32 end = sizeof(sAdsPoses) / sizeof(sAdsPoses[0]);

    if (enabled < 0)
    {
        const char *value = getenv("GE_ADS_AUDIT");
        const char *dualValue = getenv("GE_ADS_AUDIT_DUAL");
        const char *transitionsValue = getenv("GE_ADS_AUDIT_TRANSITIONS");
        enabled = value && *value;
        dual = dualValue && *dualValue;
        sAdsAuditTransitions = enabled && transitionsValue && *transitionsValue;
        if (value != NULL && atoi(value) >= ITEM_WPPK)
        {
            for (index = 0; index < end && sAdsPoses[index].item != atoi(value); index++) {}
            if (index == end) exit(2);
            end = index + 1;
        }
    }
    if (!enabled || get_cur_playernum() != 0 || !joyPortPermitted()) return;
    if (dual) while (index<end && sAdsPoses[index].item!=ITEM_WPPK && sAdsPoses[index].item!=ITEM_WPPKSIL
        && sAdsPoses[index].item!=ITEM_TT33 && sAdsPoses[index].item!=ITEM_RUGER
        && sAdsPoses[index].item!=ITEM_GOLDENGUN && sAdsPoses[index].item!=ITEM_SILVERWPPK
        && sAdsPoses[index].item!=ITEM_GOLDWPPK) ++index;
    if (index == end)
    {
        portConLogf("ge: ads-audit: complete (%d guns)\n", count);
        exit(0);
    }
    /* Let the equipped gun settle, then capture a complete raise and lower. */
    sHeld[0][PORTACT_AIM_DOWN_SIGHTS] = !dual && (!sAdsAuditTransitions || (time >= 75.0f && time < 130.0f));
    if (!equipped)
    {
        const char *wardrobe=getenv("GE_ADS_AUDIT_WARDROBE");
        if (wardrobe && *wardrobe && atoi(wardrobe)>=0 && atoi(wardrobe)<6)
            g_CurrentPlayer->bondtype=portWardrobeCuff(atoi(wardrobe));
        bondinvSetAllGunsFlag(TRUE);
        currentPlayerEquipWeaponWrapper(GUNLEFT, dual ? sAdsPoses[index].item : ITEM_UNARMED);
        currentPlayerEquipWeaponWrapper(GUNRIGHT, sAdsPoses[index].item);
        equipped = TRUE;
    }
    time += g_GlobalTimerDelta;
    if (getCurrentPlayerWeaponId(GUNRIGHT) == sAdsPoses[index].item)
    {
        g_CurrentPlayer->hands[GUNRIGHT].weapon_ammo_in_magazine =
            get_ptr_item_statistics(sAdsPoses[index].item)->MagSize;
    }
    if (time >= 120.0f && !captured && (dual || (portAdsActive() && portAdsBlend() == 1.0f))
        && getCurrentPlayerWeaponId(GUNRIGHT) == sAdsPoses[index].item
        && g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state == GUN_ANIM_STATE_IDLE
        && g_CurrentPlayer->hands[GUNRIGHT].weapon_current_animation == 0)
    {
        extern int ge_shot_force;
        portConLogf("ge: ads-audit: capture item=%d\n", sAdsPoses[index].item);
        ge_shot_force = 1;
        captured = TRUE;
        count++;
    }
    if (time >= 150.0f && captured)
    {
        index++;
        time = 0.0f;
        equipped = captured = FALSE;
    }
}

static void joyPortAdsAuditTransitionFrame(void)
{
    static s32 lastItem = -1, lastPhase = -1;
    s32 item, phase;
    f32 blend;
    if (!sAdsAuditTransitions || get_cur_playernum() != 0
        || g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state != GUN_ANIM_STATE_IDLE
        || g_CurrentPlayer->hands[GUNRIGHT].weapon_current_animation != 0) return;
    item = getCurrentPlayerWeaponId(GUNRIGHT);
    blend = portAdsBlend();
    phase = (blend == 0.0f ? 0 : blend == 1.0f ? 5 : (s32)(blend * 4.0f) + 1) * 2 + !!portAdsActive();
    if (lastItem != item) { lastItem = item; lastPhase = -1; }
    if (lastPhase != phase) {
        extern int ge_shot_force;
        portConLogf("ge: ads-audit: transition item=%d aiming=%d blend=%.4f\n", item, !!portAdsActive(), blend);
        ge_shot_force = 1;
        lastPhase = phase;
    }
}
#endif

void portAdsConfigureMovement(struct MoveData *move, s32 digitalX, s32 digitalY)
{
    /* Keep movement independent of the original Aim control's lean/crouch mapping. */
    move->analogWalk = move->controlStickYSafe;
    move->analogStrafe = move->controlStickXSafe;
    move->digitalStepForward = digitalY > 0;
    move->digitalStepBack = digitalY < 0;
    move->digitalStepRight = digitalX > 0;
    move->digitalStepLeft = digitalX < 0;
    move->canLookAhead = digitalY == 0;
    move->canTurnTank = digitalX == 0;
    move->rLeanLeft = move->rLeanRight = 0;
    move->crouchUp = move->crouchDown = 0;
}

/* A gun in each hand: Dual Wield ADS (FORK-108) keeps both at the hip. */
static s32 joyPortAdsDual(void)
{
    return get_itemtype_in_hand(GUNLEFT) != 0;
}

static s32 joyPortAdsSupported(void)
{
    const s32 item = getCurrentPlayerWeaponId(GUNRIGHT);

    /* One sight at a time, or none with two guns; other thrown weapons/gadgets
     * and the tank keep their controls. */
    return g_PlayerIsInTank != 1 && (sDualAds || !joyPortAdsDual())
        && get_itemtype_in_hand(GUNRIGHT) != 0
        && ((item >= ITEM_WPPK && item <= ITEM_WATCHLASER) || item == ITEM_GRENADELAUNCH
            || item == ITEM_ROCKETLAUNCH || item == ITEM_THROWKNIFE || item == ITEM_TASER);
}

static s32 joyPortAdsWeapon(void)
{
    const s32 state = g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state;
    if (!joyPortAdsSupported()) return FALSE;
    /* Two guns have no sight pose for a reload or switch to drop, so the view
     * stays aimed through them, as the red reticle does. */
    if (joyPortAdsDual()) return TRUE;
    return state < GUN_ANIM_STATE_SWITCH_LOWER || state == GUN_ANIM_STATE_DRY_FIRE
        || (getCurrentPlayerWeaponId(GUNRIGHT) == ITEM_THROWKNIFE
            && state >= GUN_ANIM_STATE_THROWKNIFE_DRAW && state <= GUN_ANIM_STATE_THROWKNIFE_RECOVER);
}

s32 portAdsUpdateAim(s32 held, s32 pressed, s32 toggle)
{
    const s32 pad = joyPortPad();
    s32 wanted;

    if (pad < 0) return g_CurrentPlayer->insightaimmode;
    wanted = g_CurrentPlayer->insightaimmode || sAdsNormalAim[pad];
    wanted = toggle ? (pressed ? !wanted : wanted) : held;
    sAdsNormalAim[pad] = sAimMode && joyPortPermitted() && joyPortAdsSupported() && wanted;
    /* Unsupported items retain their original aim behavior, including the camera and tank. */
    return sAdsNormalAim[pad] ? FALSE : wanted;
}

s32 portAdsActive(void)
{
    const s32 pad = joyPortPad();
    return pad >= 0 && joyPortPermitted() && joyPortAdsWeapon()
        && (sAdsNormalAim[pad] || sHeld[pad][PORTACT_AIM_DOWN_SIGHTS] != 0);
}

/* The pad's blend when it belongs to the asked kind of ADS (one gun's sight
 * pose, or two guns at the hip), else 0. */
static f32 joyPortAdsBlendOf(s32 dual)
{
    const s32 pad = joyPortPad();
    if (pad < 0 || !joyPortPermitted() || !joyPortAdsWeapon()) return 0.0f;
    if (joyPortAdsDual() != dual || sAdsBlendDual[pad] != dual) return 0.0f;
    return sAdsBlend[pad];
}

s32 portAdsDualActive(void)
{
    return portAdsActive() && joyPortAdsDual();
}

f32 portAdsDualBlend(void)
{
    return joyPortAdsBlendOf(TRUE);
}

f32 portAdsFovScale(void)
{
    if (joyPortAdsDual()) return PORT_DUAL_ADS_FOV_SCALE;
    return portAdsWeaponFovScale(getCurrentPlayerWeaponId(GUNRIGHT));
}

f32 portAdsBlend(void)
{
    f32 blend = joyPortAdsBlendOf(FALSE);
    /* The rocket launcher eases out, settling gently onto its stacked pins;
     * the end points (0 and 1) are unchanged. */
    if (getCurrentPlayerWeaponId(GUNRIGHT) == ITEM_ROCKETLAUNCH) {
        const f32 rest = 1.0f - blend;
        blend = 1.0f - rest * rest * rest;
    }
    return blend;
}

f32 portAdsScopeBlend(void)
{
    return getCurrentPlayerWeaponId(GUNRIGHT) == ITEM_SNIPERRIFLE ? portAdsBlend() : 0.0f;
}

s32 portAdsMouseWheel(s32 notches)
{
    if (!portAdsP1SniperActive()) return FALSE;
    sAdsWheelNotches += notches;
    if (sAdsWheelNotches > PORT_LATCH_MAX_PENDING) sAdsWheelNotches = PORT_LATCH_MAX_PENDING;
    if (sAdsWheelNotches < -PORT_LATCH_MAX_PENDING) sAdsWheelNotches = -PORT_LATCH_MAX_PENDING;
    sAdsWheelTime = osGetTime();
    return TRUE;
}

f32 portAdsWheelZoom(f32 fov, f32 maxFov)
{
    extern float powf(float, float);
    s32 notches;
    f32 zoom;
    if (joyPortPad() != 0) return fov;
    notches = sAdsWheelNotches;
    sAdsWheelNotches = 0;
    if (!notches || !portAdsActive() || getCurrentPlayerWeaponId(GUNRIGHT) != ITEM_SNIPERRIFLE
        || osGetTime() - sAdsWheelTime > 250ull * 46875ull) return fov;

    /* A fixed magnification step per notch at every tick rate. Start at the
     * visible ADS limit so the first notch works even after zooming out fully. */
    zoom = fov > maxFov ? maxFov : fov;
    zoom *= powf(1.15f, (f32)-notches);
    if (zoom < 7.0f) zoom = 7.0f;
    if (zoom > maxFov) zoom = maxFov;
    if (joyPortDbg()) {
        portConLogf("ge: ads-wheel: notches=%d fov=%.3f -> %.3f\n", notches, fov, zoom);
    }
    return zoom;
}

void portAdsTick(void)
{
    const s32 pad = joyPortPad();
    f32 step;
    s32 dual;

    portAdsHandsTick(); /* FORK-075: every tick, whatever the returns below */
    if (pad < 0) return;
#ifdef GE_VIDEO
#ifdef GE_POSE_LAB
    if (joyPortPoseLab(pad)) return; /* FORK-113: the panel sets the blend */
#endif
    if(portHandGalleryActive()) joyPortHandGallery();
    else if (!joyPortHipDualAudit()) joyPortAdsAudit();
    {   /* GE_ARC_AUDIT (FORK-069): aim for its grenade rounds, Use to board its tank */
        const s32 arcAudit = portProjectileArcAuditAim();
        if (arcAudit & PORT_ARC_AUDIT_AIM) sHeld[pad][PORTACT_AIM_DOWN_SIGHTS] = 1;
        if (arcAudit & PORT_ARC_AUDIT_USE) portJoyPortPadDown(pad, PORTACT_USE);
    }
#endif
    if (!joyPortPermitted()) sAdsNormalAim[pad] = 0;
    if (!joyPortPermitted() || !joyPortAdsWeapon())
    {
        sAdsBlend[pad] = 0.0f;
        portKnifeAdsTick(pad, FALSE, 0, 0);
        return;
    }
    /* A 150 ms raise/lower, independent of the simulation rate; the rocket
     * launcher's eased swing onto the shoulder takes 250 ms. */
    dual = joyPortAdsDual();
    if (sAdsBlendDual[pad] != dual)
    {   /* a sight pose never starts from the two-gun zoom's blend, nor the zoom from a pose's */
        sAdsBlend[pad] = 0.0f;
        sAdsBlendDual[pad] = dual;
    }
    step = g_GlobalTimerDelta / (!dual && getCurrentPlayerWeaponId(GUNRIGHT) == ITEM_ROCKETLAUNCH ? 15.0f : 9.0f);
    sAdsBlend[pad] += portAdsActive() ? step : -step;
    if (sAdsBlend[pad] < 0.0f) sAdsBlend[pad] = 0.0f;
    if (sAdsBlend[pad] > 1.0f) sAdsBlend[pad] = 1.0f;
    portKnifeAdsTick(pad, !dual, dual ? 0.0f : sAdsBlend[pad], g_GlobalTimerDelta); /* two knives keep the stock grip */
#ifdef GE_VIDEO
    joyPortAdsAuditTransitionFrame();
#endif
}

/**
 * options.c watch mouse tick: -1 = watch_prev, +1 = watch_next, 0 = none.
 * NOT gated by joyPortPermitted (the watch is up = controls are not live);
 * the caller injects the matching D-pad edge so the vanilla page code runs.
 */
s32 portJoyPortWatchStep(void)
{
    return portJoyPortStepPair(PORTACT_WATCH_PREV, PORTACT_WATCH_NEXT);
}

/**
 * options.c watch mouse tick: -1 = watch_up, +1 = watch_down, 0 = none, the
 * caller injecting the matching D-pad edge as for portJoyPortWatchStep.
 */
s32 portJoyPortWatchStepUpDown(void)
{
    return portJoyPortStepPair(PORTACT_WATCH_UP, PORTACT_WATCH_DOWN);
}

/**
 * input_pc.c gyro poll: a fresh gyro_recenter press on this pad. Not gated by
 * joyPortPermitted: recalibrating is harmless anywhere and wants a still pad,
 * which a pause is good for.
 */
s32 portJoyPortGyroRecenterTake(s32 pad)
{
    return portJoyPortTakePad(pad, PORTACT_GYRO_RECENTER);
}

/** bondview2.c: a fresh pause press for this player (pad N = player N), handled
 *  exactly as that player's Escape. */
s32 portJoyPortPauseTake(s32 pad)
{
    return portJoyPortTakePad(pad, PORTACT_PAUSE);
}

/** netchat.c netChatTick, every frame: a fresh Chat press on pad 0 (this
 *  machine's player online, a spectator included). Not gated: it opens the
 *  line wherever netchat.c allows, and is drained when it does not. */
s32 portJoyPortChatTake(void)
{
    return portJoyPortTake(0, PORTACT_CHAT);
}

/** input_pc.c poll: a fresh screenshot press on this pad. Not gated: a
 *  screenshot is wanted anywhere, menus and pauses included. */
s32 portJoyPortScreenshotTake(s32 pad)
{
    return portJoyPortTakePad(pad, PORTACT_SCREENSHOT);
}

/** options.c portWatchHoldRepeatTick: whether watch_up / watch_down are held now. */
void portJoyPortWatchHeldUpDown(s32 *up, s32 *down)
{
    s32 pad = joyPortPad();
    if (pad < 0) {
        return;
    }
    *up |= sPrevDown[pad][PORTACT_WATCH_UP] != 0;
    *down |= sPrevDown[pad][PORTACT_WATCH_DOWN] != 0;
}

/**
 * The same question as a 0..1 level: a stick or trigger gives its deflection
 * from the dead zone up, and a key or button is 1 while held. This lets a port
 * binding zoom by stick magnitude, as the 2.x control styles do.
 */
f32 portJoyPortLevel(s32 act)
{
    s32 pad = joyPortPad();

    if (pad < 0 || act < 0 || act >= PORTACT_COUNT)
    {
        return 0.0f;
    }
#ifdef GE_VIDEO
    {
        const f32 l = portInputPadActionLevel(pad, act);

        if (l > 0.0f)
        {
            return l;
        }
    }
#endif
    return sHeld[pad][act] ? 1.0f : 0.0f;
}

/** video.c: which bind index is the mouse unlock key. */
s32 portJoyPortActMouseUnlock(void) { return PORTACT_MOUSE_UNLOCK; }
s32 portJoyPortActClassicToggle(void) { return PORTACT_CLASSIC_TOGGLE; }
s32 portJoyPortActChat(void) { return PORTACT_CHAT; }   /* video.c: p1_hybrid=0 reads it off the real keys */

#ifdef GE_RETROACHIEVEMENTS
/** FORK-136: a press of Achievement Challenges, the key's or player 1's pad's, taken. */
s32 portJoyPortRaChallengesPressed(void)
{
    return portJoyPortTake(0, PORTACT_RA_CHALLENGES);
}
#endif

/** A PAD's classic_toggle press (input_pc.c padN_classic_toggle), taken. The
 * keyboard's Tab never reaches this latch: video.c zeroes it and keeps its own
 * edge (portVideoClassicTogglePressed). */
s32 portJoyPortClassicTogglePressed(s32 pad)
{
    return portJoyPortTakePad(pad, PORTACT_CLASSIC_TOGGLE);
}

/** port_noclip.c: a fresh Noclip press on a pad (the keyboard is pad 0), taken. */
s32 portJoyPortNoclipPressed(s32 pad)
{
    if (pad < 0 || pad >= PORT_PADS) {
        return 0;
    }
    return portJoyPortTake(pad, PORTACT_NOCLIP);
}

/** port_noclip.c: this player's flight controls now. Returns 1 while Walk /
 * Sprint is held; *vertical is +1 for noclip_up, -1 for noclip_down or
 * crouch_hold, 0 for neither or both. */
s32 portJoyPortNoclipControls(s32 *vertical)
{
    const s32 pad = joyPortPad();
    s32 up, down;

    *vertical = 0;
    if (pad < 0 || !joyPortPermitted()) {
        return 0;
    }
    up = sHeld[pad][PORTACT_NOCLIP_UP] != 0;
    down = sHeld[pad][PORTACT_NOCLIP_DOWN] || sHeld[pad][PORTACT_CROUCH_HOLD];
    *vertical = up - down;
    return sHeld[pad][PORTACT_WALK] != 0;
}

/** port_lean.c: the current player's Lean Left / Lean Right held now.
 * Returns whether the controls are live. */
s32 portJoyPortLeanHeld(s32 *left, s32 *right)
{
    const s32 pad = joyPortPad();

    *left = *right = 0;
    if (pad < 0 || !joyPortPermitted()) {
        return 0;
    }
    *left = sHeld[pad][PORTACT_LEAN_LEFT] != 0;
    *right = sHeld[pad][PORTACT_LEAN_RIGHT] != 0;
    return 1;
}

/** The PORTACT_* ids the game side needs by name, so it needs no enum. */
s32 portJoyPortActZoomIn(void)    { return PORTACT_ZOOM_IN; }
s32 portJoyPortActZoomOut(void)   { return PORTACT_ZOOM_OUT; }

/** This tick's sprint_toggle latch (port_sprint_toggle.h). The press is taken
 * every tick, so one made while sprinting is blocked is dropped, not saved. */
static s32 joyPortSprintToggleTick(s32 pad, s32 crouched)
{
    const s32 pressed = portJoyPortTake(pad, PORTACT_SPRINT_TOGGLE);
    const s32 blocked = !sSprint || g_CurrentPlayer == NULL || !joyPortPermitted() || g_PlayerIsInTank
                        || portNoclipActive() || portAdsActive() || crouched
                        || g_CurrentPlayer->insightaimmode;

    if (blocked) {
        return portSprintToggleStep(&sSprintToggle[pad], pressed, 0.0f, 0.0f, 1, g_GlobalTimerDelta);
    }
    return portSprintToggleStep(&sSprintToggle[pad], pressed, g_CurrentPlayer->speedforwards,
                                g_CurrentPlayer->speedsideways, 0, g_GlobalTimerDelta);
}

/** port_sprint_feedback.c: whether this pad sprinted since the last call. */
s32 portJoyPortTakeSprintBoost(s32 pad)
{
    s32 boosted;
    if (pad < 0 || pad >= PORT_PADS) return 0;
    boosted = sSprintBoost[pad];
    sSprintBoost[pad] = 0;
    return boosted;
}

static f32 joyPortSprintBoost(s32 pad)
{
    sSprintBoost[pad] = 1;
    return sLudicrousSprint ? 5.0f : 1.5f;
}

/** MoveBond: scale voluntary on-foot movement, before crouch and knockback. */
f32 portJoyPortMoveScale(s32 crouched)
{
    const s32 pad = joyPortPad();
    s32 toggled;
    if (pad < 0) {
        return 1.0f;
    }
    toggled = joyPortSprintToggleTick(pad, crouched);
    if (g_CurrentPlayer == NULL || !joyPortPermitted() || g_PlayerIsInTank) {
        return 1.0f;
    }
    if (portNoclipActive()) {
        return 1.0f; /* Noclip (FORK-072) scales its own flight; the walk animation stays normal */
    }
    if (portAdsActive()) {
        return 0.5f;
    }
    if (joyPortHeld(pad, PORTACT_WALK)) {
        if (!sSprint) return 0.5f;
        if (!crouched && !g_CurrentPlayer->insightaimmode) return joyPortSprintBoost(pad);
    }
    if (toggled) {
        return joyPortSprintBoost(pad); /* the latch already ends on crouch and aim */
    }
    return 1.0f;
}

/**
 * bondviewProcessInput, weapon cycle: -1 = previous, +1 = next, 0 = none.
 * Consumes the latches even when not permitted (never fires later).
 */
s32 portJoyPortWeaponStep(void)
{
    s32 prev, next;
    s32 pad = joyPortPad();
    if (pad < 0) {
        return 0;
    }
    prev = portJoyPortTake(pad, PORTACT_PREV_WEAPON);
    next = portJoyPortTake(pad, PORTACT_NEXT_WEAPON);
    if (!joyPortPermitted()) {
        extern s32 portCutsceneActionsLive(void);   /* bondview2.c: Cutscene Actions */

        if (!portCutsceneActionsLive()) {
            return 0;
        }
    }
    if (joyPortDbg() && (prev || next)) {
        portConLogf("ge: joyport: weapon %s (right=%d left=%d before)\n", next ? "NEXT" : "PREV",
                getCurrentPlayerWeaponId(GUNRIGHT), getCurrentPlayerWeaponId(GUNLEFT));
    }
    if (joyPortChordBack(pad, PORTACT_NEXT_WEAPON)) {
        sShootTap[pad] = 0;   /* one step per tap */
        return -1;
    }
    return next ? 1 : (prev ? -1 : 0);
}

static s32 sUseNoReload[PORT_PADS]; /* this tick's btap came from the Port use key */

/**
 * bondviewProcessInput, right before "if (moveData.btap)": 1 = the Port use
 * key was pressed -> the caller sets moveData.btap (the game then handles
 * tank enter/exit, or arms field_D0 for lv.c's interact).
 */
s32 portJoyPortUseTap(void)
{
    s32 p;
    s32 pad = joyPortPad();
    if (pad < 0) {
        return 0;
    }
    /* permission FIRST: while the watch is up the latch must survive for
     * portJoyPortUseMenuPressed (use = Confirm there); a press nobody
     * takes expires by itself (PORT_LATCH_MAX_POLLS). Cutscene Actions
     * lets it through on an intro camera (bondview2.c). */
    if (!joyPortPermitted()) {
        extern s32 portCutsceneActionsLive(void);

        if (!portCutsceneActionsLive()) {
            return 0;
        }
    }
    joyPortDrop(pad, PORTACT_MENU_ACCEPT); /* menu-only: drop banked presses */
    p = portJoyPortTake(pad, PORTACT_USE);
    if (!p) {
        return 0;
    }
    sUseNoReload[pad] = 1;
    if (joyPortDbg()) {
        portConLogf("ge: joyport: pad %d use -> B tap (tank=%d)\n", pad, g_PlayerIsInTank);
    }
    return 1;
}

/**
 * Detonate hook, called by bondview2.c at the Port use-tap site BEFORE the btap
 * block (the same ordering the vanilla A+B check has: it clears btap so the tap
 * that detonated does not also use). Returns 1 = set moveData.detonating;
 * `minesInHand` (ITEM_REMOTEMINE in the right hand) is required, otherwise the
 * press is dropped and use / reload keep their own paths. With
 * detonate_use_reload on, USE and RELOAD pressed together detonate, and that
 * press is taken here so lv.c never sees the reload and no B tap is injected.
 */
/* detonate_use_reload for the player whose tick this is, on `pad`: online a
 * remote seat's slot is only the carrier of its owner's actions, so the
 * owner's own answer comes from its userinfo, never this machine's padN_ */
static s32 joyPortSeatDetonate(s32 pad)
{
    return portJoyPortPadOptGet(pad, 1);
}

/**
 * gunfire.c (the empty-magazine idle arm): does the player whose tick this is
 * keep the empty remote mine slot until a trigger press (1), or switch to the
 * detonator when the trigger is let go after the last throw (0, vanilla)?
 * It changes the simulation, so every machine must answer it alike for a seat:
 * solo the global row; two or more players their own padN_ value; online a
 * remote seat its owner's userinfo (NETUI_MINESWITCH, proto 109) and an owner
 * that never said plays vanilla - never this machine's own keys.
 */
s32 portMineSwitchOnTrigger(void)
{
    extern s32 portMultiRegime(void);   /* player.c: getPlayerCount() >= 2, or a 1-seat Co-Op */
    extern s32 portPlayerSettingsSlot(s32 pn);   /* options.c: this machine's slot for pn, -1 = a remote seat */
    const s32 pn = get_cur_playernum();
    s32 slot;

    if (!portMultiRegime()) {
        return sMineSwitchOnTrigger;
    }
    slot = portPlayerSettingsSlot(pn);
    return portJoyPortPadOptGet(slot, PORTJOY_PADOPT_MINE_SWITCH);
}

s32 portJoyPortDetonate(s32 minesInHand)
{
    extern s32 getPlayerCount(void);
    extern s32 portMultiRegime(void);   /* player.c: getPlayerCount() >= 2, or a 1-seat Co-Op */
    s32 pad = joyPortPad();
    s32 fired = 0;
    if (pad < 0) {
        return 0;
    }
    /* The flag describes THIS tick's tap only. This runs first at the use-tap
     * site every tick, so a use that opened a door or worked the tank (lv.c
     * never consumes the flag then) cannot eat a later B reload. */
    sUseNoReload[pad] = 0;
    if (!joyPortPermitted()) {
        return 0;
    }
    if (portJoyPortTake(pad, PORTACT_DETONATE)) {
        fired = minesInHand;
    }
    /* a player's OWN value is a multiplayer pick: in solo the global row
     * rules, as for look_updown */
    if (minesInHand && ((portMultiRegime()) ? joyPortSeatDetonate(pad) : sDetonateUseReload)) {
        /* A chord, not either key alone: the second of use / reload is pressed
         * while the first is still down (sPrevDown is the level for a one-shot
         * action). The second press is taken so it does not also reload or use;
         * a lone press does what it always does. */
        const s32 useDown = sPrevDown[pad][PORTACT_USE] != 0;
        const s32 relDown = sPrevDown[pad][PORTACT_RELOAD] != 0;

        if (relDown && portJoyPortTake(pad, PORTACT_USE)) {
            fired = 1;
        }
        if (useDown && portJoyPortTake(pad, PORTACT_RELOAD)) {
            fired = 1;
        }
    }
    if (fired && joyPortDbg()) {
        portConLogf("ge: joyport: pad %d detonate (remote mines)\n", pad);
    }
    return fired;
}

/**
 * USE = CONFIRM in menus: the frontend tick (front.c menu_init, every pad) and
 * the watch tick (options.c, player 1) take a fresh use press and inject A for
 * that pad. Not gated on controls-live, because these callers ARE the not-live
 * contexts (in play portJoyPortUseTap takes the latch first, so a use tap never
 * doubles as A).
 */
s32 portJoyPortUseMenuPressed(s32 pad)
{
    pad = joyPortPhysPad(pad); /* the argument is a PLAYER number */
    if (pad < 0) {
        return 0;
    }
    { /* both taken, so one press never fires twice */
        const s32 use = portJoyPortTake(pad, PORTACT_USE);
        const s32 acc = portJoyPortTake(pad, PORTACT_MENU_ACCEPT);
        if (!use && !acc) {
            return 0;
        }
    }
    if (joyPortDbg()) {
        portConLogf("ge: joyport: pad %d use / menu_accept -> A (menu confirm)\n", pad);
    }
    return 1;
}

/**
 * USE HELD = A HELD in the frontend: the 007-mode bars drag while A/Z is held
 * (front.c interface_menu09_007options), so the held level has to travel too,
 * not just the one-tick confirm edge. Plain level of the last poll; no latch,
 * nothing taken.
 */
s32 portJoyPortUseHeld(s32 pad)
{
    if (pad < 0 || pad >= PORT_PADS) {
        return 0;
    }
    return sPrevDown[pad][PORTACT_USE] || sPrevDown[pad][PORTACT_MENU_ACCEPT];
}

/**
 * INVENTORY = BACK in menus: front.c menu_init takes a fresh prev/next
 * inventory press and injects B for that pad. Both are taken so one press never
 * fires twice; in play portJoyPortPlayerTick takes them first.
 */
s32 portJoyPortBackMenuPressed(s32 pad)
{
    s32 a, b;
    pad = joyPortPhysPad(pad); /* the argument is a PLAYER number */
    if (pad < 0) {
        return 0;
    }
    a = portJoyPortTake(pad, PORTACT_PREV_INV);
    b = portJoyPortTake(pad, PORTACT_NEXT_INV);
    if (portJoyPortTake(pad, PORTACT_MENU_BACK)) {
        a = 1;
    }
    if (!a && !b) {
        return 0;
    }
    if (joyPortDbg()) {
        portConLogf("ge: joyport: pad %d inventory / menu_back -> B (menu back)\n", pad);
    }
    return 1;
}

/**
 * MENU BACK alone, for the WATCH. The gadget buttons deliberately do NOT back
 * out there (they never have), so the watch cannot share the call above.
 */
s32 portJoyPortMenuBackPressed(s32 pad)
{
    return portJoyPortTakePad(pad, PORTACT_MENU_BACK);
}

/**
 * CUTSCENE SKIP: a fresh use / reload / prev / next inventory press (the four
 * face buttons on the built-in layout) counts as a skip at bondview2.c's two
 * camera sites (intro camera, Bond swirl), which ask only while the camera is
 * up. The demo exit (ramromreplay.c ramrom_replay_handler, pad 0) asks too,
 * where a Port press is a real input like any N64 button.
 */
s32 portJoyPortSkipPressed(s32 pad)
{
    s32 hit = 0;
    s32 i;
    pad = joyPortPhysPad(pad); /* the argument is a PLAYER number */
    if (pad < 0) {
        return 0;
    }
    /* Every one-shot Port action counts as a skip (reload, use, walk toggle,
     * weapon and gadget cycling, crouch toggle, watch pages, objectives); held
     * movement modifiers (walk / run / crouch hold) and the sticks do not.
     * watch_up / watch_down act only in the watch, so they do not skip either,
     * nor does gyro_recenter (a calibration, not a press at the game). */
    for (i = 0; i < PORTACT_COUNT; i++) {
        if (i == PORTACT_WATCH_UP || i == PORTACT_WATCH_DOWN || i == PORTACT_GYRO_RECENTER
            || i == PORTACT_SCREENSHOT) {   /* a screenshot never skips what it is taking */
            continue;
        }
        if ((i == PORTACT_USE || i == PORTACT_PREV_WEAPON || i == PORTACT_NEXT_WEAPON) && sCutsceneActions) {
            continue;   /* Cutscene Actions: use and the weapon binds act instead (bondview2.c) */
        }
        if (sPortActs[i].oneshot && portJoyPortTake(pad, i)) {
            hit = 1;
        }
    }
    if (hit && joyPortDbg()) {
        portConLogf("ge: joyport: pad %d port button -> skip press (cutscene / demo exit)\n", pad);
    }
    return hit;
}

/**
 * PAUSE TO OBJECTIVES (options.c, the watch's START site): a fresh
 * watch_objectives press = open the watch on the Briefing (objectives) page, or close it.
 */
s32 portJoyPortWatchObjectivesPressed(s32 pad)
{
    pad = joyPortPhysPad(pad); /* the argument is a PLAYER number */
    if (pad < 0) {
        return 0;
    }
    if (!portJoyPortTake(pad, PORTACT_WATCH_OBJECTIVES)) {
        return 0;
    }
    if (joyPortDbg()) {
        portConLogf("ge: joyport: pad %d watch_objectives -> START + Briefing (objectives) page / close\n", pad);
    }
    return 1;
}

/** lv.c: after bond_interact_object() found nothing - skip the reload
 *  fallback when the tap was the Port use key (consumes the flag). */
s32 portJoyPortUseNoReload(void)
{
    s32 r;
    s32 pad = joyPortPad();
    if (pad < 0) {
        return 0;
    }
    r = sUseNoReload[pad];
    sUseNoReload[pad] = 0;
    return r;
}

/**
 * bondviewProcessInput: crouch step this tick: -1 = go down (squat), +1 = go up
 * (stand), 0 = nothing. A toggle press latches "crouch wanted"; the hold key
 * wants it while held.
 *
 * The Port crouch is a LEVEL, pushed down EVERY tick while wanted. In aim mode
 * the game sets moveData.crouchUp every tick that C-down/D-down is not held, so
 * a one-tick crouchDown would be stood straight back up. If the game resets the
 * crouch under us (death, tank, level change) the toggle latch is dropped so
 * Bond does not respawn crouched.
 *
 * The stand-up is a level too: a stand is owed until crouchpos actually reads
 * CROUCH_STAND, so it survives ticks where the movement block did not run,
 * another source asserted crouchDown (the game tests that first), or controls
 * were not live. It ends by itself, since adjust(+2) clears the whole
 * SQUAT..STAND range in one go; crouching again cancels it.
 *
 * Why the vanilla stand-up can stop working: a keyboard player is control style
 * 1.1, where crouchUp is just "insightaimmode && weapon allows crouch" (the
 * D-pad/C-button term is always true with no D-pad bound), so aiming stands
 * Bond up. That fails only if this function returns -1, because the caller then
 * overwrites crouchUp with crouchDown. -1 is asserted every tick while the
 * toggle latch is set, and only another crouch_toggle press cleared it, which
 * the shipped keyboard binds lack (crouch_hold is Left Ctrl; the pad has the
 * toggle on left-stick click, and with p1_hybrid both drive player 1). So the
 * hold key's press now clears the latch.
 *
 * Reasoned from the code, not reproduced. GE_JOYPORTDBG=1 logs every crouch
 * transition, including the "cleared the toggle latch" line.
 */
typedef struct {
    s32 wanted;       /* toggle latch */
    s32 holdWas;      /* hold key was down on the previous tick */
    s32 standPending; /* stand-up owed (toggle off / hold release) */
    s32 wasSquat;     /* we have seen crouchpos == SQUAT while active */
    s32 holdEaten;    /* this hold press was spent clearing the latch, not crouching */
} JoyPortCrouch;
static JoyPortCrouch sCrouch[PORT_PADS];

s32 portJoyPortCrouchStep(void)
{
    JoyPortCrouch *c;
    s32 toggle;
    s32 hold;
    s32 active;
    s32 step = 0;
    s32 pad = joyPortPad();

    if (pad < 0) {
        return 0;
    }
    c = &sCrouch[pad];
    toggle = portJoyPortTake(pad, PORTACT_CROUCH_TOGGLE);
    hold = joyPortHeld(pad, PORTACT_CROUCH_HOLD);
    if (portNoclipActive()) {
        /* Noclip (FORK-072): crouch_hold falls instead, so Bond stays standing */
        c->wanted = 0;
        c->holdWas = hold;
        c->holdEaten = 0;
        c->standPending = 0;
        return g_CurrentPlayer->crouchpos != CROUCH_STAND ? 1 : 0;
    }
    if (g_PlayerIsInTank) {
        c->wanted = 0;
        c->wasSquat = 0;
        c->holdWas = hold;
        return 0;
    }
    if (toggle && joyPortPermitted()) {
        c->wanted = !c->wanted;
        if (joyPortDbg()) {
            portConLogf("ge: joyport: pad %d crouch toggle -> %s (crouchpos %d)\n", pad, c->wanted ? "CROUCH" : "STAND",
                    g_CurrentPlayer->crouchpos);
        }
        if (!c->wanted) {
            c->standPending = 1;
        }
    }
    /* The hold key's press clears the toggle latch and asks for a stand, and
     * that press is eaten so keeping the key down does not immediately
     * re-crouch. Without this, a latch set by a stray pad stick-click could not
     * be undone from the keyboard, and the every-tick crouchDown kept
     * overriding the vanilla hold-aim stand-up (see the header above). */
    if (hold && !c->holdWas && c->wanted) {
        c->wanted = 0;
        c->standPending = 1;
        c->holdEaten = 1;
        if (joyPortDbg()) {
            portConLogf("ge: joyport: pad %d crouch key cleared the toggle latch -> STAND\n", pad);
        }
    }
    if (!hold) {
        c->holdEaten = 0;
    }
    if (c->holdEaten) {
        hold = 0;
    }
    if (c->holdWas && !hold && !c->wanted) {
        c->standPending = 1; /* release edge */
    }
    c->holdWas = hold;
    active = c->wanted || hold;

    /* the game reset the crouch while we held it down: drop the latch */
    if (active && c->wasSquat && g_CurrentPlayer->crouchpos == CROUCH_STAND && !hold) {
        if (joyPortDbg()) {
            portConLogf("ge: joyport: crouch latch dropped (game reset crouchpos)\n");
        }
        c->wanted = 0;
        active = 0;
        c->standPending = 0;
    }
    if (!active) {
        c->wasSquat = 0;
    }
    if (!joyPortPermitted()) {
        /* The tilde console blanks the buttons but leaves Bond's movement block
         * running, so a Toggle aim's auto stand-up would get through and the
         * check above would drop the latch as a game
         * reset. Keep holding him down while it is open. */
        extern s32 portConIsOpen(void);

        if (active && portConIsOpen()) {
            return -1;
        }
        return 0;
    }
    if (active) {
        c->standPending = 0;
        if (g_CurrentPlayer->crouchpos == CROUCH_SQUAT) {
            c->wasSquat = 1;
        }
        step = -1; /* every tick: beats the aim-mode auto stand-up */
        if (joyPortDbg()) {
            static u32 t;
            if ((++t % 120u) == 0u) {
                portConLogf("ge: joyport: crouch held down (crouchpos %d, aim=%d)\n",
                        g_CurrentPlayer->crouchpos, g_CurrentPlayer->insightaimmode);
            }
        }
    } else if (c->standPending) {
        if (g_CurrentPlayer->crouchpos != CROUCH_STAND) {
            step = 1; /* EVERY tick until he is actually up - see the header */
            if (joyPortDbg()) {
                portConLogf("ge: joyport: crouch UP owed (crouchpos %d)\n", g_CurrentPlayer->crouchpos);
            }
        } else {
            c->standPending = 0; /* he is up: the debt is paid */
            if (joyPortDbg()) {
                portConLogf("ge: joyport: crouch UP done\n");
            }
        }
    }
    return step;
}

/**
 * bondviewProcessInput: an N64 pad stood Bond up (aim + C-up / D-up) while a
 * keyboard crouch was latched. Drops the toggle latch and owes a stand, the
 * same as a second crouch_toggle press. A held crouch_hold key still wins:
 * returns 1 only when nothing keeps him down.
 */
s32 portJoyPortCrouchRelease(void)
{
    JoyPortCrouch *c;
    s32 pad = joyPortPad();

    if (pad < 0) {
        return 0;
    }
    c = &sCrouch[pad];
    if (c->wanted) {
        c->wanted = 0;
        c->standPending = 1;
        if (joyPortDbg()) {
            portConLogf("ge: joyport: pad %d N64 stand-up cleared the toggle latch -> STAND\n", pad);
        }
    }
    return !sHeld[pad][PORTACT_CROUCH_HOLD];
}

/**
 * Inventory scroll whitelist: the items prev/next inventory step through. Only
 * items that do something in the right hand are listed (keys, documents, tapes
 * and beta leftovers are skipped); the rest are still on the watch's Inventory
 * page, they just take no scroll step.
 *   - placed / thrown by the hand (gunfire.c): bomb case, plastique, bug, micro
 *   camera, GoldenEye key
 *   - "use on the prop in front" (gunfire.c GUN_ANIM_STATE_USE_ITEM): door
 *   decoder, bomb defuser, data thief,
 *     explosive floppy, DAT tape
 *   - used in place: key analyser case, weapon case, camera, watch magnet (attract)
 * The order here is irrelevant (the scroll follows the watch list order).
 */
static const s16 sInvScrollItems[] = {
    ITEM_BOMBCASE,
    ITEM_PLASTIQUE,
    ITEM_BUG,
    ITEM_MICROCAMERA,
    ITEM_GOLDENEYEKEY,
    ITEM_DOORDECODER,
    ITEM_BOMBDEFUSER,
    ITEM_DATATHIEF,
    ITEM_EXPLOSIVEFLOPPY,
    ITEM_DATTAPE,
    ITEM_KEYANALYSERCASE,
    ITEM_WEAPONCASE,
    ITEM_CAMERA,
    ITEM_WATCHMAGNETATTRACT,
};

/** 1 = item id takes an inventory-scroll step (and shows its name on the HUD). */
s32 portJoyPortInvScrollItem(s32 id)
{
    size_t i;
    for (i = 0; i < sizeof(sInvScrollItems) / sizeof(sInvScrollItems[0]); i++) {
        if (sInvScrollItems[i] == id) {
            return 1;
        }
    }
    return 0;
}

/**
 * gunfire.c generate_ammo_total_microcode: the name to draw in the left-hand
 * ammo slot, or NULL. The name sits where the dual-wield ammo counter goes for
 * as long as a whitelisted item is in the right hand, however it was equipped
 * (scroll keys or the watch page). It is the short watch name
 * (bondinvGetNameByIndex), long name as fallback, with EXACTLY ONE trailing
 * newline: textMeasure only accumulates height on '\n', so without it the name
 * measures 0 high and HUDVALIGN_MIDDLE draws it half a line under the ammo
 * digits (format "%d\n"). Resolved every frame, nothing cached across loads,
 * since text overrides are per-level state.
 */
const char *portJoyPortGadgetHudName(void)
{
    extern u16 *bondinvGetNameByIndex(s32 index);
    extern u16 *bondinvGetLongNameByIndex(s32 index);
    static char sName[64];
    s32 right = getCurrentPlayerWeaponId(GUNRIGHT);
    s32 n, idx;

    if (!portJoyPortInvScrollItem(right)) {
        return NULL;
    }
    n = bondinvCountTotalItemsInInv();
    for (idx = 0; idx < n; idx++) {
        if (bondinvGetTextbyInvIndex(idx) == right) {
            const char *name = (const char *) bondinvGetNameByIndex(idx);
            size_t len;
            if (name == NULL || name[0] == '\0') {
                name = (const char *) bondinvGetLongNameByIndex(idx);
            }
            if (name == NULL || name[0] == '\0') {
                return NULL;
            }
            len = strlen(name);
            if (len >= sizeof(sName) - 1) {
                len = sizeof(sName) - 2;
            }
            memcpy(sName, name, len);
            sName[len] = '\0';
            while (len > 0 && (sName[len - 1] == '\n' || sName[len - 1] == '\r')) {
                sName[--len] = '\0';
            }
            if (len == 0) {
                return NULL;
            }
            sName[len++] = '\n'; /* one line high for textMeasure, like the digits */
            sName[len] = '\0';
            return sName;
        }
    }
    return NULL;
}

/**
 * Next/previous whitelisted inventory item from the equipped watch index.
 * Walk direction dir (+1/-1) through the watch list (wrapping), first entry
 * in sInvScrollItems wins; nothing happens with no such item.
 */
static void joyPortCycleInventory(s32 dir)
{
    s32 n = bondinvCountTotalItemsInInv();
    s32 cur = bondinvGetCurEquippedItem();
    s32 k;

    if (n <= 0) {
        return;
    }
    if (cur < 0 || cur >= n) {
        cur = (dir > 0) ? n - 1 : 0; /* unknown: start from the edge so the first step lands on index 0 / n-1 */
    }
    for (k = 1; k <= n; k++) {
        s32 idx = ((cur + dir * k) % n + n) % n;
        s32 id = bondinvGetTextbyInvIndex(idx);
        if (portJoyPortInvScrollItem(id)) {
            if (joyPortDbg()) {
                portConLogf("ge: joyport: inventory %s -> watch index %d item %d (was index %d, right=%d)\n",
                        dir > 0 ? "NEXT" : "PREV", idx, id, cur, getCurrentPlayerWeaponId(GUNRIGHT));
            }
            if (getCurrentPlayerWeaponId(GUNRIGHT) == id && idx == cur) {
                return;
            }
            /* Animated switch (lower / swap / raise) exactly like the A-tap
             * cycle, because the watch's instant hard-set does not lower the
             * weapon. The swap records previous_weapon, so the A / prev / next
             * cycle snaps back to the last real gun from any gadget (gun.c
             * advance_/backstep_through_inventory); the item name is drawn by
             * generate_ammo_total_microcode (portJoyPortGadgetHudName) while it
             * is held. */
            {
                extern void gunRequestHandWeaponChange(enum GUNHAND hand, s32 nextWeapon, s32 cycleDirection);
                gunRequestHandWeaponChange(GUNRIGHT, id, dir);
                gunRequestHandWeaponChange(GUNLEFT, ITEM_UNARMED, dir);
            }
            return;
        }
    }
    if (joyPortDbg()) {
        portConLogf("ge: joyport: inventory %s: no non-gun item (%d entries)\n", dir > 0 ? "NEXT" : "PREV", n);
    }
}

/**
 * lv.c per-player render tick, right after the vanilla "B: use, else
 * reload" block - reload / inventory cycling live here because that is
 * where the game itself runs the reloads (use is a btap, see above).
 */
/**
 * Gadget equip cue: plays the mine-placing sound at double speed whenever a gadget is equipped.
 *
 * In this enum the sound is ATTACH_MINE_SFX = 241 = 0xF1; 0xF0 is
 * HIT_BULLET_METAL_A4_SFX. (Entry 0 of the bank is NOTHING_SFX, a reserved slot
 * sndPlaySfx rejects, so a tool listing only real sounds sits one below this
 * table.)
 *
 * It fires off the equipped item rather than the equip paths: the right hand
 * becoming a gadget is the one fact shared by the Port prev/next binds, the
 * watch inventory page and the vanilla A-tap cycle. It is per player, because
 * split-screen runs this once per player per frame.
 */
static void joyPortGadgetCueTick(void)
{
    extern void *portSndPlaySfxPitched(void *bank, s16 id, f32 pitch); /* snd.c */
    extern void *g_musicSfxBufferPtr;                                  /* music.h ALBank * */
    static s16 lastitem[PORT_PADS];
    s32 p = get_cur_playernum();
    s32 right;

    if (p < 0 || p >= PORT_PADS) {
        return;
    }
    right = getCurrentPlayerWeaponId(GUNRIGHT);
    if ((s16) right == lastitem[p]) {
        return;
    }
    lastitem[p] = (s16) right;
    if (portJoyPortInvScrollItem(right)) {
        void *st = portSndPlaySfxPitched(g_musicSfxBufferPtr, ATTACH_MINE_SFX, 2.0f);

        if (joyPortDbg()) {
            portConLogf("ge: joyport: gadget cue - sfx %d ATTACH_MINE x2 speed on item %d, state %s\n",
                    ATTACH_MINE_SFX, right, st ? "ok" : "NULL");
        }
    }
}

void portJoyPortPlayerTick(void)
{
    s32 reload, previnv, nextinv;
    s32 pad = joyPortPad();

    /* Before the pad and permission gates: equipping is a game-state edge, not
     * a bind, so the cue must not depend on which pad this player has or on the
     * controls being live this tick. */
    joyPortGadgetCueTick();

    if (pad < 0) {
        return;
    }
    /* permission FIRST (like use): while a cutscene / menu is up these
     * latches belong to the skip / menu-back paths; unclaimed presses
     * expire by themselves */
    if (!joyPortPermitted()) {
        return;
    }
    joyPortDrop(pad, PORTACT_MENU_BACK); /* menu-only: drop banked presses */
    reload = portJoyPortTake(pad, PORTACT_RELOAD);
    previnv = portJoyPortTake(pad, PORTACT_PREV_INV);
    nextinv = portJoyPortTake(pad, PORTACT_NEXT_INV);
    if (g_PlayerIsInTank) {
        /* Only the tank's own gun has nothing to reload (its "reload" animation
         * would run on the tank hand); any other weapon in hand reloads as on
         * foot. Inventory cycling stays out of the tank. */
        if (reload && getCurrentPlayerWeaponId(GUNRIGHT) != ITEM_TANKSHELLS) {
            if (joyPortDbg()) {
                portConLogf("ge: joyport: reload in tank (right=%d)\n", getCurrentPlayerWeaponId(GUNRIGHT));
            }
            attempt_reload_item_in_hand(GUNRIGHT);
            attempt_reload_item_in_hand(GUNLEFT);
        }
        return;
    }
    if (joyPortDbg()) { /* hands state once a second: what is really held */
        static u32 t;
        if ((++t % 60u) == 0u) {
            portConLogf("ge: joyport: hands right=%d (state %d next %d prev %d) left=%d (state %d next %d prev %d) equipidx=%d\n",
                    g_CurrentPlayer->hands[GUNRIGHT].weaponnum, g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state,
                    g_CurrentPlayer->hands[GUNRIGHT].weapon_next_weapon, g_CurrentPlayer->hands[GUNRIGHT].previous_weapon,
                    g_CurrentPlayer->hands[GUNLEFT].weaponnum, g_CurrentPlayer->hands[GUNLEFT].weapon_action_state,
                    g_CurrentPlayer->hands[GUNLEFT].weapon_next_weapon, g_CurrentPlayer->hands[GUNLEFT].previous_weapon,
                    bondinvGetCurEquippedItem());
        }
    }
    if (reload) {
        if (joyPortDbg()) {
            portConLogf("ge: joyport: reload (right=%d anim=%d)\n", getCurrentPlayerWeaponId(GUNRIGHT),
                    g_CurrentPlayer->hands[GUNRIGHT].weapon_current_animation);
        }
        attempt_reload_item_in_hand(GUNRIGHT);
        attempt_reload_item_in_hand(GUNLEFT);
    }
    if (joyPortChordBack(pad, PORTACT_NEXT_INV)) {
        sShootTap[pad] = 0;   /* one step per tap */
        previnv = 1;
    }
    if (previnv) {
        joyPortCycleInventory(-1);
    }
    if (nextinv) {
        joyPortCycleInventory(1);
    }
}

/* ---- twin stick ----------------------------------------------------------- */
/*
 * Twin stick. GE's 2.x control styles read a SECOND N64 pad (index playernum +
 * playerCount, bondview2.c bondviewProcessInput) for the other stick and its Z,
 * which caps 2.x at two players with two physical pads each. These hooks hand
 * the game the player's OWN controller's right stick instead (input_pc.c
 * portInputPadTwinStick: SDL game controllers, DInput axes 2/3, launcher custom
 * maps), with LT as the second pad's Z, so all four players can use 2.x with
 * one controller each. Pads without a right stick (raphnet N64 adapters, empty
 * slots) report "not capable" and the game takes its vanilla second-pad path.
 *
 * Harness: GE_TWINSTICK_AUTO="x,y[,style]" fakes a right stick for pad 0 (N64
 * units) and, with the optional style (4..7 = 2.1..2.4), forces that control
 * style at the hook - headless proof without a controller.
 */
#ifdef GE_VIDEO
#endif

static s32 sTwinAuto = -1;      /* -1 unparsed, 0 off, 1 on */
static s32 sTwinAutoX, sTwinAutoY, sTwinAutoStyle = -1;
static s32 sTwinAutoPads = 1;   /* GE_TWINSTICK_AUTO_PADS=N: fake it on pads 0..N-1 (MP proof) */

static void joyPortTwinAutoParse(void)
{
    const char *e = getenv("GE_TWINSTICK_AUTO");
    const char *p = getenv("GE_TWINSTICK_AUTO_PADS");
    sTwinAuto = 0;
    if (p != NULL) {
        sTwinAutoPads = atoi(p);
        if (sTwinAutoPads < 1) sTwinAutoPads = 1;
        if (sTwinAutoPads > PORT_PADS) sTwinAutoPads = PORT_PADS;
    }
    if (e != NULL && *e != '\0') {
        sTwinAuto = 1;
        sTwinAutoX = atoi(e);
        while (*e != '\0' && *e != ',') e++;
        if (*e == ',') {
            sTwinAutoY = atoi(++e);
            while (*e != '\0' && *e != ',') e++;
            if (*e == ',') {
                sTwinAutoStyle = atoi(++e);
            }
        }
        portConLogf("ge: joyport: GE_TWINSTICK_AUTO pad0 right=(%d,%d) style=%d\n",
                sTwinAutoX, sTwinAutoY, sTwinAutoStyle);
    }
}

/** 1 = pad has a right stick to twin-stick with (menus: 2.x allowed for that player). */
s32 portJoyTwinStickCapable(s32 pad)
{
    pad = joyPortPhysPadStrict(pad); /* the argument is a PLAYER number: remote seats own no pad */
    if (pad < 0) {
        return 0;
    }
    if (sTwinAuto < 0) {
        joyPortTwinAutoParse();
    }
    if (sTwinAuto && pad >= 0 && pad < sTwinAutoPads) {
        return 1;
    }
#ifdef GE_VIDEO
    return portInputPadTwinStickCapable(pad);
#else
    return 0;
#endif
}

/**
 * bondview2.c 2.x block: the second pad's stick for player `pad` from its own
 * controller. muteC = controls live (the right stick must not also fire C
 * buttons while it aims; in the watch it must). 0 = not capable, take the
 * vanilla second-pad read.
 *
 * Move / Look: the launcher rows "Move stick" (padN_stick_x/y) and "Look stick"
 * (padN_look_x/y) default to left / right, and the control STYLE decides which
 * N64 pad each one feeds. Styles 2.1 / 2.3 read pad 1 as move and the second
 * pad as look; 2.2 / 2.4 are the reverse (pad 1 = look, second pad = move, the
 * modern layout), so lookOnPad1 = 1 tells input_pc.c to feed pad 1 from the
 * Look stick and hand the Move stick back here as the second pad, while
 * controls are live only (menus and the watch keep Move on pad 1).
 */
s32 portJoyTwinStickRead(s32 pad, s8 *x, s8 *y, s32 muteC, s32 lookOnPad1)
{
    pad = joyPortPhysPadStrict(pad); /* PLAYER number in; a remote seat's second pad comes off the wire instead */
    if (pad < 0) {
        return 0;
    }
    s32 ok = 0;
    if (sTwinAuto < 0) {
        joyPortTwinAutoParse();
    }
    if (sTwinAuto && pad >= 0 && pad < sTwinAutoPads) {
        *x = (s8) sTwinAutoX;
        *y = (s8) sTwinAutoY;
        ok = 1;
    }
#ifdef GE_VIDEO
    else {
        ok = portInputPadTwinStick(pad, x, y, muteC, lookOnPad1);
    }
#endif
    if (ok && joyPortDbg()) {
        static u32 t;
        if ((++t % 60u) == 0u) {
            portConLogf("ge: joyport: twin stick pad %d second=(%d,%d) muteC=%d lookOnPad1=%d\n",
                    pad, *x, *y, muteC, lookOnPad1);
        }
    }
    return ok;
}

/** Harness only: the control style GE_TWINSTICK_AUTO asked for, or -1. */
s32 portJoyTwinStickAutoStyle(void)
{
    if (sTwinAuto < 0) {
        joyPortTwinAutoParse();
    }
    return sTwinAuto ? sTwinAutoStyle : -1;
}

