#ifndef LT1_FOG_LOOKUP_H
#define LT1_FOG_LOOKUP_H

#include <math.h>
#include "r_world_bsp.h"

// Sample the eight corners of the camera's fog cell and interpolate X/Y/Z.
// Shogo Mac common_draw.cpp names this routine w_DoFogLookup.
static inline uint8 w_DoFogLookup(FogTable_t *pTable, const DVector *position)
{
    DVector fSamplePt;
    DVector vInv;
    float samples[8];
    float ySamples[2];
    float xySamples[2];
    int gridCoords[3];
    uint8 *pBase;

    fSamplePt.x = position->x - pTable->m_Min.x;
    fSamplePt.y = position->y - pTable->m_Min.y;
    fSamplePt.z = position->z - pTable->m_Min.z;
    fSamplePt.x *= (1.0f / FOG_CELL_SIZE);
    fSamplePt.y *= (1.0f / FOG_CELL_SIZE);
    fSamplePt.z *= (1.0f / FOG_CELL_SIZE);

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

#endif
