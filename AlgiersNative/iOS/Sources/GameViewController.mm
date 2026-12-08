// GameViewController.mm — Full 1-to-1 iOS native frontend matching Android Alger-Homti v18.0.0 APK
// Full edge-to-edge native Retina screen, 100/100 CC0 GLBs (Lama + Algerian bots + cars + props),
// 57 2K PBR textures (.png before .jpg), 4-slide GTA intro, rotating circular radar minimap,
// 97-vehicle showroom, Hanout Ammi Omar (14 Algerian items + armory), 24-mission Lama campaign,
// real human Algerian Adhan + Chaabi playlist + neural Arabic voices, full Settings & Teleports!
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
#include <cstring>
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

static bool IsHeroTexSlot(int s) {
    return s == 0 || s == 8 || s == 9 || s == 10 || s == 11 || s == 24 ||
           s == 35 || s == 49 || s == 50 || s == 51 || s == 54 || s == 55 || s == 56;
}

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

struct HanoutItem {
    int idx;
    int price;
    const char* emoji;
    const char* nameAr;
    const char* effectAr;
    const char* thumb;
};

static const HanoutItem kHanoutItems[14] = {
    {0,  150, "🥤", "سيليكتو حمود بوعلام",     "+25 صحة · +30 طاقة",  "hanout_selecto.jpg"},
    {1,  140, "🍋", "حمود لا بلونش",           "+25 صحة · +35 طاقة",  "hanout_hamoud.jpg"},
    {2,   60, "💧", "ماء معدني إيفري",         "+20 صحة · +45 طاقة",  "hanout_ifri.jpg"},
    {3,  130, "🧃", "رامي كوكتيل 1.25L",       "+30 صحة · +40 طاقة",  "hanout_ramy.jpg"},
    {4,  190, "🍫", "كانديا شوكو 1L",          "+40 صحة · +35 طاقة",  "hanout_candia.jpg"},
    {5,   55, "🍓", "ياغورت صومام فراولة",     "+25 صحة · +20 طاقة",  "hanout_soummam.jpg"},
    {6,   70, "🧇", "بيمو قوفريط شوكولا",      "+20 صحة · +30 طاقة",  "hanout_bimo.jpg"},
    {7,   80, "🥔", "شيبس DZ مهبول",           "+22 صحة · +22 طاقة",  "hanout_chips.jpg"},
    {8,  550, "🌰", "المرجان كريمة البندق",    "+85 صحة · +80 طاقة",  "hanout_mordjene.jpg"},
    {9,  100, "🥧", "قرنطيطة سخونة + هريسة",   "+55 صحة · +35 طاقة",  "hanout_garantita.jpg"},
    {10, 160, "🫓", "محاجب حارين",             "+70 صحة · +45 طاقة",  "hanout_mhajeb.jpg"},
    {11, 150, "🥖", "كاسكروط كاشير وفرماج",    "+65 صحة · +40 طاقة",  "hanout_kachir.jpg"},
    {12, 120, "☕", "أتاي وقهوة البهجة",       "+20 صحة · +100 طاقة", "hanout_atay.jpg"},
    {13, 320, "🚬", "باكي ريم 16 (+5 سجائر)", "+5 سجائر · +15 طاقة", "hanout_rym.jpg"},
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

static UIColor* ColRGBA(CGFloat r, CGFloat g, CGFloat b, CGFloat a) {
    return [UIColor colorWithRed:r green:g blue:b alpha:a];
}

static void StylePill(UIView *v, UIColor *bg, UIColor *border, CGFloat bw, CGFloat radius) {
    v.backgroundColor = bg;
    v.layer.cornerRadius = radius;
    v.layer.borderColor = border.CGColor;
    v.layer.borderWidth = bw;
    v.clipsToBounds = YES;
}

} // namespace

// Transparent container allowing touches between buttons to flow straight to joystick/camera pad
@interface PassthroughView : UIView
@end
@implementation PassthroughView
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event {
    UIView *v = [super hitTest:point withEvent:event];
    return (v == self) ? nil : v;
}
@end

// Responsive press/release button for 60 FPS driving & combat
@interface HoldButton : UIButton
@property (nonatomic, copy) void (^onHoldChange)(BOOL pressed);
@end
@implementation HoldButton
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.exclusiveTouch = NO;
        [self addTarget:self action:@selector(downEvt) forControlEvents:UIControlEventTouchDown];
        [self addTarget:self action:@selector(upEvt)
       forControlEvents:UIControlEventTouchUpInside | UIControlEventTouchUpOutside | UIControlEventTouchCancel];
    }
    return self;
}
- (void)downEvt {
    self.alpha = 0.78f;
    self.transform = CGAffineTransformMakeScale(0.94f, 0.94f);
    if (self.onHoldChange) self.onHoldChange(YES);
}
- (void)upEvt {
    self.alpha = 1.0f;
    self.transform = CGAffineTransformIdentity;
    if (self.onHoldChange) self.onHoldChange(NO);
}
@end

// Floating left-half virtual analog joystick + right-half smooth 360° camera orbit pad
@interface TouchPadView : UIView
@property (nonatomic, assign) BOOL drivingMode;
@property (nonatomic, copy) void (^onStick)(float sx, float sy);
@property (nonatomic, copy) void (^onCamDrag)(float dx, float dy);
@end

@implementation TouchPadView {
    UITouch *_stickTouch;
    CGPoint _stickCenter;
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
        _stickBase = [[UIView alloc] initWithFrame:CGRectMake(26, 0, 128, 128)];
        _stickBase.layer.cornerRadius = 64;
        _stickBase.backgroundColor = ColRGBA(0.05, 0.10, 0.18, 0.30);
        _stickBase.layer.borderColor = ColRGBA(0.24, 0.88, 1.0, 0.52).CGColor;
        _stickBase.layer.borderWidth = 2.0;
        _stickBase.userInteractionEnabled = NO;
        [self addSubview:_stickBase];

        _stickKnob = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 54, 54)];
        _stickKnob.layer.cornerRadius = 27;
        _stickKnob.backgroundColor = ColRGBA(0.98, 0.80, 0.09, 0.88);
        _stickKnob.layer.borderColor = [UIColor whiteColor].CGColor;
        _stickKnob.layer.borderWidth = 2.0;
        _stickKnob.userInteractionEnabled = NO;
        [_stickBase addSubview:_stickKnob];
        _stickKnob.center = CGPointMake(64, 64);
    }
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    if (!_stickTouch) {
        CGFloat x = 34.0 + self.safeAreaInsets.left * 0.4;
        CGFloat y = self.bounds.size.height - 152.0;
        _stickBase.frame = CGRectMake(x, y, 128, 128);
        _stickKnob.center = CGPointMake(64, 64);
    }
    _stickBase.hidden = self.drivingMode;
}
- (void)setDrivingMode:(BOOL)drivingMode {
    _drivingMode = drivingMode;
    _stickBase.hidden = drivingMode;
    if (drivingMode && _stickTouch) {
        _stickTouch = nil;
        if (self.onStick) self.onStick(0, 0);
    }
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    const CGFloat midX = self.bounds.size.width * 0.46;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (!self.drivingMode && !_stickTouch && p.x < midX && p.y > 70.0) {
            _stickTouch = t;
            _stickCenter = p;
            _stickBase.center = p;
            _stickKnob.center = CGPointMake(64, 64);
        } else if (!_camTouch) {
            _camTouch = t;
            _camLast = p;
        }
    }
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    const CGFloat maxR = 48.0;
    const CGFloat sc = [UIScreen mainScreen].scale;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (t == _stickTouch) {
            CGFloat dx = p.x - _stickCenter.x;
            CGFloat dy = p.y - _stickCenter.y;
            CGFloat d = hypot(dx, dy);
            if (d > maxR) { dx = dx / d * maxR; dy = dy / d * maxR; }
            _stickKnob.center = CGPointMake(64.0 + dx, 64.0 + dy);
            if (self.onStick) self.onStick((float)(dx / maxR), (float)(-dy / maxR));
        } else if (t == _camTouch) {
            CGFloat dx = (p.x - _camLast.x) * sc;
            CGFloat dy = (p.y - _camLast.y) * sc;
            _camLast = p;
            if (self.onCamDrag) self.onCamDrag((float)dx, (float)dy);
        }
    }
}
- (void)endTouches:(NSSet<UITouch *> *)touches {
    for (UITouch *t in touches) {
        if (t == _stickTouch) {
            _stickTouch = nil;
            [self setNeedsLayout];
            if (self.onStick) self.onStick(0, 0);
        } else if (t == _camTouch) {
            _camTouch = nil;
        }
    }
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self endTouches:touches]; }
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self endTouches:touches]; }
@end

// Crisp native circular GTA radar / minimap (matches AlgiersHudOverlay.java!)
@interface RadarMinimapView : UIView {
    float _snap[208];
    BOOL _hasSnap;
    int _pulseTick;
}
- (void)updateFromTelemetry:(const float *)snap;
@end

@implementation RadarMinimapView
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.userInteractionEnabled = NO;
        _hasSnap = NO;
        _pulseTick = 0;
    }
    return self;
}
- (void)updateFromTelemetry:(const float *)snap {
    if (!snap) return;
    std::memcpy(_snap, snap, sizeof(_snap));
    _hasSnap = YES;
    ++_pulseTick;
    [self setNeedsDisplay];
}
- (void)drawRect:(CGRect)rect {
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    const CGFloat w = rect.size.width;
    const CGFloat h = rect.size.height;
    const CGFloat r = fmin(w, h) * 0.5 - 2.5;
    const CGFloat cx = w * 0.5;
    const CGFloat cy = h * 0.5;

    CGContextSaveGState(ctx);
    CGContextAddArc(ctx, cx, cy, r, 0, M_PI * 2.0, 0);
    CGContextClip(ctx);

    // Deep Mediterranean night radar backdrop
    CGContextSetRGBFillColor(ctx, 0.04, 0.09, 0.16, 0.84);
    CGContextFillRect(ctx, rect);

    // Subtle concentric range rings & crosshair
    CGContextSetRGBStrokeColor(ctx, 0.25, 0.78, 0.96, 0.22);
    CGContextSetLineWidth(ctx, 0.8);
    CGContextAddArc(ctx, cx, cy, r * 0.38, 0, M_PI * 2.0, 0);
    CGContextStrokePath(ctx);
    CGContextAddArc(ctx, cx, cy, r * 0.72, 0, M_PI * 2.0, 0);
    CGContextStrokePath(ctx);
    CGContextMoveToPoint(ctx, cx - r, cy); CGContextAddLineToPoint(ctx, cx + r, cy);
    CGContextMoveToPoint(ctx, cx, cy - r); CGContextAddLineToPoint(ctx, cx, cy + r);
    CGContextStrokePath(ctx);

    if (_hasSnap) {
        const float px = _snap[0];
        const float pz = _snap[2];
        const float yaw = _snap[3];
        const float cosY = cosf(yaw);
        const float sinY = sinf(yaw);
        const float scale = (float)r / 155.0f;

        auto toRadar = [&](float wx, float wz, bool clampEdge) -> CGPoint {
            float dx = wx - px;
            float dz = wz - pz;
            float rx = (dx * cosY - dz * sinY) * scale;
            float ry = (dx * sinY + dz * cosY) * scale;
            float dist = hypotf(rx, ry);
            float maxD = (float)r - 5.0f;
            if (dist > maxD) {
                if (!clampEdge) return CGPointMake(-999, -999);
                rx = rx / dist * maxD;
                ry = ry / dist * maxD;
            }
            return CGPointMake(cx + rx, cy + ry);
        };

        // 24 AI traffic vehicles (white dots)
        const int aiCount = std::min(24, std::max(0, (int)_snap[30]));
        CGContextSetRGBFillColor(ctx, 0.88, 0.94, 1.0, 0.62);
        for (int i = 0; i < aiCount; ++i) {
            CGPoint pt = toRadar(_snap[48 + i * 2], _snap[48 + i * 2 + 1], false);
            if (pt.x < -500) continue;
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 1.8, pt.y - 1.8, 3.6, 3.6));
        }

        // 8 player-drivable vehicles (cyan diamonds/dots)
        CGContextSetRGBFillColor(ctx, 0.16, 0.88, 1.0, 0.95);
        for (int i = 0; i < 8; ++i) {
            CGPoint pt = toRadar(_snap[32 + i * 2], _snap[32 + i * 2 + 1], false);
            if (pt.x < -500) continue;
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 2.7, pt.y - 2.7, 5.4, 5.4));
        }

        // 3 flashing DGSN police chase cruisers
        const BOOL flashRed = ((_pulseTick / 2) & 1) == 0;
        for (int ci = 0; ci < 3; ++ci) {
            if (_snap[170 + ci * 3] > 0.5f) {
                CGPoint pt = toRadar(_snap[170 + ci * 3 + 1], _snap[170 + ci * 3 + 2], true);
                if (flashRed) CGContextSetRGBFillColor(ctx, 1.0, 0.18, 0.24, 1.0);
                else          CGContextSetRGBFillColor(ctx, 0.15, 0.55, 1.0, 1.0);
                CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 3.8, pt.y - 3.8, 7.6, 7.6));
            }
        }

        // Pulsing gold Mission Waypoint blip
        if (_snap[133] > 0.5f) {
            CGPoint wp = toRadar(_snap[131], _snap[132], true);
            CGFloat pr = 4.2 + ((_pulseTick & 3) * 0.6);
            CGContextSetRGBFillColor(ctx, 0.98, 0.80, 0.09, 0.98);
            CGContextFillEllipseInRect(ctx, CGRectMake(wp.x - pr, wp.y - pr, pr * 2.0, pr * 2.0));
            CGContextSetRGBStrokeColor(ctx, 1.0, 1.0, 1.0, 0.9);
            CGContextSetLineWidth(ctx, 1.2);
            CGContextStrokeEllipseInRect(ctx, CGRectMake(wp.x - pr, wp.y - pr, pr * 2.0, pr * 2.0));
        }

        // North marker 'N'
        CGPoint np = CGPointMake(cx - sinY * ((float)r - 9.0f), cy - cosY * ((float)r - 9.0f));
        NSDictionary *nAttr = @{
            NSFontAttributeName: [UIFont systemFontOfSize:9 weight:UIFontWeightBlack],
            NSForegroundColorAttributeName: ColRGBA(0.98, 0.84, 0.25, 0.95)
        };
        [@"N" drawAtPoint:CGPointMake(np.x - 3.5, np.y - 5.5) withAttributes:nAttr];
    }

    // Center gold player arrow (Lama)
    CGContextSetRGBFillColor(ctx, 0.98, 0.82, 0.10, 1.0);
    CGContextMoveToPoint(ctx, cx, cy - 6.5);
    CGContextAddLineToPoint(ctx, cx + 4.8, cy + 5.0);
    CGContextAddLineToPoint(ctx, cx, cy + 2.2);
    CGContextAddLineToPoint(ctx, cx - 4.8, cy + 5.0);
    CGContextClosePath(ctx);
    CGContextFillPath(ctx);

    CGContextRestoreGState(ctx);

    // Wanted border glow (flashes red/blue when chased, Algerian emerald/gold normally)
    const int wanted = _hasSnap ? (int)_snap[104] : 0;
    if (wanted > 0) {
        if (((_pulseTick / 2) & 1) == 0) CGContextSetRGBStrokeColor(ctx, 1.0, 0.22, 0.26, 0.95);
        else                             CGContextSetRGBStrokeColor(ctx, 0.18, 0.56, 1.0, 0.95);
        CGContextSetLineWidth(ctx, 2.8);
    } else {
        CGContextSetRGBStrokeColor(ctx, 0.16, 0.82, 0.52, 0.88);
        CGContextSetLineWidth(ctx, 2.2);
    }
    CGContextAddArc(ctx, cx, cy, r, 0, M_PI * 2.0, 0);
    CGContextStrokePath(ctx);
}
@end

