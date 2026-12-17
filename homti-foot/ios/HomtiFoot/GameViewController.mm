#import "GameViewController.h"
#import "EngineBridge.h"

#import <QuartzCore/QuartzCore.h>

@implementation HOMTIViewController {
    HOMTIEngine *_engine;
    CADisplayLink *_displayLink;
    CFTimeInterval _lastTimestamp;

    CGContextRef _bitmapContext;
    uint32_t *_pixels;
    int _pixelWidth;
    int _pixelHeight;
    CGFloat _contentScale;

    NSMapTable<UITouch *, NSNumber *> *_touchIds;
    int _nextTouchId;
}

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = [UIColor blackColor];
    // The engine framebuffer becomes the layer's contents; aspect-fit keeps
    // the 16:9 street visible on any device without letterbox math here.
    self.view.layer.contentsGravity = kCAGravityResizeAspect;
    self.view.layer.magnificationFilter = kCAFilterLinear;

    _touchIds = [NSMapTable strongToStrongObjectsMapTable];
    _nextTouchId = 0;
    _contentScale = UIScreen.mainScreen.nativeScale;
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self ensureEngine];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    _lastTimestamp = 0;
    _displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(onFrame:)];
    [_displayLink addToRunLoop:NSRunLoop.mainRunLoop forMode:NSRunLoopCommonModes];
}

- (void)viewWillDisappear:(BOOL)animated {
    [super viewWillDisappear:animated];
    [_displayLink invalidate];
    _displayLink = nil;
}

- (void)dealloc {
    [_displayLink invalidate];
    if (_bitmapContext != NULL) {
        CGContextRelease(_bitmapContext);
        _bitmapContext = NULL;
    }
    free(_pixels);
    _pixels = NULL;
    // HOMTIEngine's dealloc destroys the engine
}

#pragma mark - engine lifecycle

- (void)ensureEngine {
    const int width = (int)lround(self.view.bounds.size.width * _contentScale);
    const int height = (int)lround(self.view.bounds.size.height * _contentScale);
    if (width <= 0 || height <= 0) {
        return;
    }
    if (_engine == nil) {
        // Low tier until the governor measures the device (docs/GDD.md §10)
        _engine = [[HOMTIEngine alloc] initWithWidth:width height:height tier:0];
        if (_engine == nil) {
            NSLog(@"HOMTI FOOT: engine_create failed");
            return;
        }
        [_engine setOverlayEnabled:YES];
    } else if (_engine.width != width || _engine.height != height) {
        [_engine resizeWidth:width height:height];
    }
    [self ensureBitmapWidth:width height:height];
}

- (void)ensureBitmapWidth:(int)width height:(int)height {
    if (_bitmapContext != NULL && _pixelWidth == width && _pixelHeight == height) {
        return;
    }
    if (_bitmapContext != NULL) {
        CGContextRelease(_bitmapContext);
        _bitmapContext = NULL;
    }
    free(_pixels);
    _pixels = static_cast<uint32_t *>(malloc((size_t)width * (size_t)height * 4u));
    _pixelWidth = width;
    _pixelHeight = height;
    if (_pixels == NULL) {
        return;
    }
    CGColorSpaceRef space = CGColorSpaceCreateDeviceRGB();
    // RGBA8, 8 bits per component, big-endian 32 bit pixels: exactly the
    // layout engine_read_pixels produces.
    _bitmapContext = CGBitmapContextCreate(_pixels, (size_t)width, (size_t)height, 8,
                                           (size_t)width * 4u, space,
                                           kCGImageAlphaLast | kCGBitmapByteOrder32Big);
    CGColorSpaceRelease(space);
}

#pragma mark - frame loop

- (void)onFrame:(CADisplayLink *)link {
    if (_engine == nil) {
        return;
    }
    const CFTimeInterval now = link.timestamp;
    double dt = (_lastTimestamp > 0.0) ? (now - _lastTimestamp) : (1.0 / 60.0);
    _lastTimestamp = now;
    if (dt > 0.25) {
        dt = 0.25;  // never spiral after a stall, mirrors the FixedStep clamp
    }
    if (dt < 0.0) {
        dt = 0.0;
    }

    [_engine stepWithDelta:dt];
    [self present];
}

- (void)present {
    if (_engine == nil || _bitmapContext == NULL || _pixels == NULL) {
        return;
    }
    const int bytes =
        [_engine readPixelsInto:_pixels
                  capacityBytes:_pixelWidth * _pixelHeight * 4];
    if (bytes <= 0) {
        return;
    }
    CGImageRef image = CGBitmapContextCreateImage(_bitmapContext);
    if (image == NULL) {
        return;
    }
    self.view.layer.contents = (__bridge id)image;
    CGImageRelease(image);
}

#pragma mark - touch

- (void)dispatchTouches:(NSSet<UITouch *> *)touches started:(BOOL)started {
    if (_engine == nil) {
        return;
    }
    for (UITouch *touch in touches) {
        NSNumber *finger = [_touchIds objectForKey:touch];
        if (finger == nil) {
            if (!started) {
                continue;
            }
            finger = @(_nextTouchId++);
            [_touchIds setObject:finger forKey:touch];
        }
        const CGPoint p = [touch locationInView:self.view];
        const float x = (float)(p.x * _contentScale);
        const float y = (float)(p.y * _contentScale);
        if (started) {
            [_engine touchDown:finger.intValue x:x y:y];
        } else {
            [_engine touchUp:finger.intValue x:x y:y];
            [_touchIds removeObjectForKey:touch];
        }
    }
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self dispatchTouches:touches started:YES];
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    if (_engine == nil) {
        return;
    }
    for (UITouch *touch in touches) {
        NSNumber *finger = [_touchIds objectForKey:touch];
        if (finger == nil) {
            continue;
        }
        const CGPoint p = [touch locationInView:self.view];
        [_engine touchMove:finger.intValue
                         x:(float)(p.x * _contentScale)
                         y:(float)(p.y * _contentScale)];
    }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self dispatchTouches:touches started:NO];
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self dispatchTouches:touches started:NO];
}

@end
