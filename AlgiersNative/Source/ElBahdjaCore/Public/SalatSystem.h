#pragma once

#include "CoreMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace ElBahdja::Core
{

// Five daily obligatory (Fard) prayers in exact fiqh order
enum class PrayerType : int
{
    Fajr    = 0, // 2 rakaat
    Dhuhr   = 1, // 4 rakaat (Tashahhud 1st after R2 + Final after R4)
    Asr     = 2, // 4 rakaat (Tashahhud 1st after R2 + Final after R4)
    Maghrib = 3, // 3 rakaat (Tashahhud 1st after R2 + Final after R3)
    Isha    = 4  // 4 rakaat (Tashahhud 1st after R2 + Final after R4)
};

// Strictly ordered Islamic prayer states — impossible to skip or reverse a rukn!
enum class SalatStep : int
{
    Idle           = 0,
    PrepNiyyah     = 1,  // 1. التهيؤ والوقوف واستقبال القبلة والنية
    TakbiratIhram  = 2,  // 2. تكبيرة الإحرام (الله أكبر مع رفع اليدين)
    QiyamQiraah    = 3,  // 3. القيام والقراءة (الفاتحة + سورة في ر1/ر2، الفاتحة فقط في ر3/ر4)
    Rukuu          = 4,  // 4. الركوع (ظهر مستقيم 90° + اليدان على الركبتين)
    Itidal         = 5,  // 5. الاعتدال من الركوع (سمع الله لمن حمده · ربنا ولك الحمد)
    Sujud1         = 6,  // 6. السجود الأول (الجبهة والكفان والركبتان والقدمان على السجادة)
    JulusBayn      = 7,  // 7. الجلوس بين السجدتين (رب اغفر لي وارحمني)
    Sujud2         = 8,  // 8. السجود الثاني (سبحان ربي الأعلى ×3)
    TashahhudFirst = 9,  // 9. التشهد الأول (بعد الركعة الثانية في الظهر/العصر/المغرب/العشاء)
    TashahhudFinal = 10, // 10. التشهد الأخير والصلاة الإبراهيمية
    TaslimRight    = 11, // 11. التسليم يمينًا (السلام عليكم ورحمة الله)
    TaslimLeft     = 12, // 12. التسليم يسارًا (السلام عليكم ورحمة الله)
    Completed      = 13  // 13. إتمام الصلاة والذكر الختامي (تقبل الله صلاتك)
};

// Continuous smoothed anatomical body pose in local hero coordinates (yaw=0 -> facing -Z Qibla)
// All heights are relative to the prayer carpet surface (y = 0.0f on carpet).
struct SalatBodyPose
{
    float pelvisY               = 0.90f; // meters above carpet
    float pelvisZ               = 0.00f; // forward(-Z)/back(+Z) shift to keep forehead & feet planted
    float torsoPitchRad         = 0.00f; // positive = lean forward toward -Z (Qibla)
    float headPitchRad          = 0.14f; // positive = look downward toward place of sujud
    float headYawRad            = 0.00f; // + = turn RIGHT, - = turn LEFT (Taslim!)
    float shoulderPitchRad      = 0.04f; // positive = arm swings forward/up toward -Z
    float shoulderSpreadRad     = 0.10f; // outward abduction angle
    float elbowBendRad          = 0.15f; // positive = forearm bends inward/up
    float forearmCrossRad       = 0.00f; // positive = hands fold inward over chest/navel
    float thighPitchRad         = 0.00f; // positive = thigh lifts forward/horizontal (sitting/kneeling)
    float kneeBendRad           = 0.00f; // positive = lower leg bends backward under thigh
    float skirtFlare            = 1.00f; // wider draped Qamis skirt while kneeling/sitting
    float rightIndexRaised01    = 0.00f; // Tashahhud index finger signal (إشارة السبابة)
    float handsOnCarpet01       = 0.00f; // 1.0 during Sujud so palms ground flush on carpet
};

struct SalatSnapshot
{
    PrayerType prayer         = PrayerType::Fajr;
    SalatStep  step           = SalatStep::Idle;
    int        currentRakah   = 0;       // 1..totalRakaat while active
    int        totalRakaat    = 2;       // 2, 3, or 4
    bool       autoAdvance    = true;
    bool       canAdvanceNow  = false;   // true ONLY once minimum stillness (طمأنينة) elapsed!
    float      stepElapsedS   = 0.0f;
    float      minStillnessS  = 1.4f;
    float      stepDurationS  = 3.5f;
    float      stillness01    = 0.0f;    // 0..1 progress of required tranquility
    float      overall01      = 0.0f;    // 0..1 progress across entire prayer
    int        completedCount = 0;       // total valid prayers finished this session
    int        seqIndex       = 0;       // monotonically increasing step counter in current prayer
    int        seqTotal       = 1;       // exact total step count for this prayer
    bool       hasShortSurah  = false;   // true in R1 & R2 Qiyam only!
    bool       wearingQamis   = false;
    float      qamisBlend01   = 0.0f;    // 0 = BledSport tracksuit, 1 = crisp white Algerian Qamis
    float      qamisEquipAnim = 0.0f;    // 0..1 smooth arm-adjustment transition when putting on Qamis
};

inline int GetTotalRakaatForPrayer(PrayerType p) noexcept
{
    switch (p)
    {
        case PrayerType::Fajr:    return 2;
        case PrayerType::Dhuhr:   return 4;
        case PrayerType::Asr:     return 4;
        case PrayerType::Maghrib: return 3;
        case PrayerType::Isha:    return 4;
    }
    return 2;
}

// Exact total ordered transitions (from PrepNiyyah through Completed inclusive)
inline int GetTotalStepsForPrayer(PrayerType p) noexcept
{
    const int R = GetTotalRakaatForPrayer(p);
    // PrepNiyyah (1) + TakbiratIhram (1) + per-rakah [Qiyam,Rukuu,Itidal,Sujud1,Julus,Sujud2] (6*R)
    // + TashahhudFirst (1 if R >= 3) + TashahhudFinal (1) + TaslimRight (1) + TaslimLeft (1)
    return 2 + 6 * R + (R >= 3 ? 1 : 0) + 3;
}

inline float SmoothStep01(float t) noexcept
{
    const float c = std::clamp(t, 0.0f, 1.0f);
    return c * c * (3.0f - 2.0f * c);
}

inline SalatBodyPose LerpPose(const SalatBodyPose& a, const SalatBodyPose& b, float t) noexcept
{
    const float s = SmoothStep01(t);
    auto L = [s](float x, float y) noexcept { return x + (y - x) * s; };
    SalatBodyPose o;
    o.pelvisY            = L(a.pelvisY,            b.pelvisY);
    o.pelvisZ            = L(a.pelvisZ,            b.pelvisZ);
    o.torsoPitchRad      = L(a.torsoPitchRad,      b.torsoPitchRad);
    o.headPitchRad       = L(a.headPitchRad,       b.headPitchRad);
    o.headYawRad         = L(a.headYawRad,         b.headYawRad);
    o.shoulderPitchRad   = L(a.shoulderPitchRad,   b.shoulderPitchRad);
    o.shoulderSpreadRad  = L(a.shoulderSpreadRad,  b.shoulderSpreadRad);
    o.elbowBendRad       = L(a.elbowBendRad,       b.elbowBendRad);
    o.forearmCrossRad    = L(a.forearmCrossRad,    b.forearmCrossRad);
    o.thighPitchRad      = L(a.thighPitchRad,      b.thighPitchRad);
    o.kneeBendRad        = L(a.kneeBendRad,        b.kneeBendRad);
    o.skirtFlare         = L(a.skirtFlare,         b.skirtFlare);
    o.rightIndexRaised01 = L(a.rightIndexRaised01, b.rightIndexRaised01);
    o.handsOnCarpet01    = L(a.handsOnCarpet01,    b.handsOnCarpet01);
    return o;
}

inline SalatBodyPose TargetPoseForStep(SalatStep step, float timeInStepS = 0.0f) noexcept
{
    const float breath = std::sin(timeInStepS * 1.45f) * 0.012f;
    SalatBodyPose p{};
    switch (step)
    {
        case SalatStep::Idle:
        case SalatStep::PrepNiyyah:
            // Calm upright standing facing Qibla, gaze lowered gently to place of sujud
            p.pelvisY           = 0.90f;
            p.pelvisZ           = 0.00f;
            p.torsoPitchRad     = 0.02f + breath;
            p.headPitchRad      = 0.24f;
            p.headYawRad        = 0.00f;
            p.shoulderPitchRad  = 0.04f;
            p.shoulderSpreadRad = 0.10f;
            p.elbowBendRad      = 0.14f;
            p.forearmCrossRad   = 0.00f;
            p.thighPitchRad     = 0.00f;
            p.kneeBendRad       = 0.00f;
            p.skirtFlare        = 1.00f;
            break;

        case SalatStep::TakbiratIhram:
            // Both hands smoothly raised parallel to shoulders/ears, palms forward toward Qibla!
            p.pelvisY           = 0.90f;
            p.torsoPitchRad     = 0.00f;
            p.headPitchRad      = 0.16f;
            p.shoulderPitchRad  = 0.62f;
            p.shoulderSpreadRad = 0.48f;
            p.elbowBendRad      = 1.82f;
            p.forearmCrossRad   = -0.06f;
            p.skirtFlare        = 1.00f;
            break;

        case SalatStep::QiyamQiraah:
            // Standing serenely in Qiyam with right hand gently over left on chest/upper waist (Qabd)
            p.pelvisY           = 0.90f;
            p.torsoPitchRad     = 0.02f + breath;
            p.headPitchRad      = 0.26f;
            p.shoulderPitchRad  = 0.22f;
            p.shoulderSpreadRad = 0.18f;
            p.elbowBendRad      = 1.28f;
            p.forearmCrossRad   = 0.72f;
            p.skirtFlare        = 1.00f;
            break;

        case SalatStep::Rukuu:
            // Authentic 90-degree flat straight horizontal back, head level with spine, hands firm on knees!
            p.pelvisY           = 0.87f;
            p.pelvisZ           = 0.14f;
            p.torsoPitchRad     = 1.48f + breath * 0.4f; // ~85-88 deg level flat back
            p.headPitchRad      = -0.06f;                // aligned flat with spine (gaze down)
            p.shoulderPitchRad  = 0.08f;                 // arms straight vertically downward to knees
            p.shoulderSpreadRad = 0.08f;
            p.elbowBendRad      = 0.08f;
            p.forearmCrossRad   = 0.00f;
            p.thighPitchRad     = 0.06f;
            p.kneeBendRad       = 0.06f;
            p.skirtFlare        = 1.05f;
            break;

        case SalatStep::Itidal:
            // Full tranquil upright return from Ruku ("Sami'a Allahu liman hamidah")
            p.pelvisY           = 0.90f;
            p.pelvisZ           = 0.00f;
            p.torsoPitchRad     = 0.01f + breath;
            p.headPitchRad      = 0.20f;
            p.shoulderPitchRad  = 0.05f;
            p.shoulderSpreadRad = 0.12f;
            p.elbowBendRad      = 0.12f;
            p.forearmCrossRad   = 0.00f;
            p.skirtFlare        = 1.00f;
            break;

        case SalatStep::Sujud1:
        case SalatStep::Sujud2:
            // Full prostration: knees & toes anchored on carpet, hips elevated slightly above head,
            // forehead & nose resting cleanly on prayer carpet (y ~ +0.06m), palms flat, elbows lifted!
            p.pelvisY           = 0.42f;
            p.pelvisZ           = 0.18f;
            p.torsoPitchRad     = 2.12f; // spine angles smoothly down toward carpet so head meets y=0.07m!
            p.headPitchRad      = 0.28f;
            p.shoulderPitchRad  = 0.42f;
            p.shoulderSpreadRad = 0.44f; // elbows comfortably off flanks & off mat (Sunnah!)
            p.elbowBendRad      = 0.92f;
            p.forearmCrossRad   = 0.12f;
            p.thighPitchRad     = 1.46f; // kneeling on shins/knees grounded on carpet
            p.kneeBendRad       = 2.18f;
            p.skirtFlare        = 1.24f;
            p.handsOnCarpet01   = 1.00f;
            break;

        case SalatStep::JulusBayn:
            // Seated calmly between the two prostrations (Iftirash), upright torso, hands resting on thighs
            p.pelvisY           = 0.30f;
            p.pelvisZ           = 0.16f;
            p.torsoPitchRad     = 0.06f + breath * 0.6f;
            p.headPitchRad      = 0.28f;
            p.shoulderPitchRad  = 0.26f;
            p.shoulderSpreadRad = 0.14f;
            p.elbowBendRad      = 0.44f;
            p.forearmCrossRad   = 0.14f;
            p.thighPitchRad     = 1.54f;
            p.kneeBendRad       = 2.86f;
            p.skirtFlare        = 1.32f;
            break;

        case SalatStep::TashahhudFirst:
        case SalatStep::TashahhudFinal:
            // Seated in Tashahhud, upright torso, hands on knees, right index finger gently raised!
            p.pelvisY            = 0.29f;
            p.pelvisZ            = 0.16f;
            p.torsoPitchRad      = 0.05f + breath * 0.5f;
            p.headPitchRad       = 0.30f;
            p.shoulderPitchRad   = 0.28f;
            p.shoulderSpreadRad  = 0.14f;
            p.elbowBendRad       = 0.42f;
            p.forearmCrossRad    = 0.12f;
            p.thighPitchRad      = 1.55f;
            p.kneeBendRad        = 2.88f;
            p.skirtFlare         = 1.34f;
            p.rightIndexRaised01 = 1.00f;
            break;

        case SalatStep::TaslimRight:
            // Seated facing Qibla, head turned gracefully +68 deg to the RIGHT ("Assalamu alaykum...")
            p.pelvisY            = 0.29f;
            p.pelvisZ            = 0.16f;
            p.torsoPitchRad      = 0.04f;
            p.headPitchRad       = 0.12f;
            p.headYawRad         = DegToRad(68.0f);
            p.shoulderPitchRad   = 0.26f;
            p.shoulderSpreadRad  = 0.14f;
            p.elbowBendRad       = 0.42f;
            p.thighPitchRad      = 1.55f;
            p.kneeBendRad        = 2.88f;
            p.skirtFlare         = 1.34f;
            break;

        case SalatStep::TaslimLeft:
            // Seated facing Qibla, head turned gracefully -68 deg to the LEFT ("Assalamu alaykum...")
            p.pelvisY            = 0.29f;
            p.pelvisZ            = 0.16f;
            p.torsoPitchRad      = 0.04f;
            p.headPitchRad       = 0.12f;
            p.headYawRad         = DegToRad(-68.0f);
            p.shoulderPitchRad   = 0.26f;
            p.shoulderSpreadRad  = 0.14f;
            p.elbowBendRad       = 0.42f;
            p.thighPitchRad      = 1.55f;
            p.kneeBendRad        = 2.88f;
            p.skirtFlare         = 1.34f;
            break;

        case SalatStep::Completed:
            // Serene post-prayer seated dua (hands slightly cupped in front of chest)
            p.pelvisY            = 0.29f;
            p.pelvisZ            = 0.16f;
            p.torsoPitchRad      = 0.06f + breath * 0.6f;
            p.headPitchRad       = 0.24f;
            p.headYawRad         = 0.00f;
            p.shoulderPitchRad   = 0.48f;
            p.shoulderSpreadRad  = 0.16f;
            p.elbowBendRad       = 1.15f;
            p.forearmCrossRad    = 0.36f;
            p.thighPitchRad      = 1.55f;
            p.kneeBendRad        = 2.88f;
            p.skirtFlare         = 1.34f;
            break;
    }
    return p;
}

class SalatController
{
public:
    void SelectPrayer(PrayerType p) noexcept
    {
        if (step_ != SalatStep::Idle && step_ != SalatStep::Completed) return; // Never mutate mid-prayer!
        prayer_ = p;
        totalRakaat_ = GetTotalRakaatForPrayer(p);
    }

    void SetAutoAdvance(bool enabled) noexcept { autoAdvance_ = enabled; }
    bool IsAutoAdvance() const noexcept { return autoAdvance_; }

    bool IsPraying() const noexcept
    {
        return step_ != SalatStep::Idle && step_ != SalatStep::Completed;
    }

    bool IsActiveOrCompleted() const noexcept
    {
        return step_ != SalatStep::Idle;
    }

    // Begin selected prayer from standing position inside mosque, facing Qibla (yawRad = 0 -> -Z)
    bool StartPrayer(PrayerType p, bool insideMosque, const Vec3& startPos, float floorY, float qiblaYawRad = 0.0f) noexcept
    {
        if (!insideMosque) return false;
        if (IsPraying()) return false;
        prayer_       = p;
        totalRakaat_  = GetTotalRakaatForPrayer(p);
        currentRakah_ = 1;
        seqIndex_     = 0;
        seqTotal_     = GetTotalStepsForPrayer(p);
        anchorPos_    = {startPos.x, floorY, startPos.z};
        qiblaYawRad_  = qiblaYawRad;
        poseFrom_     = TargetPoseForStep(SalatStep::Idle);
        poseCurrent_  = poseFrom_;
        EnterStep(SalatStep::PrepNiyyah);
        return true;
    }

    // Cancel prayer cleanly and return to upright Idle inside the mosque
    void CancelPrayer() noexcept
    {
        step_         = SalatStep::Idle;
        currentRakah_ = 0;
        stepElapsedS_ = 0.0f;
        poseFrom_     = poseCurrent_;
        poseCurrent_  = TargetPoseForStep(SalatStep::Idle);
        transDurS_    = 0.45f;
        transElapsedS_= 0.0f;
    }

    // Manual "Next Rukn" request — STRICTLY validates minimum stillness (طمأنينة) & forbids skipping/reversing!
    bool AdvanceManual() noexcept
    {
        if (step_ == SalatStep::Idle) return false;
        if (step_ == SalatStep::Completed)
        {
            CancelPrayer();
            return true;
        }
        if (stepElapsedS_ < minStillnessS_) return false;
        TransitionToNextValidStep();
        return true;
    }

    // Returns true on the exact tick a prayer newly enters Completed
    bool Update(float dt, bool insideMosque) noexcept
    {
        const float h = std::clamp(dt, 0.0f, 0.10f);

        // Smooth automatic Qamis wearing inside mosque (1.1s gentle dressing transition!)
        const bool wantQamis = insideMosque || IsPraying();
        if (wantQamis != wearingQamis_)
        {
            wearingQamis_ = wantQamis;
            qamisEquipTimer_ = 0.001f; // trigger brief natural sleeve/collar adjustment animation
        }
        const float targetBlend = wantQamis ? 1.0f : 0.0f;
        const float blendRate = 1.0f / 0.85f;
        if (qamisBlend01_ < targetBlend)
            qamisBlend01_ = std::min(targetBlend, qamisBlend01_ + h * blendRate);
        else if (qamisBlend01_ > targetBlend)
            qamisBlend01_ = std::max(targetBlend, qamisBlend01_ - h * blendRate);

        if (qamisEquipTimer_ > 0.0f)
        {
            qamisEquipTimer_ += h;
            if (qamisEquipTimer_ >= 1.15f) qamisEquipTimer_ = 0.0f;
        }

        if (!insideMosque && IsActiveOrCompleted())
        {
            CancelPrayer();
            return false;
        }

        if (step_ == SalatStep::Idle)
        {
            poseCurrent_ = TargetPoseForStep(SalatStep::Idle);
            return false;
        }

        stepElapsedS_  += h;
        transElapsedS_ += h;

        const SalatBodyPose target = TargetPoseForStep(step_, stepElapsedS_);
        const float blendT = (transDurS_ > 0.001f) ? (transElapsedS_ / transDurS_) : 1.0f;
        poseCurrent_ = LerpPose(poseFrom_, target, blendT);

        bool justCompleted = false;
        if (step_ == SalatStep::Completed)
        {
            if (stepElapsedS_ >= stepDurationS_)
            {
                CancelPrayer();
            }
            return false;
        }

        if (autoAdvance_ && stepElapsedS_ >= stepDurationS_)
        {
            const SalatStep before = step_;
            TransitionToNextValidStep();
            if (before == SalatStep::TaslimLeft && step_ == SalatStep::Completed)
            {
                justCompleted = true;
            }
        }
        return justCompleted;
    }

    const SalatBodyPose& GetPose() const noexcept { return poseCurrent_; }
    const Vec3& GetAnchorPos() const noexcept { return anchorPos_; }
    float GetQiblaYawRad() const noexcept { return qiblaYawRad_; }
    bool IsWearingQamis() const noexcept { return qamisBlend01_ > 0.02f; }
    float GetQamisBlend01() const noexcept { return qamisBlend01_; }

    SalatSnapshot GetSnapshot() const noexcept
    {
        SalatSnapshot s;
        s.prayer         = prayer_;
        s.step           = step_;
        s.currentRakah   = currentRakah_;
        s.totalRakaat    = totalRakaat_;
        s.autoAdvance    = autoAdvance_;
        s.stepElapsedS   = stepElapsedS_;
        s.minStillnessS  = minStillnessS_;
        s.stepDurationS  = stepDurationS_;
        s.stillness01    = (minStillnessS_ > 0.001f) ? std::clamp(stepElapsedS_ / minStillnessS_, 0.0f, 1.0f) : 1.0f;
        s.canAdvanceNow  = (step_ == SalatStep::Completed) ||
                           (IsPraying() && stepElapsedS_ >= minStillnessS_);
        s.completedCount = completedCount_;
        s.seqIndex       = seqIndex_;
        s.seqTotal       = std::max(1, seqTotal_);
        s.overall01      = (step_ == SalatStep::Idle) ? 0.0f :
                           (step_ == SalatStep::Completed) ? 1.0f :
                           std::clamp((static_cast<float>(seqIndex_) +
                                       std::clamp(stepElapsedS_ / std::max(0.1f, stepDurationS_), 0.0f, 1.0f)) /
                                       static_cast<float>(std::max(1, seqTotal_)), 0.0f, 1.0f);
        s.hasShortSurah  = (step_ == SalatStep::QiyamQiraah && currentRakah_ <= 2);
        s.wearingQamis   = wearingQamis_;
        s.qamisBlend01   = qamisBlend01_;
        s.qamisEquipAnim = (qamisEquipTimer_ > 0.0f) ? std::sin(std::clamp(qamisEquipTimer_ / 1.15f, 0.0f, 1.0f) * kPi) : 0.0f;
        return s;
    }

private:
    void EnterStep(SalatStep next) noexcept
    {
        poseFrom_      = poseCurrent_;
        step_          = next;
        stepElapsedS_  = 0.0f;
        transElapsedS_ = 0.0f;

        // Reverent, unhurried, realistic transition & stillness timings (طمأنينة)
        switch (next)
        {
            case SalatStep::PrepNiyyah:     transDurS_ = 0.55f; minStillnessS_ = 1.2f; stepDurationS_ = 2.8f; break;
            case SalatStep::TakbiratIhram:  transDurS_ = 0.50f; minStillnessS_ = 1.1f; stepDurationS_ = 2.2f; break;
            case SalatStep::QiyamQiraah:    transDurS_ = 0.65f; minStillnessS_ = 2.0f;
                                            stepDurationS_ = (currentRakah_ <= 2) ? 5.2f : 3.6f; break;
            case SalatStep::Rukuu:          transDurS_ = 0.72f; minStillnessS_ = 1.6f; stepDurationS_ = 3.4f; break;
            case SalatStep::Itidal:         transDurS_ = 0.68f; minStillnessS_ = 1.2f; stepDurationS_ = 2.4f; break;
            case SalatStep::Sujud1:         transDurS_ = 0.88f; minStillnessS_ = 1.6f; stepDurationS_ = 3.4f; break;
            case SalatStep::JulusBayn:      transDurS_ = 0.72f; minStillnessS_ = 1.2f; stepDurationS_ = 2.4f; break;
            case SalatStep::Sujud2:         transDurS_ = 0.72f; minStillnessS_ = 1.6f; stepDurationS_ = 3.4f; break;
            case SalatStep::TashahhudFirst: transDurS_ = 0.72f; minStillnessS_ = 2.0f; stepDurationS_ = 4.5f; break;
            case SalatStep::TashahhudFinal: transDurS_ = 0.72f; minStillnessS_ = 2.4f; stepDurationS_ = 5.6f; break;
            case SalatStep::TaslimRight:    transDurS_ = 0.55f; minStillnessS_ = 1.1f; stepDurationS_ = 2.2f; break;
            case SalatStep::TaslimLeft:     transDurS_ = 0.65f; minStillnessS_ = 1.1f; stepDurationS_ = 2.2f; break;
            case SalatStep::Completed:      transDurS_ = 0.60f; minStillnessS_ = 0.5f; stepDurationS_ = 4.2f; break;
            case SalatStep::Idle:           transDurS_ = 0.40f; minStillnessS_ = 0.0f; stepDurationS_ = 0.0f; break;
        }
    }

    // The ONE canonical, 100% deterministic, fiqh-exact transition graph!
    void TransitionToNextValidStep() noexcept
    {
        ++seqIndex_;
        switch (step_)
        {
            case SalatStep::PrepNiyyah:
                EnterStep(SalatStep::TakbiratIhram);
                break;
            case SalatStep::TakbiratIhram:
                EnterStep(SalatStep::QiyamQiraah);
                break;
            case SalatStep::QiyamQiraah:
                EnterStep(SalatStep::Rukuu);
                break;
            case SalatStep::Rukuu:
                EnterStep(SalatStep::Itidal);
                break;
            case SalatStep::Itidal:
                EnterStep(SalatStep::Sujud1);
                break;
            case SalatStep::Sujud1:
                EnterStep(SalatStep::JulusBayn);
                break;
            case SalatStep::JulusBayn:
                EnterStep(SalatStep::Sujud2);
                break;
            case SalatStep::Sujud2:
                if (currentRakah_ >= totalRakaat_)
                {
                    EnterStep(SalatStep::TashahhudFinal);
                }
                else if (currentRakah_ == 2 && totalRakaat_ >= 3)
                {
                    EnterStep(SalatStep::TashahhudFirst);
                }
                else
                {
                    ++currentRakah_;
                    EnterStep(SalatStep::QiyamQiraah);
                }
                break;
            case SalatStep::TashahhudFirst:
                ++currentRakah_;
                EnterStep(SalatStep::QiyamQiraah);
                break;
            case SalatStep::TashahhudFinal:
                EnterStep(SalatStep::TaslimRight);
                break;
            case SalatStep::TaslimRight:
                EnterStep(SalatStep::TaslimLeft);
                break;
            case SalatStep::TaslimLeft:
                ++completedCount_;
                EnterStep(SalatStep::Completed);
                break;
            case SalatStep::Completed:
            case SalatStep::Idle:
                CancelPrayer();
                break;
        }
    }

    PrayerType    prayer_          = PrayerType::Fajr;
    SalatStep     step_            = SalatStep::Idle;
    int           currentRakah_    = 0;
    int           totalRakaat_     = 2;
    int           seqIndex_        = 0;
    int           seqTotal_        = 1;
    int           completedCount_  = 0;
    bool          autoAdvance_     = true;
    float         stepElapsedS_    = 0.0f;
    float         minStillnessS_   = 1.2f;
    float         stepDurationS_   = 2.8f;
    float         transElapsedS_   = 0.0f;
    float         transDurS_       = 0.55f;
    Vec3          anchorPos_{0, 0, 0};
    float         qiblaYawRad_     = 0.0f;
    SalatBodyPose poseFrom_{};
    SalatBodyPose poseCurrent_{};
    bool          wearingQamis_    = false;
    float         qamisBlend01_    = 0.0f;
    float         qamisEquipTimer_ = 0.0f;
};

} // namespace ElBahdja::Core
