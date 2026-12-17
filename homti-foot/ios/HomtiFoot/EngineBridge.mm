#import "EngineBridge.h"

#include "bindings/c_api.h"

@implementation HOMTIEngine {
    homti_engine *_engine;
    int _width;
    int _height;
}

- (nullable instancetype)initWithWidth:(int)width height:(int)height tier:(int)tier {
    self = [super init];
    if (self == nil) {
        return nil;
    }
    _width = width;
    _height = height;
    _engine = engine_create(width, height, tier);
    if (_engine == NULL) {
        return nil;
    }
    return self;
}

- (void)dealloc {
    engine_destroy(_engine);
    _engine = NULL;
}

- (int)width {
    return _width;
}

- (int)height {
    return _height;
}

- (void)resizeWidth:(int)width height:(int)height {
    if (_engine == NULL || width <= 0 || height <= 0) {
        return;
    }
    _width = width;
    _height = height;
    engine_resize(_engine, width, height);
}

- (void)stepWithDelta:(double)frameDtSeconds {
    engine_step(_engine, frameDtSeconds);
}

- (void)touchDown:(int)fingerId x:(float)x y:(float)y {
    engine_touch_down(_engine, fingerId, x, y);
}

- (void)touchMove:(int)fingerId x:(float)x y:(float)y {
    engine_touch_move(_engine, fingerId, x, y);
}

- (void)touchUp:(int)fingerId x:(float)x y:(float)y {
    engine_touch_up(_engine, fingerId, x, y);
}

- (void)setTier:(int)tier {
    engine_set_tier(_engine, tier);
}

- (int)tier {
    return engine_tier(_engine);
}

- (void)setOverlayEnabled:(BOOL)enabled {
    engine_set_overlay(_engine, enabled ? 1 : 0);
}

- (int)readPixelsInto:(uint32_t *)out capacityBytes:(int)capacityBytes {
    return engine_read_pixels(_engine, out, capacityBytes);
}

@end
