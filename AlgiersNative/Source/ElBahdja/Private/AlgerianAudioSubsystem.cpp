#include "AlgerianAudioSubsystem.h"
#include "ElBahdjaModule.h"
#include "Sound/SoundWaveProcedural.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"

void UAlgerianAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
    Super::Initialize(Collection);
    PreloadLocalAndExternalWavFiles();
    UE_LOG(LogElBahdja, Log, TEXT("AlgerianAudioSubsystem initialized: %d local cues, %d external meme/ambience WAVs."),
           LoadedWaves.Num(), LoadedExternalWaves.Num());
}

void UAlgerianAudioSubsystem::Deinitialize()
{
    LoadedWaves.Empty();
    LoadedExternalWaves.Empty();
    Super::Deinitialize();
}

void UAlgerianAudioSubsystem::PreloadLocalAndExternalWavFiles()
{
    const FString ContentDir = FPaths::ProjectContentDir();
    for (const auto& Cue : AudioBank.GetAllCues())
    {
        const FString CueId = UTF8_TO_TCHAR(Cue.id.c_str());
        // Prefer user-fetched external WAV (e.g. Content/External/Memes/<id>.wav) when present
        const FString ExtPath = FPaths::Combine(ContentDir, TEXT("External/Memes"), CueId + TEXT(".wav"));
        if (FPaths::FileExists(ExtPath))
        {
            if (USoundWave* ExtWave = LoadPcmWavFromDisk(ExtPath))
            {
                LoadedExternalWaves.Add(CueId, ExtWave);
                LoadedWaves.Add(CueId, ExtWave);
                continue;
            }
        }

        const FString LocalPath = FPaths::Combine(ContentDir, UTF8_TO_TCHAR(Cue.localWavPath.c_str()));
        if (FPaths::FileExists(LocalPath))
        {
            if (USoundWave* Wave = LoadPcmWavFromDisk(LocalPath))
            {
                LoadedWaves.Add(CueId, Wave);
            }
        }
    }
}

USoundWave* UAlgerianAudioSubsystem::LoadPcmWavFromDisk(const FString& AbsolutePath)
{
    TArray<uint8> Bytes;
    if (!FFileHelper::LoadFileToArray(Bytes, *AbsolutePath) || Bytes.Num() < 44)
    {
        return nullptr;
    }

    // Minimal robust RIFF/WAVE PCM-16 parser
    const uint8* Raw = Bytes.GetData();
    if (FMemory::Memcmp(Raw, "RIFF", 4) != 0 || FMemory::Memcmp(Raw + 8, "WAVE", 4) != 0)
    {
        return nullptr;
    }

    uint16 AudioFormat = 0;
    uint16 NumChannels = 0;
    uint32 SampleRate  = 0;
    uint16 BitsPerSample = 0;
    const uint8* DataPtr = nullptr;
    uint32 DataSize = 0;

    int32 Offset = 12;
    while (Offset + 8 <= Bytes.Num())
    {
        uint32 ChunkSize = 0;
        FMemory::Memcpy(&ChunkSize, Raw + Offset + 4, 4);
        if (Offset + 8 + static_cast<int32>(ChunkSize) > Bytes.Num()) break;

        if (FMemory::Memcmp(Raw + Offset, "fmt ", 4) == 0 && ChunkSize >= 16)
        {
            FMemory::Memcpy(&AudioFormat,   Raw + Offset + 8,  2);
            FMemory::Memcpy(&NumChannels,   Raw + Offset + 10, 2);
            FMemory::Memcpy(&SampleRate,    Raw + Offset + 12, 4);
            FMemory::Memcpy(&BitsPerSample, Raw + Offset + 22, 2);
        }
        else if (FMemory::Memcmp(Raw + Offset, "data", 4) == 0)
        {
            DataPtr = Raw + Offset + 8;
            DataSize = ChunkSize;
            break;
        }
        Offset += 8 + static_cast<int32>(ChunkSize) + (ChunkSize & 1u);
    }

    if (AudioFormat != 1 || BitsPerSample != 16 || NumChannels == 0 || SampleRate == 0 || !DataPtr || DataSize == 0)
    {
        return nullptr;
    }

    USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(SampleRate);
    Wave->NumChannels = NumChannels;
    Wave->Duration = static_cast<float>(DataSize) / static_cast<float>(SampleRate * NumChannels * (BitsPerSample / 8));
    Wave->SoundGroup = SOUNDGROUP_Default;
    Wave->bLooping = false;
    Wave->QueueAudio(DataPtr, DataSize);
    return Wave;
}

void UAlgerianAudioSubsystem::TriggerEvent(ElBahdja::Core::AudioTriggerEvent Event, uint32 SelectorIndex, const FVector* SpatialLocation)
{
    const auto* Cue = AudioBank.PickCueForEvent(Event, SelectorIndex);
    if (!Cue) return;

    const FString CueId = UTF8_TO_TCHAR(Cue->id.c_str());
    PlayCueById(CueId, SpatialLocation != nullptr, SpatialLocation ? *SpatialLocation : FVector::ZeroVector);

    if (Cue->category == ElBahdja::Core::AudioCueCategory::VoiceClearDZ ||
        Cue->category == ElBahdja::Core::AudioCueCategory::MemeSoundboardDZ)
    {
        const bool bIsMeme = (Cue->category == ElBahdja::Core::AudioCueCategory::MemeSoundboardDZ);
        const FString Speaker = bIsMeme ? TEXT("ميم جزائري DZ") : TEXT("أمين (البهجة 16)");
        OnSubtitleChanged.Broadcast(
            Speaker,
            UTF8_TO_TCHAR(Cue->textArabic.c_str()),
            UTF8_TO_TCHAR(Cue->textLatin.c_str()),
            bIsMeme);
    }
}

void UAlgerianAudioSubsystem::PlayCueById(const FString& CueId, bool bSpatial, FVector WorldLocation)
{
    UWorld* World = GetWorld();
    if (!World) return;

    if (TObjectPtr<USoundWave>* Found = LoadedWaves.Find(CueId))
    {
        if (USoundWave* Wave = Found->Get())
        {
            const auto* Meta = AudioBank.FindById(TCHAR_TO_UTF8(*CueId));
            const float Vol = Meta ? Meta->baseVolume : 1.0f;
            if (bSpatial)
                UGameplayStatics::PlaySoundAtLocation(World, Wave, WorldLocation, Vol);
            else
                UGameplayStatics::PlaySound2D(World, Wave, Vol);
        }
    }
}

void UAlgerianAudioSubsystem::PlayNextAlgerianMeme()
{
    const auto Memes = AudioBank.GetCuesByCategory(ElBahdja::Core::AudioCueCategory::MemeSoundboardDZ);
    if (Memes.empty()) return;

    const auto* Cue = Memes[MemeCycleIdx % Memes.size()];
    MemeCycleIdx++;
    PlayCueById(UTF8_TO_TCHAR(Cue->id.c_str()), false, FVector::ZeroVector);
    OnSubtitleChanged.Broadcast(
        TEXT("ميم جزائري — DZ Soundboard"),
        UTF8_TO_TCHAR(Cue->textArabic.c_str()),
        UTF8_TO_TCHAR(Cue->textLatin.c_str()),
        true);
}
