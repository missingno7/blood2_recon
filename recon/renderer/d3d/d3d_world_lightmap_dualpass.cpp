// OURS: ordinary binary-guided proposal for d3d.ren 2.1 RVA 0x0cb80
// (5,930 bytes; identical raw body in Blood II 2.0). It draws the world
// polygon's lightmap pass immediately and queues the same 32-byte TLVertex
// records for the later base-texture pass. This is the dual-pass path, distinct
// from the 36-byte single-pass lightmap vertex pipeline.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct SharedTexture;
struct RTexture;
struct LMPoly;

struct ViewParams
{
    uint8 m_Unknown00[0x1dc];
    DMatrix m_FullMatrix; // +1dc, c840's no-clip combined path
    float m_ScreenXScale, m_ScreenXOffset; // +21c,+220
    float m_ScreenYScale, m_ScreenYOffset; // +224,+228
};
struct FramePackedColor { uint8 b, g, r, a; };
struct SPolyVertex
{
    DVector *m_pPoint; // +0
    float m_U, m_V;    // +4,+8
    float m_LMU, m_LMV;// +0c,+10
    uint8 m_Color[4];  // +14
};
struct TextureQ;
struct Surface
{
    uint8 m_Unknown00[0x48];
    SharedTexture *m_pTexture; // +48
    void *m_pPlane;             // +4c
    uint32 m_Flags;             // +50
};
struct CachedLightmapPage
{
    uint32 m_Unknown00[2];
    uint32 m_MemoryBytes; // +08
    uint32 m_FrameCode;   // +0c
    uint32 m_Unknown10;
    LPDIRECT3DTEXTURE2 m_pTexture; // +14
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    Surface *m_pSurface;          // +10
    uint8 m_Unknown14[4];
    void *m_pLightLinks;          // +18, non-null selects dynamic LM rebuild
    uint8 m_Unknown1c[4];
    DVector m_LightmapOrigin;     // +20
    CachedLightmapPage *m_pCachedPage; // +2c
    uint8 m_Unknown30[0x10];
    WORD m_nVertices;             // +40
    WORD m_nExtraVertices;        // +42
    SPolyVertex m_Vertices[1];    // +44
};
struct PolyQ
{
    WorldPoly *m_pPoly;           // +00
    uint32 m_VertexOffset;        // +04
    uint32 m_VertexCount;         // +08
    uint32 m_bWasClipped;         // +0c
    uint32 m_ClipMask;            // +10
    PolyQ *m_pNext;               // +14
};
struct TextureQ
{
    SharedTexture *m_pTexture;
    PolyQ *m_pPolys;
    TextureQ *m_pNext;
};
struct SharedTexture
{
    uint8 m_Unknown00[0x18];
    TextureQ *m_pQueue;
};

typedef char TLVertexSizeMustBe32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char SPolyVertexSizeMustBe24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char WorldPolyVerticesAt44[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];

extern ViewParams g_ViewParams;
extern uint32 g_ClipMask;
extern float g_NearZ, g_FarZ;
extern int g_nClipTests;
extern int g_nWorldPoliesDrawn;
extern FramePackedColor g_FrameLightColorPacked;
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern RenderStruct *g_pStruct;
extern TLVertex *g_pTLVertexBuffer;
extern TLVertex *g_pClipVerts;
extern int g_nTLVertexBuffer, g_VertexQCount;
extern int g_LightmapTextureStage;
extern WORD g_CurFrameCode;
extern RTexture *g_pBoundTextures[2];
extern StructBank g_TextureQBank, g_ObjectQueueBank;
extern PolyQ *g_LMQHead; // Native head is TextureQ*, stored through this existing alias.
#ifdef D3D_SDK242
extern float g_LightmapUVScale[2];
#else
extern float g_TextureUVScale[2][2];
#endif

extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern int d3d_SetTLVertexBufferSize(int);
extern int d3d_BindLightmap(LMPoly *);
// Same measured c6c0 algorithm as canonical d3d_worldpoly_singlepass.cpp.
// Kept local here because that TU's helper has internal linkage; zero new byte credit.
static int d3d_BindCachedLightmap(WorldPoly *pPoly)
{
    CachedLightmapPage *pPage=pPoly->m_pCachedPage;
    unsigned stage=(unsigned)g_LightmapTextureStage;
    if(!pPage) return 0;
    if((RTexture *)pPage==g_pBoundTextures[stage]) return 1;
    if(pPage->m_FrameCode!=(uint32)g_CurFrameCode)
    {
        g_pStruct->m_Unknown40[1]+=pPage->m_MemoryBytes;
        pPage->m_FrameCode=(uint32)g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pPage->m_pTexture);
    g_pBoundTextures[stage]=(RTexture *)pPage;
    return 1;
}
extern void r_QueueFlatPoly(WorldPoly *);
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
extern int d3d_ClipPolygon(uint32, TLVertex **, int *);
#ifdef D3D_SDK242
extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);
#endif

static float LightmapScaleU()
{
#ifdef D3D_SDK242
    return g_LightmapUVScale[0];
#else
    return g_TextureUVScale[0][0];
#endif
}
static float LightmapScaleV()
{
#ifdef D3D_SDK242
    return g_LightmapUVScale[1];
#else
    return g_TextureUVScale[0][1];
#endif
}

// c740: source is 24 bytes, destination is 32 bytes. RHW and specular are not
// assigned here, matching the native helper's field writes.
static void CopyWorldLightmapVertices(SPolyVertex *pSource, TLVertex *pOut, int nVertices)
{
    int i;
    const uint32 diffuse = *(uint32 *)&g_FrameLightColorPacked;
    for(i=0; i<nVertices; ++i)
    {
        pOut[i].m_Vec = *pSource[i].m_pPoint;
        pOut[i].color = diffuse;
        pOut[i].tu = pSource[i].m_LMU;
        pOut[i].tv = pSource[i].m_LMV;
    }
}

// c780/cA40/cAE0: dynamic page UVs use Surface's lightmap vectors and the
// poly's lightmap origin, with the dual-pass stage-0 scale. These are OURS
// descriptive names; the formula and accessed offsets are binary-measured.
static void UpdateDynamicLightmapUVs(WorldPoly *pPoly, SPolyVertex *pSource,
                                     TLVertex *pOut, int nVertices)
{
    Surface *pSurface = pPoly->m_pSurface;
    const float uScale = LightmapScaleU();
    const float vScale = LightmapScaleV();
    int i;
    for(i=0; i<nVertices; ++i)
    {
        const DVector &point = *pSource[i].m_pPoint;
        float u = (point.x-pPoly->m_LightmapOrigin.x)*((DVector *)((uint8 *)pSurface+0x24))[0].x;
        float v = (point.x-pPoly->m_LightmapOrigin.x)*((DVector *)((uint8 *)pSurface+0x24))[1].x;
        u += (point.y-pPoly->m_LightmapOrigin.y)*((DVector *)((uint8 *)pSurface+0x24))[0].y;
        u += (point.z-pPoly->m_LightmapOrigin.z)*((DVector *)((uint8 *)pSurface+0x24))[0].z;
        v += (point.y-pPoly->m_LightmapOrigin.y)*((DVector *)((uint8 *)pSurface+0x24))[1].y;
        v += (point.z-pPoly->m_LightmapOrigin.z)*((DVector *)((uint8 *)pSurface+0x24))[1].z;
        pOut[i].tu = (u*0.05f + 0.5f)*uScale;
        pOut[i].tv = (v*0.05f + 0.5f)*vScale;
    }
}

static void BuildDynamicLightmapVertices(WorldPoly *pPoly, SPolyVertex *pSource,
                                         TLVertex *pOut, int nVertices)
{
    int i;
    const uint32 diffuse = *(uint32 *)&g_FrameLightColorPacked;
    for(i=0; i<nVertices; ++i)
    {
        pOut[i].m_Vec = *pSource[i].m_pPoint;
        pOut[i].color = diffuse;
    }
    UpdateDynamicLightmapUVs(pPoly,pSource,pOut,nVertices);
}

