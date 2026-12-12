#import "GameAudioIOS.h"
#import <AVFoundation/AVFoundation.h>

@interface GameAudioIOS () <AVAudioPlayerDelegate>
@end

@implementation GameAudioIOS {
    NSString *_audioDir;
    AVAudioPlayer *_introPlayer;
    AVAudioPlayer *_ambientPlayer;
    AVAudioPlayer *_enginePlayer;
    AVAudioPlayer *_tirePlayer;
    int _engineKindLoaded; // -1=none, 0=tmax, 1=sedan, 2=gti
    AVAudioPlayer *_adhanPlayer;
    AVAudioPlayer *_chaabiPlayer;
    AVAudioPlayer *_voicePlayer;
    NSMutableArray<AVAudioPlayer *> *_activeSfx;
    NSMutableDictionary<NSString *, NSData *> *_dataCache;
    NSArray<NSDictionary *> *_chaabiList;
    NSArray<NSDictionary *> *_memeList;
    NSMutableArray<NSString *> *_allVoiceFiles;
    NSInteger _chaabiIdx;
    BOOL _chaabiUserPaused;
    BOOL _chaabiManualOn;
    BOOL _paused;
    BOOL _muted;
    NSTimeInterval _lastVoiceTime;
    float _lastCafeProx;
}

- (BOOL)muted { return _muted; }

- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot {
    self = [super init];
    if (self) {
        _audioDir = [assetsRoot stringByAppendingPathComponent:@"audio"];
        _activeSfx = [NSMutableArray arrayWithCapacity:16];
        _dataCache = [NSMutableDictionary dictionaryWithCapacity:64];
        _allVoiceFiles = [NSMutableArray array];
        _engineKindLoaded = -1;
        _chaabiIdx = 0;
        _chaabiUserPaused = NO;
        _chaabiManualOn = NO;
        _paused = NO;
        _muted = NO;
        _lastVoiceTime = 0;
        _lastCafeProx = 0.0f;

        AVAudioSession *session = [AVAudioSession sharedInstance];
        [session setCategory:AVAudioSessionCategoryPlayback
                 withOptions:AVAudioSessionCategoryOptionMixWithOthers
                       error:nil];
        [session setActive:YES error:nil];

        // Exact 20 real human Algerian voice & meme clips from AlgiersAudioManager.ALGERIAN_MEMES!
        _memeList = @[
            @{@"ar": @"👋 السلام عليكم بعدا هي لولة",     @"lat": @"Salam alikoum baada hiya loula!",   @"file": @"human/voice_greet.m4a"},
            @{@"ar": @"🇩🇿 مرحبا بيك في البهجة!",         @"lat": @"Marhba bik fi El Bahdja 16!",       @"file": @"human/voice_marhba.m4a"},
            @{@"ar": @"🏃 أهرب أطاهر أهرب!",              @"lat": @"Ahrab a Tahar ahrab!",              @"file": @"human/voice_ahrab.m4a"},
            @{@"ar": @"🚗 يا سامير يهديك ربي!",           @"lat": @"Ya Samir yahdik Rabbi!",            @"file": @"human/voice_samir.m4a"},
            @{@"ar": @"😱 ياهااااه!",                      @"lat": @"Yahaaaah!",                         @"file": @"human/voice_yahah.m4a"},
            @{@"ar": @"🤨 شاكدير شاكدير؟",                @"lat": @"Chakedir chakedir?",                @"file": @"human/voice_chakedir.m4a"},
            @{@"ar": @"🚪 اخرج اخرج!",                    @"lat": @"Okhroj okhroj!",                    @"file": @"human/voice_okhroj.m4a"},
            @{@"ar": @"⚡ قيو 9iw!",                       @"lat": @"9iw! Algiers classic!",             @"file": @"human/voice_qiw.m4a"},
            @{@"ar": @"👟 ستينقو الريبوك!",               @"lat": @"Stingo el Reebok!",                 @"file": @"human/voice_reebok.m4a"},
            @{@"ar": @"🤷 هذا مالو هذا؟",                 @"lat": @"Hada malou hada?",                  @"file": @"human/voice_malo.m4a"},
            @{@"ar": @"📱 تا شكون دخلني لهاد لقروب؟",     @"lat": @"Chkoune dakhalni l had el group?",  @"file": @"human/voice_group.m4a"},
            @{@"ar": @"🤲 لا إله إلا الله!",              @"lat": @"La ilaha illa Allah!",              @"file": @"human/voice_lailaha.m4a"},
            @{@"ar": @"🔥 الضربة المغمسة في الزيت!",      @"lat": @"Ed-darba el mghamsa fi ez-zit!",    @"file": @"human/voice_darba.m4a"},
            @{@"ar": @"💥 أياياي!",                        @"lat": @"Ayayay!",                           @"file": @"human/voice_ayayay.m4a"},
            @{@"ar": @"📚 علاش ماقريتيش؟",                @"lat": @"Alach ma qritich?",                 @"file": @"human/voice_maqritich.m4a"},
            @{@"ar": @"🤥 Arrête mentir!",                 @"lat": @"Arrete mentir ya kho!",             @"file": @"human/voice_mentir.m4a"},
            @{@"ar": @"🎮 العب لي بيه!",                  @"lat": @"L3ab li bih!",                      @"file": @"human/voice_l3ab.m4a"},
            @{@"ar": @"🚬 500 Cigarettes!",                @"lat": @"500 cigarettes!",                   @"file": @"human/voice_cigs.m4a"},
            @{@"ar": @"🏎️ سامير كسّرت الطوموبيل!",         @"lat": @"Samir you're breaking the car!",    @"file": @"human/voice_samir_car.m4a"},
            @{@"ar": @"🎤 ديدين!",                         @"lat": @"Didine Canon 16!",                  @"file": @"human/voice_didine.m4a"},
        ];

        [self scanInventory];
    }
    return self;
}

