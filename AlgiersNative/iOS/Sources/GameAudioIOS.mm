#import "GameAudioIOS.h"
#import <AVFoundation/AVFoundation.h>

@implementation GameAudioIOS {
    NSString *_audioDir;
    AVAudioPlayer *_ambientPlayer;
    AVAudioPlayer *_enginePlayer;
    int _engineModeLoaded;
    AVAudioPlayer *_adhanPlayer;
    AVAudioPlayer *_chaabiPlayer;
    AVAudioPlayer *_voicePlayer;
    NSMutableArray<AVAudioPlayer *> *_activeSfx;
    NSMutableDictionary<NSString *, NSData *> *_dataCache;
    NSArray<NSDictionary *> *_chaabiList;
    NSInteger _chaabiIdx;
    BOOL _chaabiManualOn;
    BOOL _muted;
}

- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot {
    self = [super init];
    if (self) {
        _audioDir = [assetsRoot stringByAppendingPathComponent:@"audio"];
        _activeSfx = [NSMutableArray arrayWithCapacity:16];
        _dataCache = [NSMutableDictionary dictionaryWithCapacity:48];
        _engineModeLoaded = -1;
        _chaabiIdx = -1;
        _muted = NO;

        AVAudioSession *session = [AVAudioSession sharedInstance];
        [session setCategory:AVAudioSessionCategoryPlayback
                 withOptions:AVAudioSessionCategoryOptionMixWithOthers
                       error:nil];
        [session setActive:YES error:nil];

        [self scanChaabiPlaylist];
    }
    return self;
}

- (NSString *)resolveAudioPath:(NSString *)relPath {
    if (!relPath || relPath.length == 0) return nil;
    NSString *clean = [relPath hasPrefix:@"audio/"] ? [relPath substringFromIndex:6] : relPath;
    NSFileManager *fm = [NSFileManager defaultManager];

    // Prefer native iOS hardware-accelerated .m4a (converted from .ogg at build time!), then exact, then .wav
    NSString *base = [clean stringByDeletingPathExtension];
    NSArray<NSString *> *cands = @[
        [_audioDir stringByAppendingPathComponent:[base stringByAppendingString:@".m4a"]],
        [_audioDir stringByAppendingPathComponent:clean],
        [_audioDir stringByAppendingPathComponent:[base stringByAppendingString:@".wav"]],
        [_audioDir stringByAppendingPathComponent:[base stringByAppendingString:@".mp3"]],
    ];
    for (NSString *p in cands) {
        if ([fm fileExistsAtPath:p]) return p;
    }
    return nil;
}

- (void)scanChaabiPlaylist {
    NSMutableArray<NSDictionary *> *out = [NSMutableArray array];
    NSString *plPath = [_audioDir stringByAppendingPathComponent:@"human/chaabi_playlist.json"];
    NSData *d = [NSData dataWithContentsOfFile:plPath];
    if (d) {
        id obj = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil];
        NSArray *arr = [obj isKindOfClass:[NSDictionary class]] ? obj[@"tracks"] : ([obj isKindOfClass:[NSArray class]] ? obj : nil);
        for (NSDictionary *t in arr) {
            if (![t isKindOfClass:[NSDictionary class]]) continue;
            NSString *f = t[@"file"];
            if (![f isKindOfClass:[NSString class]]) continue;
            NSString *rel = [f hasPrefix:@"audio/"] ? f : [@"human/" stringByAppendingString:f];
            if ([self resolveAudioPath:rel]) {
                NSString *title = [t[@"titleAr"] isKindOfClass:[NSString class]] ? t[@"titleAr"]
                                : ([t[@"title"] isKindOfClass:[NSString class]] ? t[@"title"] : @"شعبي جزائري أصيل");
                [out addObject:@{@"file": rel, @"title": title}];
            }
        }
    }
    if (out.count == 0) {
        NSString *hDir = [_audioDir stringByAppendingPathComponent:@"human"];
        NSArray *files = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:hDir error:nil];
        for (NSString *fn in [files sortedArrayUsingSelector:@selector(compare:)]) {
            if ([fn hasPrefix:@"chaabi_"] && ([fn hasSuffix:@".m4a"] || [fn hasSuffix:@".mp3"] || [fn hasSuffix:@".wav"])) {
                [out addObject:@{@"file": [@"human/" stringByAppendingString:fn], @"title": [NSString stringWithFormat:@"🎵 شعبي عاصمي · %@", [fn stringByDeletingPathExtension]]}];
            }
        }
    }
    _chaabiList = out;
}

