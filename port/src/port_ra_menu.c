/* RetroAchievements menus: the Account and Achievement List pages, filled
 * from rc_client (port_ra_menu.h, FORK-136, RA-004). Compiled as
 * port_ra_client.c is, beside rcheevos and without the game's headers. */
#include <stdio.h>
#include <string.h>

#include "port_ra.h"
#include "port_ra_badges.h"
#include "port_ra_client.h"
#include "port_ra_levels.h"
#include "port_ra_menu.h"
#include "port_ra_pages.h"
#include "port_ra_play.h"

#define SHEET_LINES 960 /* a group's page: all 141 achievements, earned, take about 500 */
#define INDEX_LINES 4   /* the index's sentence */
#define WATCH_LINES 280 /* the watch's: one mission's */

/* ---- the account ------------------------------------------------------------ */

static void accountView(PortRaAccountView *view, PortRaClientState *state, int has_keyboard)
{
    const rc_client_user_t *user;

    portRaClientState(state);
    memset(view, 0, sizeof(*view));
    user = state->client != NULL ? rc_client_get_user_info(state->client) : NULL;
    view->has_keyboard = has_keyboard;
    view->maybe_error = state->error;
    view->user = user != NULL ? user->display_name : "";
    if (!state->players) {
        view->state = PORT_RA_ACCOUNT_OFF;
    } else if (!state->transport) {
        view->state = PORT_RA_ACCOUNT_NO_TRANSPORT;
    } else if (state->busy == PORT_RA_BUSY_LOGIN) {
        view->state = PORT_RA_ACCOUNT_LOGGING_IN;
    } else if (!state->logged_in || user == NULL) {
        view->state = PORT_RA_ACCOUNT_LOGGED_OUT;
    } else if (state->busy == PORT_RA_BUSY_LOAD) {
        view->state = PORT_RA_ACCOUNT_LOADING;
    } else if (!state->game_loaded) {
        view->state = PORT_RA_ACCOUNT_NO_GAME;
    } else {
        const rc_client_game_t *game = rc_client_get_game_info(state->client);
        rc_client_user_game_summary_t summary;

        memset(&summary, 0, sizeof(summary));
        rc_client_get_user_game_summary(state->client, &summary);
        view->state = PORT_RA_ACCOUNT_READY;
        view->game = game != NULL ? game->title : "";
        view->earned = summary.num_unlocked_achievements;
        view->total = summary.num_core_achievements;
        view->unsupported = summary.num_unsupported_achievements;
        view->points = summary.points_unlocked;
        view->points_total = summary.points_core;
        view->maybe_paused = portRaPlayPaused();
    }
}

/* The account's lines at width, laid out afresh: they are a few sentences. */
static const char *accountLine(int row, int width, int has_keyboard)
{
    static PortRaPagesLine lines[PORT_RA_PAGES_ACCOUNT_ROWS];
    PortRaClientState state;
    PortRaAccountView view;

    if (row < 0 || row >= PORT_RA_PAGES_ACCOUNT_ROWS) {
        return NULL;
    }
    accountView(&view, &state, has_keyboard);
    portRaPagesAccount(&view, width, lines);
    return lines[row].text;
}

static const char *sheetAccountLine(int i)
{
    return accountLine(i, PORT_RA_PAGES_SHEET_WIDTH, 1);
}

const char *portRaMenuWatchAccountLine(int row)
{
    return accountLine(row, PORT_RA_PAGES_WATCH_WIDTH, 0);
}

int portRaMenuLoggedIn(void)
{
    PortRaClientState state;

    portRaClientState(&state);
    return state.logged_in;
}

void portRaMenuLogout(void)
{
    portRaClientLogout();
}

int portRaMenuCanLogin(void)
{
    PortRaClientState state;

    portRaClientState(&state);
    return state.players && state.transport && state.busy == PORT_RA_BUSY_NO;
}

