/* Windows-only reporting. No SDK import library or mandatory DLL dependency. */
#define WIN32_LEAN_AND_MEAN
#include <wchar.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "port_crash.h"
#include "port_modal.h"
#include "port_pools.h"
#include "port_buildinfo.h"
#include "port_build_arch.h"
#include "port_sentry_config.h"

static wchar_t sRoot[MAX_PATH], sIni[MAX_PATH], sDatabase[MAX_PATH];
static int sPreference = 1, sSuppressed, sActive;
static LPTOP_LEVEL_EXCEPTION_FILTER sLocalFilter, sSdkFilter;
extern void portConLogf(const char *format, ...);

/* Only traverse this dedicated SDK cache; never follow junctions/symlinks. */
static void clearDatabase(const wchar_t *directory)
{
    WIN32_FIND_DATAW entry;
    wchar_t pattern[MAX_PATH], child[MAX_PATH];
    if (!directory[0] || wcslen(directory) + 4 >= MAX_PATH) return;
    DWORD attributes = GetFileAttributesW(directory);
    if (attributes == INVALID_FILE_ATTRIBUTES || (attributes & FILE_ATTRIBUTE_REPARSE_POINT)) return;
    swprintf(pattern, MAX_PATH, L"%ls\\*", directory);
    HANDLE search = FindFirstFileW(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) return;
    do {
        if (!wcscmp(entry.cFileName, L".") || !wcscmp(entry.cFileName, L"..")) continue;
        if (wcslen(directory) + wcslen(entry.cFileName) + 2 >= MAX_PATH) continue;
        swprintf(child, MAX_PATH, L"%ls\\%ls", directory, entry.cFileName);
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) continue;
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            clearDatabase(child);
            RemoveDirectoryW(child);
        } else {
            DeleteFileW(child);
        }
    } while (FindNextFileW(search, &entry));
    FindClose(search);
}

#ifdef MIDAS_SENTRY_ENABLED
#include <sentry.h>

#define SENTRY_FUNCTIONS(X) \
    X(sentry_options_new) X(sentry_options_set_dsn) X(sentry_options_set_debug) \
    X(sentry_options_set_database_pathw) X(sentry_options_set_handler_pathw) \
    X(sentry_options_set_release) X(sentry_options_set_environment) \
    X(sentry_options_set_auto_session_tracking) X(sentry_options_set_require_user_consent) \
    X(sentry_options_set_crash_reporting_mode) X(sentry_options_set_symbolize_stacktraces) \
    X(sentry_options_set_cache_keep) X(sentry_options_set_cache_max_items) \
    X(sentry_options_set_cache_max_size) X(sentry_options_set_cache_max_age) \
    X(sentry_options_set_http_retry) X(sentry_options_set_transfer_timeout) \
    X(sentry_options_set_shutdown_timeout) X(sentry_options_set_on_crash) \
    X(sentry_init) X(sentry_close) X(sentry_user_consent_give) X(sentry_user_consent_revoke) \
    X(sentry_set_tag) \
    X(sentry_value_new_object) X(sentry_value_new_int32) X(sentry_value_set_by_key) \
    X(sentry_value_new_string) X(sentry_value_new_list) X(sentry_value_append) \
    X(sentry_value_new_bool) X(sentry_value_new_thread) X(sentry_value_set_stacktrace) \
    X(sentry_event_add_thread) \
    X(sentry_value_new_message_event) X(sentry_capture_event) X(sentry_flush)
#define DECLARE(name) static __typeof__(&name) p_##name;
SENTRY_FUNCTIONS(DECLARE)
#undef DECLARE
static HMODULE sSdk;

