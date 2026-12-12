#include "AlgiersWorldGenerator.h"
#include "ElBahdjaModule.h"
#include "ProceduralMeshComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

AAlgiersWorldGenerator::AAlgiersWorldGenerator()
{
    PrimaryActorTick.bCanEverTick = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("WorldRoot"));

    TerrainMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("AlgiersTerrainMesh"));
    TerrainMesh->SetupAttachment(RootComponent);
    TerrainMesh->bUseComplexAsSimpleCollision = true;
    TerrainMesh->SetCastShadow(true);

    RoadMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("AlgiersRoadMesh"));
    RoadMesh->SetupAttachment(RootComponent);
    RoadMesh->bUseComplexAsSimpleCollision = true;

    StaircaseMesh = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("CasbahStaircaseMesh"));
    StaircaseMesh->SetupAttachment(RootComponent);
    StaircaseMesh->bUseComplexAsSimpleCollision = true;

    // Bright, crisp, high-contrast Algerian Mediterranean lighting rig
    SunLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("AlgiersSunLight"));
    SunLight->SetupAttachment(RootComponent);
    SunLight->SetMobility(EComponentMobility::Movable);
    SunLight->bAtmosphereSunLight = true;
    SunLight->SetIntensity(11.5f);
    SunLight->SetLightColor(FLinearColor(1.0f, 0.965f, 0.89f));
    SunLight->SetCastShadows(true);
    SunLight->DynamicShadowDistanceMovableLight = 45000.0f;

    SkyLight = CreateDefaultSubobject<USkyLightComponent>(TEXT("MediterraneanSkyLight"));
    SkyLight->SetupAttachment(RootComponent);
    SkyLight->SetMobility(EComponentMobility::Movable);
    SkyLight->bRealTimeCapture = true;
    SkyLight->SetIntensity(1.35f);

    SkyAtmosphere = CreateDefaultSubobject<USkyAtmosphereComponent>(TEXT("AlgiersSkyAtmosphere"));
    SkyAtmosphere->SetupAttachment(RootComponent);
    // Rich azure Mediterranean Rayleigh scattering
    SkyAtmosphere->SetRayleighScattering(FLinearColor(0.11f, 0.34f, 0.92f));

    CoastalFog = CreateDefaultSubobject<UExponentialHeightFogComponent>(TEXT("AlgiersBayFog"));
    CoastalFog->SetupAttachment(RootComponent);
    CoastalFog->SetFogDensity(0.0018f);
    CoastalFog->SetFogInscatteringColor(FLinearColor(0.42f, 0.72f, 0.98f));

    Vivid4KPostProcess = CreateDefaultSubobject<UPostProcessComponent>(TEXT("Vivid4KPostProcess"));
    Vivid4KPostProcess->SetupAttachment(RootComponent);
    Vivid4KPostProcess->bUnbound = true;

    // Auto-resolve imported static meshes when present in /Game/Models/
    auto TryFindMesh = [](const TCHAR* Path) -> UStaticMesh*
    {
        return LoadObject<UStaticMesh>(nullptr, Path);
    };
    MaqamEchahidMesh           = TryFindMesh(TEXT("/Game/Models/MaqamEchahid.MaqamEchahid"));
    NeighborhoodMosqueMesh     = TryFindMesh(TEXT("/Game/Models/AlgiersMosque.AlgiersMosque"));
    KetchaouaMosqueMesh        = TryFindMesh(TEXT("/Game/Models/KetchaouaMosque.KetchaouaMosque"));
    DjamaaElDjazairSkylineMesh = TryFindMesh(TEXT("/Game/Models/DjamaaElDjazair.DjamaaElDjazair"));
    HaussmannBuildingMesh      = TryFindMesh(TEXT("/Game/Models/AlgiersHaussmannBuilding.AlgiersHaussmannBuilding"));
    CasbahHouseMesh            = TryFindMesh(TEXT("/Game/Models/AlgiersCasbahHouse.AlgiersCasbahHouse"));
    CafeShopfrontMesh          = TryFindMesh(TEXT("/Game/Models/AlgiersCafeElBahdja.AlgiersCafeElBahdja"));
    PalmTreeMesh               = TryFindMesh(TEXT("/Game/Models/Prop_PalmTree.Prop_PalmTree"));
    LamppostMesh               = TryFindMesh(TEXT("/Game/Models/Prop_Lamppost.Prop_Lamppost"));
}

