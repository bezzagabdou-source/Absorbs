#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TrafficSimulation.h"
#include "AlgiersTrafficManager.generated.h"

class UInstancedStaticMeshComponent;
class UStaticMesh;

UCLASS()
class ELBAHDJA_API AAlgiersTrafficManager : public AActor
{
    GENERATED_BODY()

public:
    AAlgiersTrafficManager();

    virtual void Tick(float DeltaTime) override;

    void InitializeTraffic(const ElBahdja::Core::AlgiersWorldData& WorldData, int32 Count);

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Traffic")
    TObjectPtr<UStaticMesh> TrafficCarBodyMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ElBahdja|Traffic")
    TObjectPtr<UInstancedStaticMeshComponent> TrafficCarInstances;

private:
    ElBahdja::Core::AlgiersTrafficSimulation TrafficCore;
    std::vector<int> HonkingIdsBuffer;
    bool bInitialized = false;
};
