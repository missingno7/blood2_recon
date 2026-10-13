// OURS: binary-guided reconstruction of the LT1 dual-pass lightmap unit (Blood II 2.1 d3d.ren 0xc650..0xe2a9; the
// raw body is identical in Blood II 2.0; SDK 24.2a 0xe110..0xf2b2). It draws a world polygon's lightmap pass
// immediately and queues the same 32-byte TLVertex records for the later base-texture pass. Names are ours.
//
// Unit shape (binary-measured; ICL 3.0 -O1 -Qip):
//  - r_QueueTexturePoly (c650) and TransformClipProject (c840) are external-linkage inline functions: the body
//    expands them at their last call site and calls their out-of-line copies (stack entries) at the others. An
//    inline function's out-of-line copy only inlines calls in loops or tiny callees, so c650 calls sb_Allocate
//    (0x8ec0) and c840 calls the d3d_ClipPolygon copy (0x9290) while inlining the per-vertex transform/projection.
//  - the vertex helpers are static inline functions refused by the spent inline budget of the body: out-of-line
//    copies with -Qip register entries (c740, c780, ca40, cae0), compiled at their definitions.
//  - the clipper header follows TransformClipProject: the discarded clipper copies leave the ten unreferenced .data1
//    packets 0x1005713c..0x10057160 between c840's and ca40's (1 | 1,0 | 1,0 | 1,0 | 1,0 | 1, header order), and
//    the discarded ProjectVertexToScreen copy leaves 0x1005717c after the body's packets.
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
    uint8 m_Unknown00[0x11c];
    DMatrix m_TransformMatrix;  // +11c, the camera transform the clip path applies
    uint8 m_Unknown15c[0x80];
    DMatrix m_FullMatrix;       // +1dc, the combined transform/projection of the no-clip path
    float m_fProjXScale, m_fProjXOffset, m_fProjYScale, m_fProjYOffset, m_fProjZScale, m_fProjZOffset; // +21c..+230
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
    uint8 m_Unknown00[0x24];
    DVector m_LightmapP;        // +24, lightmap U axis
    DVector m_LightmapQ;        // +30, lightmap V axis
    uint8 m_Unknown3c[0xc];
    SharedTexture *m_pTexture;  // +48
    void *m_pPlane;             // +4c
    uint32 m_Flags;             // +50
};
struct WorldPoly
{
    uint8 m_Unknown00[0x10];
    Surface *m_pSurface;          // +10
    uint8 m_Unknown14[4];
    void *m_pLightLinks;          // +18, non-null selects dynamic LM rebuild
    uint8 m_Unknown1c[4];
    DVector m_LightmapOrigin;     // +20
    void *m_pCachedPage;          // +2c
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
    TextureQ *m_pQueues[2];     // +18, one queue head per queue slot
};

typedef char TLVertexSizeMustBe32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char SPolyVertexSizeMustBe24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char WorldPolyVerticesAt44[(offsetof(WorldPoly,m_Vertices)==0x44)?1:-1];
typedef char ViewParamsProjAt21c[(offsetof(ViewParams,m_fProjXScale)==0x21c)?1:-1];

extern ViewParams g_ViewParams;
extern uint32 g_ClipMask;
extern int g_nWorldPoliesDrawn;
extern FramePackedColor g_FrameLightColorPacked;
extern LPDIRECT3DDEVICE3 g_pD3DDevice;
extern TLVertex *g_pTLVertexBuffer;
extern int g_nTLVertexBuffer, g_VertexQCount;
extern StructBank g_TextureQBank, g_ObjectQueueBank;
extern PolyQ *g_LMQHead;             // d3d_draw.cpp; the native head is a TextureQ list, used through this alias
#ifdef D3D_SDK242
extern float g_LightmapUVScale[2];
#define LIGHTMAP_UV_SCALE(iStage, i)	g_LightmapUVScale[i]	// OURS: the SDK keeps one lightmap scale pair
#else
extern float g_TextureUVScale[2][2];
#define LIGHTMAP_UV_SCALE(iStage, i)	g_TextureUVScale[iStage][i]
#endif

