// The software renderer's model and world-model queues. soft_model.cpp follows the model functions in the original
// (soft.ren 0x15e90, 0x15f10; Shogo Mac soft_drawparticles.cpp contains r_DrawSolidModels).
// Software world models use bare links. Shogo Mac soft_tagnodes.cpp contains the world-model queue and draw pass.
#include "r_slots.h"
#include "r_console_vars.h"
#include "r_object_types.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate
#include "r_model.h"
#include "r_dynamic_light.h"
#include "r_world_bsp.h"
#include "r_world_model.h"
#include "r_world_geometry.h"
#include "d3d_clip_state.h"
#include "matrix_ops.h"

DLink g_worldModelRootNode;

void d3d_ProcessModel(DObject *pObject)
{
	ObjectLink *pLink;

	if(g_CV_DrawModels && ((ModelInstance_t *)pObject)->m_AnimTracker.m_pModel)
	{
		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(&g_SolidModels, &pLink->m_Link);
	}
}

// The draw pass of the model queue (r_FlushObjectQueues, drawobjects.cpp; soft.ren 2.1 0x15f10): the software
// renderer draws every queued model and gives the links back to the bank.
void r_DrawSolidModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	for(pCur=g_SolidModels.m_pNext; pCur != &g_SolidModels; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		r_DrawModel((ModelInstance_t *)pLink->m_pObject);
		sb_Free(&g_ObjectDrawBank, pLink);
	}

	dl_TieOff(&g_SolidModels);
}

void d3d_ProcessWorldModel(DObject *pObject)
{
	DLink *pLink;

	pLink = (DLink*)sb_Allocate(&g_DLinkBank);
	if(!pLink)
		return;

	pLink->m_pData = pObject;
	dl_Insert(&g_worldModelRootNode, pLink);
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
    const uint32 SURF_TRANSLUCENT = 1 << 3; // OURS name
    DMatrix savedView, savedFull;
    DVector viewPos;
    DMatrix *pView = &g_ViewParams.m_mView;
    DMatrix *pFullTransform = &g_ViewParams.m_FullTransform;

    g_ClipMask = 0x3f;
    for(DLink *pLink = g_worldModelRootNode.m_pNext; pLink != &g_worldModelRootNode; pLink = pLink->m_pNext)
    {
        WorldModelInstance_t *pModel = (WorldModelInstance_t *)pLink->m_pData;
        WorldBsp_t *pBsp = pModel->m_pWorldData->m_pOriginalBsp;

        savedView = *pView;
        savedFull = *pFullTransform;

        // Mac 0x167bc..0x167e8 uses one ViewParams_t base for both MatMul
        // calls and MatVMul_H. The second product consumes the new view.
        ViewParams_t *pParams = &g_ViewParams;
        MatMul(&pParams->m_mView, &savedView, &pModel->m_Transform);
        MatMul(&pParams->m_FullTransform, &pParams->m_DeviceTimesProjection, &pParams->m_mView);
        MatVMul_H(&viewPos, &pModel->m_BackTransform, &pParams->m_Pos);

        int translucent = 0;
        if(pBsp->m_nPolies > 0 && (pBsp->m_Polies[0]->m_pSurface->m_Flags & SURF_TRANSLUCENT))
            translucent = 1;

        for(uint32 i=0; i < pBsp->m_nPolies; ++i)
        {
            WorldPoly_t *pPoly = pBsp->m_Polies[i];
            if(pPoly->m_pSurface->m_Flags & SURF_INVISIBLE)
                continue;

            if(translucent)
            {
                if(VEC_DOT(pPoly->m_pSurface->m_pPlane->m_Normal, viewPos)
                   - pPoly->m_pSurface->m_pPlane->m_Dist > 0.001f)
                    r_DrawWorldPoly(pPoly, translucent, 0);
                else
                    r_DrawWorldPoly(pPoly, translucent, 1);
            }
            else if(VEC_DOT(pPoly->m_pSurface->m_pPlane->m_Normal, viewPos)
                   - pPoly->m_pSurface->m_pPlane->m_Dist > 0.0001f)
                r_DrawWorldPoly(pPoly, translucent, 0);
        }

        ours_RestoreViewTransforms(pView, pFullTransform, &savedView, &savedFull);
    }
}

void r_TermWorldModelList()
{
    DLink *link, *next;
    for(link=g_worldModelRootNode.m_pNext; link != &g_worldModelRootNode; link=next)
    {
        next=link->m_pNext;
        sb_Free(&g_DLinkBank, link);
    }
    g_worldModelRootNode.m_pPrev = g_worldModelRootNode.m_pNext = &g_worldModelRootNode;
}

// Shogo soft.ren list lifecycle. The software list stores bare DLinks.
void r_InitWorldModelList()
{
    dl_TieOff(&g_worldModelRootNode);
}
