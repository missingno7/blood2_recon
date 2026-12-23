// Vertex-lit (Gouraud) world polygons. r_QueueGouraudPoly groups them by texture (queue slot 1 of the SharedTexture);
// r_DrawGouraudPolies drains the groups; r_ReallyDrawGouraudPoly builds vertices with the light scale maps, adds the
// dynamic lights, clips, projects and draws, twice for fullbright textures. A polygon whose texture cannot be bound is
// drawn flat. d3d.ren 2.1 0x22a20, 0x22ae0; SDK 24.2a 0x213b0, 0x21470. Shogo Mac build: drawgouraudpoly.cpp.
#include "r_slots.h"
#include "d3d_polygon_queue.h"
#include "d3d_texture_types.h"
#include "r_world_geometry.h"
#include "ours_d3d_texture_queue.h"
#include "r_console_vars.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_world.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include <math.h>
#include <stddef.h>
#include <string.h>
#define ASSERT(exp)
#include "struct_bank.h"
#include "d3d_render_states.h"
#include "d3d_world_draw_mode.h"

typedef char WorldPolyVertexSize[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char WorldPolyVertexOffset[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char GouraudTLVertexSize[(sizeof(TLVertex)==0x20)?1:-1];

extern int g_bGouraudFullbrites;
extern TextureQ_t *g_GouraudQHead;

// B2 +0x22a20, SDK +0x213b0. Gouraud polygons use the second SharedTexture queue slot, apart from the
// lightmap/base-texture queue of slot 0. Neither bank allocation is checked.
void r_QueueGouraudPoly(WorldPoly_t *poly)
{
    SharedTexture *texture = poly->m_pSurface->m_pTexture;
    TextureQ_t *group = texture->m_pQueues[1];
    if (!group)
    {
        group = (TextureQ_t *)sb_Allocate(&g_TextureQBank);
        group->m_pTexture = texture;
        texture->m_pQueues[1] = group;
        group->m_pPolies = 0;
        group->m_pNext = g_GouraudQHead;
        g_GouraudQHead = group;
    }
    PolyQ_t *entry = (PolyQ_t *)sb_Allocate(&g_PolyQBank);
    entry->m_pNext = group->m_pPolies;
    group->m_pPolies = entry;
    entry->m_pPoly = poly;
    entry->m_ClipMask = g_ClipMask;
}

#ifndef D3D_SDK242
// Texture bind, written out inline by the 2.1 world passes (the same steps as d3d_BindWorldTexture 0xae40 and its core
// 0x8f60). Helper names are OURS.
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
#define r_BindGouraudTexture(pShared, stage)	r_BindCachedTexture(pShared, stage)
#else
// OURS SDK normal-stage bind, as in drawpanningskypoly.cpp.
inline int r_BindGouraudTextureSDK(SharedTexture *pShared)
{
    RTextureNode *pNode;
    RTexture_t *pTexture;
    if(pShared->m_pRenderData)
    {
        pNode=pShared->m_pRenderData;
        pTexture=&pNode->m_Tex;
        if(g_CurTex[g_NormalTextureStage]==pTexture)
            return 1;
    }
    else
    {
        if(!r_InternalSetTexture(pShared))
            return 0;
        pNode=pShared->m_pRenderData;
        pTexture=&pNode->m_Tex;
    }
    int stage=g_NormalTextureStage;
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
#define r_BindGouraudTexture(pShared, stage) r_BindGouraudTextureSDK(pShared)
#endif
#ifdef D3D_SDK242
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// Same camera and projection helpers as lm_dualpass.cpp.
inline void r_TransformPoint(TLVertex *pVert, ViewParams_t *pParams)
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

inline void ProjectVertexToScreen(TLVertex *pVert, ViewParams_t *pParams)
{
    float reciprocalZ = 1.0f / pVert->m_Vec.z;
    pVert->rhw = reciprocalZ;
    pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
    pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
    pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
}
#else
#include "d3d_poly_vertices.h"
// OURS: descriptive declaration of the distinct 32-byte Gouraud-light helper at B2 RVA 0x9000.
#include "d3d_gouraud_light_api.h"
#include "r_clip_transform.h"
#include "r_projection.h"
#endif
// The world-poly transform/clip/project helper of the dual-pass unit (lm_dualpass.cpp), inlined here.
#ifdef D3D_SDK242
static inline int r_ClipGouraudPoly(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
#endif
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

#ifdef D3D_SDK242
    if(!r_ClipGouraudPoly(g_ClipMask, ppVertices, pnVertices))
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

#include "d3d_clipper.h"	// OURS: shared frustum clippers and d3d_ClipPolygon dispatcher (see the header)
#ifdef D3D_SDK242
// OURS adaptation of the SDK dispatcher in d3d_clipper.h, as in drawpanningskypoly.cpp.
// Keep both results before updating the caller. The count is read first in this spelling.
static inline int r_ClipGouraudPoly(uint32 flags, TLVertex **ppVerts, int *pnVerts)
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
#endif

// OURS role label: render one queued, vertex-lit world polygon with its normal texture.
void r_ReallyDrawGouraudPoly(WorldPoly_t *pPoly)
{
    TLVertex localVertices[40]; // Target's no-op array construction count is 0x28.
    TLVertex *vertices, *out;
    SPolyVertex *source;
    int count, i;
    uint32 remaining;
    Surface *surface;

    out=localVertices;
    r_GetPolyVertices(pPoly,&source,&count);
    for(remaining=count;remaining>0;--remaining)
    {
        DVector *position=source->m_pPoint;
        float u, v;

        VEC_COPY(out->m_Vec,*position);
        out->rgb.r=g_LightScaleMaps[0][source->m_Color[2]];
        out->rgb.g=g_LightScaleMaps[1][source->m_Color[1]];
        out->rgb.b=g_LightScaleMaps[2][source->m_Color[0]];
        out->rgb.a=g_GlobalAlpha;
        u=source->m_U;
        v=source->m_V;
        out->tu=u;
        out->tv=v;
        ++out;
        ++source;
    }
    vertices=localVertices;
    r_LightVerts(pPoly,vertices,count);

    if(r_FullSetupPoly3(&vertices,&count,&g_ViewParams,0))
    {
        surface=pPoly->m_pSurface;
        if(!r_BindGouraudTexture(surface->m_pTexture,g_NormalTextureStage))
        {
            r_ReallyDrawFlatPoly(pPoly);
            return;
        }

        {
            TLVertex *pVert=vertices;
            int bFullbrite;

            i=count;
            while(i--)
            {
                float u, v;

                // OURS spelling: B2 loads tv before its scale (tu after its scale); a direct product of the two
                // operands compiles scale-first.
                v=pVert->tv;
#ifdef D3D_SDK242
                v*=g_NormalTextureVScale;
                u=pVert->tu*g_NormalTextureUScale;
#else
                v*=g_TMul[0][1];
                u=pVert->tu*g_TMul[0][0];
#endif
                pVert->tv=v;
                pVert->tu=u;
                ++pVert;
            }
#ifdef D3D_SDK242
            bFullbrite=((RTextureNode *)g_CurTex[g_NormalTextureStage]->m_pData)->m_bFullbrite;
#else
            bFullbrite=((RTexture_t *)g_CurTex[g_NormalTextureStage]->m_pData)->m_bFullbrite;
#endif
            if(bFullbrite && g_bGouraudFullbrites)
            {
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
                if(g_CV_FogEnable)
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,FALSE);
                pVert=vertices;
#ifdef D3D_SDK242
                for(i=count; i--; )
#else
                for(i=count;i;--i)
#endif
                {
                    pVert->color=0xffffffff;
                    ++pVert;
                }
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,TRUE);
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
                g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE,FALSE);
                if(g_CV_FogEnable)
                    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,TRUE);
            }
            else
            {
                g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN,D3DFVF_TLVERTEX,
                    (LPVOID)vertices,count,
                    D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
            }
        }
        ++g_nWorldPoliesDrawn;
    }
}

