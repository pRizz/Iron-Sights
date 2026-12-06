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
#define PORT_WHATS_NEW_SHEET_TAIL  3    /* the closing line, a blank row and the button share a screen */

/* 1 while lines are new and the page has not been opened: the file-select
 * notice shows. Always 0 in a comparison build (GE_COMPARE). */
int portWhatsNewUnread(void);
/* How many lines are new for this player in this run. */
int portWhatsNewNewCount(void);
/* The page was opened: every line of this build is recorded as shown and the
 * notice goes. The page keeps listing this run's new lines first, and its
 * button says what it does again. */
void portWhatsNewOpened(void);
/* The updater's: this start is the first of a newly installed build. Call
 * before anything reads the list. */
void portWhatsNewAfterUpdate(void);

/* Line i of the page wrapped to width characters, each ending in '\n'; NULL
 * past the last. The new lines come first under their dates, then earlier
 * ones, as many as PORT_WHATS_NEW_MAX_LINES holds. Blank rows keep a change
 * on one screen with its date: PORT_WHATS_NEW_SHEET_ROWS rows at the sheet's
 * width, PORT_WHATS_NEW_WATCH_ROWS at the watch's. At the sheet's width the
 * last line leaves PORT_WHATS_NEW_SHEET_TAIL - 1 rows of its screen free. */
const char *portWhatsNewPageLine(int width, int i);

/* FULL LIST ON GITHUB: the page's button in both menus. */
#define PORT_WHATS_NEW_SHOWN_NOT    0   /* not pressed yet */
#define PORT_WHATS_NEW_SHOWN_OPENED 1   /* the system's browser, or a new tab, was asked for it */
#define PORT_WHATS_NEW_SHOWN_LINK   2   /* a browser refused the new tab: the web page shows a link */
#define PORT_WHATS_NEW_SHOWN_FAILED 3   /* nothing could open it */
/* Writes WHATS_NEW.md's address on the default branch for a build whose
 * releases are at releases_url ("https://github.com/OWNER/REPO/releases"),
 * the one address a build knows itself by. 1 when out holds it; 0, and an
 * empty out, for any other address or one that does not fit. */
int portWhatsNewFullListUrl(const char *releases_url, char *out, int size);
/* The button's words, ending in '\n': what it does, or what the last press
 * came to. */
const char *portWhatsNewOpenLabel(void);
/* The press: shows the address and keeps the result for the label. */
void portWhatsNewOpenFullList(void);
/* port_whats_new_ui.c's: asks the system, or the page in a browser, to show
 * this build's address. One of PORT_WHATS_NEW_SHOWN_*, never _NOT. */
int portWhatsNewShowFullList(void);

/* The watch's page (port_watchpages.c): PORT_WHATS_NEW_WATCH_ROWS lines a
 * screen, and a button that turns to the next screen. */
#define PORT_WHATS_NEW_WATCH_ROWS 7
const char *portWhatsNewWatchLine(int row);
const char *portWhatsNewWatchActionLabel(void);
void portWhatsNewWatchAction(void);
void portWhatsNewWatchRewind(void);

#endif
