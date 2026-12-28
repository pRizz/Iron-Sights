#ifndef TEST_UPDATE_H
#define TEST_UPDATE_H
/* What the files of the updater's harness (test_update.sh) share: the check
 * macro, one install's case, and the helpers and fake transport that
 * test_update.c defines. */
#include <stdio.h>

#include "port_update.h"
#include "port_update_files.h"

/* Room for a fixture folder and any name below it. */
#define TEST_PATH (PORT_UPDATE_PATH * 2)

#define CHECK(cond)                                                                   \
    do {                                                                              \
        if (!(cond)) {                                                                \
            fprintf(stderr, "test_update: %s:%d: CHECK(%s)\n", __FILE__, __LINE__, #cond); \
            sFailures++;                                                              \
        }                                                                             \
    } while (0)

extern const char *sFixture;
extern int sFailures;
/* The fake transport's switches and its count of requests. */
extern int sHttpFails, sHttpCorrupt, sHttpCalls;

int fakeHttp(const char *url, int stream, PortUpdateSink sink, void *user, char *reason, size_t size);

struct Case {
    char dir[PORT_UPDATE_PATH], exe[TEST_PATH], downloads[256], appimage[TEST_PATH];
    char bundle[TEST_PATH], exeDir[TEST_PATH];  /* a Mac install's (setUpMac) */
    struct PortUpdateEnv env;
    char msg[256];
};

void setUp(struct Case *c, const char *install, const char *release);
/* 1 when DIR/NAME holds exactly TEXT. */
int holds(const struct Case *c, const char *name, const char *text);
int has(const struct Case *c, const char *name);
int run(struct Case *c, int force);

/* test_update_bundle.c: the Mac's bundle kind, and what its swap's tests use. */
void runBundleTests(const char *fixture);

#define TAG_DIR "Data/Updates/build-200.1-0123456789ab/"
#define STAGED_APP TAG_DIR "staged/Iron Sights.app"

/* The new app's signature is refused with "test"; or a folder, named from the
 * app, is made read-only while it is checked. setUpMac clears both. */
extern int sVerifyRefuses;
extern const char *sVerifyLocks;
/* The install "mac NAME": the data root is the case's dir, and the app is
 * beside its Application Support. */
void setUpMac(struct Case *c, const char *name, const char *release);
#ifndef _WIN32
/* 1 when the app at APP holds each file of the fixture's mac_app(VERSION) and
 * nothing else. */
int appIs(const char *app, const char *version);
/* The files, links and folders below DIR. */
int countBelow(const char *dir);
/* Writes TEXT at the case's NAME, making its folders. */
void put(const struct Case *c, const char *name, const char *text);
/* 1 when something, a dangling link too, is at the case's NAME. */
int hasEntry(const struct Case *c, const char *name);
/* An install no other test has used, one of the fixture's "mac swap N". */
void freshMac(struct Case *c);
/* C's process begins, as portUpdateAppEnv has it: it knows its app by the inode
 * number of what is at its path now, whatever an install puts there later. */
void begin(struct Case *c);
/* The app now at C's path is started. Where the process must be one that began
 * before, a test asks portUpdateRecover or portUpdateConfirm itself. */
int recover(struct Case *c);
/* It is started, and reaches the legal screen: the build it confirmed, or 0. */
long confirm(struct Case *c);
/* The app VERSION whole at the install's path and nothing beside it. */
int installHolds(const struct Case *c, const char *version);
int playerUntouched(const struct Case *c);
/* The update lock as another process holds it: close() the result. */
int holdLock(const struct Case *c);
#endif

/* test_update_bundle_swap.c: the bundle's swap and its undo. */
void runBundleSwapTests(const char *fixture);
#ifndef _WIN32
#define JOURNAL "Data/Updates/journal.txt"
#define PREVIOUS TAG_DIR "previous"
/* Runs TESTS with the system's exchange, where it has one, and without. */
void bothWays(void (*tests)(void));
/* A run that dies after STEP: 1 when it got that far, 0 when it installed. */
int dieAfter(struct Case *c, int step);
/* The steps a swap takes, in order; 0 ends them. */
const int *swapSteps(void);
int appAt(const struct Case *c, const char *name, const char *version);
/* Nothing of an install is left in Data/Updates/. */
int noTrace(const struct Case *c);
/* That, and the old app whole at the install's path. */
int undone(const struct Case *c);
struct PortUpdateState stateOf(const struct Case *c);
int journalHas(const struct Case *c, const char *text);
#endif

/* test_update_bundle_recover.c: its rollback and confirmation, and two copies. */
void runBundleRecoverTests(const char *fixture);

/* test_update_gate.c: the Mac's handshake and what it may replace. */
void runGateTests(void);

/* test_update_move.c: the state's new keys, the mark and a blocked copy. */
void runMoveTests(void);
/* Records a move in the state, as a run that moved the app does; and 1 when
 * STATE still has it. */
void recordAMove(const struct Case *c);
int moveKept(const struct PortUpdateState *state);

/* test_update_place.c: an install at another path than the running app's. */
void runPlaceTests(void);

/* test_update_dest.c: which folder a move goes to, and (test_update_dest_run.c)
 * the run that moves. */
void runDestTests(void);

/* test_update_deadline.c: an install that a mission's load stopped waiting for. */
void runDeadlineTests(void);

/* test_update_offer.c: when a launch moves the app, and when the page does. */
void runOfferTests(void);

/* test_update_notice.c: the pop-up that says the app was moved. */
void runNoticeTests(void);

#endif
