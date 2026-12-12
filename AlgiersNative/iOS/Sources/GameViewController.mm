// GameViewController.mm — Exact 1-to-1 iOS arm64 port of Android Alger-Homti v18.0.0 APK
// v20.0.0 FATAKA: CAMetalLayer swapchain + 60 FPS CADisplayLink (GLKView fully removed)
// (GUARANTEES 100% full-screen landscape — ZERO black bars, ZERO portrait cropping on iPhone SE/7/8/X/11..16 & iPad!)
#import "GameViewController.h"
#import "GameAudioIOS.h"
#import "UpdateChecker.h"
#import <GLKit/GLKit.h>
#import <Metal/Metal.h>
#import <QuartzCore/QuartzCore.h>
#ifndef GLES_SILENCE_DEPRECATION
#  define GLES_SILENCE_DEPRECATION 1
#endif
#import <OpenGLES/ES3/gl.h>

#include "EngineBridgeIOS.h"
#include "GlbLoaderIOS.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

namespace {

static inline NSString* StrUTF8(const char* s) {
    if (!s || s[0] == '\0') return @"";
    NSString *r = [NSString stringWithUTF8String:s];
    return r ? r : @"";
}

static inline UIColor* ColHex(uint32_t argb) {
    CGFloat a = ((argb >> 24) & 0xFF) / 255.0;
    CGFloat r = ((argb >> 16) & 0xFF) / 255.0;
    CGFloat g = ((argb >> 8)  & 0xFF) / 255.0;
    CGFloat b = ( argb        & 0xFF) / 255.0;
    return [UIColor colorWithRed:r green:g blue:b alpha:a];
}

static inline void StyleBox(UIView *v, uint32_t fillArgb, uint32_t strokeArgb, CGFloat bw, CGFloat rad) {
    v.backgroundColor = ColHex(fillArgb);
    v.layer.borderColor = ColHex(strokeArgb).CGColor;
    v.layer.borderWidth = bw;
    v.layer.cornerRadius = rad;
    v.clipsToBounds = YES;
}

static const char* kTexBases[57] = {
    "textures/T_Algiers_AsphaltReal_D",      "textures/T_Algiers_GraffitiMural_D",
    "textures/T_Algiers_GraffitiStreet2_D",  "textures/T_Maghrebi_Zellige_Mosque_D",
    "textures/T_Algiers_Shopfront_Cafe_D",   "textures/T_Plate_DZ16_Front_White",
    "textures/T_Plate_DZ16_Rear_Yellow",     "textures/T_Plate_TMAX_DZ16_Yellow",
    "textures/T_Maqam_Travertine_D",         "textures/T_Algiers_PlazaGranite_D",
    "textures/T_Algiers_MedGrass_D",         "textures/T_Algiers_LimestonePlaster_D",
    "textures/T_Algiers_Mashrabiya_D",       "textures/T_Ad_Algiers_Soda_D",
    "textures/T_Ad_Algiers_Telecom_D",       "textures/T_Ad_Algiers_Mobilis_D",
    "textures/T_Ad_Algiers_Ooredoo_D",       "textures/T_Sign_Algiers_Road_D",
    "textures/T_Lacoste_Logo_D",             "textures/T_Human_Face_Algerian_D",
    "textures/T_Lacoste_Tracksuit_D",        "textures/T_Mosque_Carpet_D",
    "textures/T_Mosque_Calligraphy_D",       "textures/T_Mosque_StainedGlass_D",
    "textures/T_Window_Algiers_Haussmann_D", "textures/T_Window_Algiers_Casbah_D",
    "textures/T_Window_Algiers_Modern_D",    "textures/T_Graffiti_Alger_Homti_D",
    "textures/T_Graffiti_Casbah_Art_D",      "textures/T_TMAX_TFT_D",
    "textures/T_DGSN_Police_Sign_D",         "textures/T_AlgerHomti_Logo",
    "textures/T_Algerian_Brick_Yajour_D",    "textures/T_Algerian_Roof_Qarmoud_D",
    "textures/T_Mosque_Marble_Mihrab_D",     "textures/T_Algiers_Facade_Rich_D",
    "textures/T_Mosque_Minaret_Sebka_D",     "textures/T_Algerian_Qamis_D",
    "textures/T_Cafe_Chaabi_Mural_D",        "textures/T_Cafe_Casbah_Painting_D",
    "textures/T_Cafe_Chaabi_Musicians_D",    "textures/T_Cafe_Zellige_Floor_D",
    "textures/T_Dz_CommuneSign",             "textures/T_Dz_StopSign",
    "textures/T_Dz_SidewalkTile",            "textures/T_Dz_WeatheredPlaster",
    "textures/T_Lama_Lacoste_Back",          "textures/T_Algeria_Flag_Cloth_D",
    "textures/T_Hanout_AmmiOmar_D",          "textures/T_Algiers_Ground_Real_D",
    "textures/T_Algiers_Asphalt_Cracked_D",  "textures/T_Algiers_Wall_Street_D",
    "textures/T_Dz_Houma_Signs_D",           "textures/T_Dz_Houma_Signs2_D",
    "textures/T_Dz_Clay_Plaster_D",          "textures/T_Dz_Club_Mural_1",
    "textures/T_Dz_Club_Mural_2"
};

static const int kCriticalSlots[] = { 0, 8, 9, 10, 11, 24, 35, 49, 55, 56 };

static bool IsHeroTexSlot(int s) {
    return s == 0 || s == 8 || s == 9 || s == 10 || s == 11 || s == 24 ||
           s == 35 || s == 49 || s == 50 || s == 51 || s == 54 || s == 55 || s == 56;
}

static const char* kTimeLabels[4] = { "☀️ ظهر", "🌅 غروب", "🌙 ليل", "🌄 فجر" };
static const char* kCamLabels[4]  = { "📷 متابعة", "📷 قريبة", "📷 مقصورة", "📷 سينما" };

struct ClassicVehEntry { int slot; int cat; const char* titleAr; const char* thumb; };
static const ClassicVehEntry kClassicVehicles[18] = {
    {0,  1, "ياماها TMAX 560 Tech MAX",      "moto_tmax.jpg"},
    {34, 1, "سكوتر VMS Driver 150",          "moto_driver.jpg"},
    {35, 1, "سكوتر VMS Coxi 115",            "moto_coxi.jpg"},
    {36, 1, "سكوتر VMS Jockey 125",          "moto_jockey.jpg"},
    {97, 1, "ياماها R1 آيكون بلو",           "moto_r1.jpg"},
    {98, 1, "كاواساكي ZX-10R KRT",           "moto_zx10r.jpg"},
    {99, 1, "ياماها MT-09 سايان",            "moto_mt09.jpg"},
    {1,  4, "طاكسي العاصمة صفراء 16",        "car_taxi.jpg"},
    {3,  4, "فولكسفاغن غولف 7 GTI",          "car_golf7.jpg"},
    {4,  4, "رونو كليو 4 GT Line",           "car_clio4.jpg"},
    {5,  4, "بيجو 208 الحديثة",              "car_peugeot208.jpg"},
    {6,  4, "داسيا سانديرو ستيبواي",         "car_sandero.jpg"},
    {2,  4, "رونو سيمبول رمادية",            "car_symbol.jpg"},
    {7,  4, "سيارة الأمن الوطني DGSN",       "car_police_dz.jpg"},
    {8,  4, "رباعية BRI للشرطة",             "car_bri_suv.jpg"},
    {24, 4, "سيارة رياضية زرقاء",            "car_hyper_blue.jpg"},
    {25, 4, "هاتشباك رياضية كلاسيكية",        "car_turbo_black.jpg"},
    {37, 4, "سيدان زرقاء أصلية (CC0)",       "car_sedan_blue.jpg"},
};

struct HanoutItem { int idx; int price; const char* emoji; const char* nameAr; const char* effectAr; const char* thumb; };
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


} // namespace

// Transparent container forwarding non-button touches directly to joystick & 360° camera pad
@interface DzPassView : UIView
@end
@implementation DzPassView
- (UIView *)hitTest:(CGPoint)point withEvent:(UIEvent *)event {
    UIView *v = [super hitTest:point withEvent:event];
    return (v == self) ? nil : v;
}
@end

// Crisp dark-glass GTA button with icon + Arabic subtitle line (works both for tap & multi-touch hold!)
@interface DzGlassBtn : UIControl
@property (nonatomic, strong) UILabel *iconLbl;
@property (nonatomic, strong) UILabel *subLbl;
@property (nonatomic, assign) BOOL isRound;
@property (nonatomic, assign) BOOL holdable;
@property (nonatomic, copy) void (^onHold)(BOOL pressed);
@property (nonatomic, copy) void (^onTap)(void);
- (void)setIcon:(NSString *)icon sub:(NSString *)sub fill:(uint32_t)fill stroke:(uint32_t)stroke round:(BOOL)rnd;
@end

@implementation DzGlassBtn {
    uint32_t _fill;
    uint32_t _stroke;
}
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.multipleTouchEnabled = NO;
        self.exclusiveTouch = NO;
        _iconLbl = [[UILabel alloc] init];
        _iconLbl.textAlignment = NSTextAlignmentCenter;
        _iconLbl.textColor = [UIColor whiteColor];
        _iconLbl.adjustsFontSizeToFitWidth = YES;
        _iconLbl.minimumScaleFactor = 0.65;
        _iconLbl.userInteractionEnabled = NO;
        [self addSubview:_iconLbl];

        _subLbl = [[UILabel alloc] init];
        _subLbl.textAlignment = NSTextAlignmentCenter;
        _subLbl.textColor = ColHex(0xF0F4F8FF);
        _subLbl.adjustsFontSizeToFitWidth = YES;
        _subLbl.minimumScaleFactor = 0.65;
        _subLbl.userInteractionEnabled = NO;
        [self addSubview:_subLbl];
    }
    return self;
}
- (void)setIcon:(NSString *)icon sub:(NSString *)sub fill:(uint32_t)fill stroke:(uint32_t)stroke round:(BOOL)rnd {
    _fill = fill; _stroke = stroke; _isRound = rnd;
    _iconLbl.text = icon ?: @"";
    _subLbl.text = sub ?: @"";
    _subLbl.hidden = (sub == nil || sub.length == 0);
    self.backgroundColor = ColHex(fill);
    self.layer.borderColor = ColHex(stroke).CGColor;
    self.layer.borderWidth = 1.35;
    self.clipsToBounds = YES;
    [self setNeedsLayout];
}
- (void)layoutSubviews {
    [super layoutSubviews];
    const CGFloat w = self.bounds.size.width;
    const CGFloat h = self.bounds.size.height;
    self.layer.cornerRadius = _isRound ? (fmin(w, h) * 0.5) : fmin(11.0, h * 0.34);
    if (_subLbl.hidden) {
        _iconLbl.font = [UIFont systemFontOfSize:fmax(9.5, fmin(13.0, h * 0.42)) weight:UIFontWeightHeavy];
        _iconLbl.frame = CGRectMake(3, 1, w - 6, h - 2);
    } else {
        CGFloat ifs = _isRound ? fmax(12.0, h * 0.34) : fmax(14.0, h * 0.32);
        CGFloat sfs = fmax(8.0, fmin(10.5, h * 0.21));
        _iconLbl.font = [UIFont systemFontOfSize:ifs weight:UIFontWeightBlack];
        _subLbl.font  = [UIFont systemFontOfSize:sfs weight:UIFontWeightHeavy];
        _iconLbl.frame = CGRectMake(2, h * 0.14, w - 4, h * 0.44);
        _subLbl.frame  = CGRectMake(2, h * 0.57, w - 4, h * 0.30);
    }
}
- (BOOL)beginTrackingWithTouch:(UITouch *)touch withEvent:(UIEvent *)event {
    (void)touch; (void)event;
    self.alpha = 0.72;
    self.transform = CGAffineTransformMakeScale(0.93, 0.93);
    if (self.holdable && self.onHold) self.onHold(YES);
    else if (!self.holdable && self.onTap) self.onTap();
    return YES;
}
- (void)endTrackingWithTouch:(UITouch *)touch withEvent:(UIEvent *)event {
    (void)touch; (void)event;
    self.alpha = 1.0;
    self.transform = CGAffineTransformIdentity;
    if (self.holdable && self.onHold) self.onHold(NO);
}
- (void)cancelTrackingWithEvent:(UIEvent *)event {
    (void)event;
    self.alpha = 1.0;
    self.transform = CGAffineTransformIdentity;
    if (self.holdable && self.onHold) self.onHold(NO);
}
@end

// Sleek floating analog thumbstick (exact AlgiersHudOverlay.java look!) + 360° camera drag
@interface DzTouchPad : UIView
@property (nonatomic, assign) BOOL allowStick;
@property (nonatomic, copy) void (^onStick)(float sx, float sy);
@property (nonatomic, copy) void (^onCamDrag)(float dx, float dy);
@end

@implementation DzTouchPad {
    UITouch *_joyTouch;
    UITouch *_camTouch;
    CGPoint _joyBase;
    CGPoint _joyCur;
    CGFloat _joyRad;
    CGPoint _camLast;
}
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.multipleTouchEnabled = YES;
        self.backgroundColor = [UIColor clearColor];
        _allowStick = YES;
        _joyRad = 48.0;
    }
    return self;
}
- (void)layoutSubviews {
    [super layoutSubviews];
    const CGFloat W = self.bounds.size.width;
    const CGFloat H = self.bounds.size.height;
    const CGFloat dp = fmax(0.72, fmin(W / 740.0, H / 390.0));
    _joyRad = 52.0 * dp;
    if (!_joyTouch) {
        const CGFloat L = fmax(12.0 * dp, self.safeAreaInsets.left * 0.6);
        const CGFloat B = fmax(10.0 * dp, self.safeAreaInsets.bottom * 0.4);
        _joyBase = CGPointMake(L + 72.0 * dp, H - B - 68.0 * dp);
        _joyCur = _joyBase;
        [self setNeedsDisplay];
    }
}
- (void)setAllowStick:(BOOL)allowStick {
    if (_allowStick == allowStick) return;
    _allowStick = allowStick;
    if (!allowStick && _joyTouch) {
        _joyTouch = nil;
        _joyCur = _joyBase;
        if (self.onStick) self.onStick(0, 0);
    }
    [self setNeedsDisplay];
}
- (void)touchesBegan:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    const CGFloat W = self.bounds.size.width;
    const CGFloat H = self.bounds.size.height;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (_allowStick && !_joyTouch && p.x < W * 0.40 && p.y > H * 0.36) {
            _joyTouch = t;
            _joyBase = p;
            _joyCur = p;
            if (self.onStick) self.onStick(0, 0);
            [self setNeedsDisplay];
        } else if (!_camTouch) {
            _camTouch = t;
            _camLast = p;
        }
    }
}
- (void)touchesMoved:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event {
    (void)event;
    const CGFloat sc = [UIScreen mainScreen].scale;
    for (UITouch *t in touches) {
        CGPoint p = [t locationInView:self];
        if (t == _joyTouch) {
            CGFloat dx = p.x - _joyBase.x;
            CGFloat dy = p.y - _joyBase.y;
            CGFloat d = hypot(dx, dy);
            if (d > _joyRad) { dx = dx / d * _joyRad; dy = dy / d * _joyRad; }
            _joyCur = CGPointMake(_joyBase.x + dx, _joyBase.y + dy);
            if (self.onStick) self.onStick((float)(dx / _joyRad), (float)(-dy / _joyRad));
            [self setNeedsDisplay];
        } else if (t == _camTouch) {
            CGFloat dx = (p.x - _camLast.x) * sc;
            CGFloat dy = (p.y - _camLast.y) * sc;
            _camLast = p;
            if (self.onCamDrag) self.onCamDrag((float)dx, (float)dy);
        }
    }
}
- (void)finishTouches:(NSSet<UITouch *> *)touches {
    for (UITouch *t in touches) {
        if (t == _joyTouch) {
            _joyTouch = nil;
            [self setNeedsLayout];
            if (self.onStick) self.onStick(0, 0);
            [self setNeedsDisplay];
        } else if (t == _camTouch) {
            _camTouch = nil;
        }
    }
}
- (void)touchesEnded:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self finishTouches:touches]; }
- (void)touchesCancelled:(NSSet<UITouch *> *)touches withEvent:(UIEvent *)event { (void)event; [self finishTouches:touches]; }

- (void)drawRect:(CGRect)rect {
    (void)rect;
    if (!_allowStick) return;
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    const BOOL active = (_joyTouch != nil);
    const CGFloat r = _joyRad;
    const CGFloat bx = _joyBase.x, by = _joyBase.y;
    const CGFloat kx = _joyCur.x,  ky = _joyCur.y;

    // Outer dark translucent disc
    CGContextSetFillColorWithColor(ctx, ColHex(active ? 0x55062A1B : 0x440A1826).CGColor);
    CGContextFillEllipseInRect(ctx, CGRectMake(bx - r, by - r, r * 2, r * 2));
    CGContextSetStrokeColorWithColor(ctx, ColHex(active ? 0xCC3AE892 : 0x66A8D4EC).CGColor);
    CGContextSetLineWidth(ctx, active ? 1.8 : 1.3);
    CGContextStrokeEllipseInRect(ctx, CGRectMake(bx - r, by - r, r * 2, r * 2));

    // Inner guide ring + 4 cardinal micro-pips (exact AlgiersHudOverlay.java!)
    const CGFloat ir = r * 0.62;
    CGContextSetStrokeColorWithColor(ctx, ColHex(0x2EFFFFFF).CGColor);
    CGContextSetLineWidth(ctx, 0.9);
    CGContextStrokeEllipseInRect(ctx, CGRectMake(bx - ir, by - ir, ir * 2, ir * 2));

    CGContextSetFillColorWithColor(ctx, ColHex(active ? 0xCC3AE892 : 0x66D6E8F5).CGColor);
    const CGFloat pipD = r - 6.0;
    CGContextFillEllipseInRect(ctx, CGRectMake(bx - 1.8, by - pipD - 1.8, 3.6, 3.6));
    CGContextFillEllipseInRect(ctx, CGRectMake(bx - 1.8, by + pipD - 1.8, 3.6, 3.6));
    CGContextFillEllipseInRect(ctx, CGRectMake(bx - pipD - 1.8, by - 1.8, 3.6, 3.6));
    CGContextFillEllipseInRect(ctx, CGRectMake(bx + pipD - 1.8, by - 1.8, 3.6, 3.6));

    // Thumb knob with luminous emerald glow when active
    const CGFloat kr = r * 0.36;
    if (active) {
        CGContextSetFillColorWithColor(ctx, ColHex(0x443AE892).CGColor);
        CGContextFillEllipseInRect(ctx, CGRectMake(kx - kr * 1.32, ky - kr * 1.32, kr * 2.64, kr * 2.64));
    }
    CGContextSetFillColorWithColor(ctx, ColHex(active ? 0xEE0EB868 : 0xCCECF6FC).CGColor);
    CGContextFillEllipseInRect(ctx, CGRectMake(kx - kr, ky - kr, kr * 2, kr * 2));
    CGContextSetStrokeColorWithColor(ctx, ColHex(active ? 0xFFFACA16 : 0x88FFFFFF).CGColor);
    CGContextSetLineWidth(ctx, 1.5);
    CGContextStrokeEllipseInRect(ctx, CGRectMake(kx - kr, ky - kr, kr * 2, kr * 2));
}
@end

// Exact AlgiersHudOverlay.java circular radar minimap (incl. Algiers Bay water line z < -375!)
@interface DzRadarView : UIView {
    float _tel[213];
    BOOL _ready;
    int _tick;
    BOOL _customWaypointEnabled;
    float _customWaypointX;
    float _customWaypointZ;
}
@property(nonatomic, copy) void (^onMapTap)(float x, float z);
- (void)updateTelemetry:(const float *)tel;
- (void)setCustomWaypointX:(float)x z:(float)z enabled:(BOOL)enabled;
@end

