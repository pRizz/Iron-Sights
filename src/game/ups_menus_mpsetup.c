/* The multiplayer set-up's lists: Game Length, Weapons and its editor, Game Limits, Load and Save
 * Settings, and the teams (FORK-148).
 *
 * The fork's own, cut from its front.c when upstream 1.1.0's Core commit was merged (UPS-002
 * decision 1). Every other menu it had there is in upstream's files since UPS-007
 * (port/src/menu_*.c); these stay until upstream's menu_mpsetup.c and menu_mpcheats.c arrive
 * (UPS-010), which this file goes with. It shares upstream's menu state (menu_internal.h) and
 * keeps none of its own beside it. */
#include <os_extension.h>
#include "port_util.h" /* portEnv*: cached environment switches */
#include <stdio.h> /* frontDrawCursor GE_DUMP_BOND probe */
#include <stdlib.h> /* getenv / atoi: harness knobs */
#include "cartconst.h" /* CART_K: constants this cart's code holds (cartconst.c) */
#include <assets/oddtextures.h>
#include "assets/image_externs.h"
#include <ultra64.h>
#include <bondgame.h>
#include <bondconstants.h>
#include <boss.h>
#include <fr.h>
#include "language.h"
#include <joy.h>
#include <music.h>
#include <random.h>
#include <snd.h>
#include <macro.h>  
#include "bondview.h"
#include "chr.h"
#include "chr_b.h"
#include "chraction.h"
#include "cheat.h"
#include "chrobjdata.h"
#include "file2.h"
/* PORT: these declare functions this file called undeclared (implicit int on 64-bit) */
#include "debugmenu_handler.h"
#include "gun.h"
#include "propobj.h"
#include <string.h>
extern int atoi(const char *);     /* libc; the hosted <stdlib.h> clashes with game headers */
#include "romdata_cdata.h"  /* cast parade served from the cart */
#include "front.h"
#include "image_bank.h"
#include "lv.h"
#include "initanitable.h"
#include "mp_weapon.h"
#include "math_floor.h"
#include "objective_status.h"
#include "player.h"
#include "spectrum.h"
#include "textrelated.h"
#include "blood_animation.h"
#include "game/othermodemicrocode.h"
#include "game/bondwalk2.h"
#include "game/file2.h"
#include "objecthandler.h"
#include "dyn.h"
#include "assets/obseg/text/LtitleE.h"
#include "romdata.h"
#include "matrixmath.h"
#include "bg.h"
#include "chrai.h"
#include "title.h"
#include <assets/font_dl.h>
#include "image.h"
#include "ob.h"
#include "gbi_extension.h"
#include "model.h"
#include "port_game.h"
#include "port_mpstats.h" /* the Player Options Stats page */
#include "port_options.h"
#include "menu_internal.h"

#ifndef TARGET_N64
/* LIMITS (the MP setup's Limits screen, which replaced the Character row): the
 * time limit in minutes, the kill limit and the lives, 0 = none for each.
 * Game Length's presets write the first two. YOLT keeps Rare's two lives and
 * no limits, and flag tag has no kill limit. Demo playback uses Rare's
 * game_length, which the demo records. */
s32 port_mp_lim[PORT_LIM_COUNT] = { 10, 0, 0 };   /* Rare's default, LEN_10MIN */
extern s32 get_is_ramrom_flag(void);

/* Game Length's preset i into the time and kill limits */
void portMpLimFromLength(s32 i)
{
    port_mp_lim[PORT_LIM_TIME] = multi_game_lengths[i].time / MINS_TO_TIMER60(1);
    port_mp_lim[PORT_LIM_KILLS] = multi_game_lengths[i].points;
}

s32 get_players_team_or_scenario_item_flag(int player);
void set_players_team_or_scenario_item_flag(int player, s32 flag);

s32 portMpTeamScenario(void)
{
    return scenario == SCENARIO_2v2 || scenario == SCENARIO_3v1 || scenario == SCENARIO_2v1;
}

/* TEAMS IN ANY SCENARIO: Game Limits' Teams row puts three or four players on
 * two sides, red (0) and blue (1), whatever the scenario - 2 v 1, 2 v 2 or
 * 3 v 1 as each player's colour falls. Rare's team scenarios are off the
 * Scenario list; they kept the sides in have_token_or_goldengun, which Flag
 * Tag and the Golden Gun overwrite during a match, so these sides have an
 * array of their own. Demos (and GE_MPSCENARIO) still play Rare's team
 * scenarios, with Rare's sides. */
s32 port_mp_teams_on;
s32 port_mp_team[MAX_PLAYER_COUNT] = { 0, 1, 0, 1 };

/* Flag Tag and the Golden Gun keep their holder's colours: no teams there */
static s32 portMpTeamsAllowed(void)
{
    return get_selected_num_players() >= 3 && scenario != SCENARIO_TLD && scenario != SCENARIO_MWTGG;
}

/* Teams set on Game Limits, with the players and a scenario for it */
static s32 portMpTeamsPicked(void)
{
    return port_mp_teams_on && portMpTeamsAllowed();
}

s32 portMpTeamsOn(void)
{
    return portMpTeamScenario() || (portMpTeamsPicked() && get_is_ramrom_flag() == 0);
}

s32 portMpTeamOf(s32 player)
{
    if (player < 0 || player >= MAX_PLAYER_COUNT)
    {
        return 0;
    }
    return portMpTeamScenario() ? (get_players_team_or_scenario_item_flag(player) != 0) : port_mp_team[player];
}

/* the radar's and score screen's colours: red 0 / blue 1 by team, else Flag
 * Tag's or the Golden Gun's holder as Rare's, else -1 for none */
s32 portMpColourSide(s32 player)
{
    if (portMpTeamsOn())
    {
        return portMpTeamOf(player);
    }
    if (scenario == SCENARIO_TLD || scenario == SCENARIO_MWTGG)
    {
        return g_playerPlayerData[player].have_token_or_goldengun != 0;
    }
    return -1;
}

/* A team scenario's teams live in have_token_or_goldengun, which Flag Tag and
 * the Golden Gun also write during a match and nothing resets, and B backs out
 * of Rare's team screen (portTeamsLeave) without committing. So the flags can
 * hold no teams at all (every player 0: one team, the lives check ends the
 * match at once and Friendly Fire off blocks every hit). When they don't make
 * the scenario's sides (2 v 2, or one lone player on team 1 against the rest),
 * use the team screen's own opening picks (init_menu14_mpteamsel's teamsize:
 * 2v2 = players 1 and 4 v 2 and 3; the lone player is 4, or 3 in 2v1). */
void portMpTeamsEnsure(void)
{
    const s32 n = get_selected_num_players();
    const s32 lone = (scenario == SCENARIO_2v1) ? 2 : 3;
    s32 count[2] = { 0, 0 };
    s32 i;

    if (!portMpTeamScenario())
    {   /* Game Limits' sides: each side needs a player, else the first split */
        for (i = 0; i < n; i++)
        {
            count[port_mp_team[i] != 0]++;
        }
        if (portMpTeamsPicked() && (count[0] == 0 || count[1] == 0))
        {
            for (i = 0; i < MAX_PLAYER_COUNT; i++)
            {
                port_mp_team[i] = i & 1;
            }
        }
        return;
    }
    for (i = 0; i < n; i++)
    {
        const s32 t = get_players_team_or_scenario_item_flag(i);

        if (t != 0 && t != 1)
        {
            count[0] = -1;
            break;
        }
        count[t]++;
    }
    if (count[0] >= 0 && count[1] == ((scenario == SCENARIO_2v2) ? 2 : 1) && count[0] == n - count[1])
    {
        return;   /* already the scenario's sides */
    }
    for (i = 0; i < MAX_PLAYER_COUNT; i++)
    {   /* the team screen's commit rule (interface_menu14_mpteams) */
        set_players_team_or_scenario_item_flag(i, (scenario == SCENARIO_2v2) ? !(i == 0 || i == lone) : (i == lone));
    }
}

s32 portMpLives(void)
{
    if (scenario == SCENARIO_YOLT)
    {
        return 2;
    }
    return (get_is_ramrom_flag() == 0) ? port_mp_lim[PORT_LIM_LIVES] : 0;
}

extern s32 portMpWeaponIsPortSet(void);   /* mp_weapon.c: custom / random / random set, 14 and up */
#define portMpWeaponIsCustomSet portMpWeaponIsPortSet

/* Game Length and Weapons open this screen (Scenario's list, menu 13) in a pick
 * mode, so all three look and behave the same and a pick returns to setup. 0 =
 * Scenario (vanilla, untouched). */
/* (enum + state: declared above interface_menu0E_mpoptions, which opens the lists) */

extern s32 portMpWeaponSetCount(void);          /* mp_weapon.c */
extern u16 portMpWeaponSetTextID(s32 set);

#define PORT_MP_PICK_Y0      0x83   /* Scenario's first row */
#define PORT_MP_PICK_PITCH   0x16   /* ...and its pitch */
#define PORT_MP_PICK_PERCOL  7      /* rows a column holds at that pitch */
#define PORT_MP_PICK_COLW    0xA8   /* the second column, for Weapons' fourteen */

static s32 portMpPickCount(void)
{
    if (port_mp_pick == PORT_MP_PICK_LENGTH)
    {
        return (scenario != SCENARIO_TLD) ? 7 : 4;   /* select_game_length's own wrap */
    }
    return portMpWeaponSetCount();
}

static s32 portMpLengthPreset(void);

static s32 portMpPickCurrent(void)
{
    return (port_mp_pick == PORT_MP_PICK_LENGTH) ? portMpLengthPreset() : getMPWeaponSet();
}

static u8 *portMpPickText(s32 i)
{
    return (u8 *) langGet((port_mp_pick == PORT_MP_PICK_LENGTH) ? multi_game_lengths[i].text_preset
                                                                 : portMpWeaponSetTextID(i));
}

static void portMpPickPos(s32 i, s32 *x, s32 *y)
{
    *x = 0x39 + (i / PORT_MP_PICK_PERCOL) * PORT_MP_PICK_COLW;
    *y = PORT_MP_PICK_Y0 + (i % PORT_MP_PICK_PERCOL) * PORT_MP_PICK_PITCH;
}

/* THE WEAPONS LIST'S OWN LAYOUT:
 *
 *     Custom            (blank)
 *     Slappers only!    Remote Mines
 *     ...  sets 0-6     ...  sets 7-13
 *
 *     Random            Random Set
 *
 * Nine rows a column, so the pitch closes up to fit the paper. A cell is a set
 * index, PORT_MP_PICK_CUSTOM_CELL for Custom, one of the two random cells, or
 * -1 for nothing. */
