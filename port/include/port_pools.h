/**
 * How full the game's fixed pools get (FORK-146), in every build.
 *
 * The pool reports (LP64-004 Task 2): some of the game's pools fail without a
 * word when they run out. Each such failure calls portPoolExhausted, whose line
 * scripts/port/lp64_boot.py treats as a failed boot at 64 bits.
 *
 * The pool peaks (LP64-005 Task 13): each pool's allocator reports how full it
 * is through portPoolUse, and the largest use of each is printed at each stage
 * unload and at exit, so that the size a pool needs is a measurement. A crash
 * report carries them too (portPoolText).
 *
 * Both were 64-bit only until FORK-146, and keep their lines' wording there.
 */
#ifndef PORT_POOLS_H
#define PORT_POOLS_H

#include <PR/ultratypes.h>
#include "platform_info.h"

#ifdef __cplusplus
extern "C" {
#endif

#if IS_64_BIT
#define PORT_POOL_EXHAUSTED_LINE "ge: lp64: pool \"%s\" exhausted (request %u bytes)\n"
#define PORT_POOL_PEAK_LINE "ge: lp64: peak %s %u of %u bytes\n"
#else
#define PORT_POOL_EXHAUSTED_LINE "ge: pool \"%s\" exhausted (request %u bytes)\n"
#define PORT_POOL_PEAK_LINE "ge: pool peak %s %u of %u bytes\n"
#endif

/**
 * Logs: ge: lp64: pool "POOL" exhausted (request N bytes), then returns, for
 * a pool whose failure the game survives as it does at 32 bits. At most eight
 * lines a pool a stage. POOL is one of "music heap", "room memory",
 * "graphics buffer", "vertex pool", "texture pool", "synthesizer parameters",
 * "props" and "audio commands".
 */
void portPoolExhausted(const char *pool, u32 request);

/** A stage load begins (port_late_loads.c): every pool may log eight lines again. */
void portPoolStageBegin(void);

/**
 * Keeps the largest USED seen for POOL since the last portPoolPeaks,
 * with its SIZE. A pool name that several pools of other sizes share
 * ("texture pool") keeps the use that was the largest share of its size. POOL
 * is one of "stage bank", "room memory", "room memory largest request",
 * "graphics buffer", "vertex pool", "music heap" and "texture pool", and
 * since LP64-006 Task 11 "permanent bank" (port_memp.c), "gun room left
 * hand", "gun room trigger" and "gun room weapon" (gun.c), "wallet room"
 * (front.c) and "synthesizer parameters" (synthesizer.c), and since Task 11b
 * "high arena" (pcsched.c: portAllocHigh's 64 MB, which only grows, so its
 * use at a print is all it holds since the game started), and since FORK-146
 * "largest draw step" (port_dyn.c), an allowance and not a pool, "audio
 * commands" (audio_pc.c) and the game's tables "props", "characters" and
 * "visible rooms" (port_pools_game.c). The first call registers portPoolPeaks to run at exit.
 */
void portPoolUse(const char *pool, u32 used, u32 size);

/**
 * A use that may be given back at once: the stage bank's file loads take all
 * the bank has left and shrink the block to the file once it is in
 * (ob.c, port_memp.c). It counts at the print only if no portPoolUse of
 * POOL came after it; a pool whose use is its cursor reports the shrunk
 * block, or anything kept after it, through that later use.
 */
void portPoolHold(const char *pool, u32 used, u32 size);

/**
 * Logs: ge: lp64: peak POOL USED of SIZE bytes, for each pool used since the
 * last call, in the order of first use, then forgets them; a room block still
 * held whole (portPoolRoomTake) and a held use count as kept. Called at each
 * stage unload (lv.c) and at exit.
 */
void portPoolPeaks(void);

/**
 * Room memory's use (mema.c), which portPoolUse is told of as "room
 * memory" and "room memory largest request". A room's first load takes the
 * largest free block (memaGetLongestFree) and gives back its tail once the
 * room is in it (bg.c); that block counts as what it kept, not as the free
 * heap it briefly held. portPoolRoomReset: the heap of SIZE bytes is empty.
 * portPoolRoomLongest: memaGetLongestFree answered BYTES. portPoolRoomTake:
 * BYTES at ADDR were allocated (memaAlloc) or added to the block ending there
 * (memaGrow). portPoolRoomGive: BYTES at ADDR were freed.
 */
void portPoolRoomReset(u32 size);
void portPoolRoomLongest(u32 bytes);
void portPoolRoomTake(uintptr_t addr, u32 bytes);
void portPoolRoomGive(uintptr_t addr, u32 bytes);

/**
 * The synthesizer's parameter pool (synthesizer.c, LP64-006 Task 11), which
 * portPoolUse is told of as "synthesizer parameters" in bytes:
 * portPoolSynthParams: the pool of RECORDS records of RECORD_BYTES each is
 * made, all free (alSynNew). portPoolSynthParamTake: a record left the free
 * list (__allocParam). portPoolSynthParamGive: one came back (__freeParam).
 * portPoolSynthParamRefused: the list was empty, and a sound change is lost.
 */
void portPoolSynthParams(u32 records, u32 recordBytes);
void portPoolSynthParamTake(void);
void portPoolSynthParamGive(void);
void portPoolSynthParamRefused(void);

/** A frame ends (dyn.c): tells portPoolUse of the game's own tables, a few
 * times a second. */
void portPoolsGameFrame(void);

/** The longest line portPoolText writes, its end included. */
#define PORT_POOL_TEXT 128

/**
 * Writes a line for each pool used since the last portPoolPeaks to TEXT, at
 * most MAX, and returns how many: the use last told, the largest, the size, and
 * how often it turned a request away this stage. For a crash handler: it reads
 * this module's own tables and takes no lock.
 */
int portPoolText(char (*text)[PORT_POOL_TEXT], int max);

#ifdef __cplusplus
}
#endif
#endif
