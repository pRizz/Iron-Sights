/**
 * GoldenEye PC port entry point.
 *
 * Phase 1 (docs/port/PORT-PLAN.md): prove the game code LINKS and main()
 * runs. The N64 boot chain (boot.c -> init.c mainproc) is replaced here;
 * Phase 2 wires romdata loading, the fake scheduler, and the main-loop
 * collapse per the PD port's shape (pdmain.c/pdsched.c analysis in
 * docs/port/pd-port-architecture.md).
 */
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <stdarg.h>
#include <ultra64.h>
#include "port_modal.h"
#include "port_lp64.h" /* LP64-003: portLp64CheckAddressSpace */
#ifdef _WIN32
#include <direct.h>   /* _mkdir: portLogPath */
#else
#include <sys/stat.h> /* mkdir: portLogPath */
#endif

/* port_console.c: same output as the fprintf(stderr, ...) this replaced,
 * plus a silent copy in the tilde console ring (spec section 7). */
extern void portConLogf(const char *fmt, ...);

#ifdef _WIN32
#include <windows.h>
#include <dbghelp.h>
#include <string.h> /* strlen: portCrashThreadLabel */
#include <io.h> /* _dup2/_fileno: portDirectLaunchLog */
#include "port_crash.h"
#include "port_pools.h" /* portPoolText */
#include "port_win_context.h" /* WIN64-001: registers, addresses and PE offsets by width */

/* Windows backtrace via dbghelp (SEH catches faults signal() misses on
 * MinGW). addr2line -e build_win/IronSights.exe on the printed addresses.
 *
 * Rare-logo crash diagnostic (guMtxF2L +0x6a, video-only): also prints the
 * fault address + access type, an EBP-chain walk (StackWalk64 stalls without
 * symbols), the memp arena bounds, and the title-sequence matrix pointers so
 * a wild write target can be told apart from a corrupted pointer/index. */
static int portPtrReadable(const void *p, size_t n)
{
    MEMORY_BASIC_INFORMATION mbi;
    if (!VirtualQuery(p, &mbi, sizeof(mbi))) return 0;
    if (mbi.State != MEM_COMMIT || (mbi.Protect & (PAGE_NOACCESS | PAGE_GUARD))) return 0;
    return (const char *) p + n <= (const char *) mbi.BaseAddress + mbi.RegionSize;
}

/* Crash output tee: a launch with no console (the GUI-subsystem exe) would
 * lose the whole dump. Mirror every crash line into Data/Logs/crash.log
 * (unbuffered, as the process is dying). */
const char *portLogPath(const char *name);
static FILE *sCrashLog;

static FILE *crashLogFile(void)
{
    if (sCrashLog == NULL) {
        sCrashLog = fopen(portLogPath("crash.log"), "w");
        if (sCrashLog != NULL) {
            setvbuf(sCrashLog, NULL, _IONBF, 0);
        }
    }
    return sCrashLog;
}

static void crashPrintf(const char *fmt, ...)
{
    va_list ap;
    FILE *f = crashLogFile();

    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    if (f != NULL) {
        va_start(ap, fmt);
        vfprintf(f, fmt, ap);
        va_end(ap);
    }
}

/* Name the module that owns an address (stalls often sit under injected DLLs
 * such as gameoverlayrenderer), using VirtualQuery's AllocationBase as the
 * module handle. This is deliberately loader-lock-free: GetModuleFileNameA
 * takes the loader lock, and the watchdog calls this with the main thread
 * suspended, possibly while it holds that lock, so the name is read straight
 * from the mapped image's PE export directory (the exe is matched by its base
 * via GetModuleHandle(NULL)). Every read is bounds-checked and nothing here can
 * block; an unnamed image prints "?" with the absolute address kept as the
 * offset. */
static const char *portModuleFor(PortWinAddr addr, PortWinAddr *offset)
{
    static char name[64];
    MEMORY_BASIC_INFORMATION mbi;
    const unsigned char *base;
    unsigned long pe, expRva, nameRva, i;

    *offset = addr;
    if (!VirtualQuery((void *) (uintptr_t) addr, &mbi, sizeof(mbi)) || mbi.AllocationBase == NULL) {
        return "?";
    }
    base = (const unsigned char *) mbi.AllocationBase;
    if ((HMODULE) mbi.AllocationBase == GetModuleHandleA(NULL)) {
        *offset = addr - (PortWinAddr) (uintptr_t) base;
        return "IronSights.exe";
    }
    if (!portPtrReadable(base, 0x40) || base[0] != 'M' || base[1] != 'Z') {
        return "?";
    }
    pe = *(const unsigned long *) (base + 0x3C);
    /* "PE\0\0" + COFF(20) + optional header: DataDirectory[EXPORT] sits at
     * pe+0x78 in a PE32 image and pe+0x88 in a PE32+ one; a process maps
     * only images of its own width (port_win_context.h) */
    if (pe > 0x1000 || !portPtrReadable(base + pe, PORT_WIN_PE_EXPORT_DIR + 8) ||
        *(const unsigned long *) (base + pe) != 0x00004550ul ||
        *(const unsigned short *) (base + pe + 0x18) != PORT_WIN_PE_MAGIC) {
        return "?";
    }
    expRva = *(const unsigned long *) (base + pe + PORT_WIN_PE_EXPORT_DIR);
    if (expRva == 0 || !portPtrReadable(base + expRva, 0x28)) {
        return "?";
    }
    nameRva = *(const unsigned long *) (base + expRva + 0x0C);
    if (nameRva == 0 || !portPtrReadable(base + nameRva, sizeof(name))) {
        return "?";
    }
    for (i = 0; i < sizeof(name) - 1 && base[nameRva + i] != '\0'; i++) {
        name[i] = (char) base[nameRva + i];
    }
    name[i] = '\0';
    *offset = addr - (PortWinAddr) (uintptr_t) base;
    return name;
}