- (NSString *)resolveAudioPath:(NSString *)relPath {
    if (!relPath || relPath.length == 0) return nil;
    NSString *clean = [relPath hasPrefix:@"audio/"] ? [relPath substringFromIndex:6] : relPath;
    NSFileManager *fm = [NSFileManager defaultManager];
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

- (void)scanInventory {
    NSFileManager *fm = [NSFileManager defaultManager];
    NSString *hDir = [_audioDir stringByAppendingPathComponent:@"human"];
    NSArray *hFiles = [[fm contentsOfDirectoryAtPath:hDir error:nil] sortedArrayUsingSelector:@selector(compare:)];
    for (NSString *fn in hFiles) {
        if ([fn hasPrefix:@"voice_"] && ([fn hasSuffix:@".m4a"] || [fn hasSuffix:@".mp3"] || [fn hasSuffix:@".wav"])) {
            [_allVoiceFiles addObject:[@"human/" stringByAppendingString:fn]];
        }
    }

    // Chaabi Café playlist (from chaabi_playlist.json, fallback scan chaabi_*.m4a)
    NSMutableArray<NSDictionary *> *out = [NSMutableArray array];
    NSData *d = [NSData dataWithContentsOfFile:[hDir stringByAppendingPathComponent:@"chaabi_playlist.json"]];
    if (d) {
        id obj = [NSJSONSerialization JSONObjectWithData:d options:0 error:nil];
        NSArray *arr = [obj isKindOfClass:[NSArray class]] ? obj
                     : ([obj isKindOfClass:[NSDictionary class]] ? obj[@"tracks"] : nil);
        for (NSDictionary *t in arr) {
            if (![t isKindOfClass:[NSDictionary class]]) continue;
            NSString *f = t[@"file"];
            if (![f isKindOfClass:[NSString class]]) continue;
            NSString *rel = [f hasPrefix:@"human/"] ? f : [@"human/" stringByAppendingString:f];
            if ([self resolveAudioPath:rel]) {
                NSString *tAr = [t[@"titleAr"] isKindOfClass:[NSString class]] ? t[@"titleAr"]
                              : ([t[@"title"] isKindOfClass:[NSString class]] ? t[@"title"] : @"شعبي عاصمي أصيل");
                NSString *aAr = [t[@"artistAr"] isKindOfClass:[NSString class]] ? t[@"artistAr"] : @"التراث الشعبي الجزائري";
                [out addObject:@{@"file": rel, @"title": tAr, @"artist": aAr}];
            }
        }
    }
    if (out.count == 0) {
        NSArray<NSString *> *defTitles = @[
            @"سلّي همومك", @"نيران شاعلة في كناني", @"راني بالأفراح",
            @"هاجو الأفكار", @"حوزي جزائري أصيل", @"استخبار مزموم", @"ليلة الأنس في البهجة"
        ];
        NSInteger ti = 0;
        for (NSString *fn in hFiles) {
            if ([fn hasPrefix:@"chaabi_"] && ([fn hasSuffix:@".m4a"] || [fn hasSuffix:@".mp3"] || [fn hasSuffix:@".wav"])) {
                NSString *title = (ti < (NSInteger)defTitles.count) ? defTitles[ti] : [fn stringByDeletingPathExtension];
                [out addObject:@{@"file": [@"human/" stringByAppendingString:fn], @"title": title, @"artist": @"التراث الشعبي الجزائري · CC0"}];
                ++ti;
            }
        }
    }
    _chaabiList = out;
    NSLog(@"[AlgerHomti][Audio] voices=%lu chaabi=%lu adhan=%@ missions=%ld hanout=%ld",
          (unsigned long)_allVoiceFiles.count,
          (unsigned long)_chaabiList.count,
          [self resolveAudioPath:@"human/adhan_algiers.m4a"] ? @"YES" : @"NO",
          (long)[self bundledMissionVoiceCount],
          (long)[self bundledHanoutVoiceCount]);
}

- (NSInteger)bundledVoiceCount { return (NSInteger)_allVoiceFiles.count; }

- (NSInteger)bundledMissionVoiceCount {
    NSArray *arr = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:[_audioDir stringByAppendingPathComponent:@"missions"] error:nil];
    NSInteger c = 0;
    for (NSString *f in arr) if ([f hasPrefix:@"m"] && ([f hasSuffix:@".m4a"] || [f hasSuffix:@".wav"])) ++c;
    return c;
}