static int loadSdk(void)
{
    wchar_t path[MAX_PATH];
    if (sSdk) return 1;
    swprintf(path, MAX_PATH, L"%lssentry.dll", sRoot);
    HMODULE maybe_sdk = LoadLibraryExW(path, NULL,
        LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (!maybe_sdk) return 0;
#define RESOLVE(name) \
    p_##name = (__typeof__(p_##name))GetProcAddress(maybe_sdk, #name); \
    if (!p_##name) { FreeLibrary(maybe_sdk); return 0; }
    SENTRY_FUNCTIONS(RESOLVE)
#undef RESOLVE
    /* Keep the module loaded: filters can retain code pointers after shutdown. */
    sSdk = maybe_sdk;
    return 1;
}

/* The faulting thread, the exception and the frames the game's own unwinder
 * finds. Sentry's walk left issue #29's call through a null pointer with no
 * frame and no thread name; these name its caller. */
static void addFault(sentry_value_t details, const EXCEPTION_POINTERS *exception)
{
    const EXCEPTION_RECORD *record = exception->ExceptionRecord;
    char frames[12][PORT_CRASH_FRAME_TEXT], text[64];
    sentry_value_t list = p_sentry_value_new_list();
    int n = portCrashFrameText(exception->ContextRecord, frames, 12);

    p_sentry_value_set_by_key(details, "thread", p_sentry_value_new_string(portCrashThreadLabel()));
    snprintf(text, sizeof(text), "0x%08lx", (unsigned long)record->ExceptionCode);
    p_sentry_value_set_by_key(details, "code", p_sentry_value_new_string(text));
    if (record->ExceptionCode == EXCEPTION_ACCESS_VIOLATION && record->NumberParameters >= 2) {
        const ULONG_PTR kind = record->ExceptionInformation[0];
        snprintf(text, sizeof(text), "%s of 0x%llx",
            kind == 0 ? "READ" : kind == 8 ? "EXECUTE" : "WRITE",
            (unsigned long long)record->ExceptionInformation[1]);
        p_sentry_value_set_by_key(details, "access", p_sentry_value_new_string(text));
    }
    for (int i = 0; i < n; i++) p_sentry_value_append(list, p_sentry_value_new_string(frames[i]));
    p_sentry_value_set_by_key(details, "frames", list);
}

/* How full the game's fixed pools are (port_pools.h, FORK-146), a line each. */
static void addPools(sentry_value_t details)
{
    static char pools[24][PORT_POOL_TEXT]; /* not on a stack that may have overflowed */
    sentry_value_t list = p_sentry_value_new_list();
    const int n = portPoolText(pools, 24);

    for (int i = 0; i < n; i++) p_sentry_value_append(list, p_sentry_value_new_string(pools[i]));
    p_sentry_value_set_by_key(details, "pools", list);
}

/* Where the game was: every report's extra data starts with these. */
static sentry_value_t gameDetails(void)
{
    extern int current_menu, g_StageNum;
    extern unsigned int g_PortFramesPumped;
    sentry_value_t details = p_sentry_value_new_object();
    p_sentry_value_set_by_key(details, "stage", p_sentry_value_new_int32(g_StageNum));
    p_sentry_value_set_by_key(details, "menu", p_sentry_value_new_int32(current_menu));
    p_sentry_value_set_by_key(details, "frame", p_sentry_value_new_int32(g_PortFramesPumped));
    return details;
}

static sentry_value_t crashContext(const sentry_ucontext_t *context,
    sentry_value_t event, sentry_hint_t *hint, void *data)
{
    (void)hint; (void)data;
    sentry_value_t details = gameDetails();
    if (context && context->exception_ptrs.ExceptionRecord && context->exception_ptrs.ContextRecord) {
        addFault(details, &context->exception_ptrs);
    }
    addPools(details);
    p_sentry_value_set_by_key(event, "extra", details);
    return event;
}

static LONG WINAPI reportException(EXCEPTION_POINTERS *exception)
{
    /* The local StackWalk64 logger must receive a copy of the CPU context. */
    if (sLocalFilter) sLocalFilter(exception);
    if (sActive && sSdkFilter) return sSdkFilter(exception);
    return EXCEPTION_EXECUTE_HANDLER;
}

static void startReporting(void)
{
    wchar_t handler[MAX_PATH];
    const char *maybe_dsn = getenv("GE_SENTRY_DSN");
    const char *maybe_environment = getenv("GE_SENTRY_ENVIRONMENT");
    if (!maybe_dsn) maybe_dsn = MIDAS_SENTRY_DSN;
    if (sActive || !sPreference || sSuppressed || !maybe_dsn[0] || !loadSdk()) return;
    swprintf(handler, MAX_PATH, L"%lssentry-crash.exe", sRoot);
    if (GetFileAttributesW(handler) == INVALID_FILE_ATTRIBUTES) return;
    sentry_options_t *options = p_sentry_options_new();
    p_sentry_options_set_dsn(options, maybe_dsn);
    p_sentry_options_set_debug(options, getenv("GE_SENTRY_DEBUG") != NULL);
    p_sentry_options_set_database_pathw(options, sDatabase);
    p_sentry_options_set_handler_pathw(options, handler);
    p_sentry_options_set_release(options, "iron-sights@" PORT_BUILD_SHA);
    p_sentry_options_set_environment(options, maybe_environment ? maybe_environment :
        (PORT_BUILD_CI ? "windows-release" : "windows-local"));
    p_sentry_options_set_auto_session_tracking(options, 0);
    p_sentry_options_set_require_user_consent(options, 1);
    p_sentry_options_set_crash_reporting_mode(options, SENTRY_CRASH_REPORTING_MODE_NATIVE);
    p_sentry_options_set_symbolize_stacktraces(options, 0);
    p_sentry_options_set_cache_keep(options, SENTRY_CACHE_KEEP_OFFLINE);
    p_sentry_options_set_cache_max_items(options, 10);
    p_sentry_options_set_cache_max_size(options, 5 * 1024 * 1024);
    p_sentry_options_set_cache_max_age(options, 7 * 24 * 60 * 60);
    p_sentry_options_set_http_retry(options, 1);
    p_sentry_options_set_transfer_timeout(options, 2000);
    p_sentry_options_set_shutdown_timeout(options, 2000);
    p_sentry_options_set_on_crash(options, crashContext, NULL);
    if (p_sentry_init(options) != 0) {
        portConLogf("ge: crash reporting unavailable; local diagnostics remain enabled\n");
        return;
    }
    sActive = 1;
    p_sentry_set_tag("build_dirty", PORT_BUILD_DIRTY ? "true" : "false");
    p_sentry_set_tag("build_time", PORT_BUILD_TIME);
    p_sentry_set_tag("build_number", PORT_BUILD_STRING);
    if (PORT_BUILD_RUN_URL[0]) p_sentry_set_tag("build_run", PORT_BUILD_RUN_URL);
    /* "i686" or "x86_64", as the Linux reports say (WIN64-003). */
    p_sentry_set_tag("architecture", portBuildArchitecture());
    p_sentry_user_consent_give();
    sSdkFilter = SetUnhandledExceptionFilter(reportException);
    portConLogf("ge: crash reporting ON (Sentry); opt out in Iron Sights > System > Crash Reporting or [diagnostics] crash_reporting=0\n");
}
#endif

void portCrashShutdown(void)
{
#ifdef MIDAS_SENTRY_ENABLED
    if (!sActive) return;
    sActive = 0;
    sSdkFilter = NULL;
    p_sentry_close();
    SetUnhandledExceptionFilter(sLocalFilter);
#endif
}

void portCrashInit(LPTOP_LEVEL_EXCEPTION_FILTER local_filter)
{
    sLocalFilter = local_filter;
    DWORD length = GetModuleFileNameW(NULL, sRoot, MAX_PATH);
    if (!length || length >= MAX_PATH - 40) return;
    wchar_t *slash = wcsrchr(sRoot, L'\\');
    if (!slash) return;
    slash[1] = 0;
    swprintf(sIni, MAX_PATH, L"%lsmidas.ini", sRoot);
    /* Dedicated, executable-relative directory: test copies cannot share queues. */
    swprintf(sDatabase, MAX_PATH, L"%lsData\\CrashReports", sRoot);
    wchar_t data[MAX_PATH];
    swprintf(data, MAX_PATH, L"%lsData", sRoot);
    CreateDirectoryW(data, NULL);
    sPreference = GetPrivateProfileIntW(L"diagnostics", L"crash_reporting", 1, sIni) != 0;
    if ((GetFileAttributesW(data) & FILE_ATTRIBUTE_REPARSE_POINT) ||
        (GetFileAttributesW(sDatabase) != INVALID_FILE_ATTRIBUTES &&
         (GetFileAttributesW(sDatabase) & FILE_ATTRIBUTE_REPARSE_POINT))) return;
    const char *maybe_override = getenv("GE_CRASH_REPORTING");
    sSuppressed = (maybe_override && !strcmp(maybe_override, "0")) ||
        getenv("GE_HAND_GALLERY") != NULL || getenv("GE_NOINISAVE") != NULL ||
        getenv("GE_NOINPUT") != NULL;
    if (!sPreference) clearDatabase(sDatabase);
#ifdef MIDAS_SENTRY_ENABLED
    startReporting();
#endif
    atexit(portCrashShutdown);
    portConLogf("ge: crash reporting preference=%s active=%d\n", sPreference ? "ON" : "OFF", sActive);
}

int portCrashOptionGet(const char *key, int *out)
{
    if (strcmp(key, "crash_reporting")) return 0;
    *out = sPreference;
    return 1;
}

int portCrashOptionSet(const char *key, int value)
{
    if (strcmp(key, "crash_reporting")) return 0;
    int saved = sIni[0] && WritePrivateProfileStringW(L"diagnostics", L"crash_reporting", value ? L"1" : L"0", sIni);
    if (!saved && value) return 0;
    if (!saved) portConLogf("ge: unable to save crash-reporting opt-out; reporting is OFF for this run\n");
    sPreference = value != 0;
    if (!sPreference) {
#ifdef MIDAS_SENTRY_ENABLED
        if (sActive) p_sentry_user_consent_revoke();
#endif
        portCrashShutdown();
        clearDatabase(sDatabase);
    } else {
#ifdef MIDAS_SENTRY_ENABLED
        startReporting();
#endif
    }
    return 1;
}

#ifdef MIDAS_SENTRY_ENABLED
/* One thread of a freeze: a stack trace Sentry resolves with the release's
 * symbols, and the same frames as text for a module it has no symbols for. */
static void addStallThread(sentry_value_t event, sentry_value_t details, const PortStallThread *thread, int is_stuck)
{
    sentry_value_t value = p_sentry_value_new_thread(thread->id, thread->name);
    sentry_value_t list = p_sentry_value_new_list();
    void *addresses[PORT_STALL_FRAMES];

    for (int i = 0; i < thread->n; i++) {
        char text[PORT_CRASH_FRAME_TEXT];
        addresses[i] = (void *)(uintptr_t)thread->frames[i];
        portCrashAddressText(thread->frames[i], text);
        p_sentry_value_append(list, p_sentry_value_new_string(text));
    }
    /* The current thread is the one Sentry shows first and groups by. */
    p_sentry_value_set_by_key(value, "current", p_sentry_value_new_bool(is_stuck));
    p_sentry_value_set_by_key(value, "crashed", p_sentry_value_new_bool(0));
    if (thread->n > 0) p_sentry_value_set_stacktrace(value, addresses, (size_t)thread->n);
    p_sentry_event_add_thread(event, value);
    p_sentry_value_set_by_key(details, thread->name, list);
}

static DWORD WINAPI reportStallWorker(void *argument)
{
    const PortStallReport *report = argument;
    sentry_value_t event = p_sentry_value_new_message_event(SENTRY_LEVEL_ERROR,
        "watchdog", "Game watchdog detected a persistent stall");
    sentry_value_t details = gameDetails();
    int stuck = 0;

    /* A thread still on a job after seconds without a frame is the stuck one,
     * and the main thread only waits for it; with none, it is the main thread. */
    for (int i = 1; i < report->count && !stuck; i++) if (report->threads[i].busy) stuck = i;
    p_sentry_value_set_by_key(details, "stuck", p_sentry_value_new_string(report->threads[stuck].name));
    p_sentry_value_set_by_key(details, "why", p_sentry_value_new_string(report->why));
    p_sentry_value_set_by_key(details, "seconds", p_sentry_value_new_int32((int32_t)report->seconds));
    if (report->overdue[0]) p_sentry_value_set_by_key(details, "overdue", p_sentry_value_new_string(report->overdue));
    for (int i = 0; i < report->count; i++) addStallThread(event, details, &report->threads[i], i == stuck);
    addPools(details);
    p_sentry_value_set_by_key(event, "extra", details);
    p_sentry_capture_event(event);
    p_sentry_flush(1000);
    return 0;
}
#endif

void portCrashReportStall(const PortStallReport *report)
{
    (void)report;
#ifdef MIDAS_SENTRY_ENABLED
    if (!sActive) return;
    /* The stalled thread may hold a heap/SDK lock. Bound the reporting attempt
     * so the existing watchdog can still exit even if SDK work cannot finish. */
    HANDLE maybe_worker = CreateThread(NULL, 0, reportStallWorker, (void *)report, 0, NULL);
    if (maybe_worker) {
        WaitForSingleObject(maybe_worker, 1500);
        CloseHandle(maybe_worker);
    }
#endif
}

__attribute__((noinline)) static void testCrashFault(volatile int *address)
{
    *address = 42; /* Intentional ROM-free crash: verify this source line in Sentry. */
}

__attribute__((noinline)) static void testCrashNullCall(void (*volatile function)(void))
{
    function();
}

/* --test-crash-null-call-thread: the same crash on a named thread that is
 * not main, as issue #29's was, so the report's thread line is checked. */
static DWORD WINAPI testCrashThread(void *unused)
{
    typedef HRESULT (WINAPI *SetDescriptionFn)(HANDLE thread, PCWSTR description);
    HMODULE kernel = GetModuleHandleA("kernel32.dll");
    SetDescriptionFn set_description = kernel
        ? (SetDescriptionFn)(void *)GetProcAddress(kernel, "SetThreadDescription") : NULL;
    (void)unused;
    if (set_description) set_description(GetCurrentThread(), L"ge-test-crash");
    testCrashNullCall(NULL);
    return 0;
}

/* --test-stall-reporting: a freeze as the game's own usually is, the main
 * thread waiting and the render thread stuck. The watchdog must find it. */
__attribute__((noinline)) static void testStallRender(void)
{
    for (;;) Sleep(1000);
}

static DWORD WINAPI testStallThread(void *ready)
{
    static const int busy = 1;
    portStallWatchThread("ge-render", &busy);
    SetEvent((HANDLE)ready);
    testStallRender();
    return 0;
}

__attribute__((noinline)) static void testStallMain(void)
{
    extern unsigned int g_PortFramesPumped;
    HANDLE ready = CreateEventA(NULL, TRUE, FALSE, NULL);
    HANDLE thread = CreateThread(NULL, 0, testStallThread, ready, 0, NULL);

    if (thread) WaitForSingleObject(ready, INFINITE);
    g_PortFramesPumped = 1; /* past the watchdog's 60 s of grace before a first frame */
    for (;;) Sleep(1000);
}

/* --test-stall-slow-step: a slow step longer than the watchdog's patience but
 * within its own time, which must not end the game, then one that never
 * returns, which must, once its time is over. */
__attribute__((noinline)) static void testStallSlowStep(void)
{
    extern unsigned int g_PortFramesPumped;
    g_PortFramesPumped = 1;
    int step = portSlowStepBegin("testing a slow step", 30);
    Sleep(9000);
    portSlowStepEnd(step);
    portConLogf("ge: slow step test: still running after 9 s\n");
    portSlowStepBegin("testing a stuck step", 4);
    for (;;) Sleep(1000);
}

int portCrashTestMode(int argc, char **argv)
{
    int wanted = 0;
    for (int i = 1; i < argc; i++) wanted |= strstr(argv[i], "--test-crash-") == argv[i];
    if (wanted) { /* a pool for the report to carry; none is in use this early */
        portPoolUse("crash test", 30, 100);
        portPoolUse("crash test", 20, 100);
        portPoolExhausted("crash test", 90);
    }
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--test-stall-reporting")) {
            portConLogf("ge: intentional stall test active=%d\n", sActive);
            testStallMain(); /* the watchdog ends the process */
        }
        if (!strcmp(argv[i], "--test-stall-slow-step")) testStallSlowStep();
        if (!strcmp(argv[i], "--test-crash-reporting") || !strcmp(argv[i], "--test-crash-reporting-optout")) {
            if (!strcmp(argv[i], "--test-crash-reporting-optout")) portCrashOptionSet("crash_reporting", 0);
            portConLogf("ge: intentional crash reporting test active=%d release=iron-sights@%s\n", sActive, PORT_BUILD_SHA);
            SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
            testCrashFault((volatile int *)(uintptr_t)1);
        }
        if (!strcmp(argv[i], "--test-crash-null-call") || !strcmp(argv[i], "--test-crash-null-call-thread")) {
            /* A call through a null pointer (issue #29's crash): the dumps
             * and the report must still name this line as the caller
             * (testCrashNullCall's call is a tail jump, so its own frame
             * does not appear). */
            portConLogf("ge: intentional null-call crash test active=%d\n", sActive);
            SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
            if (!strcmp(argv[i], "--test-crash-null-call-thread")) {
                HANDLE thread = CreateThread(NULL, 0, testCrashThread, NULL, 0, NULL);
                if (thread) WaitForSingleObject(thread, INFINITE);
            }
            testCrashNullCall(NULL);
        }
        if (!strcmp(argv[i], "--check-crash-reporting")) {
            portConLogf("ge: crash reporting check active=%d preference=%d\n", sActive, sPreference);
            return 1;
        }
    }
    return 0;
}
