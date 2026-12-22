// Draw translucent queues and walk solid world-model BSPs. Private views and helper names are inferred.
// d3d.ren 2.1 0x32d40, 0x337a0, 0x35110 and 0x35fa0.
#include "r_slots.h"

static DLink g_SolidWorldModels;
static DLink g_TranslucentWorldModels;
#include "d3d_texture_types.h"
#include "r_bsp_node.h"
#include "r_world_bsp.h"
#include "r_world_model.h"
#include "r_world_geometry.h"
#include "r_console_vars.h"
#include "r_lighting.h"
#include "r_object_queues.h"
#include "r_object_types.h"
#include "r_world.h"
#include "d3d_clip_state.h"
#include "d3d_texture.h"
#include "r_frame.h"
#include "ours_lt1_view_params.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#include <math.h>
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

void d3d_WorldModelPreFrame()
{
	dl_TieOff(&g_TranslucentWorldModels);
	dl_TieOff(&g_SolidWorldModels);
}

void d3d_ProcessWorldModel(DObject *pObject)
{
	WorldBsp_t *pBsp;
	ObjectLink *pLink;

	pBsp = ((WorldModelInstance_t *)pObject)->m_pWorldData->m_pWorldBsp;
	if(!pBsp->m_nPolies)
		return;

	pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
	pLink->m_pObject = pObject;
	pLink->m_Link.m_pData = pLink;
	if(pBsp->m_Polies[0]->m_pSurface->m_Flags & SURF_TRANSPARENT)
		dl_Insert(&g_TranslucentWorldModels, &pLink->m_Link);
	else
		dl_Insert(&g_SolidWorldModels, &pLink->m_Link);
}

typedef char OursAssert_Full[(offsetof(ViewParams_t,m_FullTransform)==0x1dc)?1:-1];
typedef char OursAssert_Pos[(offsetof(ViewParams_t,m_Pos)==0x3b4)?1:-1];

// SDK texture data is embedded in the node below, as in the panning-sky unit.

typedef char NodeSizeCheck[(sizeof(Node_t)==0x34)?1:-1];
typedef char WorldPolyVerticesCheck[(offsetof(WorldPoly_t,m_Vertices)==0x44)?1:-1];
typedef char SPolyVertexSizeCheck[(sizeof(SPolyVertex)==0x18)?1:-1];
typedef char TLVertexSizeCheck[(sizeof(TLVertex)==0x20)?1:-1];

#ifdef D3D_SDK242
// SDK 24.2a: the tree expands the world bind and the texture unbind inline (0x2f020..0x2f1cf), the SDK form of the bind
// d3d_panning_sky.cpp also expands (one texture node per SharedTexture, the RTexture_t at +0x18, the normal-stage scale
// pair). Views and names are ours.
inline void d3d_SetCurrentTexture(SharedTexture *pShared, int stage)
{
    RTextureNode *pNode = (RTextureNode *)pShared->m_pRenderData;
    RTexture_t *pTexture = &pNode->m_Tex;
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
}

// OURS name. SDK 0x248f0 is called by both 0x28494 and 0x2aa44. In the billboard
// path the same test and the stage update (callee of 0x2492f) expand inline.
inline int r_BindSDKTexture(SharedTexture *pShared)
{
    if(pShared->m_pRenderData)
    {
        if(&((RTextureNode *)pShared->m_pRenderData)->m_Tex == g_CurTex[g_NormalTextureStage])
            return 1;
    }
    else if(!r_InternalSetTexture(pShared))
        return 0;
    d3d_SetCurrentTexture(pShared, g_NormalTextureStage);
    return 1;
}

