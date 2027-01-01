/* The output audio_bridge.inl's pump queues to; see audio_output.js for the render thread. */
#include <SDL3/SDL.h>
#include <emscripten.h>
#include "audio_config.h"
#include "audio_output.h"

#define WEB_AUDIO_RATE 22050 /* audio_pc.c PORT_AUDIO_RATE and audio_output.js RATE */

extern void portConLogf(const char *fmt, ...);

static int webAudioOnRenderThread;
static int webAudioSubsystem;      /* this file holds a reference on SDL's audio */
static SDL_AudioStream *webStream; /* SDL's own output, when the page has no AudioWorklet */

static void webStreamClose(void)
{
    if (webStream != NULL) {
        SDL_DestroyAudioStream(webStream); /* also closes the device it opened */
        webStream = NULL;
    }
    if (webAudioSubsystem) {
        webAudioSubsystem = 0;
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

/* SDL's browser output: a stream at the synthesizer's format, which SDL
 * converts to the page's and plays from a callback on the game's thread. */
static int webStreamOpen(void)
{
    const SDL_AudioSpec spec = { SDL_AUDIO_S16, 2, WEB_AUDIO_RATE };

    SDL_SetHint(SDL_HINT_AUDIO_DEVICE_SAMPLE_FRAMES, PORT_WEB_AUDIO_DEV_SAMPLES);
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        portConLogf("ge: audio: SDL audio init failed: %s\n", SDL_GetError());
        return 0;
    }
    webAudioSubsystem = 1;
    webStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (webStream == NULL || !SDL_ResumeAudioStreamDevice(webStream)) {
        portConLogf("ge: audio: SDL's output did not open: %s\n", SDL_GetError());
        webStreamClose();
        return 0;
    }
    return 1;
}

int portWebAudioOpen(void)
{
    webAudioOnRenderThread = EM_ASM_INT({ return Module['midasAudioOutput'].open() ? 1 : 0; });
    if (webAudioOnRenderThread) {
        portConLogf("ge: audio: browser output runs on the audio render thread\n");
        return 1;
    }
    portConLogf("ge: audio: AudioWorklet is unavailable; using SDL's main-thread output\n");
    if (!webStreamOpen()) return 0;
    /* The page finds the game's sound context at Module.SDL2.audioContext, where SDL2 kept
     * its own and audio_output.js puts the worklet's (it resumes it on a tap, and the
     * audits read it). SDL3 keeps its own at Module.SDL3: give the page the name it knows. */
    EM_ASM({
        if (Module['SDL3'] && Module['SDL3'].audioContext) {
            Module['SDL2'] = Module['SDL2'] || {};
            Module['SDL2'].audioContext = Module['SDL3'].audioContext;
        }
    });
    return 1;
}

void portWebAudioClose(void)
{
    if (webAudioOnRenderThread) {
        EM_ASM({ Module['midasAudioOutput'].close(); });
        webAudioOnRenderThread = 0;
    }
    webStreamClose();
}

void portWebAudioPause(int paused)
{
    /* The pump stops while paused and clears the queue; only SDL's device is told. */
    if (webStream == NULL) return;
    if (paused) SDL_PauseAudioStreamDevice(webStream);
    else SDL_ResumeAudioStreamDevice(webStream);
}

void portWebAudioQueue(const void *data, unsigned bytes)
{
    if (webAudioOnRenderThread) {
        EM_ASM({
            Module['midasAudioOutput'].push(HEAP16.subarray($0 >>> 1, ($0 + $1) >>> 1));
        }, data, bytes);
    } else if (webStream != NULL) {
        SDL_PutAudioStreamData(webStream, data, (int)bytes);
    }
}

unsigned portWebAudioQueued(void)
{
    int queued;

    if (webAudioOnRenderThread) return (unsigned)EM_ASM_INT({ return Module['midasAudioOutput'].queuedBytes(); });
    queued = webStream != NULL ? SDL_GetAudioStreamQueued(webStream) : 0;
    return queued > 0 ? (unsigned)queued : 0;
}

void portWebAudioClear(void)
{
    if (webAudioOnRenderThread) EM_ASM({ Module['midasAudioOutput'].clear(); });
    else if (webStream != NULL) SDL_ClearAudioStream(webStream);
}

int portWebAudioUnderruns(void)
{
    return EM_ASM_INT({ return Module['midasAudioOutput'].underruns(); });
}

int portWebAudioOnRenderThread(void)
{
    return webAudioOnRenderThread;
}
