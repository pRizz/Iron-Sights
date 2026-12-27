/* UPS-000's Mac probe: what the fork asks of the NSWindow behind its SDL
 * window (probe_mac_window.m). Every function is called on the main thread,
 * as AppKit expects. */
#ifndef PROBE_MAC_WINDOW_H
#define PROBE_MAC_WINDOW_H

#include <stdbool.h>

struct probe_ns {
    bool isWindow;          /* the pointer is an NSWindow */
    bool visible;           /* -[NSWindow isVisible] */
    bool fullScreen;        /* the style mask has NSWindowStyleMaskFullScreen */
    bool hasLayer;          /* the content view has a layer */
    bool edrWanted;         /* that layer's wantsExtendedDynamicRangeContent */
    bool pointerOver;       /* the window under the pointer is this one */
    double scale;           /* backingScaleFactor */
    double pointsW, pointsH; /* the content view's bounds */
    double pixelsW, pixelsH; /* the same, converted to backing pixels */
    double headroom;        /* the screen's EDR headroom now */
    double potential;       /* and the most it can give */
    char viewClass[64];     /* the content view's class */
    char layerClass[64];    /* and its layer's */
    char title[64];
};

/* Fills OUT from NSWINDOW; false when it is not an NSWindow. */
bool probe_ns_read(void *nsWindow, struct probe_ns *out);
/* Asks the content view's layer for values above white, as HDR Output does. */
bool probe_ns_set_edr(void *nsWindow, bool wanted);
/* NSApplicationActivationPolicy: 0 regular (in the Dock), 1 accessory, 2 prohibited. */
int probe_ns_activation_policy(void);
/* The length of the general pasteboard's text, or -1 when it holds none. */
long probe_ns_clipboard_length(void);

#endif