#define PORT_MP_WPN_PITCH        0x12
#define PORT_MP_WPN_COL1         7       /* sets in the first column, under Custom - Rare's seven */
#define PORT_MP_PICK_CUSTOM_CELL 100
#define PORT_MP_PICK_RANDOM_CELL 101     /* set 15, mp_weapon.c */
#define PORT_MP_PICK_RANDSET_CELL 102    /* set 16 */
#define PORT_MP_WPN_LASTROW      (PORT_MP_WPN_COL1 + 1)

static s32 portMpWpnAt(s32 col, s32 row, s32 nsets)
{
    if (row == PORT_MP_WPN_LASTROW)
    {
        return (col == 0) ? PORT_MP_PICK_RANDOM_CELL : PORT_MP_PICK_RANDSET_CELL;
    }
    if (col == 0)
    {
        return (row == 0) ? PORT_MP_PICK_CUSTOM_CELL : (row <= PORT_MP_WPN_COL1) ? row - 1 : -1;
    }
    return (row >= 1 && PORT_MP_WPN_COL1 + row - 1 < nsets) ? PORT_MP_WPN_COL1 + row - 1 : -1;
}

static void portMpWpnPos(s32 cell, s32 *x, s32 *y)
{
    if (cell == PORT_MP_PICK_RANDOM_CELL || cell == PORT_MP_PICK_RANDSET_CELL)
    {
        *x = 0x39 + ((cell == PORT_MP_PICK_RANDSET_CELL) ? PORT_MP_PICK_COLW : 0);
        *y = PORT_MP_PICK_Y0 + PORT_MP_WPN_LASTROW * PORT_MP_WPN_PITCH;
        return;
    }
    const s32 col = (cell != PORT_MP_PICK_CUSTOM_CELL && cell >= PORT_MP_WPN_COL1) ? 1 : 0;
    const s32 row = (cell == PORT_MP_PICK_CUSTOM_CELL) ? 0 : col ? cell - PORT_MP_WPN_COL1 + 1 : cell + 1;

    *x = 0x39 + col * PORT_MP_PICK_COLW;
    *y = PORT_MP_PICK_Y0 + row * PORT_MP_WPN_PITCH;
}

/** menu0E: open the list for one of the two rows. */
void portMpPickOpen(s32 kind)
{
    port_mp_pick = kind;
    port_mp_pick_hover = -1;
    frontChangeMenu(MENU_MP_SCENARIO_SELECT, 0);
}

static void portMpPickLeave(void)
{
    frontChangeMenu(MENU_MP_OPTIONS, FALSE); /* port_mp_pick resets in update_menu13_mpscenario */
}

/* CUSTOM WEAPON SETS: the Weapons list's first row, Custom, opens two more
 * pick modes of this same screen:
 *
 *   PORT_MP_PICK_CUSTOM  "Custom Weapons": New Set and Load Set. Load Set lists
 *                        the saved sets (port_wsets.c, WeaponSets/<NAME>.gewset,
 *                        up to 50) in the CRT drop-down and opens the one picked.
 *                        New Set opens an unnamed draft of the set in force:
 *                        build first, name at the end, to avoid piles of
 *                        badly named sets.
 *   PORT_MP_PICK_EDIT    the set's eight slots down the left (1 = weakest), with
 *                        Use This Set, Save As and Delete Set on the right. Save
 *                        As names the set on the sheet's keyboard (portOsk*) and
 *                        writes it. A draft writes nothing until then (leaving
 *                        drops it); a saved set saves every change at once. A
 *                        slot opens its weapon list (portWsetList*); D-pad
 *                        left / right steps it without the list. Delete asks
 *                        for a second press.
 *
 * A slot holds a weapon only; mp_weapon.c fills the rest from Rare's own sets.
 * B and the Previous tab step back one screen at a time. */
extern s32 portMpWeaponCatalogCount(void);           /* mp_weapon.c */
extern s32 portMpWeaponCatalogItem(s32 k);
extern s32 portMpWeaponCatalogIndex(s32 item);
extern void portMpWeaponSetItems(s32 set, s32 items[8]);
extern void portMpWeaponCustomApply(const s32 items[8]);
extern s32 portMpWeaponIsCustom(void);
extern s32 portWsetCount(void);                      /* port_wsets.c */
extern const char *portWsetName(s32 i);
extern void portWsetRescan(void);
extern s32 portWsetFull(void);
extern const char *portWsetCurrent(void);
extern void portWsetSetCurrent(const char *name);
extern s32 portWsetCleanName(const char *in, char *out, s32 n);
extern s32 portWsetLoad(const char *name, s32 items[8]);
extern s32 portWsetSave(const char *name, const s32 items[8]);
extern s32 portWsetDelete(const char *name);

#define PORT_WSET_EDIT_PITCH 0x12   /* eight slots in the height Scenario's seven take */
#define PORT_WSET_COL2_X     (0x39 + PORT_MP_PICK_COLW)

static char port_wset_name[24];     /* the set the editor has open */
static s32 port_wset_items[8];
static s32 port_wset_del_armed;     /* Delete Set was pressed once */
static s32 port_wset_list_slot = -1; /* the slot whose weapon list is up, -1 = none (portWsetList*) */
extern s32 portMpSetCount(void);        /* port_mpsettings.c */
extern const char *portMpSetName(s32 i);
extern void portMpSetRescan(void);
extern s32 portMpSetFull(void);
extern const char *portMpSetCurrent(void);
extern void portMpSetSetCurrent(const char *name);
extern s32 portMpSetRead(const char *name, char *buf, s32 size);
extern s32 portMpSetWrite(const char *name, const char *text);
extern s32 portMpSetDelete(const char *name);
s32 portMpSetApply(const char *name);

static const char *portWsetWeaponName(s32 item)
{
    switch (item)
    {
        case ITEM_UNARMED:       return "Slappers";
        case ITEM_TT33:          return "DD44 Dostovei";
        case ITEM_WPPK:          return "PP7";
        case ITEM_WPPKSIL:       return "PP7 Silenced";
        case ITEM_RUGER:         return "Cougar Magnum";
        case ITEM_THROWKNIFE:    return "Throwing Knife";
        case ITEM_SKORPION:      return "Klobb";
        case ITEM_MP5K:          return "D5K Deutsche";
        case ITEM_UZI:           return "ZMG 9mm";
        case ITEM_FNP90:         return "RC-P90";
        case ITEM_AUTOSHOT:      return "Auto Shotgun";
        case ITEM_AK47:          return "KF7 Soviet";
        case ITEM_M16:           return "AR33 Assault";
        case ITEM_SNIPERRIFLE:   return "Sniper Rifle";
        case ITEM_GRENADE:       return "Hand Grenade";
        case ITEM_GRENADELAUNCH: return "Grenade Launcher";
        case ITEM_ROCKETLAUNCH:  return "Rocket Launcher";
        case ITEM_REMOTEMINE:    return "Remote Mine";
        case ITEM_TIMEDMINE:     return "Timed Mine";
        case ITEM_PROXIMITYMINE: return "Proximity Mine";
        case ITEM_LASER:         return "Moonraker Laser";
        case ITEM_GOLDENGUN:     return "Golden Gun";
        default:                 return "?";
    }
}

/* the Weapons row on the MP setup screen, while a custom set is in force */
u8 *portWsetRowText(void)
{
    static char text[32];

    snprintf(text, sizeof(text), "%s\n", (getMPWeaponSet() == 15) ? "Random" : (getMPWeaponSet() == 16) ? "Random Set"
                                         : (portWsetCurrent()[0] != '\0') ? portWsetCurrent() : "Custom");
    return (u8 *) text;
}

void portWsetListOpen(void)
{
    portWsetRescan();
    port_mp_pick = PORT_MP_PICK_CUSTOM;
    port_mp_pick_hover = -1;
    tab_start_highlight = FALSE;
}

void portWsetEditOpen(const char *name)
{
    snprintf(port_wset_name, sizeof(port_wset_name), "%s", name);
    if (port_wset_name[0] == '\0')
    {   /* New Set: a draft of the set in force, nothing on disk yet */
        portMpWeaponSetItems(getMPWeaponSet(), port_wset_items);
    }
    else
    {
        portWsetLoad(port_wset_name, port_wset_items);
    }
    {   /* a hand-edited file's unknown weapon shows (and saves) as what plays: Slappers */
        s32 k;

        for (k = 0; k < 8; k++)
        {
            if (portMpWeaponCatalogIndex(port_wset_items[k]) < 0)
            {
                port_wset_items[k] = ITEM_UNARMED;
            }
        }
    }
    port_wset_del_armed = FALSE;
    port_wset_list_slot = -1;
    port_mp_pick = PORT_MP_PICK_EDIT;
    port_mp_pick_hover = -1;
}

/* the edit screen's rows: 0-7 the slots (left), 8 Use This Set, 9 Save As, 10 Delete Set (right) */
static void portWsetEditPos(s32 i, s32 *x, s32 *y)
{
    if (i < 8)
    {
        *x = 0x39;
        *y = PORT_MP_PICK_Y0 + i * PORT_WSET_EDIT_PITCH;
    }
    else
    {
        *x = PORT_WSET_COL2_X;
        *y = PORT_MP_PICK_Y0 + (i - 8) * PORT_MP_PICK_PITCH;
    }
}

static void portWsetPut(s32 slot, s32 item)
{
    port_wset_items[slot] = item;
    if (port_wset_name[0] != '\0')
    {   /* a saved set saves every change; a draft waits for Save As */
        portWsetSave(port_wset_name, port_wset_items);
    }
    if (portMpWeaponIsCustom() && strcmp(portWsetCurrent(), port_wset_name) == 0)
    {
        portMpWeaponCustomApply(port_wset_items);   /* the set in force follows its edits */
    }
}

/* D-pad left / right on a slot: the previous / next weapon, no list */
static void portWsetStep(s32 slot, s32 dir)
{
    const s32 n = portMpWeaponCatalogCount();
    s32 k = portMpWeaponCatalogIndex(port_wset_items[slot]);

    if (n <= 0)
    {
        return;
    }
    k = (k < 0) ? 0 : (k + ((dir < 0) ? n - 1 : 1)) % n;
    portWsetPut(slot, portMpWeaponCatalogItem(k));
}

/* Look-stick quick scroll for the CRT pop-up lists: returns this tick's steps
 * from player 1's look stick (+ = down), one step on the first push, then a
 * rate that grows with deflection (squared) up to ~36 entries a second in 60 Hz
 * fields; the C-up/down that stick also makes is ignored while pushed
 * (portMenuLookActive) to avoid double steps. */
