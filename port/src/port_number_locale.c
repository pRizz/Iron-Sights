#if defined(_WIN32)
#if !defined(_WIN32_WINNT) || _WIN32_WINNT < 0x0600
#undef _WIN32_WINNT
#define _WIN32_WINNT 0x0600 /* GetLocaleInfoEx, Windows Vista and later */
#endif
#elif !defined(_GNU_SOURCE)
#define _GNU_SOURCE /* newlocale, nl_langinfo_l */
#endif
/* The system's digit grouping (FORK-100); see port_number_locale.h. Called
 * once, while loading (port_number_format.c portNumberFormatInit). The
 * process's global locale is never changed: setlocale would change how the
 * game and its midas.ini parser read decimal points. */
#include "port_number_locale.h"

#include <stdlib.h>
#include <string.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>

/* Windows' "3;0" or "3;2;0" into the two group sizes. */
static void parseWindowsGrouping(const char *text, int *group, int *group2)
{
    int first = 0, second = 0;
    const char *p = text;

    first = atoi(p);
    p = strchr(p, ';');
    if (p != NULL)
    {
        second = atoi(p + 1);
    }
    *group = first > 0 ? first : 3;
    *group2 = second > 0 ? second : *group;
}

int portNumberLocaleProbe(char *separator, size_t size, int *group, int *group2)
{
    wchar_t wide[16];
    wchar_t wideGrouping[16];
    char grouping[16];

    if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_STHOUSAND, wide, 16) <= 0
        || GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SGROUPING, wideGrouping, 16) <= 0)
    {
        return 0;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, wide, -1, separator, (int) size, NULL, NULL) <= 0
        || WideCharToMultiByte(CP_UTF8, 0, wideGrouping, -1, grouping, (int) sizeof(grouping), NULL, NULL) <= 0)
    {
        return 0;
    }
    parseWindowsGrouping(grouping, group, group2);
    return 1;
}

#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>

int portNumberLocaleProbe(char *separator, size_t size, int *group, int *group2)
{
    /* Intl formats 123456789 in the browser's locale; the integer parts'
     * lengths give the groups, nearest the units last. Returns group |
     * group2 << 8, or 0 without Intl. The script is a macro argument: a
     * comma outside parentheses would split it, and the preprocessor reads
     * '' as an empty character constant, so it uses double quotes. */
    const int packed = EM_ASM_INT({
        try {
            var parts = new Intl.NumberFormat(undefined, { useGrouping: true }).formatToParts(123456789);
            var sizes = parts.filter(function (p) { return p.type === "integer"; })
                             .map(function (p) { return p.value.length; });
            var sep = parts.filter(function (p) { return p.type === "group"; });
            stringToUTF8(sep.length ? sep[0].value : "", $0, $1);
            if (sizes.length < 2) return 3 | (3 << 8);
            var g1 = sizes[sizes.length - 1];
            var g2 = sizes.length > 2 ? sizes[sizes.length - 2] : g1;
            return g1 | (g2 << 8);
        } catch (e) {
            return 0;
        }
    }, separator, (int) size);

    if (packed == 0)
    {
        return 0;
    }
    *group = packed & 0xFF;
    *group2 = (packed >> 8) & 0xFF;
    return 1;
}

#else
#include <limits.h>
#include <str.h> /* strncmp, strncpy: the tree's string.h does not declare them */
#include <locale.h>
#ifdef __APPLE__
#include <xlocale.h>
#else
#include <langinfo.h>
#endif

/* The locale name the C library would take for LC_NUMERIC, as setlocale's
 * "" does: LC_ALL, then LC_NUMERIC, then LANG. */
static const char *numericLocaleName(void)
{
    static const char *const vars[] = { "LC_ALL", "LC_NUMERIC", "LANG" };
    size_t i;

    for (i = 0; i < sizeof(vars) / sizeof(vars[0]); i++)
    {
        const char *value = getenv(vars[i]);

        if (value != NULL && value[0] != '\0')
        {
            return value;
        }
    }
    return "";
}

int portNumberLocaleProbe(char *separator, size_t size, int *group, int *group2)
{
    const char *name = numericLocaleName();
    const char *sep;
    const char *grouping;
    locale_t loc;
    int ok = 0;

    /* No region set (a desktop launch without LANG, a container): the
     * C locale has no separator, which would mean "none" rather than
     * "unknown". */
    if (name[0] == '\0' || strcmp(name, "C") == 0 || strncmp(name, "C.", 2) == 0 || strcmp(name, "POSIX") == 0)
    {
        return 0;
    }
    loc = newlocale(LC_NUMERIC_MASK, "", (locale_t) 0);
    if (loc == (locale_t) 0)
    {
        return 0;
    }
#ifdef __APPLE__
    {
        struct lconv *conv = localeconv_l(loc);

        sep = conv != NULL ? conv->thousands_sep : NULL;
        grouping = conv != NULL ? conv->grouping : NULL;
    }
#else
    sep = nl_langinfo_l(THOUSEP, loc);
#ifdef __GLIBC__
    grouping = nl_langinfo_l(__GROUPING, loc);
#else
    grouping = NULL; /* no portable query: three-digit groups */
#endif
#endif
    if (sep != NULL && size > 0)
    {
        strncpy(separator, sep, size - 1);
        separator[size - 1] = '\0';
        *group = (grouping != NULL && grouping[0] > 0 && grouping[0] != CHAR_MAX) ? grouping[0] : 3;
        *group2 = (grouping != NULL && grouping[0] > 0 && grouping[1] > 0 && grouping[1] != CHAR_MAX)
                      ? grouping[1] : *group;
        ok = 1;
    }
    freelocale(loc);
    return ok;
}
#endif