static const char *sheetAccountAction(int action)
{
    PortRaClientState state;

    portRaClientState(&state);
    if (action != 0) {
        return "Log Out\n";
    }
    return state.busy == PORT_RA_BUSY_LOGIN ? "Logging In...\n" : state.logged_in ? "Change Player\n" : "Log In\n";
}

static void nothing(void)
{
}

const struct PortDownloadPage portRaAccountPage = {
    sheetAccountLine, sheetAccountAction, nothing /* the folder opens its keyboard instead */, portRaMenuLoggedIn,
    portRaMenuLogout, "Log out of RetroAchievements?\n", "@ra_login", "@ra_logout",
};

/* ---- the site ----------------------------------------------------------------- */

static int sSite = PORT_RA_SITE_NOT;

const char *portRaMenuSiteLabel(void)
{
    return sSite == PORT_RA_SITE_OPENED    ? "Opened in your browser\n"
           : sSite == PORT_RA_SITE_FAILED  ? "No browser could be opened\n"
           : sSite == PORT_RA_SITE_NO_GAME ? "Log in to see the game's page\n"
                                           : "View on RetroAchievements\n";
}

int portRaMenuSiteOpen(void)
{
    PortRaClientState state;
    const rc_client_game_t *game;
    char url[64];

    portRaClientState(&state);
    game = (state.players && state.game_loaded) ? rc_client_get_game_info(state.client) : NULL;
    if (game == NULL || !portRaPagesGameUrl(url, (int) sizeof(url), game->id)) {
        sSite = PORT_RA_SITE_NO_GAME;
    } else {
        sSite = portRaSiteOpen(url) ? PORT_RA_SITE_OPENED : PORT_RA_SITE_FAILED;
    }
    return sSite;
}

int portRaMenuSiteIsLink(void)
{
    PortRaClientState state;

    portRaClientState(&state);
    return state.players && state.game_loaded && portRaSiteCanOpen();
}

void portRaMenuSiteReset(void)
{
    sSite = PORT_RA_SITE_NOT;
}

const char *portRaMenuStoredUser(void)
{
    static char name[PORT_RA_USERNAME_MAX];
    PortRaLogin login;

    name[0] = '\0';
    if (portRaLoginLoad(&login)) {
        snprintf(name, sizeof(name), "%s", login.username);
    }
    memset(&login, 0, sizeof(login));
    return name;
}

int portRaMenuUsernameValid(const char *name)
{
    return portRaUsernameValid(name);
}

int portRaMenuLogin(const char *username, const char *password)
{
    return portRaClientLogin(username, password);
}

/* ---- the lists -------------------------------------------------------------- */

static PortRaPagesLine sSheetLines[SHEET_LINES];
static PortRaPagesList sSheet;     /* the open group's page */
static PortRaPagesLine sIndexLines[INDEX_LINES];
static PortRaPagesList sIndexNote; /* the index's sentence above its rows */
static PortRaPagesIndex sIndex;
static int sShown[PORT_RA_GROUPS]; /* the groups the index lists, in its order */
static int sShownCount;
static int sGroup = -1;            /* the group whose page is open; -1 before any */
static int sSheetGroup = -1;       /* the group the page was laid out for */
static unsigned sSheetSerial;      /* grows each time the folder's list is laid out */
static unsigned sSheetGeneration;  /* the client's generation it was laid out for */
static int sSheetBuilt;
static int sLinkLine = -1;         /* the title last pressed, and what came of it */
static int sLinkCame = PORT_RA_SITE_NOT;

static PortRaPagesLine sWatchLines[WATCH_LINES];
static PortRaPagesList sWatch;
static unsigned sWatchGeneration;
static int sWatchLevel = -2;
static int sWatchScreen;

/* What a list says when there is no set to show; NULL when there is one. */
static const char *listUnready(const PortRaClientState *state)
{
    if (!state->players) {
        return "RetroAchievements is off in this run.";
    }
    if (state->busy != PORT_RA_BUSY_NO) {
        return "Loading the achievements...";
    }
    if (!state->logged_in) {
        return "Log in on the Account page to see the achievements.";
    }
    return state->game_loaded ? NULL : "The achievements were not loaded.";
}

