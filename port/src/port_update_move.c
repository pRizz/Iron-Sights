/* Where the Mac's app goes when it cannot replace itself, and placing it there
 * (port_update_move.h, FORK-095 UPD-007). The placing itself, its journal and
 * its undo are portUpdatePlaceBundle's.
 *
 * The app the player ran is never a destination, by whatever path a folder
 * names it, and nothing at a destination is deleted there: an older app of the
 * owner's is exchanged out by the placing, any other is left alone, and a
 * folder made for the app stays when the system then refuses to put it in.
 *
 * A destination is known by its resolved path alone, in the journal, the state,
 * the notes and what is started: a started app finds its own path by realpath
 * (port_macos.c), and its install is confirmed or rolled back only when the
 * journal has that very spelling, and that app's inode number. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "port_update_move.h"

/* The app at APP, inode number ID, is the one to start. */
static void recordMove(const struct PortUpdateEnv *env, struct PortUpdateState *state, const char *app,
                       unsigned long long id)
{
    snprintf(env->move->placed, sizeof(env->move->placed), "%s", app);
    env->move->placed_id = id;
    snprintf(state->moved_to, sizeof(state->moved_to), "%s", app);
    snprintf(state->moved_from, sizeof(state->moved_from), "%s", env->bundle);
}

/* So is one that was there before, inode number ID when the rule began to check
 * it; its own build is named, which may be newer than the release's. */
static void alreadyThere(const struct PortUpdateEnv *env, struct PortUpdateState *state, const char *app,
                         unsigned long long id, char *msg, size_t msgsize)
{
    snprintf(msg, msgsize, "build %ld is already at %s", env->move->build_of(app), app);
    recordMove(env, state, app, id);
}

int portUpdateMoveStillPlaced(const struct PortUpdateMove *move)
{
    return move->placed_id != 0 && portUpdateIdOf(move->placed) == move->placed_id;
}

int portUpdateMoveBegin(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *name, long build, int *result,
                        char *msg, size_t msgsize)
{
    char app[PORT_UPDATE_PATH];
    unsigned long long there = 0;
    int at = 0;
    const int dest = portUpdateMoveDest(env, paths, name, build, 0, &at, &there, app, sizeof(app));

    if (dest == PORT_UPDATE_DEST_START) {
        alreadyThere(env, state, app, there, msg, msgsize);
        *result = PORT_UPDATE_INSTALLED;
        return 0;
    }
    if (dest == PORT_UPDATE_DEST_NONE) {
        snprintf(msg, msgsize, "no folder can take the app");
        *result = PORT_UPDATE_FAILED;
        return 0;
    }
    return 1;
}

#ifdef _WIN32

int portUpdateMoveDest(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                       const char *name, long build, int from, int *at, unsigned long long *id, char *app,
                       size_t appsize)
{
    (void) env;
    (void) paths;
    (void) name;
    (void) build;
    (void) from;
    (void) at;
    (void) id;
    (void) app;
    (void) appsize;
    return PORT_UPDATE_DEST_NONE;
}

int portUpdateMovePlace(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *staged, const char *tagdir,
                        const char *tag, long build, char *msg, size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) state;
    (void) staged;
    (void) tagdir;
    (void) tag;
    (void) build;
    snprintf(msg, msgsize, "Windows has no app bundles");
    return 0;
}

#else

/* ---- the rule ------------------------------------------------------------- */

/* PATH as realpath gives it, with no link, "." or ".." in it; 0 when it has none
 * or it does not fit. */
static int resolved(char *out, size_t size, const char *path)
{
    char *real = realpath(path, NULL);
    const int fits = real != NULL && portUpdateJoin(out, size, real, "");

    free(real);
    return fits;
}

static void trimSeparators(char *path)
{
    size_t length;

    for (length = strlen(path); length > 1 && path[length - 1] == '/'; length--) {
        path[length - 1] = '\0';
    }
}

/* Cuts PATH, with no separator at its end, to the folder it is in; returns its
 * last name, in NAME, or NULL when it has no folder. */
