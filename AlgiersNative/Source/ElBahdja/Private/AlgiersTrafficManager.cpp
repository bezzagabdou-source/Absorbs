#include "AlgiersTrafficManager.h"
#include "ElBahdjaModule.h"
#include "ElBahdjaGameMode.h"
#include "AlgerianAudioSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Kismet/GameplayStatics.h"

AAlgiersTrafficManager::AAlgiersTrafficManager()
{
    PrimaryActorTick.bCanEverTick = true;

    TrafficCarInstances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("TrafficCarInstances"));
    RootComponent = TrafficCarInstances;
    TrafficCarInstances->NumCustomDataFloats = 3; // Per-instance vivid Algerian car paint RGB

    if (UStaticMesh* M = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Models/Car_RenaultSymbolCiv.Car_RenaultSymbolCiv")))
    {
        TrafficCarBodyMesh = M;
        TrafficCarInstances->SetStaticMesh(M);
    }
}

void AAlgiersTrafficManager::InitializeTraffic(const ElBahdja::Core::AlgiersWorldData& WorldData, int32 Count)
{
    TrafficCore.Initialize(WorldData, FMath::Clamp(Count, 1, 96));
    TrafficCarInstances->ClearInstances();

    const auto& Agents = TrafficCore.GetAgents();
    for (size_t i = 0; i < Agents.size(); ++i)
    {
        const auto& Ag = Agents[i];
        const FTransform T(
            FRotator(FMath::RadiansToDegrees(Ag.pitchRad), ElBahdja::UEBridge::CoreYawToUEDeg(Ag.yawRad), 0.0f),
            ElBahdja::UEBridge::CoreToUE(Ag.position));
        const int32 Idx = TrafficCarInstances->AddInstance(T);
        TrafficCarInstances->SetCustomDataValue(Idx, 0, Ag.paintColor.r);
        TrafficCarInstances->SetCustomDataValue(Idx, 1, Ag.paintColor.g);
        TrafficCarInstances->SetCustomDataValue(Idx, 2, Ag.paintColor.b);
    }
    bInitialized = true;
}

void AAlgiersTrafficManager::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (!bInitialized) return;

    const AElBahdjaGameMode* GM = GetWorld()->GetAuthGameMode<AElBahdjaGameMode>();
    if (!GM) return;

    ElBahdja::Core::Vec3 PlayerPos{0.0f, 42.0f, 42.0f};
    if (APawn* P = UGameplayStatics::GetPlayerPawn(GetWorld(), 0))
    {
        PlayerPos = ElBahdja::UEBridge::UEToCore(P->GetActorLocation());
    }

    TrafficCore.Step(GM->GetWorldData(), PlayerPos, DeltaTime, HonkingIdsBuffer);

    const auto& Agents = TrafficCore.GetAgents();
    for (size_t i = 0; i < Agents.size(); ++i)
    {
        const auto& Ag = Agents[i];
        const FTransform T(
            FRotator(FMath::RadiansToDegrees(Ag.pitchRad), ElBahdja::UEBridge::CoreYawToUEDeg(Ag.yawRad), 0.0f),
            ElBahdja::UEBridge::CoreToUE(Ag.position));
        TrafficCarInstances->UpdateInstanceTransform(static_cast<int32>(i), T, true, (i + 1 == Agents.size()), true);
    }

    if (!HonkingIdsBuffer.empty())
    {
        if (auto* Audio = GetGameInstance()->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            const int FirstId = HonkingIdsBuffer.front();
            for (const auto& Ag : Agents)
            {
                if (Ag.id == FirstId)
                {
                    const FVector HonkLoc = ElBahdja::UEBridge::CoreToUE(Ag.position);
                    Audio->PlayCueById(TEXT("sfx_horn_dz"), true, HonkLoc);
                    Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::TrafficHonkReaction, static_cast<uint32>(FirstId));
                    break;
                }
            }
        }
    }
}
