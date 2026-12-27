/* The run that downloads the new build and places it in one of the folders a
 * move may use (FORK-095 UPD-007, port_update_move.c). Run by test_update.sh,
 * both ways, as test_update_bundle_swap.c is. */
#ifndef _WIN32

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "port_update_move.h"
#include "test_update.h"
#include "test_update_dest.h"

/* ---- the run -------------------------------------------------------------- */

/* The state names the move to APP by this copy. */
static int moveIs(const struct Move *m, const char *app)
{
    const struct PortUpdateState state = stateOf(&m->c);

    return strcmp(m->move.placed, app) == 0 && strcmp(state.moved_to, app) == 0 &&
           strcmp(state.moved_from, m->c.bundle) == 0;
}

static int noMove(const struct Move *m)
{
    const struct PortUpdateState state = stateOf(&m->c);

    return m->move.placed[0] == '\0' && state.moved_to[0] == '\0' && state.moved_from[0] == '\0';
}

static int says(const struct Move *m, const char *what, const char *app)
{
    char line[TEST_PATH + 64];

    snprintf(line, sizeof(line), "%s%s", what, app);
    return strcmp(m->c.msg, line) == 0;
}

/* A run and the requests it made: 2 for the check, a third for the package. */
static int runMove(struct Move *m, int *requests)
{
    const int before = sHttpCalls, result = run(&m->c, 1);

    *requests = sHttpCalls - before;
    return result;
}

/* A mark for the running copy, which no move may set, change or clear. */
static void markRunning(const struct Move *m)
{
    struct PortUpdateState state = stateOf(&m->c);
    char path[TEST_PATH];

    CHECK(portUpdateJoin(state.no_swap, sizeof(state.no_swap), m->c.bundle, ""));
    state.no_swap_id = m->running;
    join(path, m->c.dir, "Data/Updates/state.txt");
    CHECK(portUpdateMakeParents(path) && portUpdateStateWrite(path, &state));
}

static int stillMarked(const struct Move *m)
{
    const struct PortUpdateState state = stateOf(&m->c);

    return strcmp(state.no_swap, m->c.bundle) == 0 && state.no_swap_id == m->running;
}

/* The app a move placed in the first folder, as the process it becomes. */
static void startPlaced(const struct Move *m, struct Case *placed)
{
    *placed = m->c;
    snprintf(placed->bundle, sizeof(placed->bundle), "%s", m->firstApp);
    placed->env.bundle = placed->bundle;
    placed->env.build = 200;
    placed->env.move = NULL;
}

static void confirmPlaced(const struct Move *m)
{
    struct Case placed;

    startPlaced(m, &placed);
    CHECK(portUpdateConfirm(&placed.env) == 200);
}

static void testAMoveIntoAnEmptyFolder(void)
{
    struct Move m;
    int requests;

    // Arrange
    arrange(&m);
    markRunning(&m);

    // Act
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 3);

    // Assert
    CHECK(says(&m, "placed build 200 at ", m.firstApp) && moveIs(&m, m.firstApp));
    CHECK(appIs(m.firstApp, "new") && countBelow(m.first) == 13 && !portUpdateExists(m.second));
    CHECK(runningUntouched(&m) && stillMarked(&m) && journalHas(&m.c, "\ninstalled\n"));
    CHECK(!hasEntry(&m.c, PREVIOUS) && !hasEntry(&m.c, TAG_DIR "staged"));
    confirmPlaced(&m);
    CHECK(noTrace(&m.c) && runningUntouched(&m));
}

static const char *sWatched;
static int sSeen, sAsked, sGrants;

static int lookThenGrant(void *user)
{
    (void) user;
    sAsked++;
    sSeen += portUpdateExists(sWatched);
    return sGrants;
}

