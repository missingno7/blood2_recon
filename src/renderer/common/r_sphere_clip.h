#ifndef R_SPHERE_CLIP_H
#define R_SPHERE_CLIP_H

#include "r_slots.h"
#include "d3d_clip_state.h"

// Clip flags for planes intersecting the sphere. Returns zero when it is outside a plane.
// Shogo Mac setupmodel.cpp. Blood II 2.1 d3d.ren 0x2a1c0 and soft.ren 0x1ac70.
inline int r_GetSphereClipMask(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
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

#endif
