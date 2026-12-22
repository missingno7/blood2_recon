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


// The SDK software handler table has not been recovered.
#ifndef SOFT_SDK242
typedef char ObjectHandlerSize[(sizeof(ObjectHandler) == 20) ? 1 : -1];

extern void r_InitModelDraw();
extern void r_TermModelDraw();
extern void r_ModelPreFrame();
extern void d3d_ProcessModel(DObject *);
extern void d3d_ProcessWorldModel(DObject *);
extern void d3d_SpritePreFrame();
extern void d3d_ProcessSprite(DObject *);
extern void r_ProcessLight(DObject *);
extern void r_ParticlePreFrame();
extern void r_ProcessParticles(DObject *);
extern void r_InitPolyGridDraw(); // native B2 0x2cd40 / SDK 0x2a190.
extern void r_TermPolyGridDraw(); // native B2 0x2cd00 / SDK 0x2a150.
extern void d3d_PolyGridPreFrame();
extern void d3d_ProcessPolyGrid(DObject *);
#ifdef RENDERER_D3D
extern void d3d_WorldModelPreFrame();
extern void d3d_LineSystemPreFrame();
extern void d3d_ProcessLineSystem(DObject *);
#endif

// D3D 0x4e9a0 (SDK 0x44990), software 0x379e0. Software has no line systems.
ObjectHandler g_ObjectHandlers[NUM_OBJECTTYPES] =
{
    { 0, 0, 0, 0, 0 },
    { r_InitModelDraw, r_TermModelDraw, 0, r_ModelPreFrame, d3d_ProcessModel },
#ifdef RENDERER_D3D
    { 0, 0, 0, d3d_WorldModelPreFrame, d3d_ProcessWorldModel },
#else
    { 0, 0, 0, 0, d3d_ProcessWorldModel },
#endif
    { 0, 0, 0, d3d_SpritePreFrame, d3d_ProcessSprite },
    { 0, 0, 0, 0, r_ProcessLight },
    { 0, 0, 0, 0, 0 },
    { 0, 0, 0, r_ParticlePreFrame, r_ProcessParticles },
    { r_InitPolyGridDraw, r_TermPolyGridDraw, 0, d3d_PolyGridPreFrame, d3d_ProcessPolyGrid },
#ifdef RENDERER_D3D
    { 0, 0, 0, d3d_LineSystemPreFrame, d3d_ProcessLineSystem },
#else
    { 0, 0, 0, 0, 0 },
#endif
    { 0, 0, 0, 0, d3d_ProcessWorldModel }
};
#endif

#ifdef RENDERER_SOFT
// Software polygrid and particle names from the Shogo renderer.
void r_DrawSolidSprites();			// soft.ren 0x10021900 (sprite lists 0x1005c1d0 / 0x1005c1dc)
void r_DrawSolidModels();					// soft.ren 0x10015f10
void r_DrawTranslucentSprites();		// soft.ren 0x10021990
#else
void d3d_DrawSolidModels();				// d3d.ren 0x10029c10
void d3d_DrawSolidWorldModels();		// d3d.ren 0x10035110
void d3d_DrawTranslucentModels();		// d3d.ren 0x10029cd0
void r_DrawLineSystems();				// d3d.ren 0x10024830
void d3d_DrawTranslucentWorldModels();	// d3d.ren 0x10035fa0
void d3d_DrawSprites();					// d3d.ren 0x10030630
#endif

void r_TermObjectModules()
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

void r_FlushObjectQueues()
{
#ifdef RENDERER_SOFT
	r_DrawSolidSprites();
	r_DrawSolidModels();
	r_DrawSolidPolyGrids();
	r_DrawTranslucentSprites();
	r_DrawTranslucentParticles();
	r_DrawTranslucentPolyGrids();
#else
	g_pStruct->UnknownFunc_5();
	d3d_DrawSolidModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawSolidWorldModels();
	g_pStruct->UnknownFunc_5();
	r_DrawSolidPolyGrids();

	g_pStruct->UnknownFunc_5();
	d3d_SetTranslucentObjectStates();
	d3d_DrawTranslucentModels();
	g_pStruct->UnknownFunc_5();
	r_DrawTranslucentParticles();
	g_pStruct->UnknownFunc_5();
	r_DrawTranslucentPolyGrids();
	g_pStruct->UnknownFunc_5();
	r_DrawLineSystems();
	g_pStruct->UnknownFunc_5();
	d3d_DrawTranslucentWorldModels();
	g_pStruct->UnknownFunc_5();
	d3d_DrawSprites();
	d3d_UnsetTranslucentObjectStates(true);
#endif
}

void r_InitObjectQueues()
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

void r_InitObjectModules()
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
