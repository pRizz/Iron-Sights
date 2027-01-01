#ifndef PLATFORM_INFO_H
#define PLATFORM_INFO_H

#include <stdint.h>
#define IS_64_BIT (UINTPTR_MAX == 0xFFFFFFFFFFFFFFFFU)
#define IS_BIG_ENDIAN (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)

#define DOUBLE_SIZE_ON_64_BIT(size) ((size) * (sizeof(void *) / 4))

/*
 * PORT_UPSTREAM_LP64 (FORK-148, UPS-003): upstream 1.1.0's own 64-bit design,
 * which keeps every pointer a game word can hold inside [0x10000000,
 * 0x80000000), leaves display-list words at 32 bits and copies pointer-bearing
 * records to a host layout (port_hostptr.h, pcsched.c, port_widen.h). This fork
 * does not build it: its 64-bit builds widen pointers and display-list words
 * and convert each class of ROM data (scripts/port/native_64bit_plan.md), and
 * memory below 4 GB cannot be mapped on an Apple Silicon Mac at all. Upstream's
 * tests of the width (UINTPTR_MAX > 0xFFFFFFFFu) are tests of this switch as
 * well, so its lines stay as written and compile to nothing here. Always 0.
 */
#define PORT_UPSTREAM_LP64 0

#endif /* PLATFORM_INFO_H */