extern void d3d_GetPolyVertices(WorldPoly *, SPolyVertex **, int *);
extern int d3d_SetTLVertexBufferSize(int);
extern int d3d_BindLightmap(LMPoly *);
extern int r_BindCachedLightmap(WorldPoly *pPoly);
extern void r_QueueFlatPoly(WorldPoly *);

// The camera transform and the screen projection of a clipped vertex. Inline here (c840 expands both); the kept
// out-of-line copies are d3d.ren 0x3b010 and 0xaaf0 (project_screen.cpp), which these bodies reproduce.
inline void r_TransformFlatClipVertex(TLVertex *pVert, ViewParams *pParams)
{
    DMatrix *pMat = &pParams->m_TransformMatrix;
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

inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);

// c650: put the poly on its texture's queue for the given queue slot (a new TextureQ goes on *ppHead). The native
// layout keeps the TextureQ allocation in line, as an early skip produces (a plain if-block is laid out of line).
inline PolyQ *r_QueueTexturePoly(WorldPoly *pPoly, TextureQ **ppHead, int iQueue)
{
    SharedTexture *pTexture = pPoly->m_pSurface->m_pTexture;
    TextureQ *pTextureQ = pTexture->m_pQueues[iQueue];
    PolyQ *pPolyQ;

    if(pTextureQ)
        goto HaveQueue;

    pTextureQ = (TextureQ *)sb_Allocate(&g_TextureQBank);
    pTextureQ->m_pTexture = pTexture;
    pTexture->m_pQueues[iQueue] = pTextureQ;
    pTextureQ->m_pPolys = 0;
    pTextureQ->m_pNext = *ppHead;
    *ppHead = pTextureQ;

HaveQueue:
    pPolyQ = (PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    pPolyQ->m_pNext = pTextureQ->m_pPolys;
    pTextureQ->m_pPolys = pPolyQ;
    pPolyQ->m_pPoly = pPoly;
    return pPolyQ;
}

// c740: the lightmap pass vertices (position, frame light colour, lightmap UVs). RHW and specular are not written.
static inline void CopyLightmapVertices(TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    while(nVertices > 0)
    {
        float u, v;

        --nVertices;
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_FrameLightColorPacked;
        u = pSource->m_LMU;
        v = pSource->m_LMV;
        pOut->tu = u;
        pOut->tv = v;
        ++pSource;
        ++pOut;
    }
}

// c780: position and frame light colour with the dynamic lightmap UVs (the surface's lightmap axes from the poly's
// lightmap origin, 1/20 texel scale and half-texel offset, the stage-0 UV scale).
static inline void BuildDynamicLightmapVertices(WorldPoly *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    while(nVertices > 0)
    {
        DVector *pPoint;
        Surface *pSurface;
        float dx, dy, dz, u, v, uScale, vScale;

        --nVertices;
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_FrameLightColorPacked;
        pPoint = pSource->m_pPoint;
        pSurface = pPoly->m_pSurface;
        uScale = LIGHTMAP_UV_SCALE(0, 0);
        vScale = LIGHTMAP_UV_SCALE(0, 1);
        dx = pPoint->x - pPoly->m_LightmapOrigin.x;
        dy = pPoint->y - pPoly->m_LightmapOrigin.y;
        dz = pPoint->z - pPoly->m_LightmapOrigin.z;
        u = dx*pSurface->m_LightmapP.x + dy*pSurface->m_LightmapP.y + dz*pSurface->m_LightmapP.z;
        v = dx*pSurface->m_LightmapQ.x + dy*pSurface->m_LightmapQ.y + dz*pSurface->m_LightmapQ.z;
        pOut->tu = (u*0.05f + 0.5f) * uScale;
        pOut->tv = (v*0.05f + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

// c840 (out-of-line copy): camera-transform, clip and project the polygon, or put it through the full matrix when
// no clip planes are set. OURS: every caller passes 0 as the fourth argument and the copy does not read it.
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullMatrix, &pVert->m_Vec);
            ++pVert;
        }
        return 1;
    }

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
    return 1;
}