- (NSArray<NSDictionary *> *)humanVoiceClips {
    NSMutableArray<NSDictionary *> *out = [NSMutableArray array];
    NSString *hDir = [_audioDir stringByAppendingPathComponent:@"human"];
    NSArray *files = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:hDir error:nil];
    for (NSString *fn in [files sortedArrayUsingSelector:@selector(compare:)]) {
        if ([fn hasPrefix:@"adhan"] || [fn hasPrefix:@"chaabi_"]) continue;
        if ([fn hasSuffix:@".m4a"] || [fn hasSuffix:@".mp3"] || [fn hasSuffix:@".wav"]) {
            [out addObject:@{
                @"file": [@"human/" stringByAppendingString:fn],
                @"title": [fn stringByDeletingPathExtension]
            }];
        }
    }
    return out;
}

- (NSData *)loadCached:(NSString *)fullPath {
    if (!fullPath) return nil;
    NSData *c = _dataCache[fullPath];
    if (c) return c;
    NSData *data = [NSData dataWithContentsOfFile:fullPath options:NSDataReadingMappedIfSafe error:nil];
    if (data && data.length < 2 * 1024 * 1024) _dataCache[fullPath] = data;
    return data;
}

- (void)playSfx:(NSString *)relName fallback:(NSString *)fallbackRel volume:(float)vol {
    if (_muted) return;
    if (_adhanPlayer.isPlaying) vol *= 0.20f; // Respectful Adhan auto-ducking matching Android!
    NSString *path = [self resolveAudioPath:relName];
    if (!path && fallbackRel) path = [self resolveAudioPath:fallbackRel];
    if (!path) return;

    NSData *data = [self loadCached:path];
    if (!data) return;

    for (NSInteger i = (NSInteger)_activeSfx.count - 1; i >= 0; --i) {
        if (!_activeSfx[i].isPlaying) [_activeSfx removeObjectAtIndex:i];
    }
    if (_activeSfx.count >= 12) {
        [_activeSfx.firstObject stop];
        [_activeSfx removeObjectAtIndex:0];
    }

    AVAudioPlayer *p = [[AVAudioPlayer alloc] initWithData:data error:nil];
    if (p) {
        p.volume = vol;
        [p play];
        [_activeSfx addObject:p];
    }
}

- (void)playVoice:(NSString *)relPath volume:(float)vol {
    if (_muted || _adhanPlayer.isPlaying) return;
    NSString *path = [self resolveAudioPath:relPath];
    if (!path) return;
    [_voicePlayer stop];
    _voicePlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:path] error:nil];
    if (_voicePlayer) {
        _voicePlayer.volume = vol;
        [_voicePlayer play];
    }
}

- (void)playRelativeAudio:(NSString *)relPath volume:(float)vol {
    [self playVoice:relPath volume:vol];
}

- (void)playMissionVoice:(int)missionId isDone:(BOOL)isDone {
    NSString *rel = [NSString stringWithFormat:@"missions/m%02d_%@.m4a", missionId + 1, isDone ? @"done" : @"meet"];
    if (![self resolveAudioPath:rel]) {
        rel = [NSString stringWithFormat:@"missions/m%02d_%@.m4a", missionId, isDone ? @"done" : @"meet"];
    }
    [self playVoice:rel volume:0.95f];
}

- (void)startAmbient {
    if (_ambientPlayer) {
        if (!_ambientPlayer.isPlaying && !_muted) [_ambientPlayer play];
        return;
    }
    NSString *p = [self resolveAudioPath:@"human/amb_algiers_real.m4a"];
    if (!p) p = [self resolveAudioPath:@"amb_algiers_city.wav"];
    if (!p) return;
    _ambientPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_ambientPlayer) {
        _ambientPlayer.numberOfLoops = -1;
        _ambientPlayer.volume = 0.20f;
        [_ambientPlayer play];
    }
}

