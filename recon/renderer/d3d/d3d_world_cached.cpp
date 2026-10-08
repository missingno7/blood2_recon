// Recovered ordinary-source proposal for Blood II 2.1 d3d.ren RVA 0xe680, mapped extent 5309 bytes.
// Provenance: OURS, BINARY_DECOMPILED. B2.0 is byte-identical at this RVA/extent.
// Queue/vertex names below are OURS; the field offsets, branches, and rendering operations are binary measured.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_View;
    DMatrix m_DeviceTimesProjection;
    uint8 m_Unknown19c[0x40];
    DMatrix m_FullTransform;
    float m_ProjXScale, m_ProjXOffset;
    float m_ProjYScale, m_ProjYOffset;
    float m_ProjZScale, m_ProjZOffset;
};
struct SPolyVertex
{
    DVector *m_pPosition;
    float m_U, m_V, m_LMU, m_LMV;
    uint8 m_ColorBGRA[4];
};
struct WorldPoly
{
    uint8 m_Unknown00[0x40];
    WORD m_nVertices;
    WORD m_nExtraVertices;
    SPolyVertex m_Vertices[1];
};
struct PolyQ
{
    WorldPoly *m_pPoly;            // +0x00
    uint32 m_FirstTLVertex;        // +0x04, index in g_pTLVertexBuffer
    uint32 m_nTLVertices;          // +0x08
    uint32 m_bRebuildFromPoly;     // +0x0c, zero selects the cached fast route
    uint32 m_ClipMask;             // +0x10, copied to g_ClipMask on rebuild route
    PolyQ *m_pNext;                // +0x14
};
struct TextureQ
{
    SharedTexture *m_pTexture;
    PolyQ *m_pPolies;
    TextureQ *m_pNext;
};
struct RTexture
{
    float m_UScale, m_VScale;
    LPDIRECT3DTEXTURE2 m_pD3DTexture;
    IDirectDrawSurface4 *m_pSurface;
    uint32 m_MemoryBytes;
    WORD m_FrameCode;
    void *m_pData;
    DLink m_Link;
    WORD m_Width, m_Height;
    SharedTexture *m_pSharedTexture;
    uint8 m_bFullbrite, m_Stage;
    WORD m_b8Bit;
    uint32 m_Flags;
    RTexture *m_pNext;
};
struct SharedTexture
{
    uint32 m_Unknown00;
    void *m_pEngineData;
    RTexture *m_pRenderData;
    uint8 m_Unknown0c[0x0c];
    TextureQ *m_pQueuedTexture;
};

