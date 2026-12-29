/* ROM-free native Start binding and legacy Return-only suppression regression,
 * and video_kbm.c's own read of the key names SDL gives differently per
 * platform (FORK-122), with this host's SDL3 before its video has started, as
 * at the start of the game. video_kbm.c holds the keyboard's bind tables and
 * their reader since upstream 1.1.0 broke video.c up (FORK-148); it is whole
 * only in a video build, so GE_VIDEO is defined here. What it calls and these
 * cases never reach is dropped by the link (harness_gc_flags).
 * test_start_input.sh links port/src/port_key_names.c. */
#include <assert.h>
#include <stdarg.h>
#define GE_VIDEO 1
#include "../../port/src/video_kbm.c"

void portConLogf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    abort(); /* A valid test binding must not log a parser error. */
}

void osSyncPrintf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    abort();
}

/* input_kbm.c's: the key that opens the console, which the reader refuses as
 * it does Escape. The default, the grave key. */
s32 portInputConsoleScancode(void)
{
    return (s32) SDL_SCANCODE_GRAVE;
}

static void returnStartsWatch(void)
{
    /* Arrange: the actual compiled desktop Start default, held across a poll. */
    bool keys[SDL_SCANCODE_COUNT] = {0};
    char binding[64];
    SDL_strlcpy(binding, sBindInfo[BIND_START].defkeys, sizeof(binding));
    iniParseKeys(BIND_START, binding);
    keys[SDL_SCANCODE_RETURN] = true;

    /* Act: use the same key lookup and tick marker as videoGetPad/joy.c. */
    sReturnStartPolled = videoCodeDown(sBindings[BIND_START][0], keys, 0);
    portReturnStartTickConsume();

    /* Assert: Return produces Start and cannot be suppressed at either watch hook. */
    assert(sReturnStartTick == 1);
    assert(portReturnStartThisTick() == 0);
    portReturnStartTickConsume();
    assert(sReturnStartTick == 0 && portReturnStartThisTick() == 0);
}

static void explicitBindingWins(void)
{
    /* Arrange: the player deliberately replaced Return with Space. */
    bool keys[SDL_SCANCODE_COUNT] = {0};
    char binding[] = "Space";
    iniParseKeys(BIND_START, binding);
    keys[SDL_SCANCODE_RETURN] = true;

    /* Act/Assert: respecting that binding must not create a fixed Return shortcut. */
    assert(!videoCodeDown(sBindings[BIND_START][0], keys, 0));
    keys[SDL_SCANCODE_SPACE] = true;
    assert(videoCodeDown(sBindings[BIND_START][0], keys, 0));
    SDL_memset(keys, 0, sizeof(keys));
    assert(!videoCodeDown(sBindings[BIND_START][0], keys, 0));
}

/* Reads VALUE, the right-hand side of a bind line, with video_kbm.c's reader
 * and expects the four keys given (0 for an unused place). An unread name
 * is logged, which stops this driver (portConLogf above). */
static void expectKeys(const char *value, int k0, int k1, int k2, int k3)
{
    SDL_Scancode keys[BIND_MAX_KEYS];
    char work[128];

    SDL_strlcpy(work, value, sizeof(work));
    assert(videoParseBindValue(work, keys, "l") == 0);
    assert((int) keys[0] == k0 && (int) keys[1] == k1 && (int) keys[2] == k2 && (int) keys[3] == k3);
}

static void aBindWrittenOnWindowsIsRead(void)
{
    /* Act and assert: the names Windows' SDL gives once its video has started. */
    expectKeys("Left Alt,Right Alt,Left Windows,Right Windows", SDL_SCANCODE_LALT, SDL_SCANCODE_RALT,
               SDL_SCANCODE_LGUI, SDL_SCANCODE_RGUI);
    expectKeys("Menu", SDL_SCANCODE_APPLICATION, 0, 0, 0);
}

static void aBindWrittenOnAMacIsRead(void)
{
    /* Act and assert: the names a Mac's SDL gives once its video has started. */
    expectKeys("Left Option,Right Option,Left Command,Right Command", SDL_SCANCODE_LALT, SDL_SCANCODE_RALT,
               SDL_SCANCODE_LGUI, SDL_SCANCODE_RGUI);
    expectKeys("Application", SDL_SCANCODE_APPLICATION, 0, 0, 0);
}

static void aBindWrittenOnLinuxIsRead(void)
{
    /* Act and assert: the names SDL gives under X11 and Wayland once its
     * video has started. */
    expectKeys("Left Alt,Right Alt,Left GUI,Right GUI", SDL_SCANCODE_LALT, SDL_SCANCODE_RALT, SDL_SCANCODE_LGUI,
               SDL_SCANCODE_RGUI);
    expectKeys("Menu", SDL_SCANCODE_APPLICATION, 0, 0, 0);
}

static void everyNameSdlKnowsKeepsItsKey(void)
{
    /* Arrange: every key SDL names, but the two it names with the list's
     * comma, the two fixed keys the reader refuses, and SDL's separate Menu
     * key, whose name the reader gives to the Application key. */
    int code;
    int checked = 0;

    for (code = 1; code < SDL_SCANCODE_COUNT; code++)
    {
        const char *name = SDL_GetScancodeName((SDL_Scancode) code);

        if (name[0] == '\0' || SDL_strchr(name, ',') != NULL || code == SDL_SCANCODE_ESCAPE
            || code == SDL_SCANCODE_GRAVE || code == SDL_SCANCODE_MENU)
        {
            continue;
        }
        /* Act and assert: the reader gives the key SDL gives (the first of
         * two for "Return", SDL's name for scancodes 40 and 158). */
        expectKeys(name, (int) SDL_GetScancodeFromName(name), 0, 0, 0);
        checked++;
    }
    assert(checked > 200);
}

int main(void)
{
    returnStartsWatch();
    explicitBindingWins();
    aBindWrittenOnWindowsIsRead();
    aBindWrittenOnAMacIsRead();
    aBindWrittenOnLinuxIsRead();
    everyNameSdlKnowsKeepsItsKey();
    puts("Native Start checks passed: Return watch eligibility, tick reset, explicit rebind and blanked input; key names\n"
         "written on Windows, a Mac and Linux read as the same keys, and every name SDL knows keeps its key.");
    return 0;
}
