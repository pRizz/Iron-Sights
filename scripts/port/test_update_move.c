/* What the Mac's move keeps (FORK-095 UPD-007): the state's
 * keys, the "cannot replace itself" mark that names an app by its path and its
 * inode number, and the result of a copy that another copy's install holds
 * back. Run by test_update.sh; the swaps both ways, as
 * test_update_bundle_swap.c does. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "port_update_gate.h"
#include "test_update.h"

#define STATE_FILE "Data/Updates/state.txt"

static void statePath(const struct Case *c, char path[TEST_PATH])
{
    CHECK(portUpdateJoin(path, TEST_PATH, c->dir, STATE_FILE));
}

/* A path with spaces that fills the field. */
static void longPath(char *out, size_t size, char with)
{
    memset(out, with, size - 1);
    memcpy(out, "/Apps of mine/", 14);
    memcpy(out + size - 17, "/Iron Sights.app", 17);
}

static void testNewKeysReadBack(void)
{
    static struct PortUpdateState written, read;
    struct Case c;
    char path[TEST_PATH];

    // Arrange: four paths as long as they can be
    setUp(&c, "zip-checkonly", "good");
    statePath(&c, path);
    memset(&written, 0, sizeof(written));
    longPath(written.no_swap, sizeof(written.no_swap), 'n');
    longPath(written.moved_to, sizeof(written.moved_to), 't');
    longPath(written.moved_from, sizeof(written.moved_from), 'f');
    longPath(written.move_told, sizeof(written.move_told), 'k');
    written.no_swap_id = 18446744073709551615ULL;
    written.outcome = PORT_UPDATE_BLOCKED;

    // Act
    CHECK(portUpdateStateWrite(path, &written));
    portUpdateStateRead(path, &read);

    // Assert
    CHECK(strcmp(read.no_swap, written.no_swap) == 0 && read.no_swap_id == written.no_swap_id);
    CHECK(strcmp(read.moved_to, written.moved_to) == 0 && strcmp(read.moved_from, written.moved_from) == 0);
    CHECK(strcmp(read.move_told, written.move_told) == 0);
    CHECK(read.outcome == PORT_UPDATE_BLOCKED);
    CHECK(remove(path) == 0);
}

static void testAStateWithoutTheNewKeys(void)
{
    static const char old[] = "last_check=5\nnewest=200\nnewest_tag=\nbad_build=7\noutcome=3\nresult=r\n"
                              "no_swap=/x/Iron Sights.app\n";
    static struct PortUpdateState state;
    struct Case c;
    char path[TEST_PATH];

    // Arrange
    setUp(&c, "zip-checkonly", "good");
    statePath(&c, path);
    CHECK(portUpdateMakeParents(path) && portUpdateWriteFile(path, old, sizeof(old) - 1));
    memset(&state, 0xff, sizeof(state));

    // Act
    portUpdateStateRead(path, &state);

    // Assert
    CHECK(state.no_swap_id == 0);
    CHECK(state.moved_to[0] == '\0' && state.moved_from[0] == '\0' && state.move_told[0] == '\0');
    CHECK(state.last_check == 5 && state.newest == 200 && state.bad_build == 7 && state.outcome == 3);
    CHECK(strcmp(state.result, "r") == 0 && strcmp(state.no_swap, "/x/Iron Sights.app") == 0);
    CHECK(remove(path) == 0);
}

/* A test build of 2026-12-27 or before kept "Don't Ask Again" by this line. */
static void testAnOldBuildsDeclinedLineIsIgnored(void)
{
    static const char with[] = "last_check=5\nnewest=200\nnewest_tag=\nbad_build=7\noutcome=3\nresult=r\n"
                               "move_declined=1\nmoved_to=/x/Iron Sights.app\n";
    static const char without[] = "last_check=5\nnewest=200\nnewest_tag=\nbad_build=7\noutcome=3\nresult=r\n"
                                  "moved_to=/x/Iron Sights.app\n";
    static struct PortUpdateState read, wanted;
    struct Case c;
    char path[TEST_PATH], *text;
    size_t size;

    // Arrange
    setUp(&c, "zip-checkonly", "good");
    statePath(&c, path);
    CHECK(portUpdateMakeParents(path) && portUpdateWriteFile(path, without, sizeof(without) - 1));
    portUpdateStateRead(path, &wanted);
    CHECK(portUpdateWriteFile(path, with, sizeof(with) - 1));

    // Act
    portUpdateStateRead(path, &read);
    CHECK(portUpdateStateWrite(path, &read));
    text = portUpdateReadFile(path, 65536, &size);

    // Assert: it reads as the one without the line, which is not written back
    CHECK(memcmp(&read, &wanted, sizeof(read)) == 0);
    CHECK(text != NULL && strcmp(text, without) == 0);
    free(text);
    CHECK(remove(path) == 0);
}

