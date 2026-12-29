/* ups_menus.h - what upstream 1.1.0's front.c and options.c share with the fork's carried menus
 * (FORK-148, UPS-002 decision 1, scripts/port/upstream_1_1_0_ups_002.md).
 *
 * Until upstream's own menu files arrive (UPS-007, UPS-010) the fork's menus are carried in
 * ups_menus_front.c and ups_menus_options.c, cut from the fork's front.c and options.c. The fork's
 * changes to the functions upstream's two files still have were put back there (UPS-002 Task 8),
 * and some of them use what the fork kept at file scope: those definitions stay in the carried
 * files, no longer static, and are declared here. This header goes with the carried files. */
#ifndef UPS_MENUS_H
#define UPS_MENUS_H

#ifndef TARGET_N64
#include <inttypes.h>   /* PRIxPTR: the GE_DUMP_BOND probe */
#include <ultra64.h>
#include "port_briefing_span.h"         /* LP64-005 Task 8 */
#include "port_headshots_menu.h"        /* FORK-083: front.c draws its rows */
#include "port_hitmap.h"                /* FORK-048 */
#include "port_mission_cheats.h"
#include "port_mission_record_card.h"   /* FORK-098 */
#include "port_mission_times.h"
#include "port_playlog.h"               /* LP64-005 Task 8 */
#include "port_reinforcements_menu.h"   /* FORK-081: front.c draws its row */
#include "port_skip_intro.h"            /* FORK-121 */
#include "port_whats_new.h"             /* FORK-117 */
#include "port_whats_new_ui.h"

/* ---- upstream's front.c and options.c ----
 * The carried files call these, which upstream declares in menu_internal.h and watch_internal.h:
 * headers the carried files do not take, since they also declare, with upstream's types, what
 * the carried files define. Without a declaration a 64-bit build read each returned Gfx * as an
 * int (FORK-148, UPS-003 Task 4). */
Gfx *frontDrawCursor(Gfx *DL);
Gfx *frontAddNextTabText(Gfx *DL);
Gfx *frontSetupMenuBackground(Gfx *DL);
Gfx *frontRenderCharacterPortrait(Gfx *DL, s32 arg1, s32 arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
Gfx *draw_options_labels(Gfx *gdl, s32 x, s32 y, char *text, u32 colour, s32 outlined, u32 outlinecolour, s32 centre, s32 drawbg,
                         u32 bgcolour, s32 rightalign);
Gfx *draw_toggle_option_values(Gfx *gdl, s32 y, s32 option_index, u32 state);

/* ---- ups_menus_front.c ---- */
extern s32 port_front_over_link;             /* FORK-138: the cursor is over a link */
extern s32 port_filesel_whatsnew_selected;   /* FORK-117: the What's New notice was clicked */
void portFileSelectOpenWhatsNew(void);
/* Finger-sized padding around the Erase prompt's two answers, and their boxes as last drawn */
#define PORT_ERASE_HIT_PAD 10
extern s32 port_erase_box[2][4];
extern s32 port_erase_box_valid;
extern s32 port_reinforcements_highlight;    /* FORK-081: the cursor is on the difficulty page's row */
extern s32 port_headshots_highlight;         /* FORK-083: likewise, on its row */
extern s32 port_record_cell_difficulty;      /* FORK-098: the best-time cell under the cursor, or -1 */
extern s32 port_record_cell_record;
Gfx *portFrontPaperText(Gfx *dl, const char *text, s32 x, s32 y, f32 scale, s32 color);
Gfx *portFrontMissionCheatSummary(Gfx *dl, s32 mission);
void portSoakLaunchTick(void);               /* GE_SOAK: launch the soak's next stage */
/* FORK-048: the hit map overview keeps clear of the rows it sits beside. */
#define PORT_HITMAP_TEXT(row, x, text) portHitMapDebriefText(PORT_HITMAP_ROW_##row, x, (const char *)(text))

/* ---- ups_menus_options.c ---- */
/* How far below the measured line draw_options_labels lets a glyph reach (the file has why). */
#define PORT_OPTLABEL_CLIP_BELOW 8
#else
#define PORT_HITMAP_TEXT(row, x, text)
#endif

#endif
