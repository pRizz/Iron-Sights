/**
 * GoldenEye PC port entry point.
 *
 * main() replaces the N64 boot chain (boot.c -> init.c): it finds the exe's
 * folder, arms the crash handlers (crash_handlers.c), reserves the arenas,
 * loads the cart (romdata.c), brings up video and netplay, and calls
 * init.c's mainproc, which is the game. A soft reset (softreset.c) comes back
 * into main() and runs the boot again from the cart on. Also here: the
 * exe-relative file helpers (portRootPath / portRootFopen / portLogPath) and
 * the GE_DUMP_BOND dump helpers.
 */
#if !defined(_WIN32) && !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* REG_ERR in <ucontext.h>: write vs read in the crash report */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdarg.h>
#include <setjmp.h> /* the soft reset's way back to main (softreset.c) */
#include <ultra64.h>
#include "port_lp64.h" /* LP64-003: portLp64CheckAddressSpace */
#include "port_video.h"
#include "port_sched.h"
#include "port_host.h"
#ifdef _WIN32
#include <direct.h>   /* _mkdir: portLogPath */
#else
#include <sys/stat.h> /* mkdir: portLogPath */
#endif

/* port_console.c: same output as the fprintf(stderr, ...) this replaced,
 * plus a silent copy in the tilde console ring (spec section 7). */
extern void portConLogf(const char *fmt, ...);

#include <stdint.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h> /* _dup2/_fileno: portDirectLaunchLog */
#include "port_crash.h"
#endif

const char *portLogPath(const char *name);
void portCrashSetDirectLog(const char *path);   /* crash_report.c */
void portCrashHandlersArm(void);                /* crash_handlers.c */
#ifdef _WIN32
LONG WINAPI portSehHandler(EXCEPTION_POINTERS *ep); /* crash_handlers.c; UPS-002: for portCrashInit in main */
#endif

/* init.c's mainproc: thread/scheduler setup then bossEntry (the game).
 * On PC nothing else runs threads, so calling it IS the game. The N64-only
 * front half of init.c (cache/TLB/FPU/boot-segment DMA) is skipped - the
 * shim's osInitialize covers what remains. */
void mainproc(void *args);

/**
 * Bring-up dump helper for game-side code (which can't reach stdio through
 * the shadow headers reliably): prints tag + n floats to stderr when
 * GE_DUMP_BOND is set. Callers throttle themselves.
 */
void ge_dbg_vec(const char *tag, const float *v, int n)
{
    static int en = -1;
    char line[1024];
    int len;
    int i;

    if (en < 0) {
        en = getenv("GE_DUMP_BOND") != NULL;
    }
    if (!en) {
        return;
    }
    /* One portConLogf per line, since the console ring only ends a row on '\n'.
     * 48 bytes is wider than any " %.2f" float (-FLT_MAX is 44 chars) plus NUL,
     * so snprintf never truncates. */
    len = snprintf(line, sizeof(line), "ge: %.255s", tag);
    for (i = 0; i < n && len <= (int) sizeof(line) - 48; i++) {
        len += snprintf(line + len, sizeof(line) - len, " %.2f", v[i]);
    }
    portConLogf("%s\n", line);
    fflush(stderr); /* dumps precede crashes; unflushed tails vanish */
}

/* GE_DUMP_BOND diagnostic: hex-dump Gfx words so DL contents can be read
 * off a run log (room-texture investigation and successors). */
void ge_dbg_gfxdump(const char *tag, void *gdl, int count)
{
    unsigned int *w = (unsigned int *) gdl;
    int i;
    portConLogf("ge: %s at %p:\n", tag, gdl);
    for (i = 0; i < count; i++) {
        fprintf(stderr, "  %2d: %08x %08x\n", i, w[i * 2], w[i * 2 + 1]);
    }
    fflush(stderr);
}

/* ==== exe-relative files (Data/Saves/eeprom.bin, midas.ini) =================
 * Consumers: libultra_shim.c (EEPROM persistence), video.c (input config).
 * The directory holding the executable, NOT the cwd, because the game may be
 * launched from Explorer or a shell with any working directory. */
static char sPortRootDir[1024]; /* with trailing separator; "" = cwd fallback */