void AAlgiersWorldGenerator::BuildAlgiersWorld(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    GenerateTerrainMesh(WorldData);
    GenerateRoadRibbons(WorldData);
    GenerateCasbahAndKetchaouaStairs(WorldData);
    SpawnLandmarksAndBuildings(WorldData);
    SpawnAlgiersStreetFoliageAndLights(WorldData);
    UE_LOG(LogElBahdja, Log, TEXT("Algiers world built: %d buildings, %d roads, %d staircases."),
           static_cast<int32>(WorldData.GetBuildings().size()),
           static_cast<int32>(WorldData.GetRoads().size()),
           static_cast<int32>(WorldData.GetStaircases().size()));
}

void AAlgiersWorldGenerator::ApplyAtmospherePreset(EAlgiersTimePreset Preset)
{
    if (!SunLight || !Vivid4KPostProcess) return;

    FPostProcessSettings& PP = Vivid4KPostProcess->Settings;
    PP.bOverride_ColorSaturation = true;
    PP.bOverride_ColorContrast = true;
    PP.bOverride_ColorGain = true;
    PP.bOverride_BloomIntensity = true;
    PP.bOverride_VignetteIntensity = true;
    PP.VignetteIntensity = 0.14f;

    switch (Preset)
    {
    case EAlgiersTimePreset::VividMidday:
        SunLight->SetRelativeRotation(FRotator(-48.0f, 38.0f, 0.0f));
        SunLight->SetIntensity(12.2f);
        SunLight->SetLightColor(FLinearColor(1.0f, 0.96f, 0.88f));
        SkyLight->SetIntensity(1.45f);
        CoastalFog->SetFogDensity(0.0014f);
        CoastalFog->SetFogInscatteringColor(FLinearColor(0.38f, 0.72f, 0.99f));
        PP.ColorSaturation = FVector4(VividColorSaturation, VividColorSaturation, VividColorSaturation * 1.04f, 1.0f);
        PP.ColorContrast   = FVector4(VividColorContrast, VividColorContrast, VividColorContrast, 1.0f);
        PP.ColorGain       = FVector4(1.02f, 1.01f, 1.00f, 1.0f);
        PP.BloomIntensity  = 0.42f;
        break;

    case EAlgiersTimePreset::GoldenSunset:
        SunLight->SetRelativeRotation(FRotator(-14.0f, -68.0f, 0.0f));
        SunLight->SetIntensity(8.6f);
        SunLight->SetLightColor(FLinearColor(1.0f, 0.62f, 0.28f));
        SkyLight->SetIntensity(0.95f);
        CoastalFog->SetFogDensity(0.0032f);
        CoastalFog->SetFogInscatteringColor(FLinearColor(0.98f, 0.56f, 0.24f));
        PP.ColorSaturation = FVector4(1.30f, 1.24f, 1.18f, 1.0f);
        PP.ColorContrast   = FVector4(1.16f, 1.14f, 1.12f, 1.0f);
        PP.ColorGain       = FVector4(1.08f, 0.99f, 0.92f, 1.0f);
        PP.BloomIntensity  = 0.75f;
        break;

    case EAlgiersTimePreset::BlueEvening:
        SunLight->SetRelativeRotation(FRotator(-22.0f, 145.0f, 0.0f));
        SunLight->SetIntensity(1.15f);
        SunLight->SetLightColor(FLinearColor(0.45f, 0.64f, 1.0f));
        SkyLight->SetIntensity(0.42f);
        CoastalFog->SetFogDensity(0.0026f);
        CoastalFog->SetFogInscatteringColor(FLinearColor(0.07f, 0.14f, 0.30f));
        PP.ColorSaturation = FVector4(1.22f, 1.20f, 1.28f, 1.0f);
        PP.ColorContrast   = FVector4(1.18f, 1.18f, 1.20f, 1.0f);
        PP.ColorGain       = FVector4(0.96f, 0.98f, 1.06f, 1.0f);
        PP.BloomIntensity  = 0.95f;
        break;
    }
    SkyLight->RecaptureSky();
}