@implementation GameViewController {
    EAGLContext *_glContext;
    DzEngineHandle *_engine;
    std::unique_ptr<ElBahdja::iOS::GlbLoaderIOS> _glbLoader;
    GameAudioIOS *_audio;
    std::string _assetsRoot;
    NSString *_assetsRootNS;

    BOOL _glInitialized;
    BOOL _inGame;
    BOOL _texUploaded[57];
    int _nextTexSlot;
    int _quality;
    int _maxWorldTexDim;
    int _lastW;
    int _lastH;
    int _frameCounter;
    int _lastHudTick;
    int _lastSaveCounter;
    int _lastDialogKey;

    // Live input state
    float _stickX;
    float _stickY;
    float _throttle;
    float _brake;
    float _steerL;
    float _steerR;
    BOOL _handbrake;
    BOOL _wheelie;
    BOOL _sprint;
    BOOL _attack;
    BOOL _aim;
    BOOL _jump;
    BOOL _nitro;
    int _weaponSlot;
    BOOL _debugOn;
    int _timePreset;
    int _weatherMode;
    int _lacostePreset;
    int _heroStyle;

    // Telemetry cache
    float _hudSnap[208];
    NSArray<NSDictionary *> *_missionData;

    // Lobby & 4-slide GTA Intro
    UIView *_lobbyView;
    UIImageView *_lobbyBgView;
    UILabel *_lobbyStatusLbl;
    UIProgressView *_lobbyProgress;
    UIButton *_lobbyPlayBtn;
    UIView *_introView;
    UIImageView *_introImg;
    UILabel *_introTitleLbl;
    UILabel *_introSubLbl;
    int _introIdx;

    // Gameplay full-screen HUD
    TouchPadView *_touchPad;
    PassthroughView *_hudView;
    RadarMinimapView *_radar;
    UILabel *_districtLbl;
    UILabel *_dinarLbl;
    UILabel *_wantedLbl;
    UIProgressView *_hpBar;
    UIProgressView *_stamBar;
    UILabel *_ammoLbl;
    UILabel *_fpsLbl;
    UILabel *_debugLbl;

    // Active vehicle telemetry card
    UIView *_vehCard;
    UILabel *_vehNameLbl;
    UILabel *_plateLbl;
    UILabel *_speedLbl;
    UIProgressView *_nitroBar;

    // Mission banner, subtitles, flash banners, tactical crosshair & proximity button
    UIView *_missionBanner;
    UILabel *_missionTitleLbl;
    UILabel *_missionMetaLbl;
    UIView *_subtitleBox;
    UILabel *_subtitleLbl;
    UILabel *_flashBannerLbl;
    UIView *_crosshairView;
    UILabel *_hitMarkLbl;
    UIButton *_proxActionBtn;
    int _proxKind; // 0=none, 1=hanout, 2=cafe

    // Control clusters
    PassthroughView *_footControls;
    PassthroughView *_driveControls;
    UIButton *_weaponBtn;
    UIButton *_mountBtn;
    UIButton *_adhanTopBtn;
    UIButton *_chaabiTopBtn;

    // Active modal overlay (Showroom / Hanout / Missions / Voices / Settings)
    UIView *_modalBackdrop;
    UIView *_modalCard;
    int _showroomCat;
}

#pragma mark - Full-Screen Orientation & System Bars

- (BOOL)prefersStatusBarHidden { return YES; }
- (UIStatusBarAnimation)preferredStatusBarUpdateAnimation { return UIStatusBarAnimationFade; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeAll; }
- (BOOL)shouldAutorotate { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation { return UIInterfaceOrientationLandscapeRight; }

#pragma mark - Lifecycle

- (void)viewDidLoad {
    [super viewDidLoad];
    self.edgesForExtendedLayout = UIRectEdgeAll;
    self.extendedLayoutIncludesOpaqueBars = YES;
    self.view.insetsLayoutMarginsFromSafeArea = NO;
    self.view.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    self.view.backgroundColor = ColRGBA(0.024, 0.055, 0.098, 1.0);

    std::memset(_texUploaded, 0, sizeof(_texUploaded));
    std::memset(_hudSnap, 0, sizeof(_hudSnap));
    _lastDialogKey = -1;
    _lastSaveCounter = -1;

    // Exact RAM-tier parity with Android AlgiersGLSurfaceView.java!
    const uint64_t ramMB = [NSProcessInfo processInfo].physicalMemory / (1024ULL * 1024ULL);
    if (ramMB <= 2800ULL)      _quality = 0;
    else if (ramMB <= 4700ULL) _quality = 1;
    else if (ramMB <= 7200ULL) _quality = 2;
    else                       _quality = 3;

    if (ramMB <= 3100ULL)      _maxWorldTexDim = 512;
    else if (ramMB <= 4800ULL) _maxWorldTexDim = 1024;
    else                       _maxWorldTexDim = 2048;

    NSString *bundleAssets = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"assets"];
    _assetsRootNS = bundleAssets;
    _assetsRoot = bundleAssets.UTF8String;
    [self loadMissionManifest];

    _glContext = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    if (!_glContext) {
        NSLog(@"[AlgerHomti] OpenGL ES 3.0 unavailable!");
        return;
    }

    GLKView *glkView = (GLKView *)self.view;
    glkView.context = _glContext;
    glkView.drawableColorFormat = GLKViewDrawableColorFormatRGBA8888;
    glkView.drawableDepthFormat = GLKViewDrawableDepthFormat24;
    glkView.drawableMultisample = (_quality >= 1) ? GLKViewDrawableMultisample4X : GLKViewDrawableMultisampleNone;
    const CGFloat sc = [UIScreen mainScreen].scale;
    glkView.contentScaleFactor = (_quality == 0) ? (sc > 2.0 ? 2.0 : sc) : sc;
    glkView.frame = [self fullLandscapeBounds];
    self.preferredFramesPerSecond = 60;
    self.pauseOnWillResignActive = YES;
    self.resumeOnDidBecomeActive = YES;

    [EAGLContext setCurrentContext:_glContext];
    _engine = DzEngine_Create();
    _glbLoader = std::make_unique<ElBahdja::iOS::GlbLoaderIOS>();
    _audio = [[GameAudioIOS alloc] initWithAssetsRoot:bundleAssets];

    if (DzEngine_InitGL(_engine) != 0) {
        _glInitialized = YES;
        DzEngine_SetQuality(_engine, _quality);
        DzEngine_SetGraphicsSetting(_engine, 16 /*SET_USE_EXT_HUMANS*/, 1.0f);
        DzEngine_SetGraphicsSetting(_engine, 35 /*SET_AUTO_FPS_GUARD*/, 1.0f);
        [self restoreSignedSave];

        const int initW = std::max(1, (int)(glkView.bounds.size.width * glkView.contentScaleFactor));
        const int initH = std::max(1, (int)(glkView.bounds.size.height * glkView.contentScaleFactor));
        _lastW = initW; _lastH = initH;
        DzEngine_Resize(_engine, initW, initH);

        // Upload Android's exact 10 critical ground/sky/facade/mural textures immediately
        for (int s : kCriticalSlots) {
            [self uploadTextureSlot:s];
        }
        // Start background 3-tier GLB streamer (Lama slot 60/61/62/71 & DGSN police FIRST!)
        _glbLoader->Start(_assetsRoot, _quality);
    } else {
        char err[256] = {};
        DzEngine_GetLastInitError(_engine, err, sizeof(err));
        NSLog(@"[AlgerHomti] InitGL FAILED: %s", err);
    }

    [self buildHudUI];
    [self buildLobbyUI];
    [self buildIntroUI];
    [self layoutAllOverlayFrames];
}

- (CGRect)fullLandscapeBounds {
    CGRect b = self.view.window ? self.view.window.bounds : [UIScreen mainScreen].bounds;
    if (b.size.height > b.size.width) {
        b = CGRectMake(0, 0, b.size.height, b.size.width);
    }
    return b;
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self setNeedsStatusBarAppearanceUpdate];
    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
    [self setNeedsUpdateOfScreenEdgesDeferringSystemGestures];
    if (@available(iOS 16.0, *)) {
        [self setNeedsUpdateOfSupportedInterfaceOrientations];
    }
    [self layoutAllOverlayFrames];
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutAllOverlayFrames];
}

- (void)viewWillTransitionToSize:(CGSize)size withTransitionCoordinator:(id<UIViewControllerTransitionCoordinator>)coordinator {
    [super viewWillTransitionToSize:size withTransitionCoordinator:coordinator];
    GameViewController * __weak weakSelf = self;
    [coordinator animateAlongsideTransition:^(id<UIViewControllerTransitionCoordinatorContext> ctx) {
        (void)ctx;
        [weakSelf layoutAllOverlayFrames];
    } completion:^(id<UIViewControllerTransitionCoordinatorContext> ctx) {
        (void)ctx;
        [weakSelf layoutAllOverlayFrames];
    }];
}

- (void)dealloc {
    if (_glbLoader) _glbLoader->Stop();
    [_audio stopAll];
    if (_engine) {
        [EAGLContext setCurrentContext:_glContext];
        DzEngine_ShutdownGL(_engine);
        DzEngine_Destroy(_engine);
        _engine = nullptr;
    }
    if ([EAGLContext currentContext] == _glContext) {
        [EAGLContext setCurrentContext:nil];
    }
}

- (void)setGamePaused:(BOOL)paused {
    self.paused = paused;
    if (_engine) DzEngine_SetPaused(_engine, paused ? 1 : 0);
    [_audio setPaused:paused];
    if (paused) [self persistSignedSave];
}

#pragma mark - Mission JSON & Signed Save

- (void)loadMissionManifest {
    NSArray<NSString *> *paths = @[
        [_assetsRootNS stringByAppendingPathComponent:@"audio/missions/lama_missions_manifest.json"],
        [_assetsRootNS stringByAppendingPathComponent:@"data/lama_missions_manifest.json"],
    ];
    for (NSString *p in paths) {
        NSData *d = [NSData dataWithContentsOfFile:p];
        if (!d) continue;
        id obj = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil];
        NSArray *arr = [obj isKindOfClass:[NSDictionary class]] ? obj[@"missions"]
                     : ([obj isKindOfClass:[NSArray class]] ? obj : nil);
        if ([arr isKindOfClass:[NSArray class]] && arr.count > 0) {
            _missionData = arr;
            return;
        }
    }
    _missionData = @[];
}

- (NSString *)deviceSaveSalt {
    NSString *idfv = [[UIDevice currentDevice].identifierForVendor UUIDString];
    return idfv.length ? [NSString stringWithFormat:@"DZ16-IOS-%@", idfv] : @"DZ16-IOS-DEFAULT";
}

- (void)restoreSignedSave {
    if (!_engine) return;
    NSUserDefaults *ud = [NSUserDefaults standardUserDefaults];
    NSString *tok = [ud stringForKey:@"elbahdja_signed_save_v1"];
    uint32_t seq = (uint32_t)[ud integerForKey:@"elbahdja_save_seq_v1"];
    if (tok.length > 8) {
        DzEngine_LoadSignedSave(_engine, tok.UTF8String, [self deviceSaveSalt].UTF8String, seq);
    }
}

- (void)persistSignedSave {
    if (!_engine) return;
    char buf[4096] = {};
    DzEngine_ExportSignedSave(_engine, [self deviceSaveSalt].UTF8String, buf, sizeof(buf));
    if (buf[0] != '\0') {
        NSUserDefaults *ud = [NSUserDefaults standardUserDefaults];
        [ud setObject:[NSString stringWithUTF8String:buf] forKey:@"elbahdja_signed_save_v1"];
        [ud setInteger:(NSInteger)DzEngine_GetShieldSaveSeq(_engine) forKey:@"elbahdja_save_seq_v1"];
        [ud synchronize];
    }
}

#pragma mark - Exact Android Texture Loader (.png BEFORE .jpg + hero caps!)

- (void)uploadTextureSlot:(int)slot {
    if (slot < 0 || slot >= 57 || _texUploaded[slot] || !_engine) return;
    _texUploaded[slot] = YES;

    const int cap = IsHeroTexSlot(slot)
        ? _maxWorldTexDim
        : std::min(_maxWorldTexDim, (_quality <= 2) ? 512 : 1024);

    const std::string base = _assetsRoot + "/" + kTexBases[slot];
    std::vector<uint8_t> rgba;
    int w = 0, h = 0;
    // Exact mirror of Android AlgiersGLSurfaceView.java: check .png BEFORE .jpg!
    if (!ElBahdja::iOS::DecodeImageFileRGBA(base + ".png", cap, rgba, w, h)) {
        if (!ElBahdja::iOS::DecodeImageFileRGBA(base + ".jpg", cap, rgba, w, h)) return;
    }
    DzEngine_UploadTextureRGBA(_engine, slot, w, h, rgba.data());
}

#pragma mark - GLKViewController 60 FPS Render Loop