@implementation DzRadarView
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = [UIColor clearColor];
        self.userInteractionEnabled = YES;
        UITapGestureRecognizer *tap = [[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(onMapTapGesture:)];
        [self addGestureRecognizer:tap];
    }
    return self;
}
- (void)onMapTapGesture:(UITapGestureRecognizer *)tap {
    if (tap.state != UIGestureRecognizerStateEnded || !_ready || !self.onMapTap) return;
    CGPoint pt = [tap locationInView:self];
    const float rad = (float)(fmin(self.bounds.size.width, self.bounds.size.height) * 0.5 - 5.0);
    const float dx = (float)pt.x - (float)self.bounds.size.width * 0.5f;
    const float dz = (float)pt.y - (float)self.bounds.size.height * 0.5f;
    const float scale = rad / 220.0f;
    if (scale <= 0.0f || hypotf(dx, dz) > rad) return;
    const float wx = _tel[0] + ((float)pt.x - (float)self.bounds.size.width * 0.5f) / scale;
    const float wz = _tel[2] + ((float)pt.y - (float)self.bounds.size.height * 0.5f) / scale;
    self.onMapTap(wx, wz);
}
- (void)setCustomWaypointX:(float)x z:(float)z enabled:(BOOL)enabled {
    _customWaypointX = x; _customWaypointZ = z; _customWaypointEnabled = enabled;
    [self setNeedsDisplay];
}
- (void)updateTelemetry:(const float *)tel {
    if (!tel) return;
    std::memcpy(_tel, tel, sizeof(_tel));
    _ready = YES;
    ++_tick;
    [self setNeedsDisplay];
}
- (void)drawRect:(CGRect)rect {
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    const CGFloat w = rect.size.width, h = rect.size.height;
    const CGFloat r = fmin(w, h) * 0.5 - 2.2;
    const CGFloat cx = w * 0.5, cy = h * 0.5;

    CGContextSaveGState(ctx);
    CGContextAddArc(ctx, cx, cy, r, 0, M_PI * 2.0, 0);
    CGContextClip(ctx);

    CGContextSetFillColorWithColor(ctx, ColHex(0xCC0A1C2C).CGColor);
    CGContextFillRect(ctx, rect);

    if (_ready) {
        const float px = _tel[0], pz = _tel[2], yaw = _tel[3];
        const float scale = (float)r / 220.0f;

        // Mediterranean Bay of Algiers blue water line (z < -375)
        const CGFloat seaY = cy + (-375.0f - pz) * scale;
        if (seaY > cy - r) {
            CGContextSetFillColorWithColor(ctx, ColHex(0xAA0C5CA8).CGColor);
            CGContextFillRect(ctx, CGRectMake(cx - r, cy - r, r * 2, fmin(r * 2, seaY - (cy - r))));
        }

        // Range rings + cardinal axis
        CGContextSetStrokeColorWithColor(ctx, ColHex(0x3376B8DC).CGColor);
        CGContextSetLineWidth(ctx, 0.8);
        CGContextAddArc(ctx, cx, cy, r * 0.5, 0, M_PI * 2.0, 0);
        CGContextStrokePath(ctx);
        CGContextMoveToPoint(ctx, cx - r, cy); CGContextAddLineToPoint(ctx, cx + r, cy);
        CGContextMoveToPoint(ctx, cx, cy - r); CGContextAddLineToPoint(ctx, cx, cy + r);
        CGContextStrokePath(ctx);

        auto mapPt = [&](float wx, float wz, bool clamp) -> CGPoint {
            float rx = (wx - px) * scale;
            float ry = (wz - pz) * scale;
            float d = hypotf(rx, ry);
            float md = (float)r - 4.5f;
            if (d > md) {
                if (!clamp) return CGPointMake(-999, -999);
                rx = rx / d * md; ry = ry / d * md;
            }
            return CGPointMake(cx + rx, cy + ry);
        };

        // 24 AI traffic vehicles
        const int ac = std::min(24, std::max(0, (int)_tel[30]));
        CGContextSetFillColorWithColor(ctx, ColHex(0xB8DCEEFF).CGColor);
        for (int i = 0; i < ac; ++i) {
            CGPoint pt = mapPt(_tel[48 + i * 2], _tel[48 + i * 2 + 1], false);
            if (pt.x < -500) continue;
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 1.6, pt.y - 1.6, 3.2, 3.2));
        }

        // 8 player-drivable vehicles (cyan)
        CGContextSetFillColorWithColor(ctx, ColHex(0xF03CE0FF).CGColor);
        for (int i = 0; i < 8; ++i) {
            CGPoint pt = mapPt(_tel[32 + i * 2], _tel[32 + i * 2 + 1], false);
            if (pt.x < -500) continue;
            CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 2.4, pt.y - 2.4, 4.8, 4.8));
        }

        // 3 DGSN flashing police cruisers
        const BOOL red = ((_tick / 2) & 1) == 0;
        for (int ci = 0; ci < 3; ++ci) {
            if (_tel[170 + ci * 3] > 0.5f) {
                CGPoint pt = mapPt(_tel[170 + ci * 3 + 1], _tel[170 + ci * 3 + 2], true);
                CGContextSetFillColorWithColor(ctx, ColHex(red ? 0xFFFF2436 : 0xFF2486FF).CGColor);
                CGContextFillEllipseInRect(ctx, CGRectMake(pt.x - 3.3, pt.y - 3.3, 6.6, 6.6));
            }
        }

        // Pulsing mission waypoint blip (gold)
        if (_tel[133] > 0.5f) {
            CGPoint wp = mapPt(_tel[131], _tel[132], true);
            CGFloat pr = 3.6 + (_tick & 3) * 0.45;
            CGContextSetFillColorWithColor(ctx, ColHex(0xFFFACA16).CGColor);
            CGContextFillEllipseInRect(ctx, CGRectMake(wp.x - pr, wp.y - pr, pr * 2, pr * 2));
        }

        // Custom user waypoint selected by tapping the native radar map (cyan).
        if (_customWaypointEnabled) {
            CGPoint userWp = mapPt(_customWaypointX, _customWaypointZ, true);
            CGContextSetStrokeColorWithColor(ctx, ColHex(0xFF20D9FF).CGColor);
            CGContextSetLineWidth(ctx, 1.4);
            CGContextStrokeEllipseInRect(ctx, CGRectMake(userWp.x - 5.4, userWp.y - 5.4, 10.8, 10.8));
            CGContextSetFillColorWithColor(ctx, ColHex(0xFF20D9FF).CGColor);
            CGContextFillEllipseInRect(ctx, CGRectMake(userWp.x - 2.4, userWp.y - 2.4, 4.8, 4.8));
        }

        // Player heading arrow (rotates with Lama / car yaw!)
        CGContextSaveGState(ctx);
        CGContextTranslateCTM(ctx, cx, cy);
        CGContextRotateCTM(ctx, -yaw);
        CGContextSetFillColorWithColor(ctx, ColHex(0xFFFACA16).CGColor);
        CGContextMoveToPoint(ctx, 0, -5.8);
        CGContextAddLineToPoint(ctx, 4.2, 4.6);
        CGContextAddLineToPoint(ctx, 0, 2.0);
        CGContextAddLineToPoint(ctx, -4.2, 4.6);
        CGContextClosePath(ctx);
        CGContextFillPath(ctx);
        CGContextRestoreGState(ctx);
    }

    // North letter N
    NSDictionary *na = @{
        NSFontAttributeName: [UIFont systemFontOfSize:8 weight:UIFontWeightBlack],
        NSForegroundColorAttributeName: ColHex(0xFFFACA16)
    };
    [@"N" drawAtPoint:CGPointMake(cx - 3.0, cy - r + 1.5) withAttributes:na];
    CGContextRestoreGState(ctx);

    const int wanted = _ready ? (int)_tel[104] : 0;
    uint32_t rim = (wanted > 0) ? (((_tick / 2) & 1) ? 0xFF288CFF : 0xFFFF2838) : 0xDD28D87E;
    CGContextSetStrokeColorWithColor(ctx, ColHex(rim).CGColor);
    CGContextSetLineWidth(ctx, wanted > 0 ? 2.4 : 1.8);
    CGContextAddArc(ctx, cx, cy, r, 0, M_PI * 2.0, 0);
    CGContextStrokePath(ctx);
}
@end

@interface DzWorldMapView : UIView
@property(nonatomic) float playerX;
@property(nonatomic) float playerZ;
@property(nonatomic) float waypointX;
@property(nonatomic) float waypointZ;
@property(nonatomic) BOOL hasWaypoint;
@property(nonatomic, copy) void (^onDestination)(float x, float z);
@end

@implementation DzWorldMapView
- (instancetype)initWithFrame:(CGRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        self.backgroundColor = ColHex(0xFF12688A);
        self.layer.cornerRadius = 12;
        self.layer.masksToBounds = YES;
        self.userInteractionEnabled = YES;
        [self addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(onMapTap:)]];
    }
    return self;
}
- (CGPoint)pointForX:(float)x z:(float)z {
    const CGFloat nx = (x + 520.0f) / 1200.0f;
    const CGFloat nz = (z + 430.0f) / 950.0f;
    return CGPointMake(nx * self.bounds.size.width, nz * self.bounds.size.height);
}
- (void)onMapTap:(UITapGestureRecognizer *)tap {
    if (tap.state != UIGestureRecognizerStateEnded) return;
    CGPoint p = [tap locationInView:self];
    const float x = -520.0f + (float)(p.x / fmax(self.bounds.size.width, 1.0)) * 1200.0f;
    const float z = -430.0f + (float)(p.y / fmax(self.bounds.size.height, 1.0)) * 950.0f;
    self.waypointX = x; self.waypointZ = z; self.hasWaypoint = YES;
    [self setNeedsDisplay];
    if (self.onDestination) self.onDestination(x, z);
}
- (void)drawRect:(CGRect)rect {
    CGContextRef ctx = UIGraphicsGetCurrentContext();
    if (!ctx) return;
    const CGFloat w = rect.size.width, h = rect.size.height;
    CGContextSetFillColorWithColor(ctx, ColHex(0xFF12688A).CGColor); CGContextFillRect(ctx, rect);
    UIBezierPath *land = [UIBezierPath bezierPath];
    [land moveToPoint:CGPointMake(0, h * 0.29)];
    [land addCurveToPoint:CGPointMake(w, h * 0.27) controlPoint1:CGPointMake(w * 0.24, h * 0.17) controlPoint2:CGPointMake(w * 0.68, h * 0.39)];
    [land addLineToPoint:CGPointMake(w, h)]; [land addLineToPoint:CGPointMake(0, h)]; [land closePath];
    [ColHex(0xFF9DBD91) setFill]; [land fill];
    [[UIColor colorWithRed:0.94 green:0.83 blue:0.54 alpha:1] setStroke];
    UIBezierPath *coast = [UIBezierPath bezierPath]; coast.lineWidth = 2.0;
    [coast moveToPoint:CGPointMake(0, h * 0.29)];
    [coast addCurveToPoint:CGPointMake(w, h * 0.27) controlPoint1:CGPointMake(w * 0.24, h * 0.17) controlPoint2:CGPointMake(w * 0.68, h * 0.39)]; [coast stroke];
    [[UIColor colorWithRed:1 green:0.91 blue:0.64 alpha:0.85] setStroke];
    for (int i = 0; i < 5; ++i) {
        UIBezierPath *road = [UIBezierPath bezierPath]; road.lineWidth = 2.4;
        CGFloat y = h * (0.40 + i * 0.115); [road moveToPoint:CGPointMake(w * 0.035, y)];
        [road addLineToPoint:CGPointMake(w * 0.97, y - h * 0.035)]; [road stroke];
    }
    [[UIColor colorWithWhite:1 alpha:0.48] setStroke];
    for (int i = 0; i < 7; ++i) {
        UIBezierPath *street = [UIBezierPath bezierPath]; street.lineWidth = 1.0;
        CGFloat x = w * (0.08 + i * 0.14); [street moveToPoint:CGPointMake(x, h * 0.32)];
        [street addLineToPoint:CGPointMake(x + w * 0.025, h * 0.97)]; [street stroke];
    }
    NSDictionary *sea = @{NSFontAttributeName:[UIFont systemFontOfSize:MAX(10.0, w * 0.028) weight:UIFontWeightBold], NSForegroundColorAttributeName:ColHex(0xFFE9F8FF)};
    [@"البحر الأبيض المتوسط" drawAtPoint:CGPointMake(w * 0.5 - 60, h * 0.09) withAttributes:sea];
    NSArray<NSDictionary *> *districts = @[
        @{@"t":@"باب الوادي", @"x":@0.16, @"y":@0.42}, @{@"t":@"القصبة", @"x":@0.36, @"y":@0.49},
        @{@"t":@"الجزائر الوسطى", @"x":@0.58, @"y":@0.50}, @{@"t":@"الحراش", @"x":@0.82, @"y":@0.59},
        @{@"t":@"بولوغين", @"x":@0.19, @"y":@0.64}
    ];
    NSDictionary *districtStyle = @{NSFontAttributeName:[UIFont systemFontOfSize:MAX(9.0, w * 0.022) weight:UIFontWeightBold], NSForegroundColorAttributeName:ColHex(0xFF203928)};
    for (NSDictionary *d in districts) {
        NSString *name = d[@"t"];
        CGSize size = [name sizeWithAttributes:districtStyle];
        CGFloat x = [d[@"x"] doubleValue] * w, y = [d[@"y"] doubleValue] * h;
        [name drawAtPoint:CGPointMake(x - size.width * 0.5, y) withAttributes:districtStyle];
    }
    CGPoint player = [self pointForX:self.playerX z:self.playerZ];
    CGContextSetFillColorWithColor(ctx, ColHex(0xFFFFFFFF).CGColor); CGContextFillEllipseInRect(ctx, CGRectMake(player.x - 4, player.y - 4, 8, 8));
    if (self.hasWaypoint) {
        CGPoint target = [self pointForX:self.waypointX z:self.waypointZ];
        CGContextSetStrokeColorWithColor(ctx, ColHex(0xFF20D9FF).CGColor); CGContextSetLineWidth(ctx, 3.0);
        CGContextStrokeEllipseInRect(ctx, CGRectMake(target.x - 8, target.y - 8, 16, 16));
        CGContextSetFillColorWithColor(ctx, ColHex(0xFF20D9FF).CGColor); CGContextFillEllipseInRect(ctx, CGRectMake(target.x - 3, target.y - 3, 6, 6));
    }
    NSDictionary *hint = @{NSFontAttributeName:[UIFont systemFontOfSize:MAX(9.0, w * 0.020) weight:UIFontWeightHeavy], NSForegroundColorAttributeName:ColHex(0xFF153621)};
    [@"اضغط لتحديد وجهتك" drawAtPoint:CGPointMake(w * 0.5 - 55, h * 0.94) withAttributes:hint];
}
@end

// v20.0.0 FATAKA: Metal swapchain view — CAMetalLayer-backed UIView (replaces GLKView).
@interface FatakaMetalView : UIView
@end
@implementation FatakaMetalView
+ (Class)layerClass { return [CAMetalLayer class]; }
@end

@interface GameViewController ()
@end

@implementation GameViewController {
    EAGLContext *_glContext; // kept current: the engine still issues (now-inert) GLES calls into an incomplete FBO 0; real pixels go through Metal
    FatakaMetalView *_metalView;
    CAMetalLayer *_metalLayer;
    CADisplayLink *_displayLink;
    CFTimeInterval _lastFrameTs;

    // v22.0.0 PERFORMANCE GUARD: dynamic resolution + memory-pressure resilience.
    // The game is FATAKA-only on strong devices, but the drawable scale adapts at
    // runtime so the Maqam Echahid open plaza (max draw distance + monument + crowd)
    // never outruns iPhone 11-class GPUs and never tips into jetsam on entry.
    float _renderScale;        // 0.66 .. 1.0 — multiplied onto UIScreen scale for drawableSize
    float _frameEmaMs;         // exponential moving average of frame time (ms)
    int _drsCooldown;          // frames since last DRS change (rate limiter)
    int _drsGoodFrames;        // consecutive good frames (for stepping back up)
    BOOL _memoryPressure;      // YES when iOS issued a memory warning
    NSTimeInterval _streamHaltUntil; // texture/GLB uploads paused during pressure spikes

    DzEngineHandle *_engine;
    std::unique_ptr<ElBahdja::iOS::GlbLoaderIOS> _glbLoader;
    GameAudioIOS *_audio;
    std::string _assetsRoot;
    NSString *_assetsRootNS;

    BOOL _glInitialized;
    BOOL _inGame;
    BOOL _pausedFlag;
    BOOL _texUploaded[57];
    int _texFail[57];
    int _nextTexSlot;
    int _maxWorldTexDim;
    int _lastW;
    int _lastH;
    int _frameCounter;
    int _hudTick;
    int _lastSaveCnt;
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
    BOOL _debugOn;
    int _timePreset;
    int _weatherMode;
    int _lacostePreset;
    int _heroStyle;
    int _showroomCat;

    float _tel[213];
    NSArray<NSDictionary *> *_missionData;
    uint32_t _seenAchievementMask;
    uint32_t _pendingAchievementMask;
    BOOL _achievementMaskInitialized;

    // Voice / Meme subtitle banner timer
    NSString *_voiceSubAr;
    NSString *_voiceSubLat;
    BOOL _voiceSubIsMeme;
    NSTimeInterval _voiceSubUntil;

    // Lobby & 4-slide GTA Intro
    UIView *_lobbyView;
    UIImageView *_lobbyBg;
    UIProgressView *_lobbyProg;
    UILabel *_lobbyStatus;
    UIButton *_lobbyMuteBtn;
    UIView *_introView;
    UIImageView *_introImg;
    UILabel *_introTitle;
    UILabel *_introSub;
    int _introIdx;

    // Gameplay HUD (1:1 AlgiersHudOverlay.java!)
    DzTouchPad *_touchPad;
    DzPassView *_hudView;
    DzRadarView *_radar;
    UILabel *_distPill;
    UILabel *_fpsPill;
    UIView *_statPill;
    UILabel *_dinarLbl;
    UIProgressView *_hpBar;
    UIProgressView *_stamBar;
    UILabel *_ammoLbl;
    UILabel *_wantedPill;
    UILabel *_debugLbl;

    // Top-right toolbar pills (exact Android set!)
    DzGlassBtn *_btnSettings;
    DzGlassBtn *_btnMute;
    DzGlassBtn *_btnMeme;
    DzGlassBtn *_btnTime;
    DzGlassBtn *_btnDist;
    DzGlassBtn *_btnCars;
    DzGlassBtn *_btnArmory;
    DzGlassBtn *_btnLacoste;
    DzGlassBtn *_btnCam;

    // Mission pill
    UIView *_missionPill;
    UILabel *_missionTitle;
    UILabel *_missionMeta;

    // Driving speedometer card
    UIView *_vehCard;
    UILabel *_vehNameLbl;
    UILabel *_plateLbl;
    UILabel *_speedLbl;
    UIProgressView *_rpmBar;
    UIProgressView *_nitroBar;

    // Contextual banners (Subtitles, Flash, Crosshair, Hitmarker, Hanout, Café mini-player)
    UIView *_subBox;
    UILabel *_subArLbl;
    UILabel *_subLatLbl;
    UIButton *_subSkipBtn;
    UILabel *_flashLbl;
    UILabel *_tramProxLbl; // v20.2.0 SETRAM Citadis 402 / Station proximity banner
    UIView *_crosshair;
    UILabel *_hitLbl;
    DzGlassBtn *_hanoutProxBtn;
    UIView *_cafeBar;
    UILabel *_cafeTitleLbl;
    UIButton *_cafeSitBtn;
    UIButton *_cafePlayBtn;

    // On-foot buttons
    DzPassView *_footLayer;
    DzGlassBtn *_fAttack, *_fSmoke, *_fSprint, *_fJump, *_fCover, *_fReload, *_fAim, *_fGreet, *_fPhone, *_fMount, *_fSteal;
    UIView *_bustedFade; UILabel *_bustedTitle, *_bustedSub, *_bustedEmoji;
    DzGlassBtn *_w0Btn, *_w1Btn, *_w2Btn;

    // Driving buttons
    DzPassView *_driveLayer;
    DzGlassBtn *_dLeft, *_dRight, *_dGas, *_dBrake, *_dDrift, *_dWheelie, *_dNitro, *_dHorn, *_dLights, *_dSiren, *_dExit;

    // Modal overlay
    UIView *_modalBg;
    UIView *_modalCard;
    UILabel *_hanoutBubbleLbl;
    NSInteger _phoneTab;
    NSString *_phoneContact;
    BOOL _phoneSent;
    BOOL _userWaypointEnabled;
    float _userWaypointX;
    float _userWaypointZ;
}

#pragma mark - Full-Screen Orientation & Hidden Status Bar