typedef char CachedPolySourceVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char CachedPolySourceVertexOffset[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char CachedPolyQueueSize[(sizeof(PolyQ)==0x18)?1:-1];
typedef char CachedPolyTLVertexSize[(sizeof(TLVertex)==0x20)?1:-1];
typedef char CachedPolyViewProjectionOffset[(offsetof(ViewParams,m_DeviceTimesProjection)==0x15c)?1:-1];
typedef char CachedPolyViewFullTransformOffset[(offsetof(ViewParams,m_FullTransform)==0x1dc)?1:-1];
typedef char CachedPolyViewScreenOffset[(offsetof(ViewParams,m_ProjXScale)==0x21c)?1:-1];

extern PolyQ *g_LMQHead;                    // Existing symbol declaration; native value is TextureQ*.
extern TLVertex *g_pTLVertexBuffer;           // Existing logical global, B2 RVA 0x53058.
extern TLVertex *g_pClipVerts;                // B2 RVA 0x52558.
extern ViewParams g_ViewParams;               // B2 RVA 0x5255c.
extern uint32 g_ClipMask;                     // B2 RVA 0x52554.
extern float g_NearZ, g_FarZ;                 // B2 RVAs 0x525e4/0x525ec.
#ifndef D3D_SDK242
extern float g_TextureUVScale[2][2];          // B2 stage-0 scale at RVAs 0x53550/0x53554.
#else
extern float g_NormalTextureUScale,g_NormalTextureVScale;
#endif
extern int g_nClipTests;                      // B2 RVA 0x529f8.
extern IDirect3DDevice3 *g_pD3DDevice;        // B2 RVA 0x53238.
extern StructBank g_TextureQBank, g_ObjectQueueBank;
extern int g_NormalTextureStage;
extern int g_CV_LightmapsOnly;
extern int g_VertexQCount;                    // B2 RVA 0x53054.
extern uint32 g_UnknownRenderState52c6c;       // OURS label for the state selector read at 0xe2e0.
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern RTexture *d3d_BindWorldTexture(SharedTexture *, int);
struct QueuedObject;
extern void d3d_FreeObjectQueue(QueuedObject *);

static float r_CachedUScale()
{
#ifdef D3D_SDK242
    return g_NormalTextureUScale;
#else
    return g_TextureUVScale[0][0];
#endif
}
static float r_CachedVScale()
{
#ifdef D3D_SDK242
    return g_NormalTextureVScale;
#else
    return g_TextureUVScale[0][1];
#endif
}
static int r_CachedFullbrite(SharedTexture *shared,RTexture *bound)
{
#ifdef D3D_SDK242
    // SDK node +0x14 is WORD fullbrite; binder returns embedded texture +0x18.
    return *(WORD *)((uint8 *)shared->m_pRenderData+0x14)!=0;
#else
    return bound->m_bFullbrite!=0;
#endif
}

// Native plane order is near, left, top, right, bottom, far; mask bits 1,4,8,0x10,0x20,2.
enum CachedWorldClipPlane
{
    CACHED_NEAR, CACHED_LEFT, CACHED_TOP, CACHED_RIGHT, CACHED_BOTTOM, CACHED_FAR
};
static int r_CachedWorldInside(const TLVertex *pVertex, CachedWorldClipPlane plane)
{
    const DVector &v=pVertex->m_Vec;
    switch(plane)
    {
    case CACHED_NEAR:   return v.z >= g_NearZ;
    case CACHED_LEFT:   return v.x > -v.z;
    case CACHED_TOP:    return v.y < v.z;
    case CACHED_RIGHT:  return v.x < v.z;
    case CACHED_BOTTOM: return v.y > -v.z;
    default:            return v.z <= g_FarZ;
    }
}
static float r_CachedWorldIntersectionT(const DVector &a, const DVector &b,
                                         CachedWorldClipPlane plane)
{
    switch(plane)
    {
    case CACHED_NEAR:   return (g_NearZ-a.z)/(b.z-a.z);
    case CACHED_LEFT:   return -(a.x+a.z)/((b.x-a.x)+(b.z-a.z));
    case CACHED_TOP:    return -(a.y-a.z)/((b.y-a.y)-(b.z-a.z));
    case CACHED_RIGHT:  return -(a.x-a.z)/((b.x-a.x)-(b.z-a.z));
    case CACHED_BOTTOM: return -(a.y+a.z)/((b.y-a.y)+(b.z-a.z));
    default:            return (g_FarZ-a.z)/(b.z-a.z);
    }
}
static void r_CachedWorldIntersection(TLVertex *pOut, const TLVertex *pA,
    const TLVertex *pB, CachedWorldClipPlane plane)
{
    float t=r_CachedWorldIntersectionT(pA->m_Vec,pB->m_Vec,plane);
    uint8 *pDst=(uint8 *)pOut;
    const uint8 *pABytes=(const uint8 *)pA;
    const uint8 *pBBytes=(const uint8 *)pB;
    int i;
    pOut->m_Vec.x=pA->m_Vec.x+t*(pB->m_Vec.x-pA->m_Vec.x);
    pOut->m_Vec.y=pA->m_Vec.y+t*(pB->m_Vec.y-pA->m_Vec.y);
    pOut->m_Vec.z=pA->m_Vec.z+t*(pB->m_Vec.z-pA->m_Vec.z);
    switch(plane)
    {
    case CACHED_NEAR:   pOut->m_Vec.z=g_NearZ; break;
    case CACHED_LEFT:   pOut->m_Vec.x=-pOut->m_Vec.z; break;
    case CACHED_TOP:    pOut->m_Vec.y=pOut->m_Vec.z; break;
    case CACHED_RIGHT:  pOut->m_Vec.x=pOut->m_Vec.z; break;
    case CACHED_BOTTOM: pOut->m_Vec.y=-pOut->m_Vec.z; break;
    case CACHED_FAR:    pOut->m_Vec.z=g_FarZ; break;
    }
    // RHW and specular are intentionally left unwritten by this intersection path.
    for(i=0;i<4;++i)
        pDst[0x10+i]=(uint8)RoundFloatToInt((float)pABytes[0x10+i]+
            t*((int)pBBytes[0x10+i]-(int)pABytes[0x10+i]));
    pOut->tu=pA->tu+t*(pB->tu-pA->tu);
    pOut->tv=pA->tv+t*(pB->tv-pA->tv);
}
static int r_CachedWorldClipPlane(TLVertex **ppVertices, int *pnVertices,
                                  TLVertex **ppOutput, CachedWorldClipPlane plane)
{
    int inside[50];
    int n=*pnVertices, nInside=0, i;
    TLVertex *pVertices=*ppVertices;
    TLVertex *pFirstOutput=*ppOutput;
    ++g_nClipTests;
    for(i=0;i<n;++i)
    {
        inside[i]=r_CachedWorldInside(pVertices+i,plane);
        nInside+=inside[i];
    }
    if(nInside==0) return 0;
    if(nInside==n) return 1;
    for(i=0;i<n;++i)
    {
        int previous=(i==0)?n-1:i-1;
        const TLVertex *pPrevious=pVertices+previous;
        const TLVertex *pCurrent=pVertices+i;
        if(inside[previous]) *(*ppOutput)++=*pPrevious;
        if(inside[previous]!=inside[i])
            r_CachedWorldIntersection((*ppOutput)++,pPrevious,pCurrent,plane);
    }
    *ppVertices=pFirstOutput;
    *pnVertices=(int)(*ppOutput-pFirstOutput);
    // Native arena layout reserves a second N-record span after each mixed-plane result.
    *ppOutput+=*pnVertices;
    return 1;
}
static int r_ClipCachedWorldPoly(TLVertex **ppVertices, int *pnVertices,
                                 TLVertex **ppOutput, uint32 mask)
{
    if((mask&0x01) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_NEAR)) return 0;
    if((mask&0x04) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_LEFT)) return 0;
    if((mask&0x08) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_TOP)) return 0;
    if((mask&0x10) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_RIGHT)) return 0;
    if((mask&0x20) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_BOTTOM)) return 0;
    if((mask&0x02) && !r_CachedWorldClipPlane(ppVertices,pnVertices,ppOutput,CACHED_FAR)) return 0;
    return 1;
}
static void r_DrawCachedWorldPoly(TextureQ *pBatch, PolyQ *pItem)
{
    TLVertex local[80]; // Native no-op array-constructor count is 0x50.
    TLVertex *pVertices;
    SPolyVertex *pSource=0;
    int nSourceVertices=0, i;
    uint8 *pDiffuse;
    d3d_GetPolyVertices(pItem->m_pPoly,&pSource,&nSourceVertices);

    if(!pItem->m_bRebuildFromPoly)
    {
        // Fast route consumes the position/RHW/specular fields already in the TL cache.
        pVertices=g_pTLVertexBuffer+pItem->m_FirstTLVertex;
        for(i=0;i<(int)pItem->m_nTLVertices;++i)
        {
            pDiffuse=(uint8 *)&pVertices[i].color;
            pDiffuse[0]=pDiffuse[1]=pDiffuse[2]=pDiffuse[3]=0xff;
            pVertices[i].tu=pSource[i].m_U*r_CachedUScale();
            pVertices[i].tv=pSource[i].m_V*r_CachedVScale();
        }
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
            pVertices,(DWORD)pItem->m_nTLVertices,0x1c);
        return;
    }

    // Rebuild route reads WorldPoly source positions; it ignores source diffuse and forces white.
    for(i=0;i<nSourceVertices;++i)
    {
        local[i].m_Vec=*pSource[i].m_pPosition;
        local[i].color=0xffffffff;
        local[i].tu=pSource[i].m_U*r_CachedUScale();
        local[i].tv=pSource[i].m_V*r_CachedVScale();
    }
    pVertices=local;
    g_ClipMask=pItem->m_ClipMask;
    if(g_ClipMask)
    {
        for(i=0;i<nSourceVertices;++i)
            r_TransformFlatClipVertex(pVertices+i,&g_ViewParams);
        {
            TLVertex *pOutput=g_pClipVerts;
            if(!r_ClipCachedWorldPoly(&pVertices,&nSourceVertices,&pOutput,g_ClipMask))
                return;
        }
        for(i=0;i<nSourceVertices;++i)
            ProjectVertexToScreen(pVertices+i,&g_ViewParams);
    }
    else
    {
        DMatrix *pMatrix=&g_ViewParams.m_FullTransform;
        for(i=0;i<nSourceVertices;++i)
            pVertices[i].rhw=MatVMul_InPlace_H(pMatrix,&pVertices[i].m_Vec);
    }
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
        pVertices,(DWORD)nSourceVertices,0x1c);
}

