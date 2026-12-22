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
 lookupY=g_TileOffsets[(uint8)g_WidthShifts[textureWidth]];
 palette=info->m_pTexture->m_pPalette;
}
void CPolyRasterize::SetAlpha(uint8 alpha) {
 stipple.m_pattern=CSWStipple::m_pStippleMap[(alpha*100)/256];
 if(alpha<255) stippled=1;
 else stippled=0;
}
void CPolyEdgeAffine::Step() {
 X+=XStep; Y++; Height--;
 U+=UStep; V+=VStep; Z+=ZStep;
 ErrorTerm+=Numerator;
 if(ErrorTerm>=Denominator) {
  X++;
  ErrorTerm-=Denominator;
  U+=UStepExtra;
  V+=VStepExtra;
  Z+=ZStepExtra;
 }
}
void CPolyRasterize::DrawScanLineAffineStipple(CGradientsAffine const &Gradients,CPolyEdgeAffine const &Left,CPolyEdgeAffine const &Right) {
 int XStart=Left.X;
 int Width=Right.X-XStart;
 if(Width<=0) {
  zLine+=width;
  destLine+=pitch;
  return;
 }
 {
  uint32 *pZ=zLine+XStart;
  long U=Left.U,V=Left.V;
  long dUdX=Gradients.dUdX,dVdX=Gradients.dVdX;
  uint32 Z=Left.Z,dZdX=Gradients.dZdX;
  stipple.m_row=stipple.m_pattern[Left.Y&7];
  int x=XStart;
  unsigned short *pDest=destLine+XStart;
  Width--;
  while(Width) {
   if((stipple.m_row&(1<<(x&7))) && Z<*pZ) {
    unsigned short c=lightPalette[texture[g_TileRowOffsets[U>>16]+lookupY[V>>16]]];
    *pZ=Z;
    *pDest=c;
   }
   Width--;
   pDest++; pZ++; x++;
   U+=dUdX; V+=dVdX; Z+=dZdX;
  }
  if((stipple.m_row&(1<<(x&7))) && Z<*pZ) {
   unsigned short c=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
   *pZ=Z;
   *pDest=c;
  }
 }
 zLine+=width;
 destLine+=pitch;
}
inline void CPolyRasterize::DrawTrianglePoints(TLVertex **ppVerts,UVPair_t *pUVs) {
 double fw=textureWidth-1,fh=textureHeight-1;
 for(int i=0;i<3;i++) {
  TLVertex *pVert=*ppVerts++;
  uint32 z=(uint32)(pVert->m_Vec.z*65535.0f*65535.0f);
  int y=(int)ceil(pVert->m_Vec.y);
  if(y>g_ViewParams.m_Rect[1] && y<g_ViewParams.m_Rect[3]) {
   int offset=y*width+(int)pVert->m_Vec.x;
   if(z<g_pZbuffer[offset]) {
    int u=(int)(pUVs[i].u*fw),v=(int)(pUVs[i].v*fh);
    uint8 texel=texture[g_TileRowOffsets[u]+lookupY[v]];
    unsigned short *pDest=dest;
    int light=(uint8)(((pVert->rgb.b+pVert->rgb.g+pVert->rgb.r)>>2)+32)>>3;
    g_pZbuffer[offset]=z;
    pDest[offset]=((unsigned short*)palette+(light<<8))[texel];
   }
  }
 }
}
void CPolyRasterize::DrawTriangle(TLVertex **ppVerts,UVPair_t *pUVs) {
 if(GetArea2(&ppVerts[0]->m_Vec,&ppVerts[1]->m_Vec,&ppVerts[2]->m_Vec)<2.5f) {
  DrawTrianglePoints(ppVerts,pUVs);
 } else {
  static _SWPOINT verts[3];
  ConvertVertex(&verts[0],ppVerts[0],&pUVs[0]);
  ConvertVertex(&verts[1],ppVerts[1],&pUVs[1]);
  ConvertVertex(&verts[2],ppVerts[2],&pUVs[2]);
  DrawTriangleAffine(verts);
 }
}

