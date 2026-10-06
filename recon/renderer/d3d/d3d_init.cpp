// Blood II reconstruction -- LT1 Direct3D renderer: device unit (RenderStruct slots CreateContext, DeleteContext,
// RenderCommand, GetInfoFlags, Start3D, End3D, IsIn3D, SetSoftSky; the device release and frame set-up called by
// common_init; the device helpers EnumAttachedSurfacesCallback, SetDefaultRenderStates, EnumZBufferFormatsCallback,
// IsConsoleVarString and CheckSpecialCards). d3d.ren 2.1 0x1c9c0-0x1ce7f and 0x1cea0-0x1d208 (part of the unit
// 0x1c6e0-0x1dec0; 0x1c6e0-0x1c9bf and the device creation 0x1d210 are not reconstructed yet).
// OURS: written from the binary; the unit's shape and most names are those of the Talon/Jupiter sys/d3d/d3d_init.cpp
// (AVP2-Reconstructed is its LT2.2 form: SIBLING_SOURCE_GUIDED). LT1 differences measured: Direct3D3 device objects
// (six COM objects released by d3d_FreeDevice), the four LT1 console commands of RenderCommand, no DDERR_SURFACELOST
// recovery in End3D, DBOOL (char) IsIn3D. Compiled -O2 -Qip (inline strcmp). Version delta measured on the SDK 24.2a
// oracle (D3D_SDK242): its RenderContext is 0x434 bytes with a member at +0x10 that CreateContext sets to 1, and
// SetDefaultRenderStates has no D3DTSS_TEXCOORDINDEX stage set-up.
#include "r_slots.h"

// The renderer context (CreateContext dalloc_z's 0x430 bytes; docs/seed_pass/renderer.md A06: the world at +8, the
// frame code word 0xffff at +0xc; the rest is not typed yet).
struct RenderContextInit
{
	void		*m_pMainWorld;
};

struct RenderContext
{
	uint32		m_Unknown00[2];
	void		*m_pMainWorld;			// +0x08
	WORD		m_CurFrameCode;			// +0x0c
#ifdef D3D_SDK242
	int			m_Unknown10;			// LithTech SDK 24.2a only: set to 1 by CreateContext (0x434-byte context)
	BYTE		m_Unknown14[0x434 - 0x14];
#else
	BYTE		m_Unknown0e[0x430 - 0x0e];
#endif
};

// The DirectDraw / Direct3D objects of the device (released in this order by d3d_FreeDevice: the Talon order clipper,
// device, Z buffer, Direct3D with LT1's viewport and material after the clipper; names ours: the viewport is the one
// Clear uses, IDirect3DViewport3::Clear).
extern LPDIRECTDRAWCLIPPER	g_pClipper;		// 0x10052af4
extern LPDIRECT3DVIEWPORT3	g_pD3DViewport;	// 0x10053228
extern IUnknown		*g_pD3DMaterial;		// 0x1005322c
extern IUnknown		*g_pZBuffer;			// 0x10052af8
extern IUnknown		*g_pDirect3D;			// 0x10053230
extern int			g_bLightmapping;		// 0x10053224
extern int			g_bShadows;				// 0x10053210 (ours: cleared for the PowerVR / Permedia 2 cards)
extern int			g_bNoFullbrites;		// 0x1005320c (ours: set for the PowerVR)
extern int			g_bZBufferEnable;		// 0x10053234 (ours: the ZENABLE value of the device)
extern DWORD		g_MipMapBias;			// 0x10052b70 (ours: the MIPMAPLODBIAS value)
extern int			g_bWantZBufferFormat;	// 0x100530a0 (ours)
extern DDPIXELFORMAT	g_ZBufferFormat;	// 0x10053080
void	d3d_SetTextureStates2D();			// 0x10016750 (d3d_optimizedsurface.cpp)

