#ifndef PORT_UPDATE_MOVE_H
#define PORT_UPDATE_MOVE_H
/* Where the Mac's app goes when it cannot replace itself, and placing it there
 * (port_update_move.c, FORK-095 UPD-007). */
#include <stddef.h>

#include "port_update.h"
#include "port_update_files.h"

enum PortUpdateDest {
    PORT_UPDATE_DEST_NONE,
    PORT_UPDATE_DEST_EMPTY,    /* nothing is there; the folder itself may still have to be made */
    PORT_UPDATE_DEST_REPLACE,  /* an older app of the owner's is there */
    PORT_UPDATE_DEST_START     /* the owner's app of that build or a newer one is there */
};

/* The first of env->move's folders from index FROM on that can take the app NAME
 * for BUILD: its index in *AT and the app's path in APP, resolved: with no link,
 * "." or ".." in it, also when the folder has yet to be made. *ID is the inode
 * number of an app that is there, read before anything is asked about it. A folder
 * that has no such path, or one that does not fit, is passed over. NONE past the
 * last, and always on Windows. It only looks: nothing is made, written or moved.
 * An enum PortUpdateDest. */
int portUpdateMoveDest(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                       const char *name, long build, int from, int *at, unsigned long long *id, char *app,
                       size_t appsize);
/* A move's question before anything is downloaded. 1 when the run goes on to
 * download BUILD; 0 when it ends here with RESULT, an enum PortUpdateResult, and
 * MSG: no folder can take the app, or one has it already, and then
 * env->move->placed, moved_to and moved_from are set. */
int portUpdateMoveBegin(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *name, long build, int *result,
                        char *msg, size_t msgsize);
/* 1 while the app at MOVE's placed is still the one its run placed, or found and
 * checked, there. */
int portUpdateMoveStillPlaced(const struct PortUpdateMove *move);
/* Places STAGED by that rule, asked again from the first folder; a folder the
 * system refuses gives way to the next. 1 with env->move->placed set and
 * moved_to and moved_from in STATE, which the caller writes; else 0 and MSG.
 * Either way nothing stays staged, unless portUpdatePlaceBundle failed with its
 * journal left for the next start. */
int portUpdateMovePlace(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *staged, const char *tagdir,
                        const char *tag, long build, char *msg, size_t msgsize);

#endif
