#pragma once

#include "AlgiersWorldData.h"
#include "AlgerianAudioBank.h"
#include "CharacterMechanics.h"
#include "CoreMath.h"
#include "DzairShield.h"
#include "GlbWriter.h"
#include "HumanSkin.h"
#include "Mat4.h"
#include "MissionSystem.h"
#include "NativeShield.h"
#include "PedestrianAI.h"
#include "SalatSystem.h"
#include "TrafficSimulation.h"
#include "VehiclePhysics.h"
#include "VehicleSpecs.h"

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#if defined(__ANDROID__)
#  include <GLES3/gl3.h>
#  include <android/log.h>
#elif defined(__APPLE__)
#  ifndef GLES_SILENCE_DEPRECATION
#    define GLES_SILENCE_DEPRECATION 1
#  endif
#  include <OpenGLES/ES3/gl.h>
#  include <OpenGLES/ES3/glext.h>
#elif defined(ELBAHDJA_HOST_SYNTAX_CHECK)
#  include "MockGLES3.h"
#else
#  include <GLES3/gl3.h>
#endif

// v20.0.0 FATAKA: Metal backend availability (iOS builds define ELBAHDJA_METAL).
#if defined(ELBAHDJA_METAL)
#  include "RenderDevice.h"
namespace ElBahdja::Render::Metal { struct FatakaDrawUniforms; struct FatakaSkyUniforms; struct FatakaParticleUniforms; }
#endif

namespace ElBahdja::Android
{

// Texture slot indices uploaded from Java BitmapFactory (Content/Textures/*)
enum TextureSlot : int
{
    TEX_ASPHALT        = 0,
    TEX_GRAFFITI_1     = 1,
    TEX_GRAFFITI_2     = 2,
    TEX_ZELLIGE        = 3,
    TEX_CAFE_SHOP      = 4,
    TEX_PLATE_WHITE    = 5,
    TEX_PLATE_YELLOW   = 6,
    TEX_PLATE_TMAX     = 7,
    TEX_TRAVERTINE     = 8,
    TEX_PLAZA_GRANITE  = 9,
    TEX_MED_GRASS      = 10,
    TEX_LIMESTONE      = 11,
    TEX_MASHRABIYA     = 12,
    TEX_AD_SODA        = 13,
    TEX_AD_TELECOM     = 14,
    TEX_AD_MOBILIS     = 15,
    TEX_AD_OOREDOO     = 16,
    TEX_SIGN_ROAD      = 17,
    TEX_LACOSTE_LOGO   = 18,
    TEX_HUMAN_FACE     = 19,
    TEX_LACOSTE_SUIT   = 20,
    TEX_MOSQUE_CARPET  = 21,
    TEX_MOSQUE_CALLIG  = 22,
    TEX_MOSQUE_GLASS   = 23,
    TEX_WIN_HAUSSMANN  = 24,
    TEX_WIN_CASBAH     = 25,
    TEX_WIN_MODERN     = 26,
    TEX_GRAFFITI_HOMTI = 27,
    TEX_GRAFFITI_CASBAH= 28,
    TEX_TMAX_TFT       = 29,
    TEX_DGSN_SIGN      = 30,
    TEX_LOGO_HOMTI     = 31,
    TEX_BRICK_YAJOUR   = 32,
    TEX_ROOF_QARMOUD   = 33,
    TEX_MOSQUE_MIHRAB  = 34,
    TEX_FACADE_RICH    = 35,
    TEX_MINARET_SEBKA  = 36,
    TEX_ALGERIAN_QAMIS = 37,
    TEX_CAFE_MURAL     = 38,
    TEX_CAFE_PAINTING  = 39,
    TEX_CAFE_MUSICIANS = 40,
    TEX_CAFE_FLOOR     = 41,
    TEX_DZ_COMMUNE_SIGN = 42,
    TEX_DZ_STOP_SIGN    = 43,
    TEX_DZ_SIDEWALK_TILE = 44,
    TEX_DZ_WEATHERED_PLASTER = 45,
    TEX_LAMA_LACOSTE_BACK = 46,
    // v9.0.0: El Houma Realism — Waving Algerian Flag, Hanout Ammi Omar, Real Ground/Asphalt/Peeling Wall!
    TEX_ALGERIA_FLAG      = 47,
    TEX_HANOUT_OMAR       = 48,
    TEX_GROUND_REAL       = 49,
    TEX_ASPHALT_CRACKED   = 50,
    TEX_WALL_STREET       = 51,
    // v12.0.0: Authentic Algerian El Houma shopfronts & pasted street flyers (Barber+Bakery, Cafe+Pizzeria)
    TEX_HOUMA_SIGNS_1     = 52,
    TEX_HOUMA_SIGNS_2     = 53,
    // v13.0.0: Authentic Algerian earthen mud/clay adobe wall ('الطينة الجزائرية') & football club supporter murals!
    TEX_CLAY_PLASTER      = 54,
    TEX_CLUB_MURAL_1      = 55,
    TEX_CLUB_MURAL_2      = 56,
    TEX_COUNT             = 57
};

inline constexpr int EXT_GLB_COUNT = 106; // 0..95 CC0 catalog + 96..99 GitHub Innerscene CC0 1.0 realistic vehicles (+Police SUV!) + 100..104 v20 GitHub CC0 realistic high-detail cars (RedSedan/BlueHatch/CharcoalSUV/CrewPickup/SpectralGTRS) + 105 v20.1 Khronos CC0 CarConcept (163k verts, 213k tris)
inline constexpr bool kNoRoadBarriers = false; // v16.0.0: Clean perimeter stone bollards, coastal seawall Jersey barriers & shoulder guardrails (ZERO mid-road blockers!)
inline constexpr bool kMosquesEnabled = true; // v13.0.0: Mosques RE-ENABLED (Djamaa el Djazair walkable, Ketchaoua, neighborhood mosques + live praying worshipers + auto Adhan!)

// Settings keys controlled live by the transparent glassmorphic AlgiersSettingsOverlay!
enum SettingKey : int
{
    SET_QUALITY         = 0,  // legacy key (single FATAKA mode — value ignored; kept for save-file compat)
    SET_DRAW_DIST       = 1,  // 85..420 meters
    SET_SHADOW_SIZE     = 2,  // 2048 HD .. 4096 MAX (sub-HD shadows deleted)
    SET_FOV_DEG         = 3,  // 48..76 deg
    SET_CAM_SENS        = 4,  // 0.4..2.2
    SET_EXPOSURE        = 5,  // 0.72..1.35
    SET_VIBRANCE        = 6,  // 0.85..1.55
    SET_TIME_PRESET     = 7,  // 0=Midday, 1=GoldenSunset, 2=AlgiersNight, 3=FajrDawn
    SET_WEATHER         = 8,  // 0=Clear, 1=CoastalMist, 2=Overcast, 3=Rain
    SET_TRAFFIC_DENSITY = 9,  // 0..24
    SET_NPC_DENSITY     = 10, // 0..220 (draws closest crisp humans!)
    SET_AUTO_CAM        = 11, // 0/1
    SET_LACOSTE_PRESET  = 12, // 0..5
    SET_GARAGE_VEHICLE  = 13, // 0, 1..40 (asset-backed catalog), 97..99 (sport bikes); legacy 41..96 aliases rejected.
    SET_TELEPORT_SPOT   = 14, // 0..7 landmarks incl. inside walkable Mosque!
    SET_WATER_ULTRA     = 15, // 0/1
    SET_USE_EXT_HUMANS  = 16, // 0/1 (always realistic downloaded 20k-tri CC0 humans!)
    SET_HERO_STYLE      = 17, // 0=Athletic Tracksuit(88), 1=Young Man(60), 2=Street Youth(89), 3=Casual(61)
    SET_NITRO_TRIGGER   = 18, // 0/1 hold turbo nitro boost
    SET_HEADLIGHTS      = 19, // 0/1 or -1 toggle vehicle headlights
    SET_POLICE_SIREN    = 20, // 0/1 or -1 toggle DGSN police siren/strobe
    SET_CAM_VIEW_MODE   = 21, // 0=3rd, 1=close, 2=hood, -1=cycle
    SET_SALAT_SELECT    = 22, // 0=Fajr, 1=Dhuhr, 2=Asr, 3=Maghrib, 4=Isha
    SET_SALAT_ACTION    = 23, // 1=Start, 2=NextRukn, 3=Cancel
    SET_SALAT_AUTO      = 24, // 0=Manual, 1=Auto-guided
    SET_CAFE_SIT        = 25, // -1=toggle, 0=stand, 1=sit & drink mint tea in Grand Café
    SET_AI_TRAFFIC_PACE = 26, // 0.45..1.45 AI traffic pace (local or optional Groq City Director)
    SET_AI_NPC_PACE     = 27, // 0.55..1.45 AI pedestrian pace
    SET_DEBUG_OVERLAY   = 28, // 0/1 diagnostic FPS/bots/cars/collisions overlay
    SET_SHOP_BUY        = 29, // 1=CarTurbo, 2=TmaxTune, 3=LacostePack
    SET_SAVE_DINAR      = 30, // Restore saved DZD balance
    SET_SAVE_MISSION    = 31, // Restore saved mission index
    SET_SAVE_COMPLETED  = 32, // Restore completed mission count
    SET_SAVE_UPGRADES   = 33, // Restore packed turboLevel | (tmaxTune << 4)
    SET_HERO_PHONE_CALL = 34, // -1=toggle, 0=off, 1=phone held to ear (Dzair style!)
    SET_AUTO_FPS_GUARD  = 35, // 0/1 optional adaptive LOD quality if FPS drops < 26
    SET_MISSION_SELECT  = 36, // 0..23 jump to any LAMA gang mission chapter!
    SET_MISSION_SKIP_PARLEY = 37, // 1=skip active gang parley dialogue straight to action
    SET_SAVE_RESPECT    = 38, // Restore saved LAMA respect XP
    SET_CLEAR_WANTED    = 39, // Pay off heat / reset wanted stars
    // v9.0.0: Hanout Ammi Omar grocery shop & visual weapon armory commands!
    SET_HANOUT_BUY      = 40, // 0..13 authentic 100% Algerian product purchase
    SET_HANOUT_EVENT    = 41, // 1=open(bell+LAMA greet), 2=Ammi Omar reply, 3=close(bye), 4=LAMA thanks
    SET_EQUIP_WEAPON    = 42, // 0=Unarmed, 1=Krondari, 2=Pistol9mm, 3=Smoke Rym cigarette
    SET_BUY_AMMO        = 43, // +15 rounds 9mm ammo (400 DZD)
    SET_HERO_COVER      = 44  // v12.0.0: -1=toggle, 0=stand, 1=crouch/cover behind walls & cars ('اختباء')
};

struct ExternalGlbSlot
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint skinVbo = 0; // v7.0.0: per-vertex (aJoints[4], aWeights[4]) for 14-bone LBS humans & spinning car wheels!
    GLuint ebo = 0;
    GLuint albedoTex = 0;
    GLsizei indexCount = 0;
    float centerX = 0.0f;
    float centerZ = 0.0f;
    float minY = 0.0f;
    float uniformScale = 1.0f;
    float restHeightM = 1.78f;
    float yawFixRad = 0.0f;
    float metallic = 0.0f;
    float roughness = 0.55f;
    float clearcoat = 0.0f;
    bool isHuman = false;
    bool isCar = false;
    bool isFoliage = false;
    bool hasLbsSkin = false;
    bool hasWheelRig = false;
    float wheelFrontZ = -1.25f;
    float wheelRearZ = 1.25f;
    float wheelY = 0.34f;
    float wheelTrackHalfX = 0.78f;
    Core::FittedHumanSkeleton skeleton{};
    bool hasTex = false;
    bool ready = false;
    void Destroy();
};