- (BOOL)prefersStatusBarHidden { return YES; }
- (UIStatusBarAnimation)preferredStatusBarUpdateAnimation { return UIStatusBarAnimationNone; }
- (BOOL)prefersHomeIndicatorAutoHidden { return YES; }
- (UIRectEdge)preferredScreenEdgesDeferringSystemGestures { return UIRectEdgeAll; }
- (BOOL)shouldAutorotate { return YES; }
- (UIInterfaceOrientationMask)supportedInterfaceOrientations { return UIInterfaceOrientationMaskLandscape; }
- (UIInterfaceOrientation)preferredInterfaceOrientationForPresentation { return UIInterfaceOrientationLandscapeRight; }

#pragma mark - Lifecycle

- (void)viewDidLoad {
    [super viewDidLoad];
    self.view.backgroundColor = ColHex(0xFF060E19);
    self.view.insetsLayoutMarginsFromSafeArea = NO;
    self.edgesForExtendedLayout = UIRectEdgeAll;
    self.extendedLayoutIncludesOpaqueBars = YES;

    std::memset(_texUploaded, 0, sizeof(_texUploaded));
    std::memset(_texFail, 0, sizeof(_texFail));
    std::memset(_tel, 0, sizeof(_tel));
    _lastDialogKey = -1;
    _lastSaveCnt = -1;

    // v22.0.0: FATAKA single mode is kept for strong phones — but the memory
    // ceiling, drawable scale and texture budget adapt to the device instead of
    // forcing full native-Retina 2048 everything on every iPhone and then jetsam-ing.
    const uint64_t ramClassMB = [NSProcessInfo processInfo].physicalMemory / (1024ULL * 1024ULL);
    const BOOL strongRam = ramClassMB >= 5500;   // iPhone 13 Pro+ class
    _maxWorldTexDim = strongRam ? 2048 : 1536;   // was: 2048 always
    _renderScale = strongRam ? 1.0f : 0.85f;     // A13-class: start under native, DRS will adapt
    _frameEmaMs = 16.7f;
    _drsCooldown = 0;
    _drsGoodFrames = 0;
    _memoryPressure = NO;
    _streamHaltUntil = 0;

    _assetsRootNS = [[[NSBundle mainBundle] resourcePath] stringByAppendingPathComponent:@"assets"];
    _assetsRoot = _assetsRootNS.UTF8String;
    [self loadMissionManifest];

    // v20.0.0 FATAKA: CAMetalLayer-backed swapchain view (4X MSAA resolve in TBDR tile memory).
    _glContext = [[EAGLContext alloc] initWithAPI:kEAGLRenderingAPIOpenGLES3];
    [EAGLContext setCurrentContext:_glContext]; // engine GLES no-op path requires a current (incomplete-FBO) context
    _metalView = [[FatakaMetalView alloc] initWithFrame:self.view.bounds];
    _metalView.translatesAutoresizingMaskIntoConstraints = NO;
    const CGFloat sc = [UIScreen mainScreen].scale;
    _metalView.contentScaleFactor = sc;                            // FATAKA: 100% native Retina always
    _metalView.opaque = YES;
    _metalLayer = (CAMetalLayer *)_metalView.layer;
    _metalLayer.device = MTLCreateSystemDefaultDevice();
    _metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
    _metalLayer.framebufferOnly = YES;
    _metalLayer.maximumDrawableCount = 3;
    // v22.0.0 PERFORMANCE GUARD: never block forever on a drawable (Maqam plaza at
    // peak GPU load starved the queue and the app appeared to "crash" — a soft GC
    // hang). Ask Metal for one within ~1 s; if none, we simply skip the frame.
    _metalLayer.allowsNextDrawableTimeout = YES;
    _metalLayer.drawableSize = CGSizeMake(self.view.bounds.size.width * sc * (CGFloat)_renderScale,
                                          self.view.bounds.size.height * sc * (CGFloat)_renderScale);
    [self.view addSubview:_metalView];
    [NSLayoutConstraint activateConstraints:@[
        [_metalView.topAnchor constraintEqualToAnchor:self.view.topAnchor],
        [_metalView.bottomAnchor constraintEqualToAnchor:self.view.bottomAnchor],
        [_metalView.leadingAnchor constraintEqualToAnchor:self.view.leadingAnchor],
        [_metalView.trailingAnchor constraintEqualToAnchor:self.view.trailingAnchor],
    ]];

    _engine = DzEngine_Create();
    DzEngine_SetMetalLayer(_engine, (__bridge void *)_metalLayer);
    _glbLoader = std::make_unique<ElBahdja::iOS::GlbLoaderIOS>();
    _audio = [[GameAudioIOS alloc] initWithAssetsRoot:_assetsRootNS];

    GameViewController * __weak weakSelf = self;
    _audio.onSubtitle = ^(NSString *ar, NSString *lat, BOOL isMeme, NSTimeInterval dur) {
        GameViewController *ss = weakSelf;
        if (!ss) return;
        ss->_voiceSubAr = ar;
        ss->_voiceSubLat = lat;
        ss->_voiceSubIsMeme = isMeme;
        ss->_voiceSubUntil = [NSDate timeIntervalSinceReferenceDate] + dur;
    };
    _audio.onHanoutVoice = ^(NSString *speaker, NSString *textAr) {
        GameViewController *ss = weakSelf;
        if (ss && ss->_hanoutBubbleLbl) {
            ss->_hanoutBubbleLbl.text = [NSString stringWithFormat:@"🔊 %@: «%@»", speaker, textAr];
        }
    };

    const int metalInit = DzEngine_InitMetal(_engine);
    if (metalInit == 0) {
        NSLog(@"[AlgerHomti] InitMetal FAILED — Metal backend unavailable on this device.");
    }
    if (metalInit != 0) {
        _glInitialized = YES;
        DzEngine_SetQuality(_engine, 3 /*FATAKA*/);
        DzEngine_SetGraphicsSetting(_engine, 16 /*SET_USE_EXT_HUMANS*/, 1.0f);
        DzEngine_SetGraphicsSetting(_engine, 35 /*SET_AUTO_FPS_GUARD*/, 1.0f);
        [self restoreSignedSave];

        for (int s : kCriticalSlots) [self uploadTextureSlot:s];
        _glbLoader->Start(_assetsRoot, 3 /*FATAKA*/);
    } else {
        char err[256] = {};
        DzEngine_GetLastInitError(_engine, err, sizeof(err));
        NSLog(@"[AlgerHomti] InitGL FAILED: %@", StrUTF8(err));
    }

    const uint64_t ramMB = [NSProcessInfo processInfo].physicalMemory / (1024ULL * 1024ULL); // informational badge only
    [self buildHudUI];
    [self buildLobbyUIWithRamMB:ramMB];
    [self buildIntroUI];
    [_audio startIntroTheme];

    // v22.0.0: immediate in-game update prompt — if a newer release exists on
    // GitHub, the player sees the alert 1.2 s after the splash, one tap to update.
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.2 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
        [AlgerHomtiUpdateChecker checkAndPromptIfNeededWithViewController:self];
    });

    // Rock-solid 60 FPS CADisplayLink
    _displayLink = [CADisplayLink displayLinkWithTarget:self selector:@selector(onDisplayLink:)];
    if (@available(iOS 16.0, *)) {
        _displayLink.preferredFrameRateRange = CAFrameRateRangeMake(30, 60, 60);
    } else {
        _displayLink.preferredFramesPerSecond = 60;
    }
    [_displayLink addToRunLoop:[NSRunLoop mainRunLoop] forMode:NSRunLoopCommonModes];
}

- (void)viewDidAppear:(BOOL)animated {
    [super viewDidAppear:animated];
    [self setNeedsStatusBarAppearanceUpdate];
    [self setNeedsUpdateOfHomeIndicatorAutoHidden];
    [self setNeedsUpdateOfScreenEdgesDeferringSystemGestures];
    if (@available(iOS 16.0, *)) {
        [self setNeedsUpdateOfSupportedInterfaceOrientations];
    }
    [self layoutAllOverlays];
}

- (void)viewDidLayoutSubviews {
    [super viewDidLayoutSubviews];
    [self layoutAllOverlays];
}

- (void)viewWillTransitionToSize:(CGSize)size withTransitionCoordinator:(id<UIViewControllerTransitionCoordinator>)coordinator {
    [super viewWillTransitionToSize:size withTransitionCoordinator:coordinator];
    GameViewController * __weak weakSelf = self;
    [coordinator animateAlongsideTransition:^(id<UIViewControllerTransitionCoordinatorContext> ctx) {
        (void)ctx;
        [weakSelf layoutAllOverlays];
    } completion:^(id<UIViewControllerTransitionCoordinatorContext> ctx) {
        (void)ctx;
        [weakSelf layoutAllOverlays];
    }];
}

- (void)dealloc {
    [_displayLink invalidate];
    _displayLink = nil;
    if (_glbLoader) _glbLoader->Stop();
    [_audio stopAll];
    if (_engine) {
        [EAGLContext setCurrentContext:_glContext];
        DzEngine_ShutdownGL(_engine);
        DzEngine_Destroy(_engine);
        _engine = nullptr;
    }
    if ([EAGLContext currentContext] == _glContext) [EAGLContext setCurrentContext:nil];
}

- (void)setGamePaused:(BOOL)paused {
    _pausedFlag = paused;
    _displayLink.paused = paused;
    if (_engine) DzEngine_SetPaused(_engine, paused ? 1 : 0);
    [_audio setPaused:paused];
    if (paused) [self persistSignedSave];
}

#pragma mark - Manifest & Signed Save