- (void)glkView:(GLKView *)view drawInRect:(CGRect)rect {
    (void)rect;
    if (!_glInitialized || !_engine) {
        glClearColor(0.024f, 0.055f, 0.098f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        return;
    }

    // Guarantee edge-to-edge full Retina viewport on EVERY frame!
    int dw = (int)view.drawableWidth;
    int dh = (int)view.drawableHeight;
    if (dw <= 0 || dh <= 0) {
        dw = std::max(1, (int)(view.bounds.size.width * view.contentScaleFactor));
        dh = std::max(1, (int)(view.bounds.size.height * view.contentScaleFactor));
    }
    if (dw != _lastW || dh != _lastH) {
        _lastW = dw; _lastH = dh;
        DzEngine_Resize(_engine, dw, dh);
    }

    // FAST WARM-UP while on Lobby/Intro (so Lama slot 60, Bots & Cars are ALREADY READY when hitting PLAY!),
    // smooth zero-stutter pacing once inside active gameplay!
    const int texBudget = _inGame ? 1 : 3;
    for (int t = 0; t < texBudget; ++t) {
        while (_nextTexSlot < 57 && _texUploaded[_nextTexSlot]) ++_nextTexSlot;
        if (_nextTexSlot < 57) [self uploadTextureSlot:_nextTexSlot++];
    }
    ++_frameCounter;
    if (_glbLoader) {
        if (!_inGame) {
            _glbLoader->UploadPendingOnGLThread(_engine, 3);
        } else if ((_frameCounter & 1) == 0) {
            _glbLoader->UploadPendingOnGLThread(_engine, 1);
        }
    }

    // Push live inputs to C++20 engine
    DzEngine_SetMoveStick(_engine, _stickX, _stickY);
    const float steer = _steerR - _steerL;
    DzEngine_SetDrivingControls(_engine, _throttle, _brake, steer, _handbrake ? 1 : 0, _wheelie ? 1 : 0);
    DzEngine_SetHoldFlags(_engine, _sprint ? 1 : 0, _attack ? 1 : 0, _aim ? 1 : 0, _jump ? 1 : 0);

    float dt = (float)self.timeSinceLastDraw;
    if (dt <= 0.0005f || dt > 0.06f) dt = 1.0f / 60.0f;
    DzEngine_RenderFrame(_engine, dt);

    // Drain audio events
    int evBuf[32];
    const int evCount = DzEngine_DrainAudioEvents(_engine, evBuf, 32);
    if (_inGame) {
        for (int i = 0; i < evCount; ++i) [_audio handleAudioEvent:evBuf[i]];
    }

    // Update UIKit HUD at ~12 Hz (silky smooth, <0.2ms CPU)
    if (++_lastHudTick >= 5) {
        _lastHudTick = 0;
        [self refreshHudFromEngine];
    }
}

- (void)refreshHudFromEngine {
    if (!_engine) return;
    DzEngine_CopyHudTelemetry(_engine, _hudSnap, 208);

    const int glbLoaded = (int)_hudSnap[97];
    const int glbTotal = _glbLoader ? std::max(100, _glbLoader->GetTotalCount()) : 100;

    if (!_inGame) {
        float pct = fminf(1.0f, (float)glbLoaded / (float)std::max(1, glbTotal));
        _lobbyProgress.progress = pct;
        if (glbLoaded >= 10) {
            _lobbyStatusLbl.text = [NSString stringWithFormat:@"✅ لاما + البوتات + السيارات جاهزة · 3D: %d / %d", glbLoaded, glbTotal];
            _lobbyStatusLbl.textColor = ColRGBA(0.32, 0.98, 0.62, 1.0);
        } else {
            _lobbyStatusLbl.text = [NSString stringWithFormat:@"⏳ جاري تحميل المجسمات الواقعية 3D... %d / %d", glbLoaded, glbTotal];
            _lobbyStatusLbl.textColor = ColRGBA(0.98, 0.85, 0.32, 1.0);
        }
        return;
    }

    // Driving vs On-Foot HUD switch
    const int vehMode = (int)_hudSnap[8]; // 0=foot, 1=TMAX/moto, 2=car
    const BOOL driving = (vehMode != 0);
    _footControls.hidden = driving;
    _driveControls.hidden = !driving;
    _touchPad.drivingMode = driving;

    // Engine & Chaabi proximity audio
    [_audio updateEngineMode:vehMode speedKmh:_hudSnap[4] rpm:_hudSnap[5] cafeProx:_hudSnap[112]];

    // Radar minimap
    [_radar updateFromTelemetry:_hudSnap];

    // District badge
    char distBuf[128] = {};
    DzDistrict_GetNameAr((int)_hudSnap[18], distBuf, sizeof(distBuf));
    _districtLbl.text = [NSString stringWithFormat:@"📍 %s", distBuf];

    // Dinar, Respect, Wanted stars
    const int dinar = (int)_hudSnap[105];
    const int respect = (int)_hudSnap[154];
    const int wanted = std::min(5, std::max(0, (int)_hudSnap[104]));
    _dinarLbl.text = [NSString stringWithFormat:@"💵 %d دج   ⭐ %d XP", dinar, respect];
    if (wanted > 0) {
        NSMutableString *stars = [NSMutableString string];
        for (int i = 0; i < 5; ++i) [stars appendString:(i < wanted ? @"★" : @"☆")];
        _wantedLbl.text = [NSString stringWithFormat:@"🚔 %@", stars];
        _wantedLbl.hidden = NO;
    } else {
        _wantedLbl.hidden = YES;
    }

    // Health, Stamina, Ammo, Cigarettes
    _hpBar.progress = fminf(1.0f, fmaxf(0.0f, _hudSnap[19] / 100.0f));
    _stamBar.progress = fminf(1.0f, fmaxf(0.0f, _hudSnap[20] / 100.0f));
    const int wSlot = (int)_hudSnap[12];
    _weaponSlot = wSlot;
    NSString *wTxt = (wSlot == 2)
        ? [NSString stringWithFormat:@"🔫 %d/%d", (int)_hudSnap[13], (int)_hudSnap[14]]
        : ((wSlot == 1) ? @"🔪 كروندري" : @"✊ أعزل");
    const int cigs = (int)_hudSnap[190];
    _ammoLbl.text = [NSString stringWithFormat:@"%@  ·  🚬 %d  ·  💀 %d", wTxt, cigs, (int)_hudSnap[182]];
    [_weaponBtn setTitle:(wSlot == 2 ? @"🔫" : (wSlot == 1 ? @"🔪" : @"✊")) forState:UIControlStateNormal];

    // Mount button glow when close to vehicle
    const float nearDist = _hudSnap[11];
    _mountBtn.layer.borderColor = (nearDist < 6.5f)
        ? ColRGBA(0.98, 0.82, 0.12, 1.0).CGColor
        : ColRGBA(0.35, 0.85, 1.0, 0.55).CGColor;

    // Active Vehicle Card
    char vName[128] = {}, plate[64] = {};
    DzEngine_GetActiveVehicleNameAr(_engine, vName, sizeof(vName));
    DzEngine_GetActivePlateString(_engine, plate, sizeof(plate));
    _vehNameLbl.text = [NSString stringWithUTF8String:vName];
    _plateLbl.text = [NSString stringWithFormat:@"🇩🇿 %s", plate];
    if (driving) {
        const int spd = (int)roundf(_hudSnap[4]);
        const int gear = std::max(1, (int)_hudSnap[126]);
        _speedLbl.text = [NSString stringWithFormat:@"%d km/h · G%d", spd, gear];
        _nitroBar.hidden = NO;
        _nitroBar.progress = fminf(1.0f, fmaxf(0.0f, _hudSnap[106]));
    } else {
        _speedLbl.text = [NSString stringWithFormat:@"🏃 %.0f km/h", _hudSnap[4]];
        _nitroBar.hidden = YES;
    }

    // FPS + live 3D GLB + Bots badge
    _fpsLbl.text = [NSString stringWithFormat:@"%.0f FPS · 3D %d/100 · 👥 %d",
                    _hudSnap[26], glbLoaded, (int)_hudSnap[142]];

    // Optional live performance profiler overlay
    _debugLbl.hidden = !_debugOn;
    if (_debugOn) {
        _debugLbl.text = [NSString stringWithFormat:@"sim %.1fms | sh %.1fms | sc %.1fms | DC %d | %.0fk tris | %.0fMB VRAM | AI cars %d",
                          _hudSnap[191], _hudSnap[192], _hudSnap[193], (int)_hudSnap[194],
                          _hudSnap[195], _hudSnap[196], (int)_hudSnap[144]];
    }

    // Active mission pill
    const int mId = std::max(0, (int)_hudSnap[128]);
    const int mStage = (int)_hudSnap[150];
    NSString *stageAr = (mStage == 1) ? @"💬 حوار" : ((mStage == 2) ? @"🔥 تنفيذ" : @"🧭 توجّه للنقطة");
    NSString *mTitle = [NSString stringWithFormat:@"مهمة %d/24", mId + 1];
    if ((NSUInteger)mId < _missionData.count) {
        NSString *t = _missionData[mId][@"titleAr"];
        if ([t isKindOfClass:[NSString class]] && t.length > 0) mTitle = t;
    }
    _missionTitleLbl.text = [NSString stringWithFormat:@"🎯 %@ (%d/24)", mTitle, mId + 1];
    const int rivals = (int)_hudSnap[153];
    _missionMetaLbl.text = (rivals > 0)
        ? [NSString stringWithFormat:@"%@ · خصوم: %d · +%d دج", stageAr, rivals, (int)_hudSnap[130]]
        : [NSString stringWithFormat:@"%@ · مكافأة: +%d دج", stageAr, (int)_hudSnap[130]];

    // Neural Arabic Mission Dialogue Subtitles & Voice trigger!
    const int dlgMid = (int)_hudSnap[155];
    const BOOL dlgDone = (_hudSnap[156] > 0.5f);
    const float dlgTimer = _hudSnap[157];
    if (dlgMid >= 0 && dlgTimer > 0.1f) {
        const int key = dlgMid * 2 + (dlgDone ? 1 : 0);
        if (key != _lastDialogKey) {
            _lastDialogKey = key;
            [_audio playMissionVoice:dlgMid isDone:dlgDone];
        }
        NSString *line = nil;
        if ((NSUInteger)dlgMid < _missionData.count) {
            NSDictionary *md = _missionData[dlgMid];
            line = dlgDone ? (md[@"doneAr"] ?: md[@"completeAr"]) : (md[@"meetAr"] ?: md[@"dialogAr"]);
        }
        if (!line || line.length == 0) {
            line = dlgDone ? @"✅ برافو لاما! المهمة تمت بنجاح، خد رزقك!" : @"💬 لاما، اسمعني مليح — الحومة تحتاجك الآن!";
        }
        _subtitleLbl.text = line;
        _subtitleBox.hidden = NO;
    } else {
        _subtitleBox.hidden = YES;
        _lastDialogKey = -1;
    }

    // Flash banners (Busted / Escaped / Mission Complete / Pickup / Speed Trap)
    if (_hudSnap[164] > 0.1f) {
        _flashBannerLbl.text = @"🚔 تم القبض عليك · BUSTED";
        _flashBannerLbl.backgroundColor = ColRGBA(0.75, 0.08, 0.12, 0.88);
        _flashBannerLbl.hidden = NO;
    } else if (_hudSnap[165] > 0.1f) {
        _flashBannerLbl.text = @"🔥 هربت من الشرطة! · ESCAPED";
        _flashBannerLbl.backgroundColor = ColRGBA(0.06, 0.55, 0.30, 0.88);
        _flashBannerLbl.hidden = NO;
    } else if (_hudSnap[135] > 0.1f) {
        _flashBannerLbl.text = @"🏆 مهمة مكتملة! · MISSION PASSED";
        _flashBannerLbl.backgroundColor = ColRGBA(0.75, 0.56, 0.04, 0.90);
        _flashBannerLbl.hidden = NO;
    } else if (_hudSnap[136] > 0.1f) {
        _flashBannerLbl.text = [NSString stringWithFormat:@"💵 +%d دج", (int)_hudSnap[137]];
        _flashBannerLbl.backgroundColor = ColRGBA(0.05, 0.50, 0.25, 0.84);
        _flashBannerLbl.hidden = NO;
    } else if (_hudSnap[127] > 0.1f) {
        _flashBannerLbl.text = @"📸 رادار السرعة! خفّف السرعة";
        _flashBannerLbl.backgroundColor = ColRGBA(0.80, 0.36, 0.04, 0.84);
        _flashBannerLbl.hidden = NO;
    } else {
        _flashBannerLbl.hidden = YES;
    }

    // Tactical Aim Crosshair + Hit/Kill/Headshot X-Marker
    _crosshairView.hidden = (_hudSnap[185] < 0.5f && !_aim);
    if (_hudSnap[181] > 0.05f) {
        _hitMarkLbl.text = @"✕ HEADSHOT";
        _hitMarkLbl.textColor = ColRGBA(1.0, 0.20, 0.22, 1.0);
        _hitMarkLbl.hidden = NO;
    } else if (_hudSnap[180] > 0.05f) {
        _hitMarkLbl.text = @"✕ KILL";
        _hitMarkLbl.textColor = ColRGBA(1.0, 0.78, 0.12, 1.0);
        _hitMarkLbl.hidden = NO;
    } else if (_hudSnap[179] > 0.05f) {
        _hitMarkLbl.text = @"✕";
        _hitMarkLbl.textColor = [UIColor whiteColor];
        _hitMarkLbl.hidden = NO;
    } else {
        _hitMarkLbl.hidden = YES;
    }

    // Contextual Proximity Action Button (Hanout Ammi Omar / Grand Chaabi Café)
    if (!driving && _hudSnap[186] > 0.5f) {
        _proxKind = 1;
        [_proxActionBtn setTitle:@"🛒 دخول حانوت عمي عمر" forState:UIControlStateNormal];
        StylePill(_proxActionBtn, ColRGBA(0.06, 0.54, 0.30, 0.94), ColRGBA(0.98, 0.82, 0.15, 1.0), 1.8, 18);
        _proxActionBtn.hidden = NO;
    } else if (!driving && _hudSnap[110] > 0.5f) {
        _proxKind = 2;
        BOOL seated = (_hudSnap[111] > 0.5f);
        [_proxActionBtn setTitle:(seated ? @"🧍 نهوض من المقهى" : @"☕ اجلس واشرب أتاي") forState:UIControlStateNormal];
        StylePill(_proxActionBtn, ColRGBA(0.42, 0.24, 0.08, 0.94), ColRGBA(0.98, 0.82, 0.35, 1.0), 1.8, 18);
        _proxActionBtn.hidden = NO;
    } else {
        _proxKind = 0;
        _proxActionBtn.hidden = YES;
    }

    // Auto-save whenever engine flags dirty counter
    const int saveCnt = (int)_hudSnap[147];
    if (saveCnt != _lastSaveCounter && _lastSaveCounter >= 0) {
        [self persistSignedSave];
    }
    _lastSaveCounter = saveCnt;
}

#pragma mark - Build Full-Screen Lobby & 4-Slide GTA Intro

- (UIImage *)loadAssetImage:(NSString *)rel {
    NSString *p = [_assetsRootNS stringByAppendingPathComponent:rel];
    return [UIImage imageWithContentsOfFile:p];
}

- (void)buildLobbyUI {
    _lobbyView = [[UIView alloc] initWithFrame:self.view.bounds];
    _lobbyView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _lobbyView.backgroundColor = ColRGBA(0.024, 0.055, 0.098, 1.0);
    [self.view addSubview:_lobbyView];

    _lobbyBgView = [[UIImageView alloc] initWithFrame:_lobbyView.bounds];
    _lobbyBgView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _lobbyBgView.contentMode = UIViewContentModeScaleAspectFill;
    _lobbyBgView.clipsToBounds = YES;
    UIImage *bg = [self loadAssetImage:@"textures/lobby_hero_bg.jpg"];
    if (!bg) bg = [self loadAssetImage:@"splash/ElBahdja_Splash.jpg"];
    _lobbyBgView.image = bg;
    [_lobbyView addSubview:_lobbyBgView];

    UIView *scrim = [[UIView alloc] initWithFrame:_lobbyView.bounds];
    scrim.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    scrim.backgroundColor = ColRGBA(0.015, 0.04, 0.08, 0.56);
    [_lobbyView addSubview:scrim];

    UIStackView *stack = [[UIStackView alloc] init];
    stack.tag = 9001;
    stack.axis = UILayoutConstraintAxisVertical;
    stack.alignment = UIStackViewAlignmentCenter;
    stack.spacing = 10;
    [_lobbyView addSubview:stack];

    UILabel *badge = [[UILabel alloc] init];
    badge.text = @"  🇩🇿 DZ · 16  |  v18.0.0 APEX M4  |  🛡️ نسخة كاملة مطابقة 100%  ";
    badge.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBold];
    badge.textColor = ColRGBA(0.32, 0.96, 0.72, 1.0);
    StylePill(badge, ColRGBA(0.04, 0.14, 0.22, 0.86), ColRGBA(0.20, 0.85, 0.56, 0.8), 1.3, 14);
    [stack addArrangedSubview:badge];

    UILabel *title = [[UILabel alloc] init];
    title.text = @"ALGER HOMTI · الجزائر حومتي 16";
    title.font = [UIFont systemFontOfSize:34 weight:UIFontWeightBlack];
    title.textColor = ColRGBA(0.98, 0.82, 0.10, 1.0);
    title.textAlignment = NSTextAlignmentCenter;
    title.adjustsFontSizeToFitWidth = YES;
    title.layer.shadowColor = [UIColor blackColor].CGColor;
    title.layer.shadowOpacity = 0.85;
    title.layer.shadowRadius = 8;
    title.layer.shadowOffset = CGSizeMake(0, 3);
    [stack addArrangedSubview:title];

    UILabel *sub = [[UILabel alloc] init];
    sub.text = @"100 مجسم 3D واقعي · شخصية لاما · بوتات الجزائر · 97 مركبة · 24 مهمة · حانوت عمي عمر";
    sub.font = [UIFont systemFontOfSize:14 weight:UIFontWeightSemibold];
    sub.textColor = ColRGBA(0.92, 0.96, 1.0, 0.94);
    sub.textAlignment = NSTextAlignmentCenter;
    sub.adjustsFontSizeToFitWidth = YES;
    [stack addArrangedSubview:sub];

    UIStackView *btnRow = [[UIStackView alloc] init];
    btnRow.axis = UILayoutConstraintAxisHorizontal;
    btnRow.spacing = 14;
    [stack addArrangedSubview:btnRow];

    _lobbyPlayBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    [_lobbyPlayBtn setTitle:@"▶   ابدأ اللعب · PLAY NOW" forState:UIControlStateNormal];
    _lobbyPlayBtn.titleLabel.font = [UIFont systemFontOfSize:20 weight:UIFontWeightBlack];
    [_lobbyPlayBtn setTitleColor:ColRGBA(0.03, 0.06, 0.08, 1.0) forState:UIControlStateNormal];
    StylePill(_lobbyPlayBtn, ColRGBA(0.98, 0.80, 0.09, 1.0), [UIColor whiteColor], 2.0, 26);
    _lobbyPlayBtn.contentEdgeInsets = UIEdgeInsetsMake(12, 34, 12, 34);
    [_lobbyPlayBtn addTarget:self action:@selector(onTapPlay) forControlEvents:UIControlEventTouchUpInside];
    [btnRow addArrangedSubview:_lobbyPlayBtn];

    UIButton *introBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    [introBtn setTitle:@"🎬 قصة المقدمة" forState:UIControlStateNormal];
    introBtn.titleLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightBold];
    [introBtn setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(introBtn, ColRGBA(0.06, 0.16, 0.28, 0.88), ColRGBA(0.30, 0.84, 1.0, 0.8), 1.5, 24);
    introBtn.contentEdgeInsets = UIEdgeInsetsMake(12, 22, 12, 22);
    [introBtn addTarget:self action:@selector(onTapShowIntro) forControlEvents:UIControlEventTouchUpInside];
    [btnRow addArrangedSubview:introBtn];

    _lobbyProgress = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _lobbyProgress.progressTintColor = ColRGBA(0.16, 0.88, 0.54, 1.0);
    _lobbyProgress.trackTintColor = ColRGBA(1, 1, 1, 0.20);
    _lobbyProgress.layer.cornerRadius = 4;
    _lobbyProgress.clipsToBounds = YES;
    [_lobbyProgress.widthAnchor constraintEqualToConstant:360].active = YES;
    [_lobbyProgress.heightAnchor constraintEqualToConstant:8].active = YES;
    [stack addArrangedSubview:_lobbyProgress];

    _lobbyStatusLbl = [[UILabel alloc] init];
    _lobbyStatusLbl.text = @"⏳ جاري تحميل المجسمات الواقعية 3D...";
    _lobbyStatusLbl.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBold];
    _lobbyStatusLbl.textColor = ColRGBA(0.98, 0.85, 0.32, 1.0);
    [stack addArrangedSubview:_lobbyStatusLbl];
}

