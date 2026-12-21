/* The RetroAchievements memory view (FORK-136, RA-002) over a made-up map:
 * port_ra_memory.c with no game and no rcheevos. Run by test_ra_memory.sh
 * at each pointer width. */
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "port_ra_memory.h"

static int sFailures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            sFailures++; \
        } \
    } while (0)

typedef struct Thing { /* a record the host lays out its own way */
    void *owner;
    uint16_t number;
    float weight;
    struct Thing *next;
    uint32_t packed; /* low 24 bits an id, top 8 a room, as the host packs a tile */
} Thing;

enum { REGION_CODE, REGION_FIXED, REGION_THINGS, REGION_ONE };

static uint32_t sWord = 0x11223344u;
static uint16_t sHalf = 0xA1B2u;
static uint8_t sBytes[4] = { 1, 2, 3, 4 };
static float sFloat = 1.0f; /* 0x3F800000 */
static Thing *sThingPointer;
static Thing sThings[3];
static uint32_t sThingCount = 3;
static Thing *sOne;
static struct Pair { uint32_t value; uint32_t other; } sPairs[3] = { { 10, 0 }, { 20, 0 }, { 30, 0 } };

static const void *locateThings(uint32_t *count)
{
    *count = sThingCount;
    return sThingCount != 0 ? sThings : NULL;
}

static const void *locateOne(uint32_t *count)
{
    *count = 1;
    return sOne;
}

static uint32_t thingWord(const void *record)
{
    const Thing *thing = (const Thing *) record;

    return (thing->packed << 8) | (thing->packed >> 24);
}

static int codeByte(uint32_t offset, uint8_t *out)
{
    if (offset >= 8) {
        return 0;
    }
    *out = (uint8_t) (0xC0 + offset);
    return 1;
}

#define FIXED 0x80001000u
static const PortRaField sFixed[] = {
    { 0x00, 1, 0, 4, PORT_RA_VALUE, 0, &sWord, 0, 0, NULL },
    { 0x06, 1, 0, 2, PORT_RA_VALUE, 0, &sHalf, 0, 0, NULL },
    { 0x08, 4, 0, 1, PORT_RA_VALUE, 0, sBytes, 0, 0, NULL },
    { 0x0C, 1, 0, 4, PORT_RA_VALUE, 0, &sFloat, 0, 0, NULL },
    { 0x10, 1, 0, 4, PORT_RA_POINTER, REGION_THINGS, &sThingPointer, 0, sizeof(void *), NULL },
    { 0x14, 1, 0, 4, PORT_RA_POINTER, REGION_ONE, &sOne, 0, sizeof(void *), NULL },
    { 0x20, 3, 0x10, 4, PORT_RA_VALUE, 0, &sPairs[0].value, 0, sizeof(sPairs[0]), NULL }, /* a column */
};
static const PortRaField sThing[] = {
    { 0x02, 1, 0, 2, PORT_RA_VALUE, 0, NULL, offsetof(Thing, number), 0, NULL },
    { 0x04, 1, 0, 4, PORT_RA_VALUE, 0, NULL, offsetof(Thing, weight), 0, NULL },
    { 0x08, 1, 0, 4, PORT_RA_POINTER, REGION_THINGS, NULL, offsetof(Thing, next), sizeof(void *), NULL },
    { 0x0C, 1, 0, 4, PORT_RA_WORD, 0, NULL, 0, 0, thingWord },
};
static const PortRaRegion sRegions[] = {
    [REGION_CODE] = { "code", 0x80000400u, 0x100, 0, 0, NULL, codeByte, NULL, 0 },
    [REGION_FIXED] = { "fixed", FIXED, 0x100, 0, 0, NULL, NULL, sFixed, 7 },
    [REGION_THINGS] = { "things", 0x80400000u, 4 * 0x10, 0x10, sizeof(Thing), locateThings, NULL, sThing, 4 },
    [REGION_ONE] = { "one", 0x80500000u, 0x10, 0, 0, locateOne, NULL, sThing, 4 },
};
static const PortRaMap sMap = { sRegions, 4 };

/* A read of bytes at RetroAchievements' address, as rcheevos puts the bytes together; -1 when not answered. */
static long long read(uint32_t address, uint32_t bytes)
{
    uint8_t buffer[4] = { 0xEE, 0xEE, 0xEE, 0xEE };
    long long value = 0;
    uint32_t i;

    if (portRaRead(&sMap, address, buffer, bytes) != bytes) {
        return -1;
    }
    for (i = 0; i < bytes; i++) {
        value |= (long long) buffer[i] << (8 * i);
    }
    return value;
}

