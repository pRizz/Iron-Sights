/* The in-game updater's process glue (port_update.h, port_update_app.h):
 * this executable's paths and build, the hooks main.c and port_startup.c
 * call, what the launch should run, and the restart into the build the files
 * now hold. The run itself is port_update_ui.c's. Compiled only where the
 * updater is (GE_UPDATER, CMakeLists.txt): desktop builds with video, never
 * a comparison build, and on a Mac only with GE_MAC_UPDATER. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/stat.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "port_buildinfo.h"
#include "port_console.h"
#include "port_modal.h"
#ifdef __APPLE__
#include "port_macos.h"
#endif
#include "port_update.h"
#include "port_update_app.h"
#ifdef __APPLE__
#include "port_update_bundle_plan.h"
#endif
#include "port_update_files.h"
#include "port_update_notice.h"
#include "port_whats_new.h"   /* FORK-117 */

extern const char *portRootPath(const char *name);

static char sRoot[PORT_UPDATE_PATH], sExeDir[PORT_UPDATE_PATH], sExePath[PORT_UPDATE_PATH];
static char sAppImage[PORT_UPDATE_PATH];
#ifdef __APPLE__
static char sBundle[PORT_UPDATE_PATH];
#endif
static char sDownloads[256];
static struct PortUpdateEnv sEnv;
static int sReady;
static int sArgc;
static char **sArgv;
static int sLaunch, sLaunchForce;

#define LOG_LIMIT (64 * 1024)

/* The data root for the log. On a Mac the worker notes its signature check, and
 * portRootPath's one buffer is the game thread's; sRoot no longer changes once a
 * worker can run. */
#ifdef __APPLE__
#define NOTE_ROOT (sReady ? sRoot : portRootPath(""))
static _Thread_local int tOnWorker;  /* set around a note that must not rotate the log */
#else
#define NOTE_ROOT portRootPath("")
#endif

/* A line in the run's log and in Data/Updates/log.txt, which keeps the
 * updater's lines across the restart (the restarted game starts its own
 * ge_direct.log). At LOG_LIMIT the file moves to log.old.txt. */
void portUpdateAppNote(const char *fmt, ...)
{
    char line[512], path[PORT_UPDATE_PATH], old[PORT_UPDATE_PATH];
    struct stat st;
    va_list args;
    FILE *f;

    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    portConLogf("ge: update: %s\n", line);
    if (!portUpdateJoin(path, sizeof(path), NOTE_ROOT, "Data/Updates/log.txt") ||
        !portUpdateJoin(old, sizeof(old), NOTE_ROOT, "Data/Updates/log.old.txt") ||
        !portUpdateMakeParents(path)) {
        return;
    }
#ifdef __APPLE__
    if (!tOnWorker)  /* the game thread's alone: two at once could lose the old log */
#endif
    if (stat(path, &st) == 0 && st.st_size > LOG_LIMIT) {
        portUpdateReplace(path, old);
    }
    f = fopen(path, "ab");
    if (f != NULL) {
        fprintf(f, "%lld build %ld: %s\n", (long long) time(NULL), (long) PORT_BUILD_NUMBER, line);
        fclose(f);
    }
}

static int findExecutable(void)
{
    char *slash;
#ifdef _WIN32
    const DWORD n = GetModuleFileNameA(NULL, sExePath, sizeof(sExePath));
    if (n == 0 || n >= sizeof(sExePath)) {
        return 0;
    }
#elif defined(__APPLE__)
    if (portMacExecutablePath(sExePath, sizeof(sExePath)) == 0) {
        return 0;
    }
#else
    const ssize_t n = readlink("/proc/self/exe", sExePath, sizeof(sExePath) - 1);
    if (n <= 0) {
        return 0;
    }
    sExePath[n] = '\0';
#endif
    snprintf(sExeDir, sizeof(sExeDir), "%s", sExePath);
    slash = strrchr(sExeDir, '/');
#ifdef _WIN32
    if (strrchr(sExeDir, '\\') > slash) {
        slash = strrchr(sExeDir, '\\');
    }
#endif
    if (slash == NULL) {
        return 0;
    }
    slash[1] = '\0';
    return 1;
}

#ifdef __APPLE__
/* env->verify: a run's, on the worker's thread, and the folder rule's question
 * about an app already at a destination, which the game's thread asks too, at
 * boot and when a held check is collected. This process's requirement is read
 * from the installed app on disk. */
