#ifndef D3D_TEXTURE_TYPES_H
#define D3D_TEXTURE_TYPES_H

#include "r_common.h"
#include "r_shared_texture.h"

// Renderer texture and lightmap records. The SDK binds the last 0x1c bytes of a 0x34-byte node.
// Retail uses a single 0x3c-byte record for the texture, list node, owner, and stage.

// g_TextureFormats indices (the ListTextureFormats labels).
#define FORMAT_ALPHA		0
#define FORMAT_NORMAL		1
#define FORMAT_PALETTIZED	2
#define FORMAT_INTERFACE	3
#define FORMAT_LIGHTMAP		4
#define NUM_FORMATS			5

// OURS: names for the 0x9c-byte format returned by DirectDraw enumeration.
struct TextureFormat
{
	DLink			m_Link;				// +0x00 in g_TextureFormatList, m_pData = this
	DDPIXELFORMAT	m_PF;				// +0x0c the enumerated format
	uint32			m_RBits;			// +0x2c bits set in the channel masks
	uint32			m_GBits;
	uint32			m_BBits;
	uint32			m_ABits;
	int				m_Shifts[20];		// +0x3c (right, left) shift pairs: R G B A of 8888, R G B of 565, R G B of 555
	WORD			m_RMask, m_GMask, m_BMask, m_AMask;	// +0x8c the low words of the channel masks
	int				m_b1555;
	int				m_b565;
};

// One lightmap page of a render context: a texture surface and a bitmap of its occupied 4x4 texel cells.
struct LMPage_t
{
	uint8					*m_pOccupancy;		// +0x00 one bit per cell, 0x40 cells per row
	uint32					m_nUsedTexels;
	uint32					m_MemoryUse;		// +0x08 bytes
	uint32					m_FrameCode;		// +0x0c the frame the page was last bound in
	LPDIRECTDRAWSURFACE4	m_pSurface;
	LPDIRECT3DTEXTURE2		m_pTexture;
	LMPage_t				*m_pNext;
};

#define LM_TEXEL_SIZE		20.0f	// world units per lightmap texel (name ours)

#define RT_NOTOWNED			1		// not owned by the SharedTexture (name ours)

struct RTexture_t
{
	float					m_UScale, m_VScale;		// +0x00 1 / the surface size (texture coordinate scale)
	LPDIRECT3DTEXTURE2		m_pD3DTexture;
	IDirectDrawSurface4		*m_pSurface;
	uint32					m_MemoryUse;			// +0x10 bytes (all mipmaps)
	WORD					m_FrameCode;			// For lightmap pages, the frame they were last filled.
	void					*m_pData;				// +0x18 the RTextureNode
#ifndef D3D_SDK242
	DLink					m_Link;					// +0x1c in g_Textures or a lightmap page list
	WORD					m_Width, m_Height;
	SharedTexture			*m_pSharedTexture;
	uint8					m_bFullbrite;
	uint8					m_Stage;				// Texture stage it was created for.
	WORD					m_bUsesMasterPalette;	// +0x32 uses the master palette (its memory is counted as saved)
	uint32					m_Flags;				// +0x34 RT_*
	RTexture_t				*m_pNext;				// +0x38 chained textures
#endif
};

#ifdef D3D_SDK242
struct RTextureNode
{
	DLink					m_Link;					// +0x00 in g_Textures or a lightmap page list
	WORD					m_Width, m_Height;
	SharedTexture			*m_pSharedTexture;
	WORD					m_bFullbrite;
	WORD					m_bUsesMasterPalette;	// +0x16 uses the master palette
	RTexture_t				m_Tex;
};
#else
typedef RTexture_t RTextureNode;
#endif

#endif
