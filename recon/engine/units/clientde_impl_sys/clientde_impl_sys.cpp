// clientde_impl_sys.cpp -- the system-dependent (Win32) part of the ClientDE implementation (partial LT1 surface interface),
// Blood II 2.1 Client.exe.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project, lineage-mining pass; NOT original source.
// Original file name: Shogo Mac __sinit_clientde_impl_sys_cpp names clientde_impl_sys.cpp; Blood II ownership is inferred; "clientde_impl_sys.cpp" (atlas TU label) sorts between clientde_impl.cpp
//   and ClientMgr.cpp as Blood II's alphabetical link order requires (Jupiter/AVP2: winclientde_impl.cpp,
//   which would sort elsewhere). Client.exe ~0xafa0..0xdab0.
// Seeds: AVP2-Reconstructed src/client/sys/win/winclientde_impl.cpp (cis_Init: same slot order, same
//   surface bank / mask lookup setup); Jupiter runtime/client/src/sys/win/winclientde_impl.cpp.
// Back-evolution: ClientDE (released client_de.h) instead of ILTClient; no CreateSurfaceFromString /
//   GetSurfaceAlpha slots; CisSurface is 0x28 bytes (no m_Alpha; sb_Init size); LT1 builds a 32-entry
//   5-bit -> 8-bit colour table first (no seed has it; binary-derived); text manager init via tmgr_Init.
// Ours: comments, the names g_ColorScale5To8 and tmgr_Init's argument type.

// OURS: Win32 types precede the used StdLith list/bank umbrella; keep its CRT ASSERT policy before the engine fallback.
#include <windows.h>
#include "StdLith.h"
#include "bdefs.h"
#include "cpp_client_de.h"
#include "dsys_interface.h"
#include "bindmgr.h"
#include "surface_color_data.h"
#include "../../include/load_pcx/load_pcx.h"
#include <math.h>

#define SURFFLAG_SCREEN		1		// (A) name; value verified (g_ScreenSurface.m_Flags = 1)

class CisSurface : public CGLLNode					// (A) name/layout (AVP2 interface_helpers.h) without m_Alpha: 0x28 bytes
{
public:
	DBYTE			*m_pBackupBuffer;		// 0x08
	void			*m_hBuffer;				// 0x0c
	DDWORD			m_Width, m_Height;		// 0x10, 0x14
	long			m_Pitch;				// 0x18
	DDWORD			m_Flags;				// 0x1c [cis_Init]
	DDWORD			m_OptimizedTransparentColor;	// 0x20
	void			*m_pUserData;			// 0x24
};

DDWORD		g_ColorScale5To8[32];			// Client.exe 0x8f700 (name ours)
// The 8-bit -> 16-bit palette conversion shifts (set by cis_RendererIsHere). OURS names; red 0x8f8e4/0x8f6f8,
// green 0x8f788/0x8f8e0, blue 0x8f78c/0x8f780 (right/left) [cis_InternalBitmapToSurface].
DDWORD		g_CisRedRightShift, g_CisRedLeftShift, g_CisGreenRightShift, g_CisGreenLeftShift,
			g_CisBlueRightShift, g_CisBlueLeftShift;
static StructBank	g_SurfaceBank;			// Client.exe 0x8f790 (A) name; file-local (static) in AVP2/Jupiter
CisSurface	g_ScreenSurface;				// Client.exe 0x8f7b0 (A) name (m_Flags at 0x8f7cc)
static DBYTE	g_MaskLookup[257];			// Client.exe 0x8f7d8 (A) name; size from the memset; file-local (static) in AVP2/Jupiter

void	tmgr_Init(ClientDE *pClientDE);		// Client.exe 0x670d0 (A) name (text manager)

// The engine's renderer interface (layout: docs/seed_pass/renderer.md; only the members used here).
// OURS partial LT1 renderer view: measured slots, docs/seed_pass/renderer.md.
#include "render_host_lt1.h"
typedef RenderStruct_t RenderStruct; // One native host renderer object/API identity.
extern RenderStruct_t g_Render;
union GenericColor { DDWORD dwVal; WORD wVal; BYTE bVal; };
GenericColor g_TransparentColor, g_SolidColor;
static CisSurface *g_pMask;				// file-local (static) in AVP2/Jupiter winclientde_impl.cpp
static CGLinkedList<CisSurface*> g_Surfaces;	// file-local (static) as in AVP2/Jupiter: VC5 then reuses the head load for the first iteration of the list walks
class LTRect { public: int left,top,right,bottom; };
struct LTWarpPt { float source_x,source_y,dest_x,dest_y; };
struct WarpCoords { short m_DestX; long m_SourceX,m_SourceY; };
int cis_ClipRectsNonScaled(int,int,int,int,int,int,int,int,int,int,LTRect*,LTRect*);
int cis_ClipRectsScaled(int,int,int,int,int,int,int,int,int,int,int,int,LTRect*,LTRect*);
int cis_RectIntersection(LTRect*,LTRect*,LTRect*);
int cis_Clip2dPoly(LTWarpPt*&,int&,float,float,float,float);
void cis_GetWarpCoordinates(WarpCoords*,WarpCoords*,LTWarpPt*,int,DDWORD&,DDWORD&);
#define MAX_WARP_POINTS 10
#define BLIT_TRANSPARENT 1
#define LTCLAMP(x,a,b) ((x)<(a)?(a):((x)>(b)?(b):(x)))

#define SURFFLAG_OPTIMIZED	2		// (A) name; value verified (cis_UnoptimizeSurface)

typedef DDWORD (*DrawFn)(WORD *pSrc, WORD *pDest, DDWORD srcPitch, DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);	// (A) name ours
typedef DRESULT (*WarpDrawFn)(CisSurface*,CisSurface*,WarpCoords*,WarpCoords*,DDWORD,DDWORD);		// cis_DrawWarp (Client.exe 0x30770); signature not needed here

RenderStruct	*g_pCisRenderStruct;		// Client.exe 0x8f8f0 (A) name

CisSurface*	cis_InternalCreateSurface(DDWORD width, DDWORD height);		// Client.exe 0xb080 (A) name
static DRESULT	cis_DoDrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, DrawFn fn);	// Client.exe 0xc190 (A,S)
static DDWORD	cis_OpaqueDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch, DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);	// Client.exe 0xc480 (A) name
static DRESULT	cis_InternalWarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, WarpDrawFn fn);	// Client.exe 0xcf80 (A,J) name
DRESULT	cis_DrawWarp(CisSurface*,CisSurface*,WarpCoords*,WarpCoords*,DDWORD,DDWORD);												// Client.exe 0x30770 (S) name

