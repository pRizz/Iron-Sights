/* The browser's sound pump (FORK-041): private to audio_pc.c, which includes it
 * after portAudioRenderFrame.
 *
 * Upstream 1.1.0 mixes on a thread of its own (ge-audio, portAudioThread). A
 * page's runtime has no threads, so that thread cannot start, and the game's
 * thread mixes here instead, as upstream's pump did before 1.1.0 and as this
 * build always has: one frame for each field of the game, with a queue kept
 * at a target that the output plays from while the game's thread is busy.
 * audio_pc.c calls it from its three entries (UPS-004, FORK-148):
 * portAudioFieldTick (the pump), portAudioWaitFrames (one forced frame) and
 * portAudioThreadStart (no thread). A frame is mixed by upstream's
 * portAudioRenderFrame, told there is no SDL stream, and queued from here to
 * audio_output.c. */
#ifdef __EMSCRIPTEN__
#include "audio_config.h"
#include "audio_output.h"

#define PORT_WEB_AUDIO_TRIM_MS     500
#define PORT_WEB_AUDIO_FIELD_BYTES (PORT_AUDIO_RATE / PORT_AUDIO_FIELD_HZ * 4)
#define PORT_WEB_AUDIO_CLOCK_CAP   (250 * PORT_AUDIO_RATE) /* 250 ms of catch-up */
#define PORT_WEB_AUDIO_STALL_MS    2000
#define PORT_WEB_AUDIO_REOPEN_MS   2000 /* stalled this much longer: close and reopen */

static s32 s_WebOpen;         /* an output is open (audio_output.c) */
static u32 s_WebRetryTick;    /* SDL_GetTicks() of the next open attempt */
static u32 s_WebFails;        /* failed opens in a row */
static u32 s_WebReopens;      /* stalled outputs closed for a reopen */
static u32 s_WebTarget = PORT_WEB_AUDIO_TARGET; /* lowest queue level the drift trim aims for */
static u32 s_WebQueuedAfterPump;
static s32 s_WebLastField;
static s32 s_WebFieldPrimed;
static u32 s_WebTrough;       /* lowest queue level this trim window */
static u32 s_WebTroughTick;
static s32 s_WebTroughPrimed;
static s32 s_WebTrimFrames;   /* field frames to skip */
static u32 s_WebClockTick;    /* no output: frames by the wall clock */
static s32 s_WebClockCredit;
static s32 s_WebClockPrimed;
static u32 s_WebDrainTick;    /* the stall watch */
static s32 s_WebDrainPrimed;
static s32 s_WebStalled;

/* audio_pc.c portAudioThreadStart: the frames are this file's, never a thread's. */
static s32 portWebAudioOwnsFrames(void)
{
    return 1;
}

/* audio_pc.c portAudioStateReset: discard stale sound and pacing. */
static void portWebAudioPumpReset(void)
{
    if (s_WebOpen) portWebAudioClear();
    s_WebClockPrimed = s_WebClockCredit = 0;
    s_WebDrainPrimed = s_WebStalled = 0;
    s_WebQueuedAfterPump = 0;
    s_WebTroughPrimed = s_WebTrimFrames = 0;
    s_WebTarget = PORT_WEB_AUDIO_TARGET;
    s_WebFieldPrimed = 0;
}

void portAudioStateReset(void); /* audio_pc.c, below this file */

void portAudioWebPause(s32 paused)
{
    portAudioStateReset();
    if (!s_WebOpen) return;
    portWebAudioPause(paused != 0);
    if (paused) portWebAudioClear();
}

/* Hold more outside gameplay, where the long stalls are; the drift trim returns
 * to the gameplay target by rendering fewer frames, so no sound is cut. */
