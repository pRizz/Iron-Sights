/* HDR Output on an Apple TV (TV-006, FORK-082): port/include/port_tvos_hdr.h
 * has what this is and what was measured. */
#define GLES_SILENCE_DEPRECATION /* the game is OpenGL ES on tvOS (the Apple TV plan); Apple deprecated all of it in tvOS 12 */
#import <UIKit/UIKit.h> /* first, as in the other tvOS files: Foundation's headers before the game's include path is searched */
#import <AVFoundation/AVFoundation.h>
#import <AVKit/AVKit.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>
#import <IOSurface/IOSurfaceRef.h>
#import <OpenGLES/EAGL.h>
#import <OpenGLES/EAGLIOSurface.h>
#import <OpenGLES/ES3/gl.h>
#import <QuartzCore/QuartzCore.h>
#include <os/lock.h>

#include "port_console.h"
#include "port_tvos_hdr.h"

/* sSurfaces, sSize and sLayer are the render thread's and the main thread's both. */
static os_unfair_lock sLock = OS_UNFAIR_LOCK_INIT;
static IOSurfaceRef sSurfaces[PORT_TVOS_HDR_SURFACES];
static int sWidth, sHeight;
static CALayer *sLayer;

int portTvosHdrSystemOk(void)
{
#if TARGET_OS_SIMULATOR
    return 0; /* its OpenGL ES cannot take a surface as a texture: the simulator's SDK declares no such call */
#else
    if (@available(tvOS 26.0, *))
    {
        return 1;
    }
    return 0;
#endif
}

int portTvosHdrDisplayOk(void)
{
    return portTvosHdrSystemOk() && AVPlayer.eligibleForHDRPlayback;
}

static void dropSurfacesLocked(void)
{
    for (int i = 0; i < PORT_TVOS_HDR_SURFACES; i++)
    {
        if (sSurfaces[i] != NULL)
        {
            CFRelease(sSurfaces[i]);
            sSurfaces[i] = NULL;
        }
    }
    sWidth = sHeight = 0;
}

/* A half-float surface whose values are read as extended sRGB: the frame's
 * own encoding, with what is above 1 brighter than white. */
static IOSurfaceRef makeSurface(int width, int height)
{
    NSDictionary *properties = @{
        (__bridge NSString *) kIOSurfaceWidth : @(width),
        (__bridge NSString *) kIOSurfaceHeight : @(height),
        (__bridge NSString *) kIOSurfaceBytesPerElement : @(4 * sizeof(uint16_t)),
        (__bridge NSString *) kIOSurfacePixelFormat : @((uint32_t) kCVPixelFormatType_64RGBAHalf),
    };
    IOSurfaceRef surface = IOSurfaceCreate((__bridge CFDictionaryRef) properties);
    if (surface == NULL)
    {
        return NULL;
    }
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceExtendedSRGB);
    CFPropertyListRef description = space != NULL ? CGColorSpaceCopyPropertyList(space) : NULL;
    if (description != NULL)
    {
        IOSurfaceSetValue(surface, kIOSurfaceColorSpace, description);
        CFRelease(description);
    }
    CGColorSpaceRelease(space);
    return surface;
}

int portTvosHdrMakeSurfaces(int width, int height)
{
    int made = width > 0 && height > 0;
    os_unfair_lock_lock(&sLock);
    dropSurfacesLocked();
    for (int i = 0; made && i < PORT_TVOS_HDR_SURFACES; i++)
    {
        sSurfaces[i] = makeSurface(width, height);
        made = sSurfaces[i] != NULL;
    }
    if (made)
    {
        sWidth = width;
        sHeight = height;
    }
    else
    {
        dropSurfacesLocked();
    }
    os_unfair_lock_unlock(&sLock);
    if (!made)
    {
        portConLogf("ge: tvos: HDR Output: no %d x %d half-float surface\n", width, height);
    }
    return made;
}

/* The surface INDEX, retained for the caller, or NULL; its size in WIDTH and HEIGHT when asked. */
static IOSurfaceRef copySurface(int index, int *width, int *height)
{
    IOSurfaceRef surface = NULL;
    os_unfair_lock_lock(&sLock);
    if (index >= 0 && index < PORT_TVOS_HDR_SURFACES && sSurfaces[index] != NULL)
    {
        surface = (IOSurfaceRef) CFRetain(sSurfaces[index]);
        if (width != NULL)
        {
            *width = sWidth;
            *height = sHeight;
        }
    }
    os_unfair_lock_unlock(&sLock);
    return surface;
}

int portTvosHdrBindSurface(int index)
{
#if TARGET_OS_SIMULATOR
    (void) index;
    return 0; /* never reached: portTvosHdrSystemOk says no there */
#else
    int width = 0, height = 0;
    IOSurfaceRef surface = copySurface(index, &width, &height);
    EAGLContext *context = [EAGLContext currentContext];
    if (surface == NULL || context == nil)
    {
        if (surface != NULL)
        {
            CFRelease(surface);
        }
        return 0;
    }
    const BOOL bound = [context texImageIOSurface:surface target:GL_TEXTURE_2D internalFormat:GL_RGBA16F
                                            width:(uint32_t) width height:(uint32_t) height format:GL_RGBA
                                             type:GL_HALF_FLOAT plane:0];
    CFRelease(surface);
    return bound ? 1 : 0;
#endif
}