inline void r_UnbindSDKTexture()
{
    if(g_CurTex[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_CurTex[g_NormalTextureStage] = 0;
    }
}
#define d3d_BindWorldTexture(pShared, stage)	r_BindSDKTexture(pShared)
#define d3d_DisableTexture	r_UnbindSDKTexture
#else
#endif
#include "r_clip_transform.h"
#include "d3d_world_draw_mode.h"
#include "r_projection.h"

// The shared clippers and d3d_ClipPolygon: B2 inlines the dispatcher with all six clippers into the tree; the SDK image
// calls the clippers.
#ifdef D3D_SDK242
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
#include "lt1_project_vertex.h"
#endif
// Shared external inline functions of the world units (see the headers).
#include "d3d_worldpoly_verts.h"
#include "d3d_gouraud_lights.h"
// The world-poly transform/clip/project helper (d3d_world_lightmap_dualpass.cpp), inlined here.
#ifdef D3D_SDK242
#include "d3d_clipper.h"

// OURS name. Same output snapshot as the SDK panning-sky dispatcher. The tree
// at 0x2e720+0x865 loads both results before writing either output.
inline int r_ClipWorldModelPoly(uint32 flags, TLVertex **ppVerts, int *pnVerts)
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

// OURS name. This SDK path always sets all six flags before transforming
// the vertices. The two outputs remain addressable through projection.
inline int r_SetupClippedWMPoly(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams)
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
inline int r_FullSetupPoly3(TLVertex **ppVertices, int *pnVertices, ViewParams_t *pParams, int unused)
#endif
{
    TLVertex *pVert;
    int i;

#ifndef D3D_SDK242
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
#endif

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformPoint(pVert, pParams);
        ++pVert;
    }

#ifdef D3D_SDK242
    if(!r_ClipWorldModelPoly(g_ClipMask, ppVertices, pnVertices))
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
#ifndef D3D_SDK242
#include "d3d_clipper.h"
#endif

// r_DrawWMPoly: one translucent world-model polygon: copy, light, clip, project, draw. It must stay a separate inline
// function: written into the tree walk, ICL's inline budget would not take the vertex fetch and the lights. The vertex
// storage is plain D3DTLVERTEX viewed as TLVertex because the image has no array-constructor call.
inline void r_DrawWMPoly(WorldPoly_t *pPoly)
{
#ifdef D3D_SDK242
    // Shogo Mac r_DrawWMPoly constructs 40 TLVertex instances at 0x157f6c.
    TLVertex localVertices[40];
#else
    D3DTLVERTEX localVertexData[40];
    TLVertex *localVertices = (TLVertex *)localVertexData;
#endif
    SPolyVertex *pSource;
    TLVertex *pDest, *pCur, *pVertices;
    int nVertices, i;
    uint32 n;

    pDest = localVertices;
    r_GetPolyVertices(pPoly, &pSource, &nVertices);
    for(n = nVertices; n > 0; n--)
    {
        pDest->m_Vec = *pSource->m_pPoint;
        pDest->rgb.r = g_LightScaleMaps[0][pSource->m_Color[2]];
        pDest->rgb.g = g_LightScaleMaps[1][pSource->m_Color[1]];
        pDest->rgb.b = g_LightScaleMaps[2][pSource->m_Color[0]];
        pDest->rgb.a = g_GlobalAlpha;
#ifdef D3D_SDK242
        pDest->SetTCoordsRaw(pSource->m_U, pSource->m_V);
#else
        {
            float u = pSource->m_U, v = pSource->m_V;
            pDest->tu = u;
            pDest->tv = v;
        }
#endif
        pSource++;
        pDest++;
    }

    pVertices = localVertices;
    r_LightVerts(pPoly, pVertices, nVertices);
    g_ClipMask = ALL_CLIP_FLAGS;
#ifdef D3D_SDK242
    if(r_SetupClippedWMPoly(&pVertices, &nVertices, &g_ViewParams))
#else
    if(r_FullSetupPoly3(&pVertices, &nVertices, &g_ViewParams, 0))
#endif
    {
        if(pPoly->m_pSurface->m_pTexture)
        {
            if(!d3d_BindWorldTexture(pPoly->m_pSurface->m_pTexture, g_NormalTextureStage))
            {
                r_ReallyDrawFlatPoly(pPoly);
                return;
            }
        }
        else
            d3d_DisableTexture();

        pCur = pVertices;
        i = nVertices;
        while(i--)
        {
#ifdef D3D_SDK242
            pCur->SetTCoords(pCur->TU() * g_NormalTextureUScale, pCur->TV() * g_NormalTextureVScale);
#else
            float u, v;

            v = pCur->tv;
            v *= g_TMul[0][1];
            u = pCur->tu * g_TMul[0][0];
            pCur->tv = v;
            pCur->tu = u;
#endif
            ++pCur;
        }
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, pVertices, nVertices,
            D3DDP_DONOTCLIP|D3DDP_DONOTLIGHT|D3DDP_DONOTUPDATEEXTENTS);
    }
}

