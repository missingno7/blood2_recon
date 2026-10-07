// clientde_impl_sys.cpp -- the system-dependent (Win32) part of the ClientDE implementation (partial LT1 surface interface),
// Blood II 2.1 Client.exe.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, lineage-mining pass; NOT original source.
// Original file name: UNKNOWN; "clientde_impl_sys.cpp" (atlas TU label) sorts between clientde_impl.cpp
//   and ClientMgr.cpp as Blood II's alphabetical link order requires (Jupiter/AVP2: winclientde_impl.cpp,
//   which would sort elsewhere). Client.exe ~0xafa0..0xdab0.
// Seeds: AVP2-Reconstructed src/client/sys/win/winclientde_impl.cpp (cis_Init: same slot order, same
//   surface bank / mask lookup setup); Jupiter runtime/client/src/sys/win/winclientde_impl.cpp.
// Back-evolution: ClientDE (released client_de.h) instead of ILTClient; no CreateSurfaceFromString /
//   GetSurfaceAlpha slots; CisSurface is 0x28 bytes (no m_Alpha; sb_Init size); LT1 builds a 32-entry
//   5-bit -> 8-bit colour table first (no seed has it; binary-derived); text manager init via tmgr_Init.
// Ours: comments, the names g_ColorScale5To8 and tmgr_Init's argument type.

#include "bdefs.h"
#include "struct_bank.h"
#include "cpp_client_de.h"
#include "dsys_interface.h"
#include "bindmgr.h"

#define SURFFLAG_SCREEN		1		// (A) name; value verified (g_ScreenSurface.m_Flags = 1)

class CisSurface					// (A) name/layout (AVP2 interface_helpers.h) without m_Alpha: 0x28 bytes
{
public:
	void			*m_pNext, *m_pPrev;		// 0x00 (A: CGLLNode)
	DBYTE			*m_pBackupBuffer;		// 0x08
	void			*m_hBuffer;				// 0x0c
	DDWORD			m_Width, m_Height;		// 0x10, 0x14
	long			m_Pitch;				// 0x18
	DDWORD			m_Flags;				// 0x1c [cis_Init]
	DDWORD			m_OptimizedTransparentColor;	// 0x20
	void			*m_pUserData;			// 0x24
};

DDWORD		g_ColorScale5To8[32];			// Client.exe 0x8f700 (name ours)
StructBank	g_SurfaceBank;					// Client.exe 0x8f790 (A) name
CisSurface	g_ScreenSurface;				// Client.exe 0x8f7b0 (A) name (m_Flags at 0x8f7cc)
DBYTE		g_MaskLookup[257];				// Client.exe 0x8f7d8 (A) name; size from the memset

void	tmgr_Init(ClientDE *pClientDE);		// Client.exe 0x670d0 (A) name (text manager)

// The engine's renderer interface (layout: docs/seed_pass/renderer.md; only the members used here).
struct RenderStruct
{
	BYTE			m_Unk_00[0x3c];
	BOOL			m_bInitted;									// +0x3c (renderer.md: is_init)
	BYTE			m_Unk_40[0xc0 - 0x40];
	void			(*UnoptimizeSurface)(void *hBuffer);		// +0xc0 (renderer.md: DeoptimizeSurface slot)
};

#define SURFFLAG_OPTIMIZED	2		// (A) name; value verified (cis_UnoptimizeSurface)

typedef DDWORD (*DrawFn)(WORD *pDest, WORD *pSrc, DDWORD destPitch, DDWORD srcPitch, DRect *pDestRect, DRect *pSrcRect);	// (A) name ours
typedef void (*WarpDrawFn)();		// cis_DrawWarp (Client.exe 0x30770); signature not needed here

RenderStruct	*g_pCisRenderStruct;		// Client.exe 0x8f8f0 (A) name