static int verifyApp(const char *app, char *reason, size_t reasonsize)
{
    struct timespec from, to;
    int meets;

    clock_gettime(CLOCK_MONOTONIC, &from);
    meets = portMacCodeMeets(app, NULL, reason, reasonsize);
    clock_gettime(CLOCK_MONOTONIC, &to);
    tOnWorker = 1;
    portUpdateAppNote("signature check: %ld ms",
                      (long) ((to.tv_sec - from.tv_sec) * 1000 + (to.tv_nsec - from.tv_nsec) / 1000000));
    tOnWorker = 0;
    return meets;
}
#endif

#ifdef __APPLE__
/* env->note, on whichever thread runs the update or asks a move's rule. */
static void envNote(const char *text)
{
    const int wasOnWorker = tOnWorker;

    tOnWorker = 1;
    portUpdateAppNote("%s", text);
    tOnWorker = wasOnWorker;
}

/* The folders a move offers, each ending in a separator, into folders; their
 * number. A test build never names the real ones: it offers
 * GE_UPDATE_TEST_APPS' one or two absolute folders, separated by ':', and none
 * without them or when one of them cannot be used as given, or is, or lies
 * inside, a real Applications folder. */
static int moveFolders(char folders[2][PORT_UPDATE_PATH])
{
    int count = 0;
#ifdef GE_UPDATE_TEST
    const char *at = getenv("GE_UPDATE_TEST_APPS");
    /* A harness run has a HOME of its own, so the system's record of the home
     * is asked too; without one the real folder there cannot be ruled out. */
    const char *systemHome = portMacSystemHomeFolder();

    while (at != NULL) {
        const char *end = strchr(at, ':');
        const size_t length = end != NULL ? (size_t) (end - at) : strlen(at);

        if (count == 2 || length == 0 || at[0] != '/' || length + 2 > PORT_UPDATE_PATH) {
            return 0;
        }
        snprintf(folders[count], PORT_UPDATE_PATH, "%.*s%s", (int) length, at, at[length - 1] == '/' ? "" : "/");
        if (systemHome == NULL || systemHome[0] != '/' ||
            portMacIsApplicationsFolder(folders[count], portMacHomeFolder()) ||
            portMacIsApplicationsFolder(folders[count], systemHome)) {
            static int said;

            if (!said) {
                said = 1;
                portUpdateAppNote("test: GE_UPDATE_TEST_APPS names a real Applications folder, "
                                  "or one that cannot be told from it; no move");
            }
            return 0;
        }
        count++;
        at = end != NULL ? end + 1 : NULL;
    }
#else
    const char *home = portMacHomeFolder();
    int i;

    for (i = 0; i < 2; i++) {
        count += portMacApplicationsFolder(i, home, folders[count], PORT_UPDATE_PATH);
    }
#endif
    return count;
}
#endif

struct PortUpdateMove *portUpdateAppMove(void)
{
#ifdef __APPLE__
    static char folders[2][PORT_UPDATE_PATH];
    static const char *list[3];
    static struct PortUpdateMove move;

    if (move.folders == NULL) {
        const int count = moveFolders(folders);
        int i;

        if (count == 0) {
            return NULL;
        }
        for (i = 0; i < count; i++) {
            list[i] = folders[i];
        }
        move.build_of = portMacAppBuild;
        move.folders = list;
    }
    return &move;
#else
    return NULL;
#endif
}

/* A test build (GE_UPDATE_TEST) can be pointed at a local fixture and
 * pretend to be another CI build; nothing else reads these variables. */
static void testOverrides(void)
{
#ifdef GE_UPDATE_TEST
    const char *base = getenv("GE_UPDATE_TEST_DOWNLOADS"), *build = getenv("GE_UPDATE_TEST_BUILD");
    if (base != NULL && portUpdateStartsWith(base, "http://127.0.0.1:") && strlen(base) < sizeof(sDownloads)) {
        snprintf(sDownloads, sizeof(sDownloads), "%s", base);
    }
    if (build != NULL) {
        sEnv.build = strtol(build, NULL, 10);
    }
    if (getenv("GE_UPDATE_TEST_CI") != NULL) {
        sEnv.ci = 1;
    }
#endif
}

#if defined(GE_UPDATE_TEST) && defined(__APPLE__)
/* Notes that this point was reached and waits there for the milliseconds NAME
 * gives, when it is set, so that update_e2e_macos.py can put a mission's load
 * before or during a swap (port_update_ui.c calls it, on the worker's thread and
 * on the game's, so its note never rotates the log). */
