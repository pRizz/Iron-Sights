#ifndef PORT_WHATS_NEW_H
#define PORT_WHATS_NEW_H
/* What's New (FORK-117): WHATS_NEW.md's lines, compiled into the game, and
 * which of them this player has not been shown yet.
 *
 * The build writes the list into port_whats_new_data.h
 * (scripts/port/whats_new.py embed). The game keeps a hash of every line it
 * has shown in Data/Saves/whats_new_seen.txt; a line of this build that the file
 * lacks is new, however many builds the player skipped. A first start with no
 * file shows nothing and records every line, except right after an update
 * from a build older than this feature, when the newest day's lines are new.
 *
 * port_whats_new.c holds this and uses no game header, so its harness
 * (scripts/port/test_whats_new_game.sh) compiles it alone. Game thread only. */

#define PORT_WHATS_NEW_SHEET_WIDTH 44   /* characters a line in the Options folder */
#define PORT_WHATS_NEW_WATCH_WIDTH 29   /* and on the watch face */
#define PORT_WHATS_NEW_SHEET_ROWS  13   /* rows a sheet shows at once (front.c checks it) */
#define PORT_WHATS_NEW_MAX_LINES   78   /* six of those; a sheet holds 80 rows */

/* 1 while lines are new and the page has not been opened: the file-select
 * notice shows. Always 0 in a comparison build (GE_COMPARE). */
int portWhatsNewUnread(void);
/* How many lines are new for this player in this run. */
int portWhatsNewNewCount(void);
/* The page was opened: every line of this build is recorded as shown and the
 * notice goes. The page keeps listing this run's new lines first. */
void portWhatsNewOpened(void);
/* The updater's: this start is the first of a newly installed build. Call
 * before anything reads the list. */
void portWhatsNewAfterUpdate(void);

/* Line i of the page wrapped to width characters, each ending in '\n'; NULL
 * past the last. The new lines come first under their dates, then earlier
 * ones, as many as PORT_WHATS_NEW_MAX_LINES holds. Blank rows keep a change
 * on one screen with its date: PORT_WHATS_NEW_SHEET_ROWS rows at the sheet's
 * width, PORT_WHATS_NEW_WATCH_ROWS at the watch's. */
const char *portWhatsNewPageLine(int width, int i);

/* The watch's page (port_watchpages.c): PORT_WHATS_NEW_WATCH_ROWS lines a
 * screen, and a button that turns to the next screen. */
#define PORT_WHATS_NEW_WATCH_ROWS 7
const char *portWhatsNewWatchLine(int row);
const char *portWhatsNewWatchActionLabel(void);
void portWhatsNewWatchAction(void);
void portWhatsNewWatchRewind(void);

#endif
