#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "AlgiersWorldData.h"
#include "ElBahdjaGameMode.h"
#include "AlgiersWorldGenerator.generated.h"

class UProceduralMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UPostProcessComponent;
class UInstancedStaticMeshComponent;
class UStaticMesh;
class UMaterialInterface;
class UDecalComponent;

UCLASS()
class ELBAHDJA_API AAlgiersWorldGenerator : public AActor
{
    GENERATED_BODY()

public:
    AAlgiersWorldGenerator();

    void BuildAlgiersWorld(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void ApplyAtmospherePreset(EAlgiersTimePreset Preset);

    // Optional imported .glb StaticMeshes (auto-assigned by Tools/ue5_import_algiers.py)
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> MaqamEchahidMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> NeighborhoodMosqueMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> KetchaouaMosqueMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> DjamaaElDjazairSkylineMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> HaussmannBuildingMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> CasbahHouseMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> CafeShopfrontMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> ACUnitMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> PalmTreeMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Assets")
    TObjectPtr<UStaticMesh> LamppostMesh;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Materials")
    TObjectPtr<UMaterialInterface> TerrainMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Materials")
    TObjectPtr<UMaterialInterface> AsphaltMaterial;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Materials")
    TObjectPtr<UMaterialInterface> GraffitiDecalMaterial_ElBahdja;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Materials")
    TObjectPtr<UMaterialInterface> GraffitiDecalMaterial_Dzair16;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Quality")
    int32 TerrainGridResolution = 128;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Quality")
    float VividColorSaturation = 1.24f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ElBahdja|Quality")
    float VividColorContrast = 1.12f;

protected:
    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Terrain")
    TObjectPtr<UProceduralMeshComponent> TerrainMesh;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Roads")
    TObjectPtr<UProceduralMeshComponent> RoadMesh;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Stairs")
    TObjectPtr<UProceduralMeshComponent> StaircaseMesh;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Lighting")
    TObjectPtr<UDirectionalLightComponent> SunLight;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Lighting")
    TObjectPtr<USkyLightComponent> SkyLight;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Lighting")
    TObjectPtr<USkyAtmosphereComponent> SkyAtmosphere;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Lighting")
    TObjectPtr<UExponentialHeightFogComponent> CoastalFog;

    UPROPERTY(VisibleAnywhere, Category = "ElBahdja|Lighting")
    TObjectPtr<UPostProcessComponent> Vivid4KPostProcess;

    UPROPERTY()
    TArray<TObjectPtr<UDecalComponent>> SpawnedGraffitiDecals;

private:
    void GenerateTerrainMesh(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void GenerateRoadRibbons(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void GenerateCasbahAndKetchaouaStairs(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void SpawnLandmarksAndBuildings(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void SpawnAlgiersStreetFoliageAndLights(const ElBahdja::Core::AlgiersWorldData& WorldData);
    void SpawnGraffitiMuralDecal(const ElBahdja::Core::BuildingPlacement& B);
};
