#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "AlgiersHUDWidget.generated.h"

/**
 * Native 4K Canvas HUD renderer displaying speed (km/h), RPM bar, TMAX lean angle,
 * official Algerian Wilaya 16 license plate badge, active weapon (Unarmed / Krondari / 9mm Pistol + ammo),
 * cigarette burn-down status, district name in Arabic/French, and Algerian meme/voice subtitles.
 */
UCLASS()
class ELBAHDJA_API AAlgiersHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void BeginPlay() override;
    virtual void DrawHUD() override;

    UFUNCTION()
    void HandleSubtitleChanged(const FString& SpeakerAr, const FString& TextArabic, const FString& TextLatin, bool bIsMeme);

private:
    void DrawRoundedPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent);
    void DrawWilayaPlateBadge(float X, float Y, const FString& PlateText, bool bIsRearYellow);

    FString ActiveSpeakerAr;
    FString ActiveSubtitleAr;
    FString ActiveSubtitleLat;
    bool    bActiveIsMeme = false;
    double  SubtitleExpireTime = 0.0;
};
