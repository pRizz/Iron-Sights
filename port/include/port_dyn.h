#ifndef PORT_DYN_H
#define PORT_DYN_H
#include <ultra64.h>
#include <platform_info.h>

/* The vertex pool's least size a player. A 64-bit build takes 512 KB in
 * every stage (WIN64-004): the owner's play of Dam and Facility used about
 * 1.47 times the automated runs' largest peak, past half of 256 KB, and a
 * full pool stops the game ("Frame data buffer exhausted"). A 32-bit build
 * keeps 256 KB, within its 2 GB address space. */
#if IS_64_BIT
#define PORT_DYN_VERTEX_MIN_PER_PLAYER (512 * 1024)
#else
#define PORT_DYN_VERTEX_MIN_PER_PLAYER (256 * 1024)
#endif

/* The graphics buffer's least size, in display-list commands for each half
 * (FORK-146). The stages' own sizes hold the original's guards; Reinforcements
 * with Enemy X-Ray and Enemy Boxes wrote 171,832 bytes (21,479 commands) into
 * Archives' 143,360, and the renderer ran the vertices past the end as
 * commands. With room to finish, the largest run measured wrote 229,504; this
 * is over twice that. Kept bodies add their own room. */
#define PORT_DYN_GFX_MIN_COMMANDS 65536

/* What a character or object must leave free, or it is not drawn this frame:
 * the first pair in the opaque pass and Enemy X-Ray, for all that is drawn
 * after them (the other rooms, glass, the gun, the HUD), and the second in the
 * translucent pass, which also turns the matrices of what the opaque pass drew
 * into the renderer's form and so must run for them. */
#define PORT_DYN_PROP_GFX_ROOM 16384
#define PORT_DYN_PROP_VTX_ROOM (64 * 1024)
#define PORT_DYN_ALPHA_GFX_ROOM 4096
#define PORT_DYN_ALPHA_VTX_ROOM (16 * 1024)

s32 portDynGfxCapacity(s32 inheritedBytes);
s32 portDynPropFits(const Gfx *gdl, s32 withalpha);

/* Native frame data includes generated arms and their transition depth lists. */
s32 portDynVertexCapacity(s32 inheritedBytes, s32 players);
void *portDynAllocate(s32 count, u32 elementBytes, u32 alignment);
#endif