static const char *cutToFolder(char path[PORT_UPDATE_PATH], char name[PORT_UPDATE_PATH])
{
    char *slash = strrchr(path, '/');

    if (slash == NULL || slash[1] == '\0') {
        return NULL;
    }
    snprintf(name, PORT_UPDATE_PATH, "%s", slash + 1);
    slash[1] = '\0';
    trimSeparators(path);
    return name;
}

/* The path of NAME in FOLDER, which has no separator at its end but as "/". */
static int inFolder(char *out, size_t size, const char *folder, const char *name)
{
    const int n = snprintf(out, size, "%s%s%s", folder, strcmp(folder, "/") == 0 ? "" : "/", name);

    return n >= 0 && (size_t) n < size;
}

/* 1 when A and B are one file or folder, whatever the spelling of their paths. */
static int sameEntry(const char *a, const char *b)
{
    struct stat first, second;

    return stat(a, &first) == 0 && stat(b, &second) == 0 && first.st_dev == second.st_dev &&
           first.st_ino == second.st_ino;
}

/* 1 when APP, the path of NAME in FOLDER, is the running app's: the same app is
 * there, or it is the path the running app had before it was taken away. */
static int isRunningApp(const struct PortUpdateEnv *env, const char *folder, const char *name, const char *app)
{
    char parent[PORT_UPDATE_PATH], own[PORT_UPDATE_PATH];

    if (env->bundle == NULL) {
        return 0;
    }
    if (strcmp(env->bundle, app) == 0 || sameEntry(env->bundle, app)) {
        return 1;
    }
    if (!portUpdateJoin(parent, sizeof(parent), env->bundle, "")) {
        return 0;
    }
    trimSeparators(parent);
    return cutToFolder(parent, own) != NULL && strcmp(own, name) == 0 && sameEntry(parent, folder);
}

/* FOLDER's resolved path in WHERE, and in HOST the folder that says whether apps
 * can be put there: itself, or for a missing one what it would be made in, with
 * no link left in its path, since a player's home may itself be one. 0 when there
 * is neither. */
static int findFolder(const char *folder, char where[PORT_UPDATE_PATH], char host[PORT_UPDATE_PATH])
{
    char path[PORT_UPDATE_PATH], name[PORT_UPDATE_PATH];
    struct stat there;

    if (!portUpdateJoin(path, sizeof(path), folder, "")) {
        return 0;
    }
    trimSeparators(path);  /* lstat would follow a link through one */
    if (lstat(path, &there) == 0) {
        return resolved(where, PORT_UPDATE_PATH, path) && portUpdateJoin(host, PORT_UPDATE_PATH, where, "");
    }
    return errno == ENOENT && cutToFolder(path, name) != NULL && resolved(host, PORT_UPDATE_PATH, path) &&
           inFolder(where, PORT_UPDATE_PATH, host, name);
}

/* 1 when an app can be put in the folder HOST by a rename from Data/Updates/: it
 * can be written and is on that disk. */
static int takesApps(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, const char *host)
{
    struct stat there, data;

    return stat(host, &there) == 0 && S_ISDIR(there.st_mode) && access(host, W_OK | X_OK) == 0 &&
           (stat(paths->dir, &data) == 0 || stat(env->root, &data) == 0) &&  /* before the first run, the root says */
           there.st_dev == data.st_dev;
}

static void leaveAlone(const struct PortUpdateEnv *env, const char *app, const char *reason)
{
    char line[PORT_UPDATE_PATH + 256];

    if (env->note != NULL) {
        snprintf(line, sizeof(line), "left alone: %s (%s)", app, reason);
        env->note(line);
    }
}

