#ifndef SOFT_RASTER_H
#define SOFT_RASTER_H

struct SoftTextureRef;

extern SoftTextureRef g_CurTexture, *g_pCurTexture;
extern unsigned char *g_pScreenBytes;
extern unsigned long g_dwScreenWidth, g_dwScreenHeight;
extern unsigned long *g_pZbuffer;
// The tile lookup uses the stride of four texel rows.
extern unsigned char g_nShiftTable[];
extern int g_ScreenPitch, g_ScreenPitchWords, g_ZBPitchDWords;

#include "r_common.h"

// The converted palette (dalloc 0x4010) holds 32 ramps of 256 colours.
struct PaletteTable_t
{
	WORD			m_Ramps[32][256];		// +0x0000 [0] darkest .. [31] full colour
	DLink			m_Link;					// +0x4000 in g_PaletteTables
	DEPalette_t		*m_pPalette;			// +0x400c
};

// One mipmap of a converted texture, stored in 4x4-pixel tiles.

struct SoftMip
{
	uint32			m_Width, m_Height;		// +0x00
	uint8			*m_pData;				// +0x08
};

struct SoftTexture_t
{
	DLink			m_Link;					// +0x00 in g_TextureList while m_Link.m_pData != NULL
	SharedTexture	*m_pShared;				// +0x0c (its m_pRenderData points back here)
	PaletteTable_t	*m_pPalette;			// +0x10 the converted palette it was built with
	SoftMip			m_Mips[4];				// +0x14
	uint32			m_AlphaRef;				// +0x44 average 4-bit alpha (or the DTX override)
	int				m_nMipmaps;				// +0x48
	// +0x4c: the mipmap data
};

struct SoftTextureRef
{
	SoftTexture_t		*m_pTexture;			// +0x00
	int				m_MipLevel;				// +0x04
	void			*m_pData;				// +0x08
	void			*m_pData2;				// +0x0c
};

#endif
