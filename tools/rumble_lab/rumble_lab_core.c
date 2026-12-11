/* Rumble Lab (FORK-129): the live Reload Feel figures and the timeline of
 * the mixed sound, the click and the pulses as sent. Pure C and lock-free;
 * rumble_lab_glue.c serialises the calls. Built only with GE_RUMBLE_LAB. */
#include <stdio.h>
#include <string.h>

#include "port_rumble_lab.h"

typedef struct
{
    const char *name;
    size_t offset;
    int32_t min, max;
} RumbleLabRange;

#define RL_FIELD(member, name, lo, hi) {name, offsetof(PortReloadFeelFigures, member), lo, hi}

static const RumbleLabRange kRanges[PORT_RUMBLE_LAB_FIELDS] = {
    RL_FIELD(firstMs, "first_ms", 0, 1000),
    RL_FIELD(firstLen, "first_len", 10, 500),
    RL_FIELD(secondMs, "second_ms", 0, 1000),
    RL_FIELD(secondLen, "second_len", 10, 500),
    RL_FIELD(thudLow, "thud_low", 0, 65535),
    RL_FIELD(thudHigh, "thud_high", 0, 65535),
    RL_FIELD(tickStrength, "tick_strength", 1, 8),
    RL_FIELD(tickHz, "tick_hz", 1, 40),
    RL_FIELD(thudOn, "thud", 0, 1),
    RL_FIELD(tickOn, "tick", 0, 1),
};

static PortReloadFeelFigures sLive;
static int sLiveReady;

/* The ring of per-millisecond peaks in mix time, for the moments before a
 * click: a slot holds the millisecond it was last written for, so a stale
 * one reads as silence. A click copies its window out (sClickPeak), so the
 * strip keeps its sound however long play goes on. */
#define RL_RING_MS 2048
/* Chunks mixed this close together are one burst, laid end to end. */
#define RL_BURST_US 2000u
static uint16_t sPeak[RL_RING_MS];
static int64_t sPeakMs[RL_RING_MS];
static uint64_t sStreamEndUs;
static uint64_t sLastMixUs;
static int sHaveMix;
static uint16_t sClickPeak[PORT_RUMBLE_LAB_STRIP_MS];

static int sHaveClick;
static uint64_t sClickUs;
static int sQueuePending;
static int32_t sQueueUsAtClick;
static int64_t sPickupUs;
static int32_t sPulseCount;
static PortRumbleLabPulse sPulses[PORT_RUMBLE_LAB_STRIP_PULSES];

static int rlFieldValid(int field)
{
    return field >= 0 && field < PORT_RUMBLE_LAB_FIELDS;
}

static int32_t *rlMember(int field)
{
    return (int32_t *) ((char *) &sLive + kRanges[field].offset);
}

static void rlLiveReady(void)
{
    if (sLiveReady) return;
    sLive = g_PortReloadFeelShipped;
    sLiveReady = 1;
}

const PortReloadFeelFigures *portReloadFeelFigures(void)
{
    rlLiveReady();
    return &sLive;
}

int32_t portRumbleLabGet(int field)
{
    if (!rlFieldValid(field)) return 0;
    rlLiveReady();
    return *rlMember(field);
}

void portRumbleLabSet(int field, int32_t value)
{
    if (!rlFieldValid(field)) return;
    rlLiveReady();
    if (value < kRanges[field].min) value = kRanges[field].min;
    if (value > kRanges[field].max) value = kRanges[field].max;
    *rlMember(field) = value;
}

const char *portRumbleLabName(int field)
{
    return rlFieldValid(field) ? kRanges[field].name : "";
}

int32_t portRumbleLabMin(int field)
{
    return rlFieldValid(field) ? kRanges[field].min : 0;
}

int32_t portRumbleLabMax(int field)
{
    return rlFieldValid(field) ? kRanges[field].max : 0;
}

int portRumbleLabFormat(char *out, size_t size)
{
    int used = snprintf(out, size, "reload_feel");
    for (int f = 0; f < PORT_RUMBLE_LAB_FIELDS && used >= 0 && (size_t) used < size; f++)
    {
        used += snprintf(out + used, size - (size_t) used, " %s=%d",
                         kRanges[f].name, (int) portRumbleLabGet(f));
    }
    return used;
}

void portRumbleLabReset(void)
{
    sLive = g_PortReloadFeelShipped;
    sLiveReady = 1;
    memset(sPeak, 0, sizeof sPeak);
    for (int i = 0; i < RL_RING_MS; i++) sPeakMs[i] = -1;
    sStreamEndUs = 0;
    sLastMixUs = 0;
    sHaveMix = 0;
    memset(sClickPeak, 0, sizeof sClickPeak);
    sHaveClick = 0;
    sQueuePending = 0;
    sQueueUsAtClick = 0;
    sPickupUs = -1;
    sPulseCount = 0;
}

