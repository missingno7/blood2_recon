// Draw passes over the model queues (d3d.ren 2.1 0x29c10, 0x29cd0), called by r_FlushObjectQueues: draw each object
// with r_DrawModel and give the ObjectLink back to g_ObjectDrawBank. Pass names are Jupiter's.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#include "d3d_render_states.h"


#include "r_console_vars.h"
#include "r_model.h"

void d3d_ProcessModel(DObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawModels && ((ModelInstance_t *)pObject)->m_AnimTracker.m_pModel)
	{
		pList = (pObject->m_ColorA == 255) ? &g_SolidModels : &g_TranslucentModels;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_DrawSolidModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_SolidModels.m_pNext == &g_SolidModels)
		return;

	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);

	for(pCur=g_SolidModels.m_pNext; pCur != &g_SolidModels; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		r_DrawModel((ModelInstance_t *)pLink->m_pObject);
		sb_Free(&g_ObjectDrawBank, pLink);
	}

	dl_TieOff(&g_SolidModels);
}

void d3d_DrawTranslucentModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_TranslucentModels.m_pNext == &g_TranslucentModels)
		return;

	for(pCur=g_TranslucentModels.m_pNext; pCur != &g_TranslucentModels; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		r_DrawModel((ModelInstance_t *)pLink->m_pObject);
		sb_Free(&g_ObjectDrawBank, pLink);
	}

	dl_TieOff(&g_TranslucentModels);
}
