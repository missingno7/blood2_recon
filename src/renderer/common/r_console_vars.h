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

extern int g_CV_OptimizeSurfaces;  // Common convar provider owns native linked storage.
extern int g_CV_CloudMapLight;  // Common convar provider owns native linked storage.
extern float g_CV_Gamma;  // Common convar provider owns native linked storage.
extern int g_CV_FogColor[3];  // Common convar provider owns native linked storage.
extern int g_CV_ShadowLodOffset;  // Common convar provider owns native linked storage.
extern int g_CV_MaxModelShadows;  // Common convar provider owns native linked storage.
extern int g_CV_Dither;  // Common convar provider owns native linked storage.
extern float	g_CV_ColorScale;  // 0x10052cc0 "ColorScale"
extern uint32 g_CV_TintModels;  // B2 +0x4e190
extern float			g_CV_SoftBrightScale;  // 0x1003bb30 "SoftBrightScale"
extern uint32 g_CV_Saturate;  // state selector read at 0xe2e0.
extern float	g_CV_LightSaturate;  // 0x10052c68
extern int		g_CV_FilterOptimized;  // 0x10052c5c (ours)
extern int g_CV_ShowPVS;  // global at RVA 0x52c40.
extern int				g_CV_BrightRamps;  // 0x1003bae4 "BrightRamps"
extern float	g_CV_WarbleSpeed;  // 0x10052c54
extern float	g_CV_EnvPanSpeed;  // 0x1004e100
extern float	g_CV_EnvScale;  // 0x10052c3c
extern int g_CV_DrawWorld;  // global at RVA 0x4e104.
extern int			g_CV_TripleBuffer;  // 0x10052bfc "TripleBuffer"
extern float g_CV_MipmapDist;
extern int					g_CV_UseDX6Commands;  // 0x1004e11c "UseDX6Commands"
extern int		g_CV_InvertHack;  // 0x10052bf8 "InvertHack"
extern int			g_CV_Force1Pass;  // 0x10052bf4 "Force1Pass"
extern uint32 g_CV_ModelWarble;  // B2 +0x52bf0
extern int			g_CV_MMXRast;  // 0x10052be0 "MMXRast"
extern int			g_CV_RGBRast;  // 0x10052be8 "RGBRast"
extern int			g_CV_RefRast;  // 0x10052be4 "RefRast"
extern float g_CV_SkyFogNearZ;  // B2 +52bd0
extern float g_CV_SkyFogFarZ;  // B2 +52bcc
extern int		g_CV_MipmapOffset;  // 0x10052ba0 "MipmapOffset"
extern int g_CV_LockPVS;  // CV name/default confirmed from the shipping table; link address 0x10052bac.
extern int		g_CV_DrawEnable;  // 0x1004e150
extern uint32 g_CV_ShowFullbriteModels;  // B2 +0x10052ba4
extern int		g_CV_ShowTextureUpload;  // 0x10052b9c "ShowTextureUpload"
extern int		g_CV_ShowFillInfo;  // 0x10052b94
extern int g_CV_DrawAll;  // console variable at d3d.ren RVA 0x52b90.
extern int			g_CV_DrawParticles;  // 0x1004e17c "DrawParticles"
extern int			g_CV_DrawLineSystems;  // 0x1004e184 "DrawLineSystems"
extern int		g_CV_ShowSplits;  // 0x10052b8c; name inferred from AVP2 sibling behavior
extern int g_CV_FastLight;
extern int				g_CV_LightModels;  // soft.ren 0x10037158 (ours; d3d.ren: bound by the build)
extern uint32 g_CV_ModelFullbrite;  // B2 +0x1004e16c
extern int		g_CV_ShowTextureCounts;  // 0x10052b80
extern float g_CV_LodScale;  // B2 +0x4e178
extern uint32 g_CV_LodOffset;  // B2 +0x52b7c
extern int		g_CV_Wireframe;  // 0x10052b78
extern uint32 g_CV_ModelBoxes;  // B2 +0x10052b74; direct boolean test
extern int g_CV_RenderDebug;  // d3d.ren 0x10052b68, soft.ren 0x1003ba08: AddDebugMessage threshold
extern int		g_CV_ShowPolyCounts;  // 0x10052b64
extern int		g_CV_GroupOffsets[10];  // 0x10052c00 "GroupOffset0" .. "GroupOffset9"

#endif
