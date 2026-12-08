#import <Foundation/Foundation.h>

@interface GameAudioIOS : NSObject

@property (nonatomic, copy) void (^onSubtitle)(NSString *arabic, NSString *latin, BOOL isMeme, NSTimeInterval durationSec);
@property (nonatomic, copy) void (^onHanoutVoice)(NSString *speaker, NSString *textAr);
@property (nonatomic, readonly) BOOL muted;

- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot;
- (void)startIntroTheme;
- (void)stopIntroTheme;
- (void)startAmbient;
- (void)stopAll;
- (void)setPaused:(BOOL)paused;
- (BOOL)toggleMute;

- (void)handleAudioEvent:(int)eventCode;
- (void)updateEngineMode:(int)vehMode vehIdx:(int)vehIdx speedKmh:(float)speedKmh rpm:(float)rpm
              tireSqueal:(float)tireSqueal cafeProx:(float)cafeProx;
- (void)playMissionVoice:(int)missionId isDone:(BOOL)isDone;

- (BOOL)toggleAdhan;
- (BOOL)isAdhanPlaying;

- (NSInteger)chaabiTrackCount;
- (NSString *)currentChaabiTitle;
- (NSString *)nextChaabiTrack;
- (NSString *)prevChaabiTrack;
- (BOOL)toggleChaabiPlayPause;
- (void)stopChaabi;
- (BOOL)isChaabiPlaying;

// All 20 curated real human Algerian voice & meme clips matching AlgiersAudioManager.ALGERIAN_MEMES
- (NSArray<NSDictionary *> *)memeCatalog;
- (void)playMemeAtIndex:(NSInteger)index;
- (void)playRandomMeme;

// Extra bundled human voice clips (if any beyond the 20 curated entries)
- (NSInteger)bundledVoiceCount;
- (NSInteger)bundledMissionVoiceCount;
- (NSInteger)bundledHanoutVoiceCount;

@end
