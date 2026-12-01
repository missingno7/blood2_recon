// Ordinary renderer-source-5 recovery source for optimized tiled surfaces.
// B2.1 d3d.ren: DestroyTiles 0x1ded0, CreateTiles adapter/body 0x1df40/0x1df4c,
// OptimizeSurface 0x1e3a0, BlitToScreen3D 0x1e990.
// OURS: written from the binary; the slot names are the Talon/Jupiter ones (sys/d3d/d3d_optimizedsurface.cpp, whose
// LT2 form draws through Direct3D7 textures: SIBLING_SOURCE_GUIDED for the shape only). LT1: an RSurface's optimized copy
// is a grid of tiles, each holding a DirectDraw surface and its IDirect3DTexture2 interface; optimized 2D turns off the
// Z buffer, switches the texture filters to point sampling when the filtering variables allow it and enables alpha
// blending (IDirect3DDevice3 render states / texture stage states).
#include "r_slots.h"
#include "renderer_jupiter/3d_ops.h"
#include <stddef.h>
#include <string.h>

// OURS: measured layout of the optimized copy held by RSurface::m_pTiles (+0x84).
struct OptTile
{
	RECT				m_Rect;				// +0x00: source-space LTRB, written by CreateTiles
	uint32				m_TextureWidth;	// +0x10: allocated texture width
	uint32				m_TextureHeight;	// +0x14: allocated texture height
	LPDIRECT3DTEXTURE2	m_pTexture;		// +0x18
	LPDIRECTDRAWSURFACE4	m_pSurface;		// +0x1c
};

struct OptTiles
{
	uint32				m_nTilesX;			// +0x00
	uint32				m_nTilesY;			// +0x04
	OptTile				m_Tiles[1];			// +0x08
};

typedef char OURS_OptTileSizeCheck[(sizeof(OptTile) == 0x20) ? 1 : -1];
typedef char OURS_OptTilesHeaderCheck[(offsetof(OptTiles, m_Tiles) == 8) ? 1 : -1];

// The original TextureFormat tag is private to d3d_texture.cpp. Keep its external array
// declaration type-compatible, and access only the measured fields through this OURS view.
struct TextureFormat;
extern TextureFormat *g_TextureFormats[5];	// 0x1005356c, d3d_texture.cpp

struct OURS_TextureFormatView
{
	DLink			m_Link;
	DDPIXELFORMAT	m_PF;
	uint32			m_RBits;
	uint32			m_GBits;
	uint32			m_BBits;
	uint32			m_ABits;
	int				m_Shifts[20];
	WORD			m_Masks[4];
	int				m_b1555;
	int				m_b565;
};

typedef char OURS_TextureFormatSizeCheck[(sizeof(OURS_TextureFormatView) == 0x9c) ? 1 : -1];
typedef char OURS_TextureFormatPFOffsetCheck[(offsetof(OURS_TextureFormatView, m_PF) == 0x0c) ? 1 : -1];
typedef char OURS_TextureFormatShiftOffsetCheck[(offsetof(OURS_TextureFormatView, m_Shifts) == 0x3c) ? 1 : -1];
typedef char OURS_TextureFormatMaskOffsetCheck[(offsetof(OURS_TextureFormatView, m_Masks) == 0x8c) ? 1 : -1];

// Existing g_DeviceCaps record as declared by d3d_init.cpp and d3d_extra_consolevars.cpp.
struct D3DDeviceCaps
{
	int				m_bSrcBlendSrcColor;
	int				m_bDestBlendSrcAlpha;
	int				m_bTexBlendAdd;
	int				m_bTexBlendModulate;
	int				m_bDither;
	int				m_bDrawPrimTLVertex;
	int				m_bTexVideoMemory;
	int				m_bTexSystemMemory;
	int				m_bTexNonLocalVidMem;
	int				m_ZBufferBitDepth;
	int				m_RenderBitDepth;
	DWORD			m_TextureMemory;
	DWORD			m_VideoMemory;
	D3DDEVICEDESC	m_Desc;
	D3DPRIMCAPS		m_TriCaps;
};
extern D3DDeviceCaps g_DeviceCaps;			// 0x100530a4, d3d_init.cpp
typedef char OURS_TextureCapsOffsetCheck[(offsetof(D3DDeviceCaps, m_TriCaps) + offsetof(D3DPRIMCAPS, dwTextureCaps) == 0x150) ? 1 : -1];
// RConVar OptimizeSurfaces: B2 0x4e2c0 -> int0x52c2c, SDK0x442ac -> int0x48c1c; default0.
extern int g_CV_OptimizeSurfaces; // Common convar provider owns native linked storage.