// Audio & Voice event codes passed up to AlgiersAudioManager.java
enum AudioEventCode : int
{
    AE_NONE             = 0,
    AE_LIGHTER_FLICK    = 1,
    AE_SMOKE_INHALE     = 2,
    AE_SMOKE_EXHALE     = 3,
    AE_KRONDARI_CLICK   = 4,
    AE_KRONDARI_SLASH   = 5,
    AE_PISTOL_SHOT      = 6,
    AE_PISTOL_RELOAD    = 7,
    AE_CASING_CLINK     = 8,
    AE_HORN_DZ          = 9,
    AE_TMAX_BEEP        = 10,
    AE_CRASH            = 11,
    AE_TRAFFIC_HONK     = 12,

    // Contextual clear Algerian voice triggers (mapped to Data/algerian_voice_lines.json)
    AE_VOICE_START      = 100,
    AE_VOICE_MAQAM      = 101,
    AE_VOICE_MOSQUE     = 102,
    AE_VOICE_CASBAH     = 103,
    AE_VOICE_CAFE       = 104,
    AE_VOICE_MOUNT_TMAX = 105,
    AE_VOICE_WHEELIE    = 106,
    AE_VOICE_FAST_TMAX  = 107,
    AE_VOICE_ENTER_CAR  = 108,
    AE_VOICE_CRASH      = 109,
    AE_VOICE_SMOKE      = 110,
    AE_VOICE_EXHALE     = 111,
    AE_VOICE_KRONDARI   = 112,
    AE_VOICE_PISTOL     = 113,
    AE_VOICE_RELOAD     = 114,
    AE_VOICE_HONK_REACT = 115,
    AE_VOICE_GREET      = 116,
    AE_VOICE_HAMMA      = 117,
    AE_VOICE_MEME       = 118,
    AE_POLICE_ALERT     = 119,
    AE_POLICE_BUSTED    = 120,
    AE_POLICE_ESCAPED   = 121,
    // v8.0.0: Tactical gunshot panic, crisp hit & lethal kill confirmation SFX!
    AE_PED_PANIC        = 122,
    AE_HIT_CONFIRM      = 123,
    AE_KILL_CONFIRM     = 124,
    // v9.0.0: Authentic Algerian street SFX + Hanout Ammi Omar (حانوت عمي عمر) neural human Arabic voices!
    AE_SHOP_BELL        = 125,
    AE_CASH_REGISTER    = 126,
    AE_SODA_OPEN        = 127,
    AE_FOOD_CRUNCH      = 128,
    AE_DODANE_THUMP     = 129,
    AE_SCOOTER_REV      = 130,
    AE_FLAG_FLAP        = 131,
    AE_FOOTSTEP_CONCRETE = 132,
    AE_WEAPON_EQUIP     = 133,
    AE_CAR_DOOR_SLAM    = 134,
    AE_STREET_CROWD     = 135,
    AE_HANOUT_LAMA_GREET = 136,
    AE_HANOUT_OMAR_GREET = 137,
    AE_HANOUT_BUY_DRINK  = 138,
    AE_HANOUT_BUY_FOOD   = 139,
    AE_HANOUT_BUY_SNACK  = 140,
    AE_HANOUT_BUY_CIG    = 141,
    AE_HANOUT_NO_MONEY   = 142,
    AE_HANOUT_OMAR_BYE   = 143,
    AE_HANOUT_LAMA_THANKS = 144,
    AE_VENDOR_GARANTITA  = 145,
    AE_HANOUT_BUY_CAFE   = 146,
    AE_HANOUT_OMAR_GREET2 = 147,
    // v7.0.0: 24 neural AI Arabic mission voices (200+id = parley meet, 300+id = mission complete!)
    AE_MISSION_MEET_BASE = 200,
    AE_MISSION_DONE_BASE = 300
};

enum class TimeOfDayPreset : int
{
    Midday = 0,
    GoldenSunset = 1,
    AlgiersNight = 2,
    FajrDawn = 3
};

// v20.0.0 FATAKA-OVERHAUL: single quality mode. All lower tiers deleted — Ultra4K only.
enum class GraphicsQuality : int
{
    Low     = 0,
    Medium  = 1,
    High    = 2,
    Ultra4K = 2   // alias: HIGH is the old FATAKA path
};

struct GpuVertex
{
    float px, py, pz;
    float nx, ny, nz;
    float u, v;
    float r, g, b, a;
};

struct GpuDrawBatch
{
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    GLsizei indexCount = 0;
    Core::Vec3 baseLinear{1.0f, 1.0f, 1.0f};
    float alpha = 1.0f;
    Core::Vec3 emissive{0.0f, 0.0f, 0.0f};
    float metallic = 0.0f;
    float roughness = 0.65f;
    float clearcoat = 0.0f;
    bool doubleSided = false;
    bool alphaBlend = false;
    bool isPaintSlot = false; // allows per-instance tinting for AI traffic cars
    int humanTintChannel = 0; // 0=none, 1=primary, 2=secondary, 3=accent, 4=skin
    int texSlot = -1;
    float uvScaleX = 1.0f;
    float uvScaleY = 1.0f;
    float triplanarFreq = 0.0f; // 0 = mesh UV, >0 = world-space seamless triplanar freq (1/m)
    float matKind = 0.0f;       // 0=std,1=travertine,2=plaster,3=asphalt,4=glass,5=car,6=foliage
    float bumpStrength = 0.0f;  // derivative relief bump intensity
    std::uint64_t metalMesh = 0; // IRenderDevice MeshHandle (0 = Metal mesh not created)
};

struct BarrierCollider
{
    float cx = 0.0f;
    float cz = 0.0f;
    float cosY = 1.0f;
    float sinY = 0.0f;
    float hx = 1.0f;
    float hz = 0.5f;
};

struct GpuMesh
{
    std::vector<GpuDrawBatch> batches;
    void Destroy();
};

struct FxParticle
{
    Core::Vec3 pos;
    Core::Vec3 vel;
    Core::Vec3 color{0.9f, 0.92f, 0.95f};
    float alpha = 0.7f;
    float size = 0.2f;
    float grow = 0.4f;
    float age = 0.0f;
    float life = 1.0f;
    float rot = 0.0f;
    float softness = 1.4f;
    bool additive = false;
};

struct BulletTracer
{
    Core::Vec3 start;
    Core::Vec3 end;
    float age = 0.0f;
    float life = 0.09f;
};

struct DecalQuad
{
    Mat4 model;
    int texSlot = -1;
    float roughness = 0.72f;
    float metallic = 0.0f;
    Core::Vec3 emissive{0.0f, 0.0f, 0.0f};
    bool isSign = false; // crisp billboard/road-sign/logo shader mode (matKind=7)
};

// Lifelike Algerian Pedestrian AI Bot Behaviors ("بوتات جزائريين واقعيين")
enum class NpcBehavior : int
{
    WalkingSidewalk = 0, // Natural sidewalk stroll with predictive obstacle avoidance
    TalkingOnPhone  = 1, // Smartphone held to ear, head nods & free hand gesturing!
    CheckingPhone   = 2, // Looking down reading/texting on glowing smartphone
    ChattingPair    = 3, // Two neighbors facing each other animating hand gestures
    SmokingCasual   = 4, // Relaxed smoke near Cafe El Bahdja with rising wisps
    PoliceDirecting = 5, // DGSN officer at barrage waving traffic through smoothly
    CafeStanding    = 6, // Relaxed Algerian cafe regular chatting & sipping
    MosqueVisitor   = 7, // Respectful visitor in white qamis & chachia near mosque
    TakingPhotoMaqam= 8, // Tourist/local holding phone up photographing Maqam Echahid!
    ReactiveDodge   = 9, // Stepping aside quickly if player sprints/drives close
    CafeSeated      = 10,// Seated naturally on a real Cafe El Bahdja chair sipping coffee/smoking
    MosquePraying   = 11,// Respectful worshiper kneeling/standing facing Qibla inside mosque
    AdmiringCar     = 12,// Algiers street local pausing to admire parked BMW M4 / supercar & snap a photo!
    WindowShopping  = 13,// Pausing calmly at shopfront/hanout window along the boulevard
    CrosswalkLook   = 14 // Brief realistic left-right curb check before strolling onward
};

