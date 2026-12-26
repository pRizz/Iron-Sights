#include <ultra64.h>
#include "dyn.h"
#include <token.h>
#include <str.h>
#include <memp.h>
#include <macro.h>
#include <deb.h>

#ifndef TARGET_N64
#include <stdio.h> /* GE_ROOM_AUDIT dyn-pool watch (see bg.c) */
#include <string.h> /* strlen */
#include "port_dyn.h"
#include "port_lp64.h" /* LP64-004: portLp64PoolFatal; LP64-005: portLp64PoolUse */
#include "port_lp64_budget.h" /* LP64-006 Task 11: portLp64StageBudget */
#include "port_poison.h"
#include "port_dead_bodies.h"
#endif

/**
 * This file handles memory usage for graphics related tasks.
 *
 * There are two pools, "gfx" and "vtx", which are used to store different data.
 *
 * The gfx pool (g_GfxBuffers) is sized based on the stage's -mgfx
 * argument. It contains only the master display list's GBI bytecode.
 * The master gdl is passed through all rendering functions in the game engine,
 * where each appends to the display list.
 *
 * The vtx pool (g_VtxBuffers) is sized based on the stage's -mvtx argument.
 * It is used for auxiliary graphics data such as vertex arrays, matrices and
 * colours.
 *
 * Both the gfx and vtx pools are split into two buffers of equal size.
 * Only one buffer is active at a time - the other is being drawn to the screen
 * while the active one is being built. Each time a frame is finished the active
 * buffer index is swapped to the other one.
 *
 * Both the gfx and vtx pools have a third element in them, but this is just a
 * marker for the end of the second element's allocation.
 */

u8 *g_GfxBuffers[3];
u8 *g_VtxBuffers[3];
u8 *g_GfxMemPos;
u8 g_GfxActiveBufferIndex;
s32 g_GfxRequestedDisplayList;
s32 D_800482E0 = 0;
s32 g_GfxSizesByPlayerCount[] = {0x10000, 0x18000, 0x20000, 0x28000};
s32 g_VtxSizesByPlayerCount[] = {0x10000, 0x18000, 0x20000, 0x28000};

char membars_string1[] = ">>>>>>>>>>>>>>>>>>>>>>>>>";
char membars_string2[] = "=========================";
char membars_string3[] = "-------------------------";

void dynInit(void) {
    debTryAdd(&D_800482E0, "dyn_c_debug");
}

void dynInitMemory(void) {
    if (tokenFind(1, "-mgfx")) {
        g_GfxSizesByPlayerCount[getPlayerCount() - 1] = strtol(tokenFind(1, "-mgfx"), NULL, 0) * 1024;
    }
    if (tokenFind(1, "-mvtx")) {
        g_VtxSizesByPlayerCount[getPlayerCount() - 1] = strtol(tokenFind(1, "-mvtx"), NULL, 0) * 1024;
    }

#ifndef TARGET_N64
    // Double graphics buffers size on PC to avoid graphics corruption bugs
    g_GfxSizesByPlayerCount[getPlayerCount() - 1] *= 2;
#if IS_64_BIT
    /* LP64-004 decision 4: the buffer's unit is the display-list command,
     * which is 16 bytes at 64 bits, so it holds as many commands as at 32. */
    g_GfxSizesByPlayerCount[getPlayerCount() - 1] *= (s32) (sizeof(Gfx) / 8);
#endif
    g_VtxSizesByPlayerCount[getPlayerCount() - 1] *= 2;
    g_VtxSizesByPlayerCount[getPlayerCount() - 1] = portDynVertexCapacity(
        g_VtxSizesByPlayerCount[getPlayerCount() - 1], getPlayerCount());
#if IS_64_BIT
    { /* LP64-006 Task 11: twice the soak's peak where it passed half (port_lp64_budget.c) */
        extern s32 g_StageNum;
        g_GfxSizesByPlayerCount[getPlayerCount() - 1] = (s32)portLp64StageBudget("graphics buffer", g_StageNum,
            (u32)g_GfxSizesByPlayerCount[getPlayerCount() - 1]);
        g_VtxSizesByPlayerCount[getPlayerCount() - 1] = (s32)portLp64StageBudget("vertex pool", g_StageNum,
            (u32)g_VtxSizesByPlayerCount[getPlayerCount() - 1]);
    }
#endif
#endif

#ifndef TARGET_N64
    g_GfxSizesByPlayerCount[getPlayerCount() - 1] = portDynGfxCapacity(
        g_GfxSizesByPlayerCount[getPlayerCount() - 1]); /* FORK-146 */
    /* Visual Dead Bodies Kept (FORK-114): this is the first of the stage's
     * pools to be sized, so the stage's level is read here. Each buffer gets
     * room for the kept bodies drawn in one frame; nothing at Original. */
    portDeadBodiesStageBegin();
    g_GfxSizesByPlayerCount[getPlayerCount() - 1] += portDeadBodiesGfxBytes() * (s32) (sizeof(Gfx) / 8);
    g_VtxSizesByPlayerCount[getPlayerCount() - 1] += portDeadBodiesVtxBytes();
#endif

    g_GfxBuffers[0] = mempAllocBytesInBank(g_GfxSizesByPlayerCount[getPlayerCount() - 1] * 2, MEMPOOL_STAGE);
    g_GfxBuffers[1] = (g_GfxBuffers[0] + g_GfxSizesByPlayerCount[getPlayerCount() - 1]);
    g_GfxBuffers[2] = (g_GfxBuffers[1] + g_GfxSizesByPlayerCount[getPlayerCount() - 1]);

    g_VtxBuffers[0] = mempAllocBytesInBank(g_VtxSizesByPlayerCount[getPlayerCount() - 1] * 2, MEMPOOL_STAGE);
    g_VtxBuffers[1] = (g_VtxBuffers[0] + g_VtxSizesByPlayerCount[getPlayerCount() - 1]);
    g_VtxBuffers[2] = (g_VtxBuffers[1] + g_VtxSizesByPlayerCount[getPlayerCount() - 1]);

    g_GfxActiveBufferIndex = 0;
    g_GfxRequestedDisplayList = FALSE;
    g_GfxMemPos = g_VtxBuffers[0];

#ifndef TARGET_N64
    { /* GE_ROOM_AUDIT: record the pool sizes this stage actually got; if the
       * -mgfx/-mvtx stage tokens fail to parse, the 64KB defaults apply. */
        extern s32 portRoomAuditEnabled(void);
        if (portRoomAuditEnabled()) {
            fprintf(stderr, "roomaudit: dyn init gfx=%dKB vtx=%dKB players=%d (mgfx tok %s, mvtx tok %s)\n",
                    g_GfxSizesByPlayerCount[getPlayerCount() - 1] / 1024,
                    g_VtxSizesByPlayerCount[getPlayerCount() - 1] / 1024,
                    getPlayerCount(),
                    tokenFind(1, "-mgfx") ? "found" : "MISSING",
                    tokenFind(1, "-mvtx") ? "found" : "MISSING");
            fflush(stderr);
        }
    }
#endif
}

