/**
 * The 64-bit startup address check (port_lp64.h; the design's "Addresses").
 *
 * PORT_IS_HOST_ADDR tells a host pointer from a segment word or file offset by
 * its upper 32 bits, so a 64-bit build is only correct while nothing the game
 * addresses sits below 4 GB. A position-independent executable gets that from
 * the system (Linux and Apple's ARM platforms place image, heap, mappings and
 * stack above 4 GB, and so does 64-bit Windows for a dynamic-base,
 * high-entropy image, which MinGW links by default); this file checks it at startup (the executable image, the
 * regions the allocators report, one heap block and one stack address) and
 * stops the game, named, when a check fails. Tools that load programs low (Valgrind) trip it; the
 * design accepts that.
 *
 * It also holds the asset-class guard (port_lp64.h): the table of classes that
 * have a 64-bit converter, and the stop for those that do not. And the pool
 * reports (port_lp64.h): the log line of a pool that ran dry, and the stop for
 * the two whose failure the game cannot survive. Nothing here runs at 32 bits,
 * except the class names in the 32-bit oracle build (-DGE_LP64_ORACLE=ON),
 * where the converters and the oracle print them.
 */
#define _GNU_SOURCE /* dl_iterate_phdr */
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "port_lp64.h"
#include "port_pools.h"

#if IS_64_BIT

#if defined(__linux__)
#include <link.h>
#elif defined(__APPLE__)
#include "port_macos.h" /* portMacImageRange: the range from dyld's load commands */
#elif defined(_WIN32)
#include <windows.h> /* WIN64-001: the image range from the PE headers */
#else
#error "port_lp64.c: this platform's port must supply the main executable's loaded address range for portLp64CheckAddressSpace (Linux reads it from dl_iterate_phdr)"
#endif

/* port_console.c: the game's log (stderr plus the tilde console ring). */
extern void portConLogf(const char *fmt, ...);

void portLp64Stop(int status, const char *fmt, ...)
{
    char line[1024];
    va_list args;

    va_start(args, fmt);
    vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    portConLogf("%s", line);
    portLp64StopNotice(line);
    exit(status);
}

#define LP64_FOUR_GB ((uintptr_t) 1 << 32)
#define LP64_EXIT_LOW_ADDRESS 4

/* Regions for the report. Only the report is bounded: a region past the
 * table's end is still checked, and counted. */
#define LP64_MAX_REGIONS 16

typedef struct Lp64Region
{
    const char *name;
    uintptr_t start;
} Lp64Region;

static Lp64Region s_Regions[LP64_MAX_REGIONS];
static int s_RegionCount;
static int s_RegionsUnlisted;

int portLp64RegionIsHigh(const void *start, size_t size)
{
    uintptr_t first = (uintptr_t) start;

    /* A region that wraps past the top of the address space is not "above". */
    return first >= LP64_FOUR_GB && size <= UINTPTR_MAX - first;
}

/* A later name for the same start wins: the ROM image is first a "high
 * allocation" (portAllocHighDedicated), then named by romdata.c. */
static void lp64Remember(const char *name, uintptr_t start)
{
    int i;

    for (i = 0; i < s_RegionCount; i++)
    {
        if (s_Regions[i].start == start)
        {
            s_Regions[i].name = name;
            return;
        }
    }
    if (s_RegionCount == LP64_MAX_REGIONS)
    {
        s_RegionsUnlisted++;
        return;
    }
    s_Regions[s_RegionCount].name = name;
    s_Regions[s_RegionCount].start = start;
    s_RegionCount++;
}

void portLp64CheckRegion(const char *name, const void *start, size_t size)
{
    if (!portLp64RegionIsHigh(start, size))
    {
        portLp64Stop(LP64_EXIT_LOW_ADDRESS,
                "ge: lp64: %s at %p is below 4 GB; a 64-bit build needs every game address above 4 GB "
                "(scripts/port/native_64bit_plan.md, \"Addresses\")\n",
                name, start);
    }
    lp64Remember(name, (uintptr_t) start);
}

#if defined(_WIN32)
/* WIN64-001 (scripts/port/windows_x64_win64_001.md): the executable's module
 * handle is its load address, and the optional header's SizeOfImage is the
 * span the loader mapped from it. */
static void lp64CheckExecutableImage(void)
{
    const unsigned char *base = (const unsigned char *) GetModuleHandleW(NULL);
    const IMAGE_DOS_HEADER *dos = (const IMAGE_DOS_HEADER *) base;
    const IMAGE_NT_HEADERS *nt;

    if (base == NULL || dos->e_magic != IMAGE_DOS_SIGNATURE)
    {
        portLp64Stop(LP64_EXIT_LOW_ADDRESS, "ge: lp64: the executable image's headers could not be read\n");
    }
    nt = (const IMAGE_NT_HEADERS *) (base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE || nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR64_MAGIC)
    {
        portLp64Stop(LP64_EXIT_LOW_ADDRESS, "ge: lp64: the executable image is not a PE32+ image\n");
    }
    portLp64CheckRegion("executable image", base, (size_t) nt->OptionalHeader.SizeOfImage);
}
#else
typedef struct Lp64ImageRange
{
    uintptr_t lowest;
    uintptr_t end;
    int found;
} Lp64ImageRange;

#if defined(__linux__)
/* The first object dl_iterate_phdr reports is the main executable: take the
 * span of its PT_LOAD segments, then stop. */
