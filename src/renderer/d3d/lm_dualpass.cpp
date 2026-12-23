// Dual-pass lightmapping, first pass (d3d.ren 2.1 0xc650..0xe2a9; identical in 2.0; SDK 24.2a 0xe110..0xf2b2).
// r_DrawLMDualPass draws a polygon's lightmap (the page, or the dynamically lit texture; lit polygons that were clipped
// are rebuilt and clipped again), copies the 32-byte vertices to the vertex queue and queues the polygon by texture for
// the overlay pass. Shogo Mac names these steps; its function is r_ReallyDrawLMDualPass.
// Unit layout (ICL 3.0 -O1 -Qip): r_SortIntoTextureLists (c650) and r_FullSetupPoly3 (c840) are inline functions with
// out-of-line copies; the vertex helpers c740, c780, ca40 and cae0 are static inline with register entries. The source
// order of helpers and d3d_clipper.h must stay: the order of constants in the image depends on it.
// Shogo Mac build: lm_dualpass.cpp (by code order).
#include "r_slots.h"
#include "r_console_vars.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"
#include "r_shared_texture.h"
#include "r_frame.h"
#include "r_world_geometry.h"
#include "d3d_polygon_queue.h"
#include "d3d_clip_state.h"
#include "r_world.h"
#include "r_common.h"
#include "d3d_vertex_buffer.h"
#include "r_object_queues.h"
#include "d3d_texture_types.h"
#include "d3d_texture.h"


