// DrawTriangle calls DrawTriangleAffine through registers (a632). In the original this is one file with the constructor
// and setters of soft_polyraster.cpp: Shogo Linux symbols 147..155, retail code a0f0..e29f and one .data1 block
// 63d40..63dff, which ends with the 65535.0 of an unused DrawTrianglePoints copy. Kept apart here because the compiler
// gives the first address of that block two names.
#include "soft_polyraster.h"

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
    int ours_b = pVert->rgb.b;
    int ours_r = pVert->rgb.r;
    int ours_g = pVert->rgb.g;
    int light=(uint8)(((ours_r+ours_g+ours_b)>>2)+32)>>3;
    unsigned short *ours_lightPalette=(unsigned short*)palette+(light<<8);
    g_pZbuffer[offset]=z;
    pDest[offset]=ours_lightPalette[texel];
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
inline long FloatToFixed16_16(float ours_f) { return (long)(ours_f*65536.0f); }

inline void CPolyEdgePerspective::Step()
{
 X+=XStep; Y++; Height--;
 ours_UOverZ+=ours_UOverZStep;
 ours_VOverZ+=ours_VOverZStep;
 ours_OneOverZ+=ours_OneOverZStep;
 Z+=ZStep;
 ErrorTerm+=Numerator;
 if(ErrorTerm>=Denominator) {
  X++;
  ErrorTerm-=Denominator;
  ours_OneOverZ+=ours_OneOverZStepExtra;
  ours_UOverZ+=ours_UOverZStepExtra;
  ours_VOverZ+=ours_VOverZStepExtra;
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
 float OneOverZ=Left->ours_OneOverZ+dOneOverZ;
 float UOverZ=Left->ours_UOverZ+dUOverZ;
 float VOverZ=Left->ours_VOverZ+dVOverZ;
 float Z=1.0f/Left->ours_OneOverZ;
 float ULeft=Left->ours_UOverZ*Z, VLeft=Left->ours_VOverZ*Z;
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
    *pDest=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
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
  Z=1.0f/(Right->ours_OneOverZ-Gradients.dOneOverZdX);
  float URight=(Right->ours_UOverZ-Gradients.dUOverZdX)*Z;
  float VRight=(Right->ours_VOverZ-Gradients.dVOverZdX)*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  if(--WidthMod) {
   DeltaU=FloatToFixed16_16(URight-ULeft)/WidthMod;
   DeltaV=FloatToFixed16_16(VRight-VLeft)/WidthMod;
  }
  for(int i=0;i<=WidthMod;++i) {
   // Native tail compares and writes just the high half (af64..afb5).
   uint16 ours_z=(uint16)(ZBuffer>>16);
   if(ours_z<*pZ) {
    *pDest=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=ours_z;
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
 float OneOverZ=Left->ours_OneOverZ+dOneOverZ;
 float UOverZ=Left->ours_UOverZ+dUOverZ;
 float VOverZ=Left->ours_VOverZ+dVOverZ;
 float Z=1.0f/Left->ours_OneOverZ;
 float ULeft=Left->ours_UOverZ*Z, VLeft=Left->ours_VOverZ*Z;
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
    *pDest=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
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
  Z=1.0f/(Right->ours_OneOverZ-Gradients.dOneOverZdX);
  float URight=(Right->ours_UOverZ-Gradients.dUOverZdX)*Z;
  float VRight=(Right->ours_VOverZ-Gradients.dVOverZdX)*Z;
  long U=FloatToFixed16_16(ULeft)+Gradients.dUdXModifier;
  long V=FloatToFixed16_16(VLeft)+Gradients.dVdXModifier;
  if(--WidthMod) {
   DeltaU=FloatToFixed16_16(URight-ULeft)/WidthMod;
   DeltaV=FloatToFixed16_16(VRight-VLeft)/WidthMod;
  }
  for(int i=0;i<=WidthMod;++i) {
   // Native tail compares and writes just the high half (c569..c60c).
   uint16 ours_z=(uint16)(ZBuffer>>16);
   if(ours_z<*pZ && stipple.IsPointOn(x)) {
    *pDest=lightPalette[texture[g_TileRowOffsets[(U>>16)&m_dwTexXMask]+lookupY[(V>>16)&m_dwTexYMask]]];
    *pZ=ours_z;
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
 int ours_middleIsLeft;
 if(nBottomForCompare>nMiddleForCompare) {
  Left=&TopToBottom;
  Right=&TopToMiddle;
  ours_middleIsLeft=0;
 } else {
  Left=&TopToMiddle;
  Right=&TopToBottom;
  ours_middleIsLeft=1;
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
 if(ours_middleIsLeft) {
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
    int ours_u=U>>16, ours_v=V>>16;
    unsigned short c=lightPalette[texture[g_TileRowOffsets[ours_u]+lookupY[ours_v]]];
    *pZ=Z;
    *pDest=c;
   }
   Width--;
   Z+=dZdX; pDest++; pZ++; x++;
   U+=dUdX; V+=dVdX;
  }
  if(stipple.IsPointOn(x) && Z<*pZ) {
   int ours_u=(U>>16)&m_dwTexXMask, ours_v=(V>>16)&m_dwTexYMask;
   unsigned short c=lightPalette[texture[g_TileRowOffsets[ours_u]+lookupY[ours_v]]];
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
  uint32 *ours_end=pZ+Width-1;
  uint32 Z=Left.Z,dZdX=Gradients.dZdX;
  unsigned short *pDest=destLine+XStart;
  while(pZ<ours_end) {
   if(Z<*pZ) {
    int ours_u=U>>16, ours_v=V>>16;
    unsigned short c=lightPalette[texture[g_TileRowOffsets[ours_u]+lookupY[ours_v]]];
    *pZ=Z;
    *pDest=c;
   }
   pDest++; pZ++;
   Z+=dZdX; U+=dUdX; V+=dVdX;
  }
  if(Z<*pZ) {
   int ours_u=(U>>16)&m_dwTexXMask, ours_v=(V>>16)&m_dwTexYMask;
   unsigned short c=lightPalette[texture[g_TileRowOffsets[ours_u]+lookupY[ours_v]]];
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

 static CGradientsAffine Gradients;
 Gradients.Init(pVerts);
 static CPolyEdgeAffine TopToBottom, TopToMiddle, MiddleToBottom;
 lightPalette=(unsigned short*)palette+(pVerts[nTop].light<<8);
 int Height, ours_middleIsLeft;
 if(stippled) {
  if(nBottomForCompare>nMiddleForCompare) {
   ours_middleIsLeft=0;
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
   ours_middleIsLeft=1;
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
  if(ours_middleIsLeft) {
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
   ours_middleIsLeft=0;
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
   ours_middleIsLeft=1;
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
  if(ours_middleIsLeft) {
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
