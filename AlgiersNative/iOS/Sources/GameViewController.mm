#import "GameViewController.h"
#import "GameAudioIOS.h"
#import <QuartzCore/QuartzCore.h>
#ifndef GLES_SILENCE_DEPRECATION
#  define GLES_SILENCE_DEPRECATION 1
#endif
#import <OpenGLES/ES3/gl.h>

#include "EngineBridgeIOS.h"
#include "GlbLoaderIOS.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {

static const char* kTexBases[57] = {
    "textures/T_Algiers_AsphaltReal_D",      // 0
    "textures/T_Algiers_GraffitiMural_D",    // 1
    "textures/T_Algiers_GraffitiStreet2_D",  // 2
    "textures/T_Maghrebi_Zellige_Mosque_D",  // 3
    "textures/T_Algiers_Shopfront_Cafe_D",   // 4
    "textures/T_Plate_DZ16_Front_White",     // 5
    "textures/T_Plate_DZ16_Rear_Yellow",     // 6
    "textures/T_Plate_TMAX_DZ16_Yellow",     // 7
    "textures/T_Maqam_Travertine_D",         // 8
    "textures/T_Algiers_PlazaGranite_D",     // 9
    "textures/T_Algiers_MedGrass_D",         // 10
    "textures/T_Algiers_LimestonePlaster_D", // 11
    "textures/T_Algiers_Mashrabiya_D",       // 12
    "textures/T_Ad_Algiers_Soda_D",          // 13
    "textures/T_Ad_Algiers_Telecom_D",       // 14
    "textures/T_Ad_Algiers_Mobilis_D",       // 15
    "textures/T_Ad_Algiers_Ooredoo_D",       // 16
    "textures/T_Sign_Algiers_Road_D",        // 17
    "textures/T_Lacoste_Logo_D",             // 18
    "textures/T_Human_Face_Algerian_D",      // 19
    "textures/T_Lacoste_Tracksuit_D",        // 20
    "textures/T_Mosque_Carpet_D",            // 21
    "textures/T_Mosque_Calligraphy_D",       // 22
    "textures/T_Mosque_StainedGlass_D",      // 23
    "textures/T_Window_Algiers_Haussmann_D", // 24
    "textures/T_Window_Algiers_Casbah_D",    // 25
    "textures/T_Window_Algiers_Modern_D",    // 26
    "textures/T_Graffiti_Alger_Homti_D",     // 27
    "textures/T_Graffiti_Casbah_Art_D",      // 28
    "textures/T_TMAX_TFT_D",                 // 29
    "textures/T_DGSN_Police_Sign_D",         // 30
    "textures/T_AlgerHomti_Logo",            // 31
    "textures/T_Algerian_Brick_Yajour_D",    // 32
    "textures/T_Algerian_Roof_Qarmoud_D",    // 33
    "textures/T_Mosque_Marble_Mihrab_D",     // 34
    "textures/T_Algiers_Facade_Rich_D",      // 35
    "textures/T_Mosque_Minaret_Sebka_D",     // 36
    "textures/T_Algerian_Qamis_D",           // 37
    "textures/T_Cafe_Chaabi_Mural_D",        // 38
    "textures/T_Cafe_Casbah_Painting_D",     // 39
    "textures/T_Cafe_Chaabi_Musicians_D",    // 40
    "textures/T_Cafe_Zellige_Floor_D",       // 41
    "textures/T_Dz_CommuneSign",             // 42
    "textures/T_Dz_StopSign",                // 43
    "textures/T_Dz_SidewalkTile",            // 44
    "textures/T_Dz_WeatheredPlaster",        // 45
    "textures/T_Lama_Lacoste_Back",          // 46
    "textures/T_Algeria_Flag_Cloth_D",       // 47
    "textures/T_Hanout_AmmiOmar_D",          // 48
    "textures/T_Algiers_Ground_Real_D",      // 49
    "textures/T_Algiers_Asphalt_Cracked_D",  // 50
    "textures/T_Algiers_Wall_Street_D",      // 51
    "textures/T_Dz_Houma_Signs_D",           // 52
    "textures/T_Dz_Houma_Signs2_D",          // 53
    "textures/T_Dz_Clay_Plaster_D",          // 54
    "textures/T_Dz_Club_Mural_1",            // 55
    "textures/T_Dz_Club_Mural_2"             // 56
};

static const int kCriticalSlots[] = { 0, 8, 9, 10, 11, 24, 35, 49, 55, 56 };

struct ClassicVehEntry {
    int slot;
    int cat; // 1=moto, 4=DZ/CC0
    const char* titleAr;
    const char* thumb;
};

static const ClassicVehEntry kClassicVehicles[41] = {
    {0,  1, "ياماها TMAX 560 Tech MAX",    "moto_tmax.jpg"},
    {34, 1, "سكوتر VMS Driver 150",        "moto_driver.jpg"},
    {35, 1, "سكوتر VMS Coxi 115",          "moto_coxi.jpg"},
    {36, 1, "سكوتر VMS Jockey 125",        "moto_jockey.jpg"},
    {31, 1, "دراجة رياضية زرقاء",          "moto_jockey.jpg"},
    {32, 1, "دراجة الأمن الوطني DGSN",     "moto_police.jpg"},
    {33, 1, "سكوتر مديني أسود",            "moto_coxi.jpg"},
    {1,  4, "طاكسي العاصمة صفراء 16",      "car_taxi.jpg"},
    {3,  4, "فولكسفاغن غولف 7 GTI",        "car_golf7.jpg"},
    {4,  4, "رونو كليو 4 GT Line",         "car_clio4.jpg"},
    {5,  4, "بيجو 208 الحديثة",            "car_peugeot208.jpg"},
    {6,  4, "داسيا سانديرو ستيبواي",       "car_sandero.jpg"},
    {2,  4, "رونو سيمبول رمادية",          "car_symbol.jpg"},
    {40, 4, "رباعية الأمن الوطني 1548",    "car_bri_suv.jpg"},
    {7,  4, "سيارة الأمن الوطني DGSN",     "car_police_dz.jpg"},
    {8,  4, "رباعية BRI للشرطة",           "car_bri_suv.jpg"},
    {9,  4, "مرسيدس فاخرة C-Class",        "car_symbol.jpg"},
    {10, 4, "بي إم دبليو 3-Series",        "car_sedan_blue.jpg"},
    {11, 4, "أودي سيدان A4",               "car_peugeot208.jpg"},
    {12, 4, "داسيا داستر 4x4",             "car_sandero.jpg"},
    {13, 4, "تويوتا هايلكس",               "car_sandero.jpg"},
    {14, 4, "رونو كانغو 16",               "car_peugeot208.jpg"},
    {15, 4, "فورغون توصيل أبيض",           "car_golf7.jpg"},
    {16, 4, "كوبيه رياضية البهجة",         "car_clio4.jpg"},
    {17, 4, "هوندا سيفيك رياضية",          "car_clio4.jpg"},
    {18, 4, "تويوتا كورولا كلاسيك",        "car_symbol.jpg"},
    {19, 4, "رباعية سوداء VIP",            "car_vip_black.jpg"},
    {20, 4, "حافلة إيتوزا ETUSA",          "car_sedan_blue.jpg"},
    {21, 4, "إسعاف الحماية المدنية",       "car_golf7.jpg"},
    {22, 4, "فاست باك فاخرة CLA",          "car_peugeot208.jpg"},
    {23, 4, "كوبيه حمراء فاخرة",           "car_clio4.jpg"},
    {24, 4, "هايبركار البهجة زرقاء",       "car_hyper_blue.jpg"},
    {25, 4, "هاتشباك تيربو سوداء",         "car_turbo_black.jpg"},
    {26, 4, "سيارة فارهة فضية GT",         "car_peugeot208.jpg"},
    {27, 4, "رباعية رياضية بيضاء",         "car_golf7.jpg"},
    {28, 4, "كلاسيكية جزائرية عتيقة",      "car_symbol.jpg"},
    {29, 4, "مدرعة BRI رباعية",            "car_bri_suv.jpg"},
    {30, 4, "طاكسي كلاسيكية قديمة",        "car_taxi.jpg"},
    {37, 4, "سيدان زرقاء أصلية (CC0)",     "car_sedan_blue.jpg"},
    {38, 4, "هاتشباك فضية 5 أبواب",        "car_peugeot208.jpg"},
    {39, 4, "فورغون العاصمة أبيض",         "car_sandero.jpg"},
};