- (void)updateEngineMode:(int)vehMode speedKmh:(float)speedKmh rpm:(float)rpm cafeProx:(float)cafeProx {
    if (_muted) return;
    if (vehMode != _engineModeLoaded) {
        [_enginePlayer stop];
        _enginePlayer = nil;
        _engineModeLoaded = vehMode;
        if (vehMode == 1 || vehMode == 2) {
            NSString *ef = (vehMode == 1) ? @"sfx_tmax_idle.wav" : @"sfx_car_gti.wav";
            NSString *ep = [self resolveAudioPath:ef];
            if (ep) {
                _enginePlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:ep] error:nil];
                if (_enginePlayer) {
                    _enginePlayer.numberOfLoops = -1;
                    _enginePlayer.enableRate = YES;
                    _enginePlayer.volume = 0.08f;
                    [_enginePlayer play];
                }
            }
        }
    }
    if (_enginePlayer) {
        float sp01 = fminf(1.0f, fmaxf(0.0f, speedKmh / 180.0f));
        float rpm01 = fminf(1.0f, fmaxf(0.0f, (rpm - 900.0f) / 6500.0f));
        float mix = fmaxf(sp01, rpm01);
        _enginePlayer.rate = 0.78f + mix * 1.15f;
        float targetVol = _adhanPlayer.isPlaying ? 0.02f : (0.09f + mix * 0.16f);
        _enginePlayer.volume = targetVol;
    }
    // Soft ambient café Chaabi proximity playback when near Grand Chaabi Café
    if (!_chaabiManualOn && !_adhanPlayer.isPlaying && _chaabiList.count > 0) {
        if (cafeProx > 0.25f) {
            if (!_chaabiPlayer || !_chaabiPlayer.isPlaying) {
                if (_chaabiIdx < 0) _chaabiIdx = 0;
                NSString *cp = [self resolveAudioPath:_chaabiList[_chaabiIdx][@"file"]];
                if (cp) {
                    _chaabiPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:cp] error:nil];
                    _chaabiPlayer.numberOfLoops = -1;
                    [_chaabiPlayer play];
                }
            }
            _chaabiPlayer.volume = fminf(0.45f, cafeProx * 0.45f);
        } else if (_chaabiPlayer.isPlaying) {
            [_chaabiPlayer pause];
        }
    }
}

- (BOOL)toggleAdhan {
    if (_adhanPlayer && _adhanPlayer.isPlaying) {
        [_adhanPlayer stop];
        _adhanPlayer = nil;
        _ambientPlayer.volume = 0.20f;
        return NO;
    }
    NSString *p = [self resolveAudioPath:@"human/adhan_algiers.m4a"];
    if (!p) return NO;
    [_chaabiPlayer pause];
    [_voicePlayer stop];
    _ambientPlayer.volume = 0.03f;
    _adhanPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_adhanPlayer) {
        _adhanPlayer.volume = 0.92f;
        [_adhanPlayer play];
        return YES;
    }
    return NO;
}

- (BOOL)isAdhanPlaying { return _adhanPlayer && _adhanPlayer.isPlaying; }

- (NSString *)nextChaabiTrack {
    if (_chaabiList.count == 0) return @"لا توجد مقاطع شعبي";
    [_adhanPlayer stop];
    _chaabiManualOn = YES;
    _chaabiIdx = (_chaabiIdx + 1) % (NSInteger)_chaabiList.count;
    NSDictionary *tr = _chaabiList[_chaabiIdx];
    NSString *p = [self resolveAudioPath:tr[@"file"]];
    if (p) {
        [_chaabiPlayer stop];
        _chaabiPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
        _chaabiPlayer.numberOfLoops = -1;
        _chaabiPlayer.volume = 0.55f;
        [_chaabiPlayer play];
    }
    return tr[@"title"];
}

- (void)stopChaabi {
    _chaabiManualOn = NO;
    [_chaabiPlayer stop];
    _chaabiPlayer = nil;
}

- (BOOL)isChaabiPlaying { return _chaabiPlayer && _chaabiPlayer.isPlaying; }

- (void)setPaused:(BOOL)paused {
    _muted = paused;
    if (paused) {
        [_ambientPlayer pause];
        [_enginePlayer pause];
        [_chaabiPlayer pause];
        [_voicePlayer pause];
        for (AVAudioPlayer *p in _activeSfx) [p pause];
    } else {
        [_ambientPlayer play];
        [_enginePlayer play];
        if (_chaabiManualOn) [_chaabiPlayer play];
    }
}

- (void)stopAll {
    [_ambientPlayer stop]; _ambientPlayer = nil;
    [_enginePlayer stop];  _enginePlayer = nil;
    [_adhanPlayer stop];   _adhanPlayer = nil;
    [_chaabiPlayer stop];  _chaabiPlayer = nil;
    [_voicePlayer stop];   _voicePlayer = nil;
    for (AVAudioPlayer *p in _activeSfx) [p stop];
    [_activeSfx removeAllObjects];
}

