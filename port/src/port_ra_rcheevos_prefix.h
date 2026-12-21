/* Read ahead of every rcheevos file the game compiles (CMake's ge_rcheevos
 * and scripts/port/test_ra_client.sh pass it with -include; FORK-136), so
 * that port/third_party/rcheevos stays as its authors released it.
 *
 * - The game defines its own isalpha, isdigit and isspace (src/str.c), which
 *   take an unsigned char and leave '\r' out of the spaces. Linked into the
 *   game, rcheevos would either get those in place of the C library's or,
 *   with MinGW, fail the link on two definitions of each. Its files get the
 *   C locale's three here instead, the same on every platform.
 * - MinGW's <time.h> offers CLOCK_MONOTONIC, whose clock_gettime is in
 *   libwinpthread, a library the game does not link. Without the name,
 *   rc_client.c takes its own Windows clock (QueryPerformanceCounter). */
#ifndef PORT_RA_RCHEEVOS_PREFIX_H
#define PORT_RA_RCHEEVOS_PREFIX_H

#include <ctype.h>
#include <time.h>

static inline int portRcIsDigit(int c)
{
    return c >= '0' && c <= '9';
}

static inline int portRcIsAlpha(int c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static inline int portRcIsSpace(int c)
{
    return c == ' ' || (c >= '\t' && c <= '\r');
}

#undef isdigit
#undef isalpha
#undef isspace
#define isdigit(c) portRcIsDigit(c)
#define isalpha(c) portRcIsAlpha(c)
#define isspace(c) portRcIsSpace(c)

#if defined(_WIN32) && defined(CLOCK_MONOTONIC)
#undef CLOCK_MONOTONIC
#endif

#endif
