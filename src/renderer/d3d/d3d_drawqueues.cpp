// Blood II reconstruction -- LT1 Direct3D renderer: the draw passes over the object queues of the models and particle
// systems (d3d.ren 2.1 0x29c10, 0x29cd0, 0x2a0b0; called from d3d_FlushObjectQueues, drawobjects.cpp): each entry's
// object is drawn and the ObjectLink goes back to g_ObjectDrawBank. Part of the unit 0x29b50-0x2a23f (the model /
// particle queue functions, the drawobjects driver and the sphere test); the per-object draw functions are in other
// units. OURS: written from the binary; released AppHeaders dlink.h / StdLith struct_bank.h inlines; names: the
// Jupiter pass names (d3d_DrawSolidModels ...), the per-object draw functions ours.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#include "d3d_render_states.h"

class DObject;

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
		r_DrawModel(pLink->m_pObject);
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
		r_DrawModel(pLink->m_pObject);
		sb_Free(&g_ObjectDrawBank, pLink);
	}

	dl_TieOff(&g_TranslucentModels);
}
