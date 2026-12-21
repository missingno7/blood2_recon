// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: software scanline renderer; Windows TU filename unknown.
// Seed: none; OURS binary-derived body and partial layouts.
// Names: CSLEdgeTable, CSLRenderer and methods supported by Shogo Linux symbols.
// Verification: eight lifecycle records, SLPolygonInit and the active-edge constructor EXACT_MATCH on both software images; Term helpers remain UNPROVEN.
#include "r_common.h"
struct StructBank_t;
extern StructBank_t g_SLPolygonStructBank;
void sb_FreeAll(StructBank_t*);
struct SLEdgeLink {
 SLEdgeLink *prev,*next;
 int endY,stepX,x,mip;
 int light,stepLight;
 float u,v,stepU,stepV;
 int fixedU,fixedStepU,fixedV,fixedStepV;
 void *polygon; // OURS field names, observed offsets and 0x44-byte stride.
};
class CSLEdgeTable {
public:
 CSLEdgeTable();
 virtual ~CSLEdgeTable() { if(initted) Term(); }
 int Init(int);
 void Clear();
 void Term();
 int initted,height;
 SLEdgeLink *edges;
 uint32 minimumZ;
 uint8 polygonStorage[0x320a0]; // OURS: fixed storage region; internal layout unresolved.
 uint32 polygonCount;
 float mipScale[9];
};
CSLEdgeTable::CSLEdgeTable() {
 mipScale[0]=1.0f;
 mipScale[1]=0.5f;
 mipScale[2]=0.25f;
 mipScale[3]=0.125f;
 initted=0;
 mipScale[4]=0.0625f;
 mipScale[5]=0.03125f;
 mipScale[6]=0.015625f;
 mipScale[7]=0.0078125f;
 mipScale[8]=0.00390625f;
}
void CSLEdgeTable::Term() {
 if(!edges) return;
 Clear();
 if(edges) {
  delete [] edges;
  edges=0;
 }
 initted=0;
}
void CSLEdgeTable::Clear() {
 for(int y=0;y<height;++y) {
  edges[y].next=&edges[y];
  edges[y].prev=&edges[y];
 }
 sb_FreeAll(&g_SLPolygonStructBank);
 minimumZ=0x0fffffff;
 polygonCount=0;
}
int CSLEdgeTable::Init(int h) {
 height=h;
 edges=new SLEdgeLink[height];
 polygonCount=0;
 for(int y=0;y<height;++y) {
  edges[y].next=&edges[y];
  edges[y].prev=&edges[y];
 }
 minimumZ=0x0fffffff;
 initted=1;
 return 1;
}
class CSLRenderer {
public:
 CSLRenderer();
 virtual ~CSLRenderer();
 int Init();
 void Term();
 int initted;
};
CSLRenderer::CSLRenderer() { initted=0; }
CSLRenderer::~CSLRenderer() { Term(); }
void CSLRenderer::Term() { if(initted) initted=0; }
int CSLRenderer::Init() { initted=1;return 1; }

// OURS fields: initialization clears four observed polygon state fields; second argument is unused.
struct _SLPolygon { int untracked0; int m_a; int m_b; int m_c; int m_d; int untracked14[9]; int untracked38; };
void SLPolygonInit(_SLPolygon *p, int n) { p->untracked38=0; p->m_d=0; p->m_a=0; p->m_b=0; }

// OURS: partial declaration; only the observed constructor vptr effect is reconstructed.
// Class identity is supported by Shogo symbols and the target vtable relocation; no complete size/layout claim.
class CSLActiveEdgeTable { public: CSLActiveEdgeTable(); virtual ~CSLActiveEdgeTable(); };
CSLActiveEdgeTable::CSLActiveEdgeTable() {}
