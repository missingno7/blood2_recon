// Blood II reconstruction -- LT1 software renderer: the per-frame object queues of the object-type modules (the
// PreFrame / ProcessObject entries of the handler table g_ObjectHandlers, soft.ren 2.1 0x100379e0, drawobjects.cpp):
// sprites 0x21850 / 0x21880, poly grids 0x1b120 / 0x1b150, particle systems (PreFrame) 0x1a410, models
// (ProcessObject) 0x15e90, world models (ProcessObject) 0x21a20. The software renderer's counterpart of
// d3d_objectqueues.cpp: one model list (no alpha split), sprites split by FLAG_SPRITECHROMAKEY, and the world models
// queued as bare DLinks from their own bank. Each type's unit (with its draw functions) is not reconstructed; these
// entry points do not call into their units, so they are compiled here.
// OURS: written from the binary; released AppHeaders dlink.h / StdLith struct_bank.h inlines; names: the Jupiter
// handler function names, the PreFrame names and the lists ours.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate
#include "r_dynamic_light.h"
#include "lt1_port_abi.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "d3d_clip_state.h"
#include "matrix_ops.h"

// The object header fields used here (docs/seed_pass/renderer.md A10; names ours).

extern DLink		g_ModelList;			// 0x1003cfd0
extern DLink		g_WorldModelList;		// 0x1005c1f0


void d3d_SpritePreFrame()
{
	dl_TieOff(&g_ChromaKeySpriteList);
	dl_TieOff(&g_SpriteList);
}

void d3d_ProcessSprite(LTObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawSprites)
	{
		pList = (pObject->m_Flags & FLAG_SPRITECHROMAKEY) ? &g_ChromaKeySpriteList : &g_SpriteList;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_PolyGridPreFrame()
{
	dl_TieOff(&g_SolidPolyGridList);
	dl_TieOff(&g_TranslucentPolyGridList);
}

void d3d_ProcessPolyGrid(LTObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawPolyGrids)
	{
		pList = (pObject->m_ColorA == 255) ? &g_SolidPolyGridList : &g_TranslucentPolyGridList;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_ParticleSystemPreFrame()
{
	dl_TieOff(&g_ParticleSystemList);
}

void d3d_ProcessModel(LTObject *pObject)
{
	ObjectLink *pLink;

	if(g_CV_DrawModels && *(void **)((uint8 *)pObject + 0x140))
	{
		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(&g_ModelList, &pLink->m_Link);
	}
}

void d3d_ProcessWorldModel(LTObject *pObject)
{
	DLink *pLink;

	pLink = (DLink*)sb_Allocate(&g_DLinkBank);
	if(!pLink)
		return;

	pLink->m_pData = pObject;
	dl_Insert(&g_WorldModelList, pLink);
}

// The draw pass of the model queue (d3d_FlushObjectQueues, drawobjects.cpp; soft.ren 2.1 0x15f10): the software
// renderer draws every queued model and gives the links back to the bank.
void r_DrawModel(LTObject *);
void d3d_DrawModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	for(pCur=g_ModelList.m_pNext; pCur != &g_ModelList; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		r_DrawModel(pLink->m_pObject);
		sb_Free(&g_ObjectBank, pLink);
	}

	dl_TieOff(&g_ModelList);
}

// Shogo soft.ren list lifecycle. The software list stores bare DLinks.
void r_InitWorldModelList()
{
    dl_TieOff(&g_WorldModelList);
}

void r_TermWorldModelList()
{
    DLink *link, *next;
    for(link=g_WorldModelList.m_pNext; link != &g_WorldModelList; link=next)
    {
        next=link->m_pNext;
        sb_Free(&g_DLinkBank, link);
    }
    g_WorldModelList.m_pPrev = g_WorldModelList.m_pNext = &g_WorldModelList;
}

// Shogo Linux/Mac r_RenderWorldModelList and retail soft.ren 0x21a80.
// The first polygon's surface selects the two-sided pass for the instance.
// The native polygon loop uses different plane tolerances for the two modes.
void r_DrawWorldPoly(WorldPoly_t *pPoly, int mode, int reverse);

// As in d3d_DrawSolidWorldModels, restore both camera matrices after each model.
// Linux 0x37005..0x37032 and 0x37afc..0x37b18 use the matrix addresses for
// the two pairs of copies. The helper boundary and local names are inferred.
static void ours_RestoreViewTransforms(DMatrix *pView, DMatrix *pFullTransform,
                                       const DMatrix *pSavedView, const DMatrix *pSavedFull)
{
    *pView = *pSavedView;
    *pFullTransform = *pSavedFull;
}

void r_RenderWorldModelList()
{
    const uint32 ours_SurfaceTranslucent = 1 << 3;
    DMatrix savedView, savedFull;
    DVector viewPos;
    DMatrix *pView = &g_ViewParams.m_mView;
    DMatrix *pFullTransform = &g_ViewParams.m_FullTransform;

    g_ClipMask = 0x3f;
    for(DLink *pLink = g_WorldModelList.m_pNext; pLink != &g_WorldModelList; pLink = pLink->m_pNext)
    {
        LT1WorldModelInstance *pModel = (LT1WorldModelInstance *)pLink->m_pData;
        WorldBsp_t *pBsp = (WorldBsp_t *)pModel->m_pWorldData->m_pOriginalBsp;

        savedView = *pView;
        savedFull = *pFullTransform;

        // Mac 0x167bc..0x167e8 uses one ViewParams base for both MatMul
        // calls and MatVMul_H. The second product consumes the new view.
        ViewParams *pParams = &g_ViewParams;
        MatMul(&pParams->m_mView, &savedView, (DMatrix *)&pModel->m_Transform);
        MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);
        MatVMul_H(&viewPos, (DMatrix *)&pModel->m_BackTransform, &pParams->m_Pos);

        int translucent = 0;
        if(pBsp->m_nPolies > 0 && (pBsp->m_ppPolies[0]->m_pSurface->m_Flags & ours_SurfaceTranslucent))
            translucent = 1;

        for(uint32 i=0; i < pBsp->m_nPolies; ++i)
        {
            WorldPoly_t *pPoly = pBsp->m_ppPolies[i];
            if(pPoly->m_pSurface->m_Flags & SURF_INVISIBLE)
                continue;

            if(translucent)
            {
                if(VEC_DOT(pPoly->m_pSurface->m_pPlane->m_Normal, viewPos)
                   - pPoly->m_pSurface->m_pPlane->m_Distance > 0.001f)
                    r_DrawWorldPoly(pPoly, translucent, 0);
                else
                    r_DrawWorldPoly(pPoly, translucent, 1);
            }
            else if(VEC_DOT(pPoly->m_pSurface->m_pPlane->m_Normal, viewPos)
                   - pPoly->m_pSurface->m_pPlane->m_Distance > 0.0001f)
                r_DrawWorldPoly(pPoly, translucent, 0);
        }

        ours_RestoreViewTransforms(pView, pFullTransform, &savedView, &savedFull);
    }
}
