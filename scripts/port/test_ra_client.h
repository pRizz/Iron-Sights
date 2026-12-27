/* What scripts/port/test_ra_client.c shares with its other files,
 * test_ra_client_play.c (RA-003's cases) and test_ra_client_menu.c
 * (RA-004's): the stand-in server, the log, and the game's side of play as
 * the test sets it. */
#ifndef TEST_RA_CLIENT_H
#define TEST_RA_CLIENT_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_http_async.h"
#include "port_ra.h"
#include "port_ra_fairplay.h"
#include "port_ra_game.h"

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
            exit(1);                                                             \
        }                                                                        \
    } while (0)

#define TEST_PASSWORD "hunter2-not-a-real-password"
#define TEST_TOKEN "TOKENabc123XYZ"
#define MAX_REQUESTS 64

typedef struct Request {
    char api[32];         /* the r= value */
    char agent[200];
    char post[512];
    PortHttpDone done;
    void *user;
    int handed;
} Request;

extern char gTestLog[32768];         /* everything the client logged or printed */
extern uint32_t gTestMapped;         /* the one word of the harness's memory map, at the console's 0x80000020 */
extern const char *gTestSetJson;     /* what the stand-in server answers `achievementsets` with */
extern Request gTestRequests[MAX_REQUESTS];
extern int gTestRequestCount;
/* the game's side of play (port_ra_game.h), as the test sets it */
extern PortRaFairInput gTestFair;
extern int gTestStage;
extern int gTestLevel;               /* the mission as port_ra_levels.h numbers it, -1 for none */
extern int gTestDifficulty;          /* the mission's difficulty, 0 Agent to 3 007 */
extern int gTestPressed;             /* 1: the Achievement Challenges control was pressed; taken at the next tick */
extern int gTestPlaying;             /* 0: the mission is loading or in its opening shot (test_ra_client_play.c) */
extern int gTestPreview;             /* the last sound `ra sound` asked for; -2 before any */
extern int gTestMusic;               /* the last track `ra music` asked for; -2 before any */
extern int gTestSounds;              /* unlock and completion sounds played */
extern unsigned long long gTestMicros;

/* test_ra_client_tvos.c (RA-TV): what an Apple TV build's client does differently */
void testRealMsFollowsTheWallClock(void);
void testTvosAgent(const char *agent); /* checks nothing unless compiled as tvOS is (GE_TVOS) */

void testFrames(int n);              /* n ticks of one field each, 1/60 s apart on the test's clock */
const Request *testFindRequest(const char *api);
int testCountRequests(const char *api);
void testReadFile(const char *name, char *out, size_t size); /* under the run's folder */
void testSaveLogin(void);            /* stores the tester's login, as a past run would have */
extern unsigned char gTestRom[4096];

/* test_ra_client_play.c */
void casePlay(void);
void caseSwitch(void);
void caseMissions(void);

/* test_ra_client_menu.c */
void caseMenu(void);
/* The stand-in server's answer to a request for a badge; 0 for any other request. */
int testBadgeAnswer(const Request *request, PortHttpAnswer *answer);

#endif
