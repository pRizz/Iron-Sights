/* The tvOS app's life cycle (TV-002, scripts/port/apple_tv_tv_002.md; on
 * SDL3 since the merge of upstream 1.1.0, FORK-148, UPS-004).
 *
 * An app built with the tvOS 27 SDK uses UIKit's scene life cycle, and a
 * window outside the app's scene is never shown. SDL3 has scene support of
 * its own: its SDLUIKitSceneDelegate is the application's and the scene's
 * delegate, whatever the app's Info.plist names (port/tvos/Info.plist.in
 * names it too), and its window and message box go into the connected
 * scene. So the delegate this file had for SDL2, IronSightsSceneDelegate,
 * which UIKit no longer connects, is gone, and what it did on the scene's
 * calls is done on SDL's application events (portTvosAppEvent): when the
 * app leaves the foreground the store (port_tvos_store.m, TV-003) keeps
 * every changed save at once, since a suspended app may be ended without
 * another chance. SDL sends those events from inside UIKit's call, and
 * input_kbm.c's event watch passes them here before that call returns. The
 * other functions (port_tvos.h, TV-003 Task 6) let the remote's Menu reach
 * the Home screen and keep the game still while the app is away, and
 * (Task 7) let the remote work the system's alert. */
#import <UIKit/UIKit.h>
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>

#include "port_console.h"
#include "port_tvos.h"
#include "port_tvos_life.h"
#include "port_tvos_store.h"

extern void portRenderStateBarrier(void); /* video.c */
extern void portAudioSetPaused(int paused); /* audio_pc.c */

/* UPS-004 (FORK-148): a tool's run of the bare executable in the simulator
 * (xcrun simctl spawn: the mission smoke, the play sets and the comparison
 * runs with video). SDL3 starts the game's main when a scene connects, and
 * a process that the system did not launch as an app is never given a
 * scene: it sat in UIKit's run loop for good. SDL_RunApp asks this class
 * method for the application delegate's name and, given none, takes its
 * delegate without scenes (SDLUIKitDelegate), which starts main once the
 * application has launched, as SDL2 did. The test is the bundle's path:
 * an app's ends in .app, and a bare executable's is the folder it is in
 * (its Info.plist, scene manifest and all, is embedded in the executable,
 * so the manifest cannot tell the two apart). The app gets the name SDL's
 * own method gives. SDL's sources say to change a delegate's name by a
 * category like this one. */
@interface SDLUIKitSceneDelegate : NSObject
@end

@interface SDLUIKitSceneDelegate (IronSightsBareRun)
@end

@implementation SDLUIKitSceneDelegate (IronSightsBareRun)
+ (NSString *)getSceneDelegateClassName
{
    if (![[[NSBundle mainBundle] bundlePath] hasSuffix:@".app"]) {
        return nil;
    }
    return @"SDLUIKitSceneDelegate";
}
@end

void portTvosOpenLog(void)
{
    const char *name = getenv("GE_TVOS_LOG");
    if (name == NULL || name[0] == '\0')
    {
        return;
    }
    NSString *caches = NSSearchPathForDirectoriesInDomains(NSCachesDirectory, NSUserDomainMask, YES).firstObject;
    const char *path = [caches stringByAppendingPathComponent:@(name)].fileSystemRepresentation;
    /* A failed freopen closes stderr, losing the console too: try the file first. */
    FILE *probe = fopen(path, "a");
    if (probe == NULL)
    {
        portConLogf("ge: log: could not open %s; the log stays on the console\n", path);
        return;
    }
    fclose(probe);
    if (freopen(path, "a", stderr) == NULL)
    {
        return;
    }
    setvbuf(stderr, NULL, _IONBF, 0); /* a run ended by a signal keeps every line */
    portConLogf("ge: log: %s\n", path);
}

static PortTvosLife sLife;
static int sHomeMenu = -1;
static int sAlertDepth;

void portTvosAllowHomeMenu(int allow)
{
    allow = allow != 0;
    if (allow == sHomeMenu)
    {
        return;
    }
    sHomeMenu = allow;
    portConLogf("ge: tvos: Menu %s\n", allow ? "goes to the Home screen" : "stays in the game");
    if (sAlertDepth == 0)
    {   /* an open alert keeps the presses; portTvosAlertEnd applies this */
        SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, allow ? "1" : "0");
    }
}

void portTvosAlertBegin(void)
{
    if (sAlertDepth++ == 0)
    {
        SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, "1");
    }
}

void portTvosAlertEnd(void)
{
    if (sAlertDepth > 0 && --sAlertDepth == 0)
    {
        SDL_SetHint(SDL_HINT_APPLE_TV_CONTROLLER_UI_EVENTS, sHomeMenu == 1 ? "1" : "0");
    }
}

void portTvosAppEvent(unsigned type)
{
    int event;

    switch (type)
    {
    case SDL_EVENT_WILL_ENTER_BACKGROUND:
        event = PORT_TVOS_WILL_BACKGROUND;
        break;
    case SDL_EVENT_DID_ENTER_BACKGROUND:
        event = PORT_TVOS_DID_BACKGROUND;
        break;
    case SDL_EVENT_WILL_ENTER_FOREGROUND:
        event = PORT_TVOS_WILL_FOREGROUND;
        break;
    case SDL_EVENT_DID_ENTER_FOREGROUND:
        event = PORT_TVOS_DID_FOREGROUND;
        break;
    default:
        return;
    }
    if (!portTvosLifeEvent(&sLife, event))
    {   /* SDL3 sends each twice (port_tvos_life.h) */
        return;
    }
    if (event == PORT_TVOS_WILL_BACKGROUND || event == PORT_TVOS_DID_BACKGROUND)
    {   /* the scene resigned active, or entered the background: keep the saves now */
        portTvosStoreFlush();
        portConLogf("ge: tvos: %s: the store was flushed\n",
                    event == PORT_TVOS_WILL_BACKGROUND ? "leaving the foreground" : "in the background");
    }
    else if (event == PORT_TVOS_WILL_FOREGROUND)
    {
        portTvosStoreForeground(); /* a check's purge only (GE_TVOS_PURGE=resume) */
    }
}

void portTvosWaitInBackground(void)
{
    if (!portTvosLifeWaiting(&sLife))
    {
        return;
    }
    portConLogf("ge: tvos: background\n");
    portAudioSetPaused(1);
    portRenderStateBarrier();
    while (portTvosLifeWaiting(&sLife))
    {   /* the pump delivers the foreground's events to input_pc.c's watch;
         * a suspended app does not run this loop at all */
        SDL_PumpEvents();
        SDL_Delay(50);
    }
    portAudioSetPaused(0);
    portConLogf("ge: tvos: foreground\n");
}

int portTvosStartHeld(int play_live)
{
    return portTvosLifeStartHeld(&sLife, play_live);
}

void portTvosLifeTickConsume(void)
{
    portTvosLifeTick(&sLife);
}
