#import "ControlsView.h"
#import <QuartzCore/QuartzCore.h>

@implementation ControlsView {
    UITouch *joyTouch, *shootTouch;
    CGPoint joyCenter, joyDelta;
    BOOL joyActive;
    NSTimeInterval shootStart;
    // سماحية: بعد ترك زر التسديد تبقى القوة 350ms ليلمس اللاعب الكرة
    BOOL pendingShot;
    float pendingPower;
    NSTimeInterval pendingUntil;
    CADisplayLink *link;
    CGRect rShoot, rPass, rSkill, rTackle, rSprint, rSwitch;
}

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.multipleTouchEnabled = YES;
        link = [CADisplayLink displayLinkWithTarget:self selector:@selector(tick)];
        [link addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
    }
    return self;
}

- (void)dealloc { [link invalidate]; }

- (void)layoutRects {
    CGFloat w = self.bounds.size.width, h = self.bounds.size.height;
    CGFloat r = MIN(w, h) * 0.105f, m = MIN(w, h) * 0.045f;
    joyCenter = CGPointMake(r + 40, h - r - 40);
    rShoot = CGRectMake(w - m - r * 2, h - m - r * 2, r * 2, r * 2);
    rPass  = CGRectMake(CGRectGetMinX(rShoot) - r * 2.4f, CGRectGetMinY(rShoot) + r * 0.35f,
                        r * 2, r * 2);
    rSkill = CGRectMake(CGRectGetMinX(rShoot) - r * 2.4f, CGRectGetMinY(rShoot) - r * 2.25f,
                        r * 2, r * 2);
    rTackle = CGRectMake(CGRectGetMinX(rShoot) - r * 4.7f, CGRectGetMinY(rShoot) + r * 0.35f,
                         r * 2, r * 2);
    rSprint = CGRectMake(w - m - r * 2, h - m - r * 4.4f, r * 2, r * 2);
    rSwitch = CGRectMake(CGRectGetMinX(rShoot) - r * 4.7f, h - m - r * 2.1f, r * 2, r * 2);
}

- (void)tick {
    NSTimeInterval now = CACurrentMediaTime();
    if (pendingShot) {
        if (now > pendingUntil) {
            pendingShot = NO;
            if (!self.shoot) self.power = 0;
        } else if (shootTouch == nil) {
            self.shoot = YES;
            self.power = pendingPower;
        }
    }
    if (shootTouch) {
        float held = (float)((now - shootStart) / 0.7);
        self.power = MIN(1.f, 0.15f + held);
    }
    [self setNeedsDisplay];
}

- (void)drawRect:(CGRect)rect {
    [self layoutRects];
    CGContextRef c = UIGraphicsGetCurrentContext();

    // عصا الاتجاه
    CGFloat jr = MIN(self.bounds.size.width, self.bounds.size.height) * 0.13f;
    CGContextSetFillColorWithColor(c, [[UIColor colorWithWhite:1 alpha:0.33] CGColor]);
    CGContextFillEllipseInRect(c, CGRectMake(joyCenter.x - jr, joyCenter.y - jr, jr * 2, jr * 2));
    CGContextSetFillColorWithColor(c, [[UIColor colorWithWhite:1 alpha:0.65] CGColor]);
    CGFloat kr = jr * 0.4f;
    CGPoint kc = CGPointMake(joyCenter.x + joyDelta.x, joyCenter.y + joyDelta.y);
    CGContextFillEllipseInRect(c, CGRectMake(kc.x - kr, kc.y - kr, kr * 2, kr * 2));

    NSDictionary *attrs = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:14],
        NSForegroundColorAttributeName: [UIColor whiteColor]
    };
    [self btn:c rect:rShoot title:@"تسديد" color:[UIColor colorWithRed:0.3 green:0.7 blue:0.31 alpha:0.9]];
    [self btn:c rect:rPass  title:@"تمرير" color:[UIColor colorWithRed:0.13 green:0.59 blue:0.95 alpha:0.9]];
    [self btn:c rect:rSkill title:@"مراوغة" color:[UIColor colorWithRed:0.61 green:0.15 blue:0.69 alpha:0.9]];
    [self btn:c rect:rTackle title:@"تدخل" color:[UIColor colorWithRed:0.96 green:0.26 blue:0.21 alpha:0.9]];
    [self btn:c rect:rSprint title:@"سرعة" color:[UIColor colorWithRed:1 green:0.6 blue:0 alpha:0.9]];
    [self btn:c rect:rSwitch title:@"تبديل" color:[UIColor colorWithRed:0.38 green:0.49 blue:0.55 alpha:0.9]];

    // شريط قوة التسديد
    if (self.shoot && self.power > 0) {
        CGContextSetFillColorWithColor(c, [[UIColor colorWithWhite:0 alpha:0.35] CGColor]);
        CGContextFillEllipseInRect(c, rShoot);
        CGFloat barH = (rShoot.size.height - 20) * self.power;
        UIColor *pc = self.power > 0.8f ? [UIColor redColor] : [UIColor yellowColor];
        CGContextSetFillColorWithColor(c, pc.CGColor);
        CGContextFillRect(c, CGRectMake(CGRectGetMinX(rShoot) + 8,
                                        CGRectGetMaxY(rShoot) - 14 - barH,
                                        rShoot.size.width - 16, barH));
    }
    (void)attrs;
}

