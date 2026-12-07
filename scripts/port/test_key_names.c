/* The key names SDL gives differently per platform, and differently once
 * its video has started (port/src/port_key_names.c, portKeyName, FORK-122):
 * a bind written on Windows, a Mac, Linux or in the browser reads as the
 * same physical key on each of the others, and on its own at the next
 * start. The numbers are SDL's scancodes (USB usage IDs); video.c asserts
 * that SDL agrees. The table has no SDL and nothing per platform in it, so
 * this harness tests on any host the code every build compiles;
 * test_start_input.sh runs the same files through video.c's own reader with
 * the host's SDL. scripts/port/test_key_names.sh builds and runs this. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
#define SDL_MENU 118 /* SDL's separate Menu key: Linux's KEY_MENU alone sends it */
#define LEFT_ALT 226
#define LEFT_GUI 227
#define RIGHT_ALT 230
#define RIGHT_GUI 231

/* ---- SDL 2 as its sources have it (2.30.11 and 2.32.10 alike) ------------
 *
 * SDL keeps one table of names (src/events/SDL_keyboard.c) and each video
 * driver renames keys in it when it starts (SDL_SetScancodeName). The game
 * writes a bind after that and reads its binds before, and the console's
 * `set` reads after. The rows are in scancode order, since
 * SDL_GetScancodeFromName returns the first name that matches. */
enum
{
    WINDOWS, /* SDL_windowskeyboard.c */
    MACOS,   /* SDL_cocoakeyboard.m */
    LINUX,   /* SDL_x11keyboard.c and SDL_waylandkeyboard.c */
    BROWSER, /* no driver of Emscripten's renames a key; nor do Linux's dummy and KMSDRM */
    PLATFORM_COUNT
};
#define MODEL_KEYS 6
static const int sModelKeys[MODEL_KEYS] = {APPLICATION, SDL_MENU, LEFT_ALT, LEFT_GUI, RIGHT_ALT, RIGHT_GUI};
static const char *const sBeforeVideo[MODEL_KEYS] = {"Application", "Menu",      "Left Alt",
                                                     "Left GUI",    "Right Alt", "Right GUI"};
static const char *const sAfterVideo[PLATFORM_COUNT][MODEL_KEYS] = {
    {"Menu", "Menu", "Left Alt", "Left Windows", "Right Alt", "Right Windows"},
    {"Application", "Menu", "Left Option", "Left Command", "Right Option", "Right Command"},
    {"Menu", "Menu", "Left Alt", "Left GUI", "Right Alt", "Right GUI"},
    {"Application", "Menu", "Left Alt", "Left GUI", "Right Alt", "Right GUI"},
};

static int sameIgnoringCase(const char *a, const char *b)
{
    for (; *a != '\0' && *b != '\0'; a++, b++)
    {
        char x = (*a >= 'A' && *a <= 'Z') ? (char) (*a - 'A' + 'a') : *a;
        char y = (*b >= 'A' && *b <= 'Z') ? (char) (*b - 'A' + 'a') : *b;

        if (x != y)
        {
            return 0;
        }
    }
    return *a == *b;
}

/* SDL_GetScancodeFromName over one state of the table. */
static int sdlReads(const char *const names[MODEL_KEYS], const char *name)
{
    int i;

    for (i = 0; i < MODEL_KEYS; i++)
    {
        if (sameIgnoringCase(name, names[i]))
        {
            return sModelKeys[i];
        }
    }
    return 0;
}

/* The game's read of one name on PLATFORM, as videoParseBindValue does it:
 * the shared table first, then SDL as it stands at that moment. */
static int gameReads(int platform, int videoStarted, const char *name)
{
    int key = portKeyName(name);

    return key != 0 ? key : sdlReads(videoStarted ? sAfterVideo[platform] : sBeforeVideo, name);
}

/* ---- bind files -----------------------------------------------------------
 *
 * The keys a file binds, and the [binds] lines of Data/Devices/kbm.gedevice
 * as PLATFORM's game writes them (videoBindToText: SDL's names once its
 * video has started, joined by commas): Alt or Option on `l`, Windows or
 * Command on `a` and the Application key on `b`. Windows ends a line with
 * a carriage return too. */
