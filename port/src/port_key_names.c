/* The key names SDL gives differently per platform (FORK-122): see
 * port_key_names.h. No SDL here, so the harness builds this file alone
 * (scripts/port/test_key_names.sh). */
#include <stddef.h>

#include "port_key_names.h"

/* The keys' USB usage numbers, which are SDL's scancodes for them
 * (SDL_SCANCODE_APPLICATION and so on; video.c checks the two agree). */
#define KEY_APPLICATION 101
#define KEY_LEFT_ALT 226
#define KEY_LEFT_GUI 227
#define KEY_RIGHT_ALT 230
#define KEY_RIGHT_GUI 231

/* ASCII letters only: every name in the table is ASCII. */
static int sameNameIgnoringCase(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++)
    {
        char x = (*a >= 'A' && *a <= 'Z') ? (char) (*a - 'A' + 'a') : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char) (*b - 'A' + 'a') : *b;

        if (x != y)
        {
            return 0;
        }
    }
    return *a == *b;
}

int portKeyName(const char *maybeName)
{
    /* SDL's own name first, then Windows', then a Mac's. "Menu" is the
     * Application key as Windows and Linux name it once SDL's video has
     * started; SDL's separate Menu key can then not be named (FORK-122). */
    static const struct
    {
        const char *name;
        int scancode;
    } s_Names[] = {
        {"Application", KEY_APPLICATION}, {"Menu", KEY_APPLICATION},
        {"Left Alt", KEY_LEFT_ALT},       {"Left Option", KEY_LEFT_ALT},
        {"Right Alt", KEY_RIGHT_ALT},     {"Right Option", KEY_RIGHT_ALT},
        {"Left GUI", KEY_LEFT_GUI},       {"Left Windows", KEY_LEFT_GUI},
        {"Left Command", KEY_LEFT_GUI},   {"Right GUI", KEY_RIGHT_GUI},
        {"Right Windows", KEY_RIGHT_GUI}, {"Right Command", KEY_RIGHT_GUI},
    };
    size_t i;

    if (maybeName == NULL)
    {
        return 0;
    }
    for (i = 0; i < sizeof(s_Names) / sizeof(s_Names[0]); i++)
    {
        if (sameNameIgnoringCase(maybeName, s_Names[i].name))
        {
            return s_Names[i].scancode;
        }
    }
    return 0;
}