void	d3d_TermTextures();					// 0x100218e0 (d3d_texture)
void	d3d_ListTextureFormats();			// 0x10021f20 (d3d_texture: LISTTEXTUREFORMATS)
void	d3d_FreeAllTextures();				// 0x10021a50 (d3d_texture: FREETEXTURES)
void	d3d_ListDeviceCaps();				// 0x1001c2d0 (this unit: LISTDEVICECAPS)
void	d3d_ListDevices();					// common_init: LISTDEVICES
void	d3d_TermPolyDrawPools();			// 0x1001a350
void	d3d_InitPolyDrawPools();			// 0x1001a3c0
void	d3d_NullPreFrameCallback();			// 0x1001d170: an empty function (folded with d3d_SetSoftSky)
void	d3d_TermObjectModules();			// 0x10029d40
void	d3d_InitObjectModules();			// 0x10029e30
int		d3d_PageInLightmaps(RenderContext *pContext);	// 0x10036c30
void	d3d_FreeLightmapPages(RenderContext *pContext);	// 0x10037670
void	d3d_StrUpper(char *pStr);			// common_stuff

HRESULT WINAPI d3d_EnumAttachedSurfacesCallback(LPDIRECTDRAWSURFACE4 pSurface, LPDDSURFACEDESC2 pDesc, LPVOID pUser)
{
	g_pOffscreen = pSurface;
	return DDENUMRET_CANCEL;
}

// (ours: the device is re-read for every call, as in the binary)
#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)
#define SETTSS(stage, state, value)		g_pD3DDevice->SetTextureStageState(stage, state, value)

void d3d_SetDefaultRenderStates()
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
	SETRS(D3DRENDERSTATE_MIPMAPLODBIAS, g_MipMapBias);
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

int d3d_IsConsoleVarString(char *pVarName, char *pValue)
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

	g_bShadows = 1;
	g_bNoFullbrites = 0;
	memset(&ident, 0, sizeof(ident));
	if(g_pDirectDraw->GetDeviceIdentifier(&ident, 0) != DD_OK)
		return;

	bPowerVR = bPermedia2 = 0;
	if(d3d_IsConsoleVarString("ForceMode", "PowerVR"))
		bPowerVR = 1;
	else if(d3d_IsConsoleVarString("ForceMode", "Permedia2"))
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
		g_bNoFullbrites = 1;
		g_bShadows = 0;
	}
	else if(bPermedia2)
	{
		g_pStruct->CPrint("PERMEDIA 2 DETECTED: disabling lightmapping and shadows");
		g_bLightmapping = 0;
		g_bShadows = 0;
	}
}

void d3d_DeleteContext(RenderContext *pContext)
{
	if(pContext)
	{
		d3d_FreeLightmapPages(pContext);
		dfree(pContext);
	}
}

void d3d_FreeDevice()
{
	d3d_TermTextures();

	if(g_pClipper)
	{
		g_pClipper->Release();
		g_pClipper = 0;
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

void d3d_TermDevice()
{
	d3d_TermPolyDrawPools();
	d3d_NullPreFrameCallback();
	d3d_TermObjectModules();
}

void d3d_RenderCommand(int nArgs, char **ppArgs)
{
	if(nArgs > 0)
	{
		d3d_StrUpper(ppArgs[0]);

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

int d3d_InitFrameStuff()
{
	d3d_InitPolyDrawPools();
	d3d_NullPreFrameCallback();
	d3d_InitObjectModules();
	return 1;
}

RenderContext* d3d_CreateContext(RenderContextInit *pInit)
{
	RenderContext *pContext;

	pContext = (RenderContext*)dalloc_z(sizeof(RenderContext));
	if(!pContext)
		return 0;

	pContext->m_pMainWorld = pInit->m_pMainWorld;
	pContext->m_CurFrameCode = 0xFFFF;
#ifdef D3D_SDK242
	pContext->m_Unknown10 = 1;
#endif

	if(g_bLightmapping)
	{
		if(!d3d_PageInLightmaps(pContext))
		{
			AddDebugMessage(0, "Warning: unable to create lightmap pages.  Lightmapping disabled.");
			g_bLightmapping = 0;
		}
	}

	return pContext;
}