typedef char TLVertexSizeMustBe32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char SPolyVertexSizeMustBe24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char WorldPolyVerticesAt44[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char ViewParamsProjAt21c[(offsetof(ViewParams_t,m_fProjXScale)==0x21c)?1:-1];

typedef char CachedPolyQueueSize[(sizeof(PolyQ_t)==0x18)?1:-1];
typedef char CachedPolyViewProjectionOffset[(offsetof(ViewParams_t,m_DeviceTimesProjection)==0x15c)?1:-1];
typedef char CachedPolyViewFullTransformOffset[(offsetof(ViewParams_t,m_FullTransform)==0x1dc)?1:-1];

#ifdef D3D_SDK242
#define LIGHTMAP_UV_SCALE(iStage, i)	g_LightmapUVScale[i]	// OURS: the SDK keeps one lightmap scale pair
#else
#define LIGHTMAP_UV_SCALE(iStage, i)	g_TMul[iStage][i]
#endif

#ifdef D3D_SDK242
// SDK 0xe340+0xd expands the vertex selection from d3d_worldpoly_verts.h.
// Shogo Mac r_ReallyDrawLMDualPass calls r_GetPolyVertices at 0x15b148.
#include "d3d_worldpoly_verts.h"
#else
#include "d3d_poly_vertices.h"
#endif

// The camera transform and the screen projection of a clipped vertex. Inline here (c840 expands both); the kept
// out-of-line copies are d3d.ren 0x3b010 and 0xaaf0, which these bodies reproduce.
inline void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
{
    DMatrix *pMat = &pParams->m_mView;
    DVector *pSrc = &pVert->m_Vec;
    float x, y;
#ifndef D3D_SDK242
    float z;
#endif

    x = pMat->m[0][0]*pSrc->x + pMat->m[0][1]*pSrc->y + pMat->m[0][2]*pSrc->z + pMat->m[0][3];
    y = pMat->m[1][0]*pSrc->x + pMat->m[1][1]*pSrc->y + pMat->m[1][2]*pSrc->z + pMat->m[1][3];
    // Shogo Mac r_TransformPoint at 0x15c04c..54 stores Z before X and Y.
#ifdef D3D_SDK242
    pSrc->z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
#else
    z = pMat->m[2][0]*pSrc->x + pMat->m[2][1]*pSrc->y + pMat->m[2][2]*pSrc->z + pMat->m[2][3];
#endif
    pSrc->x = x;
    pSrc->y = y;
#ifndef D3D_SDK242
    pSrc->z = z;
#endif
}

#include "lt1_project_vertex.h"

#ifdef D3D_SDK242
template<class T>
inline int d3d_ClipPolygon(uint32 flags, T **ppVerts, int *pnVerts);
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#endif

// c650: put the poly on its texture's queue for the given queue slot (a new TextureQ_t goes on *ppHead). The native
// layout keeps the TextureQ_t allocation in line, as an early skip produces (a plain if-block is laid out of line).
inline PolyQ_t *r_SortIntoTextureLists(WorldPoly_t *pPoly, TextureQ_t **ppHead, int iQueue)
{
    SharedTexture *pTexture = pPoly->m_pSurface->m_pTexture;
    TextureQ_t *pTextureQ = pTexture->m_pQueues[iQueue];
    PolyQ_t *pPolyQ;

    if(pTextureQ)
        goto HaveQueue;

    pTextureQ = (TextureQ_t *)sb_Allocate(&g_TextureQBank);
    pTextureQ->m_pTexture = pTexture;
    pTexture->m_pQueues[iQueue] = pTextureQ;
    pTextureQ->m_pPolies = 0;
    pTextureQ->m_pNext = *ppHead;
    *ppHead = pTextureQ;

HaveQueue:
    pPolyQ = (PolyQ_t *)sb_Allocate(&g_PolyQBank);
    pPolyQ->m_pNext = pTextureQ->m_pPolies;
    pTextureQ->m_pPolies = pPolyQ;
    pPolyQ->m_pPoly = pPoly;
    return pPolyQ;
}

// B2 0xc6c0. The SDK expands the cached page bind in both fallback paths.
// SetTexture at +0x169, +0x1e6, +0x80b and +0x888.
inline int r_SetLightmap(WorldPoly_t *pPoly)
{
    LMPage_t *pPage = pPoly->m_pLightmapPage;

    if(!pPage)
        return 0;
    if((RTexture_t *)pPage == g_CurTex[g_LightmapTextureStage])
        return 1;

    if(pPage->m_FrameCode != g_CurFrameCode)
    {
        g_pStruct->m_SceneMemory[1] += pPage->m_MemoryUse;
        pPage->m_FrameCode = g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(g_LightmapTextureStage, pPage->m_pTexture);
    g_CurTex[g_LightmapTextureStage] = (RTexture_t *)pPage;
    return 1;
}

#ifdef D3D_SDK242
// c740: the lightmap pass vertices (position, frame light colour, lightmap UVs). RHW and specular are not written.
static inline void r_SetupLMVertices(TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    while(nVertices > 0)
    {
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
        pOut->SetTCoordsRaw(pSource->m_LMU, pSource->m_LMV);
        ++pSource;
        ++pOut;
        --nVertices;
    }
}

// c780: position and frame light colour with the dynamic lightmap UVs (the surface's lightmap axes from the poly's
// lightmap origin, 1/20 texel scale and half-texel offset, the stage-0 UV scale).
static inline void r_SetupLitLMVertices(WorldPoly_t *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    DVector delta;
    while(nVertices > 0)
    {
        --nVertices;
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
        VEC_SUB(delta,*pSource->m_pPoint,pPoly->m_LightmapOrigin);
        pOut->SetTCoordsRaw(
            (VEC_DOT(delta,pPoly->m_pSurface->m_LightmapP)*(1.0f/LM_TEXEL_SIZE) + 0.5f) * g_LightmapUVScale[1],
            (VEC_DOT(delta,pPoly->m_pSurface->m_LightmapQ)*(1.0f/LM_TEXEL_SIZE) + 0.5f) * g_LightmapUVScale[0]);
        ++pSource;
        ++pOut;
    }
}

#else
// c740: the lightmap pass vertices (position, frame light colour, lightmap UVs). RHW and specular are not written.
static inline void r_SetupLMVertices(TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    while(nVertices > 0)
    {
        float u, v;

        --nVertices;
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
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
static inline void r_SetupLitLMVertices(WorldPoly_t *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices)
{
    while(nVertices > 0)
    {
        DVector *pPoint;
        Surface *pSurface;
        float dx, dy, dz, u, v, uScale, vScale;

        --nVertices;
        VEC_COPY(pOut->m_Vec, *pSource->m_pPoint);
        pOut->color = *(uint32 *)&g_GlobalLightScaleColor;
        pPoint = pSource->m_pPoint;
        pSurface = pPoly->m_pSurface;
        uScale = LIGHTMAP_UV_SCALE(0, 0);
        vScale = LIGHTMAP_UV_SCALE(0, 1);
        dx = pPoint->x - pPoly->m_LightmapOrigin.x;
        dy = pPoint->y - pPoly->m_LightmapOrigin.y;
        dz = pPoint->z - pPoly->m_LightmapOrigin.z;
        u = dx*pSurface->m_LightmapP.x + dy*pSurface->m_LightmapP.y + dz*pSurface->m_LightmapP.z;
        v = dx*pSurface->m_LightmapQ.x + dy*pSurface->m_LightmapQ.y + dz*pSurface->m_LightmapQ.z;
        pOut->tu = (u*(1.0f/LM_TEXEL_SIZE) + 0.5f) * uScale;
        pOut->tv = (v*(1.0f/LM_TEXEL_SIZE) + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

// c840 (out-of-line copy): camera-transform, clip and project the polygon, or put it through the full matrix when
// no clip planes are set. OURS: every caller passes 0 as the fourth argument and the copy does not read it.
#endif
#ifdef D3D_SDK242
// Mac 0x15bbd8 and 0x15bc88 call the translate policy on both paths.
// The two paths share the success return at 0x15bc9c. SDK 0xe110 is the
// retained copy called from 0xe340+0x797. Names and packaging are OURS.
struct TCoord_Translate
{
    template<class V> static void HandleTCoords(V *v) { v->TranslateTCoords(); }
};
struct TCoord_NoTranslate
{
    template<class V> static void HandleTCoords(V *) {}
};
inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, int unused)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            TCoord_Translate::HandleTCoords(pVert);
            ++pVert;
        }
    }
    else
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            r_TransformPoint(pVert, pParams);
            ++pVert;
        }

        if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
            return 0;

        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            ProjectVertexToScreen(pVert, pParams);
            TCoord_Translate::HandleTCoords(pVert);
            ++pVert;
        }
    }
    return 1;
}

