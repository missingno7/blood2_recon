#ifndef R_TEXTURE_DATA_H
#define R_TEXTURE_DATA_H

#include "r_common.h"

#define NUM_DTX_MIPMAPS		4

#define DTX_FULLBRITE		1
#define DTX_ALPHAMASKS		2
#define DTX_32BITSYSCOPY	0x20		// (ours: no 16-bit conversion; the texture keeps its 8-bit data)

struct TextureMipData
{
	uint32		m_Width, m_Height;				// +0x00
	uint32		m_Pitch;						// +0x08
	uint8		*m_Data;						// +0x0c
	uint8		*m_AlphaMask;					// +0x10 4-bit alpha mask (DTX_ALPHA_MASKS)
};

struct TextureData_t
{
	uint32			m_ResType;                   // +0x00 resource type of the loaded texture
	uint32			m_HeaderResType, m_Version;			// +0x04 the DTX header (engine: DtxHeader)
	WORD			m_BaseWidth, m_BaseHeight;		// +0x0c
	WORD			m_nMipmaps;						// +0x10
	uint32			m_DtxFlags;						// +0x14 DTX_*
	uint32			m_UserFlags;					// +0x18
	uint8			m_TextureGroup;					// +0x1c
	uint8			m_nMipmapsToUse;				// +0x1d
	uint8			m_AlphaCutoff;					// +0x1e, bit 7: valid (software BindTexture).
	uint8			m_AlphaAverage;					// +0x1f, read by software BindTexture.
	uint8			m_Unknown20[4];
	uint32			m_Unknown24;
	DLink			m_Link;							// +0x28
	uint32			m_AllocSize;					// +0x34
	DEPalette_t		*m_pPalette;					// +0x38
	struct DtxSection	*m_pSections;			// +0x3c
	SharedTexture	*m_pSharedTexture;				// +0x40
	uint32			m_CacheFlags;				// +0x44 engine cache state
	TextureMipData	m_Mips[NUM_DTX_MIPMAPS];						// +0x48
};

#endif
