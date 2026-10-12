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

// OURS: CreateTiles body recovered from 0x1df4c (the 0x1df40 entry is a 3-stack-argument adapter).
// The source surface is 16-bit; each tile surface receives a converted 16-bit image.
int ours_CreateOptimizedTiles(RSurface *pSurface, TextureFormat *pFormatArg, uint32 transparentColor)
{
	DDSURFACEDESC2 sourceDesc;
	DDSURFACEDESC2 tileDesc;
	OptTiles *pTiles;
	OURS_TextureFormatView *pFormat;
	WORD *pSourceBits;
	WORD transparentPixel;
	int sourcePitchWords, tilePitchWords;
	uint32 tileX, tileY;
	int sourceX, sourceY, copyWidth, copyHeight, row;
	WORD *pSourceLine, *pDestinationLine;
	uint32 x;
	int shiftBase;
	WORD alphaMask;
	WORD pixel, packed;
	int red, green, blue;

	pTiles = (OptTiles*)pSurface->m_pTiles;
	pFormat = (OURS_TextureFormatView*)pFormatArg;
	transparentPixel = (WORD)transparentColor;
	shiftBase = g_bScreen555 ? 14 : 8;
	alphaMask = pFormat->m_Masks[3];

	memset(&sourceDesc, 0, sizeof(sourceDesc));
	sourceDesc.dwSize = sizeof(sourceDesc);
	if (pSurface->m_pSurface->Lock(NULL, &sourceDesc, 0x11, NULL) != DD_OK)
		return 0;

	pSourceBits = (WORD*)sourceDesc.lpSurface;
	sourcePitchWords = sourceDesc.lPitch >> 1;
	for (tileY = 0; tileY < pTiles->m_nTilesY; ++tileY)
	{
		sourceY = tileY * 128;
		copyHeight = (int)sourceDesc.dwHeight - sourceY;
		if (copyHeight > 128)
			copyHeight = 128;

		for (tileX = 0; tileX < pTiles->m_nTilesX; ++tileX)
		{
			OptTile *pTile = &pTiles->m_Tiles[tileY * pTiles->m_nTilesX + tileX];
			RECT sourceRect;

			sourceX = tileX * 128;
			copyWidth = (int)sourceDesc.dwWidth - sourceX;
			if (copyWidth > 128)
				copyWidth = 128;

			sourceRect.left = sourceX;
			sourceRect.top = sourceY;
			sourceRect.right = sourceX + copyWidth;
			sourceRect.bottom = sourceY + copyHeight;

			memset(&tileDesc, 0, sizeof(tileDesc));
			tileDesc.dwSize = sizeof(tileDesc);
			if (pTile->m_pSurface->Lock(NULL, &tileDesc, 0x21, NULL) != DD_OK)
			{
				pSurface->m_pSurface->Unlock(NULL);
				return 0;
			}

			// Native 0x1e0f5 copies the full local LTRB RECT to tile +0 after Lock succeeds.
			memcpy(&pTile->m_Rect, &sourceRect, sizeof(sourceRect));
			tilePitchWords = tileDesc.lPitch >> 1;
			pSourceLine = pSourceBits + sourceY * sourcePitchWords + sourceX;
			pDestinationLine = (WORD*)tileDesc.lpSurface;
			for (row = 0; row < (int)(sourceRect.bottom - sourceRect.top); ++row)
			{
				WORD *pIn = pSourceLine;
				WORD *pOut = pDestinationLine;
				for (x = 0; x < (uint32)copyWidth; ++x)
				{
					pixel = *pIn++;
					if (transparentColor != 0xffffffff && pixel == transparentPixel)
					{
						*pOut++ = 0;
					}
					else
					{
						red = ((pixel >> pFormat->m_Shifts[shiftBase + 0]) << pFormat->m_Shifts[shiftBase + 1]) & pFormat->m_Masks[0];
						green = ((pixel >> pFormat->m_Shifts[shiftBase + 2]) << pFormat->m_Shifts[shiftBase + 3]) & pFormat->m_Masks[1];
						blue = ((pixel >> pFormat->m_Shifts[shiftBase + 4]) << pFormat->m_Shifts[shiftBase + 5]) & pFormat->m_Masks[2];
						packed = (WORD)(red | green | blue | alphaMask);
						*pOut++ = packed;
					}
				}
				pSourceLine += sourcePitchWords;
				pDestinationLine += tilePitchWords;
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

static int OURS_Min(int a, int b)
{
	return a < b ? a : b;
}

static int OURS_Max(int a, int b)
{
	return a > b ? a : b;
}

static void OURS_SetScreenVertex(TLVertex *pVertex, float x, float y, float u, float v)
{
	pVertex->m_Vec.x = x;
	pVertex->m_Vec.y = y;
	pVertex->rhw = 1.0f;
	pVertex->color = 0xffffffff;
	pVertex->tu = u;
	pVertex->tv = v;
	// Native code explicitly stores X/Y, RHW, diffuse, and UV only.
}

// OURS: behavior recovered from the D3D-only body at 0x1e990.
void d3d_BlitToScreen3D(BlitRequest *pRequest)
{
	RSurface *pSurface = pRequest->m_hBuffer;
	OptTiles *pTiles = (OptTiles*)pSurface->m_pTiles;
	LTRect *pSourceRect = pRequest->m_pSrcRect;
	LTRect *pDestinationRect = pRequest->m_pDestRect;
	IDirect3DTexture2 *pOldTexture = NULL;
	int sourceWidth, sourceHeight, destinationWidth, destinationHeight;
	double screenScaleX, screenScaleY;
	int sourceX, sourceY;
	uint32 tileX, tileY;
	OptTile *pTile;
	int left, top, right, bottom;
	int nextX, nextY;
	double inverseTextureWidth, inverseTextureHeight;
	float screenLeft, screenTop, screenRight, screenBottom;
	float textureLeft, textureTop, textureRight, textureBottom;
	TLVertex vertices[4];

	if (!pTiles)
		return;

	sourceWidth = pSourceRect->right - pSourceRect->left;
	sourceHeight = pSourceRect->bottom - pSourceRect->top;
	destinationWidth = pDestinationRect->right - pDestinationRect->left;
	destinationHeight = pDestinationRect->bottom - pDestinationRect->top;
	screenScaleX = (double)destinationWidth / (double)sourceWidth;
	screenScaleY = (double)destinationHeight / (double)sourceHeight;

	// Native 0x1ea5a saves stage 0, then restores it at 0x1ecf4; no Release is observed.
	g_pD3DDevice->GetTexture(0, &pOldTexture);

	for (sourceX = pSourceRect->left; sourceX < pSourceRect->right; )
	{
		tileX = sourceX / 128;
		pTile = &pTiles->m_Tiles[tileX];
		nextX = OURS_Min(pSourceRect->right, sourceX + 128);
		nextX = OURS_Min(nextX, pTile->m_Rect.right);
		left = OURS_Max(sourceX, pTile->m_Rect.left);
		right = nextX;

		for (sourceY = pSourceRect->top; sourceY < pSourceRect->bottom; )
		{
			tileY = sourceY / 128;
			pTile = &pTiles->m_Tiles[tileY * pTiles->m_nTilesX + tileX];
			nextY = OURS_Min(pSourceRect->bottom, sourceY + 128);
			nextY = OURS_Min(nextY, pTile->m_Rect.bottom);
			top = OURS_Max(sourceY, pTile->m_Rect.top);
			bottom = nextY;

			if (left < right && top < bottom)
			{
				g_pD3DDevice->SetTexture(0, pTile->m_pTexture);
				inverseTextureWidth = 1.0 / (double)pTile->m_TextureWidth;
				inverseTextureHeight = 1.0 / (double)pTile->m_TextureHeight;

				screenLeft = (float)((double)pDestinationRect->left +
					(double)(left - pSourceRect->left) * screenScaleX);
				screenRight = (float)((double)pDestinationRect->left +
					(double)(right - pSourceRect->left) * screenScaleX);
				screenTop = (float)((double)pDestinationRect->top +
					(double)(top - pSourceRect->top) * screenScaleY);
				screenBottom = (float)((double)pDestinationRect->top +
					(double)(bottom - pSourceRect->top) * screenScaleY);

				// The native UV equations have no observed half-texel term.
				textureLeft = (float)((double)(left - pTile->m_Rect.left) * inverseTextureWidth);
				textureRight = (float)((double)(right - pTile->m_Rect.left) * inverseTextureWidth);
				textureTop = (float)((double)(top - pTile->m_Rect.top) * inverseTextureHeight);
				textureBottom = (float)((double)(bottom - pTile->m_Rect.top) * inverseTextureHeight);

				// Native 0x1ecae uses FVF 0x1c4 (DX6 descriptor), not the older
				// vertex-type enum. Slot stores establish TL, TR, BR, BL fan order.
				OURS_SetScreenVertex(&vertices[0], screenLeft, screenTop, textureLeft, textureTop);
				OURS_SetScreenVertex(&vertices[1], screenRight, screenTop, textureRight, textureTop);
				OURS_SetScreenVertex(&vertices[2], screenRight, screenBottom, textureRight, textureBottom);
				OURS_SetScreenVertex(&vertices[3], screenLeft, screenBottom, textureLeft, textureBottom);

				g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, TLVERTEX_FORMAT,
					vertices, 4, 0x1c);
			}

			sourceY = nextY;
		}
		sourceX = nextX;
	}

	g_pD3DDevice->SetTexture(0, pOldTexture);
}
