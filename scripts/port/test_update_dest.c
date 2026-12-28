/* Where a Mac's app that cannot replace itself moves to: the rule that picks the
 * folder (FORK-095 UPD-007, port_update_move.c). Beside the running app's folder
 * "Apps" each install gets "My Apps" and may get "More Apps". Run by
 * test_update.sh, with test_update_dest_run.c's runs. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef _WIN32
#include <sys/stat.h>
#include <unistd.h>
#endif

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "port_update_move.h"
#include "test_update.h"
#include "test_update_dest.h"

#ifdef _WIN32

void runDestTests(void)
{
}

#else

long sBuildThere;
char sForeign[TEST_PATH], sNotes[TEST_PATH * 2];

static long buildOf(const char *app)
{
    (void) app;
    return sBuildThere;
}

static int verifyAllButForeign(const char *app, char *reason, size_t reasonsize)
{
    if (strcmp(app, sForeign) == 0) {
        snprintf(reason, reasonsize, "not ours");
        return 0;
    }
    return 1;
}

static void hearNote(const char *text)
{
    const size_t used = strlen(sNotes);

    printf("test_update:   note (%s)\n", text);
    snprintf(sNotes + used, sizeof(sNotes) - used, "%s\n", text);
}

void join(char out[TEST_PATH], const char *a, const char *b)
{
    CHECK(portUpdateJoin(out, TEST_PATH, a, b));
}

void resolve(char out[TEST_PATH], const char *path)
{
    char *real = realpath(path, NULL);

    CHECK(real != NULL && portUpdateJoin(out, TEST_PATH, real, ""));
    free(real);
}

void arrange(struct Move *m)
{
    static const char tail[] = "Apps/" NAME;

    freshMac(&m->c);
    resolve(m->home, m->c.bundle);  /* a Mac's /tmp is a link */
    m->home[strlen(m->home) - (sizeof(tail) - 1)] = '\0';
    join(m->first, m->home, "My Apps/");
    join(m->second, m->home, "More Apps/");
    join(m->firstApp, m->first, NAME);
    join(m->secondApp, m->second, NAME);
    CHECK(portUpdateMakeParents(m->firstApp));
    memset(&m->move, 0, sizeof(m->move));
    m->folders[0] = m->first;
    m->folders[1] = m->second;
    m->folders[2] = NULL;
    m->move.folders = m->folders;
    m->move.build_of = buildOf;
    m->c.env.note = hearNote;
    m->c.env.move = &m->move;
    m->c.env.verify = verifyAllButForeign;
    m->running = portUpdateIdOf(m->c.bundle);
    sBuildThere = 100;
    sForeign[0] = sNotes[0] = '\0';
}

unsigned long long putAppAt(const char *app)
{
    struct Case other;

    freshMac(&other);
    CHECK(portUpdateMakeParents(app) && portUpdateRename(other.bundle, app));
    return portUpdateIdOf(app);
}

int runningUntouched(const struct Move *m)
{
    return installHolds(&m->c, "old") && portUpdateIdOf(m->c.bundle) == m->running && playerUntouched(&m->c);
}

/* The rule asked for build 200 from the folder FROM on: 1 when it answers DEST
 * with the app at APP in the folder AT, or NONE. */
static int answers(const struct Move *m, int from, int dest, int at, const char *app)
{
    struct PortUpdatePaths paths;
    char where[PORT_UPDATE_PATH];
    unsigned long long id;
    int index = -1, got;

    CHECK(portUpdatePaths(&m->c.env, &paths));
    got = portUpdateMoveDest(&m->c.env, &paths, NAME, 200, from, &index, &id, where, sizeof(where));
    printf("test_update:   dest -> %d, folder %d\n", got, index);
    return got == dest && (dest == PORT_UPDATE_DEST_NONE || (index == at && strcmp(where, app) == 0));
}

/* The first folder is passed over: the second is chosen, and with no second
 * none is. */
static int firstIsPassedOver(struct Move *m)
{
    int passed;

    CHECK(portUpdateMakeParents(m->secondApp));
    passed = answers(m, 0, PORT_UPDATE_DEST_EMPTY, 1, m->secondApp);
    m->folders[1] = NULL;
    passed = answers(m, 0, PORT_UPDATE_DEST_NONE, 0, "") && passed;
    m->folders[1] = m->second;
    return passed;
}

/* ---- the rule ------------------------------------------------------------- */