#define PORT_LOOK_DEAD 24
s32 portMenuLookActive(void)
{
    extern s32 portInputPadLookYP1(void);   /* input_pc.c; weak 0 headless */
    const s32 y = portInputPadLookYP1();

    return y > PORT_LOOK_DEAD || y < -PORT_LOOK_DEAD;
}

s32 portMenuLookSteps(void)
{
    extern s32 portInputPadLookYP1(void);
    static f32 acc;
    static s32 wasdir;
    const s32 y = portInputPadLookYP1();
    const s32 dir = (y > PORT_LOOK_DEAD) ? -1 : (y < -PORT_LOOK_DEAD) ? 1 : 0;   /* stick up = up the list */
    f32 d;
    s32 steps;

    if (dir == 0)
    {
        acc = 0.0f;
        wasdir = 0;
        return 0;
    }
    if (dir != wasdir)
    {
        acc = 1.0f;   /* a flick is one step at once */
        wasdir = dir;
    }
    else
    {
        d = (f32) ((y < 0 ? -y : y) - PORT_LOOK_DEAD) / (f32) (85 - PORT_LOOK_DEAD);
        if (d > 1.0f) d = 1.0f;
        acc += (0.04f + d * d * 0.56f) * portTickDelta;
    }
    steps = (s32) acc;
    acc -= (f32) steps;
    return steps * dir;
}

/* The slot's weapon list: the options sheet's CRT drop-down, drawn and driven
 * the same way (A picks, B closes, wheel scrolls) but with its own state, so
 * the sheet's list code stays untouched; entries are mp_weapon.c's catalog in
 * game order. */
static s32 port_wset_list_idx;
static s32 port_wset_list_scroll;
static s32 port_wset_list_top;
static s32 port_wset_list_vis;
static f32 port_wset_list_anim;
static s32 port_wset_list_closing;

/** 1 while a list of the set-up's is up and taking input: not while it animates shut. */
s32 portWsetListTakesInput(void)
{
    return port_wset_list_slot >= 0 && !port_wset_list_closing;
}

#define PORT_WSET_LIST_X (0x39 + 0x0E)   /* past the slot's number */

/* LOAD SET: the same list, its entries the saved sets, at the
 * Load Set row; picking one opens it in the editor */
/* a limit's values (PORT_LIM_LIST_BASE + field), defined with the Limits screen */
static s32 portLimListCount(s32 field);
static const char *portLimListText(s32 field, s32 idx);
static s32 portLimListLive(s32 field);
static s32 portLimListRowY(s32 field);
static void portLimListPick(s32 field, s32 idx);

static s32 portWsetListCount(void)
{
    if (port_wset_list_slot >= PORT_LIM_LIST_BASE)
    {
        return portLimListCount(port_wset_list_slot - PORT_LIM_LIST_BASE);
    }
    return (port_wset_list_slot == PORT_MPSET_LIST_LOAD) ? portMpSetCount()
         : (port_wset_list_slot == PORT_WSET_LIST_LOAD) ? portWsetCount() : portMpWeaponCatalogCount();
}

static const char *portWsetListText(s32 idx)
{
    if (port_wset_list_slot >= PORT_LIM_LIST_BASE)
    {
        return portLimListText(port_wset_list_slot - PORT_LIM_LIST_BASE, idx);
    }
    return (port_wset_list_slot == PORT_MPSET_LIST_LOAD) ? portMpSetName(idx)
         : (port_wset_list_slot == PORT_WSET_LIST_LOAD) ? portWsetName(idx) : portWsetWeaponName(portMpWeaponCatalogItem(idx));
}

/* the entry banded as the one in use: the slot's weapon, or the custom set in force */
static s32 portWsetListLive(void)
{
    s32 k;

    if (port_wset_list_slot >= PORT_LIM_LIST_BASE)
    {
        return portLimListLive(port_wset_list_slot - PORT_LIM_LIST_BASE);
    }
    if (port_wset_list_slot == PORT_MPSET_LIST_LOAD)
    {
        for (k = 0; k < portMpSetCount(); k++)
        {
            if (strcmp(portMpSetName(k), portMpSetCurrent()) == 0)
            {
                return k;
            }
        }
        return -1;
    }
    if (port_wset_list_slot != PORT_WSET_LIST_LOAD)
    {
        return portMpWeaponCatalogIndex(port_wset_items[port_wset_list_slot]);
    }
    for (k = 0; portMpWeaponIsCustom() && k < portWsetCount(); k++)
    {
        if (strcmp(portWsetName(k), portWsetCurrent()) == 0)
        {
            return k;
        }
    }
    return -1;
}

static s32 portWsetListX(void)
{
    return (port_wset_list_slot >= PORT_LIM_LIST_BASE) ? PORT_LIM_VALUE_X   /* over the value */
         : (port_wset_list_slot == PORT_MPSET_LIST_LOAD) ? PORT_MPSET_VALUE_X   /* in line with Save / Delete's name */
         : (port_wset_list_slot >= PORT_WSET_LIST_LOAD) ? 0x39 : PORT_WSET_LIST_X;
}

static void portWsetListFollow(void)
{
    const s32 count = portWsetListCount();
    const s32 margin = 2;   /* PORT_SHEET_LIST_MARGIN */

    if (port_wset_list_idx - margin < port_wset_list_scroll)
    {
        port_wset_list_scroll = port_wset_list_idx - margin;
    }
    else if (port_wset_list_idx + margin >= port_wset_list_scroll + port_wset_list_vis)
    {
        port_wset_list_scroll = port_wset_list_idx + margin - port_wset_list_vis + 1;
    }
    if (port_wset_list_scroll > count - port_wset_list_vis) port_wset_list_scroll = count - port_wset_list_vis;
    if (port_wset_list_scroll < 0) port_wset_list_scroll = 0;
}

void portWsetListOpenFor(s32 slot)
{
    const s32 rowy = (slot >= PORT_LIM_LIST_BASE) ? portLimListRowY(slot - PORT_LIM_LIST_BASE)
                   : (slot == PORT_MPSET_LIST_LOAD) ? PORT_MP_PICK_Y0                        /* Load Settings, row 0 */
                   : (slot >= PORT_WSET_LIST_LOAD) ? PORT_MP_PICK_Y0 + PORT_MP_PICK_PITCH   /* Load Set, row 1 */
                                                   : PORT_MP_PICK_Y0 + slot * PORT_WSET_EDIT_PITCH;
    const s32 ymax = PORT_SHEET_LAST_Y;
    s32 count, live, top, at;

    port_wset_list_slot = slot;
    count = portWsetListCount();
    live = portWsetListLive();
    if (count <= 0)
    {
        port_wset_list_slot = -1;
        return;
    }
    if (live < 0) live = 0;
    port_wset_list_vis = (count < PORT_SHEET_LIST_LINES) ? count : PORT_SHEET_LIST_LINES;
    port_wset_list_idx = live;
    top = rowy - live * PORT_SHEET_ROW_PITCH;
    if (top > ymax - (port_wset_list_vis - 1) * PORT_SHEET_ROW_PITCH)
    {
        top = ymax - (port_wset_list_vis - 1) * PORT_SHEET_ROW_PITCH;
    }
    if (top < PORT_SHEET_ROW_Y0)
    {
        top = PORT_SHEET_ROW_Y0;
    }
    at = (rowy - top) / PORT_SHEET_ROW_PITCH;
    if (at < 0) at = 0;
    if (at > port_wset_list_vis - 1) at = port_wset_list_vis - 1;
    port_wset_list_scroll = live - at;
    port_wset_list_top = top;
    portWsetListFollow();
    port_wset_list_anim = 0.0f;
    port_wset_list_closing = FALSE;
}

/* the CRT switch-on / off, one step per banked 60 Hz field (portSheetListAnimTick's rule) */
static void portWsetListAnimTick(void)
{
    static f32 field;

    if (port_wset_list_slot < 0)
    {
        return;
    }
    field += portTickDelta;
    if (field > 4.0f) field = 4.0f;
    while (field >= 1.0f)
    {
        field -= 1.0f;
        if (!port_wset_list_closing)
        {
            port_wset_list_anim += (port_wset_list_anim < 1.0f) ? PORT_SHEET_ANIM_W : PORT_SHEET_ANIM_H;
            if (port_wset_list_anim > 2.0f) port_wset_list_anim = 2.0f;
        }
        else
        {
            port_wset_list_anim -= (port_wset_list_anim > 1.0f) ? PORT_SHEET_ANIM_H : PORT_SHEET_ANIM_W;
            if (port_wset_list_anim <= 0.0f)
            {
                port_wset_list_slot = -1;
                port_wset_list_closing = FALSE;
                port_wset_list_anim = 0.0f;
                field = 0.0f;
                return;
            }
        }
    }
}

