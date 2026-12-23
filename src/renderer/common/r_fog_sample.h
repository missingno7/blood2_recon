// SPDX-License-Identifier: GPL-2.0-or-later
// Shared LT1 fog sample from 3d_ops.cpp. Shogo calls it r_GetSpecularFromPoint.
#ifndef R_FOG_SAMPLE_H
#define R_FOG_SAMPLE_H
#include "3d_ops.h"
// Samples CoolFog. d3d.ren 2.1 RVA 0x12e60, SDK 24.2a RVA 0x14330.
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