static int ClipWorldVertices(TLVertex **ppVertices, int *pnVertices)
{
#ifdef D3D_SDK242
    TLVertex *pVertices = *ppVertices;
    TLVertex *pOut = g_pClipVerts;
    int nVertices = *pnVertices;
    TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop;
    TLVertex *pUnusedRight, *pUnusedBottom, *pUnusedFar;
    if((g_ClipMask&1) && !ClipNear((TLVertex *)&pUnusedNear,pVertices,nVertices,pOut)) return 0;
    if((g_ClipMask&4) && !ClipLeft((TLVertex *)&pUnusedLeft,pVertices,nVertices,pOut)) return 0;
    if((g_ClipMask&8) && !ClipTop((TLVertex *)&pUnusedTop,pVertices,nVertices,pOut)) return 0;
    if((g_ClipMask&0x10) && !ClipRight((TLVertex *)&pUnusedRight,pVertices,nVertices,pOut)) return 0;
    if((g_ClipMask&0x20) && !ClipBottom((TLVertex *)&pUnusedBottom,pVertices,nVertices,pOut)) return 0;
    if((g_ClipMask&2) && !ClipFar((TLVertex *)&pUnusedFar,pVertices,nVertices,pOut)) return 0;
    *ppVertices = pVertices;
    *pnVertices = nVertices;
    return 1;
#else
    return d3d_ClipPolygon(g_ClipMask,ppVertices,pnVertices);
#endif
}

static int TransformClipProject(TLVertex **ppVertices, int *pnVertices)
{
    TLVertex *pVertices = *ppVertices;
    int i;
    if(!g_ClipMask)
    {
        DMatrix *pMatrix = &g_ViewParams.m_FullMatrix;
        for(i=0; i<*pnVertices; ++i)
        {
            DVector source = pVertices[i].m_Vec;
            float w = pMatrix->m[3][0]*source.x + pMatrix->m[3][1]*source.y +
                      pMatrix->m[3][2]*source.z + pMatrix->m[3][3];
            float rhw = 1.0f/w;
            pVertices[i].m_Vec.x = (pMatrix->m[0][0]*source.x + pMatrix->m[0][1]*source.y +
                                    pMatrix->m[0][2]*source.z + pMatrix->m[0][3])*rhw;
            pVertices[i].m_Vec.y = (pMatrix->m[1][0]*source.x + pMatrix->m[1][1]*source.y +
                                    pMatrix->m[1][2]*source.z + pMatrix->m[1][3])*rhw;
            pVertices[i].m_Vec.z = (pMatrix->m[2][0]*source.x + pMatrix->m[2][1]*source.y +
                                    pMatrix->m[2][2]*source.z + pMatrix->m[2][3])*rhw;
            pVertices[i].rhw = rhw;
        }
        return 1;
    }
    for(i=0; i<*pnVertices; ++i)
        r_TransformFlatClipVertex(pVertices+i,&g_ViewParams);
    if(!ClipWorldVertices(ppVertices,pnVertices))
        return 0;
    pVertices = *ppVertices;
    for(i=0; i<*pnVertices; ++i)
        ProjectVertexToScreen(pVertices+i,&g_ViewParams);
    return 1;
}

