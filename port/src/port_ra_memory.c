/* RetroAchievements memory view (FORK-136, RA-002); see port_ra_memory.h.
 * Pure: it reads host memory a map names and nothing else. The host is
 * little-endian, as every build of this port is. */
#include "port_ra_memory.h"

#include <stddef.h>
#include <string.h>

static uint32_t fieldStep(const PortRaField *field)
{
    return field->step != 0 ? field->step : field->width;
}

static uint32_t fieldHostStep(const PortRaField *field)
{
    return field->host_step != 0 ? field->host_step : field->width;
}

/* The element of field that holds the byte at offset, or -1. */
static long fieldElement(const PortRaField *field, uint32_t offset, uint32_t *byte)
{
    uint32_t from;
    uint32_t element;

    if (offset < field->offset) {
        return -1;
    }
    from = offset - field->offset;
    element = from / fieldStep(field);
    if (element >= field->count || from % fieldStep(field) >= field->width) {
        return -1;
    }
    *byte = from % fieldStep(field);
    return (long) element;
}

static const PortRaRegion *regionAt(const PortRaMap *map, uint32_t n64)
{
    uint32_t low = 0;
    uint32_t high = map->num_regions;

    while (low < high) {
        const uint32_t middle = low + (high - low) / 2;
        const PortRaRegion *region = &map->regions[middle];

        if (n64 < region->n64) {
            high = middle;
        } else if (n64 - region->n64 >= region->size) {
            low = middle + 1;
        } else {
            return region;
        }
    }
    return NULL;
}

/* The N64 address of the record a host pointer points at. A null pointer
 * is address 0, as on the console. Returns 0 when the pointer points at
 * nothing in the target region. */
static int pointerAddress(const PortRaMap *map, const PortRaField *field, const void *pointer, uint32_t *n64)
{
    const PortRaRegion *target = &map->regions[field->target];
    uint32_t count = 1;
    const uint8_t *base;
    size_t distance;

    if (pointer == NULL) {
        *n64 = 0;
        return 1;
    }
    base = target->locate != NULL ? (const uint8_t *) target->locate(&count) : NULL;
    if (base == NULL || (const uint8_t *) pointer < base) {
        return 0;
    }
    distance = (size_t) ((const uint8_t *) pointer - base);
    if (target->stride == 0) {
        *n64 = target->n64;
        return distance == 0;
    }
    if (distance % target->host_stride != 0 || distance / target->host_stride >= count) {
        return 0;
    }
    *n64 = target->n64 + (uint32_t) (distance / target->host_stride) * target->stride;
    return *n64 - target->n64 < target->size;
}

/* Byte number byte, counted from the most significant, of one element. */
static int elementByte(const PortRaMap *map, const PortRaField *field, const uint8_t *record, const uint8_t *element,
                       uint32_t byte, uint8_t *out)
{
    uint32_t word;
    const void *pointer;

    switch (field->kind) {
    case PORT_RA_VALUE:
        *out = element[field->width - 1 - byte];
        return 1;
    case PORT_RA_POINTER:
        memcpy(&pointer, element, sizeof(pointer));
        if (!pointerAddress(map, field, pointer, &word)) {
            return 0;
        }
        break;
    case PORT_RA_WORD:
        word = field->word(record);
        break;
    default:
        return 0;
    }
    *out = (uint8_t) (word >> (8 * (3 - byte)));
    return 1;
}

int portRaN64Byte(const PortRaMap *map, uint32_t n64, uint8_t *out)
{
    const PortRaRegion *region = regionAt(map, n64);
    const uint8_t *record = NULL;
    uint32_t offset;
    uint32_t count = 1;
    uint32_t i;

    if (region == NULL) {
        return 0;
    }
    offset = n64 - region->n64;
    if (region->byte != NULL) {
        return region->byte(offset, out);
    }
    if (region->locate != NULL) {
        record = (const uint8_t *) region->locate(&count);
        if (record == NULL) {
            return 0;
        }
        if (region->stride != 0) {
            if (offset / region->stride >= count) {
                return 0;
            }
            record += (size_t) (offset / region->stride) * region->host_stride;
            offset %= region->stride;
        }
    }
    for (i = 0; i < region->num_fields; i++) {
        const PortRaField *field = &region->fields[i];
        uint32_t byte = 0;
        const long element = fieldElement(field, offset, &byte);
        const uint8_t *host;

        if (element < 0) {
            continue;
        }
        host = record != NULL ? record + field->host_offset : (const uint8_t *) field->host;
        return elementByte(map, field, record, host + (size_t) element * fieldHostStep(field), byte, out);
    }
    return 0;
}