- (void)buildIntroUI {
    _introView = [[UIView alloc] initWithFrame:self.view.bounds];
    _introView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _introView.backgroundColor = [UIColor blackColor];
    _introView.hidden = YES;
    [self.view addSubview:_introView];

    _introImg = [[UIImageView alloc] initWithFrame:_introView.bounds];
    _introImg.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _introImg.contentMode = UIViewContentModeScaleAspectFill;
    _introImg.clipsToBounds = YES;
    [_introView addSubview:_introImg];

    UIView *bar = [[UIView alloc] initWithFrame:CGRectZero];
    bar.tag = 9101;
    bar.backgroundColor = ColRGBA(0.02, 0.05, 0.10, 0.78);
    [_introView addSubview:bar];

    _introTitleLbl = [[UILabel alloc] init];
    _introTitleLbl.font = [UIFont systemFontOfSize:24 weight:UIFontWeightBlack];
    _introTitleLbl.textColor = ColRGBA(0.98, 0.82, 0.10, 1.0);
    _introTitleLbl.textAlignment = NSTextAlignmentRight;
    [bar addSubview:_introTitleLbl];

    _introSubLbl = [[UILabel alloc] init];
    _introSubLbl.font = [UIFont systemFontOfSize:15 weight:UIFontWeightSemibold];
    _introSubLbl.textColor = [UIColor whiteColor];
    _introSubLbl.textAlignment = NSTextAlignmentRight;
    _introSubLbl.numberOfLines = 2;
    [bar addSubview:_introSubLbl];

    UIButton *nextBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    nextBtn.tag = 9102;
    [nextBtn setTitle:@"التالي ▶" forState:UIControlStateNormal];
    nextBtn.titleLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightBlack];
    [nextBtn setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StylePill(nextBtn, ColRGBA(0.98, 0.80, 0.09, 1.0), [UIColor whiteColor], 1.5, 20);
    [nextBtn addTarget:self action:@selector(onTapIntroNext) forControlEvents:UIControlEventTouchUpInside];
    [bar addSubview:nextBtn];

    UIButton *skipBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    skipBtn.tag = 9103;
    [skipBtn setTitle:@"تخطي ⏭" forState:UIControlStateNormal];
    skipBtn.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBold];
    [skipBtn setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(skipBtn, ColRGBA(0.10, 0.16, 0.24, 0.85), ColRGBA(1, 1, 1, 0.4), 1.0, 16);
    [skipBtn addTarget:self action:@selector(onTapPlay) forControlEvents:UIControlEventTouchUpInside];
    [_introView addSubview:skipBtn];
}

- (void)showIntroSlide:(int)idx {
    static const char* kImgs[4] = {
        "textures/intro_01_casbah.jpg",
        "textures/intro_02_hero.jpg",
        "textures/intro_03_chase.jpg",
        "textures/intro_04_djamaa.jpg"
    };
    static const char* kTitles[4] = {
        "القصبة والجزائر البهجة 16 🇩🇿",
        "لاما · بطل الحومة ببدلة لاكوست 🐊",
        "مطاردات الأمن الوطني DGSN و 97 مركبة 🚔",
        "جامع الجزائر ومقام الشهيد · عالم مفتوح 🕌"
    };
    static const char* kSubs[4] = {
        "استكشف 24 حياً عاصمياً حقيقياً من باب الوادي إلى حيدرة والصابلات وحانوت عمي عمر.",
        "24 مهمة عصابات بأصوات عربية جزائرية أصلية، أسلحة، مقهى شعبي وأجواء حقيقية 100%.",
        "قُد BMW M4 Competition G82 @m4abod، TMAX 560 و 97 مركبة كاملة مع فيزياء واقعية.",
        "انطلق الآن بكل المجسمات الواقعية 100/100 على كامل شاشة الآيفون!"
    };
    if (idx >= 4) { [self onTapPlay]; return; }
    _introIdx = idx;
    _introImg.image = [self loadAssetImage:[NSString stringWithUTF8String:kImgs[idx]]];
    _introTitleLbl.text = [NSString stringWithUTF8String:kTitles[idx]];
    _introSubLbl.text = [NSString stringWithUTF8String:kSubs[idx]];
}

- (void)onTapShowIntro {
    _introView.hidden = NO;
    [self showIntroSlide:0];
}

- (void)onTapIntroNext {
    [self showIntroSlide:_introIdx + 1];
}

- (void)onTapPlay {
    _inGame = YES;
    _introView.hidden = YES;
    [UIView animateWithDuration:0.25 animations:^{
        self->_lobbyView.alpha = 0.0;
    } completion:^(BOOL finished) {
        (void)finished;
        self->_lobbyView.hidden = YES;
    }];
    _touchPad.hidden = NO;
    _hudView.hidden = NO;
    [_audio startAmbient];
    if (_engine) DzEngine_TriggerAction(_engine, 0, 0);
}

#pragma mark - Build Complete Native Arabic HUD

