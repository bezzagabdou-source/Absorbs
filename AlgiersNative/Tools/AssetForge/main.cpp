#include "AlgiersBuilders.h"
#include <filesystem>
#include <iomanip>
#include <iostream>

int main(int argc, char** argv)
{
    const std::string outDir = (argc > 1) ? argv[1] : "Content/Models";
    std::filesystem::create_directories(outDir);

    using namespace ElBahdja::AssetForge;
    const auto cars = ElBahdja::Core::GetAlgerianCarCatalog();

    auto emit = [&](const SceneModel& model, const std::string& filename) -> bool
    {
        const std::string path = outDir + "/" + filename;
        if (!WriteGlb(model, path))
        {
            std::cerr << "[FAIL] Could not write " << path << "\n";
            return false;
        }
        const auto bytes = std::filesystem::file_size(path);
        std::cout << "[GLB] " << std::left << std::setw(32) << filename
                  << " | mats=" << std::setw(2) << model.materials.size()
                  << " | verts=" << std::setw(6) << model.TotalVertices()
                  << " | tris="  << std::setw(6) << model.TotalTriangles()
                  << " | " << (bytes / 1024) << " KB\n";
        return true;
    };

    bool ok = true;
    ok &= emit(BuildMaqamEchahid(),                    "MaqamEchahid.glb");
    ok &= emit(BuildAlgiersMosque(),                   "AlgiersMosque.glb");
    ok &= emit(BuildKetchaouaMosque(),                 "KetchaouaMosque.glb");
    ok &= emit(BuildDjamaaElDjazair(),                 "DjamaaElDjazair.glb");
    ok &= emit(BuildAlgiersHaussmannBuilding(false),   "AlgiersHaussmannBuilding.glb");
    ok &= emit(BuildAlgiersHaussmannBuilding(true),    "AlgiersCafeElBahdja.glb");
    ok &= emit(BuildAlgiersCasbahHouse(),              "AlgiersCasbahHouse.glb");
    ok &= emit(BuildHeroLacoste(),                     "HeroLacoste.glb");
    ok &= emit(BuildYamahaTMAX560(),                   "YamahaTMAX560.glb");
    {
        const auto sportBikes = ElBahdja::Core::GetSportBikeCatalog();
        ok &= emit(BuildSportBike(sportBikes[0]),      "Bike_YamahaYZFR1.glb");
        ok &= emit(BuildSportBike(sportBikes[1]),      "Bike_KawasakiZX10R.glb");
        ok &= emit(BuildSportBike(sportBikes[2]),      "Bike_YamahaMT09.glb");
    }
    ok &= emit(BuildMotoDriver150(),                   "Moto_Driver150.glb");
    ok &= emit(BuildMotoCoxi115(),                     "Moto_Coxi115.glb");
    ok &= emit(BuildMotoJockey125(),                   "Moto_Jockey125.glb");
    ok &= emit(BuildAlgerianCar(cars[0]),              "Car_RenaultSymbolTaxi.glb");
    ok &= emit(BuildAlgerianCar(cars[1]),              "Car_RenaultSymbolCiv.glb");
    ok &= emit(BuildAlgerianCar(cars[2]),              "Car_Golf7GTI.glb");
    ok &= emit(BuildAlgerianCar(cars[3]),              "Car_Clio4GT.glb");
    ok &= emit(BuildAlgerianCar(cars[4]),              "Car_Peugeot208.glb");
    ok &= emit(BuildAlgerianCar(cars[5]),              "Car_SanderoStepway.glb");
    ok &= emit(BuildWeaponKrondari(),                  "Weapon_Krondari.glb");
    ok &= emit(BuildWeaponPistol9mm(),                 "Weapon_Pistol9mm.glb");
    ok &= emit(BuildPropPalmTree(),                    "Prop_PalmTree.glb");
    ok &= emit(BuildPropLamppost(),                    "Prop_Lamppost.glb");
    ok &= emit(BuildJerseyBarrier(),                   "Prop_JerseyBarrier.glb");
    ok &= emit(BuildSteelGuardrail(),                  "Prop_SteelGuardrail.glb");
    ok &= emit(BuildPoliceBarrage(),                   "Prop_PoliceBarrage.glb");
    ok &= emit(BuildStoneBollard(),                    "Prop_StoneBollard.glb");
    ok &= emit(BuildBillboardStand(),                  "Prop_AlgiersBillboard.glb");
    ok &= emit(BuildHighwayGantry(),                   "Prop_AlgiersHighwayGantry.glb");
    ok &= emit(BuildBusStopShelter(),                  "Prop_AlgiersBusShelter.glb");
    ok &= emit(BuildAlgiersDistrictShowcase(),         "AlgiersDistrictChunk.glb");
    ok &= emit(BuildSeTramCitadis402(),               "SeTramCitadis402.glb");
    ok &= emit(BuildSeTramStationBordjElKiffan(),     "SeTramStationBordjElKiffan.glb");
    ok &= emit(BuildPolyclinicBordj(),                "PolyclinicBordjElKiffan.glb");
    ok &= emit(BuildOttomanBordj1723(),               "OttomanBordj1723.glb");

    if (!ok) return 1;
    std::cout << "\n==> Generated 34 native binary glTF 2.0 (.glb) 3D models successfully in " << outDir << "\n";
    return 0;
}
