/* The in-game updater's check and download (port_update.h). The unpacking
 * and install are port_update_install.c; the
 * swap and its journal are port_update_swap.c; the process glue (paths,
 * restart, the startup hook) is port_update_startup.c. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_update.h"
#include "port_update_bundle.h"
#include "port_update_files.h"
#include "port_update_move.h"

/* Shared with port_update_install.c, under a name that is safe to link. */
#define say portUpdateSay

#define SMALL_LIMIT (64u * 1024u)

void say(char *msg, size_t size, const char *what, const char *detail)
{
    if (size > 0) {
        snprintf(msg, size, "%s%s%s", what, detail != NULL ? ": " : "", detail != NULL ? detail : "");
    }
}

/* ---- fetching ----------------------------------------------------------- */

struct Buffer {
    char data[SMALL_LIMIT + 1];
    size_t used;
};

static int intoBuffer(void *user, const unsigned char *data, size_t size)
{
    struct Buffer *buffer = (struct Buffer *) user;

    if (size > SMALL_LIMIT - buffer->used) {
        return 0;
    }
    memcpy(buffer->data + buffer->used, data, size);
    buffer->used += size;
    buffer->data[buffer->used] = '\0';
    return 1;
}

static int fetchSmall(const struct PortUpdateEnv *env, const char *url, struct Buffer *buffer, char *msg,
                      size_t msgsize)
{
    char reason[96] = "";

    buffer->used = 0;
    buffer->data[0] = '\0';
    if (!env->http(url, 0, intoBuffer, buffer, reason, sizeof(reason))) {
        say(msg, msgsize, reason[0] != '\0' ? reason : "download failed", url);
        return 0;
    }
    return 1;
}

static void report(const struct PortUpdateEnv *env, int phase, long build, long long bytes)
{
    if (env->progress != NULL) {
        env->progress(env->user, phase, build, bytes);
    }
}

static int cancelled(const struct PortUpdateEnv *env)
{
    return env->cancelled != NULL && env->cancelled(env->user);
}

struct FileSink {
    FILE *f;
    struct PortSha256 sha;
    size_t written;
    const struct PortUpdateEnv *env;
    long build;
};

static int intoFile(void *user, const unsigned char *data, size_t size)
{
    struct FileSink *sink = (struct FileSink *) user;

    if (cancelled(sink->env) || size > PACKAGE_LIMIT - sink->written || fwrite(data, 1, size, sink->f) != size) {
        return 0;
    }
    portSha256Add(&sink->sha, data, size);
    sink->written += size;
    report(sink->env, PORT_UPDATE_PHASE_DOWNLOADING, sink->build, (long long) sink->written);
    return 1;
}

/* Streams url to path and checks it against hex. */
static int fetchPackage(const struct PortUpdateEnv *env, long build, const char *url, const char *path,
                        const char *hex, char *msg, size_t msgsize)
{
    struct FileSink sink;
    char reason[96] = "", actual[65];
    int ok;

    if (!portUpdateMakeParents(path) || (sink.f = fopen(path, "wb")) == NULL) {
        say(msg, msgsize, "cannot write", path);
        return 0;
    }
    portSha256Init(&sink.sha);
    sink.written = 0;
    sink.env = env;
    sink.build = build;
    report(env, PORT_UPDATE_PHASE_DOWNLOADING, build, 0);
    ok = env->http(url, 1, intoFile, &sink, reason, sizeof(reason));
    ok = fclose(sink.f) == 0 && ok;
    if (!ok) {
        portUpdateRemove(path);
        say(msg, msgsize, reason[0] != '\0' ? reason : "download failed", url);
        return 0;
    }
    portSha256Hex(&sink.sha, actual);
    if (strcmp(actual, hex) != 0) {
        portUpdateRemove(path);
        say(msg, msgsize, "checksum mismatch", url);
        return 0;
    }
    return 1;
}

