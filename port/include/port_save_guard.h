/* port_save_guard.h - a damaged midas.sav is set aside, never loaded as empty (FORK-148) */
#ifndef PORT_SAVE_GUARD_H
#define PORT_SAVE_GUARD_H

#include <stdio.h>

/* What the guard did with the save before the load. */
enum {
    PORT_SAVE_GUARD_WHOLE,      /* the file is a save, or there is none: nothing was touched */
    PORT_SAVE_GUARD_RESTORED,   /* damaged: set aside, and the backup copied into its place */
    PORT_SAVE_GUARD_SET_ASIDE   /* damaged with no whole backup: set aside, none in its place */
};

/* 1 when the file is one upstream's reader (port_save.c) can take a folder from. */
int portSaveGuardWhole(const char *path);

/* Checks `sav` and, when it is damaged, renames it to `sav`.damaged (or .damaged-2 to -9) and
 * copies a whole `sav`.bak into its place. Returns one of the values above. */
int portSaveGuardBeforeLoad(const char *sav);

/* The guard, then the save opened for reading: NULL when there is none to read. */
FILE *portSaveGuardOpen(const char *sav);

#endif