#else
inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, int unused)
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
        return 1;
    }

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformPoint(pVert, pParams);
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

#endif
#ifdef D3D_SDK242
#define D3D_CLIPPER_SDK_TEMPLATES
#endif
#include "d3d_clipper.h"

// ca40 / cae0: the dynamic lightmap UVs of placed vertices. Both callers pass stage 0, which -Qip propagates into
// the bodies (absolute g_TMul[0] operands). Native has two identical copies with their own constant
// packets (ca40 for the clipped path, cae0 for the vertex-buffer path), so these are two helpers (names ours).
#ifdef D3D_SDK242
// Shogo Mac 0x15b1d0 and 0x15b43c use Translate and NoTranslate respectively.
// SDK +0x226/+0x22c load the U then V scales from 0x49544 and 0x49540.
template<class TC>
inline void r_SetupLitLMTCoords(WorldPoly_t *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices, TC *pTranslate)
{
    DVector delta;
    while(nVertices > 0)
    {
        --nVertices;
        VEC_SUB(delta,*pSource->m_pPoint,pPoly->m_LightmapOrigin);
        pOut->SetTCoordsRaw(
            (VEC_DOT(delta,pPoly->m_pSurface->m_LightmapP)*(1.0f/LM_TEXEL_SIZE) + 0.5f) * g_LightmapUVScale[1],
            (VEC_DOT(delta,pPoly->m_pSurface->m_LightmapQ)*(1.0f/LM_TEXEL_SIZE) + 0.5f) * g_LightmapUVScale[0]);
        TC::HandleTCoords(pOut);
        ++pSource;
        ++pOut;
    }
}

#else
static inline void SetDynamicLightmapUVs(WorldPoly_t *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices, int iStage)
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
        pOut->tu = (u*(1.0f/LM_TEXEL_SIZE) + 0.5f) * uScale;
        pOut->tv = (v*(1.0f/LM_TEXEL_SIZE) + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

static inline void SetVertexBufferLightmapUVs(WorldPoly_t *pPoly, TLVertex *pOut, SPolyVertex *pSource, int nVertices, int iStage)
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
        pOut->tu = (u*(1.0f/LM_TEXEL_SIZE) + 0.5f) * uScale;
        pOut->tv = (v*(1.0f/LM_TEXEL_SIZE) + 0.5f) * vScale;
        ++pSource;
        ++pOut;
    }
}

#endif
// Copies count dwords (Shogo Mac DWordCopy). Written as asm because the image has `repne movsd` (f2 a5) here and in the
// panning sky (0xaac0), with the operands staged as for an __asm block, while ICL's own block copies are `rep movsd`.
// Strongly supported, not proven source.
inline void DWordCopy(void *pDest, void *pSrc, uint32 count)
{
    __asm
    {
        mov ecx, count
        mov edi, pDest
        mov esi, pSrc
        repne movsd
    }
}