/* The faulting thread, for the dumps: its id, whether it is the game's main
 * thread, and the description its creator gave it (SDL names its threads;
 * GetThreadDescription exists from Windows 10 1607). Issue #29's crash came
 * from a thread the dumps could not name. Both are looked up at start-up, so
 * a dump takes no loader lock for them. */
typedef HRESULT (WINAPI *PortGetThreadDescriptionFn)(HANDLE thread, PWSTR *description);
static PortGetThreadDescriptionFn s_PortGetThreadDescription;
static DWORD s_PortMainThreadId;

static void portCrashThreadInit(void)
{
    HMODULE kernel = GetModuleHandleA("kernel32.dll");

    s_PortMainThreadId = GetCurrentThreadId();
    s_PortGetThreadDescription = kernel != NULL
        ? (PortGetThreadDescriptionFn) (void *) GetProcAddress(kernel, "GetThreadDescription") : NULL;
}

/* An access violation's first parameter: 0 read, 1 write, 8 execute (DEP or
 * a jump to an unmapped page, such as a call through a null pointer, which
 * the dumps used to print as a WRITE). */
static const char *portAccessKind(ULONG_PTR kind)
{
    return kind == 0 ? "READ" : kind == 8 ? "EXECUTE" : "WRITE";
}

/* Also named in each Sentry report (port_crash.h). */
const char *portCrashThreadLabel(void)
{
    static char label[96];
    const DWORD id = GetCurrentThreadId();
    PWSTR wide = NULL;
    size_t n;

    snprintf(label, sizeof(label), "thread %lu (%s", (unsigned long) id,
             id == s_PortMainThreadId ? "main" : "not main");
    n = strlen(label);
    if (s_PortGetThreadDescription != NULL && SUCCEEDED(s_PortGetThreadDescription(GetCurrentThread(), &wide))
        && wide != NULL) {
        size_t i;
        if (wide[0] != 0 && n + 4 < sizeof(label)) {
            label[n++] = ',';
            label[n++] = ' ';
            for (i = 0; wide[i] != 0 && n + 2 < sizeof(label); i++) {
                label[n++] = (wide[i] >= 32 && wide[i] < 127) ? (char) wide[i] : '?';
            }
        }
        LocalFree(wide);
    }
    label[n++] = ')';
    label[n] = '\0';
    return label;
}

#ifdef _WIN64
/* x64 code keeps no frame chain the walks below can follow: system DLLs omit
 * the frame pointer, and MinGW's RBP points into its frame rather than at the
 * saved RBP. So at 64 bits they walk with the unwind tables (.pdata) instead,
 * from a copy of START, writing up to MAX addresses (RIP first) and returning
 * how many. A function without an entry is a leaf, whose return address is
 * the top stack slot. WIN64-001. */
static int portUnwindStack(const CONTEXT *start, PortWinAddr *frames, int max)
{
    CONTEXT ctx = *start;
    int n = 0;

    /* A call through a null pointer faults with RIP 0. It has no unwind entry,
     * so the leaf rule below gives its caller; stopping at RIP 0 first left
     * the dumps of issue #29's crash with no frames at all. */
    while (n < max && (ctx.Rip != 0 || n == 0)) {
        DWORD64 imageBase = 0;
        DWORD64 previousRsp = ctx.Rsp;
        PRUNTIME_FUNCTION fn;

        frames[n++] = ctx.Rip;
        if (!portPtrReadable((void *) (uintptr_t) ctx.Rsp, sizeof(DWORD64))) break;
        fn = RtlLookupFunctionEntry(ctx.Rip, &imageBase, NULL);
        if (fn == NULL) {
            ctx.Rip = *(DWORD64 *) (uintptr_t) ctx.Rsp;
            ctx.Rsp += sizeof(DWORD64);
        } else {
            void *handlerData = NULL;
            DWORD64 establisher = 0;
            RtlVirtualUnwind(UNW_FLAG_NHANDLER, imageBase, ctx.Rip, fn, &ctx, &handlerData, &establisher, NULL);
        }
        if (ctx.Rsp <= previousRsp) break; /* the stack grows down; a caller's frame is higher */
    }
    return n;
}
#endif

void portCrashAddressText(PortWinAddr address, char *text)
{
    PortWinAddr off;
    const char *mod = portModuleFor(address, &off);

    snprintf(text, PORT_CRASH_FRAME_TEXT, "%s+0x" PORT_WIN_HEX_FMT, mod, off);
}

