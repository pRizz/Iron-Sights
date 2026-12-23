/* The system's hand pointer over a link (FORK-138): the rule that says when
 * it stands in for the menus' reticle. ROM-free. */
#include <stdio.h>

#include "port_link_pointer.h"

static int sFailures;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            sFailures++; \
        } \
    } while (0)

int main(void)
{
    const unsigned hold = PORT_LINK_POINTER_HOLD_MS;

    /* on a link, with the mouse on and free, the window focused and the pointer in it */
    CHECK(portLinkPointerWanted(1, 0, 1, 1, 1, 1000u, 1000u));
    CHECK(portLinkPointerWanted(1, 0, 1, 1, 1, 1000u + hold - 1u, 1000u));
    /* each thing it needs, taken away */
    CHECK(!portLinkPointerWanted(0, 0, 1, 1, 1, 1000u, 1000u)); /* the mouse feature is off: the reticle is the stick's */
    CHECK(!portLinkPointerWanted(1, 1, 1, 1, 1, 1000u, 1000u)); /* captured: the pointer is hidden and held */
    CHECK(!portLinkPointerWanted(1, 0, 0, 1, 1, 1000u, 1000u)); /* another window has the keys */
    CHECK(!portLinkPointerWanted(1, 0, 1, 0, 1, 1000u, 1000u)); /* the pointer is off the window, not at the reticle */
    CHECK(!portLinkPointerWanted(1, 0, 1, 1, 0, 1000u, 1000u)); /* not on a link */
    /* the menus' word goes stale: a menu that closed says nothing more */
    CHECK(!portLinkPointerWanted(1, 0, 1, 1, 1, 1000u + hold, 1000u));
    CHECK(!portLinkPointerWanted(1, 0, 1, 1, 1, 90000u, 1000u));
    /* the clock wraps: the time gone by is still small, or still long */
    CHECK(portLinkPointerWanted(1, 0, 1, 1, 1, 5u, 4294967290u));
    CHECK(!portLinkPointerWanted(1, 0, 1, 1, 1, hold, 4294967290u));
    /* any non-zero is yes */
    CHECK(portLinkPointerWanted(7, 0, 2, 4, 8, 10u, 10u) == 1 && !portLinkPointerWanted(1, 3, 1, 1, 1, 10u, 10u));
    if (sFailures != 0) {
        printf("test_link_pointer: %d failed\n", sFailures);
        return 1;
    }
    printf("test_link_pointer: ok\n");
    return 0;
}
