#include "GraphicsConfig.h"
#include <cstdio>
using namespace ElBahdja::Android::GfxConfig;
int main(){
    int bad=0;
    for(int i=0;i<3;i++){
        const auto&p=GetQualityProfile(i);
        printf("tier %d -> %-7s draw=%4.0fm shadow=%4d casc=%d maxTex=%4d aniso=%4.0f shafts=%d polish=%d\n",
               i,p.name,p.drawDistanceM,p.shadowCascadeSize,p.cascadeCount,p.maxGlbTexDim,p.anisoCap,
               (int)p.enableSunShafts,(int)p.enableFilmPolish);
        if(p.shadowCascadeSize>2048||p.maxGlbTexDim>2048) bad++;
    }
    // monotonic: higher tier must never be cheaper
    if(GetQualityProfile(0).drawDistanceM>=GetQualityProfile(1).drawDistanceM) {puts("FAIL draw dist not monotonic");bad++;}
    if(GetQualityProfile(1).drawDistanceM>=GetQualityProfile(2).drawDistanceM) {puts("FAIL draw dist not monotonic hi");bad++;}
    if(GetQualityProfile(0).shadowCascadeSize>=GetQualityProfile(2).shadowCascadeSize) {puts("FAIL shadow not monotonic");bad++;}
    if(GetQualityProfile(0).maxGlbTexDim>=GetQualityProfile(2).maxGlbTexDim) {puts("FAIL tex not monotonic");bad++;}
    printf(bad? "\nFAILED %d\n" : "\nALL TIER CHECKS PASSED\n", bad);
    return bad;
}
