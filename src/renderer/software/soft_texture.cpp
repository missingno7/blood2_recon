// Blood II reconstruction -- LT1 software renderer: texture unit, the release side (slots UnbindTexture and
// QueryDeletePalette, the texture-data free helper) and the current-texture setters, the palette-table release.
// Soft.ren 2.1 texture setup and lifecycle, with counterparts in SDK 24.2a (see the manifest).
// The Shogo Mac software renderer calls this unit
// soft_texture.cpp (its traceback names r_SetTexture, r_SetTexturePolygon, r_DisableTexture,
// r_FreePaletteTables, dl_InitList/dl_RemoveAt in this unit: SIBLING_SYMBOL, docs/sibling_symbols.md); our names keep
// the d3d_ prefix of the slot functions.
// OURS: written from the binary. UnbindTexture and the helper are the compiler-pin shapes (recon/renderer_pin/
// soft_slots.c: -Qip gives the helper its register entry 0x255c4); the converted texture is a dalloc'ed block linked
// into g_Textures through a DLink at its start, palettes keep their texture lists the same way (DLink at +0x4000 of the
// converted palette). Layouts and names ours.
#include "r_slots.h"
#include "r_shared_texture.h"
#include "r_texture_data.h"
#include "soft_raster.h"
#include <math.h>
#include <string.h>
#include "counter.h"		// the engine's counter.h (recon/engine/DE/win): Counter

// A palette as the engine's DEPalette_t hands it out (GetPaletteColours).
struct RPaletteColor
{
	uint8			m_Unused, r, g, b;
};

// The converted palette (dalloc 0x4010): 32 brightness ramps of the 256 colours in the screen's 16-bit format.
struct PaletteTable_t
{
	WORD			m_Ramps[32][256];		// +0x0000 [0] darkest .. [31] full colour
	DLink			m_Link;					// +0x4000 in g_PaletteTables
	DEPalette_t		*m_pPalette;			// +0x400c
};

// The sentinels are already self-linked in the retail image's data section.
DECLARE_DLIST(g_PaletteTables)
DECLARE_DLINK(g_Textures)
extern void				*g_MipData[4];			// 0x10037af0 (ours)
extern int				g_CV_BrightRamps;		// 0x1003bae4 "BrightRamps"
extern float			g_CV_SoftBrightScale;	// 0x1003bb30 "SoftBrightScale"
float					g_LastBrightScale = 1.0f;		// 0x10037b1c (ours)


void r_FreeTexture(SoftTexture_t *pTexture)
{
	if(pTexture)
	{
		if(pTexture->m_Link.m_pData)
			dl_Remove(&pTexture->m_Link);

		if(g_pCurTexture && g_pCurTexture->m_pTexture == pTexture)
		{
			g_pCurTexture->m_pTexture = 0;
			g_pCurTexture = 0;
		}

		if(pTexture->m_pShared)
			pTexture->m_pShared->m_pRenderData = 0;

		dfree(pTexture);
	}
}

void d3d_UnbindTexture(SharedTexture *pTexture)
{
	if(pTexture->m_pRenderData)
		r_FreeTexture(pTexture->m_pRenderData);
}

int d3d_QueryDeletePalette(DEPalette_t *pPalette)
{
	char *pConverted;
	DLink *pCur, *pNext;
	SoftTexture_t *pTexture;

	pConverted = (char*)g_pStruct->GetPaletteUnknown(pPalette);
	if(pConverted)
	{
		pCur = g_Textures.m_pNext;
		while(pCur != &g_Textures)
		{
			pNext = pCur->m_pNext;
			pTexture = (SoftTexture_t*)pCur->m_pData;
			if(pTexture->m_pPalette && pConverted == pTexture->m_pPalette)
				r_FreeTexture(pTexture);
			pCur = pNext;
		}

		dl_RemoveAt(&g_PaletteTables, (DLink*)(pConverted + 0x4000));
		dfree(pConverted);
	}

	return 1;
}

// The polygon of the span drawers (ours: only the texture fields).
struct SLPolygon
{
	uint32			m_Unknown00[16];
	SoftTexture_t		*m_pTexture;			// +0x40
	int				m_MipLevel;				// +0x44
};

#define TEXMIN(a, b)	((a) < (b) ? (a) : (b))

