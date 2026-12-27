/* The in-game updater's unpacking and install of a downloaded package
 * (port_update.h): a folder's files staged and handed to the swap, or the
 * Mac's whole app. The check and download that run first are port_update.c. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_update.h"
#include "port_update_bundle.h"
#include "port_update_files.h"
#include "port_update_move.h"

/* port_update.c's, under a name that is safe to link. */
#define say portUpdateSay

/* ---- staging ------------------------------------------------------------ */

struct Stage {
    const struct PortUpdateFlavor *flavor;
    const char *dir;      /* staged/, ends in a separator */
    char *sums;           /* the new package's SHA256SUMS.txt */
    char *package;        /* its package.txt */
    int listed;           /* files written that SHA256SUMS.txt lists */
    char error[160];
};

/* NAME without the flavor's folder; NULL when it lies outside it. */
static const char *inFolder(const struct PortUpdateFlavor *flavor, const char *name)
{
    const size_t n = strlen(flavor->folder);

    if (n == 0) {
        return name;
    }
    return portUpdateStartsWith(name, flavor->folder) && name[n] == '/' ? name + n + 1 : NULL;
}

static char *copyText(const unsigned char *data, size_t size)
{
    char *text = malloc(size + 1);

    if (text != NULL) {
        memcpy(text, data, size);
        text[size] = '\0';
    }
    return text;
}

static int collectLists(void *user, const char *name, const unsigned char *data, size_t size, int executable)
{
    struct Stage *stage = (struct Stage *) user;
    const char *own = inFolder(stage->flavor, name);

    (void) executable;
    if (own != NULL && strcmp(own, "SHA256SUMS.txt") == 0 && stage->sums == NULL) {
        stage->sums = copyText(data, size);
    } else if (own != NULL && strcmp(own, "package.txt") == 0 && stage->package == NULL) {
        stage->package = copyText(data, size);
    }
    return 1;
}

static int writeStaged(void *user, const char *name, const unsigned char *data, size_t size, int executable)
{
    struct Stage *stage = (struct Stage *) user;
    const char *own = inFolder(stage->flavor, name);
    char path[PORT_UPDATE_PATH], listed[65], actual[65];

    if (own == NULL || !portUpdatePackagePath(own)) {
        snprintf(stage->error, sizeof(stage->error), "unsafe path %s", name);
        return 0;
    }
    if (strcmp(own, "SHA256SUMS.txt") != 0) {
        if (!portUpdateSumsLookup(stage->sums, own, listed)) {
            snprintf(stage->error, sizeof(stage->error), "%s is not in SHA256SUMS.txt", own);
            return 0;
        }
        portSha256Of(data, size, actual);
        if (strcmp(actual, listed) != 0) {
            snprintf(stage->error, sizeof(stage->error), "%s does not match SHA256SUMS.txt", own);
            return 0;
        }
        stage->listed++;
    }
    if (!portUpdateJoin(path, sizeof(path), stage->dir, own) || !portUpdateMakeParents(path) ||
        !portUpdateWriteFile(path, data, size) || (executable && !portUpdateMarkExecutable(path))) {
        snprintf(stage->error, sizeof(stage->error), "cannot write %.140s", path);
        return 0;
    }
    return 1;
}

static int eachEntry(const struct PortUpdateFlavor *flavor, const unsigned char *data, size_t size,
                     PortUpdateEntryFn fn, void *user, char *err, size_t errsize)
{
    if (flavor->kind == PORT_UPDATE_KIND_ZIP) {
        return portUpdateZipEach(data, size, fn, user, err, errsize);
    }
    return portUpdateTarEach(data, size, fn, user, err, errsize);
}

/* The archive at path, a tarball's gunzipped; NULL with err. free() it. */
static unsigned char *readArchive(const struct PortUpdateFlavor *flavor, const char *path, size_t *size,
                                  char *err, size_t errsize)
{
    size_t fileSize;
    unsigned char *file = portUpdateReadFile(path, PACKAGE_LIMIT, &fileSize), *tar = NULL;

    if (file == NULL || flavor->kind == PORT_UPDATE_KIND_ZIP) {
        *size = fileSize;
        return file;
    }
    if (!portUpdateGunzip(file, fileSize, &tar, size, err, errsize)) {
        tar = NULL;
    }
    free(file);
    return tar;
}

/* The package at path, unpacked into stage->dir after both lists are read. */
static int unpack(struct Stage *stage, const char *path, char *msg, size_t msgsize)
{
    size_t size;
    char err[160] = "";
    unsigned char *entries = readArchive(stage->flavor, path, &size, err, sizeof(err));
    int ok = entries != NULL;

    ok = ok && eachEntry(stage->flavor, entries, size, collectLists, stage, err, sizeof(err));
    if (ok && (stage->sums == NULL || portUpdateFlavorFromPackage(stage->package) != stage->flavor)) {
        snprintf(err, sizeof(err), "the package is not a %s with SHA256SUMS.txt", stage->flavor->name);
        ok = 0;
    }
    ok = ok && eachEntry(stage->flavor, entries, size, writeStaged, stage, err, sizeof(err));
    if (ok && stage->listed != portUpdateSumsEach(stage->sums, NULL, NULL)) {
        snprintf(err, sizeof(err), "the package lacks files its SHA256SUMS.txt lists");
        ok = 0;
    }
    free(entries);
    if (!ok) {
        say(msg, msgsize, "cannot unpack", stage->error[0] != '\0' ? stage->error : err);
    }
    return ok;
}