// LT1 fixed 16-bit conversion. Native helper name is uncertain (OURS).
inline WORD cis_ConvertColor(HDECOLOR color) {
 if(!g_pCisRenderStruct->GetBufferFormat())
  return (WORD)(((color>>3)&0x1f)|((color>>5)&0x7e0)|((color>>8)&0xf800));
 return (WORD)(((color>>9)&0x7c00)|((color>>3)&0x1f)|((color>>6)&0x3e0));
}
inline void cis_SetTransparentColor(HDECOLOR color) { g_TransparentColor.wVal=cis_ConvertColor(color); }
inline void cis_SetSolidColor(HDECOLOR color) { g_SolidColor.wVal=cis_ConvertColor(color); }
inline WORD *cis_LockSurface(CisSurface *pSurface,DDWORD &pitch) {
 void *pData; long bytePitch;
 if(!g_pCisRenderStruct) return DNULL;
 if(pSurface==&g_ScreenSurface) {
  if(g_pCisRenderStruct->LockScreen(0,0,g_ScreenSurface.m_Width,g_ScreenSurface.m_Height,&pData,&bytePitch)) {
   pitch=(DDWORD)bytePitch>>1;
   return (WORD*)pData;
  }
  return DNULL;
 }
 pitch=pSurface->m_Pitch;
 return (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
}
inline void cis_UnlockSurface(CisSurface *pSurface) {
 if(pSurface==&g_ScreenSurface) g_pCisRenderStruct->UnlockScreen();
 else g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);
}
DRESULT cis_DrawWarpTransparent(CisSurface*,CisSurface*,WarpCoords*,WarpCoords*,DDWORD,DDWORD);
DRESULT cis_DrawWarpSolidColor(CisSurface*,CisSurface*,WarpCoords*,WarpCoords*,DDWORD,DDWORD);
// Slot functions (types of the released client_de.h ClientDE members).
static HDECOLOR	cis_CreateColor(float r, float g, float b, DBOOL bTransparent);
static void	cis_DeleteColor(HDECOLOR hColor);
static HDECOLOR	cis_SetupColor1(float r, float g, float b, DBOOL bTransparent);
static HDECOLOR	cis_SetupColor2(float r, float g, float b, DBOOL bTransparent);
static DRESULT	cis_GetBorderSize(HSURFACE hSurface, HDECOLOR hColor, DRect *pRect);
static DRESULT	cis_OptimizeSurface(HSURFACE hSurface, HDECOLOR hTransparentColor);
static DRESULT	cis_UnoptimizeSurface(HSURFACE hSurface);
static HSURFACE	cis_GetScreenSurface();
static HSURFACE	cis_CreateSurfaceFromBitmap(char *pBitmapName);
static HSURFACE	cis_CreateSurface(DDWORD width, DDWORD height);
DRESULT	cis_DeleteSurface(HSURFACE hSurface);
static void*	cis_GetSurfaceUserData(HSURFACE hSurface);
static void	cis_SetSurfaceUserData(HSURFACE hSurface, void *pUserData);
DRESULT	cis_GetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR *color);
DRESULT	cis_SetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR color);
static void	cis_GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight);
static DBOOL	cis_DrawBitmapToSurface(HSURFACE hDest, char *pSourceBitmapName, DRect *pSrcRect, int destX, int destY);
static DRESULT	cis_DrawSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DRESULT	cis_DrawSurfaceMasked(HSURFACE hDest, HSURFACE hSrc, HSURFACE hMask, DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
static DRESULT	cis_DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY);
static DRESULT	cis_DrawSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
static DRESULT	cis_ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect);
static DRESULT	cis_ScaleSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, HDECOLOR hColor);
static DRESULT	cis_ScaleSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DRESULT	cis_WarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords);
static DRESULT	cis_WarpSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, HDECOLOR hColor);
static DRESULT	cis_WarpSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DRESULT	cis_TransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DFloatPt *pOrigin, int destX, int destY, float angle, float scaleX, float scaleY);
static DRESULT	cis_TransformSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc, DFloatPt *pOrigin, int destX, int destY, float angle, float scaleX, float scaleY, HDECOLOR hColor);
static DRESULT	cis_FillRect(HSURFACE hDest, DRect *pRect, HDECOLOR hColor);
static DRESULT	cis_GetEngineHook(char *pName, void **pData);





// 0xb9b0..: interface functions (Blood II order: the colour functions follow cis_Init).








// 0xba40 GetBorderSize .. 0xbd20 OptimizeSurface -- not reconstructed yet.







// 0xbe80 CreateSurfaceFromBitmap, 0xbeb0 -- not reconstructed yet.











// 0xbf90 DrawBitmapToSurface .. 0xc680 MaskedDraw -- not reconstructed yet.





// Transparent scale/blit bodies remain unreconstructed; three non-transparent entrypoints follow below.




// Source-absent LT1 scale/transform entrypoints, AVP2 source ancestry with released LT1 types.
static DRESULT cis_InternalScaleSurfaceToSurface(HSURFACE,HSURFACE,DRect*,DRect*,int,HDECOLOR,HDECOLOR);
static DRESULT cis_InternalTransformSurfaceToSurface(HSURFACE,HSURFACE,DFloatPt*,int,int,float,float,float,int,HDECOLOR);










// OURS resource-only view; +0x124 is independently corroborated by strictly matched
// dsi_InitClientShellDE and ci_FormatString in canonical clientmgr_lt1.h. No other layout asserted.
class CClientMgr { public: BYTE m_Opaque[0x124]; CBindModuleType *m_hClientResourceModule; BYTE m_Opaque128[0x1044-0x128]; struct ClientFileMgr_t *m_pFileMgr; };
DRESULT bm_GetInstanceHandle(CBindModuleType*,void**);



static void cis_DeleteSurfaces();
void tmgr_Term();




// Recovered LT1 remainder: AVP2 ancestry; retail code decides the deltas.


static void cis_InternalBitmapToSurface(CisSurface*,LoadedBitmap*,DRect*,int,int);













// File-manager view uses the same name as the canonical manager header.
struct ClientFileMgr_t;
struct FileRef_t { int m_FileType; char *m_pFilename; unsigned short m_FileID; };
DStream *cf_OpenFile(ClientFileMgr_t*,FileRef_t*);
static LoadedBitmap *cis_LoadPcx(char *pBitmapName);























// Bounded source fragment for clientde_impl_sys.cpp.
// AVP2-Reconstructed seed: src/client/sys/win/winclientde_impl.cpp, functions below.
// Back-evolution labels: the 16-bit packing/table paths and scan helpers are confirmed by
// Blood II Client.exe disassembly; the exact original local names remain uncertain.
// Renderer ABI: RenderStruct slots GetBufferFormat +0xa4, LockSurface +0xb4,
// UnlockSurface +0xb8. CisSurface fields used here: m_hBuffer +0x0c,
// m_Width/+m_Height +0x10/+0x14, m_Pitch +0x18 (WORD pixels per row).
// Use direct LockSurface/UnlockSurface calls: retail pixel helpers do not branch to LockScreen.

static int IsVertSpanSolidColor(WORD *pBuf, WORD color, DDWORD height, long pitch);
static int IsHorzSpanSolidColor(WORD *pBuf, WORD color, DDWORD width);
WORD cis_ConvertColor(HDECOLOR color); // TU helper: packs 0x00RRGGBB as target 565/555.











// Private reconstruction fragment for the Blood II 2.1 LT1 ClientDE blit routines.
// Seed ancestry: AVP2-Reconstructed src/client/sys/win/winclientde_impl.cpp.
// This is a source-guided back-evolution, not a verbatim AVP2 copy: the target is fixed
// 16-bit, uses WORD-pixel pitches, and has no same-surface callback argument or alpha field.
// The target function names below follow the AVP2 seed where the LT1 binary has no symbols.
//
// Parent TU declarations required (owned by the integrator):
//   DrawFn = DDWORD (*)(WORD *src, WORD *dest, DDWORD srcPitchPixels,
//                      DDWORD destPitchPixels, DRect *srcRect, DRect *destRect)
//   CisSurface, g_ScreenSurface, g_pCisRenderStruct, g_pMask, g_MaskLookup[257]
//   GenericColor g_TransparentColor, g_SolidColor; WORD cis_ConvertColor(HDECOLOR)
//   WORD *cis_LockSurface(CisSurface *, DDWORD &pixelPitch)
//   void cis_UnlockSurface(CisSurface *)
//   cis_ClipRectsNonScaled(..., LTRect *srcRect, LTRect *destRect)
//   RenderStruct g_Render; BlitRequest (five 32-bit fields, 0x14 bytes)

static DDWORD cis_SolidColorDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DDWORD cis_OpaqueDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DDWORD cis_TransparentDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DDWORD cis_MaskedDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
