- (void)loadMissionManifest {
    NSArray<NSString *> *paths = @[
        [_assetsRootNS stringByAppendingPathComponent:@"data/lama_missions_manifest.json"],
        [_assetsRootNS stringByAppendingPathComponent:@"audio/missions/lama_missions_manifest.json"],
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
    if (tok.length > 8) DzEngine_LoadSignedSave(_engine, tok.UTF8String, [self deviceSaveSalt].UTF8String, seq);
}
- (void)persistSignedSave {
    if (!_engine) return;
    char buf[4096] = {};
    DzEngine_ExportSignedSave(_engine, [self deviceSaveSalt].UTF8String, buf, sizeof(buf));
    if (buf[0] != '\0') {
        NSUserDefaults *ud = [NSUserDefaults standardUserDefaults];
        [ud setObject:StrUTF8(buf) forKey:@"elbahdja_signed_save_v1"];
        [ud setInteger:(NSInteger)DzEngine_GetShieldSaveSeq(_engine) forKey:@"elbahdja_save_seq_v1"];
    }
}

#pragma mark - Exact Android Texture Loader (.png BEFORE .jpg)

- (void)uploadTextureSlot:(int)slot {
    if (slot < 0 || slot >= 57 || _texUploaded[slot] || !_engine) return;
    // v20: only mark a slot uploaded on SUCCESS — a missing/corrupt texture used to be marked
    // uploaded forever, leaving a permanent 1x1 dark placeholder (big dark square in the sky: flag!).
    // Retry a few frames, then give up permanently to avoid per-frame decode churn.
    if (_texUploaded[slot]) return;
    const int cap = IsHeroTexSlot(slot)
        ? _maxWorldTexDim
        : std::min(_maxWorldTexDim, (_maxWorldTexDim >= 2048) ? 2048 : 1024); // strong RAM: ALL 2K
    const std::string base = _assetsRoot + "/" + kTexBases[slot];
    std::vector<uint8_t> rgba;
    int w = 0, h = 0;
    bool decoded = ElBahdja::iOS::DecodeImageFileRGBA(base + ".png", cap, rgba, w, h)
                || ElBahdja::iOS::DecodeImageFileRGBA(base + ".jpg", cap, rgba, w, h);
    if (!decoded) {
        // Give the file a few frames to appear (streaming/cache miss), then accept the placeholder
        // so the rest of the texture stream is NEVER starved behind one bad file.
        if (++_texFail[slot] < 12) return;
        _texUploaded[slot] = YES;
        NSLog(@"[AlgerHomti][tex] slot %d missing — keeping 1x1 placeholder", slot);
        return;
    }
    DzEngine_UploadTextureRGBA(_engine, slot, w, h, rgba.data());
    _texUploaded[slot] = YES;
}

#pragma mark - 60 FPS Render Loop

- (void)onDisplayLink:(CADisplayLink *)link {
    if (_pausedFlag || !_metalView) return;
    if (_lastFrameTs == 0) _lastFrameTs = link.timestamp;
    [self renderFrameOnMetalLayer];
}

- (void)renderFrameOnMetalLayer {
    if (!_metalView || !_metalLayer) return;
    // Keep the swapchain sized to physical pixels × adaptive render scale (DRS).
    const CGFloat sc = [UIScreen mainScreen].scale * (CGFloat)_renderScale;
    const CGSize lb = self.view.bounds.size;
    const CGSize want = CGSizeMake(MAX(1.0, floor(lb.width * sc)), MAX(1.0, floor(lb.height * sc)));
    if (!CGSizeEqualToSize(_metalLayer.drawableSize, want)) _metalLayer.drawableSize = want;
    [self renderFrame];
}

- (void)didReceiveMemoryWarning {
    [super didReceiveMemoryWarning];
    // iOS jetsam fires THIS right before killing the app — drop load instantly:
    // shrink the drawable, halt new texture/GLB uploads, let DRS climb back later.
    _memoryPressure = YES;
    _renderScale = fminf(fmaxf(_renderScale, 0.66f), 0.70f);
    _streamHaltUntil = CACurrentMediaTime() + 20.0;
    _frameEmaMs = 33.0f;
    _drsCooldown = 240;
    NSLog(@"[AlgerHomti][mem] iOS memory warning — render scale %.2f, texture/GLB streaming halted 20s", _renderScale);
}

- (void)renderFrame {
    if (!_glInitialized || !_engine) {
        return; // no pixels yet — HUD/lobby overlay still shows brand screen
    }

    const CGSize dSize = _metalLayer.drawableSize;
    const int dw = (int)dSize.width;
    const int dh = (int)dSize.height;
    if (dw > 0 && dh > 0 && (dw != _lastW || dh != _lastH)) {
        _lastW = dw; _lastH = dh;
        DzEngine_Resize(_engine, dw, dh);
    }

    // Fast pre-warm during Lobby/Intro so Lama, Bots & Cars are 100% READY before entering street!
    // During an iOS memory-pressure window, halt ALL new texture/GLB uploads (prevents jetsam).
    const NSTimeInterval haltNow = CACurrentMediaTime();
    const BOOL streamHalted = haltNow < _streamHaltUntil;
    const int texBudget = streamHalted ? 0 : (_inGame ? 1 : 3);
    for (int t = 0; t < texBudget; ++t) {
        while (_nextTexSlot < 57 && _texUploaded[_nextTexSlot]) ++_nextTexSlot;
        if (_nextTexSlot < 57) [self uploadTextureSlot:_nextTexSlot++];
    }
    ++_frameCounter;
    if (_glbLoader && !streamHalted) {
        if (!_inGame) _glbLoader->UploadPendingOnGLThread(_engine, 3);
        else if ((_frameCounter & 1) == 0) _glbLoader->UploadPendingOnGLThread(_engine, 1);
    }

    // Sync exact Android-parity touch controls to C++20 engine
    DzEngine_SetMoveStick(_engine, _stickX, _stickY);
    DzEngine_SetDrivingControls(_engine, _throttle, _brake, _steerR - _steerL, _handbrake ? 1 : 0, _wheelie ? 1 : 0);
    DzEngine_SetHoldFlags(_engine, _sprint ? 1 : 0, _attack ? 1 : 0, _aim ? 1 : 0, _jump ? 1 : 0);

    CFTimeInterval nowTs = CACurrentMediaTime();
    float dt = (_lastFrameTs > 0) ? (float)(nowTs - _lastFrameTs) : (1.0f / 60.0f);
    _lastFrameTs = nowTs;
    if (dt <= 0.0005f || dt > 0.06f) dt = 1.0f / 60.0f;

    DzEngine_RenderFrame(_engine, dt);

    // v22.0.0 Dynamic Resolution Scaling: track frame-time EMA and walk the render
    // scale down under load / back up when there's headroom (60 FPS target).
    _frameEmaMs = _frameEmaMs * 0.95f + (float)(dt * 1000.0f) * 0.05f;
    if (_drsCooldown > 0) {
        --_drsCooldown;
    } else if (_frameEmaMs > 19.5f && _renderScale > 0.67f) {
        _renderScale = fmaxf(0.66f, _renderScale * 0.90f);
        _drsCooldown = 90;
        _drsGoodFrames = 0;
        NSLog(@"[AlgerHomti][drs] frame %.1fms — render scale down to %.2f", _frameEmaMs, _renderScale);
    } else if (_frameEmaMs < 12.5f && _renderScale < 1.0f) {
        if (++_drsGoodFrames >= 180) {
            _renderScale = fminf(1.0f, _renderScale * 1.08f);
            _drsGoodFrames = 0;
            _drsCooldown = 120;
            if (_memoryPressure) { _memoryPressure = NO; _streamHaltUntil = 0; }
            NSLog(@"[AlgerHomti][drs] headroom — render scale up to %.2f", _renderScale);
        }
    } else {
        _drsGoodFrames = 0;
    }

    int evBuf[32];
    const int evN = DzEngine_DrainAudioEvents(_engine, evBuf, 32);
    if (_inGame) {
        for (int i = 0; i < evN; ++i) [_audio handleAudioEvent:evBuf[i]];
    }

    if (++_hudTick >= 5) {
        _hudTick = 0;
        [self refreshHud];
    }
}

- (void)refreshHud {
    if (!_engine) return;
    DzEngine_CopyHudTelemetry(_engine, _tel, 213);
    const uint32_t currentAchievementMask = static_cast<uint32_t>(std::max(0, (int)roundf(_tel[212])));
    if (!_inGame || !_achievementMaskInitialized) {
        _seenAchievementMask = currentAchievementMask;
        _achievementMaskInitialized = YES;
    } else {
        _pendingAchievementMask |= currentAchievementMask & ~_seenAchievementMask;
        _seenAchievementMask = currentAchievementMask;
    }

    const int glbLoaded = (int)_tel[97];
    const int glbTotal  = _glbLoader ? std::max(100, _glbLoader->GetTotalCount()) : 100;

    if (!_inGame) {
        _lobbyProg.progress = fminf(1.0f, (float)glbLoaded / (float)std::max(1, glbTotal));
        if (glbLoaded >= 12) {
            _lobbyStatus.text = [NSString stringWithFormat:@"✅ جاهز 100%% · لاما + البوتات + السيارات · 3D: %d / %d  ·  🎙️ %ld صوت",
                                 glbLoaded, glbTotal, (long)([_audio bundledVoiceCount] + [_audio bundledMissionVoiceCount] + [_audio bundledHanoutVoiceCount])];
            _lobbyStatus.textColor = ColHex(0xFF42F59B);
        } else {
            _lobbyStatus.text = [NSString stringWithFormat:@"🏛️ جاري تجهيز مجسمات الجزائر العاصمة 3D... %d / %d", glbLoaded, glbTotal];
            _lobbyStatus.textColor = ColHex(0xFFFACA16);
        }
        return;
    }

    const int mode = (int)roundf(_tel[8]); // 0=foot, 1=TMAX/moto, 2=car
    const BOOL driving = (mode != 0);
    const BOOL inCafe = (!driving && _tel[110] > 0.5f);
    const BOOL seated = (inCafe && _tel[111] > 0.5f);

    _footLayer.hidden  = driving || seated;
    _driveLayer.hidden = !driving;
    _touchPad.allowStick = !driving && !seated;
    _btnArmory.hidden  = driving;
    _btnLacoste.hidden = driving;
    _btnCam.hidden     = !driving;
    _dWheelie.hidden   = (mode != 1);
    _dDrift.hidden     = (mode == 1);

    // Dynamic toolbar labels matching Android
    _btnTime.iconLbl.text = StrUTF8(kTimeLabels[std::max(0, (int)roundf(_tel[21])) % 4]);
    _btnCam.iconLbl.text  = StrUTF8(kCamLabels[std::max(0, std::min(3, (int)roundf(_tel[109])))]);
    _btnMute.iconLbl.text = _audio.muted ? @"🔇" : @"🔊";

    // Engine RPM + drift tire screech + Chaabi café proximity audio
    [_audio updateEngineMode:mode vehIdx:(int)_tel[9] speedKmh:_tel[4] rpm:_tel[5]
                  tireSqueal:_tel[25] cafeProx:_tel[112]];

    // Radar minimap
    [_radar updateTelemetry:_tel];

    // v24: fetch the current district name from the same core enum used by the
    // simulation (32 entries). The previous iOS-only 24-item list truncated the
    // Greater Algiers districts and had Bab El Oued/Didouche out of enum order.
    const float districtTelemetry = std::isfinite(_tel[18]) ? _tel[18] : 0.0f;
    const int dIdx = (int)std::clamp(roundf(districtTelemetry), 0.0f, 255.0f);
    char districtName[128] = {};
    DzDistrict_GetNameAr(dIdx, districtName, (int)sizeof(districtName));
    NSString *districtLabel = StrUTF8(districtName);
    if (districtLabel.length == 0) districtLabel = @"الجزائر العاصمة — ولاية 16";
    _distPill.text = [NSString stringWithFormat:@"📍 %@", districtLabel];
    _fpsPill.text  = [NSString stringWithFormat:@"%.0f FPS · 3D %d/100 · 👥 %d", _tel[26], glbLoaded, (int)_tel[142]];

    // Stats card
    _dinarLbl.text = [NSString stringWithFormat:@"💵 %d دج · ⭐ %d", (int)_tel[105], (int)_tel[154]];
    _hpBar.progress   = fminf(1.0f, fmaxf(0.0f, _tel[19] / 100.0f));
    _stamBar.progress = fminf(1.0f, fmaxf(0.0f, _tel[20] / 100.0f));

    const int wSlot = (int)roundf(_tel[12]);
    NSString *wTxt = (wSlot == 2)
        ? [NSString stringWithFormat:@"🔫 %d/%d", (int)_tel[13], (int)_tel[14]]
        : ((wSlot == 1) ? @"🔪 كرونداري" : @"✊ يد");
    _ammoLbl.text = [NSString stringWithFormat:@"%@ · 🚬 %d · 💀 %d", wTxt, (int)_tel[190], (int)_tel[182]];

    // Highlight active weapon pill
    StyleBox(_w0Btn, wSlot == 0 ? 0xDD006B38 : 0x990C1926, wSlot == 0 ? 0xFFFACA16 : 0xAA88B0C8, wSlot == 0 ? 1.8 : 1.1, 10);
    StyleBox(_w1Btn, wSlot == 1 ? 0xDD8A4F00 : 0x992C1612, wSlot == 1 ? 0xFFFACA16 : 0xCCF5BE16, wSlot == 1 ? 1.8 : 1.1, 10);
    StyleBox(_w2Btn, wSlot == 2 ? 0xDD9E1C24 : 0x991A222E, wSlot == 2 ? 0xFFFACA16 : 0xCCFF6B6B, wSlot == 2 ? 1.8 : 1.1, 10);

    // Show reload & aim only when holding 9mm pistol (exact AlgiersHudOverlay.java!)
    _fReload.hidden = (wSlot != 2);
    _fAim.hidden    = (wSlot != 2);
    // Show mount button only when close to a vehicle (exact AlgiersHudOverlay.java!)
    _fMount.hidden  = (_tel[11] > 6.6f);
    _fSteal.hidden  = NO; // Always jackable when on foot

    // Cinematic BUSTED fade — mirrors Android drawBustedFade()
    {
        const float bt = _tel[164];
        const float total = 4.6f, fadeInEnd = 3.05f, holdEnd = 2.15f;
        float fa = 0.0f;
        if (bt > 0.05f) {
            if (bt > fadeInEnd)    fa = (total - bt) / (total - fadeInEnd);
            else if (bt > holdEnd) fa = 1.0f;
            else                   fa = bt / holdEnd;
        }
        fa = fminf(1.0f, fmaxf(0.0f, fa));
        _bustedFade.alpha = fa * 0.92f;
        if (fa > 0.001f) [_hudView bringSubviewToFront:_bustedFade]; // Blackout rides ABOVE every HUD element
        if (_bustedFade.alpha > 0.4f) {
            const int fine = (int)roundf(_tel[31]);
            _bustedSub.text = (fine > 0)
                ? [NSString stringWithFormat:@"غرامة الشرطة: -%d دج  ·  أُفرج عنك خارج مركز DGSN 1548", fine]
                : @"أُفرج عنك خارج مركز DGSN 1548 · صحة كاملة";
        }
    }

    // Wanted stars
    const int wanted = std::min(5, std::max(0, (int)roundf(_tel[104])));
    if (wanted > 0) {
        NSMutableString *st = [NSMutableString string];
        for (int i = 0; i < 5; ++i) [st appendString:(i < wanted ? @"★" : @"☆")];
        _wantedPill.text = [NSString stringWithFormat:@"🚔 %@", st];
        _wantedPill.hidden = NO;
    } else {
        _wantedPill.hidden = YES;
    }

    // Active Vehicle Card (shown when driving OR standing near a car/moto!)
    char vName[128] = {}, plate[64] = {};
    DzEngine_GetActiveVehicleNameAr(_engine, vName, sizeof(vName));
    DzEngine_GetActivePlateString(_engine, plate, sizeof(plate));
    _vehCard.hidden = (!driving && _tel[11] > 6.6f);
    _vehNameLbl.text = StrUTF8(vName);
    _plateLbl.text   = [NSString stringWithFormat:@"🇩🇿 %@", StrUTF8(plate)];
    if (driving) {
        _speedLbl.text = [NSString stringWithFormat:@"%d km/h · G%d", (int)roundf(_tel[4]), std::max(1, (int)_tel[126])];
        _rpmBar.hidden = NO;
        _nitroBar.hidden = NO;
        _rpmBar.progress = fminf(1.0f, fmaxf(0.0f, _tel[5] / 7600.0f));
        _nitroBar.progress = fminf(1.0f, fmaxf(0.0f, _tel[106]));
    } else {
        _speedLbl.text = @"اضغط 🏍️ ركوب للقيادة";
        _rpmBar.hidden = YES;
        _nitroBar.hidden = YES;
    }

    // Active mission pill
    const int mId = std::max(0, (int)_tel[128]);
    const int mStage = (int)_tel[150];
    NSString *stAr = (mStage == 1) ? @"💬 حوار" : ((mStage == 2) ? @"🔥 تنفيذ" : @"🧭 توجّه");
    NSString *mTitle = [NSString stringWithFormat:@"مهمة %d/24", mId + 1];
    if ((NSUInteger)mId < _missionData.count) {
        NSString *t = _missionData[mId][@"titleAr"];
        if ([t isKindOfClass:[NSString class]] && t.length > 0) mTitle = t;
    }
    _missionTitle.text = [NSString stringWithFormat:@"🎯 %@ (%d/24)", mTitle, mId + 1];
    _missionMeta.text  = ((int)_tel[153] > 0)
        ? [NSString stringWithFormat:@"%@ · خصوم %d · +%d دج", stAr, (int)_tel[153], (int)_tel[130]]
        : [NSString stringWithFormat:@"%@ · +%d دج", stAr, (int)_tel[130]];

    // Mission neural voice subtitle OR Algerian voice/meme subtitle banner!
    const int dlgMid = (int)_tel[155];
    const BOOL dlgDone = (_tel[156] > 0.5f);
    const NSTimeInterval now = [NSDate timeIntervalSinceReferenceDate];
    if (dlgMid >= 0 && _tel[157] > 0.1f) {
        const int key = dlgMid * 2 + (dlgDone ? 1 : 0);
        if (key != _lastDialogKey) {
            _lastDialogKey = key;
            [_audio playMissionVoice:dlgMid isDone:dlgDone];
        }
        NSString *lineAr = nil, *lineEn = @"";
        if ((NSUInteger)dlgMid < _missionData.count) {
            NSDictionary *md = _missionData[dlgMid];
            lineAr = dlgDone ? (md[@"subDoneAr"] ?: md[@"doneAr"] ?: md[@"completeAr"])
                             : (md[@"subMeetAr"] ?: md[@"meetAr"] ?: md[@"dialogAr"]);
            lineEn = dlgDone ? (md[@"subDoneEn"] ?: md[@"doneEn"] ?: @"")
                             : (md[@"subMeetEn"] ?: md[@"meetEn"] ?: @"");
        }
        _subArLbl.text = (lineAr.length > 0) ? lineAr : (dlgDone ? @"✅ برافو لاما! المهمة تمت بنجاح!" : @"💬 لاما، الحومة تحتاجك الآن!");
        _subLatLbl.text = lineEn;
        _subSkipBtn.hidden = NO;
        _subBox.layer.borderColor = ColHex(0xFFFACA16).CGColor;
        _subBox.hidden = NO;
    } else {
        _lastDialogKey = -1;
        if (_pendingAchievementMask != 0u && now >= _voiceSubUntil) {
            static NSString *const achievementTitlesAr[] = {
                @"أول دينار", @"بداية الحومة", @"وجه معروف", @"حملة كاملة", @"لمّام الدنانير", @"مستكشف القصبة",
                @"مول الملايين", @"الهيبة", @"أول تعديل", @"معدّل للآخر", @"ستايل البهجة", @"أسطورة العاصمة"
            };
            static NSString *const achievementTitlesEn[] = {
                @"First Dinar", @"Getting Started", @"Known Face", @"Full Campaign", @"Street Collector", @"Casbah Explorer",
                @"High Roller", @"Street Respect", @"First Upgrade", @"Fully Tuned", @"Fresh Fit", @"Capital Legend"
            };
            const unsigned bit = (unsigned)__builtin_ctz(_pendingAchievementMask);
            _pendingAchievementMask &= ~(1u << bit);
            if (bit < sizeof(achievementTitlesAr) / sizeof(achievementTitlesAr[0])) {
                _voiceSubAr = [@"🏆 إنجاز جديد: " stringByAppendingString:achievementTitlesAr[bit]];
                _voiceSubLat = [@"Achievement unlocked: " stringByAppendingString:achievementTitlesEn[bit]];
                _voiceSubIsMeme = NO;
                _voiceSubUntil = now + 4.2;
            }
        }
        if (_voiceSubAr.length > 0 && now < _voiceSubUntil) {
            _subArLbl.text = _voiceSubAr;
            _subLatLbl.text = _voiceSubLat ?: @"";
            _subSkipBtn.hidden = YES;
            _subBox.layer.borderColor = ColHex(_voiceSubIsMeme ? 0xFFF5BE16 : 0xFF3AE892).CGColor;
            _subBox.hidden = NO;
        } else {
            _subBox.hidden = YES;
        }
    }

    // Flash banners
    if (_tel[164] > 0.1f) {
        _flashLbl.text = @"🚔 تم توقيفك · BUSTED";
        _flashLbl.backgroundColor = ColHex(0xE0B01018); _flashLbl.hidden = NO;
    } else if (_tel[165] > 0.1f) {
        _flashLbl.text = @"🔥 هربت من الشرطة! · ESCAPED";
        _flashLbl.backgroundColor = ColHex(0xE00A7A3A); _flashLbl.hidden = NO;
    } else if (_tel[135] > 0.1f) {
        _flashLbl.text = @"🏆 مهمة مكتملة! · MISSION PASSED";
        _flashLbl.backgroundColor = ColHex(0xE0B58408); _flashLbl.hidden = NO;
    } else if (_tel[127] > 0.1f) {
        _flashLbl.text = @"📸 رادار سرعة!  +2,500 دج";
        _flashLbl.backgroundColor = ColHex(0xDD9E1C1C); _flashLbl.hidden = NO;
    } else if (_tel[136] > 0.1f) {
        _flashLbl.text = [NSString stringWithFormat:@"💵 +%d دج", (int)_tel[137]];
        _flashLbl.backgroundColor = ColHex(0xDD0A7038); _flashLbl.hidden = NO;
    } else {
        _flashLbl.hidden = YES;
    }

    // Crosshair & hit/kill/headshot marker
    _crosshair.hidden = (_tel[185] < 0.5f && !_aim);
    if (_tel[181] > 0.05f)      { _hitLbl.text = @"✕ HEADSHOT"; _hitLbl.textColor = ColHex(0xFFFF3338); _hitLbl.hidden = NO; }
    else if (_tel[180] > 0.05f) { _hitLbl.text = @"✕ KILL";     _hitLbl.textColor = ColHex(0xFFFACA16); _hitLbl.hidden = NO; }
    else if (_tel[179] > 0.05f) { _hitLbl.text = @"✕";          _hitLbl.textColor = [UIColor whiteColor]; _hitLbl.hidden = NO; }
    else                        { _hitLbl.hidden = YES; }

    // Hanout proximity button & Grand Chaabi Café mini-player bar
    _hanoutProxBtn.hidden = !(!driving && _tel[186] > 0.5f);
    _tramProxLbl.hidden = !(_tel[211] > 0.5f);
    _cafeBar.hidden = !inCafe;
    if (inCafe) {
        _cafeTitleLbl.text = [NSString stringWithFormat:@"☕ %@", [_audio currentChaabiTitle]];
        [_cafeSitBtn setTitle:(seated ? @"🧍 نهوض" : @"☕ جلوس") forState:UIControlStateNormal];
        [_cafePlayBtn setTitle:([_audio isChaabiPlaying] ? @"⏸" : @"▶") forState:UIControlStateNormal];
    }

    // Optional performance profiler
    _debugLbl.hidden = !_debugOn;
    if (_debugOn) {
        _debugLbl.text = [NSString stringWithFormat:@"%dx%d | sim %.1f | sh %.1f | sc %.1fms | DC %d | %.0fk tris | %.0fMB",
                          _lastW, _lastH, _tel[191], _tel[192], _tel[193], (int)_tel[194], _tel[195], _tel[196]];
    }

    const int scnt = (int)_tel[147];
    if (scnt != _lastSaveCnt && _lastSaveCnt >= 0) [self persistSignedSave];
    _lastSaveCnt = scnt;
}

#pragma mark - Build Exact Android Lobby & 4-Slide GTA Intro

- (UIImage *)assetImg:(NSString *)rel {
    return [UIImage imageWithContentsOfFile:[_assetsRootNS stringByAppendingPathComponent:rel]];
}

- (void)buildLobbyUIWithRamMB:(uint64_t)ramMB {
    _lobbyView = [[UIView alloc] initWithFrame:self.view.bounds];
    _lobbyView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _lobbyView.backgroundColor = ColHex(0xFF060E19);
    [self.view addSubview:_lobbyView];

    _lobbyBg = [[UIImageView alloc] initWithFrame:_lobbyView.bounds];
    _lobbyBg.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _lobbyBg.contentMode = UIViewContentModeScaleAspectFill;
    _lobbyBg.clipsToBounds = YES;
    _lobbyBg.image = [UIImage imageNamed:@"AlgerHomtiV22Hero"]
        ?: [self assetImg:@"textures/lobby_hero_bg.jpg"]
        ?: [self assetImg:@"splash/ElBahdja_Splash.jpg"];
    [_lobbyView addSubview:_lobbyBg];

    UIView *scrim = [[UIView alloc] initWithFrame:_lobbyView.bounds];
    scrim.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    scrim.backgroundColor = ColHex(0x55040A14);
    [_lobbyView addSubview:scrim];

    // Top badges matching MainActivity.java!
    UIStackView *topPills = [[UIStackView alloc] init];
    topPills.tag = 9010;
    topPills.axis = UILayoutConstraintAxisHorizontal;
    topPills.spacing = 6;
    [_lobbyView addSubview:topPills];

    auto addBadge = [&](NSString *txt, uint32_t bg, uint32_t bd, uint32_t tc) {
        UILabel *l = [[UILabel alloc] init];
        l.text = [NSString stringWithFormat:@"  %@  ", txt];
        l.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightHeavy];
        l.textColor = ColHex(tc);
        StyleBox(l, bg, bd, 1.0, 11);
        [topPills addArrangedSubview:l];
    };
    addBadge(@"🇩🇿 DZ · 16  |  v22.0 SUMMER EDITION", 0xCC061C2E, 0xFFFACA16, 0xFFFACA16);
    addBadge(@"🛡️ DZAIR-SHIELD", 0xCC06281C, 0xFF3AE892, 0xFF42F59B);
    addBadge([NSString stringWithFormat:@"⚡ %.1f GB RAM", ramMB / 1024.0], 0xAA0C1E30, 0xAA6AC6FF, 0xFFFFFFFF);

    _lobbyMuteBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    _lobbyMuteBtn.tag = 9011;
    [_lobbyMuteBtn setTitle:@"🔊" forState:UIControlStateNormal];
    _lobbyMuteBtn.titleLabel.font = [UIFont systemFontOfSize:16];
    StyleBox(_lobbyMuteBtn, 0xAA0A1622, 0xCC7FB8DA, 1.1, 16);
    [_lobbyMuteBtn addTarget:self action:@selector(onTapMute) forControlEvents:UIControlEventTouchUpInside];
    [_lobbyView addSubview:_lobbyMuteBtn];

    // Center hero stack
    UIStackView *st = [[UIStackView alloc] init];
    st.tag = 9001;
    st.axis = UILayoutConstraintAxisVertical;
    st.alignment = UIStackViewAlignmentCenter;
    st.spacing = 7;
    [_lobbyView addSubview:st];

    UILabel *kick = [[UILabel alloc] init];
    kick.text = @"ALGER HOMTI V1  ·  NATIVE OPEN WORLD  ·  ALGIERS";
    kick.font = [UIFont systemFontOfSize:11 weight:UIFontWeightHeavy];
    kick.textColor = ColHex(0xFF42E8A4);
    [st addArrangedSubview:kick];

    UILabel *tLat = [[UILabel alloc] init];
    tLat.text = @"ALGER HOMTI";
    tLat.font = [UIFont systemFontOfSize:38 weight:UIFontWeightBlack];
    tLat.textColor = ColHex(0xFFFACA16);
    tLat.layer.shadowColor = [UIColor blackColor].CGColor;
    tLat.layer.shadowOpacity = 0.85; tLat.layer.shadowRadius = 7;
    [st addArrangedSubview:tLat];

    UILabel *tAr = [[UILabel alloc] init];
    tAr.text = @"الجزائر حومتي 16";
    tAr.font = [UIFont systemFontOfSize:22 weight:UIFontWeightBlack];
    tAr.textColor = [UIColor whiteColor];
    [st addArrangedSubview:tAr];

    UILabel *sub = [[UILabel alloc] init];
    sub.text = @"نهار مشمس · خريطة Waypoint تفاعلية · هاتف الحومة";
    sub.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightSemibold];
    sub.textColor = ColHex(0xE8EAF4FF);
    sub.adjustsFontSizeToFitWidth = YES;
    [st addArrangedSubview:sub];

    UILabel *developer = [[UILabel alloc] init];
    developer.text = @"المطور · abdelrezak bezzag";
    developer.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
    developer.textColor = ColHex(0xFFFFD34F);
    [st addArrangedSubview:developer];

    UIStackView *row = [[UIStackView alloc] init];
    row.axis = UILayoutConstraintAxisHorizontal;
    row.spacing = 12;
    [st addArrangedSubview:row];

    UIButton *play = [UIButton buttonWithType:UIButtonTypeSystem];
    [play setTitle:@"▶   ابدأ اللعب   ·   PLAY NOW" forState:UIControlStateNormal];
    play.titleLabel.font = [UIFont systemFontOfSize:17 weight:UIFontWeightBlack];
    [play setTitleColor:ColHex(0xFF061014) forState:UIControlStateNormal];
    StyleBox(play, 0xFFFACA16, 0xFFFFFFFF, 1.8, 22);
    play.contentEdgeInsets = UIEdgeInsetsMake(10, 28, 10, 28);
    [play addTarget:self action:@selector(onTapPlay) forControlEvents:UIControlEventTouchUpInside];
    [row addArrangedSubview:play];

    UIButton *intro = [UIButton buttonWithType:UIButtonTypeSystem];
    [intro setTitle:@"🎬 المقدمة" forState:UIControlStateNormal];
    intro.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBold];
    [intro setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(intro, 0xCC0D2A44, 0xFF3CE0FF, 1.3, 20);
    intro.contentEdgeInsets = UIEdgeInsetsMake(10, 18, 10, 18);
    [intro addTarget:self action:@selector(onTapShowIntro) forControlEvents:UIControlEventTouchUpInside];
    [row addArrangedSubview:intro];

    _lobbyProg = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _lobbyProg.progressTintColor = ColHex(0xFF28E080);
    _lobbyProg.trackTintColor = ColHex(0x33FFFFFF);
    _lobbyProg.layer.cornerRadius = 3; _lobbyProg.clipsToBounds = YES;
    [_lobbyProg.widthAnchor constraintEqualToConstant:320].active = YES;
    [_lobbyProg.heightAnchor constraintEqualToConstant:6].active = YES;
    [st addArrangedSubview:_lobbyProg];

    _lobbyStatus = [[UILabel alloc] init];
    _lobbyStatus.text = @"🏛️ جاري تجهيز مجسمات الجزائر العاصمة 3D...";
    _lobbyStatus.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightBold];
    _lobbyStatus.textColor = ColHex(0xFFFACA16);
    _lobbyStatus.adjustsFontSizeToFitWidth = YES;
    [st addArrangedSubview:_lobbyStatus];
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

    UIView *bar = [[UIView alloc] init];
    bar.tag = 9101;
    bar.backgroundColor = ColHex(0xCC040A14);
    [_introView addSubview:bar];

    _introTitle = [[UILabel alloc] init];
    _introTitle.font = [UIFont systemFontOfSize:20 weight:UIFontWeightBlack];
    _introTitle.textColor = ColHex(0xFFFACA16);
    _introTitle.textAlignment = NSTextAlignmentRight;
    [bar addSubview:_introTitle];

    _introSub = [[UILabel alloc] init];
    _introSub.font = [UIFont systemFontOfSize:13 weight:UIFontWeightSemibold];
    _introSub.textColor = [UIColor whiteColor];
    _introSub.textAlignment = NSTextAlignmentRight;
    _introSub.numberOfLines = 2;
    [bar addSubview:_introSub];

    UIButton *nxt = [UIButton buttonWithType:UIButtonTypeSystem];
    nxt.tag = 9102;
    [nxt setTitle:@"التالي ▶" forState:UIControlStateNormal];
    nxt.titleLabel.font = [UIFont systemFontOfSize:14 weight:UIFontWeightBlack];
    [nxt setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StyleBox(nxt, 0xFFFACA16, 0xFFFFFFFF, 1.3, 18);
    [nxt addTarget:self action:@selector(onTapIntroNext) forControlEvents:UIControlEventTouchUpInside];
    [bar addSubview:nxt];

    UIButton *skp = [UIButton buttonWithType:UIButtonTypeSystem];
    skp.tag = 9103;
    [skp setTitle:@"تخطي ⏭" forState:UIControlStateNormal];
    skp.titleLabel.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
    [skp setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(skp, 0xCC142234, 0x88FFFFFF, 1.0, 14);
    [skp addTarget:self action:@selector(onTapPlay) forControlEvents:UIControlEventTouchUpInside];
    [_introView addSubview:skp];
}

- (void)showIntroSlide:(int)idx {
    static const char* kImgs[4] = { "textures/intro_01_casbah.jpg", "textures/intro_02_hero.jpg",
                                    "textures/intro_03_chase.jpg",  "textures/intro_04_djamaa.jpg" };
    static const char* kT[4] = { "القصبة والجزائر البهجة 16 🇩🇿", "لاما · بطل الحومة ببدلة لاكوست 🐊",
                                 "مطاردات الأمن الوطني DGSN 1548 🚔", "جامع الجزائر ومقام الشهيد 🕌" };
    static const char* kS[4] = {
        "استكشف 24 حيًا عاصميًا حقيقيًا من باب الوادي إلى حيدرة والصابلات وحانوت عمي عمر.",
        "24 مهمة عصابات بـ 48 صوتًا عربيًا حقيقيًا، مقهى شعبي عاصمي، 20 ميم جزائري وأذان كامل.",
        "قُد BMW M4 Competition G82 @m4abod و TMAX 560 و 97 مركبة بفيزياء واقعية.",
        "100/100 مجسم 3D واقعي على كامل شاشة الآيفون!"
    };
    if (idx >= 4) { [self onTapPlay]; return; }
    _introIdx = idx;
    _introImg.image = [self assetImg:StrUTF8(kImgs[idx])];
    _introTitle.text = StrUTF8(kT[idx]);
    _introSub.text = StrUTF8(kS[idx]);
}
- (void)onTapShowIntro { _introView.hidden = NO; [self showIntroSlide:0]; }
- (void)onTapIntroNext { [self showIntroSlide:_introIdx + 1]; }
- (void)onTapPlay {
    _inGame = YES;
    _introView.hidden = YES;
    _touchPad.hidden = NO;
    _hudView.hidden = NO;
    [_audio stopIntroTheme];
    [_audio startAmbient];
    [_audio handleAudioEvent:100]; // Authentic "السلام عليكم! مرحبا بيك في البهجة 16" greeting!
    [UIView animateWithDuration:0.22 animations:^{ self->_lobbyView.alpha = 0.0; }
                     completion:^(BOOL f) { (void)f; self->_lobbyView.hidden = YES; }];
    [self layoutAllOverlays];
}
- (void)onTapMute {
    BOOL m = [_audio toggleMute];
    [_lobbyMuteBtn setTitle:(m ? @"🔇" : @"🔊") forState:UIControlStateNormal];
    _btnMute.iconLbl.text = m ? @"🔇" : @"🔊";
}

#pragma mark - Build Exact AlgiersHudOverlay.java HUD

- (DzGlassBtn *)mkTap:(NSString *)icon sub:(NSString *)sub fill:(uint32_t)fill stroke:(uint32_t)stroke round:(BOOL)rnd blk:(void(^)(void))blk {
    DzGlassBtn *b = [[DzGlassBtn alloc] init];
    [b setIcon:icon sub:sub fill:fill stroke:stroke round:rnd];
    b.holdable = NO;
    b.onTap = blk;
    return b;
}
- (DzGlassBtn *)mkHold:(NSString *)icon sub:(NSString *)sub fill:(uint32_t)fill stroke:(uint32_t)stroke round:(BOOL)rnd blk:(void(^)(BOOL))blk {
    DzGlassBtn *b = [[DzGlassBtn alloc] init];
    [b setIcon:icon sub:sub fill:fill stroke:stroke round:rnd];
    b.holdable = YES;
    b.onHold = blk;
    return b;
}

- (void)buildHudUI {
    GameViewController * __weak ws = self;

    _touchPad = [[DzTouchPad alloc] initWithFrame:self.view.bounds];
    _touchPad.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _touchPad.hidden = YES;
    _touchPad.onStick = ^(float sx, float sy) { GameViewController *s = ws; if (s) { s->_stickX = sx; s->_stickY = sy; } };
    _touchPad.onCamDrag = ^(float dx, float dy) { GameViewController *s = ws; if (s && s->_engine) DzEngine_AddCameraDrag(s->_engine, dx, dy); };
    [self.view addSubview:_touchPad];

    _hudView = [[DzPassView alloc] initWithFrame:self.view.bounds];
    _hudView.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _hudView.hidden = YES;
    [self.view addSubview:_hudView];

    // Top-left Radar + District + Stats beside it (exact Android layout -> huge open center screen!)
    _radar = [[DzRadarView alloc] init];
    _radar.onMapTap = ^(float x, float z) {
        (void)x; (void)z;
        GameViewController *s = ws;
        if (s) [s openWorldMap];
    };
    [_hudView addSubview:_radar];

    _distPill = [[UILabel alloc] init];
    _distPill.font = [UIFont systemFontOfSize:9.5 weight:UIFontWeightHeavy];
    _distPill.textColor = [UIColor whiteColor];
    _distPill.textAlignment = NSTextAlignmentCenter;
    _distPill.adjustsFontSizeToFitWidth = YES;
    StyleBox(_distPill, 0xBB081624, 0xAA3AE892, 0.9, 7);
    [_hudView addSubview:_distPill];

    _fpsPill = [[UILabel alloc] init];
    _fpsPill.font = [UIFont monospacedDigitSystemFontOfSize:8.5 weight:UIFontWeightBold];
    _fpsPill.textColor = ColHex(0xFF9AF5CA);
    _fpsPill.textAlignment = NSTextAlignmentCenter;
    StyleBox(_fpsPill, 0x9905101A, 0x553AE892, 0.7, 6);
    [_hudView addSubview:_fpsPill];

    _statPill = [[UIView alloc] init];
    StyleBox(_statPill, 0xBB081624, 0x88FACA16, 1.0, 9);
    [_hudView addSubview:_statPill];

    _dinarLbl = [[UILabel alloc] init];
    _dinarLbl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
    _dinarLbl.textColor = ColHex(0xFF4AF594);
    _dinarLbl.textAlignment = NSTextAlignmentRight;
    _dinarLbl.adjustsFontSizeToFitWidth = YES;
    [_statPill addSubview:_dinarLbl];

    _hpBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _hpBar.progressTintColor = ColHex(0xFFEF3542); _hpBar.trackTintColor = ColHex(0x33FFFFFF); _hpBar.progress = 1.0;
    [_statPill addSubview:_hpBar];

    _stamBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _stamBar.progressTintColor = ColHex(0xFF38D4FF); _stamBar.trackTintColor = ColHex(0x33FFFFFF); _stamBar.progress = 1.0;
    [_statPill addSubview:_stamBar];

    _ammoLbl = [[UILabel alloc] init];
    _ammoLbl.font = [UIFont systemFontOfSize:9.0 weight:UIFontWeightBold];
    _ammoLbl.textColor = ColHex(0xEEF0F6FF);
    _ammoLbl.textAlignment = NSTextAlignmentRight;
    _ammoLbl.adjustsFontSizeToFitWidth = YES;
    [_statPill addSubview:_ammoLbl];

    _wantedPill = [[UILabel alloc] init];
    _wantedPill.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBlack];
    _wantedPill.textColor = ColHex(0xFFFACA16);
    _wantedPill.textAlignment = NSTextAlignmentCenter;
    StyleBox(_wantedPill, 0xD8A8121E, 0xFF42A5FF, 1.3, 8);
    _wantedPill.hidden = YES;
    [_hudView addSubview:_wantedPill];

    // Exact Android Top-Right Glass Pill Bar!
    _btnSettings = [self mkTap:@"⚙️" sub:nil fill:0xCC006B38 stroke:0xFFFACA16 round:NO blk:^{ [ws openSettings]; }];
    _btnMute     = [self mkTap:@"🔊" sub:nil fill:0x990A1622 stroke:0xCC7FB8DA round:NO blk:^{ [ws onTapMute]; }];
    _btnMeme     = [self mkTap:@"😂 ميم" sub:nil fill:0xBB8A4F00 stroke:0xFFF5BE16 round:NO blk:^{ [ws openVoicesAndMemes]; }];
    _btnTime     = [self mkTap:@"☀️ ظهر" sub:nil fill:0x990A1D33 stroke:0xCC58B8FF round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 10, 0); }];
    _btnDist     = [self mkTap:@"📍 حي" sub:nil fill:0x990A2E24 stroke:0xCC3AE892 round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 11, 0); }];
    _btnCars     = [self mkTap:@"🚘 مركبات" sub:nil fill:0xCC0D3256 stroke:0xFF3CE0FF round:NO blk:^{ [ws openShowroom]; }];
    _btnArmory   = [self mkTap:@"🔫 أسلحة" sub:nil fill:0xCC4A141C stroke:0xFFFF7B7B round:NO blk:^{ [ws openArmory]; }];
    _btnLacoste  = [self mkTap:@"🐊 بدلة" sub:nil fill:0x99004A28 stroke:0xCC18DC72 round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 9, 0); }];
    _btnCam      = [self mkTap:@"📷 متابعة" sub:nil fill:0x99102A42 stroke:0xCC74D4FF round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_SetGraphicsSetting(s->_engine, 21, -1.0f); }];
    _btnCam.hidden = YES;

    for (UIView *v in @[_btnSettings, _btnMute, _btnMeme, _btnTime, _btnDist, _btnCars, _btnArmory, _btnLacoste, _btnCam]) {
        [_hudView addSubview:v];
    }

    // Compact clickable Mission pill (opens all 24 missions!)
    _missionPill = [[UIView alloc] init];
    StyleBox(_missionPill, 0xAA081624, 0xAAFACA16, 0.9, 8);
    [_missionPill addGestureRecognizer:[[UITapGestureRecognizer alloc] initWithTarget:self action:@selector(openMissions)]];
    [_hudView addSubview:_missionPill];
    _missionTitle = [[UILabel alloc] init];
    _missionTitle.font = [UIFont systemFontOfSize:9.5 weight:UIFontWeightBlack];
    _missionTitle.textColor = ColHex(0xFFFACA16);
    _missionTitle.textAlignment = NSTextAlignmentCenter;
    _missionTitle.adjustsFontSizeToFitWidth = YES;
    [_missionPill addSubview:_missionTitle];
    _missionMeta = [[UILabel alloc] init];
    _missionMeta.font = [UIFont systemFontOfSize:8.5 weight:UIFontWeightSemibold];
    _missionMeta.textColor = ColHex(0xE8EAF4FF);
    _missionMeta.textAlignment = NSTextAlignmentCenter;
    [_missionPill addSubview:_missionMeta];

    _debugLbl = [[UILabel alloc] init];
    _debugLbl.font = [UIFont monospacedDigitSystemFontOfSize:8.5 weight:UIFontWeightBold];
    _debugLbl.textColor = ColHex(0xFFFACA16);
    _debugLbl.textAlignment = NSTextAlignmentCenter;
    StyleBox(_debugLbl, 0xB8000000, 0x77FACA16, 0.7, 5);
    _debugLbl.hidden = YES;
    [_hudView addSubview:_debugLbl];

    // Active Vehicle Speedometer & Wilaya 16 Plate Card
    _vehCard = [[UIView alloc] init];
    StyleBox(_vehCard, 0xBB071422, 0xAA3CE0FF, 1.1, 10);
    _vehCard.hidden = YES;
    [_hudView addSubview:_vehCard];

    _vehNameLbl = [[UILabel alloc] init];
    _vehNameLbl.font = [UIFont systemFontOfSize:10.0 weight:UIFontWeightBlack];
    _vehNameLbl.textColor = [UIColor whiteColor];
    _vehNameLbl.textAlignment = NSTextAlignmentCenter;
    _vehNameLbl.adjustsFontSizeToFitWidth = YES;
    [_vehCard addSubview:_vehNameLbl];

    _plateLbl = [[UILabel alloc] init];
    _plateLbl.font = [UIFont monospacedDigitSystemFontOfSize:9.0 weight:UIFontWeightHeavy];
    _plateLbl.textColor = ColHex(0xFF0A0A0A);
    _plateLbl.textAlignment = NSTextAlignmentCenter;
    StyleBox(_plateLbl, 0xFFFACA16, 0xFF101010, 0.7, 3.5);
    [_vehCard addSubview:_plateLbl];

    _speedLbl = [[UILabel alloc] init];
    _speedLbl.font = [UIFont monospacedDigitSystemFontOfSize:12.5 weight:UIFontWeightBlack];
    _speedLbl.textColor = ColHex(0xFF42F0FF);
    _speedLbl.textAlignment = NSTextAlignmentCenter;
    [_vehCard addSubview:_speedLbl];

    _rpmBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _rpmBar.progressTintColor = ColHex(0xFF3AE892); _rpmBar.trackTintColor = ColHex(0x33FFFFFF);
    [_vehCard addSubview:_rpmBar];

    _nitroBar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    _nitroBar.progressTintColor = ColHex(0xFFFF7A18); _nitroBar.trackTintColor = ColHex(0x33FFFFFF);
    [_vehCard addSubview:_nitroBar];

    // RTL Arabic + Latin Speech / Mission / Meme Subtitle Banner
    _subBox = [[UIView alloc] init];
    StyleBox(_subBox, 0xD8050D18, 0xFFFACA16, 1.3, 10);
    _subBox.hidden = YES;
    [_hudView addSubview:_subBox];
    _subArLbl = [[UILabel alloc] init];
    _subArLbl.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightHeavy];
    _subArLbl.textColor = [UIColor whiteColor];
    _subArLbl.textAlignment = NSTextAlignmentCenter;
    _subArLbl.adjustsFontSizeToFitWidth = YES;
    [_subBox addSubview:_subArLbl];
    _subLatLbl = [[UILabel alloc] init];
    _subLatLbl.font = [UIFont systemFontOfSize:9.0 weight:UIFontWeightMedium];
    _subLatLbl.textColor = ColHex(0xCCBEE4FF);
    _subLatLbl.textAlignment = NSTextAlignmentCenter;
    _subLatLbl.adjustsFontSizeToFitWidth = YES;
    [_subBox addSubview:_subLatLbl];
    _subSkipBtn = [UIButton buttonWithType:UIButtonTypeSystem];
    [_subSkipBtn setTitle:@"تخطي ⏭" forState:UIControlStateNormal];
    _subSkipBtn.titleLabel.font = [UIFont systemFontOfSize:9.5 weight:UIFontWeightBlack];
    [_subSkipBtn setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StyleBox(_subSkipBtn, 0xFFFACA16, 0xFFFFFFFF, 0.8, 7);
    [_subSkipBtn addTarget:self action:@selector(onSkipParley) forControlEvents:UIControlEventTouchUpInside];
    [_subBox addSubview:_subSkipBtn];

    // Flash banner
    _flashLbl = [[UILabel alloc] init];
    _flashLbl.font = [UIFont systemFontOfSize:16 weight:UIFontWeightBlack];
    _flashLbl.textColor = [UIColor whiteColor];
    _flashLbl.textAlignment = NSTextAlignmentCenter;
    StyleBox(_flashLbl, 0xDDB01018, 0xFFFACA16, 1.4, 12);
    _flashLbl.hidden = YES;
    [_hudView addSubview:_flashLbl];

    // v20.2.0 SETRAM Citadis 402 proximity pill (passive; shown when tel[211] > 0.5f within 13m of Cité Clair Matin station)
    _tramProxLbl = [[UILabel alloc] init];
    _tramProxLbl.font = [UIFont systemFontOfSize:12 weight:UIFontWeightHeavy];
    _tramProxLbl.textColor = ColHex(0xFFD9FBFF);
    _tramProxLbl.textAlignment = NSTextAlignmentCenter;
    _tramProxLbl.text = @"🚋 سيترام سيتاديس 402 — محطة سيتي كلير ماتان · برج الكيفان";
    StyleBox(_tramProxLbl, 0xEE0A4E64, 0xFF3ED2DE, 1.4, 12);
    _tramProxLbl.hidden = YES;
    [_hudView addSubview:_tramProxLbl];

    // v19.0.0 FATAKA: cinematic BUSTED paddy-wagon fade (black in → DGSN 1548 reveal)
    _bustedFade = [[UIView alloc] initWithFrame:self.view.bounds];
    _bustedFade.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _bustedFade.backgroundColor = ColHex(0xFF02040A);
    _bustedFade.alpha = 0.0f;
    _bustedFade.hidden = NO;
    _bustedFade.userInteractionEnabled = NO;
    _bustedEmoji = [[UILabel alloc] init];
    _bustedEmoji.text = @"🚓";
    _bustedEmoji.font = [UIFont systemFontOfSize:52 weight:UIFontWeightRegular];
    _bustedEmoji.textAlignment = NSTextAlignmentCenter;
    _bustedEmoji.frame = CGRectMake(0, 0, 64, 66);
    _bustedTitle = [[UILabel alloc] init];
    _bustedTitle.text = @"تم القبض عليك من طرف الأمن الوطني";
    _bustedTitle.font = [UIFont systemFontOfSize:21 weight:UIFontWeightBlack];
    _bustedTitle.textColor = ColHex(0xFFF1F0CD);
    _bustedTitle.textAlignment = NSTextAlignmentCenter;
    _bustedTitle.numberOfLines = 0;
    _bustedSub = [[UILabel alloc] init];
    _bustedSub.font = [UIFont systemFontOfSize:13.5 weight:UIFontWeightHeavy];
    _bustedSub.textColor = ColHex(0xFFFACA16);
    _bustedSub.textAlignment = NSTextAlignmentCenter;
    _bustedSub.numberOfLines = 0;
    [_bustedFade addSubview:_bustedEmoji];
    [_bustedFade addSubview:_bustedTitle];
    [_bustedFade addSubview:_bustedSub];
    [_hudView addSubview:_bustedFade];

    // Crosshair + Hitmarker
    _crosshair = [[UIView alloc] initWithFrame:CGRectMake(0, 0, 22, 22)];
    _crosshair.userInteractionEnabled = NO; _crosshair.hidden = YES;
    UIView *ch = [[UIView alloc] initWithFrame:CGRectMake(2, 10, 18, 2)]; ch.backgroundColor = [UIColor whiteColor];
    UIView *cv = [[UIView alloc] initWithFrame:CGRectMake(10, 2, 2, 18)]; cv.backgroundColor = [UIColor whiteColor];
    [_crosshair addSubview:ch]; [_crosshair addSubview:cv];
    [_hudView addSubview:_crosshair];

    _hitLbl = [[UILabel alloc] initWithFrame:CGRectMake(0, 0, 110, 22)];
    _hitLbl.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBlack];
    _hitLbl.textAlignment = NSTextAlignmentCenter;
    _hitLbl.userInteractionEnabled = NO; _hitLbl.hidden = YES;
    [_hudView addSubview:_hitLbl];

    // Glowing Hanout Ammi Omar proximity button
    _hanoutProxBtn = [self mkTap:@"🏪 حانوت عمي عمر" sub:@"اضغط للدخول والشراء · 🔊 محادثة"
                            fill:0xEE006A36 stroke:0xFFFACA16 round:NO blk:^{ [ws openHanout]; }];
    _hanoutProxBtn.hidden = YES;
    [_hudView addSubview:_hanoutProxBtn];

    // Grand Chaabi Café mini-player bar
    _cafeBar = [[UIView alloc] init];
    StyleBox(_cafeBar, 0xDE2A1808, 0xFFFACA16, 1.4, 14);
    _cafeBar.hidden = YES;
    [_hudView addSubview:_cafeBar];
    _cafeTitleLbl = [[UILabel alloc] init];
    _cafeTitleLbl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBold];
    _cafeTitleLbl.textColor = ColHex(0xFFFACA16);
    _cafeTitleLbl.textAlignment = NSTextAlignmentCenter;
    _cafeTitleLbl.adjustsFontSizeToFitWidth = YES;
    [_cafeBar addSubview:_cafeTitleLbl];

    UIButton *cPrev = [UIButton buttonWithType:UIButtonTypeSystem]; cPrev.tag = 6101;
    [cPrev setTitle:@"⏮" forState:UIControlStateNormal]; [cPrev setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [cPrev addTarget:self action:@selector(onCafePrev) forControlEvents:UIControlEventTouchUpInside];
    [_cafeBar addSubview:cPrev];
    _cafePlayBtn = [UIButton buttonWithType:UIButtonTypeSystem]; _cafePlayBtn.tag = 6102;
    [_cafePlayBtn setTitle:@"▶" forState:UIControlStateNormal]; [_cafePlayBtn setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [_cafePlayBtn addTarget:self action:@selector(onCafePlay) forControlEvents:UIControlEventTouchUpInside];
    [_cafeBar addSubview:_cafePlayBtn];
    UIButton *cNext = [UIButton buttonWithType:UIButtonTypeSystem]; cNext.tag = 6103;
    [cNext setTitle:@"⏭" forState:UIControlStateNormal]; [cNext setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    [cNext addTarget:self action:@selector(onCafeNext) forControlEvents:UIControlEventTouchUpInside];
    [_cafeBar addSubview:cNext];
    _cafeSitBtn = [UIButton buttonWithType:UIButtonTypeSystem]; _cafeSitBtn.tag = 6104;
    [_cafeSitBtn setTitle:@"☕ جلوس" forState:UIControlStateNormal]; [_cafeSitBtn setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    _cafeSitBtn.titleLabel.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
    StyleBox(_cafeSitBtn, 0xFFFACA16, 0xFFFFFFFF, 0.8, 9);
    [_cafeSitBtn addTarget:self action:@selector(onCafeSit) forControlEvents:UIControlEventTouchUpInside];
    [_cafeBar addSubview:_cafeSitBtn];

    // ================= ON-FOOT CLUSTER (EXACT AlgiersHudOverlay.java!) =================
    _footLayer = [[DzPassView alloc] initWithFrame:self.view.bounds];
    _footLayer.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    [_hudView addSubview:_footLayer];

    _fAttack = [self mkHold:@"⚔️" sub:@"هجوم"   fill:0xBBD11E28 stroke:0xFFFF888E round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_attack = p; }];
    _fSmoke  = [self mkTap: @"🚬" sub:@"دخان"   fill:0xAA243242 stroke:0xFFFFAE42 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 2, 0); }];
    _fSprint = [self mkHold:@"⚡" sub:@"جري"    fill:0xAA0C3A52 stroke:0xFF56D2FF round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_sprint = p; }];
    _fJump   = [self mkHold:@"⬆" sub:@"قفز"    fill:0xAA0E4A36 stroke:0xFF42F09B round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_jump = p; }];
    _fCover  = [self mkTap: @"🛡️" sub:@"اختباء" fill:0xAA103A2E stroke:0xFF3EF29C round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_SetGraphicsSetting(s->_engine, 44, -1.0f); }];
    _fReload = [self mkTap: @"↻" sub:@"تعبئة"  fill:0xAA1E2B3A stroke:0xFFF5BE16 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 5, 0); }];
    _fAim    = [self mkHold:@"🎯" sub:@"تصويب"  fill:0xAA1E2B3A stroke:0xFFFF6666 round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_aim = p; }];
    _fGreet  = [self mkTap: @"👋" sub:@"سلام"   fill:0x99005832 stroke:0xFF4CF09C round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 7, 0); }];
    _fPhone  = [self mkTap: @"📱" sub:@"هاتف"   fill:0xB81E1A12 stroke:0xFFD9B252 round:YES blk:^{ GameViewController *s = ws; if (s) [s openPhoneApp]; }];
    _fMount  = [self mkTap: @"🏍️" sub:@"ركوب"   fill:0xCC007E42 stroke:0xFF72FFB2 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 1, 0); }];
    _fSteal  = [self mkTap: @"🚗" sub:@"سرق"    fill:0xCC202E3E stroke:0xFFF5BE16 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 12, 0); }];

    _w0Btn = [self mkTap:@"✊ يد"       sub:nil fill:0x990C1926 stroke:0xAA88B0C8 round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 4, 0); }];
    _w1Btn = [self mkTap:@"🔪 كرونداري" sub:nil fill:0x992C1612 stroke:0xCCF5BE16 round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 4, 1); }];
    _w2Btn = [self mkTap:@"🔫 9mm"      sub:nil fill:0x991A222E stroke:0xCCFF6B6B round:NO blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 4, 2); }];

    for (UIView *v in @[_fAttack, _fSmoke, _fSprint, _fJump, _fCover, _fReload, _fAim, _fGreet, _fPhone, _fMount, _fSteal, _w0Btn, _w1Btn, _w2Btn]) {
        [_footLayer addSubview:v];
    }

    // ================= DRIVING CLUSTER (EXACT AlgiersHudOverlay.java!) =================
    _driveLayer = [[DzPassView alloc] initWithFrame:self.view.bounds];
    _driveLayer.autoresizingMask = UIViewAutoresizingFlexibleWidth | UIViewAutoresizingFlexibleHeight;
    _driveLayer.hidden = YES;
    [_hudView addSubview:_driveLayer];

    _dLeft    = [self mkHold:@"◀" sub:@"يسار"  fill:0xAA0C1D2E stroke:0xCC6AC6FF round:NO  blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_steerL = p ? 1.0f : 0.0f; }];
    _dRight   = [self mkHold:@"▶" sub:@"يمين"  fill:0xAA0C1D2E stroke:0xCC6AC6FF round:NO  blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_steerR = p ? 1.0f : 0.0f; }];
    _dGas     = [self mkHold:@"▲" sub:@"بنزين" fill:0xCC007A3D stroke:0xFF66FFB2 round:NO  blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_throttle = p ? 1.0f : 0.0f; }];
    _dBrake   = [self mkHold:@"▼" sub:@"فرامل" fill:0xCCB81D24 stroke:0xFFFF888E round:NO  blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_brake = p ? 1.0f : 0.0f; }];
    _dDrift   = [self mkHold:@"💨" sub:@"دريفت" fill:0xCC663200 stroke:0xFFFFB246 round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_handbrake = p; }];
    _dWheelie = [self mkHold:@"🏍️" sub:@"ويلي"  fill:0xCC8A4F00 stroke:0xFFFFD046 round:YES blk:^(BOOL p){ GameViewController *s = ws; if (s) s->_wheelie = p; }];
    _dNitro   = [self mkHold:@"🔥" sub:@"نيترو" fill:0xCC0B4A9E stroke:0xFF42D8FF round:YES blk:^(BOOL p){
        GameViewController *s = ws;
        if (s && s->_engine) { s->_nitro = p; DzEngine_SetGraphicsSetting(s->_engine, 18, p ? 1.0f : 0.0f); }
    }];
    _dHorn    = [self mkTap:@"📯" sub:@"كلاكس" fill:0xAA16324A stroke:0xFFF5BE16 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 6, 0); }];
    _dLights  = [self mkTap:@"💡" sub:@"أضواء" fill:0xAA26384A stroke:0xFFFFEA70 round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_SetGraphicsSetting(s->_engine, 19, -1.0f); }];
    _dSiren   = [self mkTap:@"🚨" sub:@"سيران" fill:0xAA1B2A52 stroke:0xFF66B2FF round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_SetGraphicsSetting(s->_engine, 20, -1.0f); }];
    _dExit    = [self mkTap:@"🚪" sub:@"نزول"  fill:0xCC8A1C24 stroke:0xFFFF9A9E round:YES blk:^{ GameViewController *s = ws; if (s && s->_engine) DzEngine_TriggerAction(s->_engine, 1, 0); }];

    for (UIView *v in @[_dLeft, _dRight, _dGas, _dBrake, _dDrift, _dWheelie, _dNitro, _dHorn, _dLights, _dSiren, _dExit]) {
        [_driveLayer addSubview:v];
    }
}

