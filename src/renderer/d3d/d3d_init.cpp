// Blood II reconstruction -- LT1 Direct3D renderer: device unit, complete (d3d.ren 2.1 0x1bcf0-0x1decb, LithTech SDK
// 24.2a 0x1a7e0-0x1c991): the caps reader d3d_GetDeviceCaps (static, -Qip register entry), the device creation
// r_PreInitializeDevice, the RenderStruct slots CreateContext, DeleteContext, RenderCommand, GetInfoFlags, Start3D, End3D,
// IsIn3D, SetSoftSky; the device release and frame set-up called by common_init; the device helpers
// EnumAttachedSurfacesCallback, SetDefaultRenderStates, EnumZBufferFormatsCallback, IsConsoleVarString and
// CheckSpecialCards.
// OURS: written from the binary; the unit's shape and most names are those of the Talon/Jupiter sys/d3d/d3d_init.cpp
// (AVP2-Reconstructed is its LT2.2 form: SIBLING_SOURCE_GUIDED); r_PreInitializeDevice follows the AVP2-Reconstructed device
// creation (FUN_1001acc0) closely enough that its DirectDraw/Direct3D call lines coincide, hence this seeded unit
// (renderer_avp2, stored as copy ranges). LT1 differences measured: DirectDrawCreate + IDirectDraw4 / IDirect3D3,
// Direct3D3 device objects (an IDirect3DViewport3 with a black background material, the back buffer's colour control;
// six COM objects released by r_InternalTermExtra), the caps kept in one global struct, the four LT1 console commands of
// RenderCommand, no DDERR_SURFACELOST recovery in End3D, DBOOL (char) IsIn3D. Compiled -O2 -Qip (inline strcmp).
// Version deltas measured on the SDK 24.2a oracle (D3D_SDK242): its RenderContext_t is 0x434 bytes with a member at
// +0x10 that CreateContext sets to 1, SetDefaultRenderStates has no D3DTSS_TEXCOORDINDEX stage set-up, InitDevice
// computes the cooperative level in a local and sets the one-pass lightmap stage without validating it
// (docs/seed_pass/renderer_phase3.md).
#include "r_slots.h"
#include "d3d_device.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#include "d3d_texture.h"
#include "d3d_render_context.h"
#include <math.h>
#include <string.h>
#include <stddef.h>

// The DirectDraw / Direct3D objects of the device, created by r_PreInitializeDevice and released in this order by
// r_InternalTermExtra (names ours; the Talon release order with LT1's colour control, viewport and material). The colour
// control is the back buffer's IDirectDrawColorControl (QueryInterface with IID_IDirectDrawColorControl; NULL if the
// driver has none); the viewport is the one Clear uses (IDirect3DViewport3::Clear); the material is the viewport's
// black background.
LPDIRECT3DDEVICE3 g_pD3DDevice;
int g_bZBufferEnable;
LPDIRECT3D3 g_pDirect3D;
LPDIRECT3DMATERIAL3 g_pD3DMaterial;
LPDIRECT3DVIEWPORT3 g_pD3DViewport;
int g_bLightmapCapable;
int g_bGouraudFullbriteCapable;
int g_bSinglePassLM;
int g_bLightAddPolyCapable;
int g_bZBufferHSR;
int g_bShadowCapable;
int g_bPowerVR;

D3DDeviceCaps g_DeviceCaps; // OURS sole storage owner, native zero-initialized BSS +0x530a4.
int g_bWantZBufferFormat;
DDPIXELFORMAT g_ZBufferFormat;
int g_NormalTextureStage;
int g_LightmapTextureStage;
int g_bIn3D;
int g_bInOptimized2D;

void	d3d_ListTextureFormats();			// 0x10021f20 (d3d_texture: LISTTEXTUREFORMATS)
void	d3d_ListDevices();					// common_init: LISTDEVICES
void	r_DrawTerm();			// 0x1001a350

int		r_CreateLMPages(RenderContext_t *pContext);	// 0x10036c30
void	r_DestroyLMPages(RenderContext_t *pContext);	// 0x10037670
void	d3d_FreeDDraw();					// common_init

// One enumerated DirectDraw device (common_init: the enumeration callback fills it; the same layout).
struct D3DDeviceNode
{
	DLink		m_Link;					// +0x00
	int			m_bHardware;			// +0x0c
	GUID		m_Guid;					// +0x10
	GUID		*m_pGuid;				// +0x20 &m_Guid, or NULL for the primary display driver
	char		m_Name[100];			// +0x24
	char		m_Description[100];		// +0x88
};

typedef char OursRasterCapsAt138[(offsetof(D3DDeviceCaps,m_TriCaps)+offsetof(D3DPRIMCAPS,dwRasterCaps)==0x138)?1:-1];