// Prototypes for native-order definitions. Order follows the retail TU and seed.
CisSurface* cis_InternalCreateSurface(DDWORD width, DDWORD height);
HSURFACE cis_CreateSurfaceFromPcx(LoadedBitmap *pLoadedBitmap);
static void cis_InternalBitmapToSurface(CisSurface *pDest,LoadedBitmap *pSrc,DRect *pSrcRect,int destX,int destY);
DRESULT cis_DeleteSurface(HSURFACE hSurface);
static void cis_DeleteSurfaceBuffer(CisSurface *pSurface);
static void cis_DeleteSurfaceBackupBuffer(CisSurface *pSurface);
DRESULT cis_GetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR *color);
DRESULT cis_SetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR color);
void cis_Init(ClientDE *pClientDE);
static HDECOLOR cis_CreateColor(float r, float g, float b, DBOOL bTransparent);
static HDECOLOR cis_SetupColor1(float r, float g, float b, DBOOL bTransparent);
static HDECOLOR cis_SetupColor2(float r, float g, float b, DBOOL bTransparent);
static DRESULT cis_GetBorderSize(HSURFACE hSurface, HDECOLOR hColor, DRect *pRect);
static int IsVertSpanSolidColor(WORD *pBuf, WORD color, DDWORD height, long pitch);
static int IsHorzSpanSolidColor(WORD *pBuf, WORD color, DDWORD width);
static DRESULT cis_OptimizeSurface(HSURFACE hSurface,HDECOLOR hTransparentColor);
static DRESULT cis_UnoptimizeSurface(HSURFACE hSurface);
static HSURFACE cis_GetScreenSurface();
static HSURFACE cis_CreateSurfaceFromBitmap(char *pBitmapName);
static LoadedBitmap *cis_LoadPcx(char *pBitmapName);
static HSURFACE cis_CreateSurface(DDWORD width, DDWORD height);
static void* cis_GetSurfaceUserData(HSURFACE hSurf);
static void cis_SetSurfaceUserData(HSURFACE hSurf, void *pUserData);
static void cis_GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight);
static DBOOL cis_DrawBitmapToSurface(HSURFACE hDest,char *pSourceBitmapName,DRect *pSrcRect,int destX,int destY);
static DRESULT cis_DrawSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DDWORD cis_SolidColorDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DRESULT cis_DoDrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, DrawFn fn);
static DDWORD cis_OpaqueDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DDWORD cis_TransparentDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DRESULT cis_DrawSurfaceMasked(HSURFACE hDest, HSURFACE hSrc, HSURFACE hMask,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
static DDWORD cis_MaskedDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect);
static DRESULT cis_DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY);
static DRESULT cis_DrawSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hColor);
static DRESULT cis_ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect);
static DRESULT cis_InternalScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, int tType, HDECOLOR tColor, HDECOLOR fillColor);
static DRESULT cis_ScaleSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect, HDECOLOR hColor);
static DRESULT cis_ScaleSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DRESULT cis_WarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords);
static DRESULT cis_InternalWarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, WarpDrawFn fn);
static DRESULT cis_WarpSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, HDECOLOR hColor);
static DRESULT cis_WarpSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, HDECOLOR hTransColor, HDECOLOR hFillColor);
static DRESULT cis_TransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY);
static DRESULT cis_InternalTransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY,
	int bTransparent, HDECOLOR tColor);
static DRESULT cis_TransformSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY,
	HDECOLOR hColor);
static DRESULT cis_FillRect(HSURFACE hDest,DRect *pRect,HDECOLOR hColor);
static DRESULT cis_GetEngineHook(char *pName,void **pData);
void cis_Term();





















// Shogo Mac order cis_CreateColor < cis_DeleteColor < cis_SetupColor1; colors are plain values in LT1, so the
// body is empty (Client.exe call/table target 0x4480, folded with the other empty functions).






























// Form: AVP2 winclientde_impl.cpp cis_DrawBitmapToSurface (NULL-surface check first); LT1 cis_LoadPcx
// returns the bitmap, which is destroyed after the copy [STRICT Client.exe 0xbf90].




// Form: AVP2 winclientde_impl.cpp cis_SolidColorDrawLine (pointer walk, dest = fill colour unless transparent);
// native 0xc0f0 inner loop shares the end-pointer / row-delta shape of cis_TransparentDraw.






// Form: AVP2 winclientde_impl.cpp cis_TransparentDrawLine (pointer walk, dest = src unless transparent); native
// 0xc510 inner loop: end-pointer compare, dest addressed as src + (pDest - pSrc) row delta.







































// ----------------------------------------------------------------- //
// Renderer changes. Client.exe 0xdae0..0xdf5b (after cis_Term; the static helpers are emitted after
// their first user). Seed: AVP2-Reconstructed winclientde_impl.cpp (same names and structure);
// back-evolved to LT1's fixed 16-bit surfaces: the backup records whether it was taken in 5-5-5
// (flag 4, OURS name) and a 5-5-5 / 5-6-5 change is converted in place on restore.
// ----------------------------------------------------------------- //

#define SURFFLAG_BACKUP555	4		// OURS name; value [cis_BackupSurface / cis_RestoreSurface]










// The renderer's pixel format decides the 8-bit -> 16-bit palette shifts (5-5-5 or 5-6-5).












// Memory watch (memorywatch.cpp): the surfaces' pixels, twice for optimized ones.


// OURS name for the measured shared read-only native255.0 color scale.
extern const float g_SurfaceFloatColorScale_OURS = 255.0f;

// SIBLING_SOURCE_GUIDED: definition order/private visibility from Jupiter winclientde_impl.cpp; bodies remain LT1 reconstructions.
static DDWORD cis_OpaqueDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect)
{
	DDWORD y;
	DDWORD width = (DDWORD)(pSrcRect->right - pSrcRect->left);
	DDWORD height = (DDWORD)(pSrcRect->bottom - pSrcRect->top);
	DDWORD bytesPerLine = width << 1;

	pSrc += pSrcRect->left + pSrcRect->top * srcPitch;
	pDest += pDestRect->left + pDestRect->top * destPitch;

	for(y = 0; y < height; ++y)
	{
		memcpy(pDest, pSrc, bytesPerLine);
		pSrc += srcPitch;
		pDest += destPitch;
	}

	return LT_OK;
}

static DDWORD cis_SolidColorDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect)
{
	DDWORD y;
	DDWORD width = (DDWORD)(pSrcRect->right - pSrcRect->left);
	DDWORD height = (DDWORD)(pSrcRect->bottom - pSrcRect->top);
	WORD *pSrcLine = pSrc + pSrcRect->top * srcPitch + pSrcRect->left;
	WORD *pDestLine = pDest + pDestRect->top * destPitch + pDestRect->left;

	for(y = 0; y < height; ++y)
	{
		WORD *pSrcPos = pSrcLine;
		WORD *pDestPos = pDestLine;
		WORD *pSrcEnd = pSrcLine + width;
		while(pSrcPos < pSrcEnd)
		{
			if(*pSrcPos != g_TransparentColor.wVal)
				*pDestPos = g_SolidColor.wVal;
			++pSrcPos;
			++pDestPos;
		}

		pSrcLine += srcPitch;
		pDestLine += destPitch;
	}

	return LT_OK;
}

static DDWORD cis_TransparentDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect)
{
	DDWORD y;
	DDWORD width = (DDWORD)(pSrcRect->right - pSrcRect->left);
	DDWORD height = (DDWORD)(pSrcRect->bottom - pSrcRect->top);
	WORD *pSrcLine = pSrc + pSrcRect->top * srcPitch + pSrcRect->left;
	WORD *pDestLine = pDest + pDestRect->top * destPitch + pDestRect->left;

	for(y = 0; y < height; ++y)
	{
		WORD *pSrcPos = pSrcLine;
		WORD *pDestPos = pDestLine;
		WORD *pSrcEnd = pSrcLine + width;
		while(pSrcPos < pSrcEnd)
		{
			if(*pSrcPos != g_TransparentColor.wVal)
				*pDestPos = *pSrcPos;
			++pSrcPos;
			++pDestPos;
		}

		pSrcLine += srcPitch;
		pDestLine += destPitch;
	}

	return LT_OK;
}

