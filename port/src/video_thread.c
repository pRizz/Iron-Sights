/**
 * video_thread.c - the render thread (render-submit pipelining, optimisation-inventory
 * item 15) and the video side of a soft reset
 *
 * Split out of video.c (which was 7,400 lines); the code is unchanged. What
 * the video files share is declared in video_internal.h. GE_VIDEO builds only.
 */
#ifdef GE_VIDEO
#include "video_internal.h"
#include "port_lockstep.h"   /* LP64-006: lockstep keeps the render thread off */
#if defined(__APPLE__)
#include "port_macos.h"
#include <TargetConditionals.h>
#endif

/* ==== Render-submit pipelining (optimisation-inventory item 15) ====
 *
 * A dedicated thread owns the GL context and runs the whole GL frame
 * (start_frame / gfx_run / end_frame / swap) while the sim thread hands it the
 * finished display list and simulates the next tick. fps still equals tps; no
 * frame is invented.
 *
 * Why it is safe:
 *  - the master DL / dyn heap is double-buffered (dynSwapBuffers) and boss.c
 *  admits a new frame only at pendingGfx < 2;
 *  - stage teardown waits for pendingGfx == 0, so loads never change segments
 *  under an in-flight frame;
 *  - game state read by videoStartFrame/videoSubmitCommands (viGetX/viGetY,
 *  aspect-pin inputs) is snapshotted at submit time;
 *  - sim-thread GL entry points (texture-cache invalidation, vsync) are
 *  deferred to the render thread (gfx_pc.cpp gfx_async_*);
 *  - SDL window events keep pumping on the main thread, which owns the window.
 *
 * The render thread never touches OS message queues (the shim is single-thread
 * cooperative): it bumps a counter and portPumpEvents posts the DONE messages
 * on the sim thread (pcsched.c), preserving pendingGfx accounting.
 *
 * Known edges: fullscreen toggles happen on the main thread while the render
 * thread may be mid-frame (a transient artifact at worst), and the multi-GPU
 * glGetString probe in handle_events reads "?" in this mode. */

struct PortRtTask
{
    Gfx *cmds;
    s16 viX, viY;   /* viGetX/viGetY at submit - native viewport for this frame */
    u32 pin;        /* gfx_ge_aspect_pin for this frame */
    u32 lowRes;     /* gfx_low_res for this frame (Low Res gate, mission frames
                     * only); snapshotted at submit like the pin, since the
                     * render thread otherwise never sees the sync-path gate. */
};

static SDL_Thread *s_RtThread;
static SDL_Mutex *s_RtMtx;
static SDL_Condition *s_RtCondTask;   /* task placed in the slot (or quit) */
static SDL_Condition *s_RtCondSlot;   /* slot emptied - submitter may refill */
static SDL_Condition *s_RtCondDone;   /* a frame finished (swap returned) - wakes the pump's vsync lock */
static struct PortRtTask s_RtTask;
static s32 s_RtTaskPending;
static s32 s_RtExecuting;
static s32 s_RtCompleted;        /* finished frames not yet drained by the pump */
static s32 s_RtQuit;
static s32 s_RtActive;
static s32 s_RtSeenTickHz = -2; /* s_CfgTickHz / s_CfgRenderThread the last */
static s32 s_RtSeenMode = -2;   /* decision saw (portRenderThreadFollowTick) */
static s32 s_RtAtexitArmed;     /* atexit(portRenderThreadStop) once per process */

s32 portRenderAsyncActive(void)
{
    return s_RtActive;
}

