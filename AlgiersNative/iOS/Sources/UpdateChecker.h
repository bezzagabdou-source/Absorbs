#import <UIKit/UIKit.h>

// In-app "update available" checker — ALGER HOMTI v24.1.0.
// On every launch (1.2 s after the splash), queries the latest GitHub release
// for bezzagabdou-source/Absorbs and compares it against CFBundleShortVersionString.
// If a newer release exists, an Arabic alert appears immediately with a
// one-tap "تحديث الآن" button that opens the release page in the system browser.
// Fails silently (offline, API limits) — never blocks or crashes the game.
@interface AlgerHomtiUpdateChecker : NSObject
+ (void)checkAndPromptIfNeededWithViewController:(UIViewController *)vc;
@end