static DDWORD cis_MaskedDraw(WORD *pSrc, WORD *pDest, DDWORD srcPitch,
	DDWORD destPitch, DRect *pSrcRect, DRect *pDestRect)
{
	WORD *pMaskData;
	DDWORD y, width, height;
	DDWORD maskX, maskMaskX, maskMaskY;
	DDWORD maskPitch;

	width = (DDWORD)(pSrcRect->right - pSrcRect->left);
	height = (DDWORD)(pSrcRect->bottom - pSrcRect->top);

	if(!g_pMask)
		RETURN_ERROR(1, MaskedDraw, DE_INVALIDPARAMS);
	if(g_pMask->m_Width > 256)
		RETURN_ERROR(1, MaskedDraw, DE_INVALIDPARAMS);
	if(g_pMask->m_Height > 256)
		RETURN_ERROR(1, MaskedDraw, DE_INVALIDPARAMS);

	maskMaskX = g_MaskLookup[g_pMask->m_Width];
	maskMaskY = g_MaskLookup[g_pMask->m_Height];
	if(!maskMaskX || !maskMaskY)
		RETURN_ERROR(1, MaskedDraw, DE_INVALIDPARAMS);

	pMaskData = cis_LockSurface(g_pMask, maskPitch);
	if(pMaskData)
	{
		pSrc += pSrcRect->left + pSrcRect->top * srcPitch;
		pDest += pDestRect->left + pDestRect->top * destPitch;

		for(y = 0; y < height; ++y)
		{
			WORD *pMaskLine = pMaskData + maskPitch * ((pSrcRect->top + y) & maskMaskY);
			maskX = (DDWORD)pSrcRect->left;
			// OURS: pointer names follow the adjacent transparent draw loop.
			WORD *pSrcPos = pSrc;
			WORD *pDestPos = pDest;
			WORD *pSrcEnd = pSrcPos + width;
			while(pSrcPos < pSrcEnd)
			{
				if(*pSrcPos != g_TransparentColor.wVal)
					*pDestPos = pMaskLine[maskX & maskMaskX];
				++maskX;
				++pSrcPos;
				++pDestPos;
			}

			pSrc += srcPitch;
			pDest += destPitch;
		}

		cis_UnlockSurface(g_pMask);
	}
	return LT_OK;
}

static DRESULT cis_DoDrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, DrawFn fn)
{
	CisSurface *pSrc = (CisSurface*)hSrc;
	CisSurface *pDest = (CisSurface*)hDest;
	WORD *pSrcData, *pDestData;
	DRect srcRect, destRect;
	int bIsInside;			// int, not DBOOL: cis_ClipRectsNonScaled returns int; native tests eax and keeps a dword slot (as cis_InternalScaleSurfaceToSurface)
	DDWORD srcPitch, destPitch;
	BlitRequest blitRequest;
	int bOk;				// dword stack slot in the native frame

	if(!pSrc || !pDest)
		RETURN_ERROR(1, DrawSurfaceToSurface, DE_INVALIDPARAMS);

	if(pSrcRect)
	{
		bIsInside = cis_ClipRectsNonScaled(
			pSrc->m_Width, pSrc->m_Height,
			pSrcRect->left, pSrcRect->top, pSrcRect->right, pSrcRect->bottom,
			pDest->m_Width, pDest->m_Height, destX, destY,
			(LTRect*)&srcRect, (LTRect*)&destRect);
	}
	else
	{
		bIsInside = cis_ClipRectsNonScaled(
			pSrc->m_Width, pSrc->m_Height, 0, 0, pSrc->m_Width, pSrc->m_Height,
			pDest->m_Width, pDest->m_Height, destX, destY,
			(LTRect*)&srcRect, (LTRect*)&destRect);
	}

	if(!bIsInside)
		return LT_OK;

	// LT1 has only the destination-screen blit shortcut for opaque/transparent copies.
	if((fn == cis_OpaqueDraw || fn == cis_TransparentDraw) && pDest == &g_ScreenSurface)
	{
		if(g_Render.BlitToScreen)
		{
			blitRequest.m_hBuffer = (void*)pSrc->m_hBuffer;
			blitRequest.m_TransparentColor = g_TransparentColor.dwVal & 0xffff;
			blitRequest.m_pSrcRect = &srcRect;
			blitRequest.m_pDestRect = &destRect;
			blitRequest.m_BlitOptions = (fn == cis_TransparentDraw) ? BLIT_TRANSPARENT : 0;	// Jupiter/AVP2 statement order (native stores the options last)
			g_Render.BlitToScreen(&blitRequest);
			return LT_OK;
		}
	}

	bOk = DFALSE;
	pSrcData = cis_LockSurface(pSrc, srcPitch);
	if(pSrcData)
	{
		pDestData = cis_LockSurface(pDest, destPitch);
		if(pDestData)
		{
			if(fn(pSrcData, pDestData, srcPitch, destPitch, &srcRect, &destRect) == LT_OK)
				bOk = DTRUE;
			cis_UnlockSurface(pDest);
		}
		cis_UnlockSurface(pSrc);
	}

	if(bOk)
		return LT_OK;

	RETURN_ERROR(1, DrawSurfaceToSurface, LT_ERROR);
}

static void cis_InternalBitmapToSurface(CisSurface *pDest,LoadedBitmap *pSrc,DRect *pSrcRect,int destX,int destY) {
 DDWORD pitch;
 DRect srcRect,destRect;
 WORD *pDestBuffer;
 if(pSrcRect) cis_ClipRectsNonScaled(pSrc->m_Width,pSrc->m_Height,pSrcRect->left,pSrcRect->top,pSrcRect->right,pSrcRect->bottom,pDest->m_Width,pDest->m_Height,destX,destY,(LTRect*)&srcRect,(LTRect*)&destRect);
 else cis_ClipRectsNonScaled(pSrc->m_Width,pSrc->m_Height,0,0,pSrc->m_Width,pSrc->m_Height,pDest->m_Width,pDest->m_Height,destX,destY,(LTRect*)&srcRect,(LTRect*)&destRect);
 pDestBuffer=cis_LockSurface(pDest,pitch);
 if(!pDestBuffer) return;
 DBYTE *pSrcLine; WORD *pDestLine; DDWORD width, height;	// OURS declaration order: the line pointers precede width/height (decides the key order of the end-pointer LEA)
 width=srcRect.right-srcRect.left; height=srcRect.bottom-srcRect.top;	// statement order: width/height before the line pointers (native)
 pSrcLine=pSrc->m_Data+srcRect.top*pSrc->m_Pitch+srcRect.left;
 pDestLine=pDestBuffer+destRect.top*pitch+destRect.left;
 // OURS shift names. Values are the globals used by the retail palette conversion.
 extern DDWORD g_CisRedRightShift,g_CisRedLeftShift,g_CisGreenRightShift,g_CisGreenLeftShift,g_CisBlueRightShift,g_CisBlueLeftShift;
 for(DDWORD y=0;y<height;y++) {
  DBYTE *pSrcPos=pSrcLine; WORD *pDestPos=pDestLine;
  DBYTE *pEnd=pSrcPos+width;
  while(pSrcPos<pEnd) {
   DBYTE *pColor=&pSrc->m_Palette[*pSrcPos++*3];
   *pDestPos++=(WORD)(((WORD)(pColor[0]>>g_CisRedRightShift)<<g_CisRedLeftShift)|((WORD)(pColor[1]>>g_CisGreenRightShift)<<g_CisGreenLeftShift)|((WORD)(pColor[2]>>g_CisBlueRightShift)<<g_CisBlueLeftShift));
  }
  pDestLine+=pitch; pSrcLine+=pSrc->m_Pitch;	// destination first (native row epilogue)
 }
 cis_UnlockSurface(pDest);
}

static DRESULT cis_InternalWarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, WarpDrawFn fn)
{
	CisSurface *pSrc, *pDest;
	int i;
	int bIsVisible;
	WarpCoords leftCoords[1000], rightCoords[1000];	// LT1 retail: two 1000-entry tables, 12-byte stride.
	DDWORD minY, maxY;


	pSrc = (CisSurface*)hSrc;
	pDest = (CisSurface*)hDest;
	if(!pSrc || !pDest)
		RETURN_ERROR(1, InternalWarpSurfaceToSurface, DE_INVALIDPARAMS);

	// Make sure they specified the coordinates correctly.
	if(nCoords > MAX_WARP_POINTS)
		nCoords = MAX_WARP_POINTS;

	if(nCoords < 3)
		RETURN_ERROR_PARAM(1, InternalWarpSurfaceToSurface, DE_INVALIDPARAMS, "nCoords < 3");

	// Clamp the source coordinates.
	for(i=0; i < nCoords; i++)
	{
		pCoords[i].source_x = LTCLAMP(pCoords[i].source_x, 0.0f, (float)(pSrc->m_Width-1));
		pCoords[i].source_y = LTCLAMP(pCoords[i].source_y, 0.0f, (float)(pSrc->m_Height-1));
	}

	// Clip the dest coordinates..
	bIsVisible = cis_Clip2dPoly((LTWarpPt*&)pCoords, nCoords, 0.0f, 0.0f,
		(float)(pDest->m_Width-1), (float)(pDest->m_Height-1));
	if(!bIsVisible)
		return LT_OK;

	// Get the warp coordinates into the lookup tables.
	cis_GetWarpCoordinates(leftCoords, rightCoords, (LTWarpPt*)pCoords, nCoords, minY, maxY);

	// Draw it.
	return fn(pDest, pSrc, leftCoords, rightCoords, minY, maxY);
}

