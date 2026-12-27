/* UPS-000's Mac probe, the AppKit part (scripts/port/upstream_1_1_0_ups_000.md,
 * M3): the fork uses the NSWindow behind its SDL window for the system's
 * fullscreen state, HDR Output's layer and headroom, and what lies under the
 * pointer (port/src/port_macos.c, port_macos_edr.c). SDL2 gave the window
 * through SDL_syswm; SDL3 gives it as a window property, and this file asks
 * it the same things. No game code. */
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#include <string.h>

#include "probe_mac_window.h"

static void copy_text(char *out, size_t size, NSString *text)
{
    const char *utf8 = text.UTF8String;
    strlcpy(out, utf8 != NULL ? utf8 : "", size);
}

bool probe_ns_read(void *nsWindow, struct probe_ns *out)
{
    id object = (__bridge id)nsWindow;
    memset(out, 0, sizeof(*out));
    if (object == nil || ![object isKindOfClass:[NSWindow class]]) {
        return false;
    }
    NSWindow *window = (NSWindow *)object;
    NSView *view = window.contentView;
    NSRect bounds = view.bounds;
    NSRect backing = [view convertRectToBacking:bounds];
    out->isWindow = true;
    out->visible = window.isVisible;
    out->fullScreen = (window.styleMask & NSWindowStyleMaskFullScreen) != 0;
    out->hasLayer = view.layer != nil;
    if (@available(macOS 14.0, *)) {
        out->edrWanted = view.layer != nil && view.layer.wantsExtendedDynamicRangeContent;
    }
    out->pointerOver = [NSWindow windowNumberAtPoint:NSEvent.mouseLocation
                           belowWindowWithWindowNumber:0] == window.windowNumber;
    out->scale = window.backingScaleFactor;
    out->pointsW = bounds.size.width;
    out->pointsH = bounds.size.height;
    out->pixelsW = backing.size.width;
    out->pixelsH = backing.size.height;
    out->headroom = window.screen.maximumExtendedDynamicRangeColorComponentValue;
    out->potential = window.screen.maximumPotentialExtendedDynamicRangeColorComponentValue;
    copy_text(out->viewClass, sizeof(out->viewClass), NSStringFromClass([view class]));
    copy_text(out->layerClass, sizeof(out->layerClass),
              view.layer != nil ? NSStringFromClass([view.layer class]) : @"none");
    copy_text(out->title, sizeof(out->title), window.title);
    return true;
}

bool probe_ns_set_edr(void *nsWindow, bool wanted)
{
    id object = (__bridge id)nsWindow;
    if (object == nil || ![object isKindOfClass:[NSWindow class]]) {
        return false;
    }
    CALayer *layer = ((NSWindow *)object).contentView.layer;
    if (layer == nil) {
        return false;
    }
    if (@available(macOS 14.0, *)) {
        layer.wantsExtendedDynamicRangeContent = wanted ? YES : NO;
        return layer.wantsExtendedDynamicRangeContent == (wanted ? YES : NO);
    }
    return false;
}

int probe_ns_activation_policy(void)
{
    return (int)NSApp.activationPolicy;
}

long probe_ns_clipboard_length(void)
{
    NSString *text = [NSPasteboard.generalPasteboard stringForType:NSPasteboardTypeString];
    return text != nil ? (long)[text lengthOfBytesUsingEncoding:NSUTF8StringEncoding] : -1;
}
