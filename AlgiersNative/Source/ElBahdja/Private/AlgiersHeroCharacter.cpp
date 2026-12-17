#include "AlgiersHeroCharacter.h"
#include "ElBahdjaModule.h"
#include "ElBahdjaGameMode.h"
#include "SmokingComponent.h"
#include "ArsenalComponent.h"
#include "TMAXMotorcyclePawn.h"
#include "AlgerianCarPawn.h"
#include "AlgerianAudioSubsystem.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EngineUtils.h"

AAlgiersHeroCharacter::AAlgiersHeroCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(36.0f, 89.0f);

    bUseControllerRotationYaw = false;
    CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
    CameraBoom->SetupAttachment(RootComponent);
    CameraBoom->TargetArmLength = DefaultCameraArmCm;
    CameraBoom->SocketOffset = FVector(0.0f, 45.0f, 65.0f);
    CameraBoom->bUsePawnControlRotation = true;
    CameraBoom->bEnableCameraLag = true;
    CameraBoom->CameraLagSpeed = 12.0f;

    FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
    FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
    FollowCamera->bUsePawnControlRotation = false;
    FollowCamera->FieldOfView = 78.0f;

    SmokingComp = CreateDefaultSubobject<USmokingComponent>(TEXT("SmokingComponent"));
    ArsenalComp = CreateDefaultSubobject<UArsenalComponent>(TEXT("ArsenalComponent"));
}

void AAlgiersHeroCharacter::BeginPlay()
{
    Super::BeginPlay();

    const ElBahdja::Core::Vec3 SpawnPos{0.0f, 42.0f, 42.0f}; // Facing monumental Maqam Echahid!
    if (const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>())
    {
        HeroCore.Reset(SpawnPos, 0.0f, GM->GetWorldData());
        SetActorLocation(ElBahdja::UEBridge::CoreToUE(HeroCore.GetState().position) + FVector(0.0f, 0.0f, 89.0f));
    }

    if (SmokingComp) SmokingComp->InitializeVisualAttachments(GetMesh(), GetMesh());
    if (ArsenalComp) ArsenalComp->InitializeWeaponSockets(GetMesh());

    // Apply vivid signature Lacoste emerald green / white / navy tracksuit preset
    ApplyLacosteOutfitColors(
        FLinearColor(0.0f, 0.34f, 0.14f),
        FLinearColor(0.95f, 0.96f, 0.98f),
        FLinearColor(0.02f, 0.08f, 0.24f));
}

void AAlgiersHeroCharacter::ApplyLacosteOutfitColors(FLinearColor PrimaryEmerald, FLinearColor SecondaryWhite, FLinearColor NavyAccent)
{
    if (!GetMesh() || GetMesh()->GetNumMaterials() == 0) return;
    if (!LacosteJacketMID)
    {
        LacosteJacketMID = GetMesh()->CreateAndSetMaterialInstanceDynamic(0);
    }
    if (LacosteJacketMID)
    {
        LacosteJacketMID->SetVectorParameterValue(TEXT("PrimaryColor"), PrimaryEmerald);
        LacosteJacketMID->SetVectorParameterValue(TEXT("SecondaryColor"), SecondaryWhite);
        LacosteJacketMID->SetVectorParameterValue(TEXT("AccentStripeColor"), NavyAccent);
    }
}