static const char* ThumbForUltra(int uid) {
    if (uid <= 8 || uid == 11 || uid == 12 || uid == 39) return "car_bmw_m4_g82.jpg";
    if (uid == 9 || uid == 10 || uid == 22 || uid == 29 || uid == 32 || uid == 53 || uid == 54) return "car_amg_g63.jpg";
    if ((uid >= 30 && uid <= 38) || uid == 16 || uid == 43) return "car_supercar_lambo.jpg";
    if ((uid >= 45 && uid <= 50) || uid == 40 || uid == 42) return "car_jdm_gtr.jpg";
    if (uid == 21 || uid == 44) return "car_hyper_blue.jpg";
    if (uid == 13 || uid == 19 || uid == 24 || uid == 25) return "car_golf7.jpg";
    if (uid == 18 || uid == 26 || uid == 27) return "car_turbo_black.jpg";
    if (uid == 51) return "car_peugeot208.jpg";
    if (uid == 23 || uid == 41 || uid == 52 || uid == 55) return "car_clio4.jpg";
    return "car_bmw_m4_g82.jpg";
}

} // namespace

// Transparent button container that lets non-button touches pass straight through to the joystick & camera pad!
@interface PassthroughView : UIView
@end
@implementation PassthroughView
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event {
    UIView *v = [super hitTest:point withEvent:event];
    return (v == self) ? nil : v;
}
@end

// Lightweight press/release touch button for silky 60fps driving & combat input
@interface HoldButton : UIButton
@property (nonatomic, copy) void (^onHoldChange)(BOOL pressed);
@end
@implementation HoldButton
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        [self addTarget:self action:@selector(downEvt) forControlEvents:UIControlEventTouchDown];
        [self addTarget:self action:@selector(upEvt) forControlEvents:UIControlEventTouchUpInside | UIControlEventTouchUpOutside | UIControlEventTouchCancel];
    }
    return self;
}
- (void)downEvt {
    self.alpha = 0.72f;
    self.transform = CGAffineTransformMakeScale(0.94f, 0.94f);
    if (self.onHoldChange) self.onHoldChange(YES);
}
- (void)upEvt {
    self.alpha = 1.0f;
    self.transform = CGAffineTransformIdentity;
    if (self.onHoldChange) self.onHoldChange(NO);
}
@end

// Smooth dual-touch overlay: left virtual joystick (on-foot) + right camera orbit drag
@interface TouchPadView : UIView
@property (nonatomic, assign) BOOL drivingMode;
@property (nonatomic, copy) void (^onStick)(float x, float y);
@property (nonatomic, copy) void (^onCamDrag)(float dx, float dy);
@end

@implementation TouchPadView {
    UITouch *_stickTouch;
    CGPoint _stickOrigin;
    UITouch *_camTouch;
    CGPoint _camLast;
    UIView *_stickBase;
    UIView *_stickKnob;
}

- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.multipleTouchEnabled = YES;
        self.backgroundColor = [UIColor clearColor];
        _stickBase = [[UIView alloc] initWithFrame:CGRectMake(28, 0, 118, 118)];
        _stickBase.layer.cornerRadius = 59;
        _stickBase.backgroundColor = [UIColor colorWithWhite:1.0 alpha:0.09];
        _stickBase.layer.borderColor = [UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.45].CGColor;
        _stickBase.layer.borderWidth = 1.6f;
        _stickBase.userInteractionEnabled = NO;
        [self addSubview:_stickBase];

        _stickKnob = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 48, 48)];
        _stickKnob.layer.cornerRadius = 24;
        _stickKnob.backgroundColor = [UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.82];
        _stickKnob.layer.borderColor = [UIColor whiteColor].CGColor;
        _stickKnob.layer.borderWidth = 1.5f;
        _stickKnob.userInteractionEnabled = NO;
        [_stickBase addSubview:_stickKnob];
        _stickKnob.center = CGPointMake(59, 59);
    }
    return self;
}

- (void)layoutSubviews {
    [super layoutSubviews];
    if (!_stickTouch) {
        CGFloat safeL = self.safeAreaInsets.left;
        CGFloat safeB = self.safeAreaInsets.bottom;
        _stickBase.center = CGPointMake(safeL + 92, self.bounds.size.height - safeB - 90);
        _stickKnob.center = CGPointMake(59, 59);
    }
    _stickBase.hidden = self.drivingMode;
}

- (void)setDrivingMode:(BOOL)drivingMode {
    _drivingMode = drivingMode;
    _stickBase.hidden = drivingMode;
    if (drivingMode && _stickTouch) {
        _stickTouch = nil;
        if (self.onStick) self.onStick(0.0f, 0.0f);
    }
}

- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    CGFloat midX = self.bounds.size.width * 0.44f;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (!self.drivingMode && !_stickTouch && p.x < midX && p.y > self.bounds.size.height * 0.28f) {
            _stickTouch = t;
            _stickOrigin = p;
            _stickBase.center = p;
            _stickKnob.center = CGPointMake(59, 59);
        } else if (!_camTouch) {
            _camTouch = t;
            _camLast = p;
        }
    }
}

- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    const CGFloat maxR = 48.0f;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (t == _stickTouch) {
            CGFloat dx = p.x - _stickOrigin.x;
            CGFloat dy = p.y - _stickOrigin.y;
            CGFloat d = hypot(dx, dy);
            if (d > maxR) { dx = dx / d * maxR; dy = dy / d * maxR; }
            _stickKnob.center = CGPointMake(59 + dx, 59 + dy);
            if (self.onStick) self.onStick((float)(dx / maxR), (float)(-dy / maxR));
        } else if (t == _camTouch) {
            CGFloat dx = p.x - _camLast.x;
            CGFloat dy = p.y - _camLast.y;
            _camLast = p;
            if (self.onCamDrag) self.onCamDrag((float)(dx * 2.2f), (float)(dy * 2.0f));
        }
    }
}

- (void)finishTouches:(NSSet<UITouch *> *)touches {
    for (UITouch *t in touches) {
        if (t == _stickTouch) {
            _stickTouch = nil;
            _stickKnob.center = CGPointMake(59, 59);
            if (self.onStick) self.onStick(0.0f, 0.0f);
            [self setNeedsLayout];
        } else if (t == _camTouch) {
            _camTouch = nil;
        }
    }
}

- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self finishTouches:touches]; }
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self finishTouches:touches]; }
@end

@implementation GameViewController {
    EAGLContext *_glContext;
    DzEngineHandle *_engine;
    std::unique_ptr<ElBahdja::iOS::GlbLoaderIOS> _glbLoader;
    GameAudioIOS *_audio;
    std::string _assetsRoot;
    BOOL _glInitialized;
    BOOL _inLobby;
    int _quality;
    int _timePreset;
    int _teleportIdx;
    int _maxTexDim;
    int _nextTexSlot;
    int _frameCounter;
    std::array<bool, 57> _texUploaded;
    int _lastW, _lastH;

    // Input state
    float _stickX, _stickY;
    BOOL _sprintHold, _attackHold, _jumpHold;
    BOOL _gasHold, _brakeHold, _leftHold, _rightHold, _handbrakeHold, _wheelieHold, _nitroHold;
    int _weaponSlot;
    int _vehMode; // 0=foot, 1=TMAX, 2=car

    // HUD Views
    TouchPadView *_touchPad;
    UIView *_hudRoot;
    UIView *_footGroup;
    UIView *_driveGroup;
    UIView *_lobbyOverlay;
    UIView *_showroomOverlay;
    UIScrollView *_showroomScroll;
    int _showroomTab;

    UILabel *_lblVehName;
    UILabel *_lblPlate;
    UILabel *_lblSpeed;
    UILabel *_lblFps;
    UILabel *_lblStatus;
    UIView *_hpBarFill;
    UIView *_stBarFill;
    UIButton *_btnMount;
    UIButton *_btnQuality;
    UIButton *_btnTime;
    HoldButton *_btnWheelie;
    NSMutableDictionary<NSString *, UIImage *> *_thumbCache;
}

- (BOOL)prefersStatusBarHidden { return YES; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }

- (int)detectDefaultQuality {
    unsigned long long memMb = [NSProcessInfo processInfo].physicalMemory / (1024ULL * 1024ULL);
    if (memMb <= 2600ULL) return 0; // Low (2GB iPhones)
    if (memMb <= 3800ULL) return 1; // Medium (3GB iPhones)
    if (memMb <= 5600ULL) return 2; // High (4GB iPhones)
    return 3;                       // Ultra4K (6-8GB+ iPhone Pro)
}

- (void)viewDidLoad {
    [super viewDidLoad];
    _texUploaded.fill(false);
    _thumbCache = [NSMutableDictionary dictionaryWithCapacity:40];
    _inLobby = YES;
    _quality = [self detectDefaultQuality];
    _timePreset = 0;
    _maxTexDim = (_quality <= 0) ? 512 : (_quality <= 1 ? 1024 : 2048);

    NSString *bundleAssets = [[NSBundle mainBundle].resourcePath stringByAppendingPathComponent:@"assets"];
    _assetsRoot = bundleAssets.UTF8String;

    _glContext = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    if (!_glContext) {
        NSLog(@"[AlgerHomti] Failed to create OpenGL ES 3.0 EAGLContext!");
        return;
    }

    GLKView *glkView = (GLKView *)self.view;
    glkView.context = _glContext;
    glkView.drawableColorFormat = GLKViewDrawableColorFormatRGBA8888;
    glkView.drawableDepthFormat = GLKViewDrawableDepthFormat24;
    // 4x hardware MSAA for crisp razor-sharp car curves & zero sparkling pixel shimmer!
    glkView.drawableMultisample = (_quality >= 1) ? GLKViewDrawableMultisample4X : GLKViewDrawableMultisampleNone;
    // Full crisp native Retina resolution (capped cleanly at 2x-3x)
    const CGFloat screenScale = [UIScreen mainScreen].scale;
    glkView.contentScaleFactor = (_quality == 0) ? (screenScale > 2.0 ? 2.0 : screenScale) : screenScale;
    self.preferredFramesPerSecond = 60;
    self.pauseOnWillResignActive = YES;
    self.resumeOnDidBecomeActive = YES;

    [EAGLContext setCurrentContext:_glContext];
    _engine = DzEngine_Create();
    _glbLoader = std::make_unique<ElBahdja::iOS::GlbLoaderIOS>();
    _audio = [[GameAudioIOS alloc] initWithAssetsRoot:bundleAssets];

    _glInitialized = DzEngine_InitGL(_engine) ? YES : NO;
    if (_glInitialized) {
        DzEngine_SetQuality(_engine, _quality);
        DzEngine_SetPaused(_engine, 1);
        for (int s : kCriticalSlots) [self uploadTextureSlot:s];
        _glbLoader->Start(_assetsRoot, _quality);
    } else {
        char errBuf[512] = {};
        DzEngine_GetLastInitError(_engine, errBuf, sizeof(errBuf));
        NSLog(@"[AlgerHomti] NativeEngine::InitGL failed: %s", errBuf);
    }

    [self buildHudUI];
    [self buildLobbyUI];
}

- (void)dealloc {
    [_audio stopAll];
    if (_glbLoader) _glbLoader->Stop();
    if (_engine && _glContext) {
        [EAGLContext setCurrentContext:_glContext];
        DzEngine_ShutdownGL(_engine);
    }
    if (_engine) {
        DzEngine_Destroy(_engine);
        _engine = nullptr;
    }
    if ([EAGLContext currentContext] == _glContext) {
        [EAGLContext setCurrentContext:nil];
    }
}

- (void)setGamePaused:(BOOL)paused {
    self.paused = paused;
    [_audio setPaused:paused || _inLobby];
    if (_engine) DzEngine_SetPaused(_engine, (paused || _inLobby) ? 1 : 0);
}

- (void)uploadTextureSlot:(int)slot {
    if (slot < 0 || slot >= 57 || _texUploaded[slot] || !_engine) return;
    _texUploaded[slot] = true;
    const bool isHero = (slot == 0 || slot == 8 || slot == 9 || slot == 10 || slot == 11 ||
                         slot == 24 || slot == 35 || slot == 49 || slot == 50 || slot == 51 ||
                         slot == 54 || slot == 55 || slot == 56);
    const int cap = isHero ? _maxTexDim : std::min(_maxTexDim, _quality <= 2 ? 512 : 1024);

    std::string base = _assetsRoot + "/" + kTexBases[slot];
    std::vector<uint8_t> rgba;
    int w = 0, h = 0;
    if (!ElBahdja::iOS::DecodeImageFileRGBA(base + ".jpg", cap, rgba, w, h)) {
        if (!ElBahdja::iOS::DecodeImageFileRGBA(base + ".png", cap, rgba, w, h)) return;
    }
    DzEngine_UploadTextureRGBA(_engine, slot, w, h, rgba.data());
}

#pragma mark - GLKViewController Frame Loop