extern int g_bGammaInitted;
extern float g_CurrentGamma;
extern int g_bFogInitted;
extern int g_CurrentFogEnable;
extern int g_CurrentFogColor[3];
extern float g_CurrentFogNearZ;
extern float g_CurrentFogFarZ;
extern float g_fFogColor[3];
extern float g_SpriteFogFactor[3];
extern float g_FogDistance;
extern int g_bMipmapBiasInitted;
extern float g_CurrentMipmapBias;
extern int g_bDitherInitted;
extern int g_CurrentDither;
extern int g_bBilinearInitted;
extern int g_CurrentBilinear;

// After the 95-entry console variable table walk at 0x16590 (d3d.ren 2.1 0x1bcf0).
void r_ReadExtraConsoleVariables()
{
    DDCOLORCONTROL colorControl;
    HRESULT hResult;

    if (!g_pD3DDevice)
        return;

    // Gamma: the raw value 1.0 becomes 100; color-control gamma is applied when it changes.
    if (g_CV_Gamma == 1.0f)
        g_CV_Gamma = 100.0f;

    if (!g_bGammaInitted || g_CV_Gamma != g_CurrentGamma)
    {
        if (g_pColorControl)
        {
            memset(&colorControl, 0, sizeof(colorControl));
            colorControl.dwSize = sizeof(colorControl);
            colorControl.dwFlags = DDCOLOR_GAMMA;
            colorControl.lGamma = (LONG)DCLAMP(g_CV_Gamma, 40.0f, 100.0f);
            hResult = g_pColorControl->SetColorControls(&colorControl);
            if (hResult != DD_OK)
                g_pStruct->CPrint("Error changing gamma (0x%x)", hResult & 0xffff);
        }

        g_CurrentGamma = g_CV_Gamma;
        g_bGammaInitted = 1;
    }

    // Fog needs table fog and a non-empty range.
    if (!(g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_FOGTABLE))
        g_CV_FogEnable = 0;

    if (g_CV_FogNearZ == g_CV_FogFarZ)
        g_CV_FogEnable = 0;

    if (!g_bFogInitted ||
        g_CurrentFogEnable != g_CV_FogEnable ||
        g_CurrentFogColor[0] != g_CV_FogColor[0] ||
        g_CurrentFogColor[1] != g_CV_FogColor[1] ||
        g_CurrentFogColor[2] != g_CV_FogColor[2] ||
        fabs(g_CurrentFogNearZ - g_CV_FogNearZ) > 0.001f ||
        fabs(g_CurrentFogFarZ - g_CV_FogFarZ) > 0.001f)
    {
        g_fFogColor[0] = (float)g_CV_FogColor[0] * (1.0f / 255.0f);
        g_fFogColor[1] = (float)g_CV_FogColor[1] * (1.0f / 255.0f);
        g_fFogColor[2] = (float)g_CV_FogColor[2] * (1.0f / 255.0f);

        if (g_CV_CoolFog)
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
        else
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);

        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGCOLOR,
            D3DRGB(g_fFogColor[0], g_fFogColor[1],
                   g_fFogColor[2]));
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_CV_FogNearZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_CV_FogFarZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_CV_FogEnable);

        g_SpriteFogFactor[0] = (g_fFogColor[0] - 0.5f) * 2.0f * 255.0f;
        g_SpriteFogFactor[1] = (g_fFogColor[1] - 0.5f) * 2.0f * 255.0f;
        g_SpriteFogFactor[2] = (g_fFogColor[2] - 0.5f) * 2.0f * 255.0f;
        g_FogDistance = g_CV_FogFarZ - g_CV_FogNearZ;

        g_CurrentFogEnable = g_CV_FogEnable;
        g_CurrentFogColor[0] = g_CV_FogColor[0];
        g_CurrentFogColor[1] = g_CV_FogColor[1];
        g_CurrentFogColor[2] = g_CV_FogColor[2];
        g_CurrentFogNearZ = g_CV_FogNearZ;
        g_CurrentFogFarZ = g_CV_FogFarZ;
        g_bFogInitted = 1;
    }

    // MIPMAPLODBIAS, compared as the float the raw state DWORD holds.
    if (!g_bMipmapBiasInitted || g_CurrentMipmapBias != *(float *)&g_CV_MipmapBias)
    {
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, g_CV_MipmapBias);
        g_CurrentMipmapBias = *(float *)&g_CV_MipmapBias;
        g_bMipmapBiasInitted = 1;
    }

    if (!g_bDitherInitted || g_CurrentDither != g_CV_Dither)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DITHERENABLE, g_CV_Dither);
            g_CurrentDither = g_CV_Dither;
            g_bDitherInitted = 1;
        }
    }

    if (!g_bBilinearInitted || g_CurrentBilinear != g_CV_Bilinear)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, g_CV_Bilinear ? D3DTFN_LINEAR : D3DTFN_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, g_CV_Bilinear ? D3DTFG_LINEAR : D3DTFG_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
            g_CurrentBilinear = g_CV_Bilinear;
            g_bBilinearInitted = 1;
        }
    }
}

