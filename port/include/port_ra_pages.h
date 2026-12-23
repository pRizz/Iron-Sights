/* RetroAchievements menus: the text of the account page and of the
 * achievement list, laid out in lines (FORK-136, RA-004).
 *
 * The Options folder draws a page as rows of text, thirteen to a screen and
 * 44 characters wide; the watch draws seven rows of 29. This lays an
 * account's state and a list of achievements out for either, so both menus
 * show the same words and neither works them out while drawing.
 *
 * Pure: no game and no rcheevos. port_ra_menu.c fills it from rc_client and
 * the ROM-free harness (scripts/port/test_ra_menu.sh) from made-up entries.
 * Text is kept as printable ASCII, which is all the game's fonts draw
 * (portRaToastAscii), and every line ends in '\n' as the menus' text does. */
#ifndef PORT_RA_PAGES_H
#define PORT_RA_PAGES_H

#include "port_ra_levels.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PORT_RA_PAGES_SHEET_WIDTH 44 /* characters a line in the Options folder */
#define PORT_RA_PAGES_LIST_WIDTH 37  /* the folder's list: its entries start a badge's width in */
#define PORT_RA_PAGES_LIST_ENTRY 2   /* and take two rows at least, the badge's height */
#define PORT_RA_PAGES_WATCH_WIDTH 29 /* and on the watch face */
#define PORT_RA_PAGES_SHEET_ROWS 13  /* rows a sheet shows at once (front.c checks it) */
#define PORT_RA_PAGES_WATCH_ROWS 7   /* rows of text a watch page shows above its buttons */
#define PORT_RA_PAGES_ACCOUNT_ROWS 7 /* the account page is always this many lines, on one screen */
#define PORT_RA_PAGES_TEXT (PORT_RA_PAGES_SHEET_WIDTH + 2)

enum {
    PORT_RA_LINE_BLANK,
    PORT_RA_LINE_HEADING, /* a group's name: "Locked" */
    PORT_RA_LINE_TITLE,   /* an achievement's title and points; its badge is drawn beside it */
    PORT_RA_LINE_MORE,    /* a title's second line */
    PORT_RA_LINE_TEXT,    /* a line of its description */
    PORT_RA_LINE_NOTE     /* any other sentence */
};

typedef struct PortRaPagesLine {
    char text[PORT_RA_PAGES_TEXT];
    unsigned char kind;   /* PORT_RA_LINE_... */
    unsigned char earned; /* a title's and a description's: the achievement is earned */
    unsigned id;          /* a title's: the achievement, for its badge; 0 otherwise */
} PortRaPagesLine;

/* ---- a list of achievements ------------------------------------------------ */

typedef struct PortRaPagesList {
    PortRaPagesLine *lines;
    int capacity;
    int count;
    int width; /* characters a line */
    int rows;  /* lines a screen: an entry that fits one is never split over two */
    int cut;   /* 1 when the lines ran out and entries were left off */
    int entry; /* rows an entry takes at least (portRaPagesEntryRows) */
    char heading[PORT_RA_PAGES_TEXT]; /* waiting to go above the next entry */
} PortRaPagesList;

typedef struct PortRaPagesItem {
    unsigned id;
    const char *title;
    const char *description;
    const char *maybe_measured; /* "12/20", or NULL or "" for none */
    unsigned points;
    int earned;
    int challenge;   /* its challenge is under way */
    int almost;      /* rcheevos counts it as almost there */
    int unsupported; /* this build cannot earn it */
} PortRaPagesItem;

/* Starts a list in lines. */
void portRaPagesBegin(PortRaPagesList *list, PortRaPagesLine *lines, int capacity, int width, int rows);
/* Every entry that follows takes rows lines at least, blank ones after its
 * text: the folder draws a badge two rows high beside it. */
void portRaPagesEntryRows(PortRaPagesList *list, int rows);
/* The entries that follow are under this heading. It is written with the
 * first of them, on that entry's screen, and not at all when none follows. */
void portRaPagesHeading(PortRaPagesList *list, const char *text);
/* One achievement: "Title (5)" and its description, wrapped. An earned one's
 * description is left out when brief is set, so a long list of earned ones
 * takes a line each. */
void portRaPagesItem(PortRaPagesList *list, const PortRaPagesItem *item, int brief);
/* A sentence of its own, wrapped. */
void portRaPagesNote(PortRaPagesList *list, const char *text);
/* How many screens the list takes. */
int portRaPagesScreens(const PortRaPagesList *list);

/* ---- the list's groups ----------------------------------------------------- */

/* The folder's Achievement List is an index of groups, each a page of its
 * own, so no page is long: the earned, the challenges under way, those
 * almost there, one group a mission (the achievements whose description
 * names it, port_ra_levels.h; one that names two is in both), General for
 * those that name none, and those this build cannot earn. A group's number
 * is fixed, so a page stays its group's while the set changes under it. */