extern int		g_bNoBilinear;			// 0x10052c5c (ours)
extern int		g_CV_Bilinear;			// 0x10052b54 (ours: the "Bilinear" console variable)

void d3d_SetTextureStates2D();			// 0x10016750 (ours)

void d3d_DestroyTiles(RSurface *pSurface)
{
	uint32 i, nTiles;
	OptTile *pTile;

	if(pSurface->m_pTiles)
	{
		nTiles = ((OptTiles*)pSurface->m_pTiles)->m_nTilesX * ((OptTiles*)pSurface->m_pTiles)->m_nTilesY;
		for(i=0; i < nTiles; i++)
		{
			pTile = &((OptTiles*)pSurface->m_pTiles)->m_Tiles[i];

			if(pTile->m_pTexture)
				pTile->m_pTexture->Release();

			if(pTile->m_pSurface)
				pTile->m_pSurface->Release();
		}

		dfree(pSurface->m_pTiles);
		pSurface->m_pTiles = 0;
	}
}

void d3d_DeoptimizeSurface(RSurface *pSurface)
{
	if(pSurface)
					d3d_DestroyTiles(pSurface);
		}

int d3d_StartOptimized2D()
{
	if(!g_pD3DDevice || !g_bIn3D)
		return 0;

	if(g_bInOptimized2D)
		return 1;

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, FALSE);
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);

	if(!g_bNoBilinear && g_CV_Bilinear)
	{
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_POINT);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_POINT);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
	}

	d3d_SetTextureStates2D();
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
	g_bInOptimized2D = 1;
	return 1;
}

void d3d_EndOptimized2D()
{
	if(!g_pD3DDevice || !g_bIn3D)
		return;

	if(!g_bInOptimized2D)
		return;

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, TRUE);
	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);

	if(!g_bNoBilinear && g_CV_Bilinear)
	{
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, D3DTFN_LINEAR);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, D3DTFG_LINEAR);
		g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
	}

	g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
	g_bInOptimized2D = 0;
}

DBOOL d3d_IsInOptimized2D()
{
	return g_bInOptimized2D;
}