void portTvosHdrShow(int index)
{
    IOSurfaceRef surface = copySurface(index, NULL, NULL);
    os_unfair_lock_lock(&sLock);
    CALayer *layer = sLayer;
    os_unfair_lock_unlock(&sLock);
    if (surface != NULL && layer != nil)
    {
        /* this thread has no run loop to end a transaction for it */
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        layer.contents = (__bridge id) surface;
        [CATransaction commit];
        [CATransaction flush];
    }
    if (surface != NULL)
    {
        CFRelease(surface);
    }
}

void portTvosHdrDropSurfaces(void)
{
    os_unfair_lock_lock(&sLock);
    dropSurfacesLocked();
    os_unfair_lock_unlock(&sLock);
}

/* An HDR10 mode at the screen's rate, as a player asks for it before HDR video. */
static AVDisplayCriteria *hdrCriteria(UIScreen *screen)
{
    NSDictionary *extensions = @{
        (__bridge NSString *) kCMFormatDescriptionExtension_ColorPrimaries :
            (__bridge NSString *) kCMFormatDescriptionColorPrimaries_ITU_R_2020,
        (__bridge NSString *) kCMFormatDescriptionExtension_TransferFunction :
            (__bridge NSString *) kCMFormatDescriptionTransferFunction_SMPTE_ST_2084_PQ,
        (__bridge NSString *) kCMFormatDescriptionExtension_YCbCrMatrix :
            (__bridge NSString *) kCMFormatDescriptionYCbCrMatrix_ITU_R_2020,
    };
    const CGSize size = screen.nativeBounds.size;
    CMVideoFormatDescriptionRef format = NULL;
    if (CMVideoFormatDescriptionCreate(NULL, kCMVideoCodecType_HEVC, (int32_t) size.width, (int32_t) size.height,
                                       (__bridge CFDictionaryRef) extensions, &format) != noErr || format == NULL)
    {
        return nil;
    }
    const NSInteger rate = screen.maximumFramesPerSecond > 0 ? screen.maximumFramesPerSecond : 60;
    AVDisplayCriteria *criteria = [[AVDisplayCriteria alloc] initWithRefreshRate:(float) rate formatDescription:format];
    CFRelease(format);
    return criteria;
}

static void applyOnMain(UIWindow *window, int wanted)
{
    UIView *view = window.rootViewController.view;
    AVDisplayManager *displays = window.avDisplayManager;
    os_unfair_lock_lock(&sLock);
    CALayer *layer = sLayer;
    os_unfair_lock_unlock(&sLock);
    if (wanted && layer == nil && view != nil)
    {
        layer = [CALayer layer];
        layer.frame = view.bounds;
        layer.opaque = YES;
        layer.backgroundColor = UIColor.blackColor.CGColor; /* until the first frame is shown */
        layer.contentsGravity = kCAGravityResize;
        layer.affineTransform = CGAffineTransformMakeScale(1.0, -1.0); /* OpenGL's first row is the picture's last */
        if (@available(tvOS 26.0, *))
        {
            layer.preferredDynamicRange = CADynamicRangeHigh;
            layer.contentsHeadroom = (CGFloat) PORT_TVOS_HDR_HEADROOM;
        }
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        [view.layer addSublayer:layer];
        [CATransaction commit];
        os_unfair_lock_lock(&sLock);
        sLayer = layer;
        os_unfair_lock_unlock(&sLock);
        displays.preferredDisplayCriteria = hdrCriteria(window.screen ?: UIScreen.mainScreen);
        portConLogf("ge: tvos: HDR Output on: the television is asked for an HDR mode; Match Content is %s\n",
                    displays.displayCriteriaMatchingEnabled
                        ? "on"
                        : "off, so the picture is HDR only if the Apple TV's Format is an HDR one");
    }
    else if (!wanted && layer != nil)
    {
        os_unfair_lock_lock(&sLock);
        sLayer = nil;
        os_unfair_lock_unlock(&sLock);
        [CATransaction begin];
        [CATransaction setDisableActions:YES];
        [layer removeFromSuperlayer];
        [CATransaction commit];
        displays.preferredDisplayCriteria = nil;
        portConLogf("ge: tvos: HDR Output off: the television has its own mode back\n");
    }
}

void portTvosHdrPoll(void *uiWindow, int wanted)
{
    UIWindow *window = (__bridge UIWindow *) uiWindow;
    if (window == nil)
    {
        return;
    }
    if (NSThread.isMainThread)
    {
        applyOnMain(window, wanted);
        return;
    }
    dispatch_async(dispatch_get_main_queue(), ^{
        applyOnMain(window, wanted);
    });
}
