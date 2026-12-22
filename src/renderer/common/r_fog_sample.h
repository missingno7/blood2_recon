// SPDX-License-Identifier: GPL-2.0-or-later
// Shared LT1 fog sample from 3d_ops.cpp. Shogo calls it r_GetSpecularFromPoint.
#ifndef R_FOG_SAMPLE_H
#define R_FOG_SAMPLE_H
#include "3d_ops.h"
// B2 0x12e60 / SDK 24.2a 0x14330: the CoolFog table sample, the next function after r_CalcLightAdd in both images;
// its callers (model body 0x11966, sprite bodies 0x2e8d9 / 0x30923) all use plain stack calls (another unit).
struct MainWorld;

// OURS view of the MainWorld fog table (+0x08): byte grid, 400-unit cells (B2 0x12e60 reads these fields).
struct FogTable_t
{
    uint8 *m_pData;
    uint32 m_Unknown04;
    int m_Dims[3];
    int m_XSizeTimesYSize;
    DVector m_Min;
};

// OURS factoring of the Shogo w_DoFogLookup ancestry: weighted scalar lerps
// and a direct final conversion; the exact original statement spelling is unknown.
inline uint8 OURS_SampleFogTable(FogTable_t *pTable, const float *position)
{
    DVector fSamplePt;
    DVector vInv;
    float samples[8];
    float ySamples[2];
    float xySamples[2];
    int gridCoords[3];
    uint8 *pBase;

    fSamplePt.x = position[0] - pTable->m_Min.x;
    fSamplePt.y = position[1] - pTable->m_Min.y;
    fSamplePt.z = position[2] - pTable->m_Min.z;
    fSamplePt.x *= 0.0025f;
    fSamplePt.y *= 0.0025f;
    fSamplePt.z *= 0.0025f;

    gridCoords[0] = (int)fSamplePt.x;
    gridCoords[1] = (int)fSamplePt.y;
    gridCoords[2] = (int)fSamplePt.z;

    fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
    fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
    fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
    vInv.x = 1.0f - fSamplePt.x;
    vInv.y = 1.0f - fSamplePt.y;
    vInv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
    samples[0] = pBase[pTable->m_Dims[0]];
    samples[1] = pBase[pTable->m_Dims[0] + 1];
    samples[2] = pBase[0];
    samples[3] = pBase[1];
    pBase += pTable->m_XSizeTimesYSize;
    samples[4] = pBase[pTable->m_Dims[0]];
    samples[5] = pBase[pTable->m_Dims[0] + 1];
    samples[6] = pBase[0];
    samples[7] = pBase[1];

    ySamples[0] = samples[2] * vInv.y + samples[0] * fSamplePt.y;
    ySamples[1] = samples[3] * vInv.y + samples[1] * fSamplePt.y;
    xySamples[0] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    ySamples[0] = samples[6] * vInv.y + samples[4] * fSamplePt.y;
    ySamples[1] = samples[7] * vInv.y + samples[5] * fSamplePt.y;
    xySamples[1] = ySamples[0] * vInv.x + ySamples[1] * fSamplePt.x;
    return (uint8)(int)(xySamples[0] * vInv.z + xySamples[1] * fSamplePt.z);
}

void r_GetSpecularFromPoint(const float *position, uint8 *output)
{
    // OURS anchored-ABI adapter: the sibling prototype takes RGBColor*, and
    // the existing shared type places alpha at the measured byte offset +3.
    if (g_CV_CoolFog)
        ((RGBColor *)output)->rgb.a = OURS_SampleFogTable((FogTable_t *)((uint8 *)g_pMainWorld + 0x08), position);
    else
        ((RGBColor *)output)->rgb.a = 0xff;
}
#endif
