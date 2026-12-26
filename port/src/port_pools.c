/* The game's fixed pools: how full each is, and what one that ran out turned
 * away (port_pools.h). Written for the 64-bit builds (LP64-004 Task 2,
 * LP64-005 Task 13) and in every build since FORK-146. The game thread alone
 * calls it, but for portPoolText, which a crash handler may call. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "port_pools.h"

extern void portConLogf(const char *format, ...);

/* ==== pools that ran out =============================================== */

#define POOL_LINES_PER_STAGE 8

/* Requests turned away this stage, by pool name. Five pools report; a name
 * past the table's end is logged without a limit rather than not at all. */
#define MAX_POOLS 8

typedef struct PoolLines
{
    const char *pool;
    u32 refused; /* the first POOL_LINES_PER_STAGE print a line */
} PoolLines;

static PoolLines s_PoolLines[MAX_POOLS];
static int s_PoolCount;

/* By text, since one name written in two files need not be one pointer. Not
 * strcmp: the game's <string.h> (include/) does not declare it. */
static int sameName(const char *a, const char *b)
{
    while (*a != '\0' && *a == *b)
    {
        a++;
        b++;
    }
    return *a == *b;
}

static PoolLines *poolLines(const char *pool)
{
    int i;

    for (i = 0; i < s_PoolCount; i++)
    {
        if (sameName(s_PoolLines[i].pool, pool))
        {
            return &s_PoolLines[i];
        }
    }
    if (s_PoolCount == MAX_POOLS)
    {
        return NULL;
    }
    s_PoolLines[s_PoolCount].pool = pool;
    s_PoolLines[s_PoolCount].refused = 0;
    return &s_PoolLines[s_PoolCount++];
}

static void logPool(const char *pool, u32 request)
{
    portConLogf(PORT_POOL_EXHAUSTED_LINE, pool, (unsigned) request);
}

void portPoolExhausted(const char *pool, u32 request)
{
    PoolLines *counted = poolLines(pool);

    if (counted != NULL)
    {
        counted->refused++;
        if (counted->refused > POOL_LINES_PER_STAGE)
        {
            return;
        }
    }
    logPool(pool, request);
}

void portPoolStageBegin(void)
{
    s_PoolCount = 0;
}

/* ==== the pool peaks =================================================== */

/* Nineteen names report (port_pools.h); a name past the table's end is
 * logged at each use rather than not at all. */
#define MAX_PEAKS 24

typedef struct PoolUse
{
    u32 used;
    u32 size;
} PoolUse;

typedef struct PoolPeak
{
    const char *pool;
    PoolUse now; /* the use last told, for a crash report */
    PoolUse peak;
    PoolUse held; /* portPoolHold's use, until the pool's next use or the print */
    int holding;
} PoolPeak;

static PoolPeak s_Peaks[MAX_PEAKS];
static int s_PeakCount;
static int s_PeaksAtExit;

static void roomSettle(void);

static void logPeak(const char *pool, PoolUse use)
{
    portConLogf(PORT_POOL_PEAK_LINE, pool, (unsigned) use.used, (unsigned) use.size);
}

/* The larger share of its size; for a pool of one size, the larger use. */
static void keepLarger(PoolUse *peak, PoolUse use)
{
    if ((u64) use.used * peak->size > (u64) peak->used * use.size)
    {
        *peak = use;
    }
}

/* POOL's entry, made on its first use; NULL when the table is full. Called
 * each frame for two pools (dyn.c), so the whole table is searched by
 * pointer first and the names' text is compared only when no pointer
 * matches (a name spelt at another call site). */
static PoolPeak *poolPeak(const char *pool, u32 size)
{
    int i;

    for (i = 0; i < s_PeakCount; i++)
    {
        if (s_Peaks[i].pool == pool)
        {
            return &s_Peaks[i];
        }
    }
    for (i = 0; i < s_PeakCount; i++)
    {
        if (sameName(s_Peaks[i].pool, pool))
        {
            return &s_Peaks[i];
        }
    }
    if (!s_PeaksAtExit)
    {
        s_PeaksAtExit = 1;
        atexit(portPoolPeaks);
    }
    if (s_PeakCount == MAX_PEAKS)
    {
        return NULL;
    }
    s_Peaks[s_PeakCount].pool = pool;
    s_Peaks[s_PeakCount].now.used = 0;
    s_Peaks[s_PeakCount].now.size = size;
    s_Peaks[s_PeakCount].peak.used = 0;
    s_Peaks[s_PeakCount].peak.size = size;
    s_Peaks[s_PeakCount].holding = 0;
    return &s_Peaks[s_PeakCount++];
}