// d3d.ren 2.1 0x337a0: walk a translucent world model's BSP with a node stack and draw every visible polygon with
// r_DrawWMPoly, all six clip planes set. The mask argument reaches the body as a constant (the SDK passes 0x3f in edx).
static void r_RecurseAndDrawWM(Node_t *pNode, uint32 clipMask)
{
    Node_t *nodeStack[1000];
    Node_t **pStack;

#ifdef D3D_SDK242
    g_ClipMask = clipMask;
    pStack = nodeStack;
#else
    (void)clipMask;
    pStack = nodeStack;
    g_ClipMask = ALL_CLIP_FLAGS;
#endif
    for(;;)
    {
        while(pNode->m_Flags & (NF_IN|NF_OUT))
        {
            if(pStack == nodeStack)
                return;
            pNode = *--pStack;
        }

#ifdef D3D_SDK242
        if(pNode->m_pPoly && !(pNode->m_pPoly->m_pSurface->m_Flags & SURF_INVISIBLE))
            r_DrawWMPoly(pNode->m_pPoly);
#else
        WorldPoly_t *pPoly = pNode->m_pPoly;
        if(pPoly && !(pPoly->m_pSurface->m_Flags & SURF_INVISIBLE))
            r_DrawWMPoly(pPoly);
#endif

        if(!(pNode->m_Sides[0]->m_Flags & (NF_IN|NF_OUT)))
            *pStack++ = pNode->m_Sides[0];
        pNode = pNode->m_Sides[1];
    }
}

// OURS helper for the two retail callers.
#ifndef D3D_SDK242
static void r_RestoreViewTransforms(DMatrix *pView, DMatrix *pFullTransform)
{
    g_ViewParams.m_mView = *pView;
    g_ViewParams.m_FullTransform = *pFullTransform;
}
#else
// OURS name and inferred per-object boundary, analogous to Shogo r_DrawSolidWorldModel.
// SDK 0x2dbb0 saves the view at esp+0x40 and full transform at esp, then passes
// the original BSP root and all six clip flags to the tree at 0x2e5c5.
static inline void r_DrawTranslucentWorldModel(WorldModelInstance_t *object)
{
    ViewParams_t *pParams = &g_ViewParams;
    g_GlobalAlpha = object->m_Object.m_ColorA;
    DMatrix savedView = pParams->m_mView;
    DMatrix savedFull = pParams->m_FullTransform;
    // MatMul's destination must not alias its inputs. Saved view is required
    // independently for restoring the camera after each instance.
    MatMul(&pParams->m_mView, &savedView, &object->m_Transform);
    MatMul(&pParams->m_FullTransform,
           &pParams->m_DeviceTimesProjection, &pParams->m_mView);
    r_RecurseAndDrawWM(object->m_pWorldData->m_pOriginalBsp->m_RootNode, ALL_CLIP_FLAGS);
    pParams->m_mView = savedView;
    pParams->m_FullTransform = savedFull;
}
#endif

