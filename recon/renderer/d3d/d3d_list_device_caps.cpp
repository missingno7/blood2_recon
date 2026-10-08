// OURS: ordinary source proposal for d3d.ren B2.1 RVA 0x1c2d0, extent 0x401.
// The B2.0 body is byte-identical. The routine prints DirectDraw's adapter identity
// (when the query succeeds) and the renderer's already-computed device capability
// flags. Names follow current reconstructed providers; output strings are oracle strings.
#include "r_slots.h"
#include <stddef.h>
#include <string.h>

struct D3DDeviceCaps
{
	int m_bSrcBlendSrcColor;
	int m_bDestBlendSrcAlpha;
	int m_bTexBlendAdd;
	int m_bTexBlendModulate;
	int m_bDither;
	int m_bDrawPrimTLVertex;
	int m_bTexVideoMemory;
	int m_bTexSystemMemory;
	int m_bTexNonLocalVidMem;
	int m_ZBufferBitDepth;
	int m_RenderBitDepth;
	DWORD m_TextureMemory;
	DWORD m_VideoMemory;
	D3DDEVICEDESC m_Desc;
	D3DPRIMCAPS m_TriCaps;
};

typedef char OursCapsTriCapsOffset[(offsetof(D3DDeviceCaps, m_TriCaps) == 0x130) ? 1 : -1];
typedef char OursDeviceCapsSize[(sizeof(D3DDeviceCaps) == 0x168) ? 1 : -1];

D3DDeviceCaps g_DeviceCaps; // OURS sole storage owner, native zero-initialized BSS +0x530a4.
extern int g_bZBufferHSR;          // existing canonical consumer: d3d_init.cpp, 0x10053214
extern int g_bAlphaBlend;          // existing canonical consumer: d3d_init.cpp, 0x10053220
extern int g_bLightmapping;        // existing canonical consumer: d3d_init.cpp, 0x10053224
extern int g_bAdditiveBlend;       // existing canonical consumer: d3d_init.cpp, 0x10053218

static const char *ours_YesNo(int value)
{
	return value ? "Yes" : "No";
}

void d3d_ListDeviceCaps()
{
	if(g_pDirectDraw)
	{
		DDDEVICEIDENTIFIER ident;
		memset(&ident, 0, sizeof(ident));
		if(g_pDirectDraw->GetDeviceIdentifier(&ident, 0) == DD_OK)
		{
			DWORD versionLow = (DWORD)ident.liDriverVersion.LowPart;
			DWORD versionHigh = (DWORD)ident.liDriverVersion.HighPart;

			g_pStruct->CPrint("---------------------------------------------------------------");
			g_pStruct->CPrint("Driver: %s", ident.szDriver);
			g_pStruct->CPrint("Description: %s", ident.szDescription);
			g_pStruct->CPrint("Product: 0x%x, Version: 0x%x, SubVersion: 0x%x, Build: 0x%x",
				(versionHigh >> 16) & 0xffff, versionHigh & 0xffff,
				(versionLow >> 16) & 0xffff, versionLow & 0xffff);
			g_pStruct->CPrint("VendorID: 0x%x, DeviceID: 0x%x, SubSysID: 0x%x, Revision: 0x%x",
				ident.dwVendorId, ident.dwDeviceId, ident.dwSubSysId, ident.dwRevision);
			g_pStruct->CPrint("---------------------------------------------------------------");
		}
	}

	// These are the existing values prepared by d3d_InitDevice; the console command
	// observes them without querying Direct3D again.
	g_pStruct->CPrint("Model fullbrites: %s, Gouraud fullbrites: %s",
		ours_YesNo(g_bZBufferHSR), ours_YesNo(g_bAlphaBlend));
	g_pStruct->CPrint("Lightmap capable: %s, Light add poly: %s",
		ours_YesNo(g_bLightmapping), ours_YesNo(g_bAdditiveBlend));
	g_pStruct->CPrint("DrawPrim: %s, Dither: %s",
		ours_YesNo(g_DeviceCaps.m_bDrawPrimTLVertex), ours_YesNo(g_DeviceCaps.m_bDither));
	g_pStruct->CPrint("Src blend SRCCOLOR: %s, Dest blend SRCALPHA: %s",
		ours_YesNo(g_DeviceCaps.m_bSrcBlendSrcColor),
		ours_YesNo(g_DeviceCaps.m_bDestBlendSrcAlpha));
	g_pStruct->CPrint("TBlend Add: %s, TBlend Modulate (gouraud): %s",
		ours_YesNo(g_DeviceCaps.m_bTexBlendAdd),
		ours_YesNo(g_DeviceCaps.m_bTexBlendModulate));
	g_pStruct->CPrint("LINEARMIPNEAREST supported: %s",
		ours_YesNo((g_DeviceCaps.m_TriCaps.dwTextureFilterCaps & D3DPTFILTERCAPS_LINEARMIPNEAREST) != 0));
	g_pStruct->CPrint("Square textures only: %s, Vid mem textures: %s",
		ours_YesNo((g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY) != 0),
		ours_YesNo(g_DeviceCaps.m_bTexVideoMemory));
	g_pStruct->CPrint("System mem textures: %s, AGP mem textures: %s",
		ours_YesNo(g_DeviceCaps.m_bTexSystemMemory),
		ours_YesNo(g_DeviceCaps.m_bTexNonLocalVidMem));
	g_pStruct->CPrint("Texture Memory: %d, Video Memory: %d",
		g_DeviceCaps.m_TextureMemory, g_DeviceCaps.m_VideoMemory);
	g_pStruct->CPrint("ZBuffer Depth: %d, Device Depth: %d",
		g_DeviceCaps.m_ZBufferBitDepth, g_DeviceCaps.m_RenderBitDepth);
	g_pStruct->CPrint("Z-test: %s, Table fog: %s, Palette alpha: %s",
		ours_YesNo((g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_ZTEST) != 0),
		ours_YesNo((g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_FOGTABLE) != 0),
		ours_YesNo((g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_ALPHAPALETTE) != 0));
}