#ifndef _WIN32
#include <unistd.h> /* readlink */
#if defined(__APPLE__)
#include "port_macos.h" /* MAC-002: portMacExecutablePath */
#include <errno.h>  /* MAC-003: the default files' copy failure */
#include <pwd.h>    /* MAC-003: getpwuid, the player's home when HOME is unset */
#include <string.h> /* strerror */
#include <TargetConditionals.h> /* TV-002: TARGET_OS_TV */
#if defined(GE_TVOS) && defined(GE_VIDEO)
#include "port_tvos_store.h" /* TV-003: the saves kept outside Library/Caches */
#endif

/* MAC-003: the bundle's Contents/Resources/ in out when the executable is in
 * an app bundle, else "". */
static void portMacFindResources(char *out, size_t size)
{
    char exe[1024];

    out[0] = '\0';
    if (portMacExecutablePath(exe, sizeof(exe)) > 0)
    {
        portMacBundleResources(exe, out, size);
    }
}

/* MAC-003: for a bundled game (RESOURCES not ""), writes the player's folder
 * to PATH and returns its length; else returns 0 and leaves PATH. A bundle is
 * signed and may sit where the player cannot write, so its settings and saves
 * live in ~/Library/Application Support. When a bundled game's folder cannot
 * be named, *CAUSE says why for the log; it is left alone otherwise. */
static size_t portMacBundledRoot(const char *resources, char *path, size_t size, const char **cause)
{
    const char *home = getenv("HOME");
    size_t length;

    if (resources[0] == '\0')
    {
        return 0;
    }
    if (home == NULL || home[0] != '/')
    {
        const struct passwd *maybe_user = getpwuid(getuid());

        home = maybe_user != NULL ? maybe_user->pw_dir : NULL;
    }
    if (home == NULL)
    {
        *cause = "HOME is unset or not absolute and the system names no home folder";
        return 0;
    }
    length = portMacPlayerFolder(home, path, size);
    if (length == 0)
    {
        *cause = "the system gave no Application Support folder, or the path is too long";
    }
    return length;
}

/* MAC-003: makes the root when it is missing, as the AppImage's launcher does
 * on Linux; a bundle has no launcher. Returns 0 when the root is a folder,
 * else the errno of the folder that could not be made. */
static int portMacMakeRoot(const char *root)
{
    struct stat info;
    int result;

    if (stat(root, &info) == 0 && S_ISDIR(info.st_mode))
    {
        return 0;
    }
    result = portMacMakeFolders(root);
    if (result == 0)
    {
        portConLogf("ge: root: made %s\n", root);
    }
    else
    {
        portConLogf("ge: root: could not make %s: %s\n", root, strerror(result));
    }
    return result;
}

/* MAC-004 Task 3: a bundled game that cannot keep its settings and saves in
 * FOLDER, for CAUSE, says so in a box with one button and exits, status 4,
 * having written nothing: its bundle is signed, and its folder in /Volumes or
 * a translocated copy is read-only. The box comes before any window, so it is
 * never behind a fullscreen game. */
static void portMacStopWithoutRoot(const char *folder, const char *cause)
{
    extern int portShowErrorBoxChoice(const char *title, const char *text, const char *choice);
    char text[1400];

    portConLogf("ge: root: not playing from inside the application\n");
    snprintf(text, sizeof(text), "Iron Sights cannot keep its settings and saves in %s: %s.", folder, cause);
    portShowErrorBoxChoice("Iron Sights", text, NULL);
    exit(4);
}

/* MAC-003: copies the bundle's default files into the root before anything
 * reads them (the controller mappings, the shader list Dam's first frame
 * needs), as the AppImage's launcher does on Linux. The icon worker has a
 * root of its own and needs none of them. */
static void portMacSeedRoot(const char *resources, const char *root)
{
    int copied;

    if (getenv("GE_ICON_WORKER") != NULL)
    {
        return;
    }
    copied = portMacSeedDefaults(resources, root);
    if (copied < 0)
    {
        portConLogf("ge: root: could not copy the default files from %s: %s\n", resources, strerror(errno));
        return;
    }
    portConLogf("ge: root: %d default file(s) copied\n", copied);
}
#endif
#endif