struct AlgerianNpc
{
    int extGlbSlot = -1;   // 60..71 realistic ~19.5k-tri CC0 human GLB (-1 = seamless Lacoste articulated)
    bool isSeated = false;
    bool isPraying = false;
    Core::Vec3 pos{0, 0, 0};
    Core::Vec3 vel{0, 0, 0};
    Core::Vec3 homePos{0, 0, 0};
    Core::Vec3 walkGoal{0, 0, 0};
    float yawRad = 0.0f;
    float targetYawRad = 0.0f;
    float walkSpeed = 1.45f;
    float gaitPhase = 0.0f;
    float headLookYawRad = 0.0f;
    float headLookPitchRad = 0.0f;
    float stateTimer = 0.0f;
    float actionPhase = 0.0f;
    float waveTimer = 0.0f;
    float smokeTimer = 0.0f;
    float heightScale = 1.0f;
    int headGear = 0;      // 0=fade hair, 1=Lacoste cap, 2=white chachia, 3=DGSN police cap
    bool wearLacoste = false;
    bool holdPhoneEar = false;
    bool holdPhoneLow = false;
    bool holdPhoneCam = false;
    bool isPairLeader = false;
    int pairIndex = -1;
    int waypointBase = 0;
    int waypointCount = 0;
    int waypointCur = 0;
    NpcBehavior behavior = NpcBehavior::WalkingSidewalk;
    NpcBehavior baseBehavior = NpcBehavior::WalkingSidewalk;
    Core::Vec3 colPrimary{0.02f, 0.24f, 0.11f};
    Core::Vec3 colSecondary{0.78f, 0.80f, 0.82f};
    Core::Vec3 colAccent{0.04f, 0.10f, 0.26f};
    Core::Vec3 colPants{0.08f, 0.10f, 0.14f};
    Core::Vec3 colSkin{0.58f, 0.34f, 0.20f};
    // v6.0.0 Autonomous AI & GPU Bone Skinning fields
    float bodyScaleXZ = 1.0f;
    float moveBlend01 = 0.0f;
    float sprintBlend01 = 0.0f;
    float armBlend01 = 0.0f;
    float goalX = 0.0f;
    float goalZ = 0.0f;
    bool hasGoal = false;
    float prevCheckX = 0.0f;
    float prevCheckZ = 0.0f;
    float stuckTimerS = 0.0f;
    float totalDistMovedM = 0.0f;
    float stateCooldownS = 0.0f;
    bool seatedExact = false;
    bool isStageMusician = false;
    bool isCafeWaiter = false;
    // v7.0.0 GTA Police / Troublemaker / Combat fields
    bool isCriminal = false;       // Street troublemaker chased autonomously by DGSN officers!
    bool isArmedPolice = false;    // Armed DGSN officer pursuing wanted player or criminals
    float hp = 100.0f;
    float downedTimerS = 0.0f;
    float fireCooldownS = 0.0f;
    int chaseTargetNpc = -1;
    // v8.0.0 Realistic Gunfire Reaction & Lethal Ragdoll Combat fields!
    enum class CombatState : uint8_t { Calm = 0, Startled = 1, Fleeing = 2, ProneDuck = 3, WoundedStagger = 4, Dying = 5, Dead = 6 };
    CombatState combatState = CombatState::Calm;
    float panicTimerS = 0.0f;      // Time left fleeing or holding prone duck after gunfire
    float staggerTimerS = 0.0f;    // Brief bullet-impact stagger before resuming flee/collapse
    float fall01 = 0.0f;           // Smooth collapse progress [0=standing .. 1=flat dead on ground]
    float fallDirSign = 1.0f;      // +1 = backward onto back, -1 = face-down forward
    float duckBlend01 = 0.0f;      // Smooth drop into prone duck position
    float bloodPool01 = 0.0f;      // Flat dark-crimson pool expansion beneath collapsed body
    float threatX = 0.0f;
    float threatZ = 0.0f;
    bool cashDropped = false;
    bool prefersProne = false;     // ~38% drop prone covering head; ~62% sprint away fleeing!
};

struct HumanPalette
{
    Core::Vec3 primary{0.02f, 0.24f, 0.11f};
    Core::Vec3 secondary{0.78f, 0.80f, 0.82f};
    Core::Vec3 accent{0.04f, 0.10f, 0.26f};
    Core::Vec3 pants{0.02f, 0.24f, 0.11f};
    Core::Vec3 skin{0.58f, 0.34f, 0.20f};
    int headGear = 1;
    bool showLacosteBadge = true;
};

struct HumanPose
{
    float pelvisY = 0.90f;
    float pelvisYaw = 0.0f;
    float torsoLeanX = 0.0f;  // + leans forward
    float torsoRollZ = 0.0f;
    float torsoTwistY = 0.0f;
    float headYaw = 0.0f;
    float headPitch = 0.0f;
    float breathScale = 1.0f;

    float hipLPitch = 0.0f, kneeLPitch = 0.0f, ankleLPitch = 0.0f;
    float hipRPitch = 0.0f, kneeRPitch = 0.0f, ankleRPitch = 0.0f;
    float hipSpread = 0.0f; // outward splay for seated TMAX pose

    float shLPitch = 0.0f, shLRoll = 0.0f, elbLPitch = 0.0f;
    float shRPitch = 0.0f, shRRoll = 0.0f, elbRPitch = 0.0f;

    bool showPhoneR = false;
    bool phoneVerticalCam = false;
    bool showCigaretteR = false;
    bool showKrondariR = false;
    bool showPistolR = false;
};

struct TouchInputState
{
    float moveX = 0.0f;       // [-1 left .. +1 right]
    float moveY = 0.0f;       // [-1 back .. +1 forward]
    float throttle = 0.0f;    // [0..1]
    float brake = 0.0f;       // [0..1]
    float steer = 0.0f;       // [-1..+1]
    bool sprint = false;
    bool jump = false;
    bool handbrake = false;
    bool wheelie = false;
    bool horn = false;
    bool attack = false;
    bool aim = false;

    // One-shot pulse actions (consumed once inside Step)
    bool pulseMountToggle = false;
    bool pulseSmokeToggle = false;
    bool pulseSmokePuff = false;
    bool pulseReload = false;
    bool pulseHorn = false;
    bool pulseGreet = false;
    bool pulseNextVehicle = false;
    bool pulseNextLacoste = false;
    bool pulseNextTime = false;
    bool pulseNextDistrict = false;
    bool pulseStealCar = false; // v19.0.0 FATAKA: GTA-style street carjacking of the nearest AI traffic car
    int  pendingWeaponSlot = -1;

    float pendingCamDeltaX = 0.0f;
    float pendingCamDeltaY = 0.0f;
};

class NativeEngine
{
public:
    NativeEngine();
    ~NativeEngine();

