#ifndef R_CONSOLE_VARS_H
#define R_CONSOLE_VARS_H

#include <windows.h>

extern unsigned long g_CV_TextureModels;

extern int g_CV_Bilinear;
extern int g_CV_CoolFog;
extern int g_CV_FogEnable;
extern int g_CV_LightMap; // Shogo glx.ren names this g_CV_LightMap.
extern float g_CV_FogNearZ, g_CV_FogFarZ;
// OURS: uses the g_bSoftware name from the Linux sibling.
extern int g_bSoftware;
extern int g_CV_DrawFlat; // Bypasses sky diversion.
extern int g_CV_DrawModels, g_CV_DrawPolyGrids, g_CV_DrawSky, g_CV_DrawSprites;
extern int g_CV_EnvMapAll, g_CV_EnvMapEnable;
extern int g_CV_FixTJunc;
extern int g_CV_LightmapsOnly;
extern float g_CV_SkyScale, g_CV_WarbleScale;
extern DWORD g_CV_MipmapBias; // Raw MIPMAPLODBIAS state.

extern int g_CV_OptimizeSurfaces;
extern int g_CV_CloudMapLight;
extern float g_CV_Gamma;
extern int g_CV_FogColor[3];
extern int g_CV_ShadowLodOffset;
extern int g_CV_MaxModelShadows;
extern int g_CV_Dither;
extern float	g_CV_ColorScale;
extern uint32 g_CV_TintModels;
extern float			g_CV_SoftBrightScale;
extern uint32 g_CV_Saturate;
extern float	g_CV_LightSaturate;
extern int		g_CV_FilterOptimized;  // OURS.
extern int g_CV_ShowPVS;
extern int				g_CV_BrightRamps;
extern float	g_CV_WarbleSpeed;
extern float	g_CV_EnvPanSpeed;
extern float	g_CV_EnvScale;
extern int g_CV_DrawWorld;
extern int			g_CV_TripleBuffer;
extern float g_CV_MipmapDist;
extern int					g_CV_UseDX6Commands;
extern int		g_CV_InvertHack;
extern int			g_CV_Force1Pass;
extern uint32 g_CV_ModelWarble;
extern int			g_CV_MMXRast;
extern int			g_CV_RGBRast;
extern int			g_CV_RefRast;
extern float g_CV_SkyFogNearZ;
extern float g_CV_SkyFogFarZ;
extern int		g_CV_MipmapOffset;
extern int g_CV_LockPVS;
extern int		g_CV_DrawEnable;
extern uint32 g_CV_ShowFullbriteModels;
extern int		g_CV_ShowTextureUpload;
extern int		g_CV_ShowFillInfo;
extern int g_CV_DrawAll;
extern int			g_CV_DrawParticles;
extern int			g_CV_DrawLineSystems;
extern int		g_CV_ShowSplits;  // Name inferred from behavior in AVP2-Reconstructed.
extern int g_CV_FastLight;
extern int				g_CV_LightModels;  // OURS.
extern uint32 g_CV_ModelFullbrite;
extern int		g_CV_ShowTextureCounts;
extern float g_CV_LodScale;
extern uint32 g_CV_LodOffset;
extern int		g_CV_Wireframe;
extern uint32 g_CV_ModelBoxes;
extern int g_CV_RenderDebug;  // AddDebugMessage threshold.
extern int		g_CV_ShowPolyCounts;
extern int		g_CV_GroupOffsets[10];

extern uint32 g_CV_DrawGuns;
extern float		g_CV_OldLightSaturate;
extern int		g_CV_LightAddPoly;

#endif