// Print the DirectDraw adapter identity when available, followed by the cached device capabilities. d3d.ren 2.1 0x1c2d0.
typedef char OursCapsTriCapsOffset[(offsetof(D3DDeviceCaps, m_TriCaps) == 0x130) ? 1 : -1];
typedef char OursDeviceCapsSize[(sizeof(D3DDeviceCaps) == 0x168) ? 1 : -1];

static const char *ours_YesNo(int value)
{
	return value ? "Yes" : "No";
}

void d3d_ListDeviceCaps()
{
	// The triangle caps are read through a pointer: SDK 24.2a then reloads the raster caps for each test.
	D3DPRIMCAPS *pTriCaps = &g_DeviceCaps.m_TriCaps;

	if(g_pDirectDraw)
	{
		DDDEVICEIDENTIFIER ident;
		memset(&ident, 0, sizeof(ident));
		if(g_pDirectDraw->GetDeviceIdentifier(&ident, 0) == DD_OK)
		{
			g_pStruct->CPrint("---------------------------------------------------------------");
			g_pStruct->CPrint("Driver: %s", ident.szDriver);
			g_pStruct->CPrint("Description: %s", ident.szDescription);
			g_pStruct->CPrint("Product: 0x%x, Version: 0x%x, SubVersion: 0x%x, Build: 0x%x",
				HIWORD(ident.liDriverVersion.HighPart), LOWORD(ident.liDriverVersion.HighPart),
				HIWORD(ident.liDriverVersion.LowPart), LOWORD(ident.liDriverVersion.LowPart));
			g_pStruct->CPrint("VendorID: 0x%x, DeviceID: 0x%x, SubSysID: 0x%x, Revision: 0x%x",
				ident.dwVendorId, ident.dwDeviceId, ident.dwSubSysId, ident.dwRevision);
			g_pStruct->CPrint("---------------------------------------------------------------");
		}
	}

	// These are the existing values prepared by r_PreInitializeDevice; the console command
	// observes them without querying Direct3D again.
	g_pStruct->CPrint("Model fullbrites: %s, Gouraud fullbrites: %s",
		ours_YesNo(g_bZBufferHSR), ours_YesNo(g_bGouraudFullbriteCapable));
	g_pStruct->CPrint("Lightmap capable: %s, Light add poly: %s",
		ours_YesNo(g_bLightmapCapable), ours_YesNo(g_bLightAddPolyCapable));
	g_pStruct->CPrint("DrawPrim: %s, Dither: %s",
		ours_YesNo(g_DeviceCaps.m_bDrawPrimTLVertex), ours_YesNo(g_DeviceCaps.m_bDither));
	g_pStruct->CPrint("Src blend SRCCOLOR: %s, Dest blend SRCALPHA: %s",
		ours_YesNo(g_DeviceCaps.m_bSrcBlendSrcColor),
		ours_YesNo(g_DeviceCaps.m_bDestBlendSrcAlpha));
	g_pStruct->CPrint("TBlend Add: %s, TBlend Modulate (gouraud): %s",
		ours_YesNo(g_DeviceCaps.m_bTexBlendAdd),
		ours_YesNo(g_DeviceCaps.m_bTexBlendModulate));
	g_pStruct->CPrint("LINEARMIPNEAREST supported: %s",
		ours_YesNo(pTriCaps->dwTextureFilterCaps & D3DPTFILTERCAPS_LINEARMIPNEAREST));
	g_pStruct->CPrint("Square textures only: %s, Vid mem textures: %s",
		ours_YesNo(pTriCaps->dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY),
		ours_YesNo(g_DeviceCaps.m_bTexVideoMemory));
	g_pStruct->CPrint("System mem textures: %s, AGP mem textures: %s",
		ours_YesNo(g_DeviceCaps.m_bTexSystemMemory),
		ours_YesNo(g_DeviceCaps.m_bTexNonLocalVidMem));
	g_pStruct->CPrint("Texture Memory: %d, Video Memory: %d",
		g_DeviceCaps.m_TextureMemory, g_DeviceCaps.m_VideoMemory);
	g_pStruct->CPrint("ZBuffer Depth: %d, Device Depth: %d",
		g_DeviceCaps.m_ZBufferBitDepth, g_DeviceCaps.m_RenderBitDepth);
	g_pStruct->CPrint("Z-test: %s, Table fog: %s, Palette alpha: %s",
		ours_YesNo(pTriCaps->dwRasterCaps & D3DPRASTERCAPS_ZTEST),
		ours_YesNo(pTriCaps->dwRasterCaps & D3DPRASTERCAPS_FOGTABLE),
		ours_YesNo(pTriCaps->dwTextureCaps & D3DPTEXTURECAPS_ALPHAPALETTE));
}

// What d3d_GetDeviceCaps reads from the device (0x100530a4-0x1005320b; names and field meanings ours, from the
// D3DDEVICEDESC / D3DPRIMCAPS bits tested).

