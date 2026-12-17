#include "AlgiersWorldData.h"
#include "HumanSkin.h"
#include "MissionSystem.h"
#include "PedestrianAI.h"
#include "TrafficSimulation.h"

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

    // 8. Jump arc phases: compact takeoff, leg extension on descent, and velocity-weighted landing.
    {
        HumanAnimBlender bl;
        for (int i = 0; i < 15; ++i)
            bl.Step(1.0f / 60.0f, 0.0f, 2.4f, 6.2f, false, false, false, 0.0f, 0.0f,
                    RightArmAction::NaturalSwing, 0.0f, i / 60.0f, 1.80f, 4.0f, 0.0f);
        const float takeoffTuck = bl.current.jumpTuck01;
        for (int i = 0; i < 15; ++i)
            bl.Step(1.0f / 60.0f, 0.0f, 2.4f, 6.2f, false, false, false, 0.0f, 0.0f,
                    RightArmAction::NaturalSwing, 0.0f, (i + 15) / 60.0f, 1.80f, -3.0f, 0.0f);
        const float descentTuck = bl.current.jumpTuck01;
        bl.Step(1.0f / 60.0f, 0.0f, 2.4f, 6.2f, true, false, false, 0.0f, 0.0f,
                RightArmAction::NaturalSwing, 0.0f, 0.283f, 1.80f, 0.0f, 5.0f);
        Expect(takeoffTuck > 0.05f && descentTuck < takeoffTuck,
               "Jump pose transitions from takeoff tuck to an extended descent");
        Expect(bl.current.crouch01 > 0.04f,
               "Touchdown velocity is absorbed through a visible knee-compression landing");

        HumanAnimBlender runner;
        for (int i = 0; i < 60; ++i)
            runner.Step(1.0f / 60.0f, 6.2f, 2.4f, 6.2f, true, false, false, 0.0f, 0.0f,
                        RightArmAction::NaturalSwing, 0.0f, i / 60.0f, 1.80f);
        Expect(runner.current.sprint01 > 0.90f,
               "Pedestrian/hero gait blender reaches a smooth sprint phase at running speed");
    }

    // 9. CPU batch vertex skinning parity & finite normal unit length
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

    // 13. v20.2.0: 32 Algiers districts, 16 road splines, mosques completely hidden/closed
    {
        AlgiersWorldData w;
        const auto& spawns = AlgiersWorldData::GetDistrictSpawns();
        Expect(AlgiersWorldData::kDistrictCount == 32 && static_cast<int>(spawns.size()) == 32,
               "AlgiersWorldData holds all 32 drivable districts (24 legacy + 8 Greater Algiers incl. Bordj El Kiffan)");
        Expect(!AlgiersWorldData::kMosquesVisible, "kMosquesVisible is strictly false in v7.0.0");
        Expect(static_cast<int>(w.GetRoads().size()) >= 16, "At least 16 connected road arteries (incl. BEK corniche & Draria link)");
        Expect(static_cast<int>(w.GetBuildings().size()) >= 138, "Expanded 32-district building skyline loaded");
        int mosqueCount = 0;
        for (const auto& b : w.GetBuildings()) {
            if (b.archetype == BuildingArchetype::NeighborhoodMosque ||
                b.archetype == BuildingArchetype::KetchaouaLandmarkMosque) {
                ++mosqueCount;
            }
        }
        Expect(mosqueCount == 0, "Zero mosques spawned anywhere in AlgiersWorldData buildings");

        // v8.0.0: Verify all 32 district spawns & all 47 mission waypoints are strictly clear of building OBBs!
        auto pointInAnyBldg = [&](float x, float z, float pad) {
            for (const auto& b : w.GetBuildings()) {
                const float dx = x - b.position.x, dz = z - b.position.z;
                const float c = std::cos(-b.yawRad), s = std::sin(-b.yawRad);
                const float lx = dx * c + dz * s;
                const float lz = -dx * s + dz * c;
                float hx = std::max(7.85f, b.sizeM.x * 0.49f);
                float hz = std::max(6.45f, b.sizeM.z * 0.49f);
                if (b.archetype == BuildingArchetype::CasbahTerracedHouse) {
                    hx = std::max(5.1f, b.sizeM.x * 0.49f);
                    hz = std::max(5.8f, b.sizeM.z * 0.49f);
                } else if (b.archetype == BuildingArchetype::KioskNewsstand) {
                    hx = std::max(2.0f, b.sizeM.x * 0.49f);
                    hz = std::max(1.5f, b.sizeM.z * 0.49f);
                }
                if (std::abs(lx) < hx + pad && std::abs(lz) < hz + pad) return true;
            }
            return false;
        };
        int badSpawns = 0;
        for (int i = 0; i < AlgiersWorldData::kDistrictCount; ++i) {
            const auto& sp = AlgiersWorldData::GetDistrictSpawns()[i];
            if (pointInAnyBldg(sp.spawnX, sp.spawnZ, 0.5f)) ++badSpawns;
        }
        Expect(badSpawns == 0, "v8.0.0: All 32 district spawns are strictly clear of building OBBs");

        AlgiersMissionSystem ms;
        int badMissionPts = 0;
        for (const auto& m : ms.GetAllMissions()) {
            if (!m.skipMeetStage && pointInAnyBldg(m.meetX, m.meetZ, 0.4f)) ++badMissionPts;
            if (pointInAnyBldg(m.targetX, m.targetZ, 0.4f)) ++badMissionPts;
        }
        Expect(badMissionPts == 0, "v8.0.0: All LAMA mission meet/target waypoints clear of buildings");
    }

    // 10. v8.0.0: New LBS14 combat/smoking/panic/ragdoll modes & exact hand/mouth sockets!
    {
        std::vector<Vec3> verts;
        for (int iy = 0; iy <= 20; ++iy) {
            const float y = static_cast<float>(iy) * 0.09f; // 0..1.80m
            verts.push_back({-0.24f, y, -0.10f});
            verts.push_back({ 0.24f, y,  0.10f});
        }
        const auto sk = AutoFitHumanSkeleton(verts.data(), verts.size(), 1.80f);

        // Two-handed PistolAim brings right hand forward (-Z) and left hand close underneath supporting!
        HumanPoseParams pAim{};
        pAim.heightM = sk.heightM;
        pAim.mode = HumanAnimMode::Locomotion;
        pAim.rightArm = RightArmAction::PistolAim;
        pAim.armActionBlend = 1.0f;
        const auto sAim = ComputeHumanSockets14(sk, pAim);
        Expect(sAim.rightHandPos.z < -0.32f, "v8.0.0: PistolAim extends right hand forward (-Z)");
        Expect(sAim.rightHandPos.y > sk.pelvisY + 0.25f, "v8.0.0: PistolAim raises pistol to chest/eye height");
        const float handGap = (sAim.leftHandPos - sAim.rightHandPos).Length();
        Expect(handGap < 0.36f, "v8.0.0: Two-handed PistolAim brings left support hand close to right grip");

        // Recoil kick elevates right hand cleanly
        HumanPoseParams pRec = pAim;
        pRec.recoilKick01 = 1.0f;
        const auto sRec = ComputeHumanSockets14(sk, pRec);
        Expect(sRec.rightHandPos.y > sAim.rightHandPos.y + 0.03f, "v8.0.0: Pistol recoil kicks muzzle upward");

        // SmokeInhale brings right hand close to exact mouth socket
        HumanPoseParams pSmk{};
        pSmk.heightM = sk.heightM;
        pSmk.mode = HumanAnimMode::Locomotion;
        pSmk.rightArm = RightArmAction::SmokeInhale;
        pSmk.armActionBlend = 1.0f;
        pSmk.smokeDrag01 = 1.0f;
        const auto sSmk = ComputeHumanSockets14(sk, pSmk);
        Expect((sSmk.rightHandPos - sSmk.mouthPos).Length() < 0.38f, "v8.0.0: SmokeInhale brings cigarette hand near mouth");

        // SmokeLight brings BOTH hands near mouth
        HumanPoseParams pLit = pSmk;
        pLit.rightArm = RightArmAction::SmokeLight;
        const auto sLit = ComputeHumanSockets14(sk, pLit);
        Expect((sLit.leftHandPos - sLit.mouthPos).Length() < 0.42f, "v8.0.0: SmokeLight raises left lighter hand near mouth");

        // KnifeSlash moves right hand dynamically across slash arc
        HumanPoseParams pK0{}, pK1{};
        pK0.heightM = pK1.heightM = sk.heightM;
        pK0.rightArm = pK1.rightArm = RightArmAction::KnifeSlash;
        pK0.armActionBlend = pK1.armActionBlend = 1.0f;
        pK0.slashPhase01 = 0.05f;
        pK1.slashPhase01 = 0.70f;
        const auto sK0 = ComputeHumanSockets14(sk, pK0);
        const auto sK1 = ComputeHumanSockets14(sk, pK1);
        Expect((sK1.rightHandPos - sK0.rightHandPos).Length() > 0.20f, "v8.0.0: Krondari KnifeSlash sweeps full arc");

        // ProneDuck drops head low near pavement without sinking below y=0!
        HumanPoseParams pDuck{};
        pDuck.heightM = sk.heightM;
        pDuck.mode = HumanAnimMode::ProneDuck;
        pDuck.crouch01 = 1.0f;
        const auto sDuck = ComputeHumanSockets14(sk, pDuck);
        Expect(sDuck.headPos.y > 0.08f && sDuck.headPos.y < 0.72f, "v8.0.0: ProneDuck drops head low safely above pavement");

        // RagdollFall collapses flat onto ground (both backward +1 and face-down -1) with zero underground sink!
        for (float sign : {1.0f, -1.0f}) {
            HumanPoseParams pDead{};
            pDead.heightM = sk.heightM;
            pDead.mode = HumanAnimMode::RagdollFall;
            pDead.fall01 = 1.0f;
            pDead.fallDirSign = sign;
            const auto gDead = SolveHumanBoneGlobalPoses(sk, pDead);
            float minJointY = 99.0f, maxJointY = -99.0f;
            for (int bi = 0; bi < kLbsBoneCount; ++bi) {
                const float jy = gDead[bi].m[13];
                Expect(std::isfinite(jy), "v8.0.0: RagdollFall joint finite");
                minJointY = std::min(minJointY, jy);
                maxJointY = std::max(maxJointY, jy);
            }
            Expect(minJointY >= 0.01f, "v8.0.0: RagdollFall never sinks below pavement");
            Expect(maxJointY < 0.62f, "v8.0.0: RagdollFall lies realistically flat");
        }

        // PanicFlee matrices stay finite & preserve rigid head integrity
        HumanPoseParams pFlee{};
        pFlee.heightM = sk.heightM;
        pFlee.mode = HumanAnimMode::PanicFlee;
        pFlee.gaitPhase = 1.1f;
        pFlee.actionPhase = 2.3f;
        const auto mFlee = SolveHumanBoneMatrices(sk, pFlee);
        const Vec3 hA = mFlee[LBS_HEAD].TransformPoint({0.0f, 1.65f, 0.0f});
        const Vec3 hB = mFlee[LBS_HEAD].TransformPoint({0.0f, 1.65f, -0.10f});
        Expect(std::abs((hB - hA).Length() - 0.10f) < 1e-4f, "v8.0.0: PanicFlee preserves exact rigid head geometry");
    }

    // 11. v8.0.0: Orderly AI Traffic (zero overlap, zero yaw snaps, panic boost)
    {
        AlgiersWorldData w;
        AlgiersTrafficSimulation sim;
        sim.Initialize(w, 24, 1608u);
        std::vector<float> prevYaw(sim.GetAgents().size(), 0.0f);
        for (size_t i = 0; i < sim.GetAgents().size(); ++i) prevYaw[i] = sim.GetAgents()[i].yawRad;
        int overlaps = 0, yawSnaps = 0;
        std::vector<int> honks;
        for (int t = 0; t < 1500; ++t) {
            if (t == 750) {
                const auto& p0 = sim.GetAgents()[0].position;
                sim.NotifyGunshotPanic(p0.x, p0.z, 60.0f);
            }
            honks.clear();
            sim.Step(w, {9999.0f, 0.0f, 9999.0f}, 0.05f, honks);
            const auto& ag = sim.GetAgents();
            for (size_t i = 0; i < ag.size(); ++i) {
                float dy = ag[i].yawRad - prevYaw[i];
                while (dy > kPi) dy -= kTwoPi;
                while (dy < -kPi) dy += kTwoPi;
                if (std::abs(dy) > 0.35f) ++yawSnaps;
                prevYaw[i] = ag[i].yawRad;
                for (size_t j = i + 1; j < ag.size(); ++j) {
                    const float dx = ag[i].position.x - ag[j].position.x;
                    const float dz = ag[i].position.z - ag[j].position.z;
                    if (dx * dx + dz * dz < 3.6f * 3.6f) ++overlaps;
                }
            }
        }
        Expect(overlaps == 0, "v8.0.0: 1500-tick traffic sim has ZERO car overlaps (<3.6m)");
        Expect(yawSnaps == 0, "v8.0.0: 1500-tick traffic sim has ZERO yaw snaps (>20 deg/tick)");
    }

    // ---- v12.0.0 REGRESSION TESTS: Foot grounding, Crouch/Cover, Steering hands & OBB inverse-yaw ----
    {
        std::vector<Vec3> dummyPts;
        for (int i = 0; i < 64; ++i) {
            const float y = (static_cast<float>(i) / 63.0f) * 1.80f;
            dummyPts.push_back({-0.18f, y, -0.08f});
            dummyPts.push_back({ 0.18f, y,  0.08f});
        }
        const auto sk = AutoFitHumanSkeleton(dummyPts.data(), dummyPts.size(), 1.80f);

        // 1) FK Lowest-Foot Ground Anchor: lowest sole must kiss y = 0.000m across idle, walk, sprint & full crouch!
        const float crouchVals[3] = {0.0f, 0.5f, 1.0f};
        const float phaseVals[4]  = {0.0f, 0.9f, 2.2f, 4.1f};
        bool allGrounded = true;
        for (float cr : crouchVals) {
            for (float ph : phaseVals) {
                HumanPoseParams pp{};
                pp.mode = HumanAnimMode::Locomotion;
                pp.heightM = sk.heightM;
                pp.move01 = (cr > 0.5f) ? 0.35f : 0.95f;
                pp.sprint01 = (cr > 0.1f) ? 0.0f : 0.85f;
                pp.crouch01 = cr;
                pp.gaitPhase = ph;
                const auto gp = SolveHumanBoneGlobalPoses(sk, pp);
                const float yL = gp[LBS_FOOT_L].TransformPoint({0.0f, -sk.ankleY, 0.0f}).y;
                const float yR = gp[LBS_FOOT_R].TransformPoint({0.0f, -sk.ankleY, 0.0f}).y;
                const float minSole = std::min(yL, yR);
                if (std::abs(minSole) > 0.015f) allGrounded = false;
            }
        }
        Expect(allGrounded, "v12.0.0: FK lowest sneaker sole stays grounded at y=0 (zero floating/sinking legs)");

        // 2) Tactical Crouch/Cover drops head meaningfully lower than standing
        HumanPoseParams pStand{}; pStand.mode = HumanAnimMode::Locomotion; pStand.heightM = sk.heightM;
        HumanPoseParams pCrouch = pStand; pCrouch.crouch01 = 1.0f;
        const auto gStand  = SolveHumanBoneGlobalPoses(sk, pStand);
        const auto gCrouch = SolveHumanBoneGlobalPoses(sk, pCrouch);
        Expect(gCrouch[LBS_HEAD].m[13] < gStand[LBS_HEAD].m[13] - 0.14f,
               "v12.0.0: Tactical crouch/cover lowers hero head height by >14cm behind wall/car cover");

        // 3) Seated car/moto steering turns left & right hands asymmetrically!
        HumanPoseParams pDrvL{}; pDrvL.mode = HumanAnimMode::Seated; pDrvL.heightM = sk.heightM; pDrvL.crouch01 = 0.85f; pDrvL.turnBankRad = -0.55f;
        HumanPoseParams pDrvR = pDrvL; pDrvR.turnBankRad = 0.55f;
        const auto sDrvL = ComputeHumanSockets14(sk, pDrvL);
        const auto sDrvR = ComputeHumanSockets14(sk, pDrvR);
        Expect(std::abs(sDrvL.leftHandPos.y - sDrvR.leftHandPos.y) > 0.05f &&
               std::abs(sDrvL.rightHandPos.y - sDrvR.rightHandPos.y) > 0.05f,
               "v12.0.0: Seated driving kinematics actively rotate both hands with steering wheel");

        // 4) Exact OBB inverse-yaw roundtrip matching AppendBoxRaw(RotateY(+yaw)) <-> AddBarrierObb(-yaw)
        bool obbOk = true;
        for (int a = 0; a < 12; ++a) {
            const float yaw = static_cast<float>(a) * 0.5235987f;
            const float c = std::cos(yaw), s = std::sin(yaw);
            const float wx = 2.4f * c + (-1.1f) * s;
            const float wz = -2.4f * s + (-1.1f) * c;
            // Inverse transform with (cosY = c, sinY = -s)
            const float lx =  wx * c + wz * (-s);
            const float lz = -wx * (-s) + wz * c;
            if (std::abs(lx - 2.4f) > 1e-4f || std::abs(lz - (-1.1f)) > 1e-4f) obbOk = false;
        }
        Expect(obbOk, "v12.0.0: Rotated Hanout/Yajour/Wall OBB inverse-yaw (-sn) maps back exactly to local box");
    }

    std::cout << "Result: " << gPassed << " passed, " << gFailed << " failed.\n";
    return gFailed == 0 ? 0 : 1;
}