static void values(void)
{
    uint8_t byte = 0;

    /* the console's bytes, most significant first */
    CHECK(portRaN64Byte(&sMap, FIXED, &byte) && byte == 0x11);
    CHECK(portRaN64Byte(&sMap, FIXED + 3, &byte) && byte == 0x44);
    /* RetroAchievements' addresses: a word as it is, a half at the other half's address, a byte turned over */
    CHECK(read(0x001000, 4) == 0x11223344);
    CHECK(read(0x001000, 2) == 0x3344 && read(0x001002, 2) == 0x1122);
    CHECK(read(0x001000, 1) == 0x44 && read(0x001003, 1) == 0x11);
    CHECK(read(0x001004, 2) == 0xA1B2 && read(0x001004, 1) == 0xB2); /* the half at console offset 6 */
    CHECK(read(0x00100B, 1) == 1 && read(0x001008, 1) == 4);         /* bytes keep the console's order */
    CHECK(read(0x00100C, 4) == 0x3F800000 && read(0x00100E, 2) == 0x3F80);
    CHECK(read(0x001020, 4) == 10 && read(0x001030, 4) == 20 && read(0x001040, 4) == 30);
    sWord = 0xCAFE0001u; /* live, not copied */
    CHECK(read(0x001000, 4) == 0xCAFE0001u);
    sWord = 0x11223344u;
    /* a region answered by bytes */
    CHECK(portRaN64Byte(&sMap, 0x80000402u, &byte) && byte == 0xC2);
    CHECK(read(0x000400, 4) == 0xC0C1C2C3 && read(0x000408, 1) == -1);
}

static void unanswered(void)
{
    CHECK(read(0x001004, 1) == 0xB2 && read(0x001006, 1) == -1); /* console offset 4 and 5 are not in the map */
    CHECK(read(0x001004, 4) == -1);                              /* never in part */
    CHECK(read(0x001024, 4) == -1 && read(0x001050, 4) == -1);   /* beside a column, and past its last element */
    CHECK(read(0x000000, 1) == -1 && read(0x002000, 4) == -1 && read(0x7FFFFC, 4) == -1);
}

static void pointers(void)
{
    sThings[1].number = 0x0102;
    sThings[1].weight = 1.0f;
    sThings[1].next = &sThings[2];
    sThings[1].packed = 0x21ABCDEFu; /* id 0xABCDEF, room 0x21 */
    sThings[2].number = 7;
    sThings[2].next = NULL;

    sThingPointer = NULL; /* null is address 0, as on the console */
    CHECK(read(0x001010, 4) == 0 && read(0x001010, 3) == 0);
    sThingPointer = &sThings[1];
    CHECK(read(0x001010, 4) == 0x80400010u && read(0x001010, 3) == 0x400010);
    /* the record there, by its members, wherever the host put them */
    CHECK(read(0x400010, 2) == 0x0102 && read(0x400014, 4) == 0x3F800000);
    CHECK(read(0x400018, 4) == 0x80400020u && read(0x400020, 2) == 7 && read(0x400028, 4) == 0);
    CHECK(read(0x40001C, 4) == 0xABCDEF21u && read(0x40001C, 1) == 0x21);
    CHECK(read(0x400012, 2) == -1); /* a member the map does not have */
    /* a pointer at nothing the map knows is not answered */
    sThingPointer = (Thing *) ((uint8_t *) &sThings[1] + 1);
    CHECK(read(0x001010, 4) == -1);
    sThingPointer = (Thing *) &sWord;
    CHECK(read(0x001010, 4) == -1);
    /* fewer records now: the record and a pointer to it are gone */
    sThingPointer = &sThings[2];
    sThingCount = 2;
    CHECK(read(0x001010, 4) == -1 && read(0x400020, 2) == -1 && read(0x400010, 2) == 0x0102);
    sThingCount = 0;
    CHECK(read(0x400010, 2) == -1);
    sThingCount = 3;
    /* a region that is one record, wherever it is */
    sOne = NULL;
    CHECK(read(0x001014, 4) == 0 && read(0x500000, 2) == -1);
    sOne = &sThings[1];
    CHECK(read(0x001014, 4) == 0x80500000u && read(0x500000, 2) == 0x0102 && read(0x50000C, 1) == 0x21);
}

static void malformed(void)
{
    PortRaRegion regions[4];
    PortRaField fields[7];
    PortRaMap map = { regions, 4 };

    CHECK(portRaMapCheck(&sMap) == NULL);
    memcpy(regions, sRegions, sizeof(regions));
    regions[REGION_THINGS].n64 = FIXED + 0x80; /* inside the one before */
    CHECK(portRaMapCheck(&map) != NULL);
    regions[REGION_THINGS].n64 = 0x80000000u; /* before it */
    CHECK(portRaMapCheck(&map) != NULL);
    memcpy(regions, sRegions, sizeof(regions));
    memcpy(fields, sFixed, sizeof(fields));
    regions[REGION_FIXED].fields = fields;
    fields[1].width = 3;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].width = 2;
    fields[1].offset = 0x02; /* inside the word at 0 */
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].offset = 0xFF; /* runs past the region */
    CHECK(portRaMapCheck(&map) != NULL);
    fields[1].offset = 0x06;
    fields[4].target = 9;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[4].target = REGION_THINGS;
    fields[0].host = NULL;
    CHECK(portRaMapCheck(&map) != NULL);
    fields[0].host = &sWord;
    CHECK(portRaMapCheck(&map) == NULL);
}

int main(void)
{
    values();
    unanswered();
    pointers();
    malformed();
    if (sFailures != 0) {
        fprintf(stderr, "test_ra_memory: %d checks failed\n", sFailures);
        return 1;
    }
    return 0;
}