// Read the device's capabilities into g_DeviceCaps (the HEL description for the software rasterizers).
static void d3d_GetDeviceCaps(LPDIRECT3DDEVICE3 pDevice, D3DDeviceCaps *pCaps)
{
	D3DDEVICEDESC hwDesc, helDesc;
	D3DDEVICEDESC *pDesc;
	D3DPRIMCAPS *pTriCaps;
	DDSCAPS2 ddsCaps;
	DWORD dwTotal, dwFree, dwVidTotal, dwVidFree;

	memset(&hwDesc, 0, sizeof(hwDesc));
	memset(&helDesc, 0, sizeof(helDesc));
	helDesc.dwSize = hwDesc.dwSize = sizeof(D3DDEVICEDESC);
	pDevice->GetCaps(&hwDesc, &helDesc);

	pDesc = &hwDesc;
	if(g_CV_RefRast || g_CV_MMXRast || g_CV_RGBRast)
		pDesc = &helDesc;

	ddsCaps.dwCaps = DDSCAPS_TEXTURE;
	g_pDirectDraw->GetAvailableVidMem(&ddsCaps, &dwTotal, &dwFree);
	ddsCaps.dwCaps = DDSCAPS_VIDEOMEMORY;
	g_pDirectDraw->GetAvailableVidMem(&ddsCaps, &dwVidTotal, &dwVidFree);

	pCaps->m_bDrawPrimTLVertex = !!(pDesc->dwDevCaps & D3DDEVCAPS_DRAWPRIMTLVERTEX);
	pCaps->m_bTexVideoMemory = !!(pDesc->dwDevCaps & D3DDEVCAPS_TEXTUREVIDEOMEMORY);
	pCaps->m_bTexSystemMemory = !!(pDesc->dwDevCaps & D3DDEVCAPS_TEXTURESYSTEMMEMORY);
	pCaps->m_bTexNonLocalVidMem = !!(pDesc->dwDevCaps & D3DDEVCAPS_TEXTURENONLOCALVIDMEM);

	if(pDesc->dwDeviceZBufferBitDepth == DDBD_8)
		pCaps->m_ZBufferBitDepth = 8;
	else if(pDesc->dwDeviceZBufferBitDepth == DDBD_16)
		pCaps->m_ZBufferBitDepth = 16;
	else if(pDesc->dwDeviceZBufferBitDepth == DDBD_24)
		pCaps->m_ZBufferBitDepth = 24;
	else if(pDesc->dwDeviceZBufferBitDepth == DDBD_32)
		pCaps->m_ZBufferBitDepth = 32;
			else
		pCaps->m_ZBufferBitDepth = -1;

	switch(pDesc->dwDeviceRenderBitDepth)
	{
		case DDBD_8:	pCaps->m_RenderBitDepth = 8; break;
		case DDBD_16:	pCaps->m_RenderBitDepth = 16; break;
		case DDBD_24:	pCaps->m_RenderBitDepth = 24; break;
		case DDBD_32:	pCaps->m_RenderBitDepth = 32; break;
		default:		pCaps->m_RenderBitDepth = -1; break;
		}

	pTriCaps = &pDesc->dpcTriCaps;
	pCaps->m_bDither = !!(pTriCaps->dwRasterCaps & D3DPRASTERCAPS_DITHER);
	pCaps->m_bSrcBlendSrcColor = !!(pTriCaps->dwSrcBlendCaps & D3DPBLENDCAPS_SRCCOLOR);
	pCaps->m_bDestBlendSrcAlpha = !!(pTriCaps->dwDestBlendCaps & D3DPBLENDCAPS_SRCALPHA);
	pCaps->m_bTexBlendAdd = !!(pTriCaps->dwTextureBlendCaps & D3DPTBLENDCAPS_ADD);
	pCaps->m_bTexBlendModulate = !!(pTriCaps->dwTextureBlendCaps & D3DPTBLENDCAPS_MODULATE);
	pCaps->m_TextureMemory = dwTotal;
	pCaps->m_VideoMemory = dwVidTotal;
	memcpy(&pCaps->m_Desc, pDesc, sizeof(D3DDEVICEDESC));
	memcpy(&pCaps->m_TriCaps, pTriCaps, sizeof(D3DPRIMCAPS));
	g_bZBufferEnable = 1;
		}

HRESULT WINAPI d3d_EnumAttachedSurfacesCallback(LPDIRECTDRAWSURFACE4 pSurface, LPDDSURFACEDESC2 pDesc, LPVOID pUser)
		{
	g_pOffscreen = pSurface;
	return DDENUMRET_CANCEL;
}

// (ours: the device is re-read for every call, as in the binary)
#include "d3d_render_states.h"