- (NSInteger)bundledHanoutVoiceCount {
    NSArray *arr = [[NSFileManager defaultManager] contentsOfDirectoryAtPath:[_audioDir stringByAppendingPathComponent:@"hanout"] error:nil];
    NSInteger c = 0;
    for (NSString *f in arr) if ([f hasSuffix:@".m4a"] || [f hasSuffix:@".wav"]) ++c;
    return c;
}

- (NSArray<NSDictionary *> *)memeCatalog { return _memeList; }

- (void)emitSub:(NSString *)ar lat:(NSString *)lat meme:(BOOL)isMeme dur:(NSTimeInterval)dur {
    if (!self.onSubtitle || !ar || ar.length == 0) return;
    void (^cb)(NSString *, NSString *, BOOL, NSTimeInterval) = self.onSubtitle;
    dispatch_async(dispatch_get_main_queue(), ^{ cb(ar, lat ?: @"", isMeme, dur); });
}

- (void)emitHanout:(NSString *)speaker text:(NSString *)textAr {
    if (!self.onHanoutVoice) return;
    void (^cb)(NSString *, NSString *) = self.onHanoutVoice;
    dispatch_async(dispatch_get_main_queue(), ^{ cb(speaker, textAr); });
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
    if (_muted || _paused) return;
    if (_adhanPlayer.isPlaying) vol *= 0.16f;
    NSString *path = [self resolveAudioPath:relName];
    if (!path && fallbackRel) path = [self resolveAudioPath:fallbackRel];
    if (!path) return;
    NSData *data = [self loadCached:path];
    if (!data) return;

    for (NSInteger i = (NSInteger)_activeSfx.count - 1; i >= 0; --i) {
        if (!_activeSfx[i].isPlaying) [_activeSfx removeObjectAtIndex:i];
    }
    if (_activeSfx.count >= 14) {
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

- (BOOL)playVoiceFile:(NSString *)relPath volume:(float)vol {
    if (_muted || _paused || _adhanPlayer.isPlaying) return NO;
    NSString *path = [self resolveAudioPath:relPath];
    if (!path) return NO;
    [_voicePlayer stop];
    _voicePlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:path] error:nil];
    if (_voicePlayer) {
        _voicePlayer.volume = vol;
        [_voicePlayer play];
        return YES;
    }
    return NO;
}

- (void)playPreferredVoice:(NSArray<NSString *> *)cands ar:(NSString *)ar lat:(NSString *)lat meme:(BOOL)isMeme cooldown:(NSTimeInterval)cd {
    const NSTimeInterval now = [NSDate timeIntervalSinceReferenceDate];
    if (!isMeme && (now - _lastVoiceTime) < cd) return;
    _lastVoiceTime = now;
    if (_adhanPlayer.isPlaying) return;

    BOOL played = NO;
    for (NSString *c in cands) {
        if ([self playVoiceFile:c volume:0.95f]) { played = YES; break; }
    }
    if (!played && _allVoiceFiles.count > 0) {
        NSUInteger ri = arc4random_uniform((uint32_t)_allVoiceFiles.count);
        played = [self playVoiceFile:_allVoiceFiles[ri] volume:0.92f];
    }
    if (!played) {
        [self playSfx:(isMeme ? @"meme_stinger_dz.wav" : @"voice_stinger_dz.wav") fallback:nil volume:0.65f];
    }
    [self emitSub:ar lat:lat meme:isMeme dur:(isMeme ? 3.4 : 3.0)];
}

- (void)playMemeAtIndex:(NSInteger)index {
    if (index < 0 || index >= (NSInteger)_memeList.count) return;
    NSDictionary *m = _memeList[index];
    [self playPreferredVoice:@[m[@"file"]] ar:m[@"ar"] lat:m[@"lat"] meme:YES cooldown:0.0];
}

- (void)playRandomMeme {
    if (_memeList.count == 0) return;
    [self playMemeAtIndex:(NSInteger)arc4random_uniform((uint32_t)_memeList.count)];
}

- (void)playMissionVoice:(int)missionId isDone:(BOOL)isDone {
    NSString *rel = [NSString stringWithFormat:@"missions/m%02d_%@.m4a", missionId + 1, isDone ? @"done" : @"meet"];
    if (![self resolveAudioPath:rel]) {
        rel = [NSString stringWithFormat:@"missions/m%02d_%@.m4a", missionId, isDone ? @"done" : @"meet"];
    }
    [self playVoiceFile:rel volume:0.96f];
}

