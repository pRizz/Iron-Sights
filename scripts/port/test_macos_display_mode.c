/* Whether the exit saves the Display Mode (port/src/port_macos.c,
 * portMacFullscreenFollowed, portMacDisplayModeChanged and
 * portMacExitSavesDisplayMode, MAC-003 Task 10): only a mode the system's
 * fullscreen follow set last is kept across a quit; Option-Return, the
 * Display Mode row and the console are saved by the next ordinary save, as
 * on Windows and Linux; windowed is never written over a chosen exclusive;
 * and an ordinary save that writes the mode (portMacIniDisplayModeWritten)
 * is what the exit compares with afterwards.
 * No window: this is the rule video.c and gfx_sdl2.cpp call.
 * scripts/port/test_macos_host.sh builds and runs this. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_display_mode: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

/* Each test starts disarmed: a change with no follow before it. */
static void startDisarmed(void)
{
    portMacDisplayModeChanged();
}

static void nothingIsSavedWithoutTheFollow(void)
{
    puts("a mode changed by Option-Return, the row or the console is not saved at exit");
    /* Arrange */
    startDisarmed();
    /* Act */
    portMacDisplayModeChanged();
    /* Assert */
    CHECK(portMacExitSavesDisplayMode(1, 0, 0) == 0);
    CHECK(portMacExitSavesDisplayMode(1, 0, 1) == 0);
}

static void theFollowsChangeIsSaved(void)
{
    puts("a mode the system's fullscreen follow set is saved at exit");
    /* Arrange */
    startDisarmed();
    /* Act */
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Assert: into the system's fullscreen, and out of it again */
    CHECK(portMacExitSavesDisplayMode(1, 0, 0) == 1);
    CHECK(portMacExitSavesDisplayMode(1, 0, 1) == 1);
}

static void aLaterChangeDisarms(void)
{
    puts("a change after the follow's, by any other way, disarms the exit save");
    /* Arrange */
    startDisarmed();
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Act */
    portMacDisplayModeChanged();
    /* Assert */
    CHECK(portMacExitSavesDisplayMode(1, 0, 1) == 0);
}

static void theHookAloneArmsNothing(void)
{
    puts("the hook arms only the change right after it");
    /* Arrange */
    startDisarmed();
    /* Act: the hook, then no change it announced */
    portMacFullscreenFollowed();
    /* Assert */
    CHECK(portMacExitSavesDisplayMode(1, 0, 0) == 0);
}

static void anUnchangedModeIsNotWritten(void)
{
    puts("a mode the ini already holds is not written again");
    /* Arrange */
    startDisarmed();
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Act and assert */
    CHECK(portMacExitSavesDisplayMode(0, 0, 0) == 0);
}

static void windowedNeverReplacesExclusive(void)
{
    puts("windowed is never written over a chosen exclusive");
    /* Arrange */
    startDisarmed();
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Act and assert */
    CHECK(portMacExitSavesDisplayMode(1, 1, 1) == 0);
    CHECK(portMacExitSavesDisplayMode(1, 1, 0) == 1);
}

static void anOrdinarySaveOfTheModeIsSeen(void)
{
    puts("an ordinary [display] save that writes fullscreen= is seen, with its value");
    /* Arrange */
    const char *const keys[] = { "msaa", "fullscreen" };
    const char *const vals[] = { "4", "exclusive" };
    /* Act */
    const char *maybeWritten = portMacIniDisplayModeWritten("[display]", keys, vals, 2);
    /* Assert */
    CHECK(maybeWritten != NULL && strcmp(maybeWritten, "exclusive") == 0);
}

static void aDisplaySaveWithoutTheModeIsNotSeen(void)
{
    puts("a [display] save without fullscreen= leaves the saved mode alone");
    /* Arrange */
    const char *const keys[] = { "msaa" };
    const char *const vals[] = { "4" };
    /* Act and assert */
    CHECK(portMacIniDisplayModeWritten("[display]", keys, vals, 1) == NULL);
}

static void anotherSectionsKeyIsNotSeen(void)
{
    puts("a key named fullscreen in another section is not the Display Mode");
    /* Arrange */
    const char *const keys[] = { "fullscreen" };
    const char *const vals[] = { "windowed" };
    /* Act and assert */
    CHECK(portMacIniDisplayModeWritten("[input]", keys, vals, 1) == NULL);
}

/* A stand-in for video.c's s_MacSavedFullscreen, which this file cannot
 * compile: the Display Mode the ini holds, as video.c's VIDEO_FS_* values,
 * and what its hook in portIniWriteStrs does with an ordinary save. */
enum { MODE_WINDOWED, MODE_BORDERLESS, MODE_EXCLUSIVE };

static int modeOf(const char *value)
{
    return strcmp(value, "windowed") == 0 ? MODE_WINDOWED
         : strcmp(value, "exclusive") == 0 ? MODE_EXCLUSIVE : MODE_BORDERLESS;
}

static int savedAfterOrdinarySave(int saved, const char *value)
{
    const char *const keys[] = { "fullscreen" };
    const char *const vals[] = { value };
    const char *maybeWritten = portMacIniDisplayModeWritten("[display]", keys, vals, 1);

    return maybeWritten != NULL ? modeOf(maybeWritten) : saved;
}

static int exitSaves(int saved, int now)
{
    return portMacExitSavesDisplayMode(now != saved, saved == MODE_EXCLUSIVE, now == MODE_WINDOWED);
}

static void windowedAfterAnOrdinarySaveOfFullscreenIsSaved(void)
{
    puts("green button in, a display option saved, green button out: windowed is saved at exit");
    /* Arrange: started windowed, the green button in, and an option saved */
    int saved = MODE_WINDOWED;
    startDisarmed();
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    saved = savedAfterOrdinarySave(saved, "fullscreen");
    /* Act: the green button out */
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Assert */
    CHECK(exitSaves(saved, MODE_WINDOWED) == 1);
}

static void borderlessSavedOverExclusiveIsNoLongerGuarded(void)
{
    puts("Exclusive in the ini, the row set to Borderless, green button out: windowed is saved at exit");
    /* Arrange: the row's change, saved by the ordinary save */
    int saved = MODE_EXCLUSIVE;
    startDisarmed();
    portMacDisplayModeChanged();
    saved = savedAfterOrdinarySave(saved, "fullscreen");
    /* Act: the green button out */
    portMacFullscreenFollowed();
    portMacDisplayModeChanged();
    /* Assert */
    CHECK(exitSaves(saved, MODE_WINDOWED) == 1);
}

int main(void)
{
    nothingIsSavedWithoutTheFollow();
    theFollowsChangeIsSaved();
    aLaterChangeDisarms();
    theHookAloneArmsNothing();
    anUnchangedModeIsNotWritten();
    windowedNeverReplacesExclusive();
    anOrdinarySaveOfTheModeIsSeen();
    aDisplaySaveWithoutTheModeIsNotSeen();
    anotherSectionsKeyIsNotSeen();
    windowedAfterAnOrdinarySaveOfFullscreenIsSaved();
    borderlessSavedOverExclusiveIsNoLongerGuarded();
    return 0;
}
