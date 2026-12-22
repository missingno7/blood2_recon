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
    _SLEdgeLink *first=active->root.next;
    _SLEdgeLink *next;
    _SLEdgeLink *edge=first;
    _SLEdgeLink *end=&active->end;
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



extern uint32 g_dwTChunkLookupY[15][256], g_dwTChunkLookupX[256];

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

// 2.1 0x13b20. The plane equations use screen X, while interpolation
// between the two edges starts at the offset from the left edge.
void CSLRenderer::RasterScanline(int start,int end,int y,_SLPolygon *poly)
{
    if(((end-start)>>16)<=0) return;
    static TexInfo_t *pTexInfo;
    static uint32 dwMipmap;
    static SoftMip *pMipData;
    pTexInfo=&poly->ours_texture;
    dwMipmap=pTexInfo->m_MipLevel;
    pMipData=&pTexInfo->m_pTexture->m_Mips[dwMipmap];
    uint8 *ours_texels=pMipData->m_pData;
    uint32 ours_xmask=pMipData->m_Width-1;
    uint32 ours_ymask=pMipData->m_Height-1;
    uint32 *ours_rows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
    int x=start>>16;
    WORD *pDest=screenLine+x;
    uint32 *ours_pair=(uint32 *)pDest;
    WORD *ours_palette=(WORD *)pTexInfo->m_pTexture->m_pPalette;
    _SLEdgeLink *Left=poly->edges[0], *Right=poly->edges[1];
    int ours_offset=(start-Left->x)>>16;
    float ours_prestep=(float)ours_offset;
    int count=(end>>16)-x+1;
    float ours_inv=1.0f/(((Right->x>>16)-(Left->x>>16))+1.0f);
    if(ours_inv>1.0f) return;

    int ours_w,ours_dw;
    float ours_u,ours_v,ours_du8,ours_dv8;
    if(poly->textured)
    {
        // ELF 0x29171 loads the per-pixel slopes before the group steps.
        float ours_du=poly->ours_dUdx;
        float ours_dv=poly->ours_dVdx;
        ours_du8=poly->ours_dUdx8;
        ours_dv8=poly->ours_dVdx8;
        ours_dw=poly->ours_fixedDWdx;
        ours_w=Left->light+x*ours_dw;
        ours_u=Left->u+x*ours_du;
        ours_v=Left->v+x*ours_dv;
    }
    else
    {
        float ours_du=ours_inv*(Right->u-Left->u);
        float ours_dv=ours_inv*(Right->v-Left->v);
        ours_du8=8.0f*ours_du;
        ours_dv8=8.0f*ours_dv;
        ours_dw=(int)(ours_inv*(Right->light-Left->light));
        ours_w=Left->light+ours_offset*ours_dw;
        ours_u=Left->u+ours_prestep*ours_du;
        ours_v=Left->v+ours_prestep*ours_dv;
    }

    int ours_dshade=(int)(ours_inv*(Right->fixedU-Left->fixedU));
    int ours_shade=Left->fixedU+ours_offset*ours_dshade;
    float ours_recip=268435456.0f/ours_w;
    int ours_dw8=ours_dw<<3;
    int U=(int)(ours_u*ours_recip*65535.0f);
    int V=(int)(ours_v*ours_recip*65535.0f);
    ours_u+=ours_du8;
    ours_v+=ours_dv8;
    ours_w+=ours_dw8;
    int ours_dz=(int)(ours_inv*(Right->fixedV-Left->fixedV));
    uint32 ours_z=Left->fixedV+ours_offset*ours_dz;
    ours_recip=268435456.0f/ours_w;
    if(poly->textured)
        WriteZBuffer(x,count,ours_dz,ours_z);
    else
        ClearZBuffer(x,count);

    int ours_pairStep=ours_dshade<<1;
    int ours_groups=count>>3;
    int ours_tail=count&7;
    ours_w+=ours_dw8;
    int DeltaU=((int)(ours_u*ours_recip*65535.0f)-U)>>3;
    int DeltaV=((int)(ours_v*ours_recip*65535.0f)-V)>>3;
    // The pair cursor writes whole groups. pDest handles the tail.
    pDest+=ours_groups<<3;
    while(ours_groups)
    {
        ours_recip=268435456.0f/ours_w;
        WORD *ours_light=ours_palette+((ours_shade>>16)<<8);
        --ours_groups;
        for(int i=0;i<4;++i)
        {
            // Mac 0xe638..0xe6fc. The low pixel uses the previous ramp.
            ours_shade+=ours_pairStep;
            uint32 ours_tx=(U>>16)&ours_xmask, ours_ty=(V>>16)&ours_ymask;
            U+=DeltaU; V+=DeltaV;
            int ours_ramp=ours_shade>>16;
            uint32 ours_low=ours_light[ours_texels[g_dwTChunkLookupX[ours_tx]+ours_rows[ours_ty]]];
            ours_light=ours_palette+(ours_ramp<<8);
            ours_tx=(U>>16)&ours_xmask; ours_ty=(V>>16)&ours_ymask;
            U+=DeltaU; V+=DeltaV;
            uint32 ours_high=ours_light[ours_texels[g_dwTChunkLookupX[ours_tx]+ours_rows[ours_ty]]];
            ours_pair[i]=ours_low|(ours_high<<16);
        }
        ours_pair+=4;
        ours_u+=ours_du8;
        ours_v+=ours_dv8;
        ours_w+=ours_dw8;
        DeltaU=((int)(ours_u*ours_recip*65535.0f)-U)>>3;
        DeltaV=((int)(ours_v*ours_recip*65535.0f)-V)>>3;
    }
    for(int i=0;i<ours_tail;++i)
    {
        WORD *ours_light=ours_palette+((ours_shade>>16)<<8);
        pDest[i]=ours_light[ours_texels[g_dwTChunkLookupX[(U>>16)&ours_xmask]+ours_rows[(V>>16)&ours_ymask]]];
        U+=DeltaU; V+=DeltaV;
        ours_shade+=ours_dshade;
    }
}
