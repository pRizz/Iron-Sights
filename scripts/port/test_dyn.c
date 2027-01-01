/* ROM-free integration checks for the native frame pools (FORK-146). */
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>
#include "src/game/dyn.c"
#include "port/src/port_dyn.c"
#include "port/src/port_dynsub.c" /* upstream 1.1.0's spare arena, which dyn.c's pointer test names */

static jmp_buf failure;
void sysFatalError(const char *format, ...) { (void)format; longjmp(failure, 1); }
void osSyncPrintf(const char *format, ...)
{
    va_list args; va_start(args, format); vfprintf(stderr, format, args); va_end(args); abort();
}
void portConLogf(const char *format, ...) { (void)format; }

/* The pool report, kept so that the checks can read it. */
static u32 sUsed[3], sRefusals; /* graphics buffer, vertex pool, largest draw step */
void portPoolUse(const char *pool, u32 used, u32 size)
{
    (void)size;
    sUsed[pool[0] == 'g' ? 0 : pool[0] == 'v' ? 1 : 2] = used;
}
void portPoolExhausted(const char *pool, u32 request) { (void)pool; (void)request; sRefusals++; }

/* The stage's bank: hands out blocks at odd addresses, as one the game has
 * allocated from during play may. */
static u8 *sBank;
static s32 sBankLeft, sBankBlocks;
s32 mempGetBankSizeLeft(u8 bank) { assert(bank == MEMPOOL_STAGE); return sBankLeft; }
void *mempAllocBytesInBank(u32 bytes, u8 bank)
{
    u8 *block = sBank + 4;
    assert(bank == MEMPOOL_STAGE && (s32)bytes + 4 <= sBankLeft);
    sBank += bytes + 4; sBankLeft -= (s32)bytes + 4; sBankBlocks++;
    return block;
}

#define GFX_HALF 12288 /* commands */
#define VTX_HALF (128 * 1024)
#define BANK_BYTES (PORT_DYN_BANK_RESERVE + 8 * 1024 * 1024)

static u8 *sGfxStore, *sVtxStore, *sBankStore;

static void stage(s32 bankBytes)
{
    g_GfxBuffers[0] = sGfxStore; g_GfxBuffers[1] = sGfxStore + GFX_HALF * sizeof(Gfx);
    g_GfxBuffers[2] = g_GfxBuffers[1] + GFX_HALF * sizeof(Gfx);
    g_VtxBuffers[0] = sVtxStore; g_VtxBuffers[1] = sVtxStore + VTX_HALF; g_VtxBuffers[2] = sVtxStore + 2 * VTX_HALF;
    g_GfxActiveBufferIndex = 0; g_GfxMemPos = g_VtxBuffers[0];
    sBank = sBankStore; sBankLeft = bankBytes; sBankBlocks = 0; sRefusals = 0;
    portDynStageBegin();
}

static void rejected(s32 count, u32 bytes)
{
    u8 *before = g_GfxMemPos;
    if (!setjmp(failure)) { portDynAllocate(count, bytes, 1); assert(!"Allocation should fail"); }
    assert(g_GfxMemPos == before);
}

/* Does the command at GDL go on at NEXT, never to come back? */
static s32 branchesTo(const Gfx *gdl, const Gfx *next)
{
    return ((u32)gdl->words.w0 >> 16) == (((u32)(u8)G_DL << 8) | G_DL_NOPUSH) && gdl->words.w1 == (uintptr_t)next;
}

static void testSmallHalves(void)
{
    /* Arrange: two small frame halves followed by texture sentinels, and a bank with nothing to give. */
    u8 storage[256]; memset(storage, 0xa5, sizeof(storage));
    stage(0);
    g_VtxBuffers[0] = storage; g_VtxBuffers[1] = storage + 64; g_VtxBuffers[2] = storage + 128;
    g_GfxMemPos = storage;

    /* Act/assert: capacity covers generated arms, preserving larger budgets. */
    /* 512 KB a player at 64 bits (WIN64-004), 256 KB at 32. */
    assert(PORT_DYN_VERTEX_MIN_PER_PLAYER == (IS_64_BIT ? 512 : 256) * 1024);
    for (s32 players = 1; players <= 4; players++)
        assert(portDynVertexCapacity(81920, players) == PORT_DYN_VERTEX_MIN_PER_PLAYER * players);
    assert(portDynVertexCapacity(4 * 1024 * 1024, 1) == 4 * 1024 * 1024);

    /* Act/assert: original alignment and all four allocation entry points. */
    assert(dynAllocate(1) == storage); assert(g_GfxMemPos == storage + 16);
    assert(dynAllocateVertices(1) == storage + 16);
    assert(dynAllocateLights(1) == storage + 32);
    g_GfxMemPos = storage;
    assert(dynAllocateMatrix() == storage); assert(g_GfxMemPos == storage + 64);
    rejected(1, 1); rejected(-1, 1); rejected(0x7fffffff, sizeof(Vtx));

    /* Act/assert: swapping resets only the active half; overflow cannot touch textures. */
    dynSwapBuffers(); assert(g_GfxMemPos == storage + 64);
    assert(dynAllocate(64) == storage + 64); rejected(1, 1);
    for (s32 i = 128; i < 256; i++) assert(storage[i] == 0xa5);
}