static s32 portWsetListWidth(void)
{
    s32 wid = 0;
    s32 i;

    for (i = 0; i < portWsetListCount(); i++)
    {
        char text[32];
        s32 th = 0, tw = 0;

        snprintf(text, sizeof(text), "%s\n", portWsetListText(i));
        textMeasure(&th, &tw, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (tw > wid) wid = tw;
    }
    wid += PORT_SHEET_LIST_PAD * 2;
    if (portWsetListCount() > port_wset_list_vis)
    {
        wid += 8;   /* the more-above / more-below gutter */
    }
    return wid;
}

/* the list owns the tick while it is up: 1 = it took the input */
static s32 portWsetListTick(void)
{
    static f32 listh = -1.0f, listv = -1.0f;
    const s32 count = portWsetListCount();
    const s32 x0 = portWsetListX() - PORT_SHEET_LIST_PAD;
    const s32 w = portWsetListWidth();
    const s32 was = port_wset_list_idx;
    const s32 cursormoved = (cursor_h_pos != listh || cursor_v_pos != listv);
    s32 wheel;
    s32 e;

    if (port_wset_list_slot < 0)
    {
        return FALSE;
    }
    portWsetListAnimTick();
    listh = cursor_h_pos;
    listv = cursor_v_pos;
    if (port_wset_list_slot < 0 || port_wset_list_closing)
    {
        frontUpdateControlStickPosition();
        return TRUE;   /* shutting: takes nothing, lets nothing through */
    }
    if (port_wset_list_anim >= 2.0f && cursormoved)
    {
        for (e = 0; e < port_wset_list_vis; e++)
        {
            const s32 ey = port_wset_list_top + e * PORT_SHEET_ROW_PITCH;

            if (cursor_h_pos >= (f32) x0 && cursor_h_pos <= (f32) (x0 + w)
                && cursor_v_pos >= (f32) (ey - 1) && cursor_v_pos < (f32) (ey - 1 + PORT_SHEET_ROW_PITCH))
            {
                port_wset_list_idx = port_wset_list_scroll + e;
            }
        }
    }
    wheel = portMouseWheelSteps();
    {   /* up / down: a press steps, a hold repeats (0.4 s, then every 0.1 s -
         * portSheetDpadStep's cadence) - the pad's digital Move D-pad and the
         * D-pad / C buttons alike */
        extern s32 portInputPadDigMoveP1(s32 *dx, s32 *dy) __attribute__((weak)); /* input_pc.c */
        static f32 held[2];
        static s32 prev[2];
        s32 dx = 0, dy = 0;
        s32 dir[2];
        s32 step[2];
        s32 a;

        if (portInputPadDigMoveP1 != NULL)
        {
            portInputPadDigMoveP1(&dx, &dy);
        }
        const s32 lookon = portMenuLookActive();   /* the look stick quick-scrolls below; drop its C echo */

        dir[0] = dy > 0 || joyGetButtons(PLAYER_1, U_JPAD | (lookon ? 0 : U_CBUTTONS));
        dir[1] = dy < 0 || joyGetButtons(PLAYER_1, D_JPAD | (lookon ? 0 : D_CBUTTONS));
        for (a = 0; a < 2; a++)
        {
            step[a] = dir[a] && !prev[a];
            if (dir[a] && prev[a])
            {
                held[a] += portTickDelta;
                if (held[a] >= 24.0f)
                {
                    step[a] = TRUE;
                    held[a] -= 6.0f;
                }
            }
            else
            {
                held[a] = 0.0f;
            }
            prev[a] = dir[a];
        }
        {
            const s32 look = portMenuLookSteps();

            if (look != 0)
            {
                port_wset_list_idx += look;
                if (port_wset_list_idx < 0) port_wset_list_idx = 0;
                if (port_wset_list_idx > count - 1) port_wset_list_idx = count - 1;
                portWsetListFollow();
                wheel = 0;
            }
        }
        if (step[0] && port_wset_list_idx > 0)
        {
            port_wset_list_idx--;
            portWsetListFollow();
            wheel = 0;
        }
        else if (step[1] && port_wset_list_idx < count - 1)
        {
            port_wset_list_idx++;
            portWsetListFollow();
            wheel = 0;
        }
    }
    if (wheel != 0 && count > port_wset_list_vis)
    {   /* the wheel scrolls the window, not the highlight */
        port_wset_list_scroll -= wheel;
        if (port_wset_list_scroll > count - port_wset_list_vis) port_wset_list_scroll = count - port_wset_list_vis;
        if (port_wset_list_scroll < 0) port_wset_list_scroll = 0;
    }
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    {   /* the touch overlay's scroll buttons, as on the Options folder's list */
        extern s32 portWebTouchTakeSteps(void);
        const s32 touch = portWebTouchTakeSteps();

        if (touch != 0 && count > port_wset_list_vis)
        {
            port_wset_list_scroll += touch;
            if (port_wset_list_scroll > count - port_wset_list_vis) port_wset_list_scroll = count - port_wset_list_vis;
            if (port_wset_list_scroll < 0) port_wset_list_scroll = 0;
            listh = -1.0f;   /* the next tap picks by hover even where the finger rested */
        }
    }
#endif
    if (port_wset_list_idx != was)
    {
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
    }
    if (joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
    {   /* A picks the highlight wherever the cursor is */
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        if (port_wset_list_slot >= PORT_LIM_LIST_BASE)
        {   /* a limit: the value, then the list shuts */
            portLimListPick(port_wset_list_slot - PORT_LIM_LIST_BASE, port_wset_list_idx);
            port_wset_list_closing = TRUE;
            frontUpdateControlStickPosition();
            return TRUE;
        }
        if (port_wset_list_slot == PORT_MPSET_LIST_LOAD)
        {   /* Load Settings: in force, back to the setup to see them */
            const s32 ok = portMpSetApply(portMpSetName(port_wset_list_idx));

            port_wset_list_slot = -1;
            if (ok)
            {
                portMpPickLeave();
            }
            frontUpdateControlStickPosition();
            return TRUE;
        }
        if (port_wset_list_slot == PORT_WSET_LIST_LOAD)
        {   /* Load Set: straight into the set's editor (which drops the list) */
            portWsetEditOpen(portWsetName(port_wset_list_idx));
            frontUpdateControlStickPosition();
            return TRUE;
        }
        portWsetPut(port_wset_list_slot, portMpWeaponCatalogItem(port_wset_list_idx));
        port_wset_list_closing = TRUE;
    }
    else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
    {
        port_wset_list_closing = TRUE;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
    }
    frontUpdateControlStickPosition();
    return TRUE;
}

static Gfx *portWsetListDraw(Gfx *DL)
{
    const s32 count = portWsetListCount();
    const s32 live = portWsetListLive();
    const s32 x0 = portWsetListX() - PORT_SHEET_LIST_PAD;
    const s32 y0 = port_wset_list_top;
    const s32 w = portWsetListWidth();
    const s32 n = port_wset_list_vis;
    s32 bx0, by0, bx1, by1, cx, cy, e;
    f32 aw, ah;

    /* the sheet list's CRT switch-on: a line out of the centre, then open */
    aw = (port_wset_list_anim < 1.0f) ? port_wset_list_anim : 1.0f;
    ah = (port_wset_list_anim > 1.0f) ? port_wset_list_anim - 1.0f : 0.0f;
    bx0 = x0 - 1;
    bx1 = x0 + w + 1;
    by0 = y0 - 3;
    by1 = y0 + (n - 1) * PORT_SHEET_ROW_PITCH + 16;
    cx = (bx0 + bx1) / 2;
    cy = (by0 + by1) / 2;
    {
        const s32 curw = (s32) ((f32) (bx1 - bx0) * aw);
        s32 curh = (s32) ((f32) (by1 - by0) * ah);

        if (curh < 2) curh = 2;
        bx0 = cx - (bx1 - bx0) / 2 + ((bx1 - bx0) - curw) / 2;
        bx1 = bx0 + curw;
        by0 = cy - (by1 - by0) / 2 + ((by1 - by0) - curh) / 2;
        by1 = by0 + curh;
    }
    if (bx1 - bx0 < 2)
    {
        return DL;
    }
    DL = microcode_constructor_related_to_menus(DL, bx0, by0, bx1, by1, PORT_SHEET_COL_LIST_EDGE);
    if (bx1 - bx0 > 4 && by1 - by0 > 4)
    {
        DL = microcode_constructor_related_to_menus(DL, bx0 + 1, by0 + 1, bx1 - 1, by1 - 1, PORT_SHEET_COL_LIST_BG);
    }
    DL = microcode_constructor(DL);
    if (port_wset_list_anim < 2.0f)
    {
        return DL;
    }
    if (live >= port_wset_list_scroll && live < port_wset_list_scroll + n)
    {
        const s32 ly = y0 + (live - port_wset_list_scroll) * PORT_SHEET_ROW_PITCH;

        DL = microcode_constructor_related_to_menus(DL, x0 + 1, ly - 1, x0 + w - 1, ly + 0xE, PORT_SHEET_COL_LIST_LIVE);
    }
    for (e = 0; e < n; e++)
    {
        const s32 idx = port_wset_list_scroll + e;
        const s32 ey = y0 + e * PORT_SHEET_ROW_PITCH;
        char text[32];
        s32 x = x0 + PORT_SHEET_LIST_PAD;
        s32 y = ey;

        snprintf(text, sizeof(text), "%s\n", portWsetListText(idx));
        if (idx == port_wset_list_idx)
        {
            DL = microcode_constructor_related_to_menus(DL, x0 + 1, ey - 1, x0 + w - 1, ey + 0xE, PORT_SHEET_COL_LIST_HOT);
            DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, -1, viGetX(), viGetY(), 0, 0);
        }
        else
        {
            DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
        }
    }
    {   /* more above / more below */
        const s32 ax = x0 + w - 7;
        s32 k;

        if (port_wset_list_scroll > 0)
        {
            for (k = 0; k < 3; k++)
            {
                DL = microcode_constructor_related_to_menus(DL, ax + k, y0 + k, ax + 6 - k, y0 + k + 1, 0x000000FF);
            }
        }
        if (port_wset_list_scroll + n < count)
        {
            const s32 ay = y0 + (n - 1) * PORT_SHEET_ROW_PITCH + 10;

            for (k = 0; k < 3; k++)
            {
                DL = microcode_constructor_related_to_menus(DL, ax + k, ay + 2 - k, ax + 6 - k, ay + 3 - k, 0x000000FF);
            }
        }
    }
    DL = microcode_constructor(DL);
    return DL;
}


static void portWsetInterface(void)
{
    const s32 press = joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON);
    const s32 back = joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON);

    viSetFovY(FOV_Y_F);
    viSetAspect(ASPECT_RATIO_SD);
    viSetZRange(100.0f, 10000.0f);
    viSetUseZBuf(FALSE);
    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_PAPER, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_OHMSS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_CLASSIFIED, 1);

    if (port_osk_open)
    {   /* Save As: the keyboard owns the input, as on the sheet */
        const f32 hx = cursor_h_pos;
        const f32 hy = cursor_v_pos;

        if (portOskTick() && port_osk_done > 0)
        {
            char clean[24];
            const s32 usable = portWsetCleanName(port_osk_text, clean, sizeof(clean));
            s32 exists = FALSE;
            s32 k;

            for (k = 0; usable && k < portWsetCount(); k++)
            {
                exists |= (strcmp(portWsetName(k), clean) == 0);
            }
            if (!usable || (exists && strcmp(clean, port_wset_name) != 0) || (!exists && portWsetFull()))
            {   /* say why in the title and stay up with the name (the layout keyboard's rule):
                 * another set's name, a full list, or nothing usable typed */
                portOskOpen(!usable ? "NAME THIS SET" : exists ? "NAME IN USE" : "LIST FULL", port_osk_text);
            }
            else if (portWsetSave(clean, port_wset_items))
            {   /* the editor carries on, on the saved set */
                portWsetEditOpen(clean);
            }
        }
        frontUpdateControlStickPosition();
        if (!port_osk_typing)
        {
            cursor_h_pos = hx;
            cursor_v_pos = hy;
        }
        return;
    }

    if (portWsetListTick())
    {
        return;
    }

    if (joyGetButtons(PLAYER_1, Z_TRIG|A_BUTTON) == 0)
    {   /* the highlight follows the cursor while nothing is held */
        const s32 n = (port_mp_pick == PORT_MP_PICK_EDIT) ? 11 : 2;   /* New Set, Load Set */
        s32 i;

        tab_prev_highlight = frontCheckCursorOnPreviousTab();
        port_mp_pick_hover = -1;
        for (i = 0; !tab_prev_highlight && i < n; i++)
        {
            s32 x, y;
            const s32 pitch = (port_mp_pick == PORT_MP_PICK_EDIT && i < 8) ? PORT_WSET_EDIT_PITCH : PORT_MP_PICK_PITCH;

            if (port_mp_pick == PORT_MP_PICK_EDIT)
            {
                portWsetEditPos(i, &x, &y);
            }
            else
            {
                portMpPickPos(i, &x, &y);
            }
            if ((s32) cursor_v_pos >= y - 1 && (s32) cursor_v_pos < y - 1 + pitch
                && (s32) cursor_h_pos >= x - 4 && (s32) cursor_h_pos < x - 4 + PORT_MP_PICK_COLW)
            {
                port_mp_pick_hover = i;
            }
        }
        if (port_mp_pick_hover != 10)
        {
            port_wset_del_armed = FALSE;   /* Delete's second press must be the next thing done */
        }
    }

    if (port_mp_pick == PORT_MP_PICK_EDIT && port_mp_pick_hover >= 0 && port_mp_pick_hover < 8)
    {   /* D-pad left / right on a slot, for a pad */
        if (joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD))
        {
            portWsetStep(port_mp_pick_hover, -1);
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD))
        {
            portWsetStep(port_mp_pick_hover, 1);
        }
    }

    if (back || (press && tab_prev_highlight))
    {   /* one screen back: the editor to the sets, the sets to the Weapons list */
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        if (port_mp_pick == PORT_MP_PICK_EDIT)
        {
            portWsetListOpen();
        }
        else
        {
            port_mp_pick = PORT_MP_PICK_WEAPONS;
            port_mp_pick_hover = -1;
        }
        return;
    }
    if (!press || port_mp_pick_hover < 0)
    {
        frontUpdateControlStickPosition();
        return;
    }
    sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
    if (port_mp_pick == PORT_MP_PICK_CUSTOM)
    {
        if (port_mp_pick_hover == 0)
        {
            portWsetEditOpen("");   /* a draft: build first, name it with Save As */
        }
        else
        {
            portWsetListOpenFor(PORT_WSET_LIST_LOAD);   /* the saved sets' drop-down (none saved: nothing) */
        }
    }
    else if (port_mp_pick_hover < 8)
    {   /* the slot's weapon list (the sheet's drop-down) */
        portWsetListOpenFor(port_mp_pick_hover);
    }
    else if (port_mp_pick_hover == 8)
    {   /* Use This Set: in force, named on the setup screen ("Custom" for an
         * unsaved draft), back there */
        portMpWeaponCustomApply(port_wset_items);
        portWsetSetCurrent(port_wset_name);
        portMpPickLeave();
        return;
    }
    else if (port_mp_pick_hover == 9)
    {   /* Save As: a draft's name, or a copy of a saved set under a new one */
        portOskOpen("SAVE SET AS", (port_wset_name[0] != '\0') ? port_wset_name : NULL);
    }
    else if (port_wset_name[0] == '\0')
    {
        /* Delete on a draft: nothing on disk to delete (greyed) */
    }
    else if (!port_wset_del_armed)
    {
        port_wset_del_armed = TRUE;
    }
    else
    {
        portWsetDelete(port_wset_name);
        portWsetListOpen();
    }
    frontUpdateControlStickPosition();
}