    bool InitGL();
    void ShutdownGL();
    void Resize(int width, int height);
#if defined(ELBAHDJA_METAL)
    void EnsureMetalTargets(std::uint32_t width, std::uint32_t height);
    void CreateMetalPipelines();
    void MetalPushFrameUniforms(const Mat4& viewProj, const Mat4& lightVP0, const Mat4& lightVP1) const;
    struct MetalDrawParams {
        std::uint64_t mesh = 0;
        std::uint32_t indexCount = 0;
        Mat4 model = Mat4::Identity();
        Mat4 localNorm = Mat4::Identity();
        bool hasLocalNorm = false;          // false → identity (rigid static)
        bool hasBones = false;              // false → zeroed dummy LBS bound by backend
        const float* bones = nullptr;       // 14 * 16 floats, column-major (required if hasBones)
        float rigA[4] = {1.0f, 0.0f, 0.0f, 0.0f};   // rigA.w: 0 rigid, 1 LBS-14, 3 wheel, <0 wind/flag
        float rigB[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        float rigC[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        Core::Vec3 base{1.0f, 1.0f, 1.0f};
        float alpha = 1.0f;
        Core::Vec3 emissive{0.0f, 0.0f, 0.0f};
        float emissiveBoost = 1.0f;
        float uvScaleX = 1.0f, uvScaleY = 1.0f;
        float metallic = 0.0f, roughness = 0.8f, clearcoat = 0.0f;
        float triplanar = 0.0f, matKind = 0.0f, bumpStrength = 0.0f;
        float hasTex = 0.0f, texMode = 0.0f;
        std::uint64_t albedo = 0;           // 0 → 1x1 white dummy
        std::uint64_t lacoste = 0;          // 0 → bound only when texMode != 0
        bool blend = false, doubleSided = false;
    };
    void MetalDraw(const MetalDrawParams& p);
    void MetalDrawShadow(const MetalDrawParams& p);
    void MetalShadowPass(const Mat4& nearVP, float nearCullRadiusM);
    void MetalSkyDraw(const Vec3& fwd, const Vec3& right, const Vec3& up, float fovDeg, float aspect);
    void MetalTerrainDraw(const std::uint64_t mesh, int indexCount);
    void MetalWaterDraw();
    void MetalParticlesDraw(const Vec3& camRight, const Vec3& camUp);
    void MetalParticleEmit(const Vec3& camRight, const Vec3& camUp, const Vec3& worldPos, float size, float rot,
                           const Vec3& rgb, float alpha, float softness, bool additive);
    void MetalFillDraw(const MetalDrawParams& p, ElBahdja::Render::Metal::FatakaDrawUniforms& du) const;
#endif
    void UploadTextureRGBA(int slot, int width, int height, const uint8_t* rgbaPixels);
    void SetQuality(int qualityLevel);
    void SetTimeOfDay(int preset);
    void SetPaused(bool paused);
    void SetCustomWaypoint(float x, float z, bool enabled);

    void UploadExternalMesh(int slot, const float* pnuVerts, int vertCount,
                            const uint32_t* indices, int indexCount,
                            const uint8_t* rgbaPixels, int texW, int texH,
                            float targetMaxMeters, float yawFixRad,
                            float metallic, float roughness, float clearcoat, int flags);
    int GetLoadedExternalMeshCount() const;
    void SetGraphicsSetting(int key, float value);

    // Input setters called from UI thread (synchronized via mutex)
    void SetMoveStick(float x, float y);
    void SetDrivingControls(float throttle, float brake, float steer, bool handbrake, bool wheelie);
    void SetHoldFlags(bool sprint, bool attack, bool aim, bool jump);
    void AddCameraDrag(float dxPixels, float dyPixels);
    void TriggerAction(int actionId, int param);

    // Main GL render-thread frame tick
    void RenderFrame(float dtSec);

#if defined(ELBAHDJA_METAL)
    // v20.0.0 FATAKA: iOS Metal (MSL) backend. Default-off at runtime; enabled
    // explicitly by the iOS shell AFTER the CAMetalLayer is attached. Engine
    // never creates the layer — the shell owns it.
    bool InitMetal();
    void SetMetalLayer(void* caMetalLayer); // CAMetalLayer* — required before InitMetal()
    void SetMetalEnabled(bool enabled);
    bool MetalEnabled() const { return metalEnabled_; }
    ElBahdja::Render::IRenderDevice* MetalDevicePtr() { return metalDevice_.get(); }
#endif

    // Snapshot & audio queue for Java HUD / AudioManager
    int DrainAudioEvents(int* outBuf, int maxCount);
    int CopyHudTelemetry(float* outBuf, int maxFloats) const;
    std::string GetActivePlateString() const;
    std::string GetActiveVehicleNameAr() const;
    std::string GetLastInitError() const;
    const std::string& GetGlRenderer() const { return glRenderer_; }
    const std::string& GetGlVendor() const { return glVendor_; }

    // DZAIR-SHIELD v14.0.0: Authenticated Save, Challenge-Response, Asset HMAC & Deep Scan API
    bool        LoadSignedSave(const std::string& token, const std::string& deviceSalt, uint32_t minSeq);
    bool        MigrateLegacySaveOnce(int dinar, int respect, int missionId, int completed, int upgrades);
    std::string ExportSignedSave(const std::string& deviceSalt);
    uint32_t    GetShieldSaveSeq() const;
    std::string GetShieldChallenge() const;
    bool        SubmitShieldResponse(const std::string& challengeStr, uint32_t javaFlags,
                                     const std::string& certSha256, const std::string& assetRoot,
                                     const std::string& macHex, const void* jniFnTablePtr);
    bool        VerifyAssetManifest(const std::string& canonical, const std::string& hmacHex);
    void        MarkAssetsVerified(const std::string& rootHex);
    void        RunDeepSecurityScan(const void* jniFnTablePtr = nullptr);
    std::string GetShieldSummary() const;
    std::string GetShieldAttestationJson() const;

    // Deterministic world-integrity verification metrics (used by tests & soak suite)
    int GetBarrierTotalCount() const noexcept
    {
        return static_cast<int>(jerseys_.size() + guardrails_.size() + barrages_.size() + bollards_.size());
    }
    int GetNpcTotalCount() const noexcept { return static_cast<int>(npcs_.size()); }
    int GetNpcInsideSolidCount() const noexcept;
    int GetMovedNpcCount(float minDistM = 1.0f) const noexcept;
    int GetTrafficInMosqueOrCafeCount() const noexcept;
    int GetActiveTrafficCount() const noexcept { return static_cast<int>(traffic_.GetAgents().size()); }

private:
    bool CompileAllShaders();
    void BuildShadowFBO(int size, int cascades = 2);
    void RebuildEnvCubemap();
    void ApplyTextureFilterQuality();
    Mat4 BuildSnappedLightVP(const Core::Vec3& center, float halfExtent, int mapSize) const;
    void BuildStaticWorldMeshes();
    void BuildProceduralPropsAndDecals();
    void BuildCharacterAndVehicleMeshes();

    GpuMesh UploadSceneModel(const AssetForge::SceneModel& model, float clearcoatForPaint = 0.0f, float paintFinishCode = 0.0f);
    GpuDrawBatch CreateUnitBoxBatch(const Core::Vec3& linearCol, float metallic, float roughness,
                                    const Core::Vec3& emissive = {0, 0, 0});
    GpuDrawBatch CreateTexturedQuadBatch();

    void StepSimulation(float dt);
    void UpdateCamera(float dt);
    void MountNearestOrExit();
    void CycleAndMountNextVehicle();
    void CarjackNearestTrafficVehicle();
    void TeleportToDistrict(int idx);
    void EmitTexturedQuadDouble(const Mat4& model);
    void PushAudio(AudioEventCode code);

    void RenderShadowCasters(const Mat4& lightVP, float shCull, bool farMacroOnly);
    void RenderShadowPass(const Mat4& nearVP, const Mat4& farVP, bool updateFar);
    void RenderSkyDome(const Core::Vec3& fwd, const Core::Vec3& right, const Core::Vec3& up,
                       float fovDeg, float aspect);
    void RenderTerrain(const Mat4& viewProj, const Mat4& lightVP, const Mat4& lightVP1);
    void RenderWater(const Mat4& viewProj);
    void AddBarrierObb(float cx, float cz, float yawRad, float hx, float hz);
    bool IsPointClearOfBarriers(float x, float z, float radius) const;
    Core::Vec3 FindSafeStandingPos(const Core::Vec3& desired, float radius, float refYaw,
                                   const Core::Vec3* fallbackCenter = nullptr) const;
    bool DetectNearbyCover(const Core::Vec3& pos, float radiusM, Core::Vec3& outNormal) const;
    void UpdateFrustumPlanes(const Mat4& viewProj);
    bool ResolveCircleBarriers(Core::Vec3& pos, Core::Vec3& vel, float radius, float& outImpactMs) const;
    bool RaycastBarriers(const Core::Vec3& origin, const Core::Vec3& dirUnit, float maxDist,
                         float& outDist, Core::Vec3& outHitPos, Core::Vec3& outHitNorm) const;
    void BroadcastGunshotPanic(const Core::Vec3& origin, float radiusM);
    void DamageNpc(AlgerianNpc& np, float dmg, const Core::Vec3& hitPos, const Core::Vec3& shotDir, bool isHeadshot);
    void SpawnImpactSparksAndDust(const Core::Vec3& pos, const Core::Vec3& norm, bool isBlood);
    void SpawnImpactSparks(const Core::Vec3& pos, int count);
    void RenderPbrMesh(const GpuMesh& mesh, const Mat4& model, const Core::Vec3* paintOverride = nullptr,
                       bool castShadowOnly = false, const Mat4* lightVP = nullptr, float emissiveBoost = 1.0f);
    void RenderBatch(const GpuDrawBatch& b, const Mat4& model, const Core::Vec3* colorTint = nullptr,
                     float emissiveBoost = 1.0f, const float (*rigA)[4] = nullptr, const float (*rigB)[4] = nullptr);
    void RenderArticulatedHero(bool seatedOnTmax, const Mat4& seatTransform, bool shadowOnly, const Mat4* lightVP);
    void RenderAnatomicalHuman(const Mat4& rootMat, const HumanPalette& pal, const HumanPose& pose,
                               bool shadowOnly, const Mat4* lightVP);
    void RenderHumanMeshTinted(const GpuMesh& mesh, const Mat4& model, const HumanPalette& pal,
                               bool pantsPrimary, bool shadowOnly, const Mat4* lightVP);
    void InitAlgerianNpcs();
    void StepAlgerianNpcs(float dt);
    void RenderAlgerianNpcs(bool shadowOnly, const Mat4* lightVP);
    void ResolveVehicleToVehicleAndHero();
    void RenderParticles(const Mat4& viewProj, const Core::Vec3& camRight, const Core::Vec3& camUp);

    // Core simulation (shared verbatim with Unreal Engine 5 module!)
    Core::AlgiersWorldData world_;
    Core::HeroControllerCore hero_;
    Core::TMAXSimulator tmax_;
    std::vector<Core::CarSpec> carCatalog_;
    std::vector<Core::CarSimulator> cars_;
    Core::AlgiersTrafficSimulation traffic_;

    // Vehicle index: -1 = on foot, 0 = TMAX 560, 1..7 = cars_[0..6], 8..10 = bikes_[0..2] (v21 hyperbikes)
    int activeVehicleIdx_ = -1;
    int nearVehicleIdx_ = -1;
    float nearVehicleDist_ = 999.0f;
    int currentLacostePreset_ = 0;
    int currentDistrictTeleport_ = 0;
    Core::AlgiersDistrict lastAnnouncedDistrict_ = Core::AlgiersDistrict::RiadhElFeth;
    float voiceCooldownS_ = 0.0f;
    float fastTmaxVoiceCooldownS_ = 0.0f;
    float wheelieVoiceCooldownS_ = 0.0f;
    bool playedIntroVoice_ = false;

    // Camera state
    Core::Vec3 camPos_{0.0f, 45.0f, 54.0f};
    Core::Vec3 camTarget_{0.0f, 44.0f, 42.0f};
    float camYawRad_ = 0.0f;
    float camPitchRad_ = 0.24f;
    float camFovDeg_ = 56.0f;
    float camDragIdleTimer_ = 0.0f;
    float camShake_ = 0.0f;

    // Timing & settings
    int viewW_ = 1280;
    int viewH_ = 720;
    float worldTimeS_ = 0.0f;
    float simAccumS_ = 0.0f;
    float smoothedFps_ = 60.0f;
    float driftSmokeAccum_ = 0.0f;
    float flameSparkAccum_ = 0.0f;
    float stepDustAccum_ = 0.0f;
    float heroGaitPhase_ = 0.0f;
    float heroSpeedSmooth_ = 0.0f;
    float heroSprintBlend_ = 0.0f;
    float heroSteerLean_ = 0.0f;
    float prevHeroYaw_ = 0.0f;
    bool paused_ = false;
    bool glReady_ = false;
#if defined(ELBAHDJA_METAL)
    bool metalEnabled_ = false;   // runtime toggle (iOS shell can disable)
    bool metalReady_ = false;     // world fully built on Metal
    // Metal backend state (v20 FATAKA). Handles are IRenderDevice handles (0 = invalid).
    std::unique_ptr<ElBahdja::Render::IRenderDevice> metalDevice_;
    std::uint64_t metalDrawable_ = 0;   // frame-scoped drawable wrapper (AttachDrawable)
    std::uint64_t metalDepthTex_ = 0;   // main-pass MSAA resolve depth (DepthTarget)
    std::uint64_t metalShadowTex_ = 0;  // single-cascade shadow depth (DepthTarget + ShaderRead)
    std::uint64_t metalWhiteTex_ = 0;   // 1x1 white albedo fallback
    std::uint64_t metalEnvTex_ = 0;     // procedural sky/IBL cube (all 5 mips owned)
    std::uint64_t metalPsoOpaque_ = 0;     // back-cull, no blend
    std::uint64_t metalPsoOpaqueDbl_ = 0;  // no cull, no blend
    std::uint64_t metalPsoBlend_ = 0;      // back-cull + alpha blend
    std::uint64_t metalPsoBlendDbl_ = 0;   // no cull + alpha blend
    std::uint64_t metalPsoShadow_ = 0;     // depth-only, 2x depth bias slope
    std::uint64_t metalPsoSky_ = 0;        // fullscreen procedural sky (depth off)
    std::uint64_t metalPsoTerrain_ = 0;    // splat terrain (depth on, no cull)
    std::uint64_t metalPsoWater_ = 0;      // Bay of Algiers water (alpha blend)
    std::uint64_t metalPsoParticle_ = 0;   // billboards, normal alpha blend
    std::uint64_t metalPsoParticleAdd_ = 0;// billboards, additive (SrcAlpha, One)
    std::uint64_t metalSkyMesh_ = 0;       // 4-vert fullscreen quad (indexed)
    std::uint64_t metalParticleQuadMesh_ = 0; // 4-vert billboard quad (indexed)
    std::uint64_t metalWaterMesh_ = 0;     // Bay water warped grid
    std::uint32_t metalWaterIdxCount_ = 0;
    std::uint64_t metalTex_[TEX_COUNT] = {};
    std::uint64_t metalExtMesh_[EXT_GLB_COUNT] = {};
    std::uint64_t metalExtTex_[EXT_GLB_COUNT] = {};
    std::uint32_t metalDepthW_ = 0;
    std::uint32_t metalDepthH_ = 0;
    void* metalLayer_ = nullptr; // CAMetalLayer* owned by the iOS shell (never freed here)
#endif
    TimeOfDayPreset timePreset_ = TimeOfDayPreset::Midday; // v16.0.0 DEFAULT: Crisp sunlit Mediterranean Algiers (true grey concrete Maqam & vivid sky!)
    GraphicsQuality quality_ = GraphicsQuality::Low; // auto-detected at start; see SetQuality
    std::string lastError_;

    // Input & thread-safe telemetry/audio queues
    mutable std::mutex inputMtx_;
    TouchInputState input_;
    bool customWaypointEnabled_ = false;
    Core::Vec2 customWaypointXZ_{};
    std::vector<int> audioQueue_;
    mutable std::mutex hudMtx_;
    std::vector<float> hudSnapshot_;
    std::string activePlateStr_ = "01656 926 16";
    std::string activeVehNameAr_ = "على الأقدام";

    // Lighting computed per frame
    Core::Vec3 sunDir_{0.52f, 0.76f, 0.38f};
    Core::Vec3 sunColor_{3.1f, 2.92f, 2.52f};
    Core::Vec3 skyColor_{0.38f, 0.68f, 1.05f};
    Core::Vec3 bounceColor_{0.46f, 0.39f, 0.29f};
    Core::Vec3 fogColor_{0.44f, 0.78f, 1.02f};
    Core::Vec3 skyZenith_{0.03f, 0.28f, 0.88f};
    Core::Vec3 skyHorizon_{0.45f, 0.82f, 1.02f};
    Core::Vec3 sunDiscCol_{1.0f, 0.96f, 0.82f};
    float fogStart_ = 175.0f;
    float fogEnd_ = 880.0f;
    float exposure_ = 0.95f;
    float vibrance_ = 0.90f;
    float nightFactor_ = 0.0f;

    // Dynamic lights (0=flame/muzzle, 1=vehicle LED, 2=police barrage beacon)
    Core::Vec3 pt0Pos_{0, 0, 0}; float pt0Rad_ = 0.0f; Core::Vec3 pt0Col_{0, 0, 0};
    Core::Vec3 pt1Pos_{0, 0, 0}; float pt1Rad_ = 0.0f; Core::Vec3 pt1Col_{0, 0, 0};
    Core::Vec3 pt2Pos_{0, 0, 0}; float pt2Rad_ = 0.0f; Core::Vec3 pt2Col_{0, 0, 0};
    float mosqueProx01_ = 0.0f;

    // GL shaders
    GLuint progShadow_ = 0;
    GLuint progPbr_ = 0;
    GLuint progTerrain_ = 0;
    GLuint progSky_ = 0;
    GLuint progWater_ = 0;
    GLuint progParticle_ = 0;

    // Cached PBR uniform locations
    struct PbrLocs
    {
        GLint uModel = -1, uLocalNorm = -1, uViewProj = -1, uLightVP = -1, uLightVP1 = -1, uUVScale = -1;
        GLint uRigA = -1, uRigB = -1, uRigC = -1, uBones = -1;
        GLint uBaseColor = -1, uEmissive = -1, uMetallic = -1, uRoughness = -1, uClearcoat = -1;
        GLint uHasTex = -1, uTriplanar = -1, uMatKind = -1, uBumpStrength = -1;
        GLint uUseShadow = -1, uShadowTexel = -1, uHasCascade1 = -1, uNightFactor = -1, uTime = -1;
        GLint uScreenParams = -1;
        GLint uCamPos = -1, uSunDir = -1, uSunColor = -1, uSkyColor = -1, uBounceColor = -1;
        GLint uFogColor = -1, uFogStart = -1, uFogEnd = -1, uExposure = -1, uVibrance = -1, uRain = -1;
        GLint uPt0PosR = -1, uPt0Col = -1, uPt1PosR = -1, uPt1Col = -1, uPt2PosR = -1, uPt2Col = -1;
        GLint uAlbedoTex = -1, uShadowMap = -1, uLacosteTex = -1, uEnvMap = -1;
    } pbrLoc_{};

    struct ShadowLocs
    {
        GLint uLightMVP = -1, uLocalNorm = -1;
        GLint uRigA = -1, uRigB = -1, uRigC = -1, uBones = -1;
    } shadowLoc_{};

    struct TerrainLocs
    {
        GLint uViewProj = -1, uLightVP = -1, uLightVP1 = -1;
        GLint uTexPlaza = -1, uTexGrass = -1, uTexRock = -1, uTexAsphalt = -1, uShadowMap = -1, uEnvMap = -1;
        GLint uUseShadow = -1, uShadowTexel = -1, uHasCascade1 = -1, uScreenParams = -1;
        GLint uCamPos = -1, uSunDir = -1, uSunColor = -1, uSkyColor = -1, uBounceColor = -1;
        GLint uFogColor = -1, uFogStart = -1, uFogEnd = -1, uExposure = -1, uVibrance = -1, uRain = -1;
        GLint uPt0PosR = -1, uPt0Col = -1, uPt1PosR = -1, uPt1Col = -1, uPt2PosR = -1, uPt2Col = -1;
    } terrLoc_{};

    struct SkyLocs
    {
        GLint uCamFwd = -1, uCamRight = -1, uCamUp = -1;
        GLint uTanHalfFov = -1, uAspect = -1;
        GLint uSunDir = -1, uZenithCol = -1, uHorizonCol = -1, uSunDiscCol = -1;
        GLint uTime = -1, uNightFactor = -1, uScreenParams = -1;
    } skyLoc_{};

    struct WaterLocs
    {
        GLint uViewProj = -1, uCamPos = -1, uSunDir = -1, uSunColor = -1;
        GLint uSkyColor = -1, uFogColor = -1, uTime = -1, uRain = -1, uEnvMap = -1;
    } waterLoc_{};

    // v12.0.0: Cached progParticle_ uniform locations (eliminates per-frame glGetUniformLocation!)
    struct ParticleLocs
    {
        GLint uViewProj = -1, uCamRight = -1, uCamUp = -1;
        GLint uWorldPos = -1, uSize = -1, uRot = -1, uColor = -1, uSoftness = -1;
    } particleLoc_{};

    // v12.0.0: True 6-plane Gribb-Hartmann view-frustum culling (zero off-screen draw overhead!)
    struct FrustumPlane { float a = 0.0f, b = 0.0f, c = 0.0f, d = 0.0f; };
    FrustumPlane frustumPlanes_[6]{};
    bool frustumValid_ = false;

    // v16.0.0 Hardware Fast-Z Depth-Only 2048 HD Shadow Map Atlas (near | far)
    GLuint shadowFbo_ = 0;
    GLuint shadowDepthTex_ = 0;
    int shadowSize_ = 2048;
    int shadowCascades_ = 1;
    int maxTexSize_ = 4096;
    std::string glRenderer_;   // GL_RENDERER, cached on init (device tier probing)
    std::string glVendor_;     // GL_VENDOR
    int shadowFrameCounter_ = 0;
    int pausedFrameSkip_ = 0;
    bool farCascadeValid_ = false;
    Mat4 lastFarLightVP_ = Mat4::Identity();
    float maxAniso_ = 1.0f;
    float activeAniso_ = 1.0f;

    // v11.0 Dynamic 5-Mip Roughness Pre-Convolved Procedural HDR Sky Cubemap (IBL)
    GLuint envCubeTex_ = 0;
    int envBakedTimePreset_ = -1;
    int envBakedWeather_ = -1;

    // v11.0 Built-in Live Frame Profiler counters & smoothed timings
    uint32_t frameDrawCalls_ = 0;
    uint32_t frameTriangles_ = 0;
    uint32_t lastDrawCalls_ = 0;
    uint32_t lastTriangles_ = 0;
    float profSimMs_ = 0.0f;
    float profShadowMs_ = 0.0f;
    float profSceneMs_ = 0.0f;
    float estTexVramMB_ = 0.0f;
    float texSlotVramMB_[TEX_COUNT]{};
    float extGlbVramMB_[EXT_GLB_COUNT]{};

    // Fullscreen sky + billboard quad + water grid
    GLuint fsQuadVao_ = 0, fsQuadVbo_ = 0;
    GLuint waterVao_ = 0, waterVbo_ = 0, waterEbo_ = 0;
    GLsizei waterIdxCount_ = 0;

    // Textures
    GLuint textures_[TEX_COUNT]{};
    bool texUploaded_[TEX_COUNT]{};

    // Uploaded GPU Meshes
    GpuMesh meshTerrain_;
    GpuMesh meshDistantHills_;
    GpuMesh meshRoads_;
    GpuMesh meshMaqam_;
    GpuMesh meshMosque_;
    GpuMesh meshKetchaoua_;
    GpuMesh meshDjamaa_;
    GpuMesh meshHaussmann_;
    GpuMesh meshCafe_;
    GpuMesh meshCasbah_;
    GpuMesh meshPalm_;
    GpuMesh meshLamp_;
    GpuMesh meshJersey_;
    GpuMesh meshGuardrail_;
    GpuMesh meshBarrage_;
    GpuMesh meshBollard_;
    GpuMesh meshBillboard_;
    GpuMesh meshGantry_;
    GpuMesh meshBusShelter_;
    GpuMesh meshDgsnStation_;
    GpuMesh meshGrandCafe_;
    // v20.2.0 Bordj El Kiffan set (procedural at startup, zero asset staging)
    GpuMesh meshSeTramCitadis_;
    GpuMesh meshSeTramStation_;
    GpuMesh meshPolyclinicBordj_;
    GpuMesh meshOttomanFort_;
    Vec3 polyclinicPos_{578.0f, 10.3f, 55.0f};      // Polyclinique Municipale BEK (walkable, door faces -Z)
    Vec3 polyclinicDoorPos_{578.0f, 10.3f, 51.2f};  // Door threshold for HUD proximity & entry telemetry
    Vec3 tramStationPos_{628.0f, 3.2f, -35.6f};    // Cité Clair Matin SETRAM station (Citadis 402 stop)
    Vec3 tramPos_{522.0f, 3.1f, -35.6f};           // Live SETRAM Citadis 402 (slides along the BEK corniche)
    float tramRunT_ = 0.15f;                        // 0..1 along the BEK track (Cité Clair Matin -> Dergana)
    int   tramRunDir_ = 1;                          // +1 eastbound, -1 westbound (reverses at terminus)
    Vec3 fortPos_{672.0f, 8.4f, 46.0f};            // Ottoman Bordj (Bordj El Kiffan, 1723)
    GpuMesh meshCommuneSign_;
    GpuMesh meshStopSign_;
    GpuMesh meshLimeTree_;
    GpuMesh meshDinarPickup_;
    GpuMesh meshCurbs_;
    GpuMesh meshSidewalks_;
    GpuMesh meshOverheadWires_;
    GpuMesh meshWheel3d_;
    GpuMesh meshQamisPart_[4]; // 0=torso, 1=skirt, 2=sleeve, 3=thigh-drape
    GpuMesh meshTmax_;
    // v9.0.0: 3 iconic drivable smooth-lofted Algerian motorcycles (VMS Driver 150, Coxi 115, Jockey 125)!
    GpuMesh meshMotoDriver_;
    GpuMesh meshMotoCoxi_;
    GpuMesh meshMotoJockey_;
    // v21.0.0 FORZA-GRADE: 3 geared hyper sport machines (YZF-R1 / ZX-10R / MT-09) — real manufacturer specs!
    std::vector<Core::SportBikeSimulator> bikes_;
    std::vector<GpuMesh> meshBikes_;
    // v9.0.0: El Houma Realism static batches (yajour brick houses, peeling walls, trash/dumpsters, curbs, manholes)
    GpuMesh meshStreetRealismV9_;
    GpuMesh meshSummerPromenadeV22_;
    GpuDrawBatch batchAlgeriaFlag_;   // 16x10 subdivided double-sided GPU-waving cloth mesh!
    GpuDrawBatch batchHanoutFacade_;  // Crisp front-facing Hanout Ammi Omar UV quad!
    std::vector<GpuMesh> meshCars_; // 7 Algerian cars!
    GpuMesh meshKrondari_;
    GpuMesh meshPistol_;
    // Smooth anatomical human body-part meshes (ZERO Minecraft blocks — shared by Hero & 32 NPC bots!)
    GpuMesh meshHumanTorso_;
    GpuMesh meshHumanPelvis_;
    GpuMesh meshHumanUpperArm_;
    GpuMesh meshHumanForearm_;
    GpuMesh meshHumanHand_;
    GpuMesh meshHumanThigh_;
    GpuMesh meshHumanCalf_;
    GpuMesh meshHumanSneaker_;
    GpuMesh meshHumanHead_[4]; // 0=fade hair, 1=Lacoste cap, 2=white chachia, 3=DGSN police cap
    GpuMesh meshHumanPhone_;
    GpuDrawBatch batchUnitBox_;
    GpuDrawBatch batchTexQuad_; // v19.0.0 FATAKA: mirrored-UV rear face so club/sign text reads correctly from BOTH sides

    // Static world prop transforms & solid barriers ("حواجز")
    struct PropInst { Core::Vec3 pos; float yaw = 0.0f; float scale = 1.0f; };
    std::vector<PropInst> palms_;
    std::vector<PropInst> lamps_;
    std::vector<PropInst> dumpsters_;
    std::vector<PropInst> signs_;
    std::vector<PropInst> jerseys_;
    std::vector<PropInst> guardrails_;
    std::vector<PropInst> barrages_;
    std::vector<PropInst> bollards_;
    std::vector<PropInst> billboards_;
    std::vector<PropInst> gantries_;
    std::vector<PropInst> busShelters_;
    std::vector<PropInst> communeSigns_;
    std::vector<PropInst> stopSigns_;
    std::vector<PropInst> limeTrees_;
    std::vector<BarrierCollider> colliders_;
    std::vector<DecalQuad> decals_;

    // Living Algerian Pedestrian AI Bots (220 autonomous sidewalk NPCs, zero clipping!)
    std::vector<AlgerianNpc> npcs_;
    std::vector<Core::Vec2> npcWaypoints_;

    // Main GL render-thread helpers for streaming CC0 GLBs, GPU bone skinning, walkable mosques & frustum LOD
    bool IsSphereVisible(const Core::Vec3& center, float radius, float maxDist) const;
    void ResetGpuRigUniforms(bool shadowOnly) const;
    void RenderExternalGlb(int slot, const Mat4& worldModel, float extraScale,
                           const Core::Vec3* tintOverride, float matKindOverride,
                           bool shadowOnly, const Mat4* lightVP,
                           const Core::GpuHumanRigUniforms* humanRig = nullptr,
                           float windPhase = -999.0f,
                           const Core::HumanPoseParams* lbsPose = nullptr);
    void RenderExternalGlbVehicle(int slot, const Mat4& worldModel, float spinRad, float steerRad,
                                  bool shadowOnly, const Mat4* lightVP);
    // v18.0.0: 56 Ultra-Detailed Opaque Legendary Cars (led by #0 BMW M4 Competition G82 @m4abod!)
    static constexpr int ULTRA_CAR_COUNT = 56;
    // Realistic CC0 vehicle slots for AI traffic, carjack swaps, and internal variant names.
    // User-facing garage entries use explicit catalog slots; they never modulo-map these variants.
    static constexpr int kShowcaseGlbSlots[38] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
        72, 73, 74, 75, 76, 77, 78, 79,
        96, 97, 98,
        100, 101, 102, 103, 104, // v20.0.0: 5 high-detail GitHub CC0 realistic cars (130k-152k tris)
        105                     // v20.1.0: Khronos CarConcept (CC0, Sketchfab "Free Concept Car 004") — halo car, 213k tris
    };
    static constexpr const char* kShowcaseGlbNamesAr[38] = {
        "رونو سيمبول فضية", "غولف 7 GTI حمراء", "كليو 4 GT زرقاء", "بيجو 208 صفراء",
        "سانديرو ستيبواي رمادية", "سيارة الأمن الوطني DGSN", "رباعية BRI 4x4", "ياسير أبيض",
        "هيونداي i10 بيضاء", "بيجو 206 فضية", "كيا بيكانتو زرقاء", "ستيبواي برتقالية",
        "فولكسفاغن باسات سوداء", "هيونداي أكسنت كحلية", "فيات تيبو حمراء", "سيات إيبيزا FR",
        "هيونداي توسان بيضاء", "رونو كانغو نفعية", "حافلة إيتوزا", "إسعاف الحماية المدنية",
        "فاستباك رياضية", "كوبيه حمراء GT", "رياضية زرقاء البهجة", "هاتشباك كلاسيكية توربو",
        "كوبيه فارهة", "رباعية بيضاء رياضية", "كلاسيكية عتيقة", "مدرعة BRI سوداء",
        "طاكسي فان الجزائر", "سيدان Innerscene (CC0)", "هاتشباك Innerscene (CC0)", "فورغون Innerscene (CC0)",
        "سيدان حمراء واقعية (CC0)", "هاتشباك زرقاء واقعية (CC0)", "SUV فحمية واقعية (CC0)",
        "بيك أب مكشوف (CC0)", "سبكترال GT RS (CC0)", "سيارة خورنوس الكونسبت (CC0)"
    };
    static constexpr const char* kShowcaseGlbNamesEn[38] = {
        "Renault Symbol Silver", "VW Golf 7 GTI", "Renault Clio 4 GT", "Peugeot 208 GT",
        "Dacia Sandero Stepway", "DGSN Police Sedan", "DGSN Police SUV", "Yassir VTC Sedan",
        "Hyundai i10", "Peugeot 206", "Kia Picanto", "Stepway Copper",
        "VW Passat Black", "Hyundai Accent Navy", "Fiat Tipo Rosso", "Seat Ibiza FR",
        "Hyundai Tucson", "Kangoo Utility Van", "ETUSA City Bus", "Civil Protection",
        "Sport Fastback", "Red GT Sports", "Blue Sports", "Classic Hot Hatch",
        "Luxury Coupe", "White Sport SUV", "Classic Luxury Sedan", "Armored Black SUV",
        "Yellow Taxi Van", "Innerscene Sedan (CC0)", "Innerscene Hatch (CC0)", "Innerscene Van (CC0)",
        "Innerscene Real Sedan (CC0)", "Innerscene Real Hatch (CC0)", "Innerscene Real SUV (CC0)",
        "Innerscene Crew Pickup (CC0)", "Spectral GT-RS (CC0)", "Khronos Car Concept (CC0)"
    };
    // v20.0.0: procedural loft renderer retired; showcase GLB slots support internal traffic,
    // carjack, and vehicle-variant rendering. These IDs are not valid garage selection slots.
    void RenderUltraCar(int ultraId, const Mat4& worldModel, float spinRad, float steerRad,
                        bool brakeLights, bool headlightsOn, bool shadowOnly, const Mat4* lightVP);
    void RenderGroundContactShadow(const Core::Vec3& worldPos, float radiusX, float radiusZ, float yawRad, float opacity);
    void StepPoliceAndGangEntities(float dt);
    void SpawnMissionRivals(int count, float targetX, float targetZ);
    void RenderGangMissionWorld(bool shadowOnly, const Mat4* lightVP);
    void BuildAlgiersStreetRealismV9();
    void BuildSummerPromenadeV22();
    void RenderAlgiersStreetRealismV9(bool shadowOnly, const Mat4* lightVP);
    void StepRealismAudioAndHanout(float dt);
    void HandleHanoutPurchase(int itemIdx);
    const GpuMesh& GetActiveMotoMesh() const noexcept;
    static constexpr int kSportBikeIdxBase = 8;  // activeVehicleIdx_ 8..10 = bikes_[0..2]
    static constexpr int kCarCount = 7;          // 1..7 = cars_[0..6]
    static bool IsTwoWheelerIndex(int idx) noexcept { return idx == 0 || (idx >= kSportBikeIdxBase && idx < kSportBikeIdxBase + 3); }
    static bool IsCarIndex(int idx) noexcept { return idx >= 1 && idx <= kCarCount; }
    static int BikeSlotForIndex(int idx) noexcept { return (idx >= kSportBikeIdxBase && idx < kSportBikeIdxBase + 3) ? idx - kSportBikeIdxBase : -1; }
    const Core::TwoWheelerSim* ActiveTwoWheeler() const noexcept;
    Core::TwoWheelerSim* ActiveTwoWheeler() noexcept;
    const GpuMesh& GetActiveTwoWheelerMesh() const noexcept;
    void SnapCameraImmediate();
    float SampleSurfaceLift(float x, float z) const;
    float SampleWalkableFloorY(float x, float z, bool& outInsideMosque) const;
    bool IsPointOnRoadAsphalt(float x, float z, float extraMarginM = 0.0f) const;
    bool IsPointInsideAnyMosque(float x, float z, float marginM = 0.0f) const;
    bool IsPointInsideGrandCafe(float x, float z, float marginM = 0.0f) const;
    bool IsPointInsidePolyclinic(float x, float z, float marginM = 0.0f) const;
    bool IsPointClearForNpc(float x, float z, float radiusM, bool allowRoad = false, int ignoreNpcIdx = -1) const;
    bool PickFreeSidewalkGoal(float originX, float originZ, float minR, float maxR,
                              float& outX, float& outZ, Core::DeterministicRng& rng) const;
    void EnforceVehicleSanctuaryExclusion(Core::Vec3& pos, Core::Vec3& vel, float vehRadiusM) const;
    void BuildCafeTerraceAndHarbor();
    void BuildDzairStreetDetails();