// Soft 2.1 c680. The sort indices and the Y values are named statics
// in the Shogo ELF. Native c7e3..c89d constructs one gradient and three
// persistent edges, registering a separate destructor for each.
void CPolyRasterize::DrawTriangleAffine(_SWPOINT *pVerts)
{
 static int nTop, nMiddle, nBottom, nMiddleForCompare, nBottomForCompare;
 static long Y0, Y1, Y2;
 Y0=pVerts[0].y;
 Y1=pVerts[1].y;
 Y2=pVerts[2].y;
 if(Y0<Y1) {
  if(Y2<Y0) {
   nTop=2; nMiddle=nMiddleForCompare=0; nBottom=nBottomForCompare=1;
  } else {
   nTop=0;
   if(Y1<Y2) {
    nMiddle=nMiddleForCompare=1; nBottom=nBottomForCompare=2;
   } else {
    nMiddle=nMiddleForCompare=2; nBottom=nBottomForCompare=1;
   }
  }
 } else {
  if(Y2<Y1) {
   nTop=2; nMiddle=nMiddleForCompare=1; nBottom=nBottomForCompare=0;
  } else {
   nTop=1;
   if(Y0<Y2) {
    nMiddle=0; nMiddleForCompare=3; nBottom=nBottomForCompare=2;
   } else {
    nMiddle=nMiddleForCompare=2; nBottom=0; nBottomForCompare=3;
   }
  }
 }

 static CGradientsAffine Gradients;
 Gradients.Init(pVerts);
 static CPolyEdgeAffine TopToBottom, TopToMiddle, MiddleToBottom;
 lightPalette=(unsigned short*)palette+(pVerts[nTop].light<<8);
 if(nBottomForCompare>nMiddleForCompare) {
  TopToBottom.Init(Gradients,pVerts,nTop,nBottom);
  TopToMiddle.InitEdgeOnly(Gradients,pVerts,nTop,nMiddle);
 } else {
  TopToMiddle.Init(Gradients,pVerts,nTop,nMiddle);
  TopToBottom.InitEdgeOnly(Gradients,pVerts,nTop,nBottom);
 }
 destLine=dest+pitch*TopToMiddle.Y;
 zLine=g_pZbuffer+width*TopToMiddle.Y;

 CPolyEdgeAffine *Left,*Right;
 for(int half=0;half<2;++half) {
  CPolyEdgeAffine *ShortEdge=half ? &MiddleToBottom : &TopToMiddle;
  if(nBottomForCompare>nMiddleForCompare) {
   if(half) ShortEdge->InitEdgeOnly(Gradients,pVerts,nMiddle,nBottom);
   Left=&TopToBottom;
   Right=ShortEdge;
  } else {
   if(half) ShortEdge->Init(Gradients,pVerts,nMiddle,nBottom);
   Left=ShortEdge;
   Right=&TopToBottom;
  }
  int rows=ShortEdge->Height;
  while(rows--) {
   if(stippled) {
    DrawScanLineAffineStipple(Gradients,*Left,*Right);
   } else {
    int x=Left->X;
    int count=Right->X-x;
    if(count>0) {
     uint32 *pZ=zLine+x;
     unsigned short *pDest=destLine+x;
     long U=Left->U,V=Left->V;
     uint32 Z=Left->Z;
     while(--count) {
      if(Z<*pZ) {
       *pZ=Z;
       *pDest=lightPalette[texture[g_TileRowOffsets[U>>16]+lookupY[V>>16]]];
      }
      ++pZ; ++pDest;
      U+=Gradients.dUdX; V+=Gradients.dVdX; Z+=Gradients.dZdX;
     }
     if(Z<*pZ) {
      *pZ=Z;
      *pDest=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
     }
    }
    zLine+=width;
    destLine+=pitch;
   }
   Left->Step();
   Right->Step();
  }
 }
}
