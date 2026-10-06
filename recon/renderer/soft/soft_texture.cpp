// Blood II reconstruction -- LT1 software renderer: texture unit, the release side (slots UnbindTexture and
// QueryDeletePalette, the texture-data free helper and the current-texture setter). soft.ren 2.1 0x255c0-0x2577f,
// LithTech SDK 24.2a (see the manifest); BindTexture 0x24fd0 and the rest of the unit are not reconstructed yet.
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
extern int				g_nPalettes;			// 0x10037b00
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

		dl_Remove((DLink*)(pConverted + 0x4000));
		--g_nPalettes;
		dfree(pConverted);
	}

	return 1;
}