- (void)startIntroTheme {
    if (_introPlayer) {
        if (!_introPlayer.isPlaying && !_muted && !_paused) [_introPlayer play];
        return;
    }
    NSString *p = [self resolveAudioPath:@"intro_theme.m4a"];
    if (!p) return;
    _introPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_introPlayer) {
        _introPlayer.numberOfLoops = -1;
        _introPlayer.volume = 0.42f;
        if (!_muted && !_paused) [_introPlayer play];
    }
}

- (void)stopIntroTheme {
    [_introPlayer stop];
    _introPlayer = nil;
}

- (void)startAmbient {
    if (_ambientPlayer) {
        if (!_ambientPlayer.isPlaying && !_muted && !_paused) [_ambientPlayer play];
        return;
    }
    // Exact filename from fetch_real_human_audio.py: amb_city_real.ogg -> amb_city_real.m4a!
    NSString *p = [self resolveAudioPath:@"human/amb_city_real.m4a"];
    if (!p) p = [self resolveAudioPath:@"amb_algiers_city.wav"];
    if (!p) return;
    _ambientPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_ambientPlayer) {
        _ambientPlayer.numberOfLoops = -1;
        _ambientPlayer.volume = 0.22f;
        if (!_muted && !_paused) [_ambientPlayer play];
    }
}

- (void)updateEngineMode:(int)vehMode vehIdx:(int)vehIdx speedKmh:(float)speedKmh rpm:(float)rpm
              tireSqueal:(float)tireSqueal cafeProx:(float)cafeProx {
    _lastCafeProx = cafeProx;
    if (_muted || _paused) return;

    int wantedKind = -1;
    if (vehMode == 1) wantedKind = 0; // TMAX / moto
    else if (vehMode == 2) wantedKind = (vehIdx == 1 || vehIdx == 3 || vehIdx == 5 || vehIdx == 7) ? 2 : 1;

    if (wantedKind != _engineKindLoaded) {
        [_enginePlayer stop];
        _enginePlayer = nil;
        _engineKindLoaded = wantedKind;
        if (wantedKind >= 0) {
            NSString *ef = (wantedKind == 0) ? @"sfx_tmax_idle.wav"
                         : ((wantedKind == 2) ? @"sfx_car_gti.wav" : @"sfx_car_sedan.wav");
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
        float sp01 = fminf(1.0f, fmaxf(0.0f, speedKmh / 190.0f));
        float rpm01 = fminf(1.0f, fmaxf(0.0f, (rpm - 850.0f) / 6800.0f));
        float mix = fmaxf(sp01, rpm01);
        _enginePlayer.rate = 0.76f + mix * 1.18f;
        _enginePlayer.volume = _adhanPlayer.isPlaying ? 0.02f : (0.10f + mix * 0.18f);
    }

    // Continuous drift/ABS tire screech loop (prefers real recorded sfx_real/tire_drift_real.wav!)
    if (vehMode != 0 && tireSqueal > 0.12f && !_adhanPlayer.isPlaying) {
        if (!_tirePlayer) {
            NSString *tp = [self resolveAudioPath:@"sfx_real/tire_drift_real.wav"];
            if (!tp) tp = [self resolveAudioPath:@"sfx_tire_screech.wav"];
            if (tp) {
                _tirePlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:tp] error:nil];
                _tirePlayer.numberOfLoops = -1;
            }
        }
        if (_tirePlayer) {
            _tirePlayer.volume = fminf(0.42f, tireSqueal * 0.42f);
            if (!_tirePlayer.isPlaying) [_tirePlayer play];
        }
    } else if (_tirePlayer.isPlaying) {
        [_tirePlayer pause];
    }

    // Authentic Chaabi Café proximity singing (auto-fades in near Grand Chaabi Café!)
    if (!_chaabiManualOn && !_chaabiUserPaused && !_adhanPlayer.isPlaying && _chaabiList.count > 0) {
        if (cafeProx > 0.10f) {
            if (!_chaabiPlayer || !_chaabiPlayer.isPlaying) {
                [self startChaabiAtIndex:_chaabiIdx];
            }
            _chaabiPlayer.volume = fminf(0.50f, cafeProx * 0.50f);
        } else if (_chaabiPlayer.isPlaying) {
            [_chaabiPlayer pause];
        }
    }
}

#pragma mark - Adhan & Chaabi Playlist

- (BOOL)toggleAdhan {
    if (_adhanPlayer && _adhanPlayer.isPlaying) {
        [_adhanPlayer stop];
        _adhanPlayer = nil;
        _ambientPlayer.volume = 0.22f;
        return NO;
    }
    NSString *p = [self resolveAudioPath:@"human/adhan_algiers.m4a"];
    if (!p) {
        [self emitSub:@"⚠️ ملف الأذان غير موجود" lat:@"Adhan asset unavailable" meme:NO dur:2.2];
        return NO;
    }
    [_chaabiPlayer pause];
    [_voicePlayer stop];
    [_tirePlayer pause];
    _ambientPlayer.volume = 0.02f;
    _adhanPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_adhanPlayer) {
        _adhanPlayer.delegate = self;
        _adhanPlayer.volume = _muted ? 0.0f : 0.94f;
        [_adhanPlayer play];
        [self emitSub:@"🕌 الأذان الجزائري الكامل · الله أكبر (تم خفض باقي الأصوات احتراماً)"
                  lat:@"Full Algerian Adhan — Audio Auto-Ducked" meme:NO dur:4.5];
        return YES;
    }
    return NO;
}