void AAlgiersWorldGenerator::GenerateTerrainMesh(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    const int32 N = FMath::Clamp(TerrainGridResolution, 32, 256);
    const float HalfExt = 460.0f;
    const float Step = (HalfExt * 2.0f) / static_cast<float>(N - 1);

    TArray<FVector> Verts;
    TArray<int32> Tris;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;
    Verts.Reserve(N * N);
    Normals.Reserve(N * N);
    UVs.Reserve(N * N);
    Colors.Reserve(N * N);

    for (int32 iz = 0; iz < N; ++iz)
    {
        const float z = -HalfExt + iz * Step;
        for (int32 ix = 0; ix < N; ++ix)
        {
            const float x = -HalfExt + ix * Step;
            const float y = WorldData.SampleTerrainHeight(x, z);
            const auto nCore = WorldData.SampleTerrainNormal(x, z);
            Verts.Add(ElBahdja::UEBridge::CoreToUE({x, y, z}));
            Normals.Add(FVector(-nCore.z, nCore.x, nCore.y).GetSafeNormal());
            UVs.Add(FVector2D(x * 0.08f, z * 0.08f));

            const auto surf = WorldData.SampleSurfaceType(x, z);
            FColor vc(210, 204, 192);
            switch (surf)
            {
            case ElBahdja::Core::SurfaceType::PlazaMarble:      vc = FColor(242, 234, 214); break;
            case ElBahdja::Core::SurfaceType::Asphalt:          vc = FColor(56, 60, 68);    break;
            case ElBahdja::Core::SurfaceType::CasbahLimestone:  vc = FColor(232, 224, 206); break;
            case ElBahdja::Core::SurfaceType::GardenSoil:       vc = FColor(44, 132, 58);   break;
            case ElBahdja::Core::SurfaceType::BayWater:         vc = FColor(10, 118, 212);  break;
            case ElBahdja::Core::SurfaceType::SpeedBumpRubber:  vc = FColor(248, 202, 18);  break;
            default:                                            vc = FColor(202, 196, 186); break;
            }
            Colors.Add(vc);
        }
    }

    Tris.Reserve((N - 1) * (N - 1) * 6);
    for (int32 iz = 0; iz < N - 1; ++iz)
    {
        for (int32 ix = 0; ix < N - 1; ++ix)
        {
            const int32 i0 = iz * N + ix;
            const int32 i1 = i0 + 1;
            const int32 i2 = i0 + N;
            const int32 i3 = i2 + 1;
            Tris.Add(i0); Tris.Add(i1); Tris.Add(i2);
            Tris.Add(i1); Tris.Add(i3); Tris.Add(i2);
        }
    }

    TerrainMesh->CreateMeshSection(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), true);
    if (TerrainMaterial) TerrainMesh->SetMaterial(0, TerrainMaterial);
}