void AAlgiersHeroCharacter::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>();
    if (!GM) return;

    if (Controller)
    {
        const FRotator CtrlRot = Controller->GetControlRotation();
        PendingInput.cameraYawRad   = FMath::DegreesToRadians(CtrlRot.Yaw);
        PendingInput.cameraPitchRad = FMath::DegreesToRadians(CtrlRot.Pitch);
    }

    ElBahdja::Core::SmokingEvents SmokeEv;
    ElBahdja::Core::CombatEvents  CombatEv;
    HeroCore.Step(PendingInput, GM->GetWorldData(), DeltaTime, SmokeEv, CombatEv);

    // Clear one-shot edge-triggered button flags
    PendingInput.jumpPressed = false;
    PendingInput.toggleSmoke = false;
    PendingInput.takePuffPressed = false;
    PendingInput.reloadPressed = false;
    PendingInput.requestWeaponSlot = -1;

    const auto& St = HeroCore.GetState();
    if (!ActiveVehiclePawn)
    {
        SetActorLocation(ElBahdja::UEBridge::CoreToUE(St.position) + FVector(0.0f, 0.0f, 89.0f));
        SetActorRotation(FRotator(0.0f, ElBahdja::UEBridge::CoreYawToUEDeg(St.yawRad), 0.0f));
    }

    // Smooth ADS shoulder camera zoom & subtle recoil kick
    CameraBoom->TargetArmLength = FMath::Lerp(DefaultCameraArmCm, AimCameraArmCm, St.arsenal.adsBlend01);
    FollowCamera->FieldOfView   = FMath::Lerp(78.0f, 58.0f, St.arsenal.adsBlend01);

    // Sync smoking & weapon visual/audio/VFX components
    if (SmokingComp)
    {
        TArray<ElBahdja::Core::SmokeParticle3D> EmptyBridge;
        SmokingComp->SyncFromCoreState(St.smoking, SmokeEv, EmptyBridge);
    }
    if (ArsenalComp)
    {
        ArsenalComp->SyncFromCoreState(St.arsenal, CombatEv);
    }

    // Trigger contextual Algiers neighborhood dialogue when entering iconic districts!
    const auto NowDist = GM->GetWorldData().QueryDistrict(St.position.x, St.position.z);
    if (NowDist != LastDistrict)
    {
        LastDistrict = NowDist;
        if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            if (NowDist == ElBahdja::Core::AlgiersDistrict::RiadhElFeth)
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::PassMaqamEchahid, 0);
            else if (NowDist == ElBahdja::Core::AlgiersDistrict::CasbahLowerStairs)
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::EnterCasbahAlley, 0);
            else if (NowDist == ElBahdja::Core::AlgiersDistrict::BelouizdadBelcourt)
                Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::EnterCafeElBahdja, 0);
        }
    }
}

void AAlgiersHeroCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);

    PlayerInputComponent->BindAxis(TEXT("MoveForward"), this, &AAlgiersHeroCharacter::OnMoveForward);
    PlayerInputComponent->BindAxis(TEXT("MoveRight"), this, &AAlgiersHeroCharacter::OnMoveRight);
    PlayerInputComponent->BindAxis(TEXT("Turn"), this, &AAlgiersHeroCharacter::OnTurn);
    PlayerInputComponent->BindAxis(TEXT("LookUp"), this, &AAlgiersHeroCharacter::OnLookUp);

    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Pressed, this, &AAlgiersHeroCharacter::OnSprintStart);
    PlayerInputComponent->BindAction(TEXT("Sprint"), IE_Released, this, &AAlgiersHeroCharacter::OnSprintStop);
    PlayerInputComponent->BindAction(TEXT("Jump"), IE_Pressed, this, &AAlgiersHeroCharacter::OnJumpPressed);
    PlayerInputComponent->BindAction(TEXT("EnterExitVehicle"), IE_Pressed, this, &AAlgiersHeroCharacter::TryEnterNearestVehicle);
    PlayerInputComponent->BindAction(TEXT("ToggleSmoke"), IE_Pressed, this, &AAlgiersHeroCharacter::TriggerToggleSmoke);
    PlayerInputComponent->BindAction(TEXT("TakePuff"), IE_Pressed, this, &AAlgiersHeroCharacter::TriggerTakePuff);
    PlayerInputComponent->BindAction(TEXT("EquipUnarmed"), IE_Pressed, this, &AAlgiersHeroCharacter::OnEquipUnarmed);
    PlayerInputComponent->BindAction(TEXT("EquipKrondari"), IE_Pressed, this, &AAlgiersHeroCharacter::OnEquipKrondari);
    PlayerInputComponent->BindAction(TEXT("EquipPistol"), IE_Pressed, this, &AAlgiersHeroCharacter::OnEquipPistol);
    PlayerInputComponent->BindAction(TEXT("PrimaryAttack"), IE_Pressed, this, &AAlgiersHeroCharacter::OnPrimaryAttackStart);
    PlayerInputComponent->BindAction(TEXT("PrimaryAttack"), IE_Released, this, &AAlgiersHeroCharacter::OnPrimaryAttackStop);
    PlayerInputComponent->BindAction(TEXT("AimOrHeavy"), IE_Pressed, this, &AAlgiersHeroCharacter::OnAimOrHeavyStart);
    PlayerInputComponent->BindAction(TEXT("AimOrHeavy"), IE_Released, this, &AAlgiersHeroCharacter::OnAimOrHeavyStop);
    PlayerInputComponent->BindAction(TEXT("Reload"), IE_Pressed, this, &AAlgiersHeroCharacter::OnReloadPressed);
    PlayerInputComponent->BindAction(TEXT("PlayMemeWheel"), IE_Pressed, this, &AAlgiersHeroCharacter::PlayRandomAlgerianMeme);
    PlayerInputComponent->BindAction(TEXT("CycleTimeOfDay"), IE_Pressed, this, &AAlgiersHeroCharacter::OnCycleTimeOfDay);
}