- (void)glkView:(GLKView *)view drawInRect:(CGRect)rect {
    (void)rect;
    if (!_glInitialized || !_engine) {
        glClearColor(0.03f, 0.07f, 0.13f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }
    const int dw = (int)view.drawableWidth;
    const int dh = (int)view.drawableHeight;
    if (dw > 0 && dh > 0 && (dw != _lastW || dh != _lastH)) {
        _lastW = dw; _lastH = dh;
        DzEngine_Resize(_engine, dw, dh);
    }

    // Progressive non-blocking streaming (1 texture/frame + 1 GLB every 2 frames = ZERO stutter!)
    while (_nextTexSlot < 57 && _texUploaded[_nextTexSlot]) ++_nextTexSlot;
    if (_nextTexSlot < 57) {
        [self uploadTextureSlot:_nextTexSlot++];
    }
    if ((++_frameCounter & 1) == 0 && _glbLoader) {
        _glbLoader->UploadPendingOnGLThread(_engine, 1);
    }

    // Push smooth touch controls
    DzEngine_SetMoveStick(_engine, _stickX, _stickY);
    DzEngine_SetHoldFlags(_engine, _sprintHold ? 1 : 0, _attackHold ? 1 : 0, 0, _jumpHold ? 1 : 0);
    const float steer = (_leftHold ? -1.0f : 0.0f) + (_rightHold ? 1.0f : 0.0f);
    DzEngine_SetDrivingControls(_engine, _gasHold ? 1.0f : 0.0f, _brakeHold ? 1.0f : 0.0f,
                                steer, _handbrakeHold ? 1 : 0, _wheelieHold ? 1 : 0);

    const float dt = std::clamp((float)self.timeSinceLastDraw, 0.004f, 0.050f);
    DzEngine_RenderFrame(_engine, dt);

    // Drain audio events
    int evBuf[16];
    const int nEv = DzEngine_DrainAudioEvents(_engine, evBuf, 16);
    for (int i = 0; i < nEv; ++i) {
        [_audio handleAudioEvent:evBuf[i]];
    }

    // Refresh native Arabic HUD at ~15 Hz
    if ((_frameCounter % 4) == 0 && !_inLobby) {
        [self refreshHud];
    }
}

- (void)refreshHud {
    float s[208] = {};
    DzEngine_CopyHudTelemetry(_engine, s, 208);
    const int mode = (int)std::round(s[8]); // 0=foot, 1=TMAX, 2=car
    const float spd = std::max(0.0f, s[4]);
    const float hp  = std::clamp(s[19], 0.0f, 100.0f);
    const float st  = std::clamp(s[20], 0.0f, 100.0f);
    const float fps = s[26];
    const int nearVeh = (int)std::round(s[10]);
    const float nearDist = s[11];

    if (mode != _vehMode) {
        _vehMode = mode;
        _touchPad.drivingMode = (mode != 0);
        _footGroup.hidden = (mode != 0);
        _driveGroup.hidden = (mode == 0);
        _btnWheelie.hidden = (mode != 1);
        _gasHold = _brakeHold = _leftHold = _rightHold = _handbrakeHold = _wheelieHold = NO;
    }

    char vName[192] = {};
    char plate[64] = {};
    DzEngine_GetActiveVehicleNameAr(_engine, vName, sizeof(vName));
    DzEngine_GetActivePlateString(_engine, plate, sizeof(plate));
    _lblVehName.text = [NSString stringWithUTF8String:vName];
    _lblPlate.text = [NSString stringWithFormat:@"🇩🇿 %@", [NSString stringWithUTF8String:plate]];
    _lblSpeed.text = (mode == 0)
        ? [NSString stringWithFormat:@"%d km/h", (int)std::round(spd)]
        : [NSString stringWithFormat:@"%d km/h  ·  G%d", (int)std::round(spd), std::max(1, (int)std::round(s[7]))];
    int glbLoaded = _glbLoader ? _glbLoader->GetUploadedCount() : 0;
    int glbTotal  = _glbLoader ? _glbLoader->GetTotalCount() : 0;
    _lblFps.text = [NSString stringWithFormat:@"%.0f FPS  ·  3D %d/%d", fps, glbLoaded, glbTotal];

    CGRect hf = _hpBarFill.frame; hf.size.width = 116.0f * (hp / 100.0f); _hpBarFill.frame = hf;
    CGRect sf = _stBarFill.frame; sf.size.width = 116.0f * (st / 100.0f); _stBarFill.frame = sf;

    if (mode == 0) {
        BOOL canEnter = (nearVeh >= 0 && nearDist < 6.2f);
        _btnMount.backgroundColor = canEnter
            ? [UIColor colorWithRed:0.06 green:0.55 blue:0.32 alpha:0.92]
            : [UIColor colorWithRed:0.08 green:0.18 blue:0.30 alpha:0.65];
        [_btnMount setTitle:(canEnter ? @"🚘 ركوب" : @"🚘 مركبة") forState:UIControlStateNormal];
    }
}

#pragma mark - UI Styling Helpers

- (UIButton *)makePill:(NSString *)title bg:(UIColor *)bg border:(UIColor *)border fontSz:(CGFloat)fs {
    UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
    [b setTitle:title forState:UIControlStateNormal];
    [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont boldSystemFontOfSize:fs];
    b.backgroundColor = bg;
    b.layer.cornerRadius = 11.0f;
    b.layer.borderColor = border.CGColor;
    b.layer.borderWidth = 1.2f;
    b.contentEdgeInsets = UIEdgeInsetsMake(5, 10, 5, 10);
    return b;
}

- (HoldButton *)makeHoldBtn:(NSString *)title size:(CGSize)sz bg:(UIColor *)bg border:(UIColor *)border fontSz:(CGFloat)fs {
    HoldButton *b = [[HoldButton alloc] initWithFrame:CGRectMake(0, 0, sz.width, sz.height)];
    [b setTitle:title forState:UIControlStateNormal];
    [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont boldSystemFontOfSize:fs];
    b.titleLabel.numberOfLines = 2;
    b.titleLabel.textAlignment = NSTextAlignmentCenter;
    b.backgroundColor = bg;
    b.layer.cornerRadius = MIN(sz.width, sz.height) * 0.28f;
    b.layer.borderColor = border.CGColor;
    b.layer.borderWidth = 1.5f;
    return b;
}

#pragma mark - Build HUD & Controls

- (void)buildHudUI {
    CGRect f = self.view.bounds;
    _hudRoot = [[UIView alloc] initWithFrame:f];
    _hudRoot.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _hudRoot.hidden = YES;
    [self.view addSubview:_hudRoot];

    __weak GameViewController *weakSelf = self;
    _touchPad = [[TouchPadView alloc] initWithFrame:f];
    _touchPad.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _touchPad.onStick = ^(float x, float y) {
        __strong GameViewController *s = weakSelf;
        if (s) { s->_stickX = x; s->_stickY = y; }
    };
    _touchPad.onCamDrag = ^(float dx, float dy) {
        __strong GameViewController *s = weakSelf;
        if (s && s->_engine) DzEngine_AddCameraDrag(s->_engine, dx, dy);
    };
    [_hudRoot addSubview:_touchPad];

    // Top-left status glass card (Vehicle / Plate / HP / Stamina / FPS)
    UIView *statCard = [[UIView alloc] initWithFrame:CGRectMake(14, 12, 232, 74)];
    statCard.backgroundColor = [UIColor colorWithRed:0.03 green:0.08 blue:0.15 alpha:0.78];
    statCard.layer.cornerRadius = 13;
    statCard.layer.borderColor = [UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.55].CGColor;
    statCard.layer.borderWidth = 1.1f;
    statCard.tag = 901;
    [_hudRoot addSubview:statCard];

    _lblVehName = [[UILabel alloc] initWithFrame:CGRectMake(10, 6, 212, 18)];
    _lblVehName.font = [UIFont boldSystemFontOfSize:12];
    _lblVehName.textColor = [UIColor colorWithRed:0.98 green:0.82 blue:0.14 alpha:1.0];
    _lblVehName.text = @"BMW M4 Competition G82";
    [statCard addSubview:_lblVehName];

    _lblPlate = [[UILabel alloc] initWithFrame:CGRectMake(10, 24, 118, 15)];
    _lblPlate.font = [UIFont boldSystemFontOfSize:10];
    _lblPlate.textColor = [UIColor whiteColor];
    _lblPlate.text = @"🇩🇿 الجزائر 16";
    [statCard addSubview:_lblPlate];

    _lblSpeed = [[UILabel alloc] initWithFrame:CGRectMake(128, 23, 94, 16)];
    _lblSpeed.font = [UIFont monospacedDigitSystemFontOfSize:11 weight:UIFontWeightHeavy];
    _lblSpeed.textAlignment = NSTextAlignmentRight;
    _lblSpeed.textColor = [UIColor colorWithRed:0.35 green:0.95 blue:0.75 alpha:1.0];
    _lblSpeed.text = @"0 km/h";
    [statCard addSubview:_lblSpeed];

    UIView *hpBg = [[UIView alloc] initWithFrame:CGRectMake(10, 44, 116, 7)];
    hpBg.backgroundColor = [UIColor colorWithWhite:1 alpha:0.16]; hpBg.layer.cornerRadius = 3.5;
    _hpBarFill = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 116, 7)];
    _hpBarFill.backgroundColor = [UIColor colorWithRed:0.12 green:0.84 blue:0.42 alpha:1.0];
    _hpBarFill.layer.cornerRadius = 3.5;
    [hpBg addSubview:_hpBarFill];
    [statCard addSubview:hpBg];

    UIView *stBg = [[UIView alloc] initWithFrame:CGRectMake(10, 56, 116, 6)];
    stBg.backgroundColor = [UIColor colorWithWhite:1 alpha:0.16]; stBg.layer.cornerRadius = 3;
    _stBarFill = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 116, 6)];
    _stBarFill.backgroundColor = [UIColor colorWithRed:0.24 green:0.76 blue:1.0 alpha:1.0];
    _stBarFill.layer.cornerRadius = 3;
    [stBg addSubview:_stBarFill];
    [statCard addSubview:stBg];

    _lblFps = [[UILabel alloc] initWithFrame:CGRectMake(130, 44, 92, 18)];
    _lblFps.font = [UIFont monospacedDigitSystemFontOfSize:9.5 weight:UIFontWeightSemibold];
    _lblFps.textAlignment = NSTextAlignmentRight;
    _lblFps.textColor = [UIColor colorWithRed:0.70 green:0.88 blue:1.0 alpha:0.9];
    _lblFps.text = @"60 FPS";
    [statCard addSubview:_lblFps];

    // Top-right quick toolbar
    UIStackView *topBar = [[UIStackView alloc] init];
    topBar.axis = UILayoutConstraintAxisHorizontal;
    topBar.spacing = 6;
    topBar.tag = 902;

    UIButton *btnGarage = [self makePill:@"🚘 المعرض (97)"
                                      bg:[UIColor colorWithRed:0.04 green:0.42 blue:0.28 alpha:0.92]
                                  border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:1.0]
                                  fontSz:11.5];
    [btnGarage addTarget:self action:@selector(openShowroom) forControlEvents:UIControlEventTouchUpInside];

    _btnTime = [self makePill:@"☀️ نهار"
                           bg:[UIColor colorWithRed:0.06 green:0.16 blue:0.28 alpha:0.84]
                       border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.55]
                       fontSz:11];
    [_btnTime addTarget:self action:@selector(cycleTime) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnCam = [self makePill:@"🎥"
                                   bg:[UIColor colorWithRed:0.06 green:0.16 blue:0.28 alpha:0.84]
                               border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.55]
                               fontSz:12];
    [btnCam addTarget:self action:@selector(cycleCamera) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnTp = [self makePill:@"📍 تنقّل"
                                  bg:[UIColor colorWithRed:0.06 green:0.16 blue:0.28 alpha:0.84]
                              border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.55]
                              fontSz:11];
    [btnTp addTarget:self action:@selector(cycleTeleport) forControlEvents:UIControlEventTouchUpInside];

    _btnQuality = [self makePill:[self qualityLabel:_quality]
                              bg:[UIColor colorWithRed:0.06 green:0.16 blue:0.28 alpha:0.84]
                          border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.6]
                          fontSz:10.5];
    [_btnQuality addTarget:self action:@selector(cycleQuality) forControlEvents:UIControlEventTouchUpInside];

    [topBar addArrangedSubview:btnGarage];
    [topBar addArrangedSubview:_btnTime];
    [topBar addArrangedSubview:btnTp];
    [topBar addArrangedSubview:btnCam];
    [topBar addArrangedSubview:_btnQuality];
    [_hudRoot addSubview:topBar];

    _lblStatus = [[UILabel alloc] init];
    _lblStatus.font = [UIFont boldSystemFontOfSize:12];
    _lblStatus.textColor = [UIColor whiteColor];
    _lblStatus.textAlignment = NSTextAlignmentCenter;
    _lblStatus.backgroundColor = [UIColor colorWithRed:0.04 green:0.20 blue:0.16 alpha:0.88];
    _lblStatus.layer.cornerRadius = 10;
    _lblStatus.clipsToBounds = YES;
    _lblStatus.alpha = 0.0f;
    _lblStatus.tag = 903;
    [_hudRoot addSubview:_lblStatus];

    // On-foot right-side buttons (PassthroughView so empty areas pass touch to joystick/camera!)
    _footGroup = [[PassthroughView alloc] initWithFrame:f];
    _footGroup.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _footGroup.userInteractionEnabled = YES;
    [_hudRoot addSubview:_footGroup];

    HoldButton *btnSprint = [self makeHoldBtn:@"🏃\nركض" size:CGSizeMake(58, 58)
                                           bg:[UIColor colorWithRed:0.06 green:0.26 blue:0.46 alpha:0.78]
                                       border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.8] fontSz:10.5];
    btnSprint.tag = 101;
    btnSprint.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_sprintHold = p; };

    HoldButton *btnJump = [self makeHoldBtn:@"⬆️\nقفز" size:CGSizeMake(54, 54)
                                         bg:[UIColor colorWithRed:0.07 green:0.22 blue:0.38 alpha:0.78]
                                     border:[UIColor colorWithWhite:1 alpha:0.65] fontSz:10.5];
    btnJump.tag = 102;
    btnJump.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_jumpHold = p; };

    HoldButton *btnAtk = [self makeHoldBtn:@"👊\nهجوم" size:CGSizeMake(62, 62)
                                        bg:[UIColor colorWithRed:0.58 green:0.12 blue:0.16 alpha:0.82]
                                    border:[UIColor colorWithRed:1.0 green:0.55 blue:0.55 alpha:0.85] fontSz:10.5];
    btnAtk.tag = 103;
    btnAtk.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_attackHold = p; };

    _btnMount = [self makePill:@"🚘 ركوب"
                            bg:[UIColor colorWithRed:0.06 green:0.55 blue:0.32 alpha:0.90]
                        border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:1.0] fontSz:11.5];
    _btnMount.tag = 104;
    [_btnMount addTarget:self action:@selector(toggleMount) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnWeap = [self makePill:@"🔪 سلاح"
                                    bg:[UIColor colorWithRed:0.16 green:0.16 blue:0.24 alpha:0.82]
                                border:[UIColor colorWithWhite:1 alpha:0.55] fontSz:10.5];
    btnWeap.tag = 105;
    [btnWeap addTarget:self action:@selector(cycleWeapon) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnSmoke = [self makePill:@"🚬"
                                     bg:[UIColor colorWithRed:0.18 green:0.18 blue:0.22 alpha:0.78]
                                 border:[UIColor colorWithWhite:1 alpha:0.45] fontSz:14];
    btnSmoke.tag = 106;
    [btnSmoke addTarget:self action:@selector(toggleSmoke) forControlEvents:UIControlEventTouchUpInside];

    [_footGroup addSubview:btnSprint];
    [_footGroup addSubview:btnJump];
    [_footGroup addSubview:btnAtk];
    [_footGroup addSubview:_btnMount];
    [_footGroup addSubview:btnWeap];
    [_footGroup addSubview:btnSmoke];

    // Driving controls group (PassthroughView so empty areas pass touch to camera orbit drag!)
    _driveGroup = [[PassthroughView alloc] initWithFrame:f];
    _driveGroup.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _driveGroup.hidden = YES;
    [_hudRoot addSubview:_driveGroup];

    HoldButton *btnL = [self makeHoldBtn:@"◀" size:CGSizeMake(72, 62)
                                      bg:[UIColor colorWithRed:0.05 green:0.16 blue:0.28 alpha:0.82]
                                  border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.75] fontSz:24];
    btnL.tag = 201;
    btnL.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_leftHold = p; };

    HoldButton *btnR = [self makeHoldBtn:@"▶" size:CGSizeMake(72, 62)
                                      bg:[UIColor colorWithRed:0.05 green:0.16 blue:0.28 alpha:0.82]
                                  border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.75] fontSz:24];
    btnR.tag = 202;
    btnR.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_rightHold = p; };

    HoldButton *btnGas = [self makeHoldBtn:@"⛽\nبنزين" size:CGSizeMake(74, 86)
                                        bg:[UIColor colorWithRed:0.04 green:0.48 blue:0.26 alpha:0.86]
                                    border:[UIColor colorWithRed:0.40 green:1.0 blue:0.65 alpha:0.9] fontSz:12];
    btnGas.tag = 203;
    btnGas.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_gasHold = p; };

    HoldButton *btnBrk = [self makeHoldBtn:@"🛑\nفرامل" size:CGSizeMake(66, 68)
                                        bg:[UIColor colorWithRed:0.64 green:0.12 blue:0.16 alpha:0.86]
                                    border:[UIColor colorWithRed:1.0 green:0.55 blue:0.55 alpha:0.9] fontSz:11];
    btnBrk.tag = 204;
    btnBrk.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_brakeHold = p; };

    HoldButton *btnDrift = [self makeHoldBtn:@"💨\nدريفت" size:CGSizeMake(56, 52)
                                          bg:[UIColor colorWithRed:0.42 green:0.26 blue:0.04 alpha:0.84]
                                      border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.9] fontSz:10];
    btnDrift.tag = 205;
    btnDrift.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_handbrakeHold = p; };

    HoldButton *btnNitro = [self makeHoldBtn:@"🔥\nNOS" size:CGSizeMake(56, 52)
                                          bg:[UIColor colorWithRed:0.08 green:0.32 blue:0.78 alpha:0.86]
                                      border:[UIColor colorWithRed:0.45 green:0.90 blue:1.0 alpha:0.95] fontSz:10.5];
    btnNitro.tag = 206;
    btnNitro.onHoldChange = ^(BOOL p){
        __strong GameViewController *s = weakSelf;
        if (s && s->_engine) { s->_nitroHold = p; DzEngine_SetGraphicsSetting(s->_engine, 18, p ? 1.0f : 0.0f); }
    };

    _btnWheelie = [self makeHoldBtn:@"🏍️\nويلي" size:CGSizeMake(56, 48)
                                 bg:[UIColor colorWithRed:0.45 green:0.16 blue:0.62 alpha:0.85]
                             border:[UIColor whiteColor] fontSz:10];
    _btnWheelie.tag = 207;
    _btnWheelie.onHoldChange = ^(BOOL p){ __strong GameViewController *s = weakSelf; if (s) s->_wheelieHold = p; };

    UIButton *btnExit = [self makePill:@"🚪 نزول"
                                    bg:[UIColor colorWithRed:0.68 green:0.14 blue:0.18 alpha:0.90]
                                border:[UIColor whiteColor] fontSz:11.5];
    btnExit.tag = 208;
    [btnExit addTarget:self action:@selector(toggleMount) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnHorn = [self makePill:@"📯"
                                    bg:[UIColor colorWithRed:0.08 green:0.20 blue:0.34 alpha:0.84]
                                border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.7] fontSz:14];
    btnHorn.tag = 209;
    [btnHorn addTarget:self action:@selector(triggerHorn) forControlEvents:UIControlEventTouchUpInside];

    UIButton *btnLights = [self makePill:@"💡"
                                      bg:[UIColor colorWithRed:0.08 green:0.20 blue:0.34 alpha:0.84]
                                  border:[UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.7] fontSz:14];
    btnLights.tag = 210;
    [btnLights addTarget:self action:@selector(toggleLights) forControlEvents:UIControlEventTouchUpInside];

    [_driveGroup addSubview:btnL];
    [_driveGroup addSubview:btnR];
    [_driveGroup addSubview:btnGas];
    [_driveGroup addSubview:btnBrk];
    [_driveGroup addSubview:btnDrift];
    [_driveGroup addSubview:btnNitro];
    [_driveGroup addSubview:_btnWheelie];
    [_driveGroup addSubview:btnExit];
    [_driveGroup addSubview:btnHorn];
    [_driveGroup addSubview:btnLights];
}