static DRESULT cis_InternalTransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY,
	int bTransparent, HDECOLOR tColor)
{
	CisSurface *pSrc, *pDest;
	DFloatPt rotOrigin;
	float halfSrcWidth, halfSrcHeight, ca, sa;
	DWarpPt warpPoints[4];
	DFloatPt points[4], translate, shiftBack;
	int i;

	pSrc = (CisSurface*)hSrc;
	pDest = (CisSurface*)hDest;
	if(!pSrc || !pDest)
		RETURN_ERROR(1, InternalTransformSurfaceToSurface, DE_INVALIDPARAMS);

	// OURS: Jupiter runtime precomputes these dimensions before selecting the supplied/default origin.
	halfSrcWidth = (float)pSrc->m_Width * 0.5f;
	halfSrcHeight = (float)pSrc->m_Height * 0.5f;

	if(pRotOrigin)
	{
		rotOrigin = *pRotOrigin;
	}
	else
	{
		rotOrigin.x = (float)destX + halfSrcWidth;
		rotOrigin.y = (float)destY + halfSrcHeight;
	}


	// Setup the points at the rotation origin.
	translate.x = (float)destX - rotOrigin.x;
	translate.y = (float)destY - rotOrigin.y;
	points[0].x = translate.x;
	points[0].y = translate.y;
	points[1].x = translate.x + (float)pSrc->m_Width;
	points[1].y = translate.y;
	points[2].x = translate.x + (float)pSrc->m_Width;
	points[2].y = translate.y + (float)pSrc->m_Height;
	points[3].x = translate.x;
	points[3].y = translate.y + (float)pSrc->m_Height;

	// Scale, rotate, and shift them back to the destX, destY offsets.
	ca = (float)cos(angle);
	sa = (float)sin(angle);

	shiftBack.x = -translate.x + (float)destX;
	shiftBack.y = -translate.y + (float)destY;

	for(i=0; i < 4; i++)
	{
		points[i].x *= scaleX;
		points[i].y *= scaleY;

		warpPoints[i].dest_x = (ca * points[i].x) - (sa * points[i].y);
		warpPoints[i].dest_y = (sa * points[i].x) + (ca * points[i].y);
		warpPoints[i].dest_x += shiftBack.x;
		warpPoints[i].dest_y += shiftBack.y;
	}

	warpPoints[0].source_x = warpPoints[0].source_y = 0.0f;
	warpPoints[1].source_x = (float)(pSrc->m_Width-1);
	warpPoints[1].source_y = 0.0f;
	warpPoints[2].source_x = (float)(pSrc->m_Width-1);
	warpPoints[2].source_y = (float)(pSrc->m_Height-1);
	warpPoints[3].source_x = 0.0f;
	warpPoints[3].source_y = (float)(pSrc->m_Height - 1);

	// Run this case if any of the above fails
	if(bTransparent)
		return cis_WarpSurfaceToSurfaceTransparent(hDest, hSrc, warpPoints, 4, tColor);
	else
		return cis_WarpSurfaceToSurface(hDest, hSrc, warpPoints, 4);
}

static DRESULT cis_InternalScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pDestRect, DRect *pSrcRect, int tType, HDECOLOR tColor, HDECOLOR fillColor)
{
	DRect destRect, srcRect;
	CisSurface *pSrc, *pDest;
	DWarpPt warpPoints[4];
	int bIsInside;
	BlitRequest blitRequest;


	pSrc = (CisSurface*)hSrc;
	pDest = (CisSurface*)hDest;
	if(!pSrc || !pDest)
		RETURN_ERROR(4, InternalScaleSurfaceToSurface, DE_INVALIDPARAMS);

	if(pDestRect)
	{
		destRect = *pDestRect;
	}
	else
	{
		destRect.left = destRect.top = 0;
		destRect.right = pDest->m_Width;
		destRect.bottom = pDest->m_Height;
	}

	if(pSrcRect)
	{
		srcRect = *pSrcRect;
	}
	else
	{
		srcRect.left = srcRect.top = 0;
		srcRect.right = pSrc->m_Width;
		srcRect.bottom = pSrc->m_Height;
	}

	// Try to get the RenderStruct to do it.
	if(tType == 0 || tType == 1)
	{
		if(pDest == &g_ScreenSurface)
		{
			bIsInside = cis_ClipRectsScaled(
				pSrc->m_Width, pSrc->m_Height, srcRect.left, srcRect.top, srcRect.right, srcRect.bottom,
				pDest->m_Width, pDest->m_Height, destRect.left, destRect.top, destRect.right, destRect.bottom,
				(LTRect*)&srcRect, (LTRect*)&destRect);

			if(bIsInside)
			{
				if(g_Render.BlitToScreen)
				{

					blitRequest.m_hBuffer = pSrc->m_hBuffer;
					blitRequest.m_TransparentColor = g_TransparentColor.wVal;
					blitRequest.m_pSrcRect = &srcRect;
					blitRequest.m_pDestRect = &destRect;
					blitRequest.m_BlitOptions = (tType == 0) ? BLIT_TRANSPARENT : 0;

					g_Render.BlitToScreen(&blitRequest);

					return LT_OK;
				}
			}
		}
	}


	warpPoints[0].dest_x = (float)destRect.left;
	warpPoints[0].dest_y = (float)destRect.top;
	warpPoints[0].source_x = (float)srcRect.left;
	warpPoints[0].source_y = (float)srcRect.top;

	warpPoints[1].dest_x = (float)destRect.right;
	warpPoints[1].dest_y = (float)destRect.top;
	warpPoints[1].source_x = (float)srcRect.right;
	warpPoints[1].source_y = (float)srcRect.top;

	warpPoints[2].dest_x = (float)destRect.right;
	warpPoints[2].dest_y = (float)destRect.bottom;
	warpPoints[2].source_x = (float)srcRect.right;
	warpPoints[2].source_y = (float)srcRect.bottom;

	warpPoints[3].dest_x = (float)destRect.left;
	warpPoints[3].dest_y = (float)destRect.bottom;
	warpPoints[3].source_x = (float)srcRect.left;
	warpPoints[3].source_y = (float)srcRect.bottom;

	if(tType == 0)
		return cis_WarpSurfaceToSurfaceTransparent(hDest, hSrc, warpPoints, 4, tColor);
	else if(tType == 1)
		return cis_WarpSurfaceToSurface(hDest, hSrc, warpPoints, 4);
	else// if(tType == 2)
		return cis_WarpSurfaceToSurfaceSolidColor(hDest, hSrc, warpPoints, 4, tColor, fillColor);
}

static void cis_DeleteSurfaceBuffer(CisSurface *pSurface)
{
	if(pSurface->m_hBuffer)
	{
		g_pCisRenderStruct->DeleteSurface(pSurface->m_hBuffer);
		pSurface->m_hBuffer = DNULL;
	}
}

static void cis_DeleteSurfaceBackupBuffer(CisSurface *pSurface)
{
	if(pSurface->m_pBackupBuffer)
	{
		dfree(pSurface->m_pBackupBuffer);
		pSurface->m_pBackupBuffer = DNULL;
	}
}

