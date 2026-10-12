// RECONSTRUCTED SOURCE: common console responsibility in existing renderer data TU.
// Original Windows emitting filename/TU remains unknown; RENDERER_D3D guards actual backend object handlers.
#ifdef RENDERER_D3D
// OURS: binary-guided renderer data/API closure; written-unproven ordinary source.
// Table records and link storage are ordinary C++ globals. Names marked OURS are provisional.
// Source providers already present in other TUs stay extern here; this TU defines only storage
// with no provider in the current canonical tree.
#include "r_common.h"

struct LTObject;
struct ObjectHandler
{
    void (*m_ModuleInit)();
    void (*m_ModuleTerm)();
    int m_bModuleInitted;
    void (*m_PreFrameFn)();
    void (*m_ProcessObjectFn)(LTObject *);
};
typedef char ObjectHandlerSize[(sizeof(ObjectHandler) == 20) ? 1 : -1];

extern void d3d_ModelInit();
extern void d3d_ModelTerm();
extern void d3d_ModelPreFrame();
extern void d3d_ProcessModel(LTObject *);
extern void d3d_WorldModelPreFrame();
extern void d3d_ProcessWorldModel(LTObject *);
extern void d3d_SpritePreFrame();
extern void d3d_ProcessSprite(LTObject *);
extern void ours_AddDynamicLightToWorldBsp(LTObject *);
extern void d3d_ParticleSystemPreFrame();
extern void d3d_ProcessParticleSystem(LTObject *);
extern void d3d_PolyGridInit(); // OURS source label for native B2 0x2cd40 / SDK 0x2a190.
extern void d3d_PolyGridTerm(); // OURS source label for native B2 0x2cd00 / SDK 0x2a150.
extern void d3d_PolyGridPreFrame();
extern void d3d_ProcessPolyGrid(LTObject *);
extern void d3d_LineSystemPreFrame();
extern void d3d_ProcessLineSystem(LTObject *);

// B2.1 table RVA 0x4e9a0; SDK 24.2a RVA 0x44990. Initted DWORDs begin at zero.
ObjectHandler g_ObjectHandlers[10] =
{
    { 0, 0, 0, 0, 0 },
    { d3d_ModelInit, d3d_ModelTerm, 0, d3d_ModelPreFrame, d3d_ProcessModel },
    { 0, 0, 0, d3d_WorldModelPreFrame, d3d_ProcessWorldModel },
    { 0, 0, 0, d3d_SpritePreFrame, d3d_ProcessSprite },
    { 0, 0, 0, 0, ours_AddDynamicLightToWorldBsp },
    { 0, 0, 0, 0, 0 },
    { 0, 0, 0, d3d_ParticleSystemPreFrame, d3d_ProcessParticleSystem },
    { d3d_PolyGridInit, d3d_PolyGridTerm, 0, d3d_PolyGridPreFrame, d3d_ProcessPolyGrid },
    { 0, 0, 0, d3d_LineSystemPreFrame, d3d_ProcessLineSystem },
    { 0, 0, 0, 0, d3d_ProcessWorldModel }
};


// Existing SDK model storage has no SDK convar-table witness; ownership unchanged.
#ifdef D3D_SDK242
uint32 ours_ModelAlternatePlaneMode = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
#endif

#endif