void AAlgiersHeroCharacter::TryEnterNearestVehicle()
{
    UWorld* World = GetWorld();
    APlayerController* PC = Cast<APlayerController>(GetController());
    if (!World || !PC) return;

    float BestDist = VehicleInteractRadiusCm;
    ATMAXMotorcyclePawn* BestTmax = nullptr;
    AAlgerianCarPawn* BestCar = nullptr;

    for (TActorIterator<ATMAXMotorcyclePawn> It(World); It; ++It)
    {
        const float D = FVector::Dist(GetActorLocation(), It->GetActorLocation());
        if (D < BestDist) { BestDist = D; BestTmax = *It; BestCar = nullptr; }
    }
    for (TActorIterator<AAlgerianCarPawn> It(World); It; ++It)
    {
        const float D = FVector::Dist(GetActorLocation(), It->GetActorLocation());
        if (D < BestDist) { BestDist = D; BestCar = *It; BestTmax = nullptr; }
    }

    if (BestTmax)
    {
        ActiveVehiclePawn = BestTmax;
        HeroCore.BeginMountVehicle(1, true);
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        AttachToComponent(BestTmax->RiderSeatSocket, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
        BestTmax->SetRider(this);
        PC->Possess(BestTmax);
    }
    else if (BestCar)
    {
        ActiveVehiclePawn = BestCar;
        HeroCore.BeginMountVehicle(2, false);
        SetActorHiddenInGame(true);
        GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        BestCar->SetDriver(this);
        PC->Possess(BestCar);
    }
}

void AAlgiersHeroCharacter::ExitCurrentVehicle()
{
    if (!ActiveVehiclePawn) return;
    const FVector ExitUE = ActiveVehiclePawn->GetActorLocation() - ActiveVehiclePawn->GetActorRightVector() * 190.0f;
    DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
    SetActorHiddenInGame(false);
    GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

    if (const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>())
    {
        HeroCore.BeginDismountVehicle(ElBahdja::UEBridge::UEToCore(ExitUE), GM->GetWorldData());
        SetActorLocation(ElBahdja::UEBridge::CoreToUE(HeroCore.GetState().position) + FVector(0.0f, 0.0f, 89.0f));
    }
    ActiveVehiclePawn = nullptr;
}

void AAlgiersHeroCharacter::OnMoveForward(float Value) { PendingInput.moveForward = Value; }
void AAlgiersHeroCharacter::OnMoveRight(float Value)   { PendingInput.moveRight   = Value; }
void AAlgiersHeroCharacter::OnTurn(float Value)        { AddControllerYawInput(Value); }
void AAlgiersHeroCharacter::OnLookUp(float Value)      { AddControllerPitchInput(Value); }
void AAlgiersHeroCharacter::OnSprintStart()            { PendingInput.sprint = true; }
void AAlgiersHeroCharacter::OnSprintStop()             { PendingInput.sprint = false; }
void AAlgiersHeroCharacter::OnJumpPressed()            { PendingInput.jumpPressed = true; }
void AAlgiersHeroCharacter::TriggerToggleSmoke()       { PendingInput.toggleSmoke = true; }
void AAlgiersHeroCharacter::TriggerTakePuff()          { PendingInput.takePuffPressed = true; }
void AAlgiersHeroCharacter::OnPrimaryAttackStart()     { PendingInput.primaryAttack = true; }
void AAlgiersHeroCharacter::OnPrimaryAttackStop()      { PendingInput.primaryAttack = false; }
void AAlgiersHeroCharacter::OnAimOrHeavyStart()        { PendingInput.aimOrHeavy = true; }
void AAlgiersHeroCharacter::OnAimOrHeavyStop()         { PendingInput.aimOrHeavy = false; }
void AAlgiersHeroCharacter::OnReloadPressed()          { PendingInput.reloadPressed = true; }
void AAlgiersHeroCharacter::SelectWeaponSlot(int32 SlotIndex) { PendingInput.requestWeaponSlot = SlotIndex; }

void AAlgiersHeroCharacter::PlayRandomAlgerianMeme()
{
    if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
    {
        Audio->PlayNextAlgerianMeme();
    }
}

void AAlgiersHeroCharacter::OnCycleTimeOfDay()
{
    if (AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>())
    {
        GM->CycleTimeOfDay();
    }
}
