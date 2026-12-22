// Shogo Mac setupmodel.cpp contains the software triangle rasterizer.
#include "soft_polyraster.h"
uint32 CPolyRasterize::m_dwTexXMask;
uint32 CPolyRasterize::m_dwTexYMask;
CPolyRasterize::CPolyRasterize() : stipple() {}
CPolyRasterize::~CPolyRasterize() {}
void CPolyRasterize::SetDestBuffer(unsigned short *pixels,int w,int h,int p) {
 width=w;height=h;pitch=p;dest=pixels;
}
void CPolyRasterize::SetTexture(TexInfo_t *info) {
 SoftTexture_t *pTexture=info->m_pTexture;
 SoftMip *pMip=&pTexture->m_Mips[info->m_MipLevel];
 texture=pMip->m_pData;
 textureWidth=pMip->m_Width;
 textureHeight=pMip->m_Height;
 m_dwTexXMask=textureWidth-1;
 m_dwTexYMask=textureHeight-1;
 lookupY=g_dwTChunkLookupY[g_nShiftTable[textureWidth * 4]];
 palette=info->m_pTexture->m_pPalette;
}
void CPolyRasterize::SetAlpha(uint8 alpha) {
 stipple.m_pattern=CSWStipple::m_pStippleMap[(alpha*100)/256];
 stippled=alpha<255;
}
