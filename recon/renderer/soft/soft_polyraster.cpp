// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original software polygon rasterizer TU: Windows filename unknown.
// Seed: none; OURS binary-derived source and partial fields.
// Names: CPolyRasterize/CSWStipple, CPolyEdgeAffine, CGradientsAffine, _SWPOINT, UVPair_t, TLVertex, g_ViewParams,
// g_pZbuffer, methods DrawTriangle/DrawTrianglePoints/DrawTriangleAffine/DrawScanLineAffineStipple/GetArea2/ConvertVertex/Step
// and the DrawTriangle static "verts" from Shogo Linux soft.ren symbols (GCC 2.95 port); member/field names OURS.
// Verification: the five accepted methods EXACT_MATCH on both software images; -GX enables observed exception handling.
// soft-poly-1 lane (OURS, unproven): Step is byte-exact on soft.ren 0xe050 and SDK 0xe2b0; DrawScanLineAffineStipple is
// byte-exact on soft.ren 0xe0d0 (SDK 0xe330 differs in register allocation); DrawTriangle 0xa2d0 is near (scheduling residue).
// DrawTriangle's float->int conversions carry no fldcw in either image: they need -Qrcd, as in the other soft.ren units.
// OURS: Step and DrawScanLineAffineStipple were probably header inlines emitted out of line from DrawTriangleAffine
// (soft.ren 0xc680, single non-inlined call sites 0xdc67 / 0xd8c4); here they are ordinary out-of-line members.
#include "r_common.h"
#include <math.h>
typedef unsigned short uint16;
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
// OURS: LT1 TLVertex form of renderer_jupiter/3d_ops.h (colour bytes b,g,r,a at +0x10).
struct TLRGB { uint8 b,g,r,a; };
class TLVertex {
public:
 DVector m_Vec;
 float rhw;
 union { TLRGB rgb; uint32 color; };
 uint32 specular;
 float tu,tv;
};
// Names UVPair_t/_SWPOINT from Shogo Linux symbols; members OURS.
struct UVPair_t { float u,v; };
struct _SWPOINT {
 long x,y;        // 28.4 fixed screen position
 float u,v;       // texel coordinates
 float rhw;
 float z;         // depth scaled to 0..65535
 long light;      // light table index
};
// Name ViewParams from LT1 r_InitFrustrum symbols; OURS partial layout (common_draw.cpp has the full one).
struct ViewParams {
 float m_Unknown00[7];
 int m_Rect[4];
};
extern ViewParams g_ViewParams;
extern uint32 *g_pZbuffer;
extern uint32 g_WidthShifts[];
extern uint32 g_TileOffsets[15][256]; // OURS: same lookup identity as soft_texture.
extern uint32 g_TileRowOffsets[256]; // OURS name (soft_texture.cpp); Shogo Linux g_dwTChunkLookupX.
// Class names from Shogo Linux symbols; OURS layouts (B2: vtable pointer at +0).
class CGradients {
public:
 CGradients();
 virtual ~CGradients();
};
class CGradientsAffine : public CGradients {
public:
 CGradientsAffine();
 ~CGradientsAffine();
 void Init(_SWPOINT *pVerts);
 float m_Unknown04[9];
 long dUdX,dUdY,dVdX,dVdY;
 uint32 dZdX,dZdY;
};
class CPolyEdge {
public:
 CPolyEdge();
 virtual ~CPolyEdge();
};
class CPolyEdgeAffine : public CPolyEdge {
public:
 CPolyEdgeAffine();
 ~CPolyEdgeAffine();
 void Init(CGradientsAffine const &Gradients,_SWPOINT *pVerts,int Top,int Bottom);
 void InitEdgeOnly(CGradientsAffine const &Gradients,_SWPOINT *pVerts,int Top,int Bottom);
 void Step();
 long X,XStep,Numerator,Denominator,ErrorTerm;
 int Y,Height;
 long U,UStep,UStepExtra;
 long V,VStep,VStepExtra;
 uint32 Z,ZStep,ZStepExtra;
};
class CPolyRasterize {
public:
 CPolyRasterize();
 ~CPolyRasterize();
 void SetDestBuffer(unsigned short*,int,int,int);
 void SetTexture(SoftTextureRef*);
 void SetAlpha(uint8);
 void DrawTriangle(TLVertex **ppVerts,UVPair_t *pUVs);
 inline void DrawTrianglePoints(TLVertex **ppVerts,UVPair_t *pUVs); // OURS inline: no out-of-line copy in B2/SDK
 // GetArea2/ConvertVertex: Shogo Linux weak (inline) symbols; fully inlined into DrawTriangle in B2.
 float GetArea2(DVector *a,DVector *b,DVector *c) {
  return a->x*b->y-a->y*b->x+a->y*c->x-a->x*c->y+b->x*c->y-c->x*b->y;
 }
 void ConvertVertex(_SWPOINT *pt,TLVertex *pVert,UVPair_t *pUV) {
  pt->x=(long)(pVert->m_Vec.x*16.0f);
  pt->y=(long)((float)ceil(pVert->m_Vec.y)*16.0f);
  pt->u=textureWidth*pUV->u;
  pt->v=textureHeight*pUV->v;
  pt->rhw=pVert->rhw;
  pt->z=pVert->m_Vec.z*65535.0f;
  pt->light=(uint8)(((pVert->rgb.r+pVert->rgb.g+pVert->rgb.b)>>2)+32)>>3;
 }
 void DrawTriangleAffine(_SWPOINT *pVerts); // soft.ren 0xc680 (-Qip stub; register entry 0xc684), not yet written
 void DrawScanLineAffineStipple(CGradientsAffine const &Gradients,CPolyEdgeAffine const &Left,CPolyEdgeAffine const &Right);
 int width,height,pitch;
 int textureWidth,textureHeight;
 uint32 *lookupY;
 uint32 *zLine;          // OURS: current z-buffer row
 unsigned short *dest;
 unsigned short *destLine; // OURS: current destination row
 unsigned short *lightPalette; // OURS: 256-entry 16-bit palette of the current light level
 uint32 unknown28;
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
