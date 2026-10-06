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

struct SoftTexture
{
	DLink			m_Link;					// +0x00 in g_TextureList while m_Link.m_pData != NULL
	SharedTexture	*m_pShared;				// +0x0c (its m_pRenderData points back here)
	void			*m_pPalette;			// +0x10 the converted palette it was built with
	uint32			m_Unknown14[13];		// +0x14 (per-mipmap data, set up by BindTexture)
	int				m_nMipmaps;				// +0x48
};

struct SoftTextureRef
{
	SoftTexture		*m_pTexture;			// +0x00
	int				m_MipLevel;				// +0x04
	void			*m_pData;				// +0x08
	void			*m_pData2;				// +0x0c
};

struct SharedTexture
{
	void			*m_pEngineData0;		// +0x00
	void			*m_pEngineData;			// +0x04
	SoftTexture		*m_pRenderData;			// +0x08
};

extern DLink			g_TextureList;			// 0x10037b10
extern SoftTextureRef	*g_pCurTexture;			// 0x10037b20 (ours: the texture the span drawers use, or NULL)
extern SoftTextureRef	g_CurTexture;			// 0x1005c640
extern DList			g_PaletteList;			// 0x10037b00 (ours: the converted palettes, linked through the DLink at +0x4000)
extern void				*g_MipData[4];			// 0x10037af0 (ours)

void d3d_FreeTextureData(SoftTexture *pTexture)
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
		d3d_FreeTextureData(pTexture->m_pRenderData);
}

int d3d_QueryDeletePalette(DEPalette *pPalette)
{
	char *pConverted;
	DLink *pCur, *pNext;
	SoftTexture *pTexture;

	pConverted = (char*)g_pStruct->GetPaletteUnknown(pPalette);
	if(pConverted)
	{
		pCur = g_TextureList.m_pNext;
		while(pCur != &g_TextureList)
		{
			pNext = pCur->m_pNext;
			pTexture = (SoftTexture*)pCur->m_pData;
			if(pTexture->m_pPalette && pConverted == pTexture->m_pPalette)
				d3d_FreeTextureData(pTexture);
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
	SoftTexture		*m_pTexture;			// +0x40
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
		g_pStruct->SetPaletteUnknown(*(DEPalette**)(pTable + 0x400c), 0);
		dfree(pTable);
		pCur = pNext;
	}

	dl_InitList(&g_PaletteList);
}
