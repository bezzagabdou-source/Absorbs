#include "AlgerianCarPawn.h"
#include "ElBahdjaModule.h"
#include "ElBahdjaGameMode.h"
#include "AlgiersHeroCharacter.h"
#include "AlgerianAudioSubsystem.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/StaticMesh.h"

namespace
{
    ElBahdja::Core::CarSpec ResolveCarSpec(EAlgerianCarType Type)
    {
        const auto Catalog = ElBahdja::Core::GetAlgerianCarCatalog();
        const size_t Idx = static_cast<size_t>(Type);
        return (Idx < Catalog.size()) ? Catalog[Idx] : Catalog.front();
    }

    const TCHAR* ResolveCarMeshPath(EAlgerianCarType Type)
    {
        switch (Type)
        {
        case EAlgerianCarType::RenaultSymbolTaxi:     return TEXT("/Game/Models/Car_RenaultSymbolTaxi.Car_RenaultSymbolTaxi");
        case EAlgerianCarType::RenaultSymbolCivilian: return TEXT("/Game/Models/Car_RenaultSymbolCiv.Car_RenaultSymbolCiv");
        case EAlgerianCarType::VWGolf7GTI:            return TEXT("/Game/Models/Car_Golf7GTI.Car_Golf7GTI");
        case EAlgerianCarType::RenaultClio4GT:        return TEXT("/Game/Models/Car_Clio4GT.Car_Clio4GT");
        case EAlgerianCarType::Peugeot208Allure:      return TEXT("/Game/Models/Car_Peugeot208.Car_Peugeot208");
        case EAlgerianCarType::DaciaSanderoStepway:   return TEXT("/Game/Models/Car_SanderoStepway.Car_SanderoStepway");
        case EAlgerianCarType::HyundaiAccentRB:       return TEXT("/Game/Models/Car_RenaultSymbolCiv.Car_RenaultSymbolCiv");
        }
        return TEXT("/Game/Models/Car_RenaultSymbolTaxi.Car_RenaultSymbolTaxi");
    }
}

AAlgerianCarPawn::AAlgerianCarPawn()
    : Simulator(ResolveCarSpec(EAlgerianCarType::RenaultSymbolTaxi))
{
    PrimaryActorTick.bCanEverTick = true;

    RootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RootPivot"));
    RootComponent = RootPivot;

    BodyMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CarBodyMesh"));
    BodyMesh->SetupAttachment(RootPivot);

    const TCHAR* WheelNames[4] = { TEXT("WheelFL"), TEXT("WheelFR"), TEXT("WheelRL"), TEXT("WheelRR") };
    for (int32 i = 0; i < 4; ++i)
    {
        WheelMeshes[i] = CreateDefaultSubobject<UStaticMeshComponent>(WheelNames[i]);
        WheelMeshes[i]->SetupAttachment(RootPivot);
    }

    TaxiRoofSignMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TaxiRoofSignMesh"));
    TaxiRoofSignMesh->SetupAttachment(BodyMesh);
    TaxiRoofSignMesh->SetRelativeLocation(FVector(0.0f, 0.0f, 152.0f));
    TaxiRoofSignMesh->SetVisibility(false);

    HeadlightLeft = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightL"));
    HeadlightLeft->SetupAttachment(BodyMesh);
    HeadlightLeft->SetRelativeLocation(FVector(205.0f, -62.0f, 68.0f));
    HeadlightLeft->SetIntensity(26000.0f);
    HeadlightLeft->SetAttenuationRadius(4500.0f);

    HeadlightRight = CreateDefaultSubobject<USpotLightComponent>(TEXT("HeadlightR"));
    HeadlightRight->SetupAttachment(BodyMesh);
    HeadlightRight->SetRelativeLocation(FVector(205.0f, 62.0f, 68.0f));
    HeadlightRight->SetIntensity(26000.0f);
    HeadlightRight->SetAttenuationRadius(4500.0f);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootPivot);
    CameraBoom->TargetArmLength = 540.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 175.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraLagSpeed = 12.0f;
    CameraBoom->CameraRotationLagSpeed = 6.5f;

    ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
    ChaseCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    ChaseCamera->FieldOfView = 78.0f;

    EngineAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("CarEngineAudio"));
    EngineAudioComp->SetupAttachment(BodyMesh);
    EngineAudioComp->bAutoActivate = false;
}

void AAlgerianCarPawn::BeginPlay()
{
    Super::BeginPlay();
}

void AAlgerianCarPawn::ConfigureCarModel(EAlgerianCarType InType, const ElBahdja::Core::Vec3& CorePos, float YawRad)
{
    CarType = InType;
    const auto Spec = ResolveCarSpec(InType);
    Simulator = ElBahdja::Core::CarSimulator(Spec);
    if (const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>())
    {
        Simulator.Reset(CorePos, YawRad, GM->GetWorldData());
        SetActorLocation(ElBahdja::UEBridge::CoreToUE(Simulator.GetState().position));
        SetActorRotation(FRotator(0.0f, ElBahdja::UEBridge::CoreYawToUEDeg(YawRad), 0.0f));
    }
    if (UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, ResolveCarMeshPath(InType)))
    {
        BodyMesh->SetStaticMesh(Mesh);
    }
    TaxiRoofSignMesh->SetVisibility(Spec.isTaxi);
}

