/* The player's folder on macOS (MAC-003): where a bundled game keeps its
 * settings, saves and logs. An app bundle is signed and may sit in a folder
 * the player cannot write, so its data goes in
 * ~/Library/Application Support/Iron Sights, which the game makes itself:
 * a bundle has no launcher script to make it, as the AppImage's AppRun does,
 * nor to copy the package's default files into it on the first run.
 * The weapon icon worker's tie to its game, and a hidden run's way out of
 * the Dock, are here too (Task 6), and where the crash reporter's SDK is
 * (MAC-005). Plain C, libSystem and CoreFoundation
 * only, so the headless build compiles it too.
 * scripts/port/test_macos_host.sh tests it. */
#include "port_macos.h"

#include <CoreFoundation/CoreFoundation.h>
#include <dispatch/dispatch.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/syslimits.h>
#include <sysdir.h>

#define BUNDLE_TAIL "/Contents/MacOS/"
#define RESOURCES "Contents/Resources/"
#define FOLDER_NAME "/Iron Sights/"
#define SENTRY_LIBRARY "libsentry.dylib"

#ifdef GE_TVOS
/* TV-003 Task 1: a tvOS app is a flat bundle, <x>.app/<name>, which keeps its
 * files beside the executable. */
size_t portMacBundleResources(const char *exePath, char *out, size_t size)
{
    const char *name = strrchr(exePath, '/');
    size_t folder;

    if (name == NULL || name[1] == '\0')
    {
        return 0;
    }
    folder = (size_t) (name - exePath) + 1;
    if (folder < sizeof(".app/") || memcmp(name - 4, ".app", 4) != 0 || folder >= size)
    {
        return 0;
    }
    memcpy(out, exePath, folder);
    out[folder] = '\0';
    return folder;
}
#else
size_t portMacBundleResources(const char *exePath, char *out, size_t size)
{
    const char *name = strrchr(exePath, '/');
    const size_t tail = sizeof(BUNDLE_TAIL) - 1;
    size_t app;
    size_t length;

    if (name == NULL || (size_t) (name - exePath) + 1 < tail + 4 || name[1] == '\0')
    {
        return 0;
    }
    /* app: the length of "<x>.app", which must end where "/Contents/MacOS/" starts */
    app = (size_t) (name - exePath) + 1 - tail;
    if (memcmp(exePath + app, BUNDLE_TAIL, tail) != 0 || memcmp(exePath + app - 4, ".app", 4) != 0)
    {
        return 0;
    }
    length = app + 1 + sizeof(RESOURCES) - 1;
    if (length >= size)
    {
        return 0;
    }
    memcpy(out, exePath, app + 1);
    memcpy(out + app + 1, RESOURCES, sizeof(RESOURCES));
    return length;
}
#endif

size_t portMacSentryLibrary(const char *exePath, char *out, size_t size)
{
    static const char frameworks[] = "Frameworks/" SENTRY_LIBRARY;
    char resources[PATH_MAX];
    const char *name = strrchr(exePath, '/');
    const char *tail = SENTRY_LIBRARY;
    size_t folder;
    size_t length;

    if (name == NULL)
    {
        return 0;
    }
    folder = (size_t) (name - exePath) + 1;
    /* A bundle keeps its libraries in Contents/Frameworks, beside Resources:
     * the folder is then <x>.app/Contents/. */
#ifdef GE_TVOS
    /* a tvOS app has no Contents/Frameworks: the folder is the bundle */
    (void) resources;
    length = 0;
#else
    length = portMacBundleResources(exePath, resources, sizeof(resources));
#endif
    if (length != 0)
    {
        folder = length - (sizeof(RESOURCES) - 1) + sizeof("Contents/") - 1;
        tail = frameworks;
    }
    if (folder + strlen(tail) >= size)
    {
        return 0;
    }
    memcpy(out, exePath, folder);
    memcpy(out + folder, tail, strlen(tail) + 1);
    return folder + strlen(tail);
}

int portMacRootRefused(int bundled, int rootGiven, int named, int made)
{
    return bundled && !rootGiven && !(named && made);
}