/* For the Sentry report (port/crash/reporting_win.c): up to MAX frames of
 * CONTEXT as "module+0xoffset", which the release's symbols resolve. The
 * Sentry handler walks the stack itself and, for issue #29's call through a
 * null pointer, found no frame at all. At 64 bits this is the unwind walk
 * above; at 32 bits the faulting address and, when it is 0, the caller's
 * return address at the top of the stack (Sentry follows the frame chain
 * there). */
int portCrashFrameText(const CONTEXT *context, char (*text)[PORT_CRASH_FRAME_TEXT], int max)
{
    PortWinAddr frames[16];
    int n, i;

    if (max > 16) max = 16;
#ifdef _WIN64
    n = portUnwindStack(context, frames, max);
#else
    n = 0;
    if (max > 0) frames[n++] = PORT_WIN_PC(context);
    if (max > 1 && frames[0] == 0 && portPtrReadable((void *) (uintptr_t) PORT_WIN_SP(context), sizeof(PortWinAddr))) {
        frames[n++] = *(const PortWinAddr *) (uintptr_t) PORT_WIN_SP(context);
    }
#endif
    for (i = 0; i < n; i++) portCrashAddressText(frames[i], text[i]);
    return n;
}

/* For the stall watchdog's report (port/crash/stall_win.c): the unwind walk
 * at 64 bits, the frame-pointer chain at 32. */
int portCrashWalk(const CONTEXT *context, PortWinAddr *frames, int max)
{
#ifdef _WIN64
    return portUnwindStack(context, frames, max);
#else
    PortWinAddr fp = PORT_WIN_FP(context);
    int n = 0;

    if (max > 0) frames[n++] = PORT_WIN_PC(context);
    while (n < max && portPtrReadable((void *) (uintptr_t) fp, 2 * sizeof(PortWinAddr))) {
        const PortWinAddr *frame = (const PortWinAddr *) (uintptr_t) fp;
        if (frame[1] == 0) break;
        frames[n++] = frame[1];
        if (frame[0] <= fp) break; /* the stack grows down; a caller's frame is higher */
        fp = frame[0];
    }
    return n;
#endif
}

static LONG WINAPI portSehHandler(EXCEPTION_POINTERS *ep)
{
    extern int current_menu;
    extern int g_StageNum;
    extern unsigned int g_PortFramesPumped;
    extern Mtx *matrixBufferRareLogo0, *matrixBufferRareLogo1, *matrixBufferRareLogo2;
    extern Mtx *matrixBufferGunbarrel0, *matrixBufferGunbarrel1;
    extern Mtx *matrixBufferIntroBackdrop, *matrixBufferIntroBond;
    extern u32 D_8002A7D0;
    void *portGetMempArena(u32 *outsize);
    CONTEXT contextCopy = *ep->ContextRecord;
    CONTEXT *ctx = &contextCopy;
    STACKFRAME64 sf;
    HANDLE proc = GetCurrentProcess();
    HANDLE thr = GetCurrentThread();
    u32 arenasize = 0;
    void *arena;
    /* snapshot before StackWalk64 - it MUTATES the CONTEXT it walks */
    PortWinAddr faultEip = PORT_WIN_PC(ctx);
    PortWinAddr ebp = PORT_WIN_FP(ctx);
    int i;

    crashPrintf( "\nge: EXCEPTION 0x%08lx (menu=%d stage=%d frame=%u)\n",
            (unsigned long) ep->ExceptionRecord->ExceptionCode,
            current_menu, g_StageNum, g_PortFramesPumped);
    crashPrintf( "  on %s\n", portCrashThreadLabel());
    if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        ep->ExceptionRecord->NumberParameters >= 2) {
        crashPrintf( "  %s of address 0x" PORT_WIN_ADDR_FMT " at eip 0x" PORT_WIN_ADDR_FMT "\n",
                portAccessKind(ep->ExceptionRecord->ExceptionInformation[0]),
                (PortWinAddr) ep->ExceptionRecord->ExceptionInformation[1],
                (PortWinAddr) PORT_WIN_PC(ctx));
    }
#ifdef _WIN64
    crashPrintf( "  rax=%016llx rbx=%016llx rcx=%016llx rdx=%016llx rsi=%016llx rdi=%016llx\n"
            "  r8=%016llx r9=%016llx r10=%016llx r11=%016llx r12=%016llx r13=%016llx\n"
            "  r14=%016llx r15=%016llx rbp=%016llx rsp=%016llx\n",
            ctx->Rax, ctx->Rbx, ctx->Rcx, ctx->Rdx, ctx->Rsi, ctx->Rdi,
            ctx->R8, ctx->R9, ctx->R10, ctx->R11, ctx->R12, ctx->R13,
            ctx->R14, ctx->R15, ctx->Rbp, ctx->Rsp);
#else
    crashPrintf( "  eax=%08lx ebx=%08lx ecx=%08lx edx=%08lx esi=%08lx edi=%08lx ebp=%08lx esp=%08lx\n",
            ctx->Eax, ctx->Ebx, ctx->Ecx, ctx->Edx, ctx->Esi, ctx->Edi, ctx->Ebp, ctx->Esp);