static void portAudioWebUpdateTarget(void)
{
    extern s32 portWebControlsLive(void);
    static s32 s_WasLive;
    const s32 live = portWebControlsLive() != 0;

    if (live != s_WasLive) {
        s_WasLive = live;
        s_WebTarget = PORT_WEB_AUDIO_TARGET;
    }
    if (!live && s_WebTarget < PORT_WEB_AUDIO_TARGET_IDLE) {
        s_WebTarget = PORT_WEB_AUDIO_TARGET_IDLE;
    }
}

s32 portAudioWebMetric(s32 index)
{
    switch (index) {
    case 0: return webAudioSignal;
    case 1: return s_WebOpen ? (s32)portWebAudioQueued() : 0;
    case 2: return webAudioFrames;
    case 3: return webAudioPumps;
    case 4: return s_WebFails ? -1 : s_WebOpen != 0;
    case 5: return alGlobals && alGlobals->drvr.head != NULL;
    case 6: return webAudioCommands;
    case 7: return webAudioBadOp;
    case 8: return webAudioBadPointer;
    case 9: return webAudioExecuted;
    case 10: return portWebAudioUnderruns();
    case 11: return portWebAudioOnRenderThread();
    case 12: return (s32)s_WebTarget;
    default: return 0;
    }
}

static void portWebAudioOpenOutput(void)
{
    if (portWebAudioOpen()) {
        if (s_WebFails != 0) portConLogf("ge: audio: an output opened after %u failed attempts\n", s_WebFails);
        s_WebOpen = 1;
        s_WebFails = 0;
        s_WebDrainPrimed = 0;
        s_WebQueuedAfterPump = 0;
        return;
    }
    s_WebFails++;
    s_WebRetryTick = (u32)SDL_GetTicks() + PORT_AUDIO_RETRY_MS;
}

static s32 portWebAudioClockDue(u32 samples)
{
    u32 now = (u32)SDL_GetTicks();
    u32 dt;

    if (!s_WebClockPrimed) {
        s_WebClockPrimed = 1;
        s_WebClockTick = now;
        s_WebClockCredit = 0;
    }
    dt = now - s_WebClockTick;
    s_WebClockTick = now;
    if (dt > 250) {
        dt = 250; /* a load stall must not turn into a burst of frames */
    }
    s_WebClockCredit += (s32)dt * PORT_AUDIO_RATE;
    if (s_WebClockCredit > PORT_WEB_AUDIO_CLOCK_CAP) {
        s_WebClockCredit = PORT_WEB_AUDIO_CLOCK_CAP;
    }
    return s_WebClockCredit >= (s32)samples * 1000;
}

static void portWebAudioClockSpend(u32 samples)
{
    s_WebClockCredit -= (s32)samples * 1000;
    if (s_WebClockCredit < -PORT_WEB_AUDIO_CLOCK_CAP) {
        s_WebClockCredit = -PORT_WEB_AUDIO_CLOCK_CAP; /* forced frames ran ahead */
    }
}

/* True while the open output has consumed nothing for PORT_WEB_AUDIO_STALL_MS.
 * Its queue then never drops below the top-up mark, so without this the
 * synthesizer would stop and the sound player's event queue would fill. An
 * output stalled for PORT_WEB_AUDIO_REOPEN_MS more is closed, and the pump's
 * retry opens a new one: a worklet that failed to load reads as a queue that
 * never drains (audio_output.js), and the reopen then takes SDL's output. */
