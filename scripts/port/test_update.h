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

/* test_update_bundle.c: the Mac's bundle kind. */
void runBundleTests(const char *fixture);

#endif
