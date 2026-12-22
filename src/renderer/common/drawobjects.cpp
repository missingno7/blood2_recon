// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (runtime/render_a/src/sys/d3d/drawobjects.cpp). See docs/licensing.md.
// Blood II reconstruction -- LT1 renderers: the object-type module table driver (d3d.ren 2.1 0x29d40-0x29e60, soft.ren
// 2.1 0x199b0-0x19a70, LithTech SDK 24.2a d3d.ren 0x27d30-0x27e60, soft.ren 0x18890-0x18960): module init/term, the
// per-frame queue reset and the draw of the queued objects. SIBLING_SOURCE_GUIDED: the Jupiter runtime/render_a
// drawobjects.cpp functions of the same names (LT1 form: a 20-byte handler entry without the visibility flag and the
// dims callback, ten object types, the type-specific draw passes called directly; d3d.ren announces each pass to the
// engine through RenderStruct+0x30). Names of the draw passes are ours (Jupiter names, assigned by the object list each
// one draws: the lists the type's ProcessObject function fills, d3d.ren handler table 0x1004e9a0, soft.ren 0x100379e0).
#include "r_slots.h"
#include "r_object_types.h"
#include "r_object_queues.h"


struct LTObject;

#ifdef RENDERER_SOFT
void r_DrawTranslucentParticles();
#define d3d_DrawParticleSystems r_DrawTranslucentParticles
// Software polygrid and particle names from the Shogo renderer.
void r_DrawSolidPolyGrids();
void r_DrawTranslucentPolyGrids();
#define d3d_DrawSolidPolyGrids r_DrawSolidPolyGrids
#define d3d_DrawTranslucentPolyGrids r_DrawTranslucentPolyGrids
void d3d_DrawSolidSprites();			// soft.ren 0x10021900 (sprite lists 0x1005c1d0 / 0x1005c1dc)
void d3d_DrawModels();					// soft.ren 0x10015f10
void d3d_DrawTranslucentSprites();		// soft.ren 0x10021990
#else
void d3d_DrawSolidModels();				// d3d.ren 0x10029c10
void d3d_DrawSolidWorldModels();		// d3d.ren 0x10035110
void d3d_DrawTranslucentModels();		// d3d.ren 0x10029cd0
void r_DrawLineSystems();				// d3d.ren 0x10024830
void d3d_DrawTranslucentWorldModels();	// d3d.ren 0x10035fa0
void d3d_DrawSprites();					// d3d.ren 0x10030630
#endif

void d3d_TermObjectModules()
{
	uint32 i;

	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		if(g_ObjectHandlers[i].m_ModuleTerm && g_ObjectHandlers[i].m_bModuleInitted)
		{
			g_ObjectHandlers[i].m_ModuleTerm();
		}
		
		g_ObjectHandlers[i].m_bModuleInitted = false;
	}
}

void d3d_FlushObjectQueues()
{
#ifdef RENDERER_SOFT
	d3d_DrawSolidSprites();
	d3d_DrawModels();
	d3d_DrawSolidPolyGrids();
	d3d_DrawTranslucentSprites();
	d3d_DrawParticleSystems();
	d3d_DrawTranslucentPolyGrids();
#else
	g_pStruct->UnknownFunc_5();
	d3d_DrawSolidModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawSolidWorldModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawSolidPolyGrids();

	g_pStruct->UnknownFunc_5();
	d3d_SetTranslucentObjectStates();
	d3d_DrawTranslucentModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawParticleSystems();
	g_pStruct->UnknownFunc_5();
	d3d_DrawTranslucentPolyGrids();
	g_pStruct->UnknownFunc_5();
	r_DrawLineSystems();
	g_pStruct->UnknownFunc_5();
	d3d_DrawTranslucentWorldModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawSprites();
	d3d_UnsetTranslucentObjectStates(true);
#endif
}

void d3d_InitObjectQueues()
{
	int i;

	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		if(g_ObjectHandlers[i].m_PreFrameFn)
		{
			g_ObjectHandlers[i].m_PreFrameFn();
		}
	}
}

void d3d_InitObjectModules()
{
	uint32 i;

	for(i=0; i < NUM_OBJECTTYPES; i++)
	{
		if(g_ObjectHandlers[i].m_ModuleInit)
		{
			g_ObjectHandlers[i].m_ModuleInit();
			}
		
		g_ObjectHandlers[i].m_bModuleInitted = true;
		}
	}
