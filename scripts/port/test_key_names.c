/* Windows' names for the Application and Windows keys
 * (port/src/port_key_names.c, portWindowsKeyName, FORK-122): the three
 * SDL gives them on Windows once its video has started, which is when the
 * game writes a bind, and the three it gives them before, which is when the
 * game reads its binds. The numbers are SDL's scancodes (USB usage IDs);
 * video.c asserts that SDL agrees. scripts/port/test_key_names.sh builds and
 * runs this. */
#include <stdio.h>
#include <stdlib.h>

#include "port_key_names.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_key_names: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define APPLICATION 101
#define LEFT_GUI 227
#define RIGHT_GUI 231

static void namesWrittenAfterVideoAreRead(void)
{
    /* Act and assert */
    CHECK(portWindowsKeyName("Menu") == APPLICATION);
    CHECK(portWindowsKeyName("Left Windows") == LEFT_GUI);
    CHECK(portWindowsKeyName("Right Windows") == RIGHT_GUI);
}

static void namesFromBeforeVideoAreRead(void)
{
    /* Act and assert */
    CHECK(portWindowsKeyName("Application") == APPLICATION);
    CHECK(portWindowsKeyName("Left GUI") == LEFT_GUI);
    CHECK(portWindowsKeyName("Right GUI") == RIGHT_GUI);
}

static void caseDoesNotMatter(void)
{
    /* Act and assert */
    CHECK(portWindowsKeyName("menu") == APPLICATION);
    CHECK(portWindowsKeyName("LEFT WINDOWS") == LEFT_GUI);
    CHECK(portWindowsKeyName("right gui") == RIGHT_GUI);
}

static void otherNamesAreLeftToSdl(void)
{
    /* Act and assert */
    CHECK(portWindowsKeyName("Left Alt") == 0);
    CHECK(portWindowsKeyName("Left Command") == 0);
    CHECK(portWindowsKeyName("Left") == 0);
    CHECK(portWindowsKeyName("Menu ") == 0);
    CHECK(portWindowsKeyName("Men") == 0);
    CHECK(portWindowsKeyName("") == 0);
    CHECK(portWindowsKeyName(NULL) == 0);
}

int main(void)
{
    namesWrittenAfterVideoAreRead();
    namesFromBeforeVideoAreRead();
    caseDoesNotMatter();
    otherNamesAreLeftToSdl();
    return 0;
}