- (void)handleAudioEvent:(int)code {
    switch (code) {
        case 1:   [self playSfx:@"sfx_real/lighter.m4a"   fallback:@"sfx_lighter_flick.wav"     volume:0.65f]; break;
        case 2:   [self playSfx:@"sfx_smoke_inhale.wav"   fallback:nil                          volume:0.55f]; break;
        case 3:   [self playSfx:@"sfx_smoke_exhale.wav"   fallback:nil                          volume:0.55f]; break;
        case 4:   [self playSfx:@"sfx_krondari_ratchet.wav" fallback:nil                        volume:0.70f]; break;
        case 5:   [self playSfx:@"sfx_krondari_slash.wav" fallback:nil                          volume:0.78f]; break;
        case 6:   [self playSfx:@"sfx_real/pistol_shot.m4a" fallback:@"sfx_pistol_shot.wav"     volume:0.88f]; break;
        case 7:   [self playSfx:@"sfx_pistol_reload.wav"  fallback:nil                          volume:0.72f]; break;
        case 8:   [self playSfx:@"sfx_casing_clink.wav"   fallback:nil                          volume:0.45f]; break;
        case 9:   [self playSfx:@"sfx_real/car_horn.m4a"  fallback:@"sfx_horn_dz.wav"           volume:0.78f]; break;
        case 10:  [self playSfx:@"sfx_tmax_beep.wav"      fallback:nil                          volume:0.70f]; break;
        case 11:  [self playSfx:@"sfx_real/crash.m4a"     fallback:@"sfx_tire_screech.wav"      volume:0.76f]; break;
        case 12:  [self playSfx:@"sfx_real/car_horn.m4a"  fallback:@"sfx_horn_dz.wav"           volume:0.42f]; break;
        case 123: [self playSfx:@"sfx_casing_clink.wav"   fallback:nil                          volume:0.75f]; break;
        case 124: [self playSfx:@"sfx_cash_register.wav"  fallback:nil                          volume:0.75f]; break;
        case 125: [self playSfx:@"sfx_shop_bell.wav"      fallback:nil                          volume:0.68f]; break;
        case 126: [self playSfx:@"sfx_cash_register.wav"  fallback:nil                          volume:0.68f]; break;
        case 127: [self playSfx:@"sfx_soda_open.wav"      fallback:nil                          volume:0.68f]; break;
        case 128: [self playSfx:@"sfx_food_crunch.wav"    fallback:nil                          volume:0.68f]; break;
        case 129: [self playSfx:@"sfx_dodane_thump.wav"   fallback:nil                          volume:0.60f]; break;
        case 130: [self playSfx:@"sfx_scooter_rev.wav"    fallback:nil                          volume:0.70f]; break;
        case 131: [self playSfx:@"sfx_flag_flap.wav"      fallback:nil                          volume:0.35f]; break;
        case 132: [self playSfx:@"sfx_footstep_concrete.wav" fallback:nil                       volume:0.30f]; break;
        case 133: [self playSfx:@"sfx_weapon_equip.wav"   fallback:nil                          volume:0.62f]; break;
        case 134: [self playSfx:@"sfx_car_door_slam.wav"  fallback:nil                          volume:0.78f]; break;
        // Authentic Hanout Ammi Omar (حانوت عمي عمر) neural Darija dialogue voices!
        case 136: [self playVoice:@"hanout/hanout_greet_lama.m4a"   volume:0.92f]; break;
        case 137: [self playVoice:@"hanout/hanout_greet_omar.m4a"   volume:0.92f]; break;
        case 138: [self playVoice:@"hanout/hanout_buy_drink.m4a"    volume:0.92f]; break;
        case 139: [self playVoice:@"hanout/hanout_buy_food.m4a"     volume:0.92f]; break;
        case 140: [self playVoice:@"hanout/hanout_buy_snack.m4a"    volume:0.92f]; break;
        case 141: [self playVoice:@"hanout/hanout_buy_cig.m4a"      volume:0.92f]; break;
        case 142: [self playVoice:@"hanout/hanout_no_money.m4a"     volume:0.92f]; break;
        case 143: [self playVoice:@"hanout/hanout_bye_omar.m4a"     volume:0.92f]; break;
        case 144: [self playVoice:@"hanout/hanout_thanks_lama.m4a"  volume:0.92f]; break;
        case 145: [self playVoice:@"hanout/hanout_buy_cafe.m4a"     volume:0.92f]; break;
        case 146: [self playVoice:@"hanout/hanout_greet_omar_2.m4a" volume:0.92f]; break;
        case 118: [self playSfx:@"meme_stinger_dz.wav"  fallback:nil volume:0.72f]; break;
        case 100: [self playSfx:@"voice_stinger_dz.wav" fallback:nil volume:0.62f]; break;
        default: break;
    }
}

@end