/* ---- the run ------------------------------------------------------------ */

static int finish(struct Run *run, int result, char *msg)
{
    run->state.outcome = result;
    snprintf(run->state.result, sizeof(run->state.result), "%s", msg);
    errno = 0;
    if (!portUpdateStateWrite(run->paths.state, &run->state) && run->env->note != NULL) {
        char line[256];

        /* The run did what it did; only the record of it is lost. */
        snprintf(line, sizeof(line), "could not write the update state: %s",
                 errno != 0 ? strerror(errno) : "it is too long");
        run->env->note(line);
    }
    portUpdateUnlock();
    return result;
}

static const struct PortUpdateFlavor *installedFlavor(const struct PortUpdateEnv *env)
{
    char path[PORT_UPDATE_PATH];
    size_t size;
    char *text;
    const struct PortUpdateFlavor *flavor;

    /* A bundle's package.txt is inside its signature, not beside the executable. */
    if (env->bundle != NULL) {
        if (snprintf(path, sizeof(path), "%s/Contents/Resources/package.txt", env->bundle) >= (int) sizeof(path)) {
            return NULL;
        }
    } else if (!portUpdateJoin(path, sizeof(path), env->exe_dir, "package.txt")) {
        return NULL;
    }
    text = portUpdateReadFile(path, 4096, &size);
    flavor = portUpdateFlavorFromPackage(text);
    free(text);
    /* An app is the bundle kind, and nothing else is. */
    if (flavor != NULL && (flavor->kind == PORT_UPDATE_KIND_BUNDLE) != (env->bundle != NULL)) {
        return NULL;
    }
    return flavor;
}

enum Found { FOUND_FAILED = -1, FOUND_NONE = 0, FOUND_NEWER = 1 };

/* Looks for a newer build: FOUND_NEWER with run->release and run->assetHex
 * when there is one. */
static int findRelease(struct Run *run, char *msg, size_t msgsize)
{
    static struct Buffer buffer;
    char url[PORT_UPDATE_PATH], number[24];

    snprintf(url, sizeof(url), "%s/latest/download/%s", run->env->downloads_url, run->flavor->build_info);
    if (!fetchSmall(run->env, url, &buffer, msg, msgsize)) {
        return FOUND_FAILED;
    }
    if (!portUpdateParseBuildInfo(buffer.data, run->env->downloads_url, &run->release)) {
        say(msg, msgsize, "unreadable build info", url);
        return FOUND_FAILED;
    }
    run->state.newest = run->release.build;
    snprintf(run->state.newest_tag, sizeof(run->state.newest_tag), "%s", run->release.tag);
    snprintf(number, sizeof(number), "%ld", run->release.build);
    if (!run->release.ci || run->release.dirty) {
        say(msg, msgsize, "the latest release is not a clean CI build", number);
        return FOUND_FAILED;
    }
    if (run->release.build <= run->env->build) {
        say(msg, msgsize, "up to date, the latest release is build", number);
        return FOUND_NONE;
    }
    if (run->release.build == run->state.bad_build) {
        say(msg, msgsize, "skipping the rolled-back build", number);
        return FOUND_NONE;
    }
    snprintf(url, sizeof(url), "%s/download/%s/%s", run->env->downloads_url, run->release.tag, run->flavor->sums);
    if (!fetchSmall(run->env, url, &buffer, msg, msgsize)) {
        return FOUND_FAILED;
    }
    if (!portUpdateSumsLookup(buffer.data, run->flavor->asset, run->assetHex)) {
        say(msg, msgsize, "the release's checksums do not name", run->flavor->asset);
        return FOUND_FAILED;
    }
    return FOUND_NEWER;
}

/* Clears the way for a bundle's install before its download: 1, or 0 with the
 * run's RESULT. */
