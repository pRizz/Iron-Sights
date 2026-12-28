#ifndef PORT_UPDATE_APP_H
#define PORT_UPDATE_APP_H
/* The updater's process glue (port_update_startup.c), shared with its
 * screens and worker (port_update_ui.c). Game thread only. */
#include "port_update.h"

enum PortUpdateLaunch {
    PORT_UPDATE_LAUNCH_NONE,
    PORT_UPDATE_LAUNCH_CHECK,    /* Notify: look for a newer build */
    PORT_UPDATE_LAUNCH_INSTALL,  /* Automatic or --update-now: install it */
};

/* This executable's paths and build; NULL when they cannot be found. */
const struct PortUpdateEnv *portUpdateAppEnv(void);
/* A line in the run's log and in Data/Updates/log.txt. On a Mac the worker
 * calls this too (its signature check). */
void portUpdateAppNote(const char *fmt, ...);
/* Starts the build the files now hold with this run's arguments and ends
 * this one; returns only when that is impossible. */
void portUpdateAppRestart(void);
/* The move this platform offers, for a run's env->move; NULL for none, as
 * everywhere but on a Mac. The same struct every time; a run clears its placed. */
struct PortUpdateMove *portUpdateAppMove(void);
/* Becomes the game in the app at APP, with this run's arguments. Returns
 * only when that is impossible, having said so. Never call it while an update
 * run of this process is in progress: it releases that run's lock. Call it
 * after the run was collected. */
void portUpdateAppStart(const char *app);
/* env->removing, port_update_removed_ui.c: shows the message box and returns once
 * it is answered; at once, showing nothing, in a run with GE_FRAMES or
 * GE_NOMSGBOX. */
void portUpdateRemovedShow(const char *app);
/* What portUpdateStartup decided the launch should run; *force is set for
 * --update-now, which ignores the throttle. */
int portUpdateAppLaunch(int *force);
/* [updates] mode= of midas.ini, or the default. */
int portUpdateAppIniMode(void);
#ifdef GE_UPDATE_TEST
int portUpdateTestPress(void);  /* GE_UPDATE_TEST_PRESS=1 */
int portUpdateTestPage(void);   /* GE_UPDATE_TEST_PAGE=1; asked every frame, read once */
#endif

#endif