static int portRenderThreadProc(void *arg)
{
    extern void gfx_sdl_gl_make_current(void);
    extern void gfx_sdl_gl_release_current(void);
    extern void gfx_async_apply_pending(void);
    extern uint32_t gfx_ge_aspect_pin;

    (void) arg;
#if defined(_WIN32) && !defined(GE_XBOX)
    {   /* FORK-094: a freeze's report names where this thread is, too */
        extern void portStallWatchThread(const char *name, const int *busy);
        portStallWatchThread("ge-render", &s_RtExecuting);
    }
#endif
#if defined(_WIN32) && !defined(GE_XBOX)
    {
        extern void portCrashNoteRenderThread(void);   /* crash_handlers.c: the stall dump samples this thread too */

        portCrashNoteRenderThread();
    }
#endif
    gfx_sdl_gl_make_current();

    for (;;)
    {
        struct PortRtTask t;

        SDL_LockMutex(s_RtMtx);
        while (!s_RtTaskPending && !s_RtQuit)
        {
            SDL_WaitCondition(s_RtCondTask, s_RtMtx);
        }
        if (!s_RtTaskPending)
        {
            SDL_UnlockMutex(s_RtMtx);
            break; /* quit, nothing queued */
        }
        t = s_RtTask;
        s_RtTaskPending = 0;
        s_RtExecuting = 1;
        SDL_SignalCondition(s_RtCondSlot);
        SDL_UnlockMutex(s_RtMtx);

        /* the render-side halves of videoStartFrame/videoSubmitCommands,
         * fed from the task snapshot instead of live game state */
        if (t.viX > 0 && t.viY > 0)
        {
            gfx_current_native_viewport.width = t.viX;
            gfx_current_native_viewport.height = t.viY;
            gfx_current_native_aspect = (f32) t.viX / (f32) t.viY;
        }
        gfx_ge_aspect_pin = t.pin;
        gfx_low_res = t.lowRes; /* render-thread half of the Low Res gate */
        gfx_async_apply_pending(); /* deferred cache invalidations + vsync */
        gfx_start_frame();
        gfx_run(t.cmds);
        gfx_end_frame();

        SDL_LockMutex(s_RtMtx);
        s_RtExecuting = 0;
        s_RtCompleted++;
        if (s_RtCondDone != NULL)
        {
            SDL_SignalCondition(s_RtCondDone);
        }
        SDL_UnlockMutex(s_RtMtx);
    }
    /* let go of GL: a live stop binds it on the sim thread next, and GLX/EGL
     * refuse a context still current on another thread - even a dead one */
    gfx_sdl_gl_release_current();
    return 0;
}

/* sim thread (schedSubmitTask): snapshot the frame's game-state inputs and
 * queue it. Blocks only if the slot is still full, i.e. the render thread
 * has not yet PICKED UP the previous frame - with pendingGfx < 2 that wait
 * is the pipeline's natural backpressure and stays sub-frame. */
void videoSubmitAsync(Gfx *cmds)
{
    extern s16 viGetX(void);
    extern s16 viGetY(void);
    struct PortRtTask t;

    t.cmds = cmds;
    t.viX = viGetX();
    t.viY = viGetY();
    t.pin = (portWideFactor() > 1.001f) ? (videoSceneWideFresh() ? 1u : 2u) : 0u;
    if (t.pin == 1u && videoSceneMpFresh())
    {
        t.pin = 0u; /* MP wide frame: fully anamorphic (mirror videoSubmitCommands) */
    }
    t.lowRes = videoRenderLines(t.viY); /* mirror videoStartFrame */
    videoPlayerWindowsFrame();   /* the renderer carries the rects with the frame */
    s_FrameNum++;

    SDL_LockMutex(s_RtMtx);
    while (s_RtTaskPending)
    {
        SDL_WaitCondition(s_RtCondSlot, s_RtMtx);
    }
    s_RtTask = t;
    s_RtTaskPending = 1;
    SDL_SignalCondition(s_RtCondTask);
    SDL_UnlockMutex(s_RtMtx);
}

/* sim thread (portPumpEvents): how many frames finished since last asked -
 * the pump posts one DONE message per count. */
s32 portRenderDrainCompletions(void)
{
    s32 n;

    if (s_RtMtx == NULL) /* never started; after a live stop the pump must still
                          * post the DONEs of the (up to 2) frames it finished */
    {
        return 0;
    }
    SDL_LockMutex(s_RtMtx);
    n = s_RtCompleted;
    s_RtCompleted = 0;
    SDL_UnlockMutex(s_RtMtx);
    return n;
}

