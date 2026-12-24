/* test_ra_client.sh's cases for what an Apple TV build's client does
 * differently (RA-TV, FORK-136): the name it gives its system and the clock
 * it gives rcheevos. The harness links the client twice, once with GE_TVOS. */
#include <time.h>

#include "port_ra_client.h"
#include "test_ra_client.h"

/* The clock an Apple TV build gives rcheevos, whose own there is the
 * processor's time and stands still while the game waits. */
void testRealMsFollowsTheWallClock(void)
{
#ifndef _WIN32
    // Arrange
    const struct timespec wait = { 0, 60 * 1000 * 1000 };
    const unsigned long long before = portRaRealMs();

    // Act: 60 ms asleep, which costs the processor nothing
    nanosleep(&wait, NULL);

    // Assert
    CHECK(before != 0);
    CHECK(portRaRealMs() - before >= 50 && portRaRealMs() - before < 5000);
#endif
}

void testTvosAgent(const char *agent)
{
#ifdef GE_TVOS
    /* an Apple TV build has __APPLE__ too, which alone would say macOS */
    CHECK(strstr(agent, " (tvOS) rcheevos/") != NULL);
#else
    (void) agent;
#endif
}