// Back-evolved from the Talon d3d_FillSurfaceTiles (SIBLING_SOURCE_GUIDED: lock the source, then per tile (x outer,
// y inner) lock, set the source rectangle and convert). LT1 converts the 16-bit source itself with the destination
// format's shift/mask set for the screen layout instead of FormatMgr, and one surface description serves both locks.
// OURS: both pixel-loop postdecrement conditions and the keyed iterator order are supported by the SDK native
// instructions. UNPROVEN retail: the opaque loop still retains an extra postdecrement result; this changes
// its register/branch schedule. The original spelling is unresolved. Shift pairs load second-first as in native.
int ours_CreateOptimizedTiles(RSurface *pSurface, TextureFormat *pDestFormat, uint32 transparentColor)
{
	OURS_TextureFormatView *pFormat = (OURS_TextureFormatView*)pDestFormat;
	int rShiftR, rShiftL, gShiftR, gShiftL, bShiftR, bShiftL;
	uint32 transparentPixel, alphaMask;
	RECT rect;
	DDSURFACEDESC2 desc;
	WORD *pSrcData, *pSrcLine, *pDestLine, *pSrc, *pDest;
	long srcPitch, destPitch;
	uint32 x, y, nPixels;
	int nRows, pixel;

	// The destination format's conversion shifts for the screen layout.
	if (g_bScreen555 == 1)
	{
		rShiftL = pFormat->m_Shifts[15];
		rShiftR = pFormat->m_Shifts[14];
		gShiftL = pFormat->m_Shifts[17];
		gShiftR = pFormat->m_Shifts[16];
		bShiftL = pFormat->m_Shifts[19];
		bShiftR = pFormat->m_Shifts[18];
	}
	else
	{
		rShiftL = pFormat->m_Shifts[9];
		rShiftR = pFormat->m_Shifts[8];
		gShiftL = pFormat->m_Shifts[11];
		gShiftR = pFormat->m_Shifts[10];
		bShiftL = pFormat->m_Shifts[13];
		bShiftR = pFormat->m_Shifts[12];
	}
	alphaMask = pFormat->m_Masks[3];
	transparentPixel = transparentColor & 0xFFFF;

	// Convert the data over..
	memset(&desc, 0, sizeof(desc));
	desc.dwSize = sizeof(desc);
	if (pSurface->m_pSurface->Lock(NULL, &desc, DDLOCK_WAIT | DDLOCK_READONLY, NULL) != DD_OK)
		return 0;

	srcPitch = desc.lPitch >> 1;
	pSrcData = (WORD*)desc.lpSurface;

	for (x = 0; x < ((OptTiles*)pSurface->m_pTiles)->m_nTilesX; x++)
	{
		for (y = 0; y < ((OptTiles*)pSurface->m_pTiles)->m_nTilesY; y++)
		{
			OptTile *pTile = &((OptTiles*)pSurface->m_pTiles)->m_Tiles[y * ((OptTiles*)pSurface->m_pTiles)->m_nTilesX + x];

			memset(&desc, 0, sizeof(desc));
			desc.dwSize = sizeof(desc);
			if (pTile->m_pSurface->Lock(NULL, &desc, DDLOCK_WAIT | DDLOCK_WRITEONLY, NULL) != DD_OK)
			{
				pSurface->m_pSurface->Unlock(NULL);
				return 0;
			}

			destPitch = desc.lPitch >> 1;
			pDestLine = (WORD*)desc.lpSurface;

			rect.left = x * 128;
			rect.right = rect.left + 128;
			if (rect.right > (int)pSurface->m_Desc.dwWidth)
				rect.right = pSurface->m_Desc.dwWidth;
			rect.top = y * 128;
			rect.bottom = rect.top + 128;
			if (rect.bottom > (int)pSurface->m_Desc.dwHeight)
				rect.bottom = pSurface->m_Desc.dwHeight;
			memcpy(&pTile->m_Rect, &rect, sizeof(rect));

			pSrcLine = &pSrcData[rect.top * srcPitch + rect.left];
			nRows = rect.bottom - rect.top;
			while (nRows--)
			{
				nPixels = rect.right - rect.left;
				pSrc = pSrcLine;
				pDest = pDestLine;
				if (transparentColor == 0xFFFFFFFF)
				{
					while (nPixels--)
					{
						pixel = *pSrc++;
						*pDest++ = (WORD)(((pixel >> rShiftR) << rShiftL) & pFormat->m_Masks[0] |
							((pixel >> gShiftR) << gShiftL) & pFormat->m_Masks[1] |
							((pixel >> bShiftR) << bShiftL) & pFormat->m_Masks[2] | alphaMask);
					}
				}
				else
				{
					while (nPixels--)
					{
						pixel = *pSrc;
						if (pixel == transparentPixel)
							*pDest = 0;
						else
							*pDest = (WORD)(((pixel >> rShiftR) << rShiftL) & pFormat->m_Masks[0] |
								((pixel >> gShiftR) << gShiftL) & pFormat->m_Masks[1] |
								((pixel >> bShiftR) << bShiftL) & pFormat->m_Masks[2] | alphaMask);
						pDest++;
						pSrc++;
					}
				}
				pSrcLine += srcPitch;
				pDestLine += destPitch;
			}

			pTile->m_pSurface->Unlock(NULL);
		}
	}

	pSurface->m_pSurface->Unlock(NULL);
	return 1;
}

// LT1 tile sizes: the Jupiter table (static uint32 g_ValidTileSizes[] = {2..64}) with 128 added (0x1004e900,
// 7 entries; 128-pixel tiles).
static uint32 g_ValidTileSizes[] = {2, 4, 8, 16, 32, 64, 128};
#define NUM_VALIDTILESIZES (sizeof(g_ValidTileSizes) / sizeof(g_ValidTileSizes[0]))

// Jupiter d3d_GetValidTileSize; static here (inlined by both loops, no out-of-line copy in d3d.ren).
static uint32 d3d_GetValidTileSize(uint32 size)
{
	for (uint32 i=0; i < NUM_VALIDTILESIZES; ++i) {
		if (size < g_ValidTileSizes[i]) {
			return g_ValidTileSizes[i]; } }
	return g_ValidTileSizes[NUM_VALIDTILESIZES-1];
}

