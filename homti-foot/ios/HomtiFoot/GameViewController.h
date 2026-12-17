#import <UIKit/UIKit.h>

NS_ASSUME_NONNULL_BEGIN

/// Owns the engine instance, the CADisplayLink frame loop and the present
/// path (engine framebuffer -> CGImage -> CALayer.contents).
///
/// Only this class and HOMTIEngine ever talk to native code; UIKit stays
/// responsible for lifecycle, touch routing and system UI.
@interface HOMTIViewController : UIViewController
@end

NS_ASSUME_NONNULL_END