static Gfx *portWsetConstruct(Gfx *DL)
{
    char line[48];
    s32 x, y, h, w, i;
    const s32 edit = (port_mp_pick == PORT_MP_PICK_EDIT);
    const s32 n = edit ? 11 : 2;

    DL = viSetFillColor(DL, 0, 0, 0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);

    snprintf(line, sizeof(line), "%s\n", !edit ? "Custom Weapons" : (port_wset_name[0] != '\0') ? port_wset_name : "New Set");
    x = 0x37;
    y = 0x66;
    DL = frontPrintText(DL, &x, &y, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);

    for (i = 0; i < n; i++)
    {
        s32 alpha = 0xFF;
        s32 lit = (i == port_mp_pick_hover);

        if (edit && i < 8)
        {
            snprintf(line, sizeof(line), "%d  %s\n", (int) i + 1, portWsetWeaponName(port_wset_items[i]));
        }
        else if (edit)
        {
            snprintf(line, sizeof(line), "%s\n", (i == 8) ? "Use This Set" : (i == 9) ? "Save As"
                                                 : port_wset_del_armed ? "Confirm Delete" : "Delete Set");
            alpha = (i == 10 && port_wset_name[0] == '\0') ? 0x70 : 0xFF;   /* a draft has nothing to delete */
        }
        else
        {
            snprintf(line, sizeof(line), "%s\n", (i == 0) ? "New Set" : "Load Set");
            alpha = (i == 1 && portWsetCount() == 0) ? 0x70 : 0xFF;   /* nothing saved yet */
        }
        textMeasure(&h, &w, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (edit)
        {
            portWsetEditPos(i, &x, &y);
        }
        else
        {
            portMpPickPos(i, &x, &y);
        }
        if (lit)
        {
            DL = microcode_constructor_related_to_menus(DL, x - 2, y - 1, x + w + 3, y + 0xE, 0x32);
        }
        DL = frontPrintText(DL, &x, &y, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, alpha, viGetX(), viGetY(), 0, 0);
    }

    DL = frontAddPreviousTabText(DL);
    if (port_wset_list_slot >= 0)
    {
        DL = portWsetListDraw(DL);
    }
    if (port_osk_open)
    {
        DL = portOskDraw(DL);
    }
    DL = frontDrawCursor(DL);
    return DL;
}

/* GAME LIMITS AND MATCH SETTINGS. Game Limits (the MP setup row that was Game
 * Length) is this screen's PORT_MP_PICK_LIMITS: Time Limit, Kill Limit, Lives
 * and Teams, one per row. A on a limit opens its values in the CRT drop-down;
 * D-pad left / right steps it. Teams (three or four players, any scenario)
 * turns sides on, and then each player has a row of their own whose A or
 * D-pad swaps them between red and blue: 2 v 1, 2 v 2 or 3 v 1 as the colours
 * fall. A swap that would empty a side is refused.
 *
 * Load / Save Settings (the setup's bottom row) is PORT_MP_PICK_SETTINGS:
 *
 *   Load Settings    the saved settings (port_mpsettings.c,
 *                    Data/MatchSettings/<NAME>.gemp, up to 50) in the drop-down;
 *                    the one picked is put in force and the setup returns.
 *   Save Settings    names them on the keyboard, offering the last name loaded
 *                    or saved (the only existing name it will overwrite).
 *   Delete Settings  deletes that name, asking twice.
 *
 * A file holds Scenario, Level, the three limits, Teams and the sides, the
 * weapon set (a custom set's eight weapons and name), each player's Health and
 * every Gameplay Options switch (portMpSetSave / portMpSetApply).
 *
 * A limit's values are v[] = { scenario, time, kills, lives }. */
s32 get_players_team_or_scenario_item_flag(int player);

#define PORT_LIM_TEAMS_ROW 3   /* Time, Kills, Lives, Teams, then a row per player */
#define PORT_MPSET_ROWS    3   /* Load, Save, Delete */

static const s32 port_lim_time[] = { 0, 1, 2, 3, 5, 10, 15, 20, 30, 45, 60 };
static const s32 port_lim_kills[] = { 0, 1, 3, 5, 10, 15, 20, 25, 30, 50, 100 };
static const s32 port_lim_lives[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 20, 25, 30, 35, 40, 45, 50 };

static s32 port_mpset_del_armed;      /* Delete Settings was pressed once */

static s32 portScenValid(s32 base)
{
    return base >= 0 && base < PORT_SCEN_LISTED
        && mp_player_counts[base].min <= get_selected_num_players()
        && get_selected_num_players() <= mp_player_counts[base].max;
}

/* a field Rare's scenario rules leave fixed: YOLT has two lives and no
 * limits, flag tag has no kill limit */
static s32 portLimFixed(s32 base, s32 field)
{
    return (base == SCENARIO_YOLT && field != PORT_SCEN_BASE)
        || (base == SCENARIO_TLD && field == PORT_SCEN_KILLS);
}

/* step a field to the next / previous value in its list, wrapping */
static void portLimStep(s32 v[PORT_SCEN_FIELDS], s32 field, s32 dir)
{
    const s32 *list;
    s32 n, k, at = 0;

    if (field == PORT_SCEN_BASE || portLimFixed(v[PORT_SCEN_BASE], field))
    {
        return;
    }
    list = (field == PORT_SCEN_TIME) ? port_lim_time : (field == PORT_SCEN_KILLS) ? port_lim_kills : port_lim_lives;
    n = (field == PORT_SCEN_TIME) ? ARRAYCOUNT(port_lim_time) : (field == PORT_SCEN_KILLS) ? ARRAYCOUNT(port_lim_kills)
                                                               : ARRAYCOUNT(port_lim_lives);
    for (k = 0; k < n; k++)
    {
        if (list[k] <= v[field])
        {
            at = k;   /* a hand-edited value steps from the nearest one below */
        }
    }
    v[field] = list[(at + ((dir < 0) ? n - 1 : 1)) % n];
}

static const char *portLimValue(const s32 v[PORT_SCEN_FIELDS], s32 field)
{
    static char text[40];
    const s32 x = v[field];

    if (v[PORT_SCEN_BASE] == SCENARIO_YOLT)
    {
        snprintf(text, sizeof(text), "%s\n", (field == PORT_SCEN_LIVES) ? "2" : "None");
        return text;
    }
    if (portLimFixed(v[PORT_SCEN_BASE], field) || x <= 0)
    {
        snprintf(text, sizeof(text), "%s\n", (field == PORT_SCEN_LIVES) ? "Unlimited" : "None");
    }
    else if (field == PORT_SCEN_TIME)
    {
        snprintf(text, sizeof(text), "%d Min\n", (int) x);
    }
    else
    {
        snprintf(text, sizeof(text), "%d\n", (int) x);
    }
    return text;
}

/* the live settings as a v[] */
static void portLimLive(s32 v[PORT_SCEN_FIELDS])
{
    v[PORT_SCEN_BASE] = scenario;
    v[PORT_SCEN_TIME] = port_mp_lim[PORT_LIM_TIME];
    v[PORT_SCEN_KILLS] = port_mp_lim[PORT_LIM_KILLS];
    v[PORT_SCEN_LIVES] = port_mp_lim[PORT_LIM_LIVES];
}

/* the Game Length preset the limits match, else -1 */
static s32 portMpLengthPreset(void)
{
    s32 i;

    if (scenario == SCENARIO_YOLT)
    {
        return game_length;
    }
    for (i = 0; i < 7; i++)
    {
        if (multi_game_lengths[i].time == MINS_TO_TIMER60(port_mp_lim[PORT_LIM_TIME])
            && multi_game_lengths[i].points == ((scenario == SCENARIO_TLD) ? 0 : port_mp_lim[PORT_LIM_KILLS]))
        {
            return i;
        }
    }
    return -1;
}

/* the Game Limits row: a preset's own name, else the limits spelled out;
 * then the lives, if any (YOLT's two are its own) */
u8 *portMpLengthText(void)
{
    static char text[48];
    const s32 i = portMpLengthPreset();
    const s32 t = port_mp_lim[PORT_LIM_TIME];
    const s32 k = (scenario == SCENARIO_TLD) ? 0 : port_mp_lim[PORT_LIM_KILLS];
    const s32 lives = (scenario == SCENARIO_YOLT) ? 0 : port_mp_lim[PORT_LIM_LIVES];

    if (lives > 0)
    {
        char limits[40];
        const char *base = limits;

        if (i >= 0 && (t > 0 || k > 0))
        {
            base = (const char *) langGet(multi_game_lengths[i].text_preset);
        }
        else if (t > 0 && k > 0)
        {
            snprintf(limits, sizeof(limits), "%d Min, %d Pts", (int) t, (int) k);
        }
        else if (t > 0)
        {
            snprintf(limits, sizeof(limits), "%d Min", (int) t);
        }
        else if (k > 0)
        {
            snprintf(limits, sizeof(limits), "%d Points", (int) k);
        }
        else
        {
            limits[0] = '\0';
        }
        snprintf(text, sizeof(text), "%.*s%s%d %s\n", (int) strcspn(base, "\n"), base, (base[0] != '\0' && base[0] != '\n') ? ", " : "",
                 (int) lives, (lives == 1) ? "Life" : "Lives");
        return (u8 *) text;
    }
    if (i >= 0)
    {
        return langGet(multi_game_lengths[i].text_preset);
    }
    if (t > 0 && k > 0)
    {
        snprintf(text, sizeof(text), "%d Min, %d Pts\n", (int) t, (int) k);
    }
    else if (t > 0)
    {
        snprintf(text, sizeof(text), "%d Min\n", (int) t);
    }
    else
    {
        snprintf(text, sizeof(text), "%d Points\n", (int) k);
    }
    return (u8 *) text;
}

/* the Teams row: Off, else the sides, red v blue */
static const char *portLimTeamsText(void)
{
    static char text[16];
    s32 count[2] = { 0, 0 };
    s32 i;

    if (!portMpTeamsPicked())
    {
        return "Off\n";
    }
    for (i = 0; i < get_selected_num_players(); i++)
    {
        count[port_mp_team[i] != 0]++;
    }
    snprintf(text, sizeof(text), "%d v %d\n", (int) count[0], (int) count[1]);
    return text;
}

/* a player's row: swap sides, unless they are the last on theirs */
static void portLimTeamSwap(s32 player)
{
    s32 i, mates = 0;

    for (i = 0; i < get_selected_num_players(); i++)
    {
        mates += (i != player && port_mp_team[i] == port_mp_team[player]);
    }
    if (mates > 0)
    {
        port_mp_team[player] = !port_mp_team[player];
    }
}

static void portLimRowPos(s32 i, s32 *x, s32 *y)
{
    *x = 0x39;
    *y = PORT_MP_PICK_Y0 + i * PORT_MP_PICK_PITCH;
}

/* Game Limits: step one of the live settings */
static void portLimLiveStep(s32 row, s32 dir)
{
    s32 v[PORT_SCEN_FIELDS];

    portLimLive(v);
    portLimStep(v, row + 1, dir);   /* rows 0-2 are fields 1-3 */
    port_mp_lim[PORT_LIM_TIME] = v[PORT_SCEN_TIME];
    port_mp_lim[PORT_LIM_KILLS] = v[PORT_SCEN_KILLS];
    port_mp_lim[PORT_LIM_LIVES] = v[PORT_SCEN_LIVES];
}

/* THE LIMITS DROP-DOWN: A on a Time Limit / Kill Limit / Lives value opens the
 * options sheet's CRT list of that field's values (portWsetList*, slot
 * PORT_LIM_LIST_BASE + field); D-pad left / right still step. */
static const s32 *portLimListOf(s32 field, s32 *n)
{
    *n = (field == PORT_SCEN_TIME) ? ARRAYCOUNT(port_lim_time) : (field == PORT_SCEN_KILLS) ? ARRAYCOUNT(port_lim_kills)
                                                               : ARRAYCOUNT(port_lim_lives);
    return (field == PORT_SCEN_TIME) ? port_lim_time : (field == PORT_SCEN_KILLS) ? port_lim_kills : port_lim_lives;
}

static s32 portLimListCount(s32 field)
{
    s32 n;

    portLimListOf(field, &n);
    return n;
}

static const char *portLimListText(s32 field, s32 idx)
{
    static char text[24];
    s32 n;
    const s32 x = portLimListOf(field, &n)[idx];

    if (x <= 0)
    {
        return (field == PORT_SCEN_LIVES) ? "Unlimited" : "None";
    }
    snprintf(text, sizeof(text), (field == PORT_SCEN_TIME) ? "%d Min" : "%d", (int) x);
    return text;
}

/* the entry for the value in force: the nearest one below, as portLimStep reads it */
static s32 portLimListLive(s32 field)
{
    s32 v[PORT_SCEN_FIELDS];
    s32 n, k, at = 0;
    const s32 *list = portLimListOf(field, &n);

    portLimLive(v);
    for (k = 0; k < n; k++)
    {
        if (list[k] <= v[field])
        {
            at = k;
        }
    }
    return at;
}

/* the field's row: Time is the first */
static s32 portLimListRowY(s32 field)
{
    return PORT_MP_PICK_Y0 + (field - 1) * PORT_MP_PICK_PITCH;
}

static void portLimListPick(s32 field, s32 idx)
{
    s32 n;
    const s32 x = portLimListOf(field, &n)[idx];

    port_mp_lim[field - PORT_SCEN_TIME] = x;   /* fields 1-3 are PORT_LIM_TIME..LIVES */
}

/* parse a whole number, sign allowed (the settings file) */
static s32 portMpSetInt(const char *s)
{
    s32 neg = (*s == '-');
    s32 v = 0;

    s += neg;
    while (*s >= '0' && *s <= '9')
    {
        v = v * 10 + (*s++ - '0');
    }
    return neg ? -v : v;
}

/* Save Settings: the settings in force to Data/MatchSettings/<name>.gemp */
static s32 portMpSetSave(const char *name)
{
    static char text[4096];
    s32 len = 0;
    s32 i;

#define PORT_MPSET_PUT(...) \
    len += snprintf(text + len, (len < (s32) sizeof(text)) ? sizeof(text) - len : 0, __VA_ARGS__)
    PORT_MPSET_PUT("[mpsettings]\nname=%s\nversion=1\n", name);
    PORT_MPSET_PUT("scenario=%d\n", (int) ((scenario < PORT_SCEN_LISTED) ? scenario : SCENARIO_NORMAL));
    PORT_MPSET_PUT("level=%d\n", (int) MP_stage_selected);
    PORT_MPSET_PUT("time=%d\nkills=%d\nlives=%d\n", (int) port_mp_lim[PORT_LIM_TIME],
                   (int) port_mp_lim[PORT_LIM_KILLS], (int) port_mp_lim[PORT_LIM_LIVES]);
    PORT_MPSET_PUT("teams=%d\n", (int) port_mp_teams_on);
    for (i = 0; i < MAX_PLAYER_COUNT; i++)
    {
        PORT_MPSET_PUT("team%d=%d\n", (int) i + 1, (int) port_mp_team[i]);
    }
    PORT_MPSET_PUT("weapons=%d\n", (int) getMPWeaponSet());
    if (portMpWeaponIsCustom())
    {   /* the eight weapons themselves, so a renamed or deleted set still loads */
        s32 items[8];

        portMpWeaponSetItems(getMPWeaponSet(), items);
        PORT_MPSET_PUT("weapons_name=%s\n", portWsetCurrent());
        for (i = 0; i < 8; i++)
        {
            PORT_MPSET_PUT("weapon%d=%d\n", (int) i + 1, (int) items[i]);
        }
    }
    for (i = 0; i < MAX_PLAYER_COUNT; i++)
    {
        PORT_MPSET_PUT("health%d=%d\n", (int) i + 1, (int) player_handicap[i]);
    }
    PORT_MPSET_PUT("[gameplay]\n");
    for (i = 0; i < port_sheet_rows_mpopts_count; i++)
    {   /* every Gameplay Options switch, as midas.ini spells it */
        const struct PortSheetRow *r = &port_sheet_rows_mpopts[i];
        const s32 o = (r->kind == SHROW_OPT && r->key != NULL) ? portOptFind(r->key) : -1;
        char val[32];

        if (o >= 0 && portOptValueIni(o, val, sizeof(val)))
        {
            PORT_MPSET_PUT("%s=%s\n", r->key, val);
        }
    }
#undef PORT_MPSET_PUT
    if (len >= (s32) sizeof(text))
    {
        return FALSE;
    }
    return portMpSetWrite(name, text);
}

/* Load Settings: put a saved file in force; a key missing or out of range
 * keeps what is in force */
s32 portMpSetApply(const char *name)
{
    static char text[4096];
    char wname[24] = "";
    s32 scen = -1, level = -1, teams = -1, wset = -1, wgot = 0;
    s32 lim[PORT_LIM_COUNT] = { -1, -1, -1 };
    s32 team[MAX_PLAYER_COUNT] = { -1, -1, -1, -1 };
    s32 health[MAX_PLAYER_COUNT] = { -1, -1, -1, -1 };
    s32 witems[8];
    char *line, *next;
    s32 i;

    if (!portMpSetRead(name, text, sizeof(text)))
    {
        return FALSE;
    }
    portOptSaveHold(TRUE);   /* one ini write for all the Gameplay Options */
    for (line = text; line != NULL && *line != '\0'; line = next)
    {
        char *eq, *val;
        s32 len, v;

        next = strchr(line, '\n');
        if (next != NULL)
        {
            *next++ = '\0';
        }
        len = (s32) strlen(line);
        while (len > 0 && (line[len - 1] == '\r' || line[len - 1] == ' '))
        {
            line[--len] = '\0';
        }
        eq = strchr(line, '=');
        if (eq == NULL || line[0] == '[' || line[0] == ';')
        {
            continue;
        }
        *eq = '\0';
        val = eq + 1;
        v = portMpSetInt(val);
        if (strcmp(line, "scenario") == 0)          scen = v;
        else if (strcmp(line, "level") == 0)        level = v;
        else if (strcmp(line, "time") == 0)         lim[PORT_LIM_TIME] = v;
        else if (strcmp(line, "kills") == 0)        lim[PORT_LIM_KILLS] = v;
        else if (strcmp(line, "lives") == 0)        lim[PORT_LIM_LIVES] = v;
        else if (strcmp(line, "teams") == 0)        teams = v;
        else if (strcmp(line, "weapons") == 0)      wset = v;
        else if (strcmp(line, "weapons_name") == 0) snprintf(wname, sizeof(wname), "%s", val);
        else if (strncmp(line, "team", 4) == 0 && line[4] >= '1' && line[4] <= '4' && line[5] == '\0')
        {
            team[line[4] - '1'] = v;
        }
        else if (strncmp(line, "health", 6) == 0 && line[6] >= '1' && line[6] <= '4' && line[7] == '\0')
        {
            health[line[6] - '1'] = v;
        }
        else if (strncmp(line, "weapon", 6) == 0 && line[6] >= '1' && line[6] <= '8' && line[7] == '\0')
        {
            witems[line[6] - '1'] = v;
            wgot |= 1 << (line[6] - '1');
        }
        else if (strncmp(line, "mp_", 3) == 0 && portOptFind(line) >= 0)
        {
            portOptSetIni(portOptFind(line), val);
        }
    }
    portOptSaveHold(FALSE);

    if (portScenValid(scen))
    {   /* first: Rare's reset also resets the length and may change the set */
        reset_mp_options_for_scenario(scen);
    }
    if (level >= 0 && level < MP_STAGE_SELECTED_MAX && check_if_mp_stage_unlocked(level))
    {
        MP_stage_selected = level;
    }
    for (i = 0; i < PORT_LIM_COUNT; i++)
    {
        if (lim[i] >= 0)
        {
            port_mp_lim[i] = (lim[i] > 999) ? 999 : lim[i];   /* as port_scens.c: minutes * 3600 stays inside an s32 */
        }
    }
    if (teams >= 0)
    {
        port_mp_teams_on = (teams != 0);
    }
    for (i = 0; i < MAX_PLAYER_COUNT; i++)
    {
        if (team[i] >= 0)
        {
            port_mp_team[i] = (team[i] != 0);
        }
        if (health[i] >= 0 && health[i] <= 10)
        {
            player_handicap[i] = health[i];
        }
    }
    portMpTeamsEnsure();
    if (wset == PORT_MP_WEAPONSET_CUSTOM_IDX && wgot == 0xFF)
    {
        portMpWeaponCustomApply(witems);
        portWsetSetCurrent(wname);
    }
    else if (wset >= 0 && ((wset < PORT_MP_WEAPONSET_CUSTOM_IDX && wset < portMpWeaponSetCount()) || wset == 15 || wset == 16))
    {
        setMPWeaponSet(wset);
        portWsetSetCurrent("");
    }
    portMpSetSetCurrent(name);
    return TRUE;
}

static s32 portLimRowGrey(s32 i)
{
    if (port_mp_pick == PORT_MP_PICK_LIMITS)
    {
        return (i == PORT_LIM_TEAMS_ROW) ? !portMpTeamsAllowed()
             : (i < PORT_LIM_TEAMS_ROW) ? portLimFixed(scenario, i + 1) : FALSE;
    }
    return (i == 0) ? (portMpSetCount() == 0)                  /* Load with nothing saved */
         : (i == 2) ? (portMpSetCurrent()[0] == '\0') : FALSE; /* Delete with no name */
}

static s32 portLimRowCount(void)
{
    if (port_mp_pick == PORT_MP_PICK_LIMITS)
    {
        return PORT_LIM_TEAMS_ROW + 1 + (portMpTeamsPicked() ? get_selected_num_players() : 0);
    }
    return PORT_MPSET_ROWS;
}

/* Load / Save Settings: opened from the setup's bottom row */
void portMpSetOpen(void)
{
    portMpSetRescan();
    port_mpset_del_armed = FALSE;
    portMpPickOpen(PORT_MP_PICK_SETTINGS);
}

/* Game Limits and Load / Save Settings: the input */
static void portLimInterface(void)
{
    const s32 press = joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON);
    const s32 back = joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON);
    const s32 n = portLimRowCount();
    const s32 hov = port_mp_pick_hover;
    const s32 limits = (port_mp_pick == PORT_MP_PICK_LIMITS);

    portMpTeamsEnsure();   /* a side emptied by fewer players gets the first split */
    viSetFovY(FOV_Y_F);
    viSetAspect(ASPECT_RATIO_SD);
    viSetZRange(100.0f, 10000.0f);
    viSetUseZBuf(FALSE);
    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_PAPER, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_OHMSS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_CLASSIFIED, 1);

    if (port_osk_open)
    {   /* Save Settings: the keyboard owns the input */
        const f32 hx = cursor_h_pos;
        const f32 hy = cursor_v_pos;

        if (portOskTick() && port_osk_done > 0)
        {
            char clean[24];
            const s32 usable = portWsetCleanName(port_osk_text, clean, sizeof(clean));
            s32 exists = FALSE;
            s32 k;

            for (k = 0; usable && k < portMpSetCount(); k++)
            {
                exists |= (strcmp(portMpSetName(k), clean) == 0);
            }
            if (!usable || (exists && strcmp(clean, portMpSetCurrent()) != 0) || (!exists && portMpSetFull()))
            {
                portOskOpen(!usable ? "NAME THESE SETTINGS" : exists ? "NAME IN USE" : "LIST FULL", port_osk_text);
            }
            else if (portMpSetSave(clean))
            {
                portMpSetSetCurrent(clean);
                portMpSetRescan();
            }
        }
        frontUpdateControlStickPosition();
        if (!port_osk_typing)
        {
            cursor_h_pos = hx;
            cursor_v_pos = hy;
        }
        return;
    }

    if (portWsetListTick())
    {   /* a limit's or Load Settings' drop-down */
        return;
    }

    if (joyGetButtons(PLAYER_1, Z_TRIG|A_BUTTON) == 0)
    {   /* the highlight follows the cursor while nothing is held */
        s32 i;

        tab_prev_highlight = frontCheckCursorOnPreviousTab();
        port_mp_pick_hover = -1;
        for (i = 0; !tab_prev_highlight && i < n; i++)
        {
            s32 x, y;

            portLimRowPos(i, &x, &y);
            if ((s32) cursor_v_pos >= y - 1 && (s32) cursor_v_pos < y - 1 + PORT_MP_PICK_PITCH
                && (s32) cursor_h_pos >= x - 4 && (s32) cursor_h_pos < x + 0xF0)
            {
                port_mp_pick_hover = i;
            }
        }
        if (limits || port_mp_pick_hover != 2)
        {
            port_mpset_del_armed = FALSE;
        }
    }

    if (limits && hov >= 0)
    {   /* D-pad left / right on a value row */
        const s32 dir = joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD) ? -1
                      : joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD) ? 1 : 0;

        if (dir != 0 && !portLimRowGrey(hov))
        {
            if (hov < PORT_LIM_TEAMS_ROW)
            {
                portLimLiveStep(hov, dir);
            }
            else if (hov == PORT_LIM_TEAMS_ROW)
            {
                port_mp_teams_on = !port_mp_teams_on;
                portMpTeamsEnsure();
            }
            else
            {
                portLimTeamSwap(hov - PORT_LIM_TEAMS_ROW - 1);
            }
        }
    }

    if (back || (press && tab_prev_highlight))
    {   /* back to the setup */
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        portMpPickLeave();
        return;
    }
    if (!press || hov < 0)
    {
        frontUpdateControlStickPosition();
        return;
    }
    sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
    if (portLimRowGrey(hov))
    {
        /* nothing to do there */
    }
    else if (limits)
    {
        if (hov < PORT_LIM_TEAMS_ROW)
        {
            portWsetListOpenFor(PORT_LIM_LIST_BASE + hov + 1);   /* rows 0-2 are fields 1-3 */
        }
        else if (hov == PORT_LIM_TEAMS_ROW)
        {
            port_mp_teams_on = !port_mp_teams_on;
            portMpTeamsEnsure();
        }
        else
        {
            portLimTeamSwap(hov - PORT_LIM_TEAMS_ROW - 1);
        }
    }
    else if (hov == 0)
    {
        portWsetListOpenFor(PORT_MPSET_LIST_LOAD);
    }
    else if (hov == 1)
    {
        portOskOpen("SAVE SETTINGS AS", (portMpSetCurrent()[0] != '\0') ? portMpSetCurrent() : NULL);
    }
    else if (!port_mpset_del_armed)
    {
        port_mpset_del_armed = TRUE;
    }
    else
    {
        portMpSetDelete(portMpSetCurrent());
        port_mpset_del_armed = FALSE;
    }
    frontUpdateControlStickPosition();
}

