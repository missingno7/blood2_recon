// Blood II reconstruction -- LT1 Direct3D renderer: device unit, complete (d3d.ren 2.1 0x1c6e0-0x1decb, LithTech SDK
// 24.2a 0x1b1f0-0x1c991): the caps reader d3d_GetDeviceCaps (static, -Qip register entry), the device creation
// d3d_InitDevice, the RenderStruct slots CreateContext, DeleteContext, RenderCommand, GetInfoFlags, Start3D, End3D,
// IsIn3D, SetSoftSky; the device release and frame set-up called by common_init; the device helpers
// EnumAttachedSurfacesCallback, SetDefaultRenderStates, EnumZBufferFormatsCallback, IsConsoleVarString and
// CheckSpecialCards.
// OURS: written from the binary; the unit's shape and most names are those of the Talon/Jupiter sys/d3d/d3d_init.cpp
// (AVP2-Reconstructed is its LT2.2 form: SIBLING_SOURCE_GUIDED); d3d_InitDevice follows the AVP2-Reconstructed device
// creation (FUN_1001acc0) closely enough that its DirectDraw/Direct3D call lines coincide, hence this seeded unit
// (renderer_avp2, stored as copy ranges). LT1 differences measured: DirectDrawCreate + IDirectDraw4 / IDirect3D3,
// Direct3D3 device objects (an IDirect3DViewport3 with a black background material, the back buffer's colour control;
// six COM objects released by d3d_FreeDevice), the caps kept in one global struct, the four LT1 console commands of
// RenderCommand, no DDERR_SURFACELOST recovery in End3D, DBOOL (char) IsIn3D. Compiled -O2 -Qip (inline strcmp).
// Version deltas measured on the SDK 24.2a oracle (D3D_SDK242): its RenderContext is 0x434 bytes with a member at
// +0x10 that CreateContext sets to 1, SetDefaultRenderStates has no D3DTSS_TEXCOORDINDEX stage set-up, InitDevice
// computes the cooperative level in a local and sets the one-pass lightmap stage without validating it
// (docs/seed_pass/renderer_phase3.md).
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

// The DirectDraw / Direct3D objects of the device, created by d3d_InitDevice and released in this order by
// d3d_FreeDevice (names ours; the Talon release order with LT1's colour control, viewport and material). The colour
// control is the back buffer's IDirectDrawColorControl (QueryInterface with IID_IDirectDrawColorControl; NULL if the
// driver has none); the viewport is the one Clear uses (IDirect3DViewport3::Clear); the material is the viewport's
// black background.
extern LPDIRECTDRAWCOLORCONTROL	g_pColorControl;	// 0x10052af4
extern LPDIRECT3DVIEWPORT3	g_pD3DViewport;	// 0x10053228
extern LPDIRECT3DMATERIAL3	g_pD3DMaterial;	// 0x1005322c
extern LPDIRECTDRAWSURFACE4	g_pZBuffer;		// 0x10052af8
extern LPDIRECT3D3			g_pDirect3D;	// 0x10053230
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
void	d3d_FreeDDraw();					// common_init
int		d3d_InitTextures();					// 0x100225c0 (d3d_texture)
void	d3d_SetLightmapStageStates();		// 0x1003e0a0 (ours: the one-pass lightmapping texture stage set-up)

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

// The renderer console variables the device creation reads (linked by common_stuff's table).
extern int			g_CV_MMXRast;			// 0x10052be0 "MMXRast"
extern int			g_CV_RefRast;			// 0x10052be4 "RefRast"
extern int			g_CV_RGBRast;			// 0x10052be8 "RGBRast"
extern int			g_CV_Force1Pass;		// 0x10052bf4 "Force1Pass"
extern int			g_CV_TripleBuffer;		// 0x10052bfc "TripleBuffer"
extern int			g_TextureMemory;		// 0x10052c8c (common_init: DDSCAPS_VIDEOMEMORY; system memory for the
											// software rasterizers)
extern int			g_TexturePageSize;		// 0x10052c94 (common_init; the bit depth SetDisplayMode is given)
extern int			g_bFogDisabled;			// 0x10052c7c (common_stuff; also selects the windowed surface set-up)

// What d3d_GetDeviceCaps reads from the device (0x100530a4-0x1005320b; names and field meanings ours, from the
// D3DDEVICEDESC / D3DPRIMCAPS bits tested).
struct D3DDeviceCaps
	{
	int				m_bSrcBlendSrcColor;	// +0x00 dpcTriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_SRCCOLOR
	int				m_bDestBlendSrcAlpha;	// +0x04 dpcTriCaps.dwDestBlendCaps & D3DPBLENDCAPS_SRCALPHA
	int				m_bTexBlendAdd;			// +0x08 dpcTriCaps.dwTextureBlendCaps & D3DPTBLENDCAPS_ADD
	int				m_bTexBlendModulate;	// +0x0c dpcTriCaps.dwTextureBlendCaps & D3DPTBLENDCAPS_MODULATE
	int				m_bDither;				// +0x10 dpcTriCaps.dwRasterCaps & D3DPRASTERCAPS_DITHER
	int				m_bDrawPrimTLVertex;	// +0x14 dwDevCaps & D3DDEVCAPS_DRAWPRIMTLVERTEX
	int				m_bTexVideoMemory;		// +0x18 dwDevCaps & D3DDEVCAPS_TEXTUREVIDEOMEMORY
	int				m_bTexSystemMemory;		// +0x1c dwDevCaps & D3DDEVCAPS_TEXTURESYSTEMMEMORY
	int				m_bTexNonLocalVidMem;	// +0x20 dwDevCaps & D3DDEVCAPS_TEXTURENONLOCALVIDMEM
	int				m_ZBufferBitDepth;		// +0x24 (-1: none of 8/16/24/32)
	int				m_RenderBitDepth;		// +0x28
	DWORD			m_TextureMemory;		// +0x2c GetAvailableVidMem(DDSCAPS_TEXTURE) total
	DWORD			m_VideoMemory;			// +0x30 GetAvailableVidMem(DDSCAPS_VIDEOMEMORY) total
	D3DDEVICEDESC	m_Desc;					// +0x34
	D3DPRIMCAPS		m_TriCaps;				// +0x130
};
extern D3DDeviceCaps	g_DeviceCaps;		// 0x100530a4

