#ifndef SOFT_SCANLINE_H
#define SOFT_SCANLINE_H
#include "r_common.h"
struct WorldPoly_t;
class TLVertex;
struct _SLPolygon;
struct SLEdgeLink {
 SLEdgeLink *prev,*next;
 int endY,stepX,x,side;
 int light,stepLight;
 float u,v,stepU,stepV;
 int fixedU,fixedStepU,fixedV,fixedStepV;
 _SLPolygon *polygon; // OURS field names, observed offsets and 0x44-byte stride.
};
class CSLEdgeTable {
public:
 CSLEdgeTable();
 virtual ~CSLEdgeTable() { if(initted) Term(); }
 int Init(int);
 void Clear();
 int AddPolygon(WorldPoly_t *, ViewParams *, int);
 void AddEdge(TLVertex *, TLVertex *, _SLPolygon *, float, float, float);
 void SetupTextureIncrements(_SLPolygon *, TLVertex *, int, ViewParams *, float, float *, float *, float *);
 void Term();
 int initted,height;
 SLEdgeLink *edges;
 uint32 minimumZ;
 uint8 polygonStorage[0x320a0]; // OURS: fixed storage region; internal layout unresolved.
 int polygonCount;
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
 inline void UpdateSortOrder(SLEdgeLink *);
 inline void AddNewEdges(CSLEdgeTable *, int);
 inline void AddEdge(SLEdgeLink *);
 static SLEdgeLink *m_linkArray[3000];
 int Init();
 void Term();
 int initted;
 SLEdgeLink root, end;
};
// Partial SLPolygon view from 11272, 13600, and 13839..1396a.
struct _SLPolygon {
 int order;
 SLEdgeLink *edges[2];
 WorldPoly_t *world;
 DLink *link;
 int unknown14[9];
 int active;
 int textured;
};
class CSLRenderer {
public:
 CSLRenderer();
 virtual ~CSLRenderer();
 int Init();
 void RenderTable(CSLEdgeTable *);
 void ProcessScanline(CSLActiveEdgeTable *, int);
 inline void ClearZBuffer(int start,int count);
 void RasterScanline(int,int,int,_SLPolygon *);
 void Term();
 int initted;
 WORD *screenLine;
 uint32 *depthLine;
};
extern CSLEdgeTable *g_pEdgeTable;
#endif
