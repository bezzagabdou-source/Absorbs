#import <GLKit/GLKit.h>
#import <AVFoundation/AVFoundation.h>
#import <UIKit/UIKit.h>
#import "iOSRenderer.h"
#import "reder/engine.h"
#import "ControlsView.h"

/**
 * REDER BALL — واجهة اللعبة على iOS:
 * حلقة GLKView + محرك C++ + معلّق عربي (AVSpeechSynthesizer) + تحكم لمس + زوم سينمائي.
 */
@interface GameViewController : GLKViewController <GLKViewDelegate>
@end

@implementation GameViewController {
    iOSRenderer *renderer;
    void *engine;
    ControlsView *controls;
    UILabel *scoreLabel, *clockLabel, *commentaryLabel, *titleLabel;
    AVSpeechSynthesizer *speech;
    float snapArr[14 + 90];
    float timeScale, zoomT;
    int zoomKind;
    float worldTime, hudAcc, lastDt;
    int lastA, lastB;
    NSTimeInterval lastSpeak;
    BOOL over;
}

- (void)viewDidLoad {
    [super viewDidLoad];

    GLKView *glk = (GLKView *)self.view;
    glk.context = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES2];
    glk.delegate = self;
    glk.drawableDepthFormat = GLKViewDrawableDepthFormat24;
    self.preferredFramesPerSecond = 60;
    [EAGLContext setCurrentContext:glk.context];

    renderer = new iOSRenderer();
    renderer->init();

    engine = rb_create();
    rb_reset(engine, 0, 1);
    rb_set_controlled(engine, 3);
    timeScale = 1.f; zoomT = 0; zoomKind = 0; worldTime = 0; hudAcc = 0;
    lastA = lastB = 0; over = NO; lastSpeak = 0;

    speech = [[AVSpeechSynthesizer alloc] init];

    // ---- HUD ----
    scoreLabel = [self labelWithSize:26 color:[UIColor whiteColor]];
    clockLabel = [self labelWithSize:18 color:[UIColor colorWithRed:1 green:0.83 blue:0.31 alpha:1]];
    commentaryLabel = [self labelWithSize:16 color:[UIColor colorWithRed:1 green:0.88 blue:0.51 alpha:1]];
    commentaryLabel.backgroundColor = [UIColor colorWithWhite:0.04 alpha:0.75];
    commentaryLabel.textAlignment = NSTextAlignmentCenter;
    commentaryLabel.numberOfLines = 2;
    titleLabel = [self labelWithSize:56 color:[UIColor whiteColor]];
    titleLabel.text = @"REDER BALL";
    titleLabel.font = [UIFont boldSystemFontOfSize:56];
    titleLabel.textAlignment = NSTextAlignmentCenter;
    [titleLabel setShadowColor:[UIColor colorWithRed:1 green:0.24 blue:0 alpha:1]];
    [titleLabel setShadowOffset:CGSizeMake(0, 0)];

    [self.view addSubview:scoreLabel];
    [self.view addSubview:clockLabel];
    [self.view addSubview:commentaryLabel];
    [self.view addSubview:titleLabel];

    // ---- تحكم ----
    controls = [[ControlsView alloc] initWithFrame:self.view.bounds];
    controls.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [self.view addSubview:controls];

    commentaryLabel.text = @"مرحباً بك في ريدر بول — ليولة المباراة تنطلق!";
    [self speak:@"مرحباً بك في ريدر بول. ليولة المباراة تنطلق الآن!"];

    // اختفاء العنوان السينمائي
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(2.6 * NSEC_PER_SEC)),
                   dispatch_get_main_queue(), ^{
        [UIView animateWithDuration:0.8 animations:^{
            self->titleLabel.alpha = 0;
        }];
    });
}

- (UILabel *)labelWithSize:(CGFloat)size color:(UIColor *)color {
    UILabel *l = [[UILabel alloc] init];
    l.font = [UIFont boldSystemFontOfSize:size];
    l.textColor = color;
    l.textAlignment = NSTextAlignmentCenter;
    l.text = @"—";
    return l;
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    CGRect b = self.view.bounds;
    scoreLabel.frame = CGRectMake(CGRectGetMidX(b) - 130, 8, 260, 34);
    clockLabel.frame = CGRectMake(CGRectGetWidth(b) - 150, 12, 140, 28);
    commentaryLabel.frame = CGRectMake(12, CGRectGetHeight(b) - 96, CGRectGetWidth(b) - 24, 40);
    titleLabel.frame = CGRectMake(0, CGRectGetMidY(b) - 60, CGRectGetWidth(b), 80);
    controls.frame = b;
}