#define FILE_KEYS 5
#define FILE_SIZE 128
static const int sFileKeys[FILE_KEYS] = {LEFT_ALT, RIGHT_ALT, LEFT_GUI, RIGHT_GUI, APPLICATION};

static const char *writtenOn(int platform, char file[FILE_SIZE])
{
    const char *const *names = sAfterVideo[platform];
    const char *end = platform == WINDOWS ? "\r\n" : "\n";
    int length = snprintf(file, FILE_SIZE, "[binds]%sl=%s,%s%sa=%s,%s%sb=%s%s", end, names[2], names[4], end,
                          names[3], names[5], end, names[0], end);

    CHECK(length > 0 && length < FILE_SIZE);
    return file;
}

/* Reads every key name of FILE's bind lines on PLATFORM into KEYS, in the
 * file's order, and returns how many there were. */
static int readFile(const char *file, int platform, int videoStarted, int keys[FILE_KEYS])
{
    char text[FILE_SIZE];
    char *line;
    int count = 0;

    CHECK(strlen(file) < sizeof(text));
    strcpy(text, file);
    for (line = strtok(text, "\r\n"); line != NULL; line = strtok(NULL, "\r\n"))
    {
        char *name = strchr(line, '=');

        while (name != NULL)
        {
            char *end = strchr(++name, ',');
            char one[32];
            size_t length = end != NULL ? (size_t) (end - name) : strlen(name);

            CHECK(length < sizeof(one) && count < FILE_KEYS);
            memcpy(one, name, length);
            one[length] = '\0';
            keys[count++] = gameReads(platform, videoStarted, one);
            name = end;
        }
    }
    return count;
}

/* True when a file written on WRITER reads on READER as the five keys it
 * binds, both before SDL's video starts (the start of the game) and after
 * (the console's `set`). */
static int reads(int writer, int reader)
{
    char file[FILE_SIZE];
    int videoStarted;

    writtenOn(writer, file);
    for (videoStarted = 0; videoStarted <= 1; videoStarted++)
    {
        int keys[FILE_KEYS] = {0};

        if (readFile(file, reader, videoStarted, keys) != FILE_KEYS || memcmp(keys, sFileKeys, sizeof(sFileKeys)) != 0)
        {
            return 0;
        }
    }
    return 1;
}

static void aFileIsWrittenInThePlatformsNames(void)
{
    /* Arrange */
    char file[FILE_SIZE];

    /* Act and assert */
    CHECK(strcmp(writtenOn(WINDOWS, file),
                 "[binds]\r\nl=Left Alt,Right Alt\r\na=Left Windows,Right Windows\r\nb=Menu\r\n")
          == 0);
    CHECK(strcmp(writtenOn(MACOS, file),
                 "[binds]\nl=Left Option,Right Option\na=Left Command,Right Command\nb=Application\n")
          == 0);
    CHECK(strcmp(writtenOn(LINUX, file), "[binds]\nl=Left Alt,Right Alt\na=Left GUI,Right GUI\nb=Menu\n") == 0);
    CHECK(strcmp(writtenOn(BROWSER, file), "[binds]\nl=Left Alt,Right Alt\na=Left GUI,Right GUI\nb=Application\n")
          == 0);
}

static void aMacFileReadsOnWindows(void)
{
    /* Act and assert */
    CHECK(reads(MACOS, WINDOWS));
}

static void aMacFileReadsOnLinux(void)
{
    /* Act and assert */
    CHECK(reads(MACOS, LINUX));
}

static void aWindowsFileReadsOnAMac(void)
{
    /* Act and assert */
    CHECK(reads(WINDOWS, MACOS));
}

static void aWindowsFileReadsOnLinux(void)
{
    /* Act and assert */
    CHECK(reads(WINDOWS, LINUX));
}

static void aLinuxFileReadsOnWindows(void)
{
    /* Act and assert */
    CHECK(reads(LINUX, WINDOWS));
}

static void aLinuxFileReadsOnAMac(void)
{
    /* Act and assert */
    CHECK(reads(LINUX, MACOS));
}

