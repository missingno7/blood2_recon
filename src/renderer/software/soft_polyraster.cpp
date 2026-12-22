// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original software polygon rasterizer TU: Windows filename unknown.
// Seed: none; OURS binary-derived source and partial fields.
// Names: CPolyRasterize/CSWStipple, CPolyEdgeAffine, CGradientsAffine, _SWPOINT, UVPair_t, TLVertex, g_ViewParams,
// g_pZbuffer, methods DrawTriangle/DrawTrianglePoints/DrawTriangleAffine/DrawScanLineAffineStipple/GetArea2/ConvertVertex/Step
// and the DrawTriangle static "verts" from Shogo Linux soft.ren symbols (GCC 2.95 port); member/field names OURS.
// Enable exception handling for rasterizer cleanup and use the FPU rounding mode for integer conversions.
#include "soft_polyraster.h"
uint32 CPolyRasterize::m_dwTexXMask;
uint32 CPolyRasterize::m_dwTexYMask;
CPolyRasterize::CPolyRasterize() : stipple() {}
CPolyRasterize::~CPolyRasterize() {}
void CPolyRasterize::SetDestBuffer(unsigned short *pixels,int w,int h,int p) {
 width=w;height=h;pitch=p;dest=pixels;
}
void CPolyRasterize::SetTexture(SoftTextureRef *info) {
 SoftTexture_t *pTexture=info->m_pTexture;
 SoftMip *pMip=&pTexture->m_Mips[info->m_MipLevel];
 texture=pMip->m_pData;
 textureWidth=pMip->m_Width;
 textureHeight=pMip->m_Height;
 m_dwTexXMask=textureWidth-1;
 m_dwTexYMask=textureHeight-1;
 lookupY=g_TileOffsets[g_nShiftTable[textureWidth * 4]];
 palette=info->m_pTexture->m_pPalette;
}
void CPolyRasterize::SetAlpha(uint8 alpha) {
 stipple.m_pattern=CSWStipple::m_pStippleMap[(alpha*100)/256];
 if(alpha<255) stippled=1;
 else stippled=0;
}
