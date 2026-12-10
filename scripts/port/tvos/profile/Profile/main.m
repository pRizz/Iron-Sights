/* TV-004 Task 1: the smallest tvOS app, built only so that Xcode registers the builder's
 * Apple TV and makes a development profile (scripts/port/tvos_build.py profile); it is never
 * installed. */
#import <UIKit/UIKit.h>

@interface ProfileDelegate : UIResponder <UIApplicationDelegate>
@end

@implementation ProfileDelegate
@end

int main(int argc, char *argv[])
{
    @autoreleasepool {
        return UIApplicationMain(argc, argv, nil, @"ProfileDelegate");
    }
}
