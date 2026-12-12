#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "VehiclePhysics.h"
#include "AlgerianCarPawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UAudioComponent;
class AAlgiersHeroCharacter;

UENUM(BlueprintType)
enum class EAlgerianCarType : uint8
{
    RenaultSymbolTaxi     UMETA(DisplayName = "Renault Symbol DZ Taxi"),
    RenaultSymbolCivilian UMETA(DisplayName = "Renault Symbol Civilian"),
    VWGolf7GTI            UMETA(DisplayName = "VW Golf 7 GTI"),
    RenaultClio4GT        UMETA(DisplayName = "Renault Clio 4 GT-Line"),
    Peugeot208Allure      UMETA(DisplayName = "Peugeot 208 Allure"),
    DaciaSanderoStepway   UMETA(DisplayName = "Dacia Sandero Stepway"),
    HyundaiAccentRB       UMETA(DisplayName = "Hyundai Accent RB")
};

UCLASS()
class ELBAHDJA_API AAlgerianCarPawn : public APawn
{
    GENERATED_BODY()

public:
    AAlgerianCarPawn();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    void ConfigureCarModel(EAlgerianCarType InType, const ElBahdja::Core::Vec3& CorePos, float YawRad);
    void SetDriver(AAlgiersHeroCharacter* InDriver);
    void RequestExitCar();

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Car")
    float GetSpeedKmh() const { return Simulator.GetState().speedKmh; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Car")
    int32 GetCurrentGear() const { return Simulator.GetState().gear; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Car")
    float GetEngineRPM() const { return Simulator.GetState().engineRPM; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|Car")
    FString GetWilayaPlate() const { return UTF8_TO_TCHAR(Simulator.GetState().plate.formatted.c_str()); }

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Car")
    EAlgerianCarType CarType = EAlgerianCarType::RenaultSymbolTaxi;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<USceneComponent> RootPivot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<UStaticMeshComponent> BodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<UStaticMeshComponent> WheelMeshes[4];

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<UStaticMeshComponent> TaxiRoofSignMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<USpotLightComponent> HeadlightLeft;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<USpotLightComponent> HeadlightRight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<UCameraComponent> ChaseCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Car")
    TObjectPtr<UAudioComponent> EngineAudioComp;

private:
    void OnThrottle(float V) { ControlInput.throttle = FMath::Clamp(V, 0.0f, 1.0f); }
    void OnBrake(float V)    { ControlInput.brake    = FMath::Clamp(V, 0.0f, 1.0f); }
    void OnSteer(float V)    { ControlInput.steer    = FMath::Clamp(V, -1.0f, 1.0f); }
    void OnTurnCam(float V);
    void OnLookUpCam(float V);
    void OnHandbrakePressed()  { ControlInput.handbrake = true; }
    void OnHandbrakeReleased() { ControlInput.handbrake = false; }
    void OnHornPressed();
    void OnPlayMeme();

    ElBahdja::Core::CarSimulator Simulator;
    ElBahdja::Core::VehicleControlInput ControlInput;

    UPROPERTY()
    TObjectPtr<AAlgiersHeroCharacter> CurrentDriver;
};
