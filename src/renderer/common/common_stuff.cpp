// Blood II reconstruction -- LT1 renderer common helpers: allocation wrappers, debug print, the renderer's console
// variable table. One source for both renderers: d3d.ren 0x16430-0x1667b (ICL -O1 -Qip) and soft.ren
// 0x4b40-0x4e0f (ICL -O2 -Qip). OURS: written from the binary, SIBLING_SOURCE_GUIDED by the LT2.2 Talon
// sys/d3d/common_stuff unit (AVP2-Reconstructed: dalloc / dfree / dsi_ConsolePrint-AddDebugMessage /
// r_CreateConsoleVariables / r_ReadConsoleVariables / string helpers in this order) back-evolved to the LT1
// form: a static table of console variables (the Talon unit uses ConVar objects with constructors) and the LT1
// RenderStruct callbacks (verified ABI, docs/seed_pass/renderer.md). Names are Talon's where the function exists
// there, else ours. See docs/seed_pass/renderer_avp2.md.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <ctype.h>
#include "r_common.h"
#include "r_console_vars.h"

// One renderer console variable: created with its default by r_CreateConsoleVariables, copied into the int or
// float it is linked to by r_ReadConsoleVariables (20 bytes; d3d.ren table 0x1004e194, soft.ren 0x10037184).
struct RConVar
{
	char		*m_pName;
	int			*m_pIntLink;
	float		*m_pFloatLink;
	float		m_DefaultVal;
	HCONSOLEVAR	m_hVar;
};

typedef char RConVarSize[(sizeof(RConVar) == 20) ? 1 : -1];
#ifndef NUM_RCONVARS
#define NUM_RCONVARS 95
#endif

// Renderer callbacks, display settings and console variable storage.
RenderStruct *g_pStruct = NULL;
float g_CV_ColorScale;
#if defined(RENDERER_D3D) || !defined(D3D_SDK242)
uint32 g_CV_DrawGuns;
#endif
int g_BufferFormat; // native DWORD 5-5-5 format result, initial0, set by common_init.
uint8		*g_pCloudMapIntensity;			// 0x10052cb4 its grey levels (CloudMapSize[0] x [1] bytes)
uint32		g_CloudMapSize[2];				// 0x10052cac
uint32		g_CloudMapMask[2];				// 0x10052ca4
SharedTexture	*g_pLastCloudMap;				// 0x10052ca0 the cloud map g_pCloudMapIntensity was made from

HWND g_hWnd;
int g_bRunWindowed;
int g_BitDepth;          // soft 0x3bb34, d3d 0x52c94
float g_CV_SoftBrightScale;
int g_MemoryMask; // soft 0x3bb2c, d3d 0x52c8c
uint32 g_ScreenWidth;
uint32 g_ScreenHeight;
int g_nFramesDrawn;
int g_bSoftware; // native software-mode flag (original Linux g_bSoftware), initial0.
int g_bSoftwareMMX;
int g_bSoftwareRGB;
int g_bDrawToSystemMemory;

uint32 g_CV_Saturate;
float g_CV_LightSaturate;
float		g_CV_OldLightSaturate;			// 0x10052c64
int			g_bLightSaturateInitted;		// 0x10052c60
int g_CV_FilterOptimized;
int g_CV_FixTJunc;
float g_CV_WarbleSpeed;
float g_CV_WarbleScale;
int g_ScreenScaleX;
int g_ScreenScaleY;

int g_CV_BrightRamps;
int g_CV_ShowPVS;
float g_CV_EnvScale;
int g_CV_EnvMapAll;
int g_CV_EnvMapEnable; // d3d.ren 2.1 RVA 0x52c34.
int g_CV_MasterPaletteMode;
int g_CV_OptimizeSurfaces;
int g_CV_ShowSkySplits;
int g_CV_GroupOffsets[10];
int g_CV_TripleBuffer;
int g_CV_InvertHack;
int g_CV_Force1Pass;
uint32 g_CV_ModelWarble;
int g_CV_CoolFog;
int g_CV_RGBRast;
int g_CV_RefRast;
int g_CV_MMXRast;
int g_CV_Force2Pass;

int g_CV_FogEnable;
float g_CV_FogNearZ;
float g_CV_SkyFogNearZ;
float g_CV_SkyFogFarZ;
float g_fFogColor[3];   // stores at +0,+4,+8
float g_FogDistance;
float g_SpriteFogFactor[3];

