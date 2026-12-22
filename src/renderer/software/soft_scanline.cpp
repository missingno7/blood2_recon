// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: software scanline renderer; Windows TU filename unknown.
// Seed: none; OURS binary-derived body and partial layouts.
// Names: CSLEdgeTable, CSLRenderer and methods supported by Shogo Linux symbols.
#include "soft_scanline.h"
struct StructBank_t;
extern StructBank_t g_SLPolygonStructBank;
void sb_FreeAll(StructBank_t*);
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

// OURS fields: initialization clears four observed polygon state fields; second argument is unused.
void SLPolygonInit(_SLPolygon *p, int n) {
 p->active=0; p->link=0; p->edges[0]=0; p->edges[1]=0;
}

CSLActiveEdgeTable::~CSLActiveEdgeTable() { if(initted) Term(); }
CSLActiveEdgeTable::CSLActiveEdgeTable() {}

void CSLActiveEdgeTable::Term() {
 dl_Remove((DLink *)&end);
 initted=0;
}
int CSLActiveEdgeTable::Init() {
 root.next=root.prev=&end;
 end.prev=end.next=&root;
 root.x=-10000;
 root.polygon=0;
 end.x=0x270fd900; // measured fixed-point sentinel
 initted=1;
 return 1;
}

// Function boundaries and link array from Shogo ELF. Native m_linkArray
// runs from 3d120 to the span state at 40000 (3000 pointers).
#include "soft_raster.h"
SLEdgeLink *CSLActiveEdgeTable::m_linkArray[3000];

inline void CSLActiveEdgeTable::RemoveExpired(int y)
{
 SLEdgeLink *p, *next;
 p=root.next;
 while(p!=&end) {
  if(y>=p->endY) {
   next=p->next;
   dl_Remove((DLink *)p);
   p=next;
  } else
   p=p->next;
 }
}

inline void CSLActiveEdgeTable::UpdateSortOrder(SLEdgeLink *p)
{
 static SLEdgeLink *pCurrentLink;
 pCurrentLink=p->prev;
 if(pCurrentLink->x > p->x) {
  do pCurrentLink=pCurrentLink->prev;
  while(pCurrentLink->x > p->x);
  dl_Remove((DLink *)p);
  dl_Insert((DLink *)pCurrentLink,(DLink *)p);
 } else {
  pCurrentLink=p->next;
  if(pCurrentLink->x < p->x) {
   do pCurrentLink=pCurrentLink->next;
   while(pCurrentLink->x < p->x);
   dl_Remove((DLink *)p);
   dl_Insert((DLink *)pCurrentLink->prev,(DLink *)p);
  }
 }
}

inline void CSLActiveEdgeTable::Interpolate()
{
 int n=0;
 SLEdgeLink *p;
 for(p=root.next; p!=&end; p=p->next)
  m_linkArray[n++]=p;
 int maxX=(g_dwScreenWidth-1)<<16;
 while(n--) {
  p=m_linkArray[n];
  p->x+=p->stepX;
  p->u+=p->stepU;
  if(p->x<0) p->x=0;
  if(p->x>maxX) p->x=maxX;
  p->light+=p->stepLight;
  p->v+=p->stepV;
  p->fixedV+=p->fixedStepV;
  p->fixedU+=p->fixedStepU;
  UpdateSortOrder(p);
 }
}

inline void CSLActiveEdgeTable::AddEdge(SLEdgeLink *p)
{
 p->polygon->edges[p->side]=p;
 for(SLEdgeLink *other=root.next; other!=&end; other=other->next) {
  if(p->x<other->x) {
   dl_Insert((DLink *)other->prev,(DLink *)p);
   return;
  }
 }
 dl_Insert((DLink *)end.prev,(DLink *)p);
}

inline void CSLActiveEdgeTable::AddNewEdges(CSLEdgeTable *table,int y)
{
 SLEdgeLink *head=table->edges+y;
 for(SLEdgeLink *p=head->next; p!=head; p=head->next) {
  dl_Remove((DLink *)p);
  AddEdge(p);
 }
}

int CSLActiveEdgeTable::Update(CSLEdgeTable *table,int y,int mode)
{
 RemoveExpired(y);
 Interpolate();
 AddNewEdges(table,y);
 return 1;
}