#endif

    arena = portGetMempArena(&arenasize);
    crashPrintf( "  memp arena: %p + 0x%08lx\n", arena, (unsigned long) arenasize);
    { /* how full the game's fixed pools are (FORK-146) */
        static char pools[24][PORT_POOL_TEXT];
        const int n = portPoolText(pools, 24);
        for (i = 0; i < n; i++) crashPrintf( "  pool %s\n", pools[i]);
    }
    crashPrintf( "  D_8002A7D0=%lu rare0=%p rare1=%p rare2=%p gb0=%p gb1=%p backdrop=%p bond=%p\n",
            (unsigned long) D_8002A7D0,
            (void *) matrixBufferRareLogo0, (void *) matrixBufferRareLogo1,
            (void *) matrixBufferRareLogo2, (void *) matrixBufferGunbarrel0,
            (void *) matrixBufferGunbarrel1, (void *) matrixBufferIntroBackdrop,
            (void *) matrixBufferIntroBond);

    crashPrintf( "ge: StackWalk64 backtrace:\n");
    SymInitialize(proc, NULL, TRUE);
    memset(&sf, 0, sizeof(sf));
    sf.AddrPC.Offset = PORT_WIN_PC(ctx);    sf.AddrPC.Mode = AddrModeFlat;
    sf.AddrFrame.Offset = PORT_WIN_FP(ctx); sf.AddrFrame.Mode = AddrModeFlat;
    sf.AddrStack.Offset = PORT_WIN_SP(ctx); sf.AddrStack.Mode = AddrModeFlat;

    for (i = 0; i < 24; i++) {
        if (!StackWalk64(PORT_WIN_MACHINE, proc, thr, &sf, ctx,
                         NULL, SymFunctionTableAccess64, SymGetModuleBase64, NULL))
            break;
        if (sf.AddrPC.Offset == 0) break;
        crashPrintf( "  #%d 0x%08llx\n", i, (unsigned long long) sf.AddrPC.Offset);
    }

#ifdef _WIN64
    /* The same walk with module names, from the exception's own context
     * (StackWalk64 has changed the copy). */
    (void) ebp;
    {
        PortWinAddr frames[32];
        int n = portUnwindStack(ep->ContextRecord, frames, 32);
        crashPrintf( "ge: unwind backtrace (rip 0x" PORT_WIN_ADDR_FMT " first):\n", faultEip);
        for (i = 0; i < n; i++) {
            PortWinAddr off;
            const char *mod = portModuleFor(frames[i], &off);
            crashPrintf( "  0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ")\n", frames[i], mod, off);
        }
    }
#else
    /* Walk the EBP chain by hand ([ebp] = caller ebp, [ebp+4] = return
     * address), since StackWalk64 has no PDB symbols to guide it. Needs
     * -fno-omit-frame-pointer, set in CMakeLists. */
    {
        PortWinAddr off;
        const char *mod = portModuleFor(faultEip, &off);
        crashPrintf( "ge: EBP-chain backtrace (eip 0x" PORT_WIN_ADDR_FMT " first):\n  0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ")\n",
                faultEip, faultEip, mod, off);
    }
    for (i = 0; i < 32; i++) {
        PortWinAddr *fp = (PortWinAddr *) (uintptr_t) ebp;
        PortWinAddr off;
        const char *mod;
        if (!portPtrReadable(fp, 2 * sizeof(*fp))) break;
        if (fp[1] == 0) break;
        mod = portModuleFor(fp[1], &off);
        crashPrintf( "  0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ")\n", fp[1], mod, off);
        if (fp[0] <= ebp) break; /* stack grows down; next frame must be higher */
        ebp = fp[0];
    }
#endif
    fflush(NULL);
    return EXCEPTION_EXECUTE_HANDLER;
}

#ifndef _WIN64 /* not installed at 64 bits: see the signal() calls in main */
static void portCrashHandler(int sig) { (void) sig; _exit(139); }
#endif

/* GE_WATCH=1: hardware watchpoints (DR0-DR3) on the title-sequence matrix
 * pointers that arrive corrupted at the rare-logo crash. Logs every writer's
 * EIP (addr2line it); the stomper shows up as a write that is not
 * alloc_intro_matrices. Debug registers must be set while the target thread
 * is suspended, hence the helper thread. */
static void *s_WatchAddr[4];

