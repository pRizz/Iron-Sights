#ifndef PORT_UPDATE_BUNDLE_H
#define PORT_UPDATE_BUNDLE_H
/* The in-game updater's whole-app package, the Mac's (port_update_bundle.c,
 * FORK-095 UPD-006). On Windows, which has no such package, both return 0. */
#include <stddef.h>

#include "port_update.h"
#include "port_update_files.h"

/* Deletes PATH and everything in it. PATH must lie under UPDATES (Data/Updates/);
 * a link is removed, never followed. 1 when PATH is gone. */
int portUpdateRemoveTree(const char *updates, const char *path);
/* Unpacks the bundle in TAR to <tagdir>staged/Iron Sights.app, emptied first, and
 * asks env->verify. 1 with STAGED the app's path; else 0, MSG, and no staged/. */
int portUpdateBundleStage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const struct PortUpdateFlavor *flavor, const unsigned char *tar,
                          size_t size, const char *tagdir, char *staged, size_t stagedsize,
                          char *msg, size_t msgsize);

#endif