static void testAForeignAppSendsItToAFolderThatIsMade(void)
{
    struct Move m;
    unsigned long long theirs;
    int requests;

    for (sGrants = 0; sGrants <= 1; sGrants++) {
        // Arrange: may_swap is the last thing asked before the placing
        arrange(&m);
        theirs = putAppAt(m.firstApp);
        snprintf(sForeign, sizeof(sForeign), "%s", m.firstApp);
        sWatched = m.second;
        sSeen = sAsked = 0;
        m.c.env.may_swap = lookThenGrant;

        // Act
        CHECK(runMove(&m, &requests) == (sGrants ? PORT_UPDATE_INSTALLED : PORT_UPDATE_AVAILABLE) && requests == 3);

        // Assert
        CHECK(sAsked == 1 && sSeen == 0 && strstr(sNotes, "left alone: ") == sNotes);
        CHECK(appIs(m.firstApp, "old") && countBelow(m.first) == 13 && portUpdateIdOf(m.firstApp) == theirs);
        CHECK(runningUntouched(&m));
        if (sGrants) {
            CHECK(moveIs(&m, m.secondApp) && appIs(m.secondApp, "new") && countBelow(m.second) == 13);
        } else {
            CHECK(noMove(&m) && noTrace(&m.c) && !portUpdateExists(m.second));
        }
    }
}

static void testAnOlderAppIsReplacedAndKept(void)
{
    struct Move m;
    char kept[TEST_PATH];
    unsigned long long older;
    int requests;

    // Arrange
    arrange(&m);
    older = putAppAt(m.firstApp);
    join(kept, m.c.dir, PREVIOUS);

    // Act
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED);

    // Assert
    CHECK(moveIs(&m, m.firstApp) && appIs(m.firstApp, "new") && countBelow(m.first) == 13);
    CHECK(appIs(kept, "old") && portUpdateIdOf(kept) == older && runningUntouched(&m));
    CHECK(!portUpdateExists(m.second));
}

static void testAnAppThatIsNewEnoughIsStarted(void)
{
    static const char *const lines[] = { "build 200 is already at ", "build 201 is already at " };
    long build;

    for (build = 200; build <= 201; build++) {
        struct Move m;
        unsigned long long theirs;
        int requests;

        // Arrange
        arrange(&m);
        markRunning(&m);
        theirs = putAppAt(m.firstApp);
        sBuildThere = build;

        // Act
        CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 2);

        // Assert
        CHECK(says(&m, lines[build - 200], m.firstApp) && moveIs(&m, m.firstApp));
        CHECK(portUpdateIdOf(m.firstApp) == theirs && appIs(m.firstApp, "old") && noTrace(&m.c));
        CHECK(runningUntouched(&m) && stillMarked(&m) && !portUpdateExists(m.second));
    }
}

static void testNoFolderFailsBeforeTheDownload(void)
{
    struct Move m;
    int requests;

    // Arrange: a second run finds none, and so has no app to start
    arrange(&m);
    snprintf(m.move.placed, sizeof(m.move.placed), "/an earlier run's/" NAME);
    m.folders[0] = NULL;

    // Act
    CHECK(runMove(&m, &requests) == PORT_UPDATE_FAILED && requests == 2);

    // Assert
    CHECK(strcmp(m.c.msg, "no folder can take the app") == 0 && noMove(&m) && noTrace(&m.c));
    CHECK(runningUntouched(&m) && stateOf(&m.c).no_swap[0] == '\0');
}

static int always(void *user)
{
    (void) user;
    return 1;
}

static void testACheckAndACancelledRunAskNoFolder(void)
{
    struct Move m;
    int requests;

    // Arrange: asking would leave a note
    arrange(&m);
    CHECK(portUpdateWriteFile(m.firstApp, "x", 1));
    m.c.env.check_only = 1;

    // Act, Assert
    CHECK(runMove(&m, &requests) == PORT_UPDATE_AVAILABLE && sNotes[0] == '\0' && noMove(&m));
    m.c.env.check_only = 0;
    m.c.env.cancelled = always;
    CHECK(runMove(&m, &requests) == PORT_UPDATE_CANCELLED && requests == 2 && sNotes[0] == '\0' && noMove(&m));
}

/* ---- refusals ------------------------------------------------------------- */

static int sPlaces, sRefusals, sRefuseWith;
static const char *sAppears;

