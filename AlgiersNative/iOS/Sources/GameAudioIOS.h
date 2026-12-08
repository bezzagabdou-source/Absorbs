#import <Foundation/Foundation.h>

@interface GameAudioIOS : NSObject
- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot;
- (void)startAmbient;
- (void)stopAll;
- (void)setPaused:(BOOL)paused;
- (void)handleAudioEvent:(int)eventCode;
- (void)updateEngineMode:(int)vehMode speedKmh:(float)speedKmh rpm:(float)rpm cafeProx:(float)cafeProx;
- (void)playMissionVoice:(int)missionId isDone:(BOOL)isDone;
- (BOOL)toggleAdhan;
- (BOOL)isAdhanPlaying;
- (NSString *)nextChaabiTrack;
- (void)stopChaabi;
- (BOOL)isChaabiPlaying;
- (NSArray<NSDictionary *> *)humanVoiceClips;
- (void)playRelativeAudio:(NSString *)relPath volume:(float)vol;
@end