Gfx *dynGetMasterDisplayList(void) {
    g_GfxRequestedDisplayList = TRUE;
#ifndef TARGET_N64
    /* Sanitizer builds: the half this frame writes is poisoned past what it
     * has allocated so far, and portDynAllocate unpoisons each block. Not at
     * dynSwapBuffers: the half the last frame wrote is read by the renderer
     * after the swap (rspGfxTaskStart, video.c's render thread), and the half
     * before it may be in flight until boss.c admits this frame. */
    PORT_POISON(g_GfxMemPos, g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_GfxMemPos);
#endif

    return (Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex];
}

s32 dynGetFreeGfx2(Gfx *gdl) {
    return (Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex + 1] - gdl;
}

/**
 * Address: 7F0BD6C4
 */
Vtx *dynAllocateVertices(s32 count) 
{
#ifndef TARGET_N64
    return portDynAllocate(count, sizeof(Vtx), 1);
#else
    void *ptr = g_GfxMemPos;
	g_GfxMemPos += count * sizeof(Vtx);
	return ptr;
#endif
}

Mtx *dynAllocateMatrix(void)
{
#ifndef TARGET_N64
    return portDynAllocate(1, sizeof(Mtx), 1);
#else
	void *ptr = g_GfxMemPos;
	g_GfxMemPos += sizeof(Mtx);
	return ptr;
#endif
}

/**
 * Address: 7F0BD6F8
 */
Light *dynAllocateLights(s32 count)
{
#ifndef TARGET_N64
    return portDynAllocate(count, sizeof(Light), 1);
#else
    void *ptr = g_GfxMemPos;
    g_GfxMemPos += count * sizeof(Light);
    return ptr;
#endif
}

void *dynAllocate(s32 size) {
#ifndef TARGET_N64
    return portDynAllocate(size, 1, 16);
#else
    void *ptr = g_GfxMemPos;
	size = ALIGN16_a(size);
	g_GfxMemPos += size;
	return ptr;
#endif
}

#ifndef TARGET_N64
/* port: is p inside the per-frame dynamic vertex arena (both halves)? The
 * GPU-retained part cache (gfx_roomcache.inl) must not key on such a
 * pointer - the front end and glass rebuild those vertices every frame. */
s32 portIsDynVertexPointer(const void *p)
{
    return (const u8 *)p >= (const u8 *)g_VtxBuffers[0] && (const u8 *)p < (const u8 *)g_VtxBuffers[2];
}
#endif
void dynSwapBuffers(void) {
    g_GfxActiveBufferIndex = (g_GfxActiveBufferIndex ^ 1);
    g_GfxRequestedDisplayList = FALSE;
    g_GfxMemPos = g_VtxBuffers[g_GfxActiveBufferIndex];
}