void recordAMove(const struct Case *c)
{
    static struct PortUpdateState state;
    char path[TEST_PATH];

    statePath(c, path);
    portUpdateStateRead(path, &state);
    snprintf(state.moved_to, sizeof(state.moved_to), "/Apps of mine/Iron Sights.app");
    snprintf(state.moved_from, sizeof(state.moved_from), "/Downloads of mine/Iron Sights.app");
    CHECK(portUpdateStateWrite(path, &state));
}

static struct PortUpdateState readBack(const struct Case *c)
{
    struct PortUpdateState state;
    char path[TEST_PATH];

    statePath(c, path);
    portUpdateStateRead(path, &state);
    return state;
}

int moveKept(const struct PortUpdateState *state)
{
    return strcmp(state->moved_to, "/Apps of mine/Iron Sights.app") == 0 &&
           strcmp(state->moved_from, "/Downloads of mine/Iron Sights.app") == 0;
}

static void testAnEndedRunKeepsTheMove(void)
{
    static struct PortUpdateState state;
    struct Case c;

    // Arrange
    setUp(&c, "zip-throttle", "older");
    recordAMove(&c);

    // Act: a check that finds nothing
    CHECK(run(&c, 1) == PORT_UPDATE_UP_TO_DATE);

    // Assert
    state = readBack(&c);
    CHECK(state.last_check == c.env.now && moveKept(&state));
}

static void testAnEndedRunKeepsWhatThePlayerWasTold(void)
{
    static struct PortUpdateState state;
    struct Case c;
    char path[TEST_PATH];

    // Arrange
    setUp(&c, "zip-throttle", "older");
    statePath(&c, path);
    portUpdateStateRead(path, &state);
    snprintf(state.move_told, sizeof(state.move_told), "/Apps of mine/Iron Sights.app");
    CHECK(portUpdateStateWrite(path, &state));

    // Act
    CHECK(run(&c, 1) == PORT_UPDATE_UP_TO_DATE);

    // Assert
    state = readBack(&c);
    CHECK(strcmp(state.move_told, "/Apps of mine/Iron Sights.app") == 0);
}

static void testTheMarkNamesPathAndNumber(void)
{
    static struct PortUpdateState state;

    // Arrange
    memset(&state, 0, sizeof(state));
    CHECK(!portUpdateMarked(&state, "/x/Iron Sights.app", 41));
    snprintf(state.no_swap, sizeof(state.no_swap), "/x/Iron Sights.app");
    state.no_swap_id = 41;

    // Act, Assert
    CHECK(portUpdateMarked(&state, "/x/Iron Sights.app", 41) == 1);
    CHECK(portUpdateMarked(&state, "/x/Iron Sights.app", 42) == 0);
    CHECK(portUpdateMarked(&state, "/y/Iron Sights.app", 41) == 0);

    // A mark written before the number was kept stays one
    state.no_swap_id = 0;
    CHECK(portUpdateMarked(&state, "/x/Iron Sights.app", 41) == 1);
    CHECK(portUpdateMarked(&state, "/x/Iron Sights.app", 42) == 1);
    CHECK(portUpdateMarked(&state, "/y/Iron Sights.app", 41) == 0);
}

#ifndef _WIN32

/* A swap the system refuses; root may write in a read-only folder, so there
 * the move is made to fail. */
static void refuseSwap(struct Case *c)
{
    char apps[TEST_PATH];

    snprintf(apps, sizeof(apps), "%s", c->bundle);
    *strrchr(apps, '/') = '\0';
    CHECK(chmod(apps, 0555) == 0);
    portUpdateBundleFailWith = geteuid() == 0 ? EACCES : 0;
    CHECK(run(c, 1) == PORT_UPDATE_FAILED);
    portUpdateBundleFailWith = 0;
    CHECK(chmod(apps, 0755) == 0);
}

/* What the launch would do with this copy, its disk and folder being fine. */
static int launchMayInstall(const struct Case *c)
{
    const struct PortUpdateState state = readBack(c);
    const int marked = portUpdateMarked(&state, c->bundle, portUpdateIdOf(c->bundle));

    return portUpdateLaunchMayInstall(portUpdateReplaceRule(1, 1, 1, marked), 0);
}

