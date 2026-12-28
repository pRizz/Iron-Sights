#ifndef TEST_UPDATE_PLACE_H
#define TEST_UPDATE_PLACE_H
/* What the four files of the placing tests share: test_update_place.c, which
 * defines the helpers, test_update_place_refuse.c, test_update_place_undo.c and
 * test_update_place_told.c. */
#ifndef _WIN32

#include "test_update.h"

#define TAG "build-200.1-0123456789ab"

/* test_update_dest.h has its own runningUntouched, for a move. */
#define runningUntouched placeRunningUntouched

/* C runs, with the new app staged and no journal; PLACED is the copy to be put
 * in the empty folder "My Apps" beside C's, from C's data root. */
void stageFor(struct Case *c, struct Case *placed);
/* The folder "My Apps", without a separator at its end. */
void folderOf(const struct Case *placed, char folder[TEST_PATH]);
int nothingPlaced(const struct Case *placed);
int runningUntouched(const struct Case *c);
/* Puts C's staged app at PLACED's path, dying after STEP unless it is 0; with no
 * REFUSED, as PLACED's own swap in place. */
int place(struct Case *c, const struct Case *placed, int step, int *refused);
/* Another install's app, an old one, put at PLACED's path. */
void putAnotherApp(const struct Case *placed);
void stageAndPlace(struct Case *c, struct Case *placed);

/* test_update_place_refuse.c */
void runPlaceRefusalTests(void);
/* test_update_place_undo.c */
void runPlaceUndoTests(void);
/* test_update_place_told.c */
void runPlaceToldTests(void);

#endif
#endif
