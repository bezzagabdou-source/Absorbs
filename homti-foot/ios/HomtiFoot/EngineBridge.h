#import <Foundation/Foundation.h>

NS_ASSUME_NONNULL_BEGIN

/// Objective-C++ wrapper over the engine's stable C ABI (c_api.h).
///
/// Mirrors the Android EngineBridge one-for-one: same responsibilities, same
/// "no game state in the shell" rule. The implementation lives in
/// EngineBridge.mm and only forwards primitives across the boundary.
@interface HOMTIEngine : NSObject

- (nullable instancetype)initWithWidth:(int)width height:(int)height tier:(int)tier;

@property(nonatomic, readonly) int width;
@property(nonatomic, readonly) int height;

- (void)resizeWidth:(int)width height:(int)height;
- (void)stepWithDelta:(double)frameDtSeconds;

- (void)touchDown:(int)fingerId x:(float)x y:(float)y;
- (void)touchMove:(int)fingerId x:(float)x y:(float)y;
- (void)touchUp:(int)fingerId x:(float)x y:(float)y;

- (void)setTier:(int)tier;
- (int)tier;
- (void)setOverlayEnabled:(BOOL)enabled;

/// Copies the RGBA8 framebuffer into `out`. Returns bytes written, 0 on
/// failure. `capacityBytes` must be at least width*height*4.
- (int)readPixelsInto:(uint32_t *)out capacityBytes:(int)capacityBytes;

@end

NS_ASSUME_NONNULL_END