static s32 portWebAudioStalled(void)
{
    u32 q = portWebAudioQueued();
    u32 now = (u32)SDL_GetTicks();

    if (!s_WebDrainPrimed || q < s_WebQueuedAfterPump || q == 0) {
        s_WebDrainPrimed = 1;
        s_WebDrainTick = now;
        if (s_WebStalled) {
            s_WebStalled = 0;
            portConLogf("ge: audio: the output is consuming audio again\n");
        }
    } else if (!s_WebStalled && now - s_WebDrainTick > PORT_WEB_AUDIO_STALL_MS) {
        s_WebStalled = 1;
        s_WebClockPrimed = 0;
        if (portAudioLogDue(s_WebReopens + 1)) {
            portConLogf("ge: audio: WARNING - the output has played nothing for %d ms (%u bytes queued);"
                        " running the mixer without it\n", PORT_WEB_AUDIO_STALL_MS, q);
        }
    } else if (s_WebStalled && now - s_WebDrainTick > PORT_WEB_AUDIO_STALL_MS + PORT_WEB_AUDIO_REOPEN_MS) {
        s_WebReopens++;
        if (portAudioLogDue(s_WebReopens)) {
            portConLogf("ge: audio: closing the stalled output to reopen it (reopen %u)\n", s_WebReopens);
        }
        portWebAudioClose();
        s_WebOpen = 0;
        s_WebRetryTick = now; /* the next pump opens a new one */
        s_WebDrainPrimed = 0;
        s_WebQueuedAfterPump = 0;
        s_WebStalled = 0; /* the clock keeps running: there is no output now */
        return 1;
    }
    return s_WebStalled;
}

/* Count pumps that arrive to an empty queue (the output ran out and played
 * silence) and log the counters every ~10 s, so a crackle report says whether
 * the output starved. */
static void portWebAudioHealth(s32 byClock)
{
    static u32 lastPump;
    static u32 lastLog;
    static s32 primed;
    u32 now = (u32)SDL_GetTicks();

    if (!primed) {
        primed = 1;
        lastPump = now;
        lastLog = now;
        return;
    }
    if (now - lastPump > s_StatMaxGapMs) {
        s_StatMaxGapMs = now - lastPump;
    }
    /* an output that was just opened starts empty, which is not a dry queue */
    if (!byClock && s_WebQueuedAfterPump != 0 && portWebAudioQueued() == 0) {
        s_StatDry++;
        /* ran dry with the pumps on time: keep more queued on this machine */
        if (now - lastPump < 100 && s_WebTarget < PORT_WEB_AUDIO_TARGET_MAX) {
            s_WebTarget += 1024;
        }
    }
    lastPump = now;
    if (now - lastLog >= 10000) {
        if (s_StatDry != 0 || s_StatOverCap != 0 || s_StatSkipped != 0) {
            portConLogf("ge: audio: last %u s: queue ran dry %u times, %u frames over the cap dropped,"
                        " %u frames skipped as invalid | longest gap between pumps %u ms | queue target %u ms\n",
                        (now - lastLog) / 1000, s_StatDry, s_StatOverCap, s_StatSkipped, s_StatMaxGapMs,
                        s_WebTarget * 1000 / (PORT_AUDIO_RATE * 4));
        } else if (s_WebTarget > PORT_WEB_AUDIO_TARGET) {
            s_WebTarget -= 256; /* a quiet window: ease back toward the base target */
        }
        lastLog = now;
        s_StatDry = 0;
        s_StatOverCap = 0;
        s_StatSkipped = 0;
        s_StatMaxGapMs = 0;
    }
}

/* Track the lowest queue level the pumps see and, once per window, skip as many
 * field frames as it stayed above the target. Whatever the drift between the
 * output's and the game's clocks, the queue then settles just above the target. */
static void portWebAudioTrim(u32 q)
{
    u32 now = (u32)SDL_GetTicks();

    if (!s_WebTroughPrimed) {
        s_WebTroughPrimed = 1;
        s_WebTroughTick = now;
        s_WebTrough = q;
    }
    if (q < s_WebTrough) {
        s_WebTrough = q;
    }
    if (now - s_WebTroughTick >= PORT_WEB_AUDIO_TRIM_MS) {
        if (s_WebTrough >= s_WebTarget + PORT_WEB_AUDIO_FIELD_BYTES) {
            s_WebTrimFrames = (s32)((s_WebTrough - s_WebTarget) / PORT_WEB_AUDIO_FIELD_BYTES);
        }
        s_WebTroughPrimed = 0;
    }
}