static void portInitRootDir(const char *argv0)
{
    int last = -1;
    int i;
#if defined(__APPLE__)
    int make_root = 0; /* MAC-003: a GE_DATA_ROOT or the player's folder */
    size_t bundled;
    char resources[1024]; /* MAC-003: the bundle's resources, or "" */
    const char *maybe_unnamed = NULL; /* MAC-003: why a bundled game has no player's folder */
    int root_given = 0; /* MAC-004: an absolute GE_DATA_ROOT */
    int make_error = -1; /* MAC-004: portMacMakeRoot's result; -1 when not tried */
#endif
    /* GE_ROOT=<dir>: this run's root instead of the exe's folder - a
     * service instance's own state dir (Data/ with the cart, Logs, Saves),
     * so several instances share one installed binary
     * (tools/server/ge-server@.service) */
    const char *root = getenv("GE_ROOT");

    if (root != NULL && root[0] != '\0') {
        const size_t len = strlen(root);
        const char last_c = root[len - 1];
        const int sep = (last_c == '/' || last_c == '\\');

        if (len + 2 < sizeof(sPortRootDir)) {
            snprintf(sPortRootDir, sizeof(sPortRootDir), "%s%s", root, sep ? "" : "/");
            portConLogf("ge: root: %s (GE_ROOT)\n", sPortRootDir);
            return;
        }
    }
#ifdef _WIN32
    /* authoritative on Windows regardless of how we were launched */
    DWORD n = GetModuleFileNameA(NULL, sPortRootDir, sizeof(sPortRootDir) - 1);
    if (n == 0 || n >= sizeof(sPortRootDir) - 1) {
        sPortRootDir[0] = '\0';
        return;
    }
    (void) argv0;
#elif defined(__EMSCRIPTEN__)
    (void)argv0;
    mkdir("/user", 0755);
    snprintf(sPortRootDir, sizeof(sPortRootDir), "/user/");
#else
    /* argv[0] is not authoritative on Linux (PATH launches have no slash,
     * launchers/symlinks point elsewhere), and a cwd fallback scattered
     * eeprom.bin/midas.ini across directories. So use /proc/self/exe, the Linux
     * equivalent of GetModuleFileNameA, and keep argv[0] only as the fallback
     * for other POSIX. */
    const char *maybe_data_root = getenv("GE_DATA_ROOT");
    ssize_t n;
#if defined(__APPLE__)
    portMacFindResources(resources, sizeof(resources));
#endif
    if (maybe_data_root && maybe_data_root[0] == '/') {
        n = snprintf(sPortRootDir, sizeof(sPortRootDir), "%s/IronSights", maybe_data_root);
#if defined(__APPLE__)
        make_root = 1;
        root_given = 1;
#endif
    } else {
#if defined(__APPLE__)
        /* macOS has no /proc: dyld names the executable (port_macos.c). */
        n = (ssize_t) portMacExecutablePath(sPortRootDir, sizeof(sPortRootDir) - 1);
        if (n > 0 && (bundled = portMacBundledRoot(resources, sPortRootDir, sizeof(sPortRootDir) - 1,
                                                    &maybe_unnamed)) > 0) {
            n = (ssize_t) bundled;
            make_root = 1;
        }
#else
        n = readlink("/proc/self/exe", sPortRootDir, sizeof(sPortRootDir) - 1);
#endif
    }
#if defined(__APPLE__)
    if (n <= 0 || (size_t) n >= sizeof(sPortRootDir) - 1) {
        make_root = 0; /* the argv0 fallback below is no root to make */
    }
#endif
    if (n > 0 && (size_t) n < sizeof(sPortRootDir) - 1) {
        sPortRootDir[n] = '\0';
    } else if (argv0 == NULL ||
        (size_t) snprintf(sPortRootDir, sizeof(sPortRootDir), "%s", argv0) >= sizeof(sPortRootDir)) {
        sPortRootDir[0] = '\0'; /* no argv0 / overlong: cwd fallback */
    }
#endif
    for (i = 0; sPortRootDir[i] != '\0'; i++) {
        if (sPortRootDir[i] == '/' || sPortRootDir[i] == '\\') {
            last = i;
        }
    }
    /* keep the separator; drop the basename. No separator = bare name on
     * PATH/cwd - fall back to cwd-relative files. */
    sPortRootDir[last + 1] = '\0';
#if defined(__APPLE__)
    if (make_root) {
        make_error = portMacMakeRoot(sPortRootDir);
    }
    if (maybe_unnamed != NULL) {
        portConLogf("ge: root: could not name the player's folder (%s)\n", maybe_unnamed);
    }
    if (portMacRootRefused(resources[0] != '\0', root_given, maybe_unnamed == NULL, make_error == 0)) {
        portMacStopWithoutRoot(maybe_unnamed != NULL ? "your Library/Application Support folder" : sPortRootDir,
                               maybe_unnamed != NULL ? maybe_unnamed
                               : make_error > 0      ? strerror(make_error)
                                                     : "the game could not find its own path");
    }
#endif
    /* always-on: log where eeprom.bin/midas.ini actually live this run */
    portConLogf("ge: root: %s\n", sPortRootDir[0] != '\0' ? sPortRootDir : "(cwd)");
#if defined(__APPLE__)
    if (make_root && resources[0] != '\0') {
        portMacSeedRoot(resources, sPortRootDir);
    }
#endif
#if defined(GE_TVOS) && defined(GE_VIDEO)
    /* TV-003: tvOS may empty the app's Library/Caches, so the files a player
     * must not lose come back from the app's defaults before anything reads
     * them, and go there as they change. A root given by GE_DATA_ROOT is a
     * test's, kept apart. */
    if (make_root && resources[0] != '\0' && !root_given) {
        portTvosStoreRestore(sPortRootDir);
        portTvosStoreStart(sPortRootDir);
    }
#endif
}

