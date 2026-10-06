// Blood II reconstruction -- LT1 Direct3D renderer: the draw passes over the object queues of the models and particle
// systems (d3d.ren 2.1 0x29c10, 0x29cd0, 0x2a0b0; called from d3d_FlushObjectQueues, drawobjects.cpp): each entry's
// object is drawn and the ObjectLink goes back to g_ObjectBank. Part of the unit 0x29b50-0x2a23f (the model /
// particle queue functions, the drawobjects driver and the sphere test); the per-object draw functions are in other
// units. OURS: written from the binary; released AppHeaders dlink.h / StdLith struct_bank.h inlines; names: the
// Jupiter pass names (d3d_DrawSolidModels ...), the per-object draw functions ours.
#include "r_slots.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Free

// (ours: the device is re-read for every call, as in the binary; the d3d_init.cpp macros)
#define SETRS(state, value)				g_pD3DDevice->SetRenderState(state, value)

struct LTObject;

struct ObjectLink
{
	DLink		m_Link;					// m_pData = the link itself
	LTObject	*m_pObject;				// +0x0c
};

extern StructBank	g_ObjectBank;			// 0x10052ad8 (common_init)
extern DLink		g_SolidModelList;		// 0x100523f0 (d3d_objectqueues.cpp)
extern DLink		g_TranslucentModelList;	// 0x100523e4
extern DLink		g_ParticleSystemList;	// 0x100536ec

void d3d_DrawModel(LTObject *pObject);				// 0x10012670 (ours)
void d3d_DrawParticleSystem(LTObject *pObject);		// 0x1000aef0 (ours)

void d3d_DrawSolidModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_SolidModelList.m_pNext == &g_SolidModelList)
		return;

	SETRS(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
	SETRS(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);

	for(pCur=g_SolidModelList.m_pNext; pCur != &g_SolidModelList; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		d3d_DrawModel(pLink->m_pObject);
		sb_Free(&g_ObjectBank, pLink);
	}

	dl_TieOff(&g_SolidModelList);
}

void d3d_DrawTranslucentModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_TranslucentModelList.m_pNext == &g_TranslucentModelList)
		return;

	for(pCur=g_TranslucentModelList.m_pNext; pCur != &g_TranslucentModelList; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		d3d_DrawModel(pLink->m_pObject);
		sb_Free(&g_ObjectBank, pLink);
	}

	dl_TieOff(&g_TranslucentModelList);
}

void d3d_DrawParticleSystems()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	if(g_ParticleSystemList.m_pNext != &g_ParticleSystemList)
	{
		for(pCur=g_ParticleSystemList.m_pNext; pCur != &g_ParticleSystemList; pCur=pNext)
		{
			pLink = (ObjectLink*)pCur->m_pData;
			pNext = pCur->m_pNext;
			d3d_DrawParticleSystem(pLink->m_pObject);
			sb_Free(&g_ObjectBank, pLink);
		}
	}
}
