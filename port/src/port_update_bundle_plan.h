#ifndef PORT_UPDATE_BUNDLE_PLAN_H
#define PORT_UPDATE_BUNDLE_PLAN_H
/* The journal of a Mac app's install (port_update_bundle_plan.c, FORK-095
 * UPD-006), for port_update_bundle_swap.c alone; Windows has none of it.
 *
 * Data/Updates/journal.txt is written before anything moves:
 *
 *   tag=T  build=N    the release, one key a line, as every line here
 *   app=P             the install's path
 *   staged=S          the new app, <tag>/staged/NAME.app
 *   previous=K        where the old app is kept, <tag>/previous
 *   old_id=I new_id=J the inode numbers of the old app and the new one
 *   planned           the lines above are whole; moves may follow
 *   exchange P        about to exchange S and P (the system may refuse)
 *   keep S            about to rename S, now the old app, to K
 *   move-old P        about to rename P to K
 *   move-new S        about to rename S to P
 *   installed         every step finished
 *   rolling-back P    about to put the old app back at P for good; another
 *                     "installed" after it says that this was refused and
 *                     nothing moved
 *
 * The device number is left out: it can change at a restart of the Mac, and a
 * rename stays on one disk. */
#include <stddef.h>

#include "port_update.h"
#include "port_update_files.h"

struct PortUpdatePlan {
    long build;
    char dir[PORT_UPDATE_PATH];       /* the release's folder, no separator at its end */
    char app[PORT_UPDATE_PATH];       /* P */
    char staged[PORT_UPDATE_PATH];    /* S */
    char previous[PORT_UPDATE_PATH];  /* K */
    unsigned long long oldId, newId;
    int tagged;     /* dir is known */
    int whole;      /* all of it is, so moves may have been made */
    int installed;  /* and all of them were; it waits to be confirmed */
    int rollingBack;  /* it was installed, and is being rolled back */
};

/* The inode number of what is at PATH; 0 for nothing. */
unsigned long long portUpdateIdOf(const char *path);
/* Fills PLAN's places from TAG and the staged app's NAME. Data/Updates/ is this
 * process's, so nothing a journal says leads outside it. */
int portUpdatePlanPlace(struct PortUpdatePlan *plan, const struct PortUpdatePaths *paths, const char *tag,
                        const char *name);
/* 0 when there is no journal. */
int portUpdatePlanRead(const struct PortUpdatePaths *paths, struct PortUpdatePlan *plan);
/* Begins the journal, over any earlier one, and leaves it open for the swap's
 * lines. 0 when it cannot be written or does not read back as PLAN. */
int portUpdatePlanWrite(const struct PortUpdatePaths *paths, const struct PortUpdatePlan *plan, const char *tag);
/* Adds the line WORD PATH to a journal that is not open. */
int portUpdatePlanAdd(const struct PortUpdatePaths *paths, const char *word, const char *path);
/* 1 when the journal is gone. */
int portUpdatePlanEnd(const struct PortUpdatePaths *paths);

#endif
