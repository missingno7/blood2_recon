// r_GetPolyVertices: a world polygon's vertex list, the T-junction-fixed set when FixTJunc is on. Shared as an inline
// function by the world units; the one kept copy is d3d.ren 2.1 0x8f20 (panning-sky unit).
#ifndef __D3D_WORLDPOLY_VERTS_H__
#define __D3D_WORLDPOLY_VERTS_H__

#include "r_console_vars.h"

// The vertex list of a world polygon: the extra (T-junction fixed) set when FixTJunc is on.
inline void r_GetPolyVertices(WorldPoly_t *pPoly, SPolyVertex **ppVertices, int *pnVertices)
{
	if(g_CV_FixTJunc)
	{
		*ppVertices = &pPoly->m_Vertices[pPoly->m_nVertices];
		*pnVertices = pPoly->m_nExtraVertices;
	}
	else
	{
		*ppVertices = pPoly->m_Vertices;
		*pnVertices = pPoly->m_nVertices;
	}
}

#endif