- (UIButton *)makeTopBtn:(NSString *)title bg:(UIColor *)bg border:(UIColor *)border action:(SEL)sel {
    UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
    [b setTitle:title forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont systemFontOfSize:13 weight:UIFontWeightHeavy];
    [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(b, bg, border, 1.3, 15);
    b.contentEdgeInsets = UIEdgeInsetsMake(6, 11, 6, 11);
    [b addTarget:self action:sel forControlEvents:UIControlEventTouchUpInside];
    return b;
}

- (UIButton *)makeRoundTapBtn:(NSString *)title size:(CGFloat)sz bg:(UIColor *)bg border:(UIColor *)border font:(CGFloat)fs action:(SEL)sel {
    UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
    b.frame = CGRectMake(0, 0, sz, sz);
    [b setTitle:title forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont systemFontOfSize:fs weight:UIFontWeightBlack];
    b.titleLabel.adjustsFontSizeToFitWidth = YES;
    [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(b, bg, border, 1.8, sz * 0.5);
    [b addTarget:self action:sel forControlEvents:UIControlEventTouchUpInside];
    return b;
}

- (HoldButton *)makeHoldBtn:(NSString *)title frame:(CGRect)fr bg:(UIColor *)bg border:(UIColor *)border font:(CGFloat)fs radius:(CGFloat)rad block:(void(^)(BOOL))blk {
    HoldButton *b = [[HoldButton alloc] initWithFrame:fr];
    [b setTitle:title forState:UIControlStateNormal];
    b.titleLabel.font = [UIFont systemFontOfSize:fs weight:UIFontWeightBlack];
    b.titleLabel.adjustsFontSizeToFitWidth = YES;
    [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(b, bg, border, 2.0, rad);
    b.onHoldChange = blk;
    return b;
}

- (void)buildHudUI {
    GameViewController * __weak weakSelf = self;

    _touchPad = [[TouchPadView alloc] initWithFrame:self.view.bounds];
    _touchPad.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _touchPad.hidden = YES;
    _touchPad.onStick = ^(float sx, float sy) {
        GameViewController *ss = weakSelf;
        if (ss) { ss->_stickX = sx; ss->_stickY = sy; }
    };
    _touchPad.onCamDrag = ^(float dx, float dy) {
        GameViewController *ss = weakSelf;
        if (ss && ss->_engine) DzEngine_AddCameraDrag(ss->_engine, dx, dy);
    };
    [self.view addSubview:_touchPad];

    _hudView = [[PassthroughView alloc] initWithFrame:self.view.bounds];
    _hudView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _hudView.hidden = YES;
    [self.view addSubview:_hudView];

    // Circular GTA Radar Minimap (top-left)
    _radar = [[RadarMinimapView alloc] initWithFrame:CGRectMake(14, 12, 108, 108)];
    [_hudView addSubview:_radar];

    _districtLbl = [[UILabel alloc] init];
    _districtLbl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
    _districtLbl.textColor = [UIColor whiteColor];
    _districtLbl.textAlignment = NSTextAlignmentCenter;
    StylePill(_districtLbl, ColRGBA(0.03, 0.08, 0.15, 0.80), ColRGBA(0.20, 0.85, 0.56, 0.6), 1.0, 9);
    [_hudView addSubview:_districtLbl];

    // Top-right Stats card (Dinar, Respect, Health, Stamina, Ammo, Wanted)
    UIView *statsCard = [[UIView alloc] init];
    statsCard.tag = 8001;
    StylePill(statsCard, ColRGBA(0.03, 0.08, 0.16, 0.80), ColRGBA(0.98, 0.82, 0.12, 0.55), 1.2, 12);
    [_hudView addSubview:statsCard];

    _dinarLbl = [[UILabel alloc] init];
    _dinarLbl.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBlack];
    _dinarLbl.textColor = ColRGBA(0.32, 0.98, 0.58, 1.0);
    _dinarLbl.textAlignment = NSTextAlignmentRight;
    [statsCard addSubview:_dinarLbl];

    _hpBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _hpBar.progressTintColor = ColRGBA(0.95, 0.22, 0.28, 1.0);
    _hpBar.trackTintColor = ColRGBA(1, 1, 1, 0.18);
    _hpBar.progress = 1.0;
    [statsCard addSubview:_hpBar];

    _stamBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _stamBar.progressTintColor = ColRGBA(0.20, 0.82, 1.0, 1.0);
    _stamBar.trackTintColor = ColRGBA(1, 1, 1, 0.18);
    _stamBar.progress = 1.0;
    [statsCard addSubview:_stamBar];

    _ammoLbl = [[UILabel alloc] init];
    _ammoLbl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
    _ammoLbl.textColor = ColRGBA(0.95, 0.96, 1.0, 0.92);
    _ammoLbl.textAlignment = NSTextAlignmentRight;
    [statsCard addSubview:_ammoLbl];

    _wantedLbl = [[UILabel alloc] init];
    _wantedLbl.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBlack];
    _wantedLbl.textColor = ColRGBA(1.0, 0.82, 0.15, 1.0);
    _wantedLbl.textAlignment = NSTextAlignmentCenter;
    StylePill(_wantedLbl, ColRGBA(0.75, 0.10, 0.18, 0.88), ColRGBA(0.25, 0.65, 1.0, 0.95), 1.5, 10);
    _wantedLbl.hidden = YES;
    [_hudView addSubview:_wantedLbl];

    // Top-center toolbar matching Android APK
    UIStackView *topBar = [[UIStackView alloc] init];
    topBar.tag = 8002;
    topBar.axis = UILayoutConstraintAxisHorizontal;
    topBar.spacing = 6;
    [topBar addArrangedSubview:[self makeTopBtn:@"🚘 97" bg:ColRGBA(0.08, 0.24, 0.44, 0.86) border:ColRGBA(0.30, 0.86, 1.0, 0.8) action:@selector(openShowroom)]];
    [topBar addArrangedSubview:[self makeTopBtn:@"🛒 حانوت" bg:ColRGBA(0.06, 0.36, 0.22, 0.86) border:ColRGBA(0.24, 0.92, 0.56, 0.8) action:@selector(openHanout)]];
    [topBar addArrangedSubview:[self makeTopBtn:@"🎯 مهام" bg:ColRGBA(0.42, 0.30, 0.04, 0.86) border:ColRGBA(0.98, 0.82, 0.15, 0.8) action:@selector(openMissions)]];
    [topBar addArrangedSubview:[self makeTopBtn:@"🎙️ أصوات" bg:ColRGBA(0.32, 0.12, 0.38, 0.86) border:ColRGBA(0.86, 0.48, 1.0, 0.8) action:@selector(openVoices)]];
    [topBar addArrangedSubview:[self makeTopBtn:@"⚙️" bg:ColRGBA(0.10, 0.14, 0.22, 0.86) border:ColRGBA(0.75, 0.85, 0.95, 0.6) action:@selector(openSettings)]];
    [_hudView addSubview:topBar];

    // Compact Mission pill under topBar
    _missionBanner = [[UIView alloc] init];
    StylePill(_missionBanner, ColRGBA(0.03, 0.08, 0.15, 0.72), ColRGBA(0.98, 0.82, 0.12, 0.48), 1.0, 10);
    UITapGestureRecognizer *mtap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(openMissions)];
    [_missionBanner addGestureRecognizer:mtap];
    [_hudView addSubview:_missionBanner];

    _missionTitleLbl = [[UILabel alloc] init];
    _missionTitleLbl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
    _missionTitleLbl.textColor = ColRGBA(0.98, 0.84, 0.22, 1.0);
    _missionTitleLbl.textAlignment = NSTextAlignmentCenter;
    [_missionBanner addSubview:_missionTitleLbl];

    _missionMetaLbl = [[UILabel alloc] init];
    _missionMetaLbl.font = [UIFont systemFontOfSize:10 weight:UIFontWeightSemibold];
    _missionMetaLbl.textColor = ColRGBA(0.90, 0.95, 1.0, 0.90);
    _missionMetaLbl.textAlignment = NSTextAlignmentCenter;
    [_missionBanner addSubview:_missionMetaLbl];

    // FPS + 3D GLB + Bots status pill
    _fpsLbl = [[UILabel alloc] init];
    _fpsLbl.font = [UIFont monospacedDigitSystemFontOfSize:10 weight:UIFontWeightBold];
    _fpsLbl.textColor = ColRGBA(0.65, 0.95, 0.82, 0.95);
    _fpsLbl.textAlignment = NSTextAlignmentCenter;
    StylePill(_fpsLbl, ColRGBA(0.02, 0.06, 0.12, 0.68), ColRGBA(0.3, 0.9, 0.7, 0.35), 0.8, 7);
    [_hudView addSubview:_fpsLbl];

    _debugLbl = [[UILabel alloc] init];
    _debugLbl.font = [UIFont monospacedDigitSystemFontOfSize:10 weight:UIFontWeightBold];
    _debugLbl.textColor = ColRGBA(0.98, 0.90, 0.40, 1.0);
    _debugLbl.textAlignment = NSTextAlignmentCenter;
    StylePill(_debugLbl, ColRGBA(0, 0, 0, 0.72), ColRGBA(0.98, 0.82, 0.12, 0.5), 0.8, 6);
    _debugLbl.hidden = YES;
    [_hudView addSubview:_debugLbl];

    // Active Vehicle Speed/Plate Card (bottom-center)
    _vehCard = [[UIView alloc] init];
    StylePill(_vehCard, ColRGBA(0.03, 0.08, 0.16, 0.78), ColRGBA(0.28, 0.86, 1.0, 0.55), 1.2, 12);
    [_hudView addSubview:_vehCard];

    _vehNameLbl = [[UILabel alloc] init];
    _vehNameLbl.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBlack];
    _vehNameLbl.textColor = [UIColor whiteColor];
    _vehNameLbl.textAlignment = NSTextAlignmentCenter;
    _vehNameLbl.adjustsFontSizeToFitWidth = YES;
    [_vehCard addSubview:_vehNameLbl];

    _plateLbl = [[UILabel alloc] init];
    _plateLbl.font = [UIFont monospacedDigitSystemFontOfSize:10 weight:UIFontWeightHeavy];
    _plateLbl.textColor = ColRGBA(0.06, 0.06, 0.06, 1.0);
    _plateLbl.textAlignment = NSTextAlignmentCenter;
    StylePill(_plateLbl, ColRGBA(0.98, 0.85, 0.18, 0.95), [UIColor blackColor], 0.8, 4);
    [_vehCard addSubview:_plateLbl];

    _speedLbl = [[UILabel alloc] init];
    _speedLbl.font = [UIFont monospacedDigitSystemFontOfSize:14 weight:UIFontWeightBlack];
    _speedLbl.textColor = ColRGBA(0.32, 0.96, 1.0, 1.0);
    _speedLbl.textAlignment = NSTextAlignmentCenter;
    [_vehCard addSubview:_speedLbl];

    _nitroBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _nitroBar.progressTintColor = ColRGBA(1.0, 0.45, 0.08, 1.0);
    _nitroBar.trackTintColor = ColRGBA(1, 1, 1, 0.18);
    _nitroBar.hidden = YES;
    [_vehCard addSubview:_nitroBar];

    // Mission dialogue subtitle box + skip parley button
    _subtitleBox = [[UIView alloc] init];
    StylePill(_subtitleBox, ColRGBA(0.02, 0.05, 0.10, 0.86), ColRGBA(0.98, 0.82, 0.12, 0.78), 1.4, 12);
    _subtitleBox.hidden = YES;
    [_hudView addSubview:_subtitleBox];

    _subtitleLbl = [[UILabel alloc] init];
    _subtitleLbl.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBold];
    _subtitleLbl.textColor = [UIColor whiteColor];
    _subtitleLbl.textAlignment = NSTextAlignmentCenter;
    _subtitleLbl.numberOfLines = 2;
    [_subtitleBox addSubview:_subtitleLbl];

    UIButton *skipDlg = [UIButton buttonWithType:UIButtonTypeSystem];
    skipDlg.tag = 8010;
    [skipDlg setTitle:@"تخطي ⏭" forState:UIControlStateNormal];
    skipDlg.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
    [skipDlg setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StylePill(skipDlg, ColRGBA(0.98, 0.82, 0.12, 0.95), [UIColor whiteColor], 0.8, 8);
    [skipDlg addTarget:self action:@selector(onSkipParley) forControlEvents:UIControlEventTouchUpInside];
    [_subtitleBox addSubview:skipDlg];

    // Big center flash banner (Busted / Escaped / Mission Passed)
    _flashBannerLbl = [[UILabel alloc] init];
    _flashBannerLbl.font = [UIFont systemFontOfSize:22 weight:UIFontWeightBlack];
    _flashBannerLbl.textColor = [UIColor whiteColor];
    _flashBannerLbl.textAlignment = NSTextAlignmentCenter;
    _flashBannerLbl.layer.cornerRadius = 14;
    _flashBannerLbl.clipsToBounds = YES;
    _flashBannerLbl.hidden = YES;
    [_hudView addSubview:_flashBannerLbl];

    // Center tactical crosshair + hitmarker
    _crosshairView = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 26, 26)];
    _crosshairView.userInteractionEnabled = NO;
    _crosshairView.hidden = YES;
    UIView *chH = [[UIView alloc] initWithFrame:CGRectMake(3, 12, 20, 2)]; chH.backgroundColor = ColRGBA(1, 1, 1, 0.9);
    UIView *chV = [[UIView alloc] initWithFrame:CGRectMake(12, 3, 2, 20)]; chV.backgroundColor = ColRGBA(1, 1, 1, 0.9);
    [_crosshairView addSubview:chH]; [_crosshairView addSubview:chV];
    [_hudView addSubview:_crosshairView];

    _hitMarkLbl = [[UILabel alloc] initWithFrame:CGRectMake(0, 0, 120, 26)];
    _hitMarkLbl.font = [UIFont systemFontOfSize:15 weight:UIFontWeightBlack];
    _hitMarkLbl.textAlignment = NSTextAlignmentCenter;
    _hitMarkLbl.userInteractionEnabled = NO;
    _hitMarkLbl.hidden = YES;
    [_hudView addSubview:_hitMarkLbl];

    // Contextual Proximity Button (Hanout / Café)
    _proxActionBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    _proxActionBtn.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBlack];
    [_proxActionBtn setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [_proxActionBtn addTarget:self action:@selector(onTapProxAction) forControlEvents:UIControlEventTouchUpInside];
    _proxActionBtn.hidden = YES;
    [_hudView addSubview:_proxActionBtn];

    // ================= ON-FOOT CONTROLS =================
    _footControls = [[PassthroughView alloc] initWithFrame:self.view.bounds];
    _footControls.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [_hudView addSubview:_footControls];

    HoldButton *atkBtn = [self makeHoldBtn:@"🔥\nهجوم" frame:CGRectMake(0, 0, 72, 72)
                                        bg:ColRGBA(0.84, 0.14, 0.20, 0.88) border:ColRGBA(1.0, 0.65, 0.65, 0.95)
                                      font:14 radius:36 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_attack = p;
    }];
    atkBtn.tag = 7001; [_footControls addSubview:atkBtn];

    HoldButton *sprBtn = [self makeHoldBtn:@"🏃\nركض" frame:CGRectMake(0, 0, 58, 58)
                                        bg:ColRGBA(0.08, 0.44, 0.72, 0.82) border:ColRGBA(0.40, 0.88, 1.0, 0.85)
                                      font:12 radius:29 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_sprint = p;
    }];
    sprBtn.tag = 7002; [_footControls addSubview:sprBtn];

    HoldButton *jmpBtn = [self makeHoldBtn:@"⬆️\nقفز" frame:CGRectMake(0, 0, 56, 56)
                                        bg:ColRGBA(0.10, 0.56, 0.34, 0.82) border:ColRGBA(0.45, 0.98, 0.70, 0.85)
                                      font:12 radius:28 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_jump = p;
    }];
    jmpBtn.tag = 7003; [_footControls addSubview:jmpBtn];

    HoldButton *aimBtn = [self makeHoldBtn:@"🎯" frame:CGRectMake(0, 0, 50, 50)
                                        bg:ColRGBA(0.24, 0.18, 0.42, 0.82) border:ColRGBA(0.82, 0.66, 1.0, 0.85)
                                      font:19 radius:25 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_aim = p;
    }];
    aimBtn.tag = 7004; [_footControls addSubview:aimBtn];

    _mountBtn = [self makeRoundTapBtn:@"🚗\nركوب" size:58 bg:ColRGBA(0.76, 0.56, 0.04, 0.88)
                               border:ColRGBA(0.98, 0.86, 0.25, 0.95) font:12 action:@selector(onTapMount)];
    _mountBtn.tag = 7005; _mountBtn.titleLabel.numberOfLines = 2; _mountBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    [_footControls addSubview:_mountBtn];

    _weaponBtn = [self makeRoundTapBtn:@"✊" size:48 bg:ColRGBA(0.14, 0.18, 0.26, 0.86)
                                border:ColRGBA(0.98, 0.82, 0.18, 0.8) font:20 action:@selector(onTapWeaponCycle)];
    _weaponBtn.tag = 7006; [_footControls addSubview:_weaponBtn];

    UIButton *covBtn = [self makeRoundTapBtn:@"🛡️" size:46 bg:ColRGBA(0.16, 0.26, 0.36, 0.82)
                                      border:ColRGBA(0.45, 0.85, 1.0, 0.75) font:18 action:@selector(onTapCover)];
    covBtn.tag = 7007; [_footControls addSubview:covBtn];

    UIButton *relBtn = [self makeRoundTapBtn:@"🔄" size:44 bg:ColRGBA(0.18, 0.22, 0.30, 0.82)
                                      border:ColRGBA(1, 1, 1, 0.55) font:17 action:@selector(onTapReload)];
    relBtn.tag = 7008; [_footControls addSubview:relBtn];

    UIButton *smkBtn = [self makeRoundTapBtn:@"🚬" size:44 bg:ColRGBA(0.28, 0.18, 0.10, 0.82)
                                      border:ColRGBA(0.98, 0.75, 0.42, 0.75) font:18 action:@selector(onTapSmoke)];
    smkBtn.tag = 7009; [_footControls addSubview:smkBtn];

    UIButton *grtBtn = [self makeRoundTapBtn:@"👋" size:44 bg:ColRGBA(0.08, 0.38, 0.24, 0.82)
                                      border:ColRGBA(0.36, 0.96, 0.66, 0.75) font:18 action:@selector(onTapGreet)];
    grtBtn.tag = 7010; [_footControls addSubview:grtBtn];

    UIButton *lacBtn = [self makeRoundTapBtn:@"🐊" size:44 bg:ColRGBA(0.04, 0.34, 0.20, 0.82)
                                      border:ColRGBA(0.98, 0.86, 0.24, 0.75) font:18 action:@selector(onTapLacoste)];
    lacBtn.tag = 7011; [_footControls addSubview:lacBtn];

    // ================= DRIVING CONTROLS =================
    _driveControls = [[PassthroughView alloc] initWithFrame:self.view.bounds];
    _driveControls.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _driveControls.hidden = YES;
    [_hudView addSubview:_driveControls];

    HoldButton *stL = [self makeHoldBtn:@"◀" frame:CGRectMake(0, 0, 82, 74)
                                     bg:ColRGBA(0.06, 0.14, 0.24, 0.82) border:ColRGBA(0.32, 0.86, 1.0, 0.85)
                                   font:30 radius:18 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_steerL = p ? 1.0f : 0.0f;
    }];
    stL.tag = 7101; [_driveControls addSubview:stL];

    HoldButton *stR = [self makeHoldBtn:@"▶" frame:CGRectMake(0, 0, 82, 74)
                                     bg:ColRGBA(0.06, 0.14, 0.24, 0.82) border:ColRGBA(0.32, 0.86, 1.0, 0.85)
                                   font:30 radius:18 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_steerR = p ? 1.0f : 0.0f;
    }];
    stR.tag = 7102; [_driveControls addSubview:stR];

    HoldButton *gasBtn = [self makeHoldBtn:@"⛽\nبنزين" frame:CGRectMake(0, 0, 74, 96)
                                        bg:ColRGBA(0.06, 0.56, 0.28, 0.88) border:ColRGBA(0.36, 1.0, 0.64, 0.95)
                                      font:14 radius:18 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_throttle = p ? 1.0f : 0.0f;
    }];
    gasBtn.titleLabel.numberOfLines = 2; gasBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    gasBtn.tag = 7103; [_driveControls addSubview:gasBtn];

    HoldButton *brkBtn = [self makeHoldBtn:@"🛑\nفرامل" frame:CGRectMake(0, 0, 68, 72)
                                        bg:ColRGBA(0.76, 0.12, 0.18, 0.88) border:ColRGBA(1.0, 0.60, 0.64, 0.95)
                                      font:13 radius:16 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_brake = p ? 1.0f : 0.0f;
    }];
    brkBtn.titleLabel.numberOfLines = 2; brkBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    brkBtn.tag = 7104; [_driveControls addSubview:brkBtn];

    HoldButton *drfBtn = [self makeHoldBtn:@"💨\nدريفت" frame:CGRectMake(0, 0, 58, 54)
                                        bg:ColRGBA(0.45, 0.26, 0.06, 0.84) border:ColRGBA(0.98, 0.78, 0.26, 0.9)
                                      font:11 radius:14 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_handbrake = p;
    }];
    drfBtn.titleLabel.numberOfLines = 2; drfBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    drfBtn.tag = 7105; [_driveControls addSubview:drfBtn];

    HoldButton *nosBtn = [self makeHoldBtn:@"🔥\nNOS" frame:CGRectMake(0, 0, 58, 58)
                                        bg:ColRGBA(0.86, 0.34, 0.04, 0.90) border:ColRGBA(1.0, 0.86, 0.25, 1.0)
                                      font:13 radius:29 block:^(BOOL p) {
        GameViewController *ss = weakSelf;
        if (ss && ss->_engine) {
            ss->_nitro = p;
            DzEngine_SetGraphicsSetting(ss->_engine, 18 /*SET_NITRO_TRIGGER*/, p ? 1.0f : 0.0f);
        }
    }];
    nosBtn.titleLabel.numberOfLines = 2; nosBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    nosBtn.tag = 7106; [_driveControls addSubview:nosBtn];

    HoldButton *whlBtn = [self makeHoldBtn:@"🏍️" frame:CGRectMake(0, 0, 48, 48)
                                        bg:ColRGBA(0.24, 0.16, 0.44, 0.82) border:ColRGBA(0.76, 0.62, 1.0, 0.85)
                                      font:18 radius:24 block:^(BOOL p) {
        GameViewController *ss = weakSelf; if (ss) ss->_wheelie = p;
    }];
    whlBtn.tag = 7107; [_driveControls addSubview:whlBtn];

    UIButton *exitBtn = [self makeRoundTapBtn:@"🚪\nنزول" size:54 bg:ColRGBA(0.76, 0.56, 0.04, 0.90)
                                       border:ColRGBA(1, 0.9, 0.3, 1) font:11 action:@selector(onTapMount)];
    exitBtn.titleLabel.numberOfLines = 2; exitBtn.titleLabel.textAlignment = NSTextAlignmentCenter;
    exitBtn.tag = 7108; [_driveControls addSubview:exitBtn];

    UIButton *hornBtn = [self makeRoundTapBtn:@"📯" size:46 bg:ColRGBA(0.14, 0.24, 0.36, 0.84)
                                       border:ColRGBA(0.4, 0.88, 1, 0.8) font:18 action:@selector(onTapHorn)];
    hornBtn.tag = 7109; [_driveControls addSubview:hornBtn];

    UIButton *litBtn = [self makeRoundTapBtn:@"💡" size:44 bg:ColRGBA(0.24, 0.24, 0.10, 0.84)
                                      border:ColRGBA(1, 0.92, 0.36, 0.8) font:18 action:@selector(onTapLights)];
    litBtn.tag = 7110; [_driveControls addSubview:litBtn];

    UIButton *sirBtn = [self makeRoundTapBtn:@"🚨" size:44 bg:ColRGBA(0.42, 0.08, 0.18, 0.84)
                                      border:ColRGBA(0.35, 0.65, 1, 0.9) font:18 action:@selector(onTapSiren)];
    sirBtn.tag = 7111; [_driveControls addSubview:sirBtn];

    UIButton *camBtn = [self makeRoundTapBtn:@"🎥" size:44 bg:ColRGBA(0.12, 0.18, 0.28, 0.84)
                                      border:ColRGBA(1, 1, 1, 0.65) font:18 action:@selector(onTapCamMode)];
    camBtn.tag = 7112; [_driveControls addSubview:camBtn];
}

