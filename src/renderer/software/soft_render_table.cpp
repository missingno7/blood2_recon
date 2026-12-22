// Shogo soft.ren CSLRenderer. Native 13680..13785 creates a local
// active-edge table and advances both destinations once per scanline.
#include "soft_scanline.h"
#include "soft_raster.h"
#include "3d_ops.h"
#include "r_object_queues.h"
#define ASSERT(exp)
#include "struct_bank.h"

extern uint32 g_dwScreenWidthFixed;

// The class is its own unit: 13620..141ff, after the edge tables (10ff0..1361f), whose methods it calls out of line.
CSLRenderer::CSLRenderer() { initted=0; }
CSLRenderer::~CSLRenderer() { Term(); }
void CSLRenderer::Term() { if(initted) initted=0; }
int CSLRenderer::Init() { initted=1;return 1; }

void CSLRenderer::RenderTable(CSLEdgeTable *table)
{
    CSLActiveEdgeTable active;
    active.Init();
    screenLine = (WORD *)g_pScreenBytes;
    depthLine = g_pZbuffer;
    for(int y=0; y<table->height; ++y)
    {
        active.Update(table,y,1);
        ProcessScanline(&active,y);
        screenLine += g_ScreenPitchWords;
        depthLine += g_ZBPitchDWords;
    }
}

// Mac ClearZBuffer calls DWordClear. Native 13829, 139b6, 13a69 and
// 13afc contain its inline repne stosd.
inline void CSLRenderer::ClearZBuffer(int start,int count)
{
    DWordClear(depthLine+start,0xffffffff,count);
}

// Soft 2.1 137b0. Linux preserves the three span statics by name.
// The active polygon list is ordered from low to high, with its last
// element winning when an edge closes the previously visible polygon.
void CSLRenderer::ProcessScanline(CSLActiveEdgeTable *active,int y)
{
    static int nStartSpan, nEndSpan;
    static _SLPolygon *pLastDrawnPoly;
    DLink root;
    root.m_pData=0;
    DLink *head=&root;
    dl_TieOff(head);
    SLEdgeLink *first=active->root.next;
    SLEdgeLink *next;
    SLEdgeLink *edge=first;
    SLEdgeLink *end=&active->end;
    if(first==end) return;

    _SLPolygon *visible=pLastDrawnPoly=first->polygon;
    nStartSpan=first->x;
    ClearZBuffer(0,nStartSpan>>16);

    for(;edge!=end;edge=edge->next)
    {
        edge->polygon->active=!edge->polygon->active;
        if(edge->polygon->active)
        {
            DLink *link=(DLink *)sb_Allocate(&g_DLinkBank);
            link->m_pData=edge->polygon;
            edge->polygon->link=link;
            int order=edge->polygon->order;
            DLink *cur, *after=root.m_pPrev;
            for(cur=root.m_pNext;cur!=head;cur=cur->m_pNext)
                if(order < ((_SLPolygon *)cur->m_pData)->order) { after=cur->m_pPrev; break; }
            dl_Insert(after,link);
        }
        else
        {
            dl_Remove(edge->polygon->link);
            sb_Free(&g_DLinkBank,edge->polygon->link);
            edge->polygon->link=0;
        }

        if(!visible->active)
        {
            if(root.m_pPrev!=&root)
                visible=(_SLPolygon *)root.m_pPrev->m_pData;
        }
        else if(edge->polygon->active && edge->polygon!=visible &&
                edge->polygon->order>visible->order)
            visible=edge->polygon;

        next=edge->next;
        if(visible->active)
        {
            if(visible!=pLastDrawnPoly)
            {
                if(nEndSpan<nStartSpan)
                    ClearZBuffer(nEndSpan>>16,(nStartSpan-nEndSpan)>>16);
                nEndSpan=edge->x;
                RasterScanline(nStartSpan,nEndSpan,y,pLastDrawnPoly);
                pLastDrawnPoly=visible;
                nStartSpan=nEndSpan;
            }
            else nEndSpan=edge->x;
        }
        else
        {
            if(nEndSpan<nStartSpan)
                ClearZBuffer(nEndSpan>>16,(nStartSpan-nEndSpan)>>16);
            nEndSpan=edge->x;
            RasterScanline(nStartSpan,nEndSpan,y,pLastDrawnPoly);
            if(edge->next!=end)
                nStartSpan=next->x;
            pLastDrawnPoly=visible;
        }
    }
    if((nEndSpan>>16)<(int)g_dwScreenWidth)
        ClearZBuffer(nEndSpan>>16,(g_dwScreenWidthFixed-nEndSpan)>>16);
}

