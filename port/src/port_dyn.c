/* The frame pools' growth and the guard before any auxiliary-data write
 * (port_dyn.h). Suspend points save this file's variables with the stage bank
 * that holds the blocks (scripts/port/embed_state_layout.py). */
#include <stdint.h>
#include <stdlib.h>
#include <memp.h>
#include <platform_info.h>
#include "port_dyn.h"
#include "port_poison.h"
#include "port_pools.h"

extern u8 *g_GfxBuffers[3], *g_VtxBuffers[3], *g_GfxMemPos;
extern u8 g_GfxActiveBufferIndex;
extern void sysFatalError(const char *format, ...);
extern void portConLogf(const char *format, ...);

#define GFX_BLOCK_BYTES (PORT_DYN_BLOCK_GFX * (s32)sizeof(Gfx))
#define LOW_SPACE_LOG_LINES 8
#define BLOCK_ALIGN 16 /* the bank's cursor may be anywhere once the game has allocated during play */

typedef struct DynBlock {
    u8 *start, *end;
    u32 left; /* bytes this frame wrote before it went on in the next block */
} DynBlock;

/* One pool. Block 0 of a half is dyn.c's own buffer; the rest were added. */
typedef struct DynPool {
    const char *name;
    u8 **buffers;
    DynBlock added[2][PORT_DYN_MAX_BLOCKS];
    s32 count[2];    /* blocks added to each half; the render thread reads the vertex pool's */
    s32 at;          /* the active half's block in use: 0 is dyn.c's buffer */
    u32 firstLeft;   /* DynBlock.left of block 0 */
} DynPool;

static DynPool sGfx = { "graphics buffer", g_GfxBuffers };
static DynPool sVtx = { "vertex pool", g_VtxBuffers };

/* The step being drawn: its name, and where it began. */
static const char *sStep; /* a literal: a suspend image holds this pointer, for the same executable */
static const Gfx *sStepStart;

s32 portDynVertexCapacity(s32 inheritedBytes, s32 players)
{
    const s32 minimum = PORT_DYN_VERTEX_MIN_PER_PLAYER * players;
    return inheritedBytes < minimum ? minimum : inheritedBytes;
}

s32 portDynFirstBytes(s32 bytes)
{
    const char *kb = getenv("GE_DYN_FIRST");
    const s32 wanted = kb != NULL ? atoi(kb) * 1024 : 0;
    return wanted > 0 && wanted < bytes ? wanted : bytes;
}

static DynBlock blockAt(const DynPool *pool, s32 at)
{
    const s32 half = g_GfxActiveBufferIndex;
    if (at == 0) {
        const DynBlock first = { pool->buffers[half], pool->buffers[half + 1], pool->firstLeft };
        return first;
    }
    return pool->added[half][at - 1];
}

/* The block POS is in, or -1. The one in use is tried first; an earlier one
 * holds POS when a caller dropped what it had drawn and went back. */
static s32 blockOf(const DynPool *pool, const void *pos)
{
    for (s32 at = pool->at; at >= 0; at--) {
        const DynBlock block = blockAt(pool, at);
        if ((const u8 *)pos >= block.start && (const u8 *)pos <= block.end) return at;
    }
    return -1;
}

/* The blocks a half may add: GE_DYN_MAX_BLOCKS lowers it, so that a harness
 * run reaches the ceiling. */
static s32 maxBlocks(void)
{
    static s32 most = -1;
    if (most < 0) {
        const char *env = getenv("GE_DYN_MAX_BLOCKS");
        most = env != NULL ? atoi(env) : PORT_DYN_MAX_BLOCKS;
        if (most < 0 || most > PORT_DYN_MAX_BLOCKS) most = PORT_DYN_MAX_BLOCKS;
    }
    return most;
}

/* Can the block after AT hold BYTES: one this half already has, or a new one? */
static s32 canGoOn(const DynPool *pool, s32 at, u32 bytes)
{
    const s32 half = g_GfxActiveBufferIndex;
    if (at < pool->count[half]) {
        const DynBlock next = pool->added[half][at];
        return bytes <= (uintptr_t)next.end - (uintptr_t)next.start;
    }
    return at < maxBlocks()
        && (u64)bytes + BLOCK_ALIGN + PORT_DYN_BANK_RESERVE <= (u64)(u32)mempGetBankSizeLeft(MEMPOOL_STAGE);
}