#pragma mark - Edge-to-Edge Full-Screen Responsive Layout

- (void)layoutAllOverlayFrames {
    const CGRect b = self.view.bounds;
    const CGFloat W = b.size.width;
    const CGFloat H = b.size.height;
    if (W < 100 || H < 100) return;

    // Tiny notch clearance only (keeps 100% edge-to-edge full-screen gameplay feel!)
    const UIEdgeInsets sa = self.view.safeAreaInsets;
    const CGFloat L = fmax(10.0, sa.left * 0.55);
    const CGFloat R = fmax(10.0, sa.right * 0.55);
    const CGFloat T = 8.0;
    const CGFloat B = fmax(8.0, sa.bottom * 0.40);

    // Lobby center stack
    UIView *lStack = [_lobbyView viewWithTag:9001];
    if (lStack) {
        CGFloat sw = fmin(W - 40.0, 680.0);
        lStack.frame = CGRectMake((W - sw) * 0.5, (H - 220.0) * 0.5, sw, 220.0);
    }

    // Intro bottom bar
    UIView *iBar = [_introView viewWithTag:9101];
    if (iBar) {
        iBar.frame = CGRectMake(0, H - 108.0, W, 108.0);
        _introTitleLbl.frame = CGRectMake(150.0, 12.0, W - 174.0 - R, 32.0);
        _introSubLbl.frame   = CGRectMake(150.0, 46.0, W - 174.0 - R, 46.0);
        UIView *nb = [iBar viewWithTag:9102];
        if (nb) nb.frame = CGRectMake(L + 10.0, 30.0, 120.0, 46.0);
    }
    UIView *sb = [_introView viewWithTag:9103];
    if (sb) sb.frame = CGRectMake(W - R - 100.0, 14.0, 90.0, 34.0);

    // Minimap top-left
    const CGFloat radSz = fmin(112.0, H * 0.29);
    _radar.frame = CGRectMake(L, T, radSz, radSz);
    _districtLbl.frame = CGRectMake(L - 2, T + radSz + 3, radSz + 26, 20);
    _fpsLbl.frame = CGRectMake(L - 2, T + radSz + 26, radSz + 52, 17);

    // Top-right Stats card
    UIView *stats = [_hudView viewWithTag:8001];
    const CGFloat stW = 192.0;
    stats.frame = CGRectMake(W - R - stW, T, stW, 68.0);
    _dinarLbl.frame = CGRectMake(8, 4, stW - 16, 18);
    _hpBar.frame    = CGRectMake(10, 26, stW - 20, 6);
    _stamBar.frame  = CGRectMake(10, 36, stW - 20, 5);
    _ammoLbl.frame  = CGRectMake(8, 46, stW - 16, 16);
    _wantedLbl.frame = CGRectMake(W - R - 134, T + 72, 134, 24);

    // Top-center toolbar & mission banner
    UIView *topBar = [_hudView viewWithTag:8002];
    const CGFloat tbW = fmin(370.0, W - L - R - radSz - stW - 20.0);
    topBar.frame = CGRectMake((W - tbW) * 0.5, T, tbW, 33.0);
    _missionBanner.frame = CGRectMake((W - 250.0) * 0.5, T + 37.0, 250.0, 32.0);
    _missionTitleLbl.frame = CGRectMake(6, 2, 238, 15);
    _missionMetaLbl.frame  = CGRectMake(6, 16, 238, 14);
    _debugLbl.frame = CGRectMake((W - 420.0) * 0.5, T + 72.0, 420.0, 18.0);

    // Bottom-center Vehicle card
    _vehCard.frame = CGRectMake((W - 196.0) * 0.5, H - B - 60.0, 196.0, 56.0);
    _vehNameLbl.frame = CGRectMake(6, 3, 184, 15);
    _plateLbl.frame   = CGRectMake(42, 20, 112, 14);
    _speedLbl.frame   = CGRectMake(6, 35, 184, 16);
    _nitroBar.frame   = CGRectMake(14, 51, 168, 3);

    // Subtitle box & flash banner & crosshair & prox button
    const CGFloat subW = fmin(W - 220.0, 480.0);
    _subtitleBox.frame = CGRectMake((W - subW) * 0.5, H - B - 118.0, subW, 50.0);
    _subtitleLbl.frame = CGRectMake(72, 4, subW - 82, 42);
    UIView *skipDlg = [_subtitleBox viewWithTag:8010];
    if (skipDlg) skipDlg.frame = CGRectMake(6, 11, 60, 28);

    _flashBannerLbl.frame = CGRectMake((W - 340.0) * 0.5, H * 0.28, 340.0, 44.0);
    _crosshairView.center = CGPointMake(W * 0.5, H * 0.5);
    _hitMarkLbl.center = CGPointMake(W * 0.5, H * 0.5 - 24.0);
    _proxActionBtn.frame = CGRectMake((W - 216.0) * 0.5, H - B - 102.0, 216.0, 38.0);

    // On-foot right-side cluster (big, ergonomic thumbs!)
    [_footControls viewWithTag:7001].frame = CGRectMake(W - R - 86,  H - B - 88,  74, 74); // Attack
    [_footControls viewWithTag:7002].frame = CGRectMake(W - R - 156, H - B - 74,  60, 60); // Sprint
    [_footControls viewWithTag:7003].frame = CGRectMake(W - R - 84,  H - B - 156, 58, 58); // Jump
    [_footControls viewWithTag:7004].frame = CGRectMake(W - R - 150, H - B - 140, 52, 52); // Aim
    [_footControls viewWithTag:7005].frame = CGRectMake(W - R - 224, H - B - 72,  58, 58); // Mount
    [_footControls viewWithTag:7006].frame = CGRectMake(W - R - 208, H - B - 134, 48, 48); // Weapon
    [_footControls viewWithTag:7007].frame = CGRectMake(W - R - 60,  H - B - 214, 48, 48); // Cover
    [_footControls viewWithTag:7008].frame = CGRectMake(W - R - 116, H - B - 206, 46, 46); // Reload
    // Extra lifestyle buttons on left edge above joystick
    [_footControls viewWithTag:7009].frame = CGRectMake(L + 2,   H - B - 196, 44, 44); // Smoke
    [_footControls viewWithTag:7010].frame = CGRectMake(L + 52,  H - B - 196, 44, 44); // Greet
    [_footControls viewWithTag:7011].frame = CGRectMake(L + 102, H - B - 196, 44, 44); // Lacoste

    // Driving controls (Left steer paddles, Right gas/brake/drift/NOS)
    [_driveControls viewWithTag:7101].frame = CGRectMake(L + 4,   H - B - 86,  84, 76); // Steer L
    [_driveControls viewWithTag:7102].frame = CGRectMake(L + 98,  H - B - 86,  84, 76); // Steer R
    [_driveControls viewWithTag:7109].frame = CGRectMake(L + 8,   H - B - 144, 46, 46); // Horn
    [_driveControls viewWithTag:7110].frame = CGRectMake(L + 62,  H - B - 144, 46, 46); // Lights
    [_driveControls viewWithTag:7111].frame = CGRectMake(L + 116, H - B - 144, 46, 46); // Siren
    [_driveControls viewWithTag:7112].frame = CGRectMake(L + 170, H - B - 144, 46, 46); // Camera

    [_driveControls viewWithTag:7103].frame = CGRectMake(W - R - 82,  H - B - 104, 74, 96); // Gas
    [_driveControls viewWithTag:7104].frame = CGRectMake(W - R - 160, H - B - 82,  68, 74); // Brake
    [_driveControls viewWithTag:7105].frame = CGRectMake(W - R - 226, H - B - 66,  58, 56); // Drift
    [_driveControls viewWithTag:7106].frame = CGRectMake(W - R - 76,  H - B - 172, 60, 60); // NOS
    [_driveControls viewWithTag:7107].frame = CGRectMake(W - R - 142, H - B - 150, 50, 50); // Wheelie
    [_driveControls viewWithTag:7108].frame = CGRectMake(W - R - 216, H - B - 134, 54, 54); // Exit

    // Reposition active modal if open
    if (_modalBackdrop && !_modalBackdrop.hidden) {
        _modalBackdrop.frame = b;
        const CGFloat mw = fmin(W - 36.0, 690.0);
        const CGFloat mh = fmin(H - 28.0, 355.0);
        _modalCard.frame = CGRectMake((W - mw) * 0.5, (H - mh) * 0.5, mw, mh);
    }
}

#pragma mark - HUD Actions

- (void)onTapMount       { if (_engine) DzEngine_TriggerAction(_engine, 1, 0); }
- (void)onTapSmoke       { if (_engine) DzEngine_TriggerAction(_engine, 2, 0); }
- (void)onTapReload      { if (_engine) DzEngine_TriggerAction(_engine, 5, 0); }
- (void)onTapHorn        { if (_engine) DzEngine_TriggerAction(_engine, 6, 0); }
- (void)onTapGreet       { if (_engine) DzEngine_TriggerAction(_engine, 7, 0); }
- (void)onTapLacoste     { if (_engine) DzEngine_TriggerAction(_engine, 9, 0); }
- (void)onTapCover       { if (_engine) DzEngine_SetGraphicsSetting(_engine, 44, -1.0f); }
- (void)onTapLights      { if (_engine) DzEngine_SetGraphicsSetting(_engine, 19, -1.0f); }
- (void)onTapSiren       { if (_engine) DzEngine_SetGraphicsSetting(_engine, 20, -1.0f); }
- (void)onTapCamMode     { if (_engine) DzEngine_SetGraphicsSetting(_engine, 21, -1.0f); }
- (void)onSkipParley     { if (_engine) DzEngine_SetGraphicsSetting(_engine, 37, 1.0f); }

- (void)onTapWeaponCycle {
    _weaponSlot = (_weaponSlot + 1) % 3;
    if (_engine) DzEngine_TriggerAction(_engine, 4, _weaponSlot);
}

- (void)onTapProxAction {
    if (_proxKind == 1) [self openHanout];
    else if (_proxKind == 2 && _engine) DzEngine_SetGraphicsSetting(_engine, 25, -1.0f);
}

#pragma mark - Modal Shell Helper

- (void)closeModal {
    if (_modalBackdrop) {
        if (_modalCard.tag == 5502 && _engine) {
            DzEngine_SetGraphicsSetting(_engine, 41 /*SET_HANOUT_EVENT*/, 3.0f); // Ammi Omar bye!
        }
        [_modalBackdrop removeFromSuperview];
        _modalBackdrop = nil;
        _modalCard = nil;
    }
}

