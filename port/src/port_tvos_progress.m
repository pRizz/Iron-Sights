/* The weapon icon progress screen on tvOS (FORK-019, FORK-123,
 * scripts/port/apple_tv_icon_overlay.md): while the in-process icon stage
 * runs, a black view over the game's window says "Preparing weapon icons
 * N/38" above a thin bar, as the browser's startup screen does. The stage's
 * frames never reach the window (gfx_pc.cpp blanks it), so nothing flickers
 * under it. The view takes no focus and no presses. */
#import <UIKit/UIKit.h>

#include "port_console.h"
#include "port_icon_progress.h"
#include "port_tvos.h"

static UIView *sScreen;
static UILabel *sLabel;
static UIProgressView *sBar;

static UIWindow *portTvosGameWindow(void)
{
    for (UIScene *scene in UIApplication.sharedApplication.connectedScenes)
    {
        if (![scene isKindOfClass:[UIWindowScene class]])
        {
            continue;
        }
        UIWindowScene *windows = (UIWindowScene *) scene;
        for (UIWindow *window in windows.windows)
        {
            if (window.isKeyWindow)
            {
                return window;
            }
        }
        return windows.windows.firstObject;
    }
    return nil;
}

static void portTvosProgressMake(UIWindow *window)
{
    sScreen = [[UIView alloc] initWithFrame:window.bounds];
    sScreen.backgroundColor = UIColor.blackColor;
    sScreen.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    sScreen.userInteractionEnabled = NO;

    sLabel = [[UILabel alloc] init];
    sLabel.textColor = UIColor.whiteColor;
    sLabel.font = [UIFont systemFontOfSize:38.0];
    sLabel.textAlignment = NSTextAlignmentCenter;
    sLabel.translatesAutoresizingMaskIntoConstraints = NO;

    sBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    sBar.progressTintColor = UIColor.whiteColor;
    sBar.trackTintColor = [UIColor colorWithWhite:0.25 alpha:1.0];
    sBar.translatesAutoresizingMaskIntoConstraints = NO;

    [sScreen addSubview:sLabel];
    [sScreen addSubview:sBar];
    [NSLayoutConstraint activateConstraints:@[
        [sLabel.centerXAnchor constraintEqualToAnchor:sScreen.centerXAnchor],
        [sLabel.centerYAnchor constraintEqualToAnchor:sScreen.centerYAnchor constant:-24.0],
        [sBar.centerXAnchor constraintEqualToAnchor:sScreen.centerXAnchor],
        [sBar.topAnchor constraintEqualToAnchor:sLabel.bottomAnchor constant:28.0],
        [sBar.widthAnchor constraintEqualToConstant:600.0],
    ]];
}

extern int portIconStageBusy(void); /* weapon_cache.cpp */

static void portTvosProgressApply(PortIconProgress progress)
{
    /* asked here, on the main thread: a step queued by the render thread
     * before the stage ended must not show the screen again after it */
    if (!portIconProgressShows(&progress, portIconStageBusy()))
    {
        if (sScreen.superview != nil)
        {
            [sScreen removeFromSuperview];
            portConLogf("ge: tvos: icon progress hidden\n");
        }
        return;
    }
    if (sScreen.superview == nil)
    {
        UIWindow *window = portTvosGameWindow();
        if (window == nil)
        {
            return; /* no window yet: a later step, if any, tries again */
        }
        if (sScreen == nil)
        {
            portTvosProgressMake(window);
        }
        sScreen.frame = window.bounds;
        [window addSubview:sScreen];
        portConLogf("ge: tvos: icon progress shown\n");
    }
    char label[64];
    portIconProgressLabel(&progress, label, sizeof label);
    sLabel.text = @(label);
    [sBar setProgress:portIconProgressFraction(&progress) animated:NO];
    [sScreen.superview bringSubviewToFront:sScreen];
}

void portTvosIconProgressShow(int visible, int completed, int total)
{
    const PortIconProgress progress = { visible, completed, total };
    if (NSThread.isMainThread)
    {
        portTvosProgressApply(progress);
        return;
    }
    /* the render thread's captures: UIKit only on the main thread, which
     * services its queue each time SDL pumps the run loop */
    dispatch_async(dispatch_get_main_queue(), ^{
        portTvosProgressApply(progress);
    });
}