static void testTheRunningAppIsNoDestination(void)
{
    static const char *const spellings[] = { "Apps/", "Apps//", "Apps/./", "My Apps/../Apps/", "Linked Apps/", "APPS/" };
    struct Move m;
    char link[TEST_PATH], bundle[TEST_PATH];
    size_t i;

    // Arrange: older than the release, so it would be replaced
    arrange(&m);
    join(link, m.home, "Linked Apps");
    CHECK(symlink("Apps", link) == 0);

    for (i = 0; i < sizeof(spellings) / sizeof(spellings[0]); i++) {
        join(m.first, m.home, spellings[i]);
        if (!portUpdateExists(m.first)) {
            continue;  /* this disk minds case */
        }

        // Act, Assert
        CHECK(firstIsPassedOver(&m));
    }
    CHECK(sNotes[0] == '\0');

    // Nor when the running app's own path is the odd one
    join(m.first, m.home, "Apps/");
    join(bundle, m.home, "My Apps/..//Linked Apps/" NAME "/");
    m.c.env.bundle = bundle;
    CHECK(firstIsPassedOver(&m));

    // Nor where it was, once it is gone
    join(link, m.home, "taken away");
    CHECK(portUpdateRename(m.c.bundle, link));
    CHECK(firstIsPassedOver(&m));
    CHECK(portUpdateRename(link, m.c.bundle) && runningUntouched(&m));

    // Nor by a link of the app's name, when the player has renamed the running app
    join(m.first, m.home, "My Apps/");
    join(bundle, m.home, "Apps/Renamed.app");
    CHECK(portUpdateRename(m.c.bundle, bundle) && symlink(bundle, m.firstApp) == 0);
    m.c.env.bundle = bundle;
    CHECK(firstIsPassedOver(&m) && sNotes[0] == '\0');
}

static void testAMissingFolderCountsByItsParent(void)
{
    struct Move m;
    char path[TEST_PATH], link[TEST_PATH];

    // Arrange
    arrange(&m);

    // Act, Assert: its parent is a folder; and asking makes nothing
    CHECK(answers(&m, 1, PORT_UPDATE_DEST_EMPTY, 1, m.secondApp));
    CHECK(!portUpdateExists(m.second));

    // Its parent is missing too, or a file; or it is a link to nothing, or a file itself
    join(m.first, m.home, "No Home/Apps of mine/");
    CHECK(firstIsPassedOver(&m));
    join(path, m.home, "a file");
    CHECK(portUpdateWriteFile(path, "x", 1));
    join(m.first, m.home, "a file/Apps of mine/");
    CHECK(firstIsPassedOver(&m));
    join(m.first, m.home, "a file/");
    CHECK(firstIsPassedOver(&m));
    join(link, m.home, "Lost Apps");
    CHECK(symlink("nowhere", link) == 0);
    join(m.first, m.home, "Lost Apps/");
    CHECK(firstIsPassedOver(&m));
}

/* As the folder in a player's home that is itself a link: what the link names is
 * judged, and named. */
static void testAMissingFolderInALinkCountsByWhatTheLinkNames(void)
{
    static const char *const nowhere[] = { "nowhere", "a file", "Linked Home", "No Such/Home" };
    struct Move m;
    char link[TEST_PATH], real[TEST_PATH], app[TEST_PATH], path[TEST_PATH];
    size_t i;

    // Arrange
    arrange(&m);
    join(link, m.home, "Linked Home");
    join(real, m.home, "Real Home");
    join(app, m.home, "Real Home/Applications/" NAME);
    CHECK(portUpdateMakeDir(real) && symlink("Real Home", link) == 0);

    // Act, Assert: with one separator, as portMacApplicationsFolder writes it, and with two
    join(m.first, m.home, "Linked Home/Applications/");
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, app));
    join(m.first, m.home, "Linked Home//Applications/");
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, app));
    CHECK(countBelow(real) == 0);

    // What it names cannot be written
    if (geteuid() != 0) {
        CHECK(chmod(real, 0555) == 0 && firstIsPassedOver(&m) && chmod(real, 0755) == 0);
    }

    // It names nothing, a file, itself, or something in a missing folder
    join(path, m.home, "a file");
    CHECK(portUpdateWriteFile(path, "x", 1));
    for (i = 0; i < sizeof(nowhere) / sizeof(nowhere[0]); i++) {
        CHECK(unlink(link) == 0 && symlink(nowhere[i], link) == 0 && firstIsPassedOver(&m));
    }
}

