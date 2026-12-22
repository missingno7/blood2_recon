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
 int light,stepLight; // Legacy names. +18 is reciprocal depth in 4.28.
 float u,v,stepU,stepV;
 int fixedU,fixedStepU,fixedV,fixedStepV; // +30 is shade, +38 is depth.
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
 uint32 minimumZ;
 // 114e2 copies TLVertices here. 12bec indexes 0x44-byte edges at +0x3d4.
 TLVertex polygonStorage[30];
 _SLEdgeLink ours_links[3000];
 int polygonCount; // Counts edge links. AddPolygon leaves room for ten more.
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
// Partial _SLPolygon view from 11272, 13600, and 13839..1396a.
struct _SLPolygon {
 int order;
 _SLEdgeLink *edges[2];
 WorldPoly_t *world;
 DLink *link;
 float ours_dWdx, ours_dWdy;
 int ours_fixedDWdx;
 float ours_dUdy, ours_dUdx, ours_dUdx8;
 float ours_dVdy, ours_dVdx, ours_dVdx8;
 int active;
 int textured;
 TexInfo_t ours_texture;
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
