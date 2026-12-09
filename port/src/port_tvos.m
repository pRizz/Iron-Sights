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
 * suspended app may be ended without another chance. */
#import <UIKit/UIKit.h>

#include "port_tvos_store.h"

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

@end
