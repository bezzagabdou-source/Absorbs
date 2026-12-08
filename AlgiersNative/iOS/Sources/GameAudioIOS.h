#import <Foundation/Foundation.h>

@interface GameAudioIOS : NSObject
- (instancetype)initWithAssetsRoot:(NSString *)assetsRoot;
- (void)startAmbient;
- (void)stopAll;
- (void)setPaused:(BOOL)paused;
- (void)handleAudioEvent:(int)eventCode;
@end
