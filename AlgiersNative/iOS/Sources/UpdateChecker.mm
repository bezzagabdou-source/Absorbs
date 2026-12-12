#import "UpdateChecker.h"
#import <UIKit/UIKit.h>

static NSString * const kReleasesLatestURL   = @"https://api.github.com/repos/bezzagabdou-source/Absorbs/releases/latest";
static NSString * const kReleasePageURL      = @"https://github.com/bezzagabdou-source/Absorbs/releases/latest";
static NSString * const kRemindDefaultsKey   = @"elbahdja_update_last_prompt_ts";
static const NSTimeInterval kRemindCooldown  = 4.0 * 60.0 * 60.0; // re-nag at most every 4 h of launches

@implementation AlgerHomtiUpdateChecker

+ (NSArray<NSNumber *> *)versionComponents:(NSString *)version {
    if (!version) return @[@0, @0, @0];
    NSString *clean = [[version stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]]
        stringByReplacingOccurrencesOfString:@"v" withString:@""];
    NSMutableArray<NSNumber *> *out = [NSMutableArray arrayWithCapacity:3];
    for (NSString *part in [clean componentsSeparatedByString:@"."]) {
        NSScanner *sc = [NSScanner scannerWithString:part];
        NSInteger num = 0;
        if ([sc scanInteger:&num]) [out addObject:@(num)];
        else break;
        if (out.count >= 3) break;
    }
    while (out.count < 3) [out addObject:@0];
    return out;
}

+ (NSComparisonResult)compareVersion:(NSString *)a toVersion:(NSString *)b {
    NSArray<NSNumber *> *ca = [self versionComponents:a];
    NSArray<NSNumber *> *cb = [self versionComponents:b];
    for (NSUInteger i = 0; i < 3; i++) {
        if (ca[i].integerValue > cb[i].integerValue) return NSOrderedDescending;
        if (ca[i].integerValue < cb[i].integerValue) return NSOrderedAscending;
    }
    return NSOrderedSame;
}

+ (void)checkAndPromptIfNeededWithViewController:(UIViewController *)vc {
    NSString *localVer = [[NSBundle mainBundle] objectForInfoDictionaryKey:@"CFBundleShortVersionString"] ?: @"0.0.0";
    NSTimeInterval lastPrompt = [[NSUserDefaults standardUserDefaults] doubleForKey:kRemindDefaultsKey];
    NSTimeInterval now = [NSDate timeIntervalSinceReferenceDate];
    if (lastPrompt > 0 && (now - lastPrompt) < kRemindCooldown) return;

    NSMutableURLRequest *req = [NSMutableURLRequest requestWithURL:[NSURL URLWithString:kReleasesLatestURL]];
    req.HTTPMethod = @"GET";
    req.timeoutInterval = 4.0;
    req.cachePolicy = NSURLRequestReloadIgnoringLocalCacheData;
    [req setValue:@"application/vnd.github+json" forHTTPHeaderField:@"Accept"];
    [req setValue:@"AlgerHomti-iOS/24.2.0" forHTTPHeaderField:@"User-Agent"];

    NSURLSessionDataTask *task = [[NSURLSession sharedSession] dataTaskWithRequest:req completionHandler:^(NSData *data, NSURLResponse *resp, NSError *error) {
        if (error || !data) return; // offline → silent, zero risk to game boot
        NSHTTPURLResponse *http = (NSHTTPURLResponse *)resp;
        if (http.statusCode != 200) return;
        NSDictionary *json = [NSJSONSerialization JSONObjectWithData:data options:0 error:nil];
        if (![json isKindOfClass:[NSDictionary class]]) return;
        NSString *tag = json[@"tag_name"];                    // e.g. "elbahdja-v24.2.0"
        NSString *remoteVer = [[tag stringByReplacingOccurrencesOfString:@"elbahdja-" withString:@""]
            stringByTrimmingCharactersInSet:[NSCharacterSet whitespaceAndNewlineCharacterSet]];
        if (remoteVer.length == 0) return;
        if ([self compareVersion:remoteVer toVersion:localVer] != NSOrderedDescending) return;

        NSString *notes = @"";
        NSString *body = json[@"body"];
        if ([body isKindOfClass:[NSString class]]) {
            NSString *flat = [body stringByReplacingOccurrencesOfString:@"\n\n" withString:@"\n"];
            if (flat.length > 200) flat = [[flat substringToIndex:200] stringByAppendingString:@"…"];
            notes = flat;
        }
        NSString *htmlURL = [json[@"html_url"] isKindOfClass:[NSString class]] ? json[@"html_url"] : kReleasePageURL;

        dispatch_async(dispatch_get_main_queue(), ^{
            UIViewController *host = vc;
            while (host.presentedViewController) host = host.presentedViewController;
            if (!host.viewIfLoaded || !host.view.window) return;

            [[NSUserDefaults standardUserDefaults] setDouble:now forKey:kRemindDefaultsKey];
            UIAlertController *alert = [UIAlertController
                alertControllerWithTitle:@"تحديث جديد متوفر 🔥"
                                  message:[NSString stringWithFormat:
                    @"النسخة %@ أصبحت متوفرة على GitHub (أنت على v%@).\n%@\nاضغط تحديث الآن لتحميلها — تتضمن أحدث إصلاح للإغلاق وأفضل جرافيك.",
                    remoteVer, localVer, notes]
                           preferredStyle:UIAlertControllerStyleAlert];
            [alert addAction:[UIAlertAction actionWithTitle:@"تحديث الآن" style:UIAlertActionStyleDefault handler:^(__unused UIAlertAction *a) {
                NSURL *url = [NSURL URLWithString:htmlURL] ?: [NSURL URLWithString:kReleasePageURL];
                [[UIApplication sharedApplication] openURL:url options:@{} completionHandler:nil];
            }]];
            [alert addAction:[UIAlertAction actionWithTitle:@"لاحقاً" style:UIAlertActionStyleCancel handler:nil]];
            [host presentViewController:alert animated:YES completion:nil];
        });
    }];
    [task resume];
}

@end