/* Its spelling could not be the started app's, or would be cut short. */
static void testAFolderWithNoResolvedPath(void)
{
    struct Move m;
    struct PortUpdatePaths paths;
    char link[TEST_PATH], deep[TEST_PATH], app[PORT_UPDATE_PATH];
    unsigned long long id;
    int at = -1;

    // Arrange: a link to itself, and one to a folder so deep that the app's path does not fit
    arrange(&m);
    join(link, m.home, "Loop Apps");
    CHECK(symlink("Loop Apps", link) == 0);
    join(link, m.home, "Deep Apps");
    join(deep, m.home, "deep");
    while (portUpdateMakeDir(deep) && strlen(deep) + sizeof("/" NAME) <= PORT_UPDATE_PATH) {
        snprintf(deep + strlen(deep), sizeof(deep) - strlen(deep), "/0123456");
    }
    if (!portUpdateExists(deep)) {
        *strrchr(deep, '/') = '\0';  /* the system's own limit came first, as on a Mac */
    }
    CHECK(symlink(deep, link) == 0 && portUpdateExists(link));

    // Act, Assert
    join(m.first, m.home, "Loop Apps/");
    CHECK(firstIsPassedOver(&m));
    join(m.first, m.home, "Deep Apps/");
    CHECK(firstIsPassedOver(&m));

    // Nor is a path cut to the caller's room: the next, shorter one is given whole
    join(m.first, m.home, "My Apps/");
    m.folders[0] = m.second;
    m.folders[1] = m.first;
    CHECK(portUpdatePaths(&m.c.env, &paths));
    CHECK(portUpdateMoveDest(&m.c.env, &paths, NAME, 200, 0, &at, &id, app, strlen(m.firstApp) + 1) ==
          PORT_UPDATE_DEST_EMPTY && at == 1 && strcmp(app, m.firstApp) == 0);
}

static void testAFolderThatCannotBeWritten(void)
{
    struct Move m;
    char locked[TEST_PATH];

    if (geteuid() == 0) {
        printf("test_update: note: run as root: a destination that cannot be written is not tested\n");
        return;
    }

    // Arrange
    arrange(&m);

    // Act, Assert: it cannot be written, or not searched
    CHECK(chmod(m.first, 0555) == 0 && firstIsPassedOver(&m));
    CHECK(chmod(m.first, 0666) == 0 && firstIsPassedOver(&m));
    CHECK(chmod(m.first, 0755) == 0 && answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, m.firstApp));

    // Nor can a missing one's parent
    join(locked, m.home, "Locked Home");
    CHECK(portUpdateMakeDir(locked) && chmod(locked, 0555) == 0);
    join(m.first, m.home, "Locked Home/Apps of mine/");
    CHECK(firstIsPassedOver(&m));
    join(m.firstApp, m.first, NAME);
    CHECK(chmod(locked, 0755) == 0 && answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, m.firstApp));
}

/* No Mac has a second disk to write to, so it is Data/Updates/ that is said to
 * be on another one, "/dev". */
static void testAFolderOnAnotherDisk(void)
{
    struct Move m;
    struct PortUpdatePaths paths;
    struct stat here, dev;
    char app[PORT_UPDATE_PATH];
    unsigned long long id;
    int at;

    // Arrange: the second folder is missing, so its parent is asked
    arrange(&m);
    CHECK(portUpdatePaths(&m.c.env, &paths) && stat(m.home, &here) == 0);
    if (stat("/dev", &dev) != 0 || dev.st_dev == here.st_dev) {
        printf("test_update: note: /dev is on this disk: a destination on another disk is not tested\n");
        return;
    }
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, m.firstApp) && answers(&m, 1, PORT_UPDATE_DEST_EMPTY, 1, m.secondApp));

    // Act, Assert
    snprintf(paths.dir, sizeof(paths.dir), "/dev/");
    CHECK(portUpdateMoveDest(&m.c.env, &paths, NAME, 200, 0, &at, &id, app, sizeof(app)) ==
          PORT_UPDATE_DEST_NONE);

    // A folder there gives way to the next (read-only as well, but for root)
    m.folders[0] = "/dev/";
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 1, m.secondApp));
}

/* Before the first check there is no Data/Updates/ yet: its data root says. */
static void testTheRuleBeforeAnyRun(void)
{
    struct Move m;

    // Arrange
    arrange(&m);
    CHECK(!hasEntry(&m.c, "Data/Updates"));

    // Act, Assert
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, m.firstApp));
    CHECK(!hasEntry(&m.c, "Data/Updates"));
}

