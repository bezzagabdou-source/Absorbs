#include "ArsenalComponent.h"
#include "ElBahdjaModule.h"
#include "AlgerianAudioSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "Engine/DamageEvents.h"

UArsenalComponent::UArsenalComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    KrondariHandleMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Models/Weapon_Krondari.Weapon_Krondari"));
    Pistol9mmMesh      = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Models/Weapon_Pistol9mm.Weapon_Pistol9mm"));
}

void UArsenalComponent::InitializeWeaponSockets(USceneComponent* RightHandSocket)
{
    AActor* Owner = GetOwner();
    if (!Owner || !RightHandSocket) return;

    KrondariHandleComp = NewObject<UStaticMeshComponent>(Owner, TEXT("KrondariHandleComp"));
    KrondariHandleComp->SetupAttachment(RightHandSocket);
    if (KrondariHandleMesh) KrondariHandleComp->SetStaticMesh(KrondariHandleMesh);
    KrondariHandleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KrondariHandleComp->SetVisibility(false);
    KrondariHandleComp->RegisterComponent();

    KrondariBladeComp = NewObject<UStaticMeshComponent>(Owner, TEXT("KrondariBladeComp"));
    KrondariBladeComp->SetupAttachment(KrondariHandleComp);
    if (KrondariBladeMesh) KrondariBladeComp->SetStaticMesh(KrondariBladeMesh);
    KrondariBladeComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    KrondariBladeComp->SetVisibility(false);
    KrondariBladeComp->RegisterComponent();

    PistolComp = NewObject<UStaticMeshComponent>(Owner, TEXT("Pistol9mmComp"));
    PistolComp->SetupAttachment(RightHandSocket);
    if (Pistol9mmMesh) PistolComp->SetStaticMesh(Pistol9mmMesh);
    PistolComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    PistolComp->SetVisibility(false);
    PistolComp->RegisterComponent();

    MuzzleFlashLight = NewObject<UPointLightComponent>(Owner, TEXT("PistolMuzzleFlashLight"));
    MuzzleFlashLight->SetupAttachment(PistolComp);
    MuzzleFlashLight->SetRelativeLocation(FVector(18.0f, 0.0f, 6.0f));
    MuzzleFlashLight->SetLightColor(FLinearColor(1.0f, 0.78f, 0.32f));
    MuzzleFlashLight->SetIntensity(0.0f);
    MuzzleFlashLight->SetAttenuationRadius(650.0f);
    MuzzleFlashLight->RegisterComponent();
}

