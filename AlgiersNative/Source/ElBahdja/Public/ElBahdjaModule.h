#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"
#include "CoreMath.h"

DECLARE_LOG_CATEGORY_EXTERN(LogElBahdja, Log, All);

namespace ElBahdja::UEBridge
{
    // Core space: Right-handed Y-up in meters (+X East, +Y Up, -Z North)
    // UE5  space: Left-handed  Z-up in cm     (+X North, +Y East, +Z Up)
    inline FVector CoreToUE(const ElBahdja::Core::Vec3& v)
    {
        return FVector(-v.z * 100.0, v.x * 100.0, v.y * 100.0);
    }

    inline ElBahdja::Core::Vec3 UEToCore(const FVector& v)
    {
        return ElBahdja::Core::Vec3(
            static_cast<float>(v.Y * 0.01),
            static_cast<float>(v.Z * 0.01),
            static_cast<float>(-v.X * 0.01));
    }

    inline FLinearColor CoreColorToUE(const ElBahdja::Core::ColorRGBA& c)
    {
        return FLinearColor::FromSRGBColor(FColor(
            static_cast<uint8>(FMath::Clamp(c.r * 255.0f, 0.0f, 255.0f)),
            static_cast<uint8>(FMath::Clamp(c.g * 255.0f, 0.0f, 255.0f)),
            static_cast<uint8>(FMath::Clamp(c.b * 255.0f, 0.0f, 255.0f)),
            static_cast<uint8>(FMath::Clamp(c.a * 255.0f, 0.0f, 255.0f))));
    }

    inline float CoreYawToUEDeg(float coreYawRad)
    {
        return FMath::RadiansToDegrees(coreYawRad);
    }
}

class FElBahdjaModule : public IModuleInterface
{
public:
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
};