static void theBrowserReadsEachAndEachReadsTheBrowsers(void)
{
    /* Act and assert */
    CHECK(reads(WINDOWS, BROWSER));
    CHECK(reads(MACOS, BROWSER));
    CHECK(reads(LINUX, BROWSER));
    CHECK(reads(BROWSER, WINDOWS));
    CHECK(reads(BROWSER, MACOS));
    CHECK(reads(BROWSER, LINUX));
}

static void eachPlatformReadsItsOwnFileAtTheNextStart(void)
{
    /* Act and assert */
    CHECK(reads(WINDOWS, WINDOWS));
    CHECK(reads(MACOS, MACOS));
    CHECK(reads(LINUX, LINUX));
    CHECK(reads(BROWSER, BROWSER));
}

static void everyNameOfTheTableIsItsKey(void)
{
    /* Act and assert */
    CHECK(portKeyName("Left Alt") == LEFT_ALT);
    CHECK(portKeyName("Left Option") == LEFT_ALT);
    CHECK(portKeyName("Right Alt") == RIGHT_ALT);
    CHECK(portKeyName("Right Option") == RIGHT_ALT);
    CHECK(portKeyName("Left GUI") == LEFT_GUI);
    CHECK(portKeyName("Left Windows") == LEFT_GUI);
    CHECK(portKeyName("Left Command") == LEFT_GUI);
    CHECK(portKeyName("Right GUI") == RIGHT_GUI);
    CHECK(portKeyName("Right Windows") == RIGHT_GUI);
    CHECK(portKeyName("Right Command") == RIGHT_GUI);
    CHECK(portKeyName("Application") == APPLICATION);
    CHECK(portKeyName("Menu") == APPLICATION);
}

static void aNameSdlKnowsKeepsItsKey(void)
{
    /* Arrange: every name SDL has for the six keys, on any platform, before
     * or after its video starts. */
    int platform;
    int i;

    for (i = 0; i < MODEL_KEYS; i++)
    {
        if (sModelKeys[i] == SDL_MENU)
        {
            continue; /* "Menu": the one name the table reads as another key */
        }
        /* Act and assert: the table gives the key SDL names so. */
        CHECK(portKeyName(sBeforeVideo[i]) == sModelKeys[i]);
        for (platform = 0; platform < PLATFORM_COUNT; platform++)
        {
            CHECK(portKeyName(sAfterVideo[platform][i]) == sModelKeys[i]);
        }
    }
}

static void caseDoesNotMatter(void)
{
    /* Act and assert */
    CHECK(portKeyName("menu") == APPLICATION);
    CHECK(portKeyName("LEFT WINDOWS") == LEFT_GUI);
    CHECK(portKeyName("right gui") == RIGHT_GUI);
    CHECK(portKeyName("left option") == LEFT_ALT);
    CHECK(portKeyName("RIGHT COMMAND") == RIGHT_GUI);
}

static void otherNamesAreLeftToSdl(void)
{
    /* Act and assert */
    CHECK(portKeyName("Left Ctrl") == 0);
    CHECK(portKeyName("Left Meta") == 0);
    CHECK(portKeyName("Left Shift") == 0);
    CHECK(portKeyName("Left") == 0);
    CHECK(portKeyName("Left Alt ") == 0);
    CHECK(portKeyName("Menu ") == 0);
    CHECK(portKeyName("Men") == 0);
    CHECK(portKeyName("") == 0);
    CHECK(portKeyName(NULL) == 0);
}

int main(void)
{
    aFileIsWrittenInThePlatformsNames();
    aMacFileReadsOnWindows();
    aMacFileReadsOnLinux();
    aWindowsFileReadsOnAMac();
    aWindowsFileReadsOnLinux();
    aLinuxFileReadsOnWindows();
    aLinuxFileReadsOnAMac();
    theBrowserReadsEachAndEachReadsTheBrowsers();
    eachPlatformReadsItsOwnFileAtTheNextStart();
    everyNameOfTheTableIsItsKey();
    aNameSdlKnowsKeepsItsKey();
    caseDoesNotMatter();
    otherNamesAreLeftToSdl();
    return 0;
}
