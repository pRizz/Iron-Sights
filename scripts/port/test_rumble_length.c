/* A rumble's length in milliseconds at any poll rate (FORK-148). The game's
 * own src/joy.c is included whole and polled 60, 144 and 300 times a second
 * against a made-up clock; the motor below ends its burst as SDL does and is
 * renewed as input_pc.c renews it. ROM-free; run by test_rumble_length.sh. */
#include <stdio.h>
#include <stdlib.h>

#include "../../src/joy.c"
#include "port_rumble_hold.h"

#define COUNTS_PER_SECOND 46875000.0 /* osGetCount: 781250 a field */
#define FIELD_MS (1000.0 / 60.0)

static double sNowMs;
static int sHeld;
static uint32_t sUntilMs;
static double sOnMs;
static int sFailures;

u32 osGetCount(void)
{
    return (u32) (uint64_t) (sNowMs * COUNTS_PER_SECOND / 1000.0);
}

s32 osMotorStart(OSPfs *pfs)
{
    (void) pfs;
    sHeld = 1;
    sUntilMs = (uint32_t) sNowMs + PORT_RUMBLE_BURST_MS;
    return 0;
}

s32 osMotorStop(OSPfs *pfs)
{
    (void) pfs;
    sHeld = 0;
    sUntilMs = (uint32_t) sNowMs;
    return 0;
}

/* One poll: the renewal, the game's tick, then the time to the next poll. */
static void pollOnce(double hz)
{
    if (portRumbleRenewDue(sHeld, (uint32_t) sNowMs, sUntilMs))
        sUntilMs = (uint32_t) sNowMs + PORT_RUMBLE_BURST_MS;
    joyRumblePakTick();
    if ((int32_t) (sUntilMs - (uint32_t) sNowMs) > 0) sOnMs += 1000.0 / hz;
    sNowMs += 1000.0 / hz;
}

/* Milliseconds the motor turns when `seconds` is asked for every `everyMs`
 * during `forMs` (once when that is 0). */
static double motorOnMs(double hz, float seconds, double everyMs, double forMs)
{
    g_ContRumblePakInitState[0] = RUMBLEPAKINITSTATE_NOT_READY + 1;
    for (int i = 0; i < 30; i++) pollOnce(hz);
    sOnMs = 0;
    const double begin = sNowMs;
    double next = begin;
    joyRumblePakStart(0, seconds);
    while (sNowMs < begin + forMs + 1500.0)
    {
        if (everyMs > 0 && sNowMs >= next && sNowMs < begin + forMs)
        {
            joyRumblePakStart(0, seconds);
            next += everyMs;
        }
        pollOnce(hz);
    }
    return sOnMs;
}

static void expectMs(const char *what, double hz, double got, double want)
{
    /* the game counts in fields, and starts and stops on a poll */
    const double slack = 2.0 * FIELD_MS + 1000.0 / hz;
    const int ok = got > want - slack && got < want + slack;
    printf("%s at %.0f polls a second: %.0f ms (%.0f wanted)\n", what, hz, got, want);
    if (!ok)
    {
        printf("FAIL %s\n", what);
        sFailures++;
    }
}

int main(void)
{
    static const double rates[] = {60, 144, 300, 1000};
    for (size_t i = 0; i < sizeof rates / sizeof rates[0]; i++)
    {
        const double hz = rates[i];
        expectMs("a hit", hz, motorOnMs(hz, 0.25f, 0, 0), 250);
        expectMs("a shot", hz, motorOnMs(hz, 0.1f, 0, 0), 100);
        expectMs("held fire", hz, motorOnMs(hz, 0.1f, 66, 3000), 3080);
    }
    if (sFailures == 0) return 0;
    printf("test_rumble_length: %d failure(s)\n", sFailures);
    return 1;
}