// Pass touches outside buttons directly through _footGroup/_driveGroup to _touchPad!
- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    const CGSize sz = self.view.bounds.size;
    const UIEdgeInsets sa = self.view.safeAreaInsets;
    const CGFloat L = sa.left + 12, R = sz.width - sa.right - 12;
    const CGFloat T = sa.top + 10, B = sz.height - sa.bottom - 14;

    UIView *stat = [_hudRoot viewWithTag:901];
    stat.frame = CGRectMake(L, T, 232, 74);

    UIView *topBar = [_hudRoot viewWithTag:902];
    [topBar sizeToFit];
    CGSize tbSz = [topBar systemLayoutSizeFittingSize:UILayoutFittingCompressedSize];
    topBar.frame = CGRectMake(R - tbSz.width, T + 4, tbSz.width, 34);

    _lblStatus.frame = CGRectMake((sz.width - 340) * 0.5f, T + 46, 340, 28);

    // On-foot layout (bottom-right cluster)
    [_footGroup viewWithTag:103].frame = CGRectMake(R - 68, B - 70, 62, 62);
    [_footGroup viewWithTag:101].frame = CGRectMake(R - 138, B - 66, 58, 58);
    [_footGroup viewWithTag:102].frame = CGRectMake(R - 64, B - 136, 54, 54);
    [_footGroup viewWithTag:104].frame = CGRectMake(R - 166, B - 126, 92, 38);
    [_footGroup viewWithTag:105].frame = CGRectMake(R - 216, B - 58, 68, 36);
    [_footGroup viewWithTag:106].frame = CGRectMake(R - 266, B - 58, 42, 36);

    // Driving layout (left steer paddles, right pedals)
    [_driveGroup viewWithTag:201].frame = CGRectMake(L + 8,  B - 76, 74, 64);
    [_driveGroup viewWithTag:202].frame = CGRectMake(L + 94, B - 76, 74, 64);
    [_driveGroup viewWithTag:209].frame = CGRectMake(L + 8,  B - 128, 44, 38);
    [_driveGroup viewWithTag:210].frame = CGRectMake(L + 60, B - 128, 44, 38);
    [_driveGroup viewWithTag:207].frame = CGRectMake(L + 114, B - 134, 56, 46);

    [_driveGroup viewWithTag:203].frame = CGRectMake(R - 78, B - 92, 74, 86);
    [_driveGroup viewWithTag:204].frame = CGRectMake(R - 154, B - 76, 66, 68);
    [_driveGroup viewWithTag:205].frame = CGRectMake(R - 220, B - 64, 56, 52);
    [_driveGroup viewWithTag:206].frame = CGRectMake(R - 70, B - 154, 58, 52);
    [_driveGroup viewWithTag:208].frame = CGRectMake(R - 164, B - 144, 84, 38);

    if (_lobbyOverlay) _lobbyOverlay.frame = self.view.bounds;
    if (_showroomOverlay) _showroomOverlay.frame = self.view.bounds;
}