// Set by d3d_InitDevice from the device caps (names ours).
extern int			g_bZBufferHSR;			// 0x10053214 (the card is not D3DPRASTERCAPS_ZBUFFERLESSHSR)
extern int			g_bAlphaBlend;			// 0x10053220 (... and blends with SRCALPHA)
extern int			g_bAdditiveBlend;		// 0x10053218 (ONE / ONE blending)
extern int			g_bOnePassLightmapping;	// 0x1005321c ("Force1Pass", cleared when the device can't do it)
extern int			g_NormalTextureStage;	// 0x1005307c
extern int			g_LightmapTextureStage;	// 0x10053078 (1 when lightmaps go to the second stage)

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

// Create the DirectDraw / Direct3D objects for one enumerated device in the mode pInit asks for (d3d_Init tries the
// requested device, then every device in turn). LT1's DX6 form of the Talon device creation: DirectDrawCreate +
// IDirectDraw4, cooperative level and display mode, a flipping primary (triple buffered on request) or, windowed, a
// primary plus an offscreen render target, four cleared frames, the Z buffer in the first format the enumeration
// offers, the device, an IDirect3DViewport3 with a black background material, the caps, the default render states
// and the lightmapping mode.
int d3d_InitDevice(D3DDeviceNode *pDevice, RenderStructInit *pInit)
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
		g_TextureMemory = DDSCAPS_SYSTEMMEMORY;
	}
	else if(g_CV_RGBRast)
	{
		deviceGuid = IID_IDirect3DRGBDevice;
		g_TextureMemory = DDSCAPS_SYSTEMMEMORY;
	}
	else if(g_CV_MMXRast)
	{
		deviceGuid = IID_IDirect3DMMXDevice;
		g_TextureMemory = DDSCAPS_SYSTEMMEMORY;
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
		if(g_pDirectDraw->SetDisplayMode(pInit->m_Mode.m_Width, pInit->m_Mode.m_Height, g_TexturePageSize, 0, 0) != DD_OK)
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

	if(g_bRunWindowed || g_bFogDisabled)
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
		ddsd.ddsCaps.dwCaps = g_TextureMemory | DDSCAPS_3DDEVICE;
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
	ddsd.ddsCaps.dwCaps = g_TextureMemory | DDSCAPS_ZBUFFER;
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
	d3d_SetDefaultRenderStates();

	// What the blending caps allow.
	g_bZBufferHSR = !(g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_ZBUFFERLESSHSR);

	if(g_bZBufferHSR && (g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_SRCALPHA))
		g_bAlphaBlend = 1;
	else
		g_bAlphaBlend = 0;

	if((g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_ZERO) && (g_DeviceCaps.m_TriCaps.dwDestBlendCaps & D3DPBLENDCAPS_SRCCOLOR))
		g_bLightmapping = 1;
	else
		g_bLightmapping = 0;

	if((g_DeviceCaps.m_TriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_ONE) && (g_DeviceCaps.m_TriCaps.dwDestBlendCaps & D3DPBLENDCAPS_ONE))
		g_bAdditiveBlend = 1;
	else
		g_bAdditiveBlend = 0;

	// Lightmapping mode.
	g_LightmapTextureStage = 0;
	g_NormalTextureStage = 0;
	g_bOnePassLightmapping = g_CV_Force1Pass;
	if(g_bOnePassLightmapping)
	{
#ifdef D3D_SDK242
		// LithTech SDK 24.2a: no validation of the two-stage set-up yet.
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MINFILTER, D3DTFN_LINEAR);
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
		g_pD3DDevice->SetTextureStageState(1, D3DTSS_MIPFILTER, D3DTFP_POINT);
		g_LightmapTextureStage = 1;
			AddDebugMessage(0, "Using 1 pass lightmapping!");
#else
		d3d_SetLightmapStageStates();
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
			g_bOnePassLightmapping = 0;
			AddDebugMessage(0, "Force1Pass doesn't work on this card.  Using 2 pass lightmapping.");
		}
#endif
	}
	else
	{
		AddDebugMessage(0, "Using 2 pass lightmapping.");
	}

	d3d_CheckSpecialCards();

	if(!d3d_InitTextures())
	{
		d3d_FreeDDraw();
		return 0;
	}

	return 1;
}