/* The first sRefusals places have their moves refused with sRefuseWith. */
static void refuseFirst(int step)
{
    if (step == PORT_UPDATE_STEP_PLANNED) {
        portUpdateBundleFailWith = ++sPlaces <= sRefusals ? sRefuseWith : 0;
    }
    if (step == PORT_UPDATE_STEP_OLD_MOVED && sAppears != NULL) {
        putAppAt(sAppears);
    }
}

static int runRefused(struct Move *m, int refusals, int with)
{
    int result, requests;

    sPlaces = 0;
    sRefusals = refusals;
    sRefuseWith = with;
    portUpdateBundleAtStep = refuseFirst;
    result = runMove(m, &requests);
    portUpdateBundleAtStep = NULL;
    portUpdateBundleFailWith = 0;
    CHECK(requests == 3);
    return result;
}

static void testARefusedFolderGivesWayToTheNext(void)
{
    int older;

    for (older = 0; older <= 1; older++) {
        struct Move m;
        unsigned long long there = 0;

        // Arrange
        arrange(&m);
        if (older) {
            there = putAppAt(m.firstApp);
        }

        // Act
        CHECK(runRefused(&m, 1, EPERM) == PORT_UPDATE_INSTALLED && sPlaces == 2);

        // Assert
        CHECK(moveIs(&m, m.secondApp) && says(&m, "placed build 200 at ", m.secondApp));
        CHECK(appIs(m.secondApp, "new") && portUpdateIdOf(m.firstApp) == there);
        CHECK(older ? appIs(m.firstApp, "old") : countBelow(m.first) == 0);
        CHECK(!hasEntry(&m.c, PREVIOUS) && runningUntouched(&m) && stateOf(&m.c).no_swap[0] == '\0');
    }
}

static void testEveryFolderRefuses(void)
{
    int folders;

    for (folders = 1; folders <= 2; folders++) {
        struct Move m;

        // Arrange
        arrange(&m);
        m.folders[folders] = NULL;

        // Act
        CHECK(runRefused(&m, folders, EPERM) == PORT_UPDATE_FAILED && sPlaces == folders);

        // Assert: a folder made for the app stays, empty
        CHECK(strcmp(m.c.msg, "the system refused the swap: Operation not permitted") == 0);
        CHECK(noMove(&m) && noTrace(&m.c) && runningUntouched(&m) && stateOf(&m.c).no_swap[0] == '\0');
        CHECK(countBelow(m.first) == 0 && portUpdateExists(m.second) == (folders == 2) && countBelow(m.second) == 0);
    }
}

static void testARefusalThenAnAppThatIsNewEnough(void)
{
    struct Move m;
    unsigned long long theirs;

    // Arrange
    arrange(&m);
    theirs = putAppAt(m.secondApp);
    sBuildThere = 200;

    // Act
    CHECK(runRefused(&m, 1, EPERM) == PORT_UPDATE_INSTALLED && sPlaces == 1);

    // Assert
    CHECK(says(&m, "build 200 is already at ", m.secondApp) && moveIs(&m, m.secondApp));
    CHECK(noTrace(&m.c) && portUpdateIdOf(m.secondApp) == theirs && countBelow(m.first) == 0 && runningUntouched(&m));
}

static void testAnyOtherFailureEndsTheRun(void)
{
    struct Move m;
    char kept[TEST_PATH];
    unsigned long long older;

    // Arrange, Act: another disk after all
    arrange(&m);
    CHECK(runRefused(&m, 1, EXDEV) == PORT_UPDATE_FAILED && sPlaces == 1);

    // Assert: the second folder is not tried
    CHECK(strcmp(m.c.msg, "the app is on another disk than its data") == 0 && noMove(&m) && noTrace(&m.c));
    CHECK(countBelow(m.first) == 0 && !portUpdateExists(m.second) && runningUntouched(&m));
    if (!portUpdateBundleNoExchange) {
        return;
    }

    // Arrange, Act: an app appears at the path between the two renames
    arrange(&m);
    older = putAppAt(m.firstApp);
    join(kept, m.c.dir, PREVIOUS);
    sAppears = m.firstApp;
    CHECK(runRefused(&m, 0, 0) == PORT_UPDATE_FAILED && sPlaces == 1);
    sAppears = NULL;

    // Assert: the journal still speaks for the app that is kept
    CHECK(noMove(&m) && !portUpdateExists(m.second) && hasEntry(&m.c, JOURNAL));
    CHECK(portUpdateIdOf(kept) == older && appIs(kept, "old") && runningUntouched(&m));
}

