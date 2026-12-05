#pragma once

#include "CoreMath.h"
#include <cstdint>
#include <string>
#include <vector>

namespace ElBahdja::Core
{

enum class AudioCueCategory : uint8_t
{
    Engine = 0,
    VehicleSFX,
    WeaponSFX,
    SmokingSFX,
    AmbientAlgiers,
    VoiceClearDZ,     // Clear, articulate, intelligible Algerian Arabic/Darja
    MemeSoundboardDZ  // Verified viral Algerian memes (web-fetchable + local synth fallback)
};

enum class AudioTriggerEvent : uint8_t
{
    GameStart_ElMadania = 0,
    MountTMAX,
    TMAXWheelie,
    TMAXHighSpeed,
    EnterTaxiOrCar,
    NearMissTraffic,
    TrafficHonkReaction,
    VehicleCollision,
    LightCigarette,
    ExhaleSmokeRelax,
    DeployKrondari,
    KrondariSlash,
    DrawPistol,
    PistolReload,
    EnterMosqueZone,
    PassMaqamEchahid,
    EnterCasbahAlley,
    EnterCafeElBahdja,
    PoliceOrChaseAlert,
    PlayerGreeting,
    ManualMemeButton
};

struct AlgerianAudioCue
{
    std::string id;
    AudioCueCategory category;
    AudioTriggerEvent trigger;
    std::string textArabic;      // Clear Arabic script for 4K HUD subtitles
    std::string textLatin;       // Phonetic / French transliteration
    std::string emotion;         // "confident", "calm", "funny", "respectful", "intense"
    std::string localWavPath;    // Relative to Content/
    std::string externalWebUrl;  // Verified web source (empty for pure local synth cues)
    std::string licenseNote;     // "Procedural CC0", "CC0 Freesound", "External User-Fetched Soundboard"
    float durationSec = 1.5f;
    float baseVolume  = 1.0f;
    bool  is3DSpatial = false;
};

struct EngineAcousticParams
{
    float primaryFreqHz    = 42.0f;
    float harmonic2Gain    = 0.45f;
    float harmonic3Gain    = 0.25f;
    float exhaustRumble01  = 0.30f;
    float intakeWhine01    = 0.15f;
    float masterGain       = 0.65f;
    bool  isTwinCylinder   = false;
    bool  popAndBangCrackle = false;
};

struct SubtitleBroadcast
{
    std::string cueId;
    std::string speakerAr;
    std::string textArabic;
    std::string textLatin;
    float remainingSec = 0.0f;
    bool  isMeme = false;
};

class ELBAHDJA_API AlgerianAudioBank
{
public:
    AlgerianAudioBank();

    const std::vector<AlgerianAudioCue>& GetAllCues() const noexcept { return cues_; }
    std::vector<const AlgerianAudioCue*> GetCuesByCategory(AudioCueCategory cat) const;
    const AlgerianAudioCue* PickCueForEvent(AudioTriggerEvent ev, uint32_t selectorIndex) const noexcept;
    const AlgerianAudioCue* FindById(const std::string& id) const noexcept;

    // Real-time DSP synthesizer parameters for UE5 MetaSounds / native AudioMixer
    static EngineAcousticParams ComputeTMAXAcoustics(float rpm, float throttle01, float speedKmh, bool decel) noexcept;
    static EngineAcousticParams ComputeCarAcoustics(float rpm, float throttle01, bool isGTI, bool decel) noexcept;

private:
    void PopulateSFXAndAmbient();
    void PopulateClearAlgerianVoices();
    void PopulateVerifiedMemeCatalog();

    std::vector<AlgerianAudioCue> cues_;
};

} // namespace ElBahdja::Core
