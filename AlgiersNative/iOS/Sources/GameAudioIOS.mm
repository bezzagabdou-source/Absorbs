#import "GameAudioIOS.h"
#import <AVFoundation/AVFoundation.h>

@implementation GameAudioIOS {
    NSString *_audioDir;
    AVAudioPlayer *_ambientPlayer;
    NSMutableArray<AVAudioPlayer *> *_activeSfx;
    NSMutableDictionary<NSString *, NSData *> *_wavCache;
    BOOL _muted;
}

- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot {
    self = [super init];
    if (self) {
        _audioDir = [assetsRoot stringByAppendingPathComponent:@"audio"];
        _activeSfx = [NSMutableArray arrayWithCapacity:16];
        _wavCache = [NSMutableDictionary dictionaryWithCapacity:32];
        _muted = NO;

        AVAudioSession *session = [AVAudioSession sharedInstance];
        [session setCategory:AVAudioSessionCategoryAmbient error:nil];
        [session setActive:YES error:nil];
    }
    return self;
}

- (NSData *)loadWav:(NSString *)filename {
    NSData *cached = _wavCache[filename];
    if (cached) return cached;
    NSString *path = [_audioDir stringByAppendingPathComponent:filename];
    if (![[NSFileManager defaultManager] fileExistsAtPath:path]) return nil;
    NSData *data = [NSData dataWithContentsOfFile:path options:NSDataReadingMappedIfSafe error:nil];
    if (data && data.length < 4 * 1024 * 1024) {
        _wavCache[filename] = data;
    }
    return data;
}

- (void)playFile:(NSString *)filename volume:(float)vol {
    if (_muted || !filename) return;
    NSData *data = [self loadWav:filename];
    if (!data) return;

    // Reap finished players
    for (NSInteger i = (NSInteger)_activeSfx.count - 1; i >= 0; --i) {
        if (!_activeSfx[i].isPlaying) {
            [_activeSfx removeObjectAtIndex:i];
        }
    }
    if (_activeSfx.count >= 10) {
        [_activeSfx.firstObject stop];
        [_activeSfx removeObjectAtIndex:0];
    }

    NSError *err = nil;
    AVAudioPlayer *p = [[AVAudioPlayer alloc] initWithData:data error:&err];
    if (p && !err) {
        p.volume = vol;
        [p prepareToPlay];
        [p play];
        [_activeSfx addObject:p];
    }
}

- (void)startAmbient {
    if (_ambientPlayer) {
        if (!_ambientPlayer.isPlaying) [_ambientPlayer play];
        return;
    }
    NSString *path = [_audioDir stringByAppendingPathComponent:@"amb_algiers_city.wav"];
    if (![[NSFileManager defaultManager] fileExistsAtPath:path]) return;
    NSURL *url = [NSURL fileURLWithPath:path];
    NSError *err = nil;
    _ambientPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:url error:&err];
    if (_ambientPlayer && !err) {
        _ambientPlayer.numberOfLoops = -1;
        _ambientPlayer.volume = 0.22f;
        [_ambientPlayer prepareToPlay];
        [_ambientPlayer play];
    }
}

- (void)setPaused:(BOOL)paused {
    _muted = paused;
    if (paused) {
        [_ambientPlayer pause];
        for (AVAudioPlayer *p in _activeSfx) [p pause];
    } else {
        [_ambientPlayer play];
    }
}

- (void)stopAll {
    [_ambientPlayer stop];
    _ambientPlayer = nil;
    for (AVAudioPlayer *p in _activeSfx) [p stop];
    [_activeSfx removeAllObjects];
}

- (void)handleAudioEvent:(int)code {
    switch (code) {
        case 1:   [self playFile:@"sfx_lighter_flick.wav"     volume:0.65f]; break;
        case 2:   [self playFile:@"sfx_smoke_inhale.wav"      volume:0.55f]; break;
        case 3:   [self playFile:@"sfx_smoke_exhale.wav"      volume:0.55f]; break;
        case 4:   [self playFile:@"sfx_krondari_ratchet.wav"  volume:0.70f]; break;
        case 5:   [self playFile:@"sfx_krondari_slash.wav"    volume:0.75f]; break;
        case 6:   [self playFile:@"sfx_pistol_shot.wav"       volume:0.85f]; break;
        case 7:   [self playFile:@"sfx_pistol_reload.wav"     volume:0.70f]; break;
        case 8:   [self playFile:@"sfx_casing_clink.wav"      volume:0.45f]; break;
        case 9:   [self playFile:@"sfx_horn_dz.wav"           volume:0.75f]; break;
        case 10:  [self playFile:@"sfx_tmax_beep.wav"         volume:0.70f]; break;
        case 11:  [self playFile:@"sfx_tire_screech.wav"      volume:0.72f]; break;
        case 12:  [self playFile:@"sfx_horn_dz.wav"           volume:0.42f]; break;
        case 125: [self playFile:@"sfx_shop_bell.wav"         volume:0.65f]; break;
        case 126: [self playFile:@"sfx_cash_register.wav"     volume:0.65f]; break;
        case 127: [self playFile:@"sfx_soda_open.wav"         volume:0.65f]; break;
        case 128: [self playFile:@"sfx_food_crunch.wav"       volume:0.65f]; break;
        case 129: [self playFile:@"sfx_dodane_thump.wav"      volume:0.58f]; break;
        case 130: [self playFile:@"sfx_scooter_rev.wav"       volume:0.68f]; break;
        case 131: [self playFile:@"sfx_flag_flap.wav"         volume:0.35f]; break;
        case 132: [self playFile:@"sfx_footstep_concrete.wav" volume:0.32f]; break;
        case 133: [self playFile:@"sfx_weapon_equip.wav"      volume:0.60f]; break;
        case 134: [self playFile:@"sfx_car_door_slam.wav"     volume:0.75f]; break;
        case 118: [self playFile:@"meme_stinger_dz.wav"       volume:0.70f]; break;
        case 100: [self playFile:@"voice_stinger_dz.wav"      volume:0.60f]; break;
        default: break;
    }
}

@end
