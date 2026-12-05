#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AlgiersWorldData.h"
#include "ElBahdjaGameMode.generated.h"

class AAlgiersWorldGenerator;
class AAlgiersTrafficManager;
class ATMAXMotorcyclePawn;
class AAlgerianCarPawn;

UENUM(BlueprintType)
enum class EAlgiersTimePreset : uint8
{
    VividMidday    UMETA(DisplayName = "Vivid Mediterranean Midday"),
    GoldenSunset   UMETA(DisplayName = "Algiers Bay Golden Hour"),
    BlueEvening    UMETA(DisplayName = "El Madania Night LEDs")
};

UCLASS()
class ELBAHDJA_API AElBahdjaGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    AElBahdjaGameMode();

    virtual void BeginPlay() override;

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|World")
    void CycleTimeOfDay();

    UFUNCTION(BlueprintCallable, Category = "ElBahdja|World")
    void SetTimePreset(EAlgiersTimePreset Preset);

    UFUNCTION(BlueprintPure, Category = "ElBahdja|World")
    EAlgiersTimePreset GetTimePreset() const { return CurrentTimePreset; }

    const ElBahdja::Core::AlgiersWorldData& GetWorldData() const { return WorldData; }

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ElBahdja|Spawning")
    int32 InitialTrafficCount = 24;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ElBahdja|Spawning")
    bool bAutoGenerateProceduralWorld = true;

protected:
    UPROPERTY(BlueprintReadOnly, Category = "ElBahdja|World")
    EAlgiersTimePreset CurrentTimePreset = EAlgiersTimePreset::VividMidday;

    UPROPERTY()
    TObjectPtr<AAlgiersWorldGenerator> WorldGenerator;

    UPROPERTY()
    TObjectPtr<AAlgiersTrafficManager> TrafficManager;

    UPROPERTY()
    TObjectPtr<ATMAXMotorcyclePawn> HeroTMAX;

    UPROPERTY()
    TArray<TObjectPtr<AAlgerianCarPawn>> ParkedHeroCars;

private:
    ElBahdja::Core::AlgiersWorldData WorldData;
    void SpawnStarterVehicles();
};
