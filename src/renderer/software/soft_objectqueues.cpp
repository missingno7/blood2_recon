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