void AAlgiersWorldGenerator::GenerateRoadRibbons(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    TArray<FVector> Verts;
    TArray<int32> Tris;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;

    for (const auto& Road : WorldData.GetRoads())
    {
        const size_t n = Road.waypoints.size();
        const size_t segs = Road.closedLoop ? n : (n > 0 ? n - 1 : 0);
        for (size_t i = 0; i < segs; ++i)
        {
            const auto& A = Road.waypoints[i];
            const auto& B = Road.waypoints[(i + 1) % n];
            const int32 SubDivs = 6;
            const ElBahdja::Core::Vec2 Dir = ElBahdja::Core::Vec2{B.pos.x - A.pos.x, B.pos.z - A.pos.z}.Normalized();
            const ElBahdja::Core::Vec2 Right{-Dir.y, Dir.x};

            for (int32 s = 0; s < SubDivs; ++s)
            {
                const float t0 = static_cast<float>(s) / SubDivs;
                const float t1 = static_cast<float>(s + 1) / SubDivs;
                const float x0 = ElBahdja::Core::Lerp(A.pos.x, B.pos.x, t0);
                const float z0 = ElBahdja::Core::Lerp(A.pos.z, B.pos.z, t0);
                const float x1 = ElBahdja::Core::Lerp(A.pos.x, B.pos.x, t1);
                const float z1 = ElBahdja::Core::Lerp(A.pos.z, B.pos.z, t1);
                const float hw0 = ElBahdja::Core::Lerp(A.halfWidthM, B.halfWidthM, t0);
                const float hw1 = ElBahdja::Core::Lerp(A.halfWidthM, B.halfWidthM, t1);

                const int32 Base = Verts.Num();
                auto PushPt = [&](float px, float pz, float u, float v)
                {
                    const float py = WorldData.SampleTerrainHeight(px, pz) + 0.08f;
                    Verts.Add(ElBahdja::UEBridge::CoreToUE({px, py, pz}));
                    Normals.Add(FVector::UpVector);
                    UVs.Add(FVector2D(u, v));
                    Colors.Add(FColor(46, 50, 56));
                };
                PushPt(x0 - Right.x * hw0, z0 - Right.y * hw0, 0.0f, t0 * 4.0f);
                PushPt(x0 + Right.x * hw0, z0 + Right.y * hw0, 1.0f, t0 * 4.0f);
                PushPt(x1 - Right.x * hw1, z1 - Right.y * hw1, 0.0f, t1 * 4.0f);
                PushPt(x1 + Right.x * hw1, z1 + Right.y * hw1, 1.0f, t1 * 4.0f);

                Tris.Add(Base + 0); Tris.Add(Base + 1); Tris.Add(Base + 2);
                Tris.Add(Base + 1); Tris.Add(Base + 3); Tris.Add(Base + 2);
            }
        }
    }

    RoadMesh->CreateMeshSection(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), true);
    if (AsphaltMaterial) RoadMesh->SetMaterial(0, AsphaltMaterial);
}

void AAlgiersWorldGenerator::GenerateCasbahAndKetchaouaStairs(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    TArray<FVector> Verts;
    TArray<int32> Tris;
    TArray<FVector> Normals;
    TArray<FVector2D> UVs;
    TArray<FColor> Colors;

    for (const auto& St : WorldData.GetStaircases())
    {
        const ElBahdja::Core::Vec2 Fwd = St.forwardXZ.Normalized();
        const ElBahdja::Core::Vec2 Right{-Fwd.y, Fwd.x};
        const float HW = St.widthM * 0.5f;

        for (int s = 0; s < St.stepCount; ++s)
        {
            const float y0 = St.bottomCenter.y + s * St.stepRiseM;
            const float y1 = y0 + St.stepRiseM;
            const float d0 = s * St.stepRunM;
            const float d1 = d0 + St.stepRunM;

            auto Pt = [&](float along, float across, float y)
            {
                return ElBahdja::UEBridge::CoreToUE({
                    St.bottomCenter.x + Fwd.x * along + Right.x * across,
                    y,
                    St.bottomCenter.z + Fwd.y * along + Right.y * across
                });
            };

            const int32 Base = Verts.Num();
            // Step riser + tread in bright Algiers Casbah limestone
            Verts.Add(Pt(d0, -HW, y0)); Verts.Add(Pt(d0, HW, y0));
            Verts.Add(Pt(d0, -HW, y1)); Verts.Add(Pt(d0, HW, y1));
            Verts.Add(Pt(d1, -HW, y1)); Verts.Add(Pt(d1, HW, y1));
            for (int k = 0; k < 6; ++k)
            {
                Normals.Add(k < 2 ? FVector(-Fwd.y, Fwd.x, 0.0f) : FVector::UpVector);
                UVs.Add(FVector2D(k % 2, static_cast<float>(s)));
                Colors.Add(FColor(238, 232, 218));
            }
            Tris.Add(Base + 0); Tris.Add(Base + 1); Tris.Add(Base + 2);
            Tris.Add(Base + 1); Tris.Add(Base + 3); Tris.Add(Base + 2);
            Tris.Add(Base + 2); Tris.Add(Base + 3); Tris.Add(Base + 4);
            Tris.Add(Base + 3); Tris.Add(Base + 5); Tris.Add(Base + 4);
        }
    }

    StaircaseMesh->CreateMeshSection(0, Verts, Tris, Normals, UVs, Colors, TArray<FProcMeshTangent>(), true);
}