- (BOOL)isAdhanPlaying { return _adhanPlayer && _adhanPlayer.isPlaying; }

- (NSInteger)chaabiTrackCount { return (NSInteger)_chaabiList.count; }

- (NSString *)currentChaabiTitle {
    if (_chaabiList.count == 0) return @"مقهى البهجة الشعبي";
    NSInteger idx = ((_chaabiIdx % (NSInteger)_chaabiList.count) + (NSInteger)_chaabiList.count) % (NSInteger)_chaabiList.count;
    return [NSString stringWithFormat:@"%@ (%ld/%ld)", _chaabiList[idx][@"title"], (long)(idx + 1), (long)_chaabiList.count];
}

- (void)startChaabiAtIndex:(NSInteger)index {
    if (_chaabiList.count == 0 || _adhanPlayer.isPlaying || _muted || _paused) return;
    _chaabiIdx = ((index % (NSInteger)_chaabiList.count) + (NSInteger)_chaabiList.count) % (NSInteger)_chaabiList.count;
    NSString *p = [self resolveAudioPath:_chaabiList[_chaabiIdx][@"file"]];
    if (!p) return;
    [_chaabiPlayer stop];
    _chaabiPlayer = [[AVAudioPlayer alloc] initWithContentsOfURL:[NSURL fileURLWithPath:p] error:nil];
    if (_chaabiPlayer) {
        _chaabiPlayer.delegate = self;
        _chaabiPlayer.numberOfLoops = (_chaabiList.count == 1) ? -1 : 0;
        _chaabiPlayer.volume = _chaabiManualOn ? 0.56f : fminf(0.50f, _lastCafeProx * 0.50f);
        [_chaabiPlayer play];
    }
}

- (NSString *)nextChaabiTrack {
    if (_chaabiList.count == 0) return @"لا توجد مقاطع شعبي";
    [_adhanPlayer stop];
    _chaabiUserPaused = NO;
    _chaabiManualOn = YES;
    [self startChaabiAtIndex:_chaabiIdx + 1];
    return [self currentChaabiTitle];
}

- (NSString *)prevChaabiTrack {
    if (_chaabiList.count == 0) return @"لا توجد مقاطع شعبي";
    [_adhanPlayer stop];
    _chaabiUserPaused = NO;
    _chaabiManualOn = YES;
    [self startChaabiAtIndex:_chaabiIdx - 1];
    return [self currentChaabiTitle];
}

- (BOOL)toggleChaabiPlayPause {
    if (_chaabiList.count == 0) return NO;
    if (_chaabiPlayer && _chaabiPlayer.isPlaying) {
        [_chaabiPlayer pause];
        _chaabiUserPaused = YES;
        return NO;
    }
    [_adhanPlayer stop];
    _chaabiUserPaused = NO;
    _chaabiManualOn = YES;
    if (_chaabiPlayer) [_chaabiPlayer play];
    else [self startChaabiAtIndex:_chaabiIdx];
    return YES;
}

- (void)stopChaabi {
    _chaabiManualOn = NO;
    _chaabiUserPaused = YES;
    [_chaabiPlayer stop];
    _chaabiPlayer = nil;
}

- (BOOL)isChaabiPlaying { return _chaabiPlayer && _chaabiPlayer.isPlaying; }

- (void)audioPlayerDidFinishPlaying:(AVAudioPlayer *)player successfully:(BOOL)flag {
    (void)flag;
    if (player == _adhanPlayer) {
        _adhanPlayer = nil;
        _ambientPlayer.volume = 0.22f;
    } else if (player == _chaabiPlayer && !_chaabiUserPaused && !_adhanPlayer.isPlaying) {
        if (_chaabiManualOn || _lastCafeProx > 0.10f) {
            [self startChaabiAtIndex:_chaabiIdx + 1];
        }
    }
}

#pragma mark - Mute / Pause

- (BOOL)toggleMute {
    _muted = !_muted;
    if (_muted) {
        [_introPlayer pause];
        [_ambientPlayer pause];
        [_enginePlayer pause];
        [_tirePlayer pause];
        [_chaabiPlayer pause];
        [_voicePlayer stop];
        if (_adhanPlayer) _adhanPlayer.volume = 0.0f;
        for (AVAudioPlayer *p in _activeSfx) [p stop];
    } else if (!_paused) {
        [_introPlayer play];
        [_ambientPlayer play];
        [_enginePlayer play];
        if (_adhanPlayer) _adhanPlayer.volume = 0.94f;
        if (_chaabiManualOn && !_chaabiUserPaused) [_chaabiPlayer play];
    }
    return _muted;
}