// OURS label for c650. Native API is (poly, queueHead**, textureQueueSlot).
// SharedTexture stores a TextureQ pointer at +0x18 + 4*slot; the target cb80
// caller passes slot zero and &g_LMQHead.
static PolyQ *ours_QueueTextureSlotPoly(WorldPoly *pPoly, TextureQ **ppHead, int slot)
{
    SharedTexture *pTexture = pPoly->m_pSurface->m_pTexture;
    TextureQ **ppTextureQ = (TextureQ **)((uint8 *)pTexture+0x18+slot*4);
    TextureQ *pTextureQ = *ppTextureQ;
    PolyQ *pPolyQ;
    if(!pTextureQ)
    {
        pTextureQ = (TextureQ *)sb_Allocate(&g_TextureQBank);
        pTextureQ->m_pTexture = pTexture;
        pTextureQ->m_pPolys = 0;
        pTextureQ->m_pNext = *ppHead;
        *ppHead = pTextureQ;
        *ppTextureQ = pTextureQ;
    }
    pPolyQ = (PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    pPolyQ->m_pPoly = pPoly;
    pPolyQ->m_pNext = pTextureQ->m_pPolys;
    pTextureQ->m_pPolys = pPolyQ;
    return pPolyQ;
}

static int ReserveWorldVertices(int nVertices)
{
    if(g_VertexQCount+nVertices <= g_nTLVertexBuffer)
        return 1;
    return d3d_SetTLVertexBufferSize(g_nTLVertexBuffer+nVertices+0x5dc);
}

// Binary-guided body for 0xcb80. The large clip blocks in the target select
// bits in this order; the existing d3d_ClipPolygon/clippers carry those plane
// equations and the arena cursor behavior in canonical source.
void r_DrawLMDualPass(WorldPoly *pPoly)
{
    SPolyVertex *pSource = 0;
    int nSource = 0;
    TLVertex localVertices[80];
    TLVertex *pVertices;
    int nVertices;

    d3d_GetPolyVertices(pPoly,&pSource,&nSource);
    nVertices = nSource;
    if(!g_ClipMask && !ReserveWorldVertices(nVertices))
        return;

    pVertices = g_ClipMask ? localVertices : g_pTLVertexBuffer+g_VertexQCount;
    CopyWorldLightmapVertices(pSource,pVertices,nSource);

    if(g_ClipMask)
    {
        TLVertex *pOriginal = pVertices;
        if(!TransformClipProject(&pVertices,&nVertices))
            return;
        if(pPoly->m_pLightLinks)
        {
            if(d3d_BindLightmap((LMPoly *)pPoly))
            {
                if(pVertices != pOriginal)
                {
                    pVertices = localVertices;
                    nVertices = nSource;
                    BuildDynamicLightmapVertices(pPoly,pSource,pVertices,nSource);
                    if(!TransformClipProject(&pVertices,&nVertices))
                        return;
                }
                else
                    UpdateDynamicLightmapUVs(pPoly,pSource,pVertices,nVertices);
            }
            else if(!d3d_BindCachedLightmap(pPoly))
            {
                r_QueueFlatPoly(pPoly);
                return;
            }
        }
        else if(!d3d_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return;
        }
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0x1c4,pVertices,nVertices,0x1c);
        {
            PolyQ *pQueue = ours_QueueTextureSlotPoly(pPoly,(TextureQ **)&g_LMQHead,0);
            pQueue->m_VertexOffset = (uint32)g_VertexQCount;
            pQueue->m_VertexCount = (uint32)nVertices;
            pQueue->m_bWasClipped = (uint32)(pVertices!=localVertices);
            pQueue->m_ClipMask = g_ClipMask;
        }
        if(!ReserveWorldVertices(nVertices))
            return;
        memcpy(g_pTLVertexBuffer+g_VertexQCount,pVertices,nVertices*sizeof(TLVertex));
        g_VertexQCount += nVertices;
        ++g_nWorldPoliesDrawn;
        return;
    }

    if(pPoly->m_pLightLinks)
    {
        if(d3d_BindLightmap((LMPoly *)pPoly))
        {
            UpdateDynamicLightmapUVs(pPoly,pSource,pVertices,nSource);
        }
        else if(!d3d_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return;
        }
    }
    else if(!d3d_BindCachedLightmap(pPoly))
    {
        r_QueueFlatPoly(pPoly);
        return;
    }

    if(!TransformClipProject(&pVertices,&nVertices))
        return;
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,0x1c4,pVertices,nVertices,0x1c);
    {
        PolyQ *pQueue = ours_QueueTextureSlotPoly(pPoly,(TextureQ **)&g_LMQHead,0);
        pQueue->m_VertexOffset = (uint32)g_VertexQCount;
        pQueue->m_VertexCount = (uint32)nVertices;
        pQueue->m_bWasClipped = 0;
        pQueue->m_ClipMask = 0;
    }
    g_VertexQCount += nVertices;
    ++g_nWorldPoliesDrawn;
}