CisSurface*	cis_InternalCreateSurface(DDWORD width, DDWORD height);		// Client.exe 0xb080 (A) name
DRESULT	cis_DoDrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, DrawFn fn);	// Client.exe 0xc190 (A,S)
DDWORD	cis_OpaqueDraw(WORD *pDest, WORD *pSrc, DDWORD destPitch, DDWORD srcPitch, DRect *pDestRect, DRect *pSrcRect);	// Client.exe 0xc480 (A) name
DRESULT	cis_InternalWarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, WarpDrawFn fn);	// Client.exe 0xcf80 (A,J) name
void	cis_DrawWarp();												// Client.exe 0x30770 (S) name

// Slot functions (types of the released client_de.h ClientDE members).
HDECOLOR	cis_CreateColor(float r, float g, float b, DBOOL bTransparent);
void	cis_DeleteColor(HDECOLOR hColor);
HDECOLOR	cis_SetupColor1(float r, float g, float b, DBOOL bTransparent);
HDECOLOR	cis_SetupColor2(float r, float g, float b, DBOOL bTransparent);
DRESULT	cis_GetBorderSize(HSURFACE hSurface, HDECOLOR hColor, DRect *pRect);
DRESULT	cis_OptimizeSurface(HSURFACE hSurface, HDECOLOR hTransparentColor);
DRESULT	cis_UnoptimizeSurface(HSURFACE hSurface);
HSURFACE	cis_GetScreenSurface();
HSURFACE	cis_CreateSurfaceFromBitmap(char *pBitmapName);
HSURFACE	cis_CreateSurface(DDWORD width, DDWORD height);
DRESULT	cis_DeleteSurface(HSURFACE hSurface);
void*	cis_GetSurfaceUserData(HSURFACE hSurface);
void	cis_SetSurfaceUserData(HSURFACE hSurface, void *pUserData);
DRESULT	cis_GetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR *color);
DRESULT	cis_SetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR color);
void	cis_GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight);
DBOOL	cis_DrawBitmapToSurface(HSURFACE hDest, char *pSourceBitmapName, DRect *pSrcRect, int destX, int destY);
DRESULT	cis_DrawSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, HDECOLOR hTransColor, HDECOLOR hFillColor);
DRESULT	cis_DrawSurfaceMasked(HSURFACE hDest, HSURFACE hSrc, HSURFACE hMask, DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
DRESULT	cis_DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY);
DRESULT	cis_DrawSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
DRESULT	cis_ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect);
DRESULT	cis_ScaleSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, HDECOLOR hColor);
DRESULT	cis_ScaleSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, HDECOLOR hTransColor, HDECOLOR hFillColor);
DRESULT	cis_WarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords);
DRESULT	cis_WarpSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, HDECOLOR hColor);
DRESULT	cis_WarpSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, HDECOLOR hTransColor, HDECOLOR hFillColor);
DRESULT	cis_TransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DFloatPt *pOrigin, int destX, int destY, float angle, float scaleX, float scaleY);
DRESULT	cis_TransformSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DFloatPt *pOrigin, int destX, int destY, float angle, float scaleX, float scaleY, HDECOLOR hColor);
DRESULT	cis_FillRect(HSURFACE hDest, DRect *pRect, HDECOLOR hColor);
DRESULT	cis_GetEngineHook(char *pName, void **pData);


