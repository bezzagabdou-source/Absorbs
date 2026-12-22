#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "CharacterMechanics.h"
#include "SmokingComponent.generated.h"

class UNiagaraSystem;
class UNiagaraComponent;
class UStaticMeshComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;

UCLASS(ClassGroup=(ElBahdja), meta=(BlueprintSpawnableComponent))
class ELBAHDJA_API USmokingComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    USmokingComponent();

    void InitializeVisualAttachments(USceneComponent* RightHandAttach, USceneComponent* HeadAttach);
    void SyncFromCoreState(
        const ElBahdja::Core::SmokingStatus& Status,
        const ElBahdja::Core::SmokingEvents& Events,
        const TArray<ElBahdja::Core::SmokeParticle3D>& Particles);

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Smoking")
    bool IsSmokingActive() const { return bIsLit; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Smoking")
    float GetCigaretteRemaining01() const { return Remaining01; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Smoking")
    int32 GetCigarettesInPack() const { return PackCount; }

    // Assign Niagara volumetric 3D smoke systems backed by Shaders/VolumetricSmoke3D.usf
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|VFX")
    TObjectPtr<UNiagaraSystem> TipRibbonSmokeSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|VFX")
    TObjectPtr<UNiagaraSystem> MouthExhaleCloudSystem;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|VFX")
    TObjectPtr<UNiagaraSystem> LighterSparkSystem;

protected:
    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Smoking")
    TObjectPtr<UStaticMeshComponent> CigaretteMesh;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Smoking")
    TObjectPtr<UPointLightComponent> LighterFlameLight;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Smoking")
    TObjectPtr<UPointLightComponent> EmberGlowLight;

    UPROPERTY()
    TObjectPtr<UNiagaraComponent> ActiveTipSmokeComp;

    UPROPERTY()
    TObjectPtr<UNiagaraComponent> ActiveExhaleSmokeComp;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> EmberMID;

private:
    bool  bIsLit = false;
    float Remaining01 = 0.0f;
    int32 PackCount = 20;
};