#ifndef D3D_SDK242
// Blend states around the queued Gouraud polygons (d3d.ren 2.1 0x240e0 / 0x24130, called by r_EndDrawWorld). In the
// back-side pass the blend is left as it is. The "InvertHack" variable swaps the stage 0 colour op for drivers that need it.
void r_SetGouraudStates(WorldDrawMode mode)
{
	if(mode == WORLDDRAW_NORMAL)
	{
		SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
		SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
	}

	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_MODULATEALPHA_ADDCOLOR);
}

void r_UnsetGouraudStates()
{
	if(g_CV_InvertHack)
		SETTSS(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
}
#endif

// The queued Gouraud polygons, grouped by texture (queue slot 1 of the SharedTexture).
void r_DrawGouraudPolies()
{
    TextureQ_t *pGroup=g_GouraudQHead;
    while(pGroup)
    {
        TextureQ_t *pNextGroup=pGroup->m_pNext;
        PolyQ_t *pItem=pGroup->m_pPolies;
        while(pItem)
        {
            PolyQ_t *pNext=pItem->m_pNext;
            g_ClipMask=pItem->m_ClipMask;
            r_ReallyDrawGouraudPoly(pItem->m_pPoly);
            sb_Free(&g_PolyQBank,pItem);
            pItem=pNext;
        }
        pGroup->m_pTexture->m_pQueues[1]=0;
        sb_Free(&g_TextureQBank,pGroup);
        pGroup=pNextGroup;
    }
    g_GouraudQHead=0;
}
