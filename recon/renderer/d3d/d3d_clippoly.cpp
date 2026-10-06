// Blood II reconstruction -- LT1 Direct3D renderer: clip a TLVertex polygon against the view-frustum planes selected by
// a flag mask (d3d.ren 2.1 0x9290; called by 0xc840 with the global clip flags g_ClipFlags 0x10052554).
// OURS: written from the binary. The order of the planes and the flag bits (1 near, 4 left, 8 top, 0x10 right, 0x20
// bottom, 2 far) and the shape (a scratch output cursor, the polygon copied into locals, one clipper call per plane
// with the address of a distinct unused local) are those of the Talon dispatcher (AVP2-Reconstructed FUN_100264ad,
// SIBLING_SOURCE_GUIDED: LT2.2 adds a D3D-clipping early-out that LT1 does not have). The clippers are d3d_clip.cpp
// (seeded renderer_jupiter); the unit this function belongs to is not identified, it is compiled on its own (it has no
// register entry: its only caller is in another unit). Names are ours.
#include "r_common.h"

class TLVertex;

int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

// A world polygon (only what is used here; the layout of soft_device.cpp / docs/seed_pass/renderer.md A07).
struct SPolyVertex					// 0x18 bytes
{
	uint32		m_Unknown00[6];
};

struct WorldPoly
{
	uint32		m_Unknown00[16];
	WORD		m_nVertices;		// +0x40
	WORD		m_nExtraVertices;	// +0x42 (the FixTJunc vertex set follows the normal one)
	SPolyVertex	m_Vertices[1];		// +0x44
};

extern int		g_CV_FixTJunc;		// 0x10052c58 "FixTJunc"
extern TLVertex	*g_pClipVerts;		// 0x10052558 (ours: the scratch vertices the clippers write)

// The vertex list of a world polygon: the extra (T-junction fixed) set when FixTJunc is on.
void d3d_GetPolyVertices(WorldPoly *pPoly, SPolyVertex **ppVertices, int *pnVertices)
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

int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
{
	TLVertex *pVerts, *pOut;
	int nVerts;
	TLVertex *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !ClipNear((TLVertex*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((TLVertex*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((TLVertex*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((TLVertex*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((TLVertex*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((TLVertex*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}
