#include "AlgiersHUDWidget.h"
#include "ElBahdjaGameMode.h"
#include "ElBahdjaModule.h"
#include "AlgiersHeroCharacter.h"
#include "SmokingComponent.h"
#include "ArsenalComponent.h"
#include "TMAXMotorcyclePawn.h"
#include "AlgerianCarPawn.h"
#include "AlgerianAudioSubsystem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

void AAlgiersHUD::BeginPlay()
{
    Super::BeginPlay();
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UAlgerianAudioSubsystem* Audio = GI->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            Audio->OnSubtitleChanged.AddDynamic(this, &AAlgiersHUD::HandleSubtitleChanged);
        }
    }
}

void AAlgiersHUD::HandleSubtitleChanged(const FString& SpeakerAr, const FString& TextArabic, const FString& TextLatin, bool bIsMeme)
{
    ActiveSpeakerAr = SpeakerAr;
    ActiveSubtitleAr = TextArabic;
    ActiveSubtitleLat = TextLatin;
    bActiveIsMeme = bIsMeme;
    SubtitleExpireTime = GetWorld() ? GetWorld()->GetTimeSeconds() + 4.5 : 4.5;
}

void AAlgiersHUD::DrawRoundedPanel(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Accent)
{
    DrawRect(Fill, X, Y, W, H);
    DrawRect(Accent, X, Y, 4.0f, H);
}

void AAlgiersHUD::DrawWilayaPlateBadge(float X, float Y, const FString& PlateText, bool bIsRearYellow)
{
    const FLinearColor Bg = bIsRearYellow
        ? FLinearColor(0.96f, 0.78f, 0.05f, 0.96f)  // Official Algerian rear yellow
        : FLinearColor(0.95f, 0.96f, 0.98f, 0.96f); // Official Algerian front white
    DrawRect(FLinearColor(0.06f, 0.07f, 0.09f, 1.0f), X - 2.0f, Y - 2.0f, 194.0f, 34.0f);
    DrawRect(Bg, X, Y, 190.0f, 30.0f);
    DrawRect(FLinearColor(0.0f, 0.42f, 0.22f, 1.0f), X, Y, 22.0f, 30.0f);
    DrawText(TEXT("DZ"), FLinearColor::White, X + 3.0f, Y + 7.0f, GEngine->GetSmallFont(), 1.05f);
    DrawText(PlateText, FLinearColor::Black, X + 30.0f, Y + 7.0f, GEngine->GetMediumFont(), 1.15f);
}

void AAlgiersHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float Scale = FMath::Clamp(H / 1080.0f, 0.75f, 2.2f); // Crisp 4K UHD auto-scaling

    const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>();
    APawn* Pawn = GetOwningPawn();
    const FLinearColor Emerald(0.0f, 0.62f, 0.34f, 1.0f);
    const FLinearColor PanelBg(0.04f, 0.06f, 0.09f, 0.76f);

    // Top-left: Algiers Wilaya 16 District Badge
    if (GM && Pawn)
    {
        const auto CorePos = ElBahdja::UEBridge::UEToCore(Pawn->GetActorLocation());
        const auto Dist = GM->GetWorldData().QueryDistrict(CorePos.x, CorePos.z);
        const FString DistName = UTF8_TO_TCHAR(GM->GetWorldData().GetDistrictNameAr(Dist).c_str());
        DrawRoundedPanel(28.0f * Scale, 28.0f * Scale, 390.0f * Scale, 62.0f * Scale, PanelBg, Emerald);
        DrawText(TEXT("EL BAHDJA // ALGER 16"), Emerald, 44.0f * Scale, 36.0f * Scale, GEngine->GetSmallFont(), 1.1f * Scale);
        DrawText(DistName, FLinearColor::White, 44.0f * Scale, 58.0f * Scale, GEngine->GetMediumFont(), 1.05f * Scale);
    }

    // Bottom-right: Vehicle telemetry (TMAX 560 or Algerian Car) OR On-foot Lacoste Hero status
    if (const ATMAXMotorcyclePawn* Tmax = Cast<ATMAXMotorcyclePawn>(Pawn))
    {
        const float PX = W - 290.0f * Scale;
        const float PY = H - 170.0f * Scale;
        DrawRoundedPanel(PX, PY, 260.0f * Scale, 140.0f * Scale, PanelBg, FLinearColor(0.88f, 0.70f, 0.14f, 1.0f));
        DrawText(FString::Printf(TEXT("%.0f KM/H"), Tmax->GetSpeedKmh()), FLinearColor::White, PX + 18.0f * Scale, PY + 14.0f * Scale, GEngine->GetLargeFont(), 2.1f * Scale);
        DrawText(FString::Printf(TEXT("TMAX 560  |  RPM %.0f  |  LEAN %.0f°"), Tmax->GetEngineRPM(), Tmax->GetLeanAngleDeg()),
                 FLinearColor(0.9f, 0.92f, 0.95f, 1.0f), PX + 18.0f * Scale, PY + 68.0f * Scale, GEngine->GetSmallFont(), 1.0f * Scale);
        DrawWilayaPlateBadge(PX + 18.0f * Scale, PY + 96.0f * Scale, Tmax->GetFormattedWilayaPlate(), true);
    }
    else if (const AAlgerianCarPawn* Car = Cast<AAlgerianCarPawn>(Pawn))
    {
        const float PX = W - 290.0f * Scale;
        const float PY = H - 170.0f * Scale;
        DrawRoundedPanel(PX, PY, 260.0f * Scale, 140.0f * Scale, PanelBg, Emerald);
        const FString GearStr = (Car->GetCurrentGear() == -1) ? TEXT("R") : FString::FromInt(Car->GetCurrentGear());
        DrawText(FString::Printf(TEXT("%.0f KM/H  [%s]"), Car->GetSpeedKmh(), *GearStr),
                 FLinearColor::White, PX + 18.0f * Scale, PY + 14.0f * Scale, GEngine->GetLargeFont(), 1.9f * Scale);
        DrawText(FString::Printf(TEXT("RPM %.0f"), Car->GetEngineRPM()),
                 FLinearColor(0.86f, 0.90f, 0.94f, 1.0f), PX + 18.0f * Scale, PY + 68.0f * Scale, GEngine->GetSmallFont(), 1.0f * Scale);
        DrawWilayaPlateBadge(PX + 18.0f * Scale, PY + 96.0f * Scale, Car->GetWilayaPlate(), true);
    }
    else if (const AAlgiersHeroCharacter* Hero = Cast<AAlgiersHeroCharacter>(Pawn))
    {
        const float PX = W - 310.0f * Scale;
        const float PY = H - 150.0f * Scale;
        DrawRoundedPanel(PX, PY, 280.0f * Scale, 120.0f * Scale, PanelBg, Emerald);

        const int32 Slot = Hero->ArsenalComp ? Hero->ArsenalComp->GetActiveSlotIndex() : 0;
        const FString WpnName = (Slot == 1) ? TEXT("[2] KRONDARI (كرونداري)")
                              : (Slot == 2) ? FString::Printf(TEXT("[3] PISTOL 9MM  %d / %d"), Hero->ArsenalComp->GetPistolMagAmmo(), Hero->ArsenalComp->GetPistolReserveAmmo())
                                            : TEXT("[1] UNARMED (بدون سلاح)");
        DrawText(WpnName, FLinearColor::White, PX + 16.0f * Scale, PY + 16.0f * Scale, GEngine->GetMediumFont(), 1.05f * Scale);

        const bool bSmoking = Hero->SmokingComp && Hero->SmokingComp->IsSmokingActive();
        const FString SmokeStr = bSmoking
            ? FString::Printf(TEXT("[C/V] SMOKING: %.0f%% (Pack %d)"), Hero->SmokingComp->GetCigaretteRemaining01() * 100.0f, Hero->SmokingComp->GetCigarettesInPack())
            : FString::Printf(TEXT("[C] LIGHT CIGARETTE (Pack %d)"), Hero->SmokingComp ? Hero->SmokingComp->GetCigarettesInPack() : 20);
        DrawText(SmokeStr, bSmoking ? FLinearColor(1.0f, 0.62f, 0.18f, 1.0f) : FLinearColor(0.76f, 0.80f, 0.84f, 1.0f),
                 PX + 16.0f * Scale, PY + 48.0f * Scale, GEngine->GetSmallFont(), 1.0f * Scale);

        DrawText(TEXT("[F] Vehicle  |  [G] Meme DZ  |  [T] Sky"), FLinearColor(0.68f, 0.88f, 0.78f, 1.0f),
                 PX + 16.0f * Scale, PY + 82.0f * Scale, GEngine->GetSmallFont(), 0.95f * Scale);
    }

    // Center-bottom: Clear Algerian Dialogue & Viral Meme Subtitle Banner
    if (GetWorld() && GetWorld()->GetTimeSeconds() < SubtitleExpireTime && !ActiveSubtitleAr.IsEmpty())
    {
        const float BW = FMath::Min(W * 0.68f, 880.0f * Scale);
        const float BX = (W - BW) * 0.5f;
        const float BY = H - 140.0f * Scale;
        const FLinearColor Accent = bActiveIsMeme ? FLinearColor(0.98f, 0.76f, 0.08f, 1.0f) : Emerald;
        DrawRoundedPanel(BX, BY, BW, 82.0f * Scale, FLinearColor(0.02f, 0.03f, 0.05f, 0.85f), Accent);
        DrawText(ActiveSpeakerAr, Accent, BX + 20.0f * Scale, BY + 10.0f * Scale, GEngine->GetSmallFont(), 1.05f * Scale);
        DrawText(ActiveSubtitleAr, FLinearColor::White, BX + 20.0f * Scale, BY + 32.0f * Scale, GEngine->GetMediumFont(), 1.15f * Scale);
        DrawText(ActiveSubtitleLat, FLinearColor(0.75f, 0.80f, 0.85f, 1.0f), BX + 20.0f * Scale, BY + 58.0f * Scale, GEngine->GetSmallFont(), 0.95f * Scale);
    }
}