static Gfx *portLimConstruct(Gfx *DL)
{
    char line[48];
    s32 v[PORT_SCEN_FIELDS];
    s32 x, y, h, w, i;
    const s32 n = portLimRowCount();
    const s32 limits = (port_mp_pick == PORT_MP_PICK_LIMITS);

    DL = viSetFillColor(DL, 0, 0, 0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);

    snprintf(line, sizeof(line), "%s\n", limits ? "Game Limits" : "Load / Save Settings");
    x = 0x37;
    y = 0x66;
    DL = frontPrintText(DL, &x, &y, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);

    portLimLive(v);
    for (i = 0; i < n; i++)
    {
        static const char *const limlabel[PORT_LIM_TEAMS_ROW + 1] = { "Time Limit", "Kill Limit", "Lives", "Teams" };
        static const char *const setlabel[PORT_MPSET_ROWS] = { "Load Settings", "Save Settings", "Delete Settings" };
        const s32 alpha = portLimRowGrey(i) ? 0x70 : 0xFF;
        const char *value = NULL;
        u32 valcolour = 0;   /* RGB over alpha: a side's name in its own colour */

        if (limits && i > PORT_LIM_TEAMS_ROW)
        {   /* a player's side */
            const s32 p = i - PORT_LIM_TEAMS_ROW - 1;

            snprintf(line, sizeof(line), "Player %d\n", (int) p + 1);
            value = port_mp_team[p] ? "Blue\n" : "Red\n";
            valcolour = port_mp_team[p] ? 0x2828FF00 : 0xD0000000;   /* the radar's blue and red */
        }
        else if (limits)
        {
            snprintf(line, sizeof(line), "%s\n", limlabel[i]);
            value = (i == PORT_LIM_TEAMS_ROW) ? portLimTeamsText() : portLimValue(v, i + 1);
        }
        else
        {
            static char named[32];

            snprintf(line, sizeof(line), "%s\n", (i == 2 && port_mpset_del_armed) ? "Confirm Delete" : setlabel[i]);
            if (i > 0 && portMpSetCurrent()[0] != '\0')
            {
                snprintf(named, sizeof(named), "%s\n", portMpSetCurrent());
                value = named;
            }
        }
        textMeasure(&h, &w, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        portLimRowPos(i, &x, &y);
        if (i == port_mp_pick_hover)
        {
            s32 vw = 0;

            if (value != NULL)
            {
                textMeasure(&h, &vw, (u8 *) value, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
                w = (limits ? PORT_LIM_VALUE_X : PORT_MPSET_VALUE_X) - x + vw;
            }
            DL = microcode_constructor_related_to_menus(DL, x - 2, y - 1, x + w + 3, y + 0xE, 0x32);
        }
        DL = frontPrintText(DL, &x, &y, (u8 *) line, ptrFontZurichBoldChars, ptrFontZurichBold, alpha, viGetX(), viGetY(), 0, 0);
        if (value != NULL)
        {
            portLimRowPos(i, &x, &y);
            x = limits ? PORT_LIM_VALUE_X : PORT_MPSET_VALUE_X;
            DL = frontPrintText(DL, &x, &y, (u8 *) value, ptrFontZurichBoldChars, ptrFontZurichBold, valcolour | alpha, viGetX(), viGetY(), 0, 0);
        }
    }

    DL = frontAddPreviousTabText(DL);
    if (port_wset_list_slot >= 0)
    {
        DL = portWsetListDraw(DL);
    }
    if (port_osk_open)
    {
        DL = portOskDraw(DL);
    }
    DL = frontDrawCursor(DL);
    return DL;
}

/* Rare's team screen leaves to the setup (only demos' and GE_MPSCENARIO's
 * team scenarios reach it now: teams are set on Game Limits) */
void portTeamsLeave(void)
{
    frontChangeMenu(MENU_MP_OPTIONS, FALSE);
}

void portMpPickInterface(void)
{
    const s32 n = portMpPickCount();

    if (port_mp_pick == PORT_MP_PICK_CUSTOM || port_mp_pick == PORT_MP_PICK_EDIT)
    {
        portWsetInterface();
        return;
    }
    if (port_mp_pick >= PORT_MP_PICK_LIMITS)
    {
        portLimInterface();
        return;
    }

    viSetFovY(FOV_Y_F);
    viSetAspect(ASPECT_RATIO_SD);
    viSetZRange(100.0f, 10000.0f);
    viSetUseZBuf(FALSE);

    if (joyGetButtons(PLAYER_1, Z_TRIG|A_BUTTON) == 0)
    {   /* the highlight follows the cursor while nothing is held, as Scenario's does */
        tab_prev_highlight = frontCheckCursorOnPreviousTab();
        port_mp_pick_hover = -1;
        if (!tab_prev_highlight && port_mp_pick == PORT_MP_PICK_WEAPONS && (s32) cursor_v_pos >= PORT_MP_PICK_Y0 - 1)
        {
            const s32 row = ((s32) cursor_v_pos - (PORT_MP_PICK_Y0 - 1)) / PORT_MP_WPN_PITCH;
            const s32 col = ((s32) cursor_h_pos >= 0x39 + PORT_MP_PICK_COLW - 4) ? 1 : 0;

            port_mp_pick_hover = portMpWpnAt(col, row, n);
        }
        else if (!tab_prev_highlight && (s32) cursor_v_pos >= PORT_MP_PICK_Y0 - 1)
        {
            const s32 row = ((s32) cursor_v_pos - (PORT_MP_PICK_Y0 - 1)) / PORT_MP_PICK_PITCH;
            const s32 col = (n > PORT_MP_PICK_PERCOL && (s32) cursor_h_pos >= 0x39 + PORT_MP_PICK_COLW - 4) ? 1 : 0;
            const s32 i = col * PORT_MP_PICK_PERCOL + row;

            if (row < PORT_MP_PICK_PERCOL && i < n)
            {
                port_mp_pick_hover = i;
            }
        }
    }

    if (joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
    {
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        if (tab_prev_highlight)
        {
            portMpPickLeave();
            return;
        }
        if (port_mp_pick_hover == PORT_MP_PICK_CUSTOM_CELL)
        {   /* Custom: the saved sets */
            portWsetListOpen();
            return;
        }
        if (port_mp_pick_hover == PORT_MP_PICK_RANDOM_CELL || port_mp_pick_hover == PORT_MP_PICK_RANDSET_CELL)
        {   /* rolled at every match's stage load (mp_weapon.c portMpWeaponRoll) */
            setMPWeaponSet((port_mp_pick_hover == PORT_MP_PICK_RANDOM_CELL) ? 15 : 16);
            portWsetSetCurrent("");
            portMpPickLeave();
            return;
        }
        if (port_mp_pick_hover >= 0)
        {
            if (port_mp_pick == PORT_MP_PICK_LENGTH)
            {
                game_length = port_mp_pick_hover;
                portMpLimFromLength(game_length);
            }
            else
            {
                setMPWeaponSet(port_mp_pick_hover);
                portWsetSetCurrent("");   /* a built-in set: no custom one in force */
            }
            portMpPickLeave();
            return;
        }
    }
    else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
    {
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        portMpPickLeave();
        return;
    }

    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_PAPER, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_OHMSS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_CLASSIFIED, 1);
    frontUpdateControlStickPosition();
}

Gfx *portMpPickConstruct(Gfx *DL)
{
    const s32 n = portMpPickCount();

    if (port_mp_pick == PORT_MP_PICK_CUSTOM || port_mp_pick == PORT_MP_PICK_EDIT)
    {
        return portWsetConstruct(DL);
    }
    if (port_mp_pick >= PORT_MP_PICK_LIMITS)
    {
        return portLimConstruct(DL);
    }
    /* the bar sits on the row under the cursor, else on the value in force */
    const s32 lit = (port_mp_pick_hover >= 0) ? port_mp_pick_hover : portMpPickCurrent();
    s32 x;
    s32 y;
    s32 i;
    s32 h;
    s32 w;
    u8 *text;

    DL = viSetFillColor(DL, 0, 0, 0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);

    /* two whole getStringID calls: the macro does not parenthesise its slot,
     * so a ?: inside it binds to the bank's + and drops the bank */
    text = langGet((port_mp_pick == PORT_MP_PICK_LENGTH) ? getStringID(LTITLE, TITLE_STR_80_GAMELENGTH)
                                                         : getStringID(LTITLE, TITLE_STR_81_WEAPONS));
    x = 0x37;
    y = 0x66;
    DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);

    for (i = (port_mp_pick == PORT_MP_PICK_WEAPONS) ? -1 : 0; i < n + ((port_mp_pick == PORT_MP_PICK_WEAPONS) ? 2 : 0); i++)
    {
        /* i = -1: the Weapons list's Custom row, lit while a custom set is in force;
         * i = n, n+1: Random and Random Set */
        const s32 cell = (i < 0) ? PORT_MP_PICK_CUSTOM_CELL : (i == n) ? PORT_MP_PICK_RANDOM_CELL
                       : (i == n + 1) ? PORT_MP_PICK_RANDSET_CELL : i;
        const s32 islit = (port_mp_pick == PORT_MP_PICK_WEAPONS)
                        ? ((port_mp_pick_hover >= 0) ? (cell == port_mp_pick_hover)
                                                     : (portMpWeaponIsCustom() ? (cell == PORT_MP_PICK_CUSTOM_CELL)
                                                        : (getMPWeaponSet() == 15) ? (cell == PORT_MP_PICK_RANDOM_CELL)
                                                        : (getMPWeaponSet() == 16) ? (cell == PORT_MP_PICK_RANDSET_CELL)
                                                        : (cell == getMPWeaponSet())))
                        : (i == lit);

        text = (i < 0) ? (u8 *) "Custom\n" : (i == n) ? (u8 *) "Random\n" : (i == n + 1) ? (u8 *) "Random Set\n"
             : portMpPickText(i);
        textMeasure(&h, &w, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (port_mp_pick == PORT_MP_PICK_WEAPONS)
        {
            portMpWpnPos(cell, &x, &y);
        }
        else
        {
            portMpPickPos(i, &x, &y);
        }
        if (islit)
        {
            DL = microcode_constructor_related_to_menus(DL, x - 2, y - 1, x + w + 3, y + 0xE, 0x32);
        }
        DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }

    DL = frontAddPreviousTabText(DL);
    DL = frontDrawCursor(DL);
    return DL;
}

/* The Cheats folder's top tab flips to a second, always-available PORT list
 * (Line Mode, Sniper/Rocket, Enemy FF, Unlock Doors). They are ordinary
 * g_CheatActivated cheats that frontCheckIfCheatIsUnlocked never reports as
 * earned, so they stay off Rare's list and a mission run with one on goes
 * unrecorded. */
const s32 port_cheat_ids[4] = { CHEAT_LINEMODE, CHEAT_PORT_SNIPER_ROCKET, CHEAT_PORT_ENEMY_FF, CHEAT_PORT_UNLOCK_DOORS };
static const char *const port_cheat_names[] = { NULL /* Rare's string */, "Sniper/Rocket\n", "Enemy FF\n", "Unlock Doors\n" };
s32 port_cheat_tab;   /* the sheet shows the PORT list */

s32 portCheatOnPortTab(s32 cheat)
{
    s32 k;

    for (k = 0; k < PORT_CHEAT_COUNT; k++)
    {
        if (port_cheat_ids[k] == cheat)
        {
            return TRUE;
        }
    }
    return FALSE;
}

char *portCheatName(s32 k)
{
    return (port_cheat_names[k] != NULL) ? (char *) port_cheat_names[k]
                                         : (char *) cheatGetMenuTextPointer(port_cheat_ids[k]);
}
#endif