static void testCommandsGrow(void)
{
    PortDynUse gfx, vtx;
    Gfx *gdl, *low, *next, *other;

    /* A step that fits stays where it is; one that may not goes on in a new, aligned block. */
    stage(BANK_BYTES);
    gdl = dynGetMasterDisplayList();
    assert(portDynRoom(gdl, "first") == gdl && sBankBlocks == 0);
    low = gdl + GFX_HALF - PORT_DYN_STEP_GFX + 1;
    assert(portDynRoom(low - 1, "fits") == low - 1);
    next = portDynRoom(low, "grows");
    assert(next != low && sBankBlocks == 1 && ((uintptr_t)next & 15) == 0 && branchesTo(low, next));
    assert(dynGetFreeGfx(next) == PORT_DYN_BLOCK_GFX && dynGetFreeGfx2(low) == PORT_DYN_STEP_GFX - 1);

    /* The frame's use counts both blocks and the branch between them. */
    assert(portDynFrameEnd(next + 10, &gfx, &vtx));
    assert(gfx.used == (GFX_HALF - PORT_DYN_STEP_GFX + 2 + 10) * (s32)sizeof(Gfx) && sUsed[0] == (u32)gfx.used);
    assert(gfx.size == (GFX_HALF + PORT_DYN_BLOCK_GFX) * (s32)sizeof(Gfx));

    /* The other half gets its own block: the renderer may still read the first's. */
    dynSwapBuffers();
    gdl = dynGetMasterDisplayList();
    other = portDynRoom(gdl + GFX_HALF - 1, "other half");
    assert(sBankBlocks == 2 && other != next && branchesTo(gdl + GFX_HALF - 1, other));

    /* Later frames use the same blocks again. */
    dynSwapBuffers();
    assert(portDynRoom((Gfx *)g_GfxBuffers[0] + GFX_HALF - 5, "again") == next && sBankBlocks == 2);

    /* A caller that drops what it drew goes back to the earlier block. */
    gdl = (Gfx *)g_GfxBuffers[0] + 100;
    assert(portDynRoom(gdl, "went back") == gdl);
    assert(portDynFrameEnd(gdl, &gfx, &vtx) && gfx.used == 100 * (s32)sizeof(Gfx));

    /* Another list is left alone. */
    assert(portDynRoom((Gfx *)sBankStore + 3 * PORT_DYN_BLOCK_GFX, "not the frame's") == (Gfx *)sBankStore + 3 * PORT_DYN_BLOCK_GFX);

    /* A step that writes past the end of a block is told, not followed. */
    assert(!portDynFrameEnd((Gfx *)g_GfxBuffers[0] - 1, &gfx, &vtx));

    /* A new stage has none of the last one's blocks. */
    stage(BANK_BYTES);
    assert(portDynFreeGfx((Gfx *)g_GfxBuffers[0]) == GFX_HALF);
    assert(portDynFrameEnd((Gfx *)g_GfxBuffers[0], &gfx, &vtx) && gfx.size == GFX_HALF * (s32)sizeof(Gfx));
}

static void testStepIsMeasured(void)
{
    PortDynUse gfx, vtx;
    stage(BANK_BYTES);
    Gfx *gdl = portDynRoom(dynGetMasterDisplayList(), "a");
    gdl = portDynRoom(gdl + 40, "b");
    assert(sUsed[2] == 40 * sizeof(Gfx));
    portDynFrameEnd(gdl + 7, &gfx, &vtx);
    assert(sUsed[2] == 7 * sizeof(Gfx));
}

