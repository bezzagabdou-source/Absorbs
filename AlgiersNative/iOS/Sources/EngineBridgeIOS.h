#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct DzEngineHandle DzEngineHandle;

typedef struct DzUltraCarInfo {
    int index;
    const char* nameEn;
    uint8_t paintR;
    uint8_t paintG;
    uint8_t paintB;
    float powerKw;
    float topSpeedKmh;
    int awd;
} DzUltraCarInfo;

enum { DZ_EXT_GLB_COUNT = 106 }; // v20: +100..104 GitHub CC0 realistic high-detail cars, +105 Khronos CC0 CarConcept

DzEngineHandle* DzEngine_Create(void);
void DzEngine_Destroy(DzEngineHandle* h);

int  DzEngine_InitGL(DzEngineHandle* h);
void DzEngine_ShutdownGL(DzEngineHandle* h);
// v20.0.0 FATAKA Metal: call DzEngine_SetMetalLayer with the view's CAMetalLayer*
// (void*) BEFORE DzEngine_InitMetal. InitMetal builds the world on the Metal backend.
void DzEngine_SetMetalLayer(DzEngineHandle* h, void* caMetalLayer);
int  DzEngine_InitMetal(DzEngineHandle* h);
int  DzEngine_MetalEnabled(const DzEngineHandle* h);
void DzEngine_Resize(DzEngineHandle* h, int width, int height);
void DzEngine_RenderFrame(DzEngineHandle* h, float dtSec);

void DzEngine_SetQuality(DzEngineHandle* h, int qualityLevel);
void DzEngine_SetTimeOfDay(DzEngineHandle* h, int preset);
void DzEngine_SetPaused(DzEngineHandle* h, int paused);
void DzEngine_SetCustomWaypoint(DzEngineHandle* h, float x, float z, int enabled);

void DzEngine_UploadTextureRGBA(DzEngineHandle* h, int slot, int width, int height, const uint8_t* rgbaPixels);
void DzEngine_UploadExternalMesh(DzEngineHandle* h, int slot,
                                 const float* pnuVerts, int vertCount,
                                 const uint32_t* indices, int indexCount,
                                 const uint8_t* rgbaPixels, int texW, int texH,
                                 float targetMaxMeters, float yawFixRad,
                                 float metallic, float roughness, float clearcoat, int flags);
int  DzEngine_GetLoadedExternalMeshCount(const DzEngineHandle* h);

void DzEngine_SetMoveStick(DzEngineHandle* h, float x, float y);
void DzEngine_SetDrivingControls(DzEngineHandle* h, float throttle, float brake, float steer,
                                 int handbrake, int wheelie);
void DzEngine_SetHoldFlags(DzEngineHandle* h, int sprint, int attack, int aim, int jump);
void DzEngine_AddCameraDrag(DzEngineHandle* h, float dxPixels, float dyPixels);
void DzEngine_TriggerAction(DzEngineHandle* h, int actionId, int param);
void DzEngine_SetGraphicsSetting(DzEngineHandle* h, int key, float value);

int  DzEngine_DrainAudioEvents(DzEngineHandle* h, int* outBuf, int maxCount);
int  DzEngine_CopyHudTelemetry(const DzEngineHandle* h, float* outBuf, int maxFloats);
void DzEngine_GetActiveVehicleNameAr(const DzEngineHandle* h, char* outBuf, int outCap);
void DzEngine_GetActivePlateString(const DzEngineHandle* h, char* outBuf, int outCap);
void DzEngine_GetLastInitError(const DzEngineHandle* h, char* outBuf, int outCap);

int      DzEngine_LoadSignedSave(DzEngineHandle* h, const char* token, const char* deviceSalt, uint32_t minSeq);
void     DzEngine_ExportSignedSave(DzEngineHandle* h, const char* deviceSalt, char* outBuf, int outCap);
uint32_t DzEngine_GetShieldSaveSeq(const DzEngineHandle* h);
void     DzEngine_GetShieldSummary(const DzEngineHandle* h, char* outBuf, int outCap);

int  DzUltraCar_GetCount(void);
int  DzUltraCar_GetInfo(int index, DzUltraCarInfo* outInfo);
void DzDistrict_GetNameAr(int districtId, char* outBuf, int outCap);

#ifdef __cplusplus
}
#endif
