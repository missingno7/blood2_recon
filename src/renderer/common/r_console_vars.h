#ifndef R_CONSOLE_VARS_H
#define R_CONSOLE_VARS_H

#include <windows.h>

extern unsigned long g_CV_TextureModels;

extern int g_CV_Bilinear;
extern int g_CV_CoolFog; // d3d.ren 2.1 RVA 0x52bec, native console-variable table.
extern int g_CV_FogEnable; // d3d.ren 2.1 RVA 0x52bd8.
extern int g_CV_LightMap; // d3d.ren 2.1 RVA 0x4e188, soft.ren 2.1 RVA 0x37178 (glx.ren: g_CV_LightMap).
extern float g_CV_FogNearZ, g_CV_FogFarZ; // d3d.ren 2.1 RVAs 0x52bd4, 0x4e130.
// OURS: the native software-mode flag (g_bSoftware in the Linux sibling).
extern int g_bSoftware; // d3d.ren 2.1 RVA 0x52c7c, soft.ren 2.1 RVA 0x3bb1c.
extern int g_CV_DrawFlat; // d3d.ren 2.1 RVA 0x52b60, bypasses sky diversion.
extern int g_CV_DrawModels, g_CV_DrawPolyGrids, g_CV_DrawSky, g_CV_DrawSprites;
extern int g_CV_EnvMapAll, g_CV_EnvMapEnable; // EnvMapAll at d3d.ren 2.1 RVA 0x52c38.
extern int g_CV_FixTJunc; // d3d.ren 2.1 RVA 0x52c58, "FixTJunc".
extern int g_CV_LightmapsOnly; // d3d.ren 2.1 RVA 0x52b58.
extern float g_CV_SkyScale, g_CV_WarbleScale; // Warble scale at d3d.ren 2.1 RVA 0x52c50.
extern DWORD g_CV_MipmapBias; // d3d.ren 2.1 RVA 0x52b70, raw MIPMAPLODBIAS state.

#endif
