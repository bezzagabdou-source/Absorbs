// Camera Strike — weapon catalog.
// Single source of truth for balance: stats, feel parameters and
// view-model placement for all 12 weapons. The Java armory UI reads
// these through nativeWeaponInfo(); localized names live in resources
// keyed as "weapon_<id>".

#pragma once

namespace cs {

enum class FireMode {
    kSemi,      // one shot per trigger pull
    kAuto,      // fires while held (gated by RPM)
    kBurst,     // 3-round burst per pull
    kShotgun,   // multiple pellets per pull
    kMelee,     // short-range energy blade
    kCharge,    // hold to charge, release to fire (railgun)
    kLauncher,  // splash damage at impact point
};

struct WeaponDef {
    const char* id;          // matches R.string.weapon_<id>
    FireMode mode;
    float damage;
    int headshotMult;        // multiplied into damage on head hits
    int rpm;
    int magSize;
    int reserveAmmo;         // -1 = unlimited (melee)
    int pellets;             // >1 for shotgun
    float spreadDeg;         // hip-fire cone half-angle
    float adsSpreadDeg;      // aimed cone half-angle
    float hipFovDeg;
    float adsFovDeg;
    float recoilPitchDeg;    // camera kick per shot
    float recoilYawDeg;      // lateral kick amplitude (alternates per shot)
    float reloadTimeSec;
    float rangeMeters;       // max hitscan distance (melee = reach)
    float splashRadiusMeters;// 0 = direct hit only
    float spinUpSec;         // minigun spin-up, 0 = none
    float chargeSec;         // railgun charge, 0 = none
    bool piercing;           // railgun hits every target along the ray
    bool scope;              // sniper scope overlay while aimed
    float scale;             // view-model scale
    float hipPos[3];         // view-model position (camera space, meters)
    float adsPos[3];
    const char* glb;         // asset file name under assets/weapons/
};

inline const WeaponDef* weaponTable(int* count) {
    static const WeaponDef kWeapons[] = {
        // id                mode        dmg  hs rpm  mag res  pel  spread ads  hipF adsF  rPit rYaw  rng  splash spin charge pierce scope scl  hipPos                     adsPos                     glb
        {"pulse_pistol",     FireMode::kSemi,    24.f, 2, 420, 12,  72,  1, 1.2f, 0.5f, 58.f, 46.f, 1.6f, 0.6f, 1.4f, 60.f, 0.f,  0.f,   0.f,  false, false, 1.00f, {0.13f,-0.13f,-0.32f}, {0.f,-0.055f,-0.30f},  "pulse_pistol.glb"},
        {"twin_smg",         FireMode::kAuto,    14.f, 2, 650, 30, 150,  1, 2.6f, 1.4f, 60.f, 50.f, 1.1f, 0.7f, 1.7f, 45.f, 0.f,  0.f,   0.f,  false, false, 0.95f, {0.13f,-0.14f,-0.34f}, {0.f,-0.05f,-0.32f},   "twin_smg.glb"},
        {"assault_rifle",    FireMode::kAuto,    22.f, 2, 600, 30, 150,  1, 1.9f, 0.8f, 58.f, 44.f, 1.4f, 0.5f, 1.8f, 70.f, 0.f,  0.f,   0.f,  false, false, 0.90f, {0.13f,-0.14f,-0.36f}, {0.f,-0.05f,-0.34f},   "assault_rifle.glb"},
        {"burst_rifle",      FireMode::kBurst,   26.f, 2, 750, 24, 120,  1, 1.6f, 0.6f, 58.f, 42.f, 1.8f, 0.7f, 1.9f, 75.f, 0.f,  0.f,   0.f,  false, false, 0.90f, {0.13f,-0.14f,-0.36f}, {0.f,-0.05f,-0.34f},   "burst_rifle.glb"},
        {"shotgun_blaster",  FireMode::kShotgun, 12.f, 2,  70,  6,  36,  7, 7.0f, 5.0f, 60.f, 52.f, 3.5f, 1.2f, 2.3f, 40.f, 0.f,  0.f,   0.f,  false, false, 0.85f, {0.13f,-0.14f,-0.36f}, {0.f,-0.05f,-0.34f},   "shotgun_blaster.glb"},
        {"sniper",           FireMode::kSemi,    95.f, 2,  45,  5,  25,  1, 5.0f, 0.15f, 58.f, 18.f, 5.0f, 0.4f, 2.4f, 120.f, 0.f, 0.f,  0.f,  false, true,  0.70f, {0.12f,-0.13f,-0.40f}, {0.f,-0.045f,-0.36f},  "sniper.glb"},
        {"plasma_launcher",  FireMode::kLauncher,60.f, 2,  50,  4,  20,  1, 2.2f, 1.0f, 58.f, 48.f, 2.5f, 0.8f, 2.2f, 80.f, 2.5f, 0.f,   0.f,  false, false, 0.85f, {0.14f,-0.15f,-0.36f}, {0.f,-0.05f,-0.34f},   "plasma_launcher.glb"},
        {"minigun",          FireMode::kAuto,    11.f, 2,1200,120, 240,  1, 3.6f, 2.4f, 62.f, 54.f, 0.8f, 0.9f, 2.6f, 50.f, 0.f,  0.8f,  0.f,  false, false, 0.75f, {0.16f,-0.17f,-0.42f}, {0.f,-0.05f,-0.40f},   "minigun.glb"},
        {"railgun",          FireMode::kCharge, 110.f, 2,  60,  3,  15,  1, 2.0f, 0.2f, 56.f, 30.f, 6.0f, 0.3f, 2.5f, 150.f, 0.f,  0.f,   0.9f, true,  false, 0.80f, {0.13f,-0.14f,-0.40f}, {0.f,-0.05f,-0.38f},   "railgun.glb"},
        {"energy_sword",     FireMode::kMelee,  120.f, 3,  90, -1,  -1,  1, 0.f,  0.f,  62.f, 55.f, 2.0f, 0.5f, 0.9f,  2.4f,0.f,  0.f,   0.f,  false, false, 0.90f, {0.16f,-0.16f,-0.30f}, {0.06f,-0.10f,-0.28f},  "energy_sword.glb"},
        {"grenade_launcher", FireMode::kLauncher,40.f, 2,  60,  5,  25,  1, 2.4f, 1.1f, 58.f, 48.f, 2.8f, 0.9f, 2.1f, 75.f, 2.0f, 0.f,   0.f,  false, false, 0.85f, {0.14f,-0.15f,-0.35f}, {0.f,-0.05f,-0.33f},   "grenade_launcher.glb"},
        {"legendary",        FireMode::kAuto,    30.f, 2, 700, 35, 175,  1, 1.4f, 0.6f, 58.f, 43.f, 1.6f, 0.6f, 1.6f, 70.f, 0.f,  0.f,   0.f,  false, false, 0.90f, {0.13f,-0.14f,-0.36f}, {0.f,-0.05f,-0.34f},   "legendary.glb"},
    };
    if (count) {
        *count = static_cast<int>(sizeof(kWeapons) / sizeof(kWeapons[0]));
    }
    return kWeapons;
}

}  // namespace cs