const char *portRootPath(const char *name)
{
    static char path[1200];
    snprintf(path, sizeof(path), "%s%s", sPortRootDir, name);
    return path;
}

FILE *portRootFopen(const char *name, const char *mode)
{
    return fopen(portRootPath(name), mode);
}

/* Data/Logs/<name>, made on first use: the run log (ge_direct.log) and
 * the crash reports live there, beside the saves and profiles, not next to the exe. */
const char *portLogPath(const char *name)
{
    static const char *const dirs[] = { "Data", "Data/Logs" };
    static char path[1200];
    int i;

    for (i = 0; i < 2; i++) {
#ifdef _WIN32
        _mkdir(portRootPath(dirs[i]));   /* fails harmlessly when it exists */
#else
        mkdir(portRootPath(dirs[i]), 0755);
#endif
    }
    snprintf(path, sizeof(path), "%sData/Logs/%s", sPortRootDir, name);
    return path;
}

/* The settings file was called ge.ini before the Project Midas rename: when
 * there is no midas.ini yet, rename an existing ge.ini once so players keep
 * their settings. */
static void portMigrateIni(void)
{
    char oldpath[1200];
    FILE *f = portRootFopen("midas.ini", "r");

    if (f != NULL) {
        fclose(f);
        return;
    }
    snprintf(oldpath, sizeof(oldpath), "%s", portRootPath("ge.ini"));
    if (rename(oldpath, portRootPath("midas.ini")) == 0) {
        portConLogf("ge: renamed ge.ini to midas.ini\n");
    }
}

/** The memory this process holds, in MB: Windows = committed private bytes, Linux = resident.
 * 0 = not known. In the log every ~10 s (gfx_sdl3.cpp "ge: stats:") and at the exit line below:
 * a run that grows until it cannot allocate is then read off the log (Murk 2026-12-18). */
unsigned portMemPrivateMB(void)
{
#ifdef _WIN32
    struct { DWORD cb, faults; SIZE_T peakws, ws, qpp, qp, qpnp, qnp, pagefile, peakpagefile, priv; } pmc;
    extern BOOL WINAPI K32GetProcessMemoryInfo(HANDLE, void *, DWORD);   /* kernel32 (psapi.h's PROCESS_MEMORY_COUNTERS_EX) */

    memset(&pmc, 0, sizeof(pmc));
    pmc.cb = sizeof(pmc);
    if (!K32GetProcessMemoryInfo(GetCurrentProcess(), &pmc, sizeof(pmc))) {
        return 0;
    }
    return (unsigned) (pmc.priv >> 20);
#else
    unsigned long total = 0, res = 0;
    FILE *f = fopen("/proc/self/statm", "r");

    if (f == NULL) {
        return 0;
    }
    if (fscanf(f, "%lu %lu", &total, &res) != 2) {
        res = 0;
    }
    fclose(f);
    return (unsigned) ((res * 4096ul) >> 20);
#endif
}

/* The log's last line of a run that ended through exit(): a quit, a fatal exit(1), a relaunch. A
 * log WITHOUT it and without a crash report was ended from outside, or by a fault no handler saw. */
static void portExitLine(void)
{
    fprintf(stderr, "ge: exit: the process is ending through exit() (memory %u MB)\n", portMemPrivateMB());
    fflush(stderr);
}

