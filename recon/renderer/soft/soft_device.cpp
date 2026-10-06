// Blood II reconstruction -- LT1 software renderer: device-state slots (DeleteContext, GetInfoFlags, Start3D, End3D,
// IsIn3D, StartOptimized2D, EndOptimized2D, IsInOptimized2D, SetSoftSky). soft.ren 2.1 0x14280-0x1438c, LithTech SDK
// 24.2a 0x147b0-0x148bf (the unit continues with CreateContext 0x14390, not reconstructed yet).
// OURS: written from the binary (the software renderer keeps no Direct3D device: 3D and optimized 2D are flags, the
// context is a plain allocation, the sky is six texture pointers). DeleteContext, StartOptimized2D and EndOptimized2D
// are the shapes of the compiler pin (recon/renderer_pin/soft_slots.c); the start/end tests are `if(flag) return 0;`
// (Intel stores the tested value back on that path: soft.ren 0x142b9). Names: the RenderStruct slots (d3d_ prefix as
// in the D3D renderer, whose units soft.ren shares).
#include "r_slots.h"

struct SharedTexture;
struct RenderContext;

extern SharedTexture	*g_pSoftSkyTextures[6];		// soft.ren 0x10040020 (ours)

void d3d_DeleteContext(RenderContext *pContext)
{
	if(pContext)
		dfree(pContext);
}

int d3d_GetInfoFlags()
{
	return 0;
}

int d3d_Start3D()
{
	if(g_bIn3D)
		return 0;

	g_bIn3D = 1;
	return 1;
}

int d3d_End3D()
{
	if(!g_bIn3D)
		return 0;

	g_bIn3D = 0;
	return 1;
}

DBOOL d3d_IsIn3D()
{
	return g_bIn3D;
}

int d3d_StartOptimized2D()
{
	g_bInOptimized2D = 1;
	return 1;
}

void d3d_EndOptimized2D()
{
	g_bInOptimized2D = 0;
}

DBOOL d3d_IsInOptimized2D()
{
	return g_bInOptimized2D;
}

void d3d_SetSoftSky(SharedTexture **ppTextures)
{
	memcpy(g_pSoftSkyTextures, ppTextures, sizeof(g_pSoftSkyTextures));
}
