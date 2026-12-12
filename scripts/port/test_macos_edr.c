/* HDR Output's calls to AppKit on macOS (port/src/port_macos_edr.c,
 * MAC-007), as far as a test without a window may go: the rules, which
 * ask AppKit nothing, that every message the calls send exists in AppKit
 * with the argument and return types the C calls were written for (the
 * check an Objective-C compiler would have made), the same check of a layer
 * class's switch, and that a missing window is left alone. scripts/port/test_macos_host.sh builds and runs this. */
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_macos.h"

#define CHECK(cond) \
    do \
    { \
        if (!(cond)) \
        { \
            fprintf(stderr, "test_macos_edr: FAILED %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            abort(); \
        } \
    } while (0)

static void aScreenIsReadyWithAFloatBufferAndHeadroom(void)
{
    puts("a screen is ready with a float back buffer and headroom above white");
    /* Act and assert: the built-in XDR screen's 16, and an ordinary screen's 2. */
    CHECK(portMacEdrDisplayReady(1, 16.0) == 1);
    CHECK(portMacEdrDisplayReady(1, 2.0) == 1);
}

static void aScreenWithoutHeadroomIsNotReady(void)
{
    puts("a screen without headroom is not ready");
    /* Act and assert: exactly white, and a screen that answered nothing. */
    CHECK(portMacEdrDisplayReady(1, 1.0) == 0);
    CHECK(portMacEdrDisplayReady(1, 0.0) == 0);
}

static void anEightBitBackBufferIsNeverReady(void)
{
    puts("an 8-bit back buffer is never ready, whatever the screen");
    /* Act and assert */
    CHECK(portMacEdrDisplayReady(0, 16.0) == 0);
}

static void aPeakIsTheHeadroom(void)
{
    puts("the grade's peak is the headroom");
    /* Act and assert */
    CHECK(portMacEdrPeak(4.21) == 4.21);
}

static void aPeakIsNeverBelowWhite(void)
{
    puts("the grade's peak is never below white");
    /* Act and assert: no headroom, less than none, and no number at all. */
    CHECK(portMacEdrPeak(1.0) == 1.0);
    CHECK(portMacEdrPeak(0.0) == 1.0);
    CHECK(portMacEdrPeak(-3.0) == 1.0);
    CHECK(portMacEdrPeak((double) NAN) == 1.0);
}

static void noHdrBrightnessLeavesThePictureAtWhite(void)
{
    puts("HDR Brightness at 0% leaves the picture at white and the headroom to highlights");
    /* Act and assert: exactly, so the picture is the one from before the setting. */
    CHECK(portMacEdrPictureScale(4.0, 0) == 1.0);
    CHECK(portMacEdrGradePeak(4.0, 0) == 4.0);
}

static void fullHdrBrightnessGivesThePictureTheHeadroom(void)
{
    puts("HDR Brightness at 100% gives the whole picture the headroom and highlights none");
    /* Act and assert */
    CHECK(portMacEdrPictureScale(4.0, 100) == 4.0);
    CHECK(portMacEdrGradePeak(4.0, 100) == 1.0);
}

static void halfHdrBrightnessSplitsTheHeadroomEvenly(void)
{
    puts("HDR Brightness at 50% splits the headroom evenly between picture and highlights");
    /* Act and assert: 4 times white is 2 for the picture and 2 above it. */
    CHECK(fabs(portMacEdrPictureScale(4.0, 50) - 2.0) < 1e-9);
    CHECK(fabs(portMacEdrGradePeak(4.0, 50) - 2.0) < 1e-9);
}

static void thePictureAndItsHighlightsFillTheHeadroom(void)
{
    int percent;

    puts("the picture's scale times the grade's peak is the headroom at every setting");
    /* Act and assert */
    for (percent = 0; percent <= 100; percent += 5)
    {
        const double scale = portMacEdrPictureScale(3.2, percent);

        CHECK(scale >= 1.0 && scale <= 3.2);
        CHECK(fabs(scale * portMacEdrGradePeak(3.2, percent) - 3.2) < 1e-9);
    }
}

static void aScreenWithoutHeadroomScalesNothing(void)
{
    puts("a screen without headroom scales nothing, whatever the setting");
    /* Act and assert: no headroom, less than none, and no number at all. */
    CHECK(portMacEdrPictureScale(1.0, 100) == 1.0);
    CHECK(portMacEdrPictureScale(0.0, 50) == 1.0);
    CHECK(portMacEdrPictureScale((double) NAN, 50) == 1.0);
    CHECK(portMacEdrGradePeak((double) NAN, 50) == 1.0);
}

static void aShareOutsideTheSliderIsHeldToIt(void)
{
    puts("a share outside 0 to 100 is held to the slider's ends");
    /* Act and assert */
    CHECK(portMacEdrPictureScale(4.0, -20) == 1.0);
    CHECK(portMacEdrPictureScale(4.0, 250) == 4.0);
}

static void aProgramWithoutAppKitHasNoHdrOutput(void)
{
    const char *className = NULL;
    const char *selector = NULL;

    puts("a program without AppKit has no HDR Output");
    /* Act: this program links libobjc and CoreGraphics only. */
    CHECK(portMacEdrMissing(&className, &selector) > 0);
    /* Assert: the first message, the window's view, is named. */
    CHECK(className != NULL && strcmp(className, "NSWindow") == 0);
    CHECK(selector != NULL && strcmp(selector, "contentView") == 0);
    CHECK(portMacEdrMissing(NULL, NULL) > 0);
}

static void everyMessageHdrOutputSendsIsInAppKit(void)
{
    const char *className = "none";
    const char *selector = "none";
    int missing;

    puts("every message HDR Output sends is in AppKit");
    /* Arrange: the game has AppKit through SDL2; loading it here opens no
     * window and makes no app of this program. */
    CHECK(dlopen("/System/Library/Frameworks/AppKit.framework/AppKit", RTLD_LAZY) != NULL);
    /* Act */
    missing = portMacEdrMissing(&className, &selector);
    /* Assert */
    if (missing != 0)
    {
        fprintf(stderr, "test_macos_edr: %d missing, first [%s %s]\n", missing, className, selector);
    }
    CHECK(missing == 0);
    CHECK(strcmp(className, "none") == 0 && strcmp(selector, "none") == 0);
}

static void aLayerClassWithTheSwitchHasIt(void)
{
    puts("a layer class with the extended range switch has it, and another has not");
    /* Arrange: Metal's layer has had the switch since macOS 10.11. */
    CHECK(dlopen("/System/Library/Frameworks/QuartzCore.framework/QuartzCore", RTLD_LAZY) != NULL);
    /* Act and assert */
    CHECK(portMacEdrLayerHasSwitch("CAMetalLayer") == 1);
    CHECK(portMacEdrLayerHasSwitch("NSObject") == 0);
    CHECK(portMacEdrLayerHasSwitch("NoSuchClassAtAll") == 0);
    CHECK(portMacEdrLayerHasSwitch(NULL) == 0);
}

static void aMissingWindowIsLeftAlone(void)
{
    double current = -1.0;
    double potential = -1.0;

    puts("a missing window is asked nothing");
    /* Act (AppKit is loaded by now, so the refusal is the window's) */
    CHECK(portMacEdrSetWanted(NULL, 1) == 0);
    CHECK(portMacEdrHeadroom(NULL, &current, &potential) == 0);
    /* Assert */
    CHECK(current == -1.0 && potential == -1.0);
}

int main(void)
{
    aScreenIsReadyWithAFloatBufferAndHeadroom();
    aScreenWithoutHeadroomIsNotReady();
    anEightBitBackBufferIsNeverReady();
    aPeakIsTheHeadroom();
    aPeakIsNeverBelowWhite();
    noHdrBrightnessLeavesThePictureAtWhite();
    fullHdrBrightnessGivesThePictureTheHeadroom();
    halfHdrBrightnessSplitsTheHeadroomEvenly();
    thePictureAndItsHighlightsFillTheHeadroom();
    aScreenWithoutHeadroomScalesNothing();
    aShareOutsideTheSliderIsHeldToIt();
    aProgramWithoutAppKitHasNoHdrOutput();
    everyMessageHdrOutputSendsIsInAppKit();
    aLayerClassWithTheSwitchHasIt();
    aMissingWindowIsLeftAlone();
    return 0;
}