// OURS role label for native 0xe680. The input register carries TextureQ*; its PolyQ nodes
// are returned to the private queue free chain after each successful/culled polygon.
void r_DrawCachedWorldTextureBatch(TextureQ *pBatch)
{
    PolyQ *pItem=pBatch->m_pPolies;
    while(pItem)
    {
        PolyQ *pNext=pItem->m_pNext;
        r_DrawCachedWorldPoly(pBatch,pItem);
        sb_Free(&g_ObjectQueueBank,pItem);
        pItem=pNext;
    }
}

// OURS role label for the measured 0xe2b0 caller/driver body (964 mapped bytes).
// The source name and the state-selector name are descriptive; values and order are native facts.
void r_DrawCachedWorldTextureBatches()
{
    DWORD oldAlphaBlend;
    TextureQ *pBatch=(TextureQ *)g_LMQHead;
    TextureQ *pDeferredFullbrite=0;
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x1b,&oldAlphaBlend);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b,1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13,g_UnknownRenderState52c6c?9:1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x14,3);

    while(pBatch)
    {
        TextureQ *pNextBatch=pBatch->m_pNext;
        if(g_CV_LightmapsOnly)
        {
            if(pBatch->m_pPolies)
                d3d_FreeObjectQueue((QueuedObject *)pBatch->m_pPolies);
        }
        else if(pBatch->m_pPolies)
        {
            RTexture *pTexture=d3d_BindWorldTexture(pBatch->m_pTexture,g_NormalTextureStage);
            if(!pTexture)
                d3d_FreeObjectQueue((QueuedObject *)pBatch->m_pPolies);
            else if(r_CachedFullbrite(pBatch->m_pTexture,pTexture))
            {
                pBatch->m_pNext=pDeferredFullbrite;
                pDeferredFullbrite=pBatch;
                pBatch=pNextBatch;
                continue;
            }
            else
                r_DrawCachedWorldTextureBatch(pBatch);
        }
        pBatch->m_pTexture->m_pQueuedTexture=0;
        sb_Free(&g_TextureQBank,pBatch);
        pBatch=pNextBatch;
    }

    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13,5);
    while(pDeferredFullbrite)
    {
        TextureQ *pNextBatch=pDeferredFullbrite->m_pNext;
        if(d3d_BindWorldTexture(pDeferredFullbrite->m_pTexture,g_NormalTextureStage))
            r_DrawCachedWorldTextureBatch(pDeferredFullbrite);
        else
            d3d_FreeObjectQueue((QueuedObject *)pDeferredFullbrite->m_pPolies);
        pDeferredFullbrite->m_pTexture->m_pQueuedTexture=0;
        sb_Free(&g_TextureQBank,pDeferredFullbrite);
        pDeferredFullbrite=pNextBatch;
    }
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b,oldAlphaBlend);
    g_VertexQCount=0;
    g_LMQHead=0;
}