static void itemOf(PortRaPagesItem *item, const rc_client_achievement_t *achievement, unsigned bucket)
{
    memset(item, 0, sizeof(*item));
    item->id = achievement->id;
    item->title = achievement->title;
    item->description = achievement->description;
    item->maybe_measured = achievement->measured_progress;
    item->points = achievement->points;
    item->earned = achievement->unlocked != RC_CLIENT_ACHIEVEMENT_UNLOCKED_NONE;
    item->challenge = bucket == RC_CLIENT_ACHIEVEMENT_BUCKET_ACTIVE_CHALLENGE;
    item->almost = bucket == RC_CLIENT_ACHIEVEMENT_BUCKET_ALMOST_THERE;
    item->unsupported = bucket == RC_CLIENT_ACHIEVEMENT_BUCKET_UNSUPPORTED;
}

/* The folder's list: the index's counts, and the open group's page with
 * those still to earn first. Laid out when the set changes or another
 * group is opened, never while it is drawn. */
static void sheetBuild(void)
{
    PortRaClientState state;
    rc_client_achievement_list_t *list;
    rc_client_user_game_summary_t summary;
    char text[96];
    unsigned b, a;
    int pass, group;

    portRaClientState(&state);
    if (sSheetBuilt && sSheetGeneration == state.generation && sSheetGroup == sGroup) {
        return;
    }
    sSheetBuilt = 1;
    sSheetGeneration = state.generation;
    sSheetGroup = sGroup;
    sSheetSerial++;
    sLinkLine = -1; /* the lines are other lines now */
    sLinkCame = PORT_RA_SITE_NOT;
    sShownCount = 0;
    memset(&sIndex, 0, sizeof(sIndex));
    portRaPagesBegin(&sIndexNote, sIndexLines, INDEX_LINES, PORT_RA_PAGES_SHEET_WIDTH, PORT_RA_PAGES_SHEET_ROWS);
    portRaPagesBegin(&sSheet, sSheetLines, SHEET_LINES, PORT_RA_PAGES_LIST_WIDTH, PORT_RA_PAGES_SHEET_ROWS);
    portRaPagesEntryRows(&sSheet, PORT_RA_PAGES_LIST_ENTRY);
    list = listUnready(&state) != NULL ? NULL
                                       : rc_client_create_achievement_list(state.client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                                                           RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (list == NULL) {
        const char *why = listUnready(&state) != NULL ? listUnready(&state) : "The achievements were not loaded.";

        portRaPagesNote(&sIndexNote, why);
        portRaPagesNote(&sSheet, why);
        return;
    }
    memset(&summary, 0, sizeof(summary));
    rc_client_get_user_game_summary(state.client, &summary);
    portRaPagesTotals(&sIndexNote, summary.num_unlocked_achievements, summary.num_core_achievements,
                      summary.points_unlocked, summary.points_core);
    for (pass = 0; pass < 3; pass++) { /* count, then the open group's to earn, then its earned */
        if (pass == 1) {
            if (sGroup < 0 || sGroup >= PORT_RA_GROUPS) {
                break;
            }
            portRaPagesGroupNote(text, sizeof(text), &sIndex, sGroup);
            portRaPagesNote(&sSheet, text);
        }
        for (b = 0; b < list->num_buckets; b++) {
            for (a = 0; a < list->buckets[b].num_achievements; a++) {
                PortRaPagesItem item;

                if (list->buckets[b].achievements[a]->id >= PORT_RA_WARNING_ID) {
                    continue; /* the server's own notices are not achievements */
                }
                itemOf(&item, list->buckets[b].achievements[a], list->buckets[b].bucket_type);
                if (pass == 0) {
                    portRaPagesIndexAdd(&sIndex, &item);
                } else if ((pass == 2) == (item.earned != 0) && portRaPagesGroupHolds(sGroup, &item)) {
                    portRaPagesItem(&sSheet, &item, 0);
                }
            }
        }
    }
    rc_client_destroy_achievement_list(list);
    for (group = 0; group < PORT_RA_GROUPS; group++) {
        if (sIndex.total[group] != 0) {
            sShown[sShownCount++] = group;
        }
    }
}

unsigned portRaMenuListSerial(void)
{
    sheetBuild();
    return sSheetSerial;
}

static const char *sheetIndexLine(int i)
{
    sheetBuild();
    return (i >= 0 && i < sIndexNote.count) ? sIndexNote.lines[i].text : NULL;
}

int portRaMenuGroupCount(void)
{
    sheetBuild();
    return sShownCount;
}

int portRaMenuGroupAt(int i)
{
    sheetBuild();
    return (i >= 0 && i < sShownCount) ? sShown[i] : -1;
}

const char *portRaMenuGroupLabel(int group)
{
    static char label[PORT_RA_GROUPS][48];

    if (group < 0 || group >= PORT_RA_GROUPS) {
        return "\n";
    }
    sheetBuild();
    portRaPagesGroupRow(label[group], sizeof(label[group]), &sIndex, group);
    return label[group];
}

void portRaMenuGroupOpen(int group)
{
    sGroup = (group >= 0 && group < PORT_RA_GROUPS) ? group : -1;
}

const char *portRaMenuGroupTitle(void)
{
    static char title[48];

    snprintf(title, sizeof(title), "%s\n", sGroup >= 0 ? portRaPagesGroupName(sGroup) : "Achievement List");
    return title;
}

static const char *sheetListLine(int i)
{
    sheetBuild();
    return (i >= 0 && i < sSheet.count) ? sSheet.lines[i].text : NULL;
}

int portRaMenuListLineKind(int i)
{
    return (i >= 0 && i < sSheet.count) ? sSheet.lines[i].kind : PORT_RA_LINE_BLANK;
}

int portRaMenuListLineEarned(int i)
{
    return (i >= 0 && i < sSheet.count) ? sSheet.lines[i].earned : 0;
}

int portRaMenuListLineBadge(int i)
{
    return (i >= 0 && i < sSheet.count && sSheet.lines[i].id != 0) ? portRaBadgeSlot(sSheet.lines[i].id) : -1;
}

int portRaMenuListLineLink(int i)
{
    return i >= 0 && i < sSheet.count && sSheet.lines[i].kind == PORT_RA_LINE_TITLE && sSheet.lines[i].id != 0
           && sSheet.lines[i].id < PORT_RA_WARNING_ID && portRaSiteCanOpen();
}

int portRaMenuListLineOpen(int i)
{
    char url[64];

    if (!portRaMenuListLineLink(i) || !portRaPagesAchievementUrl(url, (int) sizeof(url), sSheet.lines[i].id)) {
        return PORT_RA_SITE_NOT;
    }
    sLinkLine = i;
    sLinkCame = portRaSiteOpen(url) ? PORT_RA_SITE_OPENED : PORT_RA_SITE_FAILED;
    return sLinkCame;
}

const char *portRaMenuListLineSays(int i)
{
    if (i != sLinkLine) { /* the cursor is on another title: the press is forgotten */
        sLinkLine = -1;
        sLinkCame = PORT_RA_SITE_NOT;
        return NULL;
    }
    return sLinkCame == PORT_RA_SITE_OPENED   ? "Opened in your browser\n"
           : sLinkCame == PORT_RA_SITE_FAILED ? "No browser could be opened\n"
                                              : NULL;
}

static const char *noAction(int action)
{
    (void) action;
    return NULL;
}

static int noFiles(void)
{
    return 0;
}

const struct PortDownloadPage portRaListPage = {
    sheetIndexLine, noAction, nothing, noFiles, nothing, NULL, NULL, NULL,
};

const struct PortDownloadPage portRaGroupPage = {
    sheetListLine, noAction, nothing, noFiles, nothing, NULL, NULL, NULL,
};

/* The watch's list: the mission being played. Its achievements are the ones
 * whose description names it (port_ra_levels.h); outside a solo mission,
 * the ones that name none. Those still to earn come first, with their
 * descriptions; the earned take a line each. */
static void watchBuild(void)
{
    PortRaClientState state;
    rc_client_achievement_list_t *list;
    const int level = portRaGameLevel();
    char text[96];
    unsigned b, a, earned = 0, total = 0;
    int pass;

    portRaClientState(&state);
    if (sWatchLevel == level && sWatchGeneration == state.generation) {
        return;
    }
    sWatchLevel = level;
    sWatchGeneration = state.generation;
    sWatchScreen = 0;
    portRaPagesBegin(&sWatch, sWatchLines, WATCH_LINES, PORT_RA_PAGES_WATCH_WIDTH, PORT_RA_PAGES_WATCH_ROWS);
    if (listUnready(&state) != NULL) {
        portRaPagesNote(&sWatch, state.logged_in || !state.players ? listUnready(&state)
                                                                   : "Log in from the main menu's Options.");
        return;
    }
    list = rc_client_create_achievement_list(state.client, RC_CLIENT_ACHIEVEMENT_CATEGORY_CORE,
                                             RC_CLIENT_ACHIEVEMENT_LIST_GROUPING_LOCK_STATE);
    if (list == NULL) {
        return;
    }
    for (pass = 0; pass < 3; pass++) { /* count, then those to earn, then the earned */
        if (pass == 1) {
            snprintf(text, sizeof(text), level >= 0 ? "This mission: %u of %u earned." : "%u of %u earned.", earned, total);
            portRaPagesNote(&sWatch, text);
        }
        for (b = 0; b < list->num_buckets; b++) {
            for (a = 0; a < list->buckets[b].num_achievements; a++) {
                const rc_client_achievement_t *achievement = list->buckets[b].achievements[a];
                const unsigned named = portRaLevelsNamed(achievement->description, achievement->title);
                PortRaPagesItem item;

                if (achievement->id >= PORT_RA_WARNING_ID || (level >= 0 ? (named & (1u << level)) == 0 : named != 0)) {
                    continue;
                }
                itemOf(&item, achievement, list->buckets[b].bucket_type);
                if (pass == 0) {
                    total++;
                    earned += item.earned != 0;
                } else if ((pass == 2) == (item.earned != 0)) {
                    portRaPagesItem(&sWatch, &item, 1);
                }
            }
        }
    }
    rc_client_destroy_achievement_list(list);
    portRaPagesNote(&sWatch, "Every achievement is listed in the main menu's Options.");
}

const char *portRaMenuWatchListLine(int row)
{
    int i;

    watchBuild(); /* another mission, or a change to the set, starts it at its first screen */
    i = sWatchScreen * PORT_RA_PAGES_WATCH_ROWS + row;
    return (row >= 0 && row < PORT_RA_PAGES_WATCH_ROWS && i < sWatch.count) ? sWatch.lines[i].text : "\n";
}

int portRaMenuWatchListLineKind(int row)
{
    int i;

    watchBuild();
    i = sWatchScreen * PORT_RA_PAGES_WATCH_ROWS + row;
    return (row >= 0 && row < PORT_RA_PAGES_WATCH_ROWS && i < sWatch.count) ? sWatch.lines[i].kind : PORT_RA_LINE_BLANK;
}

const char *portRaMenuWatchListLabel(int back)
{
    static char label[2][32];
    int screens;

    watchBuild();
    screens = portRaPagesScreens(&sWatch);
    if (back) {
        snprintf(label[1], sizeof(label[1]), "Previous\n");
    } else {
        snprintf(label[0], sizeof(label[0]), "Next (%d of %d)\n", sWatchScreen + 1, screens);
    }
    return label[back != 0];
}

void portRaMenuWatchListTurn(int back)
{
    int screens;

    watchBuild();
    screens = portRaPagesScreens(&sWatch);
    sWatchScreen = (sWatchScreen + (back ? screens - 1 : 1)) % screens;
}

void portRaMenuWatchListRewind(void)
{
    sWatchLevel = -2; /* laid out again, from its first screen */
    watchBuild();
}