- (void)setPaused:(BOOL)paused {
    _paused = paused;
    if (paused) {
        [_introPlayer pause];
        [_ambientPlayer pause];
        [_enginePlayer pause];
        [_tirePlayer pause];
        [_chaabiPlayer pause];
        [_voicePlayer pause];
        [_adhanPlayer pause];
        for (AVAudioPlayer *p in _activeSfx) [p pause];
    } else if (!_muted) {
        [_introPlayer play];
        [_ambientPlayer play];
        [_enginePlayer play];
        if (_adhanPlayer) [_adhanPlayer play];
        if (_chaabiManualOn && !_chaabiUserPaused) [_chaabiPlayer play];
    }
}

- (void)stopAll {
    [_introPlayer stop];   _introPlayer = nil;
    [_ambientPlayer stop]; _ambientPlayer = nil;
    [_enginePlayer stop];  _enginePlayer = nil;
    [_tirePlayer stop];    _tirePlayer = nil;
    [_adhanPlayer stop];   _adhanPlayer = nil;
    [_chaabiPlayer stop];  _chaabiPlayer = nil;
    [_voicePlayer stop];   _voicePlayer = nil;
    for (AVAudioPlayer *p in _activeSfx) [p stop];
    [_activeSfx removeAllObjects];
}

#pragma mark - Native AudioEventCode Dispatcher (100% Android Parity!)