// ============================ الحلقة ============================
- (void)update {
    float dt = (float)MIN(self.timeSinceLastUpdate, 0.05);
    if (dt <= 0) dt = 0.016f;
    worldTime += dt;
    lastDt = dt;

    // زوم سينمائي بطيء
    if (zoomT > 0) {
        zoomT -= dt;
        timeScale = (zoomKind == 2) ? 0.28f : 0.38f;
    } else {
        timeScale = 1.f;
        zoomKind = 0;
    }

    // تحكم
    BOOL pass = controls.passBtn; controls.passBtn = NO;
    BOOL skill = controls.skillBtn; controls.skillBtn = NO;
    if (controls.switchPending) { controls.switchPending = NO; [self autoSwitch]; }
    rb_set_input(engine, controls.moveX, controls.moveY,
                 controls.shoot ? 1 : 0, controls.power,
                 pass ? 1 : 0, skill ? 1 : 0,
                 controls.tackleBtn ? 1 : 0, controls.sprintBtn ? 1 : 0);
    rb_step(engine, dt * timeScale);

    int need = rb_pack_snapshot(engine, snapArr, 14 + 90);
    if (need > 0) {
        int tT[64], tM[64], tP[64];
        float tW[64];
        int n = rb_poll_events(engine, tT, tM, tP, tW, 64);
        for (int i = 0; i < n; ++i) [self onEvent:tT[i] team:tM[i] player:tP[i] power:tW[i]];
        hudAcc += dt;
        if (hudAcc > 0.15f) {
            hudAcc = 0;
            int a = (int)snapArr[0], b = (int)snapArr[1];
            lastA = a; lastB = b;
            int secs = ((int)snapArr[2]) % 300;
            scoreLabel.text = [NSString stringWithFormat:@"%d  -  %d", a, b];
            clockLabel.text = [NSString stringWithFormat:@"%02d:%02d  ش%d",
                               secs / 60, secs % 60, (int)snapArr[4]];
        }
    }
}

- (void)glkView:(GLKView *)view drawInRect:(CGRect)rect {
    (void)rect;
    int controlled = (int)snapArr[11];
    renderer->draw(snapArr, lastDt, worldTime, zoomKind, 0, 1, controlled);
    (void)view;
}

// ============================ الأحداث والتعليق ============================
- (void)onEvent:(int)type team:(int)team player:(int)player power:(float)power {
    (void)player;
    switch (type) {
        case 2: { // GOAL
            NSString *side = (team == 0) ? @"الأول" : @"الثاني";
            NSString *line = [NSString stringWithFormat:
                @"جوووووووووووووووووول! هدف للفريق %@! النتيجة %d مقابل %d!",
                side, lastA, lastB];
            commentaryLabel.text = @"⚽ هدف رائع!";
            [self speak:line];
            zoomKind = 2; zoomT = 2.4f;
            [[UINotificationFeedbackGenerator new] notificationOccurred:
                UINotificationFeedbackTypeSuccess];
            break;
        }
        case 3: // SHOT
            zoomKind = 1; zoomT = MAX(zoomT, 1.1f);
            if (power > 0.7f) {
                commentaryLabel.text = @"تسديدة قوية نحو المرمى!";
                [self speak:@"تسديدة قوية! راجع الكرة..."];
            }
            break;
        case 4: // SAVE
            commentaryLabel.text = @"تصدّي مذهل من الحارس!";
            [self speak:@"تصدٍ رائع من الحارس، حارسة فوق العادة!"];
            zoomKind = 1; zoomT = MAX(zoomT, 0.8f);
            break;
        case 5: // TACKLE
            commentaryLabel.text = @"تدخل نظيف!";
            break;
        case 6: // FOUL
            commentaryLabel.text = @"خطأ — الحكم يعلن الخطأ";
            [self speak:@"خطأ! الحكم يعلن الخطأ دون تردد."];
            break;
        case 8: // POST
            commentaryLabel.text = @"القائم! ما أشدّ الحظ";
            [self speak:@"القائم! الكرة ارتطمت بالقائم وخرجت."];
            break;
        case 11: // SKILL
            commentaryLabel.text = @"مراوغة ساحرة!";
            [self speak:@"مراوغة رائعة! يمرّر الخصم بمهارة."];
            break;
        case 7: // OUT
            commentaryLabel.text = @"كرة خارج الملعب";
            break;
        case 9: // HALFTIME
            commentaryLabel.text = @"نهاية الشوط الأول";
            [self speak:[NSString stringWithFormat:
                @"نهاية الشوط الأول. النتيجة %d مقابل %d.", lastA, lastB]];
            break;
        case 10: // FULLTIME
            over = YES;
            commentaryLabel.text = @"صافرة النهاية!";
            [self speak:[NSString stringWithFormat:
                @"صافرة النهاية! انتهت المباراة بنتيجة %d مقابل %d.", lastA, lastB]];
            break;
        default: break;
    }
}

- (void)autoSwitch {
    int best = -1;
    float bd = 1e9f;
    float bx = snapArr[5], bz = snapArr[7];
    int n = (int)snapArr[13];
    for (int i = 0; i < n; ++i) {
        float *p = &snapArr[14 + i * 9];
        if (p[6] != 0.f || p[7] == 1.f) continue; // فريق 0 وغير حارس
        float d = (p[0] - bx) * (p[0] - bx) + (p[2] - bz) * (p[2] - bz);
        if (d < bd) { bd = d; best = i; }
    }
    if (best >= 0) rb_set_controlled(engine, best);
}

- (void)speak:(NSString *)text {
    NSTimeInterval now = CFAbsoluteTimeGetCurrent();
    if (now - lastSpeak < 1.3) return;
    lastSpeak = now;
    AVSpeechUtterance *u = [AVSpeechUtterance speechUtteranceWithString:text];
    u.rate = AVSpeechUtteranceDefaultSpeechRate * 1.06f;
    for (NSString *lang in @[ @"ar-DZ", @"ar-SA", @"ar-EG", @"ar" ]) {
        if ([speech isLanguageAvailable:lang]) {
            u.voice = [AVSpeechSynthesisVoice voiceWithLanguage:lang];
            break;
        }
    }
    [speech speakUtterance:u];
}

- (void)dealloc {
    [speech stopSpeakingAtBoundary:AVSpeechBoundaryImmediate];
    if (engine) rb_destroy(engine);
    delete renderer;
}

@end