// Translucent world models: for each, compose the model transform into the view, draw the tree, restore the view and
// free the link. The name is Shogo's (r_DrawWorldModelList(DLink*, WorldDrawMode)); the mode is not read here. The
// second matrix product is written out in MatMul's order because the compiled code needs it; the original spelling is
// unknown.
static void r_DrawWorldModelList(DLink *pList, WorldDrawMode mode)
{
#ifndef D3D_SDK242
    (void)mode;
    ViewParams_t *pParams = &g_ViewParams;
    DLink *link, *next;
    ObjectLink *entry;
    WorldModelInstance_t *object;
    DMatrix savedView, savedFull;
    link = pList->m_pNext;
    while(link != pList)
    {
        next = link->m_pNext;
        entry = (ObjectLink *)link->m_pData;
        object = (WorldModelInstance_t *)entry->m_pObject;
        g_GlobalAlpha = object->m_Object.m_ColorA;
        savedView = pParams->m_mView;
        savedFull = pParams->m_FullTransform;
        // MatMul's destination must not alias its inputs. Saved view is required
        // independently for restoring the camera after each instance.
        MatMul(&pParams->m_mView, &savedView, &object->m_Transform);
        // OURS: direct spelling of the released MatMul equations; original call/macro spelling unproven.
        (pParams->m_FullTransform).m[0][0] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[1][0] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[2][0] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][0];
        (pParams->m_FullTransform).m[3][0] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][0] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][0] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][0] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][0];
        
        (pParams->m_FullTransform).m[0][1] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[1][1] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[2][1] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][1];
        (pParams->m_FullTransform).m[3][1] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][1] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][1] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][1] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][1];
        
        (pParams->m_FullTransform).m[0][2] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[1][2] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[2][2] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][2];
        (pParams->m_FullTransform).m[3][2] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][2] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][2] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][2] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][2];
        
        (pParams->m_FullTransform).m[0][3] = (pParams->m_DeviceTimesProjection).m[0][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[0][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[0][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[0][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[1][3] = (pParams->m_DeviceTimesProjection).m[1][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[1][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[1][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[1][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[2][3] = (pParams->m_DeviceTimesProjection).m[2][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[2][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[2][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[2][3]*(pParams->m_mView).m[3][3];
        (pParams->m_FullTransform).m[3][3] = (pParams->m_DeviceTimesProjection).m[3][0]*(pParams->m_mView).m[0][3] + (pParams->m_DeviceTimesProjection).m[3][1]*(pParams->m_mView).m[1][3] + (pParams->m_DeviceTimesProjection).m[3][2]*(pParams->m_mView).m[2][3] + (pParams->m_DeviceTimesProjection).m[3][3]*(pParams->m_mView).m[3][3];
        r_RecurseAndDrawWM(object->m_pWorldData->m_pOriginalBsp->m_RootNode, ALL_CLIP_FLAGS);
        r_RestoreViewTransforms(&savedView, &savedFull);
        sb_Free(&g_ObjectDrawBank, entry);
        link = next;
    }
    dl_TieOff(pList);
#else
    (void)mode;
    DLink *link = pList->m_pNext;
    while(link != pList)
    {
        DLink *next = link->m_pNext;
        ObjectLink *entry = (ObjectLink *)link->m_pData;
        WorldModelInstance_t *object = (WorldModelInstance_t *)entry->m_pObject;
        r_DrawTranslucentWorldModel(object);
        sb_Free(&g_ObjectDrawBank, entry);
        link = next;
    }
    dl_TieOff(pList);
#endif
}

void r_StartDrawWorld(WorldDrawMode mode);
void r_EndDrawWorld(WorldDrawMode mode);

#ifdef D3D_SDK242
// Shogo Mac 0x158f58 and glx.ren 0x2be60. The caller supplies the BSP and model-space
// viewpoint. The SDK routing copy only contributes the plane tolerance at 0x1004ef98.
void r_RecurseAndRouteWorldPolies(WorldBsp_t *pBsp, DVector *pViewPos, uint32 clipMask)
{
    Node_t *nodeStack[1000];
    Node_t **pStack;
    Node_t *pNode;
    g_ClipMask = clipMask;
#else
// Solid world models: walk the BSP from the view position in model space and route every polygon that faces the viewer
// to the world-draw functions (g_LightmapFn and the others). It is external and inlined into its single caller; the
// discarded copy leaves its constants (.data1 0x10059028) in the image.
void r_DrawSolidWorldModel(WorldModelInstance_t *pWorldModel)
{
    Node_t *nodeStack[1000];
    Node_t **pStack;
    Node_t *pNode;
    WorldBsp_t *pBsp;
    DVector vViewPos, *pViewPos = &vViewPos;

    MatVMul_H(&vViewPos, &pWorldModel->m_BackTransform, &g_ViewParams.m_Pos);
    pBsp = pWorldModel->m_pWorldData->m_pOriginalBsp;
    g_ClipMask = ALL_CLIP_FLAGS;
#endif
    pNode = pBsp->m_RootNode;
    pStack = nodeStack;
    for(;;)
    {
        while(pNode->m_Flags & (NF_IN|NF_OUT))
        {
            if(pStack == nodeStack)
                return;
            pNode = *--pStack;
        }

        DPlane *pPlane = pNode->m_pPlane;
        if(pPlane->m_Normal.x * pViewPos->x + pPlane->m_Normal.y * pViewPos->y +
            pPlane->m_Normal.z * pViewPos->z - pPlane->m_Dist > 0.0001f && pNode->m_pPoly)
        {
            WorldPoly_t *pPoly = pNode->m_pPoly;
            ++g_nWorldPoliesProcessed;

            uint32 flags = pPoly->m_pSurface->m_Flags;
            if(!(flags & SURF_INVISIBLE))
            {
                if(pPoly->m_pSurface->m_pTexture)
                {
                    if(flags & SURF_LIGHTMAP)
                        g_LightmapFn(pPoly);
                    else if(flags & SURF_PANNINGSKY)
                        g_PanningSkyFn(pPoly);
                    else
                        g_GouraudFn(pPoly);
                }
                else
                    g_FlatFn(pPoly);
            }
        }

        if(!(pNode->m_Sides[0]->m_Flags & (NF_IN|NF_OUT)))
            *pStack++ = pNode->m_Sides[0];
        pNode = pNode->m_Sides[1];
    }
}

// B2 d3d.ren 0x35110 (SDK 0x2f2d0): the queued solid world models, each drawn with its transform composed into
// the view (Talon d3d_DrawSolidWorldModel order, through a ViewParams_t pointer) and the view restored afterwards.
#ifdef D3D_SDK242
// SDK operations follow Shogo Mac r_DrawSolidWorldModel at 0x159184.
static inline void d3d_DrawSolidWorldModel(WorldModelInstance_t *pWorldModel)
{
    ViewParams_t *pParams=&g_ViewParams;
    DMatrix mSavedView, mSavedFullTransform;
    DVector vViewPos;
    mSavedView = pParams->m_mView;
    mSavedFullTransform = pParams->m_FullTransform;
    MatMul(&pParams->m_mView, &mSavedView, &pWorldModel->m_Transform);
    MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);

    r_StartDrawWorld(WORLDDRAW_NORMAL);
    MatVMul_H(&vViewPos, &pWorldModel->m_BackTransform, &pParams->m_Pos);
    r_RecurseAndRouteWorldPolies(pWorldModel->m_pWorldData->m_pOriginalBsp, &vViewPos, ALL_CLIP_FLAGS);
    r_EndDrawWorld(WORLDDRAW_NORMAL);

    pParams->m_mView = mSavedView;
    pParams->m_FullTransform = mSavedFullTransform;
}
#endif

void d3d_DrawSolidWorldModels()
{
    DLink *pLink, *pNext;
    ObjectLink *pEntry;
    WorldModelInstance_t *pWorldModel;
#ifndef D3D_SDK242
    ViewParams_t *pParams = &g_ViewParams;
    DMatrix mSavedView, mSavedFullTransform;
#endif

    pLink = g_SolidWorldModels.m_pNext;
    while(pLink != &g_SolidWorldModels)
    {
        pEntry = (ObjectLink *)pLink->m_pData;
        pNext = pLink->m_pNext;
        pWorldModel = (WorldModelInstance_t *)pEntry->m_pObject;

#ifdef D3D_SDK242
        d3d_DrawSolidWorldModel(pWorldModel);
#else
        mSavedView = pParams->m_mView;
        mSavedFullTransform = pParams->m_FullTransform;
        MatMul(&pParams->m_mView, &mSavedView, &pWorldModel->m_Transform);
        MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);

        r_StartDrawWorld(WORLDDRAW_NORMAL);
        r_DrawSolidWorldModel(pWorldModel);
        r_EndDrawWorld(WORLDDRAW_NORMAL);

        r_RestoreViewTransforms(&mSavedView, &mSavedFullTransform);
#endif
        sb_Free(&g_ObjectDrawBank, pEntry);
        pLink = pNext;
    }

    dl_TieOff(&g_SolidWorldModels);
}

void d3d_DrawTranslucentWorldModels()
{
    r_DrawWorldModelList(&g_TranslucentWorldModels, WORLDDRAW_BACKSIDE);
}

