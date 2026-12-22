// Ordinary source recovery proposal for Blood II 2.1 d3d.ren RVA 0x95a0.
// The API label is OURS. The body is BINARY_DECOMPILED; semantic role is
// call-linked as one queued panning-sky polygon (0x9430 -> 0x95a0).
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "ours_d3d_texture_queue.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#define ASSERT(exp)
#include "struct_bank.h"
#include <stddef.h>
#include <string.h>
#include "r_shared_texture.h"
#include "r_world_geometry.h"
#include "d3d_polygon_queue.h"
#include "d3d_clip_state.h"
#include "r_lighting.h"
#include "r_frame.h"
#include "r_common.h"
#include "r_world.h"
#include "d3d_vertex_buffer.h"
#include "r_object_queues.h"
#include "d3d_panning_sky.h"
#include "d3d_texture.h"

typedef char OursSPolyVertex24[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char OursWorldPolyVertexOffset[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char OursPlainVertex32[(sizeof(TLVertex)==0x20)?1:-1];
typedef char OursSurfaceTexture48[(offsetof(Surface,m_pTexture)==0x48)?1:-1];
typedef char OursSharedTextureQueue18[(offsetof(SharedTexture,m_pQueues)==0x18)?1:-1];
typedef char OursTextureQueue12[(sizeof(TextureQ)==0x0c)?1:-1];
typedef char OursPolyQueue18[(sizeof(PolyQ)==0x18)?1:-1];
typedef char OursPolyQueueMaskOffset[(offsetof(PolyQ,m_ClipMask)==0x10)?1:-1];
typedef char OursPolyQueueNextOffset[(offsetof(PolyQ,m_pNext)==0x14)?1:-1];

#ifdef D3D_SDK242
// OURS. The SDK queue flush writes two offsets and two scales at 0x482d4..0x482e3.
// Its polygon loop hoists all four values. The shared world-stage globals remain separate.
struct OursPanningUV { float offset[2], scale[2]; };
static OursPanningUV s_Pan;
#define g_PanningSkyUOffset s_Pan.offset[0]
#define g_PanningSkyVOffset s_Pan.offset[1]
#define g_PanningSkyUScale s_Pan.scale[0]
#define g_PanningSkyVScale s_Pan.scale[1]
#else
#endif
PolyQ *g_PanningSkyQueueHead; // OURS view of B2 +0x522e0.
extern void r_UpdatePanningSkyUV();
#ifndef D3D_SDK242
// B2 0x9430 expands the whole stage bind inline (the steps of d3d_BindWorldTexture 0xae40), as the cached world body
// 0xe2b0 does (d3d_world_cached.cpp); ours: the same local inline helpers, with this unit's RTexture_t view.
#include "d3d_texture_types.h"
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
    g_pBoundTextures[pTexture->m_Stage]=pTexture;
    if(pTexture->m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pTexture->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pTexture->m_Link);
        g_pStruct->m_Unknown40[0]+=pTexture->m_MemoryUse;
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
    // The list head is tested before the lookup (native: an empty list goes straight to the load path).
    RTexture_t *pTexture, *pHead=(RTexture_t *)pShared->m_pRenderData;
    if(pHead && (pTexture=r_FindStageTexture(pHead,stage)))
    {
        if(g_pBoundTextures[stage]==pTexture)
            return 1;
    }
    else
    {
        pTexture=(RTexture_t *)pShared->m_pRenderData;
        if(pTexture)
        {
            RTexture_t *pNew=d3d_LoadTexture(pShared,stage,1);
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
#define r_BindPanningCloud(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
// SDK 24.2a 0xb9a0 expands its cloud bind inline too: the B2 bind's shape (a texture already present is tested
// against the bound one; a freshly loaded one is not) on the SDK texture node (one node per SharedTexture, its RTexture_t
// at +0x18), setting the normal-stage scale pair. The unit's out-of-line d3d_BindWorldTexture (d3d_world_dispatch.cpp)
// also has the lightmap-stage branch; this one does not. Native reads the texture fields through the node and the
// stage once at the merge, keeping it in a register across the list update. Views and names (r_BindSDKCloud) are ours.
#include "d3d_texture_types.h"

// OURS name. SDK 0xb750 is called by the normal binder at 0x2492f.
// This unit expands the same update at 0xb9a0, including the frame-code
// check, LRU list update, SetTexture and the two scale stores.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = (RTextureNode *)pShared->m_pRenderData;
    RTexture_t *pTexture = &pNode->m_Tex;
    g_pBoundTextures[stage]=pTexture;
    if(pNode->m_Tex.m_FrameCode!=g_CurFrameCode)
    {
        dl_Remove(&pNode->m_Link);
        dl_Insert(g_Textures.m_pPrev,&pNode->m_Link);
        g_pStruct->m_Unknown40[0]+=pNode->m_Tex.m_MemoryUse;
        pNode->m_Tex.m_FrameCode=g_CurFrameCode;
    }
    g_pD3DDevice->SetTexture(stage,pNode->m_Tex.m_pD3DTexture);
    g_NormalTextureUScale=pNode->m_Tex.m_UScale;
    g_NormalTextureVScale=pNode->m_Tex.m_VScale;
    ++g_nTextureChanges;
}

// OURS name. SDK 0x248f0 is called by both 0x28494 and 0x2aa44. In the billboard
// path the same test and the stage update (callee of 0x2492f) expand inline.
inline int r_BindSDKCloud(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&((RTextureNode *)pShared->m_pRenderData)->m_Tex == g_pBoundTextures[g_NormalTextureStage])
            return 1;
    }
    else if(!d3d_LoadTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}

#define r_BindPanningCloud(pShared, stage)	r_BindSDKCloud(pShared)
#endif

#ifdef D3D_SDK242
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// Same SDK camera transform as d3d_worldpoly_singlepass.cpp.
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
#else
#include "d3d_poly_vertices.h"
#include "d3d_gouraud_light_api.h"
#include "r_clip_transform.h"
#endif
extern int d3d_SetTLVertexBufferSize(int);

// The world-poly transform/clip/project and queue helpers of the dual-pass unit (d3d_world_lightmap_dualpass.cpp),
// fully inlined here (no out-of-line copies of TransformClipProject / r_QueueTexturePoly in this unit). The
// ProjectVertexToScreen copy the body calls is this unit's: B2 keeps it at 0xaaf0, between the body and
// r_QueuePanningSkyPoly.
inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}

#ifdef D3D_SDK242
#include "d3d_clipper.h"
// OURS adaptation of the SDK dispatcher in d3d_clipper.h, as in d3d_sky_objects.cpp.
// Keep both results before updating the caller. The count is read first in this spelling.
static inline int ours_ClipPanningPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	int count = nVerts;
	TLVertex *result = pVerts;
	*ppVerts = result;
	*pnVerts = count;
	return 1;
}
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#endif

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
        return 1;
    }

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformFlatClipVertex(pVert, pParams);
        ++pVert;
    }

