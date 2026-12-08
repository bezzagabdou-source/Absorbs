#import "AppDelegate.h"
#import "GameViewController.h"

@implementation AppDelegate

- (BOOL)application:(UIApplication *)application didFinishLaunchingWithOptions:(NSDictionary *)launchOptions {
    (void)application;
    (void)launchOptions;

    CGRect fullBounds = [UIScreen mainScreen].bounds;
    // Ensure landscape dimensions on initial creation so there is ZERO small/letterboxed frame!
    if (fullBounds.size.height > fullBounds.size.width) {
        fullBounds = CGRectMake(0, 0, fullBounds.size.height, fullBounds.size.width);
    }
    self.window = [[UIWindow alloc] initWithFrame:fullBounds];
    self.window.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.window.backgroundColor = [UIColor colorWithRed:0.024 green:0.055 blue:0.098 alpha:1.0];

    GameViewController *vc = [[GameViewController alloc] init];
    self.window.rootViewController = vc;
    [self.window makeKeyAndVisible];
    [UIApplication sharedApplication].idleTimerDisabled = YES;

    if (@available(iOS 16.0, *)) {
        UIWindowScene *scene = self.window.windowScene;
        if (scene) {
            UIWindowSceneGeometryPreferencesIOS *prefs =
                [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscape];
            [scene requestGeometryUpdateWithPreferences:prefs errorHandler:^(NSError * _Nonnull error) { (void)error; }];
        }
    }
    return YES;
}

- (UIInterfaceOrientationMask)application:(UIApplication *)application supportedInterfaceOrientationsForWindow:(UIWindow *)window {
    (void)application;
    (void)window;
    return UIInterfaceOrientationMaskLandscape;
}

- (void)applicationWillResignActive:(UIApplication *)application {
    (void)application;
    if ([self.window.rootViewController isKindOfClass:[GameViewController class]]) {
        [(GameViewController *)self.window.rootViewController setGamePaused:YES];
    }
}

- (void)applicationDidBecomeActive:(UIApplication *)application {
    (void)application;
    if ([self.window.rootViewController isKindOfClass:[GameViewController class]]) {
        [(GameViewController *)self.window.rootViewController setGamePaused:NO];
    }
}

@end
