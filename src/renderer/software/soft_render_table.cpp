// Shogo Mac soft_draw.cpp contains the scanline renderer.
// Blood II soft.ren 0x13620..0x141ff.
#include "soft_scanline.h"
#include "soft_raster.h"
#include "3d_ops.h"
#include "r_object_queues.h"
#define ASSERT(exp)
#include "struct_bank.h"

extern uint32 g_dwScreenWidthFixed;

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

// Untouched depth starts at the largest unsigned value.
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
inline void CSLRenderer::WriteZBuffer(int start,int count,int depthStep,uint32 depth)
{
    uint32 *pZ=depthLine+start;
    int groups=count>>2;
    count-=groups<<2;
    while(groups)
    {
        --groups;
        *pZ++=depth; depth+=depthStep;
        *pZ++=depth; depth+=depthStep;
        *pZ++=depth; depth+=depthStep;
        *pZ++=depth; depth+=depthStep;
    }
    while(count)
    {
        --count;
        *pZ++=depth;
        depth+=depthStep;
    }
}

// 2.1 0x13b20. The plane equations use screen X, while interpolation
// between the two edges starts at the offset from the left edge.
void CSLRenderer::RasterScanline(int start,int end,int y,_SLPolygon *poly)
{
    if(((end-start)>>16)<=0) return;
    static _SLPolygon::TextureRef *pTexInfo;
    static uint32 dwMipmap;
    static SoftMip *pMipData;
    pTexInfo=&poly->texInfo;
    dwMipmap=pTexInfo->m_MipLevel;
    pMipData=&pTexInfo->m_pTexture->m_Mips[dwMipmap];
    uint8 *texels=pMipData->m_pData;
    uint32 uMask=pMipData->m_Width-1;
    uint32 vMask=pMipData->m_Height-1;
    uint32 *tileRows=g_dwTChunkLookupY[g_nShiftTable[pMipData->m_Width * 4]];
    int x=start>>16;
    WORD *pDest=screenLine+x;
    uint32 *pixelPair=(uint32 *)pDest;
    WORD *ramps=pTexInfo->m_pTexture->m_pPalette->m_Ramps[0];
    _SLEdgeLink *Left=poly->edges[0], *Right=poly->edges[1];
    int xOffset=(start-Left->x)>>16;
    float xPrestep=(float)xOffset;
    int count=(end>>16)-x+1;
    float invSpanWidth=1.0f/(((Right->x>>16)-(Left->x>>16))+1.0f);
    if(invSpanWidth>1.0f) return;

    int oneOverZ,oneOverZStep;
    float uOverZ,vOverZ,uOverZStep8,vOverZStep8;
    if(poly->textured)
    {
        // ELF 0x29171 loads the per-pixel slopes before the group steps.
        float uOverZStep=poly->dUOverZdx;
        float vOverZStep=poly->dVOverZdx;
        uOverZStep8=poly->dUOverZdx8;
        vOverZStep8=poly->dVOverZdx8;
        oneOverZStep=poly->fixedDOneOverZdx;
        oneOverZ=Left->oneOverZ+x*oneOverZStep;
        uOverZ=Left->u+x*uOverZStep;
        vOverZ=Left->v+x*vOverZStep;
    }
    else
    {
        float uOverZStep=invSpanWidth*(Right->u-Left->u);
        float vOverZStep=invSpanWidth*(Right->v-Left->v);
        uOverZStep8=8.0f*uOverZStep;
        vOverZStep8=8.0f*vOverZStep;
        oneOverZStep=(int)(invSpanWidth*(Right->oneOverZ-Left->oneOverZ));
        oneOverZ=Left->oneOverZ+xOffset*oneOverZStep;
        uOverZ=Left->u+xPrestep*uOverZStep;
        vOverZ=Left->v+xPrestep*vOverZStep;
    }

    int shadeStep=(int)(invSpanWidth*(Right->shade-Left->shade));
    int shade=Left->shade+xOffset*shadeStep;
    float reciprocal=268435456.0f/oneOverZ;
    int oneOverZStep8=oneOverZStep<<3;
    int U=(int)(uOverZ*reciprocal*65535.0f);
    int V=(int)(vOverZ*reciprocal*65535.0f);
    uOverZ+=uOverZStep8;
    vOverZ+=vOverZStep8;
    oneOverZ+=oneOverZStep8;
    int zStep=(int)(invSpanWidth*(Right->depth-Left->depth));
    uint32 depth=Left->depth+xOffset*zStep;
    reciprocal=268435456.0f/oneOverZ;
    if(poly->textured)
        WriteZBuffer(x,count,zStep,depth);
    else
        ClearZBuffer(x,count);

    int shadeStep2=shadeStep<<1;
    int groups=count>>3;
    int tailCount=count&7;
    oneOverZ+=oneOverZStep8;
    int DeltaU=((int)(uOverZ*reciprocal*65535.0f)-U)>>3;
    int DeltaV=((int)(vOverZ*reciprocal*65535.0f)-V)>>3;
    // The pair cursor writes whole groups. pDest handles the tail.
    pDest+=groups<<3;
    while(groups)
    {
        reciprocal=268435456.0f/oneOverZ;
        WORD *ramp=ramps+((shade>>16)<<8);
        --groups;
        for(int i=0;i<4;++i)
        {
            // Mac 0xe638..0xe6fc. The low pixel uses the previous ramp.
            shade+=shadeStep2;
            uint32 texX=(U>>16)&uMask, texY=(V>>16)&vMask;
            U+=DeltaU; V+=DeltaV;
            int rampIndex=shade>>16;
            uint32 firstPixel=ramp[texels[g_dwTChunkLookupX[texX]+tileRows[texY]]];
            ramp=ramps+(rampIndex<<8);
            texX=(U>>16)&uMask; texY=(V>>16)&vMask;
            U+=DeltaU; V+=DeltaV;
            uint32 secondPixel=ramp[texels[g_dwTChunkLookupX[texX]+tileRows[texY]]];
            pixelPair[i]=firstPixel|(secondPixel<<16);
        }
        pixelPair+=4;
        uOverZ+=uOverZStep8;
        vOverZ+=vOverZStep8;
        oneOverZ+=oneOverZStep8;
        DeltaU=((int)(uOverZ*reciprocal*65535.0f)-U)>>3;
        DeltaV=((int)(vOverZ*reciprocal*65535.0f)-V)>>3;
    }
    for(int i=0;i<tailCount;++i)
    {
        WORD *ramp=ramps+((shade>>16)<<8);
        pDest[i]=ramp[texels[g_dwTChunkLookupX[(U>>16)&uMask]+tileRows[(V>>16)&vMask]]];
        U+=DeltaU; V+=DeltaV;
        shade+=shadeStep;
    }
}
