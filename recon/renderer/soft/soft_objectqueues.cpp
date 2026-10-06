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
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate

// The object header fields used here (docs/seed_pass/renderer.md A10; names ours).
struct LTObject
{
	uint32		m_Unknown00[10];
	uint32		m_Flags;				// +0x28 FLAG_*
	uint32		m_Unknown2c;
	uint8		m_ColorR, m_ColorG, m_ColorB, m_ColorA;	// +0x30
	uint32		m_Unknown34[67];
	void		*m_pModelData;			// +0x140 models
};

struct ObjectLink
{
	DLink		m_Link;					// m_pData = the link itself
	LTObject	*m_pObject;				// +0x0c
};

extern StructBank	g_ObjectBank;			// 0x1003b978 (common_init)
extern StructBank	g_WorldModelBank;		// 0x1003b914 (ours: 12-byte links, set up with the draw pools)
extern int			g_CV_DrawSprites;		// 0x1003714c "DrawSprites"
extern int			g_CV_DrawPolyGrids;		// 0x10037150 "DrawPolyGrids"
extern int			g_CV_DrawModels;		// 0x10037170 "DrawModels"
extern DLink		g_ChromaKeySpriteList;	// 0x1005c1d0 (FLAG_SPRITECHROMAKEY)
extern DLink		g_SpriteList;			// 0x1005c1dc
extern DLink		g_SolidPolyGridList;	// 0x1005bf10
extern DLink		g_TranslucentPolyGridList;	// 0x1005bf1c
extern DLink		g_ParticleSystemList;	// 0x1005bef8
extern DLink		g_ModelList;			// 0x1003cfd0
extern DLink		g_WorldModelList;		// 0x1005c1f0

void d3d_DrawModel(LTObject *pObject);		// 0x10010c60 (ours)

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

	if(g_CV_DrawModels && pObject->m_pModelData)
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

	pLink = (DLink*)sb_Allocate(&g_WorldModelBank);
	if(!pLink)
		return;

	pLink->m_pData = pObject;
	dl_Insert(&g_WorldModelList, pLink);
}

// The draw pass of the model queue (d3d_FlushObjectQueues, drawobjects.cpp; soft.ren 2.1 0x15f10): the software
// renderer draws every queued model and gives the links back to the bank.
void d3d_DrawModels()
{
	DLink *pCur, *pNext;
	ObjectLink *pLink;

	for(pCur=g_ModelList.m_pNext; pCur != &g_ModelList; pCur=pNext)
	{
		pLink = (ObjectLink*)pCur->m_pData;
		pNext = pCur->m_pNext;
		d3d_DrawModel(pLink->m_pObject);
		sb_Free(&g_ObjectBank, pLink);
	}

	dl_TieOff(&g_ModelList);
}
