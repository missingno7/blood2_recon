// r_GetPolyVertices: a world polygon's vertex list, the T-junction-fixed set when FixTJunc is on. Shared as an inline
// function by the world units; the one kept copy is d3d.ren 2.1 0x8f20 (panning-sky unit).
// D3D_WORLDPOLY_OUT_OF_LINE (d3d_clippoly.cpp) emits it as an ordinary function. Header name and macro are OURS.
#ifndef __D3D_WORLDPOLY_VERTS_H__
#define __D3D_WORLDPOLY_VERTS_H__

#include "r_console_vars.h"

#ifndef D3D_WORLDPOLY_FN
	#ifdef D3D_WORLDPOLY_OUT_OF_LINE
		#define D3D_WORLDPOLY_FN
	#else
		#define D3D_WORLDPOLY_FN inline
	#endif
#endif


// The vertex list of a world polygon: the extra (T-junction fixed) set when FixTJunc is on.
D3D_WORLDPOLY_FN void r_GetPolyVertices(WorldPoly_t *pPoly, SPolyVertex **ppVertices, int *pnVertices)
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
