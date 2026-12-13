// Pure C++20 translation unit isolating NativeEngine & UltraCarFleet headers
// from Objective-C (<objc/objc.h>) keywords such as `id`.
#include "EngineBridgeIOS.h"
#include "NativeEngine.h"
#include "UltraCarFleet.h"
#include "AlgiersWorldData.h"

#include <algorithm>
#include <cstring>
#include <string>

struct DzEngineHandle
{
    ElBahdja::Android::NativeEngine engine;
};

static void CopyStrSafe(const std::string& src, char* dst, int cap)
{
    if (!dst || cap <= 0) return;
    const size_t n = std::min(src.size(), static_cast<size_t>(cap - 1));
    if (n > 0) std::memcpy(dst, src.data(), n);
    dst[n] = '\0';
}

extern "C" {

DzEngineHandle* DzEngine_Create(void) { return new DzEngineHandle(); }
void DzEngine_Destroy(DzEngineHandle* h) { delete h; }

void DzEngine_SetMetalLayer(DzEngineHandle* h, void* caMetalLayer) { if (h) h->engine.SetMetalLayer(caMetalLayer); }
int  DzEngine_InitMetal(DzEngineHandle* h) { return (h && h->engine.InitMetal()) ? 1 : 0; }
int  DzEngine_MetalEnabled(const DzEngineHandle* h) { return (h && h->engine.MetalEnabled()) ? 1 : 0; }

int  DzEngine_InitGL(DzEngineHandle* h) { return (h && h->engine.InitGL()) ? 1 : 0; }
void DzEngine_ShutdownGL(DzEngineHandle* h) { if (h) h->engine.ShutdownGL(); }
void DzEngine_Resize(DzEngineHandle* h, int width, int height) { if (h) h->engine.Resize(width, height); }
void DzEngine_RenderFrame(DzEngineHandle* h, float dtSec) { if (h) h->engine.RenderFrame(dtSec); }

void DzEngine_SetQuality(DzEngineHandle* h, int qualityLevel) { if (h) h->engine.SetQuality(qualityLevel); }
void DzEngine_SetTimeOfDay(DzEngineHandle* h, int preset) { if (h) h->engine.SetTimeOfDay(preset); }
void DzEngine_SetPaused(DzEngineHandle* h, int paused) { if (h) h->engine.SetPaused(paused != 0); }
void DzEngine_SetCustomWaypoint(DzEngineHandle* h, float x, float z, int enabled) { if (h) h->engine.SetCustomWaypoint(x, z, enabled != 0); }

void DzEngine_UploadTextureRGBA(DzEngineHandle* h, int slot, int width, int height, const uint8_t* rgbaPixels)
{
    if (h) h->engine.UploadTextureRGBA(slot, width, height, rgbaPixels);
}

void DzEngine_UploadExternalMesh(DzEngineHandle* h, int slot,
                                 const float* pnuVerts, int vertCount,
                                 const uint32_t* indices, int indexCount,
                                 const uint8_t* rgbaPixels, int texW, int texH,
                                 float targetMaxMeters, float yawFixRad,
                                 float metallic, float roughness, float clearcoat, int flags)
{
    if (!h) return;
    h->engine.UploadExternalMesh(slot, pnuVerts, vertCount, indices, indexCount,
                                 rgbaPixels, texW, texH, targetMaxMeters, yawFixRad,
                                 metallic, roughness, clearcoat, flags);
}

int DzEngine_GetLoadedExternalMeshCount(const DzEngineHandle* h)
{
    return h ? h->engine.GetLoadedExternalMeshCount() : 0;
}

void DzEngine_SetMoveStick(DzEngineHandle* h, float x, float y) { if (h) h->engine.SetMoveStick(x, y); }
void DzEngine_SetDrivingControls(DzEngineHandle* h, float throttle, float brake, float steer,
                                 int handbrake, int wheelie)
{
    if (h) h->engine.SetDrivingControls(throttle, brake, steer, handbrake != 0, wheelie != 0);
}
void DzEngine_SetHoldFlags(DzEngineHandle* h, int sprint, int attack, int aim, int jump)
{
    if (h) h->engine.SetHoldFlags(sprint != 0, attack != 0, aim != 0, jump != 0);
}
void DzEngine_AddCameraDrag(DzEngineHandle* h, float dxPixels, float dyPixels)
{
    if (h) h->engine.AddCameraDrag(dxPixels, dyPixels);
}
void DzEngine_TriggerAction(DzEngineHandle* h, int actionId, int param)
{
    if (h) h->engine.TriggerAction(actionId, param);
}
void DzEngine_SetGraphicsSetting(DzEngineHandle* h, int key, float value)
{
    if (h) h->engine.SetGraphicsSetting(key, value);
}

int DzEngine_DrainAudioEvents(DzEngineHandle* h, int* outBuf, int maxCount)
{
    return h ? h->engine.DrainAudioEvents(outBuf, maxCount) : 0;
}
int DzEngine_CopyHudTelemetry(const DzEngineHandle* h, float* outBuf, int maxFloats)
{
    return h ? h->engine.CopyHudTelemetry(outBuf, maxFloats) : 0;
}
void DzEngine_GetActiveVehicleNameAr(const DzEngineHandle* h, char* outBuf, int outCap)
{
    if (h) CopyStrSafe(h->engine.GetActiveVehicleNameAr(), outBuf, outCap);
    else if (outBuf && outCap > 0) outBuf[0] = '\0';
}
void DzEngine_GetActivePlateString(const DzEngineHandle* h, char* outBuf, int outCap)
{
    if (h) CopyStrSafe(h->engine.GetActivePlateString(), outBuf, outCap);
    else if (outBuf && outCap > 0) outBuf[0] = '\0';
}
void DzEngine_GetLastInitError(const DzEngineHandle* h, char* outBuf, int outCap)
{
    if (h) CopyStrSafe(h->engine.GetLastInitError(), outBuf, outCap);
    else if (outBuf && outCap > 0) outBuf[0] = '\0';
}

int DzEngine_LoadSignedSave(DzEngineHandle* h, const char* token, const char* deviceSalt, uint32_t minSeq)
{
    if (!h || !token || !deviceSalt) return 0;
    return h->engine.LoadSignedSave(token, deviceSalt, minSeq) ? 1 : 0;
}
void DzEngine_ExportSignedSave(DzEngineHandle* h, const char* deviceSalt, char* outBuf, int outCap)
{
    if (h && deviceSalt) CopyStrSafe(h->engine.ExportSignedSave(deviceSalt), outBuf, outCap);
    else if (outBuf && outCap > 0) outBuf[0] = '\0';
}
uint32_t DzEngine_GetShieldSaveSeq(const DzEngineHandle* h)
{
    return h ? h->engine.GetShieldSaveSeq() : 0u;
}
void DzEngine_GetShieldSummary(const DzEngineHandle* h, char* outBuf, int outCap)
{
    if (h) CopyStrSafe(h->engine.GetShieldSummary(), outBuf, outCap);
    else if (outBuf && outCap > 0) outBuf[0] = '\0';
}

int DzUltraCar_GetCount(void) { return ElBahdja::AssetForge::kUltraCarCount; }

int DzUltraCar_GetInfo(int index, DzUltraCarInfo* outInfo)
{
    if (!outInfo || index < 0 || index >= ElBahdja::AssetForge::kUltraCarCount) return 0;
    const auto& d = ElBahdja::AssetForge::kUltraCarCatalog[index];
    outInfo->index = index;
    outInfo->nameEn = d.nameEn;
    outInfo->paintR = d.paintR;
    outInfo->paintG = d.paintG;
    outInfo->paintB = d.paintB;
    outInfo->powerKw = d.powerKw;
    outInfo->topSpeedKmh = d.topSpeedKmh;
    outInfo->awd = d.awd ? 1 : 0;
    return 1;
}

void DzDistrict_GetNameAr(int districtId, char* outBuf, int outCap)
{
    static const ElBahdja::Core::AlgiersWorldData sWorld{};
    if (districtId < 0 || districtId >= ElBahdja::Core::AlgiersWorldData::kDistrictCount) {
        CopyStrSafe("الجزائر العاصمة 16", outBuf, outCap);
        return;
    }
    CopyStrSafe(sWorld.GetDistrictNameAr(static_cast<ElBahdja::Core::AlgiersDistrict>(districtId)), outBuf, outCap);
}

} // extern "C"
