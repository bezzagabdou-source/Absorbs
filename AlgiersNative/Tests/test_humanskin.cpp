#include "AlgiersWorldData.h"
#include "HumanSkin.h"
#include "MissionSystem.h"
#include "PedestrianAI.h"

#include <cmath>
#include <iostream>
#include <vector>

using namespace ElBahdja::Core;

namespace
{
int gPassed = 0;
int gFailed = 0;

void Expect(bool cond, const char* msg)
{
    if (cond)
    {
        ++gPassed;
    }
    else
    {
        ++gFailed;
        std::cerr << "  [FAIL] " << msg << "\n";
    }
}
} // namespace

int main()
{
    std::cout << "=== El Bahdja · HumanSkin + PedestrianAI + MissionSystem Unit Tests ===\n";

    // 1. Canonical skeleton hierarchy validity (13 bones, acyclic parent indices)
    Expect(kHumanBoneCount == 13, "Skeleton defines 13 anatomical bones");
    Expect(kCanonicalSkeleton[0].parent == -1, "Pelvis root has parent -1");
    for (int i = 1; i < kHumanBoneCount; ++i)
    {
        Expect(kCanonicalSkeleton[static_cast<size_t>(i)].parent >= 0 &&
               kCanonicalSkeleton[static_cast<size_t>(i)].parent < i,
               "Bone parent index precedes child (acyclic hierarchy)");
    }

    // 2. Rigid mode leaves vertices strictly unchanged
    {
        HumanPoseParams p{};
        p.mode = HumanAnimMode::Rigid;
        Vec3 v{0.18f, 0.72f, -0.05f};
        Vec3 n{0.0f, 0.0f, -1.0f};
        SkinVertexCanonical(v, n, p);
        Expect(std::abs(v.x - 0.18f) < 1e-6f && std::abs(v.y - 0.72f) < 1e-6f, "Rigid mode preserves vertex");
    }

    // 3. Walking stride moves left & right ankles in opposite forward/back Z directions
    {
        HumanPoseParams p{};
        p.heightM = 1.80f;
        p.mode = HumanAnimMode::Locomotion;
        p.move01 = 1.0f;
        p.gaitPhase = kHalfPi; // sin = +1 -> Left hip swings forward (-Z), Right hip back (+Z)
        Vec3 ankleL{-0.16f, 0.12f, 0.0f}, nL{0, 0, -1};
        Vec3 ankleR{ 0.16f, 0.12f, 0.0f}, nR{0, 0, -1};
        SkinVertexCanonical(ankleL, nL, p);
        SkinVertexCanonical(ankleR, nR, p);
        Expect(ankleL.z < -0.15f, "Left swing leg moves forward toward -Z");
        Expect(ankleR.z >  0.15f, "Right stance leg moves backward toward +Z");
        Expect(ankleL.y >= 0.0f && ankleR.y >= 0.0f, "Ground sole clamp keeps feet >= 0");
    }

    // 4. Anatomical knee bend direction (shin bends BACKWARD toward +Z, never bird-knee forward!)
    {
        HumanPoseParams p{};
        p.heightM = 1.80f;
        p.mode = HumanAnimMode::Locomotion;
        p.move01 = 1.0f;
        p.sprint01 = 1.0f;
        p.gaitPhase = 0.0f; // sin=0 (thigh vertical), cos=+1 -> left knee swing lift peak!
        Vec3 kneeL{-0.16f, 0.48f, 0.0f}, nk{0, 0, -1};
        Vec3 ankleL{-0.16f, 0.12f, 0.0f}, na{0, 0, -1};
        SkinVertexCanonical(kneeL, nk, p);
        SkinVertexCanonical(ankleL, na, p);
        Expect(ankleL.z > kneeL.z + 0.08f, "Left knee bends backward anatomically (+Z)");
    }

    // 5. Seated pose lowers pelvis onto cafe chair & pitches thighs forward (-Z) with feet flat
    {
        HumanPoseParams p{};
        p.heightM = 1.78f;
        p.mode = HumanAnimMode::Seated;
        p.rightArm = RightArmAction::SipTea;
        auto bones = EvaluateBonePositions(p);
        Expect(bones[static_cast<size_t>(HumanBoneId::Pelvis)].y < 0.60f, "Seated pelvis lowers cleanly to chair");
        Expect(bones[static_cast<size_t>(HumanBoneId::KneeL)].z < -0.25f, "Seated left knee projects forward toward table (-Z)");
        Vec3 foot{-0.15f, 0.04f, 0.0f}, nf{0, 1, 0};
        SkinVertexCanonical(foot, nf, p);
        Expect(foot.y >= 0.0f && foot.y < 0.28f, "Seated foot stays grounded near floor");
    }

    // 6. Right arm actions (PhoneEar, PistolAim, WaveGreet) lift hand cleanly above rest position
    {
        const RightArmAction acts[3] = {
            RightArmAction::PhoneEar, RightArmAction::PistolAim, RightArmAction::WaveGreet
        };
        for (auto act : acts)
        {
            HumanPoseParams p{};
            p.heightM = 1.80f;
            p.mode = HumanAnimMode::Locomotion;
            p.rightArm = act;
            p.armActionBlend = 1.0f;
            Vec3 handR{0.39f, 0.88f, 0.0f}, nh{1, 0, 0};
            SkinVertexCanonical(handR, nh, p);
            Expect(handR.y > 1.05f && std::isfinite(handR.x), "Arm action lifts right hand cleanly with finite coords");
        }
    }

    // 7. HumanAnimBlender foot-stride sync (no sliding when stopped, smooth gait when moving)
    {
        HumanAnimBlender bl;
        for (int i = 0; i < 60; ++i)
        {
            bl.Step(0.0166f, 2.2f, 2.4f, 6.2f, true, false, false, 0.1f, 0.12f,
                    RightArmAction::PhoneEar, 0.25f, i * 0.0166f, 1.80f);
        }
        Expect(bl.current.move01 > 0.85f, "Blender ramps move01 smoothly during walk");
        Expect(bl.current.gaitPhase > 1.5f, "Gait phase advances proportionally to ground travel");
        Expect(bl.current.armActionBlend > 0.90f, "Right arm blends smoothly to PhoneEar");
        const auto gpu = PackGpuRig(bl.current);
        Expect(gpu.rigA[3] == 1.0f && gpu.rigB[1] == 1.0f, "GPU rig packer outputs valid mode & action");
    }

    // 8. CPU batch vertex skinning parity & finite normal unit length
    {
        std::vector<Vec3> srcP = {{-0.15f, 0.2f, 0}, {0.15f, 0.9f, -0.08f}, {0.35f, 1.15f, 0}, {0, 1.68f, -0.05f}};
        std::vector<Vec3> srcN = {{0, 0, -1}, {0, 0, -1}, {1, 0, 0}, {0, 1, 0}};
        std::vector<Vec3> dstP, dstN;
        HumanPoseParams p{};
        p.mode = HumanAnimMode::Locomotion;
        p.move01 = 0.85f;
        p.gaitPhase = 1.1f;
        SkinVerticesCpu(srcP, srcN, dstP, dstN, p);
        Expect(dstP.size() == 4 && dstN.size() == 4, "CPU batch skin outputs matching count");
        for (const auto& n : dstN)
            Expect(std::abs(n.Length() - 1.0f) < 1e-3f, "Skinned normal remains unit length");
    }

    // 9. PedestrianAI ORCA/RVO avoidance steers safely away from oncoming car
    {
        RvoNeighbor car{ {0.0f, -4.0f}, {0.0f, 8.0f}, 2.2f, true };
        const Vec2 safeV = ComputeRvoSafeVelocity({0.0f, 0.0f}, {0.0f, -1.4f}, {0.0f, -1.4f}, 0.5f, 1.6f, &car, 1);
        Expect(std::abs(safeV.x) > 0.35f || safeV.y > -0.5f, "RVO steers pedestrian away from approaching vehicle");
    }

    // 10. MissionSystem starts on Collect 4000 DZD (3000 DZD balance) & advances cleanly upon pickup
    {
        AlgiersMissionSystem ms;
        ms.Initialize();
        int dinar = ms.GetSave().dinar;
        Expect(dinar == 3000, "Initial balance is 3000 DZD matching reference UI");
        Expect(ms.GetActiveMission().type == MissionType::CollectDinar && ms.GetActiveMission().targetDinar == 4000,
               "First objective is Collect 4000 DZD");
        // Pick up two 500 DZD envelopes -> reaches 4000 DZD -> completes mission 0 + 1500 DZD reward!
        ms.Step(0.05f, {-16.0f, 0.0f, 49.0f}, false, 0, dinar);
        Expect(dinar == 3500, "First 500 DZD pickup collected");
        ms.Step(0.05f, { 16.0f, 0.0f, 49.0f}, false, 0, dinar);
        Expect(dinar == 5500, "Second 500 DZD pickup completes Mission 0 (+1500 DZD reward)");
        Expect(ms.GetSave().currentMissionIdx == 1, "Advances cleanly to Mission 1 (Grand Chaabi Cafe)");
        Expect(ms.PurchaseUpgrade(1, dinar) && dinar == 3000 && ms.GetSave().turboLevel == 1,
               "Shop turbo upgrade deducts 2500 DZD and boosts car power");
    }

    // 11. v7.0.0: 14-bone auto-fitted LBS — strict sum(w)==1, rigid head (0.000mm face distortion)
    {
        std::vector<Vec3> verts;
        for (int iy = 0; iy <= 20; ++iy) {
            const float y = iy * 0.09f; // 0..1.80m
            const float hw = (y > 1.50f) ? 0.11f : ((y > 1.05f) ? 0.34f : 0.17f);
            verts.push_back({-hw, y, -0.09f});
            verts.push_back({ hw, y,  0.09f});
            verts.push_back({0.0f, y,  0.10f});
        }
        const FittedHumanSkeleton skel = AutoFitHumanSkeleton(verts.data(), verts.size());
        Expect(skel.neckY > skel.pelvisY && skel.pelvisY > skel.kneeY && skel.kneeY > 0.05f,
               "AutoFitHumanSkeleton joints strictly ordered neckY > pelvisY > kneeY > 0");
        std::vector<VertexLbsWeight> weights;
        ComputePerVertexLbsWeights(verts.data(), verts.size(), skel, weights);
        bool sumOk = (weights.size() == verts.size());
        for (const auto& w : weights) {
            const float s = w.w[0] + w.w[1] + w.w[2] + w.w[3];
            if (std::abs(s - 1.0f) > 1e-4f) sumOk = false;
        }
        Expect(sumOk, "14-bone LBS vertex weights strictly sum to 1.0 across entire body");

        HumanPoseParams runP{};
        runP.heightM = 1.80f;
        runP.mode = HumanAnimMode::Locomotion;
        runP.move01 = 1.0f;
        runP.gaitPhase = kHalfPi;
        const auto pal = SolveHumanBoneMatrices(skel, runP);
        // Two points on the face/head must preserve their exact pairwise Euclidean distance!
        const Vec3 nose{0.0f, 1.66f, 0.095f};
        const Vec3 brow{0.0f, 1.72f, 0.088f};
        const Vec3 noseS = SkinPointLbsCpu(nose, ComputeVertexLbsWeight(nose, skel), pal);
        const Vec3 browS = SkinPointLbsCpu(brow, ComputeVertexLbsWeight(brow, skel), pal);
        const float d0 = (brow - nose).Length();
        const float d1 = (browS - noseS).Length();
        Expect(std::abs(d1 - d0) < 1e-4f, "14-bone LBS keeps head/face 100% rigid (0.000mm distortion)");
        // Left & right ankles must swing opposite during stride
        const Vec3 footL{-0.11f, 0.06f, 0.0f}, footR{0.11f, 0.06f, 0.0f};
        const Vec3 fLs = SkinPointLbsCpu(footL, ComputeVertexLbsWeight(footL, skel), pal);
        const Vec3 fRs = SkinPointLbsCpu(footR, ComputeVertexLbsWeight(footR, skel), pal);
        Expect(std::abs(fLs.z - fRs.z) > 0.12f, "14-bone LBS swings left & right feet cleanly opposite during run");
    }

    // 12. v7.0.0: 24-mission LAMA gang campaign + 3-stage progression + audio events
    {
        AlgiersMissionSystem ms;
        ms.Initialize();
        Expect(static_cast<int>(ms.GetAllMissions().size()) == kLamaMissionCount && kLamaMissionCount == 24,
               "LAMA campaign exposes all 24 unique gang missions");
        ms.SelectMission(1);
        Expect(ms.GetStage() == MissionStage::DriveToMeet, "Gang mission starts in DriveToMeet stage");
        int dinar = 5000;
        const auto& m1 = ms.GetActiveMission();
        ms.StepGang(0.1f, {m1.meetX, 0.0f, m1.meetZ}, false, 0, dinar);
        const MissionAudioTrigger trig = ms.ConsumeAudioTrigger();
        Expect(ms.GetStage() == MissionStage::ParleyDialogue && trig.missionId == 1 && !trig.isComplete,
               "Arriving at meetup enters ParleyDialogue and fires fluent Arabic AI voice trigger");
        ms.SkipParleyDialogue();
        Expect(ms.GetStage() == MissionStage::ActionObjective,
               "SkipParleyDialogue transitions cleanly to ActionObjective stage");
        // Verify all 24 missions have non-empty titleEn/titleAr & valid rewardDzd > 0
        bool allValid = true;
        for (const auto& m : ms.GetAllMissions()) {
            if (!m.titleEn || !m.titleAr || m.rewardDinar <= 0) allValid = false;
        }
        Expect(allValid, "All 24 LAMA gang missions have bilingual titles & positive DZD rewards");
    }

    // 13. v7.0.0: 24 Algiers districts, 12 road splines, mosques completely hidden/closed
    {
        AlgiersWorldData w;
        const auto& spawns = AlgiersWorldData::GetDistrictSpawns();
        Expect(AlgiersWorldData::kDistrictCount == 24 && static_cast<int>(spawns.size()) == 24,
               "AlgiersWorldData holds all 24 drivable districts (12 original + 12 new incl. narrow alleys)");
        Expect(!AlgiersWorldData::kMosquesVisible, "kMosquesVisible is strictly false in v7.0.0");
        Expect(static_cast<int>(w.GetRoads().size()) >= 12, "At least 12 connected road arteries");
        Expect(static_cast<int>(w.GetBuildings().size()) >= 130, "Expanded 24-district building skyline loaded");
        int mosqueCount = 0;
        for (const auto& b : w.GetBuildings()) {
            if (b.archetype == BuildingArchetype::NeighborhoodMosque ||
                b.archetype == BuildingArchetype::KetchaouaLandmarkMosque) {
                ++mosqueCount;
            }
        }
        Expect(mosqueCount == 0, "Zero mosques spawned anywhere in AlgiersWorldData buildings");
    }

    std::cout << "Result: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
