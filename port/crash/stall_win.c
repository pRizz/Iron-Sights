/* What a freeze looks like, for the stall watchdog (port/src/main.c,
 * FORK-094): the main thread's stack and that of each thread that asked to be
 * watched. The main thread often only waits for the render thread, so its
 * stack alone would not say what is stuck. */
#include <windows.h>
#include <string.h>
#include "port_crash.h"
#include "port_modal.h"

typedef struct WatchedThread {
    const char *name;
    const int *busy;
    HANDLE handle;
    DWORD id;
} WatchedThread;

static SRWLOCK sLock = SRWLOCK_INIT;
static WatchedThread sWatched[PORT_STALL_THREADS - 1]; /* the main thread has the other place */

/* Called by a thread as it starts. NAME, a literal, keeps one place: the
 * render thread started again after a settings change replaces the old one.
 * *BUSY is nonzero while the thread is on a job. */
void portStallWatchThread(const char *name, const int *busy)
{
    HANDLE self;

    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                         &self, 0, FALSE, DUPLICATE_SAME_ACCESS)) return;
    AcquireSRWLockExclusive(&sLock);
    for (int i = 0; i < PORT_STALL_THREADS - 1; i++) {
        WatchedThread *slot = &sWatched[i];
        if (slot->name != NULL && strcmp(slot->name, name) != 0) continue;
        if (slot->handle != NULL) CloseHandle(slot->handle);
        slot->name = name;
        slot->busy = busy;
        slot->handle = self;
        slot->id = GetCurrentThreadId();
        self = NULL;
        break;
    }
    ReleaseSRWLockExclusive(&sLock);
    if (self != NULL) CloseHandle(self);
}

/* The thread is stopped only while its stack is read, and nothing here
 * allocates or prints meanwhile: it may hold the heap's or stdio's lock. */
static void walkThread(const char *name, HANDLE handle, DWORD id, PortStallThread *out)
{
    CONTEXT context;

    out->name = name;
    out->id = id;
    out->busy = 0;
    out->n = 0;
    memset(&context, 0, sizeof(context));
    context.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
    if (SuspendThread(handle) == (DWORD)-1) return; /* it has ended */
    if (GetThreadContext(handle, &context)) {
        out->n = portCrashWalk(&context, out->frames, PORT_STALL_FRAMES);
    }
    ResumeThread(handle);
}

static unsigned int secondsSinceLaunch(void)
{
    FILETIME created, exited, kernel, user, now;
    ULARGE_INTEGER from, to;

    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return 0;
    GetSystemTimeAsFileTime(&now);
    from.LowPart = created.dwLowDateTime;
    from.HighPart = created.dwHighDateTime;
    to.LowPart = now.dwLowDateTime;
    to.HighPart = now.dwHighDateTime;
    return to.QuadPart < from.QuadPart ? 0 : (unsigned int)((to.QuadPart - from.QuadPart) / 10000000u);
}

const PortStallReport *portStallCapture(HANDLE main_thread, const char *why)
{
    static PortStallReport report; /* the reporting thread may outlive the call */

    report.why = why;
    report.seconds = secondsSinceLaunch();
    portSlowStepOverdue(report.overdue, sizeof(report.overdue));
    report.count = 0;
    walkThread("main", main_thread, GetThreadId(main_thread), &report.threads[report.count++]);
    AcquireSRWLockExclusive(&sLock);
    for (int i = 0; i < PORT_STALL_THREADS - 1; i++) {
        const WatchedThread *slot = &sWatched[i];
        if (slot->handle == NULL) continue;
        walkThread(slot->name, slot->handle, slot->id, &report.threads[report.count]);
        report.threads[report.count++].busy = *slot->busy != 0;
    }
    ReleaseSRWLockExclusive(&sLock);
    return &report;
}