void AAlgiersWorldGenerator::SpawnLandmarksAndBuildings(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    auto AttachStatic = [&](const FString& Name, UStaticMesh* Mesh, const ElBahdja::Core::Vec3& Pos, float YawRad, FVector Scale = FVector::OneVector)
    {
        if (!Mesh) return;
        UStaticMeshComponent* Comp = NewObject<UStaticMeshComponent>(this, *Name);
        Comp->SetStaticMesh(Mesh);
        Comp->SetupAttachment(RootComponent);
        Comp->SetWorldLocation(ElBahdja::UEBridge::CoreToUE(Pos));
        Comp->SetWorldRotation(FRotator(0.0f, ElBahdja::UEBridge::CoreYawToUEDeg(YawRad), 0.0f));
        Comp->SetWorldScale3D(Scale);
        Comp->RegisterComponent();
    };

    // 1. Maqam Echahid centerpiece (92m reinforced concrete palms + dynamic eternal flame light)
    AttachStatic(TEXT("MaqamEchahid_Hero"), MaqamEchahidMesh, {0.0f, 42.0f, 0.0f}, 0.0f);
    UPointLightComponent* EternalFlame = NewObject<UPointLightComponent>(this, TEXT("MaqamEternalFlameLight"));
    EternalFlame->SetupAttachment(RootComponent);
    EternalFlame->SetWorldLocation(ElBahdja::UEBridge::CoreToUE({0.0f, 44.5f, 0.0f}));
    EternalFlame->SetLightColor(FLinearColor(1.0f, 0.48f, 0.08f));
    EternalFlame->SetIntensity(28000.0f);
    EternalFlame->SetAttenuationRadius(2400.0f);
    EternalFlame->RegisterComponent();

    // 2. Distant Djamaa el Djazair (265m minaret) on Bay of Algiers eastern horizon
    AttachStatic(TEXT("DjamaaElDjazair_Horizon"), DjamaaElDjazairSkylineMesh, {520.0f, 2.0f, -520.0f}, 0.35f);

    // 3. All Algiers buildings, mosques, cafes, hanouts, Casbah houses & graffiti mural decals
    int32 Idx = 0;
    for (const auto& B : WorldData.GetBuildings())
    {
        UStaticMesh* MeshToUse = HaussmannBuildingMesh;
        switch (B.archetype)
        {
        case ElBahdja::Core::BuildingArchetype::NeighborhoodMosque:     MeshToUse = NeighborhoodMosqueMesh; break;
        case ElBahdja::Core::BuildingArchetype::KetchaouaLandmarkMosque: MeshToUse = KetchaouaMosqueMesh;    break;
        case ElBahdja::Core::BuildingArchetype::CasbahTerracedHouse:    MeshToUse = CasbahHouseMesh;        break;
        case ElBahdja::Core::BuildingArchetype::CafeElBahdjaCorner:     MeshToUse = CafeShopfrontMesh;      break;
        default:                                                        MeshToUse = HaussmannBuildingMesh;  break;
        }
        AttachStatic(FString::Printf(TEXT("Bldg_%d_%s"), Idx++, UTF8_TO_TCHAR(B.id.c_str())),
                     MeshToUse, B.position, B.yawRad);

        if (B.hasGraffitiWall)
        {
            SpawnGraffitiMuralDecal(B);
        }
    }
}

