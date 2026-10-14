// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, packaging macros and this commentary. The six TLVertex frustum clippers (Jupiter polyclip.h body,
// LT1 form; binary-measured plane tests/intersections, formerly in d3d_clip.cpp) and the flag dispatcher d3d_ClipPolygon
// (formerly in d3d_clippoly.cpp) shared by the LT1 D3D renderer units.
//
// Evidence that these bodies were visible to their callers (not only declared):
//  - d3d.ren 2.1 (ICL 3.0 -Qip): 16 world/sky/sprite/model bodies contain the whole d3d_ClipPolygon expansion with all
//    six clippers inlined (g_nClipTests 0x100529f8 incremented six times per expansion; 0xe680 0x16a40 0x1a448
//    0x22ae4 0x2a360 0x2ce30 0x2e7f0 0x307b8 0x337a0 0x37b60 0x3b0a0 0x3c3f0 0x6d10 0x95a0 0xcb80 0x17dc0). The only
//    out-of-line clippers (0x40a0..0x4e30) follow the two model fallback bodies (0x1000, 0x26d0) that call them, and the
//    only out-of-line d3d_ClipPolygon (0x9290) calls them.
//  - SDK 24.2a d3d.ren (ICL 2.4): world bodies inline the d3d_ClipPolygon flag tests but call the clippers 0x97b0..
//    (e.g. 0xf5e0), so the clippers are only declared there (older revision).
//  - Compiling the same body with the clippers visible reproduces the 2.1 inline expansion; with them visible ICL also
//    inlines them into an out-of-line d3d_ClipPolygon, which 0x9290 does not -- that unit only declares them.
// Packaging (OURS): consumer units include this header as is; a unit with its own TLVertex view (d3d_draw.cpp) defines
// D3D_CLIPPER_UNIT_TLVERTEX first so 3d_ops.h is not pulled in. D3D_CLIPPER_OUT_OF_LINE (d3d_clip.cpp) emits the six
// clippers as ordinary functions for every image; D3D_CLIPPOLYGON_OUT_OF_LINE (d3d_clippoly.cpp) emits d3d_ClipPolygon
// and declares the clippers.
#ifndef __D3D_CLIPPER_H__
#define __D3D_CLIPPER_H__

class TLVertex;

extern float	g_NearZ;		// d3d.ren 0x100525e4 (SDK 24.2a 0x100485d4)
extern float	g_FarZ;			// d3d.ren 0x100525ec (SDK 24.2a 0x100485dc)
extern int		g_nClipTests;	// d3d.ren 0x100529f8: "Num Clip Tests: %d"
extern TLVertex	*g_pClipVerts;	// d3d.ren 0x10052558 (ours: the scratch vertices the clippers write)

#if defined(D3D_CLIPPER_OUT_OF_LINE)
	#define D3D_CLIPPER_BODIES
	#define D3D_CLIPPER_FN
#elif !defined(D3D_CLIPPOLYGON_OUT_OF_LINE) && !defined(D3D_SDK242)
	#define D3D_CLIPPER_BODIES
	#define D3D_CLIPPER_FN inline
#endif

#ifdef D3D_CLIPPER_BODIES

#include "basetypes_de.h"
#ifndef D3D_CLIPPER_UNIT_TLVERTEX
#include "3d_ops.h"
#endif

// Inside tests (point in camera space; the frustum planes are x = +-z, y = +-z).
#define NEARTEST(v)		(!((v).z < g_NearZ))
#define FARTEST(v)		(!((v).z > g_FarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

// Intersections: t along pt1 -> pt2, written into the output vertex's position.
#define DONEARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_NearZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_NearZ; \
	}

#define DOFARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_FarZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_FarZ; \
	}

#define DOLEFTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = -z; \
	}

#define DOTOPCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = z; \
	}

#define DORIGHTCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.x = z; \
	}

#define DOBOTTOMCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		float z; \
		t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		z = pt1.z + t * (pt2.z - pt1.z); \
		vOut.z = z; \
		vOut.y = -z; \
	}

#define T TLVertex

