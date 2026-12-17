#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterMechanics.h"
#include "ArsenalComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class UPointLightComponent;
class UNiagaraSystem;

UCLASS(ClassGroup=(ElBahdja), meta=(BlueprintSpawnableComponent))
class ELBAHDJA_API UArsenalComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UArsenalComponent();

    void InitializeWeaponSockets(USceneComponent* RightHandSocket);
    void SyncFromCoreState(
        const ElBahdja::Core::ArsenalStatus& Status,
        const ElBahdja::Core::CombatEvents& Events);

    // Imported from Content/Models/Weapon_Krondari.glb & Weapon_Pistol9mm.glb
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMesh> KrondariHandleMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMesh> KrondariBladeMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMesh> Pistol9mmMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|VFX")
    TObjectPtr<UNiagaraSystem> MuzzleFlashVFX;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|VFX")
    TObjectPtr<UNiagaraSystem> ImpactSparkVFX;

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Weapons")
    int32 GetActiveSlotIndex() const { return ActiveSlotIndex; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Weapons")
    int32 GetPistolMagAmmo() const { return CachedMagAmmo; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Weapons")
    int32 GetPistolReserveAmmo() const { return CachedReserveAmmo; }

protected:
    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMeshComponent> KrondariHandleComp;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMeshComponent> KrondariBladeComp;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Weapons")
    TObjectPtr<UStaticMeshComponent> PistolComp;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Weapons")
    TObjectPtr<UPointLightComponent> MuzzleFlashLight;

private:
    void ExecuteBallisticLineTrace(const ElBahdja::Core::BallisticShot& Shot);
    void ExecuteKrondariMeleeSweep(const ElBahdja::Core::MeleeSwingArc& Arc);

    int32 ActiveSlotIndex = 0;
    int32 CachedMagAmmo = 15;
    int32 CachedReserveAmmo = 90;
};