int d3d_SetTexture(SharedTexture *pTexture, int nUnused, int iMipmap)
{
	g_pCurTexture = 0;
	if(!pTexture)
		return 0;

	g_CurTexture.m_pTexture = pTexture->m_pRenderData;
	if(!g_CurTexture.m_pTexture)
		return 0;

	if(iMipmap >= g_CurTexture.m_pTexture->m_nMipmaps)
		iMipmap = g_CurTexture.m_pTexture->m_nMipmaps - 1;

	g_CurTexture.m_MipLevel = iMipmap;
	g_pCurTexture = &g_CurTexture;
	g_CurTexture.m_pData = g_CurTexture.m_pData2 = g_MipData[iMipmap];
	return 1;
}

int d3d_SetTexturePolygon(SLPolygon *pPoly, SharedTexture *pTexture, int nUnused, int iMipmap)
{
	int iLevel;

	if(!pPoly || !pTexture)
		return 0;

	pPoly->m_pTexture = pTexture->m_pRenderData;
	iLevel = TEXMIN(iMipmap, pPoly->m_pTexture->m_nMipmaps - 1);
	if(!pPoly->m_pTexture)
		return 0;

	g_CurTexture.m_pData = g_CurTexture.m_pData2 = g_MipData[iLevel];
	pPoly->m_MipLevel = iLevel;
	return 1;
}

void d3d_DisableTexture()
{
	g_pCurTexture = 0;
}

void d3d_FreePaletteTables()
{
	DLink *pCur, *pNext;
	char *pTable;

	pCur = g_PaletteTables.m_Head.m_pNext;
	while(pCur != &g_PaletteTables.m_Head)
	{
		pNext = pCur->m_pNext;
		pTable = (char*)pCur->m_pData;
		g_pStruct->SetPaletteUnknown(*(DEPalette_t**)(pTable + 0x400c), 0);
		dfree(pTable);
		pCur = pNext;
	}

	dl_InitList(&g_PaletteTables);
}

// Builds the 32 brightness ramps of a palette (Shogo Linux / Mac name r_CalcRamps). With BrightRamps every ramp is the
// full colour (the green channel is taken from the blue byte there, as in the binary).
// SDK 22258 and 22279 mask the components to WORD before shifting.
// The two RGB arrays follow the 12-byte strides in both the Mac and PE loops.
static void r_CalcRamps(PaletteTable_t *pTable, RPaletteColor *pColors)
{
	Counter cnt;
	int i, j, level;
	uint32 r, g, b;
	float scale, f;
	struct ours_RGB { int r, g, b; } color[256], delta[256];
	int rShift, gShift, bShift, rMask, gMask;
	WORD *pOut;

	cnt_StartCounter(&cnt);
	if(g_bScreen555 == 1)
	{
		rShift = 7;
		gShift = 2;
		bShift = 3;
		rMask = 0x7C00;
		gMask = 0x3E0;
	}
	else
	{
		rShift = 8;
		gShift = 3;
		bShift = 3;
		rMask = 0xF800;
		gMask = 0x7E0;
	}

	if(g_CV_BrightRamps)
	{
		for(i=0; i < 32; i++)
		{
			pOut = pTable->m_Ramps[i];
			for(j=0; j < 256; j++)
			{
				pOut[j] = (WORD)((((WORD)pColors[j].r << rShift) & rMask) |
					(((WORD)pColors[j].b << gShift) & gMask) | ((WORD)pColors[j].b >> bShift));
			}
		}
		return;
	}

	scale = g_CV_SoftBrightScale * (1.0f / 765.0f);
	for(i=0; i < 256; i++)
	{
		r = pColors[i].r;
		g = pColors[i].g;
		b = pColors[i].b;
		f = (float)(int)(765 - (r + g + b)) * scale;
		if(f < 1.0f)
			f = 1.0f;
		f *= 256.0f;
		color[i].g = (uint32)((float)g * f);
		color[i].r = (uint32)((float)r * f);
		color[i].b = (uint32)((float)b * f);
	}

	for(i=0; i < 256; i++)
	{
		delta[i].r = -color[i].r >> 5;
		delta[i].g = -color[i].g >> 5;
		delta[i].b = -color[i].b >> 5;
	}

	for(level=0; level < 32; level++)
	{
		pOut = pTable->m_Ramps[31 - level];
		for(i=0; i < 256; i++)
		{
			r = (WORD)(color[i].r >> 8);
			g = (WORD)(color[i].g >> 8);
			b = (WORD)(color[i].b >> 8);
			if((int)r > 255)
				r = 255;
			if((int)g > 255)
				g = 255;
			if((int)b > 255)
				b = 255;

			*pOut++ = (WORD)(((r << rShift) & rMask) | ((g << gShift) & gMask) | ((int)b >> bShift));
		}

		// PE 25d8e advances by three from -738. Linux 3bb72 also stops after entry 245.
		for(i=0; i < 246; i++)
		{
			color[i].r += delta[i].r;
			color[i].g += delta[i].g;
			color[i].b += delta[i].b;
		}
	}

	AddDebugMessage(2, "Created palette lookup %d in %lu ticks.", g_PaletteTables.m_nElements, cnt_EndCounter(&cnt));
}

