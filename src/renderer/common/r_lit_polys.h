#ifndef R_LIT_POLYS_H
#define R_LIT_POLYS_H

// World polygons lit this frame and the banks of their light links. common_draw.cpp owns the storage; r_ProcessLight
// fills the list and r_ClearLitPolyList empties it.
#include "r_lighting.h"
#include "r_world_geometry.h"

struct StructBank_t;

struct LitPoly_t
{
	WorldPoly_t	*m_pPoly;					// +0x00
	LitPoly_t		*m_pNext;					// +0x04
};

extern int g_CV_DynamicLight;
extern StructBank_t g_LightLinkBank;			// d3d.ren 2.1 0x52aac: LightLink records.
extern StructBank_t g_LitPolyBank;			// d3d.ren 2.1 0x52a90: LitPoly_t records.
extern LitPoly_t *g_LitPolyHead;				// d3d.ren 2.1 0x52acc.

void	r_ClearLitPolyList();  // 0x100134c0
void	r_InitLitPolyList();  // 0x100135b0

#endif