void r_DrawLMDualPass(WorldPoly_t *pPoly)
{
    TLVertex localVertices[80];
    SPolyVertex *pSource;
    int nSource;
    int nVertices;
    TLVertex *pVertices;
    PolyQ_t *pQueue;

    r_GetPolyVertices(pPoly, &pSource, &nSource);
    nVertices = nSource;

    if(g_ClipMask)
    {
        // Mac 0x15b168 and 0x15b1e8 reload the current pointer for both copies.
        pVertices = localVertices;
#ifdef D3D_SDK242
        r_SetupLMVertices(pVertices, pSource, nVertices);
#else
        r_SetupLMVertices(localVertices, pSource, nVertices);
#endif
        if(r_FullSetupPoly3(&pVertices, &nVertices, &g_ViewParams, 0))
        {
            if(pPoly->m_pLightLinks)
            {
                if(r_SetupLitLightmap(pPoly))
                {
                    if(pVertices == localVertices)
                    {
#ifdef D3D_SDK242
                        r_SetupLitLMTCoords(pPoly, pVertices, pSource, nVertices, (TCoord_Translate *)0);
#else
                        SetDynamicLightmapUVs(pPoly, pVertices, pSource, nVertices, 0);
#endif
                    }
                    else
                    {
                        // Clipping moved the vertices: rebuild them with the dynamic lightmap UVs and clip again.
                        nVertices = nSource;
                        pVertices = localVertices;
#ifdef D3D_SDK242
                        r_SetupLitLMVertices(pPoly, pVertices, pSource, nVertices);
#else
                        r_SetupLitLMVertices(pPoly, localVertices, pSource, nVertices);
#endif
                        if(!r_FullSetupPoly3(&pVertices, &nVertices, &g_ViewParams, 0))
                            return;
                    }
                }
                else if(!r_SetLightmap(pPoly))
                {
                    r_QueueFlatPoly(pPoly);
                    return;
                }
            }
            else if(!r_SetLightmap(pPoly))
            {
                r_QueueFlatPoly(pPoly);
                return;
            }

            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVertices, nVertices, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);

            pQueue = r_SortIntoTextureLists(pPoly, &g_LMQHead, 0);
            pQueue->m_FirstTLVertex = g_VertexQCount;
            pQueue->m_nTLVertices = nVertices;
            if(pVertices != localVertices)
                pQueue->m_bRebuildFromPoly = 1;
            else
                pQueue->m_bRebuildFromPoly = 0;
            pQueue->m_ClipMask = g_ClipMask;

            // The vertex queue test compares unsigned (jbe); the original operand types are unknown.
            if((uint32)(g_VertexQCount + nVertices) > (uint32)g_VertexQSize)
            {
                if(!r_SizeVertexQ(g_VertexQSize + nVertices + 1500))
                    return;
            }

            DWordCopy(&g_VertexQ[g_VertexQCount], pVertices, nVertices * (sizeof(TLVertex)/4));
            g_VertexQCount += nVertices;
            g_nWorldPoliesDrawn += 1;
        }
    }
    else
    {
        if((uint32)(g_VertexQCount + nVertices) > (uint32)g_VertexQSize)
        {
            if(!r_SizeVertexQ(g_VertexQSize + nVertices + 1500))
                return;
        }

        pVertices = &g_VertexQ[g_VertexQCount];
        r_SetupLMVertices(pVertices, pSource, nVertices);

        if(pPoly->m_pLightLinks)
        {
            if(r_SetupLitLightmap(pPoly))
            {
#ifdef D3D_SDK242
                r_SetupLitLMTCoords(pPoly, pVertices, pSource, nVertices, (TCoord_NoTranslate *)0);
#else
                SetVertexBufferLightmapUVs(pPoly, pVertices, pSource, nVertices, 0);
#endif
            }
            else if(!r_SetLightmap(pPoly))
            {
                r_QueueFlatPoly(pPoly);
                return;
            }
        }
        else if(!r_SetLightmap(pPoly))
        {
            r_QueueFlatPoly(pPoly);
            return;
        }

        // The vertices are in the vertex queue already; a failed clip leaves them as they are (the result is not
        // tested here).
        r_FullSetupPoly3(&pVertices, &nVertices, &g_ViewParams, 0);
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVertices, nVertices, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);

        pQueue = r_SortIntoTextureLists(pPoly, &g_LMQHead, 0);
        pQueue->m_FirstTLVertex = g_VertexQCount;
        pQueue->m_nTLVertices = nVertices;
        pQueue->m_bRebuildFromPoly = 0;
        pQueue->m_ClipMask = g_ClipMask;

        ++g_nWorldPoliesDrawn;
        g_VertexQCount += nVertices;
    }
}

