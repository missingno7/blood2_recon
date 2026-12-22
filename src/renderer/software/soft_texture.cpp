// Blood II reconstruction -- LT1 software renderer: texture unit, the release side (slots UnbindTexture and
// QueryDeletePalette, the texture-data free helper) and the current-texture setters, the palette-table release.
// soft.ren 2.1 0x255c0-0x25871, LithTech SDK 24.2a (see the manifest); r_GetPaletteTable 0x24f20, BindTexture 0x24fd0,
// the brightness update 0x25880 and r_CalcRamps 0x25900 are not reconstructed yet. The unit is the Shogo Mac software
// renderer's soft_texture.cpp (its traceback names r_SetTexture, r_SetTexturePolygon, r_DisableTexture,
// r_FreePaletteTables, dl_InitList/dl_RemoveAt in this unit: SIBLING_SYMBOL, docs/sibling_symbols.md); our names keep
// the d3d_ prefix of the slot functions.
// OURS: written from the binary. UnbindTexture and the helper are the compiler-pin shapes (recon/renderer_pin/
// soft_slots.c: -Qip gives the helper its register entry 0x255c4); the converted texture is a dalloc'ed block linked
// into g_TextureList through a DLink at its start, palettes keep their texture lists the same way (DLink at +0x4000 of the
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
	DLink			m_Link;					// +0x4000 in g_PaletteList
	DEPalette_t		*m_pPalette;			// +0x400c
};

extern DLink			g_TextureList;			// 0x10037b10
extern DList			g_PaletteList;			// 0x10037b00 (ours: the converted palettes, linked through the DLink at +0x4000)
extern void				*g_MipData[4];			// 0x10037af0 (ours)
extern int				g_CV_BrightRamps;		// 0x1003bae4 "BrightRamps"
extern float			g_CV_SoftBrightScale;	// 0x1003bb30 "SoftBrightScale"
float					g_LastBrightScale;		// 0x10037b1c (ours)
// d3d_InitTextureTables initializes the tile row offsets and tile lookup tables.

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
		pCur = g_TextureList.m_pNext;
		while(pCur != &g_TextureList)
		{
			pNext = pCur->m_pNext;
			pTexture = (SoftTexture_t*)pCur->m_pData;
			if(pTexture->m_pPalette && pConverted == pTexture->m_pPalette)
				r_FreeTexture(pTexture);
			pCur = pNext;
		}

		dl_RemoveAt(&g_PaletteList, (DLink*)(pConverted + 0x4000));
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

	pCur = g_PaletteList.m_Head.m_pNext;
	while(pCur != &g_PaletteList.m_Head)
	{
		pNext = pCur->m_pNext;
		pTable = (char*)pCur->m_pData;
		g_pStruct->SetPaletteUnknown(*(DEPalette_t**)(pTable + 0x400c), 0);
		dfree(pTable);
		pCur = pNext;
	}

	dl_InitList(&g_PaletteList);
}