/* No renderer may retain a pointer into the world while it is replaced.
 * Leave completion accounting to the regular scheduler pump. */
void portRenderStateBarrier(void)
{
    if (!s_RtActive || !s_RtMtx) return;
    SDL_LockMutex(s_RtMtx);
    while (s_RtTaskPending || s_RtExecuting) {
        if (s_RtCondDone) SDL_WaitCondition(s_RtCondDone,s_RtMtx);
        else { SDL_UnlockMutex(s_RtMtx); SDL_Delay(1); SDL_LockMutex(s_RtMtx); }
    }
    SDL_UnlockMutex(s_RtMtx);
}

/* vsync lock: the wait below can sleep (its condvar exists) - without it the
 * pump would spin instead of sleeping, so no lock */
s32 portRenderCanWaitCompletion(void)
{
    return s_RtMtx != NULL && s_RtCondDone != NULL;
}

/* sim thread (portPumpEvents, vsync lock): 1 as soon as a finished frame is
 * waiting to be drained - already, or within `ms` - else 0 on timeout. The
 * frame finishing is the swap returning, i.e. the display's own clock. */
s32 portRenderWaitCompletion(u32 ms)
{
    s32 done;

    if (s_RtMtx == NULL || s_RtCondDone == NULL)
    {
        return 0;
    }
    SDL_LockMutex(s_RtMtx);
    if (s_RtCompleted == 0 && ms != 0)
    {
        (void) SDL_WaitConditionTimeout(s_RtCondDone, s_RtMtx, (Sint32) ms); /* false = timed out; the slot says */
    }
    done = (s_RtCompleted != 0);
    SDL_UnlockMutex(s_RtMtx);
    return done;
}

/* atexit: registered after videoSaveWindowIni so it runs before it, joining the
 * render thread before teardown. Never join ourselves: a render-side
 * sysFatalError is ge-render's own exit(1), and on Windows that wait never
 * returns and hangs the close box.
 *
 * On Windows the join has already happened by then (FORK-132,
 * portRenderThreadStopBeforeExit below), and this finds no thread: inside
 * exit() it is too late twice over. */
static void portRenderThreadStop(void)
{
    if (s_RtThread == NULL)
    {
        return;
    }
#ifndef GE_XBOX /* no render thread on the console, and its SDL shim has no thread ids */
    if (SDL_GetCurrentThreadID() == SDL_GetThreadID(s_RtThread))
    {
        return; /* exit() from the render thread itself: let the teardown run on */
    }
#endif
    SDL_LockMutex(s_RtMtx);
    s_RtQuit = 1;
    SDL_SignalCondition(s_RtCondTask);
#if PORT_PLAY_HARNESS
    /* LP64-006 Task 16: a join that never returns leaves the render thread's
     * state as the log's last line; flushed, as the process may be killed. */
    printf("ge: video: render thread stop: waiting (state pending=%d executing=%d completed=%d)\n",
           (int) s_RtTaskPending, (int) s_RtExecuting, (int) s_RtCompleted);
    fflush(stdout);
#endif
    SDL_UnlockMutex(s_RtMtx);
    SDL_WaitThread(s_RtThread, NULL);
#if PORT_PLAY_HARNESS
    printf("ge: video: render thread stop: joined\n");
    fflush(stdout);
#endif
    s_RtThread = NULL;
    s_RtActive = 0;
}

/* Every exit path calls this BEFORE exit(0) (the quit event, the close box,
 * GE_FRAMES): atexit runs its hooks newest first, and this thread's own hook is
 * registered only at its first start, so hooks added later (the options saver,
 * added on the first settings save) ran ahead of it while a render thread
 * restarted since - every Classic Mode flip at tickhz 120 restarts it - was
 * still uploading textures. Stress-proven: GE_CLASSICSPAM crashed in
 * gfx_opengl_upload_texture at every quit with the thread on, never with it
 * off. Safe from any thread; a no-op when the thread is not running. */