#include "d3d_clipper.h"	// OURS: shared frustum clippers and d3d_ClipPolygon dispatcher (see the header)

// ca40 / cae0: the dynamic lightmap UVs of placed vertices. Both callers pass stage 0, which -Qip propagates into
// the bodies (absolute g_TextureUVScale[0] operands). Native has two identical copies with their own constant
// packets (ca40 for the clipped path, cae0 for the vertex-buffer path), so these are two helpers (names ours).
static inline void SetDynamicLightmapUVs(WorldPoly *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices, int iStage)
{
    while(nVertices > 0)
    {
        DVector *pPoint;
        Surface *pSurface;
        float dx, dy, dz, u, v, uScale, vScale;

        --nVertices;
        pPoint = pSource->m_pPoint;
        pSurface = pPoly->m_pSurface;
        uScale = LIGHTMAP_UV_SCALE(iStage, 0);
        vScale = LIGHTMAP_UV_SCALE(iStage, 1);
        dx = pPoint->x - pPoly->m_LightmapOrigin.x;
        dy = pPoint->y - pPoly->m_LightmapOrigin.y;
        dz = pPoint->z - pPoly->m_LightmapOrigin.z;
        u = dx*pSurface->m_LightmapP.x + dy*pSurface->m_LightmapP.y + dz*pSurface->m_LightmapP.z;
        v = dx*pSurface->m_LightmapQ.x + dy*pSurface->m_LightmapQ.y + dz*pSurface->m_LightmapQ.z;
        pOut->tu = (u*0.05f + 0.5f) * uScale;
        pOut->tv = (v*0.05f + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

static inline void SetVertexBufferLightmapUVs(WorldPoly *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices, int iStage)
{
    while(nVertices > 0)
    {
        DVector *pPoint;
        Surface *pSurface;
        float dx, dy, dz, u, v, uScale, vScale;

        --nVertices;
        pPoint = pSource->m_pPoint;
        pSurface = pPoly->m_pSurface;
        uScale = LIGHTMAP_UV_SCALE(iStage, 0);
        vScale = LIGHTMAP_UV_SCALE(iStage, 1);
        dx = pPoint->x - pPoly->m_LightmapOrigin.x;
        dy = pPoint->y - pPoly->m_LightmapOrigin.y;
        dz = pPoint->z - pPoly->m_LightmapOrigin.z;
        u = dx*pSurface->m_LightmapP.x + dy*pSurface->m_LightmapP.y + dz*pSurface->m_LightmapP.z;
        v = dx*pSurface->m_LightmapQ.x + dy*pSurface->m_LightmapQ.y + dz*pSurface->m_LightmapQ.z;
        pOut->tu = (u*0.05f + 0.5f) * uScale;
        pOut->tv = (v*0.05f + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

// Copies count dwords. OURS name; a strongly supported reconstruction of an inline-asm helper, not proven source:
// the vertex-queue copies of this unit (d3d.ren 0xe22d) and of the panning sky (0xaac0) are the only `repne movsd`
// (f2 a5) in d3d.ren (ICL's own block copies are `rep movsd`, f3 a5, 97 sites), with the operands staged in stack
// temporaries as for an __asm block; SDK 24.2a has the same pair. The model unit's `repne stosd` fill is the same
// kind of helper (d3d_model_core.cpp).
inline void ours_CopyDwords(void *pDest, void *pSrc, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov esi, pSrc
        repne movsd
    }
}

void r_DrawLMDualPass(WorldPoly *pPoly)
{
    TLVertex localVertices[80];
    SPolyVertex *pSource;
    int nSource;
    int nVertices;
    TLVertex *pVertices;
    PolyQ *pQueue;

    d3d_GetPolyVertices(pPoly, &pSource, &nSource);
    nVertices = nSource;

    if(g_ClipMask)
    {
        pVertices = localVertices;
        CopyLightmapVertices(localVertices, pSource, nVertices);
        if(TransformClipProject(&pVertices, &nVertices, &g_ViewParams, 0))
        {
            if(pPoly->m_pLightLinks)
            {
                if(d3d_BindLightmap((LMPoly *)pPoly))
                {
                    if(pVertices == localVertices)
                    {
                        SetDynamicLightmapUVs(pPoly, pVertices, pSource, nVertices, 0);
                    }
                    else
                    {
                        // Clipping moved the vertices: rebuild them with the dynamic lightmap UVs and clip again.
                        nVertices = nSource;
                        pVertices = localVertices;
                        BuildDynamicLightmapVertices(pPoly, localVertices, pSource, nVertices);
                        if(!TransformClipProject(&pVertices, &nVertices, &g_ViewParams, 0))
                            return;
                    }
                }
                else if(!r_BindCachedLightmap(pPoly))
                {
                    r_QueueFlatPoly(pPoly);
                    return;
                }
            }
            else if(!r_BindCachedLightmap(pPoly))
            {
                r_QueueFlatPoly(pPoly);
                return;
            }

            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, 0x1c4, pVertices, nVertices, 0x1c);

            pQueue = r_QueueTexturePoly(pPoly, (TextureQ **)&g_LMQHead, 0);
            pQueue->m_VertexOffset = g_VertexQCount;
            pQueue->m_VertexCount = nVertices;
            if(pVertices != localVertices)
                pQueue->m_bWasClipped = 1;
            else
                pQueue->m_bWasClipped = 0;
            pQueue->m_ClipMask = g_ClipMask;

            // The vertex queue test compares unsigned (jbe); the original operand types are unknown.
            if((uint32)(g_VertexQCount + nVertices) > (uint32)g_nTLVertexBuffer)
            {
                if(!d3d_SetTLVertexBufferSize(g_nTLVertexBuffer + nVertices + 1500))
                    return;
            }

            ours_CopyDwords(&g_pTLVertexBuffer[g_VertexQCount], pVertices, nVertices * (sizeof(TLVertex)/4));
            g_VertexQCount += nVertices;
            g_nWorldPoliesDrawn += 1;
        }
    }
    else
    {
        if((uint32)(g_VertexQCount + nVertices) > (uint32)g_nTLVertexBuffer)
        {
            if(!d3d_SetTLVertexBufferSize(g_nTLVertexBuffer + nVertices + 1500))
                return;
        }

        pVertices = &g_pTLVertexBuffer[g_VertexQCount];
        CopyLightmapVertices(pVertices, pSource, nVertices);

        if(pPoly->m_pLightLinks)
        {
            if(d3d_BindLightmap((LMPoly *)pPoly))
            {
                SetVertexBufferLightmapUVs(pPoly, pVertices, pSource, nVertices, 0);
            }
            else if(!r_BindCachedLightmap(pPoly))
            {
                r_QueueFlatPoly(pPoly);
                return;
            }
        }
        else if(!r_BindCachedLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return;
        }

        // The vertices are in the vertex queue already; a failed clip leaves them as they are (the result is not
        // tested here).
        TransformClipProject(&pVertices, &nVertices, &g_ViewParams, 0);
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, 0x1c4, pVertices, nVertices, 0x1c);

        pQueue = r_QueueTexturePoly(pPoly, (TextureQ **)&g_LMQHead, 0);
        pQueue->m_VertexOffset = g_VertexQCount;
        pQueue->m_VertexCount = nVertices;
        pQueue->m_bWasClipped = 0;
        pQueue->m_ClipMask = g_ClipMask;

        ++g_nWorldPoliesDrawn;
        g_VertexQCount += nVertices;
    }
}
