// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, packaging macro and this commentary. d3d_GetPolyVertices, the vertex stream of a world polygon
// (the T-junction fixed set when FixTJunc is on), shared by the LT1 D3D world units as an external inline function.
//
// Evidence (d3d.ren 2.1, ICL 3.0 -O1 -Qip): the image's one out-of-line copy, 0x8f20, lies between dl_Insert 0x8f00 and
// r_SetCurrentTexture 0x8f60, d3d_ApplyGouraudPolyLights 0x9000 and d3d_ClipPolygon 0x9290, directly ahead of the
// panning-sky unit's own bodies (0x9430, 0x95a0): that unit's copies of inline functions, compiled in definition order
// and kept as the first instances in link order. The sky unit (0x1a448) and the other world passes call that copy
// (their own copies are discarded); none of them has a -Qip register entry for it, as an external inline function's
// copy keeps the plain stack entry.
// Packaging (OURS): consumer units include this header as is. D3D_WORLDPOLY_OUT_OF_LINE (d3d_clippoly.cpp, the present
// home of the kept copies until the panning-sky unit is recovered) emits it as an ordinary function. The includer
// provides WorldPoly (m_nVertices +0x40, m_nExtraVertices +0x42, m_Vertices +0x44) and the 0x18-byte SPolyVertex.
#ifndef __D3D_WORLDPOLY_VERTS_H__
#define __D3D_WORLDPOLY_VERTS_H__

#ifndef D3D_WORLDPOLY_FN
	#ifdef D3D_WORLDPOLY_OUT_OF_LINE
		#define D3D_WORLDPOLY_FN
	#else
		#define D3D_WORLDPOLY_FN inline
	#endif
#endif

extern int		g_CV_FixTJunc;		// 0x10052c58 "FixTJunc"

// The vertex list of a world polygon: the extra (T-junction fixed) set when FixTJunc is on.
D3D_WORLDPOLY_FN void d3d_GetPolyVertices(WorldPoly *pPoly, SPolyVertex **ppVertices, int *pnVertices)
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