void portRenderThreadStopForExit(void)
{
    extern volatile int g_PortExiting;   /* crash_handlers.c: a normal quit has begun */

    g_PortExiting = 1;   /* before the join: that can be the part that never returns */
    portRenderThreadStop();
}

#ifdef PORT_WRAP_EXIT /* Windows: set with the link line's --wrap=exit (CMakeLists.txt) */
/**
 * FORK-132: join the render thread before exit() starts. main.c's
 * __wrap_exit calls this ahead of the C runtime's exit on Windows.
 *
 * The join in the atexit list above came too late there, in two ways:
 *  - exit() runs its handlers newest first, so the destructor of every C++
 *    static first used after the render thread started (the HD pack's index,
 *    built in that thread's first frames) ran before the join, under a frame
 *    still reading it: an access violation on ge-render;
 *  - the Windows C runtime holds its exit lock while the handlers run, and
 *    atexit() takes the same lock. A frame that first used such a static
 *    during the join waited for the lock the joining thread held, and the
 *    game never left.
 * Joined out here, the frame in flight finishes with every static alive and
 * the lock free. The first caller joins; an exit() from the render thread
 * itself returns at once, as above.
 */
void portRenderThreadStopBeforeExit(void)
{
    static SDL_AtomicInt entered;

    if (SDL_CompareAndSwapAtomicInt(&entered, 0, 1))
    {
        portRenderThreadStop();
    }
}
#endif

#if defined(__APPLE__)
/**
 * MAC-002 Task 8, a test run's hook. With GE_WINDOW_EXERCISE=N set, every N
 * pumps the window changes the way a player changes it, on the main thread
 * while the render thread goes on drawing: a larger size, the first size
 * again, fullscreen, windowed again. A hang between the two threads, or a
 * report from Xcode's Main Thread Checker, then shows in a run with no one at
 * the keyboard. GE_WINDOW_EXERCISE_QUIT=K also quits right after the Kth
 * change, the case where the exit's join of the render thread meets a change
 * that thread has not taken yet. Unset, it costs one getenv at the first pump.
 *
 * MAC-003 Task 10: with GE_WINDOW_EXERCISE_SYSTEM=1 as well, the changes are
 * a size of 800x600, then the system's own fullscreen toggle twice (in and
 * out, what the green button sends), each once; then the exercise stops.
 * That toggle is the system's, not SDL's, so the game has to notice it as it
 * does a player's click; a hidden window is never sent it (port_macos.h).
 */
static void videoMacSystemExercise(unsigned int change)
{
    extern SDL_Window *gfx_sdl_get_window(void); /* gfx_sdl3.cpp's; no C header declares it */

    if (change == 1)
    {
        portConLogf("ge: window exercise: %u size 800x600\n", change);
        gfx_sdl.set_dimensions(800, 600, 120, 120);
        return;
    }
    portConLogf("ge: window exercise: %u the system's fullscreen toggle\n", change);
#if TARGET_OS_TV
    /* TV-002: a tvOS window is always the whole screen; nothing to toggle. */
#else
    {   /* UPS-004: SDL3 gives the NSWindow as a window property (SDL2: SDL_GetWindowWMInfo); NULL when it has none */
        SDL_Window *const window = gfx_sdl_get_window();

        portMacWindowToggleFullScreen(window != NULL
            ? SDL_GetPointerProperty(SDL_GetWindowProperties(window), SDL_PROP_WINDOW_COCOA_WINDOW_POINTER, NULL)
            : NULL);
    }
#endif
    if (change == 3)
    {
        portConLogf("ge: window exercise: done (the system's changes are made once)\n");
    }
}

