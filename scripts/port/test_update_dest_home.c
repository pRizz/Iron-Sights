/* A move into the "Applications" folder of the player's home, which has yet to be
 * made (FORK-095 UPD-008): for an account that cannot write to the system's. Run by test_update_dest_run.c. */
#ifndef _WIN32

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "port_update_bundle.h"
#include "port_update_move.h"
#include "test_update.h"
#include "test_update_dest.h"

/* A standard account's Mac: "/Applications" is there and not its to write, and it
 * has no "~/Applications". */
static void testAStandardAccountsFolderIsMade(void)
{
    struct Move m;
    int requests;

    if (geteuid() == 0) {
        printf("test_update: note: run as root: a standard account's move is not tested\n");
        return;
    }

    // Arrange
    arrange(&m);
    CHECK(chmod(m.first, 0555) == 0 && !portUpdateExists(m.second));

    // Act
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 3);

    // Assert
    CHECK(says(&m, "placed build 200 at ", m.secondApp) && moveIs(&m, m.secondApp));
    CHECK(appIs(m.secondApp, "new") && countBelow(m.second) == 13 && runningUntouched(&m));
    CHECK(countBelow(m.first) == 0 && sNotes[0] == '\0' && chmod(m.first, 0755) == 0);
}

void runHomeFolderTests(void)
{
    testAStandardAccountsFolderIsMade();
}

#endif