// RECONSTRUCTED SOURCE: review-only common console table/storage replacement.
// BINARY_GUIDED: every row/default/linked storage initial word independently measured
// in all four unmodified PE oracles and corroborated by both original Shogo ELF tables.
// AUTHENTIC sibling source/ELF: ordinary direct int/float links, g_ConVars, and arrays.
// Existing canonical storage interfaces/types are retained. OURS labels include
// RConVar and several globals; native B2 source spellings and exact owning TU are uncertain.
// Replacement only: remove former g_ConVars and migrated storage definitions per
// coherent-results.json; never link this alongside another table/storage provider.
#include "r_common.h"
// Keep the exact nominal tag used by common_stuff.cpp; this must remain a 20-byte record.
struct RConVar
{
    char *m_pName;
    int *m_pIntLink;
    float *m_pFloatLink;
    float m_DefaultVal;
    HCONSOLEVAR m_hVar;
};
typedef char RConVarSize[(sizeof(RConVar) == 20) ? 1 : -1];
#ifndef NUM_RCONVARS
#ifdef D3D_SDK242
#define NUM_RCONVARS 94
#else
#define NUM_RCONVARS 95
#endif
#endif
int g_CV_EnvMapEnable; // Original linked storage; moved from current source owner below.
int g_CV_OptimizeSurfaces; // Original linked storage; moved from current source owner below.
float g_CV_WarbleScale; // Original linked storage; moved from current source owner below.
int g_CV_EnvMapAll; // Original linked storage; moved from current source owner below.
int g_CV_CloudMapLight = 1; // Original linked storage; moved from current source owner below.
float ours_CV_Gamma4e114 = 100.0f; // Original linked storage; moved from current source owner below.
int ours_CV_FogR4e124 = 255; // Original linked storage; moved from current source owner below.
int ours_CV_FogG4e128 = 255; // Original linked storage; moved from current source owner below.
int ours_CV_FogB4e12c = 255; // Original linked storage; moved from current source owner below.
int g_CV_DynamicLightWorld = 1; // Original linked storage; moved from current source owner below.
int g_CV_ShadowLodOffset = 100; // Original linked storage; moved from current source owner below.
int g_CV_MaxModelShadows = 1; // Original linked storage; moved from current source owner below.
int ours_CV_Dither4e18c = 1; // Original linked storage; moved from current source owner below.
#ifndef D3D_SDK242
uint32 ours_ModelAlternatePlaneMode = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
#endif
float g_CV_ColorScale = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelTextureFeature = 0x00000001u; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_CVarStorage_52c90 = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 g_UnknownRenderState52c6c = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_Bilinear = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_52ba8 = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_FixTJunc = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_CVarStorage_4e134 = 150.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_CVarStorage_4e138 = 250.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_CVarStorage_4e13c = 350.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_LightSaturate = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_bNoBilinear = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_UnknownWorldDrawSwitch52c40 = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_52c44 = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_MasterPaletteMode = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_ShowSkySplits = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_WarbleSpeed = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_EnvPanSpeed = 0.000500000024f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_EnvScale = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_UnknownWorldDrawSwitch4e104 = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_ShadowZRange4e108 = 17.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_SkyScale = 1.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_TripleBuffer = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_CVarStorage_4e118 = 390.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_UseDX6Commands = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_4e14c = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_InvertHack = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_Force1Pass = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_LightAddPoly = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelForceHookMode = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_CoolFog = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_MMXRast = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_RGBRast = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_RefRast = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_52bdc = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_FogEnable = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_FogNearZ = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_FogFarZ = 2000.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_SkyFogNearZ = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
float g_CV_SkyFogFarZ = 0.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_MipmapOffset = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_LockPVS = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawEnable = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelStateGate52ba4 = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_ShowTextureUpload = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_52b98 = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawSky = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelTextureGate4e158 = 0x00000001u; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_ShowFillInfo = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawWorld = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawSprites = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawPolyGrids = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawParticles = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawModels = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawLineSystems = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_ShowSplits = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int ours_CVarStorage_52b88 = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_FastLight = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DynamicLight = 0x00000001; // Existing common/3d_ops.cpp declaration; B2/SDK native code binds this name to LightModels at 0x4e168/0x44168.
uint32 ours_ModelStateGate4e16c = 0x00000001u; // Existing d3d_model_backend.cpp declaration; exact ModelFullbrite link target in both images.
int g_CV_ShowTextureCounts = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
float ours_ModelLODScale = 1.0f; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelBaseFrame = 0x00000000u; // Existing d3d_model_core.cpp declaration at B2 0x52b7c; same LodOffset link target in SDK 0x48b6c.
int g_CV_Wireframe = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
uint32 ours_ModelDebugBoxes52b74 = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
DWORD g_MipMapBias = 0x00000000u; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_DebugLevel = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_ShowPolyCounts = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_FogEnableVar = 0x00000001; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_DrawFlat = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_LightmapsOnly = 0x00000000; // OWNERSHIP: sole current source provider; initial words measured in both images.
int g_CV_GroupOffsets[10] = { 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 }; // sole provider; ten target words measured.