void portMacWindowExercise(void)
{
    static int period = -1;
    static int quitAfter;
    static int systemToggle;
    static unsigned int pumps, step;

    if (period < 0)
    {
        const char *e = getenv("GE_WINDOW_EXERCISE");
        const char *q = getenv("GE_WINDOW_EXERCISE_QUIT");
        const char *s = getenv("GE_WINDOW_EXERCISE_SYSTEM");

        period = (e != NULL) ? atoi(e) : 0;
        if (period < 0)
        {
            period = 0;
        }
        quitAfter = (q != NULL) ? atoi(q) : 0;
        systemToggle = s != NULL && SDL_strcmp(s, "1") == 0;
        if (period > 0)
        {
            portConLogf("ge: window exercise: a change every %d pumps%s\n", period,
                        systemToggle ? ", fullscreen by the system's toggle" : "");
        }
    }
    if (period <= 0 || !s_VideoInitDone || (systemToggle && step >= 3) || (++pumps % (unsigned int) period) != 0)
    {
        return;
    }
    if (systemToggle)
    {
        videoMacSystemExercise(++step);
    }
    else switch (step++ % 4)
    {
        case 0:
            portConLogf("ge: window exercise: %u size 800x600\n", step);
            gfx_sdl.set_dimensions(800, 600, 120, 120);
            break;
        case 1:
            portConLogf("ge: window exercise: %u size 640x480\n", step);
            gfx_sdl.set_dimensions(640, 480, 100, 100);
            break;
        case 2:
            portConLogf("ge: window exercise: %u fullscreen\n", step);
            gfx_sdl.set_fullscreen(true);
            break;
        default:
            portConLogf("ge: window exercise: %u windowed\n", step);
            gfx_sdl.set_fullscreen(false);
            break;
    }
    if (quitAfter > 0 && step == (unsigned int) quitAfter)
    {
        /* GE_WINDOW_EXERCISE_QUIT=K: quit as soon as the Kth change is asked
         * for, before the window's events are pumped again, so the exit joins
         * the render thread while the change is still on its way to it. */
        portConLogf("ge: window exercise: quitting after change %u\n", step);
        exit(0);
    }
}

#if defined(GE_SAVE_TRANSFER)
#define MAC_SAVE_PROBE_FRAME 300u
#define MAC_SAVE_PROBE_REPORT_FRAMES 120u
/**
 * MAC-003 Task 7, a test run's hook beside the window exercise. With
 * GE_SAVE_TRANSFER_PROBE=export (or =import) set, the first pump from frame
 * 300 on asks for the save transfer once, as the file-select screen's Export
 * and Import buttons do: on the main thread, between two frames, while the
 * render thread has the last one. No script can press those buttons, and
 * the file panel they open (port_macos_panel.c) has to be seen over the
 * game with that thread running. 120 frames after the request returns, one
 * line says whether the window took the keys back and what the pointer's
 * hide count was set to. A file panel is on the screen whatever hides the
 * window, so no automated run sets this: scripts/port/macos.md has the
 * announced, visible check. Unset, it costs one getenv at the first pump.
 */
