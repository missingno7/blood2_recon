// Shogo Mac setupmodel.cpp contains the affine triangle and scanline loops.
// The perspective dispatch and the affine register entry require separate units here.
#include "soft_polyraster.h"

uint32 CPolyRasterize::m_dwTexXMask;
uint32 CPolyRasterize::m_dwTexYMask;

inline void CPolyRasterize::DrawTrianglePoints(TLVertex **ppVerts,UVPair_t *pUVs) {
 double fw=textureWidth-1,fh=textureHeight-1;
 for(int i=0;i<3;i++) {
  TLVertex *pVert=*ppVerts++;
  uint32 z=(uint32)(pVert->m_Vec.z*65535.0f*65535.0f);
  int y=(int)ceil(pVert->m_Vec.y);
  if(y>g_ViewParams.m_Rect[1] && y<g_ViewParams.m_Rect[3]) {
   int offset=y*width+(int)pVert->m_Vec.x;
   uint32 *pZ=g_pZbuffer+offset;
   if(z<*pZ) {
    unsigned short *pDest=dest+offset;
    int light=r_CalcShade(&pVert->rgb)>>3;
    unsigned short *ramp=(unsigned short*)palette+(light<<8);
    int u=(int)(pUVs[i].u*fw),v=(int)(pUVs[i].v*fh);
    uint8 texel=texture[g_dwTChunkLookupX[u]+lookupY[v]];
    *pZ=z;
    *pDest=ramp[texel];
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

// The a650 exception table follows the DrawTriangle literals at 63da0.
// First stippled loop calls c140, the other three expand inline.
inline long FloatToFixed16_16(float value) { return (long)(value*65536.0f); }

inline void CPolyEdgePerspective::Step()
{
 X+=XStep; Y++; Height--;
 UOverZ+=UOverZStep;
 VOverZ+=VOverZStep;
 OneOverZ+=OneOverZStep;
 Z+=ZStep;
 ErrorTerm+=Numerator;
 if(ErrorTerm>=Denominator) {
  X++;
  ErrorTerm-=Denominator;
  OneOverZ+=OneOverZStepExtra;
  UOverZ+=UOverZStepExtra;
  VOverZ+=VOverZStepExtra;
 }
}

inline void CPolyRasterize::DrawScanLinePerspective(CGradientsPerspective const &Gradients,
 CPolyEdgePerspective *Left, CPolyEdgePerspective *Right)
{
 int XStart=Left->X;
 int Width=Right->X-XStart;
 if(Width<=0) return;
 unsigned short *pDest=dest+Left->Y*pitch+XStart;
 uint32 *pZ=g_pZbuffer+Left->Y*width+XStart;
 float dOneOverZ=Gradients.dOneOverZdX*16;
 float dUOverZ=Gradients.dUOverZdX*16;
 float dVOverZ=Gradients.dVOverZdX*16;
 float OneOverZ=Left->OneOverZ+dOneOverZ;
 float UOverZ=Left->UOverZ+dUOverZ;
 float VOverZ=Left->VOverZ+dVOverZ;
 float Z=1.0f/Left->OneOverZ;
 float ULeft=Left->UOverZ*Z, VLeft=Left->VOverZ*Z;
 long ZBuffer=Left->Z, dZdX=Gradients.dZdX;
 int Subdivisions=Width>>4;
 int WidthMod=Width%16;
 if(!WidthMod) {
  --Subdivisions;
  WidthMod=16;
 }
 // In a one-pixel span the native final adds have no initialized delta.
 // No subsequent pixel samples their results.
 long DeltaU, DeltaV;
 while(Subdivisions-- > 0) {
  Z=1.0f/OneOverZ;
  float URight=UOverZ*Z, VRight=VOverZ*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  DeltaU=FloatToFixed16_16(URight-ULeft)/16;
  DeltaV=FloatToFixed16_16(VRight-VLeft)/16;
  for(int i=0;i<16;++i) {
   if(ZBuffer<*pZ) {
    *pDest=lightPalette[texture[g_dwTChunkLookupX[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=ZBuffer;
   }
   ZBuffer+=dZdX; pDest++; pZ++;
   U+=DeltaU; V+=DeltaV;
  }
  ULeft=URight; VLeft=VRight;
  OneOverZ+=dOneOverZ;
  UOverZ+=dUOverZ;
  VOverZ+=dVOverZ;
 }

 // The right edge is exclusive. The last sample is one pixel before it.
 if(WidthMod) {
  Z=1.0f/(Right->OneOverZ-Gradients.dOneOverZdX);
  float URight=(Right->UOverZ-Gradients.dUOverZdX)*Z;
  float VRight=(Right->VOverZ-Gradients.dVOverZdX)*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  if(--WidthMod) {
   DeltaU=FloatToFixed16_16(URight-ULeft)/WidthMod;
   DeltaV=FloatToFixed16_16(VRight-VLeft)/WidthMod;
  }
  for(int i=0;i<=WidthMod;++i) {
   // Native tail compares and writes just the high half (af64..afb5).
   uint16 depth=(uint16)(ZBuffer>>16);
   if(depth<*pZ) {
    *pDest=lightPalette[texture[g_dwTChunkLookupX[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=depth;
   }
   ZBuffer+=dZdX; pDest++; pZ++;
   U+=DeltaU; V+=DeltaV;
  }
 }
}

inline void CPolyRasterize::DrawScanLinePerspectiveStipple(CGradientsPerspective const &Gradients,
 CPolyEdgePerspective *Left, CPolyEdgePerspective *Right)
{
 int XStart=Left->X;
 int Width=Right->X-XStart;
 if(Width<=0) return;
 unsigned short *pDest=dest+Left->Y*pitch+XStart;
 uint32 *pZ=g_pZbuffer+Left->Y*width+XStart;
 float dOneOverZ=Gradients.dOneOverZdX*16;
 float dUOverZ=Gradients.dUOverZdX*16;
 float dVOverZ=Gradients.dVOverZdX*16;
 float OneOverZ=Left->OneOverZ+dOneOverZ;
 float UOverZ=Left->UOverZ+dUOverZ;
 float VOverZ=Left->VOverZ+dVOverZ;
 float Z=1.0f/Left->OneOverZ;
 float ULeft=Left->UOverZ*Z, VLeft=Left->VOverZ*Z;
 long ZBuffer=Left->Z, dZdX=Gradients.dZdX;
 stipple.SetScanLine(Left->Y);
 int x=XStart;
 int Subdivisions=Width/16;
 int WidthMod=Width%16;
 if(!WidthMod) {
  --Subdivisions;
  WidthMod=16;
 }
 // In a one-pixel span the native final adds have no initialized delta.
 // No subsequent pixel samples their results.
 long DeltaU, DeltaV;
 while(Subdivisions-- > 0) {
  Z=1.0f/OneOverZ;
  float URight=UOverZ*Z, VRight=VOverZ*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  DeltaU=FloatToFixed16_16(URight-ULeft)/16;
  DeltaV=FloatToFixed16_16(VRight-VLeft)/16;
  for(int i=0;i<16;++i) {
   if(stipple.IsPointOn(x) && ZBuffer<*pZ) {
    *pDest=lightPalette[texture[g_dwTChunkLookupX[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=ZBuffer;
   }
   ZBuffer+=dZdX; pDest++; pZ++; x++;
   U+=DeltaU; V+=DeltaV;
  }
  ULeft=URight; VLeft=VRight;
  OneOverZ+=dOneOverZ;
  UOverZ+=dUOverZ;
  VOverZ+=dVOverZ;
 }

 // The right edge is exclusive. The last sample is one pixel before it.
 if(WidthMod) {
  Z=1.0f/(Right->OneOverZ-Gradients.dOneOverZdX);
  float URight=(Right->UOverZ-Gradients.dUOverZdX)*Z;
  float VRight=(Right->VOverZ-Gradients.dVOverZdX)*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  if(--WidthMod) {
   DeltaU=FloatToFixed16_16(URight-ULeft)/WidthMod;
   DeltaV=FloatToFixed16_16(VRight-VLeft)/WidthMod;
  }
  for(int i=0;i<=WidthMod;++i) {
   // Native tail compares and writes just the high half (c569..c60c).
   uint16 depth=(uint16)(ZBuffer>>16);
   if(depth<*pZ && stipple.IsPointOn(x)) {
    *pDest=lightPalette[texture[g_dwTChunkLookupX[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=depth;
   }
   pDest++; pZ++; x++;
   U+=DeltaU; V+=DeltaV; ZBuffer+=dZdX;
  }
 }
}

void CPolyRasterize::DrawTrianglePerspective(_SWPOINT *pVerts)
{
 int nTop, nMiddle, nBottom, nMiddleForCompare, nBottomForCompare;
 long Y0, Y1, Y2;
 Y0=pVerts[0].y;
 Y1=pVerts[1].y;
 Y2=pVerts[2].y;
 if(Y0<Y1) {
  if(Y2<Y0) {
   nTop=2; nMiddle=0; nBottom=1; nMiddleForCompare=0; nBottomForCompare=1;
  } else {
   nTop=0;
   if(Y1<Y2) {
    nMiddle=1; nBottom=2; nMiddleForCompare=1; nBottomForCompare=2;
   } else {
    nMiddle=2; nBottom=1; nMiddleForCompare=2; nBottomForCompare=1;
   }
  }
 } else {
  if(Y2<Y1) {
   nTop=2; nMiddle=1; nBottom=0; nMiddleForCompare=1; nBottomForCompare=0;
  } else {
   nTop=1;
   if(Y0<Y2) {
    nMiddle=0; nBottom=2; nMiddleForCompare=3; nBottomForCompare=2;
   } else {
    nMiddle=2; nBottom=0; nMiddleForCompare=2; nBottomForCompare=3;
   }
  }
 }

 CGradientsPerspective Gradients;
 Gradients.Init(pVerts);
 CPolyEdgePerspective TopToBottom;
 TopToBottom.Init(Gradients,pVerts,nTop,nBottom);
 CPolyEdgePerspective TopToMiddle;
 TopToMiddle.Init(Gradients,pVerts,nTop,nMiddle);
 CPolyEdgePerspective MiddleToBottom;
 MiddleToBottom.Init(Gradients,pVerts,nMiddle,nBottom);

 CPolyEdgePerspective *Left,*Right;
 int middleIsLeft;
 if(nBottomForCompare>nMiddleForCompare) {
  middleIsLeft=0;
  Left=&TopToBottom;
  Right=&TopToMiddle;
 } else {
  middleIsLeft=1;
  Left=&TopToMiddle;
  Right=&TopToBottom;
 }
 lightPalette=(unsigned short*)palette+(pVerts[nTop].light<<8);
 int Height=TopToMiddle.Height;
 if(stippled) {
  while(Height--) {
   DrawScanLinePerspectiveStipple(Gradients,Left,Right);
   TopToMiddle.Step();
   TopToBottom.Step();
  }
 } else {
  while(Height--) {
   DrawScanLinePerspective(Gradients,Left,Right);
   TopToMiddle.Step();
   TopToBottom.Step();
  }
 }

 Height=MiddleToBottom.Height;
 if(middleIsLeft) {
  Left=&MiddleToBottom;
  Right=&TopToBottom;
 } else {
  Left=&TopToBottom;
  Right=&MiddleToBottom;
 }
 if(stippled) {
  while(Height--) {
   DrawScanLinePerspectiveStipple(Gradients,Left,Right);
   MiddleToBottom.Step();
   TopToBottom.Step();
  }
 } else {
  while(Height--) {
   DrawScanLinePerspective(Gradients,Left,Right);
   MiddleToBottom.Step();
   TopToBottom.Step();
  }
 }
}

// Retail also keeps copies of these two after the triangle code (e050, e0d0).
inline void CPolyEdgeAffine::Step() {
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
inline void CPolyRasterize::DrawScanLineAffineStipple(CGradientsAffine const &Gradients,CPolyEdgeAffine const &Left,CPolyEdgeAffine const &Right) {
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
  stipple.SetScanLine(Left.Y);
  int x=XStart;
  unsigned short *pDest=destLine+XStart;
  Width--;
  while(Width) {
   if(stipple.IsPointOn(x) && Z<*pZ) {
    int texX=U>>16, texY=V>>16;
    unsigned short c=lightPalette[texture[g_dwTChunkLookupX[texX]+lookupY[texY]]];
    *pZ=Z;
    *pDest=c;
   }
   Z+=dZdX; pDest++; Width--; pZ++; x++;
   U+=dUdX; V+=dVdX;
  }
  if(stipple.IsPointOn(x) && Z<*pZ) {
   int texX=(U>>16)&m_dwTexXMask, texY=(V>>16)&m_dwTexYMask;
   unsigned short c=lightPalette[texture[g_dwTChunkLookupX[texX]+lookupY[texY]]];
   *pZ=Z;
   *pDest=c;
  }
 }
 zLine+=width;
 destLine+=pitch;
}

inline void CPolyRasterize::DrawScanLineAffine(CGradientsAffine const &Gradients,CPolyEdgeAffine const &Left,CPolyEdgeAffine const &Right) {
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
  uint32 *pLastDepth=pZ+Width-1;
  uint32 Z=Left.Z,dZdX=Gradients.dZdX;
  unsigned short *pDest=destLine+XStart;
  while(pZ<pLastDepth) {
   if(Z<*pZ) {
    int texX=U>>16, texY=V>>16;
    unsigned short c=lightPalette[texture[g_dwTChunkLookupX[texX]+lookupY[texY]]];
    *pZ=Z;
    *pDest=c;
   }
   pDest++; pZ++;
   Z+=dZdX; U+=dUdX; V+=dVdX;
  }
  if(Z<*pZ) {
   int texX=(U>>16)&m_dwTexXMask, texY=(V>>16)&m_dwTexYMask;
   unsigned short c=lightPalette[texture[g_dwTChunkLookupX[texX]+lookupY[texY]]];
   *pZ=Z;
   *pDest=c;
  }
 }
 zLine+=width;
 destLine+=pitch;
}
inline void CPolyEdgeAffine::StepEdgeOnly()
{
 X+=XStep; Y++; Height--;
 ErrorTerm+=Numerator;
 if(ErrorTerm>=Denominator) {
  X++;
  ErrorTerm-=Denominator;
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
   nTop=2; nMiddle=0; nBottom=1; nMiddleForCompare=0; nBottomForCompare=1;
  } else {
   nTop=0;
   if(Y1<Y2) {
    nMiddle=1; nBottom=2; nMiddleForCompare=1; nBottomForCompare=2;
   } else {
    nMiddle=2; nBottom=1; nMiddleForCompare=2; nBottomForCompare=1;
   }
  }
 } else {
  if(Y2<Y1) {
   nTop=2; nMiddle=1; nBottom=0; nMiddleForCompare=1; nBottomForCompare=0;
  } else {
   nTop=1;
   if(Y0<Y2) {
    nMiddle=0; nBottom=2; nMiddleForCompare=3; nBottomForCompare=2;
   } else {
    nMiddle=2; nBottom=0; nMiddleForCompare=2; nBottomForCompare=3;
   }
  }
 }

 // Exit callbacks of the four static objects: soft.ren 0xa0b0, 0xa0c0, 0xa0d0 and 0xa0e0.
 static CGradientsAffine Gradients;
 Gradients.Init(pVerts);
 static CPolyEdgeAffine TopToBottom, TopToMiddle, MiddleToBottom;
 lightPalette=(unsigned short*)palette+(pVerts[nTop].light<<8);
 int Height, middleIsLeft;
 if(stippled) {
  if(nBottomForCompare>nMiddleForCompare) {
   middleIsLeft=0;
   TopToBottom.Init(Gradients,pVerts,nTop,nBottom);
   TopToMiddle.InitEdgeOnly(Gradients,pVerts,nTop,nMiddle);
   destLine=dest+pitch*TopToBottom.Y;
   zLine=g_pZbuffer+width*TopToBottom.Y;
   Height=TopToMiddle.Height;
   while(Height) {
    DrawScanLineAffineStipple(Gradients,TopToBottom,TopToMiddle);
    Height--;
    TopToBottom.Step();
    TopToMiddle.StepEdgeOnly();
   }
  }
  else {
   middleIsLeft=1;
   TopToMiddle.Init(Gradients,pVerts,nTop,nMiddle);
   TopToBottom.InitEdgeOnly(Gradients,pVerts,nTop,nBottom);
   destLine=dest+pitch*TopToMiddle.Y;
   zLine=g_pZbuffer+width*TopToMiddle.Y;
   Height=TopToMiddle.Height;
   while(Height) {
    DrawScanLineAffineStipple(Gradients,TopToMiddle,TopToBottom);
    Height--;
    TopToMiddle.Step();
    TopToBottom.StepEdgeOnly();
   }
  }
  if(middleIsLeft) {
   MiddleToBottom.Init(Gradients,pVerts,nMiddle,nBottom);
   Height=MiddleToBottom.Height;
   while(Height) {
    DrawScanLineAffineStipple(Gradients,MiddleToBottom,TopToBottom);
    Height--;
    MiddleToBottom.Step();
    TopToBottom.StepEdgeOnly();
   }
  }
  else {
   MiddleToBottom.InitEdgeOnly(Gradients,pVerts,nMiddle,nBottom);
   Height=MiddleToBottom.Height;
   while(Height) {
    DrawScanLineAffineStipple(Gradients,TopToBottom,MiddleToBottom);
    Height--;
    TopToBottom.Step();
    MiddleToBottom.StepEdgeOnly();
   }
  }
 }
 else {
  if(nBottomForCompare>nMiddleForCompare) {
   middleIsLeft=0;
   TopToBottom.Init(Gradients,pVerts,nTop,nBottom);
   TopToMiddle.InitEdgeOnly(Gradients,pVerts,nTop,nMiddle);
   destLine=dest+pitch*TopToBottom.Y;
   zLine=g_pZbuffer+width*TopToBottom.Y;
   Height=TopToMiddle.Height;
   while(Height) {
    DrawScanLineAffine(Gradients,TopToBottom,TopToMiddle);
    Height--;
    TopToBottom.Step();
    TopToMiddle.StepEdgeOnly();
   }
  }
  else {
   middleIsLeft=1;
   TopToMiddle.Init(Gradients,pVerts,nTop,nMiddle);
   TopToBottom.InitEdgeOnly(Gradients,pVerts,nTop,nBottom);
   destLine=dest+pitch*TopToMiddle.Y;
   zLine=g_pZbuffer+width*TopToMiddle.Y;
   Height=TopToMiddle.Height;
   while(Height) {
    DrawScanLineAffine(Gradients,TopToMiddle,TopToBottom);
    Height--;
    TopToMiddle.Step();
    TopToBottom.StepEdgeOnly();
   }
  }
  if(middleIsLeft) {
   MiddleToBottom.Init(Gradients,pVerts,nMiddle,nBottom);
   Height=MiddleToBottom.Height;
   while(Height) {
    DrawScanLineAffine(Gradients,MiddleToBottom,TopToBottom);
    Height--;
    MiddleToBottom.Step();
    TopToBottom.StepEdgeOnly();
   }
  }
  else {
   MiddleToBottom.InitEdgeOnly(Gradients,pVerts,nMiddle,nBottom);
   Height=MiddleToBottom.Height;
   while(Height) {
    DrawScanLineAffine(Gradients,TopToBottom,MiddleToBottom);
    Height--;
    TopToBottom.Step();
    MiddleToBottom.StepEdgeOnly();
   }
  }
 }
}
