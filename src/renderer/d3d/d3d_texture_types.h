#ifndef D3D_TEXTURE_TYPES_H
#define D3D_TEXTURE_TYPES_H

#include "r_common.h"
#include "r_shared_texture.h"

// OURS: layout from both native texture allocators and bound-stage consumers.
// SDK 24.2a binds the tail of a 0x34-byte node at +0x18. Retail uses a single
// 0x3c-byte texture, including its list node and stage/owner fields.

struct RTexture_t
{
	float					m_UScale, m_VScale;		// +0x00 1 / the surface size (texture coordinate scale)
	LPDIRECT3DTEXTURE2		m_pD3DTexture;			// +0x08
	IDirectDrawSurface4		*m_pSurface;			// +0x0c
	uint32					m_MemoryUse;			// +0x10 bytes (all mipmaps)
	WORD					m_FrameCode;			// +0x14 (lightmap pages: the frame they were last filled in)
	void					*m_pData;				// +0x18 the RTextureNode
#ifndef D3D_SDK242
	DLink					m_Link;					// +0x1c in g_Textures or a lightmap page list
	WORD					m_Width, m_Height;		// +0x28
	SharedTexture			*m_pSharedTexture;		// +0x2c
	uint8					m_bFullbrite;			// +0x30
	uint8					m_Stage;				// +0x31 the texture stage it was created for
	WORD					m_b8Bit;				// +0x32 8-bit palettized surface (counted in the video memory statistic)
	uint32					m_Flags;				// +0x34 RT_* (bit 0: not owned by the SharedTexture)
	RTexture_t				*m_pNext;				// +0x38 chained textures
#endif
};

#ifdef D3D_SDK242
struct RTextureNode
{
	DLink					m_Link;					// +0x00 in g_Textures or a lightmap page list
	WORD					m_Width, m_Height;		// +0x0c
	SharedTexture			*m_pSharedTexture;		// +0x10
	WORD					m_bFullbrite;			// +0x14
	WORD					m_b8Bit;				// +0x16 8-bit palettized surface
	RTexture_t				m_Tex;					// +0x18
};
#else
typedef RTexture_t RTextureNode;
#endif

#endif