#pragma mark - Exact Android Scaled Full-Screen Layout (Crisp on 667x375 up to iPad!)

- (void)layoutAllOverlays {
    const CGRect b = self.view.bounds;
    const CGFloat W = b.size.width;
    const CGFloat H = b.size.height;
    if (W < 100 || H < 100) return;

    // Scales cleanly across iPhone SE/7/8 (667x375), 12/13/14 (844x390), 15/16 Pro Max (932x430) & iPad!
    const CGFloat dp = fmax(0.72, fmin(W / 760.0, H / 400.0));
    const UIEdgeInsets sa = self.view.safeAreaInsets;
    const CGFloat L = fmax(10.0 * dp, sa.left * 0.55);
    const CGFloat R = fmax(10.0 * dp, sa.right * 0.55);
    const CGFloat T = 8.0 * dp;
    const CGFloat B = fmax(8.0 * dp, sa.bottom * 0.35);

    // Lobby layout
    UIView *tp = [_lobbyView viewWithTag:9010];
    if (tp) tp.frame = CGRectMake(L + 4, T + 4, fmin(W - L - R - 50, 440), 26);
    _lobbyMuteBtn.frame = CGRectMake(W - R - 38, T + 2, 34, 32);
    UIView *ls = [_lobbyView viewWithTag:9001];
    if (ls) {
        CGFloat sw = fmin(W - 36, 620);
        ls.frame = CGRectMake((W - sw) * 0.5, (H - 220) * 0.5 + 8, sw, 220);
    }

    // Intro layout
    UIView *ib = [_introView viewWithTag:9101];
    if (ib) {
        ib.frame = CGRectMake(0, H - 96, W, 96);
        _introTitle.frame = CGRectMake(L + 130, 10, W - L - R - 144, 28);
        _introSub.frame   = CGRectMake(L + 130, 40, W - L - R - 144, 46);
        UIView *nb = [ib viewWithTag:9102];
        if (nb) nb.frame = CGRectMake(L + 8, 25, 110, 42);
    }
    UIView *sb = [_introView viewWithTag:9103];
    if (sb) sb.frame = CGRectMake(W - R - 92, T + 6, 84, 30);

    // Top-left Radar + Stats pill right next to it
    const CGFloat radD = 92.0 * dp;
    _radar.frame    = CGRectMake(L, T, radD, radD);
    _distPill.frame = CGRectMake(L, T + radD + 2 * dp, radD + 22 * dp, 16 * dp);
    _fpsPill.frame  = CGRectMake(L, T + radD + 20 * dp, radD + 38 * dp, 14 * dp);

    const CGFloat stX = L + radD + 7 * dp;
    const CGFloat stW = 136.0 * dp;
    const CGFloat stH = 54.0 * dp;
    _statPill.frame   = CGRectMake(stX, T, stW, stH);
    _dinarLbl.frame   = CGRectMake(5 * dp, 3 * dp, stW - 10 * dp, 14 * dp);
    _hpBar.frame      = CGRectMake(6 * dp, 21 * dp, stW - 12 * dp, 5 * dp);
    _stamBar.frame    = CGRectMake(6 * dp, 29 * dp, stW - 12 * dp, 4 * dp);
    _ammoLbl.frame    = CGRectMake(5 * dp, 36 * dp, stW - 10 * dp, 13 * dp);
    _wantedPill.frame = CGRectMake(stX, T + stH + 3 * dp, 108 * dp, 19 * dp);

    // Top-right sleek dark-glass pill toolbar (exact Android order, auto-fits 667pt!)
    const CGFloat pillH = 29.0 * dp;
    const CGFloat g = 4.0 * dp;
    CGFloat rx = W - R;
    auto placeTop = [&](UIView *v, CGFloat pw) {
        rx -= pw;
        v.frame = CGRectMake(rx, T, pw, pillH);
        rx -= g;
    };
    placeTop(_btnSettings, 32 * dp);
    placeTop(_btnMute,     30 * dp);
    placeTop(_btnMeme,     48 * dp);
    placeTop(_btnTime,     50 * dp);
    placeTop(_btnDist,     42 * dp);
    placeTop(_btnCars,     48 * dp);
    // Remaining slot on left of toolbar (on-foot vs driving)
    CGFloat rxSave = rx;
    placeTop(_btnArmory,   52 * dp);
    placeTop(_btnLacoste,  48 * dp);
    _btnCam.frame = CGRectMake(rxSave - 56 * dp, T, 56 * dp, pillH);

    // Compact mission pill directly under top-right toolbar
    const CGFloat mpW = 188.0 * dp;
    _missionPill.frame  = CGRectMake(W - R - mpW - 44 * dp, T + pillH + 5 * dp, mpW, 27 * dp);
    _missionTitle.frame = CGRectMake(4, 1, mpW - 8, 13 * dp);
    _missionMeta.frame  = CGRectMake(4, 13 * dp, mpW - 8, 12 * dp);
    _debugLbl.frame     = CGRectMake((W - 340 * dp) * 0.5, T + pillH + 34 * dp, 340 * dp, 15 * dp);

    // Bottom-center weapon bar (on-foot)
    const CGFloat ww = 56 * dp, wh = 29 * dp;
    const CGFloat wy = H - B - wh;
    const CGFloat totalW = ww + (ww + 12 * dp) + ww + g * 2;
    const CGFloat wx = (W - totalW) * 0.5;
    _w0Btn.frame = CGRectMake(wx, wy, ww, wh);
    _w1Btn.frame = CGRectMake(wx + ww + g, wy, ww + 12 * dp, wh);
    _w2Btn.frame = CGRectMake(wx + ww * 2 + 12 * dp + g * 2, wy, ww, wh);

    // Active Vehicle Card (bottom-center when driving, right above weapon bar when near car on foot!)
    const CGFloat vcW = 166 * dp, vcH = 49 * dp;
    const CGFloat vcY = (_driveLayer.hidden) ? (wy - vcH - 6 * dp) : (H - B - vcH);
    _vehCard.frame    = CGRectMake((W - vcW) * 0.5, vcY, vcW, vcH);
    _vehNameLbl.frame = CGRectMake(5, 2 * dp, vcW - 10, 12 * dp);
    _plateLbl.frame   = CGRectMake((vcW - 96 * dp) * 0.5, 15 * dp, 96 * dp, 12 * dp);
    _speedLbl.frame   = CGRectMake(5, 28 * dp, vcW - 10, 13 * dp);
    _rpmBar.frame     = CGRectMake(10 * dp, 42 * dp, vcW - 20 * dp, 2.5);
    _nitroBar.frame   = CGRectMake(10 * dp, 46 * dp, vcW - 20 * dp, 2.5);

    // Hanout proximity button & Café mini-player
    const CGFloat hw = 176 * dp, hh = 38 * dp;
    _hanoutProxBtn.frame = CGRectMake((W - hw) * 0.5, wy - hh - 8 * dp, hw, hh);
    _tramProxLbl.frame   = CGRectMake((W - hw - 60 * dp) * 0.5, wy - hh - 8 * dp - 12 * dp - 26 * dp, hw + 60 * dp, 26 * dp);
    const CGFloat cbW = 290 * dp, cbH = 38 * dp;
    _cafeBar.frame = CGRectMake((W - cbW) * 0.5, H - B - cbH - 4 * dp, cbW, cbH);
    [_cafeBar viewWithTag:6101].frame = CGRectMake(6, 4, 28 * dp, 30 * dp);
    _cafePlayBtn.frame = CGRectMake(6 + 28 * dp, 4, 28 * dp, 30 * dp);
    [_cafeBar viewWithTag:6103].frame = CGRectMake(6 + 56 * dp, 4, 28 * dp, 30 * dp);
    _cafeSitBtn.frame = CGRectMake(cbW - 64 * dp, 6, 58 * dp, 26 * dp);
    _cafeTitleLbl.frame = CGRectMake(10 + 84 * dp, 4, cbW - 160 * dp, 30 * dp);

    // Subtitle box & flash & crosshair
    const CGFloat subW = fmin(W - 240 * dp, 380 * dp);
    _subBox.frame     = CGRectMake((W - subW) * 0.5, H - B - 100 * dp, subW, 38 * dp);
    _subSkipBtn.frame = CGRectMake(5, 7 * dp, 52 * dp, 24 * dp);
    _subArLbl.frame   = CGRectMake(60 * dp, 3 * dp, subW - 68 * dp, 18 * dp);
    _subLatLbl.frame  = CGRectMake(60 * dp, 21 * dp, subW - 68 * dp, 13 * dp);

    _flashLbl.frame   = CGRectMake((W - 280 * dp) * 0.5, T + pillH + 38 * dp, 280 * dp, 34 * dp);
    _bustedFade.frame = b;
    {
        const CGFloat cyF = H * 0.5f;
        _bustedEmoji.frame = CGRectMake(W * 0.5f - 33 * dp, cyF - 96 * dp, 66 * dp, 68 * dp);
        _bustedTitle.frame = CGRectMake(W * 0.5f - 210 * dp, cyF - 30 * dp, 420 * dp, 58 * dp);
        _bustedSub.frame   = CGRectMake(W * 0.5f - 230 * dp, cyF + 26 * dp, 460 * dp, 44 * dp);
    }
    _crosshair.center = CGPointMake(W * 0.5, H * 0.5);
    _hitLbl.center    = CGPointMake(W * 0.5, H * 0.5 - 20.0);

    // Helper for placing circular button by center (cx, cy, r) — exact AlgiersHudOverlay.java geometry!
    auto placeC = [&](UIView *v, CGFloat cx, CGFloat cy, CGFloat rad) {
        v.frame = CGRectMake(cx - rad, cy - rad, rad * 2.0, rad * 2.0);
    };

    // ON-FOOT right cluster (mirrors AlgiersHudOverlay.java lines 255-272!)
    const CGFloat bigR = 31.0 * dp;
    const CGFloat medR = 23.0 * dp;
    const CGFloat bx = W - R - bigR - 8.0 * dp;
    const CGFloat by = H - B - bigR - 8.0 * dp;
    placeC(_fAttack, bx,             by,             bigR);
    placeC(_fSmoke,  bx - 70 * dp,   by + 5 * dp,    medR);
    placeC(_fSprint, bx - 56 * dp,   by - 49 * dp,   medR);
    placeC(_fJump,   bx + 2 * dp,    by - 66 * dp,   medR);
    placeC(_fCover,  bx - 118 * dp,  by + 16 * dp,   20.5 * dp);
    placeC(_fReload, bx - 116 * dp,  by - 30 * dp,   20.0 * dp);
    placeC(_fAim,    bx - 106 * dp,  by - 76 * dp,   20.0 * dp);
    placeC(_fMount,  bx - 54 * dp,   by - 106 * dp,  24.0 * dp);
    placeC(_fSteal,  bx - 112 * dp,  by - 106 * dp,  21.0 * dp);
    placeC(_fGreet,  W - R - 20 * dp, T + pillH + 28 * dp, 19.5 * dp);
    placeC(_fPhone,  W - R - 20 * dp, T + pillH + 74 * dp, 19.5 * dp);

    // DRIVING controls (mirrors AlgiersHudOverlay.java lines 297-318!)
    const CGFloat steerW = 62 * dp, steerH = 54 * dp;
    const CGFloat sy = H - B - steerH - 8 * dp;
    _dLeft.frame  = CGRectMake(L + 6 * dp, sy, steerW, steerH);
    _dRight.frame = CGRectMake(L + 6 * dp + steerW + 10 * dp, sy, steerW, steerH);
    placeC(_dExit,  L + 34 * dp, sy - 32 * dp, 22.5 * dp);
    placeC(_dSiren, L + 90 * dp, sy - 32 * dp, 20.0 * dp);

    const CGFloat pedW = 58 * dp, pedH = 74 * dp;
    const CGFloat py = H - B - pedH - 6 * dp;
    _dGas.frame   = CGRectMake(W - R - pedW - 4 * dp, py, pedW, pedH);
    _dBrake.frame = CGRectMake(W - R - pedW * 2 - 14 * dp, py + 14 * dp, pedW, pedH - 14 * dp);
    placeC(_dWheelie, W - R - pedW * 2 - 48 * dp, H - B - 36 * dp, 23 * dp);
    placeC(_dDrift,   W - R - pedW * 2 - 48 * dp, H - B - 36 * dp, 23 * dp);
    placeC(_dNitro,   W - R - pedW * 2 - 48 * dp, H - B - 90 * dp, 21.5 * dp);
    placeC(_dHorn,    W - R - 28 * dp, py - 29 * dp, 20 * dp);
    placeC(_dLights,  W - R - 76 * dp, py - 29 * dp, 20 * dp);

    if (_modalBg) {
        _modalBg.frame = b;
        const CGFloat mw = fmin(W - 28, 640);
        const CGFloat mh = fmin(H - 22, 340);
        _modalCard.frame = CGRectMake((W - mw) * 0.5, (H - mh) * 0.5, mw, mh);
    }
}

