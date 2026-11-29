/* The system's digit grouping (FORK-100), read once by port_number_locale.c
 * from the operating system's region setting: Windows' user locale, the
 * POSIX locale of LC_ALL / LC_NUMERIC / LANG on Linux and macOS, or the
 * browser's Intl.NumberFormat. Plain C types only, so the Windows side can
 * include <windows.h> without the game's typedefs. */
#ifndef PORT_NUMBER_LOCALE_H
#define PORT_NUMBER_LOCALE_H

#include <stddef.h>

/* Writes the region's group separator as UTF-8 to `separator` (empty when
 * the region groups without one) and its group sizes: `group` for the group
 * nearest the units, `group2` for the groups after it (2 in India's
 * 12,34,56,789). Returns 0 when there is no region to read (the C or POSIX
 * locale, an unset browser locale, a failed call), leaving the outputs
 * unspecified. */
int portNumberLocaleProbe(char *separator, size_t size, int *group, int *group2);

#endif
