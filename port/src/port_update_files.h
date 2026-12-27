#ifndef PORT_UPDATE_FILES_H
#define PORT_UPDATE_FILES_H
/* The in-game updater's file primitives (port_update_files.c), shared by
 * port_update.c and the ROM-free harness. */
#include <stddef.h>

#include "port_update.h"  /* PORT_UPDATE_PATH */

int portUpdateExists(const char *path);
int portUpdateIsExecutable(const char *path);
int portUpdateMarkExecutable(const char *path);
/* The whole file, NUL-terminated, if it is at most limit bytes; free() it. */
void *portUpdateReadFile(const char *path, size_t limit, size_t *size);
/* Writes path.part, then renames it over path. */
int portUpdateWriteFile(const char *path, const void *data, size_t size);
int portUpdateJoin(char *out, size_t size, const char *a, const char *b);
int portUpdateMakeDir(const char *path);
/* Every folder above path's last separator. */
int portUpdateMakeParents(const char *path);
/* Fails when to exists (Windows) or replaces it (POSIX): callers clear it. */
int portUpdateRename(const char *from, const char *to);
/* Replaces to on every platform. */
int portUpdateReplace(const char *from, const char *to);
/* 1 when path is gone afterwards. */
int portUpdateRemove(const char *path);
void portUpdateRemoveDir(const char *path);
int portUpdateFolderWritable(const char *dir);
/* One install at a time: 0 when another process holds it. Not to be asked
 * again by the process that holds it: the second call loses the first's
 * handle, and the lock with it until the process ends. */
int portUpdateLock(const char *path);
void portUpdateUnlock(void);
/* The swap's log: a header line, then one "WORD path" line each, flushed. */
int portUpdateJournalOpen(const char *path, const char *header);
/* Opens a closed one again, to add lines at its end. */
int portUpdateJournalReopen(const char *path);
int portUpdateJournalLine(const char *word, const char *path);
int portUpdateJournalClose(void);

/* ---- port_update_swap.c: state, swap, undo ------------------------------ */

struct PortUpdateEnv;

/* Data/Updates/ and the files in it. */
struct PortUpdatePaths {
    char dir[PORT_UPDATE_PATH];
    char state[PORT_UPDATE_PATH];
    char journal[PORT_UPDATE_PATH];
    char attempts[PORT_UPDATE_PATH];
    char lock[PORT_UPDATE_PATH];
    char cleanup[PORT_UPDATE_PATH];
};

int portUpdatePaths(const struct PortUpdateEnv *env, struct PortUpdatePaths *paths);

struct PortUpdateState {
    long long last_check;  /* when the last check finished, 0 = never */
    long newest;           /* the newest build a check saw */
    char newest_tag[64];   /* its release tag ("" when unknown) */
    long bad_build;        /* a build rolled back; never offered again */
    int outcome;           /* the last run's enum PortUpdateResult */
    char result[160];      /* what the last check or install did */
    char no_swap[PORT_UPDATE_PATH];  /* a Mac app the system would not let be replaced; "" for none */
    unsigned long long no_swap_id;   /* the marked app's inode number; 0 with no mark */
    char moved_to[PORT_UPDATE_PATH];    /* the app a move placed; "" for none */
    char moved_from[PORT_UPDATE_PATH];  /* the copy that placed it */
    char move_told[PORT_UPDATE_PATH];   /* the moved_to the player was last told of (port_update_notice.h) */
};

void portUpdateStateRead(const char *path, struct PortUpdateState *state);
int portUpdateStateWrite(const char *path, const struct PortUpdateState *state);

/* Moves each file the new package lists (newSums, plus SHA256SUMS.txt) from
 * staged/ into exe_dir, renaming the file it replaces to NAME.old first, and
 * moves aside the files only oldSums lists. Journals every step; undoes them
 * all and returns 0 with msg on a failure. */
int portUpdateSwapPackage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const char *staged, const char *newSums, const char *oldSums, const char *tag,
                          long build, char *msg, size_t msgsize);
/* The same for one file (an AppImage): staged replaces target. */
int portUpdateSwapFile(const struct PortUpdatePaths *paths, const char *staged, const char *target,
                       const char *tag, long build, char *msg, size_t msgsize);

/* ---- port_update.c and port_update_install.c: one run -------------------- */

/* The largest package downloaded or read back. */
#define PACKAGE_LIMIT (512u * 1024u * 1024u)

struct Run {
    const struct PortUpdateEnv *env;
    const struct PortUpdateFlavor *flavor;
    struct PortUpdatePaths paths;
    struct PortUpdateState state;
    struct PortUpdateRelease release;
    char tagDir[PORT_UPDATE_PATH];
    char package[PORT_UPDATE_PATH];
    char assetHex[65];
    long long lastCheck;  /* state.last_check as the run found it */
};

/* MSG, "what" or "what: detail". port_update.c's; both files call it say. */
void portUpdateSay(char *msg, size_t size, const char *what, const char *detail);
/* Unpacks run->package and swaps a folder's files. 1 when installed, else 0
 * with MSG. */
int portUpdateInstallPackage(struct Run *run, char *msg, size_t msgsize);
/* The whole app: staged, its signature asked for, and swapped or moved.
 * Returns the run's enum PortUpdateResult. */
int portUpdateInstallBundle(struct Run *run, char *msg, size_t msgsize);

#endif