- (void)btn:(CGContextRef)c rect:(CGRect)r title:(NSString*)t color:(UIColor*)col {
    CGContextSetFillColorWithColor(c, col.CGColor);
    CGContextFillEllipseInRect(c, r);
    NSDictionary *a = @{
        NSFontAttributeName: [UIFont boldSystemFontOfSize:r.size.height * 0.28f],
        NSForegroundColorAttributeName: [UIColor whiteColor]
    };
    CGSize sz = [t sizeWithAttributes:a];
    [t drawAtPoint:CGPointMake(CGRectGetMidX(r) - sz.width / 2,
                               CGRectGetMidY(r) - sz.height / 2) withAttributes:a];
}

// ------------------------------ touch ------------------------------
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self layoutRects];
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (!joyTouch && p.x < self.bounds.size.width * 0.45f) {
            joyTouch = t; joyActive = YES; [self updateJoy:p];
        } else if (!shootTouch && CGRectContainsPoint(rShoot, p)) {
            shootTouch = t;
            shootStart = CACurrentMediaTime();
            pendingShot = NO;
            self.shoot = YES;
            self.power = 0.15f;
        } else if (CGRectContainsPoint(rPass, p)) self.passBtn = YES;
        else if (CGRectContainsPoint(rSkill, p)) self.skillBtn = YES;
        else if (CGRectContainsPoint(rTackle, p)) self.tackleBtn = YES;
        else if (CGRectContainsPoint(rSprint, p)) self.sprintBtn = !self.sprintBtn;
        else if (CGRectContainsPoint(rSwitch, p)) self.switchPending = YES;
    }
    (void)event;
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    for (UITouch *t in touches) {
        if (t == joyTouch) [self updateJoy:[t locationInView:self]];
        else if (t == shootTouch) {
            CGPoint p = [t locationInView:self];
            if (!CGRectContainsPoint(rShoot, p)) {
                // سحب خارج الزر يلغي الشحن
                shootTouch = nil;
                self.shoot = NO;
                self.power = 0;
            }
        }
    }
    (void)event;
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    for (UITouch *t in touches) {
        if (t == joyTouch) {
            joyTouch = nil; joyActive = NO; joyDelta = CGPointZero;
            self.moveX = self.moveY = 0;
        } else if (t == shootTouch) {
            pendingShot = YES;
            pendingPower = MAX(0.35f, self.power);
            pendingUntil = CACurrentMediaTime() + 0.35;
            shootTouch = nil;
            self.shoot = NO;
            self.power = 0;
        }
        if (t == nil) break;
    }
    (void)event;
}

- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    [self touchesEnded:touches withEvent:event];
}

- (void)updateJoy:(CGPoint)p {
    CGFloat dx = p.x - joyCenter.x, dy = p.y - joyCenter.y;
    CGFloat jr = MIN(self.bounds.size.width, self.bounds.size.height) * 0.13f;
    CGFloat d = sqrt(dx * dx + dy * dy);
    if (d > jr) { dx = dx / d * jr; dy = dy / d * jr; }
    joyDelta = CGPointMake(dx, dy);
    self.moveX = (float)(dx / jr);
    self.moveY = (float)(dy / jr);
}

@end
