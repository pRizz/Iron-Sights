/* The rules of the pop-up that says the Mac's app was moved
 * (port_update_notice.c, FORK-095 UPD-007): when it is owed, its fades, its words
 * and their lines. Run by test_update.sh. */
#include <string.h>

#include "port_update_notice.h"
#include "test_update.h"

#define PLACED "/Applications/Iron Sights.app"

static void testOwedAtTheMovedAppsFirstStart(void)
{
    CHECK(portUpdateNoticeOwed(PLACED, "", PLACED) == 1);
}

static void testOwedAgainForAnotherPlace(void)
{
    CHECK(portUpdateNoticeOwed(PLACED, "/Users/x/Applications/Iron Sights.app", PLACED) == 1);
}

static void testNotOwedForAPlaceAlreadyToldOf(void)
{
    CHECK(portUpdateNoticeOwed(PLACED, PLACED, PLACED) == 0);
}

static void testNotOwedInTheOldCopy(void)
{
    CHECK(portUpdateNoticeOwed(PLACED, "", "/Users/x/Downloads/Iron Sights.app") == 0);
}

static void testNotOwedWithoutAMove(void)
{
    CHECK(portUpdateNoticeOwed("", "", PLACED) == 0);
    CHECK(portUpdateNoticeOwed("", "", "") == 0);
}

static void testNothingShowsOutsideItsTime(void)
{
    CHECK(portUpdateNoticeAlpha(-1) == 0);
    CHECK(portUpdateNoticeAlpha(0) == 0);
    CHECK(portUpdateNoticeAlpha(PORT_UPDATE_NOTICE_FRAMES) == 0);
    CHECK(portUpdateNoticeAlpha(PORT_UPDATE_NOTICE_FRAMES + 1) == 0);
}

static void testWholeBetweenItsFades(void)
{
    CHECK(portUpdateNoticeAlpha(20) == 255);
    CHECK(portUpdateNoticeAlpha(100) == 255);
    CHECK(portUpdateNoticeAlpha(PORT_UPDATE_NOTICE_FRAMES - 40) == 255);
}

static void testFadesInAndOut(void)
{
    int frame;

    CHECK(portUpdateNoticeAlpha(10) > 0 && portUpdateNoticeAlpha(10) < 255);
    CHECK(portUpdateNoticeAlpha(700) > 0 && portUpdateNoticeAlpha(700) < 255);
    for (frame = 0; frame < 20; frame++) {
        CHECK(portUpdateNoticeAlpha(frame) < portUpdateNoticeAlpha(frame + 1));
    }
    for (frame = PORT_UPDATE_NOTICE_FRAMES - 40; frame < PORT_UPDATE_NOTICE_FRAMES; frame++) {
        CHECK(portUpdateNoticeAlpha(frame) > portUpdateNoticeAlpha(frame + 1));
    }
}

/* Where a pop-up is after COUNT drawn frames of TICKS each. */
static float timeAfter(int count, float ticks)
{
    float at = 0.0f;

    while (count-- > 0) {
        at = portUpdateNoticeAdvance(at, ticks);
    }
    return at;
}

static void testAsLongAtAnyFrameRate(void)
{
    /* A second at 120, 60 and 30 frames a second. */
    CHECK(timeAfter(120, 0.5f) == 60.0f);
    CHECK(timeAfter(60, 1.0f) == 60.0f);
    CHECK(timeAfter(30, 2.0f) == 60.0f);
}

static void testOverAfterItsTimeAtAnyFrameRate(void)
{
    CHECK(timeAfter(2 * PORT_UPDATE_NOTICE_FRAMES - 1, 0.5f) >= 0.0f);
    CHECK(timeAfter(2 * PORT_UPDATE_NOTICE_FRAMES, 0.5f) < 0.0f);
    CHECK(timeAfter(PORT_UPDATE_NOTICE_FRAMES - 1, 1.0f) >= 0.0f);
    CHECK(timeAfter(PORT_UPDATE_NOTICE_FRAMES, 1.0f) < 0.0f);
}

static void testWaitsWhileTheGamesTimeStandsStill(void)
{
    CHECK(portUpdateNoticeAdvance(100.0f, 0.0f) == 100.0f);
}

static void testTheOldCopyOnAMountedVolumeStays(void)
{
    CHECK(portUpdateNoticeOldDeletable("/Volumes/Iron Sights/Iron Sights.app") == 0);
    CHECK(portUpdateNoticeOldDeletable("/Users/x/Downloads/Iron Sights.app") == 1);
    CHECK(portUpdateNoticeOldDeletable("/Users/x/Volumes/Iron Sights.app") == 1);
    CHECK(portUpdateNoticeOldDeletable("") == 0);
}

/* macOS runs a download opened from its disk image from such a path, and the
 * original's own cannot be learned from it. */
static void testATranslocatedCopysOriginalIsNotKnown(void)
{
    // Arrange
    const char *from = "/private/var/folders/xx/yyyy/T/AppTranslocation/0F1E/d/Iron Sights.app";

    // Act
    const int deletable = portUpdateNoticeOldDeletable(from);

    // Assert
    CHECK(deletable == 0);
}