void AAlgiersWorldGenerator::SpawnGraffitiMuralDecal(const ElBahdja::Core::BuildingPlacement& B)
{
    UMaterialInterface* DecalMat = (B.graffitiVariant % 2 == 0)
        ? GraffitiDecalMaterial_ElBahdja.Get()
        : GraffitiDecalMaterial_Dzair16.Get();
    if (!DecalMat) return;

    UDecalComponent* Decal = NewObject<UDecalComponent>(this);
    Decal->SetupAttachment(RootComponent);
    Decal->SetDecalMaterial(DecalMat);

    const float c = std::cos(B.yawRad);
    const float s = std::sin(B.yawRad);
    const ElBahdja::Core::Vec3 WallPos{
        B.position.x + s * (B.sizeM.z * 0.5f + 0.05f),
        B.position.y + 2.2f,
        B.position.z - c * (B.sizeM.z * 0.5f + 0.05f)
    };
    Decal->SetWorldLocation(ElBahdja::UEBridge::CoreToUE(WallPos));
    Decal->SetWorldRotation(FRotator(0.0f, ElBahdja::UEBridge::CoreYawToUEDeg(B.yawRad), 0.0f));
    Decal->DecalSize = FVector(60.0f, 340.0f, 210.0f);
    Decal->RegisterComponent();
    SpawnedGraffitiDecals.Add(Decal);
}

void AAlgiersWorldGenerator::SpawnAlgiersStreetFoliageAndLights(const ElBahdja::Core::AlgiersWorldData& WorldData)
{
    if (PalmTreeMesh)
    {
        auto* Palms = NewObject<UInstancedStaticMeshComponent>(this, TEXT("AlgiersPalmsISM"));
        Palms->SetStaticMesh(PalmTreeMesh);
        Palms->SetupAttachment(RootComponent);
        Palms->RegisterComponent();

        ElBahdja::Core::DeterministicRng Rng(0x74EE16ULL, 3ULL);
        for (int32 i = 0; i < 95; ++i)
        {
            const float x = Rng.Range(-280.0f, 280.0f);
            const float z = Rng.Range(-320.0f, 220.0f);
            const auto Surf = WorldData.SampleSurfaceType(x, z);
            if (Surf == ElBahdja::Core::SurfaceType::Asphalt || Surf == ElBahdja::Core::SurfaceType::PlazaMarble)
                continue;
            bool bBlocked = false;
            WorldData.ResolveStaticCollisionsXZ({x, WorldData.SampleTerrainHeight(x, z), z}, 3.5f, bBlocked);
            if (bBlocked) continue;

            const FVector Loc = ElBahdja::UEBridge::CoreToUE({x, WorldData.SampleTerrainHeight(x, z), z});
            const float Sc = Rng.Range(0.82f, 1.35f);
            Palms->AddInstance(FTransform(FRotator(0.0f, Rng.Range(0.0f, 360.0f), 0.0f), Loc, FVector(Sc)));
        }
    }

    if (LamppostMesh)
    {
        auto* Lamps = NewObject<UInstancedStaticMeshComponent>(this, TEXT("AlgiersLampsISM"));
        Lamps->SetStaticMesh(LamppostMesh);
        Lamps->SetupAttachment(RootComponent);
        Lamps->RegisterComponent();

        for (const auto& Road : WorldData.GetRoads())
        {
            const size_t n = Road.waypoints.size();
            for (size_t i = 0; i < n; ++i)
            {
                const auto& A = Road.waypoints[i];
                const auto& B = Road.waypoints[(i + 1) % n];
                const ElBahdja::Core::Vec2 Dir = ElBahdja::Core::Vec2{B.pos.x - A.pos.x, B.pos.z - A.pos.z}.Normalized();
                const ElBahdja::Core::Vec2 Right{-Dir.y, Dir.x};
                const float lx = A.pos.x + Right.x * (A.halfWidthM + 1.1f);
                const float lz = A.pos.z + Right.y * (A.halfWidthM + 1.1f);
                const FVector Loc = ElBahdja::UEBridge::CoreToUE({lx, WorldData.SampleTerrainHeight(lx, lz), lz});
                Lamps->AddInstance(FTransform(FRotator(0.0f, FMath::RadiansToDegrees(std::atan2(Dir.x, -Dir.y)), 0.0f), Loc));
            }
        }
    }
}