void portMacSaveTransferProbe(void)
{
    extern u32 g_PortFramesPumped;
    extern void portSaveTransferRequest(int exporting);
    extern int portMacSaveTransferProbeKind(const char *maybeValue);
    extern int portMacPointerIsHidden(void);
    extern SDL_Window *gfx_sdl_get_window(void);
    static int kind = -2; /* -2: GE_SAVE_TRANSFER_PROBE not read yet */
    static int asked;
    static u32 reportAt;

    if (kind == -2)
    {
#if TARGET_OS_TV
        kind = -1; /* TV-002: tvOS has no file panel (port_macos_panel.c) to probe */
#else
        kind = portMacSaveTransferProbeKind(getenv("GE_SAVE_TRANSFER_PROBE"));
#endif
        if (kind >= 0)
        {
            portConLogf("ge: save transfer probe: %s at frame %u\n", kind ? "export" : "import", MAC_SAVE_PROBE_FRAME);
        }
    }
    if (kind < 0 || !s_VideoInitDone)
    {
        return;
    }
    if (!asked)
    {
        if (g_PortFramesPumped < MAC_SAVE_PROBE_FRAME)
        {
            return;
        }
        asked = 1;
        portConLogf("ge: save transfer probe: asking for the %s (frame %u)\n", kind ? "export" : "import",
                    g_PortFramesPumped);
        portSaveTransferRequest(kind);
        portConLogf("ge: save transfer probe: the request returned\n");
        reportAt = g_PortFramesPumped + MAC_SAVE_PROBE_REPORT_FRAMES;
        return;
    }
    if (reportAt != 0 && g_PortFramesPumped >= reportAt)
    {
        const Uint32 flags = SDL_GetWindowFlags(gfx_sdl_get_window());

        reportAt = 0;
        portConLogf("ge: save transfer probe: %u frames on: window focused=%d fullscreen=%d pointer hidden=%d\n",
                    MAC_SAVE_PROBE_REPORT_FRAMES, (flags & SDL_WINDOW_INPUT_FOCUS) != 0,
                    (flags & SDL_WINDOW_FULLSCREEN) != 0, portMacPointerIsHidden());
    }
}
#endif
#endif

/* the [display] render_thread rule, one copy: -1 auto = ON when tickhz != 60 */
static s32 portRenderThreadWanted(void)
{
#ifdef __EMSCRIPTEN__
    return 0; /* No SharedArrayBuffer/COOP/COEP requirement for the Pages target. */
#else
    const char *e = getenv("GE_RENDERTHREAD");
    s32 mode = (e != NULL) ? atoi(e) : s_CfgRenderThread;

    if (portLockstep())
    {
        return 0; /* one thread: the pump's retraces follow the game's frames */
    }
    return (mode == 1) || (mode != 0 && portTickHz() != 60);
#endif
}

/* called from the tail of videoInit, after every init-time GL call - and
 * from portRenderThreadFollowTick between frames, on a live tick change */
void portRenderThreadStart(void)
{
    extern void gfx_sdl_gl_release_current(void);
    extern void gfx_sdl_gl_make_current(void);
    extern void gfx_set_async_mode(int on);
    const char *e = getenv("GE_RENDERTHREAD");

    s_RtSeenTickHz = s_CfgTickHz;   /* the inputs this decision saw */
    s_RtSeenMode = s_CfgRenderThread;
    s_RtActive = portRenderThreadWanted();
    if (!s_RtActive)
    {
        portConLogf("ge: video: render thread OFF (%s; tickhz=%d)\n",
                (e != NULL) ? "GE_RENDERTHREAD" : (s_CfgRenderThread >= 0) ? "midas.ini render_thread" : "auto",
                (int) portTickHz());
        return;
    }

    /* once per process: a live restart reuses them, and the drain reads s_RtMtx */
    if (s_RtMtx == NULL)      { s_RtMtx = SDL_CreateMutex(); }
    if (s_RtCondTask == NULL) { s_RtCondTask = SDL_CreateCondition(); }
    if (s_RtCondSlot == NULL) { s_RtCondSlot = SDL_CreateCondition(); }
    if (s_RtCondDone == NULL) { s_RtCondDone = SDL_CreateCondition(); } /* optional: NULL = no vsync lock */
    if (s_RtMtx == NULL || s_RtCondTask == NULL || s_RtCondSlot == NULL)
    {
        portConLogf("ge: video: render thread primitives failed - staying synchronous\n");
        s_RtActive = 0;
        return;
    }

    s_RtQuit = 0; /* a live restart after portRenderThreadStop */
    gfx_set_async_mode(1);
    gfx_sdl_gl_release_current();
    s_RtThread = SDL_CreateThread(portRenderThreadProc, "ge-render", NULL);
    if (s_RtThread == NULL)
    {
        portConLogf("ge: video: render thread failed (%s) - staying synchronous\n", SDL_GetError());
        gfx_set_async_mode(0);
        gfx_sdl_gl_make_current();
        s_RtActive = 0;
        return;
    }
    if (!s_RtAtexitArmed) { s_RtAtexitArmed = 1; atexit(portRenderThreadStop); }
    portConLogf("ge: video: render thread ON (%s; tickhz=%d)\n",
            (e != NULL) ? "GE_RENDERTHREAD" : (s_CfgRenderThread >= 0) ? "midas.ini render_thread" : "auto",
            (int) portTickHz());
}

