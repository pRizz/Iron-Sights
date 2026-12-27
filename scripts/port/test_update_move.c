/* What the Mac's move offer keeps and asks (FORK-095 UPD-007): the state's
 * keys, the "cannot replace itself" mark that names an app by its path and its
 * inode number, and the result of a copy that another copy's install holds
 * back. Run by test_update.sh; the swaps both ways, as
 * test_update_bundle_swap.c does. */
#include <errno.h>
#include <stdio.h>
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

    // Arrange: three paths as long as they can be
    setUp(&c, "zip-checkonly", "good");
    statePath(&c, path);
    memset(&written, 0, sizeof(written));
    longPath(written.no_swap, sizeof(written.no_swap), 'n');
    longPath(written.moved_to, sizeof(written.moved_to), 't');
    longPath(written.moved_from, sizeof(written.moved_from), 'f');
    written.no_swap_id = 18446744073709551615ULL;
    written.move_declined = 1;
    written.outcome = PORT_UPDATE_BLOCKED;

    // Act
    CHECK(portUpdateStateWrite(path, &written));
    portUpdateStateRead(path, &read);

    // Assert
    CHECK(strcmp(read.no_swap, written.no_swap) == 0 && read.no_swap_id == written.no_swap_id);
    CHECK(read.move_declined == 1);
    CHECK(strcmp(read.moved_to, written.moved_to) == 0 && strcmp(read.moved_from, written.moved_from) == 0);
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
    CHECK(state.no_swap_id == 0 && state.move_declined == 0);
    CHECK(state.moved_to[0] == '\0' && state.moved_from[0] == '\0');
    CHECK(state.last_check == 5 && state.newest == 200 && state.bad_build == 7 && state.outcome == 3);
    CHECK(strcmp(state.result, "r") == 0 && strcmp(state.no_swap, "/x/Iron Sights.app") == 0);
    CHECK(remove(path) == 0);
}

/* The three keys of a move, as a later task's offer would leave them. */
static void recordAMove(const struct Case *c)
{
    static struct PortUpdateState state;
    char path[TEST_PATH];

    statePath(c, path);
    portUpdateStateRead(path, &state);
    state.move_declined = 1;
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

static int moveKept(const struct PortUpdateState *state)
{
    return state->move_declined == 1 && strcmp(state->moved_to, "/Apps of mine/Iron Sights.app") == 0 &&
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

    // Assert: the answer stays, the move's two paths go
    state = readBack(&c);
    CHECK(state.moved_to[0] == '\0' && state.moved_from[0] == '\0' && state.move_declined == 1);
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
    testABlockedCopyHasItsOwnResult();
    testACopysOwnInstallIsNoBlock();
}

#endif

void runMoveTests(void)
{
    testNewKeysReadBack();
    testAStateWithoutTheNewKeys();
    testAnEndedRunKeepsTheMove();
    testTheMarkNamesPathAndNumber();
#ifndef _WIN32
    bothWays(runSwaps);
#endif
}