int g_CV_LockPVS;
int g_CV_Texture4444;
uint32 g_CV_ShowFullbriteModels;
int g_CV_MipmapOffset;
int g_CV_ShowTextureUpload;
int g_CV_BumpMap;
int g_CV_ShowFillInfo;
int g_CV_DrawAll;
int g_CV_ShowSplits;
int g_CV_ShadowLight;
int g_CV_FastLight;
int g_CV_ShowTextureCounts;
uint32 g_CV_LodOffset;
int g_CV_Wireframe;
uint32 g_CV_ModelBoxes;
DWORD g_CV_MipmapBias;
int g_CV_RenderDebug;
int g_CV_ShowPolyCounts;
int g_CV_DrawFlat;
int g_CV_LightmapsOnly;
int g_CV_Bilinear;

int			g_bWarbleScaleInitted;			// 0x10052b50
float		g_CurrentWarbleScale;			// 0x10052b4c
int g_bGammaInitted;
float g_CurrentGamma;
int g_bFogInitted;
int g_CurrentFogEnable;
int g_CurrentFogColor[3];    // red, green, blue
float g_CurrentFogNearZ;
float g_CurrentFogFarZ;
int g_bMipmapBiasInitted;
float g_CurrentMipmapBias;
int g_bDitherInitted;
int g_CurrentDither;
int g_bBilinearInitted;
int g_CurrentBilinear;

// Initial settings before the first console update.
float g_CV_EnvPanSpeed = 0.0005f;
int g_CV_DrawWorld = 1;
float g_CV_ShadowZRange = 17.0f;
int g_CV_CloudMapLight = 1;
float g_CV_SkyScale = 1.0f;
float g_CV_Gamma = 100.0f;
float g_CV_MipmapDist = 390.0f;
int g_CV_UseDX6Commands = 1;
int g_CV_LightAddPoly = 1;
int g_CV_FogColor[3] = { 255, 255, 255 }; // red, green, blue (FogR, FogG, FogB)
float g_CV_FogFarZ = 2000.0f;
float g_ModelDists[3] = { 150.0f, 250.0f, 350.0f };
float g_SpriteDists[3] = {800.0f, 1300.0f, 1800.0f};

int g_CV_ClearScreen = 1;
int g_CV_DrawEnable = 1;
int g_CV_DrawSky = 1;
uint32 g_CV_TextureModels = 1;
int g_CV_DrawSprites = 1;
int g_CV_DrawPolyGrids = 1;
int g_CV_DynamicLight = 1;
int g_CV_LightModels = 1;
uint32 g_CV_ModelFullbrite = 1;
int g_CV_ShadowLodOffset = 100;
int g_CV_MaxModelShadows = 1;
float g_CV_LodScale = 1.0f;
int g_CV_DrawParticles = 1;
int g_CV_DrawModels = 1;
int g_CV_DrawLineSystems = 1;
int g_CV_LightMap = 1;
int g_CV_Dither = 1;
uint32 g_CV_TintModels = 1;

#define CV_I(name, value, defval) { (char *)(name), &(value), 0, (defval), 0 }
#define CV_F(name, value, defval) { (char *)(name), 0, &(value), (defval), 0 }
#define CV_IP(name, pointer, defval) { (char *)(name), (int *)(pointer), 0, (defval), 0 }
#define CV_FP(name, pointer, defval) { (char *)(name), 0, (float *)(pointer), (defval), 0 }

