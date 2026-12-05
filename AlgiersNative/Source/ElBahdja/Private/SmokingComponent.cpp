#include "SmokingComponent.h"
#include "ElBahdjaModule.h"
#include "AlgerianAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

USmokingComponent::USmokingComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
}

void USmokingComponent::InitializeVisualAttachments(USceneComponent* RightHandAttach, USceneComponent* HeadAttach)
{
    AActor* Owner = GetOwner();
    if (!Owner || !RightHandAttach) return;

    CigaretteMesh = NewObject<UStaticMeshComponent>(Owner, TEXT("CigaretteVisualMesh"));
    CigaretteMesh->SetupAttachment(RightHandAttach);
    CigaretteMesh->SetRelativeScale3D(FVector(0.09f, 0.008f, 0.008f));
    CigaretteMesh->SetVisibility(false);
    CigaretteMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    CigaretteMesh->RegisterComponent();

    LighterFlameLight = NewObject<UPointLightComponent>(Owner, TEXT("LighterFlamePointLight"));
    LighterFlameLight->SetupAttachment(RightHandAttach);
    LighterFlameLight->SetLightColor(FLinearColor(1.0f, 0.56f, 0.12f));
    LighterFlameLight->SetIntensity(0.0f);
    LighterFlameLight->SetAttenuationRadius(180.0f);
    LighterFlameLight->RegisterComponent();

    EmberGlowLight = NewObject<UPointLightComponent>(Owner, TEXT("CigaretteEmberLight"));
    EmberGlowLight->SetupAttachment(CigaretteMesh);
    EmberGlowLight->SetLightColor(FLinearColor(1.0f, 0.22f, 0.02f));
    EmberGlowLight->SetIntensity(0.0f);
    EmberGlowLight->SetAttenuationRadius(42.0f);
    EmberGlowLight->RegisterComponent();

    if (TipRibbonSmokeSystem)
    {
        ActiveTipSmokeComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
            TipRibbonSmokeSystem, CigaretteMesh, NAME_None, FVector(4.5f, 0.0f, 0.0f),
            FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
        if (ActiveTipSmokeComp) ActiveTipSmokeComp->Deactivate();
    }

    if (MouthExhaleCloudSystem && HeadAttach)
    {
        ActiveExhaleSmokeComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
            MouthExhaleCloudSystem, HeadAttach, NAME_None, FVector(16.0f, 0.0f, -6.0f),
            FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false);
        if (ActiveExhaleSmokeComp) ActiveExhaleSmokeComp->Deactivate();
    }
}

void USmokingComponent::SyncFromCoreState(
    const ElBahdja::Core::SmokingStatus& Status,
    const ElBahdja::Core::SmokingEvents& Events,
    const TArray<ElBahdja::Core::SmokeParticle3D>& /*Particles*/)
{
    Remaining01 = Status.cigaretteRemaining;
    PackCount   = Status.cigarettesInPack;
    bIsLit      = (Status.state != ElBahdja::Core::SmokingState::None);

    if (CigaretteMesh)
    {
        CigaretteMesh->SetVisibility(bIsLit);
        const float LenScale = FMath::Lerp(0.028f, 0.09f, FMath::Clamp(Status.cigaretteRemaining, 0.0f, 1.0f));
        CigaretteMesh->SetRelativeScale3D(FVector(LenScale, 0.008f, 0.008f));
    }

    if (LighterFlameLight)
    {
        LighterFlameLight->SetIntensity(Status.lighterFlame01 * 2800.0f);
    }

    if (EmberGlowLight)
    {
        EmberGlowLight->SetIntensity(Status.emberGlow01 * 650.0f);
    }

    if (ActiveTipSmokeComp)
    {
        const bool bShouldEmitTip = (Status.emberGlow01 > 0.08f);
        if (bShouldEmitTip && !ActiveTipSmokeComp->IsActive()) ActiveTipSmokeComp->Activate();
        else if (!bShouldEmitTip && ActiveTipSmokeComp->IsActive()) ActiveTipSmokeComp->Deactivate();
        ActiveTipSmokeComp->SetFloatParameter(TEXT("EmberHeat"), Status.emberGlow01);
        ActiveTipSmokeComp->SetVectorParameter(TEXT("AlgiersWind"), FVector(25.0f, 42.0f, 36.0f));
    }

    if (ActiveExhaleSmokeComp)
    {
        const bool bExhaling = (Status.state == ElBahdja::Core::SmokingState::Exhaling);
        if (bExhaling && !ActiveExhaleSmokeComp->IsActive()) ActiveExhaleSmokeComp->Activate(true);
        else if (!bExhaling && ActiveExhaleSmokeComp->IsActive()) ActiveExhaleSmokeComp->Deactivate();
    }

    // Trigger authentic lighter spark, inhale crackle, and exhale whoosh audio + optional voice cue
    if (UWorld* World = GetWorld())
    {
        if (UGameInstance* GI = World->GetGameInstance())
        {
            if (UAlgerianAudioSubsystem* Audio = GI->GetSubsystem<UAlgerianAudioSubsystem>())
            {
                const FVector OwnerLoc = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;
                if (Events.lighterSparkTriggered)
                {
                    Audio->PlayCueById(TEXT("sfx_lighter_flick"), true, OwnerLoc);
                    if (LighterSparkSystem)
                    {
                        UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, LighterSparkSystem, ElBahdja::UEBridge::CoreToUE(Status.tipWorldPos));
                    }
                }
                if (Events.lighterFlameIgnited)
                {
                    Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::LightCigarette, 0);
                }
                if (Events.inhaleStarted)
                {
                    Audio->PlayCueById(TEXT("sfx_smoke_inhale"), true, OwnerLoc);
                }
                if (Events.exhaleStarted)
                {
                    Audio->PlayCueById(TEXT("sfx_smoke_exhale"), true, OwnerLoc);
                }
            }
        }
    }
}
