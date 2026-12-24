/* ROM-free checks of the on-screen keyboard's real-keyboard rules (FORK-142):
 * when an opening keyboard starts with typing on, what a paste types, and
 * video.c's own paste into the queue the keyboard reads. The paste cases run
 * on SDL's dummy video driver, whose clipboard is SDL's own memory, so the
 * clipboard of whoever runs this is never read or written. */
#include <assert.h>
#include <stdarg.h>
#include <string.h>
#include "../../port/src/video.c"
#include "../../port/include/port_osk_typing.h"

#define PORTTEXT_ACCEPT 2 /* as front.c and gfx_sdl2.cpp have it */

void portConLogf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    abort(); /* nothing here may log an error */
}

void osSyncPrintf(const char *format, ...)
{
    va_list args;
    va_start(args, format);
    vfprintf(stderr, format, args);
    va_end(args);
    abort();
}

static s32 sConsoleOpen; /* the tilde console, which takes the keys while it is open */

s32 portConIsOpen(void)
{
    return sConsoleOpen;
}

/* ---- when typing starts ---- */

static void aKeyOrMousePressStartsTyping(void)
{
    assert(portOskTypesAtOpen(PORT_PROMPT_INPUT_KBM, 0) == 1);
}

static void aControllerKeepsTheGrid(void)
{
    assert(portOskTypesAtOpen(PORT_PROMPT_INPUT_PAD, 0) == 0);
}

static void aTouchTapKeepsTheGrid(void)
{
    assert(portOskTypesAtOpen(PORT_PROMPT_INPUT_KBM, 1) == 0);
}

static void noInputYetKeepsTheGrid(void)
{
    assert(portOskTypesAtOpen(PORT_PROMPT_INPUT_NONE, 0) == 0);
}

/* ---- what a paste types ---- */

static void expectFilter(const char *clip, int size, const char *want)
{
    char out[64];
    int n;

    memset(out, '!', sizeof(out));
    n = portOskPasteFilter(clip, out, size);
    assert(strcmp(out, want) == 0);
    assert(n == (int) strlen(want));
}

static void aPasteKeepsPrintableAscii(void)
{
    expectFilter("p4ss w0rd!~", 64, "p4ss w0rd!~");
}

static void aPasteStopsAtALineBreak(void)
{
    expectFilter("secret\nsecond line", 64, "secret");
    expectFilter("secret\r\n", 64, "secret");
}

static void aPasteDropsWhatTheFontsCannotDraw(void)
{
    expectFilter("a\tb\x7f" "c\xc3\xa9" "d", 64, "abcd");
}

static void aPasteFitsItsField(void)
{
    expectFilter("abcdefgh", 4, "abc");
}

static void anEmptyOrMissingClipboardPastesNothing(void)
{
    expectFilter("", 64, "");
    expectFilter(NULL, 64, "");
}

/* ---- video.c: the paste reaches the keyboard's queue ---- */

/* everything queued, in order: characters as themselves, a key as '<' + its number */
static void drain(char *out, int size)
{
    int n = 0;

    for (;;)
    {
        char c = 0;
        s32 key = 0;

        portTextInputPoll(&c, &key);
        if (c == 0 && key == 0)
        {
            break;
        }
        assert(n < size - 2);
        if (c != 0)
        {
            out[n++] = c;
        }
        else
        {
            out[n++] = '<';
            out[n++] = (char) ('0' + key);
        }
    }
    out[n] = '\0';
}

static void startTyping(void)
{
    portTextInputStart();
    s_TextStartAny = 0; /* no key of this test's is held from before */
}

static void aPasteIsTypedInOrder(void)
{
    /* Arrange */
    char got[200];
    assert(SDL_SetClipboardText("Tr0ub4dor & 3\nnot this line") == 0);
    startTyping();

    /* Act */
    portTextInputPaste();
    portTextInputPushKey(PORTTEXT_ACCEPT);
    drain(got, sizeof(got));

    /* Assert: the first line, then the Return pressed after it */
    assert(strcmp(got, "Tr0ub4dor & 3<2") == 0);
    portTextInputStop();
}

static void aPasteAsLongAsALoginFieldIsWhole(void)
{
    /* Arrange: 127 characters, the longest field the keyboard has */
    char clip[128], got[200];
    memset(clip, 'x', sizeof(clip) - 1);
    clip[sizeof(clip) - 1] = '\0';
    assert(SDL_SetClipboardText(clip) == 0);
    startTyping();

    /* Act */
    portTextInputPaste();
    drain(got, sizeof(got));

    /* Assert */
    assert(strcmp(got, clip) == 0);
    portTextInputStop();
}

static void aPasteWhileNotTypingIsNothing(void)
{
    /* Arrange */
    char got[200];
    assert(SDL_SetClipboardText("stray") == 0);
    portTextInputStop();

    /* Act */
    portTextInputPaste();
    startTyping();
    drain(got, sizeof(got));

    /* Assert */
    assert(got[0] == '\0');
    portTextInputStop();
}

static void aPasteIntoTheOpenConsoleIsNotTheKeyboards(void)
{
    /* Arrange */
    char got[200];
    assert(SDL_SetClipboardText("stray") == 0);
    startTyping();
    sConsoleOpen = 1;

    /* Act */
    portTextInputPaste();
    sConsoleOpen = 0;
    drain(got, sizeof(got));

    /* Assert */
    assert(got[0] == '\0');
    portTextInputStop();
}

static void stoppingWipesWhatWasQueued(void)
{
    /* Arrange: a paste nobody read */
    size_t i;
    assert(SDL_SetClipboardText("secret") == 0);
    startTyping();
    portTextInputPaste();

    /* Act */
    portTextInputStop();

    /* Assert: no character of it is left in the queue's memory */
    for (i = 0; i < sizeof(s_TextQueue) / sizeof(s_TextQueue[0]); i++)
    {
        assert(s_TextQueue[i] == 0);
    }
}

int main(void)
{
    aKeyOrMousePressStartsTyping();
    aControllerKeepsTheGrid();
    aTouchTapKeepsTheGrid();
    noInputYetKeepsTheGrid();
    aPasteKeepsPrintableAscii();
    aPasteStopsAtALineBreak();
    aPasteDropsWhatTheFontsCannotDraw();
    aPasteFitsItsField();
    anEmptyOrMissingClipboardPastesNothing();

    /* the dummy driver: SDL keeps the clipboard itself, nothing of the host's */
    assert(SDL_setenv("SDL_VIDEODRIVER", "dummy", 1) == 0);
    assert(SDL_InitSubSystem(SDL_INIT_VIDEO) == 0);
    assert(strcmp(SDL_GetCurrentVideoDriver(), "dummy") == 0);
    aPasteIsTypedInOrder();
    aPasteAsLongAsALoginFieldIsWhole();
    aPasteWhileNotTypingIsNothing();
    aPasteIntoTheOpenConsoleIsNotTheKeyboards();
    stoppingWipesWhatWasQueued();
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return 0;
}