- (UIScrollView *)presentModalWithTitle:(NSString *)title tag:(NSInteger)tag headerExtra:(UIView *)extra {
    [self closeModal];
    const CGRect b = self.view.bounds;
    _modalBackdrop = [[UIView alloc] initWithFrame:b];
    _modalBackdrop.backgroundColor = ColRGBA(0.0, 0.02, 0.05, 0.68);
    [self.view addSubview:_modalBackdrop];

    const CGFloat mw = fmin(b.size.width - 36.0, 690.0);
    const CGFloat mh = fmin(b.size.height - 28.0, 355.0);
    _modalCard = [[UIView alloc] initWithFrame:CGRectMake((b.size.width - mw) * 0.5, (b.size.height - mh) * 0.5, mw, mh)];
    _modalCard.tag = tag;
    StylePill(_modalCard, ColRGBA(0.04, 0.09, 0.17, 0.96), ColRGBA(0.98, 0.82, 0.14, 0.80), 1.8, 18);
    [_modalBackdrop addSubview:_modalCard];

    UILabel *tl = [[UILabel alloc] initWithFrame:CGRectMake(54, 10, mw - 68, 28)];
    tl.text = title;
    tl.font = [UIFont systemFontOfSize:17 weight:UIFontWeightBlack];
    tl.textColor = ColRGBA(0.98, 0.84, 0.18, 1.0);
    tl.textAlignment = NSTextAlignmentRight;
    [_modalCard addSubview:tl];

    UIButton *cls = [UIButton buttonWithType:UIButtonTypeSystem];
    cls.frame = CGRectMake(12, 8, 34, 32);
    [cls setTitle:@"✕" forState:UIControlStateNormal];
    cls.titleLabel.font = [UIFont systemFontOfSize:16 weight:UIFontWeightBlack];
    [cls setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(cls, ColRGBA(0.76, 0.14, 0.20, 0.9), ColRGBA(1, 0.7, 0.7, 0.7), 1.0, 10);
    [cls addTarget:self action:@selector(closeModal) forControlEvents:UIControlEventTouchUpInside];
    [_modalCard addSubview:cls];

    CGFloat topY = 44.0;
    if (extra) {
        extra.frame = CGRectMake(12, topY, mw - 24, 30);
        [_modalCard addSubview:extra];
        topY += 36.0;
    }

    UIScrollView *sv = [[UIScrollView alloc] initWithFrame:CGRectMake(10, topY, mw - 20, mh - topY - 10)];
    sv.showsVerticalScrollIndicator = YES;
    [_modalCard addSubview:sv];
    return sv;
}

#pragma mark - 1. Full 97-Vehicle Showroom (56 v18 UltraCars + 41 Classic/Motos)

- (void)openShowroom {
    UIScrollView *tabScroll = [[UIScrollView alloc] init];
    tabScroll.showsHorizontalScrollIndicator = NO;
    NSArray<NSString *> *tabs = @[@"الكل (97)", @"🔥 M4 & v18 (56)", @"🏍️ دراجات (7)", @"🇩🇿 كلاسيك (34)"];
    CGFloat tx = 0;
    for (int i = 0; i < (int)tabs.count; ++i) {
        UIButton *tb = [UIButton buttonWithType:UIButtonTypeSystem];
        tb.tag = i;
        [tb setTitle:tabs[i] forState:UIControlStateNormal];
        tb.titleLabel.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
        [tb setTitleColor:(i == _showroomCat ? [UIColor blackColor] : [UIColor whiteColor]) forState:UIControlStateNormal];
        StylePill(tb, i == _showroomCat ? ColRGBA(0.98, 0.82, 0.12, 1.0) : ColRGBA(0.10, 0.18, 0.30, 0.9),
                  ColRGBA(0.32, 0.86, 1.0, 0.5), 1.0, 12);
        tb.frame = CGRectMake(tx, 0, 122, 28);
        [tb addTarget:self action:@selector(onTapShowroomTab:) forControlEvents:UIControlEventTouchUpInside];
        [tabScroll addSubview:tb];
        tx += 128;
    }
    tabScroll.contentSize = CGSizeMake(tx, 28);

    UIScrollView *sv = [self presentModalWithTitle:@"🚘 معرض الجزائر حومتي — 97 مركبة كاملة" tag:5501 headerExtra:tabScroll];
    const CGFloat cw = sv.bounds.size.width;
    const int cols = (cw > 560.0) ? 4 : 3;
    const CGFloat gap = 8.0;
    const CGFloat cardW = (cw - gap * (cols + 1)) / cols;
    const CGFloat cardH = 122.0;

    int idx = 0;
    auto addCard = [&](NSString *name, NSString *meta, NSString *thumbFile, UIColor *swatch, int engineSlot) {
        const int r = idx / cols;
        const int c = idx % cols;
        ++idx;
        UIButton *card = [[UIButton alloc] initWithFrame:CGRectMake(gap + c * (cardW + gap), gap + r * (cardH + gap), cardW, cardH)];
        card.tag = engineSlot;
        StylePill(card, ColRGBA(0.08, 0.14, 0.25, 0.95), ColRGBA(0.30, 0.82, 1.0, 0.45), 1.1, 12);
        [card addTarget:self action:@selector(onSelectVehicle:) forControlEvents:UIControlEventTouchUpInside];

        UIImageView *iv = [[UIImageView alloc] initWithFrame:CGRectMake(4, 4, cardW - 8, 66)];
        iv.contentMode = UIViewContentModeScaleAspectFill;
        iv.clipsToBounds = YES;
        iv.layer.cornerRadius = 8;
        iv.userInteractionEnabled = NO;
        iv.image = [self loadAssetImage:[@"textures/shop/" stringByAppendingString:thumbFile]];
        [card addSubview:iv];

        if (swatch) {
            UIView *dot = [[UIView alloc] initWithFrame:CGRectMake(cardW - 22, 10, 12, 12)];
            dot.backgroundColor = swatch;
            dot.layer.cornerRadius = 6;
            dot.layer.borderColor = [UIColor whiteColor].CGColor;
            dot.layer.borderWidth = 1.0;
            dot.userInteractionEnabled = NO;
            [card addSubview:dot];
        }

        UILabel *nl = [[UILabel alloc] initWithFrame:CGRectMake(5, 74, cardW - 10, 22)];
        nl.text = name;
        nl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
        nl.textColor = [UIColor whiteColor];
        nl.textAlignment = NSTextAlignmentCenter;
        nl.adjustsFontSizeToFitWidth = YES;
        nl.userInteractionEnabled = NO;
        [card addSubview:nl];

        UILabel *ml = [[UILabel alloc] initWithFrame:CGRectMake(5, 96, cardW - 10, 18)];
        ml.text = meta;
        ml.font = [UIFont systemFontOfSize:10 weight:UIFontWeightSemibold];
        ml.textColor = ColRGBA(0.36, 0.96, 0.72, 1.0);
        ml.textAlignment = NSTextAlignmentCenter;
        ml.userInteractionEnabled = NO;
        [card addSubview:ml];

        [sv addSubview:card];
    };

    if (_showroomCat == 0 || _showroomCat == 1) {
        const int uCnt = DzUltraCar_GetCount();
        for (int i = 0; i < uCnt; ++i) {
            DzUltraCarInfo info{};
            if (!DzUltraCar_GetInfo(i, &info)) continue;
            NSString *nm = [NSString stringWithUTF8String:info.nameEn];
            int ch = (int)roundf(info.powerKw * 1.35962f);
            NSString *mt = [NSString stringWithFormat:@"%d ch · %.0f km/h · %@", ch, info.topSpeedKmh, info.awd ? @"AWD" : @"RWD"];
            UIColor *sw = ColRGBA(info.paintR / 255.0, info.paintG / 255.0, info.paintB / 255.0, 1.0);
            addCard(nm, mt, [NSString stringWithUTF8String:ThumbForUltra(i)], sw, 41 + i);
        }
    }
    if (_showroomCat == 0 || _showroomCat == 2 || _showroomCat == 3) {
        for (int i = 0; i < 41; ++i) {
            const auto& e = kClassicVehicles[i];
            if (_showroomCat == 2 && e.cat != 1) continue;
            if (_showroomCat == 3 && e.cat != 4) continue;
            addCard([NSString stringWithUTF8String:e.titleAr],
                    e.cat == 1 ? @"🏍️ دراجة نارية · مجاني" : @"🇩🇿 الجزائر 16 · مجاني",
                    [NSString stringWithUTF8String:e.thumb], nil, e.slot);
        }
    }

    const int rows = (idx + cols - 1) / cols;
    sv.contentSize = CGSizeMake(cw, gap + rows * (cardH + gap));
}

- (void)onTapShowroomTab:(UIButton *)btn {
    _showroomCat = (int)btn.tag;
    [self openShowroom];
}

- (void)onSelectVehicle:(UIButton *)btn {
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 13 /*SET_GARAGE_VEHICLE*/, (float)btn.tag);
    }
    [self closeModal];
}

#pragma mark - 2. Hanout Ammi Omar (14 Algerian Products + Weapons & Ammo!)

- (void)openHanout {
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 41 /*SET_HANOUT_EVENT*/, 1.0f);
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.1 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            if (self->_engine && self->_modalCard && self->_modalCard.tag == 5502) {
                DzEngine_SetGraphicsSetting(self->_engine, 41, 2.0f);
            }
        });
    }
    NSString *title = [NSString stringWithFormat:@"🛒 حانوت عمي عمر · رصيدك: %d دج", (int)_hudSnap[105]];
    UIScrollView *sv = [self presentModalWithTitle:title tag:5502 headerExtra:nil];
    const CGFloat cw = sv.bounds.size.width;
    const int cols = (cw > 560.0) ? 4 : 3;
    const CGFloat gap = 8.0;
    const CGFloat cardW = (cw - gap * (cols + 1)) / cols;
    const CGFloat cardH = 92.0;

    for (int i = 0; i < 14; ++i) {
        const auto& it = kHanoutItems[i];
        int r = i / cols, c = i % cols;
        UIButton *card = [[UIButton alloc] initWithFrame:CGRectMake(gap + c * (cardW + gap), gap + r * (cardH + gap), cardW, cardH)];
        card.tag = it.idx;
        StylePill(card, ColRGBA(0.06, 0.16, 0.14, 0.94), ColRGBA(0.24, 0.90, 0.56, 0.6), 1.1, 12);
        [card addTarget:self action:@selector(onBuyHanoutItem:) forControlEvents:UIControlEventTouchUpInside];

        UILabel *el = [[UILabel alloc] initWithFrame:CGRectMake(0, 6, cardW, 28)];
        el.text = [NSString stringWithUTF8String:it.emoji];
        el.font = [UIFont systemFontOfSize:24];
        el.textAlignment = NSTextAlignmentCenter;
        el.userInteractionEnabled = NO;
        [card addSubview:el];

        UILabel *nl = [[UILabel alloc] initWithFrame:CGRectMake(4, 34, cardW - 8, 20)];
        nl.text = [NSString stringWithUTF8String:it.nameAr];
        nl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
        nl.textColor = [UIColor whiteColor];
        nl.textAlignment = NSTextAlignmentCenter;
        nl.adjustsFontSizeToFitWidth = YES;
        nl.userInteractionEnabled = NO;
        [card addSubview:nl];

        UILabel *fl = [[UILabel alloc] initWithFrame:CGRectMake(4, 53, cardW - 8, 14)];
        fl.text = [NSString stringWithUTF8String:it.effectAr];
        fl.font = [UIFont systemFontOfSize:9.5 weight:UIFontWeightSemibold];
        fl.textColor = ColRGBA(0.72, 0.96, 0.85, 0.9);
        fl.textAlignment = NSTextAlignmentCenter;
        fl.userInteractionEnabled = NO;
        [card addSubview:fl];

        UILabel *pl = [[UILabel alloc] initWithFrame:CGRectMake(cardW * 0.2, 70, cardW * 0.6, 17)];
        pl.text = [NSString stringWithFormat:@"%d دج", it.price];
        pl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
        pl.textColor = [UIColor blackColor];
        pl.textAlignment = NSTextAlignmentCenter;
        StylePill(pl, ColRGBA(0.98, 0.82, 0.14, 1.0), [UIColor clearColor], 0, 6);
        pl.userInteractionEnabled = NO;
        [card addSubview:pl];

        [sv addSubview:card];
    }

    // Armory & Tuning upgrades row below groceries
    const int rows = (14 + cols - 1) / cols;
    CGFloat y = gap + rows * (cardH + gap) + 8.0;
    NSArray<NSDictionary *> *armory = @[
        @{@"t": @"🔪 سكين كروندري",       @"tag": @101},
        @{@"t": @"🔫 مسدس 9mm",           @"tag": @102},
        @{@"t": @"📦 +15 رصاص (400 دج)",  @"tag": @103},
        @{@"t": @"⚡ تيربو سيارة",         @"tag": @104},
        @{@"t": @"🏍️ تعديل TMAX",         @"tag": @105},
    ];
    CGFloat bw = (cw - gap * 6.0) / 5.0;
    for (int i = 0; i < (int)armory.count; ++i) {
        UIButton *ab = [UIButton buttonWithType:UIButtonTypeSystem];
        ab.frame = CGRectMake(gap + i * (bw + gap), y, bw, 42);
        ab.tag = [armory[i][@"tag"] integerValue];
        [ab setTitle:armory[i][@"t"] forState:UIControlStateNormal];
        ab.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
        ab.titleLabel.adjustsFontSizeToFitWidth = YES;
        [ab setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
        StylePill(ab, ColRGBA(0.45, 0.14, 0.16, 0.92), ColRGBA(0.98, 0.80, 0.15, 0.8), 1.2, 10);
        [ab addTarget:self action:@selector(onTapArmory:) forControlEvents:UIControlEventTouchUpInside];
        [sv addSubview:ab];
    }
    sv.contentSize = CGSizeMake(cw, y + 54.0);
}

- (void)onBuyHanoutItem:(UIButton *)btn {
    if (_engine) DzEngine_SetGraphicsSetting(_engine, 40 /*SET_HANOUT_BUY*/, (float)btn.tag);
}

- (void)onTapArmory:(UIButton *)btn {
    if (!_engine) return;
    switch (btn.tag) {
        case 101: DzEngine_SetGraphicsSetting(_engine, 42, 1.0f); break;
        case 102: DzEngine_SetGraphicsSetting(_engine, 42, 2.0f); break;
        case 103: DzEngine_SetGraphicsSetting(_engine, 43, 1.0f); break;
        case 104: DzEngine_SetGraphicsSetting(_engine, 29, 1.0f); break;
        case 105: DzEngine_SetGraphicsSetting(_engine, 29, 2.0f); break;
        default: break;
    }
}

#pragma mark - 3. Full 24-Mission Lama Campaign Modal