- (void)onSkipParley { if (_engine) DzEngine_SetGraphicsSetting(_engine, 37, 1.0f); }
- (void)onCafePrev   { [_audio prevChaabiTrack]; }
- (void)onCafePlay   { [_audio toggleChaabiPlayPause]; }
- (void)onCafeNext   { [_audio nextChaabiTrack]; }
- (void)onCafeSit    { if (_engine) DzEngine_SetGraphicsSetting(_engine, 25, -1.0f); }

#pragma mark - Interactive Native Algiers Map

- (void)openWorldMap {
    if (!_engine) return;
    UIScrollView *sv = [self presentModal:@"🗺️ خريطة الجزائر · اضغط لاختيار وجهتك" tag:5507 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    DzWorldMapView *map = [[DzWorldMapView alloc] initWithFrame:CGRectMake(5, 4, cw - 10, 214)];
    map.playerX = _tel[0]; map.playerZ = _tel[2];
    map.hasWaypoint = _userWaypointEnabled;
    map.waypointX = _userWaypointX; map.waypointZ = _userWaypointZ;
    __weak GameViewController *weakSelf = self;
    map.onDestination = ^(float x, float z) {
        GameViewController *s = weakSelf;
        if (!s || !s->_engine) return;
        s->_userWaypointEnabled = YES; s->_userWaypointX = x; s->_userWaypointZ = z;
        DzEngine_SetCustomWaypoint(s->_engine, x, z, 1);
        [s->_radar setCustomWaypointX:x z:z enabled:YES];
    };
    [sv addSubview:map];
    UIButton *clear = [UIButton buttonWithType:UIButtonTypeSystem];
    clear.frame = CGRectMake(5, 224, cw - 10, 30);
    [clear setTitle:@"إلغاء علامة الوجهة" forState:UIControlStateNormal];
    clear.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
    [clear setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(clear, 0xCC8A1C24, 0xAAFF9A9E, 1, 8);
    [clear addTarget:self action:@selector(onClearWorldWaypoint) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:clear];
    sv.contentSize = CGSizeMake(cw, 260);
}

- (void)onClearWorldWaypoint {
    _userWaypointEnabled = NO;
    if (_engine) DzEngine_SetCustomWaypoint(_engine, 0.0f, 0.0f, 0);
    [_radar setCustomWaypointX:0.0f z:0.0f enabled:NO];
    [self openWorldMap];
}

#pragma mark - Native In-Game Phone

- (void)openPhoneApp {
    UIScrollView *sv = [self presentModal:@"📱 تليفون حومتي · دزاير" tag:5506 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    CGFloat y = 4;
    NSArray<NSString *> *tabs = @[@"جهات الاتصال", @"الرسائل", @"المكالمات"];
    const CGFloat bw = (cw - 18) / 3.0;
    for (NSInteger i = 0; i < tabs.count; ++i) {
        UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
        b.frame = CGRectMake(4 + i * (bw + 5), y, bw, 30);
        b.tag = i;
        [b setTitle:tabs[i] forState:UIControlStateNormal];
        b.titleLabel.font = [UIFont systemFontOfSize:10 weight:UIFontWeightBold];
        [b setTitleColor:(i == _phoneTab ? [UIColor blackColor] : [UIColor whiteColor]) forState:UIControlStateNormal];
        StyleBox(b, i == _phoneTab ? 0xFFFACA16 : 0xDD102238, 0x883CE0FF, 0.8, 8);
        [b addTarget:self action:@selector(onPhoneTab:) forControlEvents:UIControlEventTouchUpInside];
        [sv addSubview:b];
    }
    y += 38;
    NSArray<NSString *> *people = @[@"خالتي زهرة · العائلة · باب الوادي", @"مراد · صاحبك · القصبة", @"ياسين · الميكانيكي · الحراش", @"ليلى · الجزائر الوسطى", @"سي الطاهر · بولوغين"];
    if (_phoneTab == 0) {
        for (NSInteger i = 0; i < people.count; ++i) {
            UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
            b.frame = CGRectMake(5, y, cw - 10, 34); b.tag = i;
            [b setTitle:[NSString stringWithFormat:@"👤  %@     اتصال ☎", people[i]] forState:UIControlStateNormal];
            b.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
            [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
            StyleBox(b, 0xDD102238, 0x663CE0FF, 0.8, 8);
            [b addTarget:self action:@selector(onPhoneCall:) forControlEvents:UIControlEventTouchUpInside];
            [sv addSubview:b]; y += 39;
        }
    } else if (_phoneTab == 1) {
        UILabel *contact = [[UILabel alloc] initWithFrame:CGRectMake(6, y, cw - 12, 25)];
        contact.text = [NSString stringWithFormat:@"محادثة مع %@", _phoneContact ?: @"مراد"];
        contact.textColor = ColHex(0xFFFACA16); contact.textAlignment = NSTextAlignmentRight;
        contact.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold]; [sv addSubview:contact]; y += 30;
        NSArray<NSString *> *msgs = @[@"مراد: السلام عليكم، واش راك؟", @"أنت: لاباس الحمد لله، راني في العاصمة.", @"مراد: نلتقاو في ساحة الشهداء؟", @"أنت: على الساعة خمسة إن شاء الله."];
        for (NSUInteger i = 0; i < msgs.count; ++i) {
            UILabel *m = [[UILabel alloc] initWithFrame:CGRectMake(8, y, cw - 16, 28)];
            m.text = msgs[i]; m.textAlignment = NSTextAlignmentRight;
            m.textColor = (i % 2) ? ColHex(0xFFB9F2D6) : ColHex(0xFFE5EFF8);
            m.font = [UIFont systemFontOfSize:11 weight:UIFontWeightMedium];
            StyleBox(m, (i % 2) ? 0x66326B50 : 0x66304558, 0, 0, 7); [sv addSubview:m]; y += 32;
        }
        if (_phoneSent) {
            UILabel *sent = [[UILabel alloc] initWithFrame:CGRectMake(8, y, cw - 16, 28)];
            sent.text = @"أنت: راني جاي، خليلي بلاصة!"; sent.textAlignment = NSTextAlignmentRight;
            sent.textColor = ColHex(0xFFB9F2D6); sent.font = [UIFont systemFontOfSize:11 weight:UIFontWeightMedium];
            StyleBox(sent, 0x66326B50, 0, 0, 7); [sv addSubview:sent]; y += 32;
        }
        UIButton *send = [UIButton buttonWithType:UIButtonTypeSystem];
        send.frame = CGRectMake(8, y + 3, cw - 16, 34);
        [send setTitle:@"إرسال رسالة: راني جاي، خليلي بلاصة!" forState:UIControlStateNormal];
        [send setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
        StyleBox(send, 0xFF145B4B, 0xAA64D997, 1, 8);
        [send addTarget:self action:@selector(onPhoneSend) forControlEvents:UIControlEventTouchUpInside]; [sv addSubview:send]; y += 42;
    } else {
        NSArray<NSString *> *calls = @[@"↙ مراد · اليوم 14:32 · واردة", @"↗ ياسين · اليوم 11:05 · صادرة", @"↙ خالتي زهرة · أمس 20:14 · فائتة"];
        for (NSInteger i = 0; i < calls.count; ++i) {
            UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem]; b.frame = CGRectMake(5, y, cw - 10, 36); b.tag = i;
            [b setTitle:[calls[i] stringByAppendingString:@"   ☎"] forState:UIControlStateNormal];
            [b setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal]; b.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
            StyleBox(b, 0xDD102238, 0x663CE0FF, 0.8, 8);
            [b addTarget:self action:@selector(onPhoneCall:) forControlEvents:UIControlEventTouchUpInside]; [sv addSubview:b]; y += 41;
        }
    }
    sv.contentSize = CGSizeMake(cw, y + 8);
}

- (void)onPhoneTab:(UIButton *)button { _phoneTab = button.tag; [self openPhoneApp]; }
- (void)onPhoneCall:(UIButton *)button {
    NSArray<NSString *> *people = @[@"خالتي زهرة", @"مراد", @"ياسين", @"ليلى", @"سي الطاهر"];
    NSInteger idx = button.tag % (NSInteger)people.count;
    _phoneContact = people[idx];
    if (_engine) DzEngine_SetGraphicsSetting(_engine, 34, -1.0f);
    [self closeModal];
}
- (void)onPhoneSend {
    _phoneSent = YES;
    _phoneTab = 1;
    [self openPhoneApp];
}

#pragma mark - Modal Shell

- (void)closeModal {
    if (_modalBg) {
        if (_modalCard.tag == 5502 && _engine) DzEngine_SetGraphicsSetting(_engine, 41, 3.0f);
        [_modalBg removeFromSuperview];
        _modalBg = nil; _modalCard = nil; _hanoutBubbleLbl = nil;
    }
}

- (UIScrollView *)presentModal:(NSString *)title tag:(NSInteger)tag extra:(UIView *)extra extraH:(CGFloat)eh {
    [self closeModal];
    const CGRect b = self.view.bounds;
    _modalBg = [[UIView alloc] initWithFrame:b];
    _modalBg.backgroundColor = ColHex(0xAA02060C);
    [self.view addSubview:_modalBg];

    const CGFloat mw = fmin(b.size.width - 28, 640);
    const CGFloat mh = fmin(b.size.height - 22, 340);
    _modalCard = [[UIView alloc] initWithFrame:CGRectMake((b.size.width - mw) * 0.5, (b.size.height - mh) * 0.5, mw, mh)];
    _modalCard.tag = tag;
    StyleBox(_modalCard, 0xF4081526, 0xFFFACA16, 1.6, 16);
    [_modalBg addSubview:_modalCard];

    UILabel *tl = [[UILabel alloc] initWithFrame:CGRectMake(50, 8, mw - 64, 26)];
    tl.text = title;
    tl.font = [UIFont systemFontOfSize:15 weight:UIFontWeightBlack];
    tl.textColor = ColHex(0xFFFACA16);
    tl.textAlignment = NSTextAlignmentRight;
    tl.adjustsFontSizeToFitWidth = YES;
    [_modalCard addSubview:tl];

    UIButton *cls = [UIButton buttonWithType:UIButtonTypeSystem];
    cls.frame = CGRectMake(10, 7, 32, 28);
    [cls setTitle:@"✕" forState:UIControlStateNormal];
    cls.titleLabel.font = [UIFont systemFontOfSize:15 weight:UIFontWeightBlack];
    [cls setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(cls, 0xE0C01E28, 0xCCFFFFFF, 1.0, 9);
    [cls addTarget:self action:@selector(closeModal) forControlEvents:UIControlEventTouchUpInside];
    [_modalCard addSubview:cls];

    CGFloat topY = 40;
    if (extra) {
        extra.frame = CGRectMake(10, topY, mw - 20, eh);
        [_modalCard addSubview:extra];
        topY += eh + 6;
    }
    UIScrollView *sv = [[UIScrollView alloc] initWithFrame:CGRectMake(8, topY, mw - 16, mh - topY - 8)];
    sv.showsVerticalScrollIndicator = YES;
    [_modalCard addSubview:sv];
    return sv;
}

#pragma mark - 1. Curated 18-Vehicle Showroom

- (void)openShowroom {
    UIScrollView *tabs = [[UIScrollView alloc] init];
    tabs.showsHorizontalScrollIndicator = NO;
    NSArray<NSString *> *tl = @[@"🌟 الكل (18)", @"🚗 السيارات (11)", @"🏍️ الدراجات (7)"];
    CGFloat tx = 0;
    for (int i = 0; i < (int)tl.count; ++i) {
        UIButton *tb = [UIButton buttonWithType:UIButtonTypeSystem];
        tb.tag = i;
        [tb setTitle:tl[i] forState:UIControlStateNormal];
        tb.titleLabel.font = [UIFont systemFontOfSize:11 weight:UIFontWeightHeavy];
        [tb setTitleColor:(i == _showroomCat ? [UIColor blackColor] : [UIColor whiteColor]) forState:UIControlStateNormal];
        StyleBox(tb, i == _showroomCat ? 0xFFFACA16 : 0xDD102238, 0xAA3CE0FF, 1.0, 10);
        tb.frame = CGRectMake(tx, 0, 128, 26);
        [tb addTarget:self action:@selector(onShowroomTab:) forControlEvents:UIControlEventTouchUpInside];
        [tabs addSubview:tb];
        tx += 134;
    }
    tabs.contentSize = CGSizeMake(tx, 26);

    UIScrollView *sv = [self presentModal:@"🚘 معرض المركبات الفعلية — 18 مركبة" tag:5501 extra:tabs extraH:26];
    const CGFloat cw = sv.bounds.size.width;
    const int cols = (cw > 520) ? 4 : 3;
    const CGFloat gap = 7, cardW = (cw - gap * (cols + 1)) / cols, cardH = 110;
    int idx = 0;
    auto addCard = [&](NSString *name, NSString *meta, NSString *thumb, int slot) {
        int r = idx / cols, c = idx % cols; ++idx;
        UIButton *card = [[UIButton alloc] initWithFrame:CGRectMake(gap + c * (cardW + gap), gap + r * (cardH + gap), cardW, cardH)];
        card.tag = slot;
        StyleBox(card, 0xEE0D1E34, 0x883CE0FF, 1.0, 10);
        [card addTarget:self action:@selector(onPickVeh:) forControlEvents:UIControlEventTouchUpInside];

        UIImageView *iv = [[UIImageView alloc] initWithFrame:CGRectMake(4, 4, cardW - 8, 58)];
        iv.contentMode = UIViewContentModeScaleAspectFill; iv.clipsToBounds = YES; iv.layer.cornerRadius = 7;
        iv.userInteractionEnabled = NO;
        iv.image = [self assetImg:[@"textures/shop/" stringByAppendingString:thumb]];
        [card addSubview:iv];

        UILabel *nl = [[UILabel alloc] initWithFrame:CGRectMake(4, 65, cardW - 8, 20)];
        nl.text = name; nl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
        nl.textColor = [UIColor whiteColor]; nl.textAlignment = NSTextAlignmentCenter;
        nl.adjustsFontSizeToFitWidth = YES; nl.userInteractionEnabled = NO;
        [card addSubview:nl];

        UILabel *ml = [[UILabel alloc] initWithFrame:CGRectMake(4, 86, cardW - 8, 16)];
        ml.text = meta; ml.font = [UIFont systemFontOfSize:9.0 weight:UIFontWeightSemibold];
        ml.textColor = ColHex(0xFF42F59B); ml.textAlignment = NSTextAlignmentCenter;
        ml.userInteractionEnabled = NO;
        [card addSubview:ml];
        [sv addSubview:card];
    };

    for (int i = 0; i < 18; ++i) {
        const auto& e = kClassicVehicles[i];
        if (_showroomCat == 1 && e.cat != 4) continue;
        if (_showroomCat == 2 && e.cat != 1) continue;
        addCard(StrUTF8(e.titleAr), e.cat == 1 ? @"🏍️ دراجة · 3D CC0" : @"🇩🇿 سيارة 3D واقعية",
                StrUTF8(e.thumb), e.slot);
    }
    sv.contentSize = CGSizeMake(cw, gap + ((idx + cols - 1) / cols) * (cardH + gap));
}
- (void)onShowroomTab:(UIButton *)b { _showroomCat = (int)b.tag; [self openShowroom]; }
- (void)onPickVeh:(UIButton *)b     { if (_engine) DzEngine_SetGraphicsSetting(_engine, 13, (float)b.tag); [self closeModal]; }

#pragma mark - 2. Hanout Ammi Omar (14 Algerian Products + Live Darija Voice Bubble!)

- (void)openHanout {
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 41, 1.0f);
        GameViewController * __weak ws = self;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW, (int64_t)(1.6 * NSEC_PER_SEC)), dispatch_get_main_queue(), ^{
            GameViewController *s = ws;
            if (s && s->_engine && s->_modalCard && s->_modalCard.tag == 5502) DzEngine_SetGraphicsSetting(s->_engine, 41, 2.0f);
        });
    }
    _hanoutBubbleLbl = [[UILabel alloc] init];
    _hanoutBubbleLbl.text = @"🔊 عمي عمر: «مرحبا بيك وليدي لاما في الحانوت، واش تحب تشري اليوم؟»";
    _hanoutBubbleLbl.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
    _hanoutBubbleLbl.textColor = ColHex(0xFF42F59B);
    _hanoutBubbleLbl.textAlignment = NSTextAlignmentCenter;
    _hanoutBubbleLbl.adjustsFontSizeToFitWidth = YES;
    StyleBox(_hanoutBubbleLbl, 0xCC062618, 0xAA3AE892, 1.0, 9);

    UIScrollView *sv = [self presentModal:[NSString stringWithFormat:@"🏪 حانوت عمي عمر · رصيدك: %d دج", (int)_tel[105]]
                                      tag:5502 extra:_hanoutBubbleLbl extraH:26];
    const CGFloat cw = sv.bounds.size.width;
    const int cols = (cw > 520) ? 4 : 3;
    const CGFloat gap = 7, cardW = (cw - gap * (cols + 1)) / cols, cardH = 86;
    for (int i = 0; i < 14; ++i) {
        const auto& it = kHanoutItems[i];
        int r = i / cols, c = i % cols;
        UIButton *card = [[UIButton alloc] initWithFrame:CGRectMake(gap + c * (cardW + gap), gap + r * (cardH + gap), cardW, cardH)];
        card.tag = it.idx;
        StyleBox(card, 0xEE09261C, 0xAA2CE086, 1.0, 10);
        [card addTarget:self action:@selector(onBuyHanout:) forControlEvents:UIControlEventTouchUpInside];

        UILabel *el = [[UILabel alloc] initWithFrame:CGRectMake(0, 4, cardW, 24)];
        el.text = StrUTF8(it.emoji); el.font = [UIFont systemFontOfSize:21]; el.textAlignment = NSTextAlignmentCenter; el.userInteractionEnabled = NO;
        [card addSubview:el];
        UILabel *nl = [[UILabel alloc] initWithFrame:CGRectMake(4, 29, cardW - 8, 18)];
        nl.text = StrUTF8(it.nameAr); nl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
        nl.textColor = [UIColor whiteColor]; nl.textAlignment = NSTextAlignmentCenter; nl.adjustsFontSizeToFitWidth = YES; nl.userInteractionEnabled = NO;
        [card addSubview:nl];
        UILabel *fl = [[UILabel alloc] initWithFrame:CGRectMake(4, 47, cardW - 8, 13)];
        fl.text = StrUTF8(it.effectAr); fl.font = [UIFont systemFontOfSize:8.8 weight:UIFontWeightSemibold];
        fl.textColor = ColHex(0xFFB8FAD8); fl.textAlignment = NSTextAlignmentCenter; fl.userInteractionEnabled = NO;
        [card addSubview:fl];
        UILabel *pl = [[UILabel alloc] initWithFrame:CGRectMake(cardW * 0.22, 63, cardW * 0.56, 17)];
        pl.text = [NSString stringWithFormat:@"%d دج", it.price]; pl.font = [UIFont systemFontOfSize:10 weight:UIFontWeightBlack];
        pl.textColor = [UIColor blackColor]; pl.textAlignment = NSTextAlignmentCenter;
        StyleBox(pl, 0xFFFACA16, 0x00000000, 0, 6); pl.userInteractionEnabled = NO;
        [card addSubview:pl];
        [sv addSubview:card];
    }
    sv.contentSize = CGSizeMake(cw, gap + ((14 + cols - 1) / cols) * (cardH + gap));
}
- (void)onBuyHanout:(UIButton *)b { if (_engine) DzEngine_SetGraphicsSetting(_engine, 40, (float)b.tag); }