void AAlgerianCarPawn::SetDriver(AAlgiersHeroCharacter* InDriver)
{
    CurrentDriver = InDriver;
    ControlInput = ElBahdja::Core::VehicleControlInput{};
    if (CurrentDriver)
    {
        if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::EnterTaxiOrCar, 0);
        }
    }
}

void AAlgerianCarPawn::RequestExitCar()
{
    if (!CurrentDriver) return;
    APlayerController* PC = Cast<APlayerController>(GetController());
    AAlgiersHeroCharacter* Ref = CurrentDriver;
    CurrentDriver = nullptr;
    ControlInput = ElBahdja::Core::VehicleControlInput{};
    ControlInput.handbrake = true;

    Ref->ExitCurrentVehicle();
    if (PC) PC->Possess(Ref);
}

void AAlgerianCarPawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>();
    if (!GM) return;

    ElBahdja::Core::VehicleControlInput StepIn = ControlInput;
    if (!CurrentDriver)
    {
        StepIn.throttle = 0.0f;
        StepIn.steer = 0.0f;
        StepIn.brake = 0.45f;
        StepIn.handbrake = true;
    }

    Simulator.Step(StepIn, GM->GetWorldData(), DeltaTime);
    const auto& St = Simulator.GetState();
    const auto& Spec = Simulator.GetSpec();

    SetActorLocation(ElBahdja::UEBridge::CoreToUE(St.position));
    SetActorRotation(FRotator(
        FMath::RadiansToDegrees(St.terrainPitchRad),
        ElBahdja::UEBridge::CoreYawToUEDeg(St.yawRad),
        FMath::RadiansToDegrees(St.terrainRollRad)));

    // Weight-transfer body roll & brake dive
    BodyMesh->SetRelativeRotation(FRotator(
        FMath::RadiansToDegrees(St.bodyPitchRad),
        0.0f,
        FMath::RadiansToDegrees(St.bodyRollRad)));

    // Update all 4 wheel suspension heights, Ackermann steering & rotation
    for (int32 i = 0; i < 4; ++i)
    {
        const auto& W = St.wheels[static_cast<size_t>(i)];
        const float LiftCm = W.compression01 * Spec.suspensionTravelM * 100.0f;
        WheelMeshes[i]->SetRelativeLocation(FVector(-W.localAnchor.z * 100.0f, W.localAnchor.x * 100.0f, Spec.wheelRadiusM * 100.0f + LiftCm));
        WheelMeshes[i]->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(W.spinRad), FMath::RadiansToDegrees(W.steerRad), 0.0f));
    }

    HeadlightLeft->SetVisibility(St.headlightsOn);
    HeadlightRight->SetVisibility(St.headlightsOn);

    if (EngineAudioComp && EngineAudioComp->IsPlaying())
    {
        const bool bGTI = (CarType == EAlgerianCarType::VWGolf7GTI);
        const auto Ac = ElBahdja::Core::AlgerianAudioBank::ComputeCarAcoustics(St.engineRPM, StepIn.throttle, bGTI, StepIn.throttle < 0.05f);
        EngineAudioComp->SetPitchMultiplier(FMath::Clamp(Ac.primaryFreqHz / 65.0f, 0.55f, 2.4f));
        EngineAudioComp->SetVolumeMultiplier(Ac.masterGain);
    }

    if (CurrentDriver && St.collidedThisStep && St.impactSpeedMs > 6.5f)
    {
        if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::VehicleCollision, 0);
        }
    }
}

void AAlgerianCarPawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("Throttle"), this, &AAlgerianCarPawn::OnThrottle);
    PlayerInputComponent->BindAxis(TEXT("Brake"), this, &AAlgerianCarPawn::OnBrake);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AAlgerianCarPawn::OnSteer);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AAlgerianCarPawn::OnTurnCam);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AAlgerianCarPawn::OnLookUpCam);

    PlayerInputComponent->BindAction(TEXT("EnterExitVehicle"), IE_Pressed, this, &AAlgerianCarPawn::RequestExitCar);
    PlayerInputComponent->BindAction(TEXT("Handbrake"), IE_Pressed, this, &AAlgerianCarPawn::OnHandbrakePressed);
    PlayerInputComponent->BindAction(TEXT("Handbrake"), IE_Released, this, &AAlgerianCarPawn::OnHandbrakeReleased);
    PlayerInputComponent->BindAction(TEXT("Horn"), IE_Pressed, this, &AAlgerianCarPawn::OnHornPressed);
    PlayerInputComponent->BindAction(TEXT("PlayMemeWheel"), IE_Pressed, this, &AAlgerianCarPawn::OnPlayMeme);
}

void AAlgerianCarPawn::OnTurnCam(float V)   { AddControllerYawInput(V); }
void AAlgerianCarPawn::OnLookUpCam(float V) { AddControllerPitchInput(V); }

void AAlgerianCarPawn::OnHornPressed()
{
    if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
    {
        Audio->PlayCueById(TEXT("sfx_horn_dz"), true, GetActorLocation());
    }
}

void AAlgerianCarPawn::OnPlayMeme()
{
    if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
    {
        Audio->PlayNextAlgerianMeme();
    }
}