static int bundleMayInstall(struct Run *run, int *result, char *msg, size_t msgsize)
{
    struct PortUpdateState now;
    char number[24];
    const int ready = portUpdateBundleReady(run->env, &run->paths, run->release.build, msg, msgsize);

    *result = ready == PORT_UPDATE_BUNDLE_BLOCKED ? PORT_UPDATE_BLOCKED : PORT_UPDATE_FAILED;
    /* It may just have completed another copy's rollback of this very build, and
     * forgotten the move that placed it; this run's end writes the state whole. */
    portUpdateStateRead(run->paths.state, &now);
    run->state.bad_build = now.bad_build;
    snprintf(run->state.moved_to, sizeof(run->state.moved_to), "%s", now.moved_to);
    snprintf(run->state.moved_from, sizeof(run->state.moved_from), "%s", now.moved_from);
    if (ready != 1) {
        return 0;
    }
    if (run->release.build != now.bad_build) {
        return 1;
    }
    *result = PORT_UPDATE_UP_TO_DATE;
    snprintf(number, sizeof(number), "%ld", now.bad_build);
    say(msg, msgsize, "skipping the rolled-back build", number);
    return 0;
}

/* The reasons a copy can never update itself; fills run's flavor and paths. */
static int eligible(struct Run *run, char *msg, size_t msgsize)
{
    const struct PortUpdateEnv *env = run->env;

    run->flavor = installedFlavor(env);
    if (!env->ci || env->http == NULL || run->flavor == NULL || !portUpdatePaths(env, &run->paths)) {
        say(msg, msgsize, !env->ci ? "a local build never updates" : run->flavor == NULL ?
            "this copy has no package.txt" : "no HTTPS transport", NULL);
        return 0;
    }
    if (run->flavor->kind == PORT_UPDATE_KIND_APPIMAGE && env->appimage == NULL) {
        say(msg, msgsize, "an AppImage build without $APPIMAGE", NULL);
        return 0;
    }
    if (run->flavor->kind == PORT_UPDATE_KIND_BUNDLE && env->verify == NULL) {
        say(msg, msgsize, "no signature check", NULL);
        return 0;
    }
    return 1;
}

int portUpdateEligible(const struct PortUpdateEnv *env, char *msg, size_t msgsize)
{
    struct Run run;

    memset(&run, 0, sizeof(run));
    run.env = env;
    say(msg, msgsize, "", NULL);
    return eligible(&run, msg, msgsize);
}

