/* The tvOS app's scene delegate (TV-002, scripts/port/apple_tv_tv_002.md).
 *
 * An app built with the tvOS 27 SDK uses UIKit's scene life cycle: its
 * Info.plist (port/tvos/Info.plist.in) names this class, UIKit creates it
 * when it connects the app's one scene, and a window outside that scene is
 * never shown. SDL2 makes the window itself and puts it in the connected
 * scene (scripts/port/tvos/sdl2-scene.patch), so the delegate only holds
 * the window property the protocol expects. UIKit finds the class by name,
 * so nothing in the game refers to it. When the scene leaves the foreground,
 * the store (port_tvos_store.m, TV-003) keeps every changed save at once: a
 * suspended app may be ended without another chance. The functions after
 * the delegate (port_tvos.h, TV-003 Task 6) let the remote's Menu reach the
 * Home screen and keep the game still while the app is away, and (Task 7)
 * let the remote work the system's alert. */
#import <UIKit/UIKit.h>
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>

#include "port_console.h"
#include "port_tvos.h"
#include "port_tvos_life.h"
#include "port_tvos_store.h"

extern void portRenderStateBarrier(void); /* video.c */
extern void portAudioSetPaused(int paused); /* audio_pc.c */

@interface IronSightsSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property (strong, nonatomic) UIWindow *window;
@end

@implementation IronSightsSceneDelegate

- (void)sceneWillResignActive:(UIScene *)scene
{
    (void) scene;
    portTvosStoreFlush();
}

- (void)sceneDidEnterBackground:(UIScene *)scene
{
    (void) scene;
    portTvosStoreFlush();
}

- (void)sceneWillEnterForeground:(UIScene *)scene
{
    (void) scene;
    portTvosStoreForeground(); /* a check's purge only (GE_TVOS_PURGE=resume) */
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
    switch (type)
    {
    case SDL_APP_WILLENTERBACKGROUND:
        portTvosLifeEvent(&sLife, PORT_TVOS_WILL_BACKGROUND);
        break;
    case SDL_APP_DIDENTERBACKGROUND:
        portTvosLifeEvent(&sLife, PORT_TVOS_DID_BACKGROUND);
        break;
    case SDL_APP_WILLENTERFOREGROUND:
        portTvosLifeEvent(&sLife, PORT_TVOS_WILL_FOREGROUND);
        break;
    case SDL_APP_DIDENTERFOREGROUND:
        portTvosLifeEvent(&sLife, PORT_TVOS_DID_FOREGROUND);
        break;
    default:
        break;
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
