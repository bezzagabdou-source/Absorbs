#include "ElBahdjaGameMode.h"
#include "ElBahdjaModule.h"
#include "AlgiersHeroCharacter.h"
#include "AlgiersWorldGenerator.h"
#include "AlgiersTrafficManager.h"
#include "TMAXMotorcyclePawn.h"
#include "AlgerianCarPawn.h"
#include "AlgerianAudioSubsystem.h"
#include "AlgiersHUDWidget.h"
#include "Engine/World.h"
#include "EngineUtils.h"

AElBahdjaGameMode::AElBahdjaGameMode()
{
    DefaultPawnClass = AAlgiersHeroCharacter::StaticClass();
    HUDClass = AAlgiersHUD::StaticClass();
}

void AElBahdjaGameMode::BeginPlay()
{
    Super::BeginPlay();

    UWorld* World = GetWorld();
    if (!World) return;

    // 1. Spawn or locate the procedural Algiers world generator (Maqam Echahid, mosques, stairs, buildings, graffiti)
    if (bAutoGenerateProceduralWorld)
    {
        for (TActorIterator<AAlgiersWorldGenerator> It(World); It; ++It)
        {
            WorldGenerator = *It;
            break;
        }
        if (!WorldGenerator)
        {
            WorldGenerator = World->SpawnActor<AAlgiersWorldGenerator>(FVector::ZeroVector, FRotator::ZeroRotator);
        }
        if (WorldGenerator)
        {
            WorldGenerator->BuildAlgiersWorld(WorldData);
            WorldGenerator->ApplyAtmospherePreset(CurrentTimePreset);
        }
    }

    // 2. Spawn starter Yamaha TMAX 560 Tech MAX & iconic Algerian street cars right beside Riadh El Feth
    SpawnStarterVehicles();

    // 3. Initialize living Algiers AI street traffic (Renault Symbol taxis, Golf 7 GTI, Clio 4, 208, Sandero)
    TrafficManager = World->SpawnActor<AAlgiersTrafficManager>(FVector::ZeroVector, FRotator::ZeroRotator);
    if (TrafficManager)
    {
        TrafficManager->InitializeTraffic(WorldData, InitialTrafficCount);
    }

    // 4. Greet the player with vivid Algiers coastal ambience & clear Algerian voice greeting
    if (UGameInstance* GI = GetGameInstance())
    {
        if (UAlgerianAudioSubsystem* Audio = GI->GetSubsystem<UAlgerianAudioSubsystem>())
        {
            Audio->PlayCueById(TEXT("amb_algiers_city"));
            Audio->TriggerEvent(ElBahdja::Core::AudioTriggerEvent::GameStart_ElMadania, 0);
        }
    }
}

void AElBahdjaGameMode::SpawnStarterVehicles()
{
    UWorld* World = GetWorld();
    if (!World) return;

    // Yamaha TMAX 560 Tech MAX parked right facing Maqam Echahid on Riadh El Feth esplanade
    const ElBahdja::Core::Vec3 TmaxPos{8.0f, WorldData.SampleTerrainHeight(8.0f, 38.0f), 38.0f};
    HeroTMAX = World->SpawnActor<ATMAXMotorcyclePawn>(ElBahdja::UEBridge::CoreToUE(TmaxPos), FRotator::ZeroRotator);
    if (HeroTMAX)
    {
        HeroTMAX->InitializeAtWorldLocation(TmaxPos, 0.0f);
    }

    // Parked showcase lineup of iconic Algerian street cars
    struct CarSpawnEntry { EAlgerianCarType Type; float X; float Z; float YawDeg; };
    const CarSpawnEntry Lineup[] = {
        { EAlgerianCarType::RenaultSymbolTaxi,   -10.0f,  42.0f,  15.0f },
        { EAlgerianCarType::VWGolf7GTI,           16.0f,  44.0f, -20.0f },
        { EAlgerianCarType::RenaultClio4GT,      -22.0f,  48.0f,  10.0f },
        { EAlgerianCarType::Peugeot208Allure,     26.0f,  34.0f, -35.0f },
        { EAlgerianCarType::DaciaSanderoStepway, -46.0f, -108.0f, 26.0f },
    };

    for (const auto& Entry : Lineup)
    {
        const ElBahdja::Core::Vec3 P{Entry.X, WorldData.SampleTerrainHeight(Entry.X, Entry.Z), Entry.Z};
        AAlgerianCarPawn* Car = World->SpawnActor<AAlgerianCarPawn>(ElBahdja::UEBridge::CoreToUE(P), FRotator::ZeroRotator);
        if (Car)
        {
            Car->ConfigureCarModel(Entry.Type, P, ElBahdja::Core::DegToRad(Entry.YawDeg));
            ParkedHeroCars.Add(Car);
        }
    }
}

void AElBahdjaGameMode::CycleTimeOfDay()
{
    const uint8 Next = (static_cast<uint8>(CurrentTimePreset) + 1) % 3;
    SetTimePreset(static_cast<EAlgiersTimePreset>(Next));
}

void AElBahdjaGameMode::SetTimePreset(EAlgiersTimePreset Preset)
{
    CurrentTimePreset = Preset;
    if (WorldGenerator)
    {
        WorldGenerator->ApplyAtmospherePreset(Preset);
    }
}
