// Recovered ordinary-source proposal for Blood II 2.1 d3d.ren RVA 0xe680, mapped extent 5309 bytes.
// Provenance: OURS, BINARY_DECOMPILED. B2.0 is byte-identical at this RVA/extent.
// Queue/vertex names below are OURS; the field offsets, branches, and rendering operations are binary measured.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#ifdef D3D_SDK242
// SDK 0x4d150..17f holds the plane template constants and the batch reciprocal.
#define D3D_CLIPPER_SDK_TEMPLATES
#endif
#include "d3d_clipper.h"	// shared clippers and the d3d_ClipPolygon dispatcher, inlined into 0xe680
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct SPolyVertex
{
    DVector *m_pPosition;
    float m_U, m_V, m_LMU, m_LMV;
    uint8 m_ColorBGRA[4];
};
struct CachedSurface
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture;     // +0x48
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    CachedSurface *m_pSurface;     // +0x10
    uint8 m_Unknown14[0x2c];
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
typedef char CachedPolyViewScreenOffset[(offsetof(ViewParams,m_fProjXScale)==0x21c)?1:-1];

extern TLVertex *g_pTLVertexBuffer;           // Existing logical global, B2 RVA 0x53058.
extern TLVertex *g_pClipVerts;                // B2 RVA 0x52558.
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
extern RTexture *g_pBoundTextures[2];
extern int g_CV_LightmapsOnly;
extern int g_VertexQCount;                    // B2 RVA 0x53054.
extern uint32 g_UnknownRenderState52c6c;       // OURS label for the state selector read at 0xe2e0.
#ifdef D3D_SDK242
// SDK 0xf5e0 inlines vertex selection, view transform and projection.
// Same helper bodies as d3d_world_gouraud.cpp. Names are OURS.
#include "d3d_worldpoly_verts.h"
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_mView;
    DVector *pSrc = &pVert->m_Vec;
    float x, y, z;

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
    pSrc->x = x;
    pSrc->y = y;
    pSrc->z = z;
}
inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}
#else
extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#endif
extern int d3d_BindWorldTexture(SharedTexture *, int);
struct QueuedObject;
extern void d3d_FreeObjectQueue(QueuedObject *);

// The stage-0 texture scale the cached UVs use (B2 g_TextureUVScale[0]; SDK the normal-stage pair).
#ifdef D3D_SDK242
#define CACHED_USCALE g_NormalTextureUScale
#define CACHED_VSCALE g_NormalTextureVScale
#else
#define CACHED_USCALE g_TextureUVScale[0][0]
#define CACHED_VSCALE g_TextureUVScale[0][1]
#endif
static int r_CachedFullbrite(SharedTexture *shared,RTexture *bound)
{
#ifdef D3D_SDK242
    // SDK: the bound texture's +0x18 points back to its node; node +0x14 is the WORD fullbrite flag.
    return *(WORD *)((uint8 *)bound->m_pData+0x14);
#else
    return ((RTexture *)bound->m_pData)->m_bFullbrite;
#endif
}

// The world-poly transform/clip/project helper of the dual-pass unit (d3d_world_lightmap_dualpass.cpp), inlined here.
// Shogo Mac r_FullSetupPoly3 (0x15bb74) branches from 0x15bc00 to the common
// success return at 0x15bc9c. Clipping failure skips it at 0x15bc50.
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            ++pVert;
        }
    }
    else
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_TransformFlatClipVertex(pVert, pParams);
            ++pVert;
        }

        if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
            return 0;

        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            ProjectVertexToScreen(pVert, pParams);
            ++pVert;
        }
    }
    return 1;
}

#ifndef D3D_SDK242
// OURS name: the scaled UV pair of a rebuilt vertex. Native stores both through one load of the (address-taken)
// vertex cursor, tu then tv, which a store sequence written in the caller does not give (it reloads the cursor).
inline void r_SetCachedVertexUV(TLVertex *pVert, float u, float v)
{
    pVert->tu=u;
    pVert->tv=v;
}
#endif

