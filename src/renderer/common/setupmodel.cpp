// Test the model sphere against the six view planes to produce clip flags. soft.ren 2.1 0x1ac70.
// Shogo Mac setupmodel.cpp contains the same sphere test (r_GetSphereClipMask).
// The plane pointer advances in clip-flag order.
#include "r_slots.h"
#include "d3d_clip_state.h"


int r_GetSphereClipMask(DVector *pPos, float fRadius, DPlane *pPlanes, DDWORD *pFlags)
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
