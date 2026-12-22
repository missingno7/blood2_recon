// Blood II reconstruction -- LT1 Direct3D renderer: texture formats, palettes and texture surfaces (the d3d_texture unit,
// d3d.ren 2.1 0x1f5b0-0x22a00; LithTech SDK 24.2a d3d.ren 0x1e100-0x21470).
// OURS: written from the binary (BINARY_DECOMPILED); the unit shape and several names follow the LT2.2 Talon unit of the
// AVP2 reconstruction and the Jupiter / LithTech d3d_texture.cpp descendants (d3d_EnumTextureFormatsCallback,
// d3d_PrintFormatInfo, d3d_AddToString, TextureFormat), which are later generations of the same unit; nothing of their
// text is reused. Layouts: from the field accesses of the binary.
#include "r_slots.h"
#include <string.h>
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate, sb_Allocate_z, sb_Free
#include "counter.h"		// the engine's counter.h (recon/engine/DE/win): Counter, CountAdder

// One enumerated texture pixel format (dalloc(0x9c) in the enumeration callback; layout from the binary, names ours).
struct TextureFormat
{
	DLink			m_Link;				// +0x00 in g_TextureFormatList, m_pData = this
	DDPIXELFORMAT	m_PF;				// +0x0c the enumerated format
	uint32			m_RBits;			// +0x2c bits set in the channel masks
	uint32			m_GBits;			// +0x30
	uint32			m_BBits;			// +0x34
	uint32			m_ABits;			// +0x38
	int				m_Shifts[20];		// +0x3c (right, left) shift pairs: R G B A of 8888, R G B of 565, R G B of 555
	WORD			m_Masks[4];			// +0x8c the low words of the R G B A masks
	int				m_b1555;			// +0x94
	int				m_b565;				// +0x98
};

// A wanted texture format (the search tables of the format selection; layout from the binary, names ours).
struct TextureFormatSpec
{
	uint32		m_RBits, m_GBits, m_BBits, m_ABits;	// m_ABits is not compared
	uint32		m_FlagsAny;			// one of these DDPF flags must be set
	uint32		m_FlagsNone;		// none of these
};

struct SharedTexture;

#ifdef D3D_SDK242
// LithTech SDK 24.2a build (Dec 1998) layout (OURS, from that build's field accesses): the texture is a 0x34-byte
// StructBank node whose last 0x1c bytes are the part the draw code binds (g_pBoundTextures point to +0x18; m_pData
// there points back to the node). The node has no stage / owner flags / chained textures, LoadTexture takes only the
// SharedTexture, and the texture release is an inline function (no d3d_FreeTexture / d3d_IsTextureFullbrite symbols).
struct RTexture_t
{
	float					m_UScale, m_VScale;		// +0x00 1 / the surface size (texture coordinate scale)
	LPDIRECT3DTEXTURE2		m_pD3DTexture;			// +0x08
	IDirectDrawSurface4		*m_pSurface;			// +0x0c
	uint32					m_MemoryUse;			// +0x10 bytes (all mipmaps)
	WORD					m_FrameCode;			// +0x14 (lightmap pages: the frame they were last filled in)
	void					*m_pData;				// +0x18 the RTextureNode
};

typedef RTexture_t RTextureInfo;		// what d3d_CreateTextureSurface fills in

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
// The renderer's texture (StructBank g_TextureBank, 0x3c bytes; layout from the binary, names ours).
struct RTexture_t
{
	float					m_UScale, m_VScale;		// +0x00 1 / the surface size (texture coordinate scale)
	LPDIRECT3DTEXTURE2		m_pD3DTexture;			// +0x08
	IDirectDrawSurface4		*m_pSurface;			// +0x0c
	uint32					m_MemoryUse;			// +0x10 bytes (all mipmaps)
	WORD					m_FrameCode;			// +0x14 (lightmap pages: the frame they were last filled in)
	void					*m_pData;				// +0x18 this
	DLink					m_Link;					// +0x1c in g_Textures or a lightmap page list
	WORD					m_Width, m_Height;		// +0x28
	SharedTexture			*m_pSharedTexture;		// +0x2c
	uint8					m_bFullbrite;			// +0x30
	uint8					m_Stage;				// +0x31 the texture stage it was created for
	WORD					m_b8Bit;				// +0x32 8-bit palettized surface (counted in the video memory statistic)
	uint32					m_Flags;				// +0x34 RT_* (bit 0: not owned by the SharedTexture)
	RTexture_t				*m_pNext;				// +0x38 chained textures
};

// What d3d_CreateTextureSurface fills in (the first fields of an RTexture_t; 0x1c bytes; names ours).
struct RTextureInfo
{
	float					m_UScale, m_VScale;
	LPDIRECT3DTEXTURE2		m_pD3DTexture;
	IDirectDrawSurface4		*m_pSurface;
	uint32					m_MemoryUse;
	WORD					m_FrameCode;
	void					*m_pData;
};

typedef RTexture_t RTextureNode;		// (2.1: one structure)
#endif

#ifdef D3D_SDK242
#define TEX(pNode)		(&(pNode)->m_Tex)		// (ours) the bound part of a texture node
#else
#define TEX(pNode)		(pNode)
#endif

// A palette entry as the engine's DEPalette_t holds it (RenderStruct GetPaletteColours; name ours).
struct RPaletteColor
{
	uint8		m_Unused, r, g, b;
};

// The renderer's per-palette data (RenderStruct GetPaletteUnknown / SetPaletteUnknown; dalloc(0x414); names ours).
struct PaletteData
{
	WORD				m_Colors[2][256];		// +0x000 the palette in the alpha and the normal texture format
	LPDIRECTDRAWPALETTE	m_pDDPalette;			// +0x400 for 8-bit surfaces
	DLink				m_Link;					// +0x404 in g_PaletteList
	DEPalette_t			*m_pPalette;			// +0x410
};

// The engine's SharedTexture and TextureData_t as far as the renderer reads them (docs/seed_pass/renderer.md; names ours).
struct SharedTexture
{
	uint32				m_Unknown00;
	struct TextureData_t	*m_pEngineData;			// +0x04
	RTextureNode		*m_pRenderData;			// +0x08
};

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
	uint8			m_Unknown1e[6];
	uint32			m_Unknown24;
	DLink			m_Link;							// +0x28
	uint32			m_MemoryUse;					// +0x34
	DEPalette_t		*m_pPalette;					// +0x38
	void			*m_Unknown3c;
	SharedTexture	*m_pSharedTexture;				// +0x40
	uint32			m_Flags;						// +0x44
	TextureMipData	m_Mips[4];						// +0x48
};

#define DTX_FULLBRITE		1
#define DTX_ALPHAMASKS		2
#define DTX_32BITSYSCOPY	0x20		// (ours: no 16-bit conversion; the texture keeps its 8-bit data)

#define RT_NOTOWNED			1		// (ours)

#define NUM_TEXTURESIZES	7
#define NUM_LIGHTMAPSIZES	3

#define FORMAT_ALPHA		0		// g_TextureFormats indices (the ListTextureFormats labels)
#define FORMAT_NORMAL		1
#define FORMAT_PALETTIZED	2
#define FORMAT_INTERFACE	3
#define FORMAT_LIGHTMAP		4
#define NUM_FORMATS			5

int d3d_CountSetBits(uint32 mask);						// common_stuff

extern int		g_bNoFullbrites;		// 0x1005320c (d3d_init)
extern int		g_bLightmapping;		// 0x10053224 (d3d_init)
extern int		g_LightmapTextureStage;	// 0x10053078 (d3d_init)
extern int		g_NormalTextureStage;	// 0x1005307c (d3d_init)

int		g_TextureSizes[NUM_TEXTURESIZES] = {4, 8, 16, 32, 64, 128, 256};		// 0x1004e920
static uint32	g_SysToVidTicks;					// 0x1005346c "Sys to vid mem ticks: %d"
static int		g_bTexturesInitted;					// 0x10053470
static uint32	g_HDToSysTicks;						// 0x10053474 "HD to system ticks: %d"

DECLARE_DLINK(g_TextureFormatList);		// 0x1004e93c the enumerated formats
DECLARE_DLIST(g_PaletteList);			// 0x1004e948 the PaletteDatas
DECLARE_DLINK(g_Textures);				// 0x1004e958 the RTextures of SharedTextures
uint32	g_LightmapPageSizes[NUM_LIGHTMAPSIZES] = {4, 8, 16};					// 0x1004e964
float	g_LightmapPageUVScale[NUM_LIGHTMAPSIZES] = {0.25f, 0.125f, 0.0625f};	// 0x1004e970
uint32	g_nLightmapPages[NUM_LIGHTMAPSIZES] = {125, 72, 24};					// 0x1004e97c

static char *d3d_AddToString(char *pStr, const char *pToAdd)
{
	strcat(pStr, pToAdd);
	strcat(pStr, " ");
	return &pStr[strlen(pStr)];
}

