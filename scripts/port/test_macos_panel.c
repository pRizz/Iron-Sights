/* The save backup's file panels on macOS (port/src/port_macos_panel.c,
 * MAC-003 Task 7), as far as a test may go: a panel is on the screen
 * whatever hides a window, so nothing here opens one. What is tested is
 * the rule for the panel's answer, the reading of the test hook's variable,
 * and that every message the panel code sends exists in AppKit with the
 * argument and return types the C calls were written for: the check an
 * Objective-C compiler would have made; the system fullscreen toggle's
 * (Task 10) is checked apart, so a system without it keeps its panels.
 * scripts/port/test_macos_host.sh builds and runs this. */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_panel: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

#define RESPONSE_OK 1L
#define RESPONSE_CANCEL 0L
#define UNTOUCHED "untouched"

static void exportAndImportAreTheProbesKinds(void)
{
    puts("export and import are the probe's kinds");
    /* Act and assert */
    CHECK(portMacSaveTransferProbeKind("export") == 1);
    CHECK(portMacSaveTransferProbeKind("import") == 0);
}

static void anyOtherProbeValueIsNoProbe(void)
{
    puts("any other probe value is no probe");
    /* Act and assert: unset, empty, another case, a longer word, a number. */
    CHECK(portMacSaveTransferProbeKind(NULL) == -1);
    CHECK(portMacSaveTransferProbeKind("") == -1);
    CHECK(portMacSaveTransferProbeKind("Export") == -1);
    CHECK(portMacSaveTransferProbeKind("exports") == -1);
    CHECK(portMacSaveTransferProbeKind("1") == -1);
}

static void aCancelledPanelGivesNoPath(void)
{
    char out[32] = UNTOUCHED;

    puts("a cancelled panel gives no path");
    /* Act */
    CHECK(portMacPanelResult(RESPONSE_CANCEL, "/a folder/saves.json", out, sizeof(out)) == 0);
    /* Assert */
    CHECK(strcmp(out, UNTOUCHED) == 0);
}

static void aChosenPathThatFitsIsCopied(void)
{
    static const char path[] = "/a folder/s\xc3\xa9/saves.json";
    char out[sizeof(path)] = "";

    puts("a chosen path that fits is copied");
    /* Act: the buffer holds the path and its NUL exactly. */
    CHECK(portMacPanelResult(RESPONSE_OK, path, out, sizeof(out)) == 1);
    /* Assert */
    CHECK(strcmp(out, path) == 0);
}

static void aChosenPathTooLongIsRefused(void)
{
    static const char path[] = "/a folder/saves.json";
    char out[sizeof(path)] = UNTOUCHED;

    puts("a chosen path too long for the buffer is refused");
    /* Act: one byte short of the path and its NUL. */
    CHECK(portMacPanelResult(RESPONSE_OK, path, out, sizeof(path) - 1) == -1);
    CHECK(portMacPanelResult(RESPONSE_OK, path, out, 0) == -1);
    /* Assert */
    CHECK(strcmp(out, UNTOUCHED) == 0);
}

static void anOkWithoutAPathIsRefused(void)
{
    char out[32] = UNTOUCHED;

    puts("an OK without a path is refused");
    /* Act */
    CHECK(portMacPanelResult(RESPONSE_OK, NULL, out, sizeof(out)) == -1);
    CHECK(portMacPanelResult(RESPONSE_OK, "", out, sizeof(out)) == -1);
    /* Assert */
    CHECK(strcmp(out, UNTOUCHED) == 0);
}

static void eachEndingOfAPanelHasItsOwnWords(void)
{
    static const char path[] = "/a folder/saves.json";

    puts("each ending of a panel has its own words in the log");
    /* Act and assert: the two refused answers are told apart by the path. */
    CHECK(strcmp(portMacPanelResultText(1, path), "a file chosen") == 0);
    CHECK(strcmp(portMacPanelResultText(0, NULL), "cancelled") == 0);
    CHECK(strcmp(portMacPanelResultText(-1, NULL), "OK without a file") == 0);
    CHECK(strcmp(portMacPanelResultText(-1, ""), "OK without a file") == 0);
    CHECK(strcmp(portMacPanelResultText(-1, path), "the chosen file's path is too long for the game") == 0);
}

static void aProgramWithoutAppKitHasNoPanel(void)
{
    const char *className = NULL;
    const char *selector = NULL;

    puts("a program without AppKit has no panel");
    /* Act: this program links libobjc and CoreGraphics only. */
    CHECK(portMacPanelMissing(&className, &selector) > 0);
    /* Assert: the first message, the save panel's own making, is named. */
    CHECK(className != NULL && strcmp(className, "NSSavePanel") == 0);
    CHECK(selector != NULL && strcmp(selector, "savePanel") == 0);
    CHECK(portMacPanelMissing(NULL, NULL) > 0);
}

static void everyMessageThePanelSendsIsInAppKit(void)
{
    const char *className = "none";
    const char *selector = "none";
    int missing;

    puts("every message the panel sends is in AppKit");
    /* Arrange: the game has AppKit through SDL2; loading it here opens no
     * window and makes no app of this program. */
    CHECK(dlopen("/System/Library/Frameworks/AppKit.framework/AppKit", RTLD_LAZY) != NULL);
    /* Act */
    missing = portMacPanelMissing(&className, &selector);
    /* Assert */
    if (missing != 0)
    {
        fprintf(stderr, "test_macos_panel: %d missing, first [%s %s]\n", missing, className, selector);
    }
    CHECK(missing == 0);
    CHECK(strcmp(className, "none") == 0 && strcmp(selector, "none") == 0);
}

/* stderr's text while call runs, in out (cut to size) */
static void stderrOf(void (*call)(void), char *out, size_t size)
{
    FILE *capture = tmpfile();
    int saved;
    size_t got;

    CHECK(capture != NULL);
    fflush(stderr);
    saved = dup(fileno(stderr));
    CHECK(saved >= 0 && dup2(fileno(capture), fileno(stderr)) >= 0);
    call();
    fflush(stderr);
    CHECK(dup2(saved, fileno(stderr)) >= 0);
    close(saved);
    rewind(capture);
    got = fread(out, 1, size - 1, capture);
    out[got] = '\0';
    fclose(capture);
}

static int s_ToggleResult = -1;

static void toggleNoWindow(void)
{
    s_ToggleResult = portMacWindowToggleFullScreen(NULL);
}

static void aMissingWindowIsLeftAlone(void)
{
    char said[512];

    puts("the system's fullscreen toggle leaves a missing window alone, its message being in AppKit");
    /* Act */
    stderrOf(toggleNoWindow, said, sizeof(said));
    /* Assert: nothing sent, and the refusal is the window's, which is
     * checked after the message's types (AppKit is loaded by now). */
    CHECK(s_ToggleResult == 0);
    CHECK(strstr(said, "ge: mac window: the system's fullscreen toggle not sent: no window\n") != NULL);
}

int main(void)
{
    exportAndImportAreTheProbesKinds();
    anyOtherProbeValueIsNoProbe();
    aCancelledPanelGivesNoPath();
    aChosenPathThatFitsIsCopied();
    aChosenPathTooLongIsRefused();
    anOkWithoutAPathIsRefused();
    eachEndingOfAPanelHasItsOwnWords();
    aProgramWithoutAppKitHasNoPanel();
    everyMessageThePanelSendsIsInAppKit();
    aMissingWindowIsLeftAlone();
    return 0;
}
