// BINARY_DECOMPILED, ordinary-source proposal for B2 d3d.ren RVA 0x1bcf0.
// The canonical d3d_ReadConsoleVariables at 0x16590 calls this once after its
// 95-entry RConVar table walk. The symbol name/signature are already declared
// by common_stuff.cpp; this private TU supplies only the missing body.
#include <math.h>
#include <string.h>
#include "r_common.h"
#include <stddef.h>

// Existing device-capability record, same canonical tag/fields as d3d_init.cpp.
struct D3DDeviceCaps
	{
	int				m_bSrcBlendSrcColor;	// +0x00 dpcTriCaps.dwSrcBlendCaps & D3DPBLENDCAPS_SRCCOLOR
	int				m_bDestBlendSrcAlpha;	// +0x04 dpcTriCaps.dwDestBlendCaps & D3DPBLENDCAPS_SRCALPHA
	int				m_bTexBlendAdd;			// +0x08 dpcTriCaps.dwTextureBlendCaps & D3DPTBLENDCAPS_ADD
	int				m_bTexBlendModulate;	// +0x0c dpcTriCaps.dwTextureBlendCaps & D3DPTBLENDCAPS_MODULATE
	int				m_bDither;				// +0x10 dpcTriCaps.dwRasterCaps & D3DPRASTERCAPS_DITHER
	int				m_bDrawPrimTLVertex;	// +0x14 dwDevCaps & D3DDEVCAPS_DRAWPRIMTLVERTEX
	int				m_bTexVideoMemory;		// +0x18 dwDevCaps & D3DDEVCAPS_TEXTUREVIDEOMEMORY
	int				m_bTexSystemMemory;		// +0x1c dwDevCaps & D3DDEVCAPS_TEXTURESYSTEMMEMORY
	int				m_bTexNonLocalVidMem;	// +0x20 dwDevCaps & D3DDEVCAPS_TEXTURENONLOCALVIDMEM
	int				m_ZBufferBitDepth;		// +0x24 (-1: none of 8/16/24/32)
	int				m_RenderBitDepth;		// +0x28
	DWORD			m_TextureMemory;		// +0x2c GetAvailableVidMem(DDSCAPS_TEXTURE) total
	DWORD			m_VideoMemory;			// +0x30 GetAvailableVidMem(DDSCAPS_VIDEOMEMORY) total
	D3DDEVICEDESC	m_Desc;					// +0x34
	D3DPRIMCAPS		m_TriCaps;				// +0x130
};
extern D3DDeviceCaps g_DeviceCaps;
typedef char OursRasterCapsAt138[(offsetof(D3DDeviceCaps,m_TriCaps)+offsetof(D3DPRIMCAPS,dwRasterCaps)==0x138)?1:-1];

// Canonical existing renderer/device symbols.
extern LPDIRECTDRAWCOLORCONTROL g_pColorControl; // d3d_init.cpp, B2 +0x52af4
extern int g_CV_CoolFog;                        // common_draw.cpp, B2 +0x52bec
extern float g_CV_FogNearZ;                     // B2 +0x52bd4
extern float g_CV_FogFarZ;                      // B2 +0x4e130
extern int g_CV_FogEnable;                      // d3d_draw.cpp, B2 +0x52bd8
extern DWORD g_MipMapBias;                      // d3d_init.cpp, raw state value at B2 +0x52b70

// Console-variable links identified in the shipping 20-byte RConVar table.
// These OURS ordinary owners use the measured defaults. RConVar link/table
// source remains an explicit integration dependency; no fixed placement is used.
extern float ours_CV_Gamma4e114; // Common convar provider owns native linked storage.
extern int ours_CV_FogR4e124; // Common convar provider owns native linked storage.
extern int ours_CV_FogG4e128; // Common convar provider owns native linked storage.
extern int ours_CV_FogB4e12c; // Common convar provider owns native linked storage.
extern int ours_CV_Dither4e18c; // Common convar provider owns native linked storage.

// Ordinary recovered cache owners; labels OURS, initial flags zero. Fields
// are independent C++ variables, with no fixed addresses or placement rules.
// Raster caps at531dc belong to g_DeviceCaps.m_TriCaps, not a detached global.
extern int g_CV_Bilinear; // existing optimized-surface shared selector at52b54
int ours_GammaCacheValid52b48;
float ours_GammaCacheValue52b44;
int ours_FogCacheValid52b40;
int ours_FogCacheEnable52b3c;
int ours_FogCacheR52b30;
int ours_FogCacheG52b34;
int ours_FogCacheB52b38;
float ours_FogCacheNear52b2c;
float ours_FogCacheFar52b28;
float ours_FogChannelsNormalized52bc0[3];   // stores at +0,+4,+8
float ours_FogDerivedValues52bb0[4];        // stores at +0,+4,+8,+0xc
int ours_MipmapBiasCacheValid52b24;
float ours_MipmapBiasCacheValue52b20;
int ours_DitherCacheValid52b1c;
int ours_DitherCacheValue52b18;
int ours_FilterCacheValid52b14;
int ours_FilterCacheValue52b10;