RConVar g_ConVars[NUM_RCONVARS] =
{
#ifndef D3D_SDK242
    CV_IP("DrawGuns", &g_CV_DrawGuns, 1.0f),
#endif
    CV_F("ColorScale", g_CV_ColorScale, 1.0f),
    CV_IP("TintModels", &g_CV_TintModels, 1.0f),
    CV_F("SoftBrightScale", g_CV_SoftBrightScale, 1.5f),
    CV_IP("Saturate", &g_CV_Saturate, 0.0f),
    CV_I("Bilinear", g_CV_Bilinear, 1.0f),
    CV_I("EnvMapEnable", g_CV_EnvMapEnable, 0.0f),
    CV_I("Texture4444", g_CV_Texture4444, 0.0f),
    CV_I("FixTJunc", g_CV_FixTJunc, 0.0f),
    CV_F("ModelDist1", g_ModelDists[0], 150.0f),
    CV_F("ModelDist2", g_ModelDists[1], 250.0f),
    CV_F("ModelDist3", g_ModelDists[2], 350.0f),
    CV_F("LightSaturate", g_CV_LightSaturate, 1.0f),
    CV_I("FilterOptimized", g_CV_FilterOptimized, 0.0f),
    CV_I("ShowPVS", g_CV_ShowPVS, 0.0f),
    CV_I("OptimizeSurfaces", g_CV_OptimizeSurfaces, 0.0f),
    CV_I("BrightRamps", g_CV_BrightRamps, 0.0f),
    CV_I("MasterPaletteMode", g_CV_MasterPaletteMode, 0.0f),
    CV_I("ShowSkySplits", g_CV_ShowSkySplits, 0.0f),
    CV_F("WarbleSpeed", g_CV_WarbleSpeed, 25.0f),
    CV_F("WarbleScale", g_CV_WarbleScale, 0.92f),
    CV_I("EnvMapAll", g_CV_EnvMapAll, 0.0f),
    CV_F("EnvPanSpeed", g_CV_EnvPanSpeed, 0.0005f),
    CV_F("EnvScale", g_CV_EnvScale, 1.0f),
    CV_I("DrawWorld", g_CV_DrawWorld, 1.0f),
    CV_F("ShadowZRange", g_CV_ShadowZRange, 17.0f),
    CV_I("CloudMapLight", g_CV_CloudMapLight, 1.0f),
    CV_F("SkyScale", g_CV_SkyScale, 1.0f),
    CV_F("Gamma", g_CV_Gamma, 100.0f),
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
    CV_F("MipmapDist", g_CV_MipmapDist, 375.0f),
    CV_I("UseDX6Commands", g_CV_UseDX6Commands, 1.0f),
    CV_I("ClearScreen", g_CV_ClearScreen, 1.0f),
    CV_I("InvertHack", g_CV_InvertHack, 0.0f),
    CV_I("Force1Pass", g_CV_Force1Pass, 0.0f),
    CV_I("LightAddPoly", g_CV_LightAddPoly, 1.0f),
    CV_IP("ModelWarble", &g_CV_ModelWarble, 0.0f),
    CV_I("CoolFog", g_CV_CoolFog, 0.0f),
    CV_I("MMXRast", g_CV_MMXRast, 0.0f),
    CV_I("RGBRast", g_CV_RGBRast, 0.0f),
    CV_I("RefRast", g_CV_RefRast, 0.0f),
    CV_I("Force2Pass", g_CV_Force2Pass, 0.0f),
    CV_I("FogEnable", g_CV_FogEnable, 0.0f),
    CV_I("FogR", g_CV_FogColor[0], 255.0f),
    CV_I("FogG", g_CV_FogColor[1], 255.0f),
    CV_I("FogB", g_CV_FogColor[2], 255.0f),
    CV_F("FogNearZ", g_CV_FogNearZ, 0.0f),
    CV_F("FogFarZ", g_CV_FogFarZ, 2000.0f),
    CV_F("SkyFogNearZ", g_CV_SkyFogNearZ, 0.0f),
    CV_F("SkyFogFarZ", g_CV_SkyFogFarZ, 2000.0f),
    CV_I("MipmapOffset", g_CV_MipmapOffset, 0.0f),
    CV_I("LockPVS", g_CV_LockPVS, 0.0f),
    CV_I("DrawEnable", g_CV_DrawEnable, 1.0f),
    CV_IP("ShowFullbriteModels", &g_CV_ShowFullbriteModels, 0.0f),
    CV_I("ShowTextureUpload", g_CV_ShowTextureUpload, 0.0f),
    CV_I("BumpMap", g_CV_BumpMap, 0.0f),
    CV_I("DrawSky", g_CV_DrawSky, 1.0f),
    CV_IP("TextureModels", &g_CV_TextureModels, 1.0f),
    CV_I("ShowFillInfo", g_CV_ShowFillInfo, 0.0f),
    CV_I("DrawAll", g_CV_DrawAll, 0.0f),
    CV_I("DrawSprites", g_CV_DrawSprites, 1.0f),
    CV_I("DrawPolyGrids", g_CV_DrawPolyGrids, 1.0f),
    CV_I("DrawParticles", g_CV_DrawParticles, 1.0f),
    CV_I("DrawModels", g_CV_DrawModels, 1.0f),
    CV_I("DrawLineSystems", g_CV_DrawLineSystems, 1.0f),
    CV_I("ShowSplits", g_CV_ShowSplits, 0.0f),
    CV_I("ShadowLight", g_CV_ShadowLight, 0.0f),
    CV_I("DynamicLight", g_CV_DynamicLight, 1.0f),
    CV_I("FastLight", g_CV_FastLight, 0.0f),
    CV_I("LightModels", g_CV_LightModels, 1.0f),
    CV_IP("ModelFullbrite", &g_CV_ModelFullbrite, 1.0f),
    CV_I("ShowTextureCounts", g_CV_ShowTextureCounts, 0.0f),
    CV_I("ShadowLodOffset", g_CV_ShadowLodOffset, 100.0f),
    CV_I("MaxModelShadows", g_CV_MaxModelShadows, 1.0f),
    CV_F("LodScale", g_CV_LodScale, 1.0f),
    CV_IP("LodOffset", &g_CV_LodOffset, 0.0f),
    CV_I("Wireframe", g_CV_Wireframe, 0.0f),
    CV_IP("ModelBoxes", &g_CV_ModelBoxes, 0.0f),
    CV_FP("MipmapBias", &g_CV_MipmapBias, 0.0f),
    CV_I("RenderDebug", g_CV_RenderDebug, 0.0f),
    CV_I("ShowPolyCounts", g_CV_ShowPolyCounts, 0.0f),
    CV_I("LightMap", g_CV_LightMap, 1.0f),
    CV_I("DrawFlat", g_CV_DrawFlat, 0.0f),
    CV_I("LightmapsOnly", g_CV_LightmapsOnly, 0.0f),
    CV_I("Dither", g_CV_Dither, 1.0f),

};
#undef CV_I
#undef CV_F
#undef CV_IP
#undef CV_FP

