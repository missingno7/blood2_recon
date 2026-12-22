// Blood II reconstruction -- LT1 Direct3D renderer: the per-frame object queues of the object-type modules: the
// PreFrame functions (empty the type's lists) and the ProcessObject functions (queue a visible object into one of the
// type's lists), the entries of the handler table g_ObjectHandlers (d3d.ren 2.1 0x1004e9a0, drawobjects.cpp):
// sprites 0x30580 / 0x305b0, world models 0x32c60 / 0x32c90, poly grids 0x2a240 / 0x2a270, line systems 0x247b0 /
// 0x247c0, models (ProcessObject only) 0x29b80. Each type lives in its own unit of d3d.ren together with its draw
// functions (not reconstructed yet); these entry points do not call into their units, so they are compiled here.
// OURS: written from the binary. The queue entries are 16-byte ObjectLinks from g_ObjectDrawBank (common_init:
// sb_Init2(&g_ObjectDrawBank, 16, 32, 128)) linked at the head of a DLink list (released AppHeaders dlink.h, StdLith
// struct_bank.h inlines). Names: the Jupiter handler function names (d3d_ProcessSprite, d3d_ProcessWorldModel,
// d3d_ProcessPolyGrid, d3d_ProcessLineSystem, d3d_ProcessModel); the PreFrame names and the lists ours.
#include "r_slots.h"
#include "r_object_types.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#define ASSERT(exp)		// release build
#include "struct_bank.h"	// released StdLith header (Misc): sb_Allocate
#include "r_dynamic_light.h"

// The object header fields used here (docs/seed_pass/renderer.md A10; names ours).

// What ProcessWorldModel looks at: the first polygon's surface flags (layout: soft_device.cpp, renderer.md A07).
struct QSurface		{ uint32 m_Unknown00[20]; uint32 m_Flags; };				// +0x50
struct QWorldPoly	{ uint32 m_Unknown00[4]; QSurface *m_pSurface; };			// +0x10
struct QWorldBsp	{ uint32 m_Unknown00[19]; QWorldPoly **m_Polies; uint32 m_nPolies; };	// +0x4c, +0x50

#define SURF_TRANSLUCENT	(1<<3)		// (ours: the surface flag that sends a world model to the translucent list)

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
	QWorldBsp *pBsp;
	ObjectLink *pLink;

	pBsp = *(QWorldBsp**)*(void **)((uint8 *)pObject + 0x128);
	if(!pBsp->m_nPolies)
		return;

	pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
	pLink->m_pObject = pObject;
	pLink->m_Link.m_pData = pLink;
	if(pBsp->m_Polies[0]->m_pSurface->m_Flags & SURF_TRANSLUCENT)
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

	if(g_CV_DrawModels && *(void **)((uint8 *)pObject + 0x140))
	{
		pList = (pObject->m_ColorA == 255) ? &g_SolidModels : &g_TranslucentModels;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectDrawBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}
