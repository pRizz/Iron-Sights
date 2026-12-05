/* Browser frame pacing (FORK-120): the game submits no more frames than the
 * page shows.
 *
 * The pump (pcsched.c) paces the game by a timer. A browser draws WebGL in
 * another process and returns from every call at once, so a GPU that cannot
 * keep up never slowed the timer: on an iPad in landscape with Tone Mapping on
 * the game submitted about 50 frames a second while the page showed 11 to 20,
 * and the frames it could not show were still drawn, which took the GPU's time
 * from the ones it could (measured on the device, 2026-12-05).
 *
 * So after the pump's timed sleep, a pump that follows a submitted frame also
 * needs one rendering update of the page since the last pump that did, and
 * waits for the next one when there has been none. requestAnimationFrame is
 * that signal: a browser holds it back while its GPU is behind. The update
 * may come before the frame is finished, so a game slower than the display
 * (a frame of 20 ms at 60 Hz) never waits and is not held to every second
 * refresh; only a game ahead of the page does. A hidden page gets no
 * rendering updates and is not waited for, and no wait lasts longer than
 * PACE_SHOWN_TIMEOUT_MS. GE_WEB_FRAME_GATE=0 turns the wait off (the timer
 * alone, as before). */
#include <stdlib.h>
#include <ultra64.h>
#include <emscripten.h>
#include "port_graphics_render.h"

#define PACE_SHOWN_TIMEOUT_MS 100

/* Module.midasPace: `shown` counts the page's rendering updates and `used` is
 * the count at the last pump that needed one. The rest are for the page and
 * the audits: pumps that waited, waits that ended at the timeout, and the
 * milliseconds waited. */
EM_ASYNC_JS(void, paceSleep, (double ms, int gate, int timeout), {
    var pace = Module['midasPace'];
    if (!pace) {
        pace = Module['midasPace'] = { shown: 0, used: 0, wake: null, waits: 0, timeouts: 0, waited: 0 };
        if (typeof requestAnimationFrame === 'function') {
            var shown = function () {
                pace.shown++;
                var wake = pace.wake;
                if (wake) {
                    pace.wake = null;
                    wake();
                }
                requestAnimationFrame(shown);
            };
            requestAnimationFrame(shown);
        }
    }
    await new Promise(function (resolve) {
        setTimeout(resolve, ms);
    });
    if (!gate) return;
    if (pace.shown === pace.used && typeof document !== 'undefined' && !document.hidden) {
        var began = performance.now();
        pace.waits++;
        await new Promise(function (resolve) {
            var timer = setTimeout(function () {
                pace.wake = null;
                pace.timeouts++;
                resolve();
            }, timeout);
            pace.wake = function () {
                clearTimeout(timer);
                resolve();
            };
        });
        pace.waited += performance.now() - began;
    }
    pace.used = pace.shown;
});

EM_JS(double, paceMetric, (int which), {
    var pace = Module['midasPace'];
    if (!pace) return 0;
    return [pace.shown, pace.waits, pace.timeouts, pace.waited][which] || 0;
});

void portWebPaceSleep(u32 ms)
{
    extern u32 g_PortGfxTasksSubmitted; /* pcsched.c */
    static s32 gate = -1;
    static u32 paced;
    const u32 submitted = g_PortGfxTasksSubmitted;
    if (gate < 0) {
        const char *off = getenv("GE_WEB_FRAME_GATE");
        gate = !(off != NULL && off[0] == '0');
    }
    paceSleep((double)ms, gate && submitted != paced, PACE_SHOWN_TIMEOUT_MS);
    paced = submitted;
}

/* For the page and the audits: 0 = rendering updates seen, 1 = pumps that
 * waited for one, 2 = waits that ended at the timeout, 3 = milliseconds
 * waited. */
EMSCRIPTEN_KEEPALIVE u32 portWebPaceMetric(s32 which)
{
    return which >= 0 && which <= 3 ? (u32)paceMetric(which) : 0;
}

/* Whether Tone Mapping is on, for the page's slow-picture notice. */
EMSCRIPTEN_KEEPALIVE s32 portWebToneMapping(void)
{
    return g_PortGraphicsRender.tone_mapping != 0;
}
