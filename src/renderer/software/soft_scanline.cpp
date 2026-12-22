// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: software scanline renderer; Windows TU filename unknown.
// Seed: none; OURS binary-derived body and partial layouts.
// Names: CSLEdgeTable, CSLRenderer and methods supported by Shogo Linux symbols.
#include "soft_scanline.h"
struct StructBank_t;
extern StructBank_t g_SLPolygonStructBank;
void sb_FreeAll(StructBank_t*);
int CSLEdgeTable::Init(int h) {
 height=h;
 edges=new _SLEdgeLink[height];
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

// Mac 0xb300 and 0xb3c8. Insert through the new link's two neighbours.
inline void slEdgeInsert(_SLEdgeLink *ours_after, _SLEdgeLink *ours_link)
{
 ours_link->prev=ours_after;
 ours_link->next=ours_after->next;
 ours_link->next->prev=ours_link;
 ours_link->prev->next=ours_link;
}

inline void slEdgeRemove(_SLEdgeLink *ours_link)
{
 ours_link->prev->next=ours_link->next;
 ours_link->next->prev=ours_link->prev;
}

CSLActiveEdgeTable::~CSLActiveEdgeTable() { if(initted) Term(); }
CSLActiveEdgeTable::CSLActiveEdgeTable() {}

void CSLActiveEdgeTable::Term() {
 slEdgeRemove(&end);
 initted=0;
}
int CSLActiveEdgeTable::Init() {
 root.prev=root.next=&root;
 root.x=-10000;
 root.polygon=0;
 end.prev=end.next=&end;
 end.x=0x270fd900; // measured fixed-point sentinel
 slEdgeInsert(&root,&end);
 initted=1;
 return 1;
}

// Function boundaries and link array from Shogo ELF. Native m_linkArray
// runs from 3d120 to the span state at 40000 (3000 pointers).
#include "soft_raster.h"
_SLEdgeLink *CSLActiveEdgeTable::m_linkArray[3000];

inline void CSLActiveEdgeTable::RemoveExpired(int y)
{
 _SLEdgeLink *p, *next;
 p=root.next;
 while(p!=&end) {
  if(y>=p->endY) {
   next=p->next;
   slEdgeRemove(p);
   p=next;
  } else
   p=p->next;
 }
}

inline void CSLActiveEdgeTable::UpdateSortOrder(_SLEdgeLink *p)
{
 static _SLEdgeLink *pCurrentLink;
 pCurrentLink=p->prev;
 if(pCurrentLink->x > p->x) {
  do pCurrentLink=pCurrentLink->prev;
  while(pCurrentLink->x > p->x);
  slEdgeRemove(p);
  slEdgeInsert(pCurrentLink,p);
 } else {
  pCurrentLink=p->next;
  if(pCurrentLink->x < p->x) {
   do pCurrentLink=pCurrentLink->next;
   while(pCurrentLink->x < p->x);
   slEdgeRemove(p);
   slEdgeInsert(pCurrentLink->prev,p);
  }
 }
}

inline void CSLActiveEdgeTable::Interpolate()
{
 int n=0;
 _SLEdgeLink *p;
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

inline void CSLActiveEdgeTable::AddEdge(_SLEdgeLink *p)
{
 p->polygon->edges[p->side]=p;
 for(_SLEdgeLink *other=root.next; other!=&end; other=other->next) {
  if(p->x<other->x) {
   slEdgeInsert(other->prev,p);
   return;
  }
 }
 slEdgeInsert(end.prev,p);
}

inline void CSLActiveEdgeTable::AddNewEdges(CSLEdgeTable *table,int y)
{
 _SLEdgeLink *head=table->GetEdgeList(y);
 for(_SLEdgeLink *p=head->next; p!=head; p=head->next) {
  slEdgeRemove(p);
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

