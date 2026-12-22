// BINARY_DECOMPILED, ordinary-source proposal for B2 d3d.ren RVA 0x1bcf0.
// The canonical r_ReadConsoleVariables at 0x16590 calls this once after its
// 95-entry RConVar table walk. The symbol name/signature are already declared
// by common_stuff.cpp; this private TU supplies only the missing body.
#include <math.h>
#include <string.h>
#include "r_common.h"
#include "d3d_device.h"
#include "r_console_vars.h"
#include <stddef.h>

// Existing device-capability record, same canonical tag/fields as d3d_init.cpp.

typedef char OursRasterCapsAt138[(offsetof(D3DDeviceCaps,m_TriCaps)+offsetof(D3DPRIMCAPS,dwRasterCaps)==0x138)?1:-1];

// Canonical existing renderer/device symbols.

// Console-variable links identified in the shipping 20-byte RConVar table.
// These OURS ordinary owners use the measured defaults. RConVar link/table
// source remains an explicit integration dependency; no fixed placement is used.
extern float g_CV_Gamma; // Common convar provider owns native linked storage.
extern int g_CV_FogR; // Common convar provider owns native linked storage.
extern int g_CV_FogG; // Common convar provider owns native linked storage.
extern int g_CV_FogB; // Common convar provider owns native linked storage.
extern int g_CV_Dither; // Common convar provider owns native linked storage.

// Ordinary recovered cache owners; labels OURS, initial flags zero. Fields
// are independent C++ variables, with no fixed addresses or placement rules.
// Raster caps at531dc belong to g_DeviceCaps.m_TriCaps, not a detached global.
int g_bGammaInitted;
float g_CurrentGamma;
int g_bFogInitted;
int g_CurrentFogEnable;
int ours_FogCacheR52b30;
int ours_FogCacheG52b34;
int ours_FogCacheB52b38;
float g_CurrentFogNearZ;
float g_CurrentFogFarZ;
float g_fFogColor[3];   // stores at +0,+4,+8
float ours_FogDerivedValues52bb0[4];        // stores at +0,+4,+8,+0xc
int g_bMipmapBiasInitted;
float g_CurrentMipmapBias;
int g_bDitherInitted;
int g_CurrentDither;
int g_bBilinearInitted;
int g_CurrentBilinear;

void r_ReadExtraConsoleVariables()
{
    DDCOLORCONTROL colorControl;
    HRESULT hResult;

    if (!g_pD3DDevice)
        return;

    // Gamma: the raw value 1.0 becomes 100; color-control gamma is applied when it changes.
    if (g_CV_Gamma == 1.0f)
        g_CV_Gamma = 100.0f;

    if (!g_bGammaInitted || g_CV_Gamma != g_CurrentGamma)
    {
        if (g_pColorControl)
        {
            memset(&colorControl, 0, sizeof(colorControl));
            colorControl.dwSize = sizeof(colorControl);
            colorControl.dwFlags = DDCOLOR_GAMMA;
            colorControl.lGamma = (LONG)DCLAMP(g_CV_Gamma, 40.0f, 100.0f);
            hResult = g_pColorControl->SetColorControls(&colorControl);
            if (hResult != DD_OK)
                g_pStruct->CPrint("Error changing gamma (0x%x)", hResult & 0xffff);
        }

        g_CurrentGamma = g_CV_Gamma;
        g_bGammaInitted = 1;
    }

    // Fog needs table fog and a non-empty range.
    if (!(g_DeviceCaps.m_TriCaps.dwRasterCaps & D3DPRASTERCAPS_FOGTABLE))
        g_CV_FogEnable = 0;

    if (g_CV_FogNearZ == g_CV_FogFarZ)
        g_CV_FogEnable = 0;

    if (!g_bFogInitted ||
        g_CurrentFogEnable != g_CV_FogEnable ||
        ours_FogCacheR52b30 != g_CV_FogR ||
        ours_FogCacheG52b34 != g_CV_FogG ||
        ours_FogCacheB52b38 != g_CV_FogB ||
        fabs(g_CurrentFogNearZ - g_CV_FogNearZ) > 0.001f ||
        fabs(g_CurrentFogFarZ - g_CV_FogFarZ) > 0.001f)
    {
        g_fFogColor[0] = (float)g_CV_FogR * (1.0f / 255.0f);
        g_fFogColor[1] = (float)g_CV_FogG * (1.0f / 255.0f);
        g_fFogColor[2] = (float)g_CV_FogB * (1.0f / 255.0f);

        if (g_CV_CoolFog)
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_NONE);
        else
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEMODE, D3DFOG_LINEAR);

        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGCOLOR,
            D3DRGB(g_fFogColor[0], g_fFogColor[1],
                   g_fFogColor[2]));
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLESTART, *(DWORD *)&g_CV_FogNearZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGTABLEEND, *(DWORD *)&g_CV_FogFarZ);
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE, g_CV_FogEnable);

        ours_FogDerivedValues52bb0[0] = (g_fFogColor[0] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[1] = (g_fFogColor[1] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[2] = (g_fFogColor[2] - 0.5f) * 2.0f * 255.0f;
        ours_FogDerivedValues52bb0[3] = g_CV_FogFarZ - g_CV_FogNearZ;

        g_CurrentFogEnable = g_CV_FogEnable;
        ours_FogCacheR52b30 = g_CV_FogR;
        ours_FogCacheG52b34 = g_CV_FogG;
        ours_FogCacheB52b38 = g_CV_FogB;
        g_CurrentFogNearZ = g_CV_FogNearZ;
        g_CurrentFogFarZ = g_CV_FogFarZ;
        g_bFogInitted = 1;
    }

    // MIPMAPLODBIAS, compared as the float the raw state DWORD holds.
    if (!g_bMipmapBiasInitted || g_CurrentMipmapBias != *(float *)&g_CV_MipmapBias)
    {
        g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPMAPLODBIAS, g_CV_MipmapBias);
        g_CurrentMipmapBias = *(float *)&g_CV_MipmapBias;
        g_bMipmapBiasInitted = 1;
    }

    if (!g_bDitherInitted || g_CurrentDither != g_CV_Dither)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DITHERENABLE, g_CV_Dither);
            g_CurrentDither = g_CV_Dither;
            g_bDitherInitted = 1;
        }
    }

    if (!g_bBilinearInitted || g_CurrentBilinear != g_CV_Bilinear)
    {
        if (g_pD3DDevice)
        {
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MINFILTER, g_CV_Bilinear ? D3DTFN_LINEAR : D3DTFN_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MAGFILTER, g_CV_Bilinear ? D3DTFG_LINEAR : D3DTFG_POINT);
            g_pD3DDevice->SetTextureStageState(0, D3DTSS_MIPFILTER, D3DTFP_POINT);
            g_CurrentBilinear = g_CV_Bilinear;
            g_bBilinearInitted = 1;
        }
    }
}