/* Goes on from POS, in block AT, to the next block, adding one of at least
 * BYTES when the half has no more. NULL when it cannot. */
static u8 *goOn(DynPool *pool, s32 at, const u8 *pos, u32 bytes)
{
    const s32 half = g_GfxActiveBufferIndex;
    const u32 left = (u32)(pos - blockAt(pool, at).start);

    if (!canGoOn(pool, at, bytes)) return NULL;
    if (at == pool->count[half]) {
        DynBlock *block = &pool->added[half][at];
        const uintptr_t base = (uintptr_t)mempAllocBytesInBank(bytes + BLOCK_ALIGN, MEMPOOL_STAGE);
        block->start = (u8 *)((base + BLOCK_ALIGN - 1) & ~(uintptr_t)(BLOCK_ALIGN - 1));
        block->end = block->start + bytes;
        /* the render thread looks at no block it cannot see whole */
        __atomic_store_n(&pool->count[half], at + 1, __ATOMIC_RELEASE);
        portConLogf("ge: %s grew: half %d has %d added blocks, %d KB left in the stage bank\n",
            pool->name, half, at + 1, mempGetBankSizeLeft(MEMPOOL_STAGE) / 1024);
    }
    if (at == 0) pool->firstLeft = left;
    else pool->added[half][at - 1].left = left;
    pool->at = at + 1;
    return pool->added[half][at].start;
}

static void poolBegin(DynPool *pool)
{
    pool->at = 0;
    pool->firstLeft = 0;
}

void portDynStageBegin(void)
{
    sGfx.count[0] = sGfx.count[1] = 0;
    __atomic_store_n(&sVtx.count[0], 0, __ATOMIC_RELEASE);
    __atomic_store_n(&sVtx.count[1], 0, __ATOMIC_RELEASE);
    portDynFrameBegin();
}

void portDynFrameBegin(void)
{
    poolBegin(&sGfx);
    poolBegin(&sVtx);
    sStep = NULL;
}

/* ==== commands ========================================================= */

s32 portDynFreeGfx(const Gfx *gdl)
{
    const s32 at = blockOf(&sGfx, gdl);
    return (s32)((const Gfx *)blockAt(&sGfx, at < 0 ? sGfx.at : at).end - gdl);
}

/* The step that ends at GDL: its size for the pool report, and a log line when
 * it wrote more than room is kept for. */
static void endStep(const Gfx *gdl)
{
    static s32 told;
    const DynBlock block = blockAt(&sGfx, sGfx.at);
    const u32 allowed = PORT_DYN_STEP_GFX * (u32)sizeof(Gfx);
    u32 bytes;

    if (sStep == NULL || gdl < sStepStart || (const u8 *)sStepStart < block.start) return;
    bytes = (u32)((const u8 *)gdl - (const u8 *)sStepStart);
    portPoolUse("largest draw step", bytes, allowed);
    if (bytes > allowed && told < LOW_SPACE_LOG_LINES) {
        told++;
        portConLogf("ge: draw step \"%s\" wrote %u commands; room is kept for %d\n",
            sStep, bytes / (u32)sizeof(Gfx), PORT_DYN_STEP_GFX);
    }
}

static void beginStep(const Gfx *gdl, const char *step)
{
    sStep = step;
    sStepStart = gdl;
}

/* GDL when its block has COMMANDS left, else the next block's start, reached
 * by a branch written at GDL. NULL when there is no room for either. */
static Gfx *gfxRoom(Gfx *gdl, s32 commands)
{
    s32 at;
    Gfx *next;

    at = blockOf(&sGfx, gdl);
    if (at < 0) return NULL;
    sGfx.at = at;
    if (portDynFreeGfx(gdl) >= commands) return gdl;
    if (portDynFreeGfx(gdl) < 1) return NULL;
    next = (Gfx *)goOn(&sGfx, at, (const u8 *)(gdl + 1), GFX_BLOCK_BYTES);
    if (next == NULL) return NULL;
    gSPBranchList(gdl, next);
    return next;
}

Gfx *portDynRoom(Gfx *gdl, const char *step)
{
    Gfx *next;

    if (blockOf(&sGfx, gdl) < 0) return gdl; /* another list, or past the end: portDynFrameEnd tells */
    endStep(gdl);
    next = gfxRoom(gdl, PORT_DYN_STEP_GFX);
    if (next != NULL) gdl = next;
    beginStep(gdl, step);
    return gdl;
}