// Base-texture ("overlay") pass of dual-pass lightmapping. r_DrawLMDualPass has drawn each polygon's lightmap and
// queued it by texture (g_LMQHead). r_DrawOverlayPolies multiplies the textures over it: fullbright textures are put
// aside and drawn last with a source-alpha blend. r_DrawOverlayPolyList (0xe680) draws one texture's polygons, from the
// cached vertex queue, or rebuilt from the polygon and clipped again when clipping had changed the vertices.
// d3d.ren 2.1 0xe2b0, 0xe680, 0xfb40; 2.0 is byte-identical. Shogo Mac build: lm_dualpass.cpp (by code order).
// Queue and vertex member names are ours.
// The stage-0 texture scale the cached UVs use (B2 g_TMul[0]; SDK the normal-stage pair).
#ifdef D3D_SDK242
#define CACHED_USCALE g_NormalTextureUScale
#define CACHED_VSCALE g_NormalTextureVScale
#else
#define CACHED_USCALE g_TMul[0][0]
#define CACHED_VSCALE g_TMul[0][1]
#endif
static int r_CachedFullbrite(SharedTexture *shared,RTexture_t *bound)
{
#ifdef D3D_SDK242
    // SDK: the bound texture's m_pData points back to its node.
    return ((RTextureNode *)bound->m_pData)->m_bFullbrite;
#else
    return ((RTexture_t *)bound->m_pData)->m_bFullbrite;
#endif
}

// Shogo Mac r_FullSetupPoly3 (0x15bb74) branches from 0x15bc00 to the common
// success return at 0x15bc9c. Clipping failure skips it at 0x15bc50.
inline int r_FullSetupPoly2(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams)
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
            r_TransformPoint(pVert, pParams);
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

// B2 0xe680: a static register entry (TextureQ_t* in EAX from 0xe2b0). Its PolyQ_t nodes
// are returned to the private queue free chain after each drawn or culled polygon.
static void r_DrawOverlayPolyList(TextureQ_t *pBatch)
{
    TLVertex local[80]; // Native no-op array-constructor count is 0x50.
    PolyQ_t *pItem, *pNext;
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

        r_GetPolyVertices(pItem->m_pPoly,&pSource,&nSourceVertices);
        if(pItem->m_bRebuildFromPoly)
        {
            // Counted with i-- (native copies the count edx -> eax -> ecx; for(;i;--i) loads it straight into the counter).
            for(pVertices=local,i=nSourceVertices;i--;)
            {
                pVertices->m_Vec.x=pSource->m_pPoint->x;
                pVertices->m_Vec.y=pSource->m_pPoint->y;
                pVertices->m_Vec.z=pSource->m_pPoint->z;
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
            if(r_FullSetupPoly2(&pVertices,&nSourceVertices,&g_ViewParams))
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
                    pVertices,(DWORD)nSourceVertices,D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
        }
        else
        {
            pTLVertices=g_VertexQ+pItem->m_FirstTLVertex;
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
            g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
                pTLVertices,(DWORD)pItem->m_nTLVertices,D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
        }
        sb_Free(&g_PolyQBank,pItem);
    }
}