#ifdef _WIN32
/* Direct-launch log: the exe is a GUI-subsystem program (no console window,
 * CMakeLists.txt), so a double-click, Steam or shell launch has nowhere to put
 * the `ge:` lines. Then stdout+stderr go to Data/Logs/ge_direct.log,
 * unbuffered like the crash reports. Runs whose stderr is already a file or a pipe
 * (`> file`, the harness, a launcher) keep their output as is, and so does a
 * console build run from a shell's own console. The tilde console shows the
 * same lines in game. */
static void portDirectLaunchLog(void)
{
    DWORD pids[2];
    const char *path;
    const HANDLE err = GetStdHandle(STD_ERROR_HANDLE);
    const DWORD type = (err != NULL && err != INVALID_HANDLE_VALUE) ? GetFileType(err) : FILE_TYPE_UNKNOWN;

    if (getenv("GE_NODIRECTLOG") != NULL) {
        return;
    }
    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE) {
        /* redirected: keep it, but unbuffered as glibc's stderr always is.
         * The Windows CRT buffers a redirected stderr, so `ge:` lines came out
         * late, out of order with stdout's and split mid-line (WIN64-002). */
        setvbuf(stderr, NULL, _IONBF, 0);
        return;
    }
    if (type == FILE_TYPE_CHAR && !(GetConsoleWindow() != NULL && GetConsoleProcessList(pids, 2) == 1)) {
        return;   /* a shell's console that outlives us */
    }
    {   /* the last two runs' logs are kept (ge_direct.prev.log, ge_direct.prev2.log): the run that
         * closed without a crash report was erased by the restart that came to look at it
         * (Murk 2026-12-18). A log another running copy still holds does not move: left alone. */
        char cur[1200], prev[1200], prev2[1200];

        snprintf(cur, sizeof(cur), "%s", portLogPath("ge_direct.log"));
        snprintf(prev, sizeof(prev), "%s", portLogPath("ge_direct.prev.log"));
        snprintf(prev2, sizeof(prev2), "%s", portLogPath("ge_direct.prev2.log"));
        if (GetFileAttributesA(cur) != INVALID_FILE_ATTRIBUTES
            && (GetFileAttributesA(prev) == INVALID_FILE_ATTRIBUTES || MoveFileExA(prev, prev2, MOVEFILE_REPLACE_EXISTING))) {
            MoveFileExA(cur, prev, MOVEFILE_REPLACE_EXISTING);
        }
    }
    path = portLogPath("ge_direct.log");
    /* A failed freopen CLOSES stderr (CRT contract), losing every later ge:
     * line and the console copy of crash dumps, so check the file is writable
     * before redirecting. */
    {
        FILE *t = fopen(path, "a");
        if (t == NULL) {
            portConLogf("ge: cannot write %s - output stays in this window\n", path);
            return;
        }
        fclose(t);
    }
    /* the console goes silent from here - say where the lines went, so a
     * blank window is not mistaken for a dead process */
    portConLogf("ge: output goes to %s (this window stays blank)\n", path);
    fflush(stderr);
    if (freopen(path, "w", stderr) == NULL) {
        /* lost the race after the test open: put stderr back on the console */
        freopen("CONOUT$", "w", stderr);
        portConLogf("ge: cannot write %s - output stays in this window\n", path);
        return;
    }
    setvbuf(stderr, NULL, _IONBF, 0);
    /* stdout SHARES stderr's descriptor (one file offset): a second
     * freopen of the same path gave two offsets and the streams overwrote
     * each other's lines. A GUI-subsystem launch starts stdout with no
     * descriptor (_fileno -2), which _dup2 refuses, and every printf line
     * (hitch lines, pacer banner) was lost - so open it on NUL first. */
    if (_fileno(stdout) < 0) {
        freopen("NUL", "w", stdout);
    }
    if (_fileno(stdout) >= 0 && _dup2(_fileno(stderr), _fileno(stdout)) == 0) {
        setvbuf(stdout, NULL, _IONBF, 0);
    }
    portCrashSetDirectLog(path);
    portConLogf("ge: direct launch (no console): output -> %s\n", path);
    portConLogf("ge: root: %s\n", sPortRootDir[0] != '\0' ? sPortRootDir : "(cwd)");
}

/**
 * FORK-132: every exit() in the game arrives here first (the link line's
 * -Wl,--wrap=exit, CMakeLists.txt), so the render thread is joined before the
 * C runtime starts its exit, never during it: video.c's
 * portRenderThreadStopBeforeExit has the two faults of the later join.
 * _exit, _Exit and a return from the unhandled-exception filter do not pass
 * here, and need not: they run no exit handler and no destructor.
 * PORT_WRAP_EXIT is set with the flag, so __real_exit always has its meaning.
 */