// OURS role label for native 0xe680: a static register entry (TextureQ* in EAX from 0xe2b0). Its PolyQ nodes
// are returned to the private queue free chain after each drawn or culled polygon.
static void r_DrawCachedWorldTextureBatch(TextureQ *pBatch)
{
    TLVertex local[80]; // Native no-op array-constructor count is 0x50.
    PolyQ *pItem, *pNext;
    for(pItem=pBatch->m_pPolies;pItem;pItem=pNext)
    {
        // Shogo Mac r_DrawOverlayPolyList (0x15c26c) processes the polygon here.
        pNext=pItem->m_pNext;
        SPolyVertex *pSource;
        int nSourceVertices, i;
#ifndef D3D_SDK242
        float u, v;
#endif
        TLVertex *pVertices, *pTLVertices, *pCur;

        d3d_GetPolyVertices(pItem->m_pPoly,&pSource,&nSourceVertices);
        if(pItem->m_bRebuildFromPoly)
        {
            // Counted with i-- (native copies the count edx -> eax -> ecx; for(;i;--i) loads it straight into the counter).
            for(pVertices=local,i=nSourceVertices;i--;)
            {
                pVertices->m_Vec.x=pSource->m_pPosition->x;
                pVertices->m_Vec.y=pSource->m_pPosition->y;
                pVertices->m_Vec.z=pSource->m_pPosition->z;
#ifdef D3D_SDK242
                // Shogo Mac r_DrawOverlayPolyList 0x15c354, SDK +0x128..+0x145.
                pVertices->SetTCoordsRaw(pSource->m_U*CACHED_USCALE, pSource->m_V*CACHED_VSCALE);
#else
                v=CACHED_VSCALE*pSource->m_V;
                u=pSource->m_U*CACHED_USCALE;
                r_SetCachedVertexUV(pVertices,u,v);
#endif
                pVertices->color=0xffffffff;
                ++pVertices;
                ++pSource;
            }
            pVertices=local;
            g_ClipMask=pItem->m_ClipMask;
            if(TransformClipProject(&pVertices,&nSourceVertices,&g_ViewParams,0))
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                    pVertices,(DWORD)nSourceVertices,0x1c);
        }
        else
        {
            pTLVertices=g_pTLVertexBuffer+pItem->m_FirstTLVertex;
            pCur=pTLVertices;
            i=pItem->m_nTLVertices;
            while(i--)
            {
#ifdef D3D_SDK242
                // Shogo Mac r_DrawOverlayPolyList 0x15c49c, SDK +0x89..+0xa9.
                pCur->SetTCoords(pSource->m_U*CACHED_USCALE, pSource->m_V*CACHED_VSCALE);
#else
                u=pSource->m_U*CACHED_USCALE;
                v=CACHED_VSCALE*pSource->m_V;
                pCur->tu=u;
                pCur->tv=v;
#endif
                pCur->color=0xffffffff;
                ++pCur;
                ++pSource;
            }
            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,(DWORD)0x1c4,
                pTLVertices,(DWORD)pItem->m_nTLVertices,0x1c);
        }
        sb_Free(&g_ObjectQueueBank,pItem);
    }
}

