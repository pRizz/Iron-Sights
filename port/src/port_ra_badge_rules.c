/* RetroAchievements badges: the rules that need no game, no rcheevos and no
 * file (port_ra_badges.h, FORK-136, RA-004): which names and addresses a
 * badge may have, and a picture as the game's texels. Pure, so the ROM-free
 * harness (scripts/port/test_ra_menu.sh) has them as the game does. */
#include <string.h>

#include "port_ra_badges.h"

int portRaBadgeNameValid(const char *name)
{
    int i;

    if (name == NULL || name[0] == '\0') {
        return 0;
    }
    for (i = 0; name[i] != '\0'; i++) {
        const char c = name[i];

        if (i >= PORT_RA_BADGE_NAME - 1 ||
            !((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || c == '-')) {
            return 0;
        }
    }
    return 1;
}

int portRaBadgeAddressAllowed(const char *url, const char *maybe_test_host)
{
    static const char https[] = "https://";

    if (url == NULL) {
        return 0;
    }
    if (memcmp(url, https, strlen(url) < sizeof(https) - 1 ? strlen(url) + 1 : sizeof(https) - 1) == 0) {
        return url[sizeof(https) - 1] != '\0';
    }
    if (maybe_test_host != NULL && maybe_test_host[0] != '\0') {
        const size_t n = strlen(maybe_test_host);

        return strlen(url) > n && memcmp(url, maybe_test_host, n) == 0 && url[n] == '/';
    }
    return 0;
}

void portRaBadgeTexels(const unsigned char *rgba, int width, int height, unsigned short *texels)
{
    int x, y;

    for (y = 0; y < PORT_RA_BADGE_SIDE; y++) {
        const int from_y = y * height / PORT_RA_BADGE_SIDE;

        for (x = 0; x < PORT_RA_BADGE_SIDE; x++) {
            const unsigned char *p = rgba + ((size_t) from_y * (size_t) width + (size_t) (x * width / PORT_RA_BADGE_SIDE)) * 4;
            const unsigned texel = ((unsigned) (p[0] >> 3) << 11) | ((unsigned) (p[1] >> 3) << 6) |
                                   ((unsigned) (p[2] >> 3) << 1) | (p[3] >= 128 ? 1u : 0u);

            texels[(PORT_RA_BADGE_SIDE - 1 - y) * PORT_RA_BADGE_SIDE + x] = (unsigned short) texel;
        }
    }
}
