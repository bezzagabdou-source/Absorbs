#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "VehiclePhysics.h"
#include "TMAXMotorcyclePawn.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UStaticMeshComponent;
class USpotLightComponent;
class UAudioComponent;
class UNiagaraComponent;
class AAlgiersHeroCharacter;

UCLASS()
class ELBAHDJA_API ATMAXMotorcyclePawn : public APawn
{
    GENERATED_BODY()

public:
    ATMAXMotorcyclePawn();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

    void InitializeAtWorldLocation(const ElBahdja::Core::Vec3& CorePos, float YawRad);
    void SetRider(AAlgiersHeroCharacter* InRider);
    void RequestDismount();

    UFUNCTION(BlueprintPure, Category = "ElBahdja|TMAX")
    float GetSpeedKmh() const { return Simulator.GetState().speedKmh; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|TMAX")
    float GetEngineRPM() const { return Simulator.GetState().engineRPM; }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|TMAX")
    float GetLeanAngleDeg() const { return FMath::RadiansToDegrees(Simulator.GetState().leanRad); }

    UFUNCTION(BlueprintPure, Category = "ElBahdja|TMAX")
    FString GetFormattedWilayaPlate() const { return UTF8_TO_TCHAR(Simulator.GetState().plate.formatted.c_str()); }

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<USceneComponent> RootPivot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<USceneComponent> LeanPivot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UStaticMeshComponent> ChassisMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UStaticMeshComponent> HandlebarForkMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UStaticMeshComponent> FrontWheelMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UStaticMeshComponent> RearWheelMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UStaticMeshComponent> ElectricWindscreenMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<USceneComponent> RiderSeatSocket;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<USpotLightComponent> DualLEDHeadlight;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<USpringArmComponent> CameraBoom;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UCameraComponent> ChaseCamera;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|TMAX")
    TObjectPtr<UAudioComponent> EngineAudioComp;

private:
    void OnThrottle(float V) { ControlInput.throttle = FMath::Clamp(V, 0.0f, 1.0f); }
    void OnBrake(float V)    { ControlInput.brake    = FMath::Clamp(V, 0.0f, 1.0f); }
    void OnSteer(float V)    { ControlInput.steer    = FMath::Clamp(V, -1.0f, 1.0f); }
    void OnTurnCam(float V);
    void OnLookUpCam(float V);
    void OnHandbrakePressed()  { ControlInput.handbrake = true; }
    void OnHandbrakeReleased() { ControlInput.handbrake = false; }
    void OnWheeliePressed()    { ControlInput.wheelieLean = true; }
    void OnWheelieReleased()   { ControlInput.wheelieLean = false; }
    void OnHornPressed();
    void OnPlayMeme();

    ElBahdja::Core::TMAXSimulator Simulator;
    ElBahdja::Core::VehicleControlInput ControlInput;
    float LastWheelieVoiceTime = -10.0f;

    UPROPERTY()
    TObjectPtr<AAlgiersHeroCharacter> CurrentRider;
};