static LONG WINAPI portWatchHandler(EXCEPTION_POINTERS *ep)
{
    if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_SINGLE_STEP) {
        extern unsigned int g_PortFramesPumped;
        extern int current_menu;
        CONTEXT *c = ep->ContextRecord;
        unsigned long hits = c->Dr6 & 0xF;
        int i;
        for (i = 0; i < 4; i++) {
            if (hits & (1ul << i)) {
                portConLogf("ge: WATCH dr%d %p=0x%08lx written, eip after=0x" PORT_WIN_ADDR_FMT " (menu=%d frame=%u)\n",
                        i, s_WatchAddr[i], (unsigned long) *(unsigned long *) s_WatchAddr[i],
                        (PortWinAddr) PORT_WIN_PC(c), current_menu, g_PortFramesPumped);
            }
        }
        fflush(stderr);
        c->Dr6 = 0;
        return EXCEPTION_CONTINUE_EXECUTION;
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

struct PortWatchArgs { HANDLE mainThread; };

static DWORD WINAPI portWatchArmThread(LPVOID param)
{
    struct PortWatchArgs *args = (struct PortWatchArgs *) param;
    CONTEXT ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    SuspendThread(args->mainThread);
    if (GetThreadContext(args->mainThread, &ctx)) {
        int i;
        ctx.Dr0 = (PortWinDebugReg) (uintptr_t) s_WatchAddr[0];
        ctx.Dr1 = (PortWinDebugReg) (uintptr_t) s_WatchAddr[1];
        ctx.Dr2 = (PortWinDebugReg) (uintptr_t) s_WatchAddr[2];
        ctx.Dr3 = (PortWinDebugReg) (uintptr_t) s_WatchAddr[3];
        ctx.Dr7 = 0;
        for (i = 0; i < 4; i++) {
            ctx.Dr7 |= 1ul << (2 * i);            /* local enable */
            ctx.Dr7 |= 1ul << (16 + 4 * i);       /* R/W = 01: break on write */
            ctx.Dr7 |= 3ul << (18 + 4 * i);       /* LEN = 11: 4 bytes */
        }
        if (!SetThreadContext(args->mainThread, &ctx)) {
            portConLogf("ge: WATCH arm failed (SetThreadContext err %lu)\n", GetLastError());
        } else {
            portConLogf("ge: WATCH armed on %p %p %p %p\n",
                    s_WatchAddr[0], s_WatchAddr[1], s_WatchAddr[2], s_WatchAddr[3]);
        }
    }
    ResumeThread(args->mainThread);
    CloseHandle(args->mainThread);
    free(args);
    return 0;
}

/**
 * First-chance AV reporter (always on): the Dam-load crash exits 0xC0000005
 * with EMPTY stderr - something (SDL installs its own unhandled filter)
 * swallows the exception before portSehHandler sees it. A vectored handler
 * runs FIRST-CHANCE on the faulting thread, before any filter chain.
 * Print-and-continue-search only; portSehHandler still does the full dump
 * when it does get called.
 */
static LONG WINAPI portFirstChanceAV(EXCEPTION_POINTERS *ep)
{
    static LONG printed = 0;

    if (ep->ExceptionRecord->ExceptionCode == EXCEPTION_ACCESS_VIOLATION &&
        InterlockedIncrement(&printed) <= 3) {
        extern unsigned int g_PortFramesPumped;
#ifndef _WIN64
        PortWinAddr ebp = PORT_WIN_FP(ep->ContextRecord);
#endif
        int d;
        crashPrintf( "ge: AV(first-chance) %s 0x" PORT_WIN_ADDR_FMT " eip=0x" PORT_WIN_ADDR_FMT " frame=%u\n",
                portAccessKind(ep->ExceptionRecord->ExceptionInformation[0]),
                (PortWinAddr) ep->ExceptionRecord->ExceptionInformation[1],
                (PortWinAddr) PORT_WIN_PC(ep->ContextRecord), g_PortFramesPumped);
        crashPrintf( "   on %s\n", portCrashThreadLabel());
#ifdef _WIN64
        { /* the callers, as the EBP walk prints them at 32 bits */
            PortWinAddr frames[13];
            int n = portUnwindStack(ep->ContextRecord, frames, 13);
            for (d = 1; d < n; d++) {
                crashPrintf( "   #%d 0x" PORT_WIN_ADDR_FMT "\n", d - 1, frames[d]);
            }
        }
#else
        for (d = 0; d < 12 && portPtrReadable((void *) (uintptr_t) ebp, 2 * sizeof(PortWinAddr)); d++) {
            crashPrintf( "   #%d 0x" PORT_WIN_ADDR_FMT "\n", d, ((PortWinAddr *) (uintptr_t) ebp)[1]);
            ebp = ((PortWinAddr *) (uintptr_t) ebp)[0];
        }
#endif
        fflush(stderr);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}

/**
 * Stall watchdog (always on, Windows): the port is single-threaded, so any
 * game-code spin freezes the window with no crash handler ever firing.
 * If the frame counter stops for ~4s, sample the main thread's EIP three
 * times (SuspendThread + GetThreadContext), walk the EBP chain, and exit -
 * every hard lock becomes a symbolizable backtrace instead of a mystery.
 */
static DWORD WINAPI portStallWatchdog(LPVOID param)
{
    HANDLE mainThread = (HANDLE) param;
    extern unsigned int g_PortFramesPumped;
    extern unsigned int g_PortGfxTasksSubmitted;
    unsigned int last = 0;
    unsigned int lastTasks = 0;
    int frozen = 0;
    int tasksFrozen = 0;
    int modalEpisode = 0;
    const char *slowStep = NULL;

    for (;;) {
        unsigned int now;
        unsigned int nowTasks;
        Sleep(2000);
        now = g_PortFramesPumped;
        nowTasks = g_PortGfxTasksSubmitted;
        /* About/ROM dialogs and bounded first-launch preparation deliberately
         * stop the game loop. Start fresh after those scoped waits finish. */
        if (portModalActive()) {
            last = now;
            lastTasks = nowTasks;
            frozen = tasksFrozen = modalEpisode = 0;
            continue;
        }
        { /* FORK-094: slow work that says so, within its own time, is no freeze */
            const char *step;
            const int progress = portSlowStepProgress(&step);
            if (progress) {
                if (step != NULL && step != slowStep && now == last) {
                    portConLogf("ge: STALL: no frame yet, still %s; waiting\n", step);
                }
                slowStep = step;
                last = now;
                lastTasks = nowTasks;
                frozen = tasksFrozen = modalEpisode = 0;
                continue;
            }
        }
        if (nowTasks != lastTasks) {
            lastTasks = nowTasks;
            tasksFrozen = 0;
        } else {
            tasksFrozen++;
        }
        if (now != last) {
            last = now;
            frozen = 0;
            modalEpisode = 0;
            /* frames alive but NO gfx task for ~16s: the game is stuck in
             * a blocking wait (the pump keeps frames ticking through
             * osRecvMesg) - dump where it sits. Menus always submit
             * tasks, so a long task freeze is a real wedge. */
            if (tasksFrozen < 8) {
                continue;
            }
            portConLogf("ge: STALL (tasks frozen, frames alive) frame=%u tasks=%u\n", now, nowTasks);
        } else {
            frozen++;
        }
        /* Boot grace: Steam's gameoverlayrenderer.dll hooks GL context
         * creation and blocks the main thread on IPC with Steam for many
         * seconds before the FIRST frame is ever pumped (his Steam-launch
         * "crash" was this watchdog exiting at frame=0, ntdll wait under
         * 0x64xxxxxx overlay frames). Slow boot, not a wedge: allow 60s
         * until the first frame. */
        if (now == 0 && frozen < 30) {
            continue;
        }
        if (tasksFrozen < 8 && frozen < 2) {
            continue;
        }

        /* OS modal loop, not a wedge: Windows runs window drag/resize,
         * caption-button tracking and message boxes as a modal loop inside
         * DefWindowProc, so the main thread sits in the NtUser message wait
         * (called from USER32/uxtheme) until the user lets go. When the samples
         * show that, keep waiting and say so once per episode instead of
         * killing a healthy game. */
        {
            CONTEXT ctx;
            int modal = 0;
            memset(&ctx, 0, sizeof(ctx));
            ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
            SuspendThread(mainThread);
            if (GetThreadContext(mainThread, &ctx)) {
                PortWinAddr off;
                char eipMod[64];
                const char *callerMod = "?";
                snprintf(eipMod, sizeof(eipMod), "%s", portModuleFor(PORT_WIN_PC(&ctx), &off));
#ifdef _WIN64
                { /* the caller from the unwind tables (portUnwindStack) */
                    PortWinAddr frames[2];
                    if (portUnwindStack(&ctx, frames, 2) == 2) {
                        callerMod = portModuleFor(frames[1], &off);
                    }
                }
#else
                if (portPtrReadable((void *) (uintptr_t) ctx.Ebp, 8)) {
                    callerMod = portModuleFor(((DWORD *) (uintptr_t) ctx.Ebp)[1], &off);
                }
#endif
                modal = (_stricmp(eipMod, "win32u.dll") == 0 || _stricmp(eipMod, "USER32.dll") == 0)
                     && (_stricmp(callerMod, "USER32.dll") == 0 || _stricmp(callerMod, "uxtheme.dll") == 0);
            }
            ResumeThread(mainThread);
            if (modal) {
                if (modalEpisode == 0) {
                    portConLogf("ge: STALL: main thread inside a Windows modal loop "
                                    "(window drag/resize/caption/menu) at frame=%u - OS pause, not a wedge; waiting\n", now);
                    fflush(stderr);
                }
                modalEpisode++;
                frozen = 0;
                tasksFrozen = 0;
                continue;
            }
            if (modalEpisode) {
                portConLogf("ge: STALL: modal loop ended (%d checks) but frames still frozen - dumping\n", modalEpisode);
            }
            modalEpisode = 0;
        }

        {
            int s;
            for (s = 0; s < 3; s++) {
                CONTEXT ctx;
                memset(&ctx, 0, sizeof(ctx));
                ctx.ContextFlags = CONTEXT_CONTROL | CONTEXT_INTEGER;
                SuspendThread(mainThread);
                if (GetThreadContext(mainThread, &ctx)) {
                    PortWinAddr ebp = PORT_WIN_FP(&ctx);
                    PortWinAddr off;
                    const char *mod;
                    int d;
                    mod = portModuleFor(PORT_WIN_PC(&ctx), &off);
                    crashPrintf("ge: STALL sample %d: eip=0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ") ebp=0x" PORT_WIN_ADDR_FMT " (frame=%u)\n",
                            s, (PortWinAddr) PORT_WIN_PC(&ctx), mod, off, ebp, now);
#ifdef _WIN64
                    { /* the callers from the unwind tables (portUnwindStack) */
                        PortWinAddr frames[13];
                        int n = portUnwindStack(&ctx, frames, 13);
                        for (d = 1; d < n; d++) {
                            mod = portModuleFor(frames[d], &off);
                            crashPrintf("   #%d 0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ")\n", d - 1, frames[d], mod, off);
                        }
                    }
#else
                    for (d = 0; d < 12 && portPtrReadable((void *) (uintptr_t) ebp, 2 * sizeof(PortWinAddr)); d++) {
                        PortWinAddr ret = ((PortWinAddr *) (uintptr_t) ebp)[1];
                        mod = portModuleFor(ret, &off);
                        crashPrintf("   #%d 0x" PORT_WIN_ADDR_FMT " (%s+0x" PORT_WIN_HEX_FMT ")\n", d, ret, mod, off);
                        ebp = ((PortWinAddr *) (uintptr_t) ebp)[0];
                    }
#endif
                }
                ResumeThread(mainThread);
                fflush(NULL);
                Sleep(300);
            }
        }
        /* If frames are moving again by the end of the dump, the OS held the
         * main thread (e.g. a QuickEdit selection blocking console writes), not
         * a wedge, so keep watching. This applies only on the frame-frozen path
         * (frozen > 0); the tasks-frozen wedge above must still exit. */
        if (frozen > 0 && g_PortFramesPumped != now) {
            crashPrintf("ge: STALL: frames resumed during the dump (frame=%u) - OS pause, not a wedge; continuing\n",
                        g_PortFramesPumped);
            fflush(NULL);
            last = g_PortFramesPumped;
            frozen = 0;
            tasksFrozen = 0;
            continue;
        }
        { /* FORK-094: the same for the render thread, and both for Sentry */
            const PortStallReport *stall = portStallCapture(mainThread,
                    frozen > 0 ? "frames frozen" : "tasks frozen, frames alive");
            int t, d;
            for (t = 1; t < stall->count; t++) {
                const PortStallThread *thread = &stall->threads[t];
                crashPrintf("ge: STALL thread %s (%lu):\n", thread->name, thread->id);
                for (d = 0; d < thread->n; d++) {
                    char text[PORT_CRASH_FRAME_TEXT];
                    portCrashAddressText(thread->frames[d], text);
                    crashPrintf("   #%d %s\n", d, text);
                }
            }
            if (stall->overdue[0]) crashPrintf("ge: STALL: past its time: %s\n", stall->overdue);
            crashPrintf("ge: STALL: frame counter frozen - exiting after dump\n");
            fflush(NULL);
            portCrashReportStall(stall);
        }
        /* FORK-132: not _exit(3). The Windows C runtime's _exit waits for the
         * exit lock, which a main thread wedged inside exit() holds for good:
         * the watchdog then printed the line above and the game stayed. */
        TerminateProcess(GetCurrentProcess(), 3);
        _exit(3); /* not reached unless the call above is refused */
    }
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

static void portArmStallWatchdog(void)
{
    HANDLE mainThread;
    HANDLE th;

    if (getenv("GE_NOSTALLDUMP") != NULL) {
        return; /* escape hatch for debugger sessions */
    }
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                         &mainThread, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        return;
    }
    th = CreateThread(NULL, 0, portStallWatchdog, mainThread, 0, NULL);
    if (th != NULL) {
        CloseHandle(th);
    }
}

static void portArmWatchpoints(void)
{
    extern Mtx *matrixBufferRareLogo0, *matrixBufferRareLogo1, *matrixBufferRareLogo2;
    extern Mtx *matrixBufferGunbarrel0;
    struct PortWatchArgs *args;
    HANDLE th;

    {
        /* GE_WATCH_ADDR=hex[,hex...]: watch up to 4 arbitrary addresses
         * (deterministic across runs here - arena layout is stable).
         * Plain GE_WATCH=1 keeps the title-matrix-pointer defaults. */
        const char *spec = getenv("GE_WATCH_ADDR");
        if (spec != NULL) {
            int n = 0;
            while (n < 4 && *spec) {
                s_WatchAddr[n++] = (void *) (uintptr_t) PORT_WIN_STRTOADDR(spec, NULL, 16);
                spec = strchr(spec, ',');
                if (spec == NULL) break;
                spec++;
            }
            while (n < 4) s_WatchAddr[n++] = s_WatchAddr[0];
        } else if (getenv("GE_WATCH") != NULL) {
            s_WatchAddr[0] = &matrixBufferRareLogo0;
            s_WatchAddr[1] = &matrixBufferRareLogo1;
            s_WatchAddr[2] = &matrixBufferRareLogo2;
            s_WatchAddr[3] = &matrixBufferGunbarrel0;
        } else {
            return;
        }
    }

    AddVectoredExceptionHandler(1, portWatchHandler);

    args = malloc(sizeof(*args));
    if (args == NULL) return;
    if (!DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                         &args->mainThread, 0, FALSE, DUPLICATE_SAME_ACCESS)) {
        free(args);
        return;
    }
    th = CreateThread(NULL, 0, portWatchArmThread, args, 0, NULL);
    if (th != NULL) {
        WaitForSingleObject(th, INFINITE);
        CloseHandle(th);
    }
}
#elif defined(__EMSCRIPTEN__)
static void portCrashHandler(int sig) { exit(128 + sig); }
#else
#include <execinfo.h>
#include <unistd.h> /* _exit */