// The converted palette of a DEPalette_t, created on first use (Shogo Linux / Mac name r_GetPaletteTable).
static PaletteTable_t *r_GetPaletteTable(DEPalette_t *pPalette)
{
	PaletteTable_t *pTable;
	RPaletteColor *pColors;

	pTable = (PaletteTable_t*)g_pStruct->GetPaletteUnknown(pPalette);
	if(!pTable)
	{
		pColors = (RPaletteColor*)g_pStruct->GetPaletteColours(pPalette);
		if(!pColors)
			return 0;

		pTable = (PaletteTable_t*)dalloc(sizeof(PaletteTable_t));
		if(!pTable)
			return 0;

		r_CalcRamps(pTable, pColors);
		g_pStruct->SetPaletteUnknown(pPalette, pTable);
		dl_AddHead(&g_PaletteTables, &pTable->m_Link, pTable);
		pTable->m_pPalette = pPalette;
	}

	return pTable;
}

// Retail 251df and 25433 add the row to the source before indexing x.
// The destination is a 4x4 tile, then a pixel inside the tile. The same
// terms occur in g_TileRowOffsets and g_TileOffsets below.
#define ours_TileAddress(dest, x, y, shift) \
	((dest) + (((x) >> 2) << 4) + ((x) & 3) + ((y) & 3) * 4 + (((y) >> 2) << (shift)))

// Create and convert are separate in Shogo Linux/Mac and inlined into the
// retail Windows BindTexture slot.
// Windows preserves the alpha cutoff before the palette lookup and the mip
// count across conversion (24ff8, 2556f). The helper parameters are inferred.
static inline void r_ConvertTextureData(SoftTexture_t *pTex, TextureData_t *pData, int alphaRef, uint32 nMips)
{
	uint8 *pDest, *pSrc, *pAlpha, *pCopyDest;
	uint32 iMip, x, y, alphaSum;
	uint8 shift, a;

	pTex->m_AlphaRef = 15;
	pDest = (uint8*)(pTex + 1);
	for(iMip=0; iMip < nMips; iMip++)
	{
		pTex->m_Mips[iMip].m_pData = pDest;
		pTex->m_Mips[iMip].m_Width = pData->m_Mips[iMip].m_Width;
		pTex->m_Mips[iMip].m_Height = pData->m_Mips[iMip].m_Height;
		pAlpha = pData->m_Mips[iMip].m_AlphaData;
		pSrc = pData->m_Mips[iMip].m_Data;
		pCopyDest = pTex->m_Mips[iMip].m_pData;
		if(pAlpha)
		{
			shift = g_nShiftTable[pTex->m_Mips[iMip].m_Width * 4];
			alphaSum = 0;

			for(y=0; y < pData->m_Mips[iMip].m_Height; y++)
			{
				uint8 *pAlphaRow = pAlpha;
				for(x=0; x < pTex->m_Mips[iMip].m_Width; x++)
				{
					a = *pAlphaRow & 0xF;
					alphaSum += a;
					if(a < alphaRef)
						*ours_TileAddress(pCopyDest, x, y, shift) = 0;
					else
						*ours_TileAddress(pCopyDest, x, y, shift) = (pSrc + y * pTex->m_Mips[iMip].m_Width)[x];

					++x;
					a = *pAlphaRow >> 4;
					alphaSum += a;
					if(a < alphaRef)
						*ours_TileAddress(pCopyDest, x, y, shift) = 0;
					else
						*ours_TileAddress(pCopyDest, x, y, shift) = (pSrc + y * pTex->m_Mips[iMip].m_Width)[x];
					++pAlphaRow;
				}
				pAlpha += pData->m_Mips[iMip].m_Width >> 1;
			}

			if(iMip == 0)
			{
				pTex->m_AlphaRef = alphaSum / (pTex->m_Mips[iMip].m_Width * pTex->m_Mips[iMip].m_Height);
				if(pData->m_AlphaAverage)
				{
					pTex->m_AlphaRef = DCLAMP(pData->m_AlphaAverage, 0, 15);
				}
			}
		}
		else
		{
			if(pTex->m_Mips[iMip].m_Width < 4 || pTex->m_Mips[iMip].m_Height < 4)
			{
				for(y=0; y < pData->m_Mips[iMip].m_Height; y++)
				{
					memcpy(pCopyDest, pSrc, pData->m_Mips[iMip].m_Width);
					pSrc += pData->m_Mips[iMip].m_Width;
					pCopyDest += pData->m_Mips[iMip].m_Pitch;
				}
			}
			else
			{
				shift = g_nShiftTable[pTex->m_Mips[iMip].m_Width * 4];
				for(y=0; y < pData->m_Mips[iMip].m_Height; y++)
				{
					for(x=0; x < pTex->m_Mips[iMip].m_Width; x++)
						*ours_TileAddress(pCopyDest, x, y, shift) = (pSrc + y * pTex->m_Mips[iMip].m_Width)[x];
				}
			}
		}

		pDest += pData->m_Mips[iMip].m_Width * pData->m_Mips[iMip].m_Height;
	}
}

