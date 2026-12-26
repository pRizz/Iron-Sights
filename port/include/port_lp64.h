/**
 * The 64-bit address rule (scripts/port/native_64bit_plan.md, "Addresses"):
 * at 64 bits PORT_IS_HOST_ADDR (port_hostptr.h) calls any value with one of its
 * upper 32 bits set a host pointer, which holds only while nothing the game
 * addresses sits below 4 GB. These functions check that: each allocator passes
 * its region to portLp64CheckRegion, and main() runs portLp64CheckAddressSpace
 * once the arenas and the ROM image are in place.
 *
 * At 32 bits every address is below 4 GB and the rule does not apply: those
 * three are macros that generate no code.
 *
 * The asset-class guard (LP64-003 Task 4): the ten classes of ROM data the
 * design ("Converters") converts with a converter per class. Today each class
 * is converted in place by code that assumes 4-byte pointers, so at 64 bits
 * the first statement of each in-place conversion is
 * portLp64RequireConverter(class), which stops the game, named, unless the
 * class is marked converted in port_lp64.c. LP64-004 marks a class there in
 * the commit that lands its converter. At 32 bits the in-place conversions
 * are the shipped path: the guard is a macro that generates no code and every
 * class counts as converted.
 *
 * The pool stop (LP64-004 Task 2): at 64 bits records and display-list
 * commands grow, so some of the game's pools hold less than at 32 bits. The
 * music heap and the graphics buffer fail without a word, and what follows
 * writes over other memory: portLp64PoolFatal stops the game instead. At 32
 * bits it is a macro that generates no code. The reports of how full each pool
 * is were here until FORK-146 and are in port_pools.h, for every build.
 */
#ifndef PORT_LP64_H
#define PORT_LP64_H

#include <stddef.h>
#include <PR/ultratypes.h>
#include "platform_info.h"

/** The design's asset classes, in the design's order (not the boot's). */
enum PortLp64Asset
{
    PORT_LP64_TEXT_BANKS,
    PORT_LP64_FONTS,
    PORT_LP64_TEXTURES,
    PORT_LP64_ANIMATIONS,
    PORT_LP64_MODELS,
    PORT_LP64_COLLISION,
    PORT_LP64_SETUPS,
    PORT_LP64_BACKGROUNDS,
    PORT_LP64_AUDIO_BANKS,
    PORT_LP64_MUSIC,
    PORT_LP64_ASSET_COUNT
};

#if IS_64_BIT
#ifdef __cplusplus
extern "C" {
#endif

/** True when the whole region [start, start + size) is at or above 4 GB. Pure. */
int portLp64RegionIsHigh(const void *start, size_t size);

/**
 * Stops the game with exit status 4, naming NAME, when the region is not
 * wholly above 4 GB; otherwise remembers it for portLp64CheckAddressSpace's
 * report.
 */
void portLp64CheckRegion(const char *name, const void *start, size_t size);

/**
 * Checks the main executable's loaded segments, a malloc block and a stack
 * address the same way, then logs "ge: lp64: address space OK" with the name
 * and start of each remembered region.
 */
void portLp64CheckAddressSpace(void);

/** True once the class has a 64-bit converter (the table in port_lp64.c). */
int portLp64AssetConverted(enum PortLp64Asset asset);

/**
 * Stops the game with exit status 5 when the class is marked unconverted (an
 * entry of port_lp64.c's table set to 0, or GE_LP64_TEST_UNCONVERTED in a test
 * build), logging: ge: lp64: stopping: asset class "NAME" is marked
 * unconverted in this build. Returns when it is converted.
 */
void portLp64RequireConverter(enum PortLp64Asset asset);

/** Logs port_pools.h's exhausted line for POOL, always, then stops the game with exit status 6. */
void portLp64PoolFatal(const char *pool, u32 request);

/**
 * The stop notice (port_lp64_notice.c, LP64-007 Task 6): whether a 64-bit
 * stop shows its line in a message box. Pure: 0 when HAVEVIDEO is 0 (a
 * headless build), when NOINPUT (GE_NOINPUT) is set and not "0", or when
 * VIDEODRIVER (SDL_VIDEODRIVER) is "offscreen" or "dummy"; else 1.
 */
s32 portLp64StopNoticeWanted(const char *noInput, const char *videoDriver, s32 haveVideo);

/**
 * Shows TEXT, a stop's log line, in an "Iron Sights" error box when
 * portLp64StopNoticeWanted says someone is there to read it, before the stop's
 * exit. At most one box a process: a stop during another's box adds none. A
 * headless build does nothing. Logs nothing and never changes the exit status.
 */
void portLp64StopNotice(const char *text);

/**
 * A 64-bit stop (port_lp64.c): logs the line FMT formats through portConLogf,
 * shows it through portLp64StopNotice, then exits with STATUS. A stop's log
 * line and status stay what they were when it called portConLogf and exit.
 */
void portLp64Stop(int status, const char *fmt, ...) __attribute__((noreturn, format(printf, 2, 3)));

#ifdef __cplusplus
}
#endif
#else
#define portLp64RegionIsHigh(start, size) 1
#define portLp64CheckRegion(name, start, size) ((void) 0)
#define portLp64CheckAddressSpace() ((void) 0)
#define portLp64AssetConverted(asset) 1
#define portLp64RequireConverter(asset) ((void) 0)
#define portLp64PoolFatal(pool, request) ((void) 0)
#endif

/* __allocParam's result (synthesizer.c): a comparison build counts each update it
 * dropped for want of a free record, and prints the count at exit
 * (port_compare_math.c, LP64-006 final review); elsewhere nothing. */
#ifdef GE_COMPARE
void portCompareSynthDropped(void);
#define portCompareSynthTaken(update) ((update) == 0 ? portCompareSynthDropped() : (void) 0)
#else
#define portCompareSynthTaken(update) ((void) 0)
#endif

#if IS_64_BIT || defined(GE_LP64_ORACLE)
#ifdef __cplusplus
extern "C" {
#endif
/** The class's name as the guard prints it ("animation tables");
 * "unknown asset class" for a value outside the enum. Also in the 32-bit
 * oracle build (-DGE_LP64_ORACLE=ON), whose converters and oracle lines name
 * classes; a shipped 32-bit build has no use for it. */
const char *portLp64AssetName(enum PortLp64Asset asset);
#ifdef __cplusplus
}
#endif
#endif

#endif
