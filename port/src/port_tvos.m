/* The tvOS app's scene delegate (TV-002, scripts/port/apple_tv_tv_002.md).
 *
 * An app built with the tvOS 27 SDK uses UIKit's scene life cycle: its
 * Info.plist (port/tvos/Info.plist.in) names this class, UIKit creates it
 * when it connects the app's one scene, and a window outside that scene is
 * never shown. SDL2 makes the window itself and puts it in the connected
 * scene (scripts/port/tvos/sdl2-scene.patch), so the delegate only holds
 * the window property the protocol expects. UIKit finds the class by name,
 * so nothing in the game refers to it. */
#import <UIKit/UIKit.h>

@interface IronSightsSceneDelegate : UIResponder <UIWindowSceneDelegate>
@property (strong, nonatomic) UIWindow *window;
@end

@implementation IronSightsSceneDelegate
@end
