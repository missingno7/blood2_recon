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



extern uint32 g_TileOffsets[15][256], g_TileRowOffsets[256];

// ELF 29be4, Mac e880. Four depths per iteration, then up to three more.
inline void CSLRenderer::WriteZBuffer(int start,int count,int ours_step,uint32 ours_z)
{
    uint32 *pZ=depthLine+start;
    int ours_groups=count>>2;
    count-=ours_groups<<2;
    while(ours_groups)
    {
        --ours_groups;
        *pZ++=ours_z; ours_z+=ours_step;
        *pZ++=ours_z; ours_z+=ours_step;
        *pZ++=ours_z; ours_z+=ours_step;
        *pZ++=ours_z; ours_z+=ours_step;
    }
    while(count)
    {
        --count;
        *pZ++=ours_z;
        ours_z+=ours_step;
    }
}

// UNPROVEN. The plane equations use screen X, while interpolation
// between the two edges starts at the offset from the left edge.
void CSLRenderer::RasterScanline(int start,int end,int y,_SLPolygon *poly)
{
    if(((end-start)>>16)<=0) return;
    static SoftTextureRef *pTexInfo;
    static uint32 dwMipmap;
    static SoftMip *pMipData;
    pTexInfo=&poly->ours_texture;
    dwMipmap=pTexInfo->m_MipLevel;
    pMipData=&pTexInfo->m_pTexture->m_Mips[dwMipmap];
    uint8 *ours_texels=pMipData->m_pData;
    uint32 ours_xmask=pMipData->m_Width-1;
    uint32 ours_ymask=pMipData->m_Height-1;
    uint32 *ours_rows=g_TileOffsets[g_nShiftTable[pMipData->m_Width * 4]];
    int x=start>>16;
    int count=(end>>16)-x+1;
    WORD *pDest=screenLine+x;
    uint32 *ours_pair=(uint32 *)pDest;
    WORD *ours_palette=(WORD *)pTexInfo->m_pTexture->m_pPalette;
    SLEdgeLink *Left=poly->edges[0], *Right=poly->edges[1];
    int ours_offset=(start-Left->x)>>16;
    float ours_prestep=(float)ours_offset;
    float ours_inv=1.0f/(((Right->x>>16)-(Left->x>>16))+1.0f);
    if(ours_inv>1.0f) return;

    int ours_w,ours_dw;
    float ours_u,ours_v,ours_du8,ours_dv8;
    if(poly->textured)
    {
        ours_dw=poly->ours_fixedDWdx;
        ours_w=Left->light+x*ours_dw;
        ours_du8=poly->ours_dUdx8;
        ours_dv8=poly->ours_dVdx8;
        ours_u=Left->u+x*poly->ours_dUdx;
        ours_v=Left->v+x*poly->ours_dVdx;
    }
    else
    {
        float ours_du=(Right->u-Left->u)*ours_inv;
        float ours_dv=(Right->v-Left->v)*ours_inv;
        ours_dw=(int)((Right->light-Left->light)*ours_inv);
        ours_w=Left->light+ours_offset*ours_dw;
        ours_du8=ours_du*8;
        ours_dv8=ours_dv*8;
        ours_u=Left->u+ours_prestep*ours_du;
        ours_v=Left->v+ours_prestep*ours_dv;
    }

    int ours_dshade=(int)((Right->fixedU-Left->fixedU)*ours_inv);
    int ours_shade=Left->fixedU+ours_offset*ours_dshade;
    int ours_dz=(int)((Right->fixedV-Left->fixedV)*ours_inv);
    uint32 ours_z=Left->fixedV+ours_offset*ours_dz;
    float ours_recip=268435456.0f/ours_w;
    int U=(int)(ours_u*ours_recip*65535.0f);
    int V=(int)(ours_v*ours_recip*65535.0f);
    int ours_dw8=ours_dw<<3;
    ours_w+=ours_dw8;
    ours_u+=ours_du8;
    ours_v+=ours_dv8;
    ours_recip=268435456.0f/ours_w;
    if(poly->textured)
        WriteZBuffer(x,count,ours_dz,ours_z);
    else
        ClearZBuffer(x,count);

    int DeltaU=((int)(ours_u*ours_recip*65535.0f)-U)>>3;
    int DeltaV=((int)(ours_v*ours_recip*65535.0f)-V)>>3;
    int ours_groups=count>>3;
    int ours_tail=count&7;
    // The pair cursor writes whole groups. pDest handles the tail.
    pDest+=ours_groups<<3;
    ours_w+=ours_dw8;
    while(ours_groups)
    {
        --ours_groups;
        ours_recip=268435456.0f/ours_w;
        ours_w+=ours_dw8;
        WORD *ours_light=ours_palette+((ours_shade>>16)<<8);
        for(int i=0;i<4;++i)
        {
            uint32 ours_low=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
            U+=DeltaU; V+=DeltaV;
            // The high half uses the shade two pixels ahead (14005).
            ours_shade+=2*ours_dshade;
            ours_light=ours_palette+((ours_shade>>16)<<8);
            uint32 ours_high=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
            U+=DeltaU; V+=DeltaV;
            ours_pair[i]=ours_low|(ours_high<<16);
        }
        ours_pair+=4;
        ours_u+=ours_du8;
        ours_v+=ours_dv8;
        DeltaU=((int)(ours_u*ours_recip*65535.0f)-U)>>3;
        DeltaV=((int)(ours_v*ours_recip*65535.0f)-V)>>3;
    }
    if(ours_tail>0)
    {
        for(int i=0;i<ours_tail;++i)
        {
            WORD *ours_light=ours_palette+((ours_shade>>16)<<8);
            *pDest++=ours_light[ours_texels[g_TileRowOffsets[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
            U+=DeltaU; V+=DeltaV;
            ours_shade+=ours_dshade;
        }
    }
}
