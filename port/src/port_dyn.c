/* Native frame-pool headroom and a guard before any auxiliary-data write. */
#include <stdint.h>
#include <platform_info.h>
#include "port_dyn.h"
#include "port_poison.h"

extern u8 *g_GfxBuffers[3], *g_VtxBuffers[3], *g_GfxMemPos;
extern u8 g_GfxActiveBufferIndex;
extern void sysFatalError(const char *format, ...);

s32 portDynVertexCapacity(s32 inheritedBytes, s32 players)
{
    const s32 minimum = PORT_DYN_VERTEX_MIN_PER_PLAYER * players;
    return inheritedBytes < minimum ? minimum : inheritedBytes;
}

s32 portDynGfxCapacity(s32 inheritedBytes)
{
    const s32 minimum = PORT_DYN_GFX_MIN_COMMANDS * (s32)sizeof(Gfx);
    return inheritedBytes < minimum ? minimum : inheritedBytes;
}

/* FORK-146: FALSE when drawing one more character or object could leave too
 * little of either pool for the rest of the frame. */
s32 portDynPropFits(const Gfx *gdl, s32 withalpha)
{
    const s32 gfxRoom = (withalpha ? PORT_DYN_ALPHA_GFX_ROOM : PORT_DYN_PROP_GFX_ROOM) * (s32)sizeof(Gfx);
    const s32 vtxRoom = withalpha ? PORT_DYN_ALPHA_VTX_ROOM : PORT_DYN_PROP_VTX_ROOM;
    return g_GfxBuffers[g_GfxActiveBufferIndex + 1] - (const u8 *)gdl >= gfxRoom
        && g_VtxBuffers[g_GfxActiveBufferIndex + 1] - g_GfxMemPos >= vtxRoom;
}

void *portDynAllocate(s32 count, u32 elementBytes, u32 alignment)
{
    const uintptr_t pos = (uintptr_t)g_GfxMemPos;
    const uintptr_t start = (uintptr_t)g_VtxBuffers[g_GfxActiveBufferIndex];
    const uintptr_t end = (uintptr_t)g_VtxBuffers[g_GfxActiveBufferIndex + 1];
    const u64 bytes = ((u64)(u32)count * elementBytes + alignment - 1) & ~(u64)(alignment - 1);
    if (count < 0 || pos < start || pos > end || bytes > end - pos) {
        sysFatalError("Frame data buffer exhausted (request %u x %u, remaining %u bytes)",
            (u32)count, elementBytes, pos <= end ? (u32)(end - pos) : 0);
        return NULL; /* The fatal handler terminates; never advance into textures. */
    }
    g_GfxMemPos += (u32)bytes;
    PORT_UNPOISON((void *)pos, (u64)(u32)count * elementBytes); /* the alignment pad stays poisoned */
    return (void *)pos;
}