/* Bring-up crash handler: print a raw backtrace (addresses decode with
 * addr2line -e build_pc/ge) so crashes are diagnosable without gdb. */
static void portCrashHandler(int sig)
{
    void *frames[24];
    int n = backtrace(frames, 24);
    fprintf(stderr, "\nge: fatal signal %d, backtrace (%d frames):\n", sig, n);
    backtrace_symbols_fd(frames, n, 2);
    fflush(NULL);
    _exit(128 + sig);
}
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
 * crash.log live there, beside the saves and profiles, not next to the exe. */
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

#ifdef _WIN32
/* Direct-launch log: the exe is a GUI-subsystem program (no console window,
 * CMakeLists.txt), so a double-click, Steam or shell launch has nowhere to put
 * the `ge:` lines. Then stdout+stderr go to Data/Logs/ge_direct.log,
 * unbuffered like crash.log. Runs whose stderr is already a file or a pipe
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
    portConLogf("ge: direct launch (no console): output -> %s\n", path);
    portConLogf("ge: root: %s\n", sPortRootDir[0] != '\0' ? sPortRootDir : "(cwd)");
}
#endif

#if defined(MIDAS_POSIX_CRASH)
#include "port_crash.h"
#endif

#if defined(__APPLE__) && TARGET_OS_TV && defined(GE_VIDEO)
/* TV-002: UIKit must be running before SDL can make a window, so SDL2main's
 * main starts it and then calls the game's, which this header renames
 * SDL_main. */
