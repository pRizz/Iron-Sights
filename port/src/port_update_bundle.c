/* The in-game updater's whole-app package, the Mac's (port_update_bundle.h):
 * removing a folder below Data/Updates/, and staging the app and asking
 * whether its signature may replace this install. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <dirent.h>
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"

#ifdef _WIN32

int portUpdateRemoveTree(const char *updates, const char *path)
{
    (void) updates;
    (void) path;
    return 0;
}

int portUpdateBundleStage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const struct PortUpdateFlavor *flavor, const unsigned char *tar,
                          size_t size, const char *tagdir, char *staged, size_t stagedsize,
                          char *msg, size_t msgsize)
{
    (void) env;
    (void) paths;
    (void) flavor;
    (void) tar;
    (void) size;
    (void) tagdir;
    (void) staged;
    (void) stagedsize;
    snprintf(msg, msgsize, "Windows has no app bundles");
    return 0;
}

#else

/* ---- removing a folder --------------------------------------------------- */

#define REMOVE_PASSES 16

static int removeAny(char *path, size_t length);

/* One pass over the folder in PATH (a PORT_UPDATE_PATH buffer holding LENGTH
 * characters, left as it was): how many entries went. */
static int removeEntries(char *path, size_t length)
{
    DIR *dir = opendir(path);
    struct dirent *entry;
    int count = 0;

    if (dir == NULL) {
        return 0;
    }
    while ((entry = readdir(dir)) != NULL) {
        const size_t room = PORT_UPDATE_PATH - length;
        int n;

        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        n = snprintf(path + length, room, "/%s", entry->d_name);
        if (n > 0 && (size_t) n < room && removeAny(path, length + (size_t) n)) {
            count++;
        }
        path[length] = '\0';
    }
    closedir(dir);
    return count;
}

/* Removes the file, link or folder in PATH; 1 when it is gone. */
static int removeAny(char *path, size_t length)
{
    struct stat st;
    int pass;

    /* lstat: a link, even one to a folder, is unlinked and never entered. */
    if (lstat(path, &st) != 0) {
        return errno == ENOENT;
    }
    if (!S_ISDIR(st.st_mode)) {
        return unlink(path) == 0;
    }
    /* readdir may skip entries when others are deleted under it, so a folder
     * still not empty gets another pass, up to a limit. */
    for (pass = 0; pass < REMOVE_PASSES; pass++) {
        const int removed = removeEntries(path, length);

        if (rmdir(path) == 0) {
            return 1;
        }
        if (removed == 0) {
            return 0;
        }
    }
    return 0;
}

int portUpdateRemoveTree(const char *updates, const char *path)
{
    const size_t root = strlen(updates);
    char target[PORT_UPDATE_PATH];
    size_t length, i;

    if (root == 0 || updates[root - 1] != '/' || !portUpdateStartsWith(path, updates) ||
        !portUpdateJoin(target, sizeof(target), path, "")) {
        return 0;
    }
    /* lstat follows a link whose path ends in a separator. */
    length = strlen(target);
    if (target[length - 1] == '/') {
        target[--length] = '\0';
    }
    if (length <= root || !portUpdatePathSafe(target + root)) {
        return 0;
    }
    /* A link between the updates folder and the target would lead outside. */
    for (i = root; i < length; i++) {
        struct stat st;

        if (target[i] != '/') {
            continue;
        }
        target[i] = '\0';
        if (lstat(target, &st) != 0) {
            return errno == ENOENT;
        }
        if (!S_ISDIR(st.st_mode)) {
            return 0;
        }
        target[i] = '/';
    }
    return removeAny(target, length);
}

/* ---- staging ------------------------------------------------------------- */

#define CONTENTS "Contents/"
#define RESOURCES "Resources/"

struct BundleStage {
    const char *folder;  /* the archive's one folder, "Iron Sights.app" */
    const char *dir;     /* staged/, ends in a separator */
    char *msg;
    size_t msgsize;
    int refused;         /* msg says why */
};

/* 1 when TEXT begins with PREFIX, whatever the case of its ASCII letters. */
static int startsWithAnyCase(const char *text, const char *prefix)
{
    for (; *prefix != '\0'; text++, prefix++) {
        const char a = *text >= 'A' && *text <= 'Z' ? (char) (*text + 32) : *text;
        const char b = *prefix >= 'A' && *prefix <= 'Z' ? (char) (*prefix + 32) : *prefix;

        if (a != b) {
            return 0;
        }
    }
    return 1;
}

/* 1 when TEXT holds only ASCII. */
static int isAscii(const char *text)
{
    for (; *text != '\0'; text++) {
        if ((unsigned char) *text >= 0x80) {
            return 0;
        }
    }
    return 1;
}

/* 1 when the archive's NAME is a file the app may hold: under FOLDER/Contents/,
 * and in its Resources, where the player's paths would be, a package's path. */