void portRumbleLabAudio(const int16_t *stereo, uint32_t frames, uint32_t rate,
                        uint64_t mixUs, uint32_t queuedFrames)
{
    if (rate == 0) return;
    if (!sLiveReady) portRumbleLabReset();
    /* A burst's chunks follow one another; any other chunk starts at its
     * own mix time, so a queue filled once never pushes later sound late. */
    const int burst = sHaveMix && mixUs >= sLastMixUs && mixUs - sLastMixUs < RL_BURST_US;
    const uint64_t startUs = burst && sStreamEndUs > mixUs ? sStreamEndUs : mixUs;
    const int64_t windowMs = (int64_t) (sClickUs / 1000u) - PORT_RUMBLE_LAB_STRIP_BEFORE_MS;
    sHaveMix = 1;
    sLastMixUs = mixUs;
    for (uint32_t i = 0; i < frames; i++)
    {
        const int64_t ms = (int64_t) ((startUs + (uint64_t) i * 1000000u / rate) / 1000u);
        const int32_t slot = (int32_t) (ms % RL_RING_MS);
        int32_t l = stereo[2 * i], r = stereo[2 * i + 1];
        l = l < 0 ? -l : l;
        r = r < 0 ? -r : r;
        const int32_t level = (l > r ? l : r) > 32767 ? 32767 : (l > r ? l : r);
        if (sPeakMs[slot] != ms)
        {
            sPeakMs[slot] = ms;
            sPeak[slot] = 0;
        }
        if (level > sPeak[slot]) sPeak[slot] = (uint16_t) level;
        if (sHaveClick && ms >= windowMs && ms < windowMs + PORT_RUMBLE_LAB_STRIP_MS &&
            level > sClickPeak[ms - windowMs])
            sClickPeak[ms - windowMs] = (uint16_t) level;
    }
    sStreamEndUs = startUs + (uint64_t) frames * 1000000u / rate;
    if (sQueuePending && mixUs >= sClickUs)
    {
        sQueueUsAtClick = (int32_t) ((uint64_t) queuedFrames * 1000000u / rate);
        sQueuePending = 0;
    }
}

void portRumbleLabClick(uint64_t us)
{
    if (!sLiveReady) portRumbleLabReset();
    sHaveClick = 1;
    sClickUs = us;
    const int64_t windowMs = (int64_t) (us / 1000u) - PORT_RUMBLE_LAB_STRIP_BEFORE_MS;
    for (int32_t i = 0; i < PORT_RUMBLE_LAB_STRIP_MS; i++)
    {
        const int64_t ms = windowMs + i;
        const int32_t slot = (int32_t) (((ms % RL_RING_MS) + RL_RING_MS) % RL_RING_MS);
        sClickPeak[i] = i < PORT_RUMBLE_LAB_STRIP_BEFORE_MS && ms >= 0 && sPeakMs[slot] == ms
            ? sPeak[slot] : 0;
    }
    sQueuePending = 1;
    sQueueUsAtClick = 0;
    sPickupUs = -1;
    sPulseCount = 0;
}

void portRumbleLabPickup(uint64_t us)
{
    if (sHaveClick && sPickupUs < 0) sPickupUs = (int64_t) us;
}

void portRumbleLabPulse(int row, int pulse, uint64_t startUs, int32_t lenMs)
{
    if (!sHaveClick || sPulseCount >= PORT_RUMBLE_LAB_STRIP_PULSES) return;
    PortRumbleLabPulse *p = &sPulses[sPulseCount++];
    p->row = row;
    p->pulse = pulse;
    p->startMs = (int32_t) (((int64_t) startUs - (int64_t) sClickUs) / 1000);
    p->lenMs = lenMs;
}

int portRumbleLabStrip(PortRumbleLabStrip *out, int shiftByQueue)
{
    if (!sHaveClick) return 0;
    const int32_t shiftMs = shiftByQueue ? sQueueUsAtClick / 1000 : 0;
    for (int32_t i = 0; i < PORT_RUMBLE_LAB_STRIP_MS; i++)
    {
        const int32_t from = i - shiftMs;
        out->peak[i] = from >= 0 && from < PORT_RUMBLE_LAB_STRIP_MS ? sClickPeak[from] : 0;
    }
    out->pickupMs = sPickupUs < 0 ? PORT_RUMBLE_LAB_NO_PICKUP
                                  : (int32_t) ((sPickupUs - (int64_t) sClickUs) / 1000);
    out->queueMsAtClick = sQueueUsAtClick / 1000;
    out->pulseCount = sPulseCount;
    memcpy(out->pulses, sPulses, sizeof sPulses);
    return 1;
}

void portRumbleLabPulseEnd(int row, uint64_t endUs)
{
    for (int32_t i = sPulseCount - 1; i >= 0; i--)
    {
        if (sPulses[i].row != row) continue;
        sPulses[i].lenMs = (int32_t) (((int64_t) endUs - (int64_t) sClickUs) / 1000) - sPulses[i].startMs;
        return;
    }
}