static void testFoldersAreAskedInOrder(void)
{
    struct Move m;

    // Arrange
    arrange(&m);
    CHECK(portUpdateMakeParents(m.secondApp));

    // Act, Assert
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_EMPTY, 0, m.firstApp));
    CHECK(answers(&m, 1, PORT_UPDATE_DEST_EMPTY, 1, m.secondApp));
    CHECK(answers(&m, 2, PORT_UPDATE_DEST_NONE, 0, ""));
    m.folders[0] = NULL;
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_NONE, 0, ""));
}

/* The notes hold "left alone: APP (REASON)", twice, for the two times that
 * firstIsPassedOver asks, and nothing else. */
static int leftAlone(const char *app, const char *reason)
{
    char expected[sizeof(sNotes)];
    int same;

    snprintf(expected, sizeof(expected), "left alone: %.1200s (%s)\nleft alone: %.1200s (%s)\n", app, reason, app,
             reason);
    same = strcmp(sNotes, expected) == 0;
    sNotes[0] = '\0';
    return same;
}

static void testWhatIsNotTheOwnersAppIsLeftAlone(void)
{
    struct Move m;
    char aside[TEST_PATH];
    unsigned long long theirs;

    // Arrange: a sound app that a link names; one of a newer build would be started
    arrange(&m);
    sBuildThere = 201;
    join(aside, m.home, "aside.app");
    theirs = putAppAt(aside);
    CHECK(symlink(aside, m.firstApp) == 0);

    // Act, Assert: the link, a dangling one, a file
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "not a real folder"));
    CHECK(unlink(m.firstApp) == 0 && symlink("nowhere", m.firstApp) == 0);
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "not a real folder"));
    CHECK(unlink(m.firstApp) == 0 && portUpdateWriteFile(m.firstApp, "x", 1));
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "not a real folder"));

    // An app whose signature is refused, whatever its build
    CHECK(portUpdateRemove(m.firstApp) && portUpdateRename(aside, m.firstApp));
    snprintf(sForeign, sizeof(sForeign), "%s", m.firstApp);
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "not ours"));
    CHECK(portUpdateIdOf(m.firstApp) == theirs && appIs(m.firstApp, "old"));

    // It is named by its resolved path
    join(aside, m.home, "Linked Apps");
    CHECK(symlink("My Apps", aside) == 0);
    join(m.first, m.home, "Linked Apps/");
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "not ours"));

    // Nobody to hear it, and nobody to ask
    m.c.env.note = NULL;
    CHECK(firstIsPassedOver(&m) && sNotes[0] == '\0');
    m.c.env.note = hearNote;
    m.c.env.verify = NULL;
    CHECK(firstIsPassedOver(&m) && leftAlone(m.firstApp, "no signature check"));
}

static void testAnAppOfTheOwnersByItsBuild(void)
{
    static const struct { long build; int dest; } cases[] = {
        { 201, PORT_UPDATE_DEST_START }, { 200, PORT_UPDATE_DEST_START },
        { 199, PORT_UPDATE_DEST_REPLACE }, { 0, PORT_UPDATE_DEST_REPLACE },
    };
    struct Move m;
    size_t i;

    // Arrange
    arrange(&m);
    putAppAt(m.firstApp);

    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        // Act, Assert
        sBuildThere = cases[i].build;
        CHECK(answers(&m, 0, cases[i].dest, 0, m.firstApp));
    }

    // One that cannot be written is still started, and never replaced
    if (geteuid() == 0) {
        printf("test_update: note: run as root: an app that cannot be written is not tested\n");
        return;
    }
    CHECK(chmod(m.firstApp, 0555) == 0);
    sBuildThere = 200;
    CHECK(answers(&m, 0, PORT_UPDATE_DEST_START, 0, m.firstApp));
    sBuildThere = 199;
    CHECK(firstIsPassedOver(&m) && sNotes[0] == '\0' && chmod(m.firstApp, 0755) == 0);
}

static void runRule(void)
{
    testTheRunningAppIsNoDestination();
    testAMissingFolderCountsByItsParent();
    testAMissingFolderInALinkCountsByWhatTheLinkNames();
    testAFolderWithNoResolvedPath();
    testAFolderThatCannotBeWritten();
    testAFolderOnAnotherDisk();
    testTheRuleBeforeAnyRun();
    testFoldersAreAskedInOrder();
    testWhatIsNotTheOwnersAppIsLeftAlone();
    testAnAppOfTheOwnersByItsBuild();
}

void runDestTests(void)
{
    runRule();
    runMoveRunTests();
}

#endif
