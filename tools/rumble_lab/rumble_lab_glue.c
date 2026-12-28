/* Rumble Lab (FORK-129): the game's hooks into the lab core. Every call
 * takes one lock, since the mixer and the panel need not share a thread,
 * and stamps the event with SDL's performance counter in microseconds.
 * Built only with GE_RUMBLE_LAB. */
#include <SDL3/SDL.h>

#include "port_rumble_lab.h"

extern void portConLogf(const char *fmt, ...); /* port_console.c */

static SDL_Mutex *sLock;
static SDL_AtomicInt sReplay;
static int sNoted[2]; /* the last pulse noted for this click, per row */
static uint64_t sClickAtUs; /* for the log's times */

static void rlLock(void)
{
    if (sLock == NULL) sLock = SDL_CreateMutex();
    SDL_LockMutex(sLock);
}

static void rlUnlock(void)
{
    SDL_UnlockMutex(sLock);
}

static uint64_t rlNowUs(void)
{
    static uint64_t frequency;
    if (frequency == 0) frequency = SDL_GetPerformanceFrequency();
    const uint64_t ticks = SDL_GetPerformanceCounter();
    return ticks / frequency * 1000000u + ticks % frequency * 1000000u / frequency;
}

void portRumbleLabAudioFrame(const int16_t *stereo, uint32_t frames, uint32_t rate,
                             uint32_t queuedBytes)
{
    const uint64_t now = rlNowUs();
    rlLock();
    portRumbleLabAudio(stereo, frames, rate, now, queuedBytes / 4u);
    rlUnlock();
}

void portRumbleLabNoteClick(void)
{
    const uint64_t now = rlNowUs();
    rlLock();
    portRumbleLabClick(now);
    sNoted[0] = sNoted[1] = 0;
    sClickAtUs = now;
    rlUnlock();
    portConLogf("ge: rumble-lab: click\n");
}

void portRumbleLabNotePickup(void)
{
    const uint64_t now = rlNowUs();
    rlLock();
    portRumbleLabPickup(now);
    rlUnlock();
    portConLogf("ge: rumble-lab: pickup +%d ms\n", (int) ((now - sClickAtUs) / 1000u));
}

void portRumbleLabNotePulse(int row, int pulse, int32_t lenMs)
{
    if (row < 0 || row > 1 || pulse <= sNoted[row]) return;
    const uint64_t now = rlNowUs();
    rlLock();
    sNoted[row] = pulse;
    portRumbleLabPulse(row, pulse, now, lenMs);
    rlUnlock();
    if (row == 1)
        portConLogf("ge: rumble-lab: tick %d sent at +%d ms\n", pulse, (int) ((now - sClickAtUs) / 1000u));
}

void portRumbleLabLogThud(int slot, int pulse, int haveCtrl, int rumbleFree, int inPlay, int sdlResult)
{
    const uint64_t now = rlNowUs();
    if (sdlResult == 1)
    {
        portConLogf("ge: rumble-lab: thud %d NOT sent at +%d ms (slot %d: controller=%d motors_free=%d in_play=%d)\n",
                    pulse, (int) ((now - sClickAtUs) / 1000u), slot, haveCtrl, rumbleFree, inPlay);
        return;
    }
    portConLogf("ge: rumble-lab: thud %d sent at +%d ms (slot %d), SDL answered %d%s%s\n",
                pulse, (int) ((now - sClickAtUs) / 1000u), slot, sdlResult,
                sdlResult < 0 ? ": " : "", sdlResult < 0 ? SDL_GetError() : "");
}

void portRumbleLabLogThudCarried(int leftMs)
{
    const uint64_t now = rlNowUs();
    portConLogf("ge: rumble-lab: trigger effect at +%d ms carried the thud, %d ms left\n",
                (int) ((now - sClickAtUs) / 1000u), leftMs);
}

void portRumbleLabNotePulseEnd(int row)
{
    const uint64_t now = rlNowUs();
    rlLock();
    portRumbleLabPulseEnd(row, now);
    rlUnlock();
}

void portRumbleLabRequestReplay(void)
{
    SDL_SetAtomicInt(&sReplay, 1);
}

int portRumbleLabTakeReplay(void)
{
    return SDL_CompareAndSwapAtomicInt(&sReplay, 1, 0);
}

int portRumbleLabStripLocked(PortRumbleLabStrip *out, int shiftByQueue)
{
    rlLock();
    const int have = portRumbleLabStrip(out, shiftByQueue);
    rlUnlock();
    return have;
}

int32_t portRumbleLabGetLocked(int field)
{
    rlLock();
    const int32_t value = portRumbleLabGet(field);
    rlUnlock();
    return value;
}

void portRumbleLabSetLocked(int field, int32_t value)
{
    rlLock();
    portRumbleLabSet(field, value);
    rlUnlock();
}
