// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original software polygon rasterizer TU: Windows filename unknown.
// Seed: none; OURS binary-derived source and partial fields.
// Names: CPolyRasterize/CSWStipple and methods from Shogo Linux symbols.
// Verification: all five emitted methods EXACT_MATCH on both software images; -GX enables observed exception handling.
#include "r_common.h"
struct SoftMip { uint32 m_Width,m_Height; uint8 *m_pData; };
struct SoftTexture {
 DLink m_Link;
 SharedTexture *m_pShared;
 void *m_pPalette;
 SoftMip m_Mips[4];
 uint32 m_AlphaRef;
 int m_nMipmaps;
};
struct SoftTextureRef {
 SoftTexture *m_pTexture;
 int m_MipLevel;
 void *m_pData,*m_pData2;
};
class CSWStipple {
public:
 CSWStipple();
 virtual ~CSWStipple();
 static uint8 *m_pStippleMap[100];
 uint8 *m_pattern;
 uint8 m_row;
};
extern uint32 g_WidthShifts[];
extern uint32 g_TileOffsets[15][256]; // OURS: same lookup identity as soft_texture.
class CPolyRasterize {
public:
 CPolyRasterize();
 ~CPolyRasterize();
 void SetDestBuffer(unsigned short*,int,int,int);
 void SetTexture(SoftTextureRef*);
 void SetAlpha(uint8);
 int width,height,pitch;
 uint32 textureWidth,textureHeight;
 uint32 *lookupY;
 uint32 unknown18;
 unsigned short *dest;
 uint32 unknown20[3];
 void *palette;
 uint32 unknown30;
 uint8 *texture;
 int stippled;
 CSWStipple stipple;
 static uint32 m_dwTexXMask,m_dwTexYMask;
};
uint32 CPolyRasterize::m_dwTexXMask;
uint32 CPolyRasterize::m_dwTexYMask;
CPolyRasterize::CPolyRasterize() : stipple() {}
CPolyRasterize::~CPolyRasterize() {}
void CPolyRasterize::SetDestBuffer(unsigned short *pixels,int w,int h,int p) {
 width=w;height=h;pitch=p;dest=pixels;
}
void CPolyRasterize::SetTexture(SoftTextureRef *info) {
 SoftTexture *pTexture=info->m_pTexture;
 SoftMip *pMip=&pTexture->m_Mips[info->m_MipLevel];
 texture=pMip->m_pData;
 textureWidth=pMip->m_Width;
 textureHeight=pMip->m_Height;
 m_dwTexXMask=textureWidth-1;
 m_dwTexYMask=textureHeight-1;
 lookupY=g_TileOffsets[(uint8)g_WidthShifts[textureWidth]];
 palette=info->m_pTexture->m_pPalette;
}
void CPolyRasterize::SetAlpha(uint8 alpha) {
 stipple.m_pattern=CSWStipple::m_pStippleMap[(alpha*100)/256];
 if(alpha<255) stippled=1;
 else stippled=0;
}
