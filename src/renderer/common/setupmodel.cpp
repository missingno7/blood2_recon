// Blood II reconstruction -- LT1 software renderer, model set-up unit (partial): the bounding-sphere test against the
// six view planes that yields a model's clip flags. soft.ren 2.1 0x1ac70 (ICL 3.0 -O2 -Qip). The d3d.ren 2.1 copy
// (0x2a1c0) is built with the particle-system unit it belongs to (recon/renderer/d3d/d3d_particles.cpp, where it is
// also inlined); the SDK 24.2a builds have no copy that matches (ICL 2.4 output differs; not searched further).
// OURS: written from the binary (the AVP2 seed setupmodel.cpp FUN_1000b63b is the same algorithm, paired
// NEAR_CODEGEN_ONLY 0.97 by the sweep). The plane pointer is stepped (indexing the array gives different code); the flag
// bits are the clip planes' (1 near, 2 far, 4 left, 8 top, 0x10 right, 0x20 bottom; d3d_clip.cpp). Name ours. The rest of
// this unit is not reconstructed yet.
#include "r_slots.h"

#define ALL_CLIP_FLAGS	0x3F

int d3d_GetSphereClipFlags(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
{
	int i;
	float dot;
	DPlane *pPlane;

	*pFlags = ALL_CLIP_FLAGS;
	pPlane = pPlanes;
	for(i=0; i < 6; i++)
	{
		dot = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;
		if(dot < -fRadius)
			return 0;
		else if(dot > fRadius)
			*pFlags &= ~(1 << i);
		++pPlane;
	}
	return 1;
}
