// OURS: renderer light-grid names. The 0x48-byte table starts at MainWorld +0x2c.
#ifndef LT1_LIGHT_GRID_H
#define LT1_LIGHT_GRID_H
#include "r_common.h"
#include <stddef.h>
struct DRGBColor { uint8 b, g, r, a; };
struct LightTable_t
{
    DRGBColor *m_pData;
    uint32 m_nData;
    int m_Dims[3], m_DimsMinus1[3];
    int m_XSizeTimesYSize;
    DVector m_BlockSize, m_InvBlockSize, m_LookupStart;
};
typedef char OursPortRGBSize[(sizeof(DRGBColor)==4)?1:-1];
typedef char OursPortLightTableSize[(sizeof(LightTable_t)==0x48)?1:-1];
typedef char OursPortLightInvBlock[(offsetof(LightTable_t,m_InvBlockSize)==0x30)?1:-1];
typedef char OursPortLightStart[(offsetof(LightTable_t,m_LookupStart)==0x3c)?1:-1];
// The sampler writes colour channels only. The caller owns alpha.
void w_GetLightVal(LightTable_t *, DVector *, DRGBColor *);
#endif