/* ---- the copy left behind -------------------------------------------------- */

static void testTheCopyLeftBehindRunsAgain(void)
{
    struct Move m;
    struct Case placed;
    char kept[TEST_PATH];
    unsigned long long moved;
    int requests;

    // Arrange: a move, its app not confirmed yet
    arrange(&m);
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED);
    moved = portUpdateIdOf(m.firstApp);

    // Act, Assert: it is of the release's build, and is started as it is
    sBuildThere = 200;
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 2 && moveIs(&m, m.firstApp));
    CHECK(portUpdateIdOf(m.firstApp) == moved && journalHas(&m.c, "\ninstalled\n"));

    // It is older than the release, but still waits to be confirmed
    sBuildThere = 150;
    CHECK(runMove(&m, &requests) == PORT_UPDATE_BLOCKED && requests == 2 && portUpdateIdOf(m.firstApp) == moved);

    // Confirmed, it is replaced and kept
    confirmPlaced(&m);
    CHECK(noTrace(&m.c) && runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 3);
    join(kept, m.c.dir, PREVIOUS);
    CHECK(portUpdateIdOf(kept) == moved && appIs(m.firstApp, "new") && portUpdateIdOf(m.firstApp) != moved);
    CHECK(moveIs(&m, m.firstApp) && runningUntouched(&m));
    confirmPlaced(&m);

    // Newer than the release, it is only started
    moved = portUpdateIdOf(m.firstApp);
    sBuildThere = 300;
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && portUpdateIdOf(m.firstApp) == moved);

    // The moved app updates itself where it is, and never the copy left behind
    startPlaced(&m, &placed);
    placed.env.build = 150;
    CHECK(run(&placed, 1) == PORT_UPDATE_INSTALLED && portUpdateIdOf(m.firstApp) != moved);
    CHECK(stateOf(&m.c).moved_to[0] == '\0' && runningUntouched(&m));
}

/* ---- a moved app that never starts properly --------------------------------- */

/* The placed app's third start, which rolls it back. */
static void rollBackPlaced(const struct Move *m)
{
    struct Case placed;

    startPlaced(m, &placed);
    CHECK(recover(&placed) == 0 && recover(&placed) == 0);
    CHECK(recover(&placed) == 1 && stateOf(&m->c).bad_build == 200);
}

static void testARolledBackMoveIntoAnEmptyFolderIsForgotten(void)
{
    struct Move m;
    int requests;

    // Arrange
    arrange(&m);
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && moveIs(&m, m.firstApp));

    // Act
    rollBackPlaced(&m);

    // Assert
    CHECK(!portUpdateExists(m.firstApp));
    CHECK(stateOf(&m.c).moved_to[0] == '\0' && stateOf(&m.c).moved_from[0] == '\0');
}

static void testARolledBackMoveOverAnOlderAppIsForgotten(void)
{
    struct Move m;
    int requests;

    // Arrange
    arrange(&m);
    putAppAt(m.firstApp);
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && moveIs(&m, m.firstApp));

    // Act
    rollBackPlaced(&m);

    // Assert
    CHECK(appIs(m.firstApp, "old"));
    CHECK(stateOf(&m.c).moved_to[0] == '\0' && stateOf(&m.c).moved_from[0] == '\0');
}

/* ---- the path a started app knows itself by --------------------------------- */

/* The app placed at SPELLED, started: it confirms itself, and then updates. */
static void confirmsAndUpdates(const struct Move *m, const char *spelled)
{
    struct Case placed;

    startPlaced(m, &placed);
    resolve(placed.bundle, spelled);  /* as port_macos.c finds it */
    CHECK(strcmp(m->move.placed, placed.bundle) == 0 && journalHas(&m->c, placed.bundle));
    CHECK(portUpdateConfirm(&placed.env) == 200 && noTrace(&m->c));
    placed.env.build = 150;
    CHECK(run(&placed, 1) == PORT_UPDATE_INSTALLED && runningUntouched(m));
}