size_t portMacPlayerFolder(const char *home, char *out, size_t size)
{
    char support[PATH_MAX];
    size_t homeLength;
    size_t middleLength;
    size_t length;
    sysdir_search_path_enumeration_state state;

    if (home == NULL || home[0] != '/')
    {
        return 0;
    }
    /* The system gives the user's folder as "~/Library/Application Support";
     * on tvOS "~/Library/Caches", the one folder an app may write there
     * (TV-003 Task 1: tvOS may empty it, so port_tvos_store.m keeps the saves). */
#ifdef GE_TVOS
    state = sysdir_start_search_path_enumeration(SYSDIR_DIRECTORY_CACHES, SYSDIR_DOMAIN_MASK_USER);
#else
    state = sysdir_start_search_path_enumeration(SYSDIR_DIRECTORY_APPLICATION_SUPPORT,
                                                 SYSDIR_DOMAIN_MASK_USER);
#endif
    if (sysdir_get_next_search_path_enumeration(state, support) == 0 || support[0] != '~' ||
        support[1] != '/')
    {
        return 0;
    }
    homeLength = strlen(home);
    while (homeLength > 1 && home[homeLength - 1] == '/')
    {
        homeLength--;
    }
    middleLength = strlen(support + 1);
    length = homeLength + middleLength + sizeof(FOLDER_NAME) - 1;
    if (length >= size)
    {
        return 0;
    }
    memcpy(out, home, homeLength);
    memcpy(out + homeLength, support + 1, middleLength);
    memcpy(out + homeLength + middleLength, FOLDER_NAME, sizeof(FOLDER_NAME));
    return length;
}

/* mkdir, taking a folder that is already there as done. */
static int makeOneFolder(const char *path)
{
    struct stat info;

    if (mkdir(path, 0755) == 0)
    {
        return 0;
    }
    if (errno != EEXIST)
    {
        return errno;
    }
    if (stat(path, &info) != 0)
    {
        return errno;
    }
    return S_ISDIR(info.st_mode) ? 0 : ENOTDIR;
}

int portMacMakeFolders(const char *path)
{
    char partial[PATH_MAX];
    size_t length = strlen(path);
    size_t i;
    int result;

    if (length == 0)
    {
        return ENOENT;
    }
    if (length >= sizeof(partial))
    {
        return ENAMETOOLONG;
    }
    memcpy(partial, path, length + 1);
    /* Each parent in turn, from the first that is not the root folder. */
    for (i = 1; i < length; i++)
    {
        if (partial[i] != '/')
        {
            continue;
        }
        partial[i] = '\0';
        result = makeOneFolder(partial);
        partial[i] = '/';
        if (result != 0)
        {
            return result;
        }
    }
    return makeOneFolder(partial);
}

/* The files a bundle carries for a first run, kept in scripts/port/linux/
 * AppRun's order and by its rule: the controller files are copied only when
 * missing, as a player may edit them; the ini help and the shader list are
 * the package's own, so an update's copy replaces the old one. On an Apple
 * TV no player reaches the root, so the controller files are the package's
 * too, and a new layout reaches an installed game (TV-004 Task 7). */
#ifdef GE_TVOS
#define CONTROLLER_REFRESH 1
#else
#define CONTROLLER_REFRESH 0
#endif
static const struct
{
    const char *name;
    int refresh;
} kDefaults[] = {
    { "gamecontrollerdb.txt", CONTROLLER_REFRESH },
    { "gamecontrollerdefault.txt", CONTROLLER_REFRESH },
    { "midas_ini_help.txt", 1 },
    { "Data/shaders_base.txt", 1 },
};

#define DEFAULT_COUNT (sizeof(kDefaults) / sizeof(kDefaults[0]))
/* mkstemp's pattern: a name of its own in the destination's folder, so two
 * first runs against one root never write the same temporary file. */
#define TEMPORARY_SUFFIX ".XXXXXX"

/* 1 when the files at a and b hold the same bytes; 0 when they differ or
 * either cannot be read. */
static int sameBytes(const char *a, const char *b)
{
    FILE *fa = fopen(a, "rb");
    FILE *fb = fa != NULL ? fopen(b, "rb") : NULL;
    int same = fb != NULL;

    while (same)
    {
        const int ca = getc(fa);

        same = ca == getc(fb);
        if (ca == EOF)
        {
            break;
        }
    }
    if (fb != NULL)
    {
        fclose(fb);
    }
    if (fa != NULL)
    {
        fclose(fa);
    }
    return same;
}

/* Copies from to to through a temporary beside it, renamed into place, so a
 * run that stops part way leaves no half file under the real name. 0 or an
 * errno. */
static int copyFile(const char *from, const char *to)
{
    char temporary[PATH_MAX];
    char buffer[16384];
    ssize_t got = 0;
    int result = 0;
    int in;
    int out;

    if ((size_t) snprintf(temporary, sizeof(temporary), "%s" TEMPORARY_SUFFIX, to) >= sizeof(temporary))
    {
        return ENAMETOOLONG;
    }
    in = open(from, O_RDONLY);
    if (in < 0)
    {
        return errno;
    }
    out = mkstemp(temporary);
    if (out < 0 || fchmod(out, 0644) != 0)
    {
        result = errno;
        if (out >= 0)
        {
            close(out);
            unlink(temporary);
        }
        close(in);
        return result;
    }
    while (result == 0 && (got = read(in, buffer, sizeof(buffer))) > 0)
    {
        const ssize_t wrote = write(out, buffer, (size_t) got);

        result = wrote == got ? 0 : (wrote < 0 ? errno : EIO);
    }
    if (result == 0 && got < 0)
    {
        result = errno;
    }
    close(in);
    if (close(out) != 0 && result == 0)
    {
        result = errno;
    }
    if (result == 0 && rename(temporary, to) != 0)
    {
        result = errno;
    }
    if (result != 0)
    {
        unlink(temporary);
    }
    return result;
}