// OURS role label for the measured 0xe2b0 caller/driver body (964 mapped bytes).
// The source name and the state-selector name are descriptive; values and order are native facts.
#ifndef D3D_SDK242
// B2 0xe2b0 expands the whole stage bind inline (the same steps as d3d_BindWorldTexture 0xae40 and its out-of-line
// core 0x8f60): find the RTexture for the stage, load it on a miss, then make it current.
extern RTexture *d3d_LoadTexture(SharedTexture *, uint32, uint32);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
inline RTexture *r_FindStageTexture(RTexture *pList, int stage)
{
    RTexture *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(uint8)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture *pTexture)
{
    g_pBoundTextures[pTexture->m_Stage]=pTexture;
    if(pTexture->m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pTexture->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pTexture->m_Link);
        g_pStruct->m_Unknown40[0]+=pTexture->m_MemoryBytes;
        pTexture->m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(pTexture->m_Stage,pTexture->m_pD3DTexture);
    float uScale=pTexture->m_UScale, vScale=pTexture->m_VScale;
    float *pUVScale=g_TextureUVScale[pTexture->m_Stage];
    pUVScale[0]=uScale;
    pUVScale[1]=vScale;
    ++g_nTextureChanges;
}
inline int r_BindCachedTexture(SharedTexture *pShared, int stage)
{
    RTexture *pTexture, *pHead=pShared->m_pRenderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_pBoundTextures[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=pShared->m_pRenderData;
        if(pTexture)
        {
            RTexture *pNew=d3d_LoadTexture(pShared,stage,1);
            if(!pNew)
                return 0;
            pNew->m_pNext=pTexture->m_pNext;
            pTexture->m_pNext=pNew;
            pTexture=pNew;
        }
        else
        {
            pTexture=d3d_LoadTexture(pShared,stage,0);
            if(!pTexture)
                return 0;
        }
    }
    r_SetCurrentTexture(pTexture);
    return 1;
}
#else
// SDK 24.2a 0xf2c0 expands the SDK form of the bind inline (one RTextureNode per SharedTexture).
struct RTextureNode;
extern RTextureNode *d3d_LoadTexture(SharedTexture *);
extern WORD g_CurFrameCode;
extern DLink g_Textures;
extern int g_nTextureChanges;
extern int g_LightmapTextureStage;
extern float g_LightmapUVScale[2];
struct CachedTextureNode
{
    DLink m_Link;                  // +0x00
    WORD m_Width, m_Height;        // +0x0c
    SharedTexture *m_pShared;      // +0x10
    WORD m_bFullbrite, m_b8Bit;    // +0x14
    RTexture m_Tex;                // +0x18
};
// The normal-stage form: per path the node is reread (after a load without the bound test) and the stage read; the
// texture is reached through its node; the UV scale goes to the normal-stage pair (no lightmap-stage branch).
inline int r_BindNormalTexture(SharedTexture *pShared)
{
    CachedTextureNode *pNode;
    RTexture *pTexture;
    int stage;
    if(pShared->m_pRenderData)
    {
        pNode=(CachedTextureNode *)pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
        if(pTexture==g_pBoundTextures[stage])
            return 1;
    }
    else
    {
        if(!d3d_LoadTexture(pShared))
            return 0;
        pNode=(CachedTextureNode *)pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
    }
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Tex.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Tex.m_MemoryBytes;
        pNode->m_Tex.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Tex.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Tex.m_UScale;
    g_NormalTextureVScale=pNode->m_Tex.m_VScale;
    ++g_nTextureChanges;
    return 1;
}
#define r_BindCachedTexture(pShared, stage)	r_BindNormalTexture(pShared)
#endif

void r_DrawCachedWorldTextureBatches()
{
    DWORD oldAlphaBlend;
    TextureQ *pBatch;
    TextureQ *pDeferredFullbrite;
    g_pD3DDevice->GetRenderState((D3DRENDERSTATETYPE)0x1b,&oldAlphaBlend);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b,1);
    if(g_UnknownRenderState52c6c)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13,9);
    else
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x13,1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x14,3);

    pDeferredFullbrite=0;
    pBatch=g_LMQHead;

    while(pBatch)
    {
        TextureQ *pNextBatch=pBatch->m_pNext;
        if(g_CV_LightmapsOnly)
            d3d_FreeObjectQueue((QueuedObject *)pBatch->m_pPolies);
        else if(pBatch->m_pPolies)
        {
            int textureBound=r_BindCachedTexture(pBatch->m_pPolies->m_pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
            if(!textureBound)
                d3d_FreeObjectQueue((QueuedObject *)pBatch->m_pPolies);
            else if(r_CachedFullbrite(pBatch->m_pTexture,
                g_pBoundTextures[g_NormalTextureStage]))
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
    // The deferred fullbright batches are walked with the batch cursor (native copies the list into it).
    pBatch=pDeferredFullbrite;
    while(pBatch)
    {
        TextureQ *pNextBatch=pBatch->m_pNext;
        if(!r_BindCachedTexture(pBatch->m_pPolies->m_pPoly->m_pSurface->m_pTexture,g_NormalTextureStage))
            d3d_FreeObjectQueue((QueuedObject *)pBatch->m_pPolies);
        else
            r_DrawCachedWorldTextureBatch(pBatch);
        pBatch->m_pTexture->m_pQueuedTexture=0;
        sb_Free(&g_TextureQBank,pBatch);
        pBatch=pNextBatch;
    }
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1b,oldAlphaBlend);
    g_LMQHead=0;
    g_VertexQCount=0;
}


// B2 0xfb40, the last function of this unit: r_EndDrawWorld (d3d_draw.cpp) calls it for the
// dual-pass lightmap mode; the cached-world batches drain the shared LM queue.
void r_DrawLMPolies()
{
    if(g_LMQHead)
        r_DrawCachedWorldTextureBatches();
}
