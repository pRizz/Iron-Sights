/* HDR Output's calls to AppKit on macOS (MAC-007, FORK-082): the switch that
 * lets the game's OpenGL surface show values above white, and the screen's
 * headroom above white. port/include/port_macos.h has the contracts and
 * scripts/port/test_macos_host.sh (test_macos_edr.c) the tests. CMake
 * compiles this file only for a macOS video build, with -Wall -Wextra
 * -Werror.
 *
 * The switch is the layer's, not the view's. NSView's
 * wantsExtendedDynamicRangeOpenGLSurface is read only when the view's
 * OpenGL surface is first made: set afterwards it changes nothing, with the
 * context updated or its drawable cleared and set again (measured on macOS
 * 27.2, 2026-12-11). The layer AppKit puts behind such a view takes
 * wantsExtendedDynamicRangeContent at any time, so HDR Output can be turned
 * on in play.
 *
 * AppKit is called from C through objc_msgSend, as port_macos_panel.c calls
 * it: every message is a row of s_Messages with the type encoding its call
 * was written for, and portMacEdrMissing compares the rows with the running
 * system before one is sent, so a system without a message leaves HDR
 * Output unavailable instead of ending the game. The layer's class is
 * AppKit's own and private, so its switch is looked for on the layer the
 * view has (portMacEdrLayerHasSwitch) the first time it is wanted. */
#include "port_macos.h"

#include <objc/message.h>
#include <objc/runtime.h>
#include <pthread.h>

enum EdrMessage
{
    MSG_CONTENT_VIEW,
    MSG_LAYER,
    MSG_SCREEN,
    MSG_HEADROOM,
    MSG_POTENTIAL,
    MSG_COUNT
};

struct EdrMessageRow
{
    const char *className;
    const char *selector;
    const char *types;
};

/* d is CGFloat on arm64, the only Mac the game builds for. */
static const struct EdrMessageRow s_Messages[MSG_COUNT] = {
    [MSG_CONTENT_VIEW] = {"NSWindow", "contentView", "@@:"},
    [MSG_LAYER] = {"NSView", "layer", "@@:"},
    [MSG_SCREEN] = {"NSWindow", "screen", "@@:"},
    [MSG_HEADROOM] = {"NSScreen", "maximumExtendedDynamicRangeColorComponentValue", "d@:"},
    [MSG_POTENTIAL] = {"NSScreen", "maximumPotentialExtendedDynamicRangeColorComponentValue", "d@:"},
};

/* The layer's switch: on CAMetalLayer and CAOpenGLLayer since macOS 10.11
 * and on every CALayer since 14. The layer behind the game's view is a
 * plain CALayer's subclass (_NSOpenGLViewBackingLayer on macOS 27.2), so
 * HDR Output needs macOS 14. On CALayer the SDK marks the property
 * deprecated since macOS 26 in favour of preferredDynamicRange; it works on
 * 27.2, and a system without it leaves HDR Output unavailable. */
static const char s_LayerSwitch[] = "setWantsExtendedDynamicRangeContent:";
static const char s_LayerSwitchTypes[] = "v@:B";

static SEL selectorOf(enum EdrMessage message)
{
    return sel_registerName(s_Messages[message].selector);
}

int portMacEdrMissing(const char **className, const char **selector)
{
    int missing = 0;
    int i;

    for (i = 0; i < MSG_COUNT; i++)
    {
        if (portMacMessageIsThere(s_Messages[i].className, s_Messages[i].selector, 0, s_Messages[i].types))
        {
            continue;
        }
        if (missing++ == 0)
        {
            if (className != NULL)
            {
                *className = s_Messages[i].className;
            }
            if (selector != NULL)
            {
                *selector = s_Messages[i].selector;
            }
        }
    }
    return missing;
}

int portMacEdrLayerHasSwitch(const char *layerClassName)
{
    return layerClassName != NULL && portMacMessageIsThere(layerClassName, s_LayerSwitch, 0, s_LayerSwitchTypes);
}

int portMacEdrDisplayReady(int floatBackBuffer, double potential)
{
    return floatBackBuffer && potential > 1.0;
}

double portMacEdrPeak(double current)
{
    /* written so that a NaN, which compares false, also gives 1 */
    return (current > 1.0) ? current : 1.0;
}

double portMacEdrPictureScale(double current, int percent)
{
    const double headroom = portMacEdrPeak(current);

    /* the ends without pow, so 0% is exactly the picture from before */
    if (percent <= 0)
    {
        return 1.0;
    }
    if (percent >= 100)
    {
        return headroom;
    }
    /* the builtin: <math.h> in the game's build is the N64 one, which declares no pow here */
    return __builtin_pow(headroom, percent / 100.0);
}

double portMacEdrGradePeak(double current, int percent)
{
    return portMacEdrPeak(current) / portMacEdrPictureScale(current, percent);
}

/* The checks every call here shares: AppKit's thread, its messages and a
 * window. */
static int canAsk(void *nsWindow)
{
    static int s_Missing = -1;

    if (pthread_main_np() == 0 || nsWindow == NULL)
    {
        return 0;
    }
    if (s_Missing < 0)
    {
        s_Missing = portMacEdrMissing(NULL, NULL);
    }
    return s_Missing == 0;
}

int portMacEdrSetWanted(void *nsWindow, int wanted)
{
    id view;
    id layer;

    if (!canAsk(nsWindow))
    {
        return 0;
    }
    view = ((id (*)(id, SEL)) objc_msgSend)((id) nsWindow, selectorOf(MSG_CONTENT_VIEW));
    /* the layer is there once the view has its OpenGL surface */
    layer = (view != nil) ? ((id (*)(id, SEL)) objc_msgSend)(view, selectorOf(MSG_LAYER)) : nil;
    if (layer == nil)
    {
        return 0;
    }
    if (!portMacEdrLayerHasSwitch(object_getClassName(layer)))
    {
        return -1;
    }
    ((void (*)(id, SEL, BOOL)) objc_msgSend)(layer, sel_registerName(s_LayerSwitch), wanted ? YES : NO);
    return 1;
}

int portMacEdrHeadroom(void *nsWindow, double *current, double *potential)
{
    id screen;

    if (!canAsk(nsWindow))
    {
        return 0;
    }
    /* nil for a window that is on no screen */
    screen = ((id (*)(id, SEL)) objc_msgSend)((id) nsWindow, selectorOf(MSG_SCREEN));
    if (screen == nil)
    {
        return 0;
    }
    *current = ((double (*)(id, SEL)) objc_msgSend)(screen, selectorOf(MSG_HEADROOM));
    *potential = ((double (*)(id, SEL)) objc_msgSend)(screen, selectorOf(MSG_POTENTIAL));
    return 1;
}