#pragma mark - 3. Dedicated Armory & Tuning Modal (🔫 أسلحة)

- (void)openArmory {
    UIScrollView *sv = [self presentModal:[NSString stringWithFormat:@"🔫 مستودع الأسلحة والتعديلات · رصيدك: %d دج", (int)_tel[105]]
                                      tag:5506 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    NSArray<NSDictionary *> *items = @[
        @{@"t": @"✊ قتال أعزل",          @"s": @"تجهيز مجاني",       @"tag": @100, @"c": @0xEE182838},
        @{@"t": @"🔪 سكين كرونداري",      @"s": @"3 تكات جزائرية",     @"tag": @101, @"c": @0xEE3C2410},
        @{@"t": @"🔫 مسدس 9mm تكتيكي",    @"s": @"تصويب دقيق + تلقيم", @"tag": @102, @"c": @0xEE4A141C},
        @{@"t": @"🚬 إشعال سيجارة ريم 16", @"s": @"دخان 3D واقعي",     @"tag": @106, @"c": @0xEE2C2218},
        @{@"t": @"📦 +15 رصاصة 9mm",      @"s": @"400 دج",            @"tag": @103, @"c": @0xEE5C1C22},
        @{@"t": @"⚡ تيربو للسيارة",       @"s": @"ترقية المحرك",       @"tag": @104, @"c": @0xEE0B3A6A},
        @{@"t": @"🏍️ تعديل TMAX 560",     @"s": @"ترقية السكوتر",      @"tag": @105, @"c": @0xEE0A4A36},
        @{@"t": @"🏪 فتح حانوت عمي عمر",  @"s": @"14 منتج جزائري",     @"tag": @107, @"c": @0xEE006B38},
    ];
    const int cols = 2; const CGFloat gap = 8, bw = (cw - gap * 3) / 2, bh = 54;
    for (int i = 0; i < (int)items.count; ++i) {
        int r = i / cols, c = i % cols;
        UIButton *b = [[UIButton alloc] initWithFrame:CGRectMake(gap + c * (bw + gap), gap + r * (bh + gap), bw, bh)];
        b.tag = [items[i][@"tag"] integerValue];
        StyleBox(b, [items[i][@"c"] unsignedIntValue], 0xAAFACA16, 1.2, 11);
        [b addTarget:self action:@selector(onArmoryPick:) forControlEvents:UIControlEventTouchUpInside];
        UILabel *tl = [[UILabel alloc] initWithFrame:CGRectMake(8, 7, bw - 16, 22)];
        tl.text = items[i][@"t"]; tl.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBlack];
        tl.textColor = [UIColor whiteColor]; tl.textAlignment = NSTextAlignmentCenter; tl.userInteractionEnabled = NO;
        [b addSubview:tl];
        UILabel *sl = [[UILabel alloc] initWithFrame:CGRectMake(8, 30, bw - 16, 16)];
        sl.text = items[i][@"s"]; sl.font = [UIFont systemFontOfSize:10 weight:UIFontWeightSemibold];
        sl.textColor = ColHex(0xFFFACA16); sl.textAlignment = NSTextAlignmentCenter; sl.userInteractionEnabled = NO;
        [b addSubview:sl];
        [sv addSubview:b];
    }
    sv.contentSize = CGSizeMake(cw, gap + 4 * (bh + gap));
}
- (void)onArmoryPick:(UIButton *)b {
    if (!_engine) return;
    switch (b.tag) {
        case 100: DzEngine_SetGraphicsSetting(_engine, 42, 0.0f); [self closeModal]; break;
        case 101: DzEngine_SetGraphicsSetting(_engine, 42, 1.0f); [self closeModal]; break;
        case 102: DzEngine_SetGraphicsSetting(_engine, 42, 2.0f); [self closeModal]; break;
        case 103: DzEngine_SetGraphicsSetting(_engine, 43, 1.0f); break;
        case 104: DzEngine_SetGraphicsSetting(_engine, 29, 1.0f); break;
        case 105: DzEngine_SetGraphicsSetting(_engine, 29, 2.0f); break;
        case 106: DzEngine_TriggerAction(_engine, 2, 0); [self closeModal]; break;
        case 107: [self openHanout]; break;
        default: break;
    }
}