static BOOL cis_BackupSurface(CisSurface *pSurface)
{
	DDWORD y;
	WORD *pSrcBuffer;

	if(g_pCisRenderStruct->GetBufferFormat() == 1)
		pSurface->m_Flags |= SURFFLAG_BACKUP555;
	else
		pSurface->m_Flags &= ~SURFFLAG_BACKUP555;

	// Setup the backup buffer.
	pSurface->m_pBackupBuffer = (DBYTE*)dalloc(sizeof(WORD) * pSurface->m_Width * pSurface->m_Height);

	// Copy the pixels over.
	pSrcBuffer = (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
	if(!pSrcBuffer)
		return FALSE;

	for(y=0; y < pSurface->m_Height; y++)
	{
		memcpy(&((WORD*)pSurface->m_pBackupBuffer)[y*pSurface->m_Width], &pSrcBuffer[y*pSurface->m_Pitch],
			pSurface->m_Width*2);
	}

	g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);

	// Get rid of the buffer.
	cis_DeleteSurfaceBuffer(pSurface);

	return TRUE;
}

static BOOL cis_RestoreSurface(CisSurface *pSurface)
{
	DDWORD surfWidth, surfHeight, y, x, bWas555, color;
	long surfPitch;
	WORD *pDestBuffer, *pPixel;

	// Recreate the surface.
	pSurface->m_hBuffer = g_pCisRenderStruct->CreateSurface(pSurface->m_Width, pSurface->m_Height);
	if(!pSurface->m_hBuffer)
		return FALSE;

	g_pCisRenderStruct->GetSurfaceInfo(pSurface->m_hBuffer, &surfWidth, &surfHeight, &surfPitch);
	pSurface->m_Pitch = (DDWORD)surfPitch >> 1;

	// Restore the pixels.
	pDestBuffer = (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
	if(!pDestBuffer)
		return FALSE;

	for(y=0; y < pSurface->m_Height; y++)
	{
		memcpy(&pDestBuffer[y*pSurface->m_Pitch], &((WORD*)pSurface->m_pBackupBuffer)[y*pSurface->m_Width],
			pSurface->m_Width*2);
	}

	// Convert between 5-5-5 and 5-6-5 if the renderer's format changed.
	bWas555 = (pSurface->m_Flags >> 2) & 1;
	if(g_pCisRenderStruct->GetBufferFormat() != bWas555)
	{
		for(y=0; y < pSurface->m_Height; y++)
		{
			pPixel = &pDestBuffer[y*pSurface->m_Pitch];
			x = pSurface->m_Width;
			if(bWas555 == 1)
			{
				while(x--)
				{
					*pPixel = ((*pPixel & 0xFFE0) << 1) | (*pPixel & 0x1F);
					if(*pPixel & 0x7E0)
						*pPixel |= 0x20;
					pPixel++;
				}
			}
			else
			{
				while(x--)
				{
					*pPixel = ((*pPixel >> 1) & 0x7FE0) | (*pPixel & 0x1F);
					pPixel++;
				}
			}
		}
	}

	g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);

	// Get rid of the backup buffer.
	cis_DeleteSurfaceBackupBuffer(pSurface);

	// Reoptimize it...
	if(pSurface->m_Flags & SURFFLAG_OPTIMIZED)
	{
		color = cis_ConvertColor(pSurface->m_OptimizedTransparentColor);
		DBOOL bTransparent = GETT(pSurface->m_OptimizedTransparentColor);	// OURS name; byte-sized flag (native: shr 31 / test cl,1)
		if(!bTransparent)
			color = 0xFFFFFFFF;
		g_pCisRenderStruct->OptimizeSurface(pSurface->m_hBuffer, color);
	}

	return TRUE;
}

static BOOL cis_BackupSurfaces()
{
	GPOS pos;
	CisSurface *pSurface;

	for(pos=g_Surfaces; pos; )
	{
		pSurface = g_Surfaces.GetNext(pos);

		if(!cis_BackupSurface(pSurface))
			return FALSE;
	}

	return TRUE;
}

static BOOL cis_RestoreSurfaces()
{
	GPOS pos;
	CisSurface *pSurface;

	for(pos=g_Surfaces; pos; )
	{
		pSurface = g_Surfaces.GetNext(pos);

		if(!cis_RestoreSurface(pSurface))
			return FALSE;
	}

	return TRUE;
}

static void cis_DeleteSurfaces()
{
	GPOS pos;
	CisSurface *pSurface;

	for(pos=g_Surfaces; pos; )
	{
		pSurface = g_Surfaces.GetNext(pos);

		cis_DeleteSurfaceBackupBuffer(pSurface);
		cis_DeleteSurfaceBuffer(pSurface);

		sb_Free(&g_SurfaceBank, pSurface);
	}

	g_Surfaces.RemoveAll();
}

CisSurface* cis_InternalCreateSurface(DDWORD width, DDWORD height)
{
	CisSurface *pSurface;
	void* hBuffer;
	DDWORD surfWidth, surfHeight;
	long surfPitch;

	if(width == 0 || height == 0 || width > 5000 || height > 5000)
		return DNULL;

	if(!g_pCisRenderStruct)
		return DNULL;

	hBuffer = g_pCisRenderStruct->CreateSurface(width, height);
	if(!hBuffer)
		return DNULL;

	g_pCisRenderStruct->GetSurfaceInfo(hBuffer, &surfWidth, &surfHeight, &surfPitch);

	pSurface = (CisSurface*)sb_Allocate(&g_SurfaceBank);
	pSurface->m_hBuffer = hBuffer;
	pSurface->m_pBackupBuffer = DNULL;
	pSurface->m_Width = surfWidth;
	pSurface->m_Height = surfHeight;
	pSurface->m_Pitch = (DDWORD)surfPitch >> 1;
	pSurface->m_Flags = 0;
	pSurface->m_pUserData = DNULL;

	g_Surfaces.AddHead(pSurface);
	return pSurface;
}

static HDECOLOR cis_CreateColor(float r, float g, float b, DBOOL bTransparent)
{
	HDECOLOR color;

	color = ((DDWORD)(r * g_SurfaceFloatColorScale_OURS) << 16) |
            ((DDWORD)(g * g_SurfaceFloatColorScale_OURS) << 8) |
            (DDWORD)(b * g_SurfaceFloatColorScale_OURS);
	if(bTransparent)
		color |= COLOR_TRANSPARENCY_MASK;

	return color;
		}

static void cis_DeleteColor(HDECOLOR hColor)
{
}

static HDECOLOR cis_SetupColor1(float r, float g, float b, DBOOL bTransparent)
{
	return cis_CreateColor(r, g, b, bTransparent);
}

static HDECOLOR cis_SetupColor2(float r, float g, float b, DBOOL bTransparent)
{
	return cis_CreateColor(r, g, b, bTransparent);
}

static int IsVertSpanSolidColor(WORD *pBuf, WORD color, DDWORD height, long pitch)
{
    while(height)
    {
        if(*pBuf != color)
            return 0;
        --height;
        pBuf += pitch;
    }
    return 1;
}

static int IsHorzSpanSolidColor(WORD *pBuf, WORD color, DDWORD width)
{
    while(width)
    {
        if(*pBuf++ != color)
            return 0;
        --width;
    }
    return 1;
}