#ifdef PORT_WRAP_EXIT
void __real_exit(int status) __attribute__((noreturn));
void __wrap_exit(int status) __attribute__((noreturn));

void __wrap_exit(int status)
{
#ifdef GE_VIDEO
    extern void portRenderThreadStopBeforeExit(void);

    portRenderThreadStopBeforeExit();
#endif
    __real_exit(status);
}
#endif

/* GE_STALLTEST=exit: an exit handler that never returns (see main). */
static void portStallTestExitHandler(void)
{
    for (;;) {
        Sleep(1000);
    }
}
#endif

/* SOFT RESET (softreset.c): main's re-entry point, and how many times the
 * game has been reset in this process */
static jmp_buf sSoftResetJmp;
static volatile s32 sSoftResets;

/** From the top of a game frame only (no port lock held): back to main. */
void portSoftResetJump(void)
{
#ifdef __EMSCRIPTEN__
    /* FORK-130, UPS-004: main sets no jump in a page (below), and a soft reset is
     * never pending there: softreset.c finds no ge.snap and reports it unavailable. */
    abort();
#else
    longjmp(sSoftResetJmp, 1);
#endif
}

#ifndef GE_VIDEO
/* Headless build (the dedicated host): SIGTERM (systemctl stop) / SIGINT
 * (Ctrl+C) end the run at the next frame pump instead of killing it there -
 * pcsched.c portPumpEvents leaves the session (GEBYE to the master, the
 * clients told DISCONNECT_SHUTDOWN, the netlog closed) and exits 0. A second
 * signal before that quits at once. The video build keeps SDL's own handling. */
static volatile sig_atomic_t sPortQuitSignal;

static void portQuitSignalHandler(int sig)
{
    if (sPortQuitSignal != 0) {
        _Exit(128 + sig);
    }
    sPortQuitSignal = sig;
    signal(sig, portQuitSignalHandler); /* SysV signal() resets it */
}

int portQuitRequested(void)
{
    return (int) sPortQuitSignal;
}
#endif

/* One-shot controller probes for tools: each prints what was asked for and
 * exits before any window opens. Video builds only. */
static void portLauncherProbes(void)
{
#ifdef GE_VIDEO
    /* GE_LISTPADS=1: print SDL's device
     * list (index/GUID/mapped-or-raw/name + default-map tokens) and exit
     * before any window. GE_CAPTUREPAD=<idx>: wait for a press on that
     * device, print its token, exit - the launcher's rebind capture. */
    if (getenv("GE_LISTPADS") != NULL)
    {
        extern void portInputListPadsAndExit(void);
        portInputListPadsAndExit();
    }
    if (getenv("GE_CAPTUREPAD") != NULL)
    {
        extern void portInputCapturePadAndExit(const char *arg);
        portInputCapturePadAndExit(getenv("GE_CAPTUREPAD"));
    }
    if (getenv("GE_CALIBRATE") != NULL)
    {
        extern void portInputCalibratePadAndExit(const char *arg);
        portInputCalibratePadAndExit(getenv("GE_CALIBRATE"));
    }
    if (getenv("GE_RUMBLETEST") != NULL)
    {
        extern void portInputRumbleTestAndExit(const char *arg);
        portInputRumbleTestAndExit(getenv("GE_RUMBLETEST"));
    }
    if (getenv("GE_TRIGGERTEST") != NULL)
    {   /* FORK-127: each DualSense trigger effect in turn on one pad */
        extern void portInputTriggerTestAndExit(const char *arg);
        portInputTriggerTestAndExit(getenv("GE_TRIGGERTEST"));
    }
#endif
}

#if defined(MIDAS_POSIX_CRASH)
#include "port_crash.h"
#endif

#if defined(__APPLE__) && TARGET_OS_TV && defined(GE_VIDEO)
/* TV-002: UIKit must be running before SDL can make a window, so SDL2main's
 * main starts it and then calls the game's, which this header renames
 * SDL_main. */
#include <SDL3/SDL_main.h> /* UPS-002: SDL3's header supplies that main itself */
#endif