// The flag string buffer (0x10053478). OURS: a file-scope buffer. The binary places it after the unit's static tick
// counters in .bss; a function-local static is laid out first by ICL 3.0 (first-reference order), which would put it
// at the start of the object's .bss. Its size is unknown (at most 0x8c bytes before the next variable).
char g_PFFlagString[128];

static char *d3d_GetPFFlagString(uint32 flags)
{
	char *str = g_PFFlagString;

	str[0] = 0;
	if(flags & DDPF_ALPHA)
		d3d_AddToString(str, "DDPF_ALPHA");
	else if(flags & DDPF_ALPHAPIXELS)
		d3d_AddToString(str, "DDPF_ALPHAPIXELS");
	else if(flags & DDPF_ALPHAPREMULT)
		d3d_AddToString(str, "DDPF_ALPHAPREMULT");
	else if(flags & DDPF_BUMPLUMINANCE)
		d3d_AddToString(str, "DDPF_BUMPLUMINANCE");
	else if(flags & DDPF_BUMPDUDV)
		d3d_AddToString(str, "DDPF_BUMPDUDV");
	else if(flags & DDPF_COMPRESSED)
		d3d_AddToString(str, "DDPF_COMPRESSED");
	else if(flags & DDPF_FOURCC)
		d3d_AddToString(str, "DDPF_FOURCC");
	else if(flags & DDPF_LUMINANCE)
		d3d_AddToString(str, "DDPF_LUMINANCE");
	else if(flags & DDPF_PALETTEINDEXED1)
		d3d_AddToString(str, "DDPF_PALETTEINDEXED1");
	else if(flags & DDPF_PALETTEINDEXED2)
		d3d_AddToString(str, "DDPF_PALETTEINDEXED2");
	else if(flags & DDPF_PALETTEINDEXED4)
		d3d_AddToString(str, "DDPF_PALETTEINDEXED4");
	else if(flags & DDPF_PALETTEINDEXED8)
		d3d_AddToString(str, "DDPF_PALETTEINDEXED8");
	else if(flags & DDPF_PALETTEINDEXEDTO8)
		d3d_AddToString(str, "DDPF_PALETTEINDEXEDTO8");
	else if(flags & DDPF_RGB)
		d3d_AddToString(str, "DDPF_RGB");
	else if(flags & DDPF_RGBTOYUV)
		d3d_AddToString(str, "DDPF_RGBTOYUV");
	else if(flags & DDPF_STENCILBUFFER)
		d3d_AddToString(str, "DDPF_STENCILBUFFER");
	else if(flags & DDPF_ZBUFFER)
		d3d_AddToString(str, "DDPF_ZBUFFER");
	else if(flags & DDPF_ZPIXELS)
		d3d_AddToString(str, "DDPF_ZPIXELS");
	else
		d3d_AddToString(str, "UNKNOWN");

	return str;
}

static void d3d_PrintFormatInfo(const char *pStart, TextureFormat *pFormat)
{
	if(!pFormat)
	{
		g_pStruct->CPrint("%sNONE", pStart);
		return;
	}

	g_pStruct->CPrint("%s%s - %d bits (%d %d %d %d) (%x %x %x %x)", pStart, d3d_GetPFFlagString(pFormat->m_PF.dwFlags),
		pFormat->m_PF.dwRGBBitCount,
		pFormat->m_RBits, pFormat->m_GBits, pFormat->m_BBits, pFormat->m_ABits,
		pFormat->m_PF.dwRBitMask, pFormat->m_PF.dwGBitMask,
		pFormat->m_PF.dwBBitMask, pFormat->m_PF.dwRGBAlphaBitMask);
}

// The run of set bits in mask: *pStart = its lowest bit, *pEnd = the bit above it.
inline void d3d_GetMaskRange(uint32 mask, uint32 *pEnd, uint32 *pStart)
{
	uint32 i, bit;

	*pStart = 0;
	bit = 1;
	for(i=0; i < 32; i++)
	{
		if(bit & mask)
			break;

		bit <<= 1;
		(*pStart)++;
	}

	*pEnd = *pStart;
	for(i=0; i < 32; i++)
	{
		if(!(bit & mask))
			break;

		bit <<= 1;
		(*pEnd)++;
	}
}

// The shifts that move a channel with the mask refMask to the position of mask.
static void d3d_CalcShift(uint32 refMask, uint32 mask, int *pRight, int *pLeft)
{
	uint32 refHi, refLo, hi, lo;

	d3d_GetMaskRange(refMask, &refHi, &refLo);
	d3d_GetMaskRange(mask, &hi, &lo);
	if(refHi > hi)
	{
		*pRight = refHi - hi;
		*pLeft = 0;
	}
	else
	{
		*pRight = 0;
		*pLeft = hi - refHi;
	}
}

HRESULT CALLBACK d3d_EnumTextureFormatsCallback(LPDDPIXELFORMAT pPF, LPVOID pUser)
{
	TextureFormat *pFormat;

	pFormat = (TextureFormat*)dalloc(sizeof(*pFormat));
	if(pFormat)
	{
		pFormat->m_PF = *pPF;
		pFormat->m_RBits = (WORD)d3d_CountSetBits(pPF->dwRBitMask);
		pFormat->m_GBits = (WORD)d3d_CountSetBits(pPF->dwGBitMask);
		pFormat->m_BBits = (WORD)d3d_CountSetBits(pPF->dwBBitMask);
		pFormat->m_ABits = (WORD)d3d_CountSetBits(pPF->dwRGBAlphaBitMask);

		d3d_CalcShift(0xFF, pPF->dwRBitMask, &pFormat->m_Shifts[0], &pFormat->m_Shifts[1]);
		d3d_CalcShift(0xFF, pPF->dwGBitMask, &pFormat->m_Shifts[2], &pFormat->m_Shifts[3]);
		d3d_CalcShift(0xFF, pPF->dwBBitMask, &pFormat->m_Shifts[4], &pFormat->m_Shifts[5]);
		d3d_CalcShift(0xFF, pPF->dwRGBAlphaBitMask, &pFormat->m_Shifts[6], &pFormat->m_Shifts[7]);
		d3d_CalcShift(0xF800, pPF->dwRBitMask, &pFormat->m_Shifts[8], &pFormat->m_Shifts[9]);
		d3d_CalcShift(0x7E0, pPF->dwGBitMask, &pFormat->m_Shifts[10], &pFormat->m_Shifts[11]);
		d3d_CalcShift(0x1F, pPF->dwBBitMask, &pFormat->m_Shifts[12], &pFormat->m_Shifts[13]);
		d3d_CalcShift(0x7C00, pPF->dwRBitMask, &pFormat->m_Shifts[14], &pFormat->m_Shifts[15]);
		d3d_CalcShift(0x3E0, pPF->dwGBitMask, &pFormat->m_Shifts[16], &pFormat->m_Shifts[17]);
		d3d_CalcShift(0x1F, pPF->dwBBitMask, &pFormat->m_Shifts[18], &pFormat->m_Shifts[19]);

		pFormat->m_Masks[0] = (WORD)pPF->dwRBitMask;
		pFormat->m_Masks[1] = (WORD)pPF->dwGBitMask;
		pFormat->m_Masks[2] = (WORD)pPF->dwBBitMask;
		pFormat->m_Masks[3] = (WORD)pPF->dwRGBAlphaBitMask;

		pFormat->m_b1555 = pPF->dwRBitMask == 0x7C00 && pPF->dwGBitMask == 0x3E0 && pPF->dwBBitMask == 0x1F &&
			pPF->dwRGBAlphaBitMask == 0x8000;
		pFormat->m_b565 = pPF->dwRBitMask == 0xF800 && pPF->dwGBitMask == 0x7E0 && pPF->dwBBitMask == 0x1F &&
			pPF->dwRGBAlphaBitMask == 0;

		pFormat->m_Link.m_pData = (void*)pFormat;
		dl_Insert(&g_TextureFormatList, &pFormat->m_Link);
	}

	return D3DENUMRET_OK;
}

// The first enumerated 16-bit format that fits one of the specs (in order).
inline TextureFormat *d3d_FindTextureFormat(TextureFormatSpec *pSpecs, uint32 nSpecs)
{
	uint32 i;
	DLink *pCur;
	TextureFormat *pFormat;

	for(i=0; i < nSpecs; i++)
	{
		for(pCur=g_TextureFormatList.m_pNext; pCur != &g_TextureFormatList; pCur=pCur->m_pNext)
		{
			pFormat = (TextureFormat*)(pCur->m_pData);
			if(pFormat->m_PF.dwRGBBitCount == 16 && pFormat->m_RBits == pSpecs[i].m_RBits &&
				pFormat->m_GBits == pSpecs[i].m_GBits && pFormat->m_BBits == pSpecs[i].m_BBits &&
				(pFormat->m_PF.dwFlags & pSpecs[i].m_FlagsAny) && !(pFormat->m_PF.dwFlags & pSpecs[i].m_FlagsNone))
			{
				return pFormat;
			}
		}
	}

	return 0;
}