#pragma mark - 4. 24-Mission Lama Campaign

- (void)openMissions {
    UIScrollView *sv = [self presentModal:@"🎯 حملة لاما — 24 مهمة بـ 48 صوت عربي حقيقي" tag:5503 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    const int act = (int)_tel[128], done = (int)_tel[134];
    CGFloat y = 5;
    for (int i = 0; i < 24; ++i) {
        NSString *mt = [NSString stringWithFormat:@"المهمة %d", i + 1];
        NSString *sp = @"العاصمة 16";
        if ((NSUInteger)i < _missionData.count) {
            NSDictionary *md = _missionData[i];
            if ([md[@"titleAr"] isKindOfClass:[NSString class]]) mt = md[@"titleAr"];
            if ([md[@"speakerAr"] isKindOfClass:[NSString class]]) sp = md[@"speakerAr"];
        }
        BOOL isA = (i == act), isD = (i < done);
        UIButton *row = [[UIButton alloc] initWithFrame:CGRectMake(5, y, cw - 10, 38)];
        row.tag = i;
        StyleBox(row, isA ? 0xEE5C4408 : 0xEE0D1E34, isA ? 0xFFFACA16 : 0x663CE0FF, isA ? 1.5 : 0.9, 9);
        [row addTarget:self action:@selector(onPickMission:) forControlEvents:UIControlEventTouchUpInside];

        UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(76, 4, cw - 92, 30)];
        l.text = [NSString stringWithFormat:@"%@  %d. %@ · %@", isA ? @"🔥" : (isD ? @"✅" : @"🎯"), i + 1, mt, sp];
        l.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBold];
        l.textColor = [UIColor whiteColor]; l.textAlignment = NSTextAlignmentRight; l.userInteractionEnabled = NO;
        [row addSubview:l];

        UILabel *g = [[UILabel alloc] initWithFrame:CGRectMake(8, 8, 60, 22)];
        g.text = isA ? @"جارية" : @"ابدأ ▶"; g.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBlack];
        g.textColor = [UIColor blackColor]; g.textAlignment = NSTextAlignmentCenter;
        StyleBox(g, isA ? 0xFF42F59B : 0xFFFACA16, 0x00000000, 0, 7); g.userInteractionEnabled = NO;
        [row addSubview:g];
        [sv addSubview:row];
        y += 43;
    }
    sv.contentSize = CGSizeMake(cw, y + 6);
}
- (void)onPickMission:(UIButton *)b {
    if (_engine) {
        DzEngine_SetGraphicsSetting(_engine, 36, (float)b.tag);
        [_audio playMissionVoice:(int)b.tag isDone:NO];
    }
    [self closeModal];
}

#pragma mark - 5. All 20 Real Algerian Memes + Full Adhan + Chaabi Playlist!

- (void)openVoicesAndMemes {
    UIScrollView *sv = [self presentModal:@"🎙️ أصوات وميمز جزائرية حقيقية · الأذان · الشعبي" tag:5504 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    CGFloat y = 6;

    // Full real human Algerian Adhan button (exact MainActivity.java!)
    UIButton *adhan = [UIButton buttonWithType:UIButtonTypeSystem];
    adhan.frame = CGRectMake(6, y, (cw - 18) * 0.52, 42);
    [adhan setTitle:([_audio isAdhanPlaying] ? @"🕌 إيقاف الأذان الجزائري" : @"🕌 تشغيل الأذان الكامل (صمت تلقائي)")
           forState:UIControlStateNormal];
    adhan.titleLabel.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBlack];
    adhan.titleLabel.adjustsFontSizeToFitWidth = YES;
    [adhan setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(adhan, 0xEE006B38, 0xFFFACA16, 1.5, 11);
    [adhan addTarget:self action:@selector(onToggleAdhan:) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:adhan];

    // Chaabi café playlist controls
    UIButton *chNext = [UIButton buttonWithType:UIButtonTypeSystem];
    chNext.frame = CGRectMake(12 + (cw - 18) * 0.52, y, (cw - 18) * 0.34, 42);
    [chNext setTitle:[NSString stringWithFormat:@"🎵 شعبي (%ld)", (long)[_audio chaabiTrackCount]] forState:UIControlStateNormal];
    chNext.titleLabel.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightBlack];
    chNext.titleLabel.adjustsFontSizeToFitWidth = YES;
    [chNext setTitleColor:[UIColor blackColor] forState:UIControlStateNormal];
    StyleBox(chNext, 0xFFFACA16, 0xFFFFFFFF, 1.2, 11);
    [chNext addTarget:self action:@selector(onNextChaabi:) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:chNext];

    UIButton *chStop = [UIButton buttonWithType:UIButtonTypeSystem];
    chStop.frame = CGRectMake(cw - (cw - 18) * 0.14 - 4, y, (cw - 18) * 0.14, 42);
    [chStop setTitle:@"⏹" forState:UIControlStateNormal];
    [chStop setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
    StyleBox(chStop, 0xDD6A1A22, 0xAAFFFFFF, 1.0, 11);
    [chStop addTarget:self action:@selector(onStopChaabi) forControlEvents:UIControlEventTouchUpInside];
    [sv addSubview:chStop];
    y += 50;

    // ALL 20 real human Algerian meme buttons (exact AlgiersAudioManager.ALGERIAN_MEMES!)
    NSArray<NSDictionary *> *memes = [_audio memeCatalog];
    const int cols = (cw > 480) ? 2 : 1;
    const CGFloat gap = 6, bw = (cw - gap * (cols + 1)) / cols, bh = 36;
    for (int i = 0; i < (int)memes.count; ++i) {
        int r = i / cols, c = i % cols;
        UIButton *mb = [UIButton buttonWithType:UIButtonTypeSystem];
        mb.frame = CGRectMake(gap + c * (bw + gap), y + r * (bh + gap), bw, bh);
        mb.tag = i;
        [mb setTitle:memes[i][@"ar"] forState:UIControlStateNormal];
        mb.titleLabel.font = [UIFont systemFontOfSize:11.5 weight:UIFontWeightBold];
        mb.titleLabel.adjustsFontSizeToFitWidth = YES;
        [mb setTitleColor:[UIColor whiteColor] forState:UIControlStateNormal];
        StyleBox(mb, 0xEE122238, 0x99F5BE16, 1.0, 9);
        [mb addTarget:self action:@selector(onPlayMeme:) forControlEvents:UIControlEventTouchUpInside];
        [sv addSubview:mb];
    }
    sv.contentSize = CGSizeMake(cw, y + ((int)memes.count + cols - 1) / cols * (bh + gap) + 8);
}
- (void)onToggleAdhan:(UIButton *)b {
    BOOL on = [_audio toggleAdhan];
    [b setTitle:(on ? @"🕌 إيقاف الأذان الجزائري" : @"🕌 تشغيل الأذان الكامل (صمت تلقائي)") forState:UIControlStateNormal];
}
- (void)onNextChaabi:(UIButton *)b { [b setTitle:[NSString stringWithFormat:@"🎵 %@", [_audio nextChaabiTrack]] forState:UIControlStateNormal]; }
- (void)onStopChaabi               { [_audio stopChaabi]; }
- (void)onPlayMeme:(UIButton *)b   { [_audio playMemeAtIndex:b.tag]; }

#pragma mark - 6. Full Native Settings & Teleports

- (void)openSettings {
    UIScrollView *sv = [self presentModal:@"⚙️ إعدادات الجرافيك · الشخصية · التنقل السريع" tag:5505 extra:nil extraH:0];
    const CGFloat cw = sv.bounds.size.width;
    CGFloat y = 5;

    auto hdr = [&](NSString *t) {
        UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(6, y, cw - 12, 20)];
        l.text = t; l.font = [UIFont systemFontOfSize:12 weight:UIFontWeightBlack];
        l.textColor = ColHex(0xFF42E8FF); l.textAlignment = NSTextAlignmentRight;
        [sv addSubview:l]; y += 22;
    };
    auto row = [&](NSArray<NSString *> *ls, int sel, int grp) {
        int n = (int)ls.count;
        CGFloat bw = (cw - 12 - (n - 1) * 5) / n;
        for (int i = 0; i < n; ++i) {
            UIButton *b = [UIButton buttonWithType:UIButtonTypeSystem];
            b.frame = CGRectMake(6 + i * (bw + 5), y, bw, 30);
            b.tag = grp * 100 + i;
            [b setTitle:ls[i] forState:UIControlStateNormal];
            b.titleLabel.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBold];
            b.titleLabel.adjustsFontSizeToFitWidth = YES;
            [b setTitleColor:(i == sel ? [UIColor blackColor] : [UIColor whiteColor]) forState:UIControlStateNormal];
            StyleBox(b, i == sel ? 0xFFFACA16 : 0xDD102238, 0x883CE0FF, 0.9, 8);
            [b addTarget:self action:@selector(onSetChoice:) forControlEvents:UIControlEventTouchUpInside];
            [sv addSubview:b];
        }
        y += 35;
    };
    auto sld = [&](NSString *lbl, float mn, float mx, float cur, int key) {
        UILabel *l = [[UILabel alloc] initWithFrame:CGRectMake(cw - 178, y, 172, 24)];
        l.text = lbl; l.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
        l.textColor = [UIColor whiteColor]; l.textAlignment = NSTextAlignmentRight;
        [sv addSubview:l];
        UISlider *sl = [[UISlider alloc] initWithFrame:CGRectMake(10, y, cw - 196, 24)];
        sl.minimumValue = mn; sl.maximumValue = mx; sl.value = cur; sl.tag = key;
        sl.minimumTrackTintColor = ColHex(0xFFFACA16);
        [sl addTarget:self action:@selector(onSetSlider:) forControlEvents:UIControlEventValueChanged];
        [sv addSubview:sl]; y += 29;
    };

    hdr(@"🖥️ جودة الجرافيك & الظلال");
    {
        UILabel *qLbl = [[UILabel alloc] init];
        qLbl.text = @"الجودة: فاتاكا — كل التفاصيل مفعّلة دائماً (2048 Fast-Z CSM · 8x Aniso · 4X MSAA · دقة أصلية)";
        qLbl.font = [UIFont systemFontOfSize:10.5 weight:UIFontWeightBold];
        qLbl.textColor = ColHex(0xFF8FF0B4);
        qLbl.numberOfLines = 0;
        qLbl.frame = CGRectMake(10, y, cw - 20, 34);
        [sv addSubview:qLbl]; y += 40;
    }
    row(@[@"2048 HD", @"3072 UHD", @"4096 MAX"], -1, 9);

    hdr(@"🌤️ أجواء ALGER HOMTI V1");
    {
        UILabel *sun = [[UILabel alloc] initWithFrame:CGRectMake(8, y, cw - 16, 34)];
        sun.text = @"☀️ نهار صافي ومشمس دائماً · ظلال واضحة · طقس جاف";
        sun.font = [UIFont systemFontOfSize:11 weight:UIFontWeightBold];
        sun.textColor = ColHex(0xFFFFE79A);
        sun.textAlignment = NSTextAlignmentRight;
        sun.numberOfLines = 2;
        StyleBox(sun, 0x88213B25, 0xAA64D997, 1.0, 9);
        [sv addSubview:sun]; y += 40;
    }

    hdr(@"🐊 بدلة لاكوست & شكل شخصية لاما (3D الواقعية)");
    row(@[@"أزرق ملكي", @"أخضر DZ", @"أبيض لؤلؤي", @"أسود", @"عنابي", @"سماوي"], _lacostePreset, 4);
    row(@[@"لاما 1 (رياضي)", @"لاما 2 (شاب)", @"لاما 3 (حومة)", @"لاما 4 (كاجوال)"], _heroStyle, 5);

    hdr(@"🎛️ الكاميرا · مدى الرؤية · البوتات · المرور");
    sld(@"زاوية الرؤية FOV (48–76°)", 48, 76, _tel[101] > 10 ? _tel[101] : 56, 3);
    sld(@"مدى الرؤية (235–420m)", 235, 420, _tel[99] > 10 ? _tel[99] : 340, 1);
    sld(@"كثافة البوتات الجزائريين", 0, 220, 160, 10);
    sld(@"كثافة سيارات المرور", 0, 24, 20, 9);
    sld(@"حساسية الكاميرا", 0.4f, 2.2f, 1.0f, 4);
    sld(@"الإضاءة Exposure", 0.72f, 1.35f, 1.02f, 5);
    sld(@"حيوية الألوان Vibrance", 0.85f, 1.55f, 1.15f, 6);

    hdr(@"⚡ أدوات سريعة");
    row(@[@"🚔 مسح النجوم", @"💧 ماء ألترا", @"📊 عداد الأداء", @"🏪 حانوت عمر", @"💾 حفظ"], -1, 6);

    hdr(@"🗺️ الخريطة التفاعلية · اضغط الرادار لتحديد waypoint");
    row(@[@"إلغاء علامة الوجهة"], -1, 10);

    hdr(@"📍 تنقل سريع لمعالم الجزائر العاصمة 16");
    row(@[@"مقام الشهيد", @"القصبة", @"باب الوادي", @"الصابلات"], -1, 7);
    row(@[@"حيدرة", @"ديدوش مراد", @"الحراش", @"جامع الجزائر"], -1, 8);

    hdr(@"👨‍💻 المطور");
    UILabel *credit = [[UILabel alloc] initWithFrame:CGRectMake(8, y, cw - 16, 28)];
    credit.text = @"abdelrezak bezzag";
    credit.font = [UIFont systemFontOfSize:13 weight:UIFontWeightBlack];
    credit.textColor = ColHex(0xFFFFD34F);
    credit.textAlignment = NSTextAlignmentRight;
    [sv addSubview:credit];
    y += 34;

    sv.contentSize = CGSizeMake(cw, y + 10);
}

- (void)onSetChoice:(UIButton *)b {
    if (!_engine) return;
    const int grp = (int)(b.tag / 100), val = (int)(b.tag % 100);
    if (grp == 2) { _timePreset = 0; DzEngine_SetTimeOfDay(_engine, 0); [self openSettings]; }
    else if (grp == 3) { _weatherMode = 0; DzEngine_SetGraphicsSetting(_engine, 8, 0.0f); [self openSettings]; }
    else if (grp == 4)   { _lacostePreset = val; DzEngine_SetGraphicsSetting(_engine, 12, (float)val); [self openSettings]; }
    else if (grp == 5)   { _heroStyle = val; DzEngine_SetGraphicsSetting(_engine, 17, (float)val); [self openSettings]; }
    else if (grp == 9)   {
        static const float kSh[3] = {2048, 3072, 4096};
        DzEngine_SetGraphicsSetting(_engine, 2, kSh[val % 3]);
        [self closeModal];
    } else if (grp == 6) {
        if (val == 0) DzEngine_SetGraphicsSetting(_engine, 39, 1.0f);
        else if (val == 1) DzEngine_SetGraphicsSetting(_engine, 15, 1.0f);
        else if (val == 2) { _debugOn = !_debugOn; DzEngine_SetGraphicsSetting(_engine, 28, _debugOn ? 1.0f : 0.0f); }
        else if (val == 3) { [self openHanout]; return; }
        else if (val == 4) [self persistSignedSave];
        [self closeModal];
    } else if (grp == 7) { DzEngine_SetGraphicsSetting(_engine, 14, (float)val); [self closeModal]; }
    else if (grp == 8)   { DzEngine_SetGraphicsSetting(_engine, 14, (float)(4 + val)); [self closeModal]; }
    else if (grp == 10)  { DzEngine_SetCustomWaypoint(_engine, 0.0f, 0.0f, 0); [_radar setCustomWaypointX:0.0f z:0.0f enabled:NO]; [self closeModal]; }
}
- (void)onSetSlider:(UISlider *)sl { if (_engine) DzEngine_SetGraphicsSetting(_engine, (int)sl.tag, sl.value); }

@end
