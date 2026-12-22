/* RetroAchievements memory view (FORK-136, RA-002): what an achievement
 * set's logic reads, answered from the port's own variables.
 *
 * A set reads the console's memory by address. This port has no such
 * memory: its variables are the host's, its records are where the host put
 * them, its pointers are the host's and its integers are little-endian. A
 * map says, for each stretch of N64 addresses it covers, which host storage
 * holds those bytes; this file turns a read into bytes through one. It
 * knows nothing of the game: port_ra_memmap_us.c is the game's map.
 *
 * A byte the map does not cover is not answered. Nothing here makes up a
 * value, and no read is ever answered in part. The one thing a map may ask
 * for is that a record which is not in memory now reads as zeros (absent,
 * below); that is the map's decision and its to justify. */
#ifndef PORT_RA_MEMORY_H
#define PORT_RA_MEMORY_H

#include <stdint.h>

enum {
    PORT_RA_VALUE,   /* integers or floats, held in the host's byte order */
    PORT_RA_POINTER, /* host pointers to a record of another region: read as that record's N64 address */
    /* One 32-bit word worked out from the record, for a layout the host packs differently; in fixed
     * storage, from the object the field names (host), for a host value with no N64 form of its own. */
    PORT_RA_WORD
};

/* What a byte of a record's field reads as while the record is not there:
 * locate gives none, the array has fewer records, or the record is at
 * another of its places. rcheevos stops evaluating an achievement for the
 * session the first time a read of one of its fixed addresses fails, so an
 * address that holds a known record in one level only has to be answered in
 * every other, where the console holds whatever that level left there. */
enum {
    PORT_RA_ABSENT_FAILS, /* the read fails: the default, and right for a record reached through a pointer */
    /* The field's bytes read 0. A byte no field covers still fails, and so does one that falls, where two
     * places of a record overlap, on a part of the record that is there which the map has no field for:
     * the console holds a real value there, and this file does not make one up. */
    PORT_RA_ABSENT_ZERO
};

/* A run of equal elements. Its elements may be spaced apart (step), which
 * is how one member of every record of an array is given. */
typedef struct PortRaField {
    uint32_t offset;      /* element 0's first N64 byte, from the region's start or its record's */
    uint32_t count;       /* elements */
    uint32_t step;        /* N64 bytes from one element to the next; 0 means width */
    uint8_t width;        /* N64 bytes in an element: 1, 2 or 4 */
    uint8_t kind;         /* PORT_RA_* */
    uint8_t target;       /* PORT_RA_POINTER: the region pointed into, by its place in the map */
    const void *host;     /* element 0, in a region without locate */
    uint32_t host_offset; /* element 0 from its host record's start, in a region with locate */
    uint32_t host_step;   /* host bytes from one element to the next; 0 means width */
    uint32_t (*word)(const void *record); /* PORT_RA_WORD: given the record, or host in fixed storage */
} PortRaField;

typedef struct PortRaRegion {
    const char *name;
    uint32_t n64;         /* N64 address of the region's first byte */
    uint32_t size;        /* N64 bytes the region may cover */
    uint32_t stride;      /* N64 bytes in a record; 0 when the region is one record */
    uint32_t host_stride; /* host bytes in a record */
    /* Where the region's records are now and how many there are; NULL when
     * there are none. A region without it is fixed storage, which each of
     * its fields names (host). */
    const void *(*locate)(uint32_t *count);
    /* A region answered a byte at a time, with no fields. */
    int (*byte)(uint32_t offset, uint8_t *out);
    const PortRaField *fields;
    uint32_t num_fields;
    /* A record that is at one place in the region in one state of the game
     * and at another in the next, as the player's record follows each
     * level's own room memory: the N64 offsets it can be at, ascending, and
     * which holds it now (an index, or -1 for none). The record is stride
     * bytes and there is one of it. Without places a record is at offset 0. */
    const uint32_t *places;
    uint32_t num_places;
    int (*placed)(void);
    uint8_t absent; /* PORT_RA_ABSENT_* */
} PortRaRegion;

typedef struct PortRaMap {
    const PortRaRegion *regions; /* in address order, none overlapping */
    uint32_t num_regions;
} PortRaMap;

/* NULL when the map is well formed, else what is wrong with it. */
const char *portRaMapCheck(const PortRaMap *map);

/* The byte the console holds at an N64 address (0x80000000 and up). Returns
 * 1 with the byte, or 0 when the map does not cover it, the record it is in
 * does not exist now (unless its region reads absent records as zeros), or
 * a pointer there points at nothing the map knows. */
int portRaN64Byte(const PortRaMap *map, uint32_t n64, uint8_t *out);

/* A read as rcheevos makes it: bytes from RetroAchievements' address on,
 * which sees the console's memory as little-endian words. Returns bytes
 * when every one was answered, else 0 with buffer's contents unspecified. */
uint32_t portRaRead(const PortRaMap *map, uint32_t ra_address, uint8_t *buffer, uint32_t bytes);

/* The game's map (port_ra_memmap_us.c; a harness gives its own). */
const PortRaMap *portRaMemmap(void);

/* Only in a study build (GE_RA_STUDY): what a record that is not there reads
 * as, in place of zeros, for one run (port_ra_study.c's GE_RA_STUDY_ABSENT). */
void portRaStudyAbsentByte(uint8_t value);

#endif
