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
float ours_CV_Gamma4e114 = 100.0f;
int ours_CV_FogR4e124 = 255;
int ours_CV_FogG4e128 = 255;
int ours_CV_FogB4e12c = 255;
int ours_CV_Dither4e18c = 1;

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

static int ours_FloatIsUnordered(float a, float b)
{
    return (a != a) || (b != b);
}

// Native FCOM/SAHF branches use JNE/JBE/JA; on an unordered compare, ZF/CF
// affect those branches as recorded in the function evidence.
static int ours_FloatEqualOrUnordered(float a, float b)
{
    return (a == b) || ours_FloatIsUnordered(a, b);
}

static DWORD ours_FloatBits(float value)
{
    union { float f; DWORD u; } bits;
    bits.f = value;
    return bits.u;
}

void d3d_ReadExtraConsoleVariables()
{
    if (!g_pD3DDevice)
        return;

    // Gamma: the shipping code changes the raw value 1.0f to 100.0f, then
    // applies color-control gamma only when its input cache changes.
    {
        union { float f; uint32 u; } gammaBits;
        gammaBits.f = ours_CV_Gamma4e114;
        if (gammaBits.u == 0x3f800000)
            ours_CV_Gamma4e114 = 100.0f;

        if (!ours_GammaCacheValid52b48 ||
            !ours_FloatEqualOrUnordered(ours_GammaCacheValue52b44,
                                        ours_CV_Gamma4e114))
        {
            if (g_pColorControl)
            {
                DDCOLORCONTROL colorControl;
                union { float f; uint32 u; } gammaRaw;
                float gammaValue = ours_CV_Gamma4e114;
                LONG gammaInteger;
                HRESULT result;

                memset(&colorControl, 0, 0x28);
                colorControl.dwSize = 0x28;
                colorControl.dwFlags = 0x20;
                gammaRaw.f = gammaValue;
                if ((long)gammaRaw.u < (long)0x42200000)
                    gammaValue = 40.0f;
                else if ((long)gammaRaw.u > (long)0x42c80000)
                    gammaValue = 100.0f;
                gammaInteger = (LONG)gammaValue; // native FISTP truncation mode
                colorControl.lGamma = gammaInteger;
                result = g_pColorControl->SetColorControls(&colorControl);
                if (result)
                    g_pStruct->CPrint("Error changing gamma (0x%x)",
                                      (DWORD)result & 0xffff);
            }
            ours_GammaCacheValue52b44 = ours_CV_Gamma4e114;
            ours_GammaCacheValid52b48 = 1;
        }
    }

    // Fog is disabled when the device feature word lacks bit 0x100 or when
    // near/far compare equal (native FCOM/JNE also takes this path unordered).
    if (!(g_DeviceCaps.m_TriCaps.dwRasterCaps & 0x100) ||
        ours_FloatEqualOrUnordered(g_CV_FogNearZ, g_CV_FogFarZ))
        g_CV_FogEnable = 0;

    {
        const double tolerance = 0.0010000000474974513;
        int fogInputsMatch = 0;
        if (ours_FogCacheValid52b40 &&
            ours_FogCacheEnable52b3c == g_CV_FogEnable &&
            ours_FogCacheR52b30 == ours_CV_FogR4e124 &&
            ours_FogCacheG52b34 == ours_CV_FogG4e128 &&
            ours_FogCacheB52b38 == ours_CV_FogB4e12c)
        {
            double nearDifference = (double)ours_FogCacheNear52b2c
                                  - (double)g_CV_FogNearZ;
            double farDifference = (double)ours_FogCacheFar52b28
                                 - (double)g_CV_FogFarZ;
            fogInputsMatch = !(fabs(nearDifference) > tolerance) &&
                             !(fabs(farDifference) > tolerance);
        }

        if (!fogInputsMatch)
        {
            const float byteScale = 0.003921568859368563f;
            DWORD packedFogColor;
            DWORD red, green, blue;

            ours_FogChannelsNormalized52bc0[0] =
                (float)ours_CV_FogR4e124 * byteScale;
            ours_FogChannelsNormalized52bc0[1] =
                (float)ours_CV_FogG4e128 * byteScale;
            ours_FogChannelsNormalized52bc0[2] =
                (float)ours_CV_FogB4e12c * byteScale;

            g_pD3DDevice->SetRenderState(
                D3DRENDERSTATE_FOGTABLEMODE,
                g_CV_CoolFog ? D3DFOG_NONE : D3DFOG_LINEAR);

            red = (DWORD)(__int64)(
                (double)ours_FogChannelsNormalized52bc0[0] * (double)255.0f);
            green = (DWORD)(__int64)(
                (double)ours_FogChannelsNormalized52bc0[1] * (double)255.0f);
            blue = (DWORD)(__int64)(
                (double)ours_FogChannelsNormalized52bc0[2] * (double)255.0f);
            packedFogColor = 0xff000000 | (red << 16) | (green << 8) | blue;
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGCOLOR,
                                         packedFogColor);
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART,
                                         ours_FloatBits(g_CV_FogNearZ));
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND,
                                         ours_FloatBits(g_CV_FogFarZ));
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,
                                         (DWORD)g_CV_FogEnable);

            // Native writes these four derived values after the D3D state
            // calls, in the same red/green/blue/range order.
            ours_FogDerivedValues52bb0[0] = (float)(
                ((double)ours_FogChannelsNormalized52bc0[0] - (double)0.5f)
                * (double)2.0f * (double)255.0f);
            ours_FogDerivedValues52bb0[1] = (float)(
                ((double)ours_FogChannelsNormalized52bc0[1] - (double)0.5f)
                * (double)2.0f * (double)255.0f);
            ours_FogDerivedValues52bb0[2] = (float)(
                ((double)ours_FogChannelsNormalized52bc0[2] - (double)0.5f)
                * (double)2.0f * (double)255.0f);
            ours_FogDerivedValues52bb0[3] = (float)(
                (double)g_CV_FogFarZ - (double)g_CV_FogNearZ);

            ours_FogCacheEnable52b3c = g_CV_FogEnable;
            ours_FogCacheR52b30 = ours_CV_FogR4e124;
            ours_FogCacheG52b34 = ours_CV_FogG4e128;
            ours_FogCacheB52b38 = ours_CV_FogB4e12c;
            ours_FogCacheNear52b2c = g_CV_FogNearZ;
            ours_FogCacheFar52b28 = g_CV_FogFarZ;
            ours_FogCacheValid52b40 = 1;
        }
    }

    // Cached MIPMAPLODBIAS compares the float view of the raw state DWORD.
    {
        union { DWORD u; float f; } mipBias;
        mipBias.u = g_MipMapBias;
        if (!ours_MipmapBiasCacheValid52b24 ||
            !ours_FloatEqualOrUnordered(ours_MipmapBiasCacheValue52b20,
                                        mipBias.f))
        {
            g_pD3DDevice->SetTextureStageState(
                0, D3DTSS_MIPMAPLODBIAS, g_MipMapBias);
            ours_MipmapBiasCacheValue52b20 = mipBias.f;
            ours_MipmapBiasCacheValid52b24 = 1;
        }
    }

    if (!ours_DitherCacheValid52b1c ||
        ours_DitherCacheValue52b18 != ours_CV_Dither4e18c)
    {
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DITHERENABLE,
                                     (DWORD)ours_CV_Dither4e18c);
        ours_DitherCacheValue52b18 = ours_CV_Dither4e18c;
        ours_DitherCacheValid52b1c = 1;
    }

    if (!ours_FilterCacheValid52b14 ||
        ours_FilterCacheValue52b10 != g_CV_Bilinear)
    {
        DWORD filter = g_CV_Bilinear ? 2 : 1;
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, filter);
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, filter);
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, 2);
        ours_FilterCacheValue52b10 = g_CV_Bilinear;
        ours_FilterCacheValid52b14 = 1;
    }
}