// Back-evolved from the Jupiter/Talon d3d_OptimizeSurface (SIBLING_SOURCE_GUIDED): LT1 has 128-pixel tiles, a
// DirectDraw surface plus its IDirect3DTexture2 interface per tile, and no last-transparent-colour field.
int d3d_OptimizeSurface(RSurface *pSurface, uint32 transparentColor)
{
	uint32 x, y, tileXSize, tileYSize;
	uint32 nTilesX, nTilesY;
	TextureFormat *pFormat;
	OptTile *pTile;
	DDSURFACEDESC2 desc;

	if (!pSurface || !g_CV_OptimizeSurfaces || (g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY))
		return 0;

	// Do we have a texture format we can use?
	pFormat = g_TextureFormats[3];
	if (!pFormat)
		return 0;

	// Create the tiles if there aren't any yet.
	if (!pSurface->m_pTiles)
	{
		// How many tiles do we need?
		nTilesX = pSurface->m_Desc.dwWidth >> 7;
		nTilesY = pSurface->m_Desc.dwHeight >> 7;
		if ((nTilesX << 7) != pSurface->m_Desc.dwWidth)
			nTilesX++;
		if ((nTilesY << 7) != pSurface->m_Desc.dwHeight)
			nTilesY++;

		if (nTilesX == 0 && nTilesY == 0)
			return 0;

		// allocate the memory and setup the tile holder
		pSurface->m_pTiles = dalloc_z(sizeof(OptTiles) + sizeof(OptTile) * ((nTilesX * nTilesY) - 1));
		if (!pSurface->m_pTiles)
			return 0;

		((OptTiles*)pSurface->m_pTiles)->m_nTilesX = nTilesX;
		((OptTiles*)pSurface->m_pTiles)->m_nTilesY = nTilesY;

		// now go through each tile and setup the dimensions
		for (x = 0; x < nTilesX; ++x)
		{
			tileXSize = pSurface->m_Desc.dwWidth - x * 128;
			tileXSize = d3d_GetValidTileSize(tileXSize);

			for (y = 0; y < nTilesY; ++y)
			{
				tileYSize = pSurface->m_Desc.dwHeight - y * 128;
				tileYSize = d3d_GetValidTileSize(tileYSize);

				pTile = &((OptTiles*)pSurface->m_pTiles)->m_Tiles[y * nTilesX + x];

				// handle square textures
				if (g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY)
				{
					pTile->m_TextureWidth = DMAX(tileXSize, tileYSize);
					pTile->m_TextureHeight = DMAX(tileXSize, tileYSize);
				}
				else
				{
					pTile->m_TextureWidth = tileXSize;
					pTile->m_TextureHeight = tileYSize;
				}

				// Create the texture surface.
				memset(&desc, 0, sizeof(desc));
				desc.dwSize = sizeof(desc);
				desc.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
				desc.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
				desc.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE;
				desc.dwWidth = pTile->m_TextureWidth;
				desc.dwHeight = pTile->m_TextureHeight;
				memcpy(&desc.ddpfPixelFormat, &((OURS_TextureFormatView*)pFormat)->m_PF, sizeof(DDPIXELFORMAT));
				if (g_pDirectDraw->CreateSurface(&desc, &pTile->m_pSurface, NULL) != DD_OK)
				{
					d3d_DestroyTiles(pSurface);
					return 0;
				}

				if (pTile->m_pSurface->QueryInterface(IID_IDirect3DTexture2, (void**)&pTile->m_pTexture) != DD_OK)
				{
					d3d_DestroyTiles(pSurface);
					return 0;
				}
			}
		}
	}

	// Convert the data.
	if (!ours_CreateOptimizedTiles(pSurface, pFormat, transparentColor))
	{
		d3d_DestroyTiles(pSurface);
		return 0;
	}

	return 1;
}

// Back-evolved from the Talon d3d_BlitToScreen3D (SIBLING_SOURCE_GUIDED: x in tile steps with a do/while, a
// triangle fan per tile). LT1 steps 128 pixels, has no surface alpha, colour state, transparent-colour re-optimize,
// fill-convention bias or InvalidateRect, and draws through IDirect3DDevice3::DrawPrimitive.
// OURS: direct XYZ fields plus the unit-local UV helper reproduce the observed device/depth load order.
// The original helper name and exact source spelling are unknown; this is an ordinary C++ representation.
// OURS: unit-local texture-coordinate output boundary.
inline void OURS_BlitUV(TLVertex *p,float u,float v) { p->tu=u;p->tv=v; }

