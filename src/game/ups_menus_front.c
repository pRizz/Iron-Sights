#include <os_extension.h>
#ifndef TARGET_N64
#include <inttypes.h> /* frontDrawCursor GE_DUMP_BOND probe */
#include <stdio.h> /* frontDrawCursor GE_DUMP_BOND probe */
#include <string.h> /* strcspn */
#include "port_hud.h"
#include "port_crosshair.h"
#include "port_mission_cheats.h"
#include "port_mission_times.h"
#include "port_startup.h"
#include "port_osk_typing.h"      /* FORK-142 */
#include "port_hitmap.h"
#include "port_enhanced_fonts.h"
#include "port_hd_download.h"      /* FORK-053 */
#include "port_download_page.h"    /* FORK-052, FORK-053 */
#include "port_settings_reset.h"   /* FORK-103 */
#include "port_whats_new.h"        /* FORK-117 */
#ifdef GE_RETROACHIEVEMENTS
#include "port_ra_menu.h"          /* FORK-136 RA-004: the Achievements pages */
#include "port_ra_pages.h"
#endif
#include "port_whats_new_ui.h"
#include "port_skip_intro.h"       /* FORK-121 */
#ifdef GE_UPDATER
#include "port_update_ui.h"         /* FORK-095 */
#endif
#include "port_link_pointer.h"      /* FORK-138: the system's hand pointer over a link */
#include "port_menu_rows.h"         /* FORK-140: the cursor picks the nearest row */
#include "port_reinforcements_menu.h"   /* FORK-081 */
#include "port_headshots_menu.h"        /* FORK-083 */
#include "port_mission_record_card.h"   /* FORK-098 */
#include "port_options.h"
#include "port_graphics_render.h" /* FORK-082: PORT_HDR_OUTPUT_AVAILABLE, for the Graphics rows */
#include "port_playlog.h"               /* LP64-005 Task 8 */
#include "port_briefing_span.h"         /* LP64-005 Task 8 */
#endif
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
#include <str.h>
#include <string.h>
#include "bondview.h"
#include "chr.h"
#include "chr_b.h"
#include "chraction.h"
#include "cheat.h"
#include "chrobjdata.h"
#include "file2.h"
#include "gun.h"
#include "front.h"
#include "ups_menus.h"   /* FORK-148: what this file shares with upstream's front.c */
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
#include "propobj.h"
#include "dyn.h"
#include "assets/obseg/text/LtitleE.h"
#include "matrixmath.h"
#include "bg.h"
#include "chrai.h"
#include "title.h"
#include "options.h"
#include "viewport.h"
#include <assets/font_dl.h>
#include "image.h"
#include "ob.h"
#include "port_pools.h" /* LP64-006 Task 11: portPoolUse */
#include "gbi_extension.h"
#include "model.h"


/**
 * Each character showing in the display cast screen lasts 3 seconds with a half second cross-fade
 * and the camera velocity is tuned per refresh rate so its decay per second is the
 * same on PAL (0.95 ^ (60/50) = 0.9403). 
 */
#ifdef REFRESH_PAL
#define CAST_INTRO_LEN          (50 * 3)
#define CAST_INTRO_FADE         (50 / 2)
#define CAST_DAMP               0.940299988f
#define CAST_DAMP_COMP          0.0597000122f
#else
#define CAST_INTRO_LEN          (60 * 3)
#define CAST_INTRO_FADE         (60 / 2)
#define CAST_DAMP               0.94999999f
#define CAST_DAMP_COMP          0.050000012f
#endif
#define CAST_INTRO_FADEOUT      (CAST_INTRO_LEN - CAST_INTRO_FADE + 1)
#define CAST_INTRO_LEN_F        ((f32)CAST_INTRO_LEN)
#define CAST_INTRO_FADE_F       ((f32)CAST_INTRO_FADE)

struct BriefingDataSomething
{
    u16 textid;
    u16 enabled_difficulty;
};

struct BriefingData
{
    u16 brief[4];
    struct BriefingDataSomething objective[OBJECTIVES_MAX];
};

// bss
//CODE.bss:800695A0
extern f32 cast_camera_dist;
//CODE.bss:800695A4
extern f32 cast_camera_dist_start;
//CODE.bss:800695A8
extern f32 cast_camera_dist_end;
//CODE.bss:800695AC
extern f32 cast_camera_angle;
//CODE.bss:800695B0
extern f32 cast_camera_angle_start;
//CODE.bss:800695B4
extern f32 cast_camera_angle_end;
//CODE.bss:800695B8
extern f32 cast_camera_height;
//CODE.bss:800695BC
extern f32 cast_camera_height_start;
//CODE.bss:800695C0
extern f32 cast_camera_height_end;
//CODE.bss:800695C4
extern f32 flt_CODE_bss_800695C4; // unused
//CODE.bss:800695C8
extern struct coord3d cast_target_smoothed;
//CODE.bss:800695D4
extern f32 flt_CODE_bss_800695D4; // unused
//CODE.bss:800695D8
extern struct coord3d cast_target_accumulator;

//CODE.bss:800695E4
extern bool cast_camera_reset;

//CODE.bss:800695E8
extern struct coord3d cast_rootpos_smoothed;

//CODE.bss:800695F4
extern f32 flt_CODE_bss_800695F4;
//CODE.bss:800695F8
extern struct coord3d cast_rootvel_smoothed;
//CODE.bss:80069604
extern f32 flt_CODE_bss_80069604;

//CODE.bss:80069608
extern struct coord3d cast_rootvel_accumulator;


//CODE.bss:80069614
extern f32 ninLogoRotRate;

/**
 * Address 80069618
 * EU .bss 80068558
*/
extern f32 ninLogoScale;

//CODE.bss:8006961C
extern f32 flt_CODE_bss_8006961C;
//CODE.bss:80069620
extern coord3d folderpositions_camspace[MAX_FOLDER_COUNT];

//CODE.bss:80069650
extern u8 cheat_available[CHEAT_MAX];

//CODE.bss:800696A0
extern u8 g_CheatActivated[CHEAT_MAX];

#ifdef VERSION_EU

/**
 * EU .bss 80068630
*/
extern s32 mp_char_cur_select_player[MAX_PLAYER_COUNT];

/**
 * EU .bss 80068680
*/
extern s32 mp_char_prev_select_player[MAX_PLAYER_COUNT];

/**
 * EU .bss 80068650
*/
extern s32 array_favweapon[MAX_PLAYER_COUNT][GUNHANDS];

#else

/**
 * Address 800696F0
*/
extern s32 array_favweapon[MAX_PLAYER_COUNT][GUNHANDS];

/**
 * Address 80069710
*/
extern s32 mp_char_cur_select_player[MAX_PLAYER_COUNT];

/**
 * Address 80069720
*/
extern s32 mp_char_prev_select_player[MAX_PLAYER_COUNT];

#endif


/**
 * Address 80069730
 * EU .bss 80068690
*/
extern s32 mp_char_select_scroll_offset[MAX_PLAYER_COUNT];

//CODE.bss:80069740
extern bool player_has_selected_char[MAX_PLAYER_COUNT];

//CODE.bss:80069750
extern s32 size_mp_select_image_player[MAX_PLAYER_COUNT];
//CODE.bss:80069760
extern s32 dword_CODE_bss_80069760[MAX_PLAYER_COUNT];
//CODE.bss:80069770
extern char* g_textPtrTAB1;
//CODE.bss:80069774
extern char* g_textPtrTAB2;
//CODE.bss:80069778
extern char* g_textPtrTAB3;
//CODE.bss:8006977C
extern s32 current_mp_stage_highlighted;
//CODE.bss:80069780
extern s32 dword_CODE_bss_80069780;
//CODE.bss:80069784
extern s32 mission_difficulty_highlighted;
//CODE.bss:80069788
extern s32 teamsize;
//CODE.bss:8006978C
extern struct BriefingData *ptrbriefingdata;
//CODE.bss:80069790
extern s32 g_NewCheatUnlocked;
//CODE.bss:80069794
extern s32 highlight_enemy_reaction;
//CODE.bss:80069798
extern s32 highlight_enemy_health;
//CODE.bss:8006979C
extern s32 highlight_enemy_damage;
//CODE.bss:800697A0
extern s32 highlight_enemy_accuracy;

//CODE.bss:800697A4
extern s32 dword_CODE_bss_800697A4;

//CODE.bss:800697A8
extern s32 player_handicap[MAX_PLAYER_COUNT];

//CODE.bss:800697B8
extern s32 controlstyle_player[MAX_PLAYER_COUNT];

//CODE.bss:800697C8
extern s32 highlight_players;
//CODE.bss:800697CC
extern s32 highlight_scenario;
//CODE.bss:800697D0
extern s32 highlight_gameselect;
//CODE.bss:800697D4
extern s32 highlight_gamelength;
//CODE.bss:800697D8
extern s32 highlight_character;
//CODE.bss:800697DC
extern s32 highlight_weaponselect;
//CODE.bss:800697E0
extern s32 highlight_health;
//CODE.bss:800697E4
extern s32 highlight_controlstyle;
//CODE.bss:800697E8
extern s32 highlight_aimadjustment;
//CODE.bss:800697EC                     .align 4

/**
 * Address 0x800697F0
 * EU .bss 0x80058730
*/
extern u32 arrayUnlockedCheats[CHEAT_INVALID];


extern MENU current_menu; /* UPS-002: defined in upstream's file */
extern MENU menu_update; /* UPS-002: defined in upstream's file */
extern MENU maybe_prev_menu; /* UPS-002: defined in upstream's file */

extern s32 g_MenuTimer; /* UPS-002: defined in upstream's file */

extern s32 tab_start_selected; /* UPS-002: defined in upstream's file */
extern s32 tab_next_selected; /* UPS-002: defined in upstream's file */
extern s32 tab_prev_selected; /* UPS-002: defined in upstream's file */

extern s32 tab_start_highlight; /* UPS-002: defined in upstream's file */
extern s32 tab_next_highlight; /* UPS-002: defined in upstream's file */
extern s32 tab_prev_highlight; /* UPS-002: defined in upstream's file */

extern s32 selected_folder_num; /* UPS-002: defined in upstream's file */
extern s32 selected_folder_num_copy; /* UPS-002: defined in upstream's file */

extern GAMEMODE gamemode; /* UPS-002: defined in upstream's file */
extern s32 selected_stage; /* UPS-002: defined in upstream's file */
extern s32 briefingpage; /* UPS-002: defined in upstream's file */
extern DIFFICULTY selected_difficulty; /* UPS-002: defined in upstream's file */

extern s32 g_AppendCheatSinglePlayer; /* UPS-002: defined in upstream's file */
extern s32 g_AppendCheatMultiPlayer; /* UPS-002: defined in upstream's file */

extern f32 cursor_h_pos; /* UPS-002: defined in upstream's file */
extern f32 cursor_v_pos; /* UPS-002: defined in upstream's file */
#ifndef TARGET_N64
/* FORK-138: the cursor is on a row whose press opens the system's web
 * browser. The menu that knows says so each frame, before frontDrawCursor,
 * which shows the system's hand pointer there in the reticle's place. */
s32 port_front_over_link = FALSE;
#endif

#ifdef GE_VIDEO
/* While the mouse owns the cursor (it placed it more recently than the stick),
 * menu snap sites do not move it at all, so mouse users never see the cursor
 * jump to an option; any stick deflection hands ownership back and snaps resume
 * (see frontCursorSnapAllowed). */
s32 g_portMenuMouseOwns;
/* While a stage runs, mouse ownership is dropped so the Mission Failed /
 * Complete / MP entry screens can snap the cursor to their first item; the
 * first mouse move afterwards re-seats the pointer onto that snapped cursor. */
static s32 g_portMenuMouseReseat;
#else
#define frontCursorSnapAllowed() 1
#endif

extern s32 final_menu_briefing_page; /* UPS-002: defined in upstream's file */
extern s32 current_menu_briefing_page; /* UPS-002: defined in upstream's file */

extern s32 folder_selection_screen_option_icon; /* UPS-002: defined in upstream's file */
extern s32 folder_selected_for_deletion; /* UPS-002: defined in upstream's file */
extern s32 folder_selected_for_deletion_choice; /* UPS-002: defined in upstream's file */

extern s32 mission_failed_or_aborted; /* UPS-002: defined in upstream's file */
extern s32 g_isBondKIA; /* UPS-002: defined in upstream's file */

extern s32 is_first_time_on_legal_screen; /* UPS-002: defined in upstream's file */
extern s32 is_first_time_on_main_menu; /* UPS-002: defined in upstream's file */

extern s32 prev_keypresses; /* UPS-002: defined in upstream's file */
extern s32 ge_logo_bool; /* UPS-002: defined in upstream's file */

extern s32 maybe_is_in_menu; /* UPS-002: defined in upstream's file */

#ifndef TARGET_N64
/* Global volumes (midas.ini music_volume / sfx_volume, see options.c
 * portApplyGlobalVolumes): vanilla forced both to full whenever the frontend
 * opened a menu or the actor intro, so these wrappers apply the player's
 * setting instead (TARGET_N64 keeps the constants). */

#endif
extern s32 screen_size; /* UPS-002: defined in upstream's file */

extern s32 spectrum_related_flag; /* UPS-002: defined in upstream's file */
extern s32 is_emulating_spectrum; /* UPS-002: defined in upstream's file */

extern s32 is_cheat_menu_available; /* UPS-002: defined in upstream's file */
/* PORT: Files menu 4th entry "PORT OPTIONS" - its slot (row 3
 * with cheats unlocked, row 2 without; rows are 0-based) and the chosen
 * flag. Kept OUT of `gamemode` (an enum of 3 that indexes downstream).
 * docs/port/port-options-menu.md */

extern u8 * ptr_logo_and_walletbond_DL; /* UPS-002: defined in upstream's file */
extern struct Model *logoinst; /* UPS-002: defined in upstream's file */
extern struct Model * walletinst[]; /* UPS-002: defined in upstream's file */

extern Lights1 gelogolight; /* UPS-002: defined in upstream's file */

extern Lights1 ninlogolight; /* UPS-002: defined in upstream's file */


extern f32 slider_007_mode_reaction; /* UPS-002: defined in upstream's file */
extern f32 slider_007_mode_health; /* UPS-002: defined in upstream's file */
extern f32 slider_007_mode_damage; /* UPS-002: defined in upstream's file */
extern f32 slider_007_mode_accuracy; /* UPS-002: defined in upstream's file */

extern rgba_u8 textglowR; /* UPS-002: defined in upstream's file */
extern rgba_u8 textglowG; /* UPS-002: defined in upstream's file */
extern rgba_u8 textglowB; /* UPS-002: defined in upstream's file */
extern rgba_u8 textglowA; /* UPS-002: defined in upstream's file */

extern struct coord3d legalpage_pos; /* UPS-002: defined in upstream's file */

extern struct legal_screen_text legalpage_text_array[]; /* UPS-002: defined in upstream's file */

extern ModelRenderData legalscreen_MRD; /* UPS-002: defined in upstream's file */


extern struct coord3d nintendologo_pos; /* UPS-002: defined in upstream's file */

extern ModelRenderData       nintendologo_MRD; /* UPS-002: defined in upstream's file */


extern struct coord3d goldeneyelogo_pos; /* UPS-002: defined in upstream's file */

extern ModelRenderData       goldeneyelogo_MRD; /* UPS-002: defined in upstream's file */


extern struct coord3d folderpositions[]; /* UPS-002: defined in upstream's file */

extern struct rectbbox folder_option_COPY_bound; /* UPS-002: defined in upstream's file */
extern struct rectbbox folder_option_ERASE_bound; /* UPS-002: defined in upstream's file */
#ifndef TARGET_N64
/* PORT: the Files screen's bottom bar has four buttons (Copy / Erase / Options
 * / Exit Game) instead of Rare's two (docs/port/files-screen-buttons.md); like
 * the vanilla ones, their hit boxes are rebuilt every frame. Desktop and web
 * add Import/Export as the leftmost of three columns. */
enum { PORT_FSBTN_COPY, PORT_FSBTN_ERASE, PORT_FSBTN_OPTIONS, PORT_FSBTN_EXIT,
#if defined(GE_WEB) || defined(GE_SAVE_TRANSFER)
       PORT_FSBTN_IMPORT, PORT_FSBTN_EXPORT,
#endif
       PORT_FSBTN_COUNT };
/* The four buttons sit in two rows of two at 0.8 scale, centred on Rare's bar
 * line (y 285), because four in one row only fit at ~0.7. The space between the
 * folders (y ~250) and the letterbox (y ~314) only fits two 26 px rows, so
 * don't go past ~0.85 scale. */
#define PORT_FSBTN_Y_TOP     270   /* Copy, Erase */
#define PORT_FSBTN_Y_BOTTOM  298   /* Options, Exit Game */
#define PORT_FSBTN_X_LEFT    270   /* icon centres of the two columns; "Exit Game" ends at ~419 of 440 */
#define PORT_FSBTN_X_RIGHT   360
#define PORT_FSBTN_SCALE     0.8f  /* of Rare's size: icons AND labels */
#define PORT_FSBTN_LABEL_GAP 4     /* px between an icon's right edge and its label */
#define PORT_FSBTN_HIT_PAD   3     /* the click box is this much bigger than what is drawn, every side */
static struct rectbbox port_filesel_btn_bound[PORT_FSBTN_COUNT];
/* the modal box (defined with the Files screen's exit prompt, further down:
 * that prompt is its first caller and the code came out of it) */
void portDlgOpen(const char *title, const char *yes, const char *no, s32 def);
static void portSheetSeedDevices(void);
static s32 portSheetStyleMenu(s32 code);
static s32 portSheetStyleCode(s32 menu);
s32 portDlgIsOpen(void);
void portDlgClose(void);
s32 portDlgTick(void);
s32 portDlgSaidYes(void);
Gfx *portDlgDraw(Gfx *DL);
static s32 port_filesel_options_selected = FALSE; /* OPTIONS clicked: menu change at the end of the tick */
s32 port_filesel_whatsnew_selected = FALSE; /* FORK-117: the What's New notice clicked, likewise */
void portFileSelectOpenWhatsNew(void);
/* The Erase prompt's two answers as last drawn (x0 y0 x1 y1, indexed like
 * folder_selected_for_deletion_choice: 0 confirm, 1 cancel), so a pointer
 * press can pick one; valid only once drawn for the folder being asked about. */
/* Finger-sized padding; where the two words' boxes would meet, they split halfway */
/* (PORT_ERASE_HIT_PAD is in ups_menus.h, for upstream's front.c) */
s32 port_erase_box[2][4];
s32 port_erase_box_valid = FALSE;
#endif

extern struct mission_folder_setup mission_folder_setup_entries[]; /* UPS-002: defined in upstream's file */

extern struct FolderSelectColour unknown_folderselect_constructor; /* UPS-002: defined in upstream's file */
extern struct FolderSelectColour unknown_folderselect_constructor_0; /* UPS-002: defined in upstream's file */


extern ModelRenderData     unknown_folderselect; /* UPS-002: defined in upstream's file */

extern ModelRenderData       D_8002AF84; /* UPS-002: defined in upstream's file */


extern f32 D_8002AFC4; /* UPS-002: defined in upstream's file */
extern f32 D_8002AFC8; /* UPS-002: defined in upstream's file */
extern f32 D_8002AFCC; /* UPS-002: defined in upstream's file */
extern s32 cursor_xpos_table_mission_select[]; /* UPS-002: defined in upstream's file */

#if defined(VERSION_EU)
extern s32 cursor_ypos_table_mission_select[]; /* UPS-002: defined in upstream's file */
#else
extern s32 cursor_ypos_table_mission_select[]; /* UPS-002: defined in upstream's file */
#endif

extern struct MP_game_length_settings multi_game_lengths[]; /* UPS-002: defined in upstream's file */

extern struct mp_stage_playercount mp_player_counts[]; /* UPS-002: defined in upstream's file */

extern struct mp_stage_setup multi_stage_setups[]; /* UPS-002: defined in upstream's file */

#ifndef TARGET_N64
/* PORT, hard-coded: every multiplayer character is unlocked regardless of the
 * save, using 0x40, the value the unlock-all code sets (unlock_all_mp_chars),
 * which the character screen's progress check never counts back down. */
extern s32 num_chars_selectable_mp; /* UPS-002: defined in upstream's file */
#else
extern s32 num_chars_selectable_mp; /* UPS-002: defined in upstream's file */
/* PORT: the pickers show characters in a port order (portMpCharAt); on N64 the
 * shown order is the stored order */
#define portMpCharAt(pos) (pos)
#define portMpCharPos(c) (c)
#endif

#ifdef BUGFIX_R0
extern struct MP_selectable_chars mp_chr_setup[]; /* UPS-002: defined in upstream's file */
#else
extern struct MP_selectable_chars mp_chr_setup[]; /* UPS-002: defined in upstream's file */
#endif


extern struct MP_handicap_menu MP_handicap_table[]; /* UPS-002: defined in upstream's file */

extern struct MP_controller_configuration_menu MP_controller_configuration_table[]; /* UPS-002: defined in upstream's file */

extern struct MP_sight_aim_settings mp_sight_adjust_table[]; /* UPS-002: defined in upstream's file */

extern s32 selected_num_players; /* UPS-002: defined in upstream's file */
extern s32 player_char[MAX_PLAYER_COUNT]; /* UPS-002: defined in upstream's file */
extern s32 MP_stage_selected; /* UPS-002: defined in upstream's file */
extern s32 game_length; /* UPS-002: defined in upstream's file */
extern s32 aim_sight_adjustment; /* UPS-002: defined in upstream's file */
extern s32 scenario; /* UPS-002: defined in upstream's file */

extern s32 unlock_stage_select; /* UPS-002: defined in upstream's file */
extern s32 unlock_game_length; /* UPS-002: defined in upstream's file */
extern s32 unlock_chars; /* UPS-002: defined in upstream's file */
extern s32 unlock_weapon_select; /* UPS-002: defined in upstream's file */
extern s32 unlock_handicap; /* UPS-002: defined in upstream's file */
extern s32 unlock_control_style; /* UPS-002: defined in upstream's file */
extern s32 unlock_aim_sight; /* UPS-002: defined in upstream's file */

extern u32 D_8002B560; /* UPS-002: defined in upstream's file */

extern s16 solo_target_time_array[20][3]; /* UPS-002: defined in upstream's file */

extern s32 totalunlockedcheats; /* UPS-002: defined in upstream's file */
extern s32 cheathighlighted; /* UPS-002: defined in upstream's file */


extern u32 MP_menu_selected_option; /* UPS-002: defined in upstream's file */
extern s32 intro_character_index; /* UPS-002: defined in upstream's file */
extern u32 randomly_selected_intro_animation; /* UPS-002: defined in upstream's file */
extern u32 intro_animation_count; /* UPS-002: defined in upstream's file */
extern struct Model *cast_model; /* UPS-002: defined in upstream's file */
extern struct Model *cast_model_weapon; /* UPS-002: defined in upstream's file */
extern u32 full_actor_intro; /* UPS-002: defined in upstream's file */

extern struct intro_char intro_char_table[]; /* UPS-002: defined in upstream's file */

extern struct intro_animation intro_animation_table[]; /* UPS-002: defined in upstream's file */

extern struct coord3d zeroCoord; /* UPS-002: defined in upstream's file */

#define INTRO_RANDOM_RIFLE_LEN 6
struct intro_random_rifles
{
    PROP props[INTRO_RANDOM_RIFLE_LEN];
};

extern struct intro_random_rifles random_rifles_in_intro; /* UPS-002: defined in upstream's file */

#define INTRO_RANDOM_PISTO_LEN 10
struct intro_random_pistols
{
    PROP props[INTRO_RANDOM_PISTO_LEN];
};

extern struct intro_random_pistols random_pistols_in_intro; /* UPS-002: defined in upstream's file */

extern struct coord3d cast_camera_pos; /* UPS-002: defined in upstream's file */
extern struct coord3d cast_camera_target; /* UPS-002: defined in upstream's file */
extern struct coord3d cast_camera_up; /* UPS-002: defined in upstream's file */

extern ModelRenderData cast_renderdata_default; /* UPS-002: defined in upstream's file */


extern struct coord3d cast_camera_offset; /* UPS-002: defined in upstream's file */

extern u32 D_8002BAE8; /* UPS-002: defined in upstream's file */
extern u32 D_8002BAEC; /* UPS-002: defined in upstream's file */

extern u16 color_palette_entries_50_percent[]; /* UPS-002: defined in upstream's file */


// forward declarations

Gfx* frontAddPreviousTabText(Gfx* DL);
s32 check_if_stage_completed_on_difficulty(int stage, DIFFICULTY difficulty);
s32 get_highest_unlocked_difficulty_for_level(s32 arg0);
Gfx *constructor_menu00_legalscreen(Gfx *DL);
Gfx *constructor_menu01_nintendo(Gfx *DL);
Gfx *constructor_menu02_rareware(Gfx *DL);
Gfx *constructor_menu03_eye(Gfx *DL);
Gfx *constructor_menu04_goldeneyelogo(Gfx *DL);
Gfx *constructor_menu05_fileselect(Gfx *DL);
Gfx *constructor_menu06_modesel(Gfx *DL);
Gfx *constructor_menu07_missionsel(Gfx *DL);
Gfx *constructor_menu08_difficulty(Gfx *DL);
Gfx *constructor_menu09_007options(Gfx *DL);
Gfx *constructor_menu0A_briefing(Gfx *DL);
Gfx *constructor_menu0C_missionfailed(Gfx *DL);
Gfx *constructor_menu0D_missioncomplete(Gfx *DL);
Gfx *constructor_menu0E_mpoptions(Gfx *DL);
Gfx *constructor_menu0F_mpcharsel(Gfx *DL);
Gfx *constructor_menu10_mphandicap(Gfx *DL);
Gfx *constructor_menu11_mpcontrol(Gfx *DL);
Gfx *constructor_menu12_mpstage(Gfx *DL);
Gfx *constructor_menu13_mpscenario(Gfx *DL);
Gfx *constructor_menu14_mpteams(Gfx *DL);
Gfx *constructor_menu15_cheat(Gfx *DL);
Gfx *constructor_menu16_nocontrollers(Gfx *DL);
Gfx *constructor_menu17_switchscreens(Gfx *DL);
Gfx *constructor_menu18_displaycast(Gfx *DL);
Gfx *constructor_menu19_spectrum(Gfx *DL);
#ifndef TARGET_N64
#endif
void disable_all_switches(Model *arg0);
void set_item_visibility_in_objinstance(Model* objinstance, s32 item, s32 mode);
void set_cursor_to_stage_solo(LEVEL_SOLO_SEQUENCE level);
void setCursorPOSforMode(int mode);
void set_cursor_pos_difficulty(int difficulty);

// end forward declarations.















//********************************************************************************************************
// TABS
//********************************************************************************************************







#ifndef TARGET_N64
/* Port: the three MP screens that wait for every player to confirm soft-lock
 * when midas.ini pads=N forces a missing pad, so an L press or the aim bind
 * (R_TRIG, right mouse) bails out; an on-tab exit label never rendered there,
 * so don't retry one. */
/* Port: TRUE when any of the first numplayers pads pressed L or the aim
 * bind (R_TRIG) this frame. Absent pads return 0 from
 * joyGetButtonsPressedThisFrame, so only a live pad / the mouse can fire it. */
extern s32 portJoyTwinStickCapable(s32 pad); /* joy_port.c: twin stick, see the style-select rules below */
#endif










//********************************************************************************************************
//BEGIN MENU SECTIONS
//********************************************************************************************************

//********************************************************************************************************
//LEGAL SCREEN
//********************************************************************************************************






/**
 * Render a string of standard text on the legal screen e.g. "TWYCROSS BOARD OF GAME CLASSIFICATION"
 */









//********************************************************************************************************
//SWITCH SCREEN
//********************************************************************************************************







//********************************************************************************************************
//NINTENDO LOGO
//********************************************************************************************************
#ifndef TARGET_N64
static f32 g_PortLogoModelScale = 1.0f; /* GE_LOGOMODEL radius ratio */
#endif























//********************************************************************************************************
//RARE LOGO
//********************************************************************************************************

/*
 * Address: 0x7F008B58
*/














//********************************************************************************************************
//GUNBARREL
//********************************************************************************************************

/*
 * Address: 0x7F00920C
*/






//********************************************************************************************************
//GOLDENEYE LOGO
//********************************************************************************************************
















//********************************************************************************************************
//WALLETINIT
//********************************************************************************************************






/**
 * Address 0x7F00B8AC NTSC
*/







//********************************************************************************************************
//FILE SELECT
//********************************************************************************************************










/**
 * Address: 7F00BBCC
 * 
 * Tick function for the file folder select screen. Rebuild's each folder model's render matrix
 * then handles input. Also keeps track of the 30 second idle timeout for going back to the legal screen.
 */




#ifndef TARGET_N64
/* ---- A MODAL BOX, FOR ANY SCREEN ------------------------------------------
 *
 * A reusable confirm dialog, lifted out of the Files screen's Exit Game prompt
 * so anything that needs confirming (deleting a saved layout, resetting a pad's
 * bindings, discarding an edit) can use it.
 *
 * It is modal: while one is open the screen underneath takes no input, so a
 * caller runs portDlgTick() first and does nothing else on a frame where it
 * returns 0.
 *
 * The answer is a pick, so it works on both pad and mouse: D-pad or C
 * left/right move the pick, moving the cursor over an answer picks it (a
 * resting cursor never overrides the pad), A acts on the pick and B cancels.
 * The caller chooses the starting pick; for a destructive question it should be
 * the harmless answer, so a stray press never deletes anything.
 */
/* The box is 140x52 at y 135 on the frontend's 440x330, where the exit prompt always sat.
 * It is deliberately not centred, so it doesn't overlap the Files screen's
 * photographs, which draw on top. */
#define PORT_DLG_W        140   /* a MINIMUM: a long question widens the box */
#define PORT_DLG_PAD      12    /* clear space either side of the question */
#define PORT_DLG_H        52
#define PORT_DLG_T        135
#define PORT_DLG_ROW2     27    /* answers, down from the box top */
#define PORT_DLG_SHEET    0x000000B4 /* black @ ~70%: the erase popup's 20% was hard to read over the wallets */
#define PORT_DLG_PICK     0xFFFFFF60 /* the picked answer: white @ ~38% - a black box vanished on the dark sheet */
#define PORT_DLG_TEXT     0xEBD879FF

#define PORT_DLG_MAX_ANSWERS 3
static s32 port_dlg_open;
static s32 port_dlg_pick;
static s32 port_dlg_done;          /* 0 = running, 1 = answered, -1 = cancelled */
static s32 port_dlg_n;             /* answers, drawn left to right in index order */
static char port_dlg_title[48];
static const char *port_dlg_answer[PORT_DLG_MAX_ANSWERS];
static struct rectbbox port_dlg_bound[PORT_DLG_MAX_ANSWERS];
static f32 port_dlg_cursor_h;      /* hover picks only on MOTION */
static f32 port_dlg_cursor_v;

#ifdef GE_TVOS
static s32 portNavStickDir(s32 player);
static s32 port_dlg_stick_dir;   /* the stick's push last tick, so one push steps once */
#endif

/**
 * Any number of answers up to three, left to right (e.g. the "manage config"
 * popup: save / delete / cancel). `def` is the index the
 * pick starts on - the harmless one.
 */
void portDlgOpenN(const char *title, const char *const *answers, s32 n, s32 def)
{
    s32 i;

    snprintf(port_dlg_title, sizeof(port_dlg_title), "%s", title);
    port_dlg_n = (n < 1) ? 1 : (n > PORT_DLG_MAX_ANSWERS) ? PORT_DLG_MAX_ANSWERS : n;
    for (i = 0; i < port_dlg_n; i++)
    {
        port_dlg_answer[i] = answers[i];
    }
    port_dlg_pick = (def < 0 || def >= port_dlg_n) ? port_dlg_n - 1 : def;
    port_dlg_done = 0;
    port_dlg_open = TRUE;
    port_dlg_cursor_h = cursor_h_pos;
    port_dlg_cursor_v = cursor_v_pos;
#ifdef GE_TVOS
    port_dlg_stick_dir = portNavStickDir(PLAYER_1);   /* a push already held does not step */
#endif
}

/** The yes / no form: YES sits left as the exit prompt always had it. `def`
 * nonzero starts on yes. */
void portDlgOpen(const char *title, const char *yes, const char *no, s32 def)
{
    const char *a[2];

    a[0] = (yes != NULL) ? yes : "Yes\n";
    a[1] = (no != NULL) ? no : "No\n";
    portDlgOpenN(title, a, 2, def ? 0 : 1);
}

s32 portDlgIsOpen(void)
{
    return port_dlg_open;
}

void portDlgClose(void)
{
    port_dlg_open = FALSE;
    port_dlg_done = 0;
}

/** 1 = it closed this frame; portDlgSaidYes() says which way. */
s32 portDlgTick(void)
{
    s32 pick = port_dlg_pick;
    s32 moved;
    s32 i;

    if (!port_dlg_open)
    {
        return 0;
    }
    moved = (cursor_h_pos != port_dlg_cursor_h) || (cursor_v_pos != port_dlg_cursor_v);
    port_dlg_cursor_h = cursor_h_pos;
    port_dlg_cursor_v = cursor_v_pos;

    if (joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD | L_CBUTTONS) != 0)
    {
        pick = (pick > 0) ? pick - 1 : 0;
    }
    else if (joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD | R_CBUTTONS) != 0)
    {
        pick = (pick < port_dlg_n - 1) ? pick + 1 : port_dlg_n - 1;
    }
#ifdef GE_TVOS
    {   /* TV-003: the remote has no D-pad and its swipes jump the crosshair
         * past an answer's small box, so a push left or right steps too */
        extern int portRemoteDlgStep(int pick, int n, int dir, int last);
        const s32 dir = portNavStickDir(PLAYER_1);

        pick = portRemoteDlgStep(pick, port_dlg_n, dir, port_dlg_stick_dir);
        port_dlg_stick_dir = dir;
    }
#endif
    for (i = 0; moved && i < port_dlg_n; i++)
    {
        if ((port_dlg_bound[i].left <= cursor_h_pos) && (cursor_h_pos <= port_dlg_bound[i].right)
            && (port_dlg_bound[i].up <= cursor_v_pos) && (cursor_v_pos <= port_dlg_bound[i].down))
        {
            pick = i;
        }
    }
    if (pick != port_dlg_pick)
    {
        port_dlg_pick = pick;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
    }

    if (joyGetButtonsPressedThisFrame(PLAYER_1, A_BUTTON | Z_TRIG | START_BUTTON) != 0)
    {
        port_dlg_done = 1;
    }
    else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON) != 0)
    {
        port_dlg_done = -1;
    }
    frontUpdateControlStickPosition();
    if (port_dlg_done != 0)
    {
        port_dlg_open = FALSE;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
        return 1;
    }
    return 0;
}

/** 1 = they picked YES (the first answer) and meant it. Cancel is never a yes. */
s32 portDlgSaidYes(void)
{
    return port_dlg_done > 0 && port_dlg_pick == 0;
}

/** The answer they picked, by index; -1 = cancelled with B. */
s32 portDlgPick(void)
{
    return (port_dlg_done > 0) ? port_dlg_pick : -1;
}

/** The same window with no answers: a title and a dimmer note under it,
 *  drawn while something else owns the input (the rebind capture). */
static Gfx *portDlgDrawNote(Gfx *DL, const char *title, const char *note)
{
    const s32 t = PORT_DLG_T;
    s32 th = 0, tw = 0, nh = 0, nw = 0;
    s32 w, l, x, y;

    textMeasure(&th, &tw, (char *) title, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    textMeasure(&nh, &nw, (char *) note, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    w = ((tw > nw) ? tw : nw) + (PORT_DLG_PAD * 2);
    if (w < PORT_DLG_W)
    {
        w = PORT_DLG_W;
    }
    l = (440 - w) / 2;
    DL = microcode_constructor_related_to_menus(DL, l, t, l + w, t + PORT_DLG_H, PORT_DLG_SHEET);
    x = l + (w / 2) - (tw / 2);
    y = t + 6;
    DL = textRender(DL, &x, &y, (char *) title, ptrFontZurichBoldChars, ptrFontZurichBold,
                    PORT_DLG_TEXT, viGetX(), viGetY(), 0, 0);
    x = l + (w / 2) - (nw / 2);
    y = t + PORT_DLG_ROW2;
    DL = textRender(DL, &x, &y, (char *) note, ptrFontZurichBoldChars, ptrFontZurichBold,
                    0xFFFFFFB0, viGetX(), viGetY(), 0, 0);
    return DL;
}

/** Draw it over whatever is underneath, rebuilding the hit boxes as it goes. */
Gfx *portDlgDraw(Gfx *DL)
{
    const s32 t = PORT_DLG_T;
    struct point2d textpos;
    struct point2d textsize;
    s32 w;
    s32 l;
    s32 i;

    /* Measure the question first: the box grows to fit long caller strings and stays centred,
     * while a short question still gets the exit prompt's exact 140x52 at x 150. */
    textsize.p[0] = 0;
    textsize.p[1] = 0;
    textMeasure(&textsize.p[1], &textsize.p[0], port_dlg_title, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    w = textsize.p[0] + (PORT_DLG_PAD * 2);
    if (w < PORT_DLG_W)
    {
        w = PORT_DLG_W;
    }
    if (port_dlg_n > 2 && w < PORT_DLG_W * 3 / 2)
    {
        w = PORT_DLG_W * 3 / 2;   /* three answers need the room */
    }
    l = (440 - w) / 2;

    DL = microcode_constructor_related_to_menus(DL, l, t, l + w, t + PORT_DLG_H, PORT_DLG_SHEET);

    textpos.p[1] = l + (w / 2) - (textsize.p[0] / 2);
    textpos.p[0] = t + 6;
    DL = textRender(DL, &textpos.p[1], &textpos.p[0], port_dlg_title, ptrFontZurichBoldChars, ptrFontZurichBold,
            PORT_DLG_TEXT, viGetX(), viGetY(), 0, 0);

    for (i = 0; i < port_dlg_n; i++)
    {   /* index order, left to right: YES sits left, as the exit prompt has
         * always had it; a three-way box spreads evenly */
        char *text = (char *) port_dlg_answer[i];
        const s32 cx = l + (w * (2 * i + 1)) / (2 * port_dlg_n);

        textsize.p[0] = 0;
        textsize.p[1] = 0;
        textMeasure(&textsize.p[1], &textsize.p[0], text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        textpos.p[1] = cx - (textsize.p[0] / 2);
        textpos.p[0] = t + PORT_DLG_ROW2;

        port_dlg_bound[i].left = (f32) (textpos.p[1] - 6);
        port_dlg_bound[i].right = (f32) (textpos.p[1] + textsize.p[0] + 6);
        port_dlg_bound[i].up = (f32) (textpos.p[0] - 4);
        port_dlg_bound[i].down = (f32) (textpos.p[0] + textsize.p[1] + 4);

        if (port_dlg_pick == i)
        {
            DL = microcode_constructor_related_to_menus(DL, textpos.p[1] - 1, textpos.p[0] - 1,
                    textsize.p[0] + textpos.p[1] + 3, textsize.p[1] + textpos.p[0], PORT_DLG_PICK);
            DL = textRender(DL, &textpos.p[1], &textpos.p[0], text, ptrFontZurichBoldChars, ptrFontZurichBold,
                    -1, viGetX(), viGetY(), 0, 0);
        }
        else
        {
            DL = textRender(DL, &textpos.p[1], &textpos.p[0], text, ptrFontZurichBoldChars, ptrFontZurichBold,
                    PORT_DLG_TEXT, viGetX(), viGetY(), 0, 0);
        }
    }
    return DL;
}

#endif /* !TARGET_N64 */


/**
 * Address: 7F00C408
 * 
 * Render the file folder select screen. That includes the background texture, four 3D wallet models, the progress text written on them,
 * the crosshair cursor, and the "SELECT FILE", "Copy", and "Erase" text and icons.
 */


//********************************************************************************************************
//MODE SELECT
//********************************************************************************************************
#ifdef GE_WEB
/* Browser hit targets follow the native labels, including their enlarged boxes.
 * Only the idle four-file screen can offer transfer, never a mission or modal. */
f32 frontWebFileMenuMetric(s32 metric)
{
    struct rectbbox *bound;
    if (current_menu != MENU_FILE_SELECT || menu_update != MENU_INVALID ||
        maybe_prev_menu != MENU_INVALID || port_filesel_options_selected || port_filesel_whatsnew_selected ||
        folder_selected_for_deletion >= 0 || folder_selection_screen_option_icon || portDlgIsOpen()) return 0;
    if (metric == 0) return port_filesel_btn_bound[PORT_FSBTN_IMPORT].right > 0;
    if (metric < 1 || metric > 8) return 0;
    bound = &port_filesel_btn_bound[metric <= 4 ? PORT_FSBTN_IMPORT : PORT_FSBTN_EXPORT];
    switch ((metric - 1) % 4) {
    case 0: return bound->left / (f32)viGetX();
    case 1: return bound->up / (f32)viGetY();
    case 2: return (bound->right - bound->left) / (f32)viGetX();
    default: return (bound->down - bound->up) / (f32)viGetY();
    }
}
#endif
#ifndef TARGET_N64
void update_menu15_cheat(void);

/* The watch's live Unlock All row can shrink what is unlocked mid-session,
 * which could leave an unearned cheat stuck on and hidden, so such cheats are
 * dropped at the next frontend screen (a mission that really ran with one on
 * still goes unrecorded). */
s32 portCheatOnPortTab(s32 cheat);

#endif







// Address 0x7F00D5E8 NTSC









#ifndef TARGET_N64
//********************************************************************************************************
//OPTIONS (menu1B) + CREDITS (menu1C) - PORT, docs/port/files-screen-buttons.md
//
// The Files screen's OPTIONS button. Drawn like the Files menu (menu06): a
// folder's paper, three numbered rows at the Files menu's own row coordinates
// (y 0xDC / 0xFC / 0x11C, cursor bands 243 / 275) and the PREVIOUS tab; the top
// tab (Rare's START slot) reads CREDITS. The rows open the option sheets
// (menu1C, below) and the tab opens the Credits sheet. B, right click or
// PREVIOUS go back a page, returning the cursor to the row / tab that opened
// it.
//********************************************************************************************************
/* CONTROL is a submenu:
 *
 *   CONTROL  -> player 1..4
 *     PLAYER -> input device, rebind controller, everything else
 *       BINDS -> the bind list for that player's device
 *
 * New sheet kinds are appended; the folder maps its rows through
 * port_options_row_kind, so the folder's order is that table's order. */
enum { PORT_SHEET_GAMEPLAY, PORT_SHEET_CONTROL, PORT_SHEET_DISPLAY, PORT_SHEET_CREDITS,
       PORT_SHEET_PLAYER, PORT_SHEET_BINDS, PORT_SHEET_VIDEO, PORT_SHEET_AUDIO, PORT_SHEET_GRAPHICS,
       PORT_SHEET_GENERAL, PORT_SHEET_HUD,
       PORT_SHEET_MOUSEKB, PORT_SHEET_PAD, PORT_SHEET_CTLGENERAL, PORT_SHEET_PORTOPTS,
       /* MULTIPLAYER OPTIONS: opened from the MP setup
        * screen's last row, NOT from the Options folder - portSheetLeave sends
        * it back there. The settings multiplayer keeps apart from solo. */
       PORT_SHEET_MPOPTS,
       /* CLASSIC: which parts Classic Mode applies, alongside Video and Audio */
       PORT_SHEET_CLASSIC,
       /* IRON SIGHTS: every setting this fork adds, in subsections opened from
        * the Iron Sights page (scripts/port/test_settings_placement.py) */
       PORT_SHEET_IRONSIGHTS, PORT_SHEET_IS_AIM, PORT_SHEET_IS_FEEDBACK, PORT_SHEET_IS_HUD,
       PORT_SHEET_IS_SYSTEM, PORT_SHEET_IS_ENEMIES,   /* Enemies: FORK-081 */
       PORT_SHEET_IS_CHALLENGES,                      /* Challenges: FORK-141 */
       /* ENHANCED FONTS (FORK-052) and HD TEXTURES (FORK-053): downloads the
        * player starts, opened from System (port_download_page.h) */
       PORT_SHEET_IS_FONTS, PORT_SHEET_IS_HDTEX, PORT_SHEET_IS_CUSTOMTEX,
       /* GRAPHICS (FORK-082): Tone Mapping, HDR Output, Baked Lighting */
       PORT_SHEET_IS_GRAPHICS,
       /* UPDATES (FORK-095): the updater's mode, status and buttons, under System */
       PORT_SHEET_IS_UPDATES,
       /* RESET SETTINGS (FORK-103): every setting, or one page's, back to its default */
       PORT_SHEET_IS_RESET,
       /* WHAT'S NEW (FORK-117): WHATS_NEW.md's lines, the unread ones first; opened
        * from System, or from the file-select notice, which it goes back to */
       PORT_SHEET_IS_WHATSNEW,
       /* ACHIEVEMENTS (FORK-136, RA-004): the RetroAchievements account, the
        * achievement list, and the pop-up and sound settings. Only a build with
        * GE_RETROACHIEVEMENTS has a row that opens them. */
       PORT_SHEET_IS_ACHIEVEMENTS, PORT_SHEET_IS_RA_ACCOUNT, PORT_SHEET_IS_RA_LIST,
       /* one group of the list (a mission's achievements, the earned): the
        * list is an index whose rows open it. A row's page number is
        * PORT_SHEET_COUNT plus the group, which portRaMenuGroupOpen takes. */
       PORT_SHEET_IS_RA_GROUP, PORT_SHEET_COUNT };
/* The Options folder's rows, top to bottom, at the Files menu's own row
 * coordinates (y 0xDC, pitch 0x20). Each is a submenu:
 *
 *   GAMEPLAY    -> GENERAL SETTINGS, HUD, PORT OPTIONS
 *   CONTROL     -> PLAYER n -> MOUSE AND KEYBOARD or CONTROLLER (whichever
 *                  the device is), GENERAL CONTROL OPTIONS
 *   DISPLAY     -> VIDEO, AUDIO, CLASSIC
 *   IRON SIGHTS -> the settings this fork adds, in six subsections. It was
 *                  GAMEPLAY's fourth page until 2026-12-23 (owner decision,
 *                  FORK-044): with Graphics and System on it, it had
 *                  outgrown that name. The watch still has it there.
 *
 * and, while the Enhanced fonts or the HD textures can be downloaded and are
 * not installed, GET ENHANCED FONTS -> the ENHANCED FONTS page and GET HD
 * TEXTURES -> the HD TEXTURES page (portOptionsExtraRows). A build with
 * RetroAchievements has ACHIEVEMENTS -> its page after IRON SIGHTS, above
 * those two (FORK-136; owner decision, 2026-12-23: moved up from GAMEPLAY >
 * IRON SIGHTS).
 */
#define PORT_OPTIONS_ROWS 4
#define PORT_OPTIONS_EXTRA_MAX 3   /* the rows portOptionsExtraRows can add */
#define PORT_OPTIONS_ROW_PITCH 0x20
/* A list of more than three rows starts higher, so its last row sits where
 * the Files menu's third does rather than on the picture's bottom edge. */
#define PORT_OPTIONS_Y0_ROWS 3
#define PORT_OPTIONS_ROW_Y0    (0xDC - (portOptionsRowCount() > PORT_OPTIONS_Y0_ROWS \
                                ? (portOptionsRowCount() - PORT_OPTIONS_Y0_ROWS) * PORT_OPTIONS_ROW_PITCH : 0))
static const s32 port_options_row_kind[PORT_OPTIONS_ROWS] = {
    PORT_SHEET_GAMEPLAY, PORT_SHEET_CONTROL, PORT_SHEET_DISPLAY, PORT_SHEET_IRONSIGHTS,
};
/* Rare's Files menu rows are ALL CAPS ("SELECT MISSION"), so are these */
/* the DISPLAY sheet is titled AUDIO VISUAL */
static const char *const port_sheet_title[] = { "GAMEPLAY\n", "CONTROL\n", "AUDIO VISUAL\n",
        "CREDITS\n", "PLAYER\n", "REBIND\n", "VIDEO\n", "AUDIO\n", "GRAPHICS\n",
        "GENERAL SETTINGS\n", "HUD\n",
        "MOUSE AND KEYBOARD\n", "CONTROLLER\n", "GENERAL CONTROL OPTIONS\n", "PORT OPTIONS\n",
        "GAMEPLAY OPTIONS\n", "CLASSIC\n",   /* GAMEPLAY OPTIONS is not drawn: the two-column sheet has no heading */
        "IRON SIGHTS\n", "AIMING AND MOVEMENT\n", "COMBAT FEEDBACK\n", "HUD ADDITIONS\n", "SYSTEM\n",
        "ENEMIES\n",   /* FORK-081 */
        "CHALLENGES\n",   /* FORK-141 */
        "ENHANCED FONTS\n", "HD TEXTURES\n", "CUSTOM TEXTURE PACKS\n", "GRAPHICS\n",
        "UPDATES\n",   /* FORK-095 */
        "RESET SETTINGS\n",   /* FORK-103 */
        "WHAT'S NEW\n",   /* FORK-117 */
        "ACHIEVEMENTS\n", "ACCOUNT\n", "ACHIEVEMENT LIST\n", "ACHIEVEMENTS\n" };   /* FORK-136; a group's is its name */
_Static_assert(sizeof(port_sheet_title) / sizeof(port_sheet_title[0]) == PORT_SHEET_COUNT, "a title for every sheet kind, in the enum's order");
static s32 port_options_row_highlighted = -1; /* row under the cursor, -1 = on a tab */
/* The folder's hubs: GAMEPLAY and AUDIO VISUAL reuse this folder screen to list
 * their pages, numbered; -1 means the folder's own three rows. A page's
 * PREVIOUS / B returns to its hub (portSheetLeave(TRUE) sets
 * port_options_keep_hub across init_menu1B). */
static s32 port_options_hub = -1;
static s32 port_options_keep_hub = FALSE;
static const s32 port_sheet_gameplay_pages[];
static const s32 port_sheet_display_pages[];
static s32 portOptionsRowCount(void);
static s32 portOptionsRowKind(s32 r);
static s32 port_sheet_kind = PORT_SHEET_CREDITS; /* which placeholder sheet menu1C shows / was asked for */
/* Where Back goes: a sheet opened from another sheet returns to it, and one
 * opened from the Options folder returns to the folder. The tree is only two
 * deep; the extra slot is cheap insurance. */
#define PORT_SHEET_DEPTH_MAX 4
static s32 port_sheet_parent[PORT_SHEET_DEPTH_MAX];
static s32 port_sheet_depth;
/* which player the CONTROL branch is editing, 0..3 */
static s32 port_sheet_player;
static s32 port_sheet_selected = FALSE;
/* FORK-117: the What's New page was opened from the file-select notice, so
 * leaving it returns there instead of to the Options folder. */
static s32 port_sheet_from_filesel = FALSE;
static s32 port_sheet_open_from_filesel = FALSE;   /* asked for; init_menu1C_portsheet takes it */

void portFileSelectOpenWhatsNew(void)
{
    port_sheet_kind = PORT_SHEET_IS_WHATSNEW;
    port_sheet_open_from_filesel = TRUE;
    frontChangeMenu(MENU_PORT_SHEET, FALSE);
}

/* GE_MENU harness: pick the sheet from the word's first two letters (gameplay,
 * general, graphics, hud, control, credits, display, video, audio, mouse, pad,
 * cgeneral, aiming, binds); gameplay and display open the hub pickers, the rest
 * open a page directly. */
s32 portMenuHarnessSheet(char first, char second)
{
    if (first == 'g') port_sheet_kind = (second == 'r') ? PORT_SHEET_GRAPHICS
                                      : (second == 'e') ? PORT_SHEET_GENERAL : PORT_SHEET_GAMEPLAY;
    else if (first == 'h') port_sheet_kind = PORT_SHEET_HUD;
    else if (first == 'z')
    {   /* GE_MENU=zironsights, or zaim / zfeedback / zguards / zhud / zsystem for a
         * subsection ('i' is the mission grid) */
        port_sheet_kind = (second == 'a') ? PORT_SHEET_IS_AIM : (second == 'f') ? PORT_SHEET_IS_FEEDBACK
                        : (second == 'g') ? PORT_SHEET_IS_ENEMIES   /* GE_MENU=zguards (FORK-081) */
                        : (second == 'x') ? PORT_SHEET_IS_CHALLENGES   /* GE_MENU=zx (FORK-141) */
                        : (second == 'h') ? PORT_SHEET_IS_HUD : (second == 's') ? PORT_SHEET_IS_SYSTEM
                        : (second == 'e') ? PORT_SHEET_IS_FONTS   /* GE_MENU=zenhanced */
                        : (second == 't') ? PORT_SHEET_IS_HDTEX   /* GE_MENU=ztextures */
                        : (second == 'c') ? PORT_SHEET_IS_CUSTOMTEX   /* GE_MENU=zcustom */
                        : (second == 'g') ? PORT_SHEET_IS_GRAPHICS    /* GE_MENU=zgraphics (FORK-082) */
#ifdef GE_UPDATER
                        : (second == 'u') ? PORT_SHEET_IS_UPDATES     /* GE_MENU=zupdates (FORK-095) */
#endif
                        : (second == 'r') ? PORT_SHEET_IS_RESET       /* GE_MENU=zreset (FORK-103) */
                        : (second == 'w') ? PORT_SHEET_IS_WHATSNEW    /* GE_MENU=zwhatsnew (FORK-117) */
#ifdef GE_RETROACHIEVEMENTS
                        : (second == 'y') ? PORT_SHEET_IS_ACHIEVEMENTS   /* GE_MENU=zy (FORK-136) */
                        : (second == 'n') ? PORT_SHEET_IS_RA_ACCOUNT     /* GE_MENU=zn: the account */
                        : (second == 'l') ? PORT_SHEET_IS_RA_LIST        /* GE_MENU=zl: the list's index */
                        : (second == 'k') ? PORT_SHEET_IS_RA_GROUP       /* GE_MENU=zk: the group GE_RAGROUP numbers */
#endif
                        : PORT_SHEET_IRONSIGHTS;
    }
    else if (first == 'd') port_sheet_kind = PORT_SHEET_DISPLAY;
    else if (first == 'a') port_sheet_kind = PORT_SHEET_AUDIO;   /* the aiming page was removed */
    else if (first == 'v') port_sheet_kind = PORT_SHEET_VIDEO;
    else if (first == 'm') port_sheet_kind = PORT_SHEET_MOUSEKB;
    else if (first == 'c' && second == 'g') port_sheet_kind = PORT_SHEET_CTLGENERAL;   /* GE_MENU=cgeneral */
    else if (first == 'c' && second == 'l') port_sheet_kind = PORT_SHEET_CLASSIC;      /* GE_MENU=classic */
    else if (first == 'p' && second == 'a') port_sheet_kind = PORT_SHEET_PAD;
    else if (first == 'p' && second == 'o') port_sheet_kind = PORT_SHEET_PORTOPTS;   /* GE_MENU=portopts */
    else if (first == 'p')
    {   /* GE_MENU=player[1-4]: straight to a player's page, which is two
         * A presses in and was otherwise unreachable headlessly - the input
         * mode and control style rows both live there */
        port_sheet_kind = PORT_SHEET_PLAYER;
        port_sheet_player = (second >= '1' && second <= '4') ? (second - '1') : 0;
    }
    else if (first == 'b') port_sheet_kind = PORT_SHEET_BINDS;   /* GE_MENU=binds: player 1's rebind page */
    else if (second == 'r') port_sheet_kind = PORT_SHEET_CREDITS;
    else port_sheet_kind = PORT_SHEET_CONTROL;
    return port_sheet_kind;
}

/* the top tab with its own string: frontAddStartTabText's drawing (Rare's
 * START tab slot, STARTTAB_* geometry, tab_start_highlight). CREDITS on
 * the Options folder, OPTIONS on every sheet (where it backs out to the Options
 * folder) */
/* The Credits sheet's top tab reads "1997" and plays the in-game credits
 * with the cast parade. Classic is a sibling of Video and Audio in their hub. */
#define PORT_CREDITS_TAB_TEXT "1997\n"

/* 1 while the end credits were started from the CREDITS sheet rather than
 * earned: the cast parade then comes back to the sheet, not to a mission list
 * for a folder nobody chose (interface_menu18_displaycast). */
static s32 port_credits_roll;

/**
 * Play the game's own ending: the credits stage (LEVELID_CUBA) followed by the
 * extended cast parade, exactly as finishing Cradle does. Folder 1 is just a
 * placeholder for the launch; the credits stage writes nothing to a save
 * (boss.c skips it).
 */
static void portCreditsRoll(void)
{
    extern s32 g_portCreditsSkipParade;

    g_portCreditsSkipParade = FALSE;
    port_credits_roll = TRUE;
    selected_folder_num = FOLDER1;
    set_selected_difficulty(DIFFICULTY_AGENT);
    set_solo_and_ptr_briefing(LEVELID_CUBA);
    frontChangeMenu(MENU_RUN_STAGE, TRUE);
}

Gfx *portAddTopTabText(Gfx *DL, char *text)
{
    s32 v;
    s32 h;
    s32 textWidth;
    s32 textHeight;

    setTextSpacingInverted(TRUE);
    textHeight = 0;
    textWidth = 0;
    //text is sideways so textWidth and textHeight are flipped
    textMeasure(&textWidth, &textHeight, text, ptrFontBankGothicChars, ptrFontBankGothic, 0);
    v = STARTTAB_TEXT_TOP;
    h = TABS_RIGHT_EDGE - (textWidth / 2);

    if (tab_start_highlight)
    {
        DL = microcode_constructor_related_to_menus(DL, (h - textWidth) + 1, STARTTAB_TEXT_TOP, h, STARTTAB_TEXT_BOTTOM, 50);
    }

    setTextOrientation(ROT_90CW);

    v = STARTTAB_TEXT_HALF - (textHeight / 2);
    DL = textRender(DL, &v, &h, text, ptrFontBankGothicChars, ptrFontBankGothic, 0xFF, viGetY(), viGetX(), 0, 0);
    setTextOrientation(ROT_NORMAL);
    setTextSpacingInverted(FALSE);
    return DL;
}

/* The Port Options page's top tab. "RESET ALL" is longer than the tab labels
 * Rare used, so it falls back to "RESET" if the font measures it past the
 * tab's text area. */
static char *portResetAllTabText(void)
{
    static char *text = NULL;

    if (text == NULL)
    {
        s32 textWidth = 0;
        s32 textHeight = 0;

        setTextSpacingInverted(TRUE);
        //text is sideways so textHeight is its length along the tab
        textMeasure(&textWidth, &textHeight, "RESET ALL\n", ptrFontBankGothicChars, ptrFontBankGothic, 0);
        setTextSpacingInverted(FALSE);
        text = (textHeight <= STARTTAB_TEXT_BOTTOM - STARTTAB_TEXT_TOP) ? "RESET ALL\n" : "RESET\n";
    }
    return text;
}

void init_menu1B_portoptions(void)
{
    tab_next_selected = FALSE;
    tab_prev_selected = FALSE;
    tab_prev_highlight = FALSE;
    tab_start_highlight = FALSE;
    port_options_row_highlighted = -1;
    if (!port_options_keep_hub)
    {
        port_options_hub = -1;
    }
    port_options_keep_hub = FALSE;
    port_sheet_selected = FALSE;
    load_walletbond();
    fileUpdateBondInCurrentFolder();
}

void update_menu1B_portoptions(void)
{
    return;
}

void interface_menu1B_portoptions(void)
{
    viSetFovY(FOV_Y_F);
    viSetAspect(ASPECT_RATIO_SD);
    viSetZRange(100.0f, 10000.0f);
    viSetUseZBuf(FALSE);

    /* the Multiplayer folder's background, shared with the Options menu:
     * interface_menu0E_mpoptions' four switches, no Bond photo */
    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_PAPER, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_OHMSS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_CONFIDENTIAL2, 1);
    tab_prev_highlight = FALSE;
    tab_start_highlight = FALSE;
    port_options_row_highlighted = -1;

    if (frontCheckCursorOnPreviousTab())
    {
        tab_prev_highlight = TRUE;
        if (joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
        {
            tab_prev_selected = TRUE;
            sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, 0);
        }
    }
    else if (frontCheckCursorOnStartTab())
    {   /* the top tab: CREDITS */
        tab_start_highlight = TRUE;
        if (joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
        {
            port_sheet_kind = PORT_SHEET_CREDITS;
            port_sheet_selected = TRUE;
            sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE_SFX, 0);
        }
    }
    else
    {   /* one cursor band per row, the row nearest the cursor (FORK-140): a
         * band takes half of the space above its row's highlight box (y - 2,
         * 16 tall) and half of the space below, where it used to start at the
         * box's top and take all of the space below. Above the first row
         * still means the first, as the Files menu has it. */
        port_options_row_highlighted = portMenuRowNearest((s32) cursor_v_pos, PORT_OPTIONS_ROW_Y0 - 2, 16,
                                                          PORT_OPTIONS_ROW_PITCH, portOptionsRowCount());
        if (joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
        {
            const s32 kind = portOptionsRowKind(port_options_row_highlighted);

            if (port_options_hub < 0 && (kind == PORT_SHEET_GAMEPLAY || kind == PORT_SHEET_DISPLAY))
            {   /* a hub: the same screen, its pages numbered */
                port_options_hub = kind;
                if (frontCursorSnapAllowed())
                {
                    cursor_h_pos = 126.0f;
                    cursor_v_pos = (f32) (PORT_OPTIONS_ROW_Y0 + 6);
                }
            }
            else
            {
                port_sheet_kind = kind;
                port_sheet_selected = TRUE;
            }
            sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE_SFX, 0);
        }
    }

    if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
    {
        tab_prev_selected = TRUE;
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, 0);
    }
    frontUpdateControlStickPosition();

    if (port_sheet_selected)
    {
        frontChangeMenu(MENU_PORT_SHEET, FALSE);
        return;
    }
    if (tab_prev_selected && port_options_hub >= 0)
    {   /* out of a hub: back to the folder's rows, onto the hub's own */
        s32 r;

        for (r = 0; r < PORT_OPTIONS_ROWS && port_options_row_kind[r] != port_options_hub; r++)
        {
        }
        port_options_hub = -1;
        tab_prev_selected = FALSE;
        if (r < PORT_OPTIONS_ROWS && frontCursorSnapAllowed())
        {
            cursor_h_pos = 126.0f;
            cursor_v_pos = (f32) (PORT_OPTIONS_ROW_Y0 + r * PORT_OPTIONS_ROW_PITCH + 6);
        }
        return;
    }
    if (tab_prev_selected)
    {
        frontChangeMenu(MENU_FILE_SELECT, FALSE);
    }
}

Gfx *constructor_menu1B_portoptions(Gfx *DL)
{
    char *textstring;
    char number[4];
    s32 i;
    s32 x;
    s32 y;
    s32 y2;
    s32 x2;

    DL = viSetFillColor(DL,0,0,0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);

    for (i = 0; i < portOptionsRowCount(); i++)
    {   /* row i starts at the Files menu's first row (y 0xDC); band y-2 .. y+14 */
        s32 row_y = PORT_OPTIONS_ROW_Y0 + (i * PORT_OPTIONS_ROW_PITCH);

        sprintf(number, "%d.\n", i + 1);
        x = 0x96;
        y = row_y;
        DL = frontPrintText(DL, &x, &y, number, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);

        textstring = (char *) ((portOptionsRowKind(i) == PORT_SHEET_IS_FONTS)   ? "GET ENHANCED FONTS\n"
                             : (portOptionsRowKind(i) == PORT_SHEET_IS_HDTEX) ? "GET HD TEXTURES\n"
                                                                              : port_sheet_title[portOptionsRowKind(i)]);
        textMeasure(&x2, &y2, textstring, ptrFontZurichBoldChars, ptrFontZurichBold, 0);

        x = 0xAA;
        y = row_y;
        if (port_options_row_highlighted == i)
        {
            DL = microcode_constructor_related_to_menus(DL, 0x94, row_y - 2, y2 + 0xAF, row_y + 14, 0x32);
        }
        DL = frontPrintText(DL, &x, &y, textstring, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }

    DL = portAddTopTabText(DL, "CREDITS\n");
    DL = frontAddPreviousTabText(DL);
    DL = frontDrawCursor(DL);
    return DL;
}

//---- OPTION SHEETS (menu1C): the cheat page's sheet (TABS + BLANK + CLASSIFIED) ----
//
// port_sheet_kind picks the page. Option pages are driven by the port_options.c
// table (docs/port/ini-options-placement.md says which key went where).
//
// Layout: label at x 0x37, value at x 0xBE, first row at y 0x35, Rare's own
// cheat-page pitch (0x14) and thirteen rows a page (tighter spacing read as
// cramped). A page that would run past Rare's last line (y 293: thirteen rows
// plus APPLY) closes its pitch up instead. Longer pages turn over: NEXT (Rare's middle tab) goes a page on,
// PREVIOUS a page back, and PREVIOUS (or B) on the first page returns to the
// Options folder.
//
// Input: the cursor picks a row; A toggles a two-value row, steps a number, or
// opens the drop-down list for a row with more values; D-pad / C left-right and
// the wheel step any row. The list is the watch's drop-down redrawn for the
// paper: it hangs off the value column, shows as many entries as the sheet is
// tall (thirteen lines) and scrolls beyond that. Hovering highlights an entry,
// A picks, B closes without picking; it opens and closes with the watch's CRT
// switch-on animation, advanced on the 60 Hz menu field.
//
// DISPLAY has deferred rows: a pick only changes what the row shows (in red)
// until APPLY CHANGES is pressed. That row is pinned to the bottom slot of
// every DISPLAY page; turning a page keeps a pending pick, but leaving the
// sheet discards it, so nobody is stranded in a mode the monitor can't show.

#define PORT_SHEET_LABEL_X    0x37
#define PORT_SHEET_VALUE_X    0xBE
#define PORT_SHEET_TITLE_Y    0x21
#define PORT_SHEET_ROW_Y0     0x35
#define PORT_SHEET_ROW_PITCH  0x14  /* Rare's cheat page */
#define PORT_SHEET_PAGE_ROWS  13    /* Rare's cheat page shows twelve; VIDEO needs thirteen */
_Static_assert(PORT_WHATS_NEW_SHEET_ROWS == PORT_SHEET_PAGE_ROWS, "What's New lays its lines out in pages of this many rows (FORK-117)");
#ifdef GE_RETROACHIEVEMENTS
_Static_assert(PORT_RA_PAGES_SHEET_ROWS == PORT_SHEET_PAGE_ROWS, "the achievement list keeps an entry on one page of this many rows (FORK-136)");
/* A badge's side beside its entry, and where the entry's text starts. An
 * entry is two rows at least and rows are 20 apart, so a badge of 32 leaves
 * 8 between it and the next entry's: at 36 they were 4 apart, which the
 * owner saw as touching. */
#define PORT_SHEET_RA_BADGE 32
#define PORT_SHEET_RA_INDENT 40
#endif
/* Two-column sheets (Gameplay Options) have no APPLY row and no heading,
 * so each column also uses the heading's and APPLY's lines: 14 rows. */
#define PORT_SHEET_TWOCOL_ROWS 14
#define PORT_SHEET_TWOCOL_Y0   (PORT_SHEET_ROW_Y0 - PORT_SHEET_ROW_PITCH)
#define PORT_SHEET_APPLY_SLOT 13    /* the pinned APPLY CHANGES row, after the page's rows */
#define PORT_SHEET_SLOTS      14    /* slots 0..12 are rows, 13 is APPLY */
#define PORT_SHEET_LAST_Y     (PORT_SHEET_ROW_Y0 + 12 * PORT_SHEET_ROW_PITCH)   /* 293: Rare's last line; no row goes lower */
#define PORT_SHEET_LIST_LINES 13    /* a drop-down list's window: the slot lines from the first row to y 293 */
#ifdef GE_RETROACHIEVEMENTS
#define PORT_SHEET_ROWS_MAX   1024  /* FORK-136: the achievement list is a line a row (port_ra_menu.c lays out 960) */
#else
#define PORT_SHEET_ROWS_MAX   80  /* the CONTROL page carries the whole bind list */
#endif
#define PORT_SHEET_LIST_MAX   32    /* a row with more values than this steps instead of listing (mouse sensitivity: 100) */
#define PORT_SHEET_LIST_PAD   4
#define PORT_SHEET_COL_PENDING 0xA00000FF /* a picked-but-not-applied value, and APPLY while one waits */
#define PORT_SHEET_COL_DIM     0x70       /* an unavailable row */
#define PORT_SHEET_COL_NOTE    0xA0       /* a page's description, lighter than its rows (FORK-052) */
#define PORT_SHEET_COL_LIST_EDGE 0x000000C0
#define PORT_SHEET_COL_LIST_BG   0xEDE4C4FF /* opaque paper, so the rows under the list do not show through */
#define PORT_SHEET_COL_LIST_LIVE 0x00000032 /* the value in use: the folder's own highlight band */
#define PORT_SHEET_COL_LIST_HOT  0x000000A0 /* the entry under the cursor: white text on a dark band */
#define PORT_SHEET_ANIM_W 0.30f
#define PORT_SHEET_ANIM_H 0.22f
/* SETTING HELP ([display] setting_help): the highlighted row's line from
 * port_option_help.c, in the drop-down list's panel along the sheet's foot.
 * Two lines of the sheet's font, else three of the watch's small font. */
#define PORT_SHEET_HELP_X0     (PORT_SHEET_LABEL_X - PORT_SHEET_LIST_PAD - 1)
#define PORT_SHEET_HELP_X1     0x178   /* clear of the tabs (390) */
#define PORT_SHEET_HELP_Y0     0x124   /* rows on a page must end above this */
#define PORT_SHEET_HELP_Y1     0x147   /* the frontend picture ends at 330 */
#define PORT_SHEET_HELP_LINES  2
#define PORT_SHEET_HELP_PITCH  14
#define PORT_SHEET_HELP_SMALL_LINES 3
#define PORT_SHEET_HELP_SMALL_PITCH 10
#define PORT_SHEET_HELP_PITCH_MIN 16   /* rows never closer than this to make room */

extern s32 portOptFind(const char *key);
extern const char *portOptKey(s32 i);
extern s32 portOptIsToggle(s32 i);
extern const char *portOptLabel(s32 i);
extern const char *portOptValueText(s32 i);
extern s32 portOptValueCount(s32 i);
extern const char *portOptValueTextAt(s32 i, s32 idx);
extern s32 portOptValueIndex(s32 i);
extern s32 portOptValueIndexNear(s32 i, s32 dir);
extern s32 portOptGet(s32 i);
extern s32 portOptSetValue(s32 i, s32 v);
extern s32 portOptSetIndex(s32 i, s32 idx);
extern void portOptStep(s32 i, s32 dir);
extern s32 portOptIsRanged(s32 i);
extern void portOptSaveHold(s32 on);
extern s32 portOptAvailable(s32 i);
extern s32 portVideoResCount(void);
extern s32 portVideoResGet(s32 i, s32 *w, s32 *h);
extern s32 portVideoResCurrent(void);
extern s32 portVideoResLocked(void);
extern s32 portVideoResApply(s32 i);
extern f32 portTickDelta;              /* frametiming.c: this tick's true field delta (0.5 at tickhz 120) */
s32 portMenuLookActive(void);          /* below: the look stick is quick-scrolling an open list */
s32 portMenuLookSteps(void);
#ifdef GE_VIDEO
extern s32 portMouseWheelSteps(void);
#else
#define portMouseWheelSteps() 0
#endif

enum { SHROW_OPT, SHROW_RES, SHROW_XHAIR, SHROW_LAYOUT, SHROW_SAVELAYOUT, SHROW_DELLAYOUT,
       SHROW_MANAGELAYOUT, /* save / delete / cancel popup */
       SHROW_BINDDEV, SHROW_BINDMODE, SHROW_CTRLSTYLE, SHROW_BIND, SHROW_PLAYERPICK,
       SHROW_GOBINDS, SHROW_GOSHEET, SHROW_ABOUT,
       SHROW_DEVNAME, /* the device's name, on the line under Input Device - text, takes no input */
       SHROW_RESETBINDS, /* the rebind page's Reset to Default */
       SHROW_INFO,     /* FORK-052: a line of a download page's description - text, takes no input */
       SHROW_DLACT,    /* FORK-052: a download page's action; bind 0 = download / cancel / use, 1 = remove */
       SHROW_RESETPAGE, /* FORK-103: Reset This Page, or a Reset Settings row; bind = PORT_RESET_* */
       SHROW_COLBREAK /* two-column sheets: the rows after it start the right column (no row of its own) */ };

/* Rebinding from the Options menu, so a player can fix their bindings before
 * starting a mission (the watch was the only bind screen). Everything
 * underneath is shared with the watch (port_watchpages.c); only the arm state
 * is separate, since the two screens are never up at once. */
extern s32         portBindCount(s32 dev);
extern const char *portBindLabel(s32 dev, s32 i);
extern const char *portBindValueText(s32 dev, s32 i);
extern s32         portBindModeIsN64(s32 dev);
extern s32         portBindModeCanN64(s32 dev);
extern void        portBindModeToggle(s32 dev);
extern s32         portBindCaptureBegin(s32 dev, s32 i);
extern s32         portBindCaptureActive(void);
extern s32         portBindCapturingRow(s32 i);
extern s32         portBindCaptureTick(void);
extern void        portBindCaptureCancel(void);
extern s32         portBindUnbind(s32 dev, s32 i);
extern const char *portInputDeviceLabel(s32 dev);
extern s32         portInputDeviceIniKey(s32 dev, const char *name, char *buf, s32 len);
extern int         strncmp(const char *str1, const char *str2, size_t n); /* src/str.h */

/* Which device each player is being set up with (0 = keyboard and mouse), kept
 * per player so one player's pages never edit another's bindings. Seeded player
 * N -> device N where that device exists, and changed from the page's own
 * input-device row. */
static s32 port_sheet_bind_dev_p[4];
#define port_sheet_bind_dev (port_sheet_bind_dev_p[port_sheet_player])
/* 60Hz FIELDS of held B that unbind a row - g_GlobalTimerDelta is in fields,
 * not ticks, so this is about half a second however fast the game runs */
#define PORT_SHEET_UNBIND_FIELDS 30

/* The pad layout rows on the CONTROL sheet, front end for input_pc.c's layout
 * presets (docs/port/input-and-display.md). They act on the page's own device,
 * never a hard-coded player 1, and are hidden for device 0 (the keyboard has no
 * layout). */
#define PORT_SHEET_LAYOUT_DEV port_sheet_bind_dev
extern s32 portInputLayoutCount(void);
extern const char *portInputLayoutName(s32 i);
extern s32 portInputLayoutIsUser(s32 i);
extern s32 portInputLayoutApply(s32 dev, s32 i);
extern s32 portInputLayoutSaveCurrent(s32 dev, const char *name);
extern const char *portInputLayoutActive(s32 dev);
extern const char *portInputLayoutShown(s32 dev);   /* input_pc.c: picked, else the seeded one */
extern s32 portInputLayoutDelete(s32 i);
extern s32 portInputDeviceCount(void);

/* Crosshair colour: midas.ini crosshair_color is a string ("default" or RRGGBB),
 * so it gets its own row kind rather than a port_options.c entry; -1 is Rare's
 * red. There is no separate "red" entry, because tinting the sprite red
 * reproduces the ROM's own texels, making it identical to "default". */
static const s32 port_xhair_rgb[] = {
    -1, 0xFFFFFF, 0xFF8000, 0xFFFF00, 0x00FF00, 0x00FFFF, 0x0080FF, 0xA500FF, 0xFF00FF, 0x808080,
};
/* Purple (A500FF). The ini holds the hex, never the index,
 * so a colour can go anywhere in the list. */
static const char *const port_xhair_name[] = {
    "Default\n", "White\n", "Orange\n", "Yellow\n", "Green\n", "Cyan\n", "Blue\n", "Purple\n", "Magenta\n", "Grey\n",
};
#define PORT_XHAIR_COUNT ((s32)(sizeof(port_xhair_rgb) / sizeof(port_xhair_rgb[0])))

extern s32 portCrosshairColor(void);
extern s32 portVideoIniSetKey(const char *key, const char *value);
extern s32 portInputDeviceStyleGet(s32 dev);

/* THE SAME LIST FOR THE WATCH: port_watchpages.c's PWROW_XHAIR row reads and sets it
 * through these, so the folder and the watch cannot offer different colours
 * or write the key two ways. */
s32 portXhairCount(void)
{
    return PORT_XHAIR_COUNT;
}

const char *portXhairName(s32 i)
{
    return (i >= 0 && i < PORT_XHAIR_COUNT) ? port_xhair_name[i] : "Custom\n";
}

/** The list index of the colour in force; -1 = a hex the list has no name for. */
s32 portXhairIndex(void)
{
    const s32 rgb = portCrosshairColor();
    s32 i;

    if (rgb == 0xFF0000)
    {
        return 0;   /* an older ini's "red": the same texels as default */
    }
    for (i = 0; i < PORT_XHAIR_COUNT; i++)
    {
        if (port_xhair_rgb[i] == rgb)
        {
            return i;
        }
    }
    return -1;
}

/** Apply list entry `i` - live, through the ini setter (video.c recolours the sprite). */
void portXhairApply(s32 i)
{
    char hex[12];

    if (i < 0 || i >= PORT_XHAIR_COUNT)
    {
        return;
    }
    if (port_xhair_rgb[i] < 0)
    {
        portVideoIniSetKey("crosshair_color", "default");
    }
    else
    {
        sprintf(hex, "%06X", (unsigned) port_xhair_rgb[i]);
        portVideoIniSetKey("crosshair_color", hex);
    }
}
extern void portInputDeviceStyleSet(s32 dev, s32 style);
/* `label` overrides the option table's own row text on this sheet only - the
 * watch shares that table and keeps its wording (NULL = the table's).
 * `page` is what a SHROW_GOSHEET row opens; the other kinds leave it 0. */
struct PortSheetRow { s32 kind; const char *key; const char *label; s32 page; };

/* which keys live on which page - docs/port/ini-options-placement.md */

/* GAMEPLAY's two pages. Six rows (look up/down, auto-aim, aim control, look
 * ahead, sight on screen, ammo on screen) are Rare's per-save options, made
 * global midas.ini keys (video.c s_CfgPlayerOpt) laid over the save by options.c
 * portPlayerOptsApply, since this folder is reached before any save is picked. */
static const struct PortSheetRow port_sheet_rows_general[] = {
    /* GENERAL SETTINGS = the watch's own rows, minus the ones the CONTROL and
     * DISPLAY menus already carry. Sight and ammo on
     * screen are on HUD. */
    { SHROW_OPT, "look_updown" }, { SHROW_OPT, "auto_aim" }, { SHROW_OPT, "aim_control" },
    { SHROW_OPT, "look_ahead" },
    /* the view's three, moved here from HUD */
    { SHROW_OPT, "aim_lock" }, { SHROW_OPT, "scope_steady" }, { SHROW_OPT, "head_roll" },
};
/* PORT OPTIONS: the port's own gameplay switches. p1 ends
 * match is ini-only (default on); play as ssf character is ini-only. */
static const struct PortSheetRow port_sheet_rows_portopts[] = {
    { SHROW_OPT, "unlock_all" },   /* first */
    { SHROW_OPT, "fix_shootthrough" }, { SHROW_OPT, "distance_fading" },
    { SHROW_OPT, "true_enemy_rockets" },
    { SHROW_OPT, "unlimited_explosions" },   /* default ON */
    { SHROW_OPT, "watch_static" },           /* the watch's fuzz, default ON (vanilla) */
    { SHROW_OPT, "fast_pause" },             /* the watch at Rare's top speed, default OFF */
#ifndef GE_TVOS   /* TV-004: an Apple TV has no mouse player (portMouseBlocksAutoAim) */
    { SHROW_OPT, "mouse_auto_aim" },         /* off: no Auto-Aim on the mouse, above every other Auto-Aim setting */
#endif
    { SHROW_OPT, "high_lod", "High Detail Models\n" },   /* moved from GRAPHICS */
    { SHROW_OPT, "random_blood" },    /* off: no random blood colours. Needs Paintball Cheat*/
    { SHROW_OPT, "setting_help" },   /* the help box under the folder sheets, default ON */
};
static const struct PortSheetRow port_sheet_rows_hud[] = {
    { SHROW_OPT, "sight_on_screen" }, { SHROW_OPT, "always_crosshair" },
    { SHROW_XHAIR, NULL },   /* under Always Crosshair */
    { SHROW_OPT, "ammo_on_screen" }, { SHROW_OPT, "mission_timer" },
    /* center mission timer goes here - no such option exists yet */
    { SHROW_OPT, "pause_pillars" },
    /* aim lock, stamina sway and steady scope moved to General Settings */
    /* the watch's last two (the HUD and Health options), here too */
    { SHROW_OPT, "hud_wide" }, { SHROW_OPT, "health_wide" },
    { SHROW_OPT, "hud_scale" },   /* the HUD on a 640x480 canvas */
    { SHROW_OPT, "show_fps" },   /* the corner counter (bondview2.c portDrawFpsCounter) */
    { SHROW_OPT, "armor_hud" },   /* the arcs on a body armour pickup */
};
/* MULTIPLAYER OPTIONS: settings kept separate from single player; every key is
 * multiplayer's own copy (mp_*, video.c), and the solo keys of the same name
 * are never read with two or more players (the first two split Rare's four-way
 * "Aim" row). */
static const struct PortSheetRow port_sheet_rows_mpopts[] = {
    { SHROW_OPT, "mp_sight_on_screen" }, { SHROW_OPT, "mp_no_auto_aim" }, { SHROW_OPT, "mp_aim_lock" },
    /* each player's name in the corner of their own viewport (gunfire.c) */
    { SHROW_OPT, "mp_show_names" },
    /* multiplayer's own copies of two solo options */
    { SHROW_OPT, "mp_always_crosshair" }, { SHROW_OPT, "mp_fix_shootthrough" },
    /* match rules */
    { SHROW_OPT, "mp_spawn_weapon" }, { SHROW_OPT, "mp_random_spawns" }, { SHROW_OPT, "mp_head_roll" },
    { SHROW_OPT, "mp_unlimited_explosions" }, { SHROW_OPT, "mp_ltk_health" }, { SHROW_OPT, "mp_no_armor" },
    /* MP's own HUD Layout (the watch's "hud" row is solo's) */
    { SHROW_OPT, "mp_hud_wide" },
    /* a centred 4:3 with black side bars, any window (video.c portPillarboxFrame) */
    { SHROW_OPT, "mp_pillarbox" },
    /* ...and its own cheats, unlocked from the start, never solo (lv.c), in
     * the RIGHT column */
    { SHROW_COLBREAK, NULL },
    /* the left column is full: team damage heads the right one */
    { SHROW_OPT, "mp_friendly_fire" },
    { SHROW_OPT, "mp_invisibility" }, { SHROW_OPT, "mp_dk_mode" }, { SHROW_OPT, "mp_tiny_players" },
    { SHROW_OPT, "mp_paintball" }, { SHROW_OPT, "mp_no_radar" }, { SHROW_OPT, "mp_turbo_mode" },
    { SHROW_OPT, "mp_unlimited_ammo" },   /* MP-only unlimited ammo */
};
/* THE PLAYER PAGE: input device and rebind first, then
 * everything else. The bind list itself is a page further in. */
static const struct PortSheetRow port_sheet_rows_player[] = {
    /* The player's pages: device, rebind page, then that device's own page
     * (Mouse and Keyboard for device 0, Controller for a pad). Input mode,
     * control style and layout rows live on the rebind page. */
    { SHROW_BINDDEV, NULL },
    /* the input device name on its own line below "Input", truncated to fit */
    { SHROW_DEVNAME, NULL },
    { SHROW_GOBINDS, NULL },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_MOUSEKB },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_PAD },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_CTLGENERAL },
};
/* The player's control pages; a row may appear on two pages (the sensitivities
 * repeat on AIMING), and it is the same option either way. There is no
 * "controller sensitivity x / y": Look-stick rates are constants in bondview2.c
 * (PORT_PADLOOK_YAW_DEG_PER_SEC), stick_scale multiplies both sticks, and the
 * Look stick's own Look and ADS Sensitivity are Iron Sights rows (FORK-126). */
static const struct PortSheetRow port_sheet_rows_mousekb[] = {
    /* mouse_mode retired (direct only) */
    { SHROW_OPT, "mouse" }, { SHROW_OPT, "smart_mouse_lock" },
    /* a deliberate gap here */
    { SHROW_OPT, "mouse_sens_x" }, { SHROW_OPT, "mouse_sens_y" }, { SHROW_OPT, "mouse_sens_aim" },
    /* not on his list; it is the keyboard-and-mouse's relationship to the
     * pad, so it waits here */
    { SHROW_OPT, "p1_hybrid" },
    /* aim inversion: General Settings' own look_updown row, here too (murkantor/Project-Midas#35) */
    { SHROW_OPT, "look_updown" },
};
static const struct PortSheetRow port_sheet_rows_pad[] = {
    /* twin_stick and right_stick_c removed - see port_options.c */
    { SHROW_OPT, "deadzone" }, { SHROW_OPT, "deadzone_look" },
    { SHROW_OPT, "trigger_threshold" },
    /* controller sensitivity x, controller sensitivity y go here */
    /* not on his list: the rest of the old pad rows */
    { SHROW_OPT, "stick_scale" }, { SHROW_OPT, "rumble" },
    { SHROW_OPT, "pad1_gadget_switch" },   /* swap sticks: ini-only */
    { SHROW_OPT, "pad1_lr_classic" },      /* L+R held = Classic Mode (N64 pads) */
    { SHROW_OPT, "smart_mouse_lock" },     /* every device's page: the pointer is
                                            * released outside missions whatever you
                                            * play with */
};
static const struct PortSheetRow port_sheet_rows_ctlgeneral[] = {
    { SHROW_OPT, "detonate_use_reload" },   /* always_walk removed (Walk is a bind) */
    { SHROW_OPT, "shoot_next_prev" },
    { SHROW_OPT, "no_aim_crouch" },          /* aim + down does not crouch (bondview2.c) */
    { SHROW_OPT, "background_input" },       /* pads work while the window is unfocused */
};
/* IRON SIGHTS: the settings this fork adds, kept off upstream's pages so they
 * are easy to tell apart and upstream merges stay small. A new fork setting
 * goes in the subsection that fits it, on the watch too (port_watchpages.c);
 * scripts/port/test_settings_placement.py checks both. */
static const struct PortSheetRow port_sheet_rows_ironsights[] = {
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_AIM },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_FEEDBACK },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_ENEMIES },   /* FORK-081 */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_CHALLENGES },   /* FORK-141 */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_HUD },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_SYSTEM },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_GRAPHICS },   /* FORK-082 */
};
#ifdef GE_RETROACHIEVEMENTS
/* ACHIEVEMENTS (FORK-136, RA-004): the two pages, then what is shown and
 * heard as achievements are earned. The Options folder's row after IRON
 * SIGHTS opens it (portOptionsExtraRows), not the Iron Sights page. */
static const struct PortSheetRow port_sheet_rows_is_achievements[] = {
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_RA_ACCOUNT },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_RA_LIST },
    { SHROW_OPT, "achievement_popups" },
    { SHROW_OPT, "achievement_marks" },
    { SHROW_OPT, "achievement_sound" },
#ifndef GE_TVOS
    /* an About row numbered 1: the game's page on RetroAchievements' site,
     * in the system's browser (port_ra_menu.h). An Apple TV has none. */
    { SHROW_ABOUT, NULL, "View on RetroAchievements\n", 1 },
#endif
};
#endif
/* FORK-082: Tone Mapping, HDR Output (Windows), Baked Lighting, and whether
 * they reach the first-person gun and hands (port_graphics.h) */
static const struct PortSheetRow port_sheet_rows_is_graphics[] = {
    { SHROW_OPT, "graphics_look" },
    { SHROW_OPT, "tone_mapping" },
    { SHROW_OPT, "tone_brightness" },
    { SHROW_OPT, "tone_contrast" },
    { SHROW_OPT, "tone_intensity" },
    { SHROW_OPT, "vibrance" },
    { SHROW_OPT, "tone_clarity" },
    { SHROW_OPT, "tone_sharpen" },
    { SHROW_OPT, "tone_glow" },
    { SHROW_OPT, "tone_saturation" },
    { SHROW_OPT, "tone_temperature" },
    { SHROW_OPT, "tone_split" },
    { SHROW_OPT, "tone_split_colours" },
    { SHROW_OPT, "tone_fade" },
    { SHROW_OPT, "tone_vignette" },
    { SHROW_OPT, "tone_grain" },
    { SHROW_OPT, "tone_auto_exposure" },
    { SHROW_OPT, "tone_adapt_speed" },
#if PORT_HDR_OUTPUT_AVAILABLE
    { SHROW_OPT, "hdr_output" },
#endif
#if PORT_HDR_NITS_AVAILABLE
    { SHROW_OPT, "hdr_peak" },
    { SHROW_OPT, "hdr_paper_white" },
#endif
#if PORT_HDR_BRIGHTNESS_AVAILABLE
    { SHROW_OPT, "hdr_brightness" },
#endif
    { SHROW_OPT, "baked_lighting" },
    { SHROW_OPT, "baked_lighting_strength" },
    { SHROW_OPT, "graphics_viewmodel" },
};
static const struct PortSheetRow port_sheet_rows_is_aim[] = {
    { SHROW_OPT, "aim_mode" },
    { SHROW_OPT, "dual_ads" },                /* FORK-108: ADS with a gun in each hand */
    { SHROW_OPT, "knife_ads" },
    { SHROW_OPT, "hip_arms" },                /* FORK-075: long-gun arms at the hip */
    { SHROW_OPT, "ads_spread" }, { SHROW_OPT, "weapon_kick" }, { SHROW_OPT, "ads_recoil" },
    { SHROW_OPT, "stick_scale_look" },        /* FORK-126: the Look stick alone */
    { SHROW_OPT, "stick_scale_ads" },         /* FORK-126: the Look stick while aiming */
    { SHROW_OPT, "ads_aim_assist" },          /* FORK-109: raising the sights turns to an enemy */
    { SHROW_OPT, "show_aim_assist_cone" },    /* FORK-109: draws that assist's cone and target */
    { SHROW_OPT, "reload_speed" },            /* FORK-071 */
    { SHROW_OPT, "leaning" },                 /* FORK-073: Lean Left / Right controls */
    { SHROW_OPT, "lean_tilt" },               /* FORK-073: camera roll with the lean */
    { SHROW_OPT, "allow_noclip" },            /* FORK-072: the Noclip bind flies */
    { SHROW_OPT, "noclip_view" },             /* FORK-072: draw distance while flying */
    { SHROW_OPT, "sprint" },
    { SHROW_OPT, "ludicrous_sprint" },
    { SHROW_OPT, "sprint_fov" },              /* FORK-006: the view widens while sprinting */
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    { SHROW_OPT, "touch_double_tap_fire" },   /* FORK-079: a second tap on the look area fires */
#endif
};
static const struct PortSheetRow port_sheet_rows_is_feedback[] = {
    { SHROW_OPT, "hit_markers" }, { SHROW_OPT, "kill_markers" }, /* FORK-106 */
    { SHROW_OPT, "hit_sounds" }, { SHROW_OPT, "damage_indicators" },
    { SHROW_OPT, "debrief_hit_map" }, { SHROW_OPT, "tracer_strength" }, /* FORK-062 */
    { SHROW_OPT, "shotgun_tracers" }, { SHROW_OPT, "decorative_pellets" }, /* FORK-063 */
    { SHROW_OPT, "explosive_rounds" }, { SHROW_OPT, "explosive_rounds_guards" }, /* FORK-078 */
    { SHROW_OPT, "snow_impacts" },            /* FORK-144: Visual Snow Impacts */
    { SHROW_OPT, "adaptive_triggers" }, { SHROW_OPT, "trigger_break" }, /* FORK-127 */
    { SHROW_OPT, "trigger_rattle" }, { SHROW_OPT, "reload_feel" },
};
/* CHALLENGES (FORK-141): settings that make a mission harder or easier in
 * ways the difficulty does not: issue 16's suggestions. Ammo Capacity, Ammo
 * Pickups and Knockback moved here from Aiming and Movement, keys unchanged. */
static const struct PortSheetRow port_sheet_rows_is_challenges[] = {
    { SHROW_OPT, "ammo_capacity" },           /* FORK-099: how much ammo you carry */
    { SHROW_OPT, "ammo_pickups" },            /* FORK-135: how much ammo each pickup gives */
    { SHROW_OPT, "knockback" },               /* FORK-137: how far a hit pushes you */
    { SHROW_OPT, "damage_cooldown" },         /* FORK-143: how long a hit protects you from the next */
    { SHROW_OPT, "indestructible_props" },    /* FORK-141: crates and clutter that do not break */
};
/* ENEMIES (FORK-081): the guards' side. Reinforcements and Headshots Only
 * (FORK-083) are also on each mission's difficulty page
 * (port_reinforcements_menu.c, port_headshots_menu.c). */
static const struct PortSheetRow port_sheet_rows_is_enemies[] = {
    { SHROW_OPT, "reinforcements" },
    { SHROW_OPT, "headshots_only" }, { SHROW_OPT, "headshots_only_melee" },   /* FORK-083 */
    { SHROW_OPT, "enemy_boxes" }, { SHROW_OPT, "enemy_xray" },                /* FORK-110: the wallhack */
    { SHROW_OPT, "dead_bodies_kept" }, { SHROW_OPT, "dead_bodies_shootable" }, /* FORK-114 */
};
static const struct PortSheetRow port_sheet_rows_is_hud[] = {
    { SHROW_OPT, "always_crosshair_size" },   /* sizes HUD's Always Crosshair */
    { SHROW_OPT, "always_crosshair_weight" }, /* FORK-010: its lines' thickness */
    { SHROW_OPT, "ads_crosshair" },           /* FORK-060: that crosshair in ADS too */
    { SHROW_OPT, "projectile_arc" },          /* FORK-069: grenade and tank shell paths */
    { SHROW_OPT, "arc_crosshair" },           /* FORK-069: the always-on crosshair at the impact */
    { SHROW_OPT, "reticle_weight" },          /* FORK-010: the red reticle's stroke, then its arms' ends */
    { SHROW_OPT, "reticle_inner_ends" }, { SHROW_OPT, "reticle_outer_ends" },
    { SHROW_OPT, "reticle_shading" },         /* FORK-010: lit from above, as the original image */
    { SHROW_OPT, "sprint_indicator" },        /* FORK-006: chevrons while sprinting */
    { SHROW_OPT, "weapon_hud" }, { SHROW_OPT, "weapon_hud_icons" },
    { SHROW_OPT, "always_health" },
    { SHROW_OPT, "number_format" },           /* FORK-100: the ammo counters' digit groups */
    { SHROW_OPT, "objective_notifications" },
    { SHROW_OPT, "mission_status_mark" },     /* FORK-147: a check or a cross at the top right */
#if !defined(__EMSCRIPTEN__) && !defined(GE_XBOX)
    { SHROW_OPT, "mission_hints" },
#endif
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    { SHROW_OPT, "touch_controls_opacity" },  /* FORK-080: the gameplay touch controls at rest */
    { SHROW_OPT, "touch_hide_with_controller" }, /* FORK-125: a controller press hides them */
#endif
};
static const struct PortSheetRow port_sheet_rows_is_system[] = {
    { SHROW_ABOUT, NULL, "About / Build Info\n" },
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_RESET },   /* FORK-103 */
#ifdef GE_UPDATER
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_UPDATES },   /* FORK-095 */
#endif
    { SHROW_OPT, "font_style" },    /* FORK-051: applies live */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_FONTS },
    { SHROW_OPT, "text_antialiasing" },  /* FORK-052: Enhanced text through mips */
    { SHROW_OPT, "shiny_weapons" },      /* FORK-058: Richer Reflections */
    { SHROW_OPT, "gun_glint" },          /* FORK-058: Gun Glint */
    { SHROW_OPT, "glass_reflections" },  /* FORK-066: Glass Reflections */
    { SHROW_OPT, "fog" },                /* FORK-074: the level's distance fog */
#if !defined(__EMSCRIPTEN__) && !defined(GE_XBOX)
    { SHROW_OPT, "texture_pack" },  /* FORK-053: an HD pack, downloaded or copied in */
    { SHROW_OPT, "close_hd_matches" },  /* FORK-053: the pack's rough palette matches */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_HDTEX },
#ifndef GE_TVOS   /* TV-003: nothing can put a folder of files on an Apple TV */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_CUSTOMTEX },   /* how to add one's own pack */
#endif
#endif
#if defined(_WIN32) || defined(MIDAS_POSIX_CRASH)
    { SHROW_OPT, "crash_reporting" },
#endif
    { SHROW_OPT, "show_debug_pos" },     /* FORK-084: room, x/y/z and heading */
    { SHROW_OPT, "skip_intro" },         /* FORK-121: the launch goes from the legal screen to the file select */
    { SHROW_GOSHEET, NULL, NULL, PORT_SHEET_IS_WHATSNEW },   /* FORK-117: the page's last row */
};
#ifdef GE_UPDATER
/* UPDATES (FORK-095): the mode, then portUpdatesPage's text and buttons */
static const struct PortSheetRow port_sheet_rows_is_updates[] = {
    { SHROW_OPT, "mode" },
};
#endif
/* AIMING page removed: every row on it was a repeat of the
 * Mouse and Keyboard or Controller page. */
/* THE TWO PICKERS: each folder row that is a submenu, and its pages top to
 * bottom. A SHROW_GOSHEET row carries the page it opens in port_sheet_row_bind. */
static const s32 port_sheet_gameplay_pages[] = { PORT_SHEET_GENERAL, PORT_SHEET_HUD, PORT_SHEET_PORTOPTS };
static const s32 port_sheet_display_pages[] = { PORT_SHEET_VIDEO, PORT_SHEET_AUDIO, PORT_SHEET_CLASSIC };

/* GET ENHANCED FONTS (FORK-052) and GET HD TEXTURES (FORK-053): folder rows
 * after the four, each opening its download page, while this build can
 * download the files and they are not all installed. ACHIEVEMENTS (FORK-136)
 * comes before them in a build that has it, so its row keeps its place and
 * number as the other two come and go. Fills pages; returns how many. */
static s32 portOptionsExtraRows(s32 pages[PORT_OPTIONS_EXTRA_MAX])
{
    const int fonts = portEnhancedFontsState();
    s32 n = 0;

#ifdef GE_RETROACHIEVEMENTS
    pages[n++] = PORT_SHEET_IS_ACHIEVEMENTS;
#endif
    if (fonts != PORT_EFONTS_INSTALLED && fonts != PORT_EFONTS_UNSUPPORTED)
    {
        pages[n++] = PORT_SHEET_IS_FONTS;
    }
#if !defined(__EMSCRIPTEN__) && !defined(GE_XBOX)
    if (portHdTexturesOffered())
    {
        pages[n++] = PORT_SHEET_IS_HDTEX;
    }
#endif
    return n;
}

/* The download page a sheet shows, or NULL for any other sheet. */
static const struct PortDownloadPage *portSheetDownloadPage(s32 kind)
{
    return (kind == PORT_SHEET_IS_FONTS) ? &portEnhancedFontsPage
         : (kind == PORT_SHEET_IS_HDTEX) ? &portHdTexturesPage
         : (kind == PORT_SHEET_IS_WHATSNEW) ? &portWhatsNewPage   /* FORK-117: text, and Full List on GitHub */
#ifdef GE_RETROACHIEVEMENTS
         : (kind == PORT_SHEET_IS_RA_ACCOUNT) ? &portRaAccountPage   /* FORK-136: the state, Log In, Log Out */
         : (kind == PORT_SHEET_IS_RA_LIST) ? &portRaListPage         /* FORK-136: the index's sentence */
         : (kind == PORT_SHEET_IS_RA_GROUP) ? &portRaGroupPage       /* FORK-136: a group's achievements, text only */
#endif
#ifdef GE_UPDATER
         : (kind == PORT_SHEET_IS_UPDATES) ? &portUpdatesPage   /* FORK-095 */
#endif
#if !defined(__EMSCRIPTEN__) && !defined(GE_XBOX)
         : (kind == PORT_SHEET_IS_CUSTOMTEX) ? &portCustomTexturesPage
#endif
         : NULL;
}

/** The Options folder screen's rows: its own three, or a hub's pages. */
static s32 portOptionsRowCount(void)
{
    if (port_options_hub == PORT_SHEET_GAMEPLAY)
    {
        return (s32) (sizeof(port_sheet_gameplay_pages) / sizeof(port_sheet_gameplay_pages[0]));
    }
    if (port_options_hub == PORT_SHEET_DISPLAY)
    {
        return (s32) (sizeof(port_sheet_display_pages) / sizeof(port_sheet_display_pages[0]));
    }
    {
        s32 pages[PORT_OPTIONS_EXTRA_MAX];

        return PORT_OPTIONS_ROWS + portOptionsExtraRows(pages);
    }
}

static s32 portOptionsRowKind(s32 r)
{
    if (port_options_hub == PORT_SHEET_GAMEPLAY)
    {
        return port_sheet_gameplay_pages[r];
    }
    if (port_options_hub == PORT_SHEET_DISPLAY)
    {
        return port_sheet_display_pages[r];
    }
    if (r < PORT_OPTIONS_ROWS)
    {
        return port_options_row_kind[r];
    }
    {
        s32 pages[PORT_OPTIONS_EXTRA_MAX];
        const s32 n = portOptionsExtraRows(pages);

        return (r - PORT_OPTIONS_ROWS < n) ? pages[r - PORT_OPTIONS_ROWS] : PORT_SHEET_IS_FONTS;
    }
}

/** A picker row's text: the page's name in the sheets' lowercase. */
static const char *portSheetPageLabel(s32 kind)
{
#ifdef GE_RETROACHIEVEMENTS
    if (kind >= PORT_SHEET_COUNT)
    {   /* FORK-136: a row of the achievement list's index, "Dam, 2 of 7" */
        return portRaMenuGroupLabel(kind - PORT_SHEET_COUNT);
    }
#endif
    switch (kind)
    {
        case PORT_SHEET_GENERAL:  return "General Settings\n";
        case PORT_SHEET_HUD:      return "HUD\n";
        case PORT_SHEET_PORTOPTS: return "Port Options\n";
        case PORT_SHEET_VIDEO:    return "Video\n";
        case PORT_SHEET_AUDIO:    return "Audio\n";
        case PORT_SHEET_CLASSIC:  return "Classic\n";
        case PORT_SHEET_IRONSIGHTS:  return "Iron Sights\n";
        case PORT_SHEET_IS_AIM:      return "Aiming and Movement\n";
        case PORT_SHEET_IS_FEEDBACK: return "Combat Feedback\n";
        case PORT_SHEET_IS_ENEMIES:  return "Enemies\n";
        case PORT_SHEET_IS_CHALLENGES: return "Challenges\n";   /* FORK-141 */
        case PORT_SHEET_IS_HUD:      return "HUD Additions\n";
        case PORT_SHEET_IS_SYSTEM:   return "System\n";
        case PORT_SHEET_IS_FONTS:    return "Enhanced Fonts\n";
        case PORT_SHEET_IS_HDTEX:    return "HD Textures\n";
        case PORT_SHEET_IS_CUSTOMTEX: return "Custom Texture Packs\n";
        case PORT_SHEET_IS_GRAPHICS: return "Graphics\n";   /* FORK-082 */
        case PORT_SHEET_IS_UPDATES:  return "Updates\n";    /* FORK-095 */
        case PORT_SHEET_IS_RESET:    return "Reset Settings\n";   /* FORK-103 */
        case PORT_SHEET_IS_WHATSNEW: return "What's New\n";       /* FORK-117 */
        case PORT_SHEET_IS_ACHIEVEMENTS: return "Achievements\n";  /* FORK-136 */
        case PORT_SHEET_IS_RA_ACCOUNT:   return "Account\n";
        case PORT_SHEET_IS_RA_LIST:      return "Achievement List\n";
        case PORT_SHEET_GRAPHICS: return "Graphics\n";
        case PORT_SHEET_MOUSEKB:    return "Mouse and Keyboard\n";
        case PORT_SHEET_PAD:        return "Controller\n";
        case PORT_SHEET_CTLGENERAL: return "General Control Options\n";
    }
    return "?\n";
}

/* VIDEO / AUDIO / GRAPHICS rows. Requested rows with no option behind them yet
 * (folder music, MP death music, crosshair style / sway, explosion shake) are
 * left out rather than added as dead rows, and go in at the marked positions
 * once they exist. */
static const struct PortSheetRow port_sheet_rows_video[] = {
    /* the whole sheet is DEFERRED to APPLY CHANGES (portSheetDeferred).
     * widescreen, msaa, classic mode (n64_aa), mipmaps and 2d filtering moved
     * here from GRAPHICS. */
#ifndef GE_TVOS   /* TV-003: the TV sets the mode and the size */
    { SHROW_OPT, "fullscreen" }, { SHROW_RES, NULL },
#endif
    { SHROW_OPT, "vsync" },
    { SHROW_OPT, "widescreen" },
    /* CLASSIC MODE SITS OVER WHAT IT FORCES: every row below
     * it is one of port_options.c's classic keys, greyed while it is on
     * (portSheetRowDisabled). A row that classic mode does not own goes ABOVE. */
    { SHROW_OPT, "n64_aa", "Classic Mode\n" },
    /* FIELD OF VIEW above 3D resolution. Not a classic key, so Classic
     * Mode leaves it live (portSheetRowDisabled goes by key) */
    { SHROW_OPT, "hfov_wide" },
    { SHROW_OPT, "weapon_fov" },   /* beside Field of View; not a classic key */
    { SHROW_OPT, "low_res" },
    { SHROW_OPT, "filtering" }, { SHROW_OPT, "anisotropy" }, { SHROW_OPT, "msaa" },
    { SHROW_OPT, "filter_2d" },   /* no Mipmaps row: part of Classic Mode */
    { SHROW_OPT, "maxfps" },   /* show_fps: on HUD */
};
/* CLASSIC: one On/Off per part of Classic Mode, live (not deferred). A part
 * switched off is left at the player's own setting while Classic Mode is on,
 * and its VIDEO row stays editable (port_options.c portClassicOwns). */
static const struct PortSheetRow port_sheet_rows_classic[] = {
    { SHROW_OPT, "classic_res" }, { SHROW_OPT, "classic_filter" }, { SHROW_OPT, "classic_aniso" },
    { SHROW_OPT, "classic_pacing" }, { SHROW_OPT, "classic_msaa" }, { SHROW_OPT, "classic_mipmaps" },
    { SHROW_OPT, "classic_filter2d" }, { SHROW_OPT, "classic_pillars" }, { SHROW_OPT, "classic_hitches" },
    { SHROW_OPT, "classic_n64aa" }, { SHROW_OPT, "classic_composite" },
};
static const struct PortSheetRow port_sheet_rows_audio[] = {
    { SHROW_OPT, "music_volume", "Music\n" },
    /* folder music goes here */
    { SHROW_OPT, "sfx_volume", "FX\n" },
    /* disable mp death music goes here */
    /* not one of the requested rows, but it is audio, so it lives here */
    { SHROW_OPT, "stereo_pan" },
#ifndef GE_TVOS   /* TV-003: a tvOS app away from the screen is paused (port_tvos.m) */
    { SHROW_OPT, "mute_unfocused" },   /* silence while the window has no focus */
#endif
};
static const struct PortSheetRow port_sheet_rows_graphics[] = {
    /* EMPTY: FOV went to VIDEO, High Detail Models to PORT
     * OPTIONS; the page is off AUDIO VISUAL's list until it has rows */
    /* swap crosshair style, crosshair sway, explosion shake go here (gun fov is on VIDEO, beside FOV) */
    /* shadow_alpha: ini-only */
};

static s32 port_sheet_rows;                          /* rows on the current sheet (0 = a placeholder page) */
static s32 port_sheet_row_kind[PORT_SHEET_ROWS_MAX];
static s32 port_sheet_row_opt[PORT_SHEET_ROWS_MAX];  /* port_options.c index, -1 for RES */
static const char *port_sheet_row_label[PORT_SHEET_ROWS_MAX]; /* this sheet's own wording, NULL = the table's */
static s32 port_sheet_has_apply;                     /* DISPLAY: the pinned APPLY CHANGES slot */
static s32 port_sheet_page;                          /* 0-based */
static s32 port_sheet_pages;
#ifdef GE_RETROACHIEVEMENTS
static unsigned port_ra_list_serial;                 /* FORK-136: the achievement list's layout the rows were built for */
#endif
static s32 port_sheet_highlighted = -1;              /* the SLOT under the cursor, -1 = none */
static s32 port_sheet_opt_fullscreen = -1;           /* the display-mode row's option index */
static s32 portSheetResLocked(void);   /* below: the Resolution lock as the sheet shows the mode */
/* Every row on the Video sheet is deferred: a pick is stored per row as an
 * index into its value list, drawn red, and applied by APPLY CHANGES (-1 = no
 * pick). */
static s32 port_sheet_pending[PORT_SHEET_ROWS_MAX];
/* resolution candidate, kept as a SIZE: video.c rebuilds its list when
 * the window moves, so an index picked earlier could name another mode by
 * APPLY. 0 = no pick. */
static s32 port_sheet_pending_resw;
static s32 port_sheet_pending_resh;

/** Where the picked size sits in the list NOW; -1 = no pick, or it is gone. */
static s32 portSheetPendingResIdx(void)
{
    s32 i, w, h;

    for (i = 0; port_sheet_pending_resw > 0 && i < portVideoResCount(); i++)
    {
        if (portVideoResGet(i, &w, &h) && w == port_sheet_pending_resw && h == port_sheet_pending_resh)
        {
            return i;
        }
    }
    return -1;
}

static void portSheetPendingClear(void)
{
    s32 r;

    for (r = 0; r < PORT_SHEET_ROWS_MAX; r++)
    {
        port_sheet_pending[r] = -1;
    }
    port_sheet_pending_resw = 0;
    port_sheet_pending_resh = 0;
}
/* the list */
static s32 port_sheet_list_row = -1;                 /* ROW whose list is up, -1 = none */
static s32 port_sheet_list_slot;                     /* its slot on the page */
static s32 port_sheet_list_idx;                      /* the entry under the highlight */
static s32 port_sheet_list_scroll;                   /* first visible entry */
static s32 port_sheet_list_top;                      /* screen y of the first visible entry, fixed at open */
static s32 port_sheet_list_vis;                      /* entries shown at once */
static f32 port_sheet_list_anim;                     /* 0..2: line, then open */
static s32 port_sheet_list_closing;

/* Two-column sheets lay out toggles like Rare's cheat page: slots 0..11 down
 * the left, 12..23 in a second column at x 0xDC, 24 rows a page, no APPLY slot.
 * Values are right-aligned to their column's edge because the port's labels run
 * longer than Rare's cheat names. */
static s32 port_sheet_twocol;
static s32 port_sheet_twocol_split = 12; /* rows in the left column (an SHROW_COLBREAK sets it) */
/* measured on the capture: the longest left label ("Shoot-Through Fix") ends
 * at x 174, the longest right one ("Spawn with Weapon") at 352, OFF is 26 wide */
/* The long labels go in the left column and the cheats in the right, so the
 * column split sits further right, and the whole block is shifted 5 units left. */
#define PORT_SHEET_TWOCOL_SHIFT  5
#define PORT_SHEET_COL1_LABEL_X  (PORT_SHEET_LABEL_X - PORT_SHEET_TWOCOL_SHIFT)
#define PORT_SHEET_COL2_LABEL_X  0xF0   /* 8 past the left column's values */
#define PORT_SHEET_COL1_VALUE_R  0xE8   /* right edge of a left-column value */
#define PORT_SHEET_COL2_VALUE_R  (0x180 - PORT_SHEET_TWOCOL_SHIFT)  /* clear of the tabs (390) */

static s32 portSheetSlotRow(s32 slot);

/** 1 = the help box is on ([display] setting_help) */
static s32 portSheetHelpOn(void)
{
    static s32 opt = -2;

    if (opt == -2)
    {
        opt = portOptFind("setting_help");
    }
    return opt >= 0 && portOptGet(opt) != 0;
}

/** The row pitch: Rare's, or less on a page whose rows would pass y 293 or reach the help box. */
static s32 portSheetPitch(void)
{
    const s32 y0 = port_sheet_twocol ? PORT_SHEET_TWOCOL_Y0 : PORT_SHEET_ROW_Y0;
    const s32 nslots = port_sheet_twocol ? 2 * PORT_SHEET_TWOCOL_ROWS : PORT_SHEET_SLOTS;
    s32 last = 0;
    s32 slot;
    s32 p;

    for (slot = 0; slot < nslots; slot++)
    {
        const s32 line = port_sheet_twocol ? slot % PORT_SHEET_TWOCOL_ROWS : slot;

        if (line > last && portSheetSlotRow(slot) != -2)
        {
            last = line;
        }
    }
    if (!portSheetHelpOn())
    {   /* thirteen rows and APPLY: close up to end on Rare's last line */
        return (last == 0 || y0 + last * PORT_SHEET_ROW_PITCH <= PORT_SHEET_LAST_Y) ? PORT_SHEET_ROW_PITCH
                                                                                   : (PORT_SHEET_LAST_Y - y0) / last;
    }
    if (last == 0 || y0 + last * PORT_SHEET_ROW_PITCH + 0xE < PORT_SHEET_HELP_Y0 - 2)
    {
        return PORT_SHEET_ROW_PITCH;
    }
    p = (PORT_SHEET_HELP_Y0 - 2 - 0xE - y0) / last;
    return (p < PORT_SHEET_HELP_PITCH_MIN) ? PORT_SHEET_HELP_PITCH_MIN : p;
}

static s32 portSheetSlotY(s32 slot)
{
    return port_sheet_twocol ? PORT_SHEET_TWOCOL_Y0 + (slot % PORT_SHEET_TWOCOL_ROWS) * portSheetPitch()
                             : PORT_SHEET_ROW_Y0 + slot * portSheetPitch();
}

/** the slot's label x */
static s32 portSheetSlotLabelX(s32 slot)
{
    if (port_sheet_twocol)
    {
        return (slot >= PORT_SHEET_TWOCOL_ROWS) ? PORT_SHEET_COL2_LABEL_X : PORT_SHEET_COL1_LABEL_X;
    }
    return PORT_SHEET_LABEL_X;
}

/** how many slots a page has: 14 (13 rows + APPLY), or 28 in two columns */
static s32 portSheetSlotCount(void)
{
    return port_sheet_twocol ? 2 * PORT_SHEET_TWOCOL_ROWS : PORT_SHEET_SLOTS;
}

/** rows a page holds */
static s32 portSheetPageCap(void)
{
    return port_sheet_twocol ? 2 * PORT_SHEET_TWOCOL_ROWS : PORT_SHEET_PAGE_ROWS;
}

/** the top of a slot's cursor band (FORK-140): half of the space between two
 *  lines above the slot's text, 0xE tall, where it used to be one above it */
static s32 portSheetSlotBandTop(s32 slot)
{
    return portMenuRowBandTop(portSheetSlotY(slot), 0xE, portSheetPitch());
}

/** 1 = the cursor at (cx, cy) is in this slot's band - and, in two columns, its column */
static s32 portSheetSlotHit(s32 slot, s32 cx, s32 cy)
{
    const s32 sy = portSheetSlotBandTop(slot);

    if (cy < sy || cy >= sy + portSheetPitch())
    {
        return FALSE;
    }
    if (port_sheet_twocol)
    {
        return (slot >= PORT_SHEET_TWOCOL_ROWS) == (cx >= PORT_SHEET_COL2_LABEL_X - 4);
    }
    return TRUE;
}

/** rows on the current page (slots 0..n-1) */
static s32 portSheetPageRows(void)
{
    s32 n = port_sheet_rows - port_sheet_page * portSheetPageCap();

    if (n > portSheetPageCap()) n = portSheetPageCap();
    if (n < 0) n = 0;
    return n;
}

/** slot -> row index; -1 = the APPLY slot; -2 = an empty slot */
static s32 portSheetSlotRow(s32 slot)
{
    if (slot == PORT_SHEET_APPLY_SLOT && !port_sheet_twocol)
    {
        return port_sheet_has_apply ? -1 : -2;
    }
    if (port_sheet_twocol && port_sheet_page == 0)
    {   /* the left column holds the rows before the break, the right the rest */
        const s32 split = (port_sheet_twocol_split < PORT_SHEET_TWOCOL_ROWS) ? port_sheet_twocol_split : PORT_SHEET_TWOCOL_ROWS;
        const s32 row = (slot < PORT_SHEET_TWOCOL_ROWS) ? ((slot < split) ? slot : -2)
                                                       : split + (slot - PORT_SHEET_TWOCOL_ROWS);

        return (slot >= 0 && slot < 2 * PORT_SHEET_TWOCOL_ROWS && row >= 0 && row < port_sheet_rows) ? row : -2;
    }
    if (slot < 0 || slot >= portSheetPageRows())
    {
        return -2;
    }
    return port_sheet_page * portSheetPageCap() + slot;
}

/** 1 = nothing on this slot takes the cursor: no row, or a text line (SHROW_DEVNAME, SHROW_INFO) */
static s32 portSheetSlotInert(s32 slot)
{
    const s32 row = portSheetSlotRow(slot);

    return row == -2 || (row >= 0 && (port_sheet_row_kind[row] == SHROW_DEVNAME || port_sheet_row_kind[row] == SHROW_INFO));
}

#define PORT_SHEET_DEVNAME_INDENT 0x0C
#define PORT_SHEET_RULE_R         0x170        /* the Control sheet's player rules end clear of the tabs */
#define PORT_SHEET_COL_RULE       0x00000070   /* black @ ~44%: a pencil line on the paper */

/* The sheet's buttons (FORK-052's Enhanced Fonts actions): a rounded ink
 * outline this far outside the label, and its corner radius */
#define PORT_SHEET_BUTTON_PADX    12
#define PORT_SHEET_BUTTON_PADY    6
#define PORT_SHEET_BUTTON_RADIUS  6

/** How far row i of a rounded corner (0 = the edge row) starts inside the
 *  box: r minus the quarter circle's half-width there, rounded. */
static s32 portSheetCornerInset(s32 r, s32 i)
{
    const s32 dy = 2 * (r - i) - 1;
    const s32 v = 4 * r * r - dy * dy;
    s32 dx = 0;

    while ((2 * dx + 1) * (2 * dx + 1) <= v)
    {
        dx++;
    }
    return r - dx;
}

/** A box from (x0,y0) to (x1,y1) with corners of radius r: a one-pixel
 *  outline with the paper showing inside, or (fill) solid. */
static Gfx *portSheetDrawRoundBox(Gfx *DL, s32 x0, s32 y0, s32 x1, s32 y1, s32 r, u32 colour, s32 fill)
{
    s32 j;

    for (j = 0; j < y1 - y0; j++)
    {
        const s32 i = (j < r) ? j : (j >= y1 - y0 - r) ? (y1 - y0 - 1 - j) : -1;
        const s32 in = (i >= 0) ? portSheetCornerInset(r, i) : 0;
        const s32 y = y0 + j;

        if (i < 0)
        {   /* the straight part in one piece: solid, or its two sides */
            if (fill)
            {
                DL = microcode_constructor_related_to_menus(DL, x0, y, x1, y1 - r, colour);
            }
            else
            {
                DL = microcode_constructor_related_to_menus(DL, x0, y, x0 + 1, y1 - r, colour);
                DL = microcode_constructor_related_to_menus(DL, x1 - 1, y, x1, y1 - r, colour);
            }
            j = y1 - y0 - r - 1;
        }
        else if (fill || i == 0)
        {
            DL = microcode_constructor_related_to_menus(DL, x0 + in, y, x1 - in, y + 1, colour);
        }
        else
        {   /* each side's pixels on this row, down to where the row above began */
            const s32 above = portSheetCornerInset(r, i - 1) - in;
            const s32 w = (above > 1) ? above : 1;

            DL = microcode_constructor_related_to_menus(DL, x0 + in, y, x0 + in + w, y + 1, colour);
            DL = microcode_constructor_related_to_menus(DL, x1 - in - w, y, x1 - in, y + 1, colour);
        }
    }
    return microcode_constructor(DL);
}
#define PORT_SHEET_DEVNAME_MAXW   (0x170 - PORT_SHEET_LABEL_X - PORT_SHEET_DEVNAME_INDENT)   /* clear of the tabs */

/** text as is when it fits in maxw, else cut at a character with "..." on (a static copy) */
static const char *portSheetFitText(const char *text, s32 maxw)
{
    static char out[64];
    s32 h = 0, w = 0;
    s32 n;

    textMeasure(&h, &w, (char *) text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    if (w <= maxw)
    {
        return text;
    }
    for (n = (s32) strlen(text); n > 0; n--)
    {
        if (text[n - 1] == '\n')
        {
            continue;
        }
        snprintf(out, sizeof(out), "%.*s...\n", (int) ((n < (s32) sizeof(out) - 5) ? n : (s32) sizeof(out) - 5), text);
        textMeasure(&h, &w, out, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (w <= maxw)
        {
            return out;
        }
    }
    return text;
}

/** Build the sheet's row list from its key table; unknown keys are skipped (and named on stderr). */
static s32 port_sheet_row_bind[PORT_SHEET_ROWS_MAX]; /* SHROW_BIND: index into the shared list */
#ifdef GE_RETROACHIEVEMENTS
/* FORK-136: the line of the open group's page that a row shows, or -1 for a
 * row that shows none. A text row's is its number. A title that opens its
 * achievement's page on the site is an About row numbered from
 * PORT_SHEET_RA_ITEM, so it takes the cursor and a press as About does. */
#define PORT_SHEET_RA_ITEM 2
static s32 portSheetRaLine(s32 row)
{
    if (row < 0 || port_sheet_kind != PORT_SHEET_IS_RA_GROUP)
    {
        return -1;
    }
    if (port_sheet_row_kind[row] == SHROW_INFO)
    {
        return port_sheet_row_bind[row];
    }
    return (port_sheet_row_kind[row] == SHROW_ABOUT && port_sheet_row_bind[row] >= PORT_SHEET_RA_ITEM)
         ? port_sheet_row_bind[row] - PORT_SHEET_RA_ITEM : -1;
}
#endif

static void portSheetBuild(s32 kind);
static void portSheetClassicPreset(void);

/** Go one level IN, remembering where from. */
static void portSheetOpen(s32 kind)
{
    if (port_sheet_depth < PORT_SHEET_DEPTH_MAX)
    {
        port_sheet_parent[port_sheet_depth] = port_sheet_kind;
        port_sheet_depth++;
    }
    port_sheet_kind = kind;
    portSheetBuild(kind);
}

/** 1 = went one level OUT. 0 = this sheet came from the folder, so leave. */
static s32 portSheetUp(void)
{
    if (port_sheet_depth <= 0)
    {
        return 0;
    }
    port_sheet_depth--;
    port_sheet_kind = port_sheet_parent[port_sheet_depth];
    /* a picked-but-not-applied display mode or resolution belongs to the page
     * being left; portSheetLeave has always thrown it away, and VIDEO now backs
     * out through here instead */
    portSheetPendingClear();
    portSheetBuild(port_sheet_kind);
    return 1;
}

/* FORK-103: the Reset Settings section a page's Reset This Page row resets,
 * -1 for a page with none (a picker, a download page, Updates, whose one row
 * is never reset). */
static s32 portSheetResetSection(s32 kind)
{
    switch (kind)
    {
        case PORT_SHEET_GENERAL:     return PORT_RESET_GENERAL;
        case PORT_SHEET_HUD:         return PORT_RESET_HUD;
        case PORT_SHEET_PORTOPTS:    return PORT_RESET_PORTOPTS;
        case PORT_SHEET_MPOPTS:      return PORT_RESET_MPOPTS;
        case PORT_SHEET_IRONSIGHTS:  return PORT_RESET_IRONSIGHTS;
        case PORT_SHEET_IS_AIM:      return PORT_RESET_IS_AIM;
        case PORT_SHEET_IS_FEEDBACK: return PORT_RESET_IS_FEEDBACK;
        case PORT_SHEET_IS_ENEMIES:  return PORT_RESET_IS_ENEMIES;
        case PORT_SHEET_IS_CHALLENGES: return PORT_RESET_IS_CHALLENGES;
        case PORT_SHEET_IS_HUD:      return PORT_RESET_IS_HUD;
        case PORT_SHEET_IS_SYSTEM:   return PORT_RESET_IS_SYSTEM;
        case PORT_SHEET_IS_GRAPHICS: return PORT_RESET_IS_GRAPHICS;
        case PORT_SHEET_IS_ACHIEVEMENTS: return PORT_RESET_IS_ACHIEVEMENTS;   /* FORK-136 */
        case PORT_SHEET_VIDEO:       return PORT_RESET_VIDEO;
        case PORT_SHEET_CLASSIC:     return PORT_RESET_CLASSIC;
        case PORT_SHEET_AUDIO:       return PORT_RESET_AUDIO;
        case PORT_SHEET_MOUSEKB:     return PORT_RESET_MOUSEKB;
        case PORT_SHEET_PAD:         return PORT_RESET_PAD;
        case PORT_SHEET_CTLGENERAL:  return PORT_RESET_CTLGENERAL;
    }
    return -1;
}

static void portSheetPushReset(s32 section)
{
    if (port_sheet_rows < PORT_SHEET_ROWS_MAX)
    {
        port_sheet_row_kind[port_sheet_rows] = SHROW_RESETPAGE;
        port_sheet_row_opt[port_sheet_rows] = -1;
        port_sheet_row_label[port_sheet_rows] = NULL;
        port_sheet_row_bind[port_sheet_rows] = section;
        port_sheet_rows++;
    }
}

/* Reset Settings lists every section, All first; a settings page ends with
 * its own Reset This Page. */
static void portSheetAddResetRows(s32 kind)
{
    s32 k;

    if (kind == PORT_SHEET_IS_RESET)
    {
        for (k = 0; k < PORT_RESET_COUNT; k++)
        {
#ifndef GE_RETROACHIEVEMENTS
            if (k == PORT_RESET_IS_ACHIEVEMENTS)
            {   /* FORK-136: this build has no Achievements page */
                continue;
            }
#endif
            portSheetPushReset(k);
        }
        return;
    }
    if (portSheetResetSection(kind) >= 0)
    {
        portSheetPushReset(portSheetResetSection(kind));
    }
}

static void portSheetBuild(s32 kind)
{
    const struct PortSheetRow *src = NULL;
    s32 n = 0;
    s32 i;

    port_sheet_rows = 0;
    port_sheet_has_apply = (kind == PORT_SHEET_VIDEO);
    port_sheet_twocol = (kind == PORT_SHEET_MPOPTS);   /* all toggles, the cheat page's two columns */
    port_sheet_opt_fullscreen = portOptFind("fullscreen");
    if (kind == PORT_SHEET_GENERAL)  { src = port_sheet_rows_general;  n = sizeof(port_sheet_rows_general)  / sizeof(port_sheet_rows_general[0]);  }
    if (kind == PORT_SHEET_HUD)      { src = port_sheet_rows_hud;      n = sizeof(port_sheet_rows_hud)      / sizeof(port_sheet_rows_hud[0]);      }
    if (kind == PORT_SHEET_PORTOPTS) { src = port_sheet_rows_portopts; n = sizeof(port_sheet_rows_portopts) / sizeof(port_sheet_rows_portopts[0]); }
    if (kind == PORT_SHEET_MPOPTS)   { src = port_sheet_rows_mpopts;   n = sizeof(port_sheet_rows_mpopts)   / sizeof(port_sheet_rows_mpopts[0]);   }
    if (kind == PORT_SHEET_MOUSEKB)    { src = port_sheet_rows_mousekb;    n = sizeof(port_sheet_rows_mousekb)    / sizeof(port_sheet_rows_mousekb[0]);    }
    if (kind == PORT_SHEET_PAD)        { src = port_sheet_rows_pad;        n = sizeof(port_sheet_rows_pad)        / sizeof(port_sheet_rows_pad[0]);        }
    if (kind == PORT_SHEET_CTLGENERAL) { src = port_sheet_rows_ctlgeneral; n = sizeof(port_sheet_rows_ctlgeneral) / sizeof(port_sheet_rows_ctlgeneral[0]); }
    if (kind == PORT_SHEET_PLAYER)   { src = port_sheet_rows_player;   n = sizeof(port_sheet_rows_player)   / sizeof(port_sheet_rows_player[0]);   }
    if (kind == PORT_SHEET_VIDEO)    { src = port_sheet_rows_video;    n = sizeof(port_sheet_rows_video)    / sizeof(port_sheet_rows_video[0]);    }
    if (kind == PORT_SHEET_CLASSIC)  { src = port_sheet_rows_classic;  n = sizeof(port_sheet_rows_classic)  / sizeof(port_sheet_rows_classic[0]);  }
    if (kind == PORT_SHEET_AUDIO)    { src = port_sheet_rows_audio;    n = sizeof(port_sheet_rows_audio)    / sizeof(port_sheet_rows_audio[0]);    }
    if (kind == PORT_SHEET_GRAPHICS) { src = port_sheet_rows_graphics; n = sizeof(port_sheet_rows_graphics) / sizeof(port_sheet_rows_graphics[0]); }
    if (kind == PORT_SHEET_IRONSIGHTS)  { src = port_sheet_rows_ironsights;  n = sizeof(port_sheet_rows_ironsights)  / sizeof(port_sheet_rows_ironsights[0]);  }
    if (kind == PORT_SHEET_IS_AIM)      { src = port_sheet_rows_is_aim;      n = sizeof(port_sheet_rows_is_aim)      / sizeof(port_sheet_rows_is_aim[0]);      }
    if (kind == PORT_SHEET_IS_FEEDBACK) { src = port_sheet_rows_is_feedback; n = sizeof(port_sheet_rows_is_feedback) / sizeof(port_sheet_rows_is_feedback[0]); }
    if (kind == PORT_SHEET_IS_ENEMIES)  { src = port_sheet_rows_is_enemies;  n = sizeof(port_sheet_rows_is_enemies)  / sizeof(port_sheet_rows_is_enemies[0]);  }
    if (kind == PORT_SHEET_IS_CHALLENGES) { src = port_sheet_rows_is_challenges; n = sizeof(port_sheet_rows_is_challenges) / sizeof(port_sheet_rows_is_challenges[0]); }
    if (kind == PORT_SHEET_IS_HUD)      { src = port_sheet_rows_is_hud;      n = sizeof(port_sheet_rows_is_hud)      / sizeof(port_sheet_rows_is_hud[0]);      }
    if (kind == PORT_SHEET_IS_SYSTEM)   { src = port_sheet_rows_is_system;   n = sizeof(port_sheet_rows_is_system)   / sizeof(port_sheet_rows_is_system[0]);   }
    if (kind == PORT_SHEET_IS_GRAPHICS) { src = port_sheet_rows_is_graphics; n = sizeof(port_sheet_rows_is_graphics) / sizeof(port_sheet_rows_is_graphics[0]); }
#ifdef GE_UPDATER
    if (kind == PORT_SHEET_IS_UPDATES)  { src = port_sheet_rows_is_updates;  n = sizeof(port_sheet_rows_is_updates)  / sizeof(port_sheet_rows_is_updates[0]);  }
#endif
#ifdef GE_RETROACHIEVEMENTS
    if (kind == PORT_SHEET_IS_ACHIEVEMENTS) { src = port_sheet_rows_is_achievements; n = sizeof(port_sheet_rows_is_achievements) / sizeof(port_sheet_rows_is_achievements[0]); portRaMenuSiteReset(); }
    if (kind == PORT_SHEET_IS_RA_LIST || kind == PORT_SHEET_IS_RA_GROUP)
    {   /* FORK-136: these rows are this layout of the list; a later one builds them again */
#ifndef TARGET_N64
        extern char *getenv(const char *);
        const char *e = getenv("GE_RAGROUP");

        if (kind == PORT_SHEET_IS_RA_GROUP && port_sheet_depth == 0 && e != NULL && e[0] >= '0' && e[0] <= '9')
        {   /* GE_MENU=zk GE_RAGROUP=n: group n's page, for a picture. Never set in midas.ini. */
            portRaMenuGroupOpen((e[1] >= '0' && e[1] <= '9') ? (e[0] - '0') * 10 + (e[1] - '0') : e[0] - '0');
        }
#endif
        port_ra_list_serial = portRaMenuListSerial();
    }
#endif
    port_sheet_twocol_split = PORT_SHEET_TWOCOL_ROWS;
    for (i = 0; i < n && port_sheet_rows < PORT_SHEET_ROWS_MAX; i++)
    {
        if (src[i].kind == SHROW_COLBREAK)
        {
            port_sheet_twocol_split = port_sheet_rows;
            continue;
        }
        s32 opt = -1;

        if (src[i].kind == SHROW_CTRLSTYLE && !portBindModeCanN64(port_sheet_bind_dev))
        {   /* device 0 has no style of its own (it follows slot 0); for a
             * pad the row stays and is greyed in port mode instead */
            continue;
        }
        if (src[i].kind == SHROW_BINDMODE && !portBindModeCanN64(port_sheet_bind_dev))
        {   /* device 0's mode is player 1's slot's; the row changed nothing */
            continue;
        }
        if (src[i].kind == SHROW_OPT && src[i].key != NULL
            && (strcmp(src[i].key, "pad1_gadget_switch") == 0 || strcmp(src[i].key, "pad1_lr_classic") == 0)
            && !portBindModeIsN64(port_sheet_bind_dev))
        {   /* B then Z exists for a real N64 pad; in port mode next_inventory
             * is bindable and the Pro layouts have no B. L+R Classic Mode the
             * same: a port-mode pad binds classic_toggle instead */
            continue;
        }
        if ((src[i].kind == SHROW_LAYOUT || src[i].kind == SHROW_SAVELAYOUT
             || src[i].kind == SHROW_DELLAYOUT || src[i].kind == SHROW_MANAGELAYOUT)
            && port_sheet_bind_dev == 0)
        {   /* layouts are a PAD's; the keyboard (device 0) has none, and now
             * that these rows follow the page's device they would do nothing */
            continue;
        }
        if (src[i].kind == SHROW_GOSHEET
            && ((src[i].page == PORT_SHEET_MOUSEKB && port_sheet_bind_dev != 0)
                || (src[i].page == PORT_SHEET_PAD && port_sheet_bind_dev == 0)))
        {   /* the device's own page only: no Controller
             * page under the keyboard, no Mouse and Keyboard under a pad */
            continue;
        }
        if (src[i].kind == SHROW_OPT)   /* the other kinds carry no ini key here */
        {
            if (port_sheet_bind_dev != 0 && src[i].key != NULL && strncmp(src[i].key, "pad1_", 5) == 0)
            {   /* PER-PAD ROWS: the table names pad1; a pad's page edits ITS
                 * slot's key (padN_gadget_switch is per device - the same rule
                 * as PORT_SHEET_LAYOUT_DEV). No slot behind the device = no
                 * row, never pad 1. */
                char padKey[32];

                if (!portInputDeviceIniKey(port_sheet_bind_dev, src[i].key + 5, padKey, (s32) sizeof(padKey)))
                {
                    continue;
                }
                opt = portOptFind(padKey);
            }
            else
            {
                opt = portOptFind(src[i].key);
            }
            if (opt < 0)
            {
                fprintf(stderr, "ge: options sheet: no such key '%s', row skipped\n", src[i].key);
                continue;
            }
        }
        port_sheet_row_kind[port_sheet_rows] = src[i].kind;
        port_sheet_row_opt[port_sheet_rows] = opt;
        port_sheet_row_label[port_sheet_rows] = src[i].label;
        port_sheet_row_bind[port_sheet_rows] = (src[i].kind == SHROW_GOSHEET) ? src[i].page
                                             : (src[i].kind == SHROW_ABOUT && src[i].page == 1) ? 1   /* FORK-136: View on RetroAchievements */
                                             : -1;
        port_sheet_rows++;
    }
    if (kind == PORT_SHEET_CONTROL)
    {   /* just the four players */
        s32 k;

        for (k = 0; k < 4 && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            port_sheet_row_kind[port_sheet_rows] = SHROW_PLAYERPICK;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = k;
            port_sheet_rows++;
            if (port_sheet_rows < PORT_SHEET_ROWS_MAX)
            {   /* the player's device on the line under the name */
                port_sheet_row_kind[port_sheet_rows] = SHROW_DEVNAME;
                port_sheet_row_opt[port_sheet_rows] = -1;
                port_sheet_row_bind[port_sheet_rows] = k;
                port_sheet_rows++;
            }
        }
    }
    portSheetAddResetRows(kind);   /* FORK-103 */
    if (kind == PORT_SHEET_IS_WHATSNEW)
    {   /* FORK-117: the page is being shown, so its lines are no longer news */
        portWhatsNewOpened();
    }
    if (portSheetDownloadPage(kind) != NULL)
    {   /* FORK-052, FORK-053: the description and status lines, then Download / Cancel / Use and Remove */
        const struct PortDownloadPage *dl = portSheetDownloadPage(kind);
        s32 k;

        for (k = 0; dl->info_line(k) != NULL && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            port_sheet_row_kind[port_sheet_rows] = SHROW_INFO;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = k;
#ifdef GE_RETROACHIEVEMENTS
            if (kind == PORT_SHEET_IS_RA_GROUP && portRaMenuListLineLink(k))
            {   /* FORK-136: an achievement's title opens its page on the site (portSheetRaLine) */
                port_sheet_row_kind[port_sheet_rows] = SHROW_ABOUT;
                port_sheet_row_bind[port_sheet_rows] = PORT_SHEET_RA_ITEM + k;
            }
#endif
            port_sheet_rows++;
        }
        if (port_sheet_rows < PORT_SHEET_ROWS_MAX && (dl->action_label(0) != NULL || dl->action_label(1) != NULL))
        {   /* a blank line, so the buttons stand apart from the text */
            port_sheet_row_kind[port_sheet_rows] = SHROW_INFO;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = -1;
            port_sheet_rows++;
        }
        for (k = 0; k < 2 && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            if (dl->action_label(k) == NULL)
            {   /* a help page has no Remove */
                continue;
            }
            if (k > 0 && port_sheet_rows < PORT_SHEET_ROWS_MAX - 1)
            {   /* and between them, so the padded boxes do not touch */
                port_sheet_row_kind[port_sheet_rows] = SHROW_INFO;
                port_sheet_row_opt[port_sheet_rows] = -1;
                port_sheet_row_bind[port_sheet_rows] = -1;
                port_sheet_rows++;
            }
            port_sheet_row_kind[port_sheet_rows] = SHROW_DLACT;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = k;
            port_sheet_rows++;
        }
    }
#ifdef GE_RETROACHIEVEMENTS
    if (kind == PORT_SHEET_IS_RA_LIST)
    {   /* FORK-136: under the index's sentence, a row for each group that holds an achievement */
        s32 k;

        for (k = 0; k < portRaMenuGroupCount() && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            port_sheet_row_kind[port_sheet_rows] = SHROW_GOSHEET;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = PORT_SHEET_COUNT + portRaMenuGroupAt(k);
            port_sheet_rows++;
        }
    }
#endif
    if (kind == PORT_SHEET_DISPLAY || kind == PORT_SHEET_GAMEPLAY)
    {   /* a picker: just its pages */
        const s32 *pages = (kind == PORT_SHEET_DISPLAY) ? port_sheet_display_pages : port_sheet_gameplay_pages;
        const s32 np = (kind == PORT_SHEET_DISPLAY)
                     ? (s32) (sizeof(port_sheet_display_pages) / sizeof(port_sheet_display_pages[0]))
                     : (s32) (sizeof(port_sheet_gameplay_pages) / sizeof(port_sheet_gameplay_pages[0]));
        s32 k;

        for (k = 0; k < np && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            port_sheet_row_kind[port_sheet_rows] = SHROW_GOSHEET;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = pages[k];
            port_sheet_rows++;
        }
    }
    if (kind == PORT_SHEET_BINDS)
    {   /* the bind list, rebuilt every time because its LENGTH follows the
         * device and the Port / N64 mode */
        extern s32 portInputDeviceIsRaphnet(s32 dev);
        /* A RAPHNET gets this page for its CONTROL STYLE alone:
         * it cannot be rebound and has no layouts, but the style row is the
         * one place its raphnet<chan>_style (Auto, 1.x, 2.x P1 / P2) is set */
        const s32 raph = portInputDeviceIsRaphnet(port_sheet_bind_dev);
        const s32 nb = raph ? 0 : portBindCount(port_sheet_bind_dev);
        s32 k;

        if (port_sheet_rows < PORT_SHEET_ROWS_MAX && !raph)
        {   /* RESET TO DEFAULT is the first bind row, pushing everything down */
            port_sheet_row_kind[port_sheet_rows] = SHROW_RESETBINDS;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = -1;
            port_sheet_rows++;
        }
        if (port_sheet_rows < PORT_SHEET_ROWS_MAX && portBindModeCanN64(port_sheet_bind_dev) && !raph)
        {   /* not for device 0: the keyboard follows player 1's slot */
            port_sheet_row_kind[port_sheet_rows] = SHROW_BINDMODE;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = -1;
            port_sheet_rows++;
        }
        if (port_sheet_bind_dev != 0 && !raph)
        {   /* THE PAD'S CONFIG, here rather than on the player page:
             * "bind config" is the layout row renamed, showing
             * the loaded one; "manage config" pops save / delete / cancel */
            if (port_sheet_rows < PORT_SHEET_ROWS_MAX)
            {
                port_sheet_row_kind[port_sheet_rows] = SHROW_LAYOUT;
                port_sheet_row_opt[port_sheet_rows] = -1;
                port_sheet_row_bind[port_sheet_rows] = -1;
                port_sheet_rows++;
            }
            if (port_sheet_rows < PORT_SHEET_ROWS_MAX)
            {
                port_sheet_row_kind[port_sheet_rows] = SHROW_MANAGELAYOUT;
                port_sheet_row_opt[port_sheet_rows] = -1;
                port_sheet_row_bind[port_sheet_rows] = -1;
                port_sheet_rows++;
            }
        }
        if (port_sheet_rows < PORT_SHEET_ROWS_MAX && portBindModeCanN64(port_sheet_bind_dev))
        {   /* ALWAYS THERE for a pad, greyed out in port mode so the menu
             * doesn't shift up and down a line - portSheetRowDisabled */
            port_sheet_row_kind[port_sheet_rows] = SHROW_CTRLSTYLE;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = -1;
            port_sheet_rows++;
        }
        for (k = 0; k < nb && port_sheet_rows < PORT_SHEET_ROWS_MAX; k++)
        {
            port_sheet_row_kind[port_sheet_rows] = SHROW_BIND;
            port_sheet_row_opt[port_sheet_rows] = -1;
            port_sheet_row_bind[port_sheet_rows] = k;
            port_sheet_rows++;
        }
    }
    port_sheet_pages = (port_sheet_rows + portSheetPageCap() - 1) / portSheetPageCap();
    if (port_sheet_pages < 1) port_sheet_pages = 1;
    port_sheet_page = 0;
#ifndef TARGET_N64
    { /* GE_SHEETPAGE=n: open on that page, so a capture can photograph a row
       * that is four pages in without driving the NEXT tab there. Never set
       * in midas.ini. */
        extern char *getenv(const char *);
        const char *e = getenv("GE_SHEETPAGE");

        if (e != NULL && e[0] >= '0' && e[0] <= '9')
        {
            port_sheet_page = e[0] - '0';
            if (port_sheet_page >= port_sheet_pages)
            {
                port_sheet_page = port_sheet_pages - 1;
            }
        }
    }
#endif
    if (kind == PORT_SHEET_VIDEO)
    {   /* Classic Mode is on but its locked rows are not at the forced values
         * (an older or hand-edited ini). Re-pick the preset as pending so APPLY
         * CHANGES lands it; rows already correct get no pick. */
        extern s32 portOptGet(s32 i);

        if (portOptFind("n64_aa") >= 0 && portOptGet(portOptFind("n64_aa")) != 0)
        {
            portSheetClassicPreset();
        }
    }
}

/** The active layout's index if the player made it, else -1 (nothing to delete). */
static s32 portSheetDelLayoutIdx(void)
{
    const char *active = portInputLayoutActive(PORT_SHEET_LAYOUT_DEV);
    s32 i;

    for (i = 0; active != NULL && active[0] != '\0' && i < portInputLayoutCount(); i++)
    {
        if (strcmp(portInputLayoutName(i), active) == 0)
        {
            return portInputLayoutIsUser(i) ? i : -1;
        }
    }
    return -1;
}

/* Which layout the open question is about. The list can move under a dialog
 * - a save on another frame reorders it - so the answer acts on the index
 * that was asked about, not on whatever is active when it is answered. */
static s32 port_sheet_del_idx = -1;
static s32 port_sheet_reset_open;   /* the dialog up is Reset to Default's */
static s32 port_sheet_dl_remove_open;   /* FORK-052: the dialog up is a download page's Remove */
/* Reset All on the Port Options page: 1 = the first question is up, 2 = the
 * second ("Are you sure?"); only a second Yes resets. FORK-103: the same for
 * every reset row; port_sheet_reset_section says which, and a page asks once
 * (portSettingsResetConfirmations). */
static s32 port_sheet_resetall_step;
static s32 port_sheet_reset_section = PORT_RESET_ALL;

/* FORK-103: ask before a reset; the question starts on No. */
static void portSheetResetAsk(s32 section)
{
    static char title[48];
    const char *name = portSettingsResetName(section);
    s32 n = (s32) strlen(name);

    if (n > 0 && name[n - 1] == '\n')
    {
        n--;
    }
    port_sheet_reset_section = section;
    port_sheet_resetall_step = 1;
    if (section == PORT_RESET_ALL)
    {
        portDlgOpen("Reset All Settings?\n", "Yes\n", "No\n", 0);
        return;
    }
    snprintf(title, sizeof(title), "Reset %.*s?\n", (int) n, name);
    portDlgOpen(title, "Yes\n", "No\n", 0);
}

static void portSheetBuild(s32 kind);
static void portSheetPendingClear(void);

/* FORK-103: the answered reset, live; the rows then read the defaults on the
 * same page of the sheet. A controller page resets its own pad's keys. */
static void portSheetResetApply(void)
{
    const s32 page = port_sheet_page;

    portSettingsReset(port_sheet_reset_section,
                      (port_sheet_kind == PORT_SHEET_PAD) ? port_sheet_bind_dev : PORT_RESET_EVERY_PAD);
    portSheetPendingClear();   /* Video's picks were for the old values */
    portSheetBuild(port_sheet_kind);
    port_sheet_page = (page < port_sheet_pages) ? page : port_sheet_pages - 1;
}
/* the open dialog is the "manage config" popup (save / delete / cancel),
 * not a plain yes/no; its answer is read by index */
static s32 port_sheet_manage_open = FALSE;
/* a device assign just finished: ignore confirms until the answering
 * control is released (see interface_menu1C_portsheet) */
static s32 port_sheet_swallow_press = FALSE;

/** How many entries the row's list has: 0 = the row steps instead. */
static s32 portSheetListCount(s32 row)
{
    s32 n = 0;

    if (row < 0 || row >= port_sheet_rows)
    {
        return 0;
    }
    if (port_sheet_row_kind[row] == SHROW_SAVELAYOUT)
    {
        return 0;   /* not a list: A opens the keyboard */
    }
    if (port_sheet_row_kind[row] == SHROW_DELLAYOUT || port_sheet_row_kind[row] == SHROW_MANAGELAYOUT)
    {
        return 0;   /* not a list: A asks the question */
    }
    if (port_sheet_row_kind[row] == SHROW_BIND
        || port_sheet_row_kind[row] == SHROW_BINDDEV
        || port_sheet_row_kind[row] == SHROW_BINDMODE
        || port_sheet_row_kind[row] == SHROW_CTRLSTYLE
        || port_sheet_row_kind[row] == SHROW_PLAYERPICK
        || port_sheet_row_kind[row] == SHROW_GOBINDS
        || port_sheet_row_kind[row] == SHROW_ABOUT
        || port_sheet_row_kind[row] == SHROW_GOSHEET
        || port_sheet_row_kind[row] == SHROW_DEVNAME
        || port_sheet_row_kind[row] == SHROW_RESETBINDS || port_sheet_row_kind[row] == SHROW_RESETPAGE
        || port_sheet_row_kind[row] == SHROW_INFO || port_sheet_row_kind[row] == SHROW_DLACT)
    {
        return 0;   /* A arms a capture / steps the device / opens a page */
    }
    if (port_sheet_row_kind[row] == SHROW_LAYOUT)
    {   /* a layout is only ever PICKED from the list (portSheetStep
         * never steps one), so any count lists - 1, 2 or past the cap */
        return portInputLayoutCount();
    }
    else if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {
        n = PORT_XHAIR_COUNT;
    }
    else if (port_sheet_row_kind[row] == SHROW_RES)
    {
        n = portSheetResLocked() ? 0 : portVideoResCount();
    }
    else
    {
        if (portOptIsRanged(port_sheet_row_opt[row]))
        {   /* A number has no list: named values pick from one, while a number
             * on a scale is dragged in the locked edit below, which is what A
             * opens on these rows. */
            return 0;
        }
        n = portOptValueCount(port_sheet_row_opt[row]);
    }
    return (n > 2 && n <= PORT_SHEET_LIST_MAX) ? n : 0;
}

static const char *portSheetResText(s32 i)
{
    static char text[24];
    s32 w = 0, h = 0;

    if (i < 0 || !portVideoResGet(i, &w, &h))
    {
        return "?\n";
    }
    sprintf(text, "%dx%d\n", (int) w, (int) h);
    return text;
}

static const char *portSheetListTextAt(s32 row, s32 i)
{
    if (port_sheet_row_kind[row] == SHROW_LAYOUT)
    {
        static char text[72];

        sprintf(text, "%s%s\n", portInputLayoutName(i), portInputLayoutIsUser(i) ? " *" : "");
        return text;
    }
    if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {
        return (i >= 0 && i < PORT_XHAIR_COUNT) ? port_xhair_name[i] : "?\n";
    }
    if (port_sheet_row_kind[row] == SHROW_RES)
    {
        return portSheetResText(i);
    }
    return portOptValueTextAt(port_sheet_row_opt[row], i);
}

/** The entry in use (the applied one, not a pending pick); -1 = off-list. */
static s32 portSheetListLive(s32 row)
{
    if (port_sheet_row_kind[row] == SHROW_LAYOUT)
    {
        const char *active = portInputLayoutActive(PORT_SHEET_LAYOUT_DEV);
        s32 i;

        for (i = 0; active[0] != '\0' && i < portInputLayoutCount(); i++)
        {
            if (strcmp(portInputLayoutName(i), active) == 0)
            {
                return i;
            }
        }
#ifndef TARGET_N64
        {   /* nobody has chosen: the pad is on whatever matched first - name
             * THAT one, not the list's first entry (else NSO N64 (BT) lit for
             * an Xbox pad); -1 when nothing matches */
            extern s32 portInputLayoutInUse(s32 dev);
            return portInputLayoutInUse(PORT_SHEET_LAYOUT_DEV);
        }
#else
        return -1;   /* nobody has chosen: the pad is on whatever matched first */
#endif
    }
    if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {   /* -1 = a hex the list has no name for: the row reads "custom" */
        const s32 rgb = portCrosshairColor();
        s32 i;

        if (rgb == 0xFF0000)
        {
            return 0;   /* an older ini's "red": the same texels as default now */
        }
        for (i = 0; i < PORT_XHAIR_COUNT; i++)
        {
            if (port_xhair_rgb[i] == rgb)
            {
                return i;
            }
        }
        return -1;
    }
    if (port_sheet_row_kind[row] == SHROW_RES)
    {
        return portVideoResCurrent();
    }
    return portOptValueIndex(port_sheet_row_opt[row]);
}

/** Deferred = remembered until APPLY CHANGES: every row on the VIDEO sheet. */
static s32 portSheetDeferred(s32 row)
{
    return row >= 0 && row < port_sheet_rows
        && (port_sheet_row_kind[row] == SHROW_RES
            || (port_sheet_row_kind[row] == SHROW_OPT && port_sheet_kind == PORT_SHEET_VIDEO));
}

/** The row's pending pick, or -1. */
static s32 portSheetPending(s32 row)
{
    if (row < 0 || row >= port_sheet_rows)
    {
        return -1;
    }
    if (port_sheet_row_kind[row] == SHROW_RES)
    {
        return portSheetPendingResIdx();
    }
    if (portSheetDeferred(row))
    {
        return port_sheet_pending[row];
    }
    return -1;
}

static s32 portSheetAnyPending(void)
{
    s32 r;

    if (portSheetPendingResIdx() >= 0)
    {
        return TRUE;
    }
    for (r = 0; r < port_sheet_rows; r++)
    {
        if (port_sheet_pending[r] >= 0)
        {
            return TRUE;
        }
    }
    return FALSE;
}

/* Classic Mode (the n64_aa key): turning it ON also picks hardware 3D
 * resolution, 3-point filtering, 8x anisotropy and hardware max fps as pending
 * picks for APPLY CHANGES to land together; turning it OFF only turns off the
 * AA here. */
static void portSheetPendSetKey(const char *key, s32 value)
{
    extern s32 portOptIndexOfValue(s32 i, s32 v);
    const s32 opt = portOptFind(key);
    s32 r;

    for (r = 0; opt >= 0 && r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == opt)
        {
            const s32 idx = portOptIndexOfValue(opt, value);

            port_sheet_pending[r] = (idx < 0 || idx == portOptValueIndex(opt)) ? -1 : idx;
            return;
        }
    }
}

/* What classic mode owns, and the value it forces on each: port_options.c
 * ("classic mode"), ONE table shared with the watch, which sets them live
 * where this sheet pends them. PORT_SHEET_CLASSIC_KEYS only sizes the local
 * buffers; the count that is walked is portClassicCount(). */
extern s32         portClassicCount(void);
extern const char *portClassicKey(s32 i);
extern s32         portClassicVal(s32 i);
extern s32         portClassicOwns(const char *key);
extern s32         portClassicPartOn(s32 i);
#define PORT_SHEET_CLASSIC_KEYS 16

static void portSheetClassicPreset(void)
{
    s32 i;

    for (i = 0; i < portClassicCount(); i++)
    {
        if (portClassicPartOn(i))   /* a part switched off on the CLASSIC sheet is not forced */
        {
            portSheetPendSetKey(portClassicKey(i), portClassicVal(i));
        }
    }
}

/** Is classic mode ON as this sheet shows it - the pending pick if there is one, else live? */
static s32 portSheetClassicShownOn(void)
{
    const s32 aa = portOptFind("n64_aa");
    s32 r;

    if (aa < 0 || port_sheet_kind != PORT_SHEET_VIDEO)
    {
        return FALSE;
    }
    for (r = 0; r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == aa && port_sheet_pending[r] >= 0)
        {
            return port_sheet_pending[r] == 1;
        }
    }
    return portOptGet(aa) != 0;
}

/** The display mode as this sheet shows it - the pending pick if there is one, else
 * live (0 windowed, 1 borderless, 2 fullscreen; the row's index is its value). */
static s32 portSheetDisplayModeShown(void)
{
    s32 r;

    if (port_sheet_opt_fullscreen < 0)
    {
        return -1;
    }
    for (r = 0; r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == port_sheet_opt_fullscreen
            && port_sheet_pending[r] >= 0)
        {
            return port_sheet_pending[r];
        }
    }
    return portOptGet(port_sheet_opt_fullscreen);
}

/** Resolution has no choice ("Display") only in borderless, as the sheet shows the
 * mode: picking Windowed or Fullscreen opens it before APPLY CHANGES, which sets
 * the mode first and the size after (portSheetApply). */
static s32 portSheetResLocked(void)
{
    const s32 mode = portSheetDisplayModeShown();

    return (mode >= 0) ? (mode == 1) : portVideoResLocked();
}

/* Turning Classic Mode OFF restores the four forced settings to what they were
 * before (snapshot kept in the ini as classic_saved, taken by portSheetApply),
 * as pending picks the player sees in red and APPLY lands. */
static void portSheetClassicRevert(void)
{
    extern s32 portVideoClassicSavedGet(s32 *v);
    s32 v[PORT_SHEET_CLASSIC_KEYS];
    s32 n;
    s32 i, r;

    /* the ON pick's own forced picks go first, or OFF before APPLY leaves
     * them pending red on rows that just unlocked */
    for (r = 0; r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] >= 0
            && portClassicOwns(portOptKey(port_sheet_row_opt[r])))
        {
            port_sheet_pending[r] = -1;
        }
    }
    if (portOptGet(portOptFind("n64_aa")) == 0)
    {   /* never applied: live already holds what they were before, and a
         * snapshot here could only be an OLD cycle's */
        return;
    }
    n = portVideoClassicSavedGet(v);   /* 4 from an older ini: only those go back */
    for (i = 0; i < n && i < portClassicCount(); i++)
    {
        if (portClassicPartOn(i))   /* only what Classic Mode forced goes back */
        {
            portSheetPendSetKey(portClassicKey(i), v[i]);
        }
    }
}

/** Live n64_aa 0 -> pending 1 on this apply? Then remember the four first. */
static void portSheetClassicSnapshot(void)
{
    extern void portVideoClassicSavedSet(const s32 *v);
    const s32 aa = portOptFind("n64_aa");
    s32 v[PORT_SHEET_CLASSIC_KEYS];
    s32 r, i;

    extern s32 portVideoClassicSavedGet(s32 *v);

    /* ALREADY ON with nothing remembered (n64_aa=1 from the launcher's AA
     * box, the console or an old ini): the repair picks portSheetOpen pended
     * are about to replace the player's own values, so remember those
     * unless this apply turns it off */
    if (aa >= 0 && portOptGet(aa) != 0 && portSheetClassicShownOn() && portVideoClassicSavedGet(v) == 0)
    {
        for (i = 0; i < portClassicCount() && i < PORT_SHEET_CLASSIC_KEYS; i++)
        {
            v[i] = portOptGet(portOptFind(portClassicKey(i)));
        }
        portVideoClassicSavedSet(v);
        return;
    }
    for (r = 0; aa >= 0 && r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == aa
            && port_sheet_pending[r] == 1 && portOptGet(aa) == 0)
        {
            for (i = 0; i < portClassicCount() && i < PORT_SHEET_CLASSIC_KEYS; i++)
            {
                v[i] = portOptGet(portOptFind(portClassicKey(i)));
            }
            portVideoClassicSavedSet(v);
            return;
        }
    }
}

/** Take entry idx for the row: a deferred row only remembers it, any other applies it now. */
static void portSheetPick(s32 row, s32 idx)
{
    if (port_sheet_row_kind[row] == SHROW_LAYOUT)
    {
        portInputLayoutApply(PORT_SHEET_LAYOUT_DEV, idx);
        return;
    }
    if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {   /* live AND saved in one call: portVideoIniSetKey routes the string
         * through the same setter midas.ini does and rewrites the key in place */
        char hex[12];

        if (idx < 0 || idx >= PORT_XHAIR_COUNT)
        {
            return;
        }
        if (port_xhair_rgb[idx] < 0)
        {
            portVideoIniSetKey("crosshair_color", "default");
        }
        else
        {
            sprintf(hex, "%06X", (unsigned) port_xhair_rgb[idx]);
            portVideoIniSetKey("crosshair_color", hex);
        }
        return;
    }
    if (port_sheet_row_kind[row] == SHROW_RES)
    {
        const s32 modeSame = portSheetDisplayModeShown() == portOptGet(port_sheet_opt_fullscreen);

        /* the live size is "no change" only while the mode stays: leaving
         * borderless, the desktop size is a real pick for the new window */
        if ((idx == portVideoResCurrent() && modeSame)
            || !portVideoResGet(idx, &port_sheet_pending_resw, &port_sheet_pending_resh))
        {
            port_sheet_pending_resw = 0;
            port_sheet_pending_resh = 0;
        }
    }
    else if (portSheetDeferred(row))
    {
        const s32 opt = port_sheet_row_opt[row];

        port_sheet_pending[row] = (idx == portOptValueIndex(opt)) ? -1 : idx;
        if (opt == port_sheet_opt_fullscreen && portSheetResLocked())
        {   /* borderless takes no size: a size picked first is dropped, not left red */
            port_sheet_pending_resw = 0;
            port_sheet_pending_resh = 0;
        }
        if (strcmp(portOptKey(opt), "n64_aa") == 0)
        {
            if (idx == 1)
            {
                portSheetClassicPreset();
            }
            else
            {
                portSheetClassicRevert();
            }
        }
    }
    else
    {
        portOptSetIndex(port_sheet_row_opt[row], idx);
    }
}

/** Left / right on a row: a deferred row moves its pick, any other steps live. */
static void portSheetStep(s32 row, s32 dir)
{
    if (port_sheet_row_kind[row] == SHROW_LAYOUT || port_sheet_row_kind[row] == SHROW_SAVELAYOUT
        || port_sheet_row_kind[row] == SHROW_DELLAYOUT || port_sheet_row_kind[row] == SHROW_BIND
        || port_sheet_row_kind[row] == SHROW_PLAYERPICK || port_sheet_row_kind[row] == SHROW_GOBINDS
        || port_sheet_row_kind[row] == SHROW_ABOUT
        || port_sheet_row_kind[row] == SHROW_GOSHEET || port_sheet_row_kind[row] == SHROW_DEVNAME
        || port_sheet_row_kind[row] == SHROW_RESETBINDS || port_sheet_row_kind[row] == SHROW_RESETPAGE
        || port_sheet_row_kind[row] == SHROW_INFO || port_sheet_row_kind[row] == SHROW_DLACT)
    {
        return;   /* a layout is picked from the list, not stepped past */
    }
    if (port_sheet_row_kind[row] == SHROW_BINDDEV)
    {   /* NOT a stepper: A arms the assign, and the player presses a
         * button on the device instead of cycling (see
         * interface_menu1C_portsheet). Left / right do nothing here. */
        (void) dir;
        return;
    }
    if (port_sheet_row_kind[row] == SHROW_BINDMODE)
    {
        if (portBindModeCanN64(port_sheet_bind_dev))
        {
            portBindModeToggle(port_sheet_bind_dev);
            portSheetBuild(port_sheet_kind);   /* n64 mode adds the style row */
        }
        return;
    }
    if (port_sheet_row_kind[row] == SHROW_CTRLSTYLE)
    {   /* auto, 1.1 .. 1.4, then each 2.x as P1 and P2 -
         * 13 entries, wrapping; portSheetStyleMenu / portSheetStyleCode map
         * the menu position to the stored code */
        s32 v = portSheetStyleMenu(portInputDeviceStyleGet(port_sheet_bind_dev));

        v += (dir > 0) ? 1 : -1;
        if (v > 12) v = 0;
        if (v < 0) v = 12;
        portInputDeviceStyleSet(port_sheet_bind_dev, portSheetStyleCode(v));
        return;
    }
    if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {
        s32 i = portSheetListLive(row);

        if (i < 0)
        {
            i = 0;   /* a custom hex enters the list at its start */
        }
        i += (dir > 0) ? 1 : -1;
        if (i >= PORT_XHAIR_COUNT) i = 0;
        if (i < 0) i = PORT_XHAIR_COUNT - 1;
        portSheetPick(row, i);
        return;
    }
    if (portSheetDeferred(row))
    {
        s32 n = (port_sheet_row_kind[row] == SHROW_RES) ? (portSheetResLocked() ? 0 : portVideoResCount())
                                                        : portOptValueCount(port_sheet_row_opt[row]);
        s32 i = portSheetPending(row);

        if (n <= 0)
        {
            return;
        }
        if (i < 0)
        {
            i = portSheetListLive(row);
            if (i < 0 && port_sheet_row_kind[row] == SHROW_OPT)
            {   /* an off-list Max FPS (100) steps to its neighbour
                 * (120 / 60), not from entry 0 to Uncapped / 240. -1 .. n,
                 * which the step and the wrap below bring into the list */
                i = portOptValueIndexNear(port_sheet_row_opt[row], (dir > 0) ? 1 : -1);
            }
            else if (i < 0)
            {
                i = 0;
            }
        }
        i += (dir > 0) ? 1 : -1;
        if (i >= n) i = 0;
        if (i < 0) i = n - 1;
        portSheetPick(row, i);
    }
    else
    {
        portOptStep(port_sheet_row_opt[row], dir);
    }
}

/* ---- THE ANALOG RAMP ------------------------------------------------------
 *
 * On ranged rows (a number on a scale: sensitivities, deadzone, trigger point,
 * stick scale, field of view, shadow strength) holding the stick left/right
 * changes the value, slowly for a gentle push and quickly for a full one.
 * portOptIsRanged decides which rows qualify, so the set follows the table.
 *
 * The rate is proportional to deflection, capped at PORT_SHEET_RAMP_PER_SEC of
 * the row's whole range per second, so long scales move in proportion. The
 * deadzone and full-deflection clamp match the frontend cursor's (5 and 70 in
 * frontUpdateControlStickPosition), so the stick feels the same everywhere.
 *
 * Unlike a held button, this:
 *   - banks the fraction between frames, so a gentle hold still advances;
 *   - runs on g_GlobalTimerDelta, so the speed is the same at any tickhz;
 *   - clamps at the ends instead of wrapping (portOptStep wraps by design for
 *     a press), which is why it sets an index rather than stepping.
 *
 * It only runs inside the locked edit below, where the crosshair is pinned, so
 * the stick dragging the value cannot also walk the crosshair off the row.
 */
#define PORT_SHEET_RAMP_PER_SEC 0.20f /* of the row's range, at full deflection */
#define PORT_SHEET_RAMP_DEAD    5     /* the frontend cursor's own stick deadzone */
#define PORT_SHEET_RAMP_FULL    70    /* and its own full-deflection clamp */
#define PORT_SHEET_RAMP_CLICK   4     /* steps between tick sounds: every one is a machine gun */

static s32 port_sheet_ramp_row = -1;  /* the row it is banking for, -1 = not ramping */
static f32 port_sheet_ramp_bank;      /* part of a step, carried between frames */
static s32 port_sheet_ramp_click;
static f32 port_sheet_ramp_fields;    /* GE_RAMPDBG: 60Hz fields this push has run for */
static s32 port_sheet_ramp_steps;     /* GE_RAMPDBG: steps it has applied */

#ifndef TARGET_N64
/* GE_RAMPDBG=1: log one line per stick push, showing the share of the row's
 * range moved per second of game time (what PORT_SHEET_RAMP_PER_SEC asks for).
 * Measure by summing g_GlobalTimerDelta, not by counting input polls, since a
 * poll can cover anywhere from 1 to 8 fields. */
static void portSheetRampReport(void)
{
    extern char *getenv(const char *);
    static s32 dbg = -1;

    if (dbg < 0)
    {
        dbg = getenv("GE_RAMPDBG") != NULL;
    }
    if (dbg && port_sheet_ramp_fields > 0.0f && port_sheet_ramp_row >= 0)
    {
        const s32 count = portOptValueCount(port_sheet_row_opt[port_sheet_ramp_row]);
        const f32 secs = port_sheet_ramp_fields / 60.0f;

        fprintf(stderr, "ge: ramp: %d steps of %d over %.2fs = %.1f%% of range per sec\n",
                (int) port_sheet_ramp_steps, (int) count, secs,
                (count > 0 && secs > 0.0f) ? (f32) port_sheet_ramp_steps * 100.0f / ((f32) count * secs) : 0.0f);
    }
    port_sheet_ramp_fields = 0.0f;
    port_sheet_ramp_steps = 0;
}
#else
#define portSheetRampReport()
#endif

/** Stop ramping. The ini hold belongs to the EDIT that contains it, not here. */
static void portSheetRampEnd(void)
{
    portSheetRampReport();
    port_sheet_ramp_row = -1;
    port_sheet_ramp_bank = 0.0f;
}

/** Move a ranged row by whole steps, CLAMPED at both ends (a press wraps; a drag must not). */
static void portSheetRampApply(s32 row, s32 steps)
{
    const s32 opt = port_sheet_row_opt[row];
    const s32 count = portOptValueCount(opt);
    /* An off-grid ini value starts from its grid neighbour on the far side of
     * the push, matching portOptStep's first move;
     * -1 / count for a value outside the scale, which the clamp below brings back in. */
    s32 idx = portOptValueIndexNear(opt, steps);

    if (count < 2)
    {
        return;
    }
    idx += steps;
    if (idx >= count)
    {
        idx = count - 1;
    }
    if (idx < 0)
    {
        idx = 0;
    }
    portOptSetIndex(opt, idx);
}

/** Run the ramp for the highlighted row. TRUE while it owns the horizontal stick. */
static s32 portSheetRampTick(s32 row)
{
    s32 raw;
    s32 mag;
    s32 count;
    s32 whole;
    f32 t;

    if (row < 0 || port_sheet_row_kind[row] != SHROW_OPT
        || !portOptIsRanged(port_sheet_row_opt[row]))
    {
        portSheetRampEnd();
        return FALSE;
    }
    raw = joyGetStickX(PLAYER_1);
    mag = (raw < 0) ? -raw : raw;
    count = portOptValueCount(port_sheet_row_opt[row]);
    if (mag <= PORT_SHEET_RAMP_DEAD || count < 2)
    {
        portSheetRampEnd();
        return FALSE;
    }
    if (port_sheet_ramp_row != row)
    {   /* A new push: seed the bank with one whole step so any push past the
         * deadzone moves the value at once, otherwise a gentle nudge looks
         * dead; after that the proportional rate takes over. */
        portSheetRampEnd();
        port_sheet_ramp_row = row;
        port_sheet_ramp_click = 0;
        port_sheet_ramp_bank = 1.0f;
    }
    if (mag > PORT_SHEET_RAMP_FULL)
    {
        mag = PORT_SHEET_RAMP_FULL;
    }
    t = (f32) (mag - PORT_SHEET_RAMP_DEAD) / (f32) (PORT_SHEET_RAMP_FULL - PORT_SHEET_RAMP_DEAD);
    port_sheet_ramp_bank += (f32) count * PORT_SHEET_RAMP_PER_SEC * t * g_GlobalTimerDelta / 60.0f;
    port_sheet_ramp_fields += g_GlobalTimerDelta;

    whole = (s32) port_sheet_ramp_bank;
    if (whole > 0)
    {
        port_sheet_ramp_bank -= (f32) whole;
        port_sheet_ramp_steps += whole;
        portSheetRampApply(row, (raw > 0) ? whole : -whole);
        if (port_sheet_ramp_click <= 0)
        {
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
            port_sheet_ramp_click = PORT_SHEET_RAMP_CLICK;
        }
        port_sheet_ramp_click -= whole;
    }
    return TRUE;
}

/* ---- THE LOCKED EDIT ------------------------------------------------------
 *
 * A ranged row is not changed by hovering it. A opens an edit: the crosshair is
 * pinned, the stick ramps the number, the D-pad / C buttons and the wheel step
 * it, and the edit ends on A (keep) or B (restore the value it had when the
 * edit opened). Nothing else on the sheet takes input meanwhile, since the
 * stick dragging the number would otherwise also move the crosshair off it.
 *
 * The whole edit is one ini write however it ends (portOptSaveHold), however
 * many times the value changes in between.
 */
static s32 port_sheet_edit_row = -1;   /* the row being edited, -1 = none */
static s32 port_sheet_edit_undo;       /* its RAW value when the edit opened; B restores it exactly (an off-grid 13% deadzone has no index) */
static f32 port_sheet_edit_cx;         /* where the crosshair is pinned for the edit */
static f32 port_sheet_edit_cy;
static s32 port_sheet_edit_pending_undo; /* a deferred (VIDEO) row's pending pick when the edit opened, -1 = none */

static void portSheetEditBegin(s32 row)
{
    port_sheet_edit_row = row;
    port_sheet_edit_undo = portOptGet(port_sheet_row_opt[row]);
    port_sheet_edit_cx = cursor_h_pos;
    port_sheet_edit_cy = cursor_v_pos;
    port_sheet_edit_pending_undo = portSheetPending(row);
    portSheetRampEnd();
    portOptSaveHold(TRUE);
}

/** End the edit: keep what is on screen, or put back what was there when it opened. */
static void portSheetEditEnd(s32 keep)
{
    if (port_sheet_edit_row < 0)
    {
        return;
    }
    if (!keep)
    {
        portOptSetValue(port_sheet_row_opt[port_sheet_edit_row], port_sheet_edit_undo);
        if (portSheetDeferred(port_sheet_edit_row))
        {   /* steps on a deferred row only pend; B puts the pick back too */
            port_sheet_pending[port_sheet_edit_row] = port_sheet_edit_pending_undo;
        }
    }
    port_sheet_edit_row = -1;
    portSheetRampEnd();
    portOptSaveHold(FALSE);   /* one write for the whole edit */
}

/** TRUE while a ranged row's edit is open; the browser touch overlay
 * (port/web/touch.c) shows its value controls only then. */
s32 portSheetValueEditOpen(void)
{
    return port_sheet_edit_row >= 0;
}

#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
/** One touch step (the overlay's - / + or a sideways drag). Unlike a D-pad
 * press it stops at either end of the scale: a drag past 100% must not wrap
 * round to 0%. */
static void portSheetEditTouchStep(s32 row, s32 dir)
{
    if (portSheetDeferred(row))
    {
        const s32 n = portOptValueCount(port_sheet_row_opt[row]);
        const s32 i = (portSheetPending(row) >= 0) ? portSheetPending(row) : portSheetListLive(row);

        if (i >= 0 && ((dir > 0 && i >= n - 1) || (dir < 0 && i <= 0)))
        {
            return;
        }
        portSheetStep(row, dir);   /* pends, as every VIDEO row does */
    }
    else
    {
        portSheetRampApply(row, dir);   /* clamped */
    }
}
#endif

/** APPLY CHANGES: every pending row in sheet order - the display mode is
 * first on the sheet, and it decides whether a resolution may be picked -
 * then the resolution. */
static void portSheetApply(void)
{
    s32 r;
    s32 resW = 0, resH = 0;
    /* The resolution pick is an index into video.c's list, which is rebuilt
     * when the window size changes (as the display mode below can do), so
     * remember its size now and find it again afterwards, or a windowed <->
     * exclusive switch lands one entry off. */
    const s32 haveRes = (portSheetPendingResIdx() >= 0) && portVideoResGet(portSheetPendingResIdx(), &resW, &resH);
    /* CLASSIC MODE OFF on this apply: a saved value the row's list does not
     * name (a launcher Max FPS of 165) could not be pended as a pick, so it
     * is put back raw after the picks land, as the watch does. Only
     * on rows the player left without a pick of their own. */
    const s32 aaOpt = portOptFind("n64_aa");
    s32 classicOff = 0;
    s32 classicRaw[PORT_SHEET_CLASSIC_KEYS];
    s32 classicUse[PORT_SHEET_CLASSIC_KEYS] = { 0 };
    s32 classicRawN = 0;
    s32 i;

    for (r = 0; aaOpt >= 0 && r < port_sheet_rows; r++)
    {
        if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == aaOpt)
        {
            classicOff = (port_sheet_pending[r] == 0) && (portOptGet(aaOpt) != 0);
        }
    }
    if (classicOff)
    {
        extern s32 portVideoClassicSavedGet(s32 *v);
        extern s32 portOptIndexOfValue(s32 i, s32 v);

        classicRawN = portVideoClassicSavedGet(classicRaw);
        for (i = 0; i < classicRawN && i < portClassicCount(); i++)
        {
            const s32 opt = portOptFind(portClassicKey(i));

            if (opt < 0 || !portClassicPartOn(i) || portOptIndexOfValue(opt, classicRaw[i]) >= 0)
            {
                continue;   /* on the list: the pick did it */
            }
            classicUse[i] = 1;
            for (r = 0; r < port_sheet_rows; r++)
            {
                if (port_sheet_row_kind[r] == SHROW_OPT && port_sheet_row_opt[r] == opt
                    && port_sheet_pending[r] >= 0)
                {
                    classicUse[i] = 0;   /* the player picked something */
                }
            }
        }
    }

    portSheetClassicSnapshot();   /* before anything lands: the values being replaced */
    for (r = 0; r < port_sheet_rows; r++)
    {
        if (port_sheet_pending[r] >= 0 && port_sheet_row_kind[r] == SHROW_OPT)
        {
            portOptSetIndex(port_sheet_row_opt[r], port_sheet_pending[r]);
        }
    }
    for (i = 0; i < classicRawN && i < portClassicCount(); i++)
    {
        if (classicUse[i])
        {
            portOptSetValue(portOptFind(portClassicKey(i)), classicRaw[i]);
        }
    }
    if (haveRes)
    {
        const s32 n = portVideoResCount();

        for (r = 0; r < n; r++)
        {
            s32 w = 0, h = 0;

            if (portVideoResGet(r, &w, &h) && w == resW && h == resH)
            {
                portVideoResApply(r);
                break;
            }
        }
    }
    portSheetPendingClear();
}

/* THE STYLE ROW'S 13 POSITIONS <-> input_pc.c's stored code: -1 auto,
 * 0..3 = 1.1 .. 1.4, 4..7 = 2.1 .. 2.4 as controller 1, 8..11 = the same as
 * controller 2 ("2.1p2"). Menu: 0 auto, 1..4 the 1.x, then 5 = 2.1 p1,
 * 6 = 2.1 p2, 7 = 2.2 p1 ... 12 = 2.4 p2. */
static s32 portSheetStyleMenu(s32 code)
{
    if (code < 0) return 0;
    if (code < 4) return code + 1;
    if (code < 8) return 5 + (code - 4) * 2;
    if (code < 12) return 6 + (code - 8) * 2;
    return 0;
}

static s32 portSheetStyleCode(s32 menu)
{
    if (menu <= 0) return -1;
    if (menu <= 4) return menu - 1;
    return ((menu - 5) & 1) ? 8 + (menu - 6) / 2 : 4 + (menu - 5) / 2;
}

/** 1 = the row is drawn dim and takes no input: the x.x style while the
 * port is driving the pad (the styles are not what is running then). */
static s32 portSheetRowDisabled(s32 row)
{
    extern s32 portInputDeviceIsRaphnet(s32 dev);
    s32 kind;

    if (row < 0 || row >= port_sheet_rows)
    {
        return 0;
    }
    kind = port_sheet_row_kind[row];
#ifdef GE_RETROACHIEVEMENTS
    if (kind == SHROW_DLACT && port_sheet_kind == PORT_SHEET_IS_RA_ACCOUNT)
    {   /* FORK-136: Log In while a request is out or the run cannot reach
         * RetroAchievements, and Log Out with nobody logged in */
        return (port_sheet_row_bind[row] == 0) ? !portRaMenuCanLogin() : !portRaMenuLoggedIn();
    }
#endif
    if (kind == SHROW_CTRLSTYLE && !portBindModeIsN64(port_sheet_bind_dev))
    {
        return 1;
    }
    if (kind == SHROW_OPT && port_sheet_row_opt[row] >= 0 && portSheetClassicShownOn())
    {   /* Classic Mode greys out the rows it forces, from the moment it is
         * picked (while the forced values are still pending), so they can't be
         * edited out from under the preset before APPLY CHANGES. */
        if (portClassicOwns(portOptKey(port_sheet_row_opt[row])))
        {
            return 1;
        }
    }
    if (portInputDeviceIsRaphnet(port_sheet_bind_dev))
    {   /* A raphnet raw slot passes true N64 poll data through 1:1
         * (STICKMODE_RAW in input_pc.c), so it cannot be rebound or deadzoned
         * and these rows are dimmed rather than hidden; Rebind Controller stays
         * available but only shows the Control Style row. */
        if (kind == SHROW_GOSHEET && port_sheet_row_bind[row] == PORT_SHEET_CTLGENERAL)
        {
            return 1;
        }
        if (kind == SHROW_OPT && port_sheet_row_opt[row] >= 0)
        {
            const char *k = portOptKey(port_sheet_row_opt[row]);

            if (strcmp(k, "deadzone") == 0 || strcmp(k, "deadzone_look") == 0 || strcmp(k, "trigger_threshold") == 0
                || strcmp(k, "stick_scale") == 0)
            {
                return 1;
            }
        }
    }
    return 0;
}

/* "Press A" on a row Select acts on; on tvOS, "Press Select" when player 1
 * is on the Siri Remote (TV-003) */
static const char *portSheetAcceptPrompt(void)
{
#if defined(GE_TVOS) && defined(GE_VIDEO)
    extern s32 portInputDeviceIsRemote(s32 dev);
    extern s32 portInputP1PromptDevice(void);
    extern const char *portRemoteAcceptPrompt(int is_remote);

    return portRemoteAcceptPrompt(portInputDeviceIsRemote(portInputP1PromptDevice()));
#else
    return "Press A\n";
#endif
}

/** The value column: the pending pick (red) if there is one, else what is live. */
static const char *portSheetValueText(s32 row, s32 *colour)
{
    s32 pend = portSheetPending(row);

    *colour = 0xFF;
    if (portSheetRowDisabled(row))
    {
        *colour = PORT_SHEET_COL_DIM;
    }
    if (pend >= 0)
    {
        *colour = PORT_SHEET_COL_PENDING;
        return portSheetListTextAt(row, pend);
    }
    if (port_sheet_row_kind[row] == SHROW_SAVELAYOUT)
    {
        return (portInputDeviceCount() > 1) ? portSheetAcceptPrompt() : "No Pad\n";
    }
    if (port_sheet_row_kind[row] == SHROW_MANAGELAYOUT)
    {
        return "\n";   /* an action, not a value */
    }
    if (port_sheet_row_kind[row] == SHROW_PLAYERPICK)
    {   /* the device is the line under it (SHROW_DEVNAME) */
        return "\n";
    }
    if (port_sheet_row_kind[row] == SHROW_GOBINDS || port_sheet_row_kind[row] == SHROW_GOSHEET
        || port_sheet_row_kind[row] == SHROW_ABOUT
        || port_sheet_row_kind[row] == SHROW_DEVNAME || port_sheet_row_kind[row] == SHROW_RESETBINDS
        || port_sheet_row_kind[row] == SHROW_RESETPAGE
        || port_sheet_row_kind[row] == SHROW_INFO || port_sheet_row_kind[row] == SHROW_DLACT)
    {
        return "\n";   /* a page, not a value, so no "press A" text */
    }
    if (port_sheet_row_kind[row] == SHROW_BINDDEV)
    {
        extern s32 portInputAssignActive(void);

        return "\n";   /* the name (or the prompt) is the line under it, SHROW_DEVNAME */
    }
    if (port_sheet_row_kind[row] == SHROW_BINDMODE)
    {   /* no longer gated on what the device looks like - see
         * portBindModeCanN64 in port_watchpages.c */
        return portBindModeIsN64(port_sheet_bind_dev) ? "N64\n" : "Port\n";
    }
    if (port_sheet_row_kind[row] == SHROW_CTRLSTYLE)
    {   /* Rare's own control style names; the 2.x styles appear twice, where P1 / P2 says whether
         * this pad is controller 1 or controller 2 of the pair. */
        static const char *const name[13] = {
            "Auto\n",
            "1.1 Honey\n", "1.2 Solitaire\n", "1.3 Kissy\n", "1.4 Goodnight\n",
            "2.1 Plenty P1\n", "2.1 Plenty P2\n", "2.2 Galore P1\n", "2.2 Galore P2\n",
            "2.3 Domino P1\n", "2.3 Domino P2\n", "2.4 Goodhead P1\n", "2.4 Goodhead P2\n"
        };
        const s32 v = portSheetStyleMenu(portInputDeviceStyleGet(port_sheet_bind_dev));

        return name[(v >= 0 && v <= 12) ? v : 0];
    }
    if (port_sheet_row_kind[row] == SHROW_BIND)
    {
        if (portBindCapturingRow(port_sheet_row_bind[row]))
        {
            *colour = PORT_SHEET_COL_PENDING;
            return "Press a Key\n";
        }
        return portBindValueText(port_sheet_bind_dev, port_sheet_row_bind[row]);
    }
    if (port_sheet_row_kind[row] == SHROW_DELLAYOUT)
    {   /* only one a player made: the shipped layouts are ours, and deleting
         * the one a pad is using would strand it on nothing */
        const s32 i = portSheetDelLayoutIdx();

        if (portInputDeviceCount() <= 1)
        {
            return "No Pad\n";
        }
        if (i < 0)
        {
            *colour = PORT_SHEET_COL_DIM;
            return "Built In\n";
        }
        return portSheetAcceptPrompt();
    }
    if (port_sheet_row_kind[row] == SHROW_LAYOUT)
    {
        static char text[72];
        const s32 i = portSheetListLive(row);

        if (portInputDeviceCount() <= 1)
        {
            return "No Pad\n";
        }
        sprintf(text, "%s\n", (i >= 0) ? portInputLayoutName(i) : "Default");
        return text;
    }
    if (port_sheet_row_kind[row] == SHROW_XHAIR)
    {
        const s32 i = portSheetListLive(row);

        return (i >= 0) ? port_xhair_name[i] : "Custom\n";
    }
    if (port_sheet_row_kind[row] == SHROW_RES)
    {
        return portSheetResLocked() ? "Display\n" : portSheetResText(portVideoResCurrent());
    }
    if (!portOptAvailable(port_sheet_row_opt[row]))
    {
        *colour = PORT_SHEET_COL_DIM;
    }
    return portOptValueText(port_sheet_row_opt[row]);
}

static const char *portSheetLabel(s32 row)
{
    if (port_sheet_row_kind[row] == SHROW_LAYOUT) return "Bind Config\n";
    if (port_sheet_row_kind[row] == SHROW_SAVELAYOUT) return "Save This Layout\n";
    if (port_sheet_row_kind[row] == SHROW_DELLAYOUT) return "Delete This Layout\n";
    if (port_sheet_row_kind[row] == SHROW_MANAGELAYOUT) return "Manage Config\n";
    if (port_sheet_row_kind[row] == SHROW_PLAYERPICK)
    {
        static char text[16];
        sprintf(text, "Player %d\n", (s32) (port_sheet_row_bind[row] + 1));
        return text;
    }
    if (port_sheet_row_kind[row] == SHROW_GOBINDS)
    {   /* the keyboard is not a controller */
        return (port_sheet_bind_dev == 0) ? "Rebind Inputs\n" : "Rebind Controller\n";
    }
    if (port_sheet_row_kind[row] == SHROW_GOSHEET) return portSheetPageLabel(port_sheet_row_bind[row]);
    if (port_sheet_row_kind[row] == SHROW_BINDDEV) return "Input Device\n";
    if (port_sheet_row_kind[row] == SHROW_RESETBINDS) return "Reset to Default\n";
    if (port_sheet_row_kind[row] == SHROW_RESETPAGE)
    {   /* FORK-103: Reset Settings names its sections; a page's own row says what it resets */
        return (port_sheet_kind == PORT_SHEET_IS_RESET) ? portSettingsResetName(port_sheet_row_bind[row])
             : (port_sheet_kind == PORT_SHEET_IRONSIGHTS) ? "Reset All Iron Sights\n" : "Reset This Page\n";
    }
    if (port_sheet_row_kind[row] == SHROW_INFO)
    {   /* FORK-052: a download page's description and status */
        const struct PortDownloadPage *dl = portSheetDownloadPage(port_sheet_kind);
        const char *line = dl != NULL ? dl->info_line(port_sheet_row_bind[row]) : NULL;

        return line != NULL ? line : "\n";
    }
    if (port_sheet_row_kind[row] == SHROW_DLACT)
    {   /* in capitals, as the folder's own rows are, inside a box (portSheetDrawRoundBox) */
        static char caps[40];
        const struct PortDownloadPage *dl = portSheetDownloadPage(port_sheet_kind);
        const char *text = dl != NULL ? dl->action_label(port_sheet_row_bind[row]) : "\n";
        s32 i;

        for (i = 0; text[i] != '\0' && i < (s32) sizeof(caps) - 1; i++)
        {
            caps[i] = (text[i] >= 'a' && text[i] <= 'z') ? (char) (text[i] - 'a' + 'A') : text[i];
        }
        caps[i] = '\0';
        return caps;
    }
    if (port_sheet_row_kind[row] == SHROW_DEVNAME)
    {   /* the device, or the assign prompt while one is armed; cut to the tabs.
         * bind = the player it names on the Control sheet, -1 = the page's own */
        extern s32 portInputAssignActive(void);
        const s32 q = port_sheet_row_bind[row];

        extern s32 portInputSlotDevice(s32 slot);   /* input_pc.c: -1 = nothing in that slot */

        if (q >= 0)
        {   /* the Control sheet: each player's own device (the prompt is on the player's page) */
            if (q > 0 && portInputSlotDevice(q) <= 0)
            {   /* NO INPUT: players 2-4 have only the pad in
                 * their own slot; the keyboard is player 1's, so an empty slot
                 * is no input, not "Mouse and Keyboard" */
                return "No Input\n";
            }
            return portSheetFitText(portInputDeviceLabel((q < 4) ? port_sheet_bind_dev_p[q] : 0), PORT_SHEET_DEVNAME_MAXW);
        }
        if (!portInputAssignActive() && port_sheet_player > 0 && portInputSlotDevice(port_sheet_player) <= 0)
        {
            return "No Input\n";   /* as on the Control sheet */
        }
        return portSheetFitText(portInputAssignActive() ? "Press a Button on the Device\n"
                                                        : portInputDeviceLabel(port_sheet_bind_dev),
                                PORT_SHEET_DEVNAME_MAXW);
    }
    if (port_sheet_row_kind[row] == SHROW_BINDMODE) return "Input Mode\n";
    if (port_sheet_row_kind[row] == SHROW_CTRLSTYLE) return "Control Style\n";
    if (port_sheet_row_kind[row] == SHROW_BIND) return portBindLabel(port_sheet_bind_dev, port_sheet_row_bind[row]);
    if (port_sheet_row_kind[row] == SHROW_XHAIR) return "Crosshair Colour\n";
    if (port_sheet_row_kind[row] == SHROW_RES) return "Resolution\n";
#ifdef GE_RETROACHIEVEMENTS
    if (port_sheet_row_kind[row] == SHROW_ABOUT && portSheetRaLine(row) >= 0)
    {   /* FORK-136: an achievement's title, which opens its page on the site.
         * Under the cursor, one that was pressed says what came of it. */
        const char *line = portRaGroupPage.info_line(portSheetRaLine(row));
        const char *says = (port_sheet_highlighted >= 0 && portSheetSlotRow(port_sheet_highlighted) == row
                            && !tab_prev_highlight && !tab_next_highlight && !tab_start_highlight)
                         ? portRaMenuListLineSays(portSheetRaLine(row)) : NULL;

        return says != NULL ? says : line != NULL ? line : "\n";
    }
    if (port_sheet_row_kind[row] == SHROW_ABOUT && port_sheet_row_bind[row] == 1)
    {   /* FORK-136: View on RetroAchievements, which says what came of a press */
        return portRaMenuSiteLabel();
    }
#endif
    if ((port_sheet_row_kind[row] == SHROW_OPT || port_sheet_row_kind[row] == SHROW_ABOUT)
        && port_sheet_row_label[row] != NULL) return port_sheet_row_label[row];
    return portOptLabel(port_sheet_row_opt[row]);
}

/* The least space between a label and its value, and the furthest right a
 * page's value column moves to keep it (228 is where Always Crosshair Size
 * already puts its value). */
#define PORT_SHEET_VALUE_GAP   12
#define PORT_SHEET_VALUE_X_MAX 228

/** The sheet's value column: PORT_SHEET_VALUE_X, or further right when a label
 * on any of its pages would come within the gap of it (Noclip View Distance).
 * The whole column moves, on every page alike, so the values still line up and
 * do not jump when the page turns. */
static s32 portSheetValueX(void)
{
    s32 x = PORT_SHEET_VALUE_X;
    s32 row;

    if (port_sheet_twocol)
    {
        return x;   /* its values are right-aligned to each column's edge */
    }
    for (row = 0; row < port_sheet_rows; row++)
    {
        const char *value;
        s32 colour = 0, th = 0, tw = 0;

        if (port_sheet_row_kind[row] == SHROW_OPT && portCrosshairSizeOption(port_sheet_row_opt[row]))
        {
            continue;   /* the crosshair size row keeps its own column */
        }
        value = portSheetValueText(row, &colour);
        if (value[0] == '\0' || value[0] == '\n')
        {
            continue;   /* a page or an action: no value to keep clear of */
        }
        textMeasure(&th, &tw, (char *) portSheetLabel(row), ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (PORT_SHEET_LABEL_X + tw + PORT_SHEET_VALUE_GAP > x)
        {
            x = PORT_SHEET_LABEL_X + tw + PORT_SHEET_VALUE_GAP;
        }
    }
    return (x > PORT_SHEET_VALUE_X_MAX) ? PORT_SHEET_VALUE_X_MAX : x;
}

/* ---- THE ON-SCREEN KEYBOARD ----------------------------------------------
 *
 * Adapted from Perfect Dark (menuitemKeyboardRender / menuitemKeyboardTick,
 * g_KeyboardKeys). The grid is ten columns wide: four rows of characters, a row
 * of four wide buttons inside the same ten columns, then the port's own "type
 * with keyboard" row.
 *
 *    0 1 2 3 4 5 6 7 8 9
 *    A B C D E F G H I J
 *    K L M N O P Q R S T
 *    U V W X Y Z _ ? ! .          _ = space
 *    [ DEL ][ CAPS ][CANCEL][ OK ]   spans 0-1, 2-4, 5-7, 8-9
 *    [      TYPE WITH KEYBOARD     ]
 *
 * Kept from PD:
 *   - the wide row uses the same ten columns, and sideways movement loops
 *     until the column is a button start, instead of a second coordinate system;
 *   - OK refuses an empty or all-spaces name, CANCEL does not;
 *   - while a real keyboard is typing, CAPS follows the real shift / caps
 *     state, so the letter shown is the letter the key would produce.
 *
 * Port-specific: it is drawn as a sheet overlay with the same paper panel and
 * CRT switch-on as the drop-down list, and while it is open the crosshair is
 * pinned and the sheet underneath takes no input.
 */
#define PORT_OSK_COLS     10
#define PORT_OSK_CHARROWS 4
#ifdef GE_TVOS
/* TV-003: no "type with keyboard" row. On tvOS it raised the system keyboard,
 * which the remote's presses never reach (the game takes them), so nothing
 * could be typed or the keyboard left. */
#define PORT_OSK_ROWS     5
#else
#define PORT_OSK_ROWS     6      /* 4 character rows + the wide row + "type with keyboard" */
#endif
#define PORT_OSK_ROW_WIDE 4
#define PORT_OSK_ROW_TYPE 5
/* Names are capped at 21 characters (+ terminator), deliberately more than the
 * field shows (about twelve of the widest glyph), so the field scrolls and
 * marks the overflow instead. */
#define PORT_OSK_MAXLEN   22
/* What the field shows when the head of the name has scrolled off. The
 * keyboard cannot type '<' - its charset is 0-9 A-Z space ? ! . - so this can
 * never be mistaken for part of the name, which a leading "..." could be. */
#define PORT_OSK_MORE     "<"
/* The keyboard font and cell size: GE_OSKFONT=small uses the watch's small font
 * (for split-screen sized panels), and the cells shrink with it. 18 units is
 * the wide default, since 16 was too narrow for the "TYPE WITH KEYBOARD" label. */
static s32 portOskSmallFont(void)
{
#ifdef TARGET_N64
    return 0;
#else
    extern char *getenv(const char *);
    static s32 v = -1;

    if (v < 0)
    {   /* The small font is the default; the panel is the same width either
         * way, and the name field always uses the frontend font because the
         * small font has no lowercase (GE_OSKFONT=large forces the old grid for
         * comparison). */
        const char *e = getenv("GE_OSKFONT");
        v = (e == NULL || (e[0] != 'l' && e[0] != 'L'));
    }
    return v;
#endif
}
/* FORK-136: a login's keyboard (port_osk_ext, below) draws its keys in the
 * frontend font whatever GE_OSKFONT says: a password's letters differ by
 * case, which the small font cannot show, and its @ is not legible there. */
static s32 port_osk_open;
static s32 port_osk_ext;
#define PORT_OSK_SMALL (portOskSmallFont() && !(port_osk_open && port_osk_ext))
#define PORT_OSK_CHARS (PORT_OSK_SMALL ? ptrFontBankGothicChars : ptrFontZurichBoldChars)
#define PORT_OSK_FONT  (PORT_OSK_SMALL ? ptrFontBankGothic : ptrFontZurichBold)
/* The cell is 20 wide in both fonts, so the name field (always drawn in the
 * frontend font) has room for twelve of the widest glyph. Only the width is
 * shared; the small font keeps its shorter cells so the panel fits a
 * split-screen viewport. */
#define PORT_OSK_CELL_W 20
#define PORT_OSK_CELL_H (PORT_OSK_SMALL ? 11 : 15)
/* the head holds the title and the name field, and the FIELD IS ALWAYS THE
 * FRONTEND FONT, so there has to be room for that font even when the grid
 * is drawn in the small one */
#define PORT_OSK_HEAD   (PORT_OSK_SMALL ? 32 : 36)
#define PORT_OSK_PAD    8   /* panel edge to the first cell */
#define PORT_OSK_COL_CAPS     0xA00000A0  /* caps is on */
#define PORT_OSK_COL_CAPS_HOT 0xD00000E0  /* ...and pointed at */

/**
 * Return the y to draw text at so its ink sits in the middle of a box, using
 * the glyph's own metrics, since frontPrintText's y is the top of the line.
 * `sample` is a representative character (the capitals and digits used here
 * share a baseline).
 */
static s32 portOskInkY(s32 boxTop, s32 boxH, char sample)
{
    const struct fontchar *fc = &PORT_OSK_CHARS[sample - 0x21];

    return boxTop + ((boxH - fc->height) / 2) - fc->baseline;
}
#define PORT_OSK_X0       0x37   /* the sheet's own label column */
#define PORT_OSK_Y0       0x52   /* room above for the title AND the name */

static const char port_osk_keys[PORT_OSK_CHARROWS][PORT_OSK_COLS] = {
    { '0','1','2','3','4','5','6','7','8','9' },
    { 'A','B','C','D','E','F','G','H','I','J' },
    { 'K','L','M','N','O','P','Q','R','S','T' },
    { 'U','V','W','X','Y','Z',' ','?','!','.' },
};
/* where each wide button starts, and how many columns it covers */
static const s32 port_osk_wide_col[4] = { 0, 2, 5, 8 };
static const s32 port_osk_wide_span[4] = { 2, 3, 3, 2 };
/* four characters each at most, so the wide buttons stay the same shape
 * whatever font draws them (hence BACK, not CANCEL) */
static const char *const port_osk_wide_text[4] = { "DEL\n", "CAPS\n", "BACK\n", "OK\n" };

/* The analog stick drives the keyboard selector in discrete steps (the
 * crosshair stays pinned), since most players reach for the stick, not the
 * D-pad. Its deadzone is much larger than the number ramp's so a resting thumb
 * never types a wrong character; a held push repeats faster the further it is
 * pushed. */
#define PORT_OSK_STICK_DEAD   18   /* of 70: a deliberate push, not a lean */
#define PORT_OSK_STICK_FULL   70
#define PORT_OSK_REPEAT_FIRST 0.34f /* held: the pause before it starts repeating */
#define PORT_OSK_REPEAT_SLOW  0.24f /* a push just past the deadzone */
#define PORT_OSK_REPEAT_FAST  0.07f /* a push to the rim */

/**
 * The step the stick is asking for this tick: 0 none, else 1 right, 2 left,
 * 3 down, 4 up. One axis only - a diagonal picks the axis it is pushed
 * hardest on, so a sloppy push never moves the selector twice.
 */
static s32 port_osk_stick_dir;       /* 0 none, else 1 right 2 left 3 down 4 up */
static f32 port_osk_stick_wait;      /* seconds until this held push steps again */

/**
 * Which way a player's stick is pushed right now (0 = deadzone, else 1 right 2
 * left 3 down 4 up). A button step marks the push as already seen, because W A
 * S D are bound to both the C buttons and the stick, and one key press would
 * otherwise step two or three times.
 */
static s32 portNavStickDir(s32 player)
{
    const s32 rawX = joyGetStickX(player);
    const s32 rawY = joyGetStickY(player);
    const s32 magX = (rawX < 0) ? -rawX : rawX;
    const s32 magY = (rawY < 0) ? -rawY : rawY;

    if (((magX < magY) ? magY : magX) <= PORT_OSK_STICK_DEAD)
    {
        return 0;
    }
    return (magX < magY) ? ((rawY > 0) ? 4 : 3) : ((rawX > 0) ? 1 : 2);
}

static s32 portOskStickStep(void)
{
    const s32 rawX = joyGetStickX(PLAYER_1);
    const s32 rawY = joyGetStickY(PLAYER_1);
    const s32 magX = (rawX < 0) ? -rawX : rawX;
    const s32 magY = (rawY < 0) ? -rawY : rawY;
    s32 dir;
    s32 mag;
    f32 t;

    if (magX < magY)
    {
        mag = magY;
        dir = (rawY > 0) ? 4 : 3;   /* N64 stick Y is positive UP */
    }
    else
    {
        mag = magX;
        dir = (rawX > 0) ? 1 : 2;
    }
    if (mag <= PORT_OSK_STICK_DEAD)
    {   /* released: the next push steps at once rather than waiting */
        port_osk_stick_dir = 0;
        port_osk_stick_wait = 0.0f;
        return 0;
    }
    if (dir != port_osk_stick_dir)
    {   /* a NEW push, or one that changed direction: step now */
        port_osk_stick_dir = dir;
        port_osk_stick_wait = PORT_OSK_REPEAT_FIRST;
        return dir;
    }
    port_osk_stick_wait -= (f32) g_GlobalTimerDelta / 60.0f;   /* delta is in 60Hz FIELDS */
    if (port_osk_stick_wait > 0.0f)
    {
        return 0;
    }
    if (mag > PORT_OSK_STICK_FULL)
    {
        mag = PORT_OSK_STICK_FULL;
    }
    t = (f32) (mag - PORT_OSK_STICK_DEAD) / (f32) (PORT_OSK_STICK_FULL - PORT_OSK_STICK_DEAD);
    port_osk_stick_wait = PORT_OSK_REPEAT_SLOW + (PORT_OSK_REPEAT_FAST - PORT_OSK_REPEAT_SLOW) * t;
    return dir;
}

static s32 port_osk_open;
static s32 port_osk_row;
static s32 port_osk_col;
static s32 port_osk_caps = 1;
static s32 port_osk_caps_real = -1;  /* FORK-142: the real keyboard's Shift and Caps Lock at the last typing tick, -1 none */
static s32 port_osk_typing;          /* a real keyboard owns it */
static f32 port_osk_cursor_h;        /* the cursor at the last tick: hover picks only on MOTION */
static f32 port_osk_cursor_v;
static s32 port_osk_done;            /* 1 = OK, -1 = cancelled, 0 = still going */
/* FORK-136 RA-004: a RetroAchievements login is typed here too. A password
 * needs what a name does not: more length, every printable ASCII character
 * and a field that does not show it. So the keyboard has an extended form
 * (portOskOpenExt): the wide row gains SYM, which changes the letters for
 * the marks (port_ra_pages.h's keys), a real keyboard may type any printable
 * character, and a masked field shows a star for each character, the one
 * last picked from the grid plain for a second. The name keyboard is as it
 * was. */
#ifdef GE_RETROACHIEVEMENTS
#define PORT_OSK_BUFLEN   128
#else
#define PORT_OSK_BUFLEN   PORT_OSK_MAXLEN
#endif
static char port_osk_text[PORT_OSK_BUFLEN];
static char port_osk_title[32];
static s32 port_osk_limit = PORT_OSK_MAXLEN;   /* this use's field: characters and the terminator */
static s32 port_osk_ext;             /* 0 the name keyboard, 1 extended, 2 extended and masked */
static s32 port_osk_sym;             /* extended: the marks' layer is up */
static f32 port_osk_reveal;          /* masked: seconds the last character still shows plain */

static s32 portOskWideCount(void)
{
    return port_osk_ext ? 5 : 4;
}

/* where wide button b starts, and how many columns it covers */
static s32 portOskWideCol(s32 b)
{
    return port_osk_ext ? b * 2 : port_osk_wide_col[b];
}

static s32 portOskWideSpan(s32 b)
{
    return port_osk_ext ? 2 : port_osk_wide_span[b];
}

/* what wide button b does: 0 DEL, 1 CAPS, 2 SYM, 3 BACK, 4 OK */
static s32 portOskWideAct(s32 b)
{
    return (port_osk_ext || b < 2) ? b : b + 1;
}

static const char *portOskWideText(s32 b)
{
    static const char *const ext[5] = { "DEL\n", "CAPS\n", "SYM\n", "BACK\n", "OK\n" };

    return port_osk_ext ? ext[b] : port_osk_wide_text[b];
}

/* the character a cell types, 0 for an empty cell of the marks' layer */
static char portOskKey(s32 row, s32 col)
{
#ifdef GE_RETROACHIEVEMENTS
    if (port_osk_ext)
    {
        return portRaPagesKey(port_osk_sym, row, col);
    }
#endif
    return port_osk_keys[row][col];
}
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
static s32 port_osk_web_finish;      /* the phone keyboard's Done (1) / Cancel (-1), for the next tick */
#endif

#ifdef GE_VIDEO
extern void portTextInputStart(void);
extern void portTextInputStop(void);
extern void portTextInputPoll(char *chr, s32 *key);
extern s32 portVideoCapsState(void);   /* 1 = shift or caps is on right now */
#define PORTTEXT_BACKSPACE 1
#define PORTTEXT_ACCEPT    2
#define PORTTEXT_CANCEL    3
#else
#define portTextInputStart()
#define portTextInputStop()
#define portTextInputPoll(c, k) do { if (c) *(c) = 0; if (k) *(k) = 0; } while (0)
#define portVideoCapsState() 0
#define PORTTEXT_BACKSPACE 1
#define PORTTEXT_ACCEPT    2
#define PORTTEXT_CANCEL    3
#endif

static void portOskClose(void)
{
    if (port_osk_typing)
    {
        portTextInputStop();
        port_osk_typing = FALSE;
    }
    port_osk_open = FALSE;
}

/** Open it with `start` already in the field (NULL = empty). */
static void portOskOpen(const char *title, const char *start)
{
    portOskClose();
    port_osk_open = TRUE;
    port_osk_done = 0;
    port_osk_row = 1;
    port_osk_col = 0;
    port_osk_caps = 1;
    port_osk_caps_real = -1;
    port_osk_limit = PORT_OSK_MAXLEN;
    port_osk_ext = 0;
    port_osk_sym = 0;
    port_osk_reveal = 0.0f;
    port_osk_stick_dir = 0;
    port_osk_stick_wait = 0.0f;
    port_osk_cursor_h = cursor_h_pos;
    port_osk_cursor_v = cursor_v_pos;
#ifndef TARGET_N64
    {   /* the click that opened it must not press a cell */
        extern s32 portMouseClickPressed(void);

        (void) portMouseClickPressed();
    }
#endif
    snprintf(port_osk_title, sizeof(port_osk_title), "%s", (title != NULL) ? title : "NAME");
    snprintf(port_osk_text, PORT_OSK_MAXLEN, "%s", (start != NULL) ? start : "");
#if defined(GE_VIDEO) && !defined(GE_TVOS)
    {   /* FORK-142: a player whose last press was a key or a mouse button
         * types straight away; a controller or a touch tap starts on the
         * grid. Not on an Apple TV, where typing raises the system's keyboard
         * (the note at PORT_OSK_ROWS). */
        extern s32 portInputP1TypesAtOpen(void);

        if (portInputP1TypesAtOpen())
        {
            port_osk_typing = TRUE;
            portTextInputStart();
        }
    }
#endif
}

#ifdef GE_RETROACHIEVEMENTS
/** FORK-136: the extended keyboard, for a field of limit - 1 characters. */
static void portOskOpenExt(const char *title, const char *start, s32 limit, s32 masked)
{
    char seed[PORT_OSK_BUFLEN];

    snprintf(seed, sizeof(seed), "%s", (start != NULL) ? start : "");
    portOskOpen(title, NULL);
    port_osk_ext = masked ? 2 : 1;
    port_osk_limit = (limit > PORT_OSK_BUFLEN) ? PORT_OSK_BUFLEN : limit;
    snprintf(port_osk_text, (size_t) port_osk_limit, "%s", seed);
    memset(seed, 0, sizeof(seed));
}
#endif

/** PD's rule: OK is refused on nothing, or on nothing but spaces. */
static s32 portOskTextUsable(void)
{
    s32 i;

    for (i = 0; port_osk_text[i] != '\0'; i++)
    {
        if (port_osk_text[i] != ' ')
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void portOskAppend(char c)
{
    const s32 n = (s32) strlen(port_osk_text);

    if (n < port_osk_limit - 1)
    {
        port_osk_text[n] = c;
        port_osk_text[n + 1] = '\0';
    }
}

static void portOskBackspace(void)
{
    const s32 n = (s32) strlen(port_osk_text);

    if (n > 0)
    {
        port_osk_text[n - 1] = '\0';
    }
}

/** The wide button under a column, 0..3 (0..4 on the extended keyboard). */
static s32 portOskWideAt(s32 col)
{
    s32 i;

    for (i = portOskWideCount() - 1; i >= 0; i--)
    {
        if (col >= portOskWideCol(i))
        {
            return i;
        }
    }
    return 0;
}

/** Press whatever the cursor is on. */
static void portOskPress(void)
{
    if (port_osk_row < PORT_OSK_CHARROWS)
    {
        char c = portOskKey(port_osk_row, port_osk_col);

        if (c == '\0')
        {   /* an empty cell of the marks' layer */
            return;
        }
        /* The small font has only one case, so the name field is drawn in the frontend font
         * and CAPS gets a lit background, keeping the case always visible. */
        if (!port_osk_caps && c >= 'A' && c <= 'Z')
        {
            c = (char) (c - 'A' + 'a');
        }
        {   /* FORK-142: shown plain for its second only if it went in; a
             * pick on a full field shows nothing of what is there */
            const s32 before = (s32) strlen(port_osk_text);

            portOskAppend(c);
            if ((s32) strlen(port_osk_text) > before)
            {
                port_osk_reveal = 1.0f;
            }
        }
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        return;
    }
    if (port_osk_row == PORT_OSK_ROW_TYPE)
    {
        port_osk_typing = !port_osk_typing;
        if (port_osk_typing)
        {
            portTextInputStart();
        }
        else
        {
            portTextInputStop();
        }
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        return;
    }
    switch (portOskWideAct(portOskWideAt(port_osk_col)))
    {
    case 0:
        portOskBackspace();
        port_osk_reveal = 0.0f;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        break;
    case 1:
        port_osk_caps = !port_osk_caps;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        break;
    case 2:
        port_osk_sym = !port_osk_sym;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        break;
    case 3:
        port_osk_done = -1;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
        break;
    default:
        if (portOskTextUsable())
        {
            port_osk_done = 1;
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        break;
    }
}

/** Screen box of a cell. */
static void portOskCellBox(s32 row, s32 col, s32 *x0, s32 *y0, s32 *w)
{
    s32 span = 1;

    if (row == PORT_OSK_ROW_WIDE)
    {
        const s32 b = portOskWideAt(col);
        col = portOskWideCol(b);
        span = portOskWideSpan(b);
    }
    else if (row == PORT_OSK_ROW_TYPE)
    {
        col = 0;
        span = PORT_OSK_COLS;
    }
    *x0 = PORT_OSK_X0 + col * PORT_OSK_CELL_W;
    *y0 = PORT_OSK_Y0 + row * PORT_OSK_CELL_H;
    *w = span * PORT_OSK_CELL_W;
}

/** One frame. Returns 1 when it has closed; the caller then reads the text. */
static s32 portOskTick(void)
{
#ifdef GE_VIDEO
    /* the mouse's own buttons are the click path below; taken as Z as well
     * (Mouse Left's default bind) they pressed the cell a second time */
    extern u16 portMouseBindMask(void);
    const s32 press = joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON) & ~portMouseBindMask();
#else
    const s32 press = joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON);
#endif
    s32 moved = 0;

    if (!port_osk_open)
    {
        return 0;
    }
    if (port_osk_reveal > 0.0f)
    {
        port_osk_reveal -= (f32) g_GlobalTimerDelta / 60.0f;
    }

#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    if (port_osk_web_finish != 0)
    {   /* the browser's phone-keyboard field answered: OK keeps the grid's rule */
        const s32 ok = port_osk_web_finish > 0;

        port_osk_web_finish = 0;
        if (!ok)
        {
            port_osk_done = -1;
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
        }
        else if (portOskTextUsable())
        {
            port_osk_done = 1;
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
    }
#endif

    if (port_osk_typing)
    {   /* a real keyboard owns the text; the grid still shows where it is */
        const s32 real = portVideoCapsState();
        s32 typed = 0;

        /* FORK-142: everything typed since the last tick, oldest first, so a
         * paste lands at once; nothing after the key that closes it */
        while (port_osk_done == 0)
        {
            char c = 0;
            s32 key = 0;

            portTextInputPoll(&c, &key);
            if (c == 0 && key == 0)
            {
                break;
            }
            typed = 1;
            /* nothing a real key does shows a masked character: not a typed
             * or pasted one, nor the one a Backspace uncovers while the
             * grid's last pick still shows */
            port_osk_reveal = 0.0f;
            /* a name's three marks are refused, a login's field takes every
             * printable character (portOskTypedCharTaken; FORK-136) */
            if (portOskTypedCharTaken(c, port_osk_ext, port_osk_text[0] == '\0'))
            {
                portOskAppend(c);
            }
            if (key == PORTTEXT_BACKSPACE)
            {
                portOskBackspace();
            }
            else if (key == PORTTEXT_ACCEPT && portOskTextUsable())
            {
                port_osk_done = 1;
            }
            else if (key == PORTTEXT_CANCEL)
            {
                port_osk_done = -1;
            }
        }
        /* the CAPS button stays the grid's until the real keys have
         * something to say (portOskCapsFollow) */
        port_osk_caps = portOskCapsFollow(port_osk_caps, real, port_osk_caps_real, typed);
        port_osk_caps_real = real;
    }
    else
    {
        port_osk_caps_real = -1;
    }

    {   /* D-pad and C buttons step once per press; the stick repeats while
         * held. Buttons win a tie so a resting stick cannot swallow a press. */
        s32 step = 0;

        if (joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD | R_CBUTTONS))
        {
            step = 1;
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD | L_CBUTTONS))
        {
            step = 2;
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, D_JPAD | D_CBUTTONS))
        {
            step = 3;
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, U_JPAD | U_CBUTTONS))
        {
            step = 4;
        }
        if (step != 0)
        {   /* the stick's push, if there is one, is ALREADY SEEN - it is very
             * likely this same key (portNavStickDir). This used to disarm the
             * stick instead (dir = 0), which made a held W a new push on the
             * next tick: two steps a press, three if held. */
            port_osk_stick_dir = portNavStickDir(PLAYER_1);
            port_osk_stick_wait = PORT_OSK_REPEAT_FIRST;
        }
        else
        {
            step = portOskStickStep();
        }
        switch (step)
        {
        case 1:
            if (port_osk_row == PORT_OSK_ROW_WIDE)
            {   /* the NEXT button's start: col + 1 is still inside this
                 * button, and the snap below took it straight back */
                const s32 b = portOskWideAt(port_osk_col);

                port_osk_col = portOskWideCol(b) + portOskWideSpan(b);
            }
            else
            {
                port_osk_col++;
            }
            moved = 1;
            break;
        case 2: port_osk_col--; moved = 1; break;
        case 3: port_osk_row = (port_osk_row + 1) % PORT_OSK_ROWS; moved = 1; break;
        case 4: port_osk_row = (port_osk_row + PORT_OSK_ROWS - 1) % PORT_OSK_ROWS; moved = 1; break;
        default: break;
        }
    }
    if (port_osk_col < 0) port_osk_col = PORT_OSK_COLS - 1;
    if (port_osk_col >= PORT_OSK_COLS) port_osk_col = 0;
    if (port_osk_row == PORT_OSK_ROW_WIDE)
    {   /* PD's rule: land on a button START, whichever way we came */
        port_osk_col = portOskWideCol(portOskWideAt(port_osk_col));
    }
    else if (port_osk_row == PORT_OSK_ROW_TYPE)
    {
        port_osk_col = 0;
    }
    if (moved)
    {
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
    }

#ifndef TARGET_N64
    {   /* The mouse points and clicks on the keyboard, hit-tested against the
         * mouse's own position (portMouseMenuPos), since the cursor is pinned.
         * Hover only follows mouse motion so a resting pointer never overrides
         * the pad, while clicks are read every tick and always press the cell
         * under the pointer. */
        extern s32 portMouseMenuPos(f32 *x, f32 *y, f32 l, f32 t, f32 w, f32 h);
        extern s32 portMouseClickPressed(void);
        const s32 clicked = portMouseClickPressed();
        s32 stirred = 0;
        f32 mgx = 0.0f;
        f32 mgy = 0.0f;
        s32 r, c, x0, y0, w;

        extern s32 portConIsOpen(void);

        if (!portConIsOpen()   /* console open = neutral pointer */
            && portMouseMenuPos(&mgx, &mgy, getPlayer_c_screenleft(), getPlayer_c_screentop(),
                             getPlayer_c_screenwidth(), getPlayer_c_screenheight()))
        {
            stirred = (mgx != port_osk_cursor_h) || (mgy != port_osk_cursor_v);
            port_osk_cursor_h = mgx;
            port_osk_cursor_v = mgy;
        }
        mgx = port_osk_cursor_h;
        mgy = port_osk_cursor_v;
        for (r = 0; (stirred || clicked) && r < PORT_OSK_ROWS; r++)
        {
            for (c = 0; c < PORT_OSK_COLS; c++)
            {
                portOskCellBox(r, c, &x0, &y0, &w);
                if (mgx >= (f32) x0 && mgx < (f32) (x0 + w)
                    && mgy >= (f32) y0 && mgy < (f32) (y0 + PORT_OSK_CELL_H))
                {
                    port_osk_row = r;
                    port_osk_col = (r == PORT_OSK_ROW_WIDE) ? portOskWideCol(portOskWideAt(c))
                                 : (r == PORT_OSK_ROW_TYPE) ? 0 : c;
                    if (clicked)
                    {
                        portOskPress();
                        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
                    }
                    /* ONE hit: a wide button's box is the same for every
                     * column it spans, so DEL deleted two and CAPS flipped
                     * back */
                    r = PORT_OSK_ROWS;
                    break;
                }
            }
        }
    }
#endif

    if (press)
    {
        portOskPress();
    }
    else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
    {
        port_osk_done = -1;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
    }

    if (port_osk_done != 0)
    {
        portOskClose();
        return 1;
    }
    return 0;
}

static Gfx *portOskDraw(Gfx *DL)
{
    s32 x0, y0, w;
    s32 r, c;
    s32 x, y, th, tw;
    char label[8];

    /* the panel: the sheet's own paper with a dark edge, like the drop-down */
    DL = microcode_constructor_related_to_menus(DL, PORT_OSK_X0 - PORT_OSK_PAD, PORT_OSK_Y0 - PORT_OSK_HEAD,
            PORT_OSK_X0 + PORT_OSK_COLS * PORT_OSK_CELL_W + PORT_OSK_PAD,
            PORT_OSK_Y0 + PORT_OSK_ROWS * PORT_OSK_CELL_H + 3, PORT_SHEET_COL_LIST_EDGE);
    DL = microcode_constructor_related_to_menus(DL, PORT_OSK_X0 - PORT_OSK_PAD + 1, PORT_OSK_Y0 - PORT_OSK_HEAD + 1,
            PORT_OSK_X0 + PORT_OSK_COLS * PORT_OSK_CELL_W + PORT_OSK_PAD - 1,
            PORT_OSK_Y0 + PORT_OSK_ROWS * PORT_OSK_CELL_H + 2, PORT_SHEET_COL_LIST_BG);
    DL = microcode_constructor(DL);

    /* title on one line, the name being typed on its own below it - they
     * collided when the name sat beside a title of any length */
    x = PORT_OSK_X0;
    y = PORT_OSK_Y0 - PORT_OSK_HEAD + 3;
#ifdef GE_RETROACHIEVEMENTS
    if (port_osk_ext)
    {   /* FORK-136: the title in the small font, which its length needs, and
         * in its place the name of a key the game's fonts draw like another
         * while the selector is on one */
        const char *name = (port_osk_row < PORT_OSK_CHARROWS)
                               ? portRaPagesKeyName(portOskKey(port_osk_row, port_osk_col)) : NULL;
        char head[40];

        if (name != NULL)
        {
            snprintf(head, sizeof(head), "KEY: %s\n", name);
        }
        else
        {
            snprintf(head, sizeof(head), "%s", port_osk_title);
        }
        DL = frontPrintText(DL, &x, &y, head, ptrFontBankGothicChars, ptrFontBankGothic, 0xFF, viGetX(), viGetY(), 0, 0);
    }
    else
#endif
    DL = frontPrintText(DL, &x, &y, port_osk_title, PORT_OSK_CHARS, PORT_OSK_FONT, 0xFF, viGetX(), viGetY(), 0, 0);
    {
        char field[PORT_OSK_BUFLEN + 8];   /* the name, the caret, the marker, the newline */
        const s32 fy = PORT_OSK_Y0 - (PORT_OSK_HEAD / 2) + 1;

        /* Always the frontend font, so the name reads back with its real
         * capitalisation; when it is too long the field shows the tail (keeping
         * the caret visible) with a marker on the left, whose width is reserved
         * before trimming so it never pushes the caret out. */
        {
            const s32 room = PORT_OSK_COLS * PORT_OSK_CELL_W - 8;
            char raw[PORT_OSK_BUFLEN + 3];
            char *shown = raw;
            s32 fh, fw;

#ifdef GE_RETROACHIEVEMENTS
            if (port_osk_ext == 2)
            {   /* FORK-136: a password is never drawn */
                char stars[PORT_OSK_BUFLEN];

                portRaPagesMasked(stars, sizeof(stars), port_osk_text, port_osk_reveal > 0.0f);
                sprintf(raw, "%s_\n", stars);
                memset(stars, 0, sizeof(stars));
            }
            else
#endif
            sprintf(raw, "%s_\n", port_osk_text);   /* _ is the caret */
            textMeasure(&fh, &fw, shown, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
            if (fw <= room)
            {
                sprintf(field, "%s", raw);
            }
            else
            {
                s32 mh, mw;

                textMeasure(&mh, &mw, PORT_OSK_MORE "\n", ptrFontZurichBoldChars, ptrFontZurichBold, 0);
                while ((mw + fw) > room && shown[0] != '\0' && shown[1] != '\0')
                {
                    shown++;
                    textMeasure(&fh, &fw, shown, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
                }
                sprintf(field, "%s%s", PORT_OSK_MORE, shown);
            }
        }
        DL = microcode_constructor_related_to_menus(DL, PORT_OSK_X0, fy - 2,
                PORT_OSK_X0 + PORT_OSK_COLS * PORT_OSK_CELL_W - 2, fy + 14, 0x00000040);
        x = PORT_OSK_X0 + 3;
        y = fy - 2 + (((16) - ptrFontZurichBoldChars['A' - 0x21].height) / 2)
          - ptrFontZurichBoldChars['A' - 0x21].baseline;   /* ink centred, as the cells are */
        DL = frontPrintText(DL, &x, &y, field, ptrFontZurichBoldChars, ptrFontZurichBold, -1, viGetX(), viGetY(), 0, 0);
    }

    for (r = 0; r < PORT_OSK_ROWS; r++)
    {
        for (c = 0; c < PORT_OSK_COLS; c++)
        {
            const s32 hot = (r == port_osk_row)
                && ((r == PORT_OSK_ROW_WIDE) ? (portOskWideAt(c) == portOskWideAt(port_osk_col))
                  : (r == PORT_OSK_ROW_TYPE) ? 1 : (c == port_osk_col));
            char *text = label;

            if (r == PORT_OSK_ROW_WIDE)
            {
                if (c != portOskWideCol(portOskWideAt(c)))
                {
                    continue;   /* a wide button is drawn once, at its start */
                }
                text = (char *) portOskWideText(portOskWideAt(c));
            }
            else if (r == PORT_OSK_ROW_TYPE)
            {
                if (c != 0)
                {
                    continue;
                }
                text = port_osk_typing ? "TYPING - PRESS TO STOP\n" : "TYPE WITH KEYBOARD\n";
            }
            else
            {
                label[0] = portOskKey(r, c);
                if (label[0] == '\0')
                {   /* an empty cell: only the cursor's band shows there */
                    label[0] = ' ';
                }
                if (!port_osk_caps && label[0] >= 'A' && label[0] <= 'Z')
                {
                    label[0] = (char) (label[0] - 'A' + 'a');
                }
                label[1] = '\n';
                label[2] = '\0';
            }

            {   /* CAPS (lit red) and TYPE WITH KEYBOARD stay lit while on,
                 * since in the small font the letters can't show the case; a
                 * brighter shade marks the cell also under the cursor. */
                const s32 caps_lit = (r == PORT_OSK_ROW_WIDE
                                      && ((portOskWideAct(portOskWideAt(c)) == 1 && port_osk_caps)
                                          || (portOskWideAct(portOskWideAt(c)) == 2 && port_osk_sym)));
                const s32 type_lit = (r == PORT_OSK_ROW_TYPE && port_osk_typing);
                /* the flag is separate from the colour ON PURPOSE: a colour with the
                 * red byte set does not fit in an s32 as a positive number, so a
                 * "band < 0 means none" sentinel silently swallowed every red one */
                u32 band = 0;
                s32 banded = TRUE;

                if (caps_lit)
                {
                    band = hot ? PORT_OSK_COL_CAPS_HOT : PORT_OSK_COL_CAPS;
                }
                else if (hot)
                {
                    band = PORT_SHEET_COL_LIST_HOT;
                }
                else if (type_lit)
                {
                    band = 0x00000070;
                }
                else
                {
                    banded = FALSE;
                }

                portOskCellBox(r, c, &x0, &y0, &w);
                if (banded)
                {
                    DL = microcode_constructor_related_to_menus(DL, x0, y0 - 1, x0 + w - 2,
                            y0 + PORT_OSK_CELL_H - 2, band);
                }
                textMeasure(&th, &tw, text, PORT_OSK_CHARS, PORT_OSK_FONT, 0);
                x = x0 + ((w - 2 - tw) / 2);
                y = portOskInkY(y0 - 1, PORT_OSK_CELL_H - 1, 'A');
                DL = frontPrintText(DL, &x, &y, text, PORT_OSK_CHARS, PORT_OSK_FONT,
                        banded ? -1 : 0xFF, viGetX(), viGetY(), 0, 0);
            }
        }
    }
    DL = microcode_constructor(DL);
    return DL;
}

/* ---- the list ---- */

/* The watch's scroll rule (portWatchDropScrollFollow, PORTWATCH_DROP_MARGIN):
 * keep two entries visible on either side of the highlight, so it stops on the
 * third row from an edge and the list scrolls under it (pad and keys only; the
 * mouse hovers and the wheel scrolls directly). */
#define PORT_SHEET_LIST_MARGIN 2

static void portSheetListScrollFollow(void)
{
    const s32 count = portSheetListCount(port_sheet_list_row);
    /* a window too short to hold a margin both sides and a row between them
     * (it never is today - a list only scrolls past thirteen) gets a smaller one */
    const s32 margin = (port_sheet_list_vis > PORT_SHEET_LIST_MARGIN * 2) ? PORT_SHEET_LIST_MARGIN
                                                                        : (port_sheet_list_vis - 1) / 2;

    if (port_sheet_list_idx - margin < port_sheet_list_scroll)
    {
        port_sheet_list_scroll = port_sheet_list_idx - margin;
    }
    else if (port_sheet_list_idx + margin >= port_sheet_list_scroll + port_sheet_list_vis)
    {
        port_sheet_list_scroll = port_sheet_list_idx + margin - port_sheet_list_vis + 1;
    }
    if (port_sheet_list_scroll > count - port_sheet_list_vis) port_sheet_list_scroll = count - port_sheet_list_vis;
    if (port_sheet_list_scroll < 0) port_sheet_list_scroll = 0;
}

/**
 * Open the row's list. The window is as tall as the sheet allows (every
 * slot line, thirteen), and it is parked so the entry in use lands on the
 * row's own line where it can - the watch's anchor rule - scrolling the
 * contents rather than moving the window.
 */
static void portSheetListOpen(s32 row, s32 slot)
{
    const s32 count = portSheetListCount(row);
    const s32 rowy = portSheetSlotY(slot);
    const s32 ymax = PORT_SHEET_LAST_Y; /* the sheet's last line, either layout */
    s32 live;
    s32 top;
    s32 at;

    if (count <= 0)
    {
        return;
    }
    portSheetRampEnd();
    live = portSheetPending(row);
    if (live < 0) live = portSheetListLive(row);
    if (live < 0 && port_sheet_row_kind[row] == SHROW_OPT)
    {
        live = portOptValueIndexNear(port_sheet_row_opt[row], 0);   /* 165 opens on 180, never on Hardware */
    }
    if (live < 0) live = 0;
    port_sheet_list_row = row;
    port_sheet_list_slot = slot;
    port_sheet_list_vis = (count < PORT_SHEET_LIST_LINES) ? count : PORT_SHEET_LIST_LINES;
    port_sheet_list_idx = live;
    top = rowy - live * PORT_SHEET_ROW_PITCH;
    if (top > ymax - (port_sheet_list_vis - 1) * PORT_SHEET_ROW_PITCH)
    {
        top = ymax - (port_sheet_list_vis - 1) * PORT_SHEET_ROW_PITCH;
    }
    if (top < PORT_SHEET_ROW_Y0)
    {
        top = PORT_SHEET_ROW_Y0;
    }
    at = (rowy - top) / PORT_SHEET_ROW_PITCH;
    if (at < 0) at = 0;
    if (at > port_sheet_list_vis - 1) at = port_sheet_list_vis - 1;
    port_sheet_list_scroll = live - at;
    port_sheet_list_top = top;
    portSheetListScrollFollow();
    port_sheet_list_anim = 0.0f;
    port_sheet_list_closing = FALSE;
}

static void portSheetListClose(void)
{
    if (port_sheet_list_row >= 0)
    {
        port_sheet_list_closing = TRUE;
    }
}

static void portSheetListCloseNow(void)
{
    port_sheet_list_row = -1;
    port_sheet_list_closing = FALSE;
    port_sheet_list_anim = 0.0f;
}

/** The CRT switch-on, advanced once per 60 Hz field banked here from
  * portTickDelta; closing runs it back down and then the list is gone.
 * Not portWatchMenuField(): only MoveBond advances that, so in the frontend it
 * is often stale (0), and the list would never draw yet still own the sheet's
 * input. */
static void portSheetListAnimTick(void)
{
    static f32 field;   /* fields banked, the bondview2.c accumulator's rule */

    if (port_sheet_list_row < 0)
    {
        return;
    }
    field += portTickDelta;
    if (field > 4.0f) field = 4.0f;
    /* EVERY whole field banked: at Max FPS 30 a tick carries two, and
     * spending one per tick ran the animation at half speed */
    while (field >= 1.0f)
    {
        field -= 1.0f;
        if (!port_sheet_list_closing)
        {
            port_sheet_list_anim += (port_sheet_list_anim < 1.0f) ? PORT_SHEET_ANIM_W : PORT_SHEET_ANIM_H;
            if (port_sheet_list_anim > 2.0f) port_sheet_list_anim = 2.0f;
        }
        else
        {
            port_sheet_list_anim -= (port_sheet_list_anim > 1.0f) ? PORT_SHEET_ANIM_H : PORT_SHEET_ANIM_W;
            if (port_sheet_list_anim <= 0.0f)
            {
                portSheetListCloseNow();
                field = 0.0f;
                return;
            }
        }
    }
}

/** The open list's box: x0/y0 of its first entry, its width, entries shown. */
static void portSheetListBox(s32 *x0, s32 *y0, s32 *w, s32 *vis)
{
    const s32 count = portSheetListCount(port_sheet_list_row);
    s32 wid = 0;
    s32 i;

    for (i = 0; i < count; i++)
    {
        s32 th = 0, tw = 0;
        textMeasure(&th, &tw, (char *) portSheetListTextAt(port_sheet_list_row, i), ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        if (tw > wid) wid = tw;
    }
    wid += PORT_SHEET_LIST_PAD * 2;
    if (count > port_sheet_list_vis)
    {
        wid += 8; /* a gutter for the more-above / more-below marks */
    }
    *x0 = portSheetValueX() - PORT_SHEET_LIST_PAD;
    *y0 = port_sheet_list_top;
    *w = wid;
    *vis = port_sheet_list_vis;
}

/** The heading. The two CONTROL sub-pages say WHOSE controls they are - one
 * "PLAYER" on four identical-looking pages would be a good way to rebind the
 * wrong pad. */
static const char *portSheetTitle(void)
{
    static char text[24];

    if (port_sheet_kind == PORT_SHEET_PLAYER)
    {
        sprintf(text, "PLAYER %d\n", (s32) (port_sheet_player + 1));
        return text;
    }
    if (port_sheet_kind == PORT_SHEET_BINDS)
    {
        sprintf(text, "P%d REBIND\n", (s32) (port_sheet_player + 1));
        return text;
    }
#ifdef GE_RETROACHIEVEMENTS
    if (port_sheet_kind == PORT_SHEET_IS_RA_GROUP)
    {   /* FORK-136: the group's name, in the titles' capitals */
        const char *name = portRaMenuGroupTitle();
        s32 i;

        for (i = 0; name[i] != '\0' && i < (s32) sizeof(text) - 1; i++)
        {
            text[i] = (name[i] >= 'a' && name[i] <= 'z') ? (char) (name[i] - 'a' + 'A') : name[i];
        }
        text[i] = '\0';
        return text;
    }
#endif
    return port_sheet_title[port_sheet_kind];
}

/** Back to the Options folder, pending picks thrown away, the pad cursor on the row (or the tab) that opened this sheet.
 * tohub: PREVIOUS / B off a page that a hub opened goes back to that hub; the OPTIONS tab (FALSE) goes to the folder's rows. */
static void portSheetLeave(s32 tohub)
{
    s32 root;

    portOskClose();
    portSheetEditEnd(TRUE);
    portSheetPendingClear();
    portSheetListCloseNow();
    /* the OPTIONS tab leaves from any depth: the folder row is the chain's
     * ROOT, not this sub-sheet */
    root = (port_sheet_depth > 0) ? port_sheet_parent[0] : port_sheet_kind;
    if (port_sheet_from_filesel && tohub)
    {   /* FORK-117: What's New opened from the file-select notice: PREVIOUS / B
         * goes back there, and the OPTIONS tab still opens the folder */
        port_sheet_from_filesel = FALSE;
        frontChangeMenu(MENU_FILE_SELECT, FALSE);
        return;
    }
    if (root == PORT_SHEET_MPOPTS)
    {   /* opened from the MP setup screen, not the folder: back there, onto
         * the row that opened it (its band starts at 0x105) */
        frontChangeMenu(MENU_MP_OPTIONS, FALSE);
        if (frontCursorSnapAllowed())
        {
            cursor_h_pos = 126.0f;
            cursor_v_pos = (f32) (0x105 + 6);
        }
        return;
    }
    if (port_options_hub >= 0 && tohub)
    {
        port_options_keep_hub = TRUE;   /* init_menu1B keeps the hub */
    }
    else if (port_options_hub >= 0)
    {
        root = port_options_hub;        /* the folder row is the hub's own */
        port_options_hub = -1;
    }
    frontChangeMenu(MENU_PORT_OPTIONS, FALSE);
    {   /* back onto the folder row that opened this sheet. Not
         * setCursorPOSforMode: that is the Files menu's 0x20 pitch. */
        s32 r;

        for (r = 0; r < portOptionsRowCount() && portOptionsRowKind(r) != root; r++)
        {
        }
        if ((root == PORT_SHEET_IS_FONTS || root == PORT_SHEET_IS_HDTEX) && r == portOptionsRowCount())
        {
            r--;   /* the files were installed, so their row is gone: onto the last row */
        }
        if (r < portOptionsRowCount())
        {
            if (frontCursorSnapAllowed())
            {
                cursor_h_pos = 126.0f;
                cursor_v_pos = (f32) (PORT_OPTIONS_ROW_Y0 + r * PORT_OPTIONS_ROW_PITCH + 6);
            }
            return;
        }
    }
    if (frontCursorSnapAllowed())
    {
        cursor_h_pos = NEXTTAB_CURSOR_HPOS;
        cursor_v_pos = STARTTAB_TEXT_HALF;
    }
}

/* B went down on a bind row: the page backs out on release, so a hold can
 * unbind instead. Cleared whenever a capture, dialog or keyboard took the
 * tick in between, and when the page opens, so a stale wait never backs
 * out later. */
static s32 port_sheet_bwait;
static s32 port_sheet_bunbound;     /* ...and the hold unbound, so no back */
static s32 port_sheet_bwait_live;   /* the previous tick reached the B check */

#ifdef GE_RETROACHIEVEMENTS
/* FORK-136 RA-004: the Account page's Log In. The extended keyboard takes
 * the username (started with the stored login's), then the password in a
 * masked field, and the two go to the client. The password is in the
 * keyboard's field only until it is handed on: the field is wiped then, and
 * when either keyboard is left. Nothing here logs or keeps it. */
static s32 port_ra_login_step;                 /* 0 none; 1 the username's keyboard is up; 2 the password's */
static char port_ra_login_user[PORT_OSK_MAXLEN];

static void portSheetRaLoginBegin(void)
{
    if (!portRaMenuCanLogin())
    {   /* a request is out, or this run or machine cannot reach RetroAchievements: the page says which */
        return;
    }
    port_ra_login_step = 1;
    portOskOpenExt("RETROACHIEVEMENTS USERNAME", portRaMenuStoredUser(), PORT_OSK_MAXLEN, FALSE);
}

/* A login's keyboard has closed. */
static void portSheetRaLoginOsk(s32 wasTyping)
{
    const s32 step = port_ra_login_step;

    port_ra_login_step = 0;
    if (port_osk_done > 0 && step == 1)
    {
        if (!portRaMenuUsernameValid(port_osk_text))
        {
            portOskOpenExt("NOT A USERNAME - TRY AGAIN", port_osk_text, PORT_OSK_MAXLEN, FALSE);
            port_ra_login_step = 1;
        }
        else
        {
            snprintf(port_ra_login_user, sizeof(port_ra_login_user), "%s", port_osk_text);
            portOskOpenExt("RETROACHIEVEMENTS PASSWORD", NULL, PORT_OSK_BUFLEN, TRUE);
            port_ra_login_step = 2;
        }
        if (wasTyping)
        {   /* a real keyboard that typed the name goes on to type the password */
            port_osk_typing = TRUE;
            portTextInputStart();
        }
        return;
    }
    if (port_osk_done > 0 && step == 2)
    {
        portRaMenuLogin(port_ra_login_user, port_osk_text);
    }
    memset(port_osk_text, 0, sizeof(port_osk_text));
}
#endif

void init_menu1C_portsheet(void)
{
    port_sheet_bwait = FALSE;
    port_sheet_bwait_live = FALSE;
    tab_next_selected = FALSE;
    tab_prev_selected = FALSE;
    tab_prev_highlight = FALSE;
    tab_next_highlight = FALSE;
    tab_start_highlight = FALSE;
    port_sheet_highlighted = -1;
    portSheetPendingClear();
    portOskClose();
    portSheetEditEnd(TRUE);
    portSheetListCloseNow();
    {   /* a Delete pressed before the sheet showed is not for its rows */
        extern s32 portVideoDeleteEdge(void);
        (void) portVideoDeleteEdge();
    }
    /* nor are wheel notches banked in a match or on the MP setup screen: the
     * first tick stepped (and saved) whatever row the cursor sat on */
    (void) portMouseWheelSteps();
    port_sheet_depth = 0;   /* opened from the folder: nothing above this one */
    port_sheet_from_filesel = port_sheet_open_from_filesel;   /* FORK-117 */
    port_sheet_open_from_filesel = FALSE;
    portSheetSeedDevices();
    portSheetBuild(port_sheet_kind);
    {   /* GE_OSK=1: open the on-screen keyboard as the CONTROL sheet opens, so a
         * capture run can photograph it without steering to the row first.
         * Never set in midas.ini. */
        extern char *getenv(const char *);
        const char *e = getenv("GE_OSK");

        if (e != NULL && e[0] != '0' && port_sheet_kind == PORT_SHEET_CONTROL)
        {   /* GE_OSKTEXT seeds the field, so a capture can photograph a full
             * name without driving twelve key presses to get one */
            const char *seed = getenv("GE_OSKTEXT");

            portOskOpen("SAVE LAYOUT AS", (seed != NULL) ? seed : "");
            if (e[0] == 'l')
            {
                port_osk_caps = FALSE;   /* GE_OSK=lower: open with caps off */
            }
        }
#ifdef GE_RETROACHIEVEMENTS
        if (e != NULL && e[0] != '0' && port_sheet_kind == PORT_SHEET_IS_RA_ACCOUNT)
        {   /* FORK-136: GE_OSK=user, password or symbols opens a login's
             * keyboard over the Account page for a picture, with GE_OSKTEXT
             * in its field. Nothing typed there is sent unless OK is pressed. */
            const char *seed = getenv("GE_OSKTEXT");

            port_ra_login_step = (e[0] == 'p') ? 2 : 1;
            portOskOpenExt((e[0] == 'p') ? "RETROACHIEVEMENTS PASSWORD" : "RETROACHIEVEMENTS USERNAME",
                           (seed != NULL) ? seed : "", (e[0] == 'p') ? PORT_OSK_BUFLEN : PORT_OSK_MAXLEN, e[0] == 'p');
            if (e[0] == 's')
            {   /* the marks' layer, the selector on the double quote, whose name the title then shows */
                port_osk_sym = 1;
                port_osk_row = 0;
                port_osk_col = 1;
            }
        }
#endif
    }
    load_walletbond();
}

/* Seed each player's device by slot (player 1 the keyboard, the rest their own
 * pad if plugged in), not by device number, which only lines up when every
 * lower slot is busy. Player 1 shows its pad only once the player picks it
 * (p1_view), and this is re-run after an assign since a pad can move between
 * slots. */
static void portSheetSeedDevices(void)
{
    extern s32 portInputDeviceSlot(s32 dev);
    extern s32 portInputP1ViewPad(void);
    const s32 ndev = portInputDeviceCount();
    s32 q, d;

    for (q = 0; q < 4; q++)
    {
        port_sheet_bind_dev_p[q] = 0;
        for (d = 1; (q > 0 || portInputP1ViewPad()) && d < ndev; d++)
        {
            if (portInputDeviceSlot(d) == q)
            {
                port_sheet_bind_dev_p[q] = d;
                break;
            }
        }
    }
}

void update_menu1C_portsheet(void)
{
    return;
}

/* A pad's D-pad navigates the sheet: on Pro / Standard layouts it arrives as
 * digital Move and no longer moves the crosshair. Once a tick, returns -1 / 0 /
 * +1 per axis (y up): a step on the press, then repeats while held (0.4 s, then
 * every 0.1 s, in 60 Hz fields). */
static void portSheetDpadStep(s32 *sx, s32 *sy)
{
    extern s32 portInputPadDigMoveP1(s32 *dx, s32 *dy) __attribute__((weak)); /* input_pc.c */
    static s32 prev[2];
    static f32 held[2];
    s32 d[2] = { 0, 0 };
    s32 out[2] = { 0, 0 };
    s32 a;

    if (portInputPadDigMoveP1 != NULL)
    {
        portInputPadDigMoveP1(&d[0], &d[1]);
    }
    for (a = 0; a < 2; a++)
    {
        if (d[a] != 0 && d[a] != prev[a])
        {
            out[a] = d[a];
            held[a] = 0.0f;
        }
        else if (d[a] != 0)
        {
            held[a] += g_GlobalTimerDelta;
            if (held[a] >= 24.0f)
            {
                out[a] = d[a];
                held[a] -= 6.0f;
            }
        }
        prev[a] = d[a];
    }
    *sx = out[0];
    *sy = out[1];
}

/* ---- SETTING HELP: the box along the sheet's foot ---------------------- */
extern const char *portOptHelp(const char *key);   /* port_option_help.c */
static f32 port_sheet_help_anim;   /* the list's CRT switch-on, 0..2, restarted when the box appears */

/** The key port_option_help.c files a row under; row -1 is APPLY CHANGES. */
static const char *portSheetHelpKey(s32 row)
{
    if (row == -1)
    {
        return "@apply";
    }
    switch (port_sheet_row_kind[row])
    {
        case SHROW_OPT:          return portOptKey(port_sheet_row_opt[row]);
        case SHROW_RES:          return "@resolution";
        case SHROW_ABOUT:
#ifdef GE_RETROACHIEVEMENTS
            if (portSheetRaLine(row) >= 0)
            {   /* FORK-136: an achievement's title */
                return "@ra_item";
            }
#endif
            return port_sheet_row_bind[row] == 1 ? "@ra_site" : "@about";   /* FORK-136 */
        case SHROW_XHAIR:        return "crosshair_color";
        case SHROW_BINDDEV:      return "@input_device";
        case SHROW_GOBINDS:      return "@rebind";
        case SHROW_PLAYERPICK:   return "@player";
        case SHROW_BINDMODE:     return "@bind_mode";
        case SHROW_CTRLSTYLE:    return "@control_style";
        case SHROW_LAYOUT:       return "@bind_config";
        case SHROW_MANAGELAYOUT: return "@manage_config";
        case SHROW_RESETBINDS:   return "@reset_binds";
        case SHROW_RESETPAGE:    /* FORK-103 */
            return (port_sheet_kind == PORT_SHEET_IS_RESET || port_sheet_kind == PORT_SHEET_IRONSIGHTS)
                 ? portSettingsResetHelpKey(port_sheet_row_bind[row]) : "@reset_page";
        case SHROW_DLACT:
            if (portSheetDownloadPage(port_sheet_kind) != NULL)
            {
                const struct PortDownloadPage *dl = portSheetDownloadPage(port_sheet_kind);

                return port_sheet_row_bind[row] == 0 ? dl->help_get : dl->help_remove;
            }
            break;
        case SHROW_BIND:         return "@bind";
        case SHROW_GOSHEET:
#ifdef GE_RETROACHIEVEMENTS
            if (port_sheet_row_bind[row] >= PORT_SHEET_COUNT)
            {   /* FORK-136: a group of the achievement list */
                return "@ra_group";
            }
#endif
            switch (port_sheet_row_bind[row])
            {
                case PORT_SHEET_MOUSEKB:    return "@page_mousekb";
                case PORT_SHEET_PAD:        return "@page_pad";
                case PORT_SHEET_CTLGENERAL: return "@page_ctlgeneral";
                case PORT_SHEET_GENERAL:    return "@page_general";
                case PORT_SHEET_HUD:        return "@page_hud";
                case PORT_SHEET_PORTOPTS:   return "@page_portopts";
                case PORT_SHEET_VIDEO:      return "@page_video";
                case PORT_SHEET_AUDIO:      return "@page_audio";
                case PORT_SHEET_CLASSIC:    return "@page_classic";
                case PORT_SHEET_IRONSIGHTS:  return "@page_ironsights";
                case PORT_SHEET_IS_AIM:      return "@page_is_aim";
                case PORT_SHEET_IS_FEEDBACK: return "@page_is_feedback";
                case PORT_SHEET_IS_ENEMIES:  return "@page_is_enemies";
                case PORT_SHEET_IS_CHALLENGES: return "@page_is_challenges";   /* FORK-141 */
                case PORT_SHEET_IS_HUD:      return "@page_is_hud";
                case PORT_SHEET_IS_SYSTEM:   return "@page_is_system";
                case PORT_SHEET_IS_FONTS:    return "@page_is_fonts";
                case PORT_SHEET_IS_HDTEX:    return "@page_is_hdtex";
                case PORT_SHEET_IS_CUSTOMTEX: return "@page_is_customtex";
                case PORT_SHEET_IS_GRAPHICS: return "@page_is_graphics";
                case PORT_SHEET_IS_UPDATES:  return "@page_is_updates";   /* FORK-095 */
                case PORT_SHEET_IS_RESET:    return "@page_is_reset";     /* FORK-103 */
                case PORT_SHEET_IS_WHATSNEW: return "@page_is_whatsnew";  /* FORK-117 */
                case PORT_SHEET_IS_ACHIEVEMENTS: return "@page_is_achievements";   /* FORK-136 */
                case PORT_SHEET_IS_RA_ACCOUNT:   return "@page_is_ra_account";
                case PORT_SHEET_IS_RA_LIST:      return "@page_is_ra_list";
                case PORT_SHEET_IS_RA_GROUP:     return "@ra_group";
            }
            break;
    }
    return NULL;
}

/** The highlighted row's help line, NULL = no box: the row the open list or
 * edit belongs to, else the one under the cursor (never a tab). */
static const char *portSheetHelpText(void)
{
    s32 row;

    if (!portSheetHelpOn() || port_sheet_kind == PORT_SHEET_CREDITS || port_osk_open || portDlgIsOpen()
        || portBindCaptureActive())
    {
        return NULL;
    }
    if (port_sheet_list_row >= 0)
    {
        row = port_sheet_list_row;
    }
    else if (port_sheet_edit_row >= 0)
    {
        row = port_sheet_edit_row;
    }
    else if (port_sheet_highlighted >= 0 && !tab_prev_highlight && !tab_next_highlight && !tab_start_highlight)
    {
        row = portSheetSlotRow(port_sheet_highlighted);
    }
    else
    {
        return NULL;
    }
    if (row == -2)
    {
        return NULL;
    }
    {   /* GE_HELPTEXT=<text>: capture harness, never midas.ini - a long line to show the small font */
        extern char *getenv(const char *);
        const char *e = getenv("GE_HELPTEXT");

        if (e != NULL && e[0] != '\0')
        {
            return e;
        }
    }
    return portOptHelp(portSheetHelpKey(row));
}

/** FORK-138: 1 when the cursor is on a row whose press opens the system's
 * web browser, so the system's hand pointer stands in for the reticle
 * (port_link_pointer.h): the row under the cursor, never while a keyboard, a
 * question, a list or a capture has the screen, and never a greyed row. */
static s32 portSheetOverLink(void)
{
    s32 row;

    if (port_osk_open || portDlgIsOpen() || portBindCaptureActive() || port_sheet_list_row >= 0
        || port_sheet_edit_row >= 0 || port_sheet_highlighted < 0 || tab_prev_highlight || tab_next_highlight
        || tab_start_highlight)
    {
        return FALSE;
    }
    row = portSheetSlotRow(port_sheet_highlighted);
    if (row < 0 || portSheetRowDisabled(row))
    {
        return FALSE;
    }
    if (port_sheet_row_kind[row] == SHROW_DLACT && port_sheet_row_bind[row] == 0)
    {   /* a page's first button */
#ifndef GE_TVOS
        if (port_sheet_kind == PORT_SHEET_IS_WHATSNEW)
        {   /* FORK-117: Full list on GitHub */
            return TRUE;
        }
#endif
#ifdef GE_UPDATER
        if (port_sheet_kind == PORT_SHEET_IS_UPDATES)
        {   /* FORK-095: Open Release Page, when that is what the button is */
            return portUpdatesActionOpensBrowser(0);
        }
#endif
    }
#ifdef GE_RETROACHIEVEMENTS
    if (port_sheet_row_kind[row] == SHROW_ABOUT)
    {   /* FORK-136: an achievement's title, and View on RetroAchievements with a set loaded */
        return portSheetRaLine(row) >= 0 || (port_sheet_row_bind[row] == 1 && portRaMenuSiteIsLink());
    }
#endif
    return FALSE;
}

/** The box's switch-on, in 60 Hz fields like the list's; it restarts each time the box appears. */
static void portSheetHelpTick(void)
{
    static f32 field;

    if (portSheetHelpText() == NULL)
    {
        port_sheet_help_anim = 0.0f;
        field = 0.0f;
        return;
    }
    field += portTickDelta;
    if (field > 4.0f) field = 4.0f;
    while (field >= 1.0f)
    {
        field -= 1.0f;
        port_sheet_help_anim += (port_sheet_help_anim < 1.0f) ? PORT_SHEET_ANIM_W : PORT_SHEET_ANIM_H;
        if (port_sheet_help_anim > 2.0f) port_sheet_help_anim = 2.0f;
    }
}

/**
 * The drop-down list's panel: a dark edge round opaque paper, and its CRT
 * switch-on (anim 0..1 a line grows from the centre, 1..2 it opens).
 * Fill rects are lower-right exclusive.
 */
static Gfx *portSheetDrawPanel(Gfx *DL, s32 bx0, s32 by0, s32 bx1, s32 by1, f32 anim)
{
    const f32 aw = (anim < 1.0f) ? anim : 1.0f;
    const f32 ah = (anim > 1.0f) ? anim - 1.0f : 0.0f;
    const s32 cx = (bx0 + bx1) / 2;
    const s32 cy = (by0 + by1) / 2;

    {   /* the animated size as a WIDTH placed about the centre, not two
         * halves: at full size it is exactly the box above, odd or even */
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
    return DL;
}

#define PORT_SHEET_HELP_LINE 80
/** Word-wrap `text` to the box in one font; returns the lines it needs (more
 * than `maxlines` = it does not fit, and only the first `maxlines` are kept). */
static s32 portSheetHelpWrap(const char *text, s32 small, s32 maxlines, char out[][PORT_SHEET_HELP_LINE])
{
    const s32 maxw = PORT_SHEET_HELP_X1 - 1 - PORT_SHEET_LIST_PAD - PORT_SHEET_LABEL_X;
    struct fontchar *chars = small ? ptrFontBankGothicChars : ptrFontZurichBoldChars;
    struct font *font = small ? ptrFontBankGothic : ptrFontZurichBold;
    char cur[PORT_SHEET_HELP_LINE];
    char cand[PORT_SHEET_HELP_LINE + 2];
    s32 n = 0;

    cur[0] = '\0';
    while (*text != '\0')
    {
        s32 len = 0;
        s32 h = 0, w = 0;

        while (*text == ' ') text++;
        while (text[len] != '\0' && text[len] != ' ') len++;
        if (len == 0)
        {
            break;
        }
        snprintf(cand, sizeof(cand) - 1, "%s%s%.*s", cur, (cur[0] != '\0') ? " " : "", (int) len, text);
        strcat(cand, "\n");
        textMeasure(&h, &w, cand, chars, font, 0);
        if (w <= maxw || cur[0] == '\0')
        {
            cand[strlen(cand) - 1] = '\0';
            snprintf(cur, sizeof(cur), "%s", cand);
        }
        else
        {
            if (n < maxlines)
            {
                snprintf(out[n], PORT_SHEET_HELP_LINE - 1, "%s", cur);
            }
            n++;
            snprintf(cur, sizeof(cur), "%.*s", (int) len, text);
        }
        text += len;
    }
    if (cur[0] != '\0')
    {
        if (n < maxlines)
        {
            snprintf(out[n], PORT_SHEET_HELP_LINE - 1, "%s", cur);
        }
        n++;
    }
    return n;
}

/** The help box: the highlighted row's line, in the list's panel, on every folder sheet. */
static Gfx *portSheetDrawHelp(Gfx *DL)
{
    char lines[PORT_SHEET_HELP_SMALL_LINES][PORT_SHEET_HELP_LINE];
    const char *text = portSheetHelpText();
    s32 small = FALSE;
    s32 n, pitch, i, y;

    if (text == NULL)
    {
        return DL;
    }
    DL = portSheetDrawPanel(DL, PORT_SHEET_HELP_X0, PORT_SHEET_HELP_Y0, PORT_SHEET_HELP_X1, PORT_SHEET_HELP_Y1,
                            port_sheet_help_anim);
    if (port_sheet_help_anim < 2.0f)
    {
        return DL;   /* still switching on: the shell only */
    }
    n = portSheetHelpWrap(text, FALSE, PORT_SHEET_HELP_LINES, lines);
    pitch = PORT_SHEET_HELP_PITCH;
    if (n > PORT_SHEET_HELP_LINES)
    {   /* too long for the sheet's font: the watch's small one */
        small = TRUE;
        n = portSheetHelpWrap(text, TRUE, PORT_SHEET_HELP_SMALL_LINES, lines);
        pitch = PORT_SHEET_HELP_SMALL_PITCH;
        if (n > PORT_SHEET_HELP_SMALL_LINES)
        {   /* still too long: cut the last line */
            char *last = lines[PORT_SHEET_HELP_SMALL_LINES - 1];
            s32 len = (s32) strlen(last);

            n = PORT_SHEET_HELP_SMALL_LINES;
            for (; len > 0; len--)
            {
                char cut[PORT_SHEET_HELP_LINE + 8];
                s32 h = 0, w = 0;

                snprintf(cut, sizeof(cut), "%.*s...\n", (int) len, last);
                textMeasure(&h, &w, cut, ptrFontBankGothicChars, ptrFontBankGothic, 0);
                if (w <= PORT_SHEET_HELP_X1 - 1 - PORT_SHEET_LIST_PAD - PORT_SHEET_LABEL_X)
                {
                    snprintf(last, PORT_SHEET_HELP_LINE - 1, "%.*s...", (int) len, cut);
                    break;
                }
            }
        }
    }
    y = (PORT_SHEET_HELP_Y0 + PORT_SHEET_HELP_Y1) / 2 - (n * pitch) / 2;
    for (i = 0; i < n; i++)
    {
        s32 x = PORT_SHEET_LABEL_X;
        s32 ly = y + i * pitch;

        strcat(lines[i], "\n");
        DL = frontPrintText(DL, &x, &ly, lines[i], small ? ptrFontBankGothicChars : ptrFontZurichBoldChars,
                            small ? ptrFontBankGothic : ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }
    return DL;
}

void interface_menu1C_portsheet(void)
{
    const s32 bwaitlive = port_sheet_bwait_live;   /* before any early return */
    extern s32 portVideoDeleteEdge(void);
    s32 slot;
    s32 row;
    s32 press;
    s32 wheel;
    s32 del;
    s32 page_back = FALSE;
    s32 page_on = FALSE;
    s32 leave = FALSE;
    s32 dpx;
    s32 dpy;
    static f32 caphold;   /* player 1's hold while another pad's capture is armed */

    viSetFovY(FOV_Y_F);
    viSetAspect(ASPECT_RATIO_SD);
    viSetZRange(100.0f, 10000.0f);
    viSetUseZBuf(FALSE);

    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_BLANK, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_CLASSIFIED, 1);

    portSheetListAnimTick();
    portSheetHelpTick();
#ifdef GE_RETROACHIEVEMENTS
    if ((port_sheet_kind == PORT_SHEET_IS_RA_LIST || port_sheet_kind == PORT_SHEET_IS_RA_GROUP)
        && portRaMenuListSerial() != port_ra_list_serial)
    {   /* FORK-136: the list changed under the page (a login's set arrived): its rows again, on the same screen */
        const s32 page = port_sheet_page;

        portSheetBuild(port_sheet_kind);
        port_sheet_page = (page < port_sheet_pages) ? page : port_sheet_pages - 1;
    }
#endif
    press = joyGetButtonsPressedThisFrame(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON);
    wheel = portMouseWheelSteps();
    portSheetDpadStep(&dpx, &dpy);   /* every tick, before any early return: it tracks the press edge */
    port_sheet_bwait_live = FALSE;   /* set again only if this tick reaches the B check */
    /* the Delete edge is read ONCE, here, every tick and before any early
     * return: a press made while an assign, a dialog, the on-screen keyboard
     * or a list owns the tick, or over a row that is not a bind, is spent
     * now - never banked for the next bind row the cursor crosses */
    del = portVideoDeleteEdge();
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    {   /* the touch overlay's Unbind button is this screen's Delete key */
        extern s32 portWebTouchTakeUnbind(void);

        del |= portWebTouchTakeUnbind();
    }
#endif
    {   /* Hotplug under a device page: the page holds a device index, and a
         * plug or unplug in a lower slot puts another player's pad behind it.
         * When the slot behind an unchanged index moves, drop anything armed
         * for the old pad and re-derive every player's device. */
        extern s32 portInputDeviceSlot(s32 dev);
        extern s32 portInputAssignActive(void);
        static s32 lastDev = -1;
        static s32 lastSlot = -2;
        const s32 devpage = port_sheet_kind == PORT_SHEET_PLAYER || port_sheet_kind == PORT_SHEET_BINDS
                         || port_sheet_kind == PORT_SHEET_PAD || port_sheet_kind == PORT_SHEET_MOUSEKB
                         || port_sheet_kind == PORT_SHEET_CTLGENERAL;

        if (devpage && port_sheet_bind_dev == lastDev && portInputDeviceSlot(port_sheet_bind_dev) != lastSlot
            && !portInputAssignActive())
        {
            portBindCaptureCancel();
            portSheetListCloseNow();
            portOskClose();
            portSheetSeedDevices();
            portSheetBuild(port_sheet_kind);
        }
        lastDev = port_sheet_bind_dev;
        lastSlot = portInputDeviceSlot(port_sheet_bind_dev);
    }
    if (port_sheet_swallow_press)
    {   /* the key or button that just answered a device assign is still
         * down: it must not confirm the row it was pressed over (which
         * would arm the assign again). Swallow until everything is up. */
        if (joyGetButtons(PLAYER_1, START_BUTTON|Z_TRIG|A_BUTTON))
        {
            press = 0;
        }
        else
        {
            port_sheet_swallow_press = FALSE;
        }
    }

    if (portBindCaptureActive())
    {   /* An armed capture owns the tick, so the input being bound can't also
         * confirm the row or steer the cursor off it. B cancels. */
        const f32 hx = cursor_h_pos;
        const f32 hy = cursor_v_pos;

        if (del)
        {   /* Delete while armed: unbind the row being bound */
            const s32 r = (port_sheet_highlighted >= 0) ? portSheetSlotRow(port_sheet_highlighted) : -2;

            portBindCaptureCancel();
            if (r >= 0 && port_sheet_row_kind[r] == SHROW_BIND
                && portBindUnbind(port_sheet_bind_dev, port_sheet_row_bind[r]))
            {
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
            }
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
        {
            portBindCaptureCancel();
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL); /* every other B on the sheet makes a sound
                                                                                                * too */
        }
        else
        {   /* When the capture listens to another pad, player 1's held button
             * (the A that armed it, or the mouse) is counted here, since the
             * engine only times the captured pad; on player 1's own pad this
             * reads 0 and the engine's count is used. */
            if (joyGetButtons(PLAYER_1, 0xFFFF))
            {
                caphold += g_GlobalTimerDelta;
            }
            else
            {
                caphold = 0.0f;
            }
            if (caphold >= 180.0f)
            {
                const s32 r = (port_sheet_highlighted >= 0) ? portSheetSlotRow(port_sheet_highlighted) : -2;

                caphold = 0.0f;
                portBindCaptureCancel();
                if (r >= 0 && port_sheet_row_kind[r] == SHROW_BIND
                    && portBindUnbind(port_sheet_bind_dev, port_sheet_row_bind[r]))
                {
                    sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
                }
                port_sheet_swallow_press = TRUE;   /* the held button must not arm it again */
            }
            else
            {
                portBindCaptureTick();
            }
        }
        frontUpdateControlStickPosition();
        cursor_h_pos = hx;
        cursor_v_pos = hy;
        return;
    }
    caphold = 0.0f;

    {   /* AN ARMED DEVICE ASSIGN OWNS THE TICK, like a bind capture: every
         * pad is blanked while we listen, and the press that answers must
         * not also confirm the row. The crosshair is pinned for the same
         * reason. */
        extern s32 portInputAssignActive(void);
        extern s32 portInputAssignTick(void);
        extern s32 portInputAssignTake(void);

        if (portInputAssignActive())
        {
            const f32 hx = cursor_h_pos;
            const f32 hy = cursor_v_pos;
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
            extern s32 portWebTouchTakeBack(void);
            extern void portInputAssignCancel(void);

            /* touch is no device the assign listens to, so its Cancel button
             * stops the wait instead of the ten-second timeout */
            if (portWebTouchTakeBack())
            {
                portInputAssignCancel();
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
            }
            else
#endif
            if (portInputAssignTick())
            {
                const s32 dev = portInputAssignTake();

                portSheetSeedDevices();   /* a pad may have moved between players */
                port_sheet_swallow_press = TRUE;
                if (dev >= 0)
                {
                    port_sheet_bind_dev = dev;
                    sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
                }
                portSheetBuild(port_sheet_kind);   /* the device's own pages and list */
            }
            frontUpdateControlStickPosition();
            cursor_h_pos = hx;
            cursor_v_pos = hy;
            return;
        }
    }

    if (portDlgIsOpen())
    {   /* THE QUESTION OWNS THE TICK. Nothing under it moves - that is what
         * makes it worth asking - so the sheet takes no input at all here. */
        if (portDlgTick())
        {
            if (port_sheet_manage_open)
            {   /* save / delete / cancel, by index; a two-answer box (no
                 * user layout to delete) is save / cancel */
                const s32 pick = portDlgPick();

                port_sheet_manage_open = FALSE;
                if (pick == 0)
                {   /* seeded only with the player's OWN layout - a
                     * shipped name would be cut to the field and saved as a
                     * same-named user copy */
                    portOskOpen("SAVE CONFIG AS", (portSheetDelLayoutIdx() >= 0) ? portInputLayoutActive(PORT_SHEET_LAYOUT_DEV) : NULL);
                }
                else if (pick == 1 && port_sheet_del_idx >= 0)
                {
                    portInputLayoutDelete(port_sheet_del_idx);
                    portSheetBuild(port_sheet_kind);   /* the bind config row's list changed */
                }
            }
            else if (port_sheet_resetall_step != 0)
            {
                if (!portDlgSaidYes())
                {
                    port_sheet_resetall_step = 0;
                }
                else if (port_sheet_resetall_step < portSettingsResetConfirmations(port_sheet_reset_section))
                {   /* asked twice: it puts back every setting on every page */
                    port_sheet_resetall_step++;
                    portDlgOpen("Are you sure?\n", "Yes\n", "No\n", 0);
                }
                else
                {
                    port_sheet_resetall_step = 0;
                    portSheetResetApply();   /* FORK-103 */
                }
            }
            else if (port_sheet_dl_remove_open)
            {
                port_sheet_dl_remove_open = FALSE;
                if (portDlgSaidYes() && portSheetDownloadPage(port_sheet_kind) != NULL)
                {
                    portSheetDownloadPage(port_sheet_kind)->remove();
                }
            }
            else if (port_sheet_reset_open)
            {
                extern void portBindResetDefaults(s32 dev);   /* port_watchpages.c */

                port_sheet_reset_open = FALSE;
                if (portDlgSaidYes())
                {
                    portBindResetDefaults(port_sheet_bind_dev);
                    portSheetBuild(port_sheet_kind);   /* the bind rows read the new binds */
                }
            }
            else if (portDlgSaidYes() && port_sheet_del_idx >= 0)
            {
                portInputLayoutDelete(port_sheet_del_idx);
            }
            port_sheet_del_idx = -1;
        }
        return;
    }

    if (port_osk_open)
    {   /* THE KEYBOARD OWNS THE TICK, and the crosshair is pinned under it the
         * way the locked edit pins it - the pad that is typing is the pad that
         * would otherwise be moving the cursor off the panel. */
        const f32 hx = cursor_h_pos;
        const f32 hy = cursor_v_pos;
        const s32 wasTyping = port_osk_typing;

        if (portOskTick())
        {
#ifdef GE_RETROACHIEVEMENTS
            if (port_ra_login_step != 0)
            {   /* FORK-136: a login's field is never a layout's name */
                portSheetRaLoginOsk(wasTyping);
            }
            else
#endif
            if (port_osk_done > 0 && !portInputLayoutSaveCurrent(PORT_SHEET_LAYOUT_DEV, port_osk_text))
            {   /* The save refused the name (or failed): keep the keyboard open
                 * with it, and keep SDL text input running so a typing physical
                 * keyboard keeps typing instead of Enter falling through to
                 * binds. */
                port_osk_open = TRUE;
                port_osk_done = 0;
                if (wasTyping)
                {
                    port_osk_typing = TRUE;
                    portTextInputStart();
                }
            }
        }
        frontUpdateControlStickPosition();
        if (!port_osk_typing)
        {   /* while a real keyboard types, let the mouse still point at keys */
            cursor_h_pos = hx;
            cursor_v_pos = hy;
        }
        return;
    }

    if (port_sheet_list_row >= 0)
    {   /* THE LIST OWNS THE INPUT while it is up (and takes none while it animates shut) */
        if (!port_sheet_list_closing)
        {
            const s32 count = portSheetListCount(port_sheet_list_row);
            s32 x0, y0, w, n, e;
            s32 was = port_sheet_list_idx;

            portSheetListBox(&x0, &y0, &w, &n);
            /* Hover picks only on cursor motion (the on-screen keyboard's rule, port_osk_cursor_h);
             * otherwise a crosshair parked on the list re-picks its entry
             * before every button step. */
            static f32 listh = -1.0f, listv = -1.0f;
            const s32 cursormoved = (cursor_h_pos != listh || cursor_v_pos != listv);

            listh = cursor_h_pos;
            listv = cursor_v_pos;
            if (port_sheet_list_anim >= 2.0f && cursormoved)
            {   /* hover: an entry under the cursor is the highlight; elsewhere leaves it alone */
                for (e = 0; e < n; e++)
                {
                    const s32 ey = y0 + e * PORT_SHEET_ROW_PITCH;
                    if (cursor_h_pos >= (f32) x0 && cursor_h_pos <= (f32) (x0 + w)
                        && cursor_v_pos >= (f32) (ey - 1) && cursor_v_pos < (f32) (ey - 1 + PORT_SHEET_ROW_PITCH))
                    {
                        port_sheet_list_idx = port_sheet_list_scroll + e;
                    }
                }
            }
            /* a pad's D-pad steps the list too (portSheetDpadStep): it is
             * digital Move, so the button checks never saw it */
            const s32 dstep = dpy;
            const s32 look = portMenuLookSteps();                       /* the look stick's quick scroll */
            const u16 cup = portMenuLookActive() ? 0 : U_CBUTTONS;    /* ...not its C-button echo too */
            const u16 cdn = portMenuLookActive() ? 0 : D_CBUTTONS;

            if (look != 0)
            {
                port_sheet_list_idx += look;
                if (port_sheet_list_idx < 0) port_sheet_list_idx = 0;
                if (port_sheet_list_idx > count - 1) port_sheet_list_idx = count - 1;
                portSheetListScrollFollow();
            }
            else if ((joyGetButtonsPressedThisFrame(PLAYER_1, U_JPAD | cup) || dstep > 0) && port_sheet_list_idx > 0)
            {
                port_sheet_list_idx--;
                portSheetListScrollFollow();
            }
            else if ((joyGetButtonsPressedThisFrame(PLAYER_1, D_JPAD | cdn) || dstep < 0) && port_sheet_list_idx < count - 1)
            {
                port_sheet_list_idx++;
                portSheetListScrollFollow();
            }
            else if (wheel != 0 && count > n)
            {   /* the wheel scrolls the window, not the highlight (the watch's rule) */
                port_sheet_list_scroll -= wheel;
                if (port_sheet_list_scroll > count - n) port_sheet_list_scroll = count - n;
                if (port_sheet_list_scroll < 0) port_sheet_list_scroll = 0;
            }
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
            {   /* the touch overlay's scroll buttons move the window like the
                 * wheel; the next tap then picks by hover even where the
                 * finger last rested, since a different entry is under it */
                extern s32 portWebTouchTakeSteps(void);
                const s32 touch = portWebTouchTakeSteps();

                if (touch != 0 && count > n)
                {
                    port_sheet_list_scroll += touch;
                    if (port_sheet_list_scroll > count - n) port_sheet_list_scroll = count - n;
                    if (port_sheet_list_scroll < 0) port_sheet_list_scroll = 0;
                    listh = -1.0f;
                }
            }
#endif
            if (port_sheet_list_idx != was)
            {
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
            }
            if (press)
            {   /* A picks the highlight WHEREVER the cursor is: a pad's cursor never left the label */
                portSheetPick(port_sheet_list_row, port_sheet_list_idx);
                portSheetListClose();
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
            }
            else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
            {
                portSheetListClose();
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
            }
        }
        {   /* A key that also drives the stick (W A S D, see portNavStickDir)
             * doesn't drag the crosshair down the list, so one press steps
             * exactly one entry; a real thumbstick and the mouse still point. */
            extern s32 portVideoKbdStickDown(void);   /* video.c; weak 0 headless */
            const f32 lx = cursor_h_pos;
            const f32 ly = cursor_v_pos;

            frontUpdateControlStickPosition();
            if (portVideoKbdStickDown())
            {
                cursor_h_pos = lx;
                cursor_v_pos = ly;
            }
        }
        return;
    }

    if (port_sheet_edit_row >= 0)
    {   /* THE EDIT OWNS THE TICK: the crosshair is pinned and only this row moves */
        const s32 erow = port_sheet_edit_row;

        if (press)
        {
            portSheetEditEnd(TRUE);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
        {
            portSheetEditEnd(FALSE);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
        }
        else
        {
            s32 stepped = 0;
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
            extern s32 portWebTouchTakeSteps(void);
            s32 touch = portWebTouchTakeSteps();

            if (touch != 0)
            {
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
            }
            for (; touch != 0; touch -= (touch > 0) ? 1 : -1)
            {
                portSheetEditTouchStep(erow, (touch > 0) ? 1 : -1);
            }
#endif

            if (joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD | R_CBUTTONS))
            {
                portSheetStep(erow, 1);
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
                stepped = 1;
            }
            else if (joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD | L_CBUTTONS))
            {
                portSheetStep(erow, -1);
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
                stepped = 1;
            }
            if (stepped)
            {   /* the push is ALREADY SEEN: a keyboard A / D is the C button
                 * and the stick at once (portNavStickDir), and the ramp's
                 * new-push step made every tap two notches. A held key
                 * still ramps on at the proportional rate. */
                port_sheet_ramp_row = erow;
                port_sheet_ramp_bank = 0.0f;
                port_sheet_ramp_click = PORT_SHEET_RAMP_CLICK;
            }
            else if (wheel != 0)
            {
                portSheetStep(erow, (wheel > 0) ? 1 : -1);
                sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
            }
            portSheetRampTick(erow);
        }
        /* PINNED, BOTH AXES: written after everything else has had its say, so
         * neither the stick nor the mouse can move it while the edit is open. */
        cursor_h_pos = port_sheet_edit_cx;
        cursor_v_pos = port_sheet_edit_cy;
        return;
    }

    if (dpy != 0)
    {   /* D-pad up / down jumps the crosshair to the middle of the next row's
         * band in that direction, from anywhere including a tab;
         * A and every other gesture then work on it unchanged. */
        s32 cur = -1;
        s32 best = -1;
        s32 s;

        for (s = 0; s < portSheetSlotCount(); s++)
        {
            if (!portSheetSlotInert(s) && portSheetSlotHit(s, (s32) cursor_h_pos, (s32) cursor_v_pos))
            {
                cur = s;
            }
        }
        if (port_sheet_twocol)
        {   /* TWO COLUMNS: walk the slots in order - down the left column,
             * on into the right - and take the crosshair to that column */
            const s32 step = (dpy < 0) ? 1 : -1;

            best = (cur >= 0) ? cur + step : ((dpy < 0) ? 0 : portSheetSlotCount() - 1);
            while (best >= 0 && best < portSheetSlotCount() && portSheetSlotInert(best))
            {
                best += step;   /* over the empty end of the left column */
            }
            if (best < 0 || best >= portSheetSlotCount())
            {
                best = -1;
            }
            if (best >= 0)
            {
                cursor_h_pos = (f32) (portSheetSlotLabelX(best) + 8);
            }
        }
        for (s = 0; s < PORT_SHEET_SLOTS && !port_sheet_twocol; s++)
        {
            const s32 sy = portSheetSlotY(s);
            if (portSheetSlotInert(s))
            {
                continue;
            }
            if (dpy < 0 && ((cur >= 0) ? sy > portSheetSlotY(cur) : sy > (s32) cursor_v_pos)
                && (best < 0 || sy < portSheetSlotY(best)))
            {
                best = s;   /* the nearest row below */
            }
            if (dpy > 0 && ((cur >= 0) ? sy < portSheetSlotY(cur) : sy < (s32) cursor_v_pos)
                && (best < 0 || sy > portSheetSlotY(best)))
            {
                best = s;   /* the nearest row above */
            }
        }
        if (best >= 0)
        {
            cursor_v_pos = (f32) (portSheetSlotBandTop(best) + portSheetPitch() / 2);
            if (cursor_h_pos > TABS_LEFT_EDGE)
            {   /* the tabs are the whole right-hand column: off them, onto the value */
                cursor_h_pos = (f32) portSheetValueX();
            }
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        }
    }

    tab_prev_highlight = FALSE;
    tab_next_highlight = FALSE;
    tab_start_highlight = FALSE;
    port_sheet_highlighted = -1;
    if (frontCheckCursorOnPreviousTab())
    {
        tab_prev_highlight = TRUE;
        if (press)
        {
            page_back = TRUE;
        }
    }
    else if (port_sheet_kind == PORT_SHEET_PORTOPTS && frontCheckCursorOnStartTab())
    {   /* the RESET ALL tab: every setting back to its default (binds are kept),
         * after two questions that both start on No */
        tab_start_highlight = TRUE;
        if (press)
        {
            portSheetResetAsk(PORT_RESET_ALL);   /* FORK-103: the same reset as Reset Settings' */
        }
    }
    else if (!port_sheet_twocol && port_sheet_kind != PORT_SHEET_CREDITS && frontCheckCursorOnStartTab())
    {   /* the OPTIONS tab: straight back to the folder from any page (Gameplay Options has none) */
        tab_start_highlight = TRUE;
        if (press)
        {
            leave = TRUE;
        }
    }
    else if (port_sheet_kind == PORT_SHEET_CREDITS && frontCheckCursorOnStartTab())
    {   /* the "1997" tab (top): the end credits and the cast parade */
        tab_start_highlight = TRUE;
        if (press)
        {
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE_SFX, NULL);
            portCreditsRoll();
            return;
        }
    }
    else if (port_sheet_page < port_sheet_pages - 1 && frontCheckCursorOnNextTab())
    {
        tab_next_highlight = TRUE;
        if (press)
        {
            page_on = TRUE;
        }
    }
    else
    {   /* the slot whose band holds the cursor: the line nearest to it (FORK-140) */
        for (slot = 0; slot < portSheetSlotCount(); slot++)
        {
            if (!portSheetSlotInert(slot) && portSheetSlotHit(slot, (s32) cursor_h_pos, (s32) cursor_v_pos))
            {
                port_sheet_highlighted = slot;
                break;
            }
        }
    }

    slot = port_sheet_highlighted;
    { /* Unbind on a bind row: Delete, or any button held two seconds (120
       * fields); a hold that began as the A that armed a capture is counted by
       * the capture engine instead (portInputPadCaptureHoldLong). Use a float
       * accumulator: g_GlobalTimerDelta hovers around 1.0 and (s32)0.9999 is
       * zero. */
        const s32 r = (slot >= 0) ? portSheetSlotRow(slot) : -2;
        const s32 onbind = (r >= 0 && port_sheet_row_kind[r] == SHROW_BIND);

        /* On a bind row, B backs out on release, so a two-second hold can unbind instead.
         * Injected B (right mouse button, Escape, Menu Back) is an edge with no
         * level, so it still backs out at once. */
        if (!bwaitlive)
        {
            port_sheet_bwait = FALSE;
        }
        port_sheet_bwait_live = TRUE;
        if (port_sheet_bwait)
        {
            if (!joyGetButtons(PLAYER_1, B_BUTTON))
            {
                port_sheet_bwait = FALSE;
                if (!port_sheet_bunbound)
                {
                    page_back = TRUE;
                }
            }
        }
        else if (joyGetButtonsPressedThisFrame(PLAYER_1, B_BUTTON))
        {
            if (onbind && joyGetButtons(PLAYER_1, B_BUTTON))
            {
                port_sheet_bwait = TRUE;
                port_sheet_bunbound = FALSE;
            }
            else
            {
                page_back = TRUE;
            }
        }
        {
            static f32 holdany;
            static s32 firedany;
            /* a hold belongs to the row it was PRESSED on (the watch's
             * rule): -1 = nothing held, -2 = spent (began off a bind row, or
             * the row, page or sheet changed under it) */
            static s32 holdkey = -1;
            const s32 key = onbind ? (port_sheet_kind * 4096 + port_sheet_page * 64 + r) : -2;

            if (!joyGetButtons(PLAYER_1, 0xFFFF))
            {
                holdkey = -1;
            }
            else if (holdkey == -1)
            {
                holdkey = key;
            }
            else if (holdkey != key)
            {
                holdkey = -2;
            }
            if (onbind && del)
            {
                if (portBindUnbind(port_sheet_bind_dev, port_sheet_row_bind[r]))
                {
                    sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
                }
            }
            if (onbind && joyGetButtons(PLAYER_1, 0xFFFF) && holdkey == key)
            {
                holdany += g_GlobalTimerDelta;
                if (holdany >= 120.0f && !firedany)   /* two seconds */
                {
                    firedany = TRUE;
                    port_sheet_bunbound = TRUE;   /* a held B's release must not back out now */
                    if (portBindUnbind(port_sheet_bind_dev, port_sheet_row_bind[r]))
                    {
                        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, GUN_M60AMMGUN_3_SFX, NULL);
                    }
                }
            }
            else
            {
                holdany = 0.0f;
                firedany = FALSE;
            }
        }
    }

    row = (slot >= 0) ? portSheetSlotRow(slot) : -2;
    if (row != -2 && !page_back && !page_on && !leave && !portSheetRowDisabled(row))
    {
#ifdef GE_VIDEO
        extern s32 portMouseClickHeld(void);
        if (row >= 0 && port_sheet_row_kind[row] == SHROW_OPT
            && portCrosshairSliderPick(port_sheet_row_opt[row], cursor_h_pos, cursor_v_pos,
                270, portSheetSlotY(slot) + 7, 34, portMouseClickHeld()))
        {
            frontUpdateControlStickPosition();
            return;
        }
#endif
        if (press)
        {
            if (row == -1)
            {
                portSheetApply();
            }
            else if (portSheetListCount(row) > 0)
            {
                portSheetListOpen(row, slot);
            }
            else if (port_sheet_row_kind[row] == SHROW_SAVELAYOUT)
            {
                if (portInputDeviceCount() > 1)
                {
                    portOskOpen("SAVE LAYOUT AS", (portSheetDelLayoutIdx() >= 0) ? portInputLayoutActive(PORT_SHEET_LAYOUT_DEV) : NULL); /* seeded only with the player's own layout
                                                                                                                                          * name */
                }
            }
            else if (port_sheet_row_kind[row] == SHROW_PLAYERPICK)
            {
                port_sheet_player = port_sheet_row_bind[row];
                portSheetOpen(PORT_SHEET_PLAYER);
            }
            else if (port_sheet_row_kind[row] == SHROW_GOBINDS)
            {
                portSheetOpen(PORT_SHEET_BINDS);
            }
            else if (port_sheet_row_kind[row] == SHROW_RESETPAGE)
            {   /* FORK-103: Reset This Page or a Reset Settings row; asks first */
                portSheetResetAsk(port_sheet_row_bind[row]);
            }
            else if (port_sheet_row_kind[row] == SHROW_RESETBINDS)
            {   /* the Exit prompt's window; starts on No - it throws away every bind */
                port_sheet_reset_open = TRUE;
                portDlgOpen("Reset All Binds?\n", "Yes\n", "No\n", 0);
            }
#ifdef GE_RETROACHIEVEMENTS
            else if (port_sheet_row_kind[row] == SHROW_ABOUT && portSheetRaLine(row) >= 0)
            {   /* FORK-136: this achievement's page on the site */
                portRaMenuListLineOpen(portSheetRaLine(row));
            }
            else if (port_sheet_row_kind[row] == SHROW_ABOUT && port_sheet_row_bind[row] == 1)
            {   /* FORK-136: the game's page on RetroAchievements' site, in the system's browser */
                portRaMenuSiteOpen();
            }
#endif
            else if (port_sheet_row_kind[row] == SHROW_ABOUT)
            {
                extern void portAboutOpen(void);
                portAboutOpen();
            }
            else if (port_sheet_row_kind[row] == SHROW_DLACT && portSheetDownloadPage(port_sheet_kind) != NULL)
            {   /* FORK-052: Download (the consent is this page), Cancel, Retry, Use; Remove asks first */
                const struct PortDownloadPage *dl = portSheetDownloadPage(port_sheet_kind);

                if (port_sheet_row_bind[row] == 0)
                {
#ifdef GE_RETROACHIEVEMENTS
                    if (port_sheet_kind == PORT_SHEET_IS_RA_ACCOUNT)
                    {   /* FORK-136: Log In is typed on the keyboard */
                        portSheetRaLoginBegin();
                    }
                    else
#endif
                    dl->primary_action();
                }
                else if (dl->has_files())
                {
                    port_sheet_dl_remove_open = TRUE;
                    portDlgOpen(dl->remove_prompt, "Yes\n", "No\n", 0);
                }
            }
#ifdef GE_RETROACHIEVEMENTS
            else if (port_sheet_row_kind[row] == SHROW_GOSHEET && port_sheet_row_bind[row] >= PORT_SHEET_COUNT)
            {   /* FORK-136: a row of the achievement list's index opens its group's page */
                portRaMenuGroupOpen(port_sheet_row_bind[row] - PORT_SHEET_COUNT);
                portSheetOpen(PORT_SHEET_IS_RA_GROUP);
            }
#endif
            else if (port_sheet_row_kind[row] == SHROW_GOSHEET)
            {
                portSheetOpen(port_sheet_row_bind[row]);
            }
            else if (port_sheet_row_kind[row] == SHROW_BIND)
            {   /* ADDS to the binding rather than replacing it, so one action can
                 * have several inputs; UNBIND is its own gesture, below. */
                portBindCaptureBegin(port_sheet_bind_dev, port_sheet_row_bind[row]);
            }
            else if (port_sheet_row_kind[row] == SHROW_BINDDEV)
            {   /* "press a button on the device": the pad
                 * that answers is pinned to this player's slot */
                extern s32 portInputAssignBegin(s32 slot);

                portInputAssignBegin(port_sheet_player);
            }
            else if (port_sheet_row_kind[row] == SHROW_BINDMODE
                     || port_sheet_row_kind[row] == SHROW_CTRLSTYLE)
            {
                portSheetStep(row, 1);
            }
            else if (port_sheet_row_kind[row] == SHROW_MANAGELAYOUT)
            {   /* save / delete / cancel, starting on cancel so a stray press never deletes;
                 * Delete is only offered for a layout the player made. */
                static const char *const three[3] = { "Save\n", "Delete\n", "Cancel\n" };
                static const char *const two[2] = { "Save\n", "Cancel\n" };

                port_sheet_del_idx = portSheetDelLayoutIdx();
                port_sheet_manage_open = TRUE;
                if (port_sheet_del_idx >= 0)
                {
                    portDlgOpenN("Manage Config\n", three, 3, 2);
                }
                else
                {
                    portDlgOpenN("Manage Config\n", two, 2, 1);
                }
            }
            else if (port_sheet_row_kind[row] == SHROW_DELLAYOUT)
            {   /* the dialog's second caller. Default answer is NO - this one
                 * throws away something the player made. */
                port_sheet_del_idx = portSheetDelLayoutIdx();
                if (port_sheet_del_idx >= 0)
                {   /* snprintf, not sprintf: the name comes out of a layout
                     * FILE, and a downloaded or hand-edited one never went
                     * through the keyboard's 12-character cap */
                    char q[96];

                    snprintf(q, sizeof(q), "Delete %s?\n", portInputLayoutName(port_sheet_del_idx));
                    portDlgOpen(q, "Yes\n", "No\n", 0);
                }
            }
            else if (port_sheet_row_kind[row] == SHROW_OPT
                     && portOptIsRanged(port_sheet_row_opt[row]))
            {
                portSheetEditBegin(row);
            }
            else
            {
                portSheetStep(row, 1);   /* a toggle: A is the whole interaction */
            }
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        else if (row >= 0 && (joyGetButtonsPressedThisFrame(PLAYER_1, R_JPAD | R_CBUTTONS) || dpx > 0))
        {   /* a pad's D-pad left / right changes the value too (portSheetDpadStep) */
            portSheetStep(row, 1);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        }
        else if (row >= 0 && (joyGetButtonsPressedThisFrame(PLAYER_1, L_JPAD | L_CBUTTONS) || dpx < 0))
        {
            portSheetStep(row, -1);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        }
        else if (row >= 0 && wheel != 0)
        {
            portSheetStep(row, (wheel > 0) ? 1 : -1);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, OPTION_CLICK2_SFX, NULL);
        }
    }
    frontUpdateControlStickPosition();

    if (leave)
    {
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, 0);
        portSheetLeave(FALSE);
    }
    else if (page_on)
    {
        port_sheet_page++;
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE_SFX, 0);
    }
    else if (page_back)
    {
        sndPlaySfx(g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, 0);
        if (port_sheet_page > 0)
        {
            port_sheet_page--;   /* a page back keeps a pending pick */
        }
        else if (!portSheetUp())
        {
            portSheetLeave(TRUE);   /* nothing above this one: out to the folder (or the hub that opened it) */
        }
    }
}

static Gfx *portSheetDrawList(Gfx *DL)
{
    const s32 count = portSheetListCount(port_sheet_list_row);
    const s32 live = portSheetListLive(port_sheet_list_row);
    s32 x0, y0, w, n, e;

    portSheetListBox(&x0, &y0, &w, &n);

    /* THE CRT SWITCH-ON (portSheetDrawPanel). Leave one pixel of paper between
     * the edge and the bands on all four sides: the box is x0-1 .. x0+w+1 and
     * y0-3 .. last+16. */
    DL = portSheetDrawPanel(DL, x0 - 1, y0 - 3, x0 + w + 1, y0 + (n - 1) * PORT_SHEET_ROW_PITCH + 16, port_sheet_list_anim);
    if (port_sheet_list_anim < 2.0f)
    {
        return DL; /* still opening or closing: the shell only */
    }

    /* the value in use gets a band, drawn before the text so the text sits on top */
    if (live >= port_sheet_list_scroll && live < port_sheet_list_scroll + n)
    {
        const s32 ly = y0 + (live - port_sheet_list_scroll) * PORT_SHEET_ROW_PITCH;
        DL = microcode_constructor_related_to_menus(DL, x0 + 1, ly - 1, x0 + w - 1, ly + 0xE, PORT_SHEET_COL_LIST_LIVE);
    }
    for (e = 0; e < n; e++)
    {
        const s32 idx = port_sheet_list_scroll + e;
        const s32 ey = y0 + e * PORT_SHEET_ROW_PITCH;
        char *text = (char *) portSheetListTextAt(port_sheet_list_row, idx);
        s32 x = x0 + PORT_SHEET_LIST_PAD;
        s32 y = ey;

        if (idx == port_sheet_list_idx)
        {
            DL = microcode_constructor_related_to_menus(DL, x0 + 1, ey - 1, x0 + w - 1, ey + 0xE, PORT_SHEET_COL_LIST_HOT);
            DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, -1, viGetX(), viGetY(), 0, 0);
        }
        else
        {
            DL = frontPrintText(DL, &x, &y, text, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
        }
    }
    /* more above / more below: three stacked bars narrowing away from the list */
    {
        const s32 ax = x0 + w - 7;
        s32 k;

        if (port_sheet_list_scroll > 0)
        {
            for (k = 0; k < 3; k++)
            {
                DL = microcode_constructor_related_to_menus(DL, ax + k, y0 + k, ax + 6 - k, y0 + k + 1, 0x000000FF);
            }
        }
        if (port_sheet_list_scroll + n < count)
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

/* ---- the CREDITS sheet ------------------------------------------------------
 *
 * One string per paragraph, wrapped here to the paper's width, so editing the
 * credits never means re-breaking lines by hand; "" is a blank line. The second
 * line is built, not typed: the platform name and build stamp come from
 * sysstubs.c, the same ones the legal screen shows.
 *
 * The credits use their own pitch: 15 units for a line of text and 6 for a
 * blank one, ending at y ~305, just inside the picture (the frontend is
 * letterboxed below ~314). Do not go under 15: the underscore in "ben_GEDepot"
 * sits low enough to overlap the next line at a smaller pitch. If the text
 * grows past the paper, narrow the gaps or split it over two pages. */
#define PORT_CREDITS_WIDTH      318   /* label x 0x37 to just short of the tabs */
#define PORT_CREDITS_PITCH      15
#define PORT_CREDITS_GAP        6

static const char *const port_credits_text[] = {
    "Iron Sights",
    NULL,   /* "<platform> Build <stamp>" - see portSheetDrawCredits */
    "",
    "James Bond has returned August 17th 2026.",
    "",
    "A port based on the GoldenEye 007 decompilation by kholdfuzion.",
    "With contributions by Luchador, Trevor, AXDOOMER and many others.",
    "A fork of Project Midas.",
    "",
    "Developed by Murk17 and AXDOOMER.",
    "",
    "",   /* an extra line break below Developed by */
    "Project Midas logos and additional textures by Redvox57.",
    "",
    "Alpha tested by AdzyIn3D, Al, ben_GEDepot, EternallyAries, Graslu00, Paracusia, Raf, Redvox57, Scott, TH126, ShootersForever and ZKA.",
};

static Gfx *portSheetDrawCredits(Gfx *DL)
{
    extern const char *portBuildString(void);
    extern const char *portPlatformName(void);
    char built[96];
    s32 y = PORT_SHEET_ROW_Y0;
    s32 p;

    sprintf(built, "%s Build %s", portPlatformName(), portBuildString());
    for (p = 0; p < (s32) (sizeof(port_credits_text) / sizeof(port_credits_text[0])); p++)
    {
        const char *src = (port_credits_text[p] != NULL) ? port_credits_text[p] : built;
        char line[160];
        s32 len = 0;

        if (src[0] == '\0')
        {
            y += PORT_CREDITS_GAP;
            continue;
        }
        line[0] = '\0';
        while (*src != '\0')
        {   /* one word at a time: keep it if the line still fits, else flush */
            char trial[160];
            s32 wl = 0;
            s32 th = 0, tw = 0;

            while (src[wl] != '\0' && src[wl] != ' ')
            {
                wl++;
            }
            if (len + wl + 3 >= (s32) sizeof(trial))
            {
                break;
            }
            sprintf(trial, "%s%s%.*s\n", line, (len > 0) ? " " : "", (int) wl, src);
            textMeasure(&th, &tw, trial, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
            if (tw > PORT_CREDITS_WIDTH && len > 0)
            {
                s32 x = PORT_SHEET_LABEL_X;
                s32 ly = y;

                strcat(line, "\n");
                DL = frontPrintText(DL, &x, &ly, line, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
                y += PORT_CREDITS_PITCH;
                line[0] = '\0';
                len = 0;
                continue;   /* the same word again, on the new line */
            }
            trial[strlen(trial) - 1] = '\0';   /* drop the measuring newline */
            strcpy(line, trial);
            len = (s32) strlen(line);
            src += wl;
            while (*src == ' ')
            {
                src++;
            }
        }
        if (len > 0)
        {
            s32 x = PORT_SHEET_LABEL_X;
            s32 ly = y;

            strcat(line, "\n");
            DL = frontPrintText(DL, &x, &ly, line, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
            y += PORT_CREDITS_PITCH;
        }
    }
    return DL;
}

Gfx *constructor_menu1C_portsheet(Gfx *DL)
{
    s32 slot;
    s32 x;
    s32 y;
    s32 th;
    s32 tw;
    const s32 valuex = portSheetValueX();

    DL = viSetFillColor(DL,0,0,0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);

    /* the title where the old Extended Options page put its own; "2/2" beside it on a turned page */
    x = port_sheet_twocol ? PORT_SHEET_COL1_LABEL_X : PORT_SHEET_LABEL_X;
    y = PORT_SHEET_TITLE_Y;
    if (!port_sheet_twocol)   /* the two-column sheet has no heading: its rows start on its line */
    {
        DL = frontPrintText(DL, &x, &y, (char *) portSheetTitle(), ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }
    if (port_sheet_pages > 1)
    {
        char pagetext[12];
        sprintf(pagetext, "%d/%d\n", (int) port_sheet_page + 1, (int) port_sheet_pages);
        x = valuex;
        if (!port_sheet_twocol)
        {   /* past a title that reaches the value column (AIMING AND MOVEMENT) */
            th = 0;
            tw = 0;
            textMeasure(&th, &tw, (char *) portSheetTitle(), ptrFontZurichBoldChars, ptrFontZurichBold, 0);
            if (PORT_SHEET_LABEL_X + tw + PORT_SHEET_VALUE_GAP > x)
            {
                x = PORT_SHEET_LABEL_X + tw + PORT_SHEET_VALUE_GAP;
            }
        }
        y = PORT_SHEET_TITLE_Y;
        DL = frontPrintText(DL, &x, &y, pagetext, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }

    if (port_sheet_kind == PORT_SHEET_CREDITS)
    {
        DL = portSheetDrawCredits(DL);
    }
    else if (port_sheet_rows == 0)
    {   /* a page with nothing on it yet */
        x = PORT_SHEET_LABEL_X;
        y = PORT_SHEET_ROW_Y0;
        DL = frontPrintText(DL, &x, &y, "Placeholder\n", ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }

    for (slot = 0; slot < portSheetSlotCount(); slot++)
    {
        const s32 row = portSheetSlotRow(slot);
        char *label;
        char *value;
        s32 colour = 0xFF;
        s32 lcolour = 0xFF;
        s32 hot;

        if (row == -2)
        {
            continue;
        }
        if (row == -1)
        {   /* the pinned APPLY CHANGES row */
            label = "Apply Changes\n";
            value = portSheetAnyPending() ? "Pending\n" : "";
            if (portSheetAnyPending())
            {
                colour = PORT_SHEET_COL_PENDING;
                lcolour = PORT_SHEET_COL_PENDING;
            }
        }
        else
        {
            label = (char *) portSheetLabel(row);
            value = (char *) portSheetValueText(row, &colour);
            if ((port_sheet_row_kind[row] == SHROW_OPT && !portOptAvailable(port_sheet_row_opt[row]))
                || portSheetRowDisabled(row))
            {
                lcolour = PORT_SHEET_COL_DIM;
            }
            else if (port_sheet_row_kind[row] == SHROW_INFO && port_sheet_kind == PORT_SHEET_IS_WHATSNEW)
            {   /* FORK-117: a change's rows in the lighter ink, the headings and dates in full */
                lcolour = (label[0] == '-' || label[0] == ' ') ? PORT_SHEET_COL_NOTE : lcolour;
            }
#ifdef GE_RETROACHIEVEMENTS
            else if (port_sheet_row_kind[row] == SHROW_INFO && port_sheet_kind == PORT_SHEET_IS_RA_ACCOUNT)
            {   /* FORK-136: the account's state in full ink, what follows it lighter */
                lcolour = (port_sheet_row_bind[row] > 0) ? PORT_SHEET_COL_NOTE : lcolour;
            }
            else if (port_sheet_row_kind[row] == SHROW_INFO && port_sheet_kind == PORT_SHEET_IS_RA_LIST)
            {   /* FORK-136: the index's sentence in the lighter ink, its rows in full */
                lcolour = PORT_SHEET_COL_NOTE;
            }
            else if (portSheetRaLine(row) >= 0 || (port_sheet_row_kind[row] == SHROW_INFO && port_sheet_kind == PORT_SHEET_IS_RA_GROUP))
            {   /* FORK-136: titles in full ink, descriptions lighter, an earned one's title dim */
                const s32 line = portRaMenuListLineKind(portSheetRaLine(row));

                lcolour = (line == PORT_RA_LINE_TEXT || line == PORT_RA_LINE_NOTE) ? PORT_SHEET_COL_NOTE
                        : (line != PORT_RA_LINE_HEADING && portRaMenuListLineEarned(portSheetRaLine(row)))
                        ? PORT_SHEET_COL_DIM : lcolour;
            }
#endif
            else if (port_sheet_row_kind[row] == SHROW_INFO && portSheetDownloadPage(port_sheet_kind) != NULL
                     && portSheetDownloadPage(port_sheet_kind)->info_line(port_sheet_row_bind[row] + 1) != NULL)
            {   /* FORK-052: a download page's description in a lighter ink than
                 * its status line (the last) and its buttons */
                lcolour = PORT_SHEET_COL_NOTE;
            }
            else if (port_sheet_row_kind[row] == SHROW_OPT
                     && portOptIsToggle(port_sheet_row_opt[row])
                     && portOptGet(port_sheet_row_opt[row]) != 0)
            {   /* A toggle that is on draws its value (not the label) in red,
                 * the same 0xA00000FF the cheats page uses for active cheats.
                 * Only toggles: on the deferred display rows (never toggles)
                 * the same red means "picked, not yet applied". */
                colour = PORT_SHEET_COL_PENDING;
            }
        }
        hot = (slot == port_sheet_highlighted && !tab_prev_highlight && !tab_next_highlight && !tab_start_highlight)
            || (port_sheet_list_row >= 0 && slot == port_sheet_list_slot)
            || (row >= 0 && row == port_sheet_edit_row);

        if (row >= 0 && port_sheet_row_kind[row] == SHROW_DEVNAME)
        {   /* indented under Input Device; the assign prompt in the pending red */
            extern s32 portInputAssignActive(void);

            x = portSheetSlotLabelX(slot) + PORT_SHEET_DEVNAME_INDENT;
            y = portSheetSlotY(slot);
            DL = frontPrintText(DL, &x, &y, label, ptrFontZurichBoldChars, ptrFontZurichBold,
                                (portInputAssignActive() && port_sheet_row_bind[row] < 0) ? PORT_SHEET_COL_PENDING : lcolour,
                                viGetX(), viGetY(), 0, 0);
            if (port_sheet_row_bind[row] < 0)
            {   /* the player page: the same rule under its device, at
                 * the height the Control sheet draws its rules between players */
                const s32 ry = portSheetSlotY(slot) + portSheetPitch() - (portSheetPitch() - 0xE) / 2 - 1;

                DL = microcode_constructor_related_to_menus(DL, portSheetSlotLabelX(slot) - 2, ry,
                                                            PORT_SHEET_RULE_R, ry + 1, PORT_SHEET_COL_RULE);
                DL = microcode_constructor(DL);
            }
            continue;
        }
        if (row > 0 && port_sheet_row_kind[row] == SHROW_PLAYERPICK)
        {   /* A RULE BETWEEN PLAYERS, for clarity: a hairline half way
             * between the last player's device line and this name */
            const s32 ry = portSheetSlotY(slot) - (portSheetPitch() - 0xE) / 2 - 1;

            DL = microcode_constructor_related_to_menus(DL, portSheetSlotLabelX(slot) - 2, ry,
                                                        PORT_SHEET_RULE_R, ry + 1, PORT_SHEET_COL_RULE);
            DL = microcode_constructor(DL);
        }
        textMeasure(&th, &tw, label, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        x = portSheetSlotLabelX(slot);
        y = portSheetSlotY(slot);
#ifdef GE_RETROACHIEVEMENTS
        if (row >= 0 && (portSheetRaLine(row) >= 0 || (port_sheet_row_kind[row] == SHROW_INFO && port_sheet_kind == PORT_SHEET_IS_RA_GROUP)))
        {   /* FORK-136: an entry's lines start a badge's width in, and its
             * title has the badge beside it, two rows high, when the picture
             * is ready (dark until the achievement is earned) */
            extern Gfx *portRaBadgeDraw(Gfx *g, s32 slot, f32 x, f32 y, f32 size, u32 alpha, s32 dim);
            const s32 at = portSheetRaLine(row);
            const s32 line = portRaMenuListLineKind(at);

            if (line == PORT_RA_LINE_TITLE && portRaMenuListLineBadge(at) >= 0)
            {
                DL = portRaBadgeDraw(DL, portRaMenuListLineBadge(at), (f32) x, (f32) (y + 1),
                                     (f32) PORT_SHEET_RA_BADGE, 0xFF, !portRaMenuListLineEarned(at));
                DL = microcode_constructor(DL);
            }
            if (line != PORT_RA_LINE_NOTE)
            {
                x += PORT_SHEET_RA_INDENT;
            }
        }
#endif
        if (row >= 0 && port_sheet_row_kind[row] == SHROW_DLACT)
        {   /* FORK-052: a download page's actions drawn as rounded buttons,
             * filled with the highlight under the cursor. The button's left
             * edge stays on the text column; the label moves in by the padding. */
            const s32 bx0 = x - 2, bx1 = x + tw + 1 + 2 * PORT_SHEET_BUTTON_PADX;
            const s32 by0 = y - PORT_SHEET_BUTTON_PADY, by1 = y + 0xD + PORT_SHEET_BUTTON_PADY;

            x += PORT_SHEET_BUTTON_PADX - 2;
            if (hot)
            {
                DL = portSheetDrawRoundBox(DL, bx0 + 1, by0 + 1, bx1 - 1, by1 - 1, PORT_SHEET_BUTTON_RADIUS - 1, 0x32, TRUE);
            }
            DL = portSheetDrawRoundBox(DL, bx0, by0, bx1, by1, PORT_SHEET_BUTTON_RADIUS, PORT_SHEET_COL_LIST_EDGE, FALSE);
        }
        else if (hot)
        {
            DL = microcode_constructor_related_to_menus(DL, x - 2, y - 1, x + tw + 5, y + 0xE, 0x32);
        }
        DL = frontPrintText(DL, &x, &y, label, ptrFontZurichBoldChars, ptrFontZurichBold, lcolour, viGetX(), viGetY(), 0, 0);

        if (value[0] != '\0')
        {
            x = (row >= 0 && port_sheet_row_kind[row] == SHROW_OPT
                && portCrosshairSizeOption(port_sheet_row_opt[row])) ? PORT_SHEET_VALUE_X_MAX : valuex;
            if (port_sheet_twocol)
            {   /* right-aligned to the column's edge (see port_sheet_twocol) */
                s32 vh = 0, vw = 0;

                textMeasure(&vh, &vw, value, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
                x = ((slot >= PORT_SHEET_TWOCOL_ROWS) ? PORT_SHEET_COL2_VALUE_R : PORT_SHEET_COL1_VALUE_R) - vw;
            }
            y = portSheetSlotY(slot);
            if (row >= 0 && row == port_sheet_edit_row)
            {   /* being edited: the value on a dark band, the way the open
                 * list marks the entry under the cursor - the crosshair is
                 * pinned, so the band is the only thing saying where input
                 * is going */
                textMeasure(&th, &tw, value, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
                DL = microcode_constructor_related_to_menus(DL, x - 3, y - 1, x + tw + 3, y + 0xE, PORT_SHEET_COL_LIST_HOT);
                DL = frontPrintText(DL, &x, &y, value, ptrFontZurichBoldChars, ptrFontZurichBold, -1, viGetX(), viGetY(), 0, 0);
            }
            else
            {
                DL = frontPrintText(DL, &x, &y, value, ptrFontZurichBoldChars, ptrFontZurichBold, colour, viGetX(), viGetY(), 0, 0);
            }
        }
    }

    /* Keep the preview in the row's free right-hand space, clear of the value. */
    for (slot = 0; slot < portSheetSlotCount(); slot++)
    {
        const s32 row = portSheetSlotRow(slot);
        if (row >= 0 && port_sheet_row_kind[row] == SHROW_OPT
            && portCrosshairSizeOption(port_sheet_row_opt[row]))
        {
            extern s32 portCrosshairColor(void);
            extern s32 portHudScaleActive(void);
            DL = portCrosshairSliderDraw(DL, 270, portSheetSlotY(slot) + 7, 34, 324,
                portCrosshairColor(), portHudScaleActive());
            DL = microcode_constructor(DL);
        }
    }
    DL = portSheetDrawHelp(DL);   /* under the list, which may reach down over it */
    if (port_sheet_list_row >= 0)
    {
        DL = portSheetDrawList(DL); /* last, so it sits over the rows it covers */
    }
    if (portBindCaptureActive())
    {   /* REBIND: the capture says what it wants and how to
         * unbind, in the Exit prompt's window - Delete, or any button held
         * two seconds (the unbind at the top of the sheet tick) */
        const char *unbind = "Del or Hold to Unbind\n";
#if defined(GE_TVOS) && defined(GE_VIDEO)
        extern s32 portInputDeviceIsRemote(s32 dev);
        extern const char *portRemoteUnbindHint(int is_remote);

        unbind = portRemoteUnbindHint(portInputDeviceIsRemote(port_sheet_bind_dev));   /* TV-003 */
#endif
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
        extern s32 portWebTouchEnabled(void);

        if (portWebTouchEnabled())
        {
            unbind = "Tap Unbind or Cancel\n";   /* the touch overlay's buttons */
        }
#endif
        DL = portDlgDrawNote(DL, (port_sheet_bind_dev == 0) ? "Press a Key\n" : "Press a Button\n", unbind);
    }
    if (port_osk_open)
    {
        DL = portOskDraw(DL);
    }
    if (portDlgIsOpen())
    {
        DL = portDlgDraw(DL);   /* over the keyboard too, if one is somehow up */
    }

    if (port_sheet_kind == PORT_SHEET_PORTOPTS)
    {
        DL = portAddTopTabText(DL, portResetAllTabText());
    }
    else if (port_sheet_kind == PORT_SHEET_CREDITS)
    {   /* Credits has "1997" on top instead of OPTIONS */
        DL = portAddTopTabText(DL, PORT_CREDITS_TAB_TEXT);
    }
    else if (!port_sheet_twocol)
    {   /* no OPTIONS tab on Gameplay Options */
        DL = portAddTopTabText(DL, "OPTIONS\n");
    }
    if (port_sheet_page < port_sheet_pages - 1)
    {
        DL = frontAddNextTabText(DL);
    }
    DL = frontAddPreviousTabText(DL);
    if (!port_osk_open || port_osk_typing)
    {   /* Hide the crosshair over the keyboard while it is pinned, since a
         * parked crosshair looks like a second selection; it comes back while a
         * real keyboard types, when the mouse can still point at cells. */
        port_front_over_link = portSheetOverLink();   /* FORK-138 */
        DL = frontDrawCursor(DL);
    }
    return DL;
}
#endif /* !TARGET_N64 */











//********************************************************************************************************
//MISSION SELECT
//********************************************************************************************************




// Address 0x7F00DEB8 NTSC



#ifndef TARGET_N64
/* Cheat status is printed on the dossier paper in its own Zurich text. */
Gfx *portFrontPaperText(Gfx *dl, const char *text, s32 x, s32 y, f32 scale, s32 color)
{
    char line[136];
    snprintf(line, sizeof(line), "%s\n", text);
    portTextScale(scale);
    dl = microcode_constructor(dl);
    dl = frontPrintText(dl, &x, &y, line, ptrFontZurichBoldChars, ptrFontZurichBold, color, viGetX(), viGetY(), 0, 0);
    portTextScale(1.0f);
    return dl;
}

/* A stable footer leaves the filmstrip pictures and their hit areas intact.
 * Both rows sit centered in the paper strip below the grid's film edge. */
Gfx *portFrontMissionCheatSummary(Gfx *dl, s32 mission)
{
    PortMissionCheatInfo info;
    char summary[128];
    char requirement[96];
    const s32 x = 43, y = viGetY()-18;
    if (!portMissionCheatInfo(mission, selected_folder_num, &info)) return dl;
    portMissionCheatSummary(mission, &info, summary, sizeof(summary));
    portMissionCheatRequirement(&info, get_highest_unlocked_difficulty_for_level(mission), requirement, sizeof(requirement));
    dl = portFrontPaperText(dl, summary, x, y, 0.5f, portMissionCheatColor(&info));
    return portFrontPaperText(dl, requirement, x, y+7, 0.5f, 0x000000ff);
}
#endif

// Address 0x7F00E458 NTSC



//********************************************************************************************************
//DIFFICULTY SELECT
//********************************************************************************************************



#ifndef TARGET_N64
/* Reinforcements (FORK-081): the cursor is on the difficulty page's row */
s32 port_reinforcements_highlight = FALSE;
/* Headshots Only (FORK-083): likewise, on its row */
s32 port_headshots_highlight = FALSE;
/* Mission records (FORK-098): the best-time cell under the cursor, or -1 */
s32 port_record_cell_difficulty = -1;
s32 port_record_cell_record = -1;
#endif










/**
 * See notes below. Assume this is not in original codebase.
*/
struct MatchHack_front_rodata_3000 { u8 data[0xbb8]; };

/**
 * See notes below. Assume this is not in original codebase.
 * (the struct isn't, but the 3000 character newline string is)
*/
#ifndef VERSION_EU
extern const struct MatchHack_front_rodata_3000 asc_D_8004F4B4; /* UPS-002: defined in upstream's file */
#endif


//********************************************************************************************************
//007 DIFFICULTY SELECT
//********************************************************************************************************







#if !defined(VERSION_EU)
extern const struct MatchHack_front_rodata_3000 asc_D_80050074; /* UPS-002: defined in upstream's file */
#endif

/**
 * Render the 007 Mode options. The slider bars are 300 pixels wide and
 * sit 33 pixels apart vertically.
 */













#ifndef TARGET_N64
/* Port names for characters that share Rare's name (NULL = Rare's name). */
static const char *const port_mp_char_names[PORT_MP_CHAR_COUNT] = {
    [2]  = "Trevelyan (Janus)\n",
    [14] = "Scientist (M)\n",       [15] = "Scientist (F)\n",
    [21] = "Civilian (F)\n",        [22] = "Civilian (M) 1\n",
    [23] = "Civilian (M) 2\n",      [24] = "Civilian (M) 3\n",
    [25] = "Siberian Guard 1\n",    [27] = "Siberian Guard 2\n",
    [31] = "Moonraker Elite (M)\n", [32] = "Moonraker Elite (F)\n",
    [64] = "Bond (Boiler Suit)\n",  [65] = "Bond (Formal)\n",
    [66] = "Bond (Jungle)\n",       [67] = "Bond (Parka)\n",
    [68] = "Trevelyan (006)\n",     [69] = "Natalya (Jungle)\n",
};

/** The multiplayer character's menu name, with "\n". */

/* UPS-002: the table is upstream's front.c's while the menus are carried, so its size cannot be
 * asserted here; the assert returns with the table (scripts/port/upstream_putback.tsv). */

/** How many multiplayer characters there are (port_profiles.c). */

/* The order the character pickers show, as mp_chr_setup indices. The cast's
 * other outfits are stored at 64..69 so saved character numbers keep their
 * meaning; here they sit after the character they belong to. The pickers'
 * cursors (mp_char_cur / prev_select_player) are positions in this list, and
 * player_char stays a character number. */
static const u8 port_mp_char_order[PORT_MP_CHAR_COUNT] = {
    0, 64, 65, 66, 67,   /* Bond, then his other outfits */
    1, 69,               /* Natalya, then her jungle fatigues */
    2, 68,               /* Trevelyan (Janus), then 006 */
    3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18,
    19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34,
    35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50,
    51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
};

/** The character shown at picker position `pos`. */

/** The picker position of character `c`. */
#endif








#ifndef TARGET_N64
/* LIMITS (the MP setup's Limits screen, which replaced the Character row): the
 * time limit in minutes, the kill limit and the lives, 0 = none for each.
 * Game Length's presets write the first two. YOLT keeps Rare's two lives and
 * no limits, and flag tag has no kill limit. Demo playback uses Rare's
 * game_length, which the demo records. */
enum { PORT_LIM_TIME, PORT_LIM_KILLS, PORT_LIM_LIVES, PORT_LIM_COUNT };
static s32 port_mp_lim[PORT_LIM_COUNT] = { 10, 0, 0 };   /* Rare's default, LEN_10MIN */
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
static s32 port_mp_teams_on;
static s32 port_mp_team[MAX_PLAYER_COUNT] = { 0, 1, 0, 1 };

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
#endif



#ifndef TARGET_N64
extern s32 portMpWeaponIsPortSet(void);   /* mp_weapon.c: custom / random / random set, 14 and up */
#define portMpWeaponIsCustomSet portMpWeaponIsPortSet
#endif





// Address 0x7F010608 NTSC


//********************************************************************************************************
//MULTIPLAYER OPTIONS
//********************************************************************************************************






#ifndef TARGET_N64
/* menu 13's pick mode - the Game Length / Weapons lists (see portMpPickOpen) */
enum { PORT_MP_PICK_SCENARIO, PORT_MP_PICK_LENGTH, PORT_MP_PICK_WEAPONS,
       PORT_MP_PICK_CUSTOM, PORT_MP_PICK_EDIT,     /* the Weapons list's CUSTOM tab (portWset*) */
       PORT_MP_PICK_LIMITS,                        /* the Game Limits screen (portLim*) */
       PORT_MP_PICK_SETTINGS };                    /* Load / Save Settings (portMpSet*) */
#define PORT_SCEN_LISTED SCENARIO_2v2   /* Scenario's list: Rare's first five (teams are on Game Limits) */
static s32 port_mp_pick = PORT_MP_PICK_SCENARIO;
static s32 port_mp_pick_hover = -1;
static s32 port_highlight_mpsettings;   /* the setup's bottom row, Load / Save Settings */
void portMpPickOpen(s32 kind);
u8 *portWsetRowText(void);   /* the CUSTOM tab's screens, beside the pick list */
u8 *portMpLengthText(void);
void portMpSetOpen(void);
#endif

// Address 0x7F010848 NTSC





// Address 0x7F011C3C NTSC



//********************************************************************************************************
//MULTIPLAYER CHARACTER SELECT
//********************************************************************************************************



#ifndef TARGET_N64
/* The stick-held step waits for the slide to settle (prev == cur), not just for
 * its offset to be 0, since a keyboard A / D is both a C-button edge and a full
 * stick push and would otherwise step two portraits a tap; held-stick pacing is
 * unchanged. */
#define MPCHARSEL_SLIDE_IDLE(i) (mp_char_prev_select_player[i] == mp_char_cur_select_player[i])
#else
#define MPCHARSEL_SLIDE_IDLE(i) 1
#endif

// Address 0x7F011ED4 NTSC





// Address 0x7F01231C NTSC




//********************************************************************************************************
//MULTIPLAYER HANDICAP
//********************************************************************************************************



// Address 0x7F012EC4 NTSC



// Address 0x7F01317C NTSC



#ifndef TARGET_N64
//********************************************************************************************************
//PLAYER OPTIONS (port) - what MENU_MP_CONTROL_STYLE is on the port
//********************************************************************************************************
/* Player Options replaces Rare's Control Style screen: each player assigns
 * their controller, then manages their profile and control settings.
 *
 * The screen keeps Rare's split (the same quadrants as the control style,
 * character and handicap screens), and each player drives their own panel with
 * their own controller. That is why it doesn't use the sheet system, which is
 * one page, one crosshair and player 1's buttons. A panel is a row list stepped
 * with that player's stick, D-pad or C buttons, with no crosshair.
 *
 * TWO PHASES:
 *   SEATING  players 2..n in turn press a button on the pad that is theirs
 *            (input_pc.c portInputAssignBeginEx). A pad already seated this
 *            pass cannot be taken again. Player 1 is never asked: if the press
 *            that opened this screen came from slot 0's pad, that pad is
 *            player 1's and is protected too; if it came from the keyboard or
 *            mouse, slot 0's pad is fair game for somebody else. Player 1
 *            skips a player with any button / key / click; an arm also gives
 *            up by itself after ten seconds. Skipped = that player keeps
 *            whatever they had.
 *   PANELS   every player at once: Profile, Style, Config, Always Walk,
 *            Detonate, Done. When everyone is Done the screen returns to the
 *            MP setup. B on a Done panel takes it back. L / R leaves at once
 *            (the wait screens' exit, portMpWaitScreenExitPressed).
 *
 * THE SETTINGS ARE EACH PLAYER'S OWN [input] padN_* keys, written as they
 * change; a PROFILE (port/src/port_profiles.c) is a named file of them.
 * docs/port/mp-player-options.md. */
extern s32 portInputAssignBeginEx(s32 slot, s32 excludeMask);
extern s32 portInputAssignTick(void);
extern s32 portInputAssignTake(void);
extern void portInputAssignCancel(void);
extern s32 portInputSlotAnyButtonDown(s32 slot);
extern s32 portInputSlotDevice(s32 slot);
extern s32 portInputStyleRaw(s32 slot);
extern const char *portInputStyleName(s32 code);
extern s32 portInputDeviceModeIsN64(s32 dev);
extern const char *portInputDeviceLabel(s32 dev);
extern s32 portInputLayoutFitsSlot(s32 slot, s32 i);
extern s32 portJoyPortPadOptGet(s32 pad, s32 which);
extern void portJoyPortPadOptSet(s32 pad, s32 which, s32 v);
extern s32 portProfileCount(void);
extern void portProfileRescan(void);
extern const char *portProfileName(s32 i);
extern const char *portProfileActive(s32 player);
extern s32 portProfileSeatOf(const char *name);
#include "port_mpstats.h" /* the Player Options Stats page */
extern s32 portProfileLoad(s32 player, s32 i);
extern s32 portProfileSave(s32 player, const char *name);
extern void portProfileClear(s32 player);
extern s32 portProfileDelete(s32 player, const char *name);
extern s32 portProfileNameMax(void);
extern void portInputDeviceModeSet(s32 dev, s32 isN64);
extern s32 portPlayerLookUpright(s32 player);   /* options.c: 1 upright, 0 reverse */
extern s32 portPlayerLookAhead(s32 player);     /* options.c: 1 on, 0 off */
extern s32 portPlayerAutoAim(s32 player);       /* options.c: 1 on, 0 off */
extern s32 portPlayerCrosshairColor(s32 player); /* video.c: own (2+ players) or the global; -1 = red */
extern void portPlayerCrosshairSet(s32 player, s32 rgb);
extern s32 portPlayerCrosshairOwn(s32 player);   /* video.c: -2 none, -1 red, else 0xRRGGBB */

/* The row's colour is the player's own, else the global; not portPlayerCrosshairColor,
 * whose in-match rule always answers the global in the front end, so left /
 * right would never move it. */
static s32 portPpoXhairColor(s32 i)
{
    const s32 own = portPlayerCrosshairOwn(i);

    return (own >= -1) ? own : portCrosshairColor();
}

enum { PORT_PPO_SEATING, PORT_PPO_PANELS };
/* no Always Walk row - Walk is a held bind and nothing else */
enum { PORT_PPO_ROW_PROFILE,
       PORT_PPO_ROW_CHAR,      /* the player's MP character (was the Character screen) */
       PORT_PPO_ROW_STYLE, PORT_PPO_ROW_CONFIG, PORT_PPO_ROW_LOOK,
       PORT_PPO_ROW_LOOKAHEAD, /* Look Ahead */
       PORT_PPO_ROW_AUTOAIM,   /* read when Force Auto Aim is PP */
       PORT_PPO_ROW_XHAIR,     /* crosshair colour (replaced the detonate row) */
       PORT_PPO_ROW_DONE, PORT_PPO_ROW_COUNT };
enum { PORT_PPO_VIEW_ROWS, PORT_PPO_VIEW_LIST, PORT_PPO_VIEW_KEYS,
       PORT_PPO_VIEW_STATS,    /* lifetime MP stats, Player Options only */
       PORT_PPO_VIEW_CHAR };   /* Rare's character carousel, in this panel only */
#define PORT_PPO_STATS_PAGES 3   /* Record, Shooting, Awards */
#define PORT_PPO_STATS_LINES 8   /* lines a page shows; Awards scrolls through its nineteen */

#define PORT_PPO_PANEL_H    0x8C   /* Rare's quadrant, as menu11 / 0F / 10 draw it */
#define PORT_PPO_HEAD_Y     7      /* from the panel's top */
/* EIGHT ROWS: at a pitch of 15 the four-way capture clipped "Done" at the
 * quadrant's foot, so the panel rows close up to 14 (the last row's text ends ~132). */
#define PORT_PPO_ROW_Y0     22
#define PORT_PPO_ROW_PITCH  14
/* the main rows only: nine of them fit the quadrant at this pitch */
#define PORT_PPO_MAIN_Y0    18
#define PORT_PPO_MAIN_PITCH 13
#define PORT_PPO_LIST_LINES 6
#define PORT_PPO_PAD_X      10     /* panel edge to the text */
#define PORT_PPO_KEY_COLS   10
#define PORT_PPO_KEY_ROWS   5      /* four of characters + DEL / OK */
#define PORT_PPO_KEY_W      14     /* ten of them fit the four-way quadrant */
#define PORT_PPO_KEY_H      13
#define PORT_PPO_KEY_Y0     46
#define PORT_PPO_NAME_BUF   16

/* Characters allowed in a profile name, which is also its file name, so '?' is
 * excluded (it can't appear in a Windows file name). Mixed case is allowed; the
 * keys can't show case in the small font, so CAPS stays lit red while on and
 * the name field shows exactly what was typed. */
static const char port_ppo_keys[4][PORT_PPO_KEY_COLS] = {
    { '0','1','2','3','4','5','6','7','8','9' },
    { 'A','B','C','D','E','F','G','H','I','J' },
    { 'K','L','M','N','O','P','Q','R','S','T' },
    { 'U','V','W','X','Y','Z',' ','-','!','.' },
};
/* row 4's three wide buttons: where each starts, how many columns it covers */
enum { PORT_PPO_WIDE_DEL, PORT_PPO_WIDE_CAPS, PORT_PPO_WIDE_OK, PORT_PPO_WIDE_COUNT };
static const s32 port_ppo_wide_col[PORT_PPO_WIDE_COUNT]  = { 0, 3, 7 };
static const s32 port_ppo_wide_span[PORT_PPO_WIDE_COUNT] = { 3, 4, 3 };
static const char *const port_ppo_wide_text[PORT_PPO_WIDE_COUNT] = { "DEL\n", "CAPS\n", "OK\n" };

static s32 portPpoWideAt(s32 col)
{
    return (col < 3) ? PORT_PPO_WIDE_DEL : (col < 7) ? PORT_PPO_WIDE_CAPS : PORT_PPO_WIDE_OK;
}

struct PortPpoPanel {
    s32 view;
    s32 row;
    s32 done;
    s32 armed;          /* FALSE until every button has been let go once: the press that seated the player, or opened the screen, is not a pick */
    s32 listPick;
    s32 listTop;
    s32 listN;          /* profiles in the list when listPick was set */
    char listName[48];  /* the profile listPick named, if it named one */
    s32 keyRow;
    s32 keyCol;
    s32 caps;
    s32 stickDir;       /* portPpoNav: the held push, 0 none */
    f32 stickWait;
    char text[PORT_PPO_NAME_BUF];
    s32 listMode;                   /* PORT_PPO_LIST_*: the menu, Load, "Delete Which?", "Delete NAME?" */
    char delName[48];               /* PORT_PPO_LIST_DELSURE: the profile to go */
    char keyMsg[24];                /* the keyboard's OK was refused: why, in the heading */
    unsigned long long keyMsgUntil; /* portProfNow() it shows until */
    s32 statsPage;                  /* PORT_PPO_VIEW_STATS: 0 record, 1 shooting, 2 awards */
    s32 statsScroll;                /* the Awards page's first line */
    s32 stats[PORT_MPSTAT_COUNT];   /* the profile's totals, read as the page opened */
};
static struct PortPpoPanel port_ppo[MAX_PLAYER_COUNT];
static s32 port_ppo_phase;
static s32 port_ppo_seat;      /* SEATING: the player being asked, 1..n-1 */
static s32 port_ppo_exclude;   /* SEATING: slots whose pad is spoken for */
static s32 port_ppo_p1pad;     /* player 1 is on slot 0's pad (else keyboard and mouse) */

static void portPpoPanelRect(s32 i, s32 n, s32 *px, s32 *py, s32 *pw)
{
    if (n == 2)
    {
        *px = 0x26;
        *pw = 0x15E;
        *py = ((i > 0) ? PORT_PPO_PANEL_H : 0) + 0x1E;
    }
    else
    {
        *px = ((i & 1) ? 0xAF : 0) + 0x26;
        *pw = 0xAF;
        *py = ((i >= 2) ? PORT_PPO_PANEL_H : 0) + 0x1E;
    }
}

static void portPpoBeginPanels(s32 n)
{
    s32 i;

    port_ppo_phase = PORT_PPO_PANELS;
    for (i = 0; i < MAX_PLAYER_COUNT; i++)
    {
        memset(&port_ppo[i], 0, sizeof(port_ppo[i]));
    }
    (void) n;
}

static void portPpoSeatNext(s32 n)
{
    for (;;)
    {
        port_ppo_seat++;
        if (port_ppo_seat >= n)
        {
            portPpoBeginPanels(n);
            return;
        }
        if (portInputAssignBeginEx(port_ppo_seat, port_ppo_exclude))
        {
            return;
        }
    }
}

static void portPpoCharOpen(s32 i);

void portPpoInit(void)
{
    extern char *getenv(const char *);
    const char *e = getenv("GE_PPO");   /* capture harness, never midas.ini: rows | list | keys = skip the seating, open on that view */
    const s32 n = get_selected_num_players();
    s32 i;

    portInputAssignCancel();
    /* the press that chose "Player Options" is still down: whose was it? */
    port_ppo_p1pad = portInputSlotAnyButtonDown(PLAYER_1) != 0;
    port_ppo_exclude = port_ppo_p1pad ? 1 : 0;
    port_ppo_phase = PORT_PPO_SEATING;
    port_ppo_seat = 0;
    if (e != NULL && e[0] != '\0')
    {
        portPpoBeginPanels(n);
        for (i = 0; i < MAX_PLAYER_COUNT; i++)
        {
            port_ppo[i].view = (e[0] == 'l') ? PORT_PPO_VIEW_LIST : (e[0] == 'k') ? PORT_PPO_VIEW_KEYS
                             : (e[0] == 's') ? PORT_PPO_VIEW_STATS : PORT_PPO_VIEW_ROWS;
            portMpStatsLoad(portProfileActive(i), port_ppo[i].stats);   /* GE_PPO=stats[2]: page 2 */
            port_ppo[i].statsPage = (e[0] == 's' && e[1] && e[2] && e[3] && e[4]) ? ((e[5] == '2') ? 1 : (e[5] == '3') ? 2 : 0) : 0;
            port_ppo[i].statsScroll = 0;
            port_ppo[i].listN = portProfileCount();   /* the list as it opens */
            port_ppo[i].keyRow = 1;
            port_ppo[i].caps = (e[1] != 'l');   /* GE_PPO=klower: open with caps off */
            snprintf(port_ppo[i].text, sizeof(port_ppo[i].text), "%s", (e[0] == 'k') ? "BOND" : "");
        }
        if (e[0] == 'c')
        {   /* GE_PPO=char: player 1's carousel, the other panels on their rows */
            portPpoCharOpen(PLAYER_1);
        }
        return;
    }
    portPpoSeatNext(n);
}

/* This player's step this tick: 0 none, else 1 right, 2 left, 3 down, 4 up.
 * D-pad and C buttons step once a press; the stick steps at once and then
 * repeats while held - the on-screen keyboard's feel (portOskStickStep), kept
 * per player here because four people are steering at once. */
static s32 portPpoNav(s32 i)
{
    struct PortPpoPanel *p = &port_ppo[i];
    const s32 rawX = joyGetStickX(i);
    const s32 rawY = joyGetStickY(i);
    const s32 magX = (rawX < 0) ? -rawX : rawX;
    const s32 magY = (rawY < 0) ? -rawY : rawY;
    s32 dir;
    s32 mag;
    f32 t;

    dir = joyGetButtonsPressedThisFrame(i, R_JPAD | R_CBUTTONS) ? 1
        : joyGetButtonsPressedThisFrame(i, L_JPAD | L_CBUTTONS) ? 2
        : joyGetButtonsPressedThisFrame(i, D_JPAD | D_CBUTTONS) ? 3
        : joyGetButtonsPressedThisFrame(i, U_JPAD | U_CBUTTONS) ? 4 : 0;
    if (dir != 0)
    {   /* ONE KEY IS OFTEN BOTH a C button and the stick (W A S D): the push
         * is already seen, or the next tick steps again - portNavStickDir */
        p->stickDir = portNavStickDir(i);
        p->stickWait = PORT_OSK_REPEAT_FIRST;
        return dir;
    }

    if (magX < magY)
    {
        mag = magY;
        dir = (rawY > 0) ? 4 : 3;   /* N64 stick Y is positive UP */
    }
    else
    {
        mag = magX;
        dir = (rawX > 0) ? 1 : 2;
    }
    if (mag <= PORT_OSK_STICK_DEAD)
    {
        p->stickDir = 0;
        p->stickWait = 0.0f;
        return 0;
    }
    if (dir != p->stickDir)
    {
        p->stickDir = dir;
        p->stickWait = PORT_OSK_REPEAT_FIRST;
        return dir;
    }
    p->stickWait -= (f32) g_GlobalTimerDelta / 60.0f;   /* delta is in 60Hz FIELDS */
    if (p->stickWait > 0.0f)
    {
        return 0;
    }
    if (mag > PORT_OSK_STICK_FULL)
    {
        mag = PORT_OSK_STICK_FULL;
    }
    t = (f32) (mag - PORT_OSK_STICK_DEAD) / (f32) (PORT_OSK_STICK_FULL - PORT_OSK_STICK_DEAD);
    p->stickWait = PORT_OSK_REPEAT_SLOW + (PORT_OSK_REPEAT_FAST - PORT_OSK_REPEAT_SLOW) * t;
    return dir;
}

/* the pad this player's Style and Config rows act on, or -1: an empty slot,
 * or player 1 on the keyboard (slot 0's pad, if any, is not what they hold) */
static s32 portPpoDevice(s32 i)
{
    if (i == PLAYER_1 && !port_ppo_p1pad)
    {
        return -1;
    }
    return portInputSlotDevice(i);
}

static s32 portPpoConfigFits(s32 i)
{
    s32 c;

    for (c = 0; c < portInputLayoutCount(); c++)
    {
        if (portInputLayoutFitsSlot(i, c))
        {
            return TRUE;
        }
    }
    return FALSE;
}

static s32 portPpoRowDisabled(s32 i, s32 row)
{
    const s32 dev = portPpoDevice(i);

    if (row == PORT_PPO_ROW_STYLE)
    {   /* any pad: the row is the input mode AND the style (portPpoRowStep) */
        return dev < 0;
    }
    if (row == PORT_PPO_ROW_CONFIG)
    {
        return dev < 0 || !portPpoConfigFits(i);
    }
    return FALSE;
}

static const char *portPpoRowLabel(s32 row)
{
    static const char *const label[PORT_PPO_ROW_COUNT] = {
        "Profile\n", "Character\n", "Style\n", "Config\n", "Look Up/Down\n", "Look Ahead\n", "Auto-Aim\n", "Crosshair\n", "Done\n",
    };

    return label[row];
}

static const char *portPpoRowValue(s32 i, s32 row)
{
    static char text[MAX_PLAYER_COUNT][48];
    const s32 dev = portPpoDevice(i);

    text[i][0] = '\0';
    switch (row)
    {
        case PORT_PPO_ROW_PROFILE:
            /* no value: the panel's heading already names the profile */
            break;
        case PORT_PPO_ROW_CHAR:
            /* no value: A opens the carousel, which shows the pick */
            break;
        case PORT_PPO_ROW_STYLE:
        {
            const s32 code = portInputStyleRaw(i);

            /* One list: "Port" (the port drives the pad directly), then the
             * N64 styles 1.1 .. 2.4. "Auto" is shown, never offered, for an
             * N64-mode pad with no style picked. */
            /* Player 1 on keyboard and mouse shows "KBM": it has no style and no bind config,
             * so both rows are grey (portPpoDevice answers -1). */
            snprintf(text[i], sizeof(text[i]), "%s\n", (i == PLAYER_1 && !port_ppo_p1pad) ? "KBM"
                     : (dev < 0) ? "-"
                     : !portInputDeviceModeIsN64(dev) ? "Port"
                     : (code < 0) ? "Auto" : portInputStyleName(code));
            break;
        }
        case PORT_PPO_ROW_LOOK:
            /* Rare's own names for look inversion, as the General Settings
             * sheet and the watch spell them; Reverse (Rare's default) =
             * inverted. */
            snprintf(text[i], sizeof(text[i]), "%s\n", portPlayerLookUpright(i) ? "Upright" : "Reverse");
            break;
        case PORT_PPO_ROW_LOOKAHEAD:
            /* Rare's own option, its own words (the GENERAL SETTINGS sheet's On / Off) */
            snprintf(text[i], sizeof(text[i]), "%s\n", portPlayerLookAhead(i) ? "On" : "Off");
            break;
        case PORT_PPO_ROW_AUTOAIM:
            snprintf(text[i], sizeof(text[i]), "%s\n", portPlayerAutoAim(i) ? "On" : "Off");
            break;
        case PORT_PPO_ROW_CONFIG:
        {
            /* a fresh install has picked no config: name the one the pad is on */
            const char *a = (dev < 0) ? "-" : portInputLayoutShown(dev);

            snprintf(text[i], sizeof(text[i]), "%s\n", (a != NULL && a[0] != '\0') ? a : "None");
            break;
        }
        case PORT_PPO_ROW_XHAIR:
        {   /* the colour in force for this player: their own, else the global */
            const s32 rgb = portPpoXhairColor(i);
            s32 k;
            const char *name = "Custom\n";

            for (k = 0; k < PORT_XHAIR_COUNT; k++)
            {
                if (port_xhair_rgb[k] == rgb)
                {
                    name = port_xhair_name[k];
                }
            }
            snprintf(text[i], sizeof(text[i]), "%s", name);
            break;
        }
        default:
            break;
    }
    return text[i];
}

static void portPpoRowStep(s32 i, s32 row, s32 dir)
{
    const s32 dev = portPpoDevice(i);

    if (portPpoRowDisabled(i, row))
    {
        return;
    }
    if (row == PORT_PPO_ROW_STYLE)
    {   /* Position 0 is Port mode, 1..8 the styles; picking a style also sets
         * N64 mode (padN_inputmode), while picking Port keeps the stored style
         * for next time. From "Auto" or a "2.x P2" code, right goes to 1.1 and
         * left to Port. */
        extern s32 portInputDeviceIsRaphnet(s32 dev);
        const s32 code = portInputStyleRaw(i);
        const s32 cur = !portInputDeviceModeIsN64(dev) ? 0 : (code >= 0 && code <= 7) ? code + 1 : -1;
        /* a raphnet is always N64 - the mode setter refuses Port - so
         * its row cycles the eight styles only, 2.4 wrapping to 1.1 */
        const s32 next = portInputDeviceIsRaphnet(dev)
                       ? ((cur < 0) ? ((dir > 0) ? 1 : 8) : ((cur - 1 + dir + 8) % 8) + 1)
                       : (cur < 0) ? ((dir > 0) ? 1 : 0) : (cur + dir + 9) % 9;

        if (next == 0)
        {
            portInputDeviceModeSet(dev, FALSE);
        }
        else
        {
            if (!portInputDeviceModeIsN64(dev))
            {
                portInputDeviceModeSet(dev, TRUE);
            }
            portInputDeviceStyleSet(dev, next - 1);
        }
    }
    else if (row == PORT_PPO_ROW_LOOK)
    {
        portJoyPortPadOptSet(i, 2, !portPlayerLookUpright(i));
    }
    else if (row == PORT_PPO_ROW_LOOKAHEAD)
    {
        portJoyPortPadOptSet(i, 3, !portPlayerLookAhead(i));
    }
    else if (row == PORT_PPO_ROW_AUTOAIM)
    {
        portJoyPortPadOptSet(i, 4, !portPlayerAutoAim(i));
    }
    else if (row == PORT_PPO_ROW_CONFIG)
    {   /* the next bind config MADE FOR THIS PAD (portInputLayoutFitsSlot),
         * stepping from the one in use when none was picked */
        const char *active = portInputLayoutShown(dev);
        const s32 n = portInputLayoutCount();
        s32 cur = -1;
        s32 c, k;

        for (c = 0; c < n; c++)
        {
            if (active != NULL && strcmp(portInputLayoutName(c), active) == 0)
            {
                cur = c;
                break;
            }
        }
        for (k = 1; k <= n; k++)
        {
            c = (((cur < 0 && dir < 0) ? 0 : cur) + dir * k) % n;
            if (c < 0)
            {
                c += n;
            }
            if (portInputLayoutFitsSlot(i, c))
            {
                if (c != cur)
                {
                    portInputLayoutApply(dev, c);
                }
                break;
            }
        }
    }
    else if (row == PORT_PPO_ROW_XHAIR)
    {   /* the folder's colour list, from the colour in force, wrapping */
        const s32 rgb = portPpoXhairColor(i);
        s32 k = 0;
        s32 at;

        for (at = 0; at < PORT_XHAIR_COUNT; at++)
        {
            if (port_xhair_rgb[at] == rgb)
            {
                k = at;
                break;
            }
        }
        k = (k + ((dir < 0) ? PORT_XHAIR_COUNT - 1 : 1)) % PORT_XHAIR_COUNT;
        portPlayerCrosshairSet(i, port_xhair_rgb[k]);
    }
}

/* THE PROFILE MENU: the Profile row opens four entries:
 *
 *   New      the name keyboard (New Profile)
 *   Load     "Load Profile": every file in Data/Profiles, then - for a player
 *            who has one loaded - No Profile (unload)
 *   Delete   "Delete Which?" (the profiles), then "Delete NAME?" No / Yes
 *   Stats    the loaded profile's Stats page
 *
 * Load / Delete are greyed with no profiles on disk, Stats with none loaded. B
 * steps back one level. A profile loaded by another player is listed greyed as
 * "NAME (P2)" and cannot be picked (one player per profile). There is no Save
 * entry: a loaded profile saves itself (port_profiles.c AUTOSAVE). */
enum { PORT_PPO_LIST_TOP, PORT_PPO_LIST_LOAD, PORT_PPO_LIST_DELWHICH, PORT_PPO_LIST_DELSURE };
enum { PORT_PPO_PICK_LOAD, PORT_PPO_PICK_NEW, PORT_PPO_PICK_DELETE, PORT_PPO_PICK_STATS, PORT_PPO_PICK_NONE,
       PORT_PPO_PICK_DEL_NO, PORT_PPO_PICK_DEL_YES, PORT_PPO_PICK_OPENLOAD };

static s32 portPpoListCount(s32 i)
{
    switch (port_ppo[i].listMode)
    {
        case PORT_PPO_LIST_TOP:      return 4;
        case PORT_PPO_LIST_LOAD:     return portProfileCount() + ((portProfileActive(i)[0] != '\0') ? 1 : 0);
        case PORT_PPO_LIST_DELWHICH: return portProfileCount();
        default:                     return 2;
    }
}

static s32 portPpoListKind(s32 i, s32 idx)
{
    switch (port_ppo[i].listMode)
    {
        case PORT_PPO_LIST_TOP:
            return (idx == 0) ? PORT_PPO_PICK_NEW : (idx == 1) ? PORT_PPO_PICK_OPENLOAD
                 : (idx == 2) ? PORT_PPO_PICK_DELETE : PORT_PPO_PICK_STATS;
        case PORT_PPO_LIST_LOAD:
            return (idx < portProfileCount()) ? PORT_PPO_PICK_LOAD : PORT_PPO_PICK_NONE;
        case PORT_PPO_LIST_DELWHICH:
            return PORT_PPO_PICK_LOAD;   /* a profile - the pick deletes rather than loads */
        default:
            return (idx == 0) ? PORT_PPO_PICK_DEL_NO : PORT_PPO_PICK_DEL_YES;
    }
}

/* list entry idx is a profile sitting in ANOTHER seat */
static s32 portPpoListTaken(s32 i, s32 idx)
{
    s32 seat;

    if (portPpoListKind(i, idx) != PORT_PPO_PICK_LOAD)
    {
        return FALSE;
    }
    seat = portProfileSeatOf(portProfileName(idx));
    return seat >= 0 && seat != i;
}

/* greyed and not a pick: another seat's profile, or a menu entry with nothing behind it */
static s32 portPpoListGrey(s32 i, s32 idx)
{
    switch (portPpoListKind(i, idx))
    {
        case PORT_PPO_PICK_OPENLOAD:
        case PORT_PPO_PICK_DELETE:   return portProfileCount() == 0;
        case PORT_PPO_PICK_STATS:    return portProfileActive(i)[0] == '\0';
        default:                     return portPpoListTaken(i, idx);
    }
}

static const char *portPpoListText(s32 i, s32 idx)
{
    static char text[MAX_PLAYER_COUNT][48];

    switch (portPpoListKind(i, idx))
    {
        case PORT_PPO_PICK_LOAD:
            if (portPpoListTaken(i, idx))
            {
                snprintf(text[i], sizeof(text[i]), "%s (P%d)\n", portProfileName(idx),
                         (int) portProfileSeatOf(portProfileName(idx)) + 1);
            }
            else
            {
                snprintf(text[i], sizeof(text[i]), "%s\n", portProfileName(idx));
            }
            break;
        case PORT_PPO_PICK_NEW:      snprintf(text[i], sizeof(text[i]), "New\n"); break;
        case PORT_PPO_PICK_OPENLOAD: snprintf(text[i], sizeof(text[i]), "Load\n"); break;
        case PORT_PPO_PICK_DELETE:   snprintf(text[i], sizeof(text[i]), "Delete\n"); break;
        case PORT_PPO_PICK_STATS:    snprintf(text[i], sizeof(text[i]), "Stats\n"); break;
        case PORT_PPO_PICK_DEL_NO:   snprintf(text[i], sizeof(text[i]), "No\n"); break;
        case PORT_PPO_PICK_DEL_YES:  snprintf(text[i], sizeof(text[i]), "Yes, Delete\n"); break;
        default:                     snprintf(text[i], sizeof(text[i]), "No Profile\n"); break;
    }
    return text[i];
}

/* switch the list to `mode`, the highlight on `pick` */
static void portPpoListMode(s32 i, s32 mode, s32 pick)
{
    struct PortPpoPanel *p = &port_ppo[i];

    p->listMode = mode;
    p->listPick = pick;
    p->listTop = (pick >= PORT_PPO_LIST_LINES) ? pick - PORT_PPO_LIST_LINES + 1 : 0;
    p->listN = portProfileCount();
    p->listName[0] = '\0';
}

static void portPpoListOpen(s32 i)
{
    struct PortPpoPanel *p = &port_ppo[i];

    portProfileRescan();   /* somebody else may have saved one a moment ago */
    p->view = PORT_PPO_VIEW_LIST;
    portPpoListMode(i, PORT_PPO_LIST_TOP, 0);
}

static void portPpoKeysOpen(s32 i)
{
    struct PortPpoPanel *p = &port_ppo[i];

    p->view = PORT_PPO_VIEW_KEYS;
    p->keyRow = 1;
    p->keyCol = 0;
    p->caps = TRUE;
    p->text[0] = '\0';
}

/* The Character row's A: Rare's carousel in this player's panel only, on
 * Rare's own per-player state (mp_char_*_select_player and friends), so the
 * other panels carry on. init_menu0f_mpcharsel's texture loads come first;
 * texLoad keeps what the pool already holds. */
static void portPpoCharOpen(s32 i)
{
    const s32 cur = (player_char[i] >= 0) ? player_char[i] : i;
    s32 c;

    for (c = 0; c < PORT_MP_CHAR_COUNT; c++)
    {
        s32 k;

        for (k = 0; k < 4; k++)
        {
            if (mpcharselimages[mp_chr_setup[c].select_photo * 4 + k].index < (u32)(MAX_TEXTURES - 1))
            {
                texLoadFromTextureNum((s32) mpcharselimages[mp_chr_setup[c].select_photo * 4 + k].index, 0);
            }
        }
    }
    mp_char_cur_select_player[i] = portMpCharPos(cur);   /* positions in the shown order */
    mp_char_prev_select_player[i] = portMpCharPos(cur);
    mp_char_select_scroll_offset[i] = 0;
    player_has_selected_char[i] = 0;
    size_mp_select_image_player[i] = 0;
    port_ppo[i].view = PORT_PPO_VIEW_CHAR;
}

/* interface_menu0F_mpcharsel's loop body for one player. A picks (the portrait
 * grows, then the panel goes back to its rows); B backs out with the character
 * as it was. */
static void portPpoCharTick(s32 i)
{
    const s32 step30 = (g_ClockTimer > 0);
    s32 at;

    if (player_has_selected_char[i])
    {
        if (step30 && (size_mp_select_image_player[i] < 0xb) && MPCHARSEL_SLIDE_IDLE(i))
        {
            size_mp_select_image_player[i]++;
        }
        if (size_mp_select_image_player[i] >= 0xb)
        {
            port_ppo[i].view = PORT_PPO_VIEW_ROWS;
            return;
        }
    }
    else if (joyGetButtonsPressedThisFrame(i, B_BUTTON))
    {
        port_ppo[i].view = PORT_PPO_VIEW_ROWS;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        return;
    }
    else if (joyGetButtonsPressedThisFrame(i, L_JPAD | L_CBUTTONS))
    {
        if (mp_char_cur_select_player[i] > 0)
        {
            mp_char_cur_select_player[i]--;
        }
    }
    else if (joyGetButtonsPressedThisFrame(i, R_JPAD | R_CBUTTONS))
    {
        if (mp_char_cur_select_player[i] < (num_chars_selectable_mp - 1))
        {
            mp_char_cur_select_player[i]++;
        }
    }
    else if (joyGetButtonsPressedThisFrame(i, A_BUTTON | Z_TRIG | START_BUTTON))
    {
        player_char[i] = portMpCharAt(mp_char_cur_select_player[i]);
        size_mp_select_image_player[i] = 1;
        player_has_selected_char[i] = 1;
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
    }
    else if (joyGetStickXInRange(i, -2, 1) > 0)
    {
        if (step30 && mp_char_select_scroll_offset[i] == 0 && MPCHARSEL_SLIDE_IDLE(i)
            && mp_char_cur_select_player[i] < (num_chars_selectable_mp - 1))
        {
            mp_char_cur_select_player[i]++;
        }
    }
    else if (step30 && (joyGetStickXInRange(i, -2, 1) < -1) && (mp_char_select_scroll_offset[i] == 0) && MPCHARSEL_SLIDE_IDLE(i))
    {
        if (mp_char_cur_select_player[i] > 0)
        {
            mp_char_cur_select_player[i]--;
        }
    }

    /* the slide toward the current pick, 0xC a step */
    at = (mp_char_prev_select_player[i] * 0x54) + mp_char_select_scroll_offset[i];
    if (!step30)
    {
        /* between 30 Hz steps: the slide holds where it is */
    }
    else if (mp_char_cur_select_player[i] * 0x54 < at)
    {
        mp_char_select_scroll_offset[i] -= 0xC;
        if (mp_char_select_scroll_offset[i] < 0)
        {
            mp_char_select_scroll_offset[i] += 0x54;
            mp_char_prev_select_player[i]--;
        }
    }
    else if (at < mp_char_cur_select_player[i] * 0x54)
    {
        mp_char_select_scroll_offset[i] += 0xC;
        if (mp_char_select_scroll_offset[i] >= 0x54)
        {
            mp_char_select_scroll_offset[i] -= 0x54;
            mp_char_prev_select_player[i]++;
        }
    }
}

static s32 portPpoNameUsable(const char *s)
{
    for (; *s != '\0'; s++)
    {
        if (*s != ' ' && *s != '.')
        {
            return TRUE;
        }
    }
    return FALSE;
}

static void portPpoPanelTick(s32 i)
{
    struct PortPpoPanel *p = &port_ppo[i];
    const s32 accept = joyGetButtonsPressedThisFrame(i, A_BUTTON | Z_TRIG);
    const s32 back = joyGetButtonsPressedThisFrame(i, B_BUTTON);
    const s32 start = joyGetButtonsPressedThisFrame(i, START_BUTTON);
    s32 nav;

    if (!p->armed)
    {
        if (joyGetButtons(i, A_BUTTON | Z_TRIG | B_BUTTON | START_BUTTON) == 0)
        {
            p->armed = TRUE;
        }
        return;
    }
    if (p->done)
    {
        if (back)
        {
            p->done = FALSE;
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        return;
    }
    if (p->view == PORT_PPO_VIEW_CHAR)
    {   /* Rare's carousel reads the pad itself */
        portPpoCharTick(i);
        return;
    }
    nav = portPpoNav(i);

    if (p->view == PORT_PPO_VIEW_ROWS)
    {
        if (nav == 3) p->row = (p->row + 1) % PORT_PPO_ROW_COUNT;
        if (nav == 4) p->row = (p->row + PORT_PPO_ROW_COUNT - 1) % PORT_PPO_ROW_COUNT;
        if (nav == 1 || nav == 2)
        {
            portPpoRowStep(i, p->row, (nav == 1) ? 1 : -1);
        }
        if (start)
        {   /* START = "I am done", from any row */
            p->done = TRUE;
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        else if (accept)
        {
            if (p->row == PORT_PPO_ROW_PROFILE)
            {
                portPpoListOpen(i);
            }
            else if (p->row == PORT_PPO_ROW_CHAR)
            {
                portPpoCharOpen(i);
            }
            else if (p->row == PORT_PPO_ROW_DONE)
            {
                p->done = TRUE;
            }
            else
            {
                portPpoRowStep(i, p->row, 1);
            }
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        return;
    }

    if (p->view == PORT_PPO_VIEW_LIST)
    {
        const s32 m = portProfileCount();
        s32 n;

        if (m != p->listN && (p->listMode == PORT_PPO_LIST_TOP || p->listMode == PORT_PPO_LIST_DELSURE))
        {
            p->listN = m;   /* fixed entries; "Delete NAME?" holds the name by value */
        }
        if (m != p->listN)
        {   /* another panel saved a profile and the list re-sorted under
             * this one. The pick follows what it NAMED: the same profile by
             * name, or No Profile by its place after the list. */
            if (p->listPick >= p->listN)
            {
                p->listPick += m - p->listN;
            }
            else
            {
                s32 k;

                for (k = 0; k < m && strcmp(portProfileName(k), p->listName) != 0; k++)
                {
                }
                p->listPick = (k < m) ? k : 0;
            }
            p->listN = m;
        }
        n = portPpoListCount(i);
        if (n <= 0)
        {   /* Load / Delete Which? with nothing left (another panel deleted the last) */
            portPpoListMode(i, PORT_PPO_LIST_TOP, 0);
            n = portPpoListCount(i);
        }
        if (p->listPick >= n) p->listPick = n - 1;
        if (p->listPick < 0) p->listPick = 0;
        if (nav == 3) p->listPick = (p->listPick + 1) % n;
        if (nav == 4) p->listPick = (p->listPick + n - 1) % n;
        if (portPpoListKind(i, p->listPick) == PORT_PPO_PICK_LOAD)
        {
            snprintf(p->listName, sizeof(p->listName), "%s", portProfileName(p->listPick));
        }
        if (p->listPick < p->listTop) p->listTop = p->listPick;
        if (p->listPick >= p->listTop + PORT_PPO_LIST_LINES) p->listTop = p->listPick - PORT_PPO_LIST_LINES + 1;
        if (back)
        {   /* one level back: Delete NAME? -> Delete Which? -> the menu -> the rows */
            if (p->listMode == PORT_PPO_LIST_DELSURE)
            {
                portPpoListMode(i, PORT_PPO_LIST_DELWHICH, 0);
            }
            else if (p->listMode == PORT_PPO_LIST_DELWHICH)
            {
                portPpoListMode(i, PORT_PPO_LIST_TOP, 2);
            }
            else if (p->listMode == PORT_PPO_LIST_LOAD)
            {
                portPpoListMode(i, PORT_PPO_LIST_TOP, 1);
            }
            else
            {
                p->view = PORT_PPO_VIEW_ROWS;
            }
        }
        else if (accept && portPpoListGrey(i, p->listPick))
        {
            /* greyed: another seat's profile, or an entry with nothing behind it */
        }
        else if (accept && p->listMode == PORT_PPO_LIST_DELWHICH)
        {   /* this one: ask first, No highlighted */
            snprintf(p->delName, sizeof(p->delName), "%s", portProfileName(p->listPick));
            portPpoListMode(i, PORT_PPO_LIST_DELSURE, 0);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        else if (accept)
        {
            switch (portPpoListKind(i, p->listPick))
            {
                case PORT_PPO_PICK_NEW:
                    portPpoKeysOpen(i);
                    break;
                case PORT_PPO_PICK_OPENLOAD:
                    portPpoListMode(i, PORT_PPO_LIST_LOAD, 0);
                    break;
                case PORT_PPO_PICK_DELETE:
                    portPpoListMode(i, PORT_PPO_LIST_DELWHICH, 0);
                    break;
                case PORT_PPO_PICK_STATS:
                    p->view = PORT_PPO_VIEW_STATS;
                    p->statsPage = 0;
                    p->statsScroll = 0;
                    portMpStatsLoad(portProfileActive(i), p->stats);
                    break;
                case PORT_PPO_PICK_LOAD:
                    portProfileLoad(i, p->listPick);
                    p->view = PORT_PPO_VIEW_ROWS;
                    break;
                case PORT_PPO_PICK_DEL_NO:
                    portPpoListMode(i, PORT_PPO_LIST_DELWHICH, 0);
                    break;
                case PORT_PPO_PICK_DEL_YES:
                    portProfileDelete(i, p->delName);
                    portProfileRescan();
                    portPpoListMode(i, PORT_PPO_LIST_TOP, 2);   /* back on the menu, on Delete */
                    break;
                default:   /* No Profile */
                    portProfileClear(i);
                    p->view = PORT_PPO_VIEW_ROWS;
                    break;
            }
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        return;
    }

    if (p->view == PORT_PPO_VIEW_STATS)
    {   /* left / right turn the page; A, B or START go back to the profile menu, on Stats */
        if (nav == 1) { p->statsPage = (p->statsPage + 1) % PORT_PPO_STATS_PAGES; p->statsScroll = 0; }
        if (nav == 2) { p->statsPage = (p->statsPage + PORT_PPO_STATS_PAGES - 1) % PORT_PPO_STATS_PAGES; p->statsScroll = 0; }
        if (p->statsPage == 2)
        {   /* up / down scroll the Awards page's nineteen lines */
            const s32 maxscroll = 2 + PORT_MPSTAT_AWARDS - PORT_PPO_STATS_LINES;

            if (nav == 3 && p->statsScroll < maxscroll) p->statsScroll++;
            if (nav == 4 && p->statsScroll > 0) p->statsScroll--;
        }
        if (back || accept || start)
        {
            p->view = PORT_PPO_VIEW_LIST;
            portPpoListMode(i, PORT_PPO_LIST_TOP, 3);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        return;
    }

    {   /* The keyboard: row 4 is three wide buttons, DEL / CAPS / OK (port_ppo_wide_*).
         * B deletes a character or backs out of an empty field, and START = OK. */
        s32 len = (s32) strlen(p->text);
        s32 ok = FALSE;

        if (p->keyRow == 4 && (nav == 1 || nav == 2))
        {   /* button to button, landing on the next one's first column */
            const s32 w = (portPpoWideAt(p->keyCol) + ((nav == 1) ? 1 : PORT_PPO_WIDE_COUNT - 1)) % PORT_PPO_WIDE_COUNT;

            p->keyCol = port_ppo_wide_col[w];
        }
        else if (nav == 1) p->keyCol = (p->keyCol + 1) % PORT_PPO_KEY_COLS;
        else if (nav == 2) p->keyCol = (p->keyCol + PORT_PPO_KEY_COLS - 1) % PORT_PPO_KEY_COLS;
        if (nav == 3) p->keyRow = (p->keyRow + 1) % PORT_PPO_KEY_ROWS;
        if (nav == 4) p->keyRow = (p->keyRow + PORT_PPO_KEY_ROWS - 1) % PORT_PPO_KEY_ROWS;

        if (back)
        {
            if (len > 0)
            {
                p->text[len - 1] = '\0';
            }
            else
            {
                portPpoListOpen(i);
            }
        }
        else if (start)
        {
            ok = TRUE;
        }
        else if (accept)
        {
            if (p->keyRow < 4)
            {
                if (len < portProfileNameMax() && len < PORT_PPO_NAME_BUF - 1)
                {
                    char ch = port_ppo_keys[p->keyRow][p->keyCol];

                    if (!p->caps && ch >= 'A' && ch <= 'Z')
                    {
                        ch = (char) (ch - 'A' + 'a');
                    }
                    p->text[len] = ch;
                    p->text[len + 1] = '\0';
                }
            }
            else if (portPpoWideAt(p->keyCol) == PORT_PPO_WIDE_DEL)
            {
                if (len > 0)
                {
                    p->text[len - 1] = '\0';
                }
            }
            else if (portPpoWideAt(p->keyCol) == PORT_PPO_WIDE_CAPS)
            {
                p->caps = !p->caps;
            }
            else
            {
                ok = TRUE;
            }
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        }
        if (ok && portPpoNameUsable(p->text) && portProfileSave(i, p->text))
        {
            p->view = PORT_PPO_VIEW_ROWS;
        }
        else if (ok)
        {   /* refused: say why for two seconds, in place of the heading */
            extern unsigned long long portProfNow(void);
            const s32 seat = portProfileSeatOf(p->text);

            if (!portPpoNameUsable(p->text))
            {
                snprintf(p->keyMsg, sizeof(p->keyMsg), "Type a Name");
            }
            else if (seat >= 0 && seat != i)
            {
                snprintf(p->keyMsg, sizeof(p->keyMsg), "In Use by P%d", (int) seat + 1);
            }
            else
            {
                snprintf(p->keyMsg, sizeof(p->keyMsg), "Could Not Save");
            }
            p->keyMsgUntil = portProfNow() + 2000000ull;
        }
    }
}

void portPpoInterface(void)
{
    const s32 n = get_selected_num_players();
    s32 ndone = 0;
    s32 i;

    disable_all_switches(walletinst[0]);
    set_item_visibility_in_objinstance(walletinst[0], SW_TABS, 1);
    set_item_visibility_in_objinstance(walletinst[0], SW_BLANK, 1);
    frontUpdateControlStickPosition();

    if (port_ppo_phase == PORT_PPO_SEATING)
    {   /* an armed seat OWNS the tick: every pad is blanked while it listens */
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
        extern s32 portWebTouchTakeBack(void);

        if (portWebTouchTakeBack())
        {   /* the touch overlay's Cancel skips this seat, as player 1's key or click does */
            portInputAssignCancel();
            port_ppo_exclude |= (1 << port_ppo_seat);
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
            portPpoSeatNext(n);
            return;
        }
#endif
        if (portInputAssignTick())
        {
            portInputAssignTake();   /* a pad, a skip or a timeout: all move on */
            port_ppo_exclude |= (1 << port_ppo_seat);   /* whatever they hold now is theirs */
            sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
            portPpoSeatNext(n);
        }
        return;
    }

    for (i = 0; i < n; i++)
    {
        portPpoPanelTick(i);
        if (port_ppo[i].done)
        {
            ndone++;
        }
    }
    if (portMpWaitScreenExitPressed(n))
    {
        sndPlaySfx((struct ALBankAlt_s *) g_musicSfxBufferPtr, DOOR_METAL_CLOSE2_SFX, NULL);
        frontChangeMenu(MENU_MP_OPTIONS, 0);
    }
    else if (ndone == n)
    {
        frontChangeMenu(MENU_MP_OPTIONS, 0);
    }
}

/* text centred on cx; the frontend font */
static Gfx *portPpoPrintCentred(Gfx *DL, s32 cx, s32 y, const char *text, s32 alpha)
{
    s32 th, tw;
    s32 x;

    textMeasure(&th, &tw, (u8 *) text, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
    x = cx - (tw >> 1);
    DL = microcode_constructor(DL);
    return frontPrintText(DL, &x, &y, (s8 *) text, ptrFontZurichBoldChars, ptrFontZurichBold, alpha, viGetX(), viGetY(), 0, 0);
}

static Gfx *portPpoDrawRows(Gfx *DL, s32 i, s32 px, s32 py, s32 pw)
{
    const struct PortPpoPanel *p = &port_ppo[i];
    s32 row;

    for (row = 0; row < PORT_PPO_ROW_COUNT; row++)
    {
        const s32 y0 = py + PORT_PPO_MAIN_Y0 + row * PORT_PPO_MAIN_PITCH;
        const s32 grey = p->done || portPpoRowDisabled(i, row);
        const char *label = (row == PORT_PPO_ROW_DONE && p->done) ? "Ready\n" : portPpoRowLabel(row);
        const char *value = portPpoRowValue(i, row);
        s32 th, lw, vw;
        s32 x, y;

        if (row == p->row && !p->done)
        {
            DL = microcode_constructor_related_to_menus(DL, px + 7, y0 - 1, px + pw - 7, y0 + PORT_PPO_MAIN_PITCH - 1, 0x32);
        }
        textMeasure(&th, &lw, (u8 *) label, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        x = px + PORT_PPO_PAD_X;
        y = y0;
        DL = microcode_constructor(DL);
        DL = frontPrintText(DL, &x, &y, (s8 *) label, ptrFontZurichBoldChars, ptrFontZurichBold, grey ? 0x70 : 0xFF, viGetX(), viGetY(), 0, 0);
        if (value[0] != '\0')
        {   /* RIGHT-ALIGNED, and never over its label: a long bind config
             * name starts just past the label and runs off the panel's edge
             * (the panel's scissor cuts it) rather than being drawn on top */
            textMeasure(&th, &vw, (u8 *) value, ptrFontZurichBoldChars, ptrFontZurichBold, 0);
            x = px + pw - PORT_PPO_PAD_X - vw;
            if (x < px + PORT_PPO_PAD_X + lw + 8)
            {
                x = px + PORT_PPO_PAD_X + lw + 8;
            }
            y = y0;
            DL = microcode_constructor(DL);
            DL = frontPrintText(DL, &x, &y, (s8 *) value, ptrFontZurichBoldChars, ptrFontZurichBold, grey ? 0x70 : 0xFF, viGetX(), viGetY(), 0, 0);
        }
    }
    return DL;
}

static Gfx *portPpoDrawList(Gfx *DL, s32 i, s32 px, s32 py, s32 pw)
{
    const struct PortPpoPanel *p = &port_ppo[i];
    const s32 n = portPpoListCount(i);
    s32 line;

    for (line = 0; line < PORT_PPO_LIST_LINES && p->listTop + line < n; line++)
    {
        const s32 idx = p->listTop + line;
        const s32 y0 = py + PORT_PPO_ROW_Y0 + line * PORT_PPO_ROW_PITCH;
        s32 x = px + PORT_PPO_PAD_X;
        s32 y = y0;

        if (idx == p->listPick)
        {
            DL = microcode_constructor_related_to_menus(DL, px + 7, y0 - 1, px + pw - 7, y0 + PORT_PPO_ROW_PITCH - 1, 0x32);
        }
        DL = microcode_constructor(DL);
        DL = frontPrintText(DL, &x, &y, (s8 *) portPpoListText(i, idx), ptrFontZurichBoldChars, ptrFontZurichBold,
                            portPpoListGrey(i, idx) ? 0x70 : 0xFF, viGetX(), viGetY(), 0, 0);
    }
    return DL;
}

/* "1h 05m" / "4m 09s" */
static void portPpoStatsTime(char *out, size_t n, s32 secs)
{
    if (secs >= 3600)
    {
        snprintf(out, n, "%dh %02dm\n", (int) (secs / 3600), (int) ((secs / 60) % 60));
    }
    else
    {
        snprintf(out, n, "%dm %02ds\n", (int) (secs / 60), (int) (secs % 60));
    }
}

/* n * 100 / d as "42%", "-" when there is nothing to divide by */
static void portPpoStatsPct(char *out, size_t n, s32 num, s32 den)
{
    if (den <= 0)
    {
        snprintf(out, n, "-\n");
        return;
    }
    num = (num > den) ? den : num;   /* shotgun pellets: hits can outnumber trigger pulls */
    snprintf(out, n, "%d%%\n", (int) ((num * 100 + den / 2) / den));
}

/* THE STATS PAGE: eight label / value lines in the rows' places, two pages */
static Gfx *portPpoDrawStats(Gfx *DL, s32 i, s32 px, s32 py, s32 pw)
{
    const struct PortPpoPanel *p = &port_ppo[i];
    const s32 *v = p->stats;
    const s32 hits = v[PORT_MPSTAT_HEAD] + v[PORT_MPSTAT_BODY] + v[PORT_MPSTAT_LIMB] + v[PORT_MPSTAT_OTHER];
    const s32 finished = v[PORT_MPSTAT_MATCHES] - v[PORT_MPSTAT_ABANDONED];
    char val[8][24];
    const char *label[8];
    s32 line;

    if (p->statsPage == 0)
    {
        label[0] = "Matches\n";     snprintf(val[0], sizeof(val[0]), "%d\n", (int) v[PORT_MPSTAT_MATCHES]);
        label[1] = "Wins\n";        snprintf(val[1], sizeof(val[1]), "%d\n", (int) v[PORT_MPSTAT_WINS]);
        label[2] = "Win Rate\n";    portPpoStatsPct(val[2], sizeof(val[2]), v[PORT_MPSTAT_WINS], finished);
        label[3] = "Abandoned\n";   snprintf(val[3], sizeof(val[3]), "%d\n", (int) v[PORT_MPSTAT_ABANDONED]);
        label[4] = "Kills\n";       snprintf(val[4], sizeof(val[4]), "%d\n", (int) v[PORT_MPSTAT_KILLS]);
        label[5] = "Deaths\n";      snprintf(val[5], sizeof(val[5]), "%d\n", (int) v[PORT_MPSTAT_DEATHS]);
        label[6] = "K/D\n";
        if (v[PORT_MPSTAT_DEATHS] > 0)
        {
            snprintf(val[6], sizeof(val[6]), "%.2f\n", (double) v[PORT_MPSTAT_KILLS] / (double) v[PORT_MPSTAT_DEATHS]);
        }
        else
        {
            snprintf(val[6], sizeof(val[6]), (v[PORT_MPSTAT_KILLS] > 0) ? "%d.00\n" : "-\n", (int) v[PORT_MPSTAT_KILLS]);
        }
        label[7] = "Time Played\n"; portPpoStatsTime(val[7], sizeof(val[7]), v[PORT_MPSTAT_SECONDS]);
    }
    else if (p->statsPage == 2)
    {   /* AWARDS: damage dealt / taken, then every award, nineteen lines through an
         * eight-line window (up / down scroll). The names are Rare's endscreen
         * strings (LmpmenuE), in its AWARD_* bit order. */
        static const char *const awardName[PORT_MPSTAT_AWARDS] = {
            "Lemming Award\n", "Where's the Ammo?\n", "Where's the Armor?\n", "AC -10 Award\n",
            "Marksmanship Award\n", "Most Professional\n", "Most Deadly\n", "Mostly Harmless\n",
            "Most Cowardly\n", "Most Frantic\n", "Most Honorable\n", "Most Dishonorable\n",
            "Shortest Innings\n", "Longest Innings\n", "Double Kill\n", "Triple Kill\n", "Quad Kill (Doh!)\n",
        };

        for (line = 0; line < 8; line++)
        {
            const s32 e = p->statsScroll + line;

            if (e == 0)
            {
                label[line] = "Damage Dealt\n";
                snprintf(val[line], sizeof(val[line]), "%d\n", (int) v[PORT_MPSTAT_DMG_DEALT]);
            }
            else if (e == 1)
            {
                label[line] = "Damage Taken\n";
                snprintf(val[line], sizeof(val[line]), "%d\n", (int) v[PORT_MPSTAT_DMG_TAKEN]);
            }
            else if (e - 2 < PORT_MPSTAT_AWARDS)
            {
                label[line] = awardName[e - 2];
                snprintf(val[line], sizeof(val[line]), "%d\n", (int) v[PORT_MPSTAT_AWARD0 + e - 2]);
            }
            else
            {
                label[line] = "\n";
                val[line][0] = '\n';
                val[line][1] = '\0';
            }
        }
        if (p->statsScroll > 0 || p->statsScroll + 8 < 2 + PORT_MPSTAT_AWARDS)
        {   /* more above / below: the drop-down's three narrowing bars, at the panel's right */
            const s32 ax = px + pw - 7;   /* right of the values (they end PORT_PPO_PAD_X in) */
            const s32 y0 = py + PORT_PPO_ROW_Y0;
            const s32 y1 = py + PORT_PPO_ROW_Y0 + 7 * PORT_PPO_ROW_PITCH + 10;
            s32 k;

            for (k = 0; k < 3; k++)
            {
                if (p->statsScroll > 0)
                {
                    DL = microcode_constructor_related_to_menus(DL, ax + k, y0 - 4 + k, ax + 6 - k, y0 - 3 + k, 0x000000FF);
                }
                if (p->statsScroll + 8 < 2 + PORT_MPSTAT_AWARDS)
                {
                    DL = microcode_constructor_related_to_menus(DL, ax + k, y1 + 2 - k, ax + 6 - k, y1 + 3 - k, 0x000000FF);
                }
            }
            DL = microcode_constructor(DL);
        }
    }
    else
    {
        label[0] = "Suicides\n";     snprintf(val[0], sizeof(val[0]), "%d\n", (int) v[PORT_MPSTAT_SUICIDES]);
        label[1] = "Shots\n";        snprintf(val[1], sizeof(val[1]), "%d\n", (int) v[PORT_MPSTAT_SHOTS]);
        label[2] = "Accuracy\n";     portPpoStatsPct(val[2], sizeof(val[2]), hits, v[PORT_MPSTAT_SHOTS]);
        label[3] = "Head Hits\n";    portPpoStatsPct(val[3], sizeof(val[3]), v[PORT_MPSTAT_HEAD], hits);
        label[4] = "Body Hits\n";    portPpoStatsPct(val[4], sizeof(val[4]), v[PORT_MPSTAT_BODY], hits);
        label[5] = "Limb Hits\n";    portPpoStatsPct(val[5], sizeof(val[5]), v[PORT_MPSTAT_LIMB], hits);
        label[6] = "Best Streak\n";  snprintf(val[6], sizeof(val[6]), "%d\n", (int) v[PORT_MPSTAT_STREAK]);
        label[7] = "Longest Life\n"; portPpoStatsTime(val[7], sizeof(val[7]), v[PORT_MPSTAT_LONGESTLIFE]);
    }
    for (line = 0; line < 8; line++)
    {
        const s32 y0 = py + PORT_PPO_ROW_Y0 + line * PORT_PPO_ROW_PITCH;
        s32 th, vw;
        s32 x = px + PORT_PPO_PAD_X;
        s32 y = y0;

        DL = microcode_constructor(DL);
        DL = frontPrintText(DL, &x, &y, (s8 *) label[line], ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
        textMeasure(&th, &vw, (u8 *) val[line], ptrFontZurichBoldChars, ptrFontZurichBold, 0);
        x = px + pw - PORT_PPO_PAD_X - vw;
        y = y0;
        DL = microcode_constructor(DL);
        DL = frontPrintText(DL, &x, &y, (s8 *) val[line], ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }
    return DL;
}

static Gfx *portPpoDrawKeys(Gfx *DL, s32 i, s32 px, s32 py, s32 pw)
{
    const struct PortPpoPanel *p = &port_ppo[i];
    const s32 gx = px + (pw >> 1) - ((PORT_PPO_KEY_COLS * PORT_PPO_KEY_W) >> 1);
    const s32 gy = py + PORT_PPO_KEY_Y0;
    char field[PORT_PPO_NAME_BUF + 4];
    s32 r, c;

    /* the name so far, with its caret, in a darker well over the keys */
    DL = microcode_constructor_related_to_menus(DL, gx, py + PORT_PPO_ROW_Y0 - 1, gx + PORT_PPO_KEY_COLS * PORT_PPO_KEY_W,
            py + PORT_PPO_ROW_Y0 + 15, 0x00000040);
    snprintf(field, sizeof(field), "%s_\n", p->text);
    {
        s32 x = gx + 3;
        s32 y = py + PORT_PPO_ROW_Y0;

        DL = microcode_constructor(DL);
        DL = frontPrintText(DL, &x, &y, (s8 *) field, ptrFontZurichBoldChars, ptrFontZurichBold, 0xFF, viGetX(), viGetY(), 0, 0);
    }
    for (r = 0; r < PORT_PPO_KEY_ROWS; r++)
    {
        for (c = 0; c < PORT_PPO_KEY_COLS; c++)
        {
            const s32 wide = (r == 4);
            const s32 span = wide ? port_ppo_wide_span[portPpoWideAt(c)] : 1;
            const s32 x0 = gx + c * PORT_PPO_KEY_W;
            const s32 y0 = gy + r * PORT_PPO_KEY_H;
            const s32 hot = (r == p->keyRow) && (wide ? (portPpoWideAt(c) == portPpoWideAt(p->keyCol)) : (c == p->keyCol));
            /* CAPS stays lit RED while it is on, brighter under the selector:
             * the small-font keys cannot show their case, so the button is
             * the only thing that can (the save-config keyboard's rule) */
            const s32 capslit = wide && portPpoWideAt(c) == PORT_PPO_WIDE_CAPS && p->caps;
            char label[8];
            s32 th, tw;
            s32 x, y;

            if (wide && c != port_ppo_wide_col[portPpoWideAt(c)])
            {
                continue;   /* a wide button is drawn once, at its start */
            }
            if (wide)
            {
                snprintf(label, sizeof(label), "%s", port_ppo_wide_text[portPpoWideAt(c)]);
            }
            else if (port_ppo_keys[r][c] == ' ')
            {
                snprintf(label, sizeof(label), "SP\n");   /* a blank cell reads as a gap in the grid, not as a key */
            }
            else
            {   /* caps off: the small font draws a lower-case letter as a
                 * SMALLER capital, so the grid does shrink to say so */
                char ch = port_ppo_keys[r][c];

                if (!p->caps && ch >= 'A' && ch <= 'Z')
                {
                    ch = (char) (ch - 'A' + 'a');
                }
                snprintf(label, sizeof(label), "%c\n", ch);
            }
            if (hot || capslit)
            {
                DL = microcode_constructor_related_to_menus(DL, x0, y0 - 1, x0 + span * PORT_PPO_KEY_W - 2,
                        y0 + PORT_PPO_KEY_H - 2,
                        capslit ? (hot ? PORT_OSK_COL_CAPS_HOT : PORT_OSK_COL_CAPS) : PORT_SHEET_COL_LIST_HOT);
            }
            /* the small font, as the save-config keyboard uses (PORT_OSK_CHARS):
             * its glyphs fit a 14-wide cell, the frontend font's W does not */
            textMeasure(&th, &tw, (u8 *) label, PORT_OSK_CHARS, PORT_OSK_FONT, 0);
            x = x0 + ((span * PORT_PPO_KEY_W - 2 - tw) >> 1);
            y = portOskInkY(y0 - 1, PORT_PPO_KEY_H - 1, (label[0] == ' ') ? 'A' : label[0]);
            DL = microcode_constructor(DL);
            DL = frontPrintText(DL, &x, &y, (s8 *) label, PORT_OSK_CHARS, PORT_OSK_FONT, (hot || capslit) ? -1 : 0xFF, viGetX(), viGetY(), 0, 0);
        }
    }
    return DL;
}

/* constructor_menu0F_mpcharsel's body for one player, in that player's panel
 * (the rectangles are the same ones). */
static Gfx *portPpoDrawChar(Gfx *DL, s32 i, s32 px, s32 py, s32 pw)
{
    const s32 cx = px + (pw >> 1);
    const s32 prev = mp_char_prev_select_player[i];
    const s32 slide = cx - mp_char_select_scroll_offset[i];
    const s32 size = size_mp_select_image_player[i];
    s32 k;

    if (player_has_selected_char[i] == 0 && size == 0)
    {
        DL = portPpoPrintCentred(DL, cx, py + 5, (const char *) langGet(getStringID(LTITLE, TITLE_STR_85_SELECTCHARACTER)), 0xFF);
    }
    DL = portPpoPrintCentred(DL, cx, py + 0x46 + 0x32, portMpCharName(portMpCharAt(mp_char_cur_select_player[i])), 0xFF);
    DL = frontRenderCharacterPortrait(DL, px + 0xD, (px + pw) - 0xE, slide, py + 0x46, portMpCharAt(prev), size);
    if ((player_has_selected_char[i] == 0 && size == 0) || prev != mp_char_cur_select_player[i])
    {   /* the neighbours, three each side */
        for (k = -3; k <= 3; k++)
        {
            if (k != 0 && prev + k >= 0 && prev + k < num_chars_selectable_mp)
            {
                DL = frontRenderCharacterPortrait(DL, px + 0xD, (px + pw) - 0xE, slide + k * 0x54, py + 0x46, portMpCharAt(prev + k), size);
            }
        }
    }
    return DL;
}

Gfx *portPpoDraw(Gfx *DL)
{
    const s32 n = get_selected_num_players();
    s32 i;

    DL = viSetFillColor(DL, 0, 0, 0);
    DL = viFillScreen(DL);
    DL = frontSetupMenuBackground(DL);
    DL = microcode_constructor(DL);
    /* Rare's dividers, as the control style screen drew them */
    DL = microcode_constructor_related_to_menus(DL, 0x26, 0xA9, 0x184, 0xAB, 0x90);
    if (n >= 3)
    {
        DL = microcode_constructor_related_to_menus(DL, 0xD4, 0x1E, 0xD6, 0x136, 0x80);
    }

    for (i = 0; i < n; i++)
    {
        const struct PortPpoPanel *p = &port_ppo[i];
        char head[48];
        s32 px, py, pw;
        s32 cx;

        portPpoPanelRect(i, n, &px, &py, &pw);
        cx = px + (pw >> 1);
        gDPSetScissor(DL++, G_SC_NON_INTERLACE, px + 6, py + 5, px + pw - 6, py + PORT_PPO_PANEL_H - 5);

        if (port_ppo_phase == PORT_PPO_SEATING)
        {
            const s32 dev = portInputSlotDevice(i);

            snprintf(head, sizeof(head), "Player %d\n", (int) i + 1);
            DL = portPpoPrintCentred(DL, cx, py + PORT_PPO_HEAD_Y, head, 0xFF);
            if (i == port_ppo_seat)
            {
                DL = portPpoPrintCentred(DL, cx, py + 46, "Press a Button\n", 0xFF);
                DL = portPpoPrintCentred(DL, cx, py + 62, "on Your Controller\n", 0xFF);
                DL = portPpoPrintCentred(DL, cx, py + 92, "Player 1 Skips\n", 0x70);
            }
            else if (i == PLAYER_1)
            {
                DL = portPpoPrintCentred(DL, cx, py + 54,
                        (port_ppo_p1pad && dev > 0) ? portInputDeviceLabel(dev) : "Keyboard and Mouse\n", 0x70);
            }
            else if (i < port_ppo_seat)
            {
                DL = portPpoPrintCentred(DL, cx, py + 54, (dev > 0) ? portInputDeviceLabel(dev) : "No Input\n", 0x70);   /* "No Input", the folder's word */
            }
            else
            {
                DL = portPpoPrintCentred(DL, cx, py + 54, "Waiting\n", 0x70);
            }
            continue;
        }

        if (p->view == PORT_PPO_VIEW_CHAR)
        {   /* the carousel has its own heading */
            DL = portPpoDrawChar(DL, i, px, py, pw);
            continue;
        }
        if (p->view == PORT_PPO_VIEW_KEYS)
        {
            extern unsigned long long portProfNow(void);

            if (p->keyMsg[0] != '\0' && portProfNow() < p->keyMsgUntil)
            {
                snprintf(head, sizeof(head), "%s\n", p->keyMsg);
            }
            else
            {
                snprintf(head, sizeof(head), "Player %d Name\n", (int) i + 1);
            }
        }
        else if (p->view == PORT_PPO_VIEW_LIST && p->listMode == PORT_PPO_LIST_LOAD)
        {
            snprintf(head, sizeof(head), "Load Profile\n");
        }
        else if (p->view == PORT_PPO_VIEW_LIST && p->listMode == PORT_PPO_LIST_DELWHICH)
        {
            snprintf(head, sizeof(head), "Delete Which?\n");
        }
        else if (p->view == PORT_PPO_VIEW_LIST && p->listMode == PORT_PPO_LIST_DELSURE)
        {
            snprintf(head, sizeof(head), "Delete %s?\n", p->delName);
        }
        else if (p->view == PORT_PPO_VIEW_LIST)
        {
            snprintf(head, sizeof(head), "Player %d Profile\n", (int) i + 1);
        }
        else if (p->view == PORT_PPO_VIEW_STATS)
        {
            /* no name in 3P / 4P: a quadrant has no room for it */
            snprintf(head, sizeof(head), "%s%s%s %d/%d\n",
                     (get_selected_num_players() >= 3) ? "" : portProfileActive(i),
                     (get_selected_num_players() >= 3) ? "" : " ",
                     (p->statsPage == 0) ? "Record" : (p->statsPage == 1) ? "Shooting" : "Awards",
                     (int) p->statsPage + 1, PORT_PPO_STATS_PAGES);
        }
        else if (portProfileActive(i)[0] != '\0')
        {
            snprintf(head, sizeof(head), "%s\n", portProfileActive(i));
        }
        else
        {
            snprintf(head, sizeof(head), "Player %d\n", (int) i + 1);
        }
        DL = portPpoPrintCentred(DL, cx, py + PORT_PPO_HEAD_Y, head, 0xFF);
        if (p->view == PORT_PPO_VIEW_KEYS)
        {
            DL = portPpoDrawKeys(DL, i, px, py, pw);
        }
        else if (p->view == PORT_PPO_VIEW_LIST)
        {
            DL = portPpoDrawList(DL, i, px, py, pw);
        }
        else if (p->view == PORT_PPO_VIEW_STATS)
        {
            DL = portPpoDrawStats(DL, i, px, py, pw);
        }
        else
        {
            DL = portPpoDrawRows(DL, i, px, py, pw);
        }
    }

    DL = combiner_bayer_lod_perspective(DL);
    return DL;
}
#endif /* !TARGET_N64 */

//********************************************************************************************************
//MULTIPLAYER CONTROL OPTIONS
//********************************************************************************************************







// Address 0x7F013608 NTSC
// Address 0x7F013648 NTSC-J



// Address 0x7F013980 NTSC



//********************************************************************************************************
//MULTIPLAYER STAGE SELECT
//********************************************************************************************************
#ifndef TARGET_N64
/* PORT: THE ARENA GRID is the solo mission screen's: its film strip
 * (SW_SLIDES, 5 x 4 frames centred on cursor_x/ypos_table_mission_select)
 * with Rare's MP photos drawn in the frames instead of the solo ones
 * (SW_PICS). Both photo sets are 68 x 44, so they fill the frames exactly.
 * Arena n sits in frame n, row by row; the 4 x 3 grid had no room for the cut
 * arenas. A frame past the last arena lights nothing. */
#define PORT_MPSTAGE_COLS 5
#define PORT_MPSTAGE_ROWS 4


#endif







// Address 0x7F014050 NTSC





//********************************************************************************************************
//MULTIPLAYER SCENARIO SELECT
//********************************************************************************************************


#ifndef TARGET_N64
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
#define PORT_WSET_LIST_LOAD 8          /* port_wset_list_slot: Load Set's list of saved sets, not a slot's */
#define PORT_MPSET_LIST_LOAD 9         /* ...Load Settings' list of saved settings */
#define PORT_LIM_LIST_BASE  10         /* ...+ field (time / kills / lives): a limit's values, on Game Limits */
#define PORT_LIM_VALUE_X  (0x39 + 0x5C)   /* the Game Limits screen's value column */
#define PORT_MPSET_VALUE_X (0x39 + 0x78)  /* Load / Save Settings' value column (the name) */
#define PORT_MP_WEAPONSET_CUSTOM_IDX 14   /* mp_weapon.c PORT_MP_WEAPONSET_CUSTOM */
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

enum { PORT_SCEN_BASE, PORT_SCEN_TIME, PORT_SCEN_KILLS, PORT_SCEN_LIVES, PORT_SCEN_FIELDS };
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
    for (i = 0; i < (s32) ARRAYCOUNT(port_sheet_rows_mpopts); i++)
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
#endif






// Address 0x7F0147B8 NTSC


// Address 0x7F014A48 NTSC








//********************************************************************************************************
//MULTIPLAYER TEAM SELECT
//********************************************************************************************************




// Address 0x7F014D48 NTSC


/**
 * Address: 7F015138
 */




// Address 0x7F015520 NTSC

//********************************************************************************************************
//BRIEFING SCREEN
//********************************************************************************************************








// Address 0x7F015A08 NTSC


// Address 0x7F015D74 NTSC
#ifndef VERSION_EU
extern const struct MatchHack_front_rodata_3000 asc_D_80050C54; /* UPS-002: defined in upstream's file */
#endif




//********************************************************************************************************
//RUN STAGE
//********************************************************************************************************


//********************************************************************************************************
//MISSION FAILED
//********************************************************************************************************













//********************************************************************************************************
//MISSION COMPLETE
//********************************************************************************************************









/* (PORT_HITMAP_TEXT is in ups_menus.h, for upstream's front.c) */




//********************************************************************************************************
//CHEAT SCREEN
//********************************************************************************************************

#ifndef TARGET_N64
/* The Cheats folder's top tab flips to a second, always-available PORT list
 * (Line Mode, Sniper/Rocket, Enemy FF, Unlock Doors). They are ordinary
 * g_CheatActivated cheats that frontCheckIfCheatIsUnlocked never reports as
 * earned, so they stay off Rare's list and a mission run with one on goes
 * unrecorded. */
static const s32 port_cheat_ids[] = { CHEAT_LINEMODE, CHEAT_PORT_SNIPER_ROCKET, CHEAT_PORT_ENEMY_FF, CHEAT_PORT_UNLOCK_DOORS };
static const char *const port_cheat_names[] = { NULL /* Rare's string */, "Sniper/Rocket\n", "Enemy FF\n", "Unlock Doors\n" };
#define PORT_CHEAT_COUNT ((s32)(sizeof(port_cheat_ids) / sizeof(port_cheat_ids[0])))
static s32 port_cheat_tab;   /* the sheet shows the PORT list */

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





// Address 0x7F017C88 NTSC



// Address 0x7F017F5C NTSC
// Address 0x7F017EB8 PAL


//********************************************************************************************************
//NO CONTROLLER SCREEN
//********************************************************************************************************










//********************************************************************************************************
//CAST SCREEN
//********************************************************************************************************




// Address 0x7F018F60 NTSC

#ifndef TARGET_N64
extern s32 g_portCreditsSkipParade; /* bondview2.c: START during the credits - the stage end skips the parade too */

/**
 * Where the extended (post-credits) parade goes when it is over - its last
 * character, START during it, or START during the credits before it
 * (g_portCreditsSkipParade). One copy so the three cannot drift.
 */
#endif





//********************************************************************************************************
//SPECTRUM EMULATOR
//********************************************************************************************************






#if !defined(LEFTOVERSPECTRUM)
#else
// Address 0x7F01A4E0 NTSC
#endif






#ifndef TARGET_N64
/* SMART MOUSE LOCK (bondview2.c portGameplayHasPointer): 1 only while a
 * mission is running; every menu, briefing, file select and the Spectrum
 * emulator return 0, because there the pointer belongs to the player. */

/* 1 on a screen whose values are set by holding A while the cursor moves
 * (the 007 mode sliders): the browser touch overlay then holds A for as long
 * as a finger rests, instead of tapping it on release. */
s32 portMenuHoldDrag(void)
{
    return current_menu == MENU_007_OPTIONS;
}

#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
/* The browser's phone-keyboard field (web/src/touch-text.tsx, through
 * port/web/touch.c) edits the open name keyboard: it reads the title and name a
 * character at a time, rewrites the whole name with the typed keyboard's rules,
 * and asks for OK or Cancel, which the next portOskTick applies. */
s32 portOskWebOpen(void)
{
    return port_osk_open && port_osk_done == 0;
}

s32 portOskWebChar(s32 field, s32 i)
{
    const char *text = (field == 0) ? port_osk_title : port_osk_text;
    const s32 size = (field == 0) ? (s32) sizeof(port_osk_title) : (s32) sizeof(port_osk_text);

    return (i >= 0 && i < size) ? (u8) text[i] : 0;
}

void portOskWebClear(void)
{
    port_osk_text[0] = '\0';
}

/* Typed-keyboard rules (portOskTick): printable ASCII but '|', '<' and a leading
 * '#'; portOskAppend stops at the length cap. */
void portOskWebAppend(s32 c)
{
    if (port_osk_open && c >= 0x20 && c < 0x7F && c != '|' && c != '<' && !(c == '#' && port_osk_text[0] == '\0'))
    {
        portOskAppend((char) c);
    }
}

void portOskWebFinish(s32 ok)
{
    if (port_osk_open)
    {
        port_osk_web_finish = ok ? 1 : -1;
    }
}
#endif

/* 1 on a screen driven only by each player's pad, with no cursor to point
 * at its rows (multiplayer Player Options, Health, Teams, the character
 * picker): the touch overlay then shows a D-pad with A, B and Start. */
s32 portMenuPadOnly(void)
{
    return current_menu == MENU_MP_CONTROL_STYLE || current_menu == MENU_MP_HANDICAP
        || current_menu == MENU_MP_TEAMS || current_menu == MENU_MP_CHAR_SELECT;
}

/* 1 while a drop-down list is up and taking input: an Options folder row's,
 * or multiplayer setup's (weapon slot, Load Set, Load Settings, a limit's
 * values). The touch overlay shows its scroll and close buttons only then. */
s32 portMenuPickListOpen(void)
{
    return (port_sheet_list_row >= 0 && !port_sheet_list_closing)
        || (port_wset_list_slot >= 0 && !port_wset_list_closing);
}
#endif


#ifndef TARGET_N64
extern int portIconStagePending(void);     /* weapon_cache.cpp (FORK-019) */
extern void portIconStageBegin(void);
extern int portIconStageIsCurrent(void);
extern void portIconStageFrontTick(void);
extern s32 portSoakIsCurrent(void);         /* port_soak.c: GE_SOAK growth soak */
extern s32 portSoakNextStage(void);
extern void portSoakFrontTick(void);

/* GE_SOAK: launch the soak's next stage with the direct-launch recipe below. */
void portSoakLaunchTick(void)
{
    s32 stage;

    portSoakFrontTick();
    stage = portSoakNextStage();
    if (stage < 0)
    {
        return;
    }
    selected_folder_num = FOLDER1;
    set_selected_difficulty(DIFFICULTY_AGENT);
    set_solo_and_ptr_briefing(stage);
    frontChangeMenu(MENU_RUN_STAGE, TRUE);
}

/* GE_STAGE=<name|LEVELID> [GE_DIFF=0..3]: debug launch straight into a solo
 * mission, skipping every menu (e.g. GE_STAGE=frigate). Uses the ramrom demo
 * launch recipe (folder + difficulty + briefing + jump to MENU_RUN_STAGE),
 * fired once after the first menus settle. */

/* GE_MENU=files|select|options|gameplay|control|display|credits|briefing[,after]: frontend
 * test harness. After `after` menu ticks (default 120, boot menus settled) it
 * jumps to the Files folder menu (MENU_MODE_SELECT, folder 1), the Files screen
 * (MENU_FILE_SELECT), its Options page (MENU_PORT_OPTIONS) or one of the
 * Options folder's sheets (MENU_PORT_SHEET), so GE_SHOT can capture layouts
 * unattended.
 *
 * Related knobs:
 *   GE_AUTOSTICK=x,y,after,until  holds a stick (used to measure the analog ramp).
 *   GE_CURSOR=x,y[,ticks]         parks the menu crosshair (hover / click tests
 *                                 with GE_AUTOBTN; GE_NOINPUT skips the mouse so
 *                                 it stays put). Without `ticks` it parks forever,
 *                                 for layout captures; with it, it lets go after
 *                                 that many ticks so a test can watch where the
 *                                 game itself moves the cursor. */

/* GE_MP=<arena> [GE_MPSCENARIO=0..7] [GE_MPPLAYERS=2..4]: direct multiplayer
 * launch. MP arenas need an MP setup (stage table index + scenario + player
 * count), not a solo difficulty; this mirrors the MP start-tab handler (the
 * multi_stage_setups lookup + briefingpage=-1).
 *
 * Scenarios: 0 Normal, 1 YOLT, 2 Flag Tag, 3 Golden Gun, 4 LTK, 5 2v2, 6 3v1, 7
 * 2v1. GE_MPCHARS=a,b,c,d picks the characters (see the parser below) and
 * GE_MPLENGTH=0..7 the game length (default LEN_10MIN); the weapon set stays at
 * its default. */

/* GE_DEMO=<name|0-13>: play one of the 14 attract recordings immediately
 * (dam1 dam2 facility1 facility2 facility3 runway1 runway2 bunker1 bunker2
 * silo1 silo2 frigate1 frigate2 train - ramrom_table order, ramromreplay.c).
 *
 * The recordings are the real N64 input streams (port/src/ramrom_data.c). Any
 * keypress ends playback, and a sim divergence trips the per-block
 * randseed/checksum guards (ramrom_replay_handler); both fade back to the title
 * by design. Don't combine with GE_STAGE/GE_MP: all of them would fire and the
 * last frontChangeMenu wins. */
#endif