#define CV_I(name, value, defval) { (char *)(name), &(value), 0, (defval), 0 }
#define CV_F(name, value, defval) { (char *)(name), 0, &(value), (defval), 0 }
#define CV_IP(name, pointer, defval) { (char *)(name), (int *)(pointer), 0, (defval), 0 }
#define CV_FP(name, pointer, defval) { (char *)(name), 0, (float *)(pointer), (defval), 0 }

RConVar g_ConVars[NUM_RCONVARS] =
{
#ifndef D3D_SDK242
    CV_IP("DrawGuns", &ours_ModelAlternatePlaneMode, 1.0f),
#endif
    CV_F("ColorScale", g_CV_ColorScale, 1.0f),
    CV_IP("TintModels", &ours_ModelTextureFeature, 1.0f),
    CV_F("SoftBrightScale", ours_CVarStorage_52c90, 1.5f),
    CV_IP("Saturate", &g_UnknownRenderState52c6c, 0.0f),
    CV_I("Bilinear", g_CV_Bilinear, 1.0f),
    CV_I("EnvMapEnable", g_CV_EnvMapEnable, 0.0f),
    CV_I("Texture4444", ours_CVarStorage_52ba8, 0.0f),
    CV_I("FixTJunc", g_CV_FixTJunc, 0.0f),
    CV_F("ModelDist1", ours_CVarStorage_4e134, 150.0f),
    CV_F("ModelDist2", ours_CVarStorage_4e138, 250.0f),
    CV_F("ModelDist3", ours_CVarStorage_4e13c, 350.0f),
    CV_F("LightSaturate", g_CV_LightSaturate, 1.0f),
    CV_I("FilterOptimized", g_bNoBilinear, 0.0f),
    CV_I("ShowPVS", g_UnknownWorldDrawSwitch52c40, 0.0f),
    CV_I("OptimizeSurfaces", g_CV_OptimizeSurfaces, 0.0f),
    CV_I("BrightRamps", ours_CVarStorage_52c44, 0.0f),
    CV_I("MasterPaletteMode", g_CV_MasterPaletteMode, 0.0f),
    CV_I("ShowSkySplits", g_CV_ShowSkySplits, 0.0f),
    CV_F("WarbleSpeed", g_CV_WarbleSpeed, 25.0f),
    CV_F("WarbleScale", g_CV_WarbleScale, 0.92f),
    CV_I("EnvMapAll", g_CV_EnvMapAll, 0.0f),
    CV_F("EnvPanSpeed", g_CV_EnvPanSpeed, 0.0005f),
    CV_F("EnvScale", g_CV_EnvScale, 1.0f),
    CV_I("DrawWorld", g_UnknownWorldDrawSwitch4e104, 1.0f),
    CV_F("ShadowZRange", ours_ShadowZRange4e108, 17.0f),
    CV_I("CloudMapLight", g_CV_CloudMapLight, 1.0f),
    CV_F("SkyScale", g_CV_SkyScale, 1.0f),
    CV_F("Gamma", ours_CV_Gamma4e114, 100.0f),
    CV_I("GroupOffset0", g_CV_GroupOffsets[0], 0.0f),
    CV_I("GroupOffset1", g_CV_GroupOffsets[1], 0.0f),
    CV_I("GroupOffset2", g_CV_GroupOffsets[2], 0.0f),
    CV_I("GroupOffset3", g_CV_GroupOffsets[3], 0.0f),
    CV_I("GroupOffset4", g_CV_GroupOffsets[4], 0.0f),
    CV_I("GroupOffset5", g_CV_GroupOffsets[5], 0.0f),
    CV_I("GroupOffset6", g_CV_GroupOffsets[6], 0.0f),
    CV_I("GroupOffset7", g_CV_GroupOffsets[7], 0.0f),
    CV_I("GroupOffset8", g_CV_GroupOffsets[8], 0.0f),
    CV_I("GroupOffset9", g_CV_GroupOffsets[9], 0.0f),
    CV_I("TripleBuffer", g_CV_TripleBuffer, 0.0f),
    CV_F("MipmapDist", ours_CVarStorage_4e118, 375.0f),
    CV_I("UseDX6Commands", g_CV_UseDX6Commands, 1.0f),
    CV_I("ClearScreen", ours_CVarStorage_4e14c, 1.0f),
    CV_I("InvertHack", g_CV_InvertHack, 0.0f),
    CV_I("Force1Pass", g_CV_Force1Pass, 0.0f),
    CV_I("LightAddPoly", g_CV_LightAddPoly, 1.0f),
    CV_IP("ModelWarble", &ours_ModelForceHookMode, 0.0f),
    CV_I("CoolFog", g_CV_CoolFog, 0.0f),
    CV_I("MMXRast", g_CV_MMXRast, 0.0f),
    CV_I("RGBRast", g_CV_RGBRast, 0.0f),
    CV_I("RefRast", g_CV_RefRast, 0.0f),
    CV_I("Force2Pass", ours_CVarStorage_52bdc, 0.0f),
    CV_I("FogEnable", g_CV_FogEnable, 0.0f),
    CV_I("FogR", ours_CV_FogR4e124, 255.0f),
    CV_I("FogG", ours_CV_FogG4e128, 255.0f),
    CV_I("FogB", ours_CV_FogB4e12c, 255.0f),
    CV_F("FogNearZ", g_CV_FogNearZ, 0.0f),
    CV_F("FogFarZ", g_CV_FogFarZ, 2000.0f),
    CV_F("SkyFogNearZ", g_CV_SkyFogNearZ, 0.0f),
    CV_F("SkyFogFarZ", g_CV_SkyFogFarZ, 2000.0f),
    CV_I("MipmapOffset", g_CV_MipmapOffset, 0.0f),
    CV_I("LockPVS", g_CV_LockPVS, 0.0f),
    CV_I("DrawEnable", g_CV_DrawEnable, 1.0f),
    CV_IP("ShowFullbriteModels", &ours_ModelStateGate52ba4, 0.0f),
    CV_I("ShowTextureUpload", g_CV_ShowTextureUpload, 0.0f),
    CV_I("BumpMap", ours_CVarStorage_52b98, 0.0f),
    CV_I("DrawSky", g_CV_DrawSky, 1.0f),
    CV_IP("TextureModels", &ours_ModelTextureGate4e158, 1.0f),
    CV_I("ShowFillInfo", g_CV_ShowFillInfo, 0.0f),
    CV_I("DrawAll", g_CV_DrawWorld, 0.0f),
    CV_I("DrawSprites", g_CV_DrawSprites, 1.0f),
    CV_I("DrawPolyGrids", g_CV_DrawPolyGrids, 1.0f),
    CV_I("DrawParticles", g_CV_DrawParticles, 1.0f),
    CV_I("DrawModels", g_CV_DrawModels, 1.0f),
    CV_I("DrawLineSystems", g_CV_DrawLineSystems, 1.0f),
    CV_I("ShowSplits", g_CV_ShowSplits, 0.0f),
    CV_I("ShadowLight", ours_CVarStorage_52b88, 0.0f),
    CV_I("DynamicLight", g_CV_DynamicLightWorld, 1.0f),
    CV_I("FastLight", g_CV_FastLight, 0.0f),
    CV_I("LightModels", g_CV_DynamicLight, 1.0f),
    CV_IP("ModelFullbrite", &ours_ModelStateGate4e16c, 1.0f),
    CV_I("ShowTextureCounts", g_CV_ShowTextureCounts, 0.0f),
    CV_I("ShadowLodOffset", g_CV_ShadowLodOffset, 100.0f),
    CV_I("MaxModelShadows", g_CV_MaxModelShadows, 1.0f),
    CV_F("LodScale", ours_ModelLODScale, 1.0f),
    CV_IP("LodOffset", &ours_ModelBaseFrame, 0.0f),
    CV_I("Wireframe", g_CV_Wireframe, 0.0f),
    CV_IP("ModelBoxes", &ours_ModelDebugBoxes52b74, 0.0f),
    CV_FP("MipmapBias", &g_MipMapBias, 0.0f),
    CV_I("RenderDebug", g_DebugLevel, 0.0f),
    CV_I("ShowPolyCounts", g_CV_ShowPolyCounts, 0.0f),
    CV_I("LightMap", g_FogEnableVar, 1.0f),
    CV_I("DrawFlat", g_CV_DrawFlat, 0.0f),
    CV_I("LightmapsOnly", g_CV_LightmapsOnly, 0.0f),
    CV_I("Dither", ours_CV_Dither4e18c, 1.0f),

};
#undef CV_I
#undef CV_F
#undef CV_IP
#undef CV_FP