/* Once for each field of the game (portAudioFieldTick): builds and runs as many
 * frames as keep the queue ahead of the output. FORCE is one frame whatever the
 * queue holds: music.c's track-stop waits spin on a sequencer that only moves
 * inside alAudioFrame (portAudioWaitFrames). */
static void portWebAudioPump(s32 force)
{
    extern s32 currentFrameCounter;
    static Acmd cmdList[AUDIO_COMMANDS];
    static s16 frameBuf[PORT_MAX_FRAME_SAMPLES * 2];
    static s32 s_InPump;
    s32 guard;
    s32 byClock;
    s32 due = 0;

    webAudioPumps++;
    /* A handler inside alAudioFrame (the sound player, the sequencers) can reach
     * the event pump mid-frame, and a second frame would start while the first
     * is changing the parameter pool and the filter chains. */
    if (s_InPump) {
        return;
    }
    if (alGlobals == NULL || alGlobals->drvr.head == NULL) {
        return; /* synthesizer not up yet (or no clients registered) */
    }
    s_InPump = 1;
    /* A failed or closed output is retried every PORT_AUDIO_RETRY_MS. */
    if (!s_WebOpen && (s32)((u32)SDL_GetTicks() - s_WebRetryTick) >= 0) {
        portWebAudioOpenOutput();
    }
    /* No output, or one that stopped draining: the sound player and the
     * sequencers only advance inside alAudioFrame, so keep it running anyway. */
    byClock = !s_WebOpen || portWebAudioStalled();
    if (!force) {
        s32 fields;

        portAudioWebUpdateTarget();
        portWebAudioHealth(byClock);
        /* One frame for each field, the lock to the retrace the N64's audio
         * thread had. Topping up by queue level alone made each sound's start
         * follow the output's pull bursts (murkantor/Project-Midas#51). */
        if (!s_WebFieldPrimed) {
            s_WebFieldPrimed = 1;
            s_WebLastField = currentFrameCounter;
        }
        fields = currentFrameCounter - s_WebLastField;
        s_WebLastField = currentFrameCounter;
        if (fields < 0 || fields > 16) {
            fields = 0; /* long stall: the queue floor below refills */
        }
        due = fields;
        if (byClock) {
            s_WebTroughPrimed = 0;
            s_WebTrimFrames = 0;
        } else {
            portWebAudioTrim(portWebAudioQueued());
        }
    }

    for (guard = 0; guard < 20; guard++) {
        u32 samples;

        if (byClock) {
            samples = g_FrameSize != 0 ? g_FrameSize : 368;
            if (samples > PORT_MAX_FRAME_SAMPLES) {
                samples = PORT_MAX_FRAME_SAMPLES;
            }
            if (!force && !portWebAudioClockDue(samples)) {
                break;
            }
        } else {
            if (force) {
                /* render regardless of the queue */
            } else if (portWebAudioQueued() < s_WebTarget) {
                /* below the floor, which is the target here: an extra frame
                 * in place of a field's, so there is no second top-up */
                due -= due > 0;
            } else if (due > 0) {
                due--;
                if (s_WebTrimFrames > 0) {
                    s_WebTrimFrames--;
                    continue; /* the queue sat above the target: drop this one */
                }
            } else {
                break;
            }
            samples = g_FrameSize != 0 ? portAudioFrameSamples() : 368;
            if (samples > PORT_MAX_FRAME_SAMPLES) {
                samples = PORT_MAX_FRAME_SAMPLES;
            }
        }

        portAudioRenderFrame(cmdList, frameBuf, samples, 1); /* 1: it queues nothing itself */
        if (byClock) {
            portWebAudioClockSpend(samples);
        } else if (portWebAudioQueued() < PORT_WEB_AUDIO_QUEUE_MAX) {
            portWebAudioQueue(frameBuf, samples * 4);
        } else {
            s_StatOverCap++;
        }
        if (force) {
            break;
        }
    }

    s_WebQueuedAfterPump = s_WebOpen ? portWebAudioQueued() : 0;
    s_InPump = 0;
}
#endif