void cis_Init(ClientDE *pClientDE)
{
	DDWORD i;

	for(i=0; i < 32; i++)
		g_ColorScale5To8[i] = (DDWORD)(((float)i * 255.0f) / 31.0f);

	// Init the interface pointers.
	pClientDE->CreateColor = cis_CreateColor;
	pClientDE->DeleteColor = cis_DeleteColor;
	pClientDE->SetupColor1 = cis_SetupColor1;
	pClientDE->SetupColor2 = cis_SetupColor2;
	pClientDE->GetBorderSize = cis_GetBorderSize;
	pClientDE->OptimizeSurface = cis_OptimizeSurface;
	pClientDE->UnoptimizeSurface = cis_UnoptimizeSurface;
	pClientDE->GetScreenSurface = cis_GetScreenSurface;
	pClientDE->CreateSurfaceFromBitmap = cis_CreateSurfaceFromBitmap;
	pClientDE->CreateSurface = cis_CreateSurface;
	pClientDE->DeleteSurface = cis_DeleteSurface;
	pClientDE->GetSurfaceUserData = cis_GetSurfaceUserData;
	pClientDE->SetSurfaceUserData = cis_SetSurfaceUserData;
	pClientDE->GetPixel = cis_GetPixel;
	pClientDE->SetPixel = cis_SetPixel;
	pClientDE->GetSurfaceDims = cis_GetSurfaceDims;
	pClientDE->DrawBitmapToSurface = cis_DrawBitmapToSurface;
	pClientDE->DrawSurfaceSolidColor = cis_DrawSurfaceSolidColor;
	pClientDE->DrawSurfaceMasked = cis_DrawSurfaceMasked;
	pClientDE->DrawSurfaceToSurface = cis_DrawSurfaceToSurface;
	pClientDE->DrawSurfaceToSurfaceTransparent = cis_DrawSurfaceToSurfaceTransparent;
	pClientDE->ScaleSurfaceToSurface = cis_ScaleSurfaceToSurface;
	pClientDE->ScaleSurfaceToSurfaceTransparent = cis_ScaleSurfaceToSurfaceTransparent;
	pClientDE->ScaleSurfaceToSurfaceSolidColor = cis_ScaleSurfaceToSurfaceSolidColor;
	pClientDE->WarpSurfaceToSurface = cis_WarpSurfaceToSurface;
	pClientDE->WarpSurfaceToSurfaceTransparent = cis_WarpSurfaceToSurfaceTransparent;
	pClientDE->WarpSurfaceToSurfaceSolidColor = cis_WarpSurfaceToSurfaceSolidColor;
	pClientDE->TransformSurfaceToSurface = cis_TransformSurfaceToSurface;
	pClientDE->TransformSurfaceToSurfaceTransparent = cis_TransformSurfaceToSurfaceTransparent;
	pClientDE->FillRect = cis_FillRect;
	pClientDE->GetEngineHook = cis_GetEngineHook;

	// Init the screen surface.
	g_ScreenSurface.m_Flags = SURFFLAG_SCREEN;

	// Init the allocators..
	sb_Init(&g_SurfaceBank, sizeof(CisSurface), 10);

	// Init the mask lookup.
	memset(g_MaskLookup, 0, sizeof(g_MaskLookup));
	for(i=0; i < 8; i++)
		g_MaskLookup[1 << i] = (1 << i) - 1;

	// Init the text manager..
	tmgr_Init(pClientDE);
}


// 0xb9b0..: interface functions (Blood II order: the colour functions follow cis_Init).

HDECOLOR cis_CreateColor(float r, float g, float b, DBOOL bTransparent)
{
	HDECOLOR color;

	color = SETRGB_F(r,g,b);
	if(bTransparent)
		color |= COLOR_TRANSPARENCY_MASK;

	return color;
		}

HDECOLOR cis_SetupColor1(float r, float g, float b, DBOOL bTransparent)
{
	return cis_CreateColor(r, g, b, bTransparent);
}

HDECOLOR cis_SetupColor2(float r, float g, float b, DBOOL bTransparent)
{
	return cis_CreateColor(r, g, b, bTransparent);
}


// 0xba40 GetBorderSize .. 0xbd20 OptimizeSurface -- not reconstructed yet.


DRESULT cis_UnoptimizeSurface(HSURFACE hSurface)
{
	CisSurface *pSurface;

	if(!hSurface)
		RETURN_ERROR(1, OptimizeSurface, DE_INVALIDPARAMS);

	pSurface = (CisSurface*)hSurface;
	if(!(pSurface->m_Flags & SURFFLAG_OPTIMIZED))
		return LT_OK;

	pSurface->m_Flags &= ~SURFFLAG_OPTIMIZED;
	if(g_pCisRenderStruct->m_bInitted)
	{
		g_pCisRenderStruct->UnoptimizeSurface(pSurface->m_hBuffer);
		return LT_OK;
	}
	else
	{
		return LT_OK;
	}
}

