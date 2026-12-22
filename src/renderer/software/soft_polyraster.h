#ifndef SOFT_POLYRASTER_H
#define SOFT_POLYRASTER_H
#include "r_common.h"
#include "r_tl_vertex.h"
#include "soft_raster.h"
#include "ours_lt1_view_params.h"
#include "soft_gradients.h"
#include <math.h>
typedef unsigned short uint16;
#include "soft_stipple.h"
// OURS: LT1 TLVertex form of renderer_jupiter/3d_ops.h (colour bytes b,g,r,a at +0x10).
// Name UVPair_t from Shogo Linux symbols; members OURS. _SWPOINT and the gradient classes: soft_gradients.h.
struct UVPair_t { float u,v; };
extern uint32 g_TileOffsets[15][256]; // OURS: same lookup identity as soft_texture.
extern uint32 g_TileRowOffsets[256]; // OURS name (soft_texture.cpp); Shogo Linux g_dwTChunkLookupX.
// Class names from Shogo Linux symbols; OURS layouts (B2: vtable pointer at +0). CGradients/CGradientsAffine: soft_gradients.h.
#include "soft_edges.h"
// Mac 0x6ab4. Both point and triangle paths convert the shade to a ramp.
inline uint8 r_CalcShade(TLRGB *ours_rgb)
{
 return (uint8)(((ours_rgb->r+ours_rgb->g+ours_rgb->b)>>2)+32);
}

class CPolyRasterize {
public:
 CPolyRasterize();
 ~CPolyRasterize();
 void SetDestBuffer(unsigned short*,int,int,int);
 void SetTexture(SoftTextureRef*);
 void SetAlpha(uint8);
 void DrawTriangle(TLVertex **ppVerts,UVPair_t *pUVs);
 inline void DrawTrianglePoints(TLVertex **ppVerts,UVPair_t *pUVs); // ELF 147 and Mac 6bc4. Inlined in B2 and SDK.
 // GetArea2/ConvertVertex: Shogo Linux weak (inline) symbols; fully inlined into DrawTriangle in B2.
 float GetArea2(DVector *a,DVector *b,DVector *c) {
  return a->x*b->y-a->y*b->x+a->y*c->x-a->x*c->y+b->x*c->y-c->x*b->y;
 }
 void ConvertVertex(_SWPOINT *pt,TLVertex *pVert,UVPair_t *pUV) {
  pt->x=(long)(pVert->m_Vec.x*16.0f);
  pt->y=(long)((float)ceil(pVert->m_Vec.y)*16.0f);
  pt->u=textureWidth*pUV->u;
  pt->v=textureHeight*pUV->v;
  pt->oneOverZ=pVert->rhw;
  pt->z=pVert->m_Vec.z*65535.0f;
  pt->light=r_CalcShade(&pVert->rgb)>>3;
 }
 void DrawTrianglePerspective(_SWPOINT *pVerts);
 void DrawScanLinePerspective(CGradientsPerspective const &, CPolyEdgePerspective *, CPolyEdgePerspective *);
 void DrawScanLinePerspectiveStipple(CGradientsPerspective const &, CPolyEdgePerspective *, CPolyEdgePerspective *);
 void DrawTriangleAffine(_SWPOINT *pVerts); // soft.ren 0xc680 (-Qip stub; register entry 0xc684)
 void DrawScanLineAffine(CGradientsAffine const &,CPolyEdgeAffine const &,CPolyEdgeAffine const &);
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
extern CPolyRasterize g_polyRasterize;
#endif
