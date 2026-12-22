#ifndef R_TEXTURE_DATA_H
#define R_TEXTURE_DATA_H

#include "r_common.h"

struct TextureMipData
{
	uint32		m_Width, m_Height;				// +0x00
	uint32		m_Pitch;						// +0x08
	uint8		*m_Data;						// +0x0c
	uint8		*m_AlphaData;					// +0x10 4-bit alpha mask (DTX_ALPHA_MASKS)
};

struct TextureData_t
{
	uint32			m_Unknown00;
	uint32			m_ResType, m_Version;			// +0x04 the DTX header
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
	uint32			m_MemoryUse;					// +0x34
	DEPalette_t		*m_pPalette;					// +0x38
	void			*m_Unknown3c;
	SharedTexture	*m_pSharedTexture;				// +0x40
	uint32			m_Flags;						// +0x44
	TextureMipData	m_Mips[4];						// +0x48
};

#endif