void d3d_ReadExtraConsoleVariables()
{
    DDCOLORCONTROL colorControl;
    HRESULT hResult;

    if (!g_pD3DDevice)
        return;

    // Gamma: the raw value 1.0 becomes 100; color-control gamma is applied when it changes.
    if (ours_CV_Gamma4e114 == 1.0f)
        ours_CV_Gamma4e114 = 100.0f;

    if (!ours_GammaCacheValid52b48 || ours_CV_Gamma4e114 != ours_GammaCacheValue52b44)
    {
        if (g_pColorControl)
        {
            memset(&colorControl, 0, sizeof(colorControl));
            colorControl.dwSize = sizeof(colorControl);
            colorControl.dwFlags = DDCOLOR_GAMMA;
            colorControl.lGamma = (LONG)DCLAMP(ours_CV_Gamma4e114, 40.0f, 100.0f);
            hResult = g_pColorControl->SetColorControls(&colorControl);
            if (hResult != DD_OK)
                g_pStruct->CPrint("Error changing gamma (0x%x)", hResult & 0xffff);
        }

        ours_GammaCacheValue52b44 = ours_CV_Gamma4e114;
        ours_GammaCacheValid52b48 = 1;
    }

    // Fog needs table fog and a non-empty range.
    if (!(g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_FOGTABLE))
        g_CV_FogEnable = 0;

    if (g_CV_FogNearZ == g_CV_FogFarZ)
        g_CV_FogEnable = 0;

    if (!ours_FogCacheValid52b40 ||
        ours_FogCacheEnable52b3c != g_CV_FogEnable ||
        ours_FogCacheR52b30 != ours_CV_FogR4e124 ||
        ours_FogCacheG52b34 != ours_CV_FogG4e128 ||
        ours_FogCacheB52b38 != ours_CV_FogB4e12c ||
        fabs(ours_FogCacheNear52b2c - g_CV_FogNearZ) > 0.001f ||
        fabs(ours_FogCacheFar52b28 - g_CV_FogFarZ) > 0.001f)
    {
        ours_FogChannelsNormalized52bc0[0] = (float)ours_CV_FogR4e124 * (1.0f / 255.0f);
        ours_FogChannelsNormalized52bc0[1] = (float)ours_CV_FogG4e128 * (1.0f / 255.0f);
        ours_FogChannelsNormalized52bc0[2] = (float)ours_CV_FogB4e12c * (1.0f / 255.0f);

        if (g_CV_CoolFog)
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
        else
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);

        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGCOLOR,
            D3DRGB(ours_FogChannelsNormalized52bc0[0], ours_FogChannelsNormalized52bc0[1],
                   ours_FogChannelsNormalized52bc0[2]));
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_CV_FogNearZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_CV_FogFarZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_CV_FogEnable);

        ours_FogDerivedValues52bb0[0] = (ours_FogChannelsNormalized52bc0[0] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[1] = (ours_FogChannelsNormalized52bc0[1] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[2] = (ours_FogChannelsNormalized52bc0[2] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[3] = g_CV_FogFarZ - g_CV_FogNearZ;

        ours_FogCacheEnable52b3c = g_CV_FogEnable;
        ours_FogCacheR52b30 = ours_CV_FogR4e124;
        ours_FogCacheG52b34 = ours_CV_FogG4e128;
        ours_FogCacheB52b38 = ours_CV_FogB4e12c;
        ours_FogCacheNear52b2c = g_CV_FogNearZ;
        ours_FogCacheFar52b28 = g_CV_FogFarZ;
        ours_FogCacheValid52b40 = 1;
    }

    // MIPMAPLODBIAS, compared as the float the raw state DWORD holds.
    if (!ours_MipmapBiasCacheValid52b24 || ours_MipmapBiasCacheValue52b20 != *(float *)&g_MipMapBias)
    {
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, g_MipMapBias);
        ours_MipmapBiasCacheValue52b20 = *(float *)&g_MipMapBias;
        ours_MipmapBiasCacheValid52b24 = 1;
    }

    if (!ours_DitherCacheValid52b1c || ours_DitherCacheValue52b18 != ours_CV_Dither4e18c)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DITHERENABLE, ours_CV_Dither4e18c);
            ours_DitherCacheValue52b18 = ours_CV_Dither4e18c;
            ours_DitherCacheValid52b1c = 1;
        }
    }

    if (!ours_FilterCacheValid52b14 || ours_FilterCacheValue52b10 != g_CV_Bilinear)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, g_CV_Bilinear ? D3DTFN_LINEAR : D3DTFN_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, g_CV_Bilinear ? D3DTFG_LINEAR : D3DTFG_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
            ours_FilterCacheValue52b10 = g_CV_Bilinear;
            ours_FilterCacheValid52b14 = 1;
        }
    }
}