#pragma mark - GTA-Style Pre-Game Lobby

- (void)buildLobbyUI {
    _lobbyOverlay = [[UIView alloc] initWithFrame:self.view.bounds];
    _lobbyOverlay.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _lobbyOverlay.backgroundColor = [UIColor colorWithRed:0.024 green:0.055 blue:0.098 alpha:1.0];

    NSString *bgPath = [NSString stringWithFormat:@"%s/textures/lobby_hero_bg.jpg", _assetsRoot.c_str()];
    UIImage *bgImg = [UIImage imageWithContentsOfFile:bgPath];
    if (bgImg) {
        UIImageView *iv = [[UIImageView alloc] initWithImage:bgImg];
        iv.frame = _lobbyOverlay.bounds;
        iv.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        iv.contentMode = UIViewContentModeScaleAspectFill;
        [_lobbyOverlay addSubview:iv];
    }

    UIView *scrim = [[UIView alloc] initWithFrame:_lobbyOverlay.bounds];
    scrim.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    scrim.backgroundColor = [UIColor colorWithRed:0.02 green:0.05 blue:0.09 alpha:0.56];
    [_lobbyOverlay addSubview:scrim];

    UIStackView *col = [[UIStackView alloc] init];
    col.axis = UILayoutConstraintAxisVertical;
    col.alignment = UIStackViewAlignmentCenter;
    col.spacing = 10;
    col.translatesAutoresizingMaskIntoConstraints = NO;

    UILabel *badge = [[UILabel alloc] init];
    badge.text = @"  🇩🇿  DZ · 16   |   v18.0 APEX M4 REALISM · iOS NATIVE  ";
    badge.font = [UIFont boldSystemFontOfSize:11.5];
    badge.textColor = [UIColor colorWithRed:0.02 green:0.08 blue:0.06 alpha:1.0];
    badge.backgroundColor = [UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:0.96];
    badge.layer.cornerRadius = 10;
    badge.clipsToBounds = YES;

    UILabel *title = [[UILabel alloc] init];
    title.text = @"الجزائر حومتي 16  ·  ALGER HOMTI";
    title.font = [UIFont systemFontOfSize:30 weight:UIFontWeightBlack];
    title.textColor = [UIColor whiteColor];
    title.layer.shadowColor = [UIColor blackColor].CGColor;
    title.layer.shadowRadius = 8;
    title.layer.shadowOpacity = 0.85f;
    title.layer.shadowOffset = CGSizeMake(0, 2);

    UILabel *sub = [[UILabel alloc] init];
    sub.text = @"BMW M4 Competition G82 (@m4abod) + 97 مركبة · Filament PBR · 4x MSAA · سماء فيزيائية";
    sub.font = [UIFont systemFontOfSize:13 weight:UIFontWeightSemibold];
    sub.textColor = [UIColor colorWithRed:0.84 green:0.95 blue:1.0 alpha:0.95];

    UIButton *btnPlay = [UIButton buttonWithType:UIButtonTypeSystem];
    [btnPlay setTitle:@"  ▶   ابدأ اللعب في العاصمة   ·   PLAY  " forState:UIControlStateNormal];
    [btnPlay setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    btnPlay.titleLabel.font = [UIFont systemFontOfSize:18 weight:UIFontWeightHeavy];
    btnPlay.backgroundColor = [UIColor colorWithRed:0.04 green:0.48 blue:0.30 alpha:0.96];
    btnPlay.layer.cornerRadius = 16;
    btnPlay.layer.borderColor = [UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:1.0].CGColor;
    btnPlay.layer.borderWidth = 2.0f;
    btnPlay.contentEdgeInsets = UIEdgeInsetsMake(12, 26, 12, 26);
    [btnPlay addTarget:self action:@selector(startGameFromLobby) forControlEvents:UIControlEventTouchUpInside];

    [col addArrangedSubview:badge];
    [col addArrangedSubview:title];
    [col addArrangedSubview:sub];
    [col addArrangedSubview:btnPlay];
    [_lobbyOverlay addSubview:col];

    [NSLayoutConstraint activateConstraints:@[
        [col.centerXAnchor constraintEqualToAnchor:_lobbyOverlay.centerXAnchor],
        [col.centerYAnchor constraintEqualToAnchor:_lobbyOverlay.centerYAnchor]
    ]];

    [self.view addSubview:_lobbyOverlay];
}

- (void)startGameFromLobby {
    _inLobby = NO;
    _hudRoot.hidden = NO;
    if (_engine) DzEngine_SetPaused(_engine, 0);
    [_audio startAmbient];
    [UIView animateWithDuration:0.30 animations:^{
        self->_lobbyOverlay.alpha = 0.0f;
    } completion:^(BOOL finished) {
        (void)finished;
        self->_lobbyOverlay.hidden = YES;
        [self showToast:@"🇩🇿 مرحباً بك في الجزائر حومتي v18.0 · BMW M4 G82 أمامك مباشرة!"];
    }];
}

#pragma mark - Actions

- (void)showToast:(NSString *)msg {
    _lblStatus.text = [NSString stringWithFormat:@"  %@  ", msg];
    _lblStatus.alpha = 1.0f;
    [NSObject cancelPreviousPerformRequestsWithTarget:self selector:@selector(hideToast) object:nil];
    [self performSelector:@selector(hideToast) withObject:nil afterDelay:2.4];
}
- (void)hideToast {
    [UIView animateWithDuration:0.35 animations:^{ self->_lblStatus.alpha = 0.0f; }];
}

- (NSString *)qualityLabel:(int)q {
    switch (q) {
        case 0: return @"⚙️ Low";
        case 1: return @"⚙️ Med";
        case 2: return @"⚙️ High";
        default: return @"⚙️ Ultra4K";
    }
}

- (void)toggleMount   { if (_engine) DzEngine_TriggerAction(_engine, 1, 0); }
- (void)toggleSmoke   { if (_engine) DzEngine_TriggerAction(_engine, 2, 0); }
- (void)triggerHorn   { if (_engine) DzEngine_TriggerAction(_engine, 6, 0); }
- (void)toggleLights  { if (_engine) DzEngine_SetGraphicsSetting(_engine, 19, -1.0f); }
- (void)cycleCamera   { if (_engine) DzEngine_SetGraphicsSetting(_engine, 21, -1.0f); }

- (void)cycleWeapon {
    _weaponSlot = (_weaponSlot + 1) % 3;
    if (_engine) DzEngine_TriggerAction(_engine, 4, _weaponSlot);
    NSArray *names = @[@"✊ بدون سلاح", @"🔪 خنجر كروندري", @"🔫 مسدس 9mm"];
    [self showToast:names[_weaponSlot]];
}

- (void)cycleTime {
    _timePreset = (_timePreset + 1) % 4;
    if (_engine) DzEngine_SetTimeOfDay(_engine, _timePreset);
    NSArray *labels = @[@"☀️ نهار", @"🌅 غروب", @"🌙 ليل", @"🌤️ فجر"];
    [_btnTime setTitle:labels[_timePreset] forState:UIControlStateNormal];
}

- (void)cycleQuality {
    _quality = (_quality + 1) % 4;
    if (_engine) DzEngine_SetQuality(_engine, _quality);
    [_btnQuality setTitle:[self qualityLabel:_quality] forState:UIControlStateNormal];
    [self showToast:[NSString stringWithFormat:@"الجرافيك: %@", [self qualityLabel:_quality]]];
}

- (void)cycleTeleport {
    _teleportIdx = (_teleportIdx + 1) % 6;
    if (_engine) DzEngine_SetGraphicsSetting(_engine, 14, (float)_teleportIdx);
    NSArray *spots = @[@"🏛️ مقام الشهيد", @"🕌 جامع الجزائر", @"🌊 باب الواد", @"🏰 القصبة", @"☕ مقهى البهجة", @"🏖️ الصابلات"];
    [self showToast:spots[_teleportIdx]];
}

#pragma mark - Native 97-Vehicle Visual Showroom Modal

- (UIImage *)loadThumb:(const char*)fname {
    NSString *key = [NSString stringWithUTF8String:fname];
    UIImage *cached = _thumbCache[key];
    if (cached) return cached;
    NSString *p = [NSString stringWithFormat:@"%s/textures/shop/%s", _assetsRoot.c_str(), fname];
    UIImage *img = [UIImage imageWithContentsOfFile:p];
    if (img) _thumbCache[key] = img;
    return img;
}

- (void)openShowroom {
    if (!_showroomOverlay) {
        _showroomOverlay = [[UIView alloc] initWithFrame:self.view.bounds];
        _showroomOverlay.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
        _showroomOverlay.backgroundColor = [UIColor colorWithRed:0.02 green:0.05 blue:0.10 alpha:0.93];
        [self.view addSubview:_showroomOverlay];

        UIView *panel = [[UIView alloc] init];
        panel.translatesAutoresizingMaskIntoConstraints = NO;
        panel.backgroundColor = [UIColor colorWithRed:0.035 green:0.085 blue:0.15 alpha:0.98];
        panel.layer.cornerRadius = 18;
        panel.layer.borderColor = [UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.85].CGColor;
        panel.layer.borderWidth = 1.6f;
        [_showroomOverlay addSubview:panel];

        [NSLayoutConstraint activateConstraints:@[
            [panel.leadingAnchor constraintEqualToAnchor:_showroomOverlay.safeAreaLayoutGuide.leadingAnchor constant:12],
            [panel.trailingAnchor constraintEqualToAnchor:_showroomOverlay.safeAreaLayoutGuide.trailingAnchor constant:-12],
            [panel.topAnchor constraintEqualToAnchor:_showroomOverlay.safeAreaLayoutGuide.topAnchor constant:10],
            [panel.bottomAnchor constraintEqualToAnchor:_showroomOverlay.safeAreaLayoutGuide.bottomAnchor constant:-10],
        ]];

        UILabel *hdr = [[UILabel alloc] init];
        hdr.translatesAutoresizingMaskIntoConstraints = NO;
        hdr.text = @"🚘  معرض المركبات والأساطير  ·  ALGIERS GARAGE (97)";
        hdr.font = [UIFont boldSystemFontOfSize:16];
        hdr.textColor = [UIColor whiteColor];
        [panel addSubview:hdr];

        UIButton *btnClose = [self makePill:@"✕ إغلاق"
                                         bg:[UIColor colorWithRed:0.72 green:0.12 blue:0.16 alpha:0.95]
                                     border:[UIColor whiteColor] fontSz:12];
        btnClose.translatesAutoresizingMaskIntoConstraints = NO;
        [btnClose addTarget:self action:@selector(closeShowroom) forControlEvents:UIControlEventTouchUpInside];
        [panel addSubview:btnClose];

        UIScrollView *tabBar = [[UIScrollView alloc] init];
        tabBar.translatesAutoresizingMaskIntoConstraints = NO;
        tabBar.showsHorizontalScrollIndicator = NO;
        UIStackView *tStack = [[UIStackView alloc] init];
        tStack.translatesAutoresizingMaskIntoConstraints = NO;
        tStack.axis = UILayoutConstraintAxisHorizontal;
        tStack.spacing = 7;
        NSArray *tTitles = @[@"🌟 الكل (97)", @"👑 جديد v18 (56)", @"🇩🇪 BMW/AMG/Audi (30)", @"🏎️ سوبركار و JDM (21)", @"🚗 الجزائرية (39)", @"🏍️ دراجات (7)"];
        for (int i = 0; i < (int)tTitles.count; ++i) {
            UIButton *tb = [self makePill:tTitles[i]
                                       bg:[UIColor colorWithRed:0.06 green:0.18 blue:0.32 alpha:0.95]
                                   border:[UIColor colorWithRed:0.24 green:0.88 blue:1.0 alpha:0.65] fontSz:11];
            tb.tag = 500 + i;
            [tb addTarget:self action:@selector(onShowroomTab:) forControlEvents:UIControlEventTouchUpInside];
            [tStack addArrangedSubview:tb];
        }
        [tabBar addSubview:tStack];
        [panel addSubview:tabBar];

        _showroomScroll = [[UIScrollView alloc] init];
        _showroomScroll.translatesAutoresizingMaskIntoConstraints = NO;
        [panel addSubview:_showroomScroll];

        [NSLayoutConstraint activateConstraints:@[
            [hdr.topAnchor constraintEqualToAnchor:panel.topAnchor constant:12],
            [hdr.trailingAnchor constraintEqualToAnchor:panel.trailingAnchor constant:-14],
            [btnClose.centerYAnchor constraintEqualToAnchor:hdr.centerYAnchor],
            [btnClose.leadingAnchor constraintEqualToAnchor:panel.leadingAnchor constant:12],
            [tabBar.topAnchor constraintEqualToAnchor:hdr.bottomAnchor constant:10],
            [tabBar.leadingAnchor constraintEqualToAnchor:panel.leadingAnchor constant:12],
            [tabBar.trailingAnchor constraintEqualToAnchor:panel.trailingAnchor constant:-12],
            [tabBar.heightAnchor constraintEqualToConstant:34],
            [tStack.topAnchor constraintEqualToAnchor:tabBar.topAnchor],
            [tStack.bottomAnchor constraintEqualToAnchor:tabBar.bottomAnchor],
            [tStack.leadingAnchor constraintEqualToAnchor:tabBar.leadingAnchor],
            [tStack.trailingAnchor constraintEqualToAnchor:tabBar.trailingAnchor],
            [_showroomScroll.topAnchor constraintEqualToAnchor:tabBar.bottomAnchor constant:8],
            [_showroomScroll.leadingAnchor constraintEqualToAnchor:panel.leadingAnchor constant:12],
            [_showroomScroll.trailingAnchor constraintEqualToAnchor:panel.trailingAnchor constant:-12],
            [_showroomScroll.bottomAnchor constraintEqualToAnchor:panel.bottomAnchor constant:-10],
        ]];
    }
    _showroomOverlay.hidden = NO;
    [self.view bringSubviewToFront:_showroomOverlay];
    if (_engine) DzEngine_SetPaused(_engine, 1);
    dispatch_async(dispatch_get_main_queue(), ^{ [self rebuildShowroomGrid]; });
}

- (void)closeShowroom {
    _showroomOverlay.hidden = YES;
    if (_engine && !_inLobby) DzEngine_SetPaused(_engine, 0);
}

- (void)onShowroomTab:(UIButton *)sender {
    _showroomTab = (int)(sender.tag - 500);
    [self rebuildShowroomGrid];
}

- (void)onSelectVehicle:(UIButton *)sender {
    const int slot = (int)sender.tag;
    [self closeShowroom];
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 13 /* SET_GARAGE_VEHICLE */, (float)slot);
    }
    DzUltraCarInfo info{};
    if (slot == 41) [self showToast:@"👑 تم استدعاء BMW M4 Competition G82 (@m4abod)!"];
    else if (slot >= 41 && DzUltraCar_GetInfo(slot - 41, &info))
        [self showToast:[NSString stringWithFormat:@"🚘 %s", info.nameEn]];
    else [self showToast:@"🚘 تم استدعاء المركبة!"];
}