static int joinPath(char *out, const char *folder, const char *name)
{
    return (size_t) snprintf(out, PATH_MAX, "%s%s", folder, name) < PATH_MAX;
}

static int isRegularFile(const char *path)
{
    struct stat info;

    return stat(path, &info) == 0 && S_ISREG(info.st_mode);
}

/* Copies one default file when its rule says to: 1 when it copied, 0 when it
 * had nothing to do, or -1 with errno set. */
static int seedOne(const char *resources, const char *root, size_t index)
{
    char from[PATH_MAX];
    char to[PATH_MAX];
    struct stat info;
    int result = 0;

    if (!joinPath(from, resources, kDefaults[index].name) || !joinPath(to, root, kDefaults[index].name))
    {
        errno = ENAMETOOLONG;
        return -1;
    }
    if (!isRegularFile(from) ||
        (kDefaults[index].refresh ? sameBytes(from, to) : stat(to, &info) == 0))
    {
        return 0;
    }
    if (strchr(kDefaults[index].name, '/') != NULL)
    {
        /* Data/, the one folder a default file sits in below the root */
        char folder[PATH_MAX];

        memcpy(folder, to, strlen(to) + 1);
        *strrchr(folder, '/') = '\0';
        result = makeOneFolder(folder);
    }
    if (result == 0)
    {
        result = copyFile(from, to);
    }
    if (result != 0)
    {
        errno = result;
        return -1;
    }
    return 1;
}

int portMacSeedDefaults(const char *resources, const char *root)
{
    char from[PATH_MAX];
    size_t present = 0;
    size_t i;
    int copied = 0;

    for (i = 0; i < DEFAULT_COUNT; i++)
    {
        present += joinPath(from, resources, kDefaults[i].name) && isRegularFile(from);
    }
    if (present == 0)
    {
        errno = ENOENT;
        return -1;
    }
    for (i = 0; i < DEFAULT_COUNT; i++)
    {
        const int result = seedOne(resources, root, i);

        if (result < 0)
        {
            return -1;
        }
        copied += result;
    }
    return copied;
}

/* The source's handler, on a libdispatch thread: _exit, as the parent's
 * death means the worker's work is wanted by nobody, and atexit handlers
 * could wait on threads that are mid-frame. */
static void exitWithParent(void *context)
{
    (void) context;
    _exit(1);
}

void portMacDieWithParent(void)
{
    static dispatch_source_t source;
    pid_t parent;

    if (source != NULL)
    {
        return;
    }
    /* launchd (1) adopts a process whose parent has died. */
    parent = getppid();
    if (parent == 1)
    {
        _exit(1);
    }
    source = dispatch_source_create(DISPATCH_SOURCE_TYPE_PROC, (uintptr_t) parent, DISPATCH_PROC_EXIT,
                                    dispatch_get_global_queue(DISPATCH_QUEUE_PRIORITY_DEFAULT, 0));
    if (source == NULL)
    {
        return;
    }
    dispatch_source_set_event_handler_f(source, exitWithParent);
    dispatch_resume(source);
    /* A parent that died before the source watched it sends no event. */
    if (getppid() != parent)
    {
        _exit(1);
    }
}

int portMacHintIsTrue(const char *maybeValue)
{
    static const char kFalse[] = "false";
    size_t i;

    if (maybeValue == NULL || maybeValue[0] == '\0' || maybeValue[0] == '0')
    {
        return 0;
    }
    /* By hand, not with strcasecmp: the game's build has its own <string.h>. */
    for (i = 0; i < sizeof(kFalse); i++)
    {
        const char c = maybeValue[i];

        if ((c >= 'A' && c <= 'Z' ? (char) (c - 'A' + 'a') : c) != kFalse[i])
        {
            return 1;
        }
    }
    return 0;
}

void portMacStayOutOfDock(void)
{
    CFBundleRef maybeBundle = CFBundleGetMainBundle();
    CFDictionaryRef maybeInfo = maybeBundle != NULL ? CFBundleGetInfoDictionary(maybeBundle) : NULL;

    /* The dictionary is the bundle's own, mutable in practice, and AppKit
     * reads LSUIElement from it when it registers the app. The cast has no
     * fallback: were it immutable, CoreFoundation would refuse the set (or
     * trap), and the hidden run would be a Foreground app with a Dock icon.
     * The platform check's lsappinfo watch, which fails a run listed as
     * Foreground, is what would catch that. */
    if (maybeInfo != NULL)
    {
        CFDictionarySetValue((CFMutableDictionaryRef) maybeInfo, CFSTR("LSUIElement"), CFSTR("1"));
    }
}
