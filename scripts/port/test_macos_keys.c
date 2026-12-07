/* The Option and Command keys' names on a Mac (MAC-003 Task 10): the six
 * SDL gives their places on Windows and Linux, and the four the Mac's SDL
 * gives them once its video has started, which it does not read before,
 * when the game reads its binds. Since FORK-122 the names are in the table
 * every build reads (port/src/port_key_names.c, portKeyName), which
 * test_key_names.sh tests on every host; this keeps the Mac's own check of
 * them. The numbers are SDL's scancodes (USB usage IDs); video.c asserts
 * that SDL agrees. scripts/port/test_macos_host.sh builds and runs this. */
#include <stdio.h>
#include <stdlib.h>

#include "port_key_names.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_keys: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define LEFT_ALT 226
#define LEFT_GUI 227
#define RIGHT_ALT 230
#define RIGHT_GUI 231

static void altIsOption(void)
{
    puts("Left Alt and Right Alt are the Option keys");
    /* Act and assert */
    CHECK(portKeyName("Left Alt") == LEFT_ALT);
    CHECK(portKeyName("Right Alt") == RIGHT_ALT);
}

static void guiIsCommand(void)
{
    puts("Left GUI and Right GUI (Linux) are the Command keys");
    /* Act and assert */
    CHECK(portKeyName("Left GUI") == LEFT_GUI);
    CHECK(portKeyName("Right GUI") == RIGHT_GUI);
}

static void windowsIsCommand(void)
{
    puts("Left Windows and Right Windows (Windows) are the Command keys");
    /* Act and assert */
    CHECK(portKeyName("Left Windows") == LEFT_GUI);
    CHECK(portKeyName("Right Windows") == RIGHT_GUI);
}

static void theMacsOwnNamesAreRead(void)
{
    puts("Left Option, Right Option, Left Command and Right Command (a Mac's own) are read");
    /* Act and assert: what the game writes once SDL's video has started,
     * read back before it has. */
    CHECK(portKeyName("Left Option") == LEFT_ALT);
    CHECK(portKeyName("Right Option") == RIGHT_ALT);
    CHECK(portKeyName("Left Command") == LEFT_GUI);
    CHECK(portKeyName("Right Command") == RIGHT_GUI);
}

static void caseIsIgnored(void)
{
    puts("a name is read in any case, as the bind reader reads SDL's");
    /* Act and assert */
    CHECK(portKeyName("left windows") == LEFT_GUI);
    CHECK(portKeyName("RIGHT ALT") == RIGHT_ALT);
}

static void otherNamesAreNotRead(void)
{
    puts("any other name, a part of one and NULL give 0");
    /* Act and assert */
    CHECK(portKeyName("Left Ctrl") == 0);
    CHECK(portKeyName("Left Meta") == 0);
    CHECK(portKeyName("Left") == 0);
    CHECK(portKeyName("Left Alt ") == 0);
    CHECK(portKeyName("") == 0);
    CHECK(portKeyName(NULL) == 0);
}

int main(void)
{
    altIsOption();
    guiIsCommand();
    windowsIsCommand();
    theMacsOwnNamesAreRead();
    caseIsIgnored();
    otherNamesAreNotRead();
    return 0;
}