void d3d_BlitToScreen3D(BlitRequest *pRequest)
{
	RSurface *pRSurface = pRequest->m_hBuffer;
	OptTiles *pTiles = (OptTiles*)pRSurface->m_pTiles;
	if (!pTiles)
		return;

	LTRect *pSrcRect = pRequest->m_pSrcRect;
	float srcRectWidth = (float)(pSrcRect->right - pSrcRect->left);
	float srcRectHeight = (float)(pSrcRect->bottom - pSrcRect->top);

	LTRect *pDestRect = pRequest->m_pDestRect;
	float destRectWidth = (float)(pDestRect->right - pDestRect->left);
	float destRectHeight = (float)(pDestRect->bottom - pDestRect->top);

	// Init default stuff in the verts.
	TLVertex verts[4];
	verts[0].color = verts[1].color = verts[2].color = verts[3].color = 0xFFFFFFFF;
	verts[0].rhw = verts[1].rhw = verts[2].rhw = verts[3].rhw = 1.0f;

	// Remember the previous texture in there.
	IDirect3DTexture2 *pOldTexture = NULL;
	g_pD3DDevice->GetTexture(0, &pOldTexture);

	// Draw each tile.
	int x, y, nextX, nextY;
	x = pSrcRect->left;
	if (x < pSrcRect->right)
	do
	{
		int nTileX = x / 128;
		OptTile *pColTile = &pTiles->m_Tiles[nTileX];
		nextX = DMIN(pColTile->m_Rect.right, DMIN(x + 128, pSrcRect->right));

		for (y = pSrcRect->top; y < pSrcRect->bottom; y = nextY)
		{
			OptTile *pTile = &pTiles->m_Tiles[(y / 128) * pTiles->m_nTilesX + nTileX];
			nextY = DMIN(pTile->m_Rect.bottom, DMIN(y + 128, pSrcRect->bottom));

			float destLeft = ((float)(x - pSrcRect->left) / srcRectWidth) * destRectWidth + (float)pDestRect->left;
			float destRight = ((float)(nextX - pSrcRect->left) / srcRectWidth) * destRectWidth + (float)pDestRect->left;
			float destTop = ((float)(y - pSrcRect->top) / srcRectHeight) * destRectHeight + (float)pDestRect->top;
			float destBottom = ((float)(nextY - pSrcRect->top) / srcRectHeight) * destRectHeight + (float)pDestRect->top;

			float tDestLeft = (float)(x - pTile->m_Rect.left) / (float)pTile->m_TextureWidth;
			float tDestRight = (float)(nextX - pTile->m_Rect.left) / (float)pTile->m_TextureWidth;
			float tDestTop = (float)(y - pTile->m_Rect.top) / (float)pTile->m_TextureHeight;
			float tDestBottom = (float)(nextY - pTile->m_Rect.top) / (float)pTile->m_TextureHeight;

			// Draw the poly!
			verts[0].m_Vec.x = destLeft;
			verts[0].m_Vec.y = destTop;
			verts[0].m_Vec.z = 1.0f;
			verts[1].m_Vec.x = destRight;
			verts[1].m_Vec.y = destTop;
			verts[1].m_Vec.z = 1.0f;
			verts[2].m_Vec.x = destRight;
			verts[2].m_Vec.y = destBottom;
			verts[2].m_Vec.z = 1.0f;
			verts[3].m_Vec.x = destLeft;
			verts[3].m_Vec.y = destBottom;
			verts[3].m_Vec.z = 1.0f;

			OURS_BlitUV(&verts[0],tDestLeft,tDestTop);
			OURS_BlitUV(&verts[1],tDestRight,tDestTop);
			OURS_BlitUV(&verts[2],tDestRight,tDestBottom);
			OURS_BlitUV(&verts[3],tDestLeft,tDestBottom);

			g_pD3DDevice->SetTexture(0, pTile->m_pTexture);
			g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, TLVERTEX_FORMAT, verts, 4, 0x1c);
		}

		x = nextX;
	} while (x < pSrcRect->right);

	g_pD3DDevice->SetTexture(0, pOldTexture);
}