static void testARefusedSwapMarksTheNumber(void)
{
    static struct PortUpdateState state;
    struct Case c;
    struct stat st;

    // Arrange
    freshMac(&c);
    recordAMove(&c);
    CHECK(lstat(c.bundle, &st) == 0);

    // Act
    refuseSwap(&c);

    // Assert
    state = readBack(&c);
    CHECK(strcmp(state.no_swap, c.bundle) == 0 && state.no_swap_id == (unsigned long long) st.st_ino);
    CHECK(!launchMayInstall(&c));
    CHECK(moveKept(&state));
}

static void testAnAppPutByHandIsTriedAgain(void)
{
    static struct PortUpdateState state;
    struct Case c, other;
    char aside[TEST_PATH];

    // Arrange: a marked install, and another app put at its path. The first is
    // kept aside, so that the file system cannot give its number to the second.
    freshMac(&c);
    refuseSwap(&c);
    CHECK(!launchMayInstall(&c));
    freshMac(&other);
    CHECK(portUpdateJoin(aside, sizeof(aside), c.dir, "the app taken away"));
    CHECK(portUpdateRename(c.bundle, aside) && portUpdateRename(other.bundle, c.bundle));
    c.env.verify = other.env.verify;  /* setUpMac cleared its switches */

    // Act, Assert: no longer marked, though the state still says what it said
    CHECK(strcmp(readBack(&c).no_swap, c.bundle) == 0);
    CHECK(launchMayInstall(&c) == 1);
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED && installHolds(&c, "new"));
    state = readBack(&c);
    CHECK(state.no_swap[0] == '\0' && state.no_swap_id == 0);
}

static void testASwapInPlaceForgetsTheMove(void)
{
    static struct PortUpdateState state;
    struct Case c;

    // Arrange
    freshMac(&c);
    recordAMove(&c);

    // Act
    CHECK(run(&c, 1) == PORT_UPDATE_INSTALLED);

    // Assert
    state = readBack(&c);
    CHECK(state.moved_to[0] == '\0' && state.moved_from[0] == '\0');
}

/* The move recorded is another copy's, to another place than the app rolled back. */
static void testARollbackInPlaceKeepsAnothersMove(void)
{
    static struct PortUpdateState state;
    struct Case c;

    // Arrange
    freshMac(&c);
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);
    recordAMove(&c);
    CHECK(recover(&c) == 0 && recover(&c) == 0);

    // Act
    CHECK(recover(&c) == 1);

    // Assert
    state = readBack(&c);
    CHECK(state.bad_build == 200 && moveKept(&state));
}

/* B updates from A's data root, as every Mac copy of one player does. */
static void testABlockedCopyHasItsOwnResult(void)
{
    struct Case a, b;
    char line[TEST_PATH + 64];

    // Arrange
    freshMac(&a);
    CHECK(run(&a, 0) == PORT_UPDATE_INSTALLED);
    freshMac(&b);
    snprintf(b.dir, sizeof(b.dir), "%s", a.dir);

    // Act
    CHECK(run(&b, 1) == PORT_UPDATE_BLOCKED);

    // Assert
    snprintf(line, sizeof(line), "build 200 is not confirmed yet: %s", a.bundle);
    CHECK(strcmp(b.msg, line) == 0);
    CHECK(readBack(&b).outcome == PORT_UPDATE_BLOCKED);
}

/* A copy that installed and has not restarted is not blocked by another. */
static void testACopysOwnInstallIsNoBlock(void)
{
    struct Case c;

    // Arrange
    freshMac(&c);
    CHECK(run(&c, 0) == PORT_UPDATE_INSTALLED);

    // Act, Assert
    CHECK(run(&c, 1) == PORT_UPDATE_FAILED && strstr(c.msg, "build 200 is not confirmed yet: ") == c.msg);
}

static void runSwaps(void)
{
    testARefusedSwapMarksTheNumber();
    testAnAppPutByHandIsTriedAgain();
    testASwapInPlaceForgetsTheMove();
    testARollbackInPlaceKeepsAnothersMove();
    testABlockedCopyHasItsOwnResult();
    testACopysOwnInstallIsNoBlock();
}

#endif

void runMoveTests(void)
{
    testNewKeysReadBack();
    testAStateWithoutTheNewKeys();
    testAnOldBuildsDeclinedLineIsIgnored();
    testAnEndedRunKeepsTheMove();
    testAnEndedRunKeepsWhatThePlayerWasTold();
    testTheMarkNamesPathAndNumber();
#ifndef _WIN32
    bothWays(runSwaps);
#endif
}
