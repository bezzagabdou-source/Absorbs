#include "TMAXMotorcyclePawn.h"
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

ATMAXMotorcyclePawn::ATMAXMotorcyclePawn()
{
    PrimaryActorTick.bCanEverTick = true;

    RootPivot = CreateDefaultSubobject<USceneComponent>(TEXT("RootPivot"));
    RootComponent = RootPivot;

    LeanPivot = CreateDefaultSubobject<USceneComponent>(TEXT("LeanPivot"));
    LeanPivot->SetupAttachment(RootPivot);

    ChassisMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TMAXChassisMesh"));
    ChassisMesh->SetupAttachment(LeanPivot);
    if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Models/YamahaTMAX560.YamahaTMAX560")))
    {
        ChassisMesh->SetStaticMesh(M);
    }

    HandlebarForkMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HandlebarForkMesh"));
    HandlebarForkMesh->SetupAttachment(LeanPivot);
    HandlebarForkMesh->SetRelativeLocation(FVector(74.0f, 0.0f, 78.0f));

    FrontWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FrontWheelMesh"));
    FrontWheelMesh->SetupAttachment(HandlebarForkMesh);
    FrontWheelMesh->SetRelativeLocation(FVector(6.0f, 0.0f, -50.6f));

    RearWheelMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RearWheelMesh"));
    RearWheelMesh->SetupAttachment(LeanPivot);
    RearWheelMesh->SetRelativeLocation(FVector(-78.75f, 0.0f, 28.6f));

    ElectricWindscreenMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ElectricWindscreenMesh"));
    ElectricWindscreenMesh->SetupAttachment(LeanPivot);
    ElectricWindscreenMesh->SetRelativeLocation(FVector(72.0f, 0.0f, 118.0f));

    RiderSeatSocket = CreateDefaultSubobject<USceneComponent>(TEXT("RiderSeatSocket"));
    RiderSeatSocket->SetupAttachment(LeanPivot);
    RiderSeatSocket->SetRelativeLocation(FVector(-12.0f, 0.0f, 80.0f)); // Verified 800 mm seat height

    DualLEDHeadlight = CreateDefaultSubobject<USpotLightComponent>(TEXT("DualLEDHeadlight"));
    DualLEDHeadlight->SetupAttachment(LeanPivot);
    DualLEDHeadlight->SetRelativeLocation(FVector(104.0f, 0.0f, 82.0f));
    DualLEDHeadlight->SetLightColor(FLinearColor(0.92f, 0.96f, 1.0f));
    DualLEDHeadlight->SetIntensity(32000.0f);
    DualLEDHeadlight->SetOuterConeAngle(38.0f);
    DualLEDHeadlight->SetAttenuationRadius(4200.0f);

    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootPivot);
    CameraBoom->TargetArmLength = 355.0f;
    CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 132.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->bEnableCameraRotationLag = true;
    CameraBoom->CameraLagSpeed = 14.0f;
    CameraBoom->CameraRotationLagSpeed = 8.0f;

    ChaseCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("ChaseCamera"));
    ChaseCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    ChaseCamera->FieldOfView = 84.0f;

    EngineAudioComp = CreateDefaultSubobject<UAudioComponent>(TEXT("TMAXEngineAudio"));
    EngineAudioComp->SetupAttachment(LeanPivot);
    EngineAudioComp->bAutoActivate = false;
}

void ATMAXMotorcyclePawn::BeginPlay()
{
    Super::BeginPlay();
}

void ATMAXMotorcyclePawn::InitializeAtWorldLocation(const ElBahdja::Core::Vec3& CorePos, float YawRad)
{
    if (const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>())
    {
        Simulator.Reset(CorePos, YawRad, GM->GetWorldData());
        SetActorLocation(ElBahdja::UEBridge::CoreToUE(Simulator.GetState().position));
        SetActorRotation(FRotator(0.0f, ElBahdja::UEBridge::CoreYawToUEDeg(YawRad), 0.0f));
    }
}

void ATMAXMotorcyclePawn::SetRider(AAlgiersHeroCharacter* InRider)
{
    CurrentRider = InRider;
    ControlInput = ElBahdja::Core::VehicleControlInput{};
    if (CurrentRider)
    {
        if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::MountTMAX, 0);
        }
    }
}

void ATMAXMotorcyclePawn::RequestDismount()
{
    if (!CurrentRider) return;
    APlayerController* PC = Cast<APlayerController>(GetController());
    AAlgiersHeroCharacter* RiderRef = CurrentRider;
    CurrentRider = nullptr;
    ControlInput = ElBahdja::Core::VehicleControlInput{};
    ControlInput.brake = 0.6f;

    RiderRef->ExitCurrentVehicle();
    if (PC) PC->Possess(RiderRef);
}

