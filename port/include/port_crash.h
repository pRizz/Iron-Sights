#ifndef PORT_CRASH_H
#define PORT_CRASH_H

#ifdef _WIN32
#include <windows.h>
#include "port_win_context.h"
void portCrashInit(LPTOP_LEVEL_EXCEPTION_FILTER local_filter);
/* port/src/main.c's crash dumps, for the Sentry report: the current thread
 * ("thread 123 (not main, ge-render)") and CONTEXT's frames as text. */
#define PORT_CRASH_FRAME_TEXT 64
const char *portCrashThreadLabel(void);
int portCrashFrameText(const CONTEXT *context, char (*text)[PORT_CRASH_FRAME_TEXT], int max);
/* One address as those frames are written, "module+0xoffset". */
void portCrashAddressText(PortWinAddr address, char *text);
/* A stopped thread's stack from CONTEXT, the innermost address first. */
int portCrashWalk(const CONTEXT *context, PortWinAddr *frames, int max);

/* A freeze, as the stall watchdog found it (port/crash/stall_win.c). */
#define PORT_STALL_FRAMES 24
#define PORT_STALL_THREADS 4
typedef struct PortStallThread {
    const char *name;
    unsigned long id;
    int busy; /* in the middle of a job; always 0 for the main thread */
    int n;
    PortWinAddr frames[PORT_STALL_FRAMES];
} PortStallThread;
typedef struct PortStallReport {
    const char *why;
    unsigned int seconds; /* since the game was launched */
    char overdue[64]; /* a slow step past its time (port_modal.h), or "" */
    int count;
    PortStallThread threads[PORT_STALL_THREADS]; /* the main thread first */
} PortStallReport;
void portStallWatchThread(const char *name, const int *busy);
const PortStallReport *portStallCapture(HANDLE main_thread, const char *why);
void portCrashReportStall(const PortStallReport *report);
#elif (defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__)
void portCrashInit(void);
#endif
#if defined(_WIN32) || ((defined(__linux__) || defined(__APPLE__)) && !defined(__EMSCRIPTEN__))
void portCrashShutdown(void);
int portCrashOptionGet(const char *key, int *out);
int portCrashOptionSet(const char *key, int value);
int portCrashTestMode(int argc, char **argv);
#endif

#endif