uint32_t portRaRead(const PortRaMap *map, uint32_t ra_address, uint8_t *buffer, uint32_t bytes)
{
    uint32_t i;

    for (i = 0; i < bytes; i++) {
        /* RetroAchievements' byte at X is the console's at X with its low two bits turned over */
        if (!portRaN64Byte(map, 0x80000000u | ((ra_address + i) ^ 3u), &buffer[i])) {
            return 0;
        }
    }
    return bytes;
}

static const char *fieldCheck(const PortRaMap *map, const PortRaRegion *region, const PortRaField *field)
{
    const uint32_t extent = region->stride != 0 ? region->stride : region->size;

    if (field->count == 0 || (field->width != 1 && field->width != 2 && field->width != 4)) {
        return "a field has no elements or a width that is not 1, 2 or 4";
    }
    if (fieldStep(field) < field->width || fieldHostStep(field) < field->width) {
        return "a field's elements overlap";
    }
    if (field->offset > extent || (field->count - 1) * fieldStep(field) + field->width > extent - field->offset) {
        return "a field runs past its region or record";
    }
    if ((field->kind == PORT_RA_POINTER || field->kind == PORT_RA_WORD) && field->width != 4) {
        return "a pointer or a worked-out word is not 4 bytes";
    }
    if (field->kind == PORT_RA_POINTER && (field->target >= map->num_regions || fieldHostStep(field) < sizeof(void *))) {
        return "a pointer field names no region, or its host elements are smaller than a pointer";
    }
    if (field->kind == PORT_RA_WORD && (field->word == NULL || region->locate == NULL)) {
        return "a worked-out word has no function or no record";
    }
    if (field->kind > PORT_RA_WORD || (region->locate == NULL && field->host == NULL)) {
        return "a field has an unknown kind or no host storage";
    }
    return NULL;
}

static const char *regionCheck(const PortRaMap *map, const PortRaRegion *region)
{
    uint32_t i;
    uint32_t j;

    if (region->size == 0 || region->n64 < 0x80000000u || region->size > 0u - region->n64) {
        return "a region is empty or outside the console's addresses";
    }
    if (region->byte != NULL) {
        return region->num_fields == 0 ? NULL : "a region answered by bytes has fields";
    }
    if (region->stride != 0 && (region->locate == NULL || region->host_stride == 0)) {
        return "a region of records has no locate or no host stride";
    }
    for (i = 0; i < region->num_fields; i++) {
        const char *wrong = fieldCheck(map, region, &region->fields[i]);

        if (wrong != NULL) {
            return wrong;
        }
        for (j = 0; j < i; j++) { /* element 0 of each against the other is enough to catch a repeated row */
            uint32_t byte;

            if (fieldElement(&region->fields[j], region->fields[i].offset, &byte) >= 0 ||
                fieldElement(&region->fields[i], region->fields[j].offset, &byte) >= 0) {
                return "two fields cover the same byte";
            }
        }
    }
    return NULL;
}

const char *portRaMapCheck(const PortRaMap *map)
{
    uint32_t i;

    for (i = 0; i < map->num_regions; i++) {
        const PortRaRegion *region = &map->regions[i];
        const char *wrong = regionCheck(map, region);

        if (wrong != NULL) {
            return wrong;
        }
        if (i > 0 && (region->n64 < map->regions[i - 1].n64 ||
                      region->n64 - map->regions[i - 1].n64 < map->regions[i - 1].size)) {
            return "regions overlap or are out of address order";
        }
    }
    return NULL;
}