static DRESULT cis_GetBorderSize(HSURFACE hSurface, HDECOLOR hColor, DRect *pRect)
{
    CisSurface *pSurface;
    WORD *pBuffer;
    WORD theColor;

    pSurface = (CisSurface*)hSurface;
    if(!pSurface || !pRect || !pSurface->m_hBuffer)
        RETURN_ERROR(1, GetBorderSize, DE_INVALIDPARAMS);
    if(!g_pCisRenderStruct)
        RETURN_ERROR(1, GetBorderSize, LT_NOTINITIALIZED);

    pBuffer = (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
    if(!pBuffer)
        RETURN_ERROR(1, GetBorderSize, DE_ERROR);

    // Retail zeroes the output only for an empty surface. For nonempty surfaces, the
    // caller's four values are the scan starting counts; AVP2's unconditional clear
    // is contradicted by Client.exe at 0xbb04.
    if(!pSurface->m_Width || !pSurface->m_Height)
        pRect->left = pRect->top = pRect->right = pRect->bottom = 0;

    theColor = cis_ConvertColor(hColor);

    while(pRect->left < (int)pSurface->m_Width &&
          IsVertSpanSolidColor(pBuffer + pRect->left, theColor,
                               pSurface->m_Height, pSurface->m_Pitch))
        ++pRect->left;

    while(pRect->right < (int)pSurface->m_Width &&
          IsVertSpanSolidColor(pBuffer + (int)pSurface->m_Width - pRect->right - 1,
                               theColor, pSurface->m_Height, pSurface->m_Pitch))
        ++pRect->right;

    while(pRect->top < (int)pSurface->m_Height &&
          IsHorzSpanSolidColor(pBuffer + pRect->top * pSurface->m_Pitch,
                               theColor, pSurface->m_Width))
        ++pRect->top;

    while(pRect->bottom < (int)pSurface->m_Height &&
          IsHorzSpanSolidColor(pBuffer + ((int)pSurface->m_Height - pRect->bottom - 1) *
                               pSurface->m_Pitch, theColor, pSurface->m_Width))
        ++pRect->bottom;

    g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);
    return LT_OK;
}

static DRESULT cis_OptimizeSurface(HSURFACE hSurface,HDECOLOR hTransparentColor) {
 CisSurface *pSurface=(CisSurface*)hSurface;
 if(!pSurface) RETURN_ERROR(1,OptimizeSurface,DE_INVALIDPARAMS);
 pSurface->m_Flags|=SURFFLAG_OPTIMIZED;
 pSurface->m_OptimizedTransparentColor=hTransparentColor;
 if(g_pCisRenderStruct && g_pCisRenderStruct->m_bInitted) {
  DDWORD color=cis_ConvertColor(hTransparentColor);
  if(!(pSurface->m_OptimizedTransparentColor & COLOR_TRANSPARENCY_MASK)) color=0xffffffff;
  return g_pCisRenderStruct->OptimizeSurface(pSurface->m_hBuffer,color)?LT_OK:LT_ERROR;
 }
 return LT_OK;
}

static DRESULT cis_UnoptimizeSurface(HSURFACE hSurface)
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

static HSURFACE cis_GetScreenSurface()
{
	if(!g_pCisRenderStruct)
		return DNULL;

	return (HSURFACE)&g_ScreenSurface;
}

static LoadedBitmap *cis_LoadPcx(char *pBitmapName) {
 FileRef_t ref; ref.m_FileType=1; ref.m_pFilename=pBitmapName;
 extern CClientMgr *g_pClientMgr;
 DStream *pStream=cf_OpenFile(g_pClientMgr->m_pFileMgr,&ref);
 if(!pStream) return DNULL;
 LoadedBitmap *pBitmap=pcx_Create(pStream);
 pStream->Release();
 return pBitmap;
}

HSURFACE cis_CreateSurfaceFromPcx(LoadedBitmap *pLoadedBitmap)
{
	CisSurface *pSurface;

	// Create a surface for it.
	pSurface = cis_InternalCreateSurface(pLoadedBitmap->m_Width, pLoadedBitmap->m_Height);
	if(!pSurface)
	{
		return DNULL;
	}

	cis_InternalBitmapToSurface(pSurface, pLoadedBitmap, DNULL, 0, 0);
	return (HSURFACE)pSurface;
}

static HSURFACE cis_CreateSurfaceFromBitmap(char *pBitmapName) {
 LoadedBitmap *pBitmap=cis_LoadPcx(pBitmapName);
 if(!pBitmap) return DNULL;
 HSURFACE hSurface=cis_CreateSurfaceFromPcx(pBitmap);
 pcx_Destroy(pBitmap);
 return hSurface;
}

static HSURFACE cis_CreateSurface(DDWORD width, DDWORD height)
{
	return (HSURFACE)cis_InternalCreateSurface(width, height);
}

DRESULT cis_DeleteSurface(HSURFACE hSurface)
{
	CisSurface *pSurface = (CisSurface*)hSurface;

	if(!pSurface)
	{
		RETURN_ERROR_PARAM(1, ClientDE::DeleteSurface, DE_ERROR, "(null surface)");
	}

	if(!g_pCisRenderStruct)
	{
		RETURN_ERROR_PARAM(1, ClientDE::DeleteSurface, DE_ERROR, "(renderer not initialized)");
	}

	if(pSurface == &g_ScreenSurface)
	{
	}
	else
	{
		g_Surfaces.RemoveAt(pSurface);
		cis_DeleteSurfaceBackupBuffer(pSurface);
		cis_DeleteSurfaceBuffer(pSurface);
		sb_Free(&g_SurfaceBank, pSurface);
	}

	return LT_OK;
}

static void* cis_GetSurfaceUserData(HSURFACE hSurf)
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

static void cis_SetSurfaceUserData(HSURFACE hSurf, void *pUserData)
{
	if(hSurf)
	{
		((CisSurface*)hSurf)->m_pUserData = pUserData;
	}
}

// OURS: body reconstructed from cis_GetPixel's LT1 conversion; Shogo Mac calls WordToColor here.
static inline HDECOLOR cis_ConvertWordToColor(WORD pixel)
{
 if(!g_pCisRenderStruct->GetBufferFormat())
  return (g_ColorScale5To8[pixel>>11]<<16) |
         (g_ColorScale5To8[(pixel>>6)&0x1f]<<8) |
          g_ColorScale5To8[pixel&0x1f];
 return (g_ColorScale5To8[pixel>>10]<<16) |
        (g_ColorScale5To8[(pixel>>5)&0x1f]<<8) |
         g_ColorScale5To8[pixel&0x1f];
}

DRESULT cis_GetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR *color)
{
    CisSurface *pSurface;
    WORD *pBuffer;
    WORD pixel;

    pSurface = (CisSurface*)hSurface;
    if(!pSurface || x >= pSurface->m_Width || y >= pSurface->m_Height)
        RETURN_ERROR(1, ClientDE::GetPixel, DE_INVALIDPARAMS);

    pBuffer = (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
    if(!pBuffer)
        RETURN_ERROR(1, ClientDE::GetPixel, DE_ERROR);

    pixel = pBuffer[y * pSurface->m_Pitch + x];
    *color = cis_ConvertWordToColor(pixel);

    g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);
    return LT_OK;
}

DRESULT cis_SetPixel(HSURFACE hSurface, DDWORD x, DDWORD y, HDECOLOR color)
{
    CisSurface *pSurface;
    WORD *pBuffer;

    pSurface = (CisSurface*)hSurface;
    if(!pSurface || x >= pSurface->m_Width || y >= pSurface->m_Height)
        RETURN_ERROR(1, ClientDE::GetPixel, DE_INVALIDPARAMS);

    pBuffer = (WORD*)g_pCisRenderStruct->LockSurface(pSurface->m_hBuffer);
    if(!pBuffer)
        RETURN_ERROR(1, ClientDE::GetPixel, DE_ERROR);

    pBuffer[y * pSurface->m_Pitch + x] = cis_ConvertColor(color);
    g_pCisRenderStruct->UnlockSurface(pSurface->m_hBuffer);
    return LT_OK;
}

static void cis_GetSurfaceDims(HSURFACE hSurf, DDWORD *pWidth, DDWORD *pHeight)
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

static DBOOL cis_DrawBitmapToSurface(HSURFACE hDest, char *pSourceBitmapName,
	DRect *pSrcRect, int destX, int destY)
{
	LoadedBitmap *pBitmap;
	CisSurface *pSurface;


	pSurface = (CisSurface*)hDest;
	if(!pSurface)
		return DFALSE;

	pBitmap = cis_LoadPcx(pSourceBitmapName);
	if(!pBitmap)
		return DFALSE;

	cis_InternalBitmapToSurface(pSurface, pBitmap, pSrcRect, destX, destY);
	pcx_Destroy(pBitmap);
	return DTRUE;
}