void UArsenalComponent::SyncFromCoreState(
    const ElBahdja::Core::ArsenalStatus& Status,
    const ElBahdja::Core::CombatEvents& Events)
{
    ActiveSlotIndex   = static_cast<int32>(Status.activeSlot);
    CachedMagAmmo     = Status.pistolMagAmmo;
    CachedReserveAmmo = Status.pistolReserveAmmo;

    const bool bShowKrondari = (Status.activeSlot == ElBahdja::Core::WeaponSlot::KrondariKnife);
    const bool bShowPistol   = (Status.activeSlot == ElBahdja::Core::WeaponSlot::Pistol9mm);

    if (KrondariHandleComp) KrondariHandleComp->SetVisibility(bShowKrondari);
    if (KrondariBladeComp)
    {
        KrondariBladeComp->SetVisibility(bShowKrondari && KrondariBladeMesh != nullptr);
        // Smooth 180-degree folding blade pivot synced to 3-notch ratchet deployment
        const float FoldPitch = FMath::Lerp(-172.0f, 0.0f, Status.krondariBladeOpen01);
        KrondariBladeComp->SetRelativeRotation(FRotator(FoldPitch, 0.0f, 0.0f));
    }
    if (PistolComp) PistolComp->SetVisibility(bShowPistol);
    if (MuzzleFlashLight)
    {
        MuzzleFlashLight->SetIntensity(Status.muzzleFlashTimerS > 0.0f ? 42000.0f : 0.0f);
    }

    UWorld* World = GetWorld();
    UAlgerianAudioSubsystem* Audio = (World && World->GetGameInstance())
        ? World->GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>()
        : nullptr;
    const FVector OwnerLoc = GetOwner() ? GetOwner()->GetActorLocation() : FVector::ZeroVector;

    if (Audio)
    {
        if (Events.krondariRatchetClick)
        {
            Audio->PlayCueById(TEXT("sfx_krondari_ratchet"), true, OwnerLoc);
            if (Events.krondariClickIndex == 3)
            {
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::DeployKrondari, 0);
            }
        }
        if (Events.meleeWhoosh)          Audio->PlayCueById(TEXT("sfx_krondari_slash"), true, OwnerLoc);
        if (Events.pistolFired)          Audio->PlayCueById(TEXT("sfx_pistol_shot"), true, OwnerLoc);
        if (Events.pistolReloadStart)
        {
            Audio->PlayCueById(TEXT("sfx_pistol_reload"), true, OwnerLoc);
            Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::PistolReload, 0);
        }
        if (Events.casingBounced)        Audio->PlayCueById(TEXT("sfx_casing_clink"), true, OwnerLoc);
    }

    if (Events.hasShotThisStep)
    {
        if (MuzzleFlashVFX && PistolComp && World)
        {
            UNiagaraFunctionLibrary::SpawnSystemAtLocation(
                World, MuzzleFlashVFX, ElBahdja::UEBridge::CoreToUE(Events.lastShot.origin));
        }
        ExecuteBallisticLineTrace(Events.lastShot);
    }

    if (Events.hasMeleeHitFrame)
    {
        ExecuteKrondariMeleeSweep(Events.lastMelee);
    }
}

void UArsenalComponent::ExecuteBallisticLineTrace(const ElBahdja::Core::BallisticShot& Shot)
{
    UWorld* World = GetWorld();
    if (!World) return;

    const FVector Start = ElBahdja::UEBridge::CoreToUE(Shot.origin);
    const FVector Dir   = FVector(-Shot.direction.z, Shot.direction.x, Shot.direction.y).GetSafeNormal();
    const FVector End   = Start + Dir * (Shot.rangeM * 100.0f);

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());
    FHitResult Hit;
    if (World->LineTraceSingleByChannel(Hit, Start, End, ECC_GameTraceChannel1, Params))
    {
        if (ImpactSparkVFX)
        {
            UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ImpactSparkVFX, Hit.ImpactPoint, Hit.ImpactNormal.Rotation());
        }
        if (AActor* HitActor = Hit.GetActor())
        {
            FDamageEvent DmgEv;
            HitActor->TakeDamage(Shot.damage, DmgEv, GetOwner() ? GetOwner()->GetInstigatorController() : nullptr, GetOwner());
        }
    }
}

void UArsenalComponent::ExecuteKrondariMeleeSweep(const ElBahdja::Core::MeleeSwingArc& Arc)
{
    UWorld* World = GetWorld();
    if (!World) return;

    const FVector Start = ElBahdja::UEBridge::CoreToUE(Arc.origin);
    const FVector Fwd   = FVector(-Arc.forward.z, Arc.forward.x, Arc.forward.y).GetSafeNormal();
    const FVector End   = Start + Fwd * (Arc.reachM * 100.0f);

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(GetOwner());
    TArray<FHitResult> Hits;
    const FCollisionShape Sphere = FCollisionShape::MakeSphere(Arc.isHeavyThrust ? 32.0f : 48.0f);
    if (World->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, ECC_GameTraceChannel3, Sphere, Params))
    {
        for (const FHitResult& H : Hits)
        {
            if (ImpactSparkVFX)
            {
                UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, ImpactSparkVFX, H.ImpactPoint, H.ImpactNormal.Rotation());
            }
            if (AActor* Victim = H.GetActor())
            {
                FDamageEvent DmgEv;
                Victim->TakeDamage(Arc.damage, DmgEv, GetOwner() ? GetOwner()->GetInstigatorController() : nullptr, GetOwner());
            }
        }
    }
}
