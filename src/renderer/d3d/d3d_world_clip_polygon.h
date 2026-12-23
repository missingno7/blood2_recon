#ifndef D3D_WORLD_CLIP_POLYGON_H
#define D3D_WORLD_CLIP_POLYGON_H

#include "d3d_clipper.h"

// Clip in frustum order before committing the new vertex pointer and count. Name is OURS.
static inline int r_ClipWorldPoly(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & (1 << CPLANE_NEAR_INDEX)) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	int count = nVerts;
	TLVertex *result = pVerts;
	*ppVerts = result;
	*pnVerts = count;
	return 1;
}

#endif