void ATMAXMotorcyclePawn::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>();
    if (!GM) return;

    ElBahdja::Core::VehicleControlInput StepInput = ControlInput;
    if (!CurrentRider)
    {
        StepInput.throttle = 0.0f;
        StepInput.steer = 0.0f;
        StepInput.brake = 0.55f; // Sidestand / parking brake engaged
    }

    Simulator.Step(StepInput, GM->GetWorldData(), DeltaTime);
    const auto& St = Simulator.GetState();

    SetActorLocation(ElBahdja::UEBridge::CoreToUE(St.position));
    SetActorRotation(FRotator(
        FMath::RadiansToDegrees(St.pitchRad),
        ElBahdja::UEBridge::CoreYawToUEDeg(St.yawRad),
        0.0f));

    // Smooth dynamic lean roll angle (up to 46 deg) in curves + wheelie pitch
    LeanPivot->SetRelativeRotation(FRotator(0.0f, 0.0f, FMath::RadiansToDegrees(St.leanRad)));

    // Inverted KYB front fork compression & counter-steer visual
    HandlebarForkMesh->SetRelativeRotation(FRotator(0.0f, FMath::RadiansToDegrees(St.steerVisualRad), 0.0f));
    FrontWheelMesh->SetRelativeLocation(FVector(6.0f, 0.0f, -50.6f + St.frontForkCompM * 100.0f));
    FrontWheelMesh->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(St.frontWheelSpinRad), 0.0f, 0.0f));
    RearWheelMesh->SetRelativeLocation(FVector(-78.75f, 0.0f, 28.6f + St.rearShockCompM * 100.0f));
    RearWheelMesh->SetRelativeRotation(FRotator(-FMath::RadiansToDegrees(St.rearWheelSpinRad), 0.0f, 0.0f));

    // 110 mm Tech MAX electric windscreen lift
    ElectricWindscreenMesh->SetRelativeLocation(FVector(72.0f, 0.0f, 118.0f + St.windscreenLift01 * 11.0f));
    DualLEDHeadlight->SetVisibility(St.headlightsOn);

    // Dynamic speed-responsive chase camera FOV for visceral 4K velocity feel
    const float SpeedFrac = FMath::Clamp(St.speedKmh / 165.0f, 0.0f, 1.0f);
    ChaseCamera->FieldOfView = FMath::Lerp(82.0f, 102.0f, SpeedFrac);

    // Real-time acoustic pitch scaling for 562cc 360-degree parallel twin
    if (EngineAudioComp && EngineAudioComp->IsPlaying())
    {
        const auto Ac = ElBahdja::Core::AlgerianAudioBank::ComputeTMAXAcoustics(
            St.engineRPM, StepInput.throttle, St.speedKmh, StepInput.throttle < 0.05f);
        EngineAudioComp->SetPitchMultiplier(FMath::Clamp(Ac.primaryFreqHz / 40.0f, 0.55f, 2.65f));
        EngineAudioComp->SetVolumeMultiplier(Ac.masterGain);
    }

    // Celebrate TMAX wheelie or react to hard impacts with authentic Algerian lines
    if (CurrentRider)
    {
        const float Now = GetWorld()->GetTimeSeconds();
        if (St.wheelieAngleRad > ElBahdja::Core::DegToRad(14.0f) && Now - LastWheelieVoiceTime > 12.0f)
        {
            LastWheelieVoiceTime = Now;
            if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
            {
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::TMAXWheelie, 0);
            }
        }
        if (St.collidedThisStep && St.impactSpeedMs > 5.5f)
        {
            if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
            {
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::VehicleCollision, 0);
            }
        }
    }
}

void ATMAXMotorcyclePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
    PlayerInputComponent->BindAxis(TEXT("Throttle"), this, &ATMAXMotorcyclePawn::OnThrottle);
    PlayerInputComponent->BindAxis(TEXT("Brake"), this, &ATMAXMotorcyclePawn::OnBrake);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &ATMAXMotorcyclePawn::OnSteer);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &ATMAXMotorcyclePawn::OnTurnCam);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &ATMAXMotorcyclePawn::OnLookUpCam);

    PlayerInputComponent->BindAction(TEXT("EnterExitVehicle"), IE_Pressed, this, &ATMAXMotorcyclePawn::RequestDismount);
    PlayerInputComponent->BindAction(TEXT("Handbrake"), IE_Pressed, this, &ATMAXMotorcyclePawn::OnHandbrakePressed);
    PlayerInputComponent->BindAction(TEXT("Handbrake"), IE_Released, this, &ATMAXMotorcyclePawn::OnHandbrakeReleased);
    PlayerInputComponent->BindAction(TEXT("Wheelie"), IE_Pressed, this, &ATMAXMotorcyclePawn::OnWheeliePressed);
    PlayerInputComponent->BindAction(TEXT("Wheelie"), IE_Released, this, &ATMAXMotorcyclePawn::OnWheelieReleased);
    PlayerInputComponent->BindAction(TEXT("Horn"), IE_Pressed, this, &ATMAXMotorcyclePawn::OnHornPressed);
    PlayerInputComponent->BindAction(TEXT("PlayMemeWheel"), IE_Pressed, this, &ATMAXMotorcyclePawn::OnPlayMeme);
}

void ATMAXMotorcyclePawn::OnTurnCam(float V)   { AddControllerYawInput(V); }
void ATMAXMotorcyclePawn::OnLookUpCam(float V) { AddControllerPitchInput(V); }

void ATMAXMotorcyclePawn::OnHornPressed()
{
    if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
    {
        Audio->PlayCueById(TEXT("sfx_tmax_beep"), true, GetActorLocation());
    }
}

void ATMAXMotorcyclePawn::OnPlayMeme()
{
    if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
    {
        Audio->PlayNextAlgerianMeme();
    }
}