// Builds the 32 brightness ramps of a palette (Shogo Linux / Mac name r_CalcRamps). With BrightRamps every ramp is the
// full colour (the green channel is taken from the blue byte there, as in the binary).
static void r_CalcRamps(PaletteTable_t *pTable, RPaletteColor *pColors)
{
	Counter cnt;
	int i, j, level;
	uint32 r, g, b;
	float scale, f;
	int color[256][3], delta[256][3];
	int rShift, gShift, rMask, gMask;
	WORD *pOut;

	cnt_StartCounter(&cnt);
	if(g_bScreen555 == 1)
	{
		rShift = 7;
		gShift = 2;
		rMask = 0x7C00;
		gMask = 0x3E0;
	}
	else
	{
		rShift = 8;
		gShift = 3;
		rMask = 0xF800;
		gMask = 0x7E0;
	}

	if(g_CV_BrightRamps)
	{
		for(i=0; i < 32; i++)
		{
			for(j=0; j < 256; j++)
			{
				pTable->m_Ramps[i][j] = (WORD)(((pColors[j].r << rShift) & rMask) |
					((pColors[j].b << gShift) & gMask) | (pColors[j].b >> 3));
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
		color[i][1] = (uint32)((float)g * f);
		color[i][0] = (uint32)((float)r * f);
		color[i][2] = (uint32)((float)b * f);
	}

	for(i=0; i < 256; i++)
	{
		delta[i][0] = -color[i][0] >> 5;
		delta[i][1] = -color[i][1] >> 5;
		delta[i][2] = -color[i][2] >> 5;
	}

	for(level=0; level < 32; level++)
	{
		pOut = pTable->m_Ramps[31 - level];
		for(i=0; i < 256; i++)
		{
			r = (WORD)(color[i][0] >> 8);
			g = (WORD)(color[i][1] >> 8);
			b = (WORD)(color[i][2] >> 8);
			if((int)r > 255)
				r = 255;
			if((int)g > 255)
				g = 255;
			if((int)b > 255)
				b = 255;

			*pOut++ = (WORD)(((r << rShift) & rMask) | ((g << gShift) & gMask) | ((int)b >> 3));
		}

		for(i=0; i < 256; i++)
		{
			color[i][0] += delta[i][0];
			color[i][1] += delta[i][1];
			color[i][2] += delta[i][2];
		}
	}

	AddDebugMessage(2, "Created palette lookup %d in %lu ticks.", g_PaletteList.m_nElements, cnt_EndCounter(&cnt));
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
		dl_AddHead(&g_PaletteList, &pTable->m_Link, pTable);
		pTable->m_pPalette = pPalette;
	}

	return pTable;
}

#define TILEOFFSET(x, y, shift)	((((y) >> 2) << (shift)) + (((x) >> 2) << 4) + ((x) & 3) + ((y) & 3) * 4)

void d3d_BindTexture(SharedTexture *pShared)
{
	TextureData_t *pData;
	PaletteTable_t *pTable;
	SoftTexture_t *pTex;
	TextureMipData *pMip;
	uint8 *pDest, *pSrc, *pAlpha, *pCopyDest, *pCopySrc;
	uint32 alphaRef, nMips, size, iMip, x, y, shift, alphaSum, a;
	int iAverage;

	pData = (TextureData_t*)g_pStruct->GetTexture(pShared, 0);
	if(!pData)
		return;

	if(pData->m_AlphaCutoff & 0x80)
		alphaRef = pData->m_AlphaCutoff & 0x7F;
	else
		alphaRef = 8;

	pTable = r_GetPaletteTable(pData->m_pPalette);
	if(pTable)
	{
		nMips = pData->m_nMipmapsToUse;
		nMips = nMips ? (nMips < 1 ? 1 : (nMips > 3 ? 3 : nMips)) : 3;
		nMips = nMips < 1 ? 1 : (nMips > pData->m_nMipmaps ? pData->m_nMipmaps : nMips);

		size = sizeof(SoftTexture_t) + 3;
		for(iMip=0; iMip < nMips; iMip++)
			size += pData->m_Mips[iMip].m_Width * pData->m_Mips[iMip].m_Height;

		pTex = (SoftTexture_t*)dalloc(size);
		if(pTex)
		{
			pTex->m_nMipmaps = nMips;
			pTex->m_AlphaRef = 15;
			pDest = (uint8*)(pTex + 1);
			for(iMip=0; iMip < nMips; iMip++)
			{
				pMip = &pData->m_Mips[iMip];
				pTex->m_Mips[iMip].m_pData = pDest;
				pTex->m_Mips[iMip].m_Width = pMip->m_Width;
				pTex->m_Mips[iMip].m_Height = pMip->m_Height;
				pSrc = pMip->m_Data;
				if(!pMip->m_AlphaData)
				{
					if(pTex->m_Mips[iMip].m_Width >= 4 && pTex->m_Mips[iMip].m_Height >= 4)
					{
						shift = g_WidthShifts[pTex->m_Mips[iMip].m_Width];
						for(y=0; y < pMip->m_Height; y++)
						{
							for(x=0; x < pTex->m_Mips[iMip].m_Width; x++)
								pDest[TILEOFFSET(x, y, shift)] = pSrc[y * pTex->m_Mips[iMip].m_Width + x];
						}
					}
					else
					{
						pCopyDest = pDest;
						pCopySrc = pSrc;
						for(y=0; y < pMip->m_Height; y++)
						{
							memcpy(pCopyDest, pCopySrc, pMip->m_Width);
							pCopyDest += pMip->m_Pitch;
							pCopySrc += pMip->m_Width;
						}
					}
				}
				else
				{
					shift = g_WidthShifts[pTex->m_Mips[iMip].m_Width];
					alphaSum = 0;
					pAlpha = pMip->m_AlphaData;
					for(y=0; y < pMip->m_Height; y++)
					{
						for(x=0; x < pTex->m_Mips[iMip].m_Width; x += 2)
						{
							a = pAlpha[x >> 1] & 0xF;
							alphaSum += a;
							if((int)a >= (int)alphaRef)
								pDest[TILEOFFSET(x, y, shift)] = pSrc[y * pTex->m_Mips[iMip].m_Width + x];
							else
								pDest[TILEOFFSET(x, y, shift)] = 0;

							a = pAlpha[x >> 1] >> 4;
							alphaSum += a;
							if((int)a >= (int)alphaRef)
								pDest[TILEOFFSET(x+1, y, shift)] = pSrc[y * pTex->m_Mips[iMip].m_Width + x + 1];
							else
								pDest[TILEOFFSET(x+1, y, shift)] = 0;
						}
						pAlpha += pMip->m_Width >> 1;
					}

					if(iMip == 0)
					{
						pTex->m_AlphaRef = alphaSum / (pTex->m_Mips[iMip].m_Width * pTex->m_Mips[iMip].m_Height);
						if(pData->m_AlphaAverage)
						{
							iAverage = pData->m_AlphaAverage;
							pTex->m_AlphaRef = iAverage < 0 ? 0 : (iAverage > 15 ? 15 : iAverage);
						}
					}
				}

				pDest += pMip->m_Height * pMip->m_Width;
			}

			pShared->m_pRenderData = pTex;
			pTex->m_pPalette = pTable;
			pTex->m_pShared = pShared;
			pTex->m_Link.m_pData = pTex;
			dl_Insert(&g_TextureList, &pTex->m_Link);
		}
	}

	g_pStruct->FreeTexture(pShared);
}

// Rebuilds the ramps of every converted palette when SoftBrightScale changed.
void d3d_UpdatePaletteRamps()
{
	DLink *pCur;
	PaletteTable_t *pTable;
	RPaletteColor *pColors;

	if(fabs(g_CV_SoftBrightScale - g_LastBrightScale) > 0.01f)
	{
		for(pCur=g_PaletteList.m_Head.m_pNext; pCur != &g_PaletteList.m_Head; pCur=pCur->m_pNext)
		{
			pTable = (PaletteTable_t*)pCur->m_pData;
			pColors = (RPaletteColor*)g_pStruct->GetPaletteColours(pTable->m_pPalette);
			if(pColors)
				r_CalcRamps(pTable, pColors);
		}

		g_LastBrightScale = g_CV_SoftBrightScale;
	}
}
