#ifndef PORT_UPDATE_RUN_H
#define PORT_UPDATE_RUN_H
/* What the files of the in-game updater's screens give each other (FORK-095
 * UPD-007): port_update_ui.c, which holds the run, port_update_page.c and
 * port_update_offer_ui.c. Private to them, and used on the game thread only. */
#include <stddef.h>

struct PortUpdateState;

/* MOVE installs in a folder of portUpdateAppMove's instead of in place. */
enum PortUpdateUiRun { PORT_UPDATE_UI_CHECK, PORT_UPDATE_UI_INSTALL, PORT_UPDATE_UI_MOVE };

int portUpdateUiBusy(void);
/* enum PortUpdatePhase, -1 until the run reports its first. Only while busy: before
 * any run it reads 0, and after one it keeps that run's last. */
int portUpdateUiPhase(void);
long portUpdateUiBuild(void);   /* the build the run names */
long portUpdateUiKbytes(void);  /* package KB received */
/* A newer build that a check saw and that was not rolled back, or 0. */
long portUpdateUiAvailable(void);
/* A build installed while in a mission, used at the next start, or 0. */
long portUpdateUiPending(void);
int portUpdateUiEligible(void);
int portUpdateUiCanInstall(void);
int portUpdateUiInFrontEnd(void);
int portUpdateUiMode(void);     /* enum PortUpdateMode */
const struct PortUpdateState *portUpdateUiState(void);
void portUpdateUiStart(int run);  /* from the menu: forced, not held */
void portUpdateUiCancel(void);
int portUpdateUiRule(void);       /* enum PortUpdateReplace; always OK off a Mac */
void portUpdateUiStartHeld(int run);  /* at launch, after its check: forced, and the legal screen waits */
/* A mission's load overtook the page's move, and no run has started since. */
int portUpdateUiMoveDropped(void);

/* ---- port_update_offer_ui.c: the move of the app ------------------------- */

/* The page's button is Move and Update, while a newer build is available. */
int portUpdateUiCanMove(void);
/* The folder a move brought this app to, as the page names it, or NULL. */
const char *portUpdateUiRunsFrom(void);
/* 1 when the copy it was moved from was still in a folder of the move's as the
 * state was last read. */
int portUpdateUiOldCopy(void);
/* Looks, once and only for a copy that cannot replace itself, whether a folder
 * can take the app. */
void portUpdateOfferFindDest(void);
/* 1 when LAUNCH's check is held, as a move could follow it. */
int portUpdateOfferHoldsLaunch(int launch);
/* A run other than a move ended with RESULT, and the state was read again. May
 * start the launch's move, which it does without asking. */
void portUpdateOfferCollected(int atLaunch, int held, int result);
/* 1 when, as the state was last read, the last run was blocked by another
 * copy's install that is still unconfirmed. */
int portUpdateUiOtherFirst(void);
/* The state was read: what the page says of a copy that was moved, and of
 * another copy. */
void portUpdateOfferReadPlace(void);
#ifdef GE_UPDATE_TEST
void portUpdateOfferTestFrame(void);  /* GE_UPDATE_TEST_PRESS, each frame */
/* port_update_page.c: the page's first button, but never the browser. */
void portUpdateUiPressFirst(void);
/* And its lines, noted when they change: GE_UPDATE_TEST_PAGE, each frame. */
void portUpdateUiTestPage(void);
#endif

/* ---- port_update_page.c -------------------------------------------------- */

/* kb as "12.3 MB", for the page's own line and port_update_ui.c's on the legal
 * screen. */
void portUpdateUiMegabytes(char *out, size_t size, long kb);

#endif