- (void)handleAudioEvent:(int)code {
    switch (code) {
        // Real recorded SFX preferred over C++ WAV foley (exact AlgiersAudioManager.java mapping!)
        case 1:   [self playSfx:@"sfx_lighter_flick.wav"          fallback:nil                    volume:0.65f]; break;
        case 2:   [self playSfx:@"sfx_smoke_inhale.wav"           fallback:nil                    volume:0.55f]; break;
        case 3:   [self playSfx:@"sfx_smoke_exhale.wav"           fallback:nil                    volume:0.55f]; break;
        case 4:   [self playSfx:@"sfx_krondari_ratchet.wav"       fallback:nil                    volume:0.72f]; break;
        case 5:   [self playSfx:@"sfx_krondari_slash.wav"         fallback:nil                    volume:0.80f]; break;
        case 6:   [self playSfx:@"sfx_real/pistol_shot_real.wav"  fallback:@"sfx_pistol_shot.wav" volume:0.90f]; break;
        case 7:   [self playSfx:@"sfx_pistol_reload.wav"          fallback:nil                    volume:0.74f]; break;
        case 8:   [self playSfx:@"sfx_casing_clink.wav"           fallback:nil                    volume:0.46f]; break;
        case 9:   [self playSfx:@"sfx_real/horn_dz_real.wav"      fallback:@"sfx_horn_dz.wav"     volume:0.80f]; break;
        case 10:  [self playSfx:@"sfx_tmax_beep.wav"              fallback:nil                    volume:0.70f]; break;
        case 11:  [self playSfx:@"sfx_real/tire_drift_real.wav"   fallback:@"sfx_tire_screech.wav" volume:0.78f]; break;
        case 12:  [self playSfx:@"sfx_real/horn_dz_real.wav"      fallback:@"sfx_horn_dz.wav"     volume:0.44f]; break;

        // ALL contextual real human Algerian voice lines (100..122)!
        case 100: [self playPreferredVoice:@[@"human/voice_greet.m4a", @"human/voice_marhba.m4a", @"human/voice_salam.m4a"]
                                        ar:@"السلام عليكم! مرحبا بيك في البهجة 16 · الجزائر العاصمة"
                                       lat:@"Salam alikoum! Marhba bik fi El Bahdja 16!" meme:NO cooldown:3.0]; break;
        case 101: [self playPreferredVoice:@[@"human/voice_marhba.m4a", @"human/voice_yahah.m4a"]
                                        ar:@"مرحبا بيك في رياض الفتح ومقام الشهيد!"
                                       lat:@"Marhba bik fi Riadh El Feth & Maqam Echahid!" meme:NO cooldown:6.0]; break;
        case 102: [self playPreferredVoice:@[@"human/voice_lailaha.m4a", @"human/voice_salam.m4a"]
                                        ar:@"لا إله إلا الله — مسجد البهجة والأذان الجزائري"
                                       lat:@"La ilaha illa Allah — Algiers Mosque" meme:NO cooldown:6.0]; break;
        case 103: [self playPreferredVoice:@[@"human/voice_yahah.m4a", @"human/voice_marhba.m4a"]
                                        ar:@"ياهاه! مرحبا بيك في القصبة العتيقة وجامع كتشاوة"
                                       lat:@"Yahah! Historic Casbah & Ketchaoua!" meme:NO cooldown:6.0]; break;
        case 104: [self playPreferredVoice:@[@"human/voice_salam.m4a", @"human/voice_greet.m4a"]
                                        ar:@"سلام عليكم! مقهى البهجة الشعبي في بلوزداد"
                                       lat:@"Salam! Cafe El Bahdja in Belcourt" meme:NO cooldown:6.0]; break;
        case 105: [self playPreferredVoice:@[@"human/voice_l3ab.m4a", @"human/voice_reebok.m4a", @"human/voice_didine.m4a"]
                                        ar:@"العب لي بيه! TMAX 560 جاهز للطريق"
                                       lat:@"L3ab li bih! Yamaha TMAX 560 ready!" meme:NO cooldown:4.0]; break;
        case 106: [self playPreferredVoice:@[@"human/voice_ahrab.m4a", @"human/voice_yahah.m4a", @"human/voice_qiw.m4a"]
                                        ar:@"أهرب أطاهر! كابراج نقي بالـ TMAX!"
                                       lat:@"Ahrab a Tahar! Clean TMAX wheelie!" meme:NO cooldown:4.0]; break;
        case 107: [self playPreferredVoice:@[@"human/voice_qiw.m4a", @"human/voice_ahrab.m4a"]
                                        ar:@"قيو 9iw! السرعة القصوى في شوارع العاصمة!"
                                       lat:@"9iw! Full throttle on Algiers boulevard!" meme:NO cooldown:5.0]; break;
        case 108: [self playPreferredVoice:@[@"human/voice_reebok.m4a", @"human/voice_l3ab.m4a"]
                                        ar:@"ستينقو! ركبت في السيارة · لوحة ولاية 16"
                                       lat:@"Stingo! Driving Wilaya 16 Algiers car!" meme:NO cooldown:4.0]; break;
        case 109: [self playPreferredVoice:@[@"human/voice_samir.m4a", @"human/voice_samir_car.m4a", @"human/voice_ayayay.m4a"]
                                        ar:@"يا سامير يهديك ربي! ضربت الحاجز!"
                                       lat:@"Ya Samir yahdik Rabbi!" meme:NO cooldown:4.0]; break;
        case 110: [self playPreferredVoice:@[@"human/voice_cigs.m4a", @"human/voice_yahah.m4a"]
                                        ar:@"500 Cigarettes — شعلت قارو، دخان 3D حيّ!"
                                       lat:@"500 Cigarettes!" meme:NO cooldown:4.0]; break;
        case 111: [self playPreferredVoice:@[@"human/voice_yahah.m4a", @"human/voice_lailaha.m4a"]
                                        ar:@"تريّح في البهجة مع نسمة البحر..."
                                       lat:@"Relaxing with Algiers Bay breeze..." meme:NO cooldown:5.0]; break;
        case 112: [self playPreferredVoice:@[@"human/voice_darba.m4a", @"human/voice_chakedir.m4a"]
                                        ar:@"الضربة المغمسة في الزيت! كرونداري مفتوح"
                                       lat:@"Krondari folder locked open!" meme:NO cooldown:4.0]; break;
        case 113: [self playPreferredVoice:@[@"human/voice_chakedir.m4a", @"human/voice_okhroj.m4a"]
                                        ar:@"شاكدير شاكدير! مسدس 9mm جاهز"
                                       lat:@"Chakedir! 9mm ready!" meme:NO cooldown:4.0]; break;
        case 114: [self playPreferredVoice:@[@"human/voice_okhroj.m4a", @"human/voice_l3ab.m4a"]
                                        ar:@"اخرج اخرج! إعادة التعمير 15/15"
                                       lat:@"Okhroj! Magazine reloaded!" meme:NO cooldown:4.0]; break;
        case 115: [self playPreferredVoice:@[@"human/voice_malo.m4a", @"human/voice_samir.m4a"]
                                        ar:@"هذا مالو هذا؟ افتح الطريق خو!"
                                       lat:@"Hada malou hada?" meme:NO cooldown:3.5]; break;
        case 116: [self playPreferredVoice:@[@"human/voice_greet.m4a", @"human/voice_salam.m4a", @"human/voice_marhba.m4a"]
                                        ar:@"السلام عليكم خو! واش راك لباس؟"
                                       lat:@"Salam alikoum kho! Wach rak labas?" meme:NO cooldown:2.0]; break;
        case 117: [self playPreferredVoice:@[@"human/voice_marhba.m4a", @"human/voice_lailaha.m4a"]
                                        ar:@"مرحبا بيك في حديقة التجارب بالحامة وخليج الجزائر!"
                                       lat:@"Welcome to Jardin d'Essai El Hamma!" meme:NO cooldown:6.0]; break;
        case 118: [self playRandomMeme]; break;
        case 119: [self playPreferredVoice:@[@"human/voice_ahrab.m4a", @"human/voice_okhroj.m4a"]
                                        ar:@"🚔 أهرب أطاهر! الشرطة DGSN 1548 تلاحقك!"
                                       lat:@"DGSN Police Alert!" meme:NO cooldown:4.0]; break;
        case 120: [self playPreferredVoice:@[@"human/voice_ayayay.m4a", @"human/voice_maqritich.m4a"]
                                        ar:@"🚔 أياياي! تم توقيفك من طرف الأمن الوطني!"
                                       lat:@"BUSTED by DGSN!" meme:NO cooldown:2.0]; break;
        case 121: [self playPreferredVoice:@[@"human/voice_qiw.m4a", @"human/voice_reebok.m4a"]
                                        ar:@"🔥 قيو! هربت من مطاردة الشرطة بنجاح!"
                                       lat:@"ESCAPED DGSN chase!" meme:NO cooldown:2.0]; break;
        case 122: [self playPreferredVoice:@[@"human/voice_ahrab.m4a", @"human/voice_ayayay.m4a"]
                                        ar:@"😱 ياهاه! الناس يجرون بعيداً!"
                                       lat:@"Panic on the street!" meme:NO cooldown:5.5]; break;

        // Tactical hit / kill & physical street SFX
        case 123: [self playSfx:@"sfx_casing_clink.wav"      fallback:nil volume:0.75f]; break;
        case 124: [self playSfx:@"sfx_cash_register.wav"     fallback:nil volume:0.78f]; break;
        case 125: [self playSfx:@"sfx_shop_bell.wav"         fallback:nil volume:0.70f]; break;
        case 126: [self playSfx:@"sfx_cash_register.wav"     fallback:nil volume:0.70f]; break;
        case 127: [self playSfx:@"sfx_soda_open.wav"         fallback:nil volume:0.70f]; break;
        case 128: [self playSfx:@"sfx_food_crunch.wav"       fallback:nil volume:0.70f]; break;
        case 129: [self playSfx:@"sfx_dodane_thump.wav"      fallback:nil volume:0.62f]; break;
        case 130: [self playSfx:@"sfx_scooter_rev.wav"       fallback:nil volume:0.72f]; break;
        case 131: [self playSfx:@"sfx_flag_flap.wav"         fallback:nil volume:0.35f]; break;
        case 132: [self playSfx:@"sfx_footstep_concrete.wav" fallback:nil volume:0.30f]; break;
        case 133: [self playSfx:@"sfx_weapon_equip.wav"      fallback:nil volume:0.65f]; break;
        case 134: [self playSfx:@"sfx_car_door_slam.wav"     fallback:nil volume:0.80f]; break;

        // 12 Offline Neural Arabic/Darija voices for حانوت عمي عمر!
        case 136:
            [self playVoiceFile:@"hanout/hanout_greet_lama.m4a" volume:0.95f];
            [self emitHanout:@"لاما · LAMA" text:@"السلام عليكم عمي عمر! واش راك خويا، كاين السليكتو والقرنطيطة؟"];
            break;
        case 137:
            [self playVoiceFile:@"hanout/hanout_greet_omar.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"وعليكم السلام وليدي لاما! مرحبا بيك في الحانوت، كلش راهو طازج اليوم!"];
            break;
        case 138:
            [self playVoiceFile:@"hanout/hanout_buy_drink.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"بصحتك الشراب البارد! من الفريجيدار مباشرة يا لاما!"];
            break;
        case 139:
            [self playVoiceFile:@"hanout/hanout_buy_food.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"تفضل سخونة بالكمون والهريسة! بصحتك يا بطل الحومة!"];
            break;
        case 140:
            [self playVoiceFile:@"hanout/hanout_buy_snack.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"اختيار هايل! منتوج بلادنا أصلي، بصحتك!"];
            break;
        case 141:
            [self playVoiceFile:@"hanout/hanout_buy_cig.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"تفضل باكي ريم 16... غير نقص شوية من الدخان وليدي!"];
            break;
        case 142:
            [self playVoiceFile:@"hanout/hanout_no_money.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"ماعليش وليدي ما عندكش صرف كافي، روح دير مهمة وارجع!"];
            break;
        case 143:
            [self playVoiceFile:@"hanout/hanout_bye_omar.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"ربي يحفظك لاما! تهلا في روحك وارواح وقت ما حبيت!"];
            break;
        case 144:
            [self playVoiceFile:@"hanout/hanout_thanks_lama.m4a" volume:0.95f];
            [self emitHanout:@"لاما · LAMA" text:@"صحيت بزاف عمي عمر! ربي يباركلك في الرزق!"];
            break;
        case 145:
            [self playVoiceFile:@"hanout/hanout_buy_cafe.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"تفضل كاس أتاي وقهوة البهجة بالنعناع، يطلعلك المورال!"];
            break;
        case 146:
            [self playVoiceFile:@"hanout/hanout_greet_omar_2.m4a" volume:0.95f];
            [self emitHanout:@"عمي عمر · AMMI OMAR" text:@"أهلا بالزعامة! واش تحب نعمرلك الصاشي اليوم؟"];
            break;
        default: break;
    }
}

@end
