// BINARY_GUIDED, B2 d3d.ren 2.1 RVA 0x0fde0 (strict in B2 and SDK 24.2a since 2026-10-09).
// Seed: the AVP2 descendant's w_GetLightVal (assets/external/gh_avp2_recon src/client/clientde_impl.cpp,
// LITHTECH 0x00405980), back-evolved to the B2 form: no endpoint back-up (B2 and SDK clamp the integer
// coordinates and read the +1 neighbours directly), per-component subtraction instead of the vector
// operator, the three fractions before the three inverses, an int[3] grid (kept in memory, as in the binary)
// and the base index summed z, y, x. The sample order and the blend sequence are the seed's.
// All names in this recovery are OURS or reused interface/layout names.

#include <math.h>
#include "r_slots.h"
#include "lt1_light_grid.h"
#include "3d_ops.h"

typedef char OursLightTableSize[(sizeof(SpriteLightTable) == 0x48) ? 1 : -1];
typedef char OursSpriteRGBSize[(sizeof(SpriteRGB) == 4) ? 1 : -1];

// BINARY_GUIDED, target API inferred from its two cdecl call sites and the
// matching AVP2 symbol. It samples eight packed light-grid entries and writes
// only B/G/R; the caller owns the alpha byte.
void w_GetLightVal(SpriteLightTable *pTable, DVector *pPos, SpriteRGB *pRGB)
{
    DVector fSamplePt;
    DVector samples[8];
    DVector ySamples[2];
    DVector xySamples[2];
    DVector vInv;
    DVector finalColor;
    int gridCoords[3];
    SpriteRGB *pBase;

    fSamplePt.x = pPos->x - pTable->m_LookupStart.x;
    fSamplePt.y = pPos->y - pTable->m_LookupStart.y;
    fSamplePt.z = pPos->z - pTable->m_LookupStart.z;
    fSamplePt.x *= pTable->m_InvBlockSize.x;
    fSamplePt.y *= pTable->m_InvBlockSize.y;
    fSamplePt.z *= pTable->m_InvBlockSize.z;

    gridCoords[0] = (int)fSamplePt.x;
    gridCoords[1] = (int)fSamplePt.y;
    gridCoords[2] = (int)fSamplePt.z;
    gridCoords[0] = DCLAMP(gridCoords[0], 0, pTable->m_DimsMinus1[0]);
    gridCoords[1] = DCLAMP(gridCoords[1], 0, pTable->m_DimsMinus1[1]);
    gridCoords[2] = DCLAMP(gridCoords[2], 0, pTable->m_DimsMinus1[2]);

    fSamplePt.x = fSamplePt.x - (float)floor(fSamplePt.x);
    fSamplePt.y = fSamplePt.y - (float)floor(fSamplePt.y);
    fSamplePt.z = fSamplePt.z - (float)floor(fSamplePt.z);
    vInv.x = 1.0f - fSamplePt.x;
    vInv.y = 1.0f - fSamplePt.y;
    vInv.z = 1.0f - fSamplePt.z;

    pBase = &pTable->m_pData[gridCoords[2]*pTable->m_XSizeTimesYSize + gridCoords[1]*pTable->m_Dims[0] + gridCoords[0]];
    samples[0].x = pBase[pTable->m_Dims[0]].r;
    samples[0].y = pBase[pTable->m_Dims[0]].g;
    samples[0].z = pBase[pTable->m_Dims[0]].b;
    samples[1].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[1].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[1].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[2].x = pBase[0].r;
    samples[2].y = pBase[0].g;
    samples[2].z = pBase[0].b;
    samples[3].x = pBase[1].r;
    samples[3].y = pBase[1].g;
    samples[3].z = pBase[1].b;

    pBase += pTable->m_XSizeTimesYSize;
    samples[4].x = pBase[pTable->m_Dims[0]].r;
    samples[4].y = pBase[pTable->m_Dims[0]].g;
    samples[4].z = pBase[pTable->m_Dims[0]].b;
    samples[5].x = pBase[pTable->m_Dims[0] + 1].r;
    samples[5].y = pBase[pTable->m_Dims[0] + 1].g;
    samples[5].z = pBase[pTable->m_Dims[0] + 1].b;
    samples[6].x = pBase[0].r;
    samples[6].y = pBase[0].g;
    samples[6].z = pBase[0].b;
    samples[7].x = pBase[1].r;
    samples[7].y = pBase[1].g;
    samples[7].z = pBase[1].b;

    ySamples[0].x = samples[2].x * vInv.y;
    ySamples[0].y = samples[2].y * vInv.y;
    ySamples[0].z = samples[2].z * vInv.y;
    ySamples[0].x += samples[0].x * fSamplePt.y;
    ySamples[0].y += samples[0].y * fSamplePt.y;
    ySamples[0].z += samples[0].z * fSamplePt.y;
    ySamples[1].x = samples[3].x * vInv.y;
    ySamples[1].y = samples[3].y * vInv.y;
    ySamples[1].z = samples[3].z * vInv.y;
    ySamples[1].x += samples[1].x * fSamplePt.y;
    ySamples[1].y += samples[1].y * fSamplePt.y;
    ySamples[1].z += samples[1].z * fSamplePt.y;
    xySamples[0].x = ySamples[0].x * vInv.x;
    xySamples[0].y = ySamples[0].y * vInv.x;
    xySamples[0].z = ySamples[0].z * vInv.x;
    xySamples[0].x += ySamples[1].x * fSamplePt.x;
    xySamples[0].y += ySamples[1].y * fSamplePt.x;
    xySamples[0].z += ySamples[1].z * fSamplePt.x;
    ySamples[0].x = samples[6].x * vInv.y;
    ySamples[0].y = samples[6].y * vInv.y;
    ySamples[0].z = samples[6].z * vInv.y;
    ySamples[0].x += samples[4].x * fSamplePt.y;
    ySamples[0].y += samples[4].y * fSamplePt.y;
    ySamples[0].z += samples[4].z * fSamplePt.y;
    ySamples[1].x = samples[7].x * vInv.y;
    ySamples[1].y = samples[7].y * vInv.y;
    ySamples[1].z = samples[7].z * vInv.y;
    ySamples[1].x += samples[5].x * fSamplePt.y;
    ySamples[1].y += samples[5].y * fSamplePt.y;
    ySamples[1].z += samples[5].z * fSamplePt.y;
    xySamples[1].x = ySamples[0].x * vInv.x;
    xySamples[1].y = ySamples[0].y * vInv.x;
    xySamples[1].z = ySamples[0].z * vInv.x;
    xySamples[1].x += ySamples[1].x * fSamplePt.x;
    xySamples[1].y += ySamples[1].y * fSamplePt.x;
    xySamples[1].z += ySamples[1].z * fSamplePt.x;
    finalColor.x = xySamples[0].x * vInv.z;
    finalColor.y = xySamples[0].y * vInv.z;
    finalColor.z = xySamples[0].z * vInv.z;
    finalColor.x += xySamples[1].x * fSamplePt.z;
    finalColor.y += xySamples[1].y * fSamplePt.z;
    finalColor.z += xySamples[1].z * fSamplePt.z;

    pRGB->r = (uint8)(int)finalColor.x;
    pRGB->g = (uint8)(int)finalColor.y;
    pRGB->b = (uint8)(int)finalColor.z;
}
