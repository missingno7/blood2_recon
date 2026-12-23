// SPDX-License-Identifier: GPL-2.0-or-later
// Shared LT1 fog sample from 3d_ops.cpp. Shogo calls it r_GetSpecularFromPoint.
#ifndef R_FOG_SAMPLE_H
#define R_FOG_SAMPLE_H
#include "3d_ops.h"
// B2 0x12e60 / SDK 24.2a 0x14330: the CoolFog table sample, the next function after r_CalcLightAdd in both images;
// its callers (model body 0x11966, sprite bodies 0x2e8d9 / 0x30923) all use plain stack calls (another unit).
#include "lt1_fog_lookup.h"

void r_GetSpecularFromPoint(const DVector *position, uint8 *output)
{
    // The alpha byte is the sampled fog factor.
    if (g_CV_CoolFog)
        ((RGBColor *)output)->rgb.a = w_DoFogLookup(&g_pMainWorld->m_FogTable, position);
    else
        ((RGBColor *)output)->rgb.a = 0xff;
}
#endif