    // Dynamic v5.0.0 ULTRA REALISM settings & streaming assets (MAX quality enabled by default!)
    ExternalGlbSlot extGlbs_[EXT_GLB_COUNT]{};
    int extGlbLoadedCount_ = 0;
    float drawDistanceM_ = 250.0f;
    float camSensitivity_ = 1.0f;
    float userExposureMul_ = 0.96f;
    float userVibranceMul_ = 0.96f;
    float userFovDeg_ = 56.0f;
    int weatherMode_ = 0;       // 0=Clear, 1=Mist, 2=Overcast, 3=Rain
    int maxTrafficDraw_ = 36;   // v20.0.0: full Algiers traffic (36 live cars, matches spawn)
    int maxNpcDraw_ = 16;       // v16.0.0: Scaled cleanly by SetQuality() (10/16/24/34) — 3.5x faster GPU skinning!
    bool autoCamFollow_ = true;
    bool waterUltra_ = true;
    bool useExtHumans_ = true;
    bool insideMosque_ = false;
    int activeMotoGlbSlot_ = -1; // -1 = native smooth-lofted moto (see activeCustomMoto_), 22..24 = CC0 motos
    int activeCustomMoto_ = 0;   // v9.0.0: 0=TMAX 560, 1=VMS Driver 150, 2=VMS Coxi 115, 3=VMS Jockey 125
    int customCarGlbOverride_ = -1; // 0..21 or 72..79 when picked directly in Garage
    struct FlagInst { Core::Vec3 basePos; float poleH = 12.0f; float widthM = 3.9f; float heightM = 2.6f; float yawRad = 0.0f; float phase = 0.0f; };
    struct HanoutShopInst { Core::Vec3 pos; float yawRad = 0.0f; float widthM = 7.4f; float depthM = 5.4f; float heightM = 4.2f; int districtTag = 0; };
    struct ParkedMotoShowcase { Core::Vec3 pos; float yawRad = 0.0f; int motoKind = 1; }; // 1=Driver, 2=Coxi, 3=Jockey
    struct FootprintInst { Core::Vec3 pos; float yawRad = 0.0f; float ageS = 0.0f; };
    std::vector<FootprintInst> rainFootprints_;
    std::vector<FlagInst> algeriaFlags_;
    std::vector<HanoutShopInst> hanoutShops_;
    std::vector<ParkedMotoShowcase> showcaseMotos_;
    bool nearHanoutOmar_ = false;
    float nearHanoutDistM_ = 999.0f;
    int nearHanoutIdx_ = -1;
    float prevDodaneLift_ = 0.0f;
    float dodaneSfxCdS_ = 0.0f;
    int lastFootstepHalf_ = -1;
    float vendorVoiceCdS_ = 9.0f;
    float flagFlapCdS_ = 4.0f;
    bool hanoutGreetToggle_ = false;
    int heroGlbStyle_ = 0;       // 0=slot88(tracksuit), 1=slot60(young man), 2=slot89(street), 3=slot61(casual)
    Core::Vec3 camFwdCache_{0, 0, -1};
    float camCosHalfCone_ = 0.25f;