int main(int argc, char **argv)
{
#if defined(__APPLE__)
    /* MAC-003: a hidden run (the automated tools' games, the icon worker)
     * stays out of the Dock. SDL's hint alone does not do it in an app
     * bundle, and AppKit registers the app in SDL_Init, so this goes first. */
    if (portMacHintIsTrue(getenv("SDL_MAC_BACKGROUND_APP")))
    {
        portMacStayOutOfDock();
    }
    /* MAC-003: the weapon icon worker ends with its game, as prctl's
     * PR_SET_PDEATHSIG makes the Linux worker do; macOS has no such call. */
    if (getenv("GE_ICON_WORKER") != NULL)
    {
        portMacDieWithParent();
    }
#endif
    { /* before the first log line, so the tilde console's ring holds the
       * whole run from `ge: root:` onward (spec section 7) */
        extern void portConInit(void);
        portConInit();
    }
#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    { /* FORK-130, UPS-004: SDL's own pauses off before SDL's first call (port/web/lifecycle.c) */
        extern s32 portWebSwapYield(void);
        portWebSwapYield();
    }
#endif
#if defined(GE_TVOS) && defined(GE_VIDEO)
    { /* TV-004: GE_TVOS_LOG, a device run's log file, from the root's lines on */
        extern void portTvosOpenLog(void);
        portTvosOpenLog();
    }
#endif
    portInitRootDir(argv[0]);
    {   /* SOFT RESET: the game's globals at their boot values, before
         * anything writes one (softreset.c, docs/port/soft-reset.md) */
        portSoftResetBoot();
    }
#if defined(__APPLE__) && TARGET_OS_TV
    /* TV-002: a launched app's working folder is its bundle (read-only on the
     * Apple TV), a spawned one's the simulated device's data folder. The
     * game's relative files (screenshots, logs) belong in its root, which a
     * harness's copied executable makes its case folder, as on macOS. */
    if (sPortRootDir[0] != '\0' && chdir(sPortRootDir) != 0)
    {
        portConLogf("ge: root: could not make %s the working folder (%s)\n", sPortRootDir, strerror(errno));
    }
#endif
#ifdef GE_SAVE_TRANSFER
    { /* Apply staged imports before any settings, profiles or EEPROM are read. */
        extern int portSaveTransferStartup(int argc, char **argv);
        if (!portSaveTransferStartup(argc, argv)) return 1;
    }
#endif
    portMigrateIni();

    portLauncherProbes();

#ifdef _WIN32
    portDirectLaunchLog();
#endif
    atexit(portExitLine);

    /* Crash handlers and the stall watchdog are armed first, because everything
     * below (arena reservation, overlay check, SDL/GL, controller init) can
     * hang in a hooked process. The watchdog's 60 s boot grace covers all of
     * it. */
    portCrashHandlersArm();
#ifndef GE_VIDEO
    signal(SIGTERM, portQuitSignalHandler);
    signal(SIGINT, portQuitSignalHandler);
#endif
#ifdef _WIN32
    /* GE_STALLTEST=1: park the main thread here forever so the stall
     * watchdog's boot-grace path + loader-lock-free module naming can be
     * exercised on demand (expect STALL samples naming ntdll/KERNELBASE
     * and an exit 3 about 60 s in). Diagnostic only. A value of 2 or more
     * is pcsched.c's in-game park instead (the audio thread plays on).
     * GE_STALLTEST=exit (FORK-132) parks it inside exit() instead, in an exit
     * handler, where it holds the C runtime's exit lock: expect the dump and
     * an exit 3 a few seconds after the game is asked to leave (GE_FRAMES). */
    {
        const char *stallTest = getenv("GE_STALLTEST");

        if (stallTest != NULL && strcmp(stallTest, "exit") == 0) {
            portConLogf("ge: GE_STALLTEST: exit() will park the main thread\n");
            atexit(portStallTestExitHandler);
        } else if (stallTest != NULL && atol(stallTest) == 1) {   /* 1 only: 0 (and text) is off, as pcsched.c reads it */
            portConLogf("ge: GE_STALLTEST: parking the main thread\n");
            for (;;) {
                Sleep(1000);
            }
        }
    }
#endif

#ifdef GE_UPDATER
    { /* FORK-095: finish or undo an update, then check when midas.ini or
       * --update-now asks; it restarts the game itself after an install.
       * Before the arenas, so its buffers are gone before they are pinned. */
        extern void portUpdateStartup(int argc, char **argv);
        portUpdateStartup(argc, argv);
    }
