#import <UIKit/UIKit.h>

// Plain UIViewController hosting an AutoLayout edge-to-edge GLKView + 60 FPS CADisplayLink.
// Guarantees 100% full-screen landscape bounds with ZERO half-screen cropping on every iPhone & iPad!
@interface GameViewController : UIViewController
- (void)setGamePaused:(BOOL)paused;
@end