    // v5.0.0 Gameplay features: Wanted Stars, Dinar/Radar Traps, Turbo Nitro, Headlights, Sirens, 3D Wheels, Combat FX!
    int wantedStars_ = 0;
    float wantedDecayTimer_ = 0.0f;
    int dinarScore_ = 3000;      // Authentic Dzair starting balance (Objective #1: Collect 4000 DZD!)
    float nitro01_ = 1.0f;
    float nitroBurstT_ = 0.0f;
    bool headlightsOn_ = false;
    bool sirenOn_ = false;
    int camViewMode_ = 0;        // 0=3rd person, 1=Close cinematic, 2=Hood/1st person
    float mountAnimT_ = 0.0f;
    float muzzleFlashT_ = 0.0f;
    Core::Vec3 muzzleFlashPos_{0, 0, 0};
    float camRecoilPitch_ = 0.0f;
    float steerSmoothRad_ = 0.0f;
    float wheelSpinRad_ = 0.0f;
    float heroTiltFwd_ = 0.0f;
    float heroTiltBank_ = 0.0f;
    float speedTrapFlashT_ = 0.0f;
    float speedTrapCooldown_ = 0.0f;

    // v6.0.0 ULTRA: 13-Bone Hero Blender, Mission System, NavGrid, AI Director & Debug Diagnostics
    Core::HumanAnimBlender heroBlender_;
    Core::AlgiersMissionSystem missions_;
    Core::SidewalkNavGrid navGrid_;
    float aiNpcPaceScale_ = 1.0f;
    bool debugOverlayOn_ = false;
    bool heroPhoneCallOn_ = false;
    bool autoFpsGuard_ = false;
    float autoFpsLowTimer_ = 0.0f;
    float lastFrameMs_ = 16.6f;
    int collisionAccum_ = 0;
    float collisionWindowS_ = 0.0f;
    float collisionsPerSec_ = 0.0f;
    int activeMovingBots_ = 0;
    int saveDirtyCounter_ = 0;
    float pickupFlashT_ = 0.0f;
    int lastPickupAmount_ = 0;
    float gunshotAlertTimerS_ = 0.0f;

