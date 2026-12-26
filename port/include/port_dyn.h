/**
 * The frame pools on PC (FORK-146; src/game/dyn.c has the game's side).
 *
 * A frame's drawing commands go into the graphics buffer and its vertices,
 * matrices and lights into the vertex pool. Each has two halves, one built
 * while the other is drawn. The stage's tokens size them for the original's
 * guards, so each half grows: when it runs low it goes on in another block
 * from the stage's memory bank, which it keeps and uses again until the stage
 * ends. The commands jump to a new block with a branch, which the renderer
 * follows as the console did.
 *
 * Commands are written through a bare pointer in hundreds of places, so room
 * is asked for between things drawn, never at each command: portDynRoom before
 * a section that must be drawn, portDynPropRoom before one that can be left
 * out. Neither may write more than PORT_DYN_STEP_GFX commands before the next
 * call; port_pools.h's "largest draw step" shows how near that they come. The
 * vertex pool has one allocator, which grows it by itself.
 */
#ifndef PORT_DYN_H
#define PORT_DYN_H
#include <ultra64.h>
#include <platform_info.h>

/* The vertex pool's least size a player. A 64-bit build takes 512 KB in
 * every stage (WIN64-004): the owner's play of Dam and Facility used about
 * 1.47 times the automated runs' largest peak, past half of 256 KB. A 32-bit
 * build keeps 256 KB, within its 2 GB address space. */
#if IS_64_BIT
#define PORT_DYN_VERTEX_MIN_PER_PLAYER (512 * 1024)
#else
#define PORT_DYN_VERTEX_MIN_PER_PLAYER (256 * 1024)
#endif

/* What one drawn thing may write before room is asked for again. */
#define PORT_DYN_STEP_GFX 4096

/* When a half can grow no more, a thing that can be left out must leave this
 * much for what cannot (the rooms, the gun, the HUD). The translucent pass may
 * go on longer: it turns the matrices of what the opaque pass drew into the
 * renderer's form, and so must run for them. */
#define PORT_DYN_REST_GFX 16384
#define PORT_DYN_REST_VTX (64 * 1024)
#define PORT_DYN_REST_ALPHA_GFX 4096
#define PORT_DYN_REST_ALPHA_VTX (16 * 1024)

/* A block added to a half, how many each half may add, and what growth must
 * leave in the stage's bank for the game's own requests during play. */
#define PORT_DYN_BLOCK_GFX 16384
#define PORT_DYN_BLOCK_VTX (256 * 1024)
#define PORT_DYN_MAX_BLOCKS 15
#define PORT_DYN_BANK_RESERVE (4 * 1024 * 1024)

/** The least size of a half of the vertex pool; larger sizes are kept. */
s32 portDynVertexCapacity(s32 inheritedBytes, s32 players);

/* A half's first size: BYTES, or GE_DYN_FIRST kilobytes when a harness run
 * asks for less, so that ordinary play makes the pools grow. */
s32 portDynFirstBytes(s32 bytes);

/** A stage's pools were just made: they have no added blocks yet. */
void portDynStageBegin(void);

/** A frame begins in the active half: it writes from the first block again. */
void portDynFrameBegin(void);

/**
 * Where to go on writing commands: GDL, or the start of another block when
 * GDL's has less than a step left. STEP names what is drawn next, for the log
 * line of one that writes more than a step. A list that is not the frame's is
 * left alone. The text functions ask at each line (textrelated.c): text is
 * what a menu page writes most of.
 */
Gfx *portDynRoom(Gfx *gdl, const char *step);

/**
 * The same for a character, object or effect, moving *GDL. FALSE when the
 * pools can grow no more and drawing it could leave too little for the rest
 * of the frame: it is then left out of this frame.
 */
s32 portDynPropRoom(Gfx **gdl, s32 withalpha, const char *step);

/** The commands left in GDL's block; negative past its end. */
s32 portDynFreeGfx(const Gfx *gdl);

/** The largest request the vertex pool can still meet, in bytes. */
s32 portDynFreeVtx(void);

/** Is P in either half of the vertex pool? The render thread asks this too. */
s32 portDynIsVertex(const void *p);

typedef struct PortDynUse {
    s32 used, size; /* bytes, over every block of the active half */
} PortDynUse;

/** Tells port_pools.h this frame's use of both pools, and gives it. FALSE when
 * the frame's commands, which end at GDL, ran past the end of a block. */
s32 portDynFrameEnd(const Gfx *gdl, PortDynUse *gfx, PortDynUse *vtx);

/* Native frame data includes generated arms and their transition depth lists. */
void *portDynAllocate(s32 count, u32 elementBytes, u32 alignment);
#endif
