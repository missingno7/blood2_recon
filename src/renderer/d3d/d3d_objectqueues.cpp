// Blood II reconstruction -- LT1 Direct3D renderer: the per-frame object queues of the object-type modules: the
// PreFrame functions (empty the type's lists) and the ProcessObject functions (queue a visible object into one of the
// type's lists), the entries of the handler table g_ObjectHandlers (d3d.ren 2.1 0x1004e9a0, drawobjects.cpp):
// sprites 0x30580 / 0x305b0, world models 0x32c60 / 0x32c90, poly grids 0x2a240 / 0x2a270, line systems 0x247b0 /
// 0x247c0, models (ProcessObject only) 0x29b80. Each type lives in its own unit of d3d.ren together with its draw
// functions (not reconstructed yet); these entry points do not call into their units, so they are compiled here.
// OURS: written from the binary. The queue entries are 16-byte ObjectLinks from g_ObjectBank (common_init:
// sb_Init2(&g_ObjectBank, 16, 32, 128)) linked at the head of a DLink list (released AppHeaders dlink.h, StdLith
// struct_bank.h inlines). Names: the Jupiter handler function names (d3d_ProcessSprite, d3d_ProcessWorldModel,
// d3d_ProcessPolyGrid, d3d_ProcessLineSystem, d3d_ProcessModel); the PreFrame names and the lists ours.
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
	uint32		m_Unknown34[61];
	void		*m_pWorldData;			// +0x128 world models: the WorldData (its WorldBsp first)
	uint32		m_Unknown12c[5];
	void		*m_pModelData;			// +0x140 models
};

struct ObjectLink
{
	DLink		m_Link;					// m_pData = the link itself
	LTObject	*m_pObject;				// +0x0c
};

// What ProcessWorldModel looks at: the first polygon's surface flags (layout: soft_device.cpp, renderer.md A07).
struct QSurface		{ uint32 m_Unknown00[20]; uint32 m_Flags; };				// +0x50
struct QWorldPoly	{ uint32 m_Unknown00[4]; QSurface *m_pSurface; };			// +0x10
struct QWorldBsp	{ uint32 m_Unknown00[19]; QWorldPoly **m_Polies; uint32 m_nPolies; };	// +0x4c, +0x50

#define SURF_TRANSLUCENT	(1<<3)		// (ours: the surface flag that sends a world model to the translucent list)

extern StructBank	g_ObjectBank;			// 0x10052ad8 (common_init)
extern int			g_CV_DrawSprites;		// 0x1004e15c "DrawSprites"
extern int			g_CV_DrawPolyGrids;		// 0x1004e160 "DrawPolyGrids"
extern int			g_CV_DrawModels;		// 0x1004e180 "DrawModels"
extern int			g_CV_DrawLineSystems;	// 0x1004e184 "DrawLineSystems"
extern DLink		g_SpriteList;			// 0x100547b0
extern DLink		g_NoZSpriteList;		// 0x100547bc (FLAG_SPRITE_NOZ)
extern DLink		g_SolidWorldModelList;	// 0x100547d0
extern DLink		g_TranslucentWorldModelList;	// 0x100547dc
extern DLink		g_SolidPolyGridList;	// 0x10053700
extern DLink		g_TranslucentPolyGridList;	// 0x1005370c
extern DLink		g_LineSystemList;		// 0x100536c0
extern DLink		g_SolidModelList;		// 0x100523f0
extern DLink		g_TranslucentModelList;	// 0x100523e4

void d3d_SpritePreFrame()
{
	dl_TieOff(&g_SpriteList);
	dl_TieOff(&g_NoZSpriteList);
}

void d3d_ProcessSprite(LTObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawSprites)
	{
		pList = (pObject->m_Flags & FLAG_SPRITE_NOZ) ? &g_NoZSpriteList : &g_SpriteList;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}

void d3d_WorldModelPreFrame()
{
	dl_TieOff(&g_SolidWorldModelList);
	dl_TieOff(&g_TranslucentWorldModelList);
}

void d3d_ProcessWorldModel(LTObject *pObject)
{
	QWorldBsp *pBsp;
	ObjectLink *pLink;

	pBsp = *(QWorldBsp**)pObject->m_pWorldData;
	if(!pBsp->m_nPolies)
		return;

	pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
	pLink->m_pObject = pObject;
	pLink->m_Link.m_pData = pLink;
	if(pBsp->m_Polies[0]->m_pSurface->m_Flags & SURF_TRANSLUCENT)
		dl_Insert(&g_TranslucentWorldModelList, &pLink->m_Link);
	else
		dl_Insert(&g_SolidWorldModelList, &pLink->m_Link);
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

void d3d_LineSystemPreFrame()
{
	dl_TieOff(&g_LineSystemList);
}

void d3d_ProcessLineSystem(LTObject *pObject)
{
	ObjectLink *pLink;

	if(!g_CV_DrawLineSystems)
		return;

	pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
	pLink->m_pObject = pObject;
	pLink->m_Link.m_pData = pLink;
	dl_Insert(&g_LineSystemList, &pLink->m_Link);
}

void d3d_ProcessModel(LTObject *pObject)
{
	DLink *pList;
	ObjectLink *pLink;

	if(g_CV_DrawModels && pObject->m_pModelData)
	{
		pList = (pObject->m_ColorA == 255) ? &g_SolidModelList : &g_TranslucentModelList;

		pLink = (ObjectLink*)sb_Allocate(&g_ObjectBank);
		pLink->m_pObject = pObject;
		pLink->m_Link.m_pData = pLink;
		dl_Insert(pList, &pLink->m_Link);
	}
}