    // v7.0.0 ULTRA: Zero-allocation NPC culling, rigDirty tracking, clean car swap, GTA armed police & gang combat!
    mutable bool pbrRigDirty_ = true;
    mutable bool shadowRigDirty_ = true;
    uint32_t aiFrameCounter_ = 0;
    struct NpcVisCand { size_t idx; float d2; };
    std::vector<NpcVisCand> npcVisCache_;
    bool carHidden_[7]{};
    bool bikeHidden_[3]{}; // v21.0.0: hyperbike visibility (same contract as carHidden_)
    // v12.0.0: Per-car persistent GLB model & wheel state — eliminates color/model morphing on mount/dismount!
    int carGlbSlot_[7]{0, 1, 2, 3, 4, 5, 8};
    // v18.0.0: Per-car UltraCarFleet override (-1 = use CC0 GLB, 0..55 = UltraCarFleet #0..#55!).
    //          Bay 0 right beside hero spawn = #0 BMW M4 Competition G82 @m4abod (Isle of Man Green + Yellow DRL)!
    int carUltraId_[7]{0, 10, 30, 18, 45, -1, 24};
    float carWheelSpin_[7]{};
    float carSteerRad_[7]{};
    bool tmaxHidden_ = false;
    // v12.0.0: Tactical Crouch & Wall/Car Cover system ('اختباء')
    bool heroCrouchToggle_ = false;
    float heroCrouch01_ = 0.0f;
    bool heroInCover_ = false;
    Core::Vec3 heroCoverNormal_{0.0f, 0.0f, 1.0f};
    // v12.0.0: Pasted authentic Algerian neighborhood shopfront & flyer wall panels + v13.0.0 club murals
    struct HoumaSignQuad { Core::Vec3 pos; float yaw = 0.0f; float w = 7.2f; float h = 3.4f; int texSlot = TEX_HOUMA_SIGNS_1; };
    std::vector<HoumaSignQuad> houmaSigns_;
    // v13.0.0: Soft feathered radial ellipse AO shadow quad (replaces hard unit box under vehicles!)
    GpuDrawBatch batchShadowEllipse_{};
    // Child-scene assets remain in the shared iOS renderer, but are not part of Android.
#if !defined(__ANDROID__)
    GpuMesh meshSoccerBall_;
#endif
    // v13.0.0: Extra authentic Algerian DGSN 1548 district police stations (Bab El Oued, Didouche Mourad)
    struct ExtraDgsnStation { Core::Vec3 pos; float yaw = 0.0f; };
    std::vector<ExtraDgsnStation> extraDgsnStations_;
#if !defined(__ANDROID__)
    // v13.0.0: Small Algerian neighborhood children safely playing street football & tag off-road!
    struct PlayingKid
    {
        Core::Vec3 home{};
        float radius = 3.2f;
        float phase = 0.0f;
        float speed = 1.6f;
        float heightScale = 0.65f;
        int   group = 0;   // 0..2 = street football pitches, 3 = tag circle
        int   slotInGroup = 0;
        Core::Vec3 jerseyCol{0.05f, 0.45f, 0.20f};
        Core::Vec3 shortsCol{0.10f, 0.12f, 0.16f};
        Core::Vec3 skinCol{0.58f, 0.37f, 0.24f};
    };
    std::vector<PlayingKid> playingKids_;
    struct FootballPitch { Core::Vec3 center{}; float radius = 4.2f; float phase = 0.0f; };
    std::vector<FootballPitch> kidPitches_;
#endif // !__ANDROID__
    float heroHealth_ = 100.0f;
    float bustedBannerT_ = 0.0f;
    float escapedBannerT_ = 0.0f;
    float arrestTeleportT_ = 0.0f; // v19.0.0 FATAKA: 1.55s handcuff fade-to-black before DGSN station teleport
    int lastArrestFineDinar_ = 0;  // Fine deducted at the moment of arrest (for HUD receipt display)
    float policeDamageCdS_ = 0.0f;
    float playerHitFlashT_ = 0.0f;
    float trafficWheelSpin_ = 0.0f;
    float tmaxWheelSpin_ = 0.0f;
    int lastWantedStars_ = 0;
    int activePoliceArrests_ = 0;
    int activeAlleyWireCount_ = 0;
    GpuMesh meshAlleyWires_;

