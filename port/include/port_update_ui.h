#ifndef PORT_UPDATE_UI_H
#define PORT_UPDATE_UI_H
/* The in-game updater's screens (FORK-095, UPD-003 of
 * scripts/port/self_update_plan.md): the Updates option, the launch's
 * indicator on the legal screen, the file-select notice and the Updates page
 * of both menus. port_update_ui.c, compiled only where the updater is
 * (GE_UPDATER); every caller guards its call with GE_UPDATER too. Game thread
 * only: the check and the install run on a worker thread of their own. */

/* port_options.c's bridge for [updates] mode= (the "mode" row). */
int portUpdateOptionGet(const char *key, int *out);
int portUpdateOptionSet(const char *key, int value);
/* video.c, after the options' defaults are captured: reads midas.ini's
 * value into the row. */
void portUpdateOptionsLoad(void);

/* boss.c's main loop, once a game frame on the game thread (videoStartFrame
 * runs on the render thread or not at all): starts the launch's run on the
 * first frame and collects a finished one, restarting the game after an
 * install in the front end. */
void portUpdateFrame(void);

#ifdef __APPLE__
/* boss.c, between two stages and before NEXT becomes the current one, on the
 * game thread. Unless NEXT is the title, the worker may no longer swap the app;
 * a swap already begun is waited for (10 seconds at most) and restarts the game
 * from here when it installed. */
void portUpdateLeaveStage(int next);
#endif

/* front.c's legal screen, each frame: 1 while the launch's Automatic run, or
 * the question whether to move the app (a Mac's, UPD-007), holds the screen.
 * pressed is player 1's buttons this frame (Esc, a click and every pad button
 * arrive as one), which skips a run unless the install has begun; the
 * question reads its answer from the buttons itself. */
int portUpdateLegalHold(int pressed);
/* port_startup.c: the indicator's line i, or the question's, which has four;
 * NULL past the last or when the screen is not held. */
const char *portUpdateIndicatorLine(int i);
/* port_startup.c: the file-select notice of a newer build, or NULL. */
const char *portUpdateNotifyLine(void);

/* The Updates page (port_download_page.h's portUpdatesPage) in the watch,
 * which runs in a mission and so never installs: its first button. */
const char *portUpdatesWatchActionLabel(void);
void portUpdatesWatchAction(void);
/* 1 when the page's first button is Open Release Page, which opens the
 * system's browser: in the watch, or in the Options folder (FORK-138). */
int portUpdatesActionOpensBrowser(int watch);

#endif