#define PORT_RA_GROUP_EARNED 0
#define PORT_RA_GROUP_CHALLENGES 1
#define PORT_RA_GROUP_ALMOST 2
#define PORT_RA_GROUP_MISSION 3 /* + PORT_RA_LEVEL_... */
#define PORT_RA_GROUP_GENERAL 23
#define PORT_RA_GROUP_UNSUPPORTED 24
#define PORT_RA_GROUPS 25

typedef struct PortRaPagesIndex {
    unsigned short total[PORT_RA_GROUPS];
    unsigned short earned[PORT_RA_GROUPS];
} PortRaPagesIndex;

/* 1 when item is listed in group. */
int portRaPagesGroupHolds(int group, const PortRaPagesItem *item);
/* Counts item into every group that holds it. Start from a zeroed index. */
void portRaPagesIndexAdd(PortRaPagesIndex *index, const PortRaPagesItem *item);
/* A group's name, its page's title: "Dam", "Earned". "" for no group. */
const char *portRaPagesGroupName(int group);
/* The address of a game's page on RetroAchievements' site, where a player
 * signed in to the site sees what they have earned: 1, or 0 with out empty
 * for no game (id 0) or too little room. Never a name or a token. */
int portRaPagesGameUrl(char *out, int size, unsigned game_id);
/* The address of one achievement's page there, the same way: 1, or 0 with
 * out empty for no achievement (id 0) or too little room. */
int portRaPagesAchievementUrl(char *out, int size, unsigned achievement_id);
/* "12 of 141 earned (8.5%)": the count with its share to one decimal, which
 * is 100.0 only for every one and 0.0 only for none; of none, no share. */
void portRaPagesEarned(char *out, int size, unsigned earned, unsigned total);
/* The set's totals as a note, "12 of 141 earned (8.5%), 60 of 990 points.",
 * or a sentence each on two lines when that is longer than the list's line. */
void portRaPagesTotals(PortRaPagesList *list, unsigned earned, unsigned total, unsigned points, unsigned points_total);
/* Its row in the index, "Dam, 2 of 7" or "Earned (3)", which ends in a line
 * feed as a menu's row does, and the sentence its page starts with,
 * "2 of 7 earned (28.6%).", which does not. */
void portRaPagesGroupRow(char *out, int size, const PortRaPagesIndex *index, int group);
void portRaPagesGroupNote(char *out, int size, const PortRaPagesIndex *index, int group);

/* ---- the account ----------------------------------------------------------- */

enum {
    PORT_RA_ACCOUNT_OFF,          /* this run never reaches RetroAchievements (a harness, a recording) */
    PORT_RA_ACCOUNT_NO_TRANSPORT, /* this machine cannot send a request (no libcurl) */
    PORT_RA_ACCOUNT_LOGGED_OUT,
    PORT_RA_ACCOUNT_LOGGING_IN,
    PORT_RA_ACCOUNT_LOADING,      /* logged in; the game's set has been asked for */
    PORT_RA_ACCOUNT_NO_GAME,      /* logged in; the server has no set for this ROM, or did not answer */
    PORT_RA_ACCOUNT_READY
};

typedef struct PortRaAccountView {
    int state;
    const char *user;
    const char *game;
    unsigned earned, total, unsupported;
    unsigned points, points_total;
    const char *maybe_paused; /* why achievements are paused for fair play; NULL or "" while active */
    const char *maybe_error;  /* what the last login or load came to; NULL or "" for nothing */
    int has_keyboard;         /* this menu can type a login: the Options folder, not the watch */
} PortRaAccountView;

/* The account page: always PORT_RA_PAGES_ACCOUNT_ROWS lines, blank ones
 * last, so a menu builds its rows once and the text changes under them.
 * Returns how many are not blank. */
int portRaPagesAccount(const PortRaAccountView *view, int width, PortRaPagesLine lines[PORT_RA_PAGES_ACCOUNT_ROWS]);

/* ---- typing a login -------------------------------------------------------- */

/* The on-screen keyboard's extended keys (src/game/front.c): the letters'
 * layer is the game's own ten columns, and SYM changes it for the marks, so
 * every printable ASCII character can be typed without a real keyboard.
 * Each layer is 4 rows of 10; a 0 is an empty key. CAPS gives a letter's
 * small form. */
#define PORT_RA_KEY_ROWS 4
#define PORT_RA_KEY_COLS 10
char portRaPagesKey(int symbols, int row, int column);

/* What to call a key the game's own fonts cannot tell apart from another:
 * they draw a double quote as an apostrophe, a backtick much the same and a
 * backslash as a cross. NULL for a key that is drawn as itself. */
const char *portRaPagesKeyName(char key);
/* 1 when c can be reached: on a layer, or as a letter's small form. */
int portRaPagesKeyReaches(char c);

/* What a masked field shows for text of length characters: a star for each,
 * with the last one plain while reveal is set (it was just picked from the
 * grid, and is hidden again at the next). Always terminates. */
void portRaPagesMasked(char *out, int size, const char *text, int reveal);

#ifdef __cplusplus
}
#endif

#endif
