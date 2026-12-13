#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "AlgerianAudioBank.h"
#include "AlgerianAudioSubsystem.generated.h"

class USoundWave;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(
    FOnAlgerianSubtitleChanged,
    const FString&, SpeakerAr,
    const FString&, TextArabic,
    const FString&, TextLatin,
    bool, bIsMeme);

UCLASS()
class ELBAHDJA_API UAlgerianAudioSubsystem : public UGameInstanceSubsystem
{
    GENERATED_BODY()

public:
    virtual void Initialize(FSubsystemCollectionBase& Collection) override;
    virtual void Deinitialize() override;

    // Triggers a contextual clear Algerian voice line or meme cue + broadcasts 4K Arabic subtitle
    void TriggerEvent(ElBahdja::Core::AudioTriggerEvent Event, uint32 SelectorIndex = 0, const FVector* SpatialLocation = nullptr);

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Audio")
    void PlayCueById(const FString& CueId, bool bSpatial = false, FVector WorldLocation = FVector::ZeroVector);

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Audio")
    void PlayNextAlgerianMeme();

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Audio")
    int32 GetLoadedExternalMemeCount() const { return LoadedExternalWaves.Num(); }

    UPROPERTY(BlueprintAssignable, Category = "ElBahdja|Audio")
    FOnAlgerianSubtitleChanged OnSubtitleChanged;

    const ElBahdja::Core::AlgerianAudioBank& GetBank() const { return AudioBank; }

private:
    // Loads uncompressed 16-bit PCM WAV files directly from disk (Content/Audio & Content/External/Memes)
    USoundWave* LoadPcmWavFromDisk(const FString& AbsolutePath);
    void PreloadLocalAndExternalWavFiles();

    ElBahdja::Core::AlgerianAudioBank AudioBank;
    uint32 MemeCycleIdx = 0;

    UPROPERTY()
    TMap<FString, TObjectPtr<USoundWave>> LoadedWaves;

    UPROPERTY()
    TMap<FString, TObjectPtr<USoundWave>> LoadedExternalWaves;
};
