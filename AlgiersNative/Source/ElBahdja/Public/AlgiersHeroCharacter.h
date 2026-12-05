#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CharacterMechanics.h"
#include "AlgiersHeroCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class USmokingComponent;
class UArsenalComponent;
class UMaterialInstanceDynamic;

UCLASS()
class ELBAHDJA_API AAlgiersHeroCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AAlgiersHeroCharacter();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Lacoste")
    void ApplyLacosteOutfitColors(FLinearColor PrimaryEmerald, FLinearColor SecondaryWhite, FLinearColor NavyAccent);

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Vehicle")
    void TryEnterNearestVehicle();

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Vehicle")
    void ExitCurrentVehicle();

    // Virtual touch triggers for iOS / Android builds
    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Input")
    void TriggerToggleSmoke();

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Input")
    void TriggerTakePuff();

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Input")
    void SelectWeaponSlot(int32 SlotIndex);

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|Audio")
    void PlayRandomAlgerianMeme();

    UFUNCTION(BlueprintPure, Category = "ElBahdja|State")
    float GetStaminaPercent() const { return HeroCore.GetState().stamina * 0.01f; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|State")
    float GetHealthPercent() const { return HeroCore.GetState().health * 0.01f; }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Vehicle")
    float VehicleInteractRadiusCm = 360.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Camera")
    float DefaultCameraArmCm = 320.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Camera")
    float AimCameraArmCm = 155.0f;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Components")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Components")
    TObjectPtr<UCameraComponent> FollowCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Components")
    TObjectPtr<USmokingComponent> SmokingComp;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Components")
    TObjectPtr<UArsenalComponent> ArsenalComp;

private:
    void OnMoveForward(float Value);
    void OnMoveRight(float Value);
    void OnTurn(float Value);
    void OnLookUp(float Value);
    void OnSprintStart();
    void OnSprintStop();
    void OnJumpPressed();
    void OnPrimaryAttackStart();
    void OnPrimaryAttackStop();
    void OnAimOrHeavyStart();
    void OnAimOrHeavyStop();
    void OnReloadPressed();
    void OnEquipUnarmed()  { SelectWeaponSlot(0); }
    void OnEquipKrondari() { SelectWeaponSlot(1); }
    void OnEquipPistol()   { SelectWeaponSlot(2); }
    void OnCycleTimeOfDay();

    ElBahdja::Core::HeroControllerCore HeroCore;
    ElBahdja::Core::HeroInput PendingInput;
    ElBahdja::Core::AlgiersDistrict LastDistrict = ElBahdja::Core::AlgiersDistrict::RiadhElFeth;
    uint32 MemeCycleCounter = 0;

    UPROPERTY()
    TObjectPtr<APawn> ActiveVehiclePawn;

    UPROPERTY()
    TObjectPtr<UMaterialInstanceDynamic> LacosteJacketMID;
};