- (void)openMissions {
    UIScrollView *sv = [self presentModalWithTitle:@"🎯 حملة لاما — 24 مهمة بأصوات جزائرية حقيقية" tag:5503 headerExtra:nil];
    const CGFloat cw = sv.bounds.size.width;
    const int activeM = (int)_hudSnap[128];
    const int doneCnt = (int)_hudSnap[134];
    CGFloat y = 6.0;

    for (int i = 0; i < 24; ++i) {
        NSString *mTitle = [NSString stringWithFormat:@"المهمة %d", i + 1];
        NSString *boss = @"العاصمة 16";
        if ((NSUInteger)i < _missionData.count) {
            NSDictionary *md = _missionData[i];
            if ([md[@"titleAr"] isKindOfClass:[NSString class]]) mTitle = md[@"titleAr"];
            if ([md[@"speakerAr"] isKindOfClass:[NSString class]]) boss = md[@"speakerAr"];
        }
        BOOL isAct = (i == activeM);
        BOOL isDone = (i < doneCnt);

        UIButton *row = [[UIButton alloc] initWithFrame:CGRectMake(6, y, cw - 12, 42)];
        row.tag = i;
        StylePill(row, isAct ? ColRGBA(0.45, 0.34, 0.05, 0.94) : ColRGBA(0.08, 0.14, 0.24, 0.92),
                  isAct ? ColRGBA(0.98, 0.84, 0.18, 1.0) : ColRGBA(0.32, 0.82, 1.0, 0.35), isAct ? 1.6 : 1.0, 10);
        [row addTarget:self action:@selector(onSelectMission:) forControlEvents:UIControlEventTouchUpInside];

        UILabel *lbl = [[UILabel alloc] initWithFrame:CGRectMake(86, 4, cw - 106, 34)];
        lbl.text = [NSString stringWithFormat:@"%@  %d. %@ · %@", isAct ? @"🔥" : (isDone ? @"✅" : @"🎯"), i + 1, mTitle, boss];
        lbl.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBold];
        lbl.textColor = [UIColor whiteColor];
        lbl.textAlignment = NSTextAlignmentRight;
        lbl.userInteractionEnabled = NO;
        [row addSubview:lbl];

        UILabel *go = [[UILabel alloc] initWithFrame:CGRectMake(10, 9, 68, 24)];
        go.text = isAct ? @"جارية" : @"تشغيل ▶";
        go.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
        go.textColor = [UIColor blackColor];
        go.textAlignment = NSTextAlignmentCenter;
        StylePill(go, isAct ? ColRGBA(0.32, 0.96, 0.62, 1.0) : ColRGBA(0.98, 0.82, 0.12, 1.0), [UIColor clearColor], 0, 8);
        go.userInteractionEnabled = NO;
        [row addSubview:go];

        [sv addSubview:row];
        y += 48.0;
    }
    sv.contentSize = CGSizeMake(cw, y + 8.0);
}

- (void)onSelectMission:(UIButton *)btn {
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 36 /*SET_MISSION_SELECT*/, (float)btn.tag);
        [_audio playMissionVoice:(int)btn.tag isDone:NO];
    }
    [self closeModal];
}

#pragma mark - 4. Real Human Algerian Audio, Adhan, Chaabi Playlist & Phone

- (void)openVoices {
    UIScrollView *sv = [self presentModalWithTitle:@"🎙️ أصوات جزائرية حقيقية · الأذان · الشعبي" tag:5504 headerExtra:nil];
    const CGFloat cw = sv.bounds.size.width;
    CGFloat y = 8.0;

    UIButton *adhan = [UIButton buttonWithType:UIButtonTypeSystem];
    adhan.frame = CGRectMake(8, y, (cw - 24) * 0.5, 48);
    [adhan setTitle:([_audio isAdhanPlaying] ? @"⏹ إيقاف الأذان الجزائري" : @"🕌 تشغيل الأذان الجزائري الحقيقي")
           forState:UIControlStateNormal];
    adhan.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBlack];
    [adhan setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(adhan, ColRGBA(0.05, 0.44, 0.26, 0.95), ColRGBA(0.98, 0.82, 0.16, 0.95), 1.6, 12);
    [adhan addTarget:self action:@selector(onTapToggleAdhan:) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:adhan];

    UIButton *chaabi = [UIButton buttonWithType:UIButtonTypeSystem];
    chaabi.frame = CGRectMake(16 + (cw - 24) * 0.5, y, (cw - 24) * 0.5, 48);
    [chaabi setTitle:@"🎵 تشغيل / التالي — شعبي عاصمي" forState:UIControlStateNormal];
    chaabi.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBlack];
    [chaabi setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StylePill(chaabi, ColRGBA(0.98, 0.80, 0.12, 0.95), [UIColor whiteColor], 1.4, 12);
    [chaabi addTarget:self action:@selector(onTapNextChaabi:) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:chaabi];
    y += 58.0;

    UIButton *stopCh = [UIButton buttonWithType:UIButtonTypeSystem];
    stopCh.frame = CGRectMake(8, y, (cw - 24) * 0.5, 38);
    [stopCh setTitle:@"🔇 إيقاف موسيقى الشعبي" forState:UIControlStateNormal];
    stopCh.titleLabel.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
    [stopCh setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(stopCh, ColRGBA(0.28, 0.12, 0.16, 0.9), ColRGBA(1, 0.6, 0.6, 0.5), 1.0, 10);
    [stopCh addTarget:self action:@selector(onTapStopChaabi) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:stopCh];

    UIButton *phone = [UIButton buttonWithType:UIButtonTypeSystem];
    phone.frame = CGRectMake(16 + (cw - 24) * 0.5, y, (cw - 24) * 0.5, 38);
    [phone setTitle:@"📱 إمساك الهاتف (مكالمة لاما)" forState:UIControlStateNormal];
    phone.titleLabel.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
    [phone setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StylePill(phone, ColRGBA(0.10, 0.28, 0.48, 0.9), ColRGBA(0.32, 0.86, 1.0, 0.7), 1.0, 10);
    [phone addTarget:self action:@selector(onTapPhoneAnim) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:phone];
    y += 48.0;

    // All real human Algerian voice/meme clips bundled from Android pipeline
    NSArray<NSDictionary *> *clips = [_audio humanVoiceClips];
    const int cols = 3;
    const CGFloat bw = (cw - 32) / cols;
    for (int i = 0; i < (int)clips.count; ++i) {
        int r = i / cols, c = i % cols;
        UIButton *cb = [UIButton buttonWithType:UIButtonTypeSystem];
        cb.frame = CGRectMake(8 + c * (bw + 8), y + r * 42, bw, 36);
        cb.tag = i;
        [cb setTitle:[NSString stringWithFormat:@"🔊 %@", clips[i][@"title"]] forState:UIControlStateNormal];
        cb.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
        cb.titleLabel.adjustsFontSizeToFitWidth = YES;
        [cb setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
        StylePill(cb, ColRGBA(0.12, 0.16, 0.28, 0.92), ColRGBA(0.75, 0.55, 1.0, 0.5), 1.0, 9);
        [cb addTarget:self action:@selector(onTapHumanClip:) forControlEvents:UIControlEventTouchUpInside];
        [sv addSubview:cb];
    }
    const int rows = ((int)clips.count + cols - 1) / cols;
    sv.contentSize = CGSizeMake(cw, y + rows * 42 + 12);
}

- (void)onTapToggleAdhan:(UIButton *)btn {
    BOOL playing = [_audio toggleAdhan];
    [btn setTitle:(playing ? @"⏹ إيقاف الأذان الجزائري" : @"🕌 تشغيل الأذان الجزائري الحقيقي") forState:UIControlStateNormal];
}
- (void)onTapNextChaabi:(UIButton *)btn {
    NSString *t = [_audio nextChaabiTrack];
    [btn setTitle:[NSString stringWithFormat:@"🎵 %@", t] forState:UIControlStateNormal];
}
- (void)onTapStopChaabi { [_audio stopChaabi]; }
- (void)onTapPhoneAnim  { if (_engine) DzEngine_SetGraphicsSetting(_engine, 34, -1.0f); }
- (void)onTapHumanClip:(UIButton *)btn {
    NSArray<NSDictionary *> *clips = [_audio humanVoiceClips];
    if ((NSUInteger)btn.tag < clips.count) {
        [_audio playRelativeAudio:clips[btn.tag][@"file"] volume:0.95f];
    }
}

#pragma mark - 5. Full Native Settings, Character Style, Lacoste & Teleports

- (void)openSettings {
    UIScrollView *sv = [self presentModalWithTitle:@"⚙️ إعدادات الجرافيك · الشخصية · التنقل السريع" tag:5505 headerExtra:nil];
    const CGFloat cw = sv.bounds.size.width;
    CGFloat y = 6.0;

    auto addHeader = [&](NSString *txt) {
        UILabel *h = [[UILabel alloc] initWithFrame:CGRectMake(8, y, cw - 16, 22)];
        h.text = txt;
        h.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBlack];
        h.textColor = ColRGBA(0.32, 0.92, 1.0, 1.0);
        h.textAlignment = NSTextAlignmentRight;
        [sv addSubview:h];
        y += 24.0;
    };

    auto addChoiceRow = [&](NSArray<NSString *> *labels, int selected, int keyBase) {
        int n = (int)labels.count;
        CGFloat bw = (cw - 16 - (n - 1) * 6) / n;
        for (int i = 0; i < n; ++i) {
            UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
            b.frame = CGRectMake(8 + i * (bw + 6), y, bw, 32);
            b.tag = keyBase * 100 + i;
            [b setTitle:labels[i] forState:UIControlStateNormal];
            b.titleLabel.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightBold];
            b.titleLabel.adjustsFontSizeToFitWidth = YES;
            [b setTitleColor:(i == selected ? [UIColor blackColor] : [UIColor whiteColor]) forState:UIControlStateNormal];
            StylePill(b, i == selected ? ColRGBA(0.98, 0.82, 0.12, 1.0) : ColRGBA(0.10, 0.18, 0.30, 0.9),
                      ColRGBA(0.32, 0.85, 1.0, 0.45), 1.0, 9);
            [b addTarget:self action:@selector(onSettingChoice:) forControlEvents:UIControlEventTouchUpInside];
            [sv addSubview:b];
        }
        y += 38.0;
    };

    auto addSlider = [&](NSString *label, float minV, float maxV, float curV, int settingKey) {
        UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(cw - 190, y, 182, 26)];
        l.text = label;
        l.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
        l.textColor = [UIColor whiteColor];
        l.textAlignment = NSTextAlignmentRight;
        [sv addSubview:l];

        UISlider *sl = [[UISlider alloc] initWithFrame:CGRectMake(12, y, cw - 210, 26)];
        sl.minimumValue = minV; sl.maximumValue = maxV; sl.value = curV;
        sl.tag = settingKey;
        sl.minimumTrackTintColor = ColRGBA(0.98, 0.82, 0.12, 1.0);
        [sl addTarget:self action:@selector(onSettingSlider:) forControlEvents:UIControlEventValueChanged];
        [sv addSubview:sl];
        y += 32.0;
    };

    addHeader(@"🖥️ جودة الرسوميات (Quality)");
    addChoiceRow(@[@"منخفض", @"متوسط", @"عالي HD", @"ألترا 4K"], _quality, 1);

    addHeader(@"🌤️ وقت النهار والطقس");
    addChoiceRow(@[@"☀️ نهار", @"🌅 غروب", @"🌙 ليل", @"🌄 فجر"], _timePreset, 2);
    addChoiceRow(@[@"صافي", @"ضباب بحري", @"غائم", @"🌧️ مطر"], _weatherMode, 3);

    addHeader(@"🐊 بدلة لاكوست & شكل شخصية لاما (3D الواقعية)");
    addChoiceRow(@[@"أخضر DZ", @"أبيض", @"أسود", @"أحمر", @"أزرق", @"ذهبي"], _lacostePreset, 4);
    addChoiceRow(@[@"لاما 1 (رياضي)", @"لاما 2 (شاب)", @"لاما 3 (حومة)", @"لاما 4 (كاجوال)"], _heroStyle, 5);

    addHeader(@"🎛️ ضبط دقيق (الكاميرا · المدى · البوتات · المرور)");
    addSlider(@"زاوية الرؤية FOV (48–76°)", 48, 76, _hudSnap[101] > 10 ? _hudSnap[101] : 56, 3);
    addSlider(@"مدى الرؤية (100–420m)", 100, 420, _hudSnap[99] > 10 ? _hudSnap[99] : 260, 1);
    addSlider(@"كثافة البوتات الجزائريين", 20, 220, 160, 10);
    addSlider(@"كثافة السيارات (Traffic)", 4, 24, 20, 9);
    addSlider(@"حساسية الكاميرا", 0.4f, 2.2f, 1.0f, 4);
    addSlider(@"الإضاءة Exposure", 0.72f, 1.35f, 1.02f, 5);
    addSlider(@"حيوية الألوان Vibrance", 0.85f, 1.55f, 1.15f, 6);

    addHeader(@"⚡ أدوات سريعة");
    addChoiceRow(@[@"🚔 مسح النجوم", @"💧 ماء ألترا", @"📊 عداد الأداء", @"💾 حفظ الآن"], -1, 6);

    addHeader(@"📍 تنقل سريع داخل الجزائر العاصمة 16");
    addChoiceRow(@[@"مقام الشهيد", @"القصبة", @"باب الوادي", @"الصابلات"], -1, 7);
    addChoiceRow(@[@"حيدرة", @"ديدوش مراد", @"الحراش", @"جامع الجزائر"], -1, 8);

    sv.contentSize = CGSizeMake(cw, y + 12.0);
}

- (void)onSettingChoice:(UIButton *)btn {
    if (!_engine) return;
    const int grp = (int)(btn.tag / 100);
    const int val = (int)(btn.tag % 100);
    if (grp == 1) {
        _quality = val;
        DzEngine_SetQuality(_engine, val);
        GLKView *v = (GLKView *)self.view;
        v.drawableMultisample = (val >= 1) ? GLKViewDrawableMultisample4X : GLKViewDrawableMultisampleNone;
        [self openSettings];
    } else if (grp == 2) {
        _timePreset = val;
        DzEngine_SetTimeOfDay(_engine, val);
        [self openSettings];
    } else if (grp == 3) {
        _weatherMode = val;
        DzEngine_SetGraphicsSetting(_engine, 8, (float)val);
        [self openSettings];
    } else if (grp == 4) {
        _lacostePreset = val;
        DzEngine_SetGraphicsSetting(_engine, 12, (float)val);
        [self openSettings];
    } else if (grp == 5) {
        _heroStyle = val;
        DzEngine_SetGraphicsSetting(_engine, 17, (float)val);
        [self openSettings];
    } else if (grp == 6) {
        if (val == 0) DzEngine_SetGraphicsSetting(_engine, 39, 1.0f);
        else if (val == 1) DzEngine_SetGraphicsSetting(_engine, 15, 1.0f);
        else if (val == 2) { _debugOn = !_debugOn; DzEngine_SetGraphicsSetting(_engine, 28, _debugOn ? 1.0f : 0.0f); }
        else if (val == 3) [self persistSignedSave];
        [self closeModal];
    } else if (grp == 7) {
        DzEngine_SetGraphicsSetting(_engine, 14, (float)val);
        [self closeModal];
    } else if (grp == 8) {
        DzEngine_SetGraphicsSetting(_engine, 14, (float)(4 + val));
        [self closeModal];
    }
}

- (void)onSettingSlider:(UISlider *)sl {
    if (_engine) DzEngine_SetGraphicsSetting(_engine, (int)sl.tag, sl.value);
}

@end