void portUpdateTestHold(const char *name);
void portUpdateTestHold(const char *name)
{
    const char *value = getenv(name);
    const long ms = value != NULL ? strtol(value, NULL, 10) : 0;
    const struct timespec wait = { ms / 1000, (ms % 1000) * 1000000 };

    if (value != NULL) {
        tOnWorker = 1;
        portUpdateAppNote("test: %s=%ld", name, ms);
        tOnWorker = 0;
        nanosleep(&wait, NULL);
    }
}
#endif

#ifdef GE_UPDATE_TEST
int portUpdateTestPress(void)
{
    const char *value = getenv("GE_UPDATE_TEST_PRESS");

    return value != NULL && strcmp(value, "1") == 0;
}

int portUpdateTestPage(void)
{
    static int wanted = -1;

    if (wanted < 0) {
        const char *value = getenv("GE_UPDATE_TEST_PAGE");

        wanted = value != NULL && strcmp(value, "1") == 0;
    }
    return wanted;
}
#endif

const struct PortUpdateEnv *portUpdateAppEnv(void)
{
#ifndef __APPLE__
    const char *appimage = getenv("APPIMAGE");
#endif

    if (sReady) {
        sEnv.now = (long long) time(NULL);
        return &sEnv;
    }
    if (!findExecutable() || strlen(portRootPath("")) >= sizeof(sRoot)) {
        return NULL;
    }
    snprintf(sRoot, sizeof(sRoot), "%s", portRootPath(""));
    snprintf(sDownloads, sizeof(sDownloads), "%s", PORT_BUILD_DOWNLOADS_URL);
    memset(&sEnv, 0, sizeof(sEnv));
    sEnv.root = sRoot;
    sEnv.exe_dir = sExeDir;
    sEnv.exe_path = sExePath;
#ifdef __APPLE__
    sEnv.bundle = portMacBundlePath(sBundle, sizeof(sBundle)) != 0 ? sBundle : NULL;
    /* Here, before recovery or a run can swap apps: see port_update.h. */
    sEnv.bundle_id = sEnv.bundle != NULL ? portUpdateIdOf(sEnv.bundle) : 0;
    sEnv.verify = verifyApp;
    sEnv.note = envNote;
    sEnv.removing = portUpdateRemovedShow;
#else
    if (appimage != NULL && appimage[0] == '/' && strlen(appimage) < sizeof(sAppImage)) {
        snprintf(sAppImage, sizeof(sAppImage), "%s", appimage);
        sEnv.appimage = sAppImage;
    }
#endif
    sEnv.build = PORT_BUILD_NUMBER;
    sEnv.ci = PORT_BUILD_CI && !PORT_BUILD_DIRTY;
    sEnv.http = portUpdatePlatformHttp();
    testOverrides();
    sEnv.downloads_url = sDownloads;
    sEnv.now = (long long) time(NULL);
    sReady = 1;
    return &sEnv;
}

#ifndef _WIN32
/* execv's: this run's arguments after path, in an array the caller frees. */
static char **argumentsFor(char *path)
{
    char **args = calloc((size_t) sArgc + 2, sizeof(char *));
    int i;

    if (args != NULL) {
        args[0] = path;
        for (i = 1; i < sArgc; i++) {
            args[i] = sArgv[i];
        }
    }
    return args;
}
#endif

void portUpdateAppRestart(void)
{
#ifdef _WIN32
    STARTUPINFOW startup;
    PROCESS_INFORMATION process;
    const wchar_t *line = GetCommandLineW();
    /* lstrlenW and lstrcpyW: windows.h declares them, while the game's
     * string.h shadows the C library's wide-string functions. */
    wchar_t *copy = malloc(((size_t) lstrlenW(line) + 1) * sizeof(wchar_t));
    /* FORK-094: an antivirus may read the new program before Windows starts it */
    const int step = portSlowStepBegin("starting the updated game", 60);

    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    portUpdateUnlock();
    if (copy != NULL) {
        lstrcpyW(copy, line);
        if (CreateProcessW(NULL, copy, NULL, NULL, FALSE, 0, NULL, NULL, &startup, &process)) {
            CloseHandle(process.hThread);
            CloseHandle(process.hProcess);
            portUpdateAppNote("restarted into the installed build");
            portSlowStepEnd(step);
            exit(0);
        }
    }
    portUpdateAppNote("cannot restart (error %lu); open Iron Sights again", (unsigned long) GetLastError());
    portSlowStepEnd(step);
    exit(1);
#else
    char *path = sEnv.appimage != NULL ? sAppImage : sExePath;
    char **args = argumentsFor(path);

    portUpdateUnlock();
    portUpdateAppNote("restarting into the installed build");
    fflush(NULL);
    if (args != NULL) {
        execv(path, args);
    }
    portUpdateAppNote("cannot restart %s; open Iron Sights again", path);
    exit(1);
#endif
}

