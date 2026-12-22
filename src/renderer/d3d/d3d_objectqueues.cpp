// Per-frame queues of the object types (entries of g_ObjectHandlers, d3d.ren 2.1 0x1004e9a0): PreFrame empties the
// lists, Process queues a visible object (ObjectLink from g_ObjectDrawBank) into the solid, translucent or no-Z list.
// Sprites 0x30580/0x305b0, world models 0x32c60/0x32c90, poly grids 0x2a240/0x2a270, line systems 0x247b0/0x247c0,
// models 0x29b80. Handler names are Jupiter's; PreFrame and list names are ours.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate
#include "r_dynamic_light.h"
#include "r_world_bsp.h"
#include "r_world_geometry.h"
#include "r_world_model.h"
#include "r_model.h"

extern int			g_CV_DrawLineSystems;	// 0x1004e184 "DrawLineSystems"
extern DLink		g_LineSystems;		// 0x100536c0

void d3d_SpritePreFrame()
{
	dl_TieOff(&g_TranslucentSprites);
	dl_TieOff(&g_NoZSprites);
}

void d3d_ProcessSprite(DObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawSprites)
	{
		pList = (pObject->m_Flags & FLAG_SPRITE_NOZ) ? &g_NoZSprites : &g_TranslucentSprites;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_WorldModelPreFrame()
{
	dl_TieOff(&g_SolidWorldModels);
	dl_TieOff(&g_TranslucentWorldModels);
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

void d3d_PolyGridPreFrame()
{
	dl_TieOff(&g_SolidPolyGrids);
	dl_TieOff(&g_TranslucentPolyGrids);
}

void d3d_ProcessPolyGrid(DObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawPolyGrids)
	{
		pList = (pObject->m_ColorA == 255) ? &g_SolidPolyGrids : &g_TranslucentPolyGrids;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_LineSystemPreFrame()
{
	dl_TieOff(&g_LineSystems);
}

void d3d_ProcessLineSystem(DObject *pObject)
{
	ObjectLink *pLink;

	if(!g_CV_DrawLineSystems)
		return;

	pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
	pLink->m_pObject = pObject;
	pLink->m_Link.m_pData = pLink;
	dl_Insert(&g_LineSystems, &pLink->m_Link);
}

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