#endif

    /* Pin both 64 MB arenas NOW (needed for Steam launches), while the
     * 2 GB space is still empty - see portAllocHighReserve (pcsched.c).
     * Same order as the lazy path used to produce (memp 0x20000000 hint
     * first, then the high arena from 0x30000000). On 64-bit this is also
     * what keeps the DL window [0x10000000,0x80000000) free of SDL/GL
     * mappings before the arenas claim it; a miss exits there. */
    {
        void *portGetMempArena(u32 *outsize);
        u32 arenasize;

        (void) portGetMempArena(&arenasize);
        portAllocHighReserve();
    }

#if defined(MIDAS_POSIX_CRASH)
    portCrashInit();
    if (portCrashTestMode(argc, argv)) return 0;
#endif
#ifdef _WIN32
    portCrashInit(portSehHandler);
    if (portCrashTestMode(argc, argv)) return 0;
    /* always-on: Steam's injected overlay is a prime suspect in crash
     * reports - say whether it is inside this process. GetModuleHandle
     * does not load anything. */
    portConLogf("ge: steam overlay: %s\n",
            GetModuleHandleA("gameoverlayrenderer.dll") != NULL ? "INJECTED (gameoverlayrenderer.dll)" : "no");
#endif

    printf("ge007 pc port: booting (GE_FRAMES=n limits the run)\n");
    fflush(stdout);
#ifdef GE_COMPARE
    { /* LP64-006: port_compare_math.c, `ge: compare: on` (never shipped) */
        extern void portCompareLogBuild(void);
        portCompareLogBuild();
    }
#endif

#if defined(__EMSCRIPTEN__) && defined(GE_VIDEO)
    { extern void portWebStartupProgress(const char *, unsigned, unsigned);
      portWebStartupProgress("Opening cartridge", 0, 0); }
#endif

    /* The user's ROM (port/src/romdata.c): argv[1] drag-and-drop /
     * --rom-file / GE_ROM / ge.ini [data] rom= / ./Data. After the arena
     * reservations (the ROM takes its own high mapping next), before
     * anything that will consume it. Phase A: parsed + logged only. */
    /* SOFT RESET lands here (portSoftResetJump, from the top of a game
     * frame): the game globals are put back to their boot values and the
     * boot runs again from the cart on - the window, GL, audio and input
     * stay up (softreset.c, docs/port/soft-reset.md) */
#ifdef __EMSCRIPTEN__
    /* FORK-130, UPS-004: no setjmp in a page. Emscripten makes every later call of
     * a function that calls setjmp a call through a pointer, and the build's pause
     * instrumentation covers direct calls only (cmake/emscripten.cmake): the whole
     * game runs under main. The soft reset is Windows only (softreset.c), so
     * nothing jumps back here. */
    if (0)
#else
    if (setjmp(sSoftResetJmp) != 0)
#endif
    {

        sSoftResets++;
        portSoftResetRestore(); /* the globals, the port hooks, the cart served again */
    }
    else
    {
        extern s32 romdataInit(int argc, char **argv);
        romdataInit(argc, argv);
        /* LP64-003: the arenas are reserved and the ROM image is in place,
         * and no ROM data is converted yet: prove all of it is above 4 GB */
        portLp64CheckAddressSpace();
#ifdef GE_VIDEO
        { extern const char *romdataPath(void);
          extern unsigned int romdataFingerprint(void);
          extern void portIconCacheInit(const char *, unsigned int);
          portIconCacheInit(romdataPath(),romdataFingerprint()); }
#endif
    }

    osInitialize();

    /* build the animation segment images from the compiled-in blobs BEFORE
     * the game's alloc_load_expand_ani_table copies/fixes them up */
    {
        extern void portAnimDataInit(void);
        portAnimDataInit();
    }


#ifdef GE_VIDEO
    if (sSoftResets == 0)
    {
        videoInit();
        /* Exercise the real native About dialog in isolated distribution audits. */
        if (getenv("GE_ABOUT")) {
            extern void portAboutOpen(void);
            portAboutOpen();
        }
    }
#endif

#ifdef __EMSCRIPTEN__
    { extern void portWebCheckLayout(void); portWebCheckLayout(); }
#ifdef GE_VIDEO
    { extern void portWebPrepareShaders(void); portWebPrepareShaders(); }
#endif
#endif

    {
        portSoftResetCheckpoint(sSoftResets > 0);
    }
    mainproc(NULL);

    /* mainproc only returns if the game's main loop exits */
    printf("ge007 pc port: game loop returned - clean exit\n");
    return 0;
}