s32 portDynPropRoom(Gfx **gdl, s32 withalpha, const char *step)
{
    const s32 restGfx = withalpha ? PORT_DYN_REST_ALPHA_GFX : PORT_DYN_REST_GFX;
    const s32 restVtx = withalpha ? PORT_DYN_REST_ALPHA_VTX : PORT_DYN_REST_VTX;

    *gdl = portDynRoom(*gdl, step);
    if (portDynFreeGfx(*gdl) < restGfx
        && !canGoOn(&sGfx, sGfx.at, GFX_BLOCK_BYTES)) {
        portPoolExhausted(sGfx.name, restGfx * (u32)sizeof(Gfx));
        return FALSE;
    }
    if (portDynFreeVtx() < restVtx) {
        portPoolExhausted(sVtx.name, restVtx);
        return FALSE;
    }
    return TRUE;
}

/* ==== vertices, matrices and lights ==================================== */

static u32 vtxLeftInBlock(void)
{
    return (u32)(blockAt(&sVtx, sVtx.at).end - g_GfxMemPos);
}

s32 portDynFreeVtx(void)
{
    const s32 left = (s32)vtxLeftInBlock();
    return left < PORT_DYN_BLOCK_VTX && canGoOn(&sVtx, sVtx.at, PORT_DYN_BLOCK_VTX) ? PORT_DYN_BLOCK_VTX : left;
}

s32 portDynIsVertex(const void *p)
{
    if ((const u8 *)p >= g_VtxBuffers[0] && (const u8 *)p < g_VtxBuffers[2]) return TRUE;
    for (s32 half = 0; half < 2; half++) {
        const s32 count = __atomic_load_n(&sVtx.count[half], __ATOMIC_ACQUIRE);
        for (s32 i = 0; i < count; i++) {
            if ((const u8 *)p >= sVtx.added[half][i].start && (const u8 *)p < sVtx.added[half][i].end) return TRUE;
        }
    }
    return FALSE;
}

void *portDynAllocate(s32 count, u32 elementBytes, u32 alignment)
{
    const DynBlock block = blockAt(&sVtx, sVtx.at);
    const u64 bytes = ((u64)(u32)count * elementBytes + alignment - 1) & ~(u64)(alignment - 1);
    const s32 valid = count >= 0 && g_GfxMemPos >= block.start && g_GfxMemPos <= block.end;
    u8 *pos = g_GfxMemPos;

    if (valid && bytes > vtxLeftInBlock() && bytes <= 0x7fffffff) {
        pos = goOn(&sVtx, sVtx.at, g_GfxMemPos, bytes < PORT_DYN_BLOCK_VTX ? PORT_DYN_BLOCK_VTX : (u32)bytes);
        if (pos != NULL) {
            g_GfxMemPos = pos;
            PORT_POISON(pos, vtxLeftInBlock());
        }
    }
    if (!valid || pos == NULL || bytes > vtxLeftInBlock()) {
        sysFatalError("Frame data buffer exhausted (request %u x %u, remaining %u bytes)",
            (u32)count, elementBytes, valid ? vtxLeftInBlock() : 0);
        return NULL; /* The fatal handler terminates; never advance into textures. */
    }
    g_GfxMemPos += (u32)bytes;
    PORT_UNPOISON(pos, (u64)(u32)count * elementBytes); /* the alignment pad stays poisoned */
    return pos;
}

/* ==== the report ======================================================= */

static PortDynUse poolUse(const DynPool *pool, const void *pos)
{
    const s32 half = g_GfxActiveBufferIndex;
    PortDynUse use = { (s32)((const u8 *)pos - blockAt(pool, pool->at).start), 0 };

    for (s32 at = 0; at <= pool->count[half]; at++) {
        const DynBlock block = blockAt(pool, at);
        use.size += (s32)(block.end - block.start);
        if (at < pool->at) use.used += (s32)block.left;
    }
    portPoolUse(pool->name, (u32)use.used, (u32)use.size);
    return use;
}

s32 portDynFrameEnd(const Gfx *gdl, PortDynUse *gfx, PortDynUse *vtx)
{
    const s32 at = blockOf(&sGfx, gdl);

    if (at >= 0) sGfx.at = at;
    endStep(gdl);
    sStep = NULL;
    *gfx = poolUse(&sGfx, gdl);
    *vtx = poolUse(&sVtx, g_GfxMemPos);
    return at >= 0;
}
