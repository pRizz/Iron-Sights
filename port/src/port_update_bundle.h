#ifndef PORT_UPDATE_BUNDLE_H
#define PORT_UPDATE_BUNDLE_H
/* The in-game updater's whole-app package, the Mac's (port_update_bundle.c,
 * FORK-095 UPD-006). On Windows, which has no such package, these return 0. */
#include <stddef.h>

#include "port_update.h"
#include "port_update_files.h"

/* Deletes PATH and everything in it. PATH must lie under UPDATES (Data/Updates/);
 * a link is removed, never followed. 1 when PATH is gone. */
int portUpdateRemoveTree(const char *updates, const char *path);
/* Unpacks the bundle in TAR to <tagdir>staged/Iron Sights.app, emptied first, and
 * asks env->verify. 1 with STAGED the app's path; else 0, MSG, and no staged/
 * (when it cannot be removed, MSG says that too). */
int portUpdateBundleStage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const struct PortUpdateFlavor *flavor, const unsigned char *tar,
                          size_t size, const char *tagdir, char *staged, size_t stagedsize,
                          char *msg, size_t msgsize);

/* ---- port_update_bundle_swap.c: swap, undo ------------------------------- */

/* Before anything is downloaded, with the update lock held: undoes the install,
 * or completes the rollback, that another copy's dead process left, and refuses
 * with MSG while the journal still serves another copy. BUILD is the one about
 * to be installed; a rollback may have made it state.txt's bad_build. 1 when
 * the install may go on, 0 when not, PORT_UPDATE_BUNDLE_BLOCKED when not
 * because another copy's install waits to be confirmed. */
#define PORT_UPDATE_BUNDLE_BLOCKED (-1)
int portUpdateBundleReady(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, long build,
                          char *msg, size_t msgsize);
/* Puts the app at STAGED at APP, which need not be env->bundle, and keeps what
 * was there at <tagdir>previous. With nothing at APP the journal says old_id=0
 * and nothing is kept. 1 when done and journalled; else 0, MSG and APP as it
 * was, unless the undo failed too.
 *
 * Only a 0 with *REFUSED leaves the app at STAGED ready for another APP: the
 * system would not make a move, all is as before the call and there is no
 * journal. After a 0 WITHOUT *REFUSED place nothing else in this run: the
 * journal may still be live, for the next start to finish, and another place
 * would write over it and delete the app kept at <tagdir>previous.
 *
 * It marks no copy. */
int portUpdatePlaceBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const char *app, const char *staged, const char *tagdir, const char *tag,
                          long build, int *refused, char *msg, size_t msgsize);
/* That for env->bundle, which must be there; it marks a copy the system would
 * not replace and removes the release's folder, or clears the mark and what a
 * move recorded. */
int portUpdateSwapBundle(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                         const char *staged, const char *tagdir, const char *tag, long build,
                         char *msg, size_t msgsize);

/* ---- port_update_bundle_recover.c: recovery, confirmation ----------------- */

/* 1 when the journal, if there is one, is a bundle's: the two below then do
 * what portUpdateRecover and portUpdateConfirm (port_update.h) promise. */
int portUpdateBundleJournal(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths);
int portUpdateBundleRecover(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, char *msg,
                            size_t msgsize);
long portUpdateBundleConfirm(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths);

/* Test switches: have the exchange fail, as on a system without one; die
 * (return 0, undoing nothing) after step N; have every move fail with this
 * errno without trying; be called at each step that is reached, to do what the
 * player might in between. */
extern int portUpdateBundleNoExchange;
extern int portUpdateBundleDieAfter;
extern int portUpdateBundleFailWith;
extern void (*portUpdateBundleAtStep)(int step);

/* The steps portUpdateBundleDieAfter names. "TOLD" is the journal's line
 * written and its move not made; the step after it is the move made and the
 * next line not written. A swap takes 1 to 5, or 1, 2 and 6 to 9 when the
 * exchange is refused, or 1, 8 and 9 with nothing at the path. The rest are an
 * undo's, a rollback's and a confirmation's. */
enum PortUpdateBundleStep {
    PORT_UPDATE_STEP_PLANNED = 1,
    PORT_UPDATE_STEP_EXCHANGE_TOLD,
    PORT_UPDATE_STEP_EXCHANGED,
    PORT_UPDATE_STEP_KEEP_TOLD,
    PORT_UPDATE_STEP_KEPT,
    PORT_UPDATE_STEP_MOVE_OLD_TOLD,
    PORT_UPDATE_STEP_OLD_MOVED,
    PORT_UPDATE_STEP_MOVE_NEW_TOLD,
    PORT_UPDATE_STEP_NEW_MOVED,
    PORT_UPDATE_STEP_ROLLBACK_TOLD,
    PORT_UPDATE_STEP_UNDO_EXCHANGED,
    PORT_UPDATE_STEP_UNDO_GATHERED,   /* the old app from staged/ to previous */
    PORT_UPDATE_STEP_UNDO_NEW_ASIDE,
    PORT_UPDATE_STEP_UNDO_OLD_BACK,
    PORT_UPDATE_STEP_ROLLBACK_RECORDED,  /* bad_build written, nothing removed */
    PORT_UPDATE_STEP_UNDO_SWEPT,      /* the release's folder removed, the journal not */
    PORT_UPDATE_STEP_CONFIRM_ENDED,   /* the journal removed, the kept app not */
    PORT_UPDATE_STEPS
};

#endif
