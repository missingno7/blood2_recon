// BINARY_GUIDED, B2 d3d.ren 2.1 RVA 0x0fde0, 2064 bytes; exact byte
// identity at B2.0 RVA 0x0fde0. The public spelling and light-table shape
// are corroborated by the AVP2 descendant's w_GetLightVal / CLightTable.
// AVP2's endpoint back-up is deliberately absent here: B2 and SDK assembly
// clamp integer coordinates and then read the +1 neighbours directly.
// All names in this recovery are OURS or reused interface/layout names.

#include <math.h>
#include "r_slots.h"
#include "3d_ops.h"

struct SpriteRGB
{
    uint8 b, g, r, a;
};

struct SpriteLightTable
{
    SpriteRGB *m_pData;          // +0, each sample is 4 bytes (B,G,R,A)
    uint32 m_nData;              // +4; target body does not read this field
    int m_Dims[3];               // +8, x/y/z dimensions
    int m_DimsMinus1[3];         // +0x14, upper clamp values
    int m_XSizeTimesYSize;       // +0x20, z-plane stride in samples
    DVector m_BlockSize;         // +0x24; target body does not read this field
    DVector m_InvBlockSize;      // +0x30
    DVector m_LookupStart;       // +0x3c
};

typedef char OursLightTableSize[(sizeof(SpriteLightTable) == 0x48) ? 1 : -1];
typedef char OursSpriteRGBSize[(sizeof(SpriteRGB) == 4) ? 1 : -1];

// BINARY_GUIDED, target API inferred from its two cdecl call sites and the
// matching AVP2 symbol. It samples eight packed light-grid entries and writes
// only B/G/R; the caller owns the alpha byte.
void w_GetLightVal(SpriteLightTable *pTable, DVector *pPos, SpriteRGB *pRGB)
{
    float samplePt[3];
    float fraction[3];
    float inverse[3];
    int grid[3];
    SpriteRGB *pBase;
    SpriteRGB *pSamples[8];
    float values[8][3];
    float ySamples[2][3];
    float xySamples[2][3];
    float finalColor[3];
    int axis, sample, channel;

    samplePt[0] = (pPos->x - pTable->m_LookupStart.x) * pTable->m_InvBlockSize.x;
    samplePt[1] = (pPos->y - pTable->m_LookupStart.y) * pTable->m_InvBlockSize.y;
    samplePt[2] = (pPos->z - pTable->m_LookupStart.z) * pTable->m_InvBlockSize.z;

    for(axis = 0; axis != 3; ++axis)
    {
        grid[axis] = (int)samplePt[axis];
        if(grid[axis] < 0)
            grid[axis] = 0;
        else if(grid[axis] > pTable->m_DimsMinus1[axis])
            grid[axis] = pTable->m_DimsMinus1[axis];

        // The target's internal helper at 0x41260 is floor(double). The
        // original coordinate, rather than the clamped cell index, feeds it.
        fraction[axis] = samplePt[axis] - (float)floor((double)samplePt[axis]);
        inverse[axis] = 1.0f - fraction[axis];
    }

    pBase = pTable->m_pData + grid[0] + grid[1] * pTable->m_Dims[0] +
            grid[2] * pTable->m_XSizeTimesYSize;

    // The target reads a four-byte record stride. Its ordering is
    // (y+1,x), (y+1,x+1), (y,x), (y,x+1), followed by the same four
    // samples on the next z-plane.
    pSamples[0] = pBase + pTable->m_Dims[0];
    pSamples[1] = pSamples[0] + 1;
    pSamples[2] = pBase;
    pSamples[3] = pBase + 1;
    pBase += pTable->m_XSizeTimesYSize;
    pSamples[4] = pBase + pTable->m_Dims[0];
    pSamples[5] = pSamples[4] + 1;
    pSamples[6] = pBase;
    pSamples[7] = pBase + 1;

    for(sample = 0; sample != 8; ++sample)
    {
        values[sample][0] = (float)pSamples[sample]->r;
        values[sample][1] = (float)pSamples[sample]->g;
        values[sample][2] = (float)pSamples[sample]->b;
    }

    for(channel = 0; channel != 3; ++channel)
    {
        ySamples[0][channel] = values[2][channel] * inverse[1];
        ySamples[0][channel] += values[0][channel] * fraction[1];
        ySamples[1][channel] = values[3][channel] * inverse[1];
        ySamples[1][channel] += values[1][channel] * fraction[1];
        xySamples[0][channel] = ySamples[0][channel] * inverse[0];
        xySamples[0][channel] += ySamples[1][channel] * fraction[0];

        ySamples[0][channel] = values[6][channel] * inverse[1];
        ySamples[0][channel] += values[4][channel] * fraction[1];
        ySamples[1][channel] = values[7][channel] * inverse[1];
        ySamples[1][channel] += values[5][channel] * fraction[1];
        xySamples[1][channel] = ySamples[0][channel] * inverse[0];
        xySamples[1][channel] += ySamples[1][channel] * fraction[0];

        finalColor[channel] = xySamples[0][channel] * inverse[2];
        finalColor[channel] += xySamples[1][channel] * fraction[2];
    }

    // Native FISTP uses a temporary chop rounding mode. The interpolation is
    // converted to integer by truncation before the byte store.
    pRGB->r = (uint8)(int)finalColor[0];
    pRGB->g = (uint8)(int)finalColor[1];
    pRGB->b = (uint8)(int)finalColor[2];
}