// OURS role label for the measured 0xe2b0 caller/driver body (964 mapped bytes).
// The source name and the state-selector name are descriptive; values and order are native facts.
#ifndef D3D_SDK242
// B2 0xe2b0 expands the whole stage bind inline (the same steps as d3d_BindWorldTexture 0xae40 and its out-of-line
// core 0x8f60): find the RTexture_t for the stage, load it on a miss, then make it current.
inline RTexture_t *r_FindStageTexture(RTexture_t *pList, int stage)
{
    RTexture_t *pCur;
    for(pCur=pList;pCur;pCur=pCur->m_pNext)
        if(pCur->m_Stage==(uint8)stage)
            return pCur;
    return 0;
}
inline void r_SetCurrentTexture(RTexture_t *pTexture)
{
    g_CurTex[pTexture->m_Stage]=pTexture;
    if(pTexture->m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pTexture->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pTexture->m_Link);
        g_pStruct->m_SceneMemory[0]+=pTexture->m_MemoryUse;
        pTexture->m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(pTexture->m_Stage,pTexture->m_pD3DTexture);
    float uScale=pTexture->m_UScale, vScale=pTexture->m_VScale;
    float *pUVScale=g_TMul[pTexture->m_Stage];
    pUVScale[0]=uScale;
    pUVScale[1]=vScale;
    ++g_nTextureChanges;
}
inline int r_BindCachedTexture(SharedTexture *pShared, int stage)
{
    RTexture_t *pTexture, *pHead=pShared->m_pRenderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_CurTex[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=pShared->m_pRenderData;
        if(pTexture)
        {
            RTexture_t *pNew=r_InternalSetTexture(pShared,stage,1);
            if(!pNew)
                return 0;
            pNew->m_pNext=pTexture->m_pNext;
            pTexture->m_pNext=pNew;
            pTexture=pNew;
        }
        else
        {
            pTexture=r_InternalSetTexture(pShared,stage,0);
            if(!pTexture)
                return 0;
        }
    }
    r_SetCurrentTexture(pTexture);
    return 1;
}
#else
// SDK 24.2a 0xf2c0 expands the SDK form of the bind inline (one RTextureNode per SharedTexture).
// The normal-stage form: per path the node is reread (after a load without the bound test) and the stage read; the
// texture is reached through its node; the UV scale goes to the normal-stage pair (no lightmap-stage branch).
inline int r_BindNormalTexture(SharedTexture *pShared)
{
    RTextureNode *pNode;
    RTexture_t *pTexture;
    int stage;
    if(pShared->m_pRenderData)
    {
        pNode=pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
        if(pTexture==g_CurTex[stage])
            return 1;
    }
    else
    {
        if(!r_InternalSetTexture(pShared))
            return 0;
        pNode=pShared->m_pRenderData;
        stage=g_NormalTextureStage;
        pTexture=&pNode->m_Tex;
    }
    g_CurTex[stage]=pTexture;
    if(pNode->m_Tex.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_SceneMemory[0]+=pNode->m_Tex.m_MemoryUse;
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

void r_DrawOverlayPolies()
{
    DWORD oldAlphaBlend;
    TextureQ_t *pBatch;
    TextureQ_t *pDeferredFullbrite;
    g_pD3DDevice->GetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,&oldAlphaBlend);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,1);
    if(g_CV_Saturate)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND,D3DBLEND_DESTCOLOR);
    else
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND,D3DBLEND_ZERO);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_DESTBLEND,D3DBLEND_SRCCOLOR);

    pDeferredFullbrite=0;
    pBatch=g_LMQHead;

    while(pBatch)
    {
        TextureQ_t *pNextBatch=pBatch->m_pNext;
        if(g_CV_LightmapsOnly)
            r_FreePolyList(pBatch->m_pPolies);
        else if(pBatch->m_pPolies)
        {
            int textureBound=r_BindCachedTexture(pBatch->m_pPolies->m_pPoly->m_pSurface->m_pTexture,g_NormalTextureStage);
            if(!textureBound)
                r_FreePolyList(pBatch->m_pPolies);
            else if(r_CachedFullbrite(pBatch->m_pTexture,
                g_CurTex[g_NormalTextureStage]))
            {
                pBatch->m_pNext=pDeferredFullbrite;
                pDeferredFullbrite=pBatch;
                pBatch=pNextBatch;
                continue;
            }
            else
                r_DrawOverlayPolyList(pBatch);
        }
        pBatch->m_pTexture->m_pQueues[0]=0;
        sb_Free(&g_TextureQBank,pBatch);
        pBatch=pNextBatch;
    }

    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_SRCBLEND,D3DBLEND_SRCALPHA);
    // The deferred fullbright batches are walked with the batch cursor (native copies the list into it).
    pBatch=pDeferredFullbrite;
    while(pBatch)
    {
        TextureQ_t *pNextBatch=pBatch->m_pNext;
        if(!r_BindCachedTexture(pBatch->m_pPolies->m_pPoly->m_pSurface->m_pTexture,g_NormalTextureStage))
            r_FreePolyList(pBatch->m_pPolies);
        else
            r_DrawOverlayPolyList(pBatch);
        pBatch->m_pTexture->m_pQueues[0]=0;
        sb_Free(&g_TextureQBank,pBatch);
        pBatch=pNextBatch;
    }
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,oldAlphaBlend);
    g_LMQHead=0;
    g_VertexQCount=0;
}


// B2 0xfb40, the last function of this unit: r_EndDrawWorld (d3d_draw.cpp) calls it for the
// dual-pass lightmap mode; the cached-world batches drain the shared LM queue.
void r_DrawDualLMPolies()
{
    if(g_LMQHead)
        r_DrawOverlayPolies();
}
