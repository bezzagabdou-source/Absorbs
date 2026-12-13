//
//  RederBallEngine.mm
//  REDER BALL — جسر iOS (Objective-C++) يربط نفس محرك C++ بتطبيق iOS.
//  البناء: أضِف هذا الملف + مجلد engine/ إلى مشروع Xcode (iOS App بلغة Swift/ObjC).
//  IPA: Product → Archive → Distribute App على macOS.
//
#import <Foundation/Foundation.h>
#include "reder/engine.h"

@interface RederBallEngine : NSObject
- (void)resetHome:(int)home away:(int)away;
- (void)step:(float)dt;
- (void)moveX:(float)mx y:(float)my shoot:(BOOL)s power:(float)p pass:(BOOL)pa
         skill:(BOOL)sk tackle:(BOOL)tk sprint:(BOOL)sp;
- (int)packSnapshot:(float *)out capacity:(int)cap;
- (int)pollTypes:(int *)t teams:(int *)m players:(int *)p powers:(float *)pw capacity:(int)cap;
- (int)state;
- (const char *)version;
@end

@implementation RederBallEngine {
    void *ctx;
}
- (instancetype)init {
    self = [super init];
    if (self) ctx = rb_create();
    return self;
}
- (void)dealloc { if (ctx) rb_destroy(ctx); }
- (void)resetHome:(int)home away:(int)away { rb_reset(ctx, home, away); }
- (void)step:(float)dt { rb_step(ctx, dt); }
- (void)moveX:(float)mx y:(float)my shoot:(BOOL)s power:(float)p pass:(BOOL)pa
         skill:(BOOL)sk tackle:(BOOL)tk sprint:(BOOL)sp {
    rb_set_input(ctx, mx, my, s ? 1 : 0, p, pa ? 1 : 0, sk ? 1 : 0, tk ? 1 : 0, sp ? 1 : 0);
}
- (int)packSnapshot:(float *)out capacity:(int)cap { return rb_pack_snapshot(ctx, out, cap); }
- (int)pollTypes:(int *)t teams:(int *)m players:(int *)p powers:(float *)pw capacity:(int)cap {
    return rb_poll_events(ctx, t, m, p, pw, cap);
}
- (int)state { return rb_state(ctx); }
- (const char *)version { return rb_version(); }
@end