void portUpdateAppStart(const char *app)
{
#ifdef __APPLE__
    char path[PORT_UPDATE_PATH];
    const char *name = portUpdateAppEnv() != NULL ? strrchr(sExePath, '/') : NULL;
    char **args;

    /* The moved app's executable has this one's name. */
    if (name != NULL &&
        snprintf(path, sizeof(path), "%s/Contents/MacOS/%s", app, name + 1) < (int) sizeof(path) &&
        (args = argumentsFor(path)) != NULL) {
        portUpdateUnlock();
        portUpdateAppNote("starting %s", app);
        fflush(NULL);
        execv(path, args);
        free(args);
    }
#endif
    portUpdateAppNote("cannot start %s; this copy keeps running", app);
}

static int wantsUpdateNow(int argc, char **argv)
{
    int i;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--update-now") == 0) {
            return 1;
        }
    }
    return 0;
}

int portUpdateAppIniMode(void)
{
    size_t size;
    char *ini = portUpdateReadFile(portRootPath("midas.ini"), 1u << 20, &size);
    const int mode = portUpdateModeFromIni(ini);

    free(ini);
    return mode;
}

/* An automated run (GE_FRAMES limits it, as the audits and smoke runs do)
 * never checks, unless a test build is pointed at a local fixture; neither
 * does any run with GE_NOUPDATE set. */
static int automated(void)
{
    if (getenv("GE_NOUPDATE") != NULL) {
        return 1;
    }
#ifdef GE_UPDATE_TEST
    if (getenv("GE_UPDATE_TEST_DOWNLOADS") != NULL) {
        return 0;
    }
#endif
    return getenv("GE_FRAMES") != NULL;
}

int portUpdateAppLaunch(int *force)
{
    *force = sLaunchForce;
    return sLaunch;
}

void portUpdateStartup(int argc, char **argv)
{
    const struct PortUpdateEnv *env = portUpdateAppEnv();
    char msg[PORT_UPDATE_PATH + 96];  /* a folder's path and what became of its app */
    int mode, recovery;

    sArgc = argc;
    sArgv = argv;
    if (env == NULL) {
        portUpdateAppNote("cannot find this executable; updates off");
        return;
    }
    recovery = portUpdateRecover(env, msg, sizeof(msg));
    if (recovery == PORT_UPDATE_RECOVER_GONE) {
        /* No app is left here to restart into, nor one to go on as. The player was
         * told before it went (env->removing): a message box asked for now would
         * end the process in AppKit, which looks for the app's own files. */
        portUpdateAppNote("%s", msg);
        exit(1);
    }
    if (recovery == PORT_UPDATE_RECOVER_RESTART) {
        portUpdateAppNote("%s; restarting", msg);
        portUpdateAppRestart();
    } else if (msg[0] != '\0') {
        portUpdateAppNote("%s", msg);
    }
    mode = portUpdateAppIniMode();
    sLaunchForce = wantsUpdateNow(argc, argv);
    if (automated() && !sLaunchForce) {
        return;
    }
    sLaunch = sLaunchForce || mode == PORT_UPDATE_AUTOMATIC ? PORT_UPDATE_LAUNCH_INSTALL
            : mode == PORT_UPDATE_NOTIFY ? PORT_UPDATE_LAUNCH_CHECK : PORT_UPDATE_LAUNCH_NONE;
}

void portUpdateLegalScreen(void)
{
    static int done;
    const struct PortUpdateEnv *env;
    long build;

    if (done) {
        return;
    }
    done = 1;
    env = portUpdateAppEnv();
    if (env != NULL && (build = portUpdateConfirm(env)) != 0) {
        portUpdateAppNote("build %ld reached the legal screen; the previous build's files are removed", build);
        portWhatsNewAfterUpdate();   /* FORK-117: the first start of an installed update */
    }
    portUpdateNoticeLegalScreen();
}