- (void)rebuildShowroomGrid {
    for (UIView *v in _showroomScroll.subviews) [v removeFromSuperview];
    struct Item {
        int slot;
        std::string title;
        std::string sub;
        const char *thumb;
        uint8_t r, g, b;
        bool hasSwatch;
        bool hero;
    };
    std::vector<Item> items;

    // 56 new v18.0.0 UltraCarFleet cars (slots 41..96)
    const int ultraCnt = DzUltraCar_GetCount();
    for (int i = 0; i < ultraCnt; ++i) {
        DzUltraCarInfo d{};
        if (!DzUltraCar_GetInfo(i, &d)) continue;
        int cat = (i <= 29) ? 2 : (i <= 50 ? 3 : 4);
        BOOL keep = (_showroomTab == 0) || (_showroomTab == 1)
                 || (_showroomTab == 2 && cat == 2)
                 || (_showroomTab == 3 && cat == 3)
                 || (_showroomTab == 4 && cat == 4);
        if (!keep) continue;
        int ch = (int)std::round(d.powerKw * 1.35962f);
        char subBuf[96];
        std::snprintf(subBuf, sizeof(subBuf), "%d ch · %d km/h · %s",
                      ch, (int)std::round(d.topSpeedKmh), d.awd ? "AWD" : "RWD");
        items.push_back({41 + i, d.nameEn, subBuf, ThumbForUltra(i), d.paintR, d.paintG, d.paintB, true, i == 0});
    }
    // 41 classic Algerian vehicles & motorcycles
    for (const auto& c : kClassicVehicles) {
        BOOL keep = (_showroomTab == 0)
                 || (_showroomTab == 4 && c.cat == 4)
                 || (_showroomTab == 5 && c.cat == 1);
        if (!keep) continue;
        items.push_back({c.slot, c.titleAr, (c.cat == 1 ? "دراجة / سكوتر 16" : "كلاسيكية جزائرية CC0"),
                         c.thumb, 0, 0, 0, false, c.slot == 0});
    }

    const CGFloat rawW = _showroomScroll.bounds.size.width;
    const CGFloat W = (rawW > 520.0) ? rawW : 520.0;
    const int cols = (W > 680.0) ? 4 : 3;
    const CGFloat gap = 8.0;
    const CGFloat cardW = (W - gap * (cols - 1)) / cols;
    const CGFloat cardH = 128.0;

    for (size_t idx = 0; idx < items.size(); ++idx) {
        const auto& it = items[idx];
        const int r = (int)(idx / cols), c = (int)(idx % cols);
        UIButton *card = [UIButton buttonWithType:UIButtonTypeCustom];
        card.frame = CGRectMake(c * (cardW + gap), r * (cardH + gap), cardW, cardH);
        card.tag = it.slot;
        card.backgroundColor = it.hero
            ? [UIColor colorWithRed:0.05 green:0.24 blue:0.18 alpha:1.0]
            : [UIColor colorWithRed:0.06 green:0.13 blue:0.22 alpha:1.0];
        card.layer.cornerRadius = 11;
        card.layer.borderColor = it.hero
            ? [UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:1.0].CGColor
            : [UIColor colorWithRed:0.26 green:0.70 blue:0.96 alpha:0.50].CGColor;
        card.layer.borderWidth = it.hero ? 1.8f : 1.0f;
        card.clipsToBounds = YES;
        [card addTarget:self action:@selector(onSelectVehicle:) forControlEvents:UIControlEventTouchUpInside];

        UIImageView *iv = [[UIImageView alloc] initWithFrame:CGRectMake(0, 0, cardW, 78)];
        iv.contentMode = UIViewContentModeScaleAspectFill;
        iv.clipsToBounds = YES;
        iv.image = [self loadThumb:it.thumb];
        iv.userInteractionEnabled = NO;
        [card addSubview:iv];

        if (it.hasSwatch) {
            UIView *dot = [[UIView alloc] initWithFrame:CGRectMake(cardW - 22, 5, 17, 17)];
            dot.backgroundColor = [UIColor colorWithRed:it.r/255.0 green:it.g/255.0 blue:it.b/255.0 alpha:1.0];
            dot.layer.cornerRadius = 8.5f;
            dot.layer.borderColor = [UIColor whiteColor].CGColor;
            dot.layer.borderWidth = 1.4f;
            dot.userInteractionEnabled = NO;
            [card addSubview:dot];
        }
        if (it.hero) {
            UILabel *crown = [[UILabel alloc] initWithFrame:CGRectMake(5, 5, 68, 16)];
            crown.text = @"👑 v18 HERO";
            crown.font = [UIFont boldSystemFontOfSize:8.5];
            crown.textAlignment = NSTextAlignmentCenter;
            crown.textColor = [UIColor blackColor];
            crown.backgroundColor = [UIColor colorWithRed:0.98 green:0.80 blue:0.09 alpha:1.0];
            crown.layer.cornerRadius = 5;
            crown.clipsToBounds = YES;
            [card addSubview:crown];
        }

        UILabel *l1 = [[UILabel alloc] initWithFrame:CGRectMake(6, 82, cardW - 12, 20)];
        l1.text = [NSString stringWithUTF8String:it.title.c_str()];
        l1.font = [UIFont boldSystemFontOfSize:11];
        l1.textColor = [UIColor whiteColor];
        l1.lineBreakMode = NSLineBreakByTruncatingTail;
        [card addSubview:l1];

        UILabel *l2 = [[UILabel alloc] initWithFrame:CGRectMake(6, 102, cardW - 12, 18)];
        l2.text = [NSString stringWithUTF8String:it.sub.c_str()];
        l2.font = [UIFont systemFontOfSize:9.5 weight:UIFontWeightSemibold];
        l2.textColor = [UIColor colorWithRed:0.58 green:0.86 blue:1.0 alpha:0.95];
        [card addSubview:l2];

        [_showroomScroll addSubview:card];
    }

    const int rows = (int)((items.size() + cols - 1) / cols);
    _showroomScroll.contentSize = CGSizeMake(W, rows * (cardH + gap) + 12);
}

@end
