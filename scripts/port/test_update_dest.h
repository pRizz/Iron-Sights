#ifndef TEST_UPDATE_DEST_H
#define TEST_UPDATE_DEST_H
/* What the two files of the move's tests share: test_update_dest.c, which
 * defines it and tests the rule, and test_update_dest_run.c, which runs moves. */
#ifndef _WIN32

#include <stddef.h>

#include "test_update.h"

#define NAME "Iron Sights.app"

/* One install and the two folders its move may use, in order. */
struct Move {
    struct Case c;
    char home[TEST_PATH];                       /* resolved; holds Apps/, and the two below */
    char first[TEST_PATH], second[TEST_PATH];   /* each ends in a separator */
    char firstApp[TEST_PATH], secondApp[TEST_PATH];
    const char *folders[3];
    struct PortUpdateMove move;
    unsigned long long running;                 /* the running app's inode number */
};

extern long sBuildThere;           /* the build of any app at a destination */
extern char sForeign[TEST_PATH];   /* the app whose signature is refused */
extern char sNotes[TEST_PATH * 2]; /* what the rule said, a line each */

void join(char out[TEST_PATH], const char *a, const char *b);
/* PATH with no link, "." or ".." in it, as a started app knows its own. */
void resolve(char out[TEST_PATH], const char *path);
/* An install whose first folder is there, and empty; the second is missing. */
void arrange(struct Move *m);
/* Another install's old app put at APP; its inode number. */
unsigned long long putAppAt(const char *app);
int runningUntouched(const struct Move *m);

/* test_update_dest_run.c */
void runMoveRunTests(void);

#endif
#endif