void r_ReadExtraConsoleVariables();	// d3d.ren 0x1bcf0 (Talon/Jupiter d3d_init name: fog / filter render states); soft.ren: empty

void *dalloc(unsigned long size)
{
	void *ptr;

	ptr = malloc(size);
	if (!ptr && g_pStruct)
		g_pStruct->CPrint("d3drender.dll: out of memory");
	return ptr;
}

void *dalloc_z(unsigned long size)
{
	void *ptr;

	ptr = malloc(size);
	if (!ptr)
	{
		if (g_pStruct)
			g_pStruct->CPrint("d3drender.dll: out of memory");
	}
	else
	{
		memset(ptr, 0, size);
	}
	return ptr;
}

void dfree(void *ptr)
{
	if (ptr)
		free(ptr);
}

void AddDebugMessage(int level, const char *pMsg, ...)
{
	char msg[256];
	va_list marker;

	if (level <= g_CV_RenderDebug)
	{
		va_start(marker, pMsg);
		vsprintf(msg, pMsg, marker);
		va_end(marker);
		g_pStruct->CPrint(msg);
	}
}

void r_CreateConsoleVariables()
{
	char str[256];
	unsigned int i;
	char *pName;
	float fDefault;
	HCONSOLEVAR hVar;

	for (i = 0; i < NUM_RCONVARS; i++)
	{
		pName = g_ConVars[i].m_pName;
		fDefault = g_ConVars[i].m_DefaultVal;
		hVar = g_pStruct->GetConsoleVar(pName);
		if (!hVar)
		{
			sprintf(str, "%s %f", pName, fDefault);
			g_pStruct->RunConsoleString(str);
			hVar = g_pStruct->GetConsoleVar(pName);
		}
		g_ConVars[i].m_hVar = hVar;
	}
}

void r_ReadConsoleVariables()
{
	unsigned int i;

	for (i = 0; i < NUM_RCONVARS; i++)
	{
		if (g_ConVars[i].m_pIntLink)
			*g_ConVars[i].m_pIntLink = RoundFloatToInt(g_pStruct->GetVarValueFloat(g_ConVars[i].m_hVar));
		else if (g_ConVars[i].m_pFloatLink)
			*g_ConVars[i].m_pFloatLink = g_pStruct->GetVarValueFloat(g_ConVars[i].m_hVar);
	}

	r_ReadExtraConsoleVariables();
	if (g_bSoftware)
		g_CV_LightMap = 0;
}

#include "r_strupper.h"

int r_GetBitCount(uint32 mask)
{
#ifdef D3D_SDK242
	WORD i, count;		// LithTech SDK 24.2a: 16-bit counters (and 0xffff after each increment)
#else
	int i, count;
#endif

	count = 0;
	for (i = 0; i < 32; i++)
	{
		if (mask & 1)
			count++;
		mask >>= 1;
	}
	return count;
}