static void testPropsAreLeftOutOnlyAtTheCeiling(void)
{
    Gfx *end, *gdl;

    /* With a bank to grow from, a prop is always drawn. */
    stage(BANK_BYTES);
    end = (Gfx *)g_GfxBuffers[1];
    gdl = end - 1;
    assert(portDynPropRoom(&gdl, 0, "prop") && gdl != end - 1 && sRefusals == 0);

    /* With none, an opaque prop leaves room for the rest of the frame, a translucent one less. */
    stage(PORT_DYN_BANK_RESERVE);
    gdl = end - PORT_DYN_REST_ALPHA_GFX;
    assert(!portDynPropRoom(&gdl, 0, "prop") && sRefusals == 1);
    assert(portDynPropRoom(&gdl, 1, "prop") && gdl == end - PORT_DYN_REST_ALPHA_GFX);
    gdl++;
    assert(!portDynPropRoom(&gdl, 1, "prop") && sRefusals == 2 && sBankBlocks == 0);
    assert(portDynRoom(gdl, "must be drawn") == gdl);

    /* The same for the vertex pool. */
    gdl = (Gfx *)g_GfxBuffers[1]; g_GfxActiveBufferIndex = 1; portDynFrameBegin(); /* an empty graphics half */
    g_GfxBuffers[2] = g_GfxBuffers[1] + GFX_HALF * sizeof(Gfx);
    g_GfxMemPos = g_VtxBuffers[2] - PORT_DYN_REST_ALPHA_VTX;
    assert(portDynPropRoom(&gdl, 1, "prop"));
    g_GfxMemPos++;
    assert(!portDynPropRoom(&gdl, 1, "prop"));
}

static void testBlocksPerHalfAreBounded(void)
{
    /* A bank that could give more than a half may take. */
    stage(0x7fffffff);
    for (s32 i = 0; i < PORT_DYN_MAX_BLOCKS; i++) sGfx.added[0][i] = (DynBlock){ sBankStore, sBankStore + GFX_BLOCK_BYTES, 0 };
    sGfx.count[0] = PORT_DYN_MAX_BLOCKS;
    sGfx.at = PORT_DYN_MAX_BLOCKS;
    Gfx *low = (Gfx *)(sBankStore + GFX_BLOCK_BYTES) - 1;
    assert(portDynRoom(low, "last block") == low && sBankBlocks == 0);
}

static void testVerticesGrow(void)
{
    PortDynUse gfx, vtx;
    u8 *first, *grown, *large;

    stage(BANK_BYTES);
    first = dynAllocate(VTX_HALF - 32);
    assert(first == sVtxStore && dynGetFreeVtx() == PORT_DYN_BLOCK_VTX);
    grown = dynAllocate(64);
    assert(sBankBlocks == 1 && ((uintptr_t)grown & 15) == 0 && (grown < sVtxStore || grown >= g_VtxBuffers[2]));
    memset(grown, 1, 64);
    assert(portIsDynVertexPointer(grown) && portIsDynVertexPointer(first) && !portIsDynVertexPointer(sGfxStore));
    assert(dynAllocate(16) == (void *)(grown + 64));

    /* A request larger than a block gets one its own size. */
    large = dynAllocate(PORT_DYN_BLOCK_VTX * 2);
    assert(sBankBlocks == 2 && portIsDynVertexPointer(large + PORT_DYN_BLOCK_VTX * 2 - 1));
    portDynFrameEnd((Gfx *)g_GfxBuffers[0], &gfx, &vtx);
    assert(vtx.used == VTX_HALF - 32 + 80 + PORT_DYN_BLOCK_VTX * 2);
    assert(vtx.size == VTX_HALF + PORT_DYN_BLOCK_VTX * 3);

    /* The renderer still knows the finished half's blocks; the next frame there uses them again. */
    dynSwapBuffers();
    assert(portIsDynVertexPointer(grown));
    dynSwapBuffers();
    dynAllocate(VTX_HALF);
    assert(dynAllocate(16) == (void *)grown && sBankBlocks == 2);

    /* With nothing left to grow from, the pool stops the game as before. */
    stage(PORT_DYN_BANK_RESERVE);
    dynAllocate(VTX_HALF);
    assert(dynGetFreeVtx() == 0);
    rejected(1, 1);
}

int main(void)
{
    sGfxStore = calloc(2 * GFX_HALF, sizeof(Gfx)); sVtxStore = aligned_alloc(16, 2 * VTX_HALF);
    sBankStore = aligned_alloc(16, BANK_BYTES);
    assert(sGfxStore && sVtxStore && sBankStore);
    testSmallHalves();
    testCommandsGrow();
    testStepIsMeasured();
    testPropsAreLeftOutOnlyAtTheCeiling();
    testBlocksPerHalfAreBounded();
    testVerticesGrow();
    free(sGfxStore); free(sVtxStore); free(sBankStore);
    puts("Native frame allocation checks passed");
    return 0;
}
