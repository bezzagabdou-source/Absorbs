#import "SceneDelegate.h"
#import "GameViewController.h"

@implementation SceneDelegate

- (void)scene:(UIScene *)scene willConnectToSession:(UISceneSession *)session options:(UISceneConnectionOptions *)connectionOptions {
    (void)session;
    (void)connectionOptions;
    if (![scene isKindOfClass:[UIWindowScene class]]) return;
    UIWindowScene *windowScene = (UIWindowScene *)scene;

    // Official UIKit iOS 15–26 API: NEVER manually swap width/height!
    // initWithWindowScene: binds exact native full-screen landscape bounds automatically on ALL iPhones & iPads!
    UIWindow *win = [[UIWindow alloc] initWithWindowScene:windowScene];
    win.backgroundColor = [UIColor colorWithRed:0.024 green:0.055 blue:0.098 alpha:1.0];
    GameViewController *vc = [[GameViewController alloc] init];
    win.rootViewController = vc;
    self.window = win;
    [win makeKeyAndVisible];
    [UIApplication sharedApplication].idleTimerDisabled = YES;

    if (@available(iOS 16.0, *)) {
        UIWindowSceneGeometryPreferencesIOS *prefs =
            [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscape];
        [windowScene requestGeometryUpdateWithPreferences:prefs errorHandler:^(NSError * _Nonnull error) { (void)error; }];
    }
}

- (void)sceneWillResignActive:(UIScene *)scene {
    (void)scene;
    if ([self.window.rootViewController isKindOfClass:[GameViewController class]]) {
        [(GameViewController *)self.window.rootViewController setGamePaused:YES];
    }
}

- (void)sceneDidBecomeActive:(UIScene *)scene {
    (void)scene;
    if ([self.window.rootViewController isKindOfClass:[GameViewController class]]) {
        [(GameViewController *)self.window.rootViewController setGamePaused:NO];
    }
    if (@available(iOS 16.0, *)) {
        if ([scene isKindOfClass:[UIWindowScene class]]) {
            UIWindowScene *ws = (UIWindowScene *)scene;
            if (ws.interfaceOrientation == UIInterfaceOrientationPortrait ||
                ws.interfaceOrientation == UIInterfaceOrientationPortraitUpsideDown) {
                UIWindowSceneGeometryPreferencesIOS *prefs =
                    [[UIWindowSceneGeometryPreferencesIOS alloc] initWithInterfaceOrientations:UIInterfaceOrientationMaskLandscape];
                [ws requestGeometryUpdateWithPreferences:prefs errorHandler:^(NSError * _Nonnull error) { (void)error; }];
            }
        }
    }
}

@end
