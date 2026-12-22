#ifndef R_LIT_POLYS_H
#define R_LIT_POLYS_H

// World polygons lit this frame and the banks of their light links. common_draw.cpp owns the storage; r_ProcessLight
// fills the list and r_ClearLitPolyList empties it.
#include "r_lighting.h"
#include "r_world_geometry.h"

struct StructBank_t;

struct LitPoly
{
	WorldPoly_t	*m_pPoly;					// +0x00
	LitPoly		*m_pNext;					// +0x04
};

extern int g_CV_DynamicLight;
extern StructBank_t g_LightLinkBank;			// d3d.ren 2.1 0x52aac: LightLink records.
extern StructBank_t g_LitPolyBank;			// d3d.ren 2.1 0x52a90: LitPoly records.
extern LitPoly *g_LitPolyHead;				// d3d.ren 2.1 0x52acc.

#endif
