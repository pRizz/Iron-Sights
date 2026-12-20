/* Graphics (FORK-082): what the renderer reads each frame. Free of the N64
 * headers so the C++ renderer can include it; the rules are in port_graphics.h. */
#ifndef PORT_GRAPHICS_RENDER_H
#define PORT_GRAPHICS_RENDER_H

#include <stdint.h>

/* Which builds have HDR Output, for the settings' rows in both menus:
 * Windows, through its DXGI presenter, macOS (MAC-007), through its
 * window's float back buffer, and tvOS (TV-006), through a layer over SDL's
 * view. A macOS or tvOS comparison build keeps the 8-bit buffer its
 * pictures were recorded with, so it has none. The two settings in nits are
 * Windows' alone: macOS sets white by the screen's brightness and gives the
 * headroom above it, and tvOS gives neither. HDR Brightness is macOS' and
 * tvOS': the share of that headroom (on tvOS a fixed one) the whole picture
 * takes, where Windows has Paper White. */
#if defined(_WIN32) && !defined(GE_XBOX)
#define PORT_HDR_OUTPUT_AVAILABLE 1
#define PORT_HDR_NITS_AVAILABLE 1
#define PORT_HDR_BRIGHTNESS_AVAILABLE 0
#elif defined(__APPLE__) && !defined(GE_COMPARE)
#define PORT_HDR_OUTPUT_AVAILABLE 1
#define PORT_HDR_NITS_AVAILABLE 0
#define PORT_HDR_BRIGHTNESS_AVAILABLE 1
#else
#define PORT_HDR_OUTPUT_AVAILABLE 0
#define PORT_HDR_NITS_AVAILABLE 0
#define PORT_HDR_BRIGHTNESS_AVAILABLE 0
#endif

/* HDR Output starts on wherever it exists (owner decision, 2026-12-19, and
 * for the Mac and the Apple TV 2026-12-20). On Windows and a Mac it runs
 * only while the screen can show it, and says nothing at launch when it
 * cannot. An Apple TV cannot tell: tvOS does not say whether the television
 * took its HDR mode, and on one left in SDR (Match Dynamic Range off, an SDR
 * Format) the picture is blown out. The owner saw that on 2026-12-20 and
 * kept it on, with the row's help line saying what to set (FORK-082). A
 * build that gains a presenter of its own starts on with it. */
#define PORT_HDR_OUTPUT_DEFAULT PORT_HDR_OUTPUT_AVAILABLE

/* HDR Output's state as the renderer last saw it (hdr_state) */
enum {
    PORT_HDR_OFF,
    PORT_HDR_ACTIVE,
    PORT_HDR_UNSUPPORTED, /* no presenter on this platform, or it failed */
    PORT_HDR_SDR_DISPLAY, /* Windows has HDR off for the window's monitor; a Mac's screen has no headroom; an Apple TV's television has no HDR */
    PORT_HDR_RESTART      /* macOS: the window was made with HDR Output off, so it starts with the next launch */
};

/* written by the sim thread (settings, hotkeys), read by the render thread;
 * plain ints, last value wins */
struct PortGraphicsRender {
    int32_t tone_mapping;
    int32_t vibrance;   /* percent */
    int32_t hdr_output;
    int32_t hdr_peak;   /* nits */
    int32_t hdr_paper;  /* nits */
    int32_t hdr_brightness; /* percent: macOS and tvOS, the share of the screen's headroom the whole picture takes */
    int32_t compare;    /* split the view: left stock, right graded */
    int32_t hdr_state;  /* written by the renderer */
    int32_t hdr_display_peak; /* nits, written by the renderer (0 = unknown) */
    int32_t brightness; /* percent: exposure, 100 = stock */
    int32_t contrast;   /* percent: around mid grey, 100 = none */
    int32_t intensity;  /* percent: how much of the filmic curve */
    int32_t clarity;    /* percent: local contrast */
    int32_t sharpen;    /* percent: adaptive sharpening */
    int32_t glow;       /* percent: bloom from bright areas */
    int32_t saturation; /* percent: 0 = black and white, 100 = stock */
    int32_t temperature; /* -100 cool .. 100 warm */
    int32_t split;      /* percent: split-tone strength */
    int32_t split_colours; /* 0 teal / orange, 1 green / gold, 2 blue / amber, 3 sepia */
    int32_t fade;       /* percent: lifted blacks */
    int32_t vignette;   /* percent: darkened corners */
    int32_t grain;      /* percent: film grain */
    int32_t auto_exposure; /* percent: eye adaptation strength */
    int32_t adapt_speed;   /* percent: eye adaptation speed, 100 = normal */
};

#ifdef __cplusplus
extern "C" {
#endif
extern struct PortGraphicsRender g_PortGraphicsRender;
#ifdef __cplusplus
}
#endif

#endif