static DRESULT cis_DrawSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hTransColor, HDECOLOR hFillColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, DrawSurfaceSolidColor, LT_NOTINITIALIZED);

	g_TransparentColor.wVal = cis_ConvertColor(hTransColor);
	g_SolidColor.wVal = cis_ConvertColor(hFillColor);
	return cis_DoDrawSurfaceToSurface(hDest, hSrc, pSrcRect, destX, destY, cis_SolidColorDraw);
}

static DRESULT cis_DrawSurfaceMasked(HSURFACE hDest, HSURFACE hSrc, HSURFACE hMask,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, DrawSurfaceMasked, LT_NOTINITIALIZED);

	g_pMask = (CisSurface*)hMask;
	g_TransparentColor.wVal = cis_ConvertColor(hColor);
	return cis_DoDrawSurfaceToSurface(hDest, hSrc, pSrcRect, destX, destY, cis_MaskedDraw);
}

static DRESULT cis_DrawSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DRect *pSrcRect, int destX, int destY)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, DrawSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_DoDrawSurfaceToSurface(hDest, hSrc, pSrcRect, destX, destY, cis_OpaqueDraw);
}

static DRESULT cis_DrawSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DRect *pSrcRect, int destX, int destY, HDECOLOR hColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, DrawSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	g_TransparentColor.wVal = cis_ConvertColor(hColor);
	return cis_DoDrawSurfaceToSurface(hDest, hSrc, pSrcRect, destX, destY, cis_TransparentDraw);
}

static DRESULT cis_ScaleSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(4, ScaleSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_InternalScaleSurfaceToSurface(hDest, hSrc, pDestRect, pSrcRect, 1, DNULL, DNULL);
}

static DRESULT cis_ScaleSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect, HDECOLOR hColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, ScaleSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	cis_SetTransparentColor(hColor);
	return cis_InternalScaleSurfaceToSurface(hDest, hSrc, pDestRect, pSrcRect, 0, hColor, DNULL);
}

static DRESULT cis_ScaleSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DRect *pDestRect, DRect *pSrcRect, HDECOLOR hTransColor, HDECOLOR hFillColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, ScaleSurfaceToSurfaceSolidColor, LT_NOTINITIALIZED);

	return cis_InternalScaleSurfaceToSurface(hDest, hSrc, pDestRect, pSrcRect, 2, hTransColor, hFillColor);
}

static DRESULT cis_WarpSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc, DWarpPt *pCoords, int nCoords)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, WarpSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	return cis_InternalWarpSurfaceToSurface(hDest, hSrc, pCoords, nCoords, cis_DrawWarp);
}

static DRESULT cis_WarpSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, HDECOLOR hColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, WarpSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	cis_SetTransparentColor(hColor);
	return cis_InternalWarpSurfaceToSurface(hDest, hSrc, pCoords, nCoords, cis_DrawWarpTransparent);
}

static DRESULT cis_WarpSurfaceToSurfaceSolidColor(HSURFACE hDest, HSURFACE hSrc,
	DWarpPt *pCoords, int nCoords, HDECOLOR hTransColor, HDECOLOR hFillColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, WarpSurfaceToSurfaceSolidColor, LT_NOTINITIALIZED);

	cis_SetTransparentColor(hTransColor);
	cis_SetSolidColor(hFillColor);
	return cis_InternalWarpSurfaceToSurface(hDest, hSrc, pCoords, nCoords, cis_DrawWarpSolidColor);
}

static DRESULT cis_TransformSurfaceToSurface(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, TransformSurfaceToSurface, LT_NOTINITIALIZED);

	return cis_InternalTransformSurfaceToSurface(hDest, hSrc, pRotOrigin, destX, destY,
		angle, scaleX, scaleY, DFALSE, 0);
}

static DRESULT cis_TransformSurfaceToSurfaceTransparent(HSURFACE hDest, HSURFACE hSrc,
	DFloatPt *pRotOrigin, int destX, int destY, float angle, float scaleX, float scaleY,
	HDECOLOR hColor)
{
	if(!g_pCisRenderStruct)
		RETURN_ERROR(1, TransformSurfaceToSurfaceTransparent, LT_NOTINITIALIZED);

	cis_SetTransparentColor(hColor);
	return cis_InternalTransformSurfaceToSurface(hDest, hSrc, pRotOrigin, destX, destY,
		angle, scaleX, scaleY, DTRUE, hColor);
}

static DRESULT cis_FillRect(HSURFACE hDest,DRect *pRect,HDECOLOR hColor) {
 DRect theRect,tempRect;
 CisSurface *pDest=(CisSurface*)hDest;
 DDWORD pitch;
 if(!g_pCisRenderStruct) RETURN_ERROR(1,FillRect,LT_NOTINITIALIZED);
 WORD color=cis_ConvertColor(hColor);
 if(!pDest) RETURN_ERROR(1,FillRect,DE_INVALIDPARAMS);
 if(pRect) {
  tempRect.left=tempRect.top=0; tempRect.right=pDest->m_Width; tempRect.bottom=pDest->m_Height;
  int bIsInside=cis_RectIntersection((LTRect*)&theRect,(LTRect*)&tempRect,(LTRect*)pRect);
  if(!bIsInside) return LT_OK;
 } else { theRect.left=theRect.top=0; theRect.right=pDest->m_Width; theRect.bottom=pDest->m_Height; }
 WORD *pData=cis_LockSurface(pDest,pitch);
 if(pData)
 {
  DDWORD height=theRect.bottom-theRect.top;
  DDWORD width=theRect.right-theRect.left;
  WORD *pLine=pData+theRect.top*pitch+theRect.left;
  for(DDWORD y=0;y<height;y++)
  {
   WORD *pPos=pLine;
   WORD *pEnd=pLine+width; // OURS local name
   while(pPos<pEnd)
    *pPos++=color;
   pLine+=pitch;
  }
  cis_UnlockSurface(pDest);
  return LT_OK;
 }
 RETURN_ERROR(1,FillRect,LT_ERROR);
}

static DRESULT cis_GetEngineHook(char *pName,void **pData)
{
 if(stricmp(pName,"hwnd")==0) {
  *pData=g_ClientGlob.m_hMainWnd;
  return LT_OK;
 } else if(stricmp(pName,"cres_hinstance")==0) {
  return bm_GetInstanceHandle(g_ClientGlob.m_pClientMgr->m_hClientResourceModule,pData);
 }
 return LT_ERROR;
}

void cis_Init(ClientDE *pClientDE)
{
	DDWORD i;

	for(i=0; i < 32; i++)
		g_ColorScale5To8[i] = (DDWORD)(((float)i * g_SurfaceFloatColorScale_OURS) / 31.0f);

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

void cis_Term()
{
 cis_DeleteSurfaces();
 sb_Term(&g_SurfaceBank);
 tmgr_Term();
 g_pCisRenderStruct=DNULL;
}

BOOL cis_RendererIsHere(RenderStruct *pStruct)
{
	g_pCisRenderStruct = pStruct;

	g_ScreenSurface.m_Width = pStruct->m_Width;
	g_ScreenSurface.m_Height = pStruct->m_Height;

	if(!pStruct->GetBufferFormat())
	{
		g_CisRedRightShift = 3;
		g_CisRedLeftShift = 11;
		g_CisGreenRightShift = 2;
	}
	else
	{
		g_CisRedRightShift = 3;
		g_CisRedLeftShift = 10;
		g_CisGreenRightShift = 3;
	}
	g_CisGreenLeftShift = 5;
	g_CisBlueRightShift = 3;
	g_CisBlueLeftShift = 0;

	return cis_RestoreSurfaces();
}

BOOL cis_RendererGoingAway()
{
	BOOL bRet;

	bRet = cis_BackupSurfaces();
	g_pCisRenderStruct = DNULL;

	return bRet;
}

DDWORD cis_GetSurfaceMemory()
{
	GPOS pos;
	CisSurface *pSurface;
	DDWORD total;

	total = 0;
	for(pos=g_Surfaces; pos; )
	{
		pSurface = g_Surfaces.GetNext(pos);

		total += pSurface->m_Width * pSurface->m_Height * 2;
		if(pSurface->m_Flags & SURFFLAG_OPTIMIZED)
			total += pSurface->m_Width * pSurface->m_Height * 2;
	}

	return total;
}