D3D_CLIPPER_FN int ClipNear(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST NEARTEST
	#define DOCLIP DONEARCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

D3D_CLIPPER_FN int ClipLeft(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST LEFTTEST
	#define DOCLIP DOLEFTCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

D3D_CLIPPER_FN int ClipTop(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST TOPTEST
	#define DOCLIP DOTOPCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

D3D_CLIPPER_FN int ClipRight(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST RIGHTTEST
	#define DOCLIP DORIGHTCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

D3D_CLIPPER_FN int ClipBottom(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST BOTTOMTEST
	#define DOCLIP DOBOTTOMCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

D3D_CLIPPER_FN int ClipFar(T *pUnused, T *&pVerts, int &nVerts, T *&pOut)
{
	++g_nClipTests;
	#define CLIPTEST FARTEST
	#define DOCLIP DOFARCLIP
	#include "polyclip.h"
	#undef CLIPTEST
	#undef DOCLIP
	return 1;
}

#undef T

#ifndef D3D_CLIPPER_OUT_OF_LINE
// Clip a line segment (two vertices, in place) against the frustum planes selected by a flag mask, in the dispatcher's
// plane order with the same tests and intersections: per plane, an end point outside is moved onto the plane toward the
// other one (ClipExtra for the rest of the vertex); both outside rejects the line. The inside case of the first point is
// tested first (native jumps to it; the outside case falls through); with the first point outside, the second point's
// inside case is the then-part (the line-system body's last plane falls through to the shared rejection, 0x25dd1,
// and jumps to the clip). OURS name and macro; evidence: the B2
// d3d.ren line-system body 0x24930 expands it with a constant full mask (ClipExtra 0x246a0, that unit's copy, is called
// at five of its twelve sites once the inline budget is spent) and model debug 0x26120 is its out-of-line copy (all
// twelve ClipExtra calls refused there, as in any inline function's copy).
#define CLIPLINESEGMENT(bit, TEST, DOCLIP) \
	if(flags & (bit)) \
	{ \
		if(TEST(pVerts[0].m_Vec)) \
		{ \
			if(!TEST(pVerts[1].m_Vec)) \
			{ \
				pOut = &pVerts[1]; \
				DOCLIP(pVerts[0].m_Vec, pVerts[1].m_Vec) \
				TLVertex::ClipExtra(&pVerts[0], &pVerts[1], pOut, t); \
			} \
		} \
		else \
		{ \
			if(TEST(pVerts[1].m_Vec)) \
			{ \
				pOut = &pVerts[0]; \
				DOCLIP(pVerts[0].m_Vec, pVerts[1].m_Vec) \
				TLVertex::ClipExtra(&pVerts[0], &pVerts[1], pOut, t); \
			} \
			else \
				return 0; \
		} \
	}

inline int ours_ClipLineSegment(TLVertex *pVerts, uint32 flags)
{
	TLVertex *pOut;
	float t;

	CLIPLINESEGMENT(1, NEARTEST, DONEARCLIP)
	CLIPLINESEGMENT(4, LEFTTEST, DOLEFTCLIP)
	CLIPLINESEGMENT(8, TOPTEST, DOTOPCLIP)
	CLIPLINESEGMENT(0x10, RIGHTTEST, DORIGHTCLIP)
	CLIPLINESEGMENT(0x20, BOTTOMTEST, DOBOTTOMCLIP)
	CLIPLINESEGMENT(2, FARTEST, DOFARCLIP)
	return 1;
}

#undef CLIPLINESEGMENT
#endif

#else

int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

#endif

#ifndef D3D_CLIPPER_OUT_OF_LINE

// Clip a polygon against the view-frustum planes selected by a flag mask (d3d.ren 2.1 0x9290 out of line). The order of
// the planes and the flag bits (1 near, 4 left, 8 top, 0x10 right, 0x20 bottom, 2 far) and the shape (a scratch output
// cursor, the polygon copied into locals, one clipper call per plane with the address of a distinct unused local) are
// those of the Talon dispatcher (AVP2-Reconstructed FUN_100264ad, SIBLING_SOURCE_GUIDED: LT2.2 adds a D3D-clipping
// early-out that LT1 does not have). Names are ours.
#ifdef D3D_CLIPPOLYGON_OUT_OF_LINE
int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
#endif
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

#endif

#endif