static int entryAllowed(const char *folder, const char *name)
{
    const size_t n = strlen(folder);
    const char *own;

    /* The Mac's disk folds case past ASCII (U+017F is an s there), which the
     * comparison below does not; the app has no such name. */
    if (!isAscii(name)) {
        return 0;
    }
    if (!portUpdatePathSafe(name) || !portUpdateStartsWith(name, folder) || name[n] != '/') {
        return 0;
    }
    own = name + n + 1;
    if (!portUpdateStartsWith(own, CONTENTS)) {
        return 0;
    }
    own += strlen(CONTENTS);
    /* The Mac's disk ignores case, so resources/ is Resources/. */
    return !startsWithAnyCase(own, RESOURCES) || portUpdatePackagePath(own + strlen(RESOURCES));
}

static int writeEntry(void *user, const char *name, const unsigned char *data, size_t size, int executable)
{
    struct BundleStage *stage = (struct BundleStage *) user;
    char path[PORT_UPDATE_PATH];

    if (!entryAllowed(stage->folder, name)) {
        snprintf(stage->msg, stage->msgsize, "unsafe path %s", name);
        stage->refused = 1;
        return 0;
    }
    /* staged/ began empty, so a file already there came from this archive. */
    if (portUpdateJoin(path, sizeof(path), stage->dir, name) && portUpdateExists(path)) {
        snprintf(stage->msg, stage->msgsize, "repeated entry %s", name);
        stage->refused = 1;
        return 0;
    }
    if (!portUpdateJoin(path, sizeof(path), stage->dir, name) || !portUpdateMakeParents(path) ||
        !portUpdateWriteFile(path, data, size) || (executable && !portUpdateMarkExecutable(path))) {
        snprintf(stage->msg, stage->msgsize, "cannot write %s%s", stage->dir, name);
        stage->refused = 1;
        return 0;
    }
    return 1;
}

/* The flavor the staged app's own package.txt names: read back from the disk,
 * so that it is the file an install would keep. */
static const struct PortUpdateFlavor *stagedFlavor(const char *app)
{
    const struct PortUpdateFlavor *flavor;
    char path[PORT_UPDATE_PATH];
    char *text;
    size_t size;

    if (!portUpdateJoin(path, sizeof(path), app, "/" CONTENTS RESOURCES "package.txt")) {
        return NULL;
    }
    text = portUpdateReadFile(path, 4096, &size);
    flavor = portUpdateFlavorFromPackage(text);
    free(text);
    return flavor;
}

/* Fills the emptied stage->dir and checks the app at APP; 0 with msg. */
static int stageApp(const struct PortUpdateEnv *env, const struct PortUpdateFlavor *flavor,
                    const unsigned char *tar, size_t size, struct BundleStage *stage, const char *app)
{
    char err[160] = "", reason[160] = "";

    if (!portUpdateTarEach(tar, size, writeEntry, stage, err, sizeof(err))) {
        if (!stage->refused) {
            snprintf(stage->msg, stage->msgsize, "cannot unpack: %s", err);
        }
        return 0;
    }
    if (stagedFlavor(app) != flavor) {
        snprintf(stage->msg, stage->msgsize, "the package is not a %s", flavor->name);
        return 0;
    }
    if (env->verify == NULL) {
        snprintf(stage->msg, stage->msgsize, "no signature check");
        return 0;
    }
    if (!env->verify(app, reason, sizeof(reason))) {
        snprintf(stage->msg, stage->msgsize, "the new app's signature was refused: %s", reason);
        return 0;
    }
    return 1;
}

int portUpdateBundleStage(const struct PortUpdateEnv *env, const struct PortUpdatePaths *paths,
                          const struct PortUpdateFlavor *flavor, const unsigned char *tar,
                          size_t size, const char *tagdir, char *staged, size_t stagedsize,
                          char *msg, size_t msgsize)
{
    char dir[PORT_UPDATE_PATH];
    struct BundleStage stage = { flavor->folder, dir, msg, msgsize, 0 };

    if (!portUpdateJoin(dir, sizeof(dir), tagdir, "staged/") ||
        !portUpdateJoin(staged, stagedsize, dir, flavor->folder)) {
        snprintf(msg, msgsize, "path too long: %s", tagdir);
        return 0;
    }
    if (!portUpdateRemoveTree(paths->dir, dir)) {
        snprintf(msg, msgsize, "cannot clear %s", dir);
        return 0;
    }
    if (!stageApp(env, flavor, tar, size, &stage, staged)) {
        if (!portUpdateRemoveTree(paths->dir, dir)) {
            const size_t used = strlen(msg);

            snprintf(msg + used, msgsize - used, "; cannot clear %s", dir);
        }
        return 0;
    }
    return 1;
}

#endif