HSURFACE cis_GetScreenSurface()
{
	if(!g_pCisRenderStruct)
		return DNULL;

	return (HSURFACE)&g_ScreenSurface;
}


// 0xbe80 CreateSurfaceFromBitmap, 0xbeb0 -- not reconstructed yet.


HSURFACE cis_CreateSurface(DDWORD width, DDWORD height)
{
	return (HSURFACE)cis_InternalCreateSurface(width, height);
}

void* cis_GetSurfaceUserData(HSURFACE hSurf)
{
	if(hSurf)
	{
		return ((CisSurface*)hSurf)->m_pUserData;
	}
	else
	{
		return DNULL;
	}
}

void cis_SetSurfaceUserData(HSURFACE hSurf, void *pUserData)
{
	if(hSurf)
	{
		((CisSurface*)hSurf)->m_pUserData = pUserData;
	}
}

void cis_GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight)
{
	CisSurface *pSurface = (CisSurface*)hSurf;

	if(pSurface)
	{
		if(pWidth)
			*pWidth = pSurface->m_Width;

		if(pHeight)
			*pHeight = pSurface->m_Height;
	}
	else
	{
		*pWidth = *pHeight = 0;
	}
}


// 0xbf90 DrawBitmapToSurface .. 0xc680 MaskedDraw -- not reconstructed yet.


DRESULT cis_DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, DrawSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_DoDrawSurfaceToSurface(hDest, hSrc, pSrcRect, destX, destY, cis_OpaqueDraw);
}


// Transparent scale/blit bodies remain unreconstructed; three non-transparent entrypoints follow below.


DRESULT cis_WarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, WarpSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	return cis_InternalWarpSurfaceToSurface(hDest, hSrc, pCoords, nCoords, cis_DrawWarp);
}

// Source-absent LT1 scale/transform entrypoints, AVP2 source ancestry with released LT1 types.
DRESULT cis_InternalScaleSurfaceToSurface(HSURFACE,HSURFACE,DRect*,DRect*,int,HDECOLOR,HDECOLOR);
DRESULT cis_InternalTransformSurfaceToSurface(HSURFACE,HSURFACE,DFloatPt*,int,int,float,float,float,int,HDECOLOR);


DRESULT cis_ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(4, ScaleSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_InternalScaleSurfaceToSurface(hDest, hSrc, pDestRect, pSrcRect, 1, DNULL, DNULL);
}


DRESULT cis_ScaleSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect, HDECOLOR hTransColor, HDECOLOR hFillColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, ScaleSurfaceToSurfaceSolidColor, LT_NOTINITIALIZED);

	return cis_InternalScaleSurfaceToSurface(hDest, hSrc, pDestRect, pSrcRect, 2, hTransColor, hFillColor);
}


DRESULT cis_TransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, TransformSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_InternalTransformSurfaceToSurface(hDest, hSrc, pRotOrigin, destX, destY,
		angle, scaleX, scaleY, DFALSE, 0);
}

// OURS resource-only view; +0x124 is independently corroborated by strictly matched
// dsi_InitClientShellDE and ci_FormatString in canonical clientmgr_lt1.h. No other layout asserted.
class CClientMgr { public: BYTE m_Opaque[0x124]; CBindModuleType *m_hClientResourceModule; };
int bm_GetInstanceHandle(CBindModuleType*,void**);

DRESULT cis_GetEngineHook(char *pName,void **pData)
{
 if(stricmp(pName,"hwnd")==0) {
  *pData=g_ClientGlob.m_hMainWnd;
  return LT_OK;
 } else if(stricmp(pName,"cres_hinstance")==0) {
  return bm_GetInstanceHandle(g_ClientGlob.m_pClientMgr->m_hClientResourceModule,pData);
 }
 return LT_ERROR;
}

void cis_DeleteSurfaces();
void tmgr_Term();

void cis_Term()
{
 cis_DeleteSurfaces();
 sb_Term(&g_SurfaceBank);
 tmgr_Term();
 g_pCisRenderStruct=DNULL;
}
