#ifndef PORT_UPDATE_RUN_H
#define PORT_UPDATE_RUN_H
/* What port_update_ui.c, which holds the in-game updater's run, gives the
 * other file of its screens, port_update_page.c (FORK-095 UPD-007). Private
 * to those files, and used on the game thread only. */
#include <stddef.h>

struct PortUpdateState;

enum PortUpdateUiRun { PORT_UPDATE_UI_CHECK, PORT_UPDATE_UI_INSTALL };

int portUpdateUiBusy(void);
int portUpdateUiPhase(void);    /* enum PortUpdatePhase; -1 before the first */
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

/* kb as "12.3 MB", for the legal screen's line and the page's. */
void portUpdateUiMegabytes(char *out, size_t size, long kb);

#endif