#include <SDL_main.h>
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
#if defined(GE_TVOS) && defined(GE_VIDEO)
    { /* TV-004: GE_TVOS_LOG, a device run's log file, from the root's lines on */
        extern void portTvosOpenLog(void);
        portTvosOpenLog();
    }
#endif
    portInitRootDir(argv[0]);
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

#ifdef GE_VIDEO
    /* GE_LISTPADS=1: GELauncher's controller probe - print SDL's device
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

#ifdef _WIN32
    portDirectLaunchLog();
#endif

    /* Crash handlers and the stall watchdog are armed first, because everything
     * below (arena reservation, overlay check, SDL/GL, controller init) can
     * hang in a hooked process. The watchdog's 60 s boot grace covers all of
     * it.
     *
     * Not the three signal handlers on 64-bit Windows (WIN64-001): there
     * MinGW-w64's startup code runs main() inside an SEH scope whose filter
     * (_gnu_exception_handler) calls an installed SIGSEGV, SIGILL or SIGFPE
     * handler before Windows reaches the unhandled-exception filter, so
     * portCrashHandler's _exit(139) would pre-empt portSehHandler's dump and
     * the crash reporter. With none installed that filter passes the
     * exception on. At 32 bits the same filter is the unhandled-exception
     * filter, which portSehHandler replaces, so the handlers never run. */