/* The rule for one folder; NONE sends the caller to the next. */
static int destIn(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths, const char *folder,
                  const char *name, long build, unsigned long long *id, char *app, size_t appsize)
{
    char where[PORT_UPDATE_PATH], host[PORT_UPDATE_PATH], reason[160] = "no signature check";
    struct stat there;

    if (!findFolder(folder, where, host) || !inFolder(app, appsize, where, name) ||
        isRunningApp(env, where, name, app) || !takesApps(env, paths, host)) {
        return PORT_UPDATE_DEST_NONE;
    }
    *id = 0;
    if (lstat(app, &there) != 0) {
        return errno == ENOENT ? PORT_UPDATE_DEST_EMPTY : PORT_UPDATE_DEST_NONE;
    }
    if (!S_ISDIR(there.st_mode)) {
        leaveAlone(env, app, "not a real folder");
        return PORT_UPDATE_DEST_NONE;
    }
    /* A disk that ignores case may have another spelling of its name, which an
     * exchange keeps. */
    if (!resolved(app, appsize, app)) {
        return PORT_UPDATE_DEST_NONE;
    }
    /* Before the check and the build: an app swapped in during them is then not
     * taken for the one they were asked about. */
    *id = portUpdateIdOf(app);
    if (env->verify == NULL || !env->verify(app, reason, sizeof(reason))) {
        leaveAlone(env, app, reason);
        return PORT_UPDATE_DEST_NONE;
    }
    if (env->move->build_of(app) >= build) {
        return PORT_UPDATE_DEST_START;
    }
    /* A move to another folder rewrites the app's "..", so it must be writable. */
    return access(app, W_OK) == 0 ? PORT_UPDATE_DEST_REPLACE : PORT_UPDATE_DEST_NONE;
}

int portUpdateMoveDest(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                       const char *name, long build, int from, int *at, unsigned long long *id, char *app,
                       size_t appsize)
{
    int i;

    for (i = 0; env->move->folders[i] != NULL; i++) {
        const int dest = i < from ? PORT_UPDATE_DEST_NONE :
                         destIn(env, paths, env->move->folders[i], name, build, id, app, appsize);

        if (dest != PORT_UPDATE_DEST_NONE) {
            *at = i;
            return dest;
        }
    }
    return PORT_UPDATE_DEST_NONE;
}

/* ---- the move ------------------------------------------------------------- */

/* The release's folder with the staged app, which nothing uses. Whatever else
 * is in it stays. */
static void dropStaged(const struct PortUpdatePaths *paths, const char *tagdir)
{
    char staged[PORT_UPDATE_PATH];

    if (portUpdateJoin(staged, sizeof(staged), tagdir, "staged")) {
        portUpdateRemoveTree(paths->dir, staged);  /* what is left, the next staging clears */
    }
    portUpdateRemoveDir(tagdir);
}

int portUpdateMovePlace(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                        struct PortUpdateState *state, const char *staged, const char *tagdir,
                        const char *tag, long build, char *msg, size_t msgsize)
{
    const char *name = strrchr(staged, '/') != NULL ? strrchr(staged, '/') + 1 : staged;
    /* A rename keeps it, so it names the very app whose signature was checked. */
    const unsigned long long id = portUpdateIdOf(staged);
    unsigned long long there = 0;
    char app[PORT_UPDATE_PATH];
    int from = 0, at = 0, dest;

    snprintf(msg, msgsize, "no folder can take the app");
    while ((dest = portUpdateMoveDest(env, paths, name, build, from, &at, &there, app,
                                      sizeof(app))) != PORT_UPDATE_DEST_NONE) {
        char folder[PORT_UPDATE_PATH], own[PORT_UPDATE_PATH];
        int refused = 0;

        from = at + 1;
        if (dest == PORT_UPDATE_DEST_START) {
            dropStaged(paths, tagdir);
            alreadyThere(env, state, app, there, msg, msgsize);
            return 1;
        }
        snprintf(folder, sizeof(folder), "%s", app);
        cutToFolder(folder, own);  /* the rule's own spelling of it */
        if (!portUpdateExists(folder) && !portUpdateMakeDir(folder)) {
            snprintf(msg, msgsize, "cannot make %s: %s", folder, strerror(errno));
            continue;
        }
        if (portUpdatePlaceBundle(env, paths, app, staged, tagdir, tag, build, &refused, msg, msgsize)) {
            snprintf(msg, msgsize, "placed build %ld at %s", build, app);
            recordMove(env, state, app, id);
            return 1;
        }
        if (!refused) {
            return 0;  /* the journal may still be live: nothing else may be placed or removed */
        }
    }
    dropStaged(paths, tagdir);
    return 0;  /* MSG has the last folder's refusal, if one refused */
}

#endif
