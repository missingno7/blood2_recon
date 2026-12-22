#ifndef SOFT_SCANLINE_H
#define SOFT_SCANLINE_H
#include "r_common.h"
#include "soft_raster.h"
#include "r_tl_vertex.h"
struct WorldPoly_t;
struct _SLPolygon;
struct _SLEdgeLink {
 _SLEdgeLink *prev,*next;
 int endY,stepX,x,side;
 int oneOverZ,stepOneOverZ; // 4.28 fixed-point reciprocal depth.
 float u,v,stepU,stepV;
 int shade,stepShade,depth,stepDepth;
 _SLPolygon *polygon; // OURS field names, observed offsets and 0x44-byte stride.
};
class CSLEdgeTable {
public:
 CSLEdgeTable();
 virtual ~CSLEdgeTable() { if(initted) Term(); }
 _SLEdgeLink *GetEdgeList(int y) { return &edges[y]; }
 int Init(int);
 void Clear();
 int AddPolygon(WorldPoly_t *, ViewParams_t *, int);
 int AddEdge(TLVertex *, TLVertex *, _SLPolygon *, float, float, float);
 void SetupTextureIncrements(_SLPolygon *, TLVertex *, int, ViewParams_t *, float, float *, float *, float *);
 void Term();
 int initted,height;
 _SLEdgeLink *edges;
 uint32 nextPolyOrder;
 // 114e2 copies TLVertices here. 12bec indexes 0x44-byte edges at +0x3d4.
 TLVertex polygonStorage[30];
 _SLEdgeLink edgePool[3000];
 int edgeCount; // AddPolygon leaves room for ten more links.
 float mipScale[9];
};
// Shogo CSLActiveEdgeTable. The Windows Update walk starts at +0xc
// and stops at +0x4c, one 0x44-byte link beyond the root.
class CSLActiveEdgeTable {
public:
 CSLActiveEdgeTable();
 virtual ~CSLActiveEdgeTable();
 int Update(CSLEdgeTable *, int, int);
 inline void RemoveExpired(int);
 inline void Interpolate();
 inline void UpdateSortOrder(_SLEdgeLink *);
 inline void AddNewEdges(CSLEdgeTable *, int);
 inline void AddEdge(_SLEdgeLink *);
 static _SLEdgeLink *m_linkArray[3000];
 int Init();
 void Term();
 int initted;
 _SLEdgeLink root, end;
};
// Scanline polygon state (OURS member names). The two edge slots are indexed by winding side.
struct _SLPolygon {
 int order;
 _SLEdgeLink *edges[2];
 WorldPoly_t *world;
 DLink *link;
 // Screen-space gradients of 1/Z, U/Z and V/Z. Eight-pixel steps delimit perspective corrections.
 float dOneOverZdx, dOneOverZdy;
 int fixedDOneOverZdx;
 float dUOverZdy, dUOverZdx, dUOverZdx8;
 float dVOverZdy, dVOverZdx, dVOverZdx8;
 int active;
 int textured;
 // The polygon bank stores the texture and mip level. The scales live in g_CurrentTexture.
 struct TextureRef // OURS
 {
  SoftTexture_t *m_pTexture;
  int m_MipLevel;
 } texInfo;
};
class CSLRenderer {
public:
 CSLRenderer();
 virtual ~CSLRenderer();
 int Init();
 void RenderTable(CSLEdgeTable *);
 void ProcessScanline(CSLActiveEdgeTable *, int);
 inline void WriteZBuffer(int,int,int,uint32);
 inline void ClearZBuffer(int start,int count);
 void RasterScanline(int,int,int,_SLPolygon *);
 void Term();
 int initted;
 WORD *screenLine;
 uint32 *depthLine;
};
extern CSLEdgeTable *g_pEdgeTable;
#endif