void r_SetDefaultStates()
			{
#ifndef D3D_SDK242
	SETTSS(0, D3DTSS_TEXCOORDINDEX, 0);
	SETTSS(1, D3DTSS_TEXCOORDINDEX, 1);
#endif
	SETRS(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);
	SETRS(D3DRENDERSTATE_FOGENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ANTIALIAS, D3DANTIALIAS_NONE);
	SETRS(D3DRENDERSTATE_CULLMODE, D3DCULL_NONE);
	SETRS(D3DRENDERSTATE_COLORKEYENABLE, FALSE);
	SETRS(D3DRENDERSTATE_ZENABLE, g_bZBufferEnable);
	SETRS(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
	SETRS(D3DRENDERSTATE_ZFUNC, D3DCMP_LESSEQUAL);
	SETRS(D3DRENDERSTATE_SPECULARENABLE, FALSE);
	SETRS(D3DRENDERSTATE_SUBPIXEL, TRUE);
	SETRS(D3DRENDERSTATE_SHADEMODE, D3DSHADE_GOURAUD);
	SETRS(D3DRENDERSTATE_TEXTUREPERSPECTIVE, TRUE);
	SETRS(D3DRENDERSTATE_DITHERENABLE, TRUE);
	SETRS(D3DRENDERSTATE_TEXTUREADDRESSU, D3DTADDRESS_WRAP);
	SETRS(D3DRENDERSTATE_TEXTUREADDRESSV, D3DTADDRESS_WRAP);
	d3d_SetTextureStates2D();
	SETRS(D3DRENDERSTATE_WRAPU, FALSE);
	SETRS(D3DRENDERSTATE_WRAPV, FALSE);
	SETRS(D3DRENDERSTATE_FILLMODE, D3DFILL_SOLID);
	SETRS(D3DRENDERSTATE_MIPMAPLODBIAS, g_CV_MipmapBias);
			}

HRESULT WINAPI d3d_EnumZBufferFormatsCallback(LPDDPIXELFORMAT pFormat, LPVOID pUser)
			{
	if(g_bWantZBufferFormat)
	{
		memcpy(&g_ZBufferFormat, pFormat, sizeof(DDPIXELFORMAT));
		g_bWantZBufferFormat = 0;
			}

	return D3DENUMRET_OK;
		}

int r_CheckCVar(char *pVarName, char *pValue)
{
	HCONSOLEVAR hVar;

	hVar = g_pStruct->GetConsoleVar(pVarName);
	if(!hVar)
		return 0;

	if(stricmp(g_pStruct->GetVarValueString(hVar), pValue) != 0)
		return 0;

	return 1;
}

void d3d_CheckSpecialCards()
{
	DDDEVICEIDENTIFIER ident;
	int bPowerVR, bPermedia2;

	if(!g_pDirectDraw || !g_pStruct)
		return;

	g_bShadowCapable = 1;
	g_bPowerVR = 0;
	memset(&ident, 0, sizeof(ident));
	if(g_pDirectDraw->GetDeviceIdentifier(&ident, 0) != DD_OK)
		return;

	bPowerVR = bPermedia2 = 0;
	if(r_CheckCVar("ForceMode", "PowerVR"))
		bPowerVR = 1;
	else if(r_CheckCVar("ForceMode", "Permedia2"))
		bPermedia2 = 1;

	if(!bPowerVR && !bPermedia2)
	{
		if(ident.dwVendorId == 0x104C)
			bPermedia2 = 1;
		else if(ident.dwVendorId == 0x1033 && (ident.dwDeviceId == 0x46 || ident.dwDeviceId == 0x2A))
			bPowerVR = 1;
	}

	if(bPowerVR)
	{
		g_pStruct->CPrint("POWERVR DETECTED: disabling shadows and fullbrites");
		g_bPowerVR = 1;
		g_bShadowCapable = 0;
	}
	else if(bPermedia2)
	{
		g_pStruct->CPrint("PERMEDIA 2 DETECTED: disabling lightmapping and shadows");
		g_bLightmapCapable = 0;
		g_bShadowCapable = 0;
	}
}

void d3d_DeleteContext(RenderContext_t *pContext)
{
	if(pContext)
{
		r_DestroyLMPages(pContext);
		dfree(pContext);
	}
}

void r_InternalTermExtra()
{
	r_TermTextureManager();

	if(g_pColorControl)
	{
		g_pColorControl->Release();
		g_pColorControl = 0;
}

	if(g_pD3DViewport)
{
		g_pD3DViewport->Release();
		g_pD3DViewport = 0;
	}

	if(g_pD3DMaterial)
	{
		g_pD3DMaterial->Release();
		g_pD3DMaterial = 0;
	}

	if(g_pD3DDevice)
	{
		g_pD3DDevice->Release();
		g_pD3DDevice = 0;
	}

	if(g_pZBuffer)
	{
		g_pZBuffer->Release();
		g_pZBuffer = 0;
	}

	if(g_pDirect3D)
	{
		g_pDirect3D->Release();
		g_pDirect3D = 0;
	}
}

void r_TermExtra()
{
	r_DrawTerm();
	d3d_NullPreFrameCallback();
	r_TermObjectModules();
}

void d3d_RenderCommand(int nArgs, char **ppArgs)
{
	if(nArgs > 0)
	{
		r_Toupper(ppArgs[0]);

		if(strcmp(ppArgs[0], "LISTDEVICES") == 0)
			d3d_ListDevices();
		else if(strcmp(ppArgs[0], "LISTTEXTUREFORMATS") == 0)
			d3d_ListTextureFormats();
		else if(strcmp(ppArgs[0], "LISTDEVICECAPS") == 0)
			d3d_ListDeviceCaps();
		else if(strcmp(ppArgs[0], "FREETEXTURES") == 0)
			d3d_FreeAllTextures();
	}
}

int d3d_GetInfoFlags()
{
	return 0;
}

int d3d_Start3D()
{
	if(g_bIn3D || !g_pD3DDevice)
		return 0;

	if(g_pD3DDevice->BeginScene() == D3D_OK)
		{
			g_bIn3D = 1;
			return 1;
		}

	return 0;
}

int d3d_End3D()
{
	if(!g_bIn3D || !g_pD3DDevice)
		return 0;

		g_bIn3D = 0;
	g_pD3DDevice->EndScene();
		return 1;
	}

DBOOL d3d_IsIn3D()
{
	return g_bIn3D;
}

void d3d_SetSoftSky(SharedTexture **ppTextures)
{
}

#ifndef D3D_SDK242
void d3d_SetDualPassLMStates() {}
void d3d_UnsetDualPassLMStates() {}
#endif

int r_PostInitializeDevice()
{
	r_DrawInit();
	d3d_NullPreFrameCallback();
	r_InitObjectModules();
	return 1;
}

RenderContext_t* d3d_CreateContext(RenderContextInit_t *pInit)
{
	RenderContext_t *pContext;

	pContext = (RenderContext_t*)dalloc_z(sizeof(RenderContext_t));
	if(!pContext)
		return 0;

	pContext->m_pMainWorld = pInit->m_pMainWorld;
	pContext->m_CurFrameCode = 0xFFFF;
#ifdef D3D_SDK242
	pContext->m_Unknown10 = 1;
#endif

	if(g_bLightmapCapable)
	{
		if(!r_CreateLMPages(pContext))
		{
			AddDebugMessage(0, "Warning: unable to create lightmap pages.  Lightmapping disabled.");
			g_bLightmapCapable = 0;
	}
	}

	return pContext;
}

// Create the DirectDraw / Direct3D objects for one enumerated device in the mode pInit asks for (d3d_Init tries the
// requested device, then every device in turn). LT1's DX6 form of the Talon device creation: DirectDrawCreate +
// IDirectDraw4, cooperative level and display mode, a flipping primary (triple buffered on request) or, windowed, a
// primary plus an offscreen render target, four cleared frames, the Z buffer in the first format the enumeration
// offers, the device, an IDirect3DViewport3 with a black background material, the caps, the default render states
// and the lightmapping mode.
int r_PreInitializeDevice(D3DDeviceNode *pDevice, RenderStructInit_t *pInit)
	{
	GUID deviceGuid;
	LPDIRECTDRAW pDD;
	DDSURFACEDESC2 ddsd;
	DDBLTFX bltFx;
	D3DVIEWPORT2 viewport;
	D3DMATERIAL material;
	D3DMATERIALHANDLE hMaterial;
#ifdef D3D_SDK242
	DWORD dwCoopFlags;
#else
	DWORD nPasses;
#endif
	DWORD i;
	HRESULT hResult;

	ShowCursor(FALSE);

	if(g_CV_RefRast)
	{
		g_pStruct->CPrint("USING DIRECT3D REFERENCE RASTERIZER (SLOOOOOOOW!)");
		deviceGuid = IID_IDirect3DRefDevice;
		g_MemoryMask = DDSCAPS_SYSTEMMEMORY;
	}
	else if(g_CV_RGBRast)
	{
		deviceGuid = IID_IDirect3DRGBDevice;
		g_MemoryMask = DDSCAPS_SYSTEMMEMORY;
	}
	else if(g_CV_MMXRast)
	{
		deviceGuid = IID_IDirect3DMMXDevice;
		g_MemoryMask = DDSCAPS_SYSTEMMEMORY;
	}
	else
	{
		deviceGuid = IID_IDirect3DHALDevice;
}

	g_pDirectDraw = 0;
	if(DirectDrawCreate(pDevice->m_pGuid, &pDD, 0) != DD_OK)
{
		AddDebugMessage(1, "DirectDrawCreate failed.");
		d3d_FreeDDraw();
		return 0;
	}

	hResult = pDD->QueryInterface(IID_IDirectDraw4, (void**)&g_pDirectDraw);
	pDD->Release();
	if(hResult != DD_OK)
	{
		AddDebugMessage(1, "Unable to get IDirectDraw4 interface.");
		d3d_FreeDDraw();
		return 0;
	}

#ifdef D3D_SDK242
	if(g_bRunWindowed)
		dwCoopFlags = DDSCL_NORMAL;
	else
		dwCoopFlags = DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN;
	if(g_pDirectDraw->SetCooperativeLevel(pInit->m_hWnd, dwCoopFlags) != DD_OK)
#else
	if(g_pDirectDraw->SetCooperativeLevel(pInit->m_hWnd,
		g_bRunWindowed ? DDSCL_NORMAL : DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN) != DD_OK)
#endif
	{
		AddDebugMessage(1, "SetCooperativeLevel failed.");
		d3d_FreeDDraw();
		return 0;
	}

	if(!g_bRunWindowed)
	{
		if(g_pDirectDraw->SetDisplayMode(pInit->m_Mode.m_Width, pInit->m_Mode.m_Height, g_BitDepth, 0, 0) != DD_OK)
		{
			AddDebugMessage(1, "SetDisplayMode failed.");
			d3d_FreeDDraw();
			return 0;
		}
	}

	if(g_pDirectDraw->QueryInterface(IID_IDirect3D3, (void**)&g_pDirect3D) != DD_OK)
	{
		AddDebugMessage(1, "QueryInterface(IID_IDirect3D3) failed.. are you running NT 4.0?");
		d3d_FreeDDraw();
		return 0;
	}

	if(g_bRunWindowed || g_bSoftware)
	{
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS;
		ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE;
		if(g_pDirectDraw->CreateSurface(&ddsd, &g_pPrimary, 0) != DD_OK)
		{
			AddDebugMessage(1, "Unable to create a primary surface.");
			d3d_FreeDDraw();
			return 0;
		}

		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.ddsCaps.dwCaps = g_MemoryMask | DDSCAPS_3DDEVICE;
		ddsd.dwBackBufferCount = 0;
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT;
		ddsd.dwWidth = pInit->m_Mode.m_Width;
		ddsd.dwHeight = pInit->m_Mode.m_Height;
		if(g_pDirectDraw->CreateSurface(&ddsd, &g_pBackBuffer, 0) != DD_OK)
		{
			AddDebugMessage(1, "Failed to make rendering surface.");
			d3d_FreeDDraw();
			return 0;
		}

		g_pOffscreen = g_pBackBuffer;
	}
	else
		{
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
		ddsd.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
		ddsd.dwBackBufferCount = g_CV_TripleBuffer ? 2 : 1;
		if(g_pDirectDraw->CreateSurface(&ddsd, &g_pBackBuffer, 0) != DD_OK)
	{
			if(ddsd.dwBackBufferCount != 2)
	{
				AddDebugMessage(1, "Unable to create a primary surface.");
		d3d_FreeDDraw();
		return 0;
	}

			AddDebugMessage(0, "Unable to use triple buffering.");
			ddsd.dwBackBufferCount = 1;
			if(g_pDirectDraw->CreateSurface(&ddsd, &g_pBackBuffer, 0) != DD_OK)
	{
				AddDebugMessage(1, "Unable to create a primary surface.");
				d3d_FreeDDraw();
				return 0;
			}
	}

		g_pOffscreen = 0;
		g_pBackBuffer->EnumAttachedSurfaces(0, d3d_EnumAttachedSurfacesCallback);
		if(!g_pOffscreen)
	{
			AddDebugMessage(1, "Couldn't get pointer to offscreen surface.");
			d3d_FreeDDraw();
			return 0;
		}
	}

	if(g_pBackBuffer->QueryInterface(IID_IDirectDrawColorControl, (void**)&g_pColorControl) < 0)
		g_pColorControl = 0;

	// Clear all the buffers.
	memset(&bltFx, 0, sizeof(bltFx));
	bltFx.dwSize = sizeof(bltFx);
	for(i=0; i < 4; i++)
	{
		g_pOffscreen->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &bltFx);
		g_pBackBuffer->Flip(0, DDFLIP_WAIT);
	}

	// The Z buffer.
	g_bWantZBufferFormat = 1;
	if(g_pDirect3D->EnumZBufferFormats(deviceGuid, d3d_EnumZBufferFormatsCallback, 0) != D3D_OK || g_bWantZBufferFormat)
	{
		AddDebugMessage(1, "Unable to find an acceptable z-buffer format.");
			d3d_FreeDDraw();
			return 0;
		}

		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
	ddsd.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
		ddsd.dwWidth = pInit->m_Mode.m_Width;
		ddsd.dwHeight = pInit->m_Mode.m_Height;
	ddsd.ddsCaps.dwCaps = g_MemoryMask | DDSCAPS_ZBUFFER;
	memcpy(&ddsd.ddpfPixelFormat, &g_ZBufferFormat, sizeof(DDPIXELFORMAT));
	if(g_pDirectDraw->CreateSurface(&ddsd, &g_pZBuffer, 0) != DD_OK)
		{
			AddDebugMessage(1, "Failed to make z-buffer.");
			d3d_FreeDDraw();
			return 0;
		}

	g_pOffscreen->AddAttachedSurface(g_pZBuffer);

	// The device and its viewport.
	if(g_pDirect3D->CreateDevice(deviceGuid, g_pOffscreen, &g_pD3DDevice, 0) != D3D_OK)
	{
		AddDebugMessage(1, "Failed to create device.");
		d3d_FreeDDraw();
		return 0;
	}

	if(g_pDirect3D->CreateViewport(&g_pD3DViewport, 0) != D3D_OK)
	{
		AddDebugMessage(1, "Unable to create Direct3D viewport.");
		d3d_FreeDDraw();
		return 0;
	}

	if(g_pD3DDevice->AddViewport(g_pD3DViewport) != D3D_OK)
	{
		AddDebugMessage(1, "IDirect3DDevice2::AddViewport failed.");
		d3d_FreeDDraw();
		return 0;
	}

	memset(&viewport, 0, sizeof(viewport));
	viewport.dwSize = sizeof(viewport);
	viewport.dwX = 0;
	viewport.dwY = 0;
	viewport.dwWidth = pInit->m_Mode.m_Width;
	viewport.dwHeight = pInit->m_Mode.m_Height;
	viewport.dvClipX = -1.0f;
	viewport.dvClipY = 1.0f;
	viewport.dvClipWidth = 2.0f;
	viewport.dvClipHeight = 2.0f;
	viewport.dvMinZ = 0.0f;
	viewport.dvMaxZ = 1.0f;
	g_pD3DViewport->SetViewport2(&viewport);

	if(g_pD3DDevice->SetCurrentViewport(g_pD3DViewport) != D3D_OK)
	{
		AddDebugMessage(1, "IDirect3DDevice2::SetCurrentViewport failed.");
		d3d_FreeDDraw();
		return 0;
	}

	// The background material (black).
	if(g_pDirect3D->CreateMaterial(&g_pD3DMaterial, 0) != D3D_OK)
	{
		AddDebugMessage(1, "IDirect3D2::CreateMaterial failed.");
		d3d_FreeDDraw();
		return 0;
	}

	memset(&material, 0, sizeof(material));
	material.dwSize = sizeof(material);
	material.diffuse.r = material.diffuse.g = material.diffuse.b = 0.0f;
	material.ambient.r = material.ambient.g = material.ambient.b = 0.0f;
	g_pD3DMaterial->SetMaterial(&material);

	if(g_pD3DMaterial->GetHandle(g_pD3DDevice, &hMaterial) != D3D_OK)
	{
		AddDebugMessage(1, "IDirect3DMaterial::GetHandle failed.");
		d3d_FreeDDraw();
		return 0;
	}

	g_pD3DViewport->SetBackground(hMaterial);

	d3d_GetDeviceCaps(g_pD3DDevice, &g_DeviceCaps);
	r_SetDefaultStates();

	// What the blending caps allow.
	g_bZBufferHSR = !(g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_ZBUFFERLESSHSR);

	if(g_bZBufferHSR && (g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_SRCALPHA))
		g_bGouraudFullbriteCapable = 1;
	else
		g_bGouraudFullbriteCapable = 0;

	if((g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_ZERO) && (g_DeviceCaps.m_TriCaps.dwDestBlendCaps & D3DPBLENDCAPS_SRCCOLOR))
		g_bLightmapCapable = 1;
	else
		g_bLightmapCapable = 0;

	if((g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_ONE) && (g_DeviceCaps.m_TriCaps.dwDestBlendCaps & D3DPBLENDCAPS_ONE))
		g_bLightAddPolyCapable = 1;
	else
		g_bLightAddPolyCapable = 0;

	// Lightmapping mode.
	g_LightmapTextureStage = 0;
	g_NormalTextureStage = 0;
	g_bSinglePassLM = g_CV_Force1Pass;
	if(g_bSinglePassLM)
	{
#ifdef D3D_SDK242
		// LithTech SDK 24.2a: no validation of the two-stage set-up yet.
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTFN_LINEAR);
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTFP_POINT);
		g_LightmapTextureStage = 1;
			AddDebugMessage(0, "Using 1 pass lightmapping!");
#else
		r_SetSinglePassLMStates();
		if(g_pD3DDevice->ValidateDevice(&nPasses) == D3D_OK && g_DeviceCaps.m_Desc.wMaxSimultaneousTextures > 1)
		{
			g_pD3DDevice->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTFN_LINEAR);
			g_pD3DDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
			g_pD3DDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTFP_POINT);
			g_LightmapTextureStage = 1;
			AddDebugMessage(0, "Using 1 pass lightmapping!");
		}
		else
		{
			g_bSinglePassLM = 0;
			AddDebugMessage(0, "Force1Pass doesn't work on this card.  Using 2 pass lightmapping.");
		}
#endif
	}
	else
	{
		AddDebugMessage(0, "Using 2 pass lightmapping.");
	}

	d3d_CheckSpecialCards();

	if(!r_InitTextureManager())
	{
		d3d_FreeDDraw();
		return 0;
	}

	return 1;
}