int portUpdateRun(const struct PortUpdateEnv *env, int force, char *msg, size_t msgsize)
{
    struct Run run;
    const char *target;
    int ok, found, result;

    memset(&run, 0, sizeof(run));
    run.env = env;
    if (env->move != NULL) {
        env->move->placed[0] = '\0';
        env->move->placed_id = 0;
    }
    if (!eligible(&run, msg, msgsize)) {
        return PORT_UPDATE_NOT_ELIGIBLE;
    }
    portUpdateStateRead(run.paths.state, &run.state);
    if (!force && !portUpdateCheckDue(env->now, run.state.last_check)) {
        say(msg, msgsize, "checked less than 12 hours ago", NULL);
        return PORT_UPDATE_NOT_DUE;
    }
    if (!portUpdateMakeParents(run.paths.lock) || !portUpdateLock(run.paths.lock)) {
        say(msg, msgsize, "another copy is updating", NULL);
        return PORT_UPDATE_FAILED;
    }
    run.lastCheck = run.state.last_check;
    run.state.last_check = env->now;
    report(env, PORT_UPDATE_PHASE_CHECKING, 0, 0);
    found = findRelease(&run, msg, msgsize);
    if (found != FOUND_NEWER) {
        return finish(&run, found == FOUND_NONE ? PORT_UPDATE_UP_TO_DATE : PORT_UPDATE_FAILED, msg);
    }
    if (env->check_only) {
        char number[24];
        snprintf(number, sizeof(number), "%ld", run.release.build);
        say(msg, msgsize, "a newer build is available", number);
        return finish(&run, PORT_UPDATE_AVAILABLE, msg);
    }
    target = run.flavor->kind == PORT_UPDATE_KIND_APPIMAGE ? env->appimage :
             run.flavor->kind == PORT_UPDATE_KIND_BUNDLE ? env->bundle : env->exe_dir;
    /* Never a bundle: the probe would write inside the signed app. */
    if (run.flavor->kind != PORT_UPDATE_KIND_APPIMAGE && run.flavor->kind != PORT_UPDATE_KIND_BUNDLE &&
        !portUpdateFolderWritable(target)) {
        say(msg, msgsize, "the game's folder is not writable", target);
        return finish(&run, PORT_UPDATE_FAILED, msg);
    }
    if (snprintf(run.tagDir, sizeof(run.tagDir), "%s%s/", run.paths.dir, run.release.tag) >=
            (int) sizeof(run.tagDir) ||
        snprintf(run.package, sizeof(run.package), "%s%s", run.flavor->kind == PORT_UPDATE_KIND_APPIMAGE ?
                 target : run.tagDir, run.flavor->kind == PORT_UPDATE_KIND_APPIMAGE ? ".download" :
                 run.flavor->asset) >= (int) sizeof(run.package)) {
        say(msg, msgsize, "path too long", run.release.tag);
        return finish(&run, PORT_UPDATE_FAILED, msg);
    }
    if (cancelled(env)) {
        say(msg, msgsize, "cancelled before the download", NULL);
        return finish(&run, PORT_UPDATE_CANCELLED, msg);
    }
    if (run.flavor->kind == PORT_UPDATE_KIND_BUNDLE && env->move != NULL &&
        !portUpdateMoveBegin(env, &run.paths, &run.state, run.flavor->folder, run.release.build, &result, msg,
                             msgsize)) {
        return finish(&run, result, msg);
    }
    if (run.flavor->kind == PORT_UPDATE_KIND_BUNDLE && !bundleMayInstall(&run, &result, msg, msgsize)) {
        return finish(&run, result, msg);
    }
    {
        char url[PORT_UPDATE_PATH];
        snprintf(url, sizeof(url), "%s/download/%s/%s", env->downloads_url, run.release.tag, run.flavor->asset);
        if (!fetchPackage(env, run.release.build, url, run.package, run.assetHex, msg, msgsize)) {
            portUpdateRemoveDir(run.tagDir);
            if (cancelled(env)) {
                say(msg, msgsize, "cancelled during the download", NULL);
                return finish(&run, PORT_UPDATE_CANCELLED, msg);
            }
            return finish(&run, PORT_UPDATE_FAILED, msg);
        }
    }
    if (cancelled(env)) {
        portUpdateRemove(run.package);
        portUpdateRemoveDir(run.tagDir);
        say(msg, msgsize, "cancelled before the install", NULL);
        return finish(&run, PORT_UPDATE_CANCELLED, msg);
    }
    /* From here the swap runs to its end or undoes itself; it is not
     * cancelled half way. */
    report(env, PORT_UPDATE_PHASE_INSTALLING, run.release.build, 0);
    if (run.flavor->kind == PORT_UPDATE_KIND_APPIMAGE) {
        ok = portUpdateMarkExecutable(run.package) &&
             portUpdateSwapFile(&run.paths, run.package, env->appimage, run.release.tag, run.release.build, msg,
                                msgsize);
        if (!ok) {
            portUpdateRemove(run.package);
        }
    } else if (run.flavor->kind == PORT_UPDATE_KIND_BUNDLE) {
        return finish(&run, portUpdateInstallBundle(&run, msg, msgsize), msg);
    } else {
        ok = portUpdateInstallPackage(&run, msg, msgsize);
    }
    return finish(&run, ok ? PORT_UPDATE_INSTALLED : PORT_UPDATE_FAILED, msg);
}