    struct PoliceChaseCruiser
    {
        bool active = false;
        Core::Vec3 pos{0, 0, 0};
        Core::Vec3 vel{0, 0, 0};
        float yawRad = 0.0f;
        float speedMs = 0.0f;
        float wheelSpin = 0.0f;
        float steerRad = 0.0f;
    };
    PoliceChaseCruiser chaseCruisers_[3]{};

    struct RivalGangBot
    {
        bool active = false;
        int glbSlot = 61;
        Core::Vec3 pos{0, 0, 0};
        float yawRad = 0.0f;
        float hp = 75.0f;
        float gaitPhase = 0.0f;
        float move01 = 0.0f;
        float sprint01 = 0.0f;
        float fireCdS = 1.2f;
        float actionPhase = 0.0f;
        // v8.0.0: Realistic lethal ragdoll death persistence on pavement!
        bool isDead = false;
        float fall01 = 0.0f;
        float fallDirSign = 1.0f;
        float deadTimerS = 0.0f;
        float bloodPool01 = 0.0f;
        float staggerTimerS = 0.0f;
    };
    RivalGangBot missionRivals_[6]{};
    float activeRivalFlashT_ = 0.0f;
    int currentGangDialogMissionId_ = -1;
    bool currentGangDialogIsDone_ = false;
    float currentGangDialogTimerS_ = 0.0f;

    // v8.0.0: Tactical hit/kill/headshot reticle feedback, recoil & panic audio cooldown!
    float hitMarkerTimerS_ = 0.0f;
    float killMarkerTimerS_ = 0.0f;
    float headshotMarkerTimerS_ = 0.0f;
    int totalKills_ = 0;
    float heroRecoilKick01_ = 0.0f;
    float panicAudioCdS_ = 0.0f;
    Core::Vec3 heroExactMuzzlePos_{0, 1.35f, 0};
    Core::Vec3 heroExactTipPos_{0, 1.48f, 0};
    Core::Vec3 heroExactMouthPos_{0, 1.56f, 0};
    bool hasExactHeroSockets_ = false;

    struct GardenPropInst { Core::Vec3 pos; float yaw = 0.0f; int slot = 84; float scale = 1.0f; };
    std::vector<GardenPropInst> gardenProps_;
    struct ParkedCruiserInst { Core::Vec3 pos; float yaw = 0.0f; int slot = 6; };
    std::vector<ParkedCruiserInst> parkedCruisers_;
    // Walkable Grand Chaabi Café (مقهى البهجة الشعبي الكبير) on wide sunlit road-free west Maqam plaza!
    Core::Vec3 grandCafePos_{-56.0f, 42.0f, 20.0f};
    bool insideGrandCafe_ = false;
    bool sittingInCafe_ = false;
    float cafeProx01_ = 0.0f;
    bool nitroHeld_ = false;
    Core::SalatController salat_;
    void RenderDrivenCarWheels(const Core::Vec3& pos, float yawRad, float pitchRad, float rollRad,
                               float halfTrack, float frontZ, float rearZ, float wheelRad,
                               float steerRad, float spinRad, bool shadowOnly, const Mat4* lightVP);
    void RenderQamisSalatHero(const Core::Vec3& basePos, float yawRad, float walkPhase, float speedMs,
                              bool shadowOnly, const Mat4* lightVP);

    struct WalkableMosqueZone
    {
        float cx = 0.0f, cz = 0.0f, baseY = 0.0f;
        float floorOffset = 0.62f;
        float halfX = 9.5f, minZ = -8.6f, maxZ = 6.9f;
        float cosY = 1.0f, sinY = 0.0f;
        bool isKetchaoua = false;
        bool isDjamaa = false;
    };
    std::vector<WalkableMosqueZone> mosqueZones_;

    struct CafeSeatInst { Core::Vec3 pos; float yaw = 0.0f; };
    std::vector<CafeSeatInst> cafeTables_;
    std::vector<CafeSeatInst> cafeChairs_;
    std::vector<Core::Vec3> cafeCups_;
    struct ShipInst { Core::Vec3 pos; float yaw = 0.0f; int slot = 56; float scale = 1.0f; float speed = 0.0f; };
    std::vector<ShipInst> harborShips_;
    struct ExtBuildingInst { Core::Vec3 pos; float yaw = 0.0f; int slot = 25; float scale = 1.0f; };
    std::vector<ExtBuildingInst> extBuildings_;
    float steamAccum_ = 0.0f;

    // Active FX
    std::vector<FxParticle> fxParticles_;
    std::vector<BulletTracer> tracers_;
    Core::DeterministicRng fxRng_{0x16A16E16ULL, 13ULL};

    // DZAIR-SHIELD v14.0.0: 12-Layer Anti-Cheat, RAM Vault, Multi-Clock & Native Hook Watchdog
    void RunPeriodicNativeScanLocked(const void* jniFnTablePtr);
    mutable std::mutex           shieldMtx_;
    Shield::ShieldEngine         shield_{};
    Shield::NativeRuntimeScanner nativeScanner_{};
    double                       nextNativeScanS_ = 0.0;
};

} // namespace ElBahdja::Android