void dynRemovedFunc(Gfx *gdl) {
}

s32 dynGetFreeGfx(Gfx *gdl) {
    return (Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex + 1] - gdl;
}

s32 dynGetFreeVtx(void) {
	return g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_GfxMemPos;
}

// Address 0x7F0BD7CC NTSC
void dynCalculateMembarLength(const char* arg0, f32 arg1, f32 arg2)
{
    s32 len;
    f32 zero = 0;
    
    len = strlen(arg0);
    
    arg1 /= arg2;
    
    if(zero);
    
    if (arg1 < zero && len > 1)
    {
        if (len > 1)
        {
            
        }
    }
}

#ifndef TARGET_N64
/* GE_ROOM_AUDIT: frame-end check of gfx/vtx pool usage, called from boss.c
 * with the master display list's end pointer BEFORE dynSwapBuffers. Both pools
 * are unchecked bump allocators that grow with the visible-room set, so an
 * overflow silently corrupts whatever memp allocated next. */
void portDynAuditFrameEnd(Gfx *gdlEnd)
{
    extern s32 portRoomAuditEnabled(void);
    static s32 gfxHigh, vtxHigh;
    static u32 frames;
    s32 cap, used, vcap, vused;

#if IS_64_BIT
    /* LP64-004: past the end, the frame's commands have overwritten the next
     * allocation. One comparison a frame; LP64-005 owes its benchmark. */
    if ((u8 *)gdlEnd > g_GfxBuffers[g_GfxActiveBufferIndex + 1]) {
        portLp64PoolFatal("graphics buffer", (u32)((u8 *)gdlEnd - g_GfxBuffers[g_GfxActiveBufferIndex]));
    }
    /* LP64-005 Task 13: each half's use this frame, for the pool peaks. */
    portLp64PoolUse("graphics buffer", (u32)((u8 *)gdlEnd - g_GfxBuffers[g_GfxActiveBufferIndex]),
                    (u32)(g_GfxBuffers[g_GfxActiveBufferIndex + 1] - g_GfxBuffers[g_GfxActiveBufferIndex]));
    portLp64PoolUse("vertex pool", (u32)(g_GfxMemPos - g_VtxBuffers[g_GfxActiveBufferIndex]),
                    (u32)(g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_VtxBuffers[g_GfxActiveBufferIndex]));
#else
    if ((u8 *)gdlEnd > g_GfxBuffers[g_GfxActiveBufferIndex + 1]) {
        static s32 told; /* FORK-146: a crash log then names the cause */
        if (!told) fprintf(stderr, "ge: graphics buffer overrun by %d bytes\n",
                           (s32)((u8 *)gdlEnd - g_GfxBuffers[g_GfxActiveBufferIndex + 1]));
        told = TRUE;
    }
#endif

    if (!portRoomAuditEnabled() || g_GfxBuffers[0] == NULL) {
        return;
    }

    cap   = g_GfxSizesByPlayerCount[getPlayerCount() - 1];
    used  = (u8 *)gdlEnd - g_GfxBuffers[g_GfxActiveBufferIndex];
    vcap  = g_VtxSizesByPlayerCount[getPlayerCount() - 1];
    vused = g_GfxMemPos - g_VtxBuffers[g_GfxActiveBufferIndex];

    frames++;
    if (used > gfxHigh) {
        gfxHigh = used;
    }
    if (vused > vtxHigh) {
        vtxHigh = vused;
    }

    if (used > cap || vused > vcap) {
        fprintf(stderr,
                "roomaudit: *** DYN POOL OVERFLOW gfx=%d/%d vtx=%d/%d f=%u - frame data spilled into the neighbouring allocation\n",
                used, cap, vused, vcap, frames);
        fflush(stderr);
    } else if (used > cap - 0x400 || vused > vcap - 0x400) {
        fprintf(stderr, "roomaudit: *** DYN POOL NEAR-FULL gfx=%d/%d vtx=%d/%d f=%u\n",
                used, cap, vused, vcap, frames);
        fflush(stderr);
    }

    if ((frames % 60u) == 0u) {
        fprintf(stderr, "roomaudit: dyn usage gfx=%d/%d (hi %d) vtx=%d/%d (hi %d)\n",
                used, cap, gfxHigh, vused, vcap, vtxHigh);
        fflush(stderr);
    }
}
#endif /* !TARGET_N64 */


void dynDrawMembars(Gfx *gdl) {
    dynCalculateMembarLength(membars_string2, ((Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex + 1] - gdl), ((Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex + 1] - (Gfx*)g_GfxBuffers[g_GfxActiveBufferIndex]));
    dynCalculateMembarLength(membars_string2, (g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_GfxMemPos), (g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_VtxBuffers[g_GfxActiveBufferIndex]));
}
