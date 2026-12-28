/* The app a move placed or found, once it is started (FORK-095 UPD-007): the very
 * one that was checked, rolled back at its third start, and known by its resolved
 * path. Run by test_update_dest_run.c,
 * whose moves these follow. */
#ifndef _WIN32

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "port_update_bundle.h"
#include "port_update_bundle_plan.h"
#include "port_update_move.h"
#include "test_update.h"
#include "test_update_dest.h"

/* ---- the app that was checked ----------------------------------------------- */

static const struct Move *sSwapsIn;

/* The app in the first folder is sound, and by the end of its check another has
 * its place. */
static int verifyAndSwap(const char *app, char *reason, size_t reasonsize)
{
    char aside[TEST_PATH];

    (void) reason;
    (void) reasonsize;
    if (strcmp(app, sSwapsIn->firstApp) == 0) {
        join(aside, sSwapsIn->home, "checked.app");
        CHECK(portUpdateRename(app, aside));
        putAppAt(app);
    }
    return 1;
}

static int appearThenGrant(void *user)
{
    (void) user;
    putAppAt(sSwapsIn->firstApp);
    return 1;
}

/* An app found new enough is recorded as the one whose signature was checked, so
 * one swapped in during the check is not started. */
static void testAnAppSwappedInDuringItsCheckIsNotStarted(void)
{
    int late;

    for (late = 0; late <= 1; late++) {
        struct Move m;
        char aside[TEST_PATH];
        int requests;

        // Arrange: found before the download, or only once the new app is staged
        arrange(&m);
        sBuildThere = 200;
        sSwapsIn = &m;
        m.c.env.verify = verifyAndSwap;
        if (late) {
            m.c.env.may_swap = appearThenGrant;
        } else {
            putAppAt(m.firstApp);
        }

        // Act
        CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && requests == (late ? 3 : 2));

        // Assert
        join(aside, m.home, "checked.app");
        CHECK(says(&m, "build 200 is already at ", m.firstApp) && moveIs(&m, m.firstApp));
        CHECK(m.move.placed_id != 0 && m.move.placed_id == portUpdateIdOf(aside));
        CHECK(!portUpdateMoveStillPlaced(&m.move));
    }
}

/* ---- a moved app that never starts properly --------------------------------- */

/* The placed app's third start, which rolls it back: ENDS is what it must do, and
 * LINE what it says. */
static void rollBackPlaced(const struct Move *m, int ends, const char *line)
{
    struct Case placed;

    startPlaced(m, &placed);
    CHECK(recover(&placed) == 0 && recover(&placed) == 0);
    CHECK(recover(&placed) == ends && strcmp(placed.msg, line) == 0 && stateOf(&m->c).bad_build == 200);
}

static void testARolledBackMoveIntoAnEmptyFolderIsForgotten(void)
{
    struct Move m;
    char line[TEST_PATH + 96];
    int requests;

    // Arrange
    arrange(&m);
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && moveIs(&m, m.firstApp));

    snprintf(line, sizeof(line), "the app in %.*s did not start and was removed; open your other copy",
             (int) strlen(m.first) - 1, m.first);

    // Act
    rollBackPlaced(&m, PORT_UPDATE_RECOVER_GONE, line);

    // Assert
    CHECK(!portUpdateExists(m.firstApp));
    CHECK(stateOf(&m.c).moved_to[0] == '\0' && stateOf(&m.c).moved_from[0] == '\0');
}

/* state.txt cannot be written, a folder being in its place. The start's own line
 * says only that the app is gone, so the reason is noted before it. */
static void testARollbackThatCannotBeRecordedSaysWhyBeforeTheAppIsGone(void)
{
    struct Move m;
    struct Case placed;
    char state[TEST_PATH], why[TEST_PATH + 96], gone[TEST_PATH + 96];
    int requests;

    // Arrange
    arrange(&m);
    CHECK(runMove(&m, &requests) == PORT_UPDATE_INSTALLED && moveIs(&m, m.firstApp));
    startPlaced(&m, &placed);
    CHECK(recover(&placed) == 0 && recover(&placed) == 0);
    join(state, placed.dir, "Data/Updates/state.txt");
    CHECK(portUpdateRemove(state));
    put(&placed, "Data/Updates/state.txt/in the way", "a folder");
    snprintf(why, sizeof(why), "cannot record the rollback of build 200 in %s\n", state);
    snprintf(gone, sizeof(gone), "the app in %.*s did not start and was removed; open your other copy",
             (int) strlen(m.first) - 1, m.first);
    sNotes[0] = '\0';

    // Act
    CHECK(recover(&placed) == PORT_UPDATE_RECOVER_GONE);

    // Assert: the note was made within the call, and the caller logs its line after it
    CHECK(strcmp(sNotes, why) == 0);
    CHECK(strcmp(placed.msg, gone) == 0);
    CHECK(!portUpdateExists(m.firstApp) && journalHas(&placed, "\nrolling-back /"));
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
    rollBackPlaced(&m, PORT_UPDATE_RECOVER_RESTART, "rolled back build 200: it never reached the legal screen");

    // Assert
    CHECK(appIs(m.firstApp, "old"));
    CHECK(stateOf(&m.c).moved_to[0] == '\0' && stateOf(&m.c).moved_from[0] == '\0');
}

/* ---- the path a started app knows itself by --------------------------------- */

void confirmsAndUpdates(const struct Move *m, const char *spelled)
{
    struct Case placed;

    startPlaced(m, &placed);
    resolve(placed.bundle, spelled);  /* as port_macos.c finds it */
    CHECK(strcmp(m->move.placed, placed.bundle) == 0 && journalHas(&m->c, placed.bundle));
    CHECK(confirm(&placed) == 200 && noTrace(&m->c));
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
    unsigned long long id;
    int at, requests;

    // Arrange: its parent is a real folder, reached through a link
    arrange(&m);
    join(path, m.home, "Linked Home");
    CHECK(symlink(".", path) == 0);
    join(m.first, m.home, "Linked Home/My Apps//Apps of mine/");
    CHECK(portUpdatePaths(&m.c.env, &paths));
    CHECK(portUpdateMoveDest(&m.c.env, &paths, NAME, 200, 0, &at, &id, before, sizeof(before)) ==
          PORT_UPDATE_DEST_EMPTY);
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

void runMovedAppTests(void)
{
    testAnAppSwappedInDuringItsCheckIsNotStarted();
    testARolledBackMoveIntoAnEmptyFolderIsForgotten();
    testARollbackThatCannotBeRecordedSaysWhyBeforeTheAppIsGone();
    testARolledBackMoveOverAnOlderAppIsForgotten();
    testAFolderIsKnownByItsResolvedPath();
    testAFolderToBeMadeIsKnownByItsResolvedPath();
    testAnAppIsKnownByItsNameOnTheDisk();
}

#endif