static void testThePlaceInWords(void)
{
    CHECK(strcmp(portUpdateNoticePlace("/Applications"), "Applications") == 0);
    CHECK(strcmp(portUpdateNoticePlace("~/Applications"), "your Applications folder") == 0);
    CHECK(strcmp(portUpdateNoticePlace("first"), "first") == 0);
}

static void testTheHeading(void)
{
    CHECK(strcmp(portUpdateNoticeHeading(), "MOVED TO APPLICATIONS") == 0);
}

static int bodyIs(const char *place, int oldDeletable, const char *wanted)
{
    char body[256];

    portUpdateNoticeBody(body, sizeof(body), place, oldDeletable);
    return strcmp(body, wanted) == 0;
}

static void testTheBody(void)
{
    CHECK(bodyIs("Applications", 1, "Iron Sights now runs from Applications so it can update itself. The old copy "
                                    "can be deleted. To turn updates off: Iron Sights > System > Updates"));
    CHECK(bodyIs("Applications", 0, "Iron Sights now runs from Applications so it can update itself. To turn updates "
                                    "off: Iron Sights > System > Updates"));
    CHECK(bodyIs("your Applications folder", 1,
                 "Iron Sights now runs from your Applications folder so it can update itself. The old copy can be "
                 "deleted. To turn updates off: Iron Sights > System > Updates"));
}

static void testABodyWithNoRoomIsCut(void)
{
    char body[12];

    // Arrange
    memset(body, 'x', sizeof(body));

    // Act
    portUpdateNoticeBody(body, sizeof(body) - 1, "Applications", 1);

    // Assert: ten characters and the end, and nothing after it
    CHECK(strcmp(body, "Iron Sight") == 0);
    CHECK(body[sizeof(body) - 1] == 'x');
}

static int removedIs(const char *app, const char *wanted)
{
    char text[256];

    portUpdateNoticeRemoved(text, sizeof(text), app);
    return strcmp(text, wanted) == 0;
}

static void testTheRemovedAppsBoxNamesItsFolder(void)
{
    CHECK(removedIs("/Applications/Iron Sights.app",
                    "The update could not start, so Iron Sights was removed from Applications. Open your other copy "
                    "of the game to keep playing."));
    CHECK(removedIs("/Users/someone/Applications/Iron Sights.app",
                    "The update could not start, so Iron Sights was removed from Applications. Open your other copy "
                    "of the game to keep playing."));
    CHECK(removedIs("/work/run dir/places/first/Iron Sights.app",
                    "The update could not start, so Iron Sights was removed from first. Open your other copy of the "
                    "game to keep playing."));
}

static void testTheRemovedAppsBoxNamesTheDisksTop(void)
{
    CHECK(removedIs("/Iron Sights.app", "The update could not start, so Iron Sights was removed from /. Open your "
                                        "other copy of the game to keep playing."));
}

static int oneEach(const char *line)
{
    return (int) strlen(line);
}

static void testLinesBreakAtSpaces(void)
{
    char text[] = "one two three four";
    const char *lines[5];

    CHECK(portUpdateNoticeWrap(text, 9, oneEach, lines, 5) == 3);
    CHECK(strcmp(lines[0], "one two") == 0 && strcmp(lines[1], "three") == 0 && strcmp(lines[2], "four") == 0);
}

static void testAWordWiderThanTheLineHasItsOwn(void)
{
    char text[] = "a wideword b";
    const char *lines[5];

    CHECK(portUpdateNoticeWrap(text, 4, oneEach, lines, 5) == 3);
    CHECK(strcmp(lines[1], "wideword") == 0);
}

static void testTheLastLineTakesTheRest(void)
{
    char text[] = "one two three four";
    const char *lines[2];

    CHECK(portUpdateNoticeWrap(text, 7, oneEach, lines, 2) == 2);
    CHECK(strcmp(lines[1], "three four") == 0);
}

static void testNoTextHasNoLines(void)
{
    char text[] = "";
    const char *lines[2];

    CHECK(portUpdateNoticeWrap(text, 7, oneEach, lines, 2) == 0);
}

void runNoticeTests(void)
{
    testOwedAtTheMovedAppsFirstStart();
    testOwedAgainForAnotherPlace();
    testNotOwedForAPlaceAlreadyToldOf();
    testNotOwedInTheOldCopy();
    testNotOwedWithoutAMove();
    testNothingShowsOutsideItsTime();
    testWholeBetweenItsFades();
    testFadesInAndOut();
    testAsLongAtAnyFrameRate();
    testOverAfterItsTimeAtAnyFrameRate();
    testWaitsWhileTheGamesTimeStandsStill();
    testTheOldCopyOnAMountedVolumeStays();
    testATranslocatedCopysOriginalIsNotKnown();
    testThePlaceInWords();
    testTheHeading();
    testTheBody();
    testABodyWithNoRoomIsCut();
    testTheRemovedAppsBoxNamesItsFolder();
    testTheRemovedAppsBoxNamesTheDisksTop();
    testLinesBreakAtSpaces();
    testAWordWiderThanTheLineHasItsOwn();
    testTheLastLineTakesTheRest();
    testNoTextHasNoLines();
}