static TextureFormat *d3d_GetAlphaTextureFormat()
{
	TextureFormatSpec specs[3] =
	{
		{4, 4, 4, 4, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{5, 5, 5, 1, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{8, 3, 3, 2, DDPF_ALPHAPIXELS, DDPF_LUMINANCE}
	};

	return d3d_FindTextureFormat(specs, 3);
}

static TextureFormat *d3d_GetInterfaceTextureFormat()
{
	TextureFormatSpec specs[3] =
	{
		{5, 5, 5, 1, DDPF_ALPHAPIXELS, DDPF_LUMINANCE|DDPF_PALETTEINDEXED8},
		{4, 4, 4, 4, DDPF_ALPHAPIXELS, DDPF_LUMINANCE|DDPF_PALETTEINDEXED8},
		{8, 3, 3, 2, DDPF_ALPHAPIXELS, DDPF_LUMINANCE|DDPF_PALETTEINDEXED8}
	};

	return d3d_FindTextureFormat(specs, 3);
}

static TextureFormat *d3d_GetNormalTextureFormat()
{
	TextureFormatSpec specs[4] =
	{
		{5, 5, 5, 1, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{5, 6, 5, 0, DDPF_RGB, DDPF_LUMINANCE},
		{4, 4, 4, 4, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{8, 3, 3, 2, DDPF_ALPHAPIXELS, DDPF_LUMINANCE}
	};
	TextureFormatSpec noFullbriteSpecs[2] =
	{
		{5, 5, 5, 0, DDPF_RGB, DDPF_FOURCC},
		{4, 4, 4, 1, DDPF_LUMINANCE, 0}
	};

	if(g_bNoFullbrites)
		return d3d_FindTextureFormat(noFullbriteSpecs, 2);
	else
		return d3d_FindTextureFormat(specs, 4);
}

static TextureFormat *d3d_GetLightmapTextureFormat()
{
	TextureFormatSpec specs[4] =
	{
		{5, 6, 5, 0, DDPF_RGB, DDPF_LUMINANCE},
		{5, 5, 5, 1, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{4, 4, 4, 4, DDPF_ALPHAPIXELS, DDPF_LUMINANCE},
		{8, 3, 3, 2, DDPF_ALPHAPIXELS, DDPF_LUMINANCE}
	};

	return d3d_FindTextureFormat(specs, 4);
}

// ------------------------------------------------------------------------------------------------------------------
// The rest of the unit's globals (bss; names ours).
// ------------------------------------------------------------------------------------------------------------------
RTextureNode	*g_pLightmapSysTextures[NUM_LIGHTMAPSIZES];	// 0x10053504 system memory copy source per page size
DLink			g_LightmapPages[NUM_LIGHTMAPSIZES];	// 0x10053510 the video memory lightmap pages per size
StructBank		g_TextureBank;						// 0x10053534 RTextures
#ifdef D3D_SDK242
float			g_LightmapUVScale[2];				// SDK 0x10049540 the lightmap stage's texture coordinate scale (u, v)
#define LIGHTMAP_UVSCALE	g_LightmapUVScale
#else
float			g_TextureUVScale[2][2];				// 0x10053550 texture coordinate scale per stage (u, v)
#define LIGHTMAP_UVSCALE	g_TextureUVScale[g_LightmapTextureStage]
#endif
RTexture_t		*g_pBoundTextures[2];				// 0x10053560 the texture bound to each stage (d3d_drawstate.cpp)
PaletteData		*g_pMasterPaletteData;				// 0x10053568 (SetMasterPalette)
TextureFormat	*g_TextureFormats[NUM_FORMATS];		// 0x1005356c
int				g_UploadCounts[NUM_TEXTURESIZES][NUM_TEXTURESIZES];	// 0x10053580 per (width, height) size index
static int		g_bUseMasterPalette;				// 0x10053260 the texture being created uses the master palette
static uint8	g_TextureSizeIndex[257];			// 0x10053264 size -> index of the next g_TextureSizes entry
static int		g_bRemapPalette;					// 0x10053368 ... through g_PaletteRemap
static uint8	g_PaletteRemap[256];				// 0x1005336c texture palette index -> master palette index

extern int		g_CV_ShowTextureUpload;				// 0x10052b9c "ShowTextureUpload"
extern int		g_CV_MipmapOffset;					// 0x10052ba0 "MipmapOffset"
extern int		g_CV_GroupOffsets[10];				// 0x10052c00 "GroupOffset0" .. "GroupOffset9"
extern int		g_CV_MasterPaletteMode;				// 0x10052c30 "MasterPaletteMode"
extern float	g_CV_ColorScale;					// 0x10052cc0 "ColorScale"

#define LTCLAMP(a, lo, hi)	((a) < (lo) ? (lo) : ((a) > (hi) ? (hi) : (a)))
// (ours) DirectDraw description set-up
#define SET_DESC_SIZE(d)	((d).dwSize = sizeof(d))
#define CLEAR_DESC(d)		memset(&(d), 0, sizeof(d)); SET_DESC_SIZE(d)

#define PALETTE_FULLBRITE_START		246		// (ours) the last palette entries get the alpha bit in the 16-bit tables

PaletteData *d3d_GetPaletteData(DEPalette_t *pPalette, int bDDPalette)
{
	PaletteData *pData;
	RPaletteColor *pColors, *pColor;
	TextureFormat *pFormat;
	WORD *pOut;
	uint32 i, j, k;
	WORD rRound, gRound, bRound, r, g, b, rPart, gPart, bPart, alphaMask;
	PALETTEENTRY entries[256];

	pData = (PaletteData*)g_pStruct->GetPaletteUnknown(pPalette);
	if(!pData)
	{
		pColors = (RPaletteColor*)g_pStruct->GetPaletteColours(pPalette);
		if(!pColors)
			return 0;

		pData = (PaletteData*)dalloc(sizeof(PaletteData));
		if(!pData)
			return 0;

		// The list insert is spelled out (m_pData first, then the head insert and the count): the binary stores
		// m_Link.m_pPrev before m_Link.m_pData, which dl_AddHead's nested inline order does not give.
		pData->m_Link.m_pData = pData;
		pData->m_pDDPalette = 0;
		pData->m_pPalette = pPalette;
		dl_Insert(&g_PaletteList.m_Head, &pData->m_Link);
		++g_PaletteList.m_nElements;

		for(i=0; i < 2; i++)
		{
			pFormat = g_TextureFormats[i];
			rRound = 1 << (pFormat->m_RBits - 1);
			gRound = 1 << (pFormat->m_GBits - 1);
			bRound = 1 << (pFormat->m_BBits - 1);

			pOut = pData->m_Colors[i];
			pColor = pColors;
			for(j=0; j < 256; j++)
			{
				// The channel is widened as a WORD before the rounding add (SDK 24.2a zero-extends it; and 0xffff).
				r = (WORD)RoundFloatToInt((float)((WORD)pColor->r + rRound) * g_CV_ColorScale);
				if(r > 255)
					r = 255;
				rPart = (WORD)(((r >> pFormat->m_Shifts[0]) << pFormat->m_Shifts[1]) & pFormat->m_Masks[0]);

				g = (WORD)RoundFloatToInt((float)((WORD)pColor->g + gRound) * g_CV_ColorScale);
				if(g > 255)
					g = 255;
				gPart = (WORD)(((g >> pFormat->m_Shifts[2]) << pFormat->m_Shifts[3]) & pFormat->m_Masks[1]);

				b = (WORD)RoundFloatToInt((float)((WORD)pColor->b + bRound) * g_CV_ColorScale);
				if(b > 255)
					b = 255;
				bPart = (WORD)(((b >> pFormat->m_Shifts[4]) << pFormat->m_Shifts[5]) & pFormat->m_Masks[2]);

				*pOut = rPart | gPart | bPart;
				pColor++;
				pOut++;
			}

			alphaMask = (WORD)pFormat->m_PF.dwRGBAlphaBitMask;
			for(k=PALETTE_FULLBRITE_START; k < 256; k++)
				pData->m_Colors[i][k] |= alphaMask;
		}

		g_pStruct->SetPaletteUnknown(pPalette, pData);
	}

	if(bDDPalette && !pData->m_pDDPalette)
	{
		pColors = (RPaletteColor*)g_pStruct->GetPaletteColours(pPalette);
		if(!pColors)
			return 0;

		for(i=0; i < 256; i++)
		{
			r = (WORD)RoundFloatToInt((float)(uint32)pColors[i].r * g_CV_ColorScale);
			entries[i].peRed = (BYTE)(r > 255 ? 255 : r);
			g = (WORD)RoundFloatToInt((float)(uint32)pColors[i].g * g_CV_ColorScale);
			entries[i].peGreen = (BYTE)(g > 255 ? 255 : g);
			b = (WORD)RoundFloatToInt((float)(uint32)pColors[i].b * g_CV_ColorScale);
			entries[i].peBlue = (BYTE)(b > 255 ? 255 : b);
			entries[i].peFlags = 0;
		}

		if(g_pDirectDraw->CreatePalette(DDPCAPS_8BIT|DDPCAPS_ALLOW256, entries, &pData->m_pDDPalette, 0) != DD_OK)
			return 0;
	}

	return pData;
}

static void d3d_FreePaletteData(PaletteData *pData)
{
	dl_Remove(&pData->m_Link);
	if(pData->m_pDDPalette)
		pData->m_pDDPalette->Release();

	if(pData->m_pPalette)
		g_pStruct->SetPaletteUnknown(pData->m_pPalette, 0);

	dfree(pData);
}

// Converts an 8-bit palettized image into a 16-bit surface through a palette table (pitch in pixels). OURS (name);
// the hand-written loops are in the binary (loopne / stosw / stosd: not compiler output). That the 1- / 4-pixel
// selection (mov/and/je and the jmp over the 4-pixel loop) is part of the same asm block is a strongly supported
// hypothesis, not proven original source: the binary tests with mov/and and branches with near jcc encodings even
// over short distances, as ICL's inline assembler emits, while its compiler tests a register and uses a short je for
// every C form tried (if, switch, %, != 0, a local copy); the label names are ours.
inline void d3d_ConvertTo16Bit(uint32 width, uint32 height, void *pDest, uint32 pitch, void *pSrc, WORD *pTable)
{
	uint32 skip;

	__asm
	{
		mov eax, width
		and eax, 3
		je Convert4
		mov edi, pDest
		mov esi, pSrc
		mov ecx, pitch
		sub ecx, width
		mov skip, ecx
		shl skip, 1
		xor ebx, ebx
		mov edx, pTable
	RowLoop1:
		mov ecx, width
	PixelLoop1:
		mov ebx, 0
		mov bl, [esi]
		inc esi
		shl ebx, 1
		mov ax, [edx+ebx]
		stosw
		loopnz PixelLoop1
		add edi, skip
		dec height
		jne RowLoop1
		jmp ConvertDone
	Convert4:
		mov edi, pDest
		mov esi, pSrc
		mov ecx, pitch
		sub ecx, width
		mov skip, ecx
		shl skip, 1
		xor ebx, ebx
		xor edx, edx
		shr width, 2
	RowLoop4:
		mov ecx, width
		push ebp
		mov ebp, pTable
	PixelLoop4:
		mov ebx, [esi]
		mov dl, bh
		inc esi
		mov ax, [ebp+edx*2]
		shl eax, 16
		mov dl, bl
		inc esi
		mov ax, [ebp+edx*2]
		stosd
		shr ebx, 16
		mov dl, bh
		inc esi
		mov ax, [ebp+edx*2]
		shl eax, 16
		mov dl, bl
		inc esi
		mov ax, [ebp+edx*2]
		stosd
		loopnz PixelLoop4
		pop ebp
		add edi, skip
		dec height
		jne RowLoop4
	ConvertDone:
	}
}

// Copies mipmaps iStartMip .. iStartMip+nMips-1 of pData into pSurface and its attached mipmap surfaces.
static int d3d_TransferTexture(TextureData_t *pData, LPDIRECTDRAWSURFACE4 pSurface, int iFormat, uint32 iStartMip, uint32 nMips)
{
	Counter cnt;
	TextureFormat *pFormat;
	PaletteData *pPalData;
	HRESULT hResult;
	DDSURFACEDESC2 ddsd;
	uint32 width, height;
	DDSCAPS2 mipCaps;
	LPDIRECTDRAWSURFACE4 pCur;
	uint32 iMip;
	TextureMipData *pMip;
	uint32 mipWidth, mipHeight, iSizeX, iSizeY;
	long pitch;
	uint8 *pSrc, *pDestLine, *pDestEnd, *pRemapSrc, *pRemapDest;
	uint32 x;
	uint32 nRepeat, i, nRepeatY;
	uint8 *pCopySrc, *pCopyDest, *pCopyEnd;
	uint32 ticks;						// (ours) the binary stores cnt_EndCounter's result in its own slot

	pFormat = g_TextureFormats[iFormat];
	pPalData = 0;
	if(pData->m_Flags & 2)
	{
		if(g_pMasterPaletteData && g_bUseMasterPalette)
		{
			pPalData = g_pMasterPaletteData;
		}
		else
		{
			pPalData = d3d_GetPaletteData(pData->m_pPalette, 0);
			if(!pPalData)
				return 0;
		}

		if((pFormat->m_PF.dwFlags & DDPF_PALETTEINDEXED8) && pPalData->m_pDDPalette)
		{
			hResult = pSurface->SetPalette(pPalData->m_pDDPalette);
			if(hResult != DD_OK)
				return 0;
		}
	}

	SET_DESC_SIZE(ddsd);
	ddsd.dwFlags = DDSD_HEIGHT|DDSD_WIDTH;
	pSurface->GetSurfaceDesc(&ddsd);
	width = ddsd.dwWidth;
	height = ddsd.dwHeight;
	{
		// (ours) copies for the statistics: the binary keeps them in registers across AddDebugMessage, which ICL
		// does only for values that are not live across the conversion asm
		uint32 w = width, h = height;
		AddDebugMessage(4, "Uploading a (%dx%d) texture", w, h);
		g_UploadCounts[g_TextureSizeIndex[w]][g_TextureSizeIndex[h]]++;
	}

	mipCaps.dwCaps = DDSCAPS_TEXTURE|DDSCAPS_MIPMAP;
	pCur = pSurface;
	for(iMip=iStartMip; iMip < iStartMip+nMips; iMip++)
	{
		pMip = &pData->m_Mips[iMip];
		if(!pCur)
			return 0;

		mipWidth = pMip->m_Width, mipHeight = pMip->m_Height;
		iSizeX = g_TextureSizeIndex[width];
		iSizeY = g_TextureSizeIndex[height];

		cnt_StartCounter(&cnt);
		SET_DESC_SIZE(ddsd);
		hResult = pCur->Lock(0, &ddsd, DDLOCK_WRITEONLY, 0);
		if(hResult != DD_OK)
			return 0;

		pitch = ddsd.lPitch >> 1;
		if(pFormat->m_PF.dwFlags & DDPF_PALETTEINDEXED8)
		{
			pSrc = pMip->m_Data;
			pDestLine = (uint8*)ddsd.lpSurface;
			pDestEnd = pDestLine + mipHeight * ddsd.lPitch;
			if(g_bRemapPalette)
			{
				for(; pDestLine != pDestEnd; pSrc += mipWidth, pDestLine += ddsd.lPitch)
				{
					pRemapDest = pDestLine;
					pRemapSrc = pSrc;
					x = mipWidth;
					// OURS spelling: the source cursor steps in its own statement. The retail binary updates the
					// destination cursor's home before the source cursor's (ICL 3.0), and the SDK 24.2a object keeps
					// g_PaletteRemap before g_SysToVidTicks in .bss (ICL 2.4); the forms that move the destination
					// step out of the store change that .bss order.
					while(x--)
					{
						*pRemapDest++ = g_PaletteRemap[*pRemapSrc];
						pRemapSrc++;
					}
				}
			}
			else
			{
				for(; pDestLine != pDestEnd; pDestLine += ddsd.lPitch, pSrc += mipWidth)
					memcpy(pDestLine, pSrc, mipWidth);
			}
		}
		else if(pData->m_Flags & 2)
		{
			WORD *pDest, *pDestEnd16, *pDestRow;
			uint8 *pAlphaRow, *pAlpha;

			pDest = (WORD*)ddsd.lpSurface;
			pDestEnd16 = pDest + mipHeight * pitch;
			pSrc = pMip->m_Data;
			d3d_ConvertTo16Bit(mipWidth, mipHeight, ddsd.lpSurface, pitch, pSrc, pPalData->m_Colors[iFormat]);

			if(pData->m_DtxFlags & DTX_ALPHAMASKS)
			{
				pAlphaRow = pMip->m_AlphaData;
				for(pDest=(WORD*)ddsd.lpSurface, pDestEnd16=pDest+mipHeight*pitch; pDest != pDestEnd16; pDest += pitch)
				{
					pAlpha = pAlphaRow;
					pDestRow = pDest;
					x = mipWidth >> 1;
					while(x--)
					{
						pDestRow[0] |= *pAlpha << 12;
						pDestRow[1] |= (*pAlpha & 0xF0) << 8;
						pDestRow += 2;
						pAlpha++;
					}
					pAlphaRow += mipWidth >> 1;
				}
			}
		}

		// Small mipmaps are tiled over the whole surface.
		nRepeat = width / mipWidth;
		for(i=1; i < nRepeat; i++)
		{
			pCopySrc = (uint8*)ddsd.lpSurface;
			pCopyDest = (uint8*)ddsd.lpSurface + i*mipWidth*2;
			pCopyEnd = pCopyDest + mipHeight*pitch*2;
			for(; pCopyDest != pCopyEnd; pCopySrc += pitch*2, pCopyDest += pitch*2)
				memcpy(pCopyDest, pCopySrc, mipWidth*2);
		}

		nRepeatY = height / mipHeight;
		for(i=1; i < nRepeatY; i++)
		{
			pCopySrc = (uint8*)ddsd.lpSurface;
			pCopyDest = (uint8*)ddsd.lpSurface + i*pitch*mipHeight*2;
			pCopyEnd = pCopyDest + pitch*mipHeight*2;
			for(; pCopyDest != pCopyEnd; pCopySrc += pitch*2, pCopyDest += pitch*2)
				memcpy(pCopyDest, pCopySrc, width*2);
		}

		pCur->Unlock(0);
		ticks = cnt_EndCounter(&cnt);
		g_SysToVidTicks += ticks;

		pCur->GetAttachedSurface(&mipCaps, &pCur);
		width >>= 1;
		height >>= 1;
	}

	return 1;
}

// Creates the texture surface (with its mipmaps) of a TextureData_t and fills it.
#ifdef D3D_SDK242
#define TEXTURE_STAGE	g_NormalTextureStage		// (SDK: every texture is created for the normal stage)
static int d3d_CreateTextureSurface(TextureData_t *pData, RTextureInfo *pInfo, int iFormat, uint32 iStartMip, int nMips)
#else
#define TEXTURE_STAGE	stage
static int d3d_CreateTextureSurface(TextureData_t *pData, RTextureInfo *pInfo, int iFormat, uint32 iStartMip, int nMips, uint32 stage)
#endif
{
	Counter cntCreate, cntUpload;
	DDSURFACEDESC2 ddsd;
	LPDIRECTDRAWSURFACE4 pSurface;
	LPDIRECT3DTEXTURE2 pD3DTexture;
	uint32 createTime, uploadTime, size;

	if(iStartMip >= 4)
		return 0;

	if(nMips <= 0)
		nMips = 1;

	if(iStartMip + nMips > 4)
		nMips = 4 - iStartMip;

	cnt_StartCounter(&cntCreate);

	CLEAR_DESC(ddsd);
	ddsd.dwFlags = DDSD_CAPS|DDSD_HEIGHT|DDSD_WIDTH|DDSD_PIXELFORMAT|DDSD_MIPMAPCOUNT|DDSD_TEXTURESTAGE;
	ddsd.ddsCaps.dwCaps = DDSCAPS_TEXTURE|DDSCAPS_MIPMAP|DDSCAPS_COMPLEX;
	ddsd.ddsCaps.dwCaps2 = DDSCAPS2_TEXTUREMANAGE|DDSCAPS2_OPAQUE;
	ddsd.dwWidth = pData->m_Mips[iStartMip].m_Width;
	ddsd.dwHeight = pData->m_Mips[iStartMip].m_Height;
	ddsd.dwMipMapCount = nMips;
	ddsd.dwTextureStage = TEXTURE_STAGE;
	memcpy(&ddsd.ddpfPixelFormat, &g_TextureFormats[iFormat]->m_PF, sizeof(ddsd.ddpfPixelFormat));

	if(g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY)
	{
		ddsd.dwWidth = ddsd.dwWidth > ddsd.dwHeight ? ddsd.dwWidth : ddsd.dwHeight;
		ddsd.dwHeight = ddsd.dwWidth > ddsd.dwHeight ? ddsd.dwWidth : ddsd.dwHeight;
	}

	if(g_pDirectDraw->CreateSurface(&ddsd, &pSurface, 0) != DD_OK)
	{
		AddDebugMessage(4, "Unable to create (%dx%d) texture surface.",
			ddsd.dwWidth, ddsd.dwHeight);
		return 0;
	}

	if(pSurface->QueryInterface(IID_IDirect3DTexture2, (void**)&pD3DTexture) != DD_OK)
	{
		pSurface->Release();
		AddDebugMessage(4, "Unable to get IDirect3DTexture2 interface from surface.");
		return 0;
	}

	createTime = cnt_EndCounter(&cntCreate);
	cnt_StartCounter(&cntUpload);
	if(!d3d_TransferTexture(pData, pSurface, iFormat, iStartMip, nMips))
	{
		pD3DTexture->Release();
		pSurface->Release();
		AddDebugMessage(4,
			"Unable to transfer texture data to video memory.");
		return 0;
	}
	uploadTime = cnt_EndCounter(&cntUpload);

	if(g_DeviceCaps.m_TriCaps.dwTextureCaps & D3DPTEXTURECAPS_SQUAREONLY)
	{
		size = pData->m_Mips[0].m_Width > pData->m_Mips[0].m_Height ? pData->m_Mips[0].m_Width : pData->m_Mips[0].m_Height;
		pInfo->m_UScale = pInfo->m_VScale = 1.0f / (float)size;
	}
	else
	{
		pInfo->m_UScale = 1.0f / (float)pData->m_Mips[0].m_Width;
		pInfo->m_VScale = 1.0f / (float)pData->m_Mips[0].m_Height;
	}

	pInfo->m_pSurface = pSurface;
	pInfo->m_pD3DTexture = pD3DTexture;
	AddDebugMessage(2, "(%dx%d): Create: %d, Upload: %d", ddsd.dwWidth, ddsd.dwHeight, createTime, uploadTime);
	return 1;
}

#ifdef D3D_SDK242
static RTextureNode *d3d_CreateAndLoadTexture(SharedTexture *pShared, TextureData_t *pData)
#else
static RTexture_t *d3d_CreateAndLoadTexture(SharedTexture *pShared, TextureData_t *pData, uint32 stage, uint32 flags)
#endif
{
	RTextureInfo info, *pInfo;
	RTextureNode *pTex;
	uint8 *pColors, *pMasterColors;
	DEPalette_t *pMasterPalette;
	int iFormat, iStartMip, nMips, nAvail, offset, shift, group;
	uint32 i, j, iMip, iBest, r, g, b;
	int best, dist;
	uint32 memUse;

	g_bUseMasterPalette = 0;
	g_bRemapPalette = 0;

	if(pData->m_DtxFlags & DTX_ALPHAMASKS)
	{
		iFormat = FORMAT_ALPHA;
	}
	else if(pData->m_DtxFlags & DTX_FULLBRITE)
	{
		if(g_bNoFullbrites)
			iFormat = FORMAT_NORMAL;
		else if(g_TextureFormats[FORMAT_NORMAL] && g_TextureFormats[FORMAT_NORMAL]->m_ABits > 0)
			iFormat = FORMAT_NORMAL;
		else
			iFormat = FORMAT_ALPHA;
	}
	else if(pData->m_DtxFlags & DTX_32BITSYSCOPY)
	{
		iFormat = FORMAT_NORMAL;
	}
	else
	{
		iFormat = FORMAT_NORMAL;
		if(g_TextureFormats[FORMAT_PALETTIZED] && g_pMasterPaletteData)
		{
			pMasterPalette = g_pMasterPaletteData->m_pPalette;
			if(pData->m_pPalette == pMasterPalette)
			{
				iFormat = FORMAT_PALETTIZED;
				g_bUseMasterPalette = 1;
			}
			else if(g_CV_MasterPaletteMode == 1)
			{
				pColors = (uint8*)g_pStruct->GetPaletteColours(pData->m_pPalette);
				if(pColors)
				{
					pMasterColors = (uint8*)g_pStruct->GetPaletteColours(pMasterPalette);
					if(pMasterColors)
					{
						for(i=0; i < 256; i++)
						{
							r = pColors[i*4+1];
							g = pColors[i*4+2];
							b = pColors[i*4+3];
							best = 0x50000;
							iBest = 0;
							for(j=0; j < 256; j++)
							{
								dist = (pMasterColors[j*4+1] - r) * (pMasterColors[j*4+1] - r) +
									(pMasterColors[j*4+2] - g) * (pMasterColors[j*4+2] - g) +
									(pMasterColors[j*4+3] - b) * (pMasterColors[j*4+3] - b);
								if(dist < best)
								{
									iBest = j;
									best = dist;
								}
							}
							g_PaletteRemap[i] = (uint8)iBest;
						}

						iFormat = FORMAT_PALETTIZED;
						g_bRemapPalette = 1;
						g_bUseMasterPalette = 1;
					}
				}
			}
		}
	}

	pInfo = &info;
	memset(pInfo, 0, sizeof(RTextureInfo));

	group = pData->m_TextureGroup;
	if(group > 9)
		group = 9;
	offset = g_CV_MipmapOffset + g_CV_GroupOffsets[group];
	iStartMip = LTCLAMP(offset, 0, 3);
	iStartMip = LTCLAMP(iStartMip, 0, pData->m_nMipmaps - 1);

	nMips = pData->m_nMipmapsToUse;
	if(!nMips)
		nMips = 4;

	nAvail = pData->m_nMipmaps - iStartMip;
	if(!nAvail)
		return 0;

	if(nMips <= 0)
		nMips = 1;
	else if(nMips > nAvail)
		nMips = nAvail;

#ifdef D3D_SDK242
	if(!d3d_CreateTextureSurface(pData, &info, iFormat, iStartMip, nMips))
		return 0;

	pTex = (RTextureNode*)sb_Allocate(&g_TextureBank);
	if(!pTex)
	{
		info.m_pSurface->Release();
		info.m_pD3DTexture->Release();
		return 0;
	}

	pTex->m_Tex = *pInfo;
	pTex->m_Tex.m_pData = pTex;
	pTex->m_b8Bit = (WORD)g_bUseMasterPalette;

	shift = !(g_TextureFormats[iFormat]->m_PF.dwFlags & DDPF_PALETTEINDEXED8);
	pTex->m_Tex.m_MemoryUse = 0;
	for(iMip=iStartMip; iMip < (uint32)(iStartMip+nMips); iMip++)
		pTex->m_Tex.m_MemoryUse += (pData->m_Mips[iMip].m_Width * pData->m_Mips[iMip].m_Height) << shift;

	pTex->m_pSharedTexture = pShared;
	pShared->m_pRenderData = pTex;

	pTex->m_bFullbrite = (pData->m_DtxFlags & DTX_FULLBRITE) != 0;
	pTex->m_Width = (WORD)pData->m_Mips[0].m_Width;
	pTex->m_Height = (WORD)pData->m_Mips[0].m_Height;
	pTex->m_Link.m_pData = pTex;
	dl_Insert(&g_Textures, &pTex->m_Link);

	memUse = pTex->m_Tex.m_MemoryUse;
	g_pStruct->m_TextureMemory += memUse;
	if(pTex->m_b8Bit)
		g_pStruct->m_TextureMemory8Bit += memUse;

	return pTex;
#else
	if(!d3d_CreateTextureSurface(pData, &info, iFormat, iStartMip, nMips, stage))
		return 0;

	pTex = (RTexture_t*)sb_Allocate(&g_TextureBank);
	if(!pTex)
	{
		info.m_pSurface->Release();
		info.m_pD3DTexture->Release();
		return 0;
	}

	pTex->m_pNext = 0;
	pTex->m_Flags = flags;
	pTex->m_Stage = (uint8)stage;
	*(RTextureInfo*)pTex = *pInfo;
	pTex->m_pData = pTex;
	pTex->m_b8Bit = (WORD)g_bUseMasterPalette;

	shift = !(g_TextureFormats[iFormat]->m_PF.dwFlags & DDPF_PALETTEINDEXED8);
	pTex->m_MemoryUse = 0;
	for(iMip=iStartMip; iMip < (uint32)(iStartMip+nMips); iMip++)
		pTex->m_MemoryUse += (pData->m_Mips[iMip].m_Width * pData->m_Mips[iMip].m_Height) << shift;

	pTex->m_pSharedTexture = pShared;
	if(!(flags & RT_NOTOWNED))
		pShared->m_pRenderData = pTex;

	pTex->m_bFullbrite = (pData->m_DtxFlags & DTX_FULLBRITE) != 0;
	pTex->m_Width = (WORD)pData->m_Mips[0].m_Width;
	pTex->m_Height = (WORD)pData->m_Mips[0].m_Height;
	pTex->m_Link.m_pData = pTex;
	dl_Insert(&g_Textures, &pTex->m_Link);

	memUse = pTex->m_MemoryUse;
	g_pStruct->m_TextureMemory += memUse;
	if(pTex->m_b8Bit)
		g_pStruct->m_TextureMemory8Bit += memUse;

	return pTex;
#endif
}

RTextureNode *d3d_CreateLightmapTexture(uint32 iSize, uint32 caps)
{
	TextureFormat *pFormat;
	int size;
	DDSURFACEDESC2 ddsd;
	LPDIRECTDRAWSURFACE4 pSurface;
	LPDIRECT3DTEXTURE2 pD3DTexture;
	RTextureNode *pTex;

	pFormat = g_TextureFormats[FORMAT_LIGHTMAP];
	if(!pFormat)
		return 0;

	size = g_LightmapPageSizes[iSize];
	CLEAR_DESC(ddsd);
	ddsd.dwFlags = DDSD_CAPS|DDSD_HEIGHT|DDSD_WIDTH|DDSD_PIXELFORMAT|DDSD_TEXTURESTAGE;
	ddsd.ddsCaps.dwCaps = caps;
	ddsd.dwWidth = size;
	ddsd.dwHeight = size;
	ddsd.dwTextureStage = g_LightmapTextureStage;
	memcpy(&ddsd.ddpfPixelFormat, &pFormat->m_PF, sizeof(ddsd.ddpfPixelFormat));

	if(g_pDirectDraw->CreateSurface(&ddsd, &pSurface, 0) != DD_OK)
		return 0;

	if(pSurface->QueryInterface(IID_IDirect3DTexture2, (void**)&pD3DTexture) != DD_OK)
	{
		pSurface->Release();
		return 0;
	}

	pTex = (RTextureNode*)sb_Allocate_z(&g_TextureBank);
	if(!pTex)
	{
		pSurface->Release();
		pD3DTexture->Release();
		return 0;
	}

#ifdef D3D_SDK242
	pTex->m_Tex.m_pSurface = pSurface;
	pTex->m_Tex.m_pD3DTexture = pD3DTexture;
	pTex->m_Tex.m_pData = pTex;
	pTex->m_pSharedTexture = 0;
	pTex->m_Width = (WORD)size;
	pTex->m_Link.m_pData = 0;
	pTex->m_bFullbrite = 0;
	pTex->m_Height = (WORD)size;
	pTex->m_Tex.m_FrameCode = 0;
	pTex->m_Tex.m_VScale = pTex->m_Tex.m_UScale = 1.0f / (float)size;
#else
	pTex->m_pSurface = pSurface;
	pTex->m_pD3DTexture = pD3DTexture;
	pTex->m_pData = pTex;
	pTex->m_pSharedTexture = 0;
	pTex->m_Width = (WORD)size;
	pTex->m_Link.m_pData = 0;
	pTex->m_bFullbrite = 0;
	pTex->m_Height = (WORD)size;
	pTex->m_FrameCode = 0;
	pTex->m_VScale = pTex->m_UScale = 1.0f / (float)size;
#endif
	return pTex;
}

inline void d3d_AddToPage(uint32 i, RTextureNode *pTex)
{
	pTex->m_Link.m_pData = pTex;
	dl_Insert(&g_LightmapPages[i], &pTex->m_Link);
}

static void d3d_InitLightmapPages()
{
	uint32 i, j;
	RTextureNode *pTex;

	if(!g_TextureFormats[FORMAT_LIGHTMAP])
		return;

	for(i=0; i < NUM_LIGHTMAPSIZES; i++)
	{
		for(j=0; j < g_nLightmapPages[i]; j++)
		{
			if((pTex = d3d_CreateLightmapTexture(i, DDSCAPS_TEXTURE|DDSCAPS_VIDEOMEMORY)) != 0)
			{
				pTex->m_Link.m_pData = pTex;
				dl_Insert(&g_LightmapPages[i], &pTex->m_Link);
			}

			g_pLightmapSysTextures[i] = d3d_CreateLightmapTexture(i, DDSCAPS_TEXTURE|DDSCAPS_SYSTEMMEMORY);
		}
	}
}

#ifdef D3D_SDK242
// The texture release (SDK: an inline function; no symbol in the build).
inline void d3d_FreeTexture(RTextureNode *pTex)
{
	int i;
	uint32 memUse;

	if(pTex->m_pSharedTexture)
	{
		pTex->m_pSharedTexture->m_pRenderData = 0;
		pTex->m_pSharedTexture = 0;
	}

	memUse = pTex->m_Tex.m_MemoryUse;
	g_pStruct->m_TextureMemory -= memUse;
	if(pTex->m_b8Bit)
		g_pStruct->m_TextureMemory8Bit -= memUse;

	for(i=0; i < 2; i++)
	{
		if(&pTex->m_Tex == g_pBoundTextures[i])
			g_pBoundTextures[i] = 0;
	}

	if(pTex->m_Tex.m_pD3DTexture)
		pTex->m_Tex.m_pD3DTexture->Release();

	if(pTex->m_Tex.m_pSurface)
		pTex->m_Tex.m_pSurface->Release();

	if(pTex->m_Link.m_pData)
		dl_Remove(&pTex->m_Link);

	sb_Free(&g_TextureBank, pTex);
}
#else
static void d3d_FreeTexture(RTexture_t *pTex, int bForce);
#endif
void d3d_FreeAllTextures(void);

void d3d_TermTextures()
{
	DLink *pCur, *pNext;

	if(!g_bTexturesInitted)
		return;

	d3d_FreeAllTextures();
	sb_Term(&g_TextureBank);
	g_pMasterPaletteData = 0;

	for(pCur=g_PaletteList.m_Head.m_pNext; pCur != &g_PaletteList.m_Head; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		d3d_FreePaletteData((PaletteData*)pCur->m_pData);
	}
	dl_InitList(&g_PaletteList);

	for(pCur=g_TextureFormatList.m_pNext; pCur != &g_TextureFormatList; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		dfree(pCur->m_pData);
	}
	dl_TieOff(&g_TextureFormatList);

	memset(g_TextureFormats, 0, NUM_FORMATS*sizeof(TextureFormat*));
	g_bTexturesInitted = 0;
	AddDebugMessage(1, "HD to system ticks: %d", g_HDToSysTicks);
	AddDebugMessage(1, "Sys to vid mem ticks: %d", g_SysToVidTicks);
}

#ifdef D3D_SDK242
void d3d_FreeAllTextures(void)
{
	DLink *pCur, *pNext;
	uint32 i;

	for(pCur=g_Textures.m_pNext; pCur != &g_Textures; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		d3d_FreeTexture((RTextureNode*)pCur->m_pData);
	}
	dl_TieOff(&g_Textures);

	for(i=0; i < NUM_LIGHTMAPSIZES; i++)
	{
		for(pCur=g_LightmapPages[i].m_pNext; pCur != &g_LightmapPages[i]; pCur=pNext)
		{
			pNext = pCur->m_pNext;
			d3d_FreeTexture((RTextureNode*)pCur->m_pData);
		}
		dl_TieOff(&g_LightmapPages[i]);

		if(g_pLightmapSysTextures[i])
		{
			d3d_FreeTexture(g_pLightmapSysTextures[i]);
			g_pLightmapSysTextures[i] = 0;
		}
	}
}
#else
void d3d_FreeAllTextures(void)
{
	DLink *pCur, *pNext;
	uint32 i;

	for(pCur=g_Textures.m_pNext; pCur != &g_Textures; pCur=pNext)
	{
		pNext = pCur->m_pNext;
		d3d_FreeTexture((RTexture_t*)pCur->m_pData, 0);
	}
	dl_TieOff(&g_Textures);

	for(i=0; i < NUM_LIGHTMAPSIZES; i++)
	{
		for(pCur=g_LightmapPages[i].m_pNext; pCur != &g_LightmapPages[i]; pCur=pNext)
		{
			pNext = pCur->m_pNext;
			d3d_FreeTexture((RTexture_t*)pCur->m_pData, 0);
		}
		dl_TieOff(&g_LightmapPages[i]);

		if(g_pLightmapSysTextures[i])
		{
			d3d_FreeTexture(g_pLightmapSysTextures[i], 0);
			g_pLightmapSysTextures[i] = 0;
		}
	}
}

static void d3d_FreeTexture(RTexture_t *pTex, int bForce)
{
	RTexture_t *pCur, *pNext;
	int i;
	uint32 memUse;

	if(pTex->m_Flags & RT_NOTOWNED)
	{
		if(!bForce)
			return;
	}
	else
	{
		for(pCur=pTex->m_pNext; pCur; pCur=pNext)
		{
			pNext = pCur->m_pNext;
			d3d_FreeTexture(pCur, 1);
		}
	}

	if(pTex->m_pSharedTexture)
	{
		pTex->m_pSharedTexture->m_pRenderData = 0;
		pTex->m_pSharedTexture = 0;
	}

	memUse = pTex->m_MemoryUse;
	g_pStruct->m_TextureMemory -= memUse;
	if(pTex->m_b8Bit)
		g_pStruct->m_TextureMemory8Bit -= memUse;

	for(i=0; i < 2; i++)
	{
		if(pTex == g_pBoundTextures[i])
			g_pBoundTextures[i] = 0;
	}

	if(pTex->m_pD3DTexture)
		pTex->m_pD3DTexture->Release();

	if(pTex->m_pSurface)
		pTex->m_pSurface->Release();

	if(pTex->m_Link.m_pData)
		dl_Remove(&pTex->m_Link);

	sb_Free(&g_TextureBank, pTex);
}
#endif

void d3d_ClearTextureUploadStats()
{
	if(g_CV_ShowTextureUpload)
		memset(g_UploadCounts, 0, sizeof(g_UploadCounts));
}

void d3d_ShowTextureUploadStats()
{
	uint32 x, y;

	if(!g_CV_ShowTextureUpload)
		return;

	g_pStruct->CPrint("- Texture uploads ------");
	g_pStruct->CPrint("- ");
	for(y=0; y < NUM_TEXTURESIZES; y++)
	{
		for(x=0; x < NUM_TEXTURESIZES; x++)
		{
			if(g_UploadCounts[y][x])
				g_pStruct->CPrint("- Uploaded %d (%dx%d) textures", g_UploadCounts[y][x], g_TextureSizes[y], g_TextureSizes[x]);
		}
	}
	g_pStruct->CPrint("------------------------");
}

void d3d_ListTextureFormats(void)
{
	DLink *pCur;

	for(pCur=g_TextureFormatList.m_pNext; pCur != &g_TextureFormatList; pCur=pCur->m_pNext)
		d3d_PrintFormatInfo("", (TextureFormat*)pCur->m_pData);

	d3d_PrintFormatInfo("[ALPHA] - ",
		g_TextureFormats[FORMAT_ALPHA]);
	d3d_PrintFormatInfo("[NORMAL] - ",
		g_TextureFormats[FORMAT_NORMAL]);
	d3d_PrintFormatInfo("[PALETTIZED] - ",
		g_TextureFormats[FORMAT_PALETTIZED]);
	d3d_PrintFormatInfo("[INTERFACE] - ",
		g_TextureFormats[FORMAT_INTERFACE]);
	d3d_PrintFormatInfo("[LIGHTMAP] - ",
		g_TextureFormats[FORMAT_LIGHTMAP]);
}

#ifdef D3D_SDK242
RTextureNode *d3d_LoadTexture(SharedTexture *pShared)
{
	Counter cnt;
	uint32 unused;
	TextureData_t *pData;
	RTextureNode *pTex;

	cnt_StartCounter(&cnt);
	pData = (TextureData_t*)g_pStruct->GetTexture(pShared, &unused);
	if(!pData)
		return 0;

	g_HDToSysTicks += cnt_EndCounter(&cnt);
	pTex = d3d_CreateAndLoadTexture(pShared, pData);
	g_pStruct->FreeTexture(pShared);
	return pTex;
}
#else
RTexture_t *d3d_LoadTexture(SharedTexture *pShared, uint32 stage, uint32 flags)
{
	Counter cnt;
	uint32 unused;
	TextureData_t *pData;
	RTexture_t *pTex;

	cnt_StartCounter(&cnt);
	pData = (TextureData_t*)g_pStruct->GetTexture(pShared, &unused);
	if(!pData)
		return 0;

	g_HDToSysTicks += cnt_EndCounter(&cnt);
	pTex = d3d_CreateAndLoadTexture(pShared, pData, stage, flags);
	g_pStruct->FreeTexture(pShared);
	return pTex;
}
#endif

// The lightmap of a world polygon as the world draw code hands it to d3d_BindLightmap (layouts from the binary,
// names ours): the polygon's lightmap surface and its rectangle in it.
struct LMSurface
{
	uint32					m_Unknown00[4];
	LPDIRECTDRAWSURFACE4	m_pSurface;			// +0x10
};

struct LMPoly
{
	uint32		m_Unknown00[11];
	LMSurface	*m_pLightmap;			// +0x2c
	uint8		m_LMX, m_LMY;			// +0x30 the rectangle in m_pLightmap
	uint8		m_LMWidth, m_LMHeight;	// +0x32
};

struct LMSceneDesc
{
	uint32		m_Unknown00[6];
	uint32		*m_pTicks_LightmapUpload;	// +0x18 (ours)
};

extern LMSceneDesc	*g_pSceneDesc;			// 0x10052a68 (r_InitFrame)
extern WORD			g_CurFrameCode;			// 0x10052a5c
extern int			g_nLightmapUploads;		// 0x100529dc (cleared per frame)
extern int			g_nLightmapUploadFailures;	// 0x100529e0

// Builds the polygon's lightmap into the system memory page texture (0x100361f0, the lightmap unit).
int d3d_BuildLightmap(LMPoly *pPoly, void *pData, long pitch, uint32 width, uint32 height, void *pData2, long pitch2);

// Copies a polygon's lightmap into the least recently used video memory page of its size and binds it to the
// lightmap texture stage.
int d3d_BindLightmap(LMPoly *pPoly)
{
	uint32 i, width;
	DLink *pList;
	LMSurface *pLightmap;
	RTextureNode *pSysTex, *pTex;
	LPDIRECTDRAWSURFACE4 pSysSurface;
	DDSURFACEDESC2 ddsd;
	RECT srcRect, lockRect;
	int bBuilt, bRet;
	float *pUVScale;

	if(!pPoly->m_pLightmap)
		return 0;

	pList = 0;
	width = (uint32)pPoly->m_LMWidth;
	for(i=0; i < NUM_LIGHTMAPSIZES; i++)
	{
		if(width <= g_LightmapPageSizes[i] && pPoly->m_LMHeight <= g_LightmapPageSizes[i])
		{
			pList = &g_LightmapPages[i];
			break;
		}
	}

	if(!pList || pList == pList->m_pNext)
		return 0;

	{
		CountAdder cntAdd(g_pSceneDesc->m_pTicks_LightmapUpload);

		bRet = 0;
		pLightmap = pPoly->m_pLightmap;
		CLEAR_DESC(ddsd);
		srcRect.left = pPoly->m_LMX;
		srcRect.top = pPoly->m_LMY;
		srcRect.right = pPoly->m_LMX + pPoly->m_LMWidth;
		srcRect.bottom = pPoly->m_LMY + pPoly->m_LMHeight;
		g_nLightmapUploads++;

		pSysTex = g_pLightmapSysTextures[i];
		pSysSurface = TEX(pSysTex)->m_pSurface;
		lockRect.top = 0;
		lockRect.left = 0;
		lockRect.right = pPoly->m_LMWidth;
		lockRect.bottom = pPoly->m_LMHeight;
		if(pSysSurface->BltFast(0, 0, pLightmap->m_pSurface, &srcRect, DDBLTFAST_WAIT) == DD_OK)
		{
			if(pSysSurface->Lock(&lockRect, &ddsd, DDLOCK_WAIT|DDLOCK_NOSYSLOCK, 0) == DD_OK)
			{
				bBuilt = d3d_BuildLightmap(pPoly, ddsd.lpSurface, ddsd.lPitch, pPoly->m_LMWidth, pPoly->m_LMHeight,
					ddsd.lpSurface, ddsd.lPitch);
				pSysSurface->Unlock(&lockRect);

				if(bBuilt)
				{
					pTex = (RTextureNode*)pList->m_pNext->m_pData;
					if(TEX(pTex)->m_FrameCode == g_CurFrameCode)
						g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FLUSHBATCH, 0);
					else
						TEX(pTex)->m_FrameCode = g_CurFrameCode;

					if(TEX(pTex)->m_pD3DTexture->Load(TEX(pSysTex)->m_pD3DTexture) == DD_OK)
					{
						dl_Remove(&pTex->m_Link);
						dl_Insert(pList->m_pPrev, &pTex->m_Link);
						g_pBoundTextures[g_LightmapTextureStage] = TEX(pTex);
						g_pD3DDevice->SetTexture(g_LightmapTextureStage, TEX(pTex)->m_pD3DTexture);
						pUVScale = LIGHTMAP_UVSCALE;
#ifdef D3D_SDK242
						pUVScale[0] = pUVScale[1] = g_LightmapPageUVScale[i];	// (SDK build: the opposite chain)
#else
						pUVScale[1] = pUVScale[0] = g_LightmapPageUVScale[i];
#endif
						bRet = 1;
					}
				}
				else
				{
					g_nLightmapUploadFailures++;
				}
			}
		}
	}

	return bRet;
}

#ifdef D3D_SDK242
void d3d_BindTexture(SharedTexture *pTexture)
{
	d3d_LoadTexture(pTexture);
}

void d3d_UnbindTexture(SharedTexture *pTexture)
{
	if(pTexture->m_pRenderData)
		d3d_FreeTexture(pTexture->m_pRenderData);
}
#else
int d3d_IsTextureFullbrite(SharedTexture *pShared, uint32 stage)
{
	if(!pShared->m_pRenderData)
	{
		if(!d3d_LoadTexture(pShared, stage, 0))
			return 0;
	}

	return pShared->m_pRenderData->m_bFullbrite;
}

void d3d_BindTexture(SharedTexture *pTexture)
{
	if(!pTexture->m_pRenderData)
		d3d_LoadTexture(pTexture, g_NormalTextureStage, 0);
}

void d3d_UnbindTexture(SharedTexture *pTexture)
{
	RTexture_t *pTex;

	pTex = pTexture->m_pRenderData;
	if(pTex)
		d3d_FreeTexture(pTex, 0);
}
#endif

int d3d_QueryDeletePalette(DEPalette_t *pPalette)
{
	PaletteData *pData;

	pData = (PaletteData*)g_pStruct->GetPaletteUnknown(pPalette);
	if(pData)
	{
		if(pData == g_pMasterPaletteData)
			return 0;

		d3d_FreePaletteData(pData);
	}

	return 1;
}

int d3d_SetMasterPalette(SharedTexture *pTexture)
{
	TextureData_t *pData;

	g_pMasterPaletteData = 0;
	if(!pTexture)
		return 1;

	pData = (TextureData_t*)g_pStruct->GetTexture(pTexture, 0);
	if(!pData)
		return 0;

	g_pMasterPaletteData = d3d_GetPaletteData(pData->m_pPalette, 1);
	if(!g_pMasterPaletteData)
	{
		g_pStruct->FreeTexture(pTexture);
		return 0;
	}

	return 1;
}

void d3d_InitLightmapStuff();		// 0x10036970 (ours)

int d3d_InitTextures()
{
	uint32 i;
	DLink *pCur;
	TextureFormat *pFormat;

	memset(g_TextureFormats, 0, NUM_FORMATS*sizeof(TextureFormat*));
	g_pBoundTextures[0] = g_pBoundTextures[1] = 0;
	g_pMasterPaletteData = 0;
	dl_InitList(&g_PaletteList);
	dl_TieOff(&g_TextureFormatList);
	dl_TieOff(&g_Textures);
	for(i=0; i < NUM_LIGHTMAPSIZES; i++)
	{
		dl_TieOff(&g_LightmapPages[i]);
		g_pLightmapSysTextures[i] = 0;
	}

	sb_Init(&g_TextureBank, sizeof(RTextureNode), 80);

	for(i=0; i < NUM_TEXTURESIZES; i++)
		memset(g_TextureSizeIndex, (NUM_TEXTURESIZES-1)-i, g_TextureSizes[(NUM_TEXTURESIZES-1)-i]+1);

	g_bTexturesInitted = 1;
	g_HDToSysTicks = g_SysToVidTicks = 0;

	g_pD3DDevice->EnumTextureFormats(d3d_EnumTextureFormatsCallback, 0);

	g_TextureFormats[FORMAT_ALPHA] = d3d_GetAlphaTextureFormat();
	g_TextureFormats[FORMAT_NORMAL] = d3d_GetNormalTextureFormat();
	g_TextureFormats[FORMAT_LIGHTMAP] = d3d_GetLightmapTextureFormat();
	g_TextureFormats[FORMAT_INTERFACE] = d3d_GetInterfaceTextureFormat();

	g_TextureFormats[FORMAT_PALETTIZED] = 0;
	pFormat = 0;
	for(pCur=g_TextureFormatList.m_pNext; pCur != &g_TextureFormatList; pCur=pCur->m_pNext)
	{
		if(((TextureFormat*)pCur->m_pData)->m_PF.dwFlags & DDPF_PALETTEINDEXED8)
		{
			pFormat = (TextureFormat*)(pCur->m_pData);
			break;
		}
	}

	if(pFormat)
	{
		g_TextureFormats[FORMAT_PALETTIZED] = pFormat;
		g_pStruct->CPrint("Selected 8 bit texture format.");
	}
	else
	{
		g_pStruct->CPrint("Couldn't find suitable 8 bit texture format.");
	}

	if(!g_TextureFormats[FORMAT_LIGHTMAP])
	{
		AddDebugMessage(0,
			"Warning: device not lightmap capable.");
		g_bLightmapping = 0;
	}

	if(!g_TextureFormats[FORMAT_ALPHA] && !g_TextureFormats[FORMAT_NORMAL])
	{
		AddDebugMessage(1, "Couldn't find a usable texture format.");
		d3d_TermTextures();
		return 0;
	}

	if(!g_TextureFormats[FORMAT_ALPHA])
		g_TextureFormats[FORMAT_ALPHA] = g_TextureFormats[FORMAT_NORMAL];

	if(!g_TextureFormats[FORMAT_NORMAL])
		g_TextureFormats[FORMAT_NORMAL] = g_TextureFormats[FORMAT_ALPHA];

	d3d_InitLightmapPages();
	d3d_InitLightmapStuff();
	return 1;
}
