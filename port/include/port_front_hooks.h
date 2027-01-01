/* port_front_hooks.h - the fork's own state and drawing that upstream's front.c, options.c and
 * port/src/menu_*.c use (port_front_hooks.c), and the fork headers front.c takes for its hooks. */
#ifndef PORT_FRONT_HOOKS_H
#define PORT_FRONT_HOOKS_H

#ifndef TARGET_N64
#include <inttypes.h>   /* PRIxPTR: the GE_DUMP_BOND probe */
#include <ultra64.h>
#include "port_briefing_span.h"         /* LP64-005 Task 8 */
#include "port_difficulty_rows.h"       /* the fork's times on the difficulty page */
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

extern s32 port_front_over_link;             /* FORK-138: the cursor is over a link */
extern s32 port_filesel_whatsnew_selected;   /* FORK-117: the What's New notice was clicked */
void portFileSelectOpenWhatsNew(void);           /* menu_sheet.c */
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

/* FORK-107: rows the text clip box reaches below the measured lines. Rare's box
 * is the lines exactly (10 rows each), and Bank Gothic's Q, q, comma, semicolon,
 * $, _, { | } end one to three rows below a line. textRenderGlyph draws nothing
 * for a glyph that crosses the box's bottom (its clipped rectangle's lower edge
 * is not scaled to quarter pixels), so "Quicksave" read "uicksave". The plate
 * behind a button still ends at the measured line. Shared by options.c's
 * draw_options_labels and menu_watch.c. */
#define PORT_OPTLABEL_CLIP_BELOW 8
#else
#define PORT_HITMAP_TEXT(row, x, text)
#endif

#endif
