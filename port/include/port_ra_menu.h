/* RetroAchievements menus: the Account and Achievement List pages as the
 * Options folder (src/game/front.c) and the watch (port_watchpages.c) ask
 * for them (FORK-136, RA-004). port_ra_menu.c fills port_ra_pages.h's lines
 * from rc_client; both menus draw the lines and press the buttons.
 *
 * The folder's two pages are download pages (port_download_page.h): rows of
 * text, then buttons. The Account page's first button logs in, which the
 * folder does with its on-screen keyboard (portRaMenuLogin); its second
 * logs out, after the folder's Yes/No. The watch has no keyboard, so its
 * Account page shows the state and logs out only.
 *
 * Plain C types only. Game thread only. */
#ifndef PORT_RA_MENU_H
#define PORT_RA_MENU_H

#include "port_download_page.h"

extern const struct PortDownloadPage portRaAccountPage; /* the folder's Account page */
extern const struct PortDownloadPage portRaListPage;    /* the folder's Achievement List: the index's sentence */

/* ---- the folder's login ---------------------------------------------------- */

/* 1 when a login can be typed now: the run is a player's, the machine can
 * send a request and none is out. */
int portRaMenuCanLogin(void);
/* The stored login's username, to start the keyboard's field with; "" for
 * none. The token is not kept by this call. */
const char *portRaMenuStoredUser(void);
/* 1 when name can be a RetroAchievements username. */
int portRaMenuUsernameValid(const char *name);
/* Sends the login. The caller wipes its copy of the password when this
 * returns. 1 when the request went out. */
int portRaMenuLogin(const char *username, const char *password);

/* ---- the site ----------------------------------------------------------------- */

/* The Achievements page's View on RetroAchievements row, in both menus: its
 * words, which say after a press what came of it (PORT_RA_SITE_...), the
 * press, which asks the system's browser for the loaded game's page, and
 * the page's opening, which puts the first words back. */
#define PORT_RA_SITE_NOT 0     /* not pressed yet */
#define PORT_RA_SITE_OPENED 1  /* the system's browser was asked for the page */
#define PORT_RA_SITE_FAILED 2  /* nothing could open it */
#define PORT_RA_SITE_NO_GAME 3 /* no set is loaded, so there is no page to name */
const char *portRaMenuSiteLabel(void);
int portRaMenuSiteOpen(void);
/* 1 when a press would ask the browser: a set is loaded and there is a
 * browser to ask. The menus show the system's hand pointer there (FORK-138). */
int portRaMenuSiteIsLink(void);
void portRaMenuSiteReset(void);
/* port_ra_site.c: asks the system's browser for a page of RetroAchievements'
 * site and nothing else; 1 when it was asked. portRaSiteCanOpen is 1 in a
 * build that has a browser to ask (not an Apple TV, not one with no window). */
int portRaSiteOpen(const char *url);
int portRaSiteCanOpen(void);

/* ---- the folder's list ------------------------------------------------------ */

/* The Achievement List is an index, portRaListPage's sentence and a row for
 * each group that holds an achievement (port_ra_pages.h); a row opens
 * portRaGroupPage, that group's achievements, those still to earn first. */
extern const struct PortDownloadPage portRaGroupPage;

/* Grows when the index or the open group's page changes (a login, a load,
 * an unlock, another group opened), so the folder builds its rows again. */
unsigned portRaMenuListSerial(void);
/* The index's rows: how many, the group (PORT_RA_GROUP_...) row i opens, or
 * -1 past the last, and a group's row, "Dam, 2 of 7". */
int portRaMenuGroupCount(void);
int portRaMenuGroupAt(int i);
const char *portRaMenuGroupLabel(int group);
/* Makes group the one portRaGroupPage shows, and its page's title. */
void portRaMenuGroupOpen(int group);
const char *portRaMenuGroupTitle(void);
/* Line i of the open group's page: its kind (PORT_RA_LINE_...), whether its
 * achievement is earned, and, for a title, the picture slot of its badge
 * (port_ra_badges.h) or -1 for none ready. Past the last: BLANK, 0, -1. */
int portRaMenuListLineKind(int i);
int portRaMenuListLineEarned(int i);
int portRaMenuListLineBadge(int i);
/* A title of the open group's page is a link where a browser can be asked:
 * 1 when line i is one, the press, which asks for that achievement's page
 * on the site (PORT_RA_SITE_...), and what the line under the cursor says
 * in place of its title after a press on it, or NULL for its title. Asking
 * that of another line forgets the press, as laying the page out again does. */
int portRaMenuListLineLink(int i);
int portRaMenuListLineOpen(int i);
const char *portRaMenuListLineSays(int i);

/* ---- the watch -------------------------------------------------------------- */

/* The Account page: PORT_RA_PAGES_ACCOUNT_ROWS rows of text and Log Out. */
const char *portRaMenuWatchAccountLine(int row);
int portRaMenuLoggedIn(void);
void portRaMenuLogout(void);
/* The Achievement List: the achievements of the mission being played, those
 * still to earn first, PORT_RA_PAGES_WATCH_ROWS rows a screen, with a
 * button to the next screen and one to the one before. Rewind when the page
 * is opened. */
const char *portRaMenuWatchListLine(int row);
int portRaMenuWatchListLineKind(int row);
const char *portRaMenuWatchListLabel(int back);
void portRaMenuWatchListTurn(int back);
void portRaMenuWatchListRewind(void);

#endif