#undef ours_TileAddress

static inline void r_CreateSoftTexture(SharedTexture *pShared, TextureData_t *pData)
{
	PaletteTable_t *pTable;
	SoftTexture_t *pTex;
	uint32 nMips, size, iMip;
	int alphaRef;

	if(pData->m_AlphaCutoff & 0x80)
		alphaRef = pData->m_AlphaCutoff & ~0x80;
	else
		alphaRef = 8;

	pTable = r_GetPaletteTable(pData->m_pPalette);
	if(pTable)
	{
		// Shogo Mac 198e4..19930 clamps the request and then the available count.
		uint32 requested = pData->m_nMipmapsToUse;
		if(!requested)
			requested = 4;
		requested = DCLAMP(requested, 1, 3);
		nMips = DCLAMP(requested, 1, pData->m_nMipmaps);

		size = sizeof(SoftTexture_t) + 3;
		for(iMip=0; iMip < nMips; iMip++)
			size += pData->m_Mips[iMip].m_Width * pData->m_Mips[iMip].m_Height;

		pTex = (SoftTexture_t*)dalloc(size);
		if(pTex)
		{
			pTex->m_nMipmaps = nMips;
			r_ConvertTextureData(pTex, pData, alphaRef, nMips);

			pShared->m_pRenderData = pTex;
			pTex->m_pShared = pShared;
			pTex->m_pPalette = pTable;
			pTex->m_Link.m_pData = pTex;
			dl_Insert(&g_Textures, &pTex->m_Link);
		}
	}
}

void d3d_BindTexture(SharedTexture *pShared)
{
	TextureData_t *pData = (TextureData_t*)g_pStruct->GetTexture(pShared, 0);
	if(pData)
	{
		r_CreateSoftTexture(pShared, pData);
		g_pStruct->FreeTexture(pShared);
	}
}

// Rebuilds the ramps of every converted palette when SoftBrightScale changed.
void d3d_UpdatePaletteRamps()
{
	DLink *pCur;
	PaletteTable_t *pTable;
	RPaletteColor *pColors;

	if(fabs(g_CV_SoftBrightScale - g_LastBrightScale) > 0.01f)
	{
		for(pCur=g_PaletteTables.m_Head.m_pNext; pCur != &g_PaletteTables.m_Head; pCur=pCur->m_pNext)
		{
			pTable = (PaletteTable_t*)pCur->m_pData;
			pColors = (RPaletteColor*)g_pStruct->GetPaletteColours(pTable->m_pPalette);
			if(pColors)
				r_CalcRamps(pTable, pColors);
		}

		g_LastBrightScale = g_CV_SoftBrightScale;
	}
}

// Shogo's software texture manager initializes its 4-by-4 tile tables
// and ties off the two lists (Blood II soft.ren 0x25e50).
extern uint32 g_TileRowOffsets[256];
extern uint32 g_TileOffsets[15][256];

int r_InitSoftTMan()
{
	for(int x=0; x < 256; ++x)
		g_TileRowOffsets[x] = ((x >> 2) << 4) + (x & 3);

	for(int shift=0; shift <= 14; ++shift)
	{
		for(int y=0; y < 256; ++y)
			g_TileOffsets[shift][y] = ((y >> 2) << shift) + (y & 3) * 4;
	}

	dl_InitList(&g_PaletteTables);
	dl_TieOff(&g_Textures);
	return 1;
}