/* Each listed file staging may have left (a swap renames them away; a failure
 * leaves them), then its folders, deepest first. A folder that another
 * listed file still needs fails to go now and goes with that file's turn. */
static int clearStaged(void *user, const char *name, const char *hex)
{
    const char *staged = user;
    char path[PORT_UPDATE_PATH];
    size_t end;

    (void) hex;
    if (!portUpdatePathSafe(name) || !portUpdateJoin(path, sizeof(path), staged, name)) {
        return 1;
    }
    portUpdateRemove(path);
    for (end = strlen(path); end > strlen(staged); end--) {
        if (path[end] == '/') {
            path[end] = '\0';
            portUpdateRemoveDir(path);
        }
    }
    return 1;
}

/* Removes what staging left once the files are swapped in or abandoned. */
static void dropStaging(struct Run *run, const char *staged, const char *sums)
{
    char path[PORT_UPDATE_PATH];

    portUpdateRemove(run->package);
    if (sums != NULL) {
        portUpdateSumsEach(sums, clearStaged, (void *) staged);
    }
    if (portUpdateJoin(path, sizeof(path), staged, "SHA256SUMS.txt")) {
        portUpdateRemove(path);
    }
    portUpdateRemoveDir(staged);
    portUpdateRemoveDir(run->tagDir);
}

int portUpdateInstallPackage(struct Run *run, char *msg, size_t msgsize)
{
    struct Stage stage;
    char staged[PORT_UPDATE_PATH], oldSumsPath[PORT_UPDATE_PATH];
    char *oldSums;
    size_t size;
    int ok;

    memset(&stage, 0, sizeof(stage));
    stage.flavor = run->flavor;
    if (!portUpdateJoin(staged, sizeof(staged), run->tagDir, "staged/") ||
        !portUpdateJoin(oldSumsPath, sizeof(oldSumsPath), run->env->exe_dir, "SHA256SUMS.txt")) {
        say(msg, msgsize, "path too long", run->tagDir);
        return 0;
    }
    stage.dir = staged;
    ok = unpack(&stage, run->package, msg, msgsize);
    oldSums = portUpdateReadFile(oldSumsPath, 1u << 20, &size);
    ok = ok && portUpdateSwapPackage(run->env, &run->paths, staged, stage.sums, oldSums, run->release.tag,
                                     run->release.build, msg, msgsize);
    dropStaging(run, staged, stage.sums);
    free(oldSums);
    free(stage.sums);
    free(stage.package);
    return ok;
}

/* The whole app: staged, its signature asked for, and swapped or moved. Returns
 * the run's enum PortUpdateResult. */
int portUpdateInstallBundle(struct Run *run, char *msg, size_t msgsize)
{
    const struct PortUpdateEnv *env = run->env;
    struct PortUpdateState written;
    char app[PORT_UPDATE_PATH], err[160] = "";
    size_t size;
    int ok = 0;
    unsigned char *tar = readArchive(run->flavor, run->package, &size, err, sizeof(err));

    portUpdateRemove(run->package);
    if (tar == NULL) {
        say(msg, msgsize, "cannot unpack", err);
    } else {
        ok = portUpdateBundleStage(env, &run->paths, run->flavor, tar, size, run->tagDir, app, sizeof(app), msg,
                                   msgsize);
    }
    free(tar);
    if (!ok) {
        portUpdateRemoveDir(run->tagDir);
        return PORT_UPDATE_FAILED;
    }
    if (env->may_swap != NULL && !env->may_swap(env->user)) {
        char staged[PORT_UPDATE_PATH];

        if (portUpdateJoin(staged, sizeof(staged), run->tagDir, "staged")) {
            portUpdateRemoveTree(run->paths.dir, staged);  /* what is left, the next staging clears */
        }
        portUpdateRemoveDir(run->tagDir);
        run->state.last_check = run->lastCheck;  /* so the next launch does not wait */
        snprintf(msg, msgsize, "build %ld waits for the next launch", run->release.build);
        return PORT_UPDATE_AVAILABLE;
    }
    if (env->move != NULL) {  /* the running app stays as it is, its mark too */
        return portUpdateMovePlace(env, &run->paths, &run->state, app, run->tagDir, run->release.tag,
                                   run->release.build, msg, msgsize) ? PORT_UPDATE_INSTALLED : PORT_UPDATE_FAILED;
    }
    ok = portUpdateSwapBundle(env, &run->paths, app, run->tagDir, run->release.tag, run->release.build, msg,
                              msgsize);
    /* The swap marks a copy the system refuses, or clears the mark and what a
     * move recorded. */
    portUpdateStateRead(run->paths.state, &written);
    snprintf(run->state.no_swap, sizeof(run->state.no_swap), "%s", written.no_swap);
    run->state.no_swap_id = written.no_swap_id;
    snprintf(run->state.moved_to, sizeof(run->state.moved_to), "%s", written.moved_to);
    snprintf(run->state.moved_from, sizeof(run->state.moved_from), "%s", written.moved_from);
    return ok ? PORT_UPDATE_INSTALLED : PORT_UPDATE_FAILED;
}