static int lp64ReadImage(struct dl_phdr_info *info, size_t infosize, void *data)
{
    Lp64ImageRange *range = (Lp64ImageRange *) data;
    ElfW(Half) i;

    (void) infosize;
    for (i = 0; i < info->dlpi_phnum; i++)
    {
        const ElfW(Phdr) *ph = &info->dlpi_phdr[i];
        uintptr_t start;

        if (ph->p_type != PT_LOAD)
        {
            continue;
        }
        start = (uintptr_t) info->dlpi_addr + (uintptr_t) ph->p_vaddr;
        if (!range->found || start < range->lowest)
        {
            range->lowest = start;
        }
        if (!range->found || start + (uintptr_t) ph->p_memsz > range->end)
        {
            range->end = start + (uintptr_t) ph->p_memsz;
        }
        range->found = 1;
    }
    return 1;
}
#endif

static void lp64CheckExecutableImage(void)
{
    Lp64ImageRange range = { 0, 0, 0 };

#if defined(__linux__)
    dl_iterate_phdr(lp64ReadImage, &range);
#elif defined(__APPLE__)
    range.found = portMacImageRange(&range.lowest, &range.end);
#endif
    if (!range.found)
    {
        portLp64Stop(LP64_EXIT_LOW_ADDRESS, "ge: lp64: the executable image has no loaded segments to check\n");
    }
    portLp64CheckRegion("executable image", (const void *) range.lowest, (size_t) (range.end - range.lowest));
}
#endif

void portLp64CheckAddressSpace(void)
{
    char line[1024];
    size_t used;
    int i;
    void *block;
    volatile int stackProbe = 0;

    lp64CheckExecutableImage();

    block = malloc(64);
    if (block == NULL)
    {
        portLp64Stop(LP64_EXIT_LOW_ADDRESS, "ge: lp64: malloc block for the address check could not be allocated\n");
    }
    portLp64CheckRegion("malloc block", block, 64);
    free(block);

    portLp64CheckRegion("stack", (const void *) &stackProbe, sizeof(stackProbe));

    used = (size_t) snprintf(line, sizeof(line), "ge: lp64: address space OK:");
    for (i = 0; i < s_RegionCount && used < sizeof(line); i++)
    {
        used += (size_t) snprintf(line + used, sizeof(line) - used, "%s %s %p", i == 0 ? "" : ",",
                s_Regions[i].name, (void *) s_Regions[i].start);
    }
    if (s_RegionsUnlisted > 0 && used < sizeof(line))
    {
        snprintf(line + used, sizeof(line) - used, ", and %d more", s_RegionsUnlisted);
    }
    portConLogf("%s\n", line);
}

#endif

#if IS_64_BIT || defined(GE_LP64_ORACLE)

/* ==== the asset-class names ============================================ */

static const char *const s_AssetNames[PORT_LP64_ASSET_COUNT] = {
    "text banks",
    "fonts",
    "textures",
    "animation tables",
    "models",
    "collision tiles",
    "setup files",
    "backgrounds",
    "audio banks",
    "music sequences",
};

static int lp64AssetValid(enum PortLp64Asset asset)
{
    return (unsigned) asset < (unsigned) PORT_LP64_ASSET_COUNT;
}

const char *portLp64AssetName(enum PortLp64Asset asset)
{
    return lp64AssetValid(asset) ? s_AssetNames[asset] : "unknown asset class";
}

#endif

#if IS_64_BIT

/* ==== the asset-class guard ============================================ */

#define LP64_EXIT_NO_CONVERTER 5

/* 1 = the class has a 64-bit converter. Every class has one, so the stop
 * below is reached only when an entry is set back to 0 or a test build names
 * a class in GE_LP64_TEST_UNCONVERTED. */
static const unsigned char s_AssetConverted[PORT_LP64_ASSET_COUNT] = {
    1, /* text banks (romconv_text.c) */
    1, /* fonts (romconv_font.c) */
    1, /* textures (romconv_gfx.c) */
    1, /* animation tables (romconv_anim.c) */
    1, /* models (romconv_model.c) */
    1, /* collision tiles (romconv_stan.c) */
    1, /* setup files (romconv_setup.c) */
    1, /* backgrounds (romconv_bg.c) */
    1, /* audio banks (romconv_bank.c) */
    1, /* music sequences (romconv_seq.c) */
};

int portLp64AssetConverted(enum PortLp64Asset asset)
{
#ifdef GE_LP64_TEST_UNCONVERTED
    /* A test build (test_lp64_address.sh) names one class to treat as having
     * no converter, so that the guard's stop stays tested now that every class
     * has one. CMake never defines it: no game build is affected. */
    if (asset == GE_LP64_TEST_UNCONVERTED)
    {
        return 0;
    }
#endif
    return lp64AssetValid(asset) && s_AssetConverted[asset] != 0;
}

void portLp64RequireConverter(enum PortLp64Asset asset)
{
    if (portLp64AssetConverted(asset))
    {
        return;
    }
    portLp64Stop(LP64_EXIT_NO_CONVERTER, "ge: lp64: stopping: asset class \"%s\" is marked unconverted in this build\n",
            portLp64AssetName(asset));
}

/* ==== the pool stop ==================================================== */

#define LP64_EXIT_POOL 6

void portLp64PoolFatal(const char *pool, u32 request)
{
    portLp64Stop(LP64_EXIT_POOL, PORT_POOL_EXHAUSTED_LINE, pool, (unsigned) request);
}

#endif