static void testAFolderIsKnownByItsResolvedPath(void)
{
    static const char *const spellings[] = { "Linked Apps/", "My Apps//", "My Apps/./", "Apps/../My Apps/" };
    size_t i;

    for (i = 0; i < sizeof(spellings) / sizeof(spellings[0]); i++) {
        struct Move m;
        char path[TEST_PATH];
        int requests;

        // Arrange
        arrange(&m);
        join(path, m.home, "Linked Apps");
        CHECK(symlink("My Apps", path) == 0);
        join(m.first, m.home, spellings[i]);

        // Act
        CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 3);

        // Assert
        CHECK(says(&m, "placed build 200 at ", m.firstApp) && moveIs(&m, m.firstApp));

        // It is started by that path too
        sBuildThere = 200;
        CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == 2);
        CHECK(says(&m, "build 200 is already at ", m.firstApp) && moveIs(&m, m.firstApp));
        join(path, m.first, NAME);
        confirmsAndUpdates(&m, path);
    }
}

static void testAFolderToBeMadeIsKnownByItsResolvedPath(void)
{
    struct Move m;
    struct PortUpdatePaths paths;
    char path[TEST_PATH], before[PORT_UPDATE_PATH] = "";
    int at, requests;

    // Arrange: its parent is a real folder, reached through a link
    arrange(&m);
    join(path, m.home, "Linked Home");
    CHECK(symlink(".", path) == 0);
    join(m.first, m.home, "Linked Home/My Apps//Apps of mine/");
    CHECK(portUpdatePaths(&m.c.env, &paths));
    CHECK(portUpdateMoveDest(&m.c.env, &paths, NAME, 200, 0, &at, before, sizeof(before)) == PORT_UPDATE_DEST_EMPTY);
    CHECK(!portUpdateExists(m.first));

    // Act
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED);

    // Assert
    join(path, m.home, "My Apps/Apps of mine/" NAME);
    CHECK(strcmp(before, path) == 0 && moveIs(&m, path) && appIs(path, "new"));
    join(path, m.first, NAME);
    confirmsAndUpdates(&m, path);
}

/* On a disk that ignores case the app there may be spelled another way, and an
 * exchange leaves it that name. */
static void testAnAppIsKnownByItsNameOnTheDisk(void)
{
    struct Move m;
    char path[TEST_PATH];
    int requests;

    // Arrange
    arrange(&m);
    join(path, m.first, "iron sights.app");
    putAppAt(path);
    if (!portUpdateExists(m.firstApp)) {
        printf("test_update: note: this disk minds case: an app whose name has another case is not tested\n");
        return;  /* they are two apps */
    }

    // Act, Assert
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && moveIs(&m, path));
    confirmsAndUpdates(&m, m.firstApp);
}

static void runMoves(void)
{
    testNoFolderFailsBeforeTheDownload();
    testACheckAndACancelledRunAskNoFolder();
    testAMoveIntoAnEmptyFolder();
    testAForeignAppSendsItToAFolderThatIsMade();
    testAnOlderAppIsReplacedAndKept();
    testAnAppThatIsNewEnoughIsStarted();
    testARefusedFolderGivesWayToTheNext();
    testEveryFolderRefuses();
    testARefusalThenAnAppThatIsNewEnough();
    testAnyOtherFailureEndsTheRun();
    testTheCopyLeftBehindRunsAgain();
    testARolledBackMoveIntoAnEmptyFolderIsForgotten();
    testARolledBackMoveOverAnOlderAppIsForgotten();
    testAFolderIsKnownByItsResolvedPath();
    testAFolderToBeMadeIsKnownByItsResolvedPath();
    testAnAppIsKnownByItsNameOnTheDisk();
}

void runMoveRunTests(void)
{
    bothWays(runMoves);
}

#endif