void portPoolUse(const char *pool, u32 used, u32 size)
{
    PoolUse use = { used, size };
    PoolPeak *peak = poolPeak(pool, size);

    if (peak == NULL)
    {
        logPeak(pool, use);
        return;
    }
    peak->holding = 0;
    peak->now = use;
    keepLarger(&peak->peak, use);
}

void portPoolHold(const char *pool, u32 used, u32 size)
{
    PoolUse use = { used, size };
    PoolPeak *peak = poolPeak(pool, size);

    if (peak == NULL)
    {
        logPeak(pool, use);
        return;
    }
    peak->held = use;
    peak->holding = 1;
}

void portPoolPeaks(void)
{
    int i;

    roomSettle();
    for (i = 0; i < s_PeakCount; i++)
    {
        if (s_Peaks[i].holding)
        {
            keepLarger(&s_Peaks[i].peak, s_Peaks[i].held);
        }
        logPeak(s_Peaks[i].pool, s_Peaks[i].peak);
    }
    s_PeakCount = 0;
}

int portPoolText(char (*text)[PORT_POOL_TEXT], int max)
{
    int i, at, n = 0;

    for (i = 0; i < s_PeakCount && n < max; i++, n++)
    {
        const PoolPeak *peak = &s_Peaks[i];
        u32 refused = 0;

        for (at = 0; at < s_PoolCount; at++)
        {
            if (sameName(s_PoolLines[at].pool, peak->pool))
            {
                refused = s_PoolLines[at].refused;
            }
        }
        snprintf(text[n], PORT_POOL_TEXT, "%s: %u now, %u peak of %u bytes, %u refused", peak->pool,
                 (unsigned) peak->now.used, (unsigned) peak->peak.used, (unsigned) peak->peak.size, (unsigned) refused);
    }
    return n;
}

/* ==== room memory's use (mema.c) ======================================= */

static u32 s_RoomSize;
static u32 s_RoomInUse;
static u32 s_RoomLongest; /* memaGetLongestFree's answer, until the next take or give */
static uintptr_t s_GrabAddr;
static u32 s_GrabSize; /* a block taken at that answer, until its tail comes back */

static void roomNote(u32 request)
{
    if (request != 0)
    {
        portPoolUse("room memory largest request", request, s_RoomSize);
    }
    portPoolUse("room memory", s_RoomInUse, s_RoomSize);
}

/* A grab still whole at another call kept all it took. */
static void roomSettle(void)
{
    u32 kept = s_GrabSize;

    if (kept != 0)
    {
        s_GrabSize = 0;
        roomNote(kept);
    }
}

void portPoolRoomReset(u32 size)
{
    roomSettle();
    s_RoomSize = size;
    s_RoomInUse = 0;
    s_RoomLongest = 0;
}

void portPoolRoomLongest(u32 bytes)
{
    s_RoomLongest = bytes;
}

void portPoolRoomTake(uintptr_t addr, u32 bytes)
{
    int grab = s_RoomLongest != 0 && bytes == s_RoomLongest;

    roomSettle();
    s_RoomLongest = 0;
    s_RoomInUse += bytes;
    if (grab)
    {
        s_GrabAddr = addr;
        s_GrabSize = bytes;
        return;
    }
    roomNote(bytes);
}

void portPoolRoomGive(uintptr_t addr, u32 bytes)
{
    int tail = s_GrabSize != 0 && addr >= s_GrabAddr && addr - s_GrabAddr + bytes == s_GrabSize;

    s_RoomLongest = 0;
    if (!tail)
    {
        roomSettle(); /* with the use before this free */
    }
    s_RoomInUse = bytes < s_RoomInUse ? s_RoomInUse - bytes : 0;
    if (tail)
    {
        u32 kept = s_GrabSize - bytes; /* the room kept the rest */

        s_GrabSize = 0;
        roomNote(kept);
    }
}