#ifndef _WIN64
    signal(SIGSEGV, portCrashHandler);
#endif
#ifdef _WIN32
    portCrashThreadInit(); /* main's thread id, for the dumps' thread line */
    SetUnhandledExceptionFilter(portSehHandler);
    portArmWatchpoints(); /* GE_WATCH=1: see comment above */
    portArmStallWatchdog(); /* always on: hangs become backtraces */
    AddVectoredExceptionHandler(1, portFirstChanceAV); /* crashes report even if a filter swallows them */
#else
    signal(SIGBUS, portCrashHandler);
#endif
#ifndef _WIN64
    signal(SIGFPE, portCrashHandler);
    signal(SIGILL, portCrashHandler);
#endif
#ifdef _WIN32
    /* GE_STALLTEST=1: park the main thread here forever so the stall
     * watchdog's boot-grace path + loader-lock-free module naming can be
     * exercised on demand (expect STALL samples naming ntdll/KERNELBASE
     * and an exit 3 about 60 s in). Diagnostic only.
     * GE_STALLTEST=exit (FORK-132) parks it inside exit() instead, in an exit
     * handler, where it holds the C runtime's exit lock: expect the dump and
     * an exit 3 a few seconds after the game is asked to leave (GE_FRAMES). */
    if (getenv("GE_STALLTEST") != NULL && strcmp(getenv("GE_STALLTEST"), "exit") == 0) {
        portConLogf("ge: GE_STALLTEST: exit() will park the main thread\n");
        atexit(portStallTestExitHandler);
    } else if (getenv("GE_STALLTEST") != NULL) {
        portConLogf("ge: GE_STALLTEST: parking the main thread\n");
        for (;;) {
            Sleep(1000);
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
     * first, then the high arena from 0x30000000). */
    {
        void *portGetMempArena(u32 *outsize);
        extern void portAllocHighReserve(void);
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

    /* The user's ROM (port/src/romdata.c): argv[1] drag-and-drop, --rom-file,
     * GE_ROM, midas.ini [data] rom=, or ./Data. Runs after the arena reservations
     * (the ROM takes its own high mapping next) and before anything that
     * consumes it. */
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
    {
        extern s32 videoInit(void);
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
    mainproc(NULL);

    /* mainproc only returns if the game's main loop exits */
    printf("ge007 pc port: game loop returned - clean exit\n");
    return 0;
}