/** pcsched.c schedSubmitTask, once per frame before choosing sync or async:
  * re-apply the render_thread rule when the tick or key moved.
 * Only here, never from the option setter, because the console runs from the
 * SDL event watch, which in synchronous mode fires inside gfx_start_frame. */
void portRenderThreadFollowTick(void)
{
    extern void gfx_sdl_gl_make_current(void);
    extern void gfx_set_async_mode(int on);
    extern void gfx_async_apply_pending(void);
    s32 want;

    if (!s_VideoInitDone || (s_CfgTickHz == s_RtSeenTickHz && s_CfgRenderThread == s_RtSeenMode))
    {
        return;
    }
    s_RtSeenTickHz = s_CfgTickHz;
    s_RtSeenMode = s_CfgRenderThread;
    want = portRenderThreadWanted();
    if (want == s_RtActive)
    {
        return; /* 120 -> 240, 60 -> hw, forced modes: same answer */
    }
    if (want)
    {
        portRenderThreadStart(); /* the boot handoff, between frames; logs ON */
        return;
    }
    portRenderThreadStop();    /* joins: queued frames finish, the thread releases GL */
    gfx_sdl_gl_make_current();
    gfx_set_async_mode(0);
    gfx_async_apply_pending(); /* texture/room-cache voids + vsync latched since its last frame */
    portConLogf("ge: video: render thread OFF (%s; tickhz=%d)\n",
            (s_CfgRenderThread >= 0) ? "midas.ini render_thread" : "auto", (int) portTickHz());
}

/**
 * SOFT RESET (softreset.c, docs/port/soft-reset.md), before the game's
 * globals are put back: the render thread reads the game's display lists and
 * vertices, so it stops exactly as the live OFF above does; then every cache
 * keyed by a host address the reset is about to reuse (textures, the room
 * cache) is dropped. The next frame's portRenderThreadFollowTick restarts the
 * thread if the rule wants it.
 */
void portVideoSoftResetBefore(void)
{
    extern void gfx_sdl_gl_make_current(void);
    extern void gfx_set_async_mode(int on);
    extern void gfx_async_apply_pending(void);
    extern void gfx_texture_cache_clear_c(void);

    if (s_RtActive)
    {
        portRenderThreadStop();
        gfx_sdl_gl_make_current();
        gfx_set_async_mode(0);
        gfx_async_apply_pending();
    }
    s_RtSeenTickHz = -2; /* "never decided": the next frame re-applies the rule */
    s_RtSeenMode = -2;
    gfx_texture_cache_clear_c(); /* synchronous now: also clears the room cache */
}

/**
 * SOFT RESET, after the restore: the game's tick-rate globals (frametiming.c)
 * went back to their boot values, but the ini's tick rate is still in force
 * here - push it again, as the [display] tickhz handler does.
 */
void portVideoSoftResetAfter(void)
{
    const s32 want = (s_CfgTickHz < 0) ? 60 : s_CfgTickHz;
    const s32 hw = (s_CfgTickHz == -1);

    /* only when the restored values disagree: an unconditional push leaves
     * the rate cache unresolved where the cold boot had it resolved, which
     * GE_SOFTRESET_VERIFY rightly reports */
    if (portTickHz() != want || (portTickHwPace() != 0) != hw)
    {
        portTickSetHwPace(hw);
        portTickSetHz(want);
        (void) portTickHz(); /* resolve now, as the cold boot's render-thread rule did */
    }
}

#endif /* GE_VIDEO */