#ifdef D3D_SDK242
    if(!ours_ClipPanningPolygon(g_ClipMask, ppVertices, pnVertices))
#else
    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
#endif
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}

inline PolyQ *r_QueueTexturePoly(WorldPoly_t *pPoly, TextureQ **ppHead, int iQueue)
{
    SharedTexture *pTexture = pPoly->m_pSurface->m_pTexture;
    TextureQ *pTextureQ = pTexture->m_pQueues[iQueue];
    PolyQ *pPolyQ;

    if(pTextureQ)
        goto HaveQueue;

    pTextureQ = (TextureQ *)sb_Allocate(&g_TextureQBank);
    pTextureQ->m_pTexture = pTexture;
    pTexture->m_pQueues[iQueue] = pTextureQ;
    pTextureQ->m_pPolies = 0;
    pTextureQ->m_pNext = *ppHead;
    *ppHead = pTextureQ;

HaveQueue:
    pPolyQ = (PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    pPolyQ->m_pNext = pTextureQ->m_pPolies;
    pTextureQ->m_pPolies = pPolyQ;
    pPolyQ->m_pPoly = pPoly;
    return pPolyQ;
}

// Copies count dwords: the repne movsd vertex-queue copy (see d3d_world_lightmap_dualpass.cpp; OURS name).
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

#ifndef D3D_SDK242
#include "d3d_clipper.h"
#endif

// SDK 0xbaf0 shares this loop and the existing queue copy (repne movsd at 0xc3f5).
// OURS: one polygon body reached from r_DrawPanningSkyPolies at RVA 0x9430 (static: -Qip register entry, no stub).
static void r_DrawPanningSkyPoly(WorldPoly_t *poly)
{
    TLVertex localVertices[30];
    SPolyVertex *source;
    int count, remaining;
    TLVertex *vertices, *out;
    PolyQ *polyQueue;

    out=localVertices;
    d3d_GetPolyVertices(poly,&source,&count);
    remaining=count;
    while(remaining>0)
    {
        DVector *position;
        float u, v;

        --remaining;
        position=source->m_pPoint;
        VEC_COPY(out->m_Vec,*position);
        out->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        out->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        out->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        out->rgb.a=g_GlobalAlpha;
        u=(position->x+g_PanningSkyUOffset)*g_PanningSkyUScale;
        v=(position->z+g_PanningSkyVOffset)*g_PanningSkyVScale;
        out->tu=u;
        out->tv=v;
        ++source;
        ++out;
    }

    vertices=localVertices;
    d3d_ApplyGouraudPolyLights(poly,vertices,count);
    if(TransformClipProject(&vertices,&count,&g_ViewParams,0))
    {
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX, vertices,count,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);

        polyQueue=r_QueueTexturePoly(poly,&g_LMQHead,0);
        polyQueue->m_FirstTLVertex=g_VertexQCount;
        polyQueue->m_nTLVertices=count;
        if(vertices!=localVertices)
            polyQueue->m_bRebuildFromPoly=1;
        else
            polyQueue->m_bRebuildFromPoly=0;
        polyQueue->m_ClipMask=g_ClipMask;

        // The vertex queue test compares unsigned (jbe); the original operand types are unknown.
        if((uint32)(g_VertexQCount+count)>(uint32)g_nTLVertexBuffer)
        {
            if(!d3d_SetTLVertexBufferSize(g_nTLVertexBuffer+count+1500))
                return;
        }

        ours_CopyDwords(&g_pTLVertexBuffer[g_VertexQCount],vertices,count*(sizeof(TLVertex)/4));
        g_VertexQCount+=count;
        ++g_nWorldPoliesDrawn;
    }
}
// OURS API label; call-linked to r_DrawPanningSkyPolies at B2 RVA 0x9430.
// The established texture binder and UV updater own their measured cache and
// texture-load paths; the flush still drains queued polys when no cloud binds.
void r_DrawPanningSkyPolies()
{
    PolyQ *current, *next;

    if(g_PanningSkyQueueHead)
    {
        // Native nonempty queue requires the frame panning-info/cloud pointers.
        r_BindPanningCloud(g_pPanningSkyInfo->m_pCloudMap,g_NormalTextureStage);
#ifdef D3D_SDK242
        // SDK 24.2a also expands the UV update here: the normal-stage scale over the world panning scale, without the
        // B2 helper's null test.
        float uScale=g_NormalTextureUScale/g_pPanningSkyInfo->m_ScaleX;
        float vScale=g_NormalTextureVScale/g_pPanningSkyInfo->m_ScaleZ;
        g_PanningSkyUOffset=g_pPanningSkyInfo->m_OffsetX;
        g_PanningSkyVOffset=g_pPanningSkyInfo->m_OffsetZ;
        g_PanningSkyUScale=uScale;
        g_PanningSkyVScale=vScale;
#else
        r_UpdatePanningSkyUV();
#endif

        current=g_PanningSkyQueueHead;
        while(current)
        {
            next=current->m_pNext;
            g_ClipMask=current->m_ClipMask;
            r_DrawPanningSkyPoly(current->m_pPoly);
            sb_Free(&g_ObjectQueueBank,current);
            current=next;
        }
        g_PanningSkyQueueHead=0;
    }
}

// OURS API label; B2 r_QueuePanningSkyPoly at RVA 0xab60.
void r_QueuePanningSkyPoly(WorldPoly_t *poly)
{
    PolyQ *entry=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
    if(entry)
    {
        PolyQ *next=g_PanningSkyQueueHead;
        entry->m_ClipMask=g_ClipMask;
        g_PanningSkyQueueHead=entry;
        entry->m_pPoly=poly;
        entry->m_pNext=next;
    }
}
