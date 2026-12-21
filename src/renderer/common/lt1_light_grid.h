// BINARY_GUIDED shared renderer/port ABI. OURS type names, preserved from
// the existing sampler and both sprite contexts. Engine MainWorld embeds
// this 0x48-byte table at +0x2c. No sampling edge policy is defined here.
#ifndef OURS_LT1_LIGHT_GRID_H
#define OURS_LT1_LIGHT_GRID_H
#include "r_common.h"
#include <stddef.h>
struct SpriteRGB { uint8 b, g, r, a; };
struct SpriteLightTable
{
    SpriteRGB *m_pData;
    uint32 m_nData;
    int m_Dims[3], m_DimsMinus1[3];
    int m_XSizeTimesYSize;
    DVector m_BlockSize, m_InvBlockSize, m_LookupStart;
};
typedef char OursPortRGBSize[(sizeof(SpriteRGB)==4)?1:-1];
typedef char OursPortLightTableSize[(sizeof(SpriteLightTable)==0x48)?1:-1];
typedef char OursPortLightInvBlock[(offsetof(SpriteLightTable,m_InvBlockSize)==0x30)?1:-1];
typedef char OursPortLightStart[(offsetof(SpriteLightTable,m_LookupStart)==0x3c)?1:-1];
// Recovered cdecl contract; output alpha is caller-owned and untouched.
void w_GetLightVal(SpriteLightTable *, DVector *, SpriteRGB *);
#endif
