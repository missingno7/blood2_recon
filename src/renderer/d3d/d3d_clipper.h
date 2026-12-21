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
//    (e.g. 0xf5e0). OURS: D3D_CLIPPER_SDK_TEMPLATES enables the template copies evidenced by the SDK
//    sky unit's pool. The other SDK users retain their declarations pending separate unit evidence.
//  - Compiling the same body with the clippers visible reproduces the 2.1 inline expansion; with them visible ICL also
//    inlines them into an out-of-line d3d_ClipPolygon, which 0x9290 does not -- that unit only declares them.
// Packaging (OURS): consumer units include this header as is; a unit with its own TLVertex view (d3d_draw.cpp) defines
// D3D_CLIPPER_UNIT_TLVERTEX first so 3d_ops.h is not pulled in. D3D_CLIPPER_OUT_OF_LINE (d3d_clip.cpp) emits the six
// clippers as ordinary functions for the SDK images; D3D_CLIPPOLYGON_OUT_OF_LINE (d3d_clippoly.cpp) emits d3d_ClipPolygon
// and declares the clippers.
#ifndef __D3D_CLIPPER_H__
#define __D3D_CLIPPER_H__

class TLVertex;

extern int		g_nClipTests;	// d3d.ren 0x100529f8: "Num Clip Tests: %d"
extern TLVertex	*g_pClipVerts;	// d3d.ren 0x10052558 (ours: the scratch vertices the clippers write)

// Retail identity recovery (lane sol-twins): DoClip<C,TLVertex> is the native
// unit-A form, from Johnson Engine Tools/shared/engine/3d_ops.h, LT1 plane math.
// SDK 24.2a keeps plain ClipNear..ClipFar. Line-only consumers use d3d_line_clipper.h.
#if defined(D3D_CLIPPER_OUT_OF_LINE)
    #define D3D_CLIPPER_BODIES
    #define D3D_CLIPPER_FN
#elif defined(D3D_CLIPPER_SDK_TEMPLATES)
    #define D3D_CLIPPER_BODIES
    #define D3D_CLIPPER_FN template<class T>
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
#define NEARTEST(v)		(!((v).z < g_ViewParams.m_NearZ))
#define FARTEST(v)		(!((v).z > g_ViewParams.m_ClipFarZ))
#define LEFTTEST(v)		(!(-(v).z >= (v).x))
#define TOPTEST(v)		(!((v).y >= (v).z))
#define RIGHTTEST(v)	(!((v).x >= (v).z))
#define BOTTOMTEST(v)	(!(-(v).z >= (v).y))

// Intersections: t along pt1 -> pt2, written into the output vertex's position.
#define DONEARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_ViewParams.m_NearZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_ViewParams.m_NearZ; \
	}

#define DOFARCLIP(pt1, pt2) \
	{ \
		DVector &vOut = pOut->m_Vec; \
		t = (g_ViewParams.m_ClipFarZ - pt1.z) / (pt2.z - pt1.z); \
		vOut.x = pt1.x + t * (pt2.x - pt1.x); \
		vOut.y = pt1.y + t * (pt2.y - pt1.y); \
		vOut.z = g_ViewParams.m_ClipFarZ; \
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

#ifdef D3D_SDK242
#ifndef D3D_CLIPPER_SDK_TEMPLATES
#define T TLVertex
#endif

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

#ifndef D3D_CLIPPER_SDK_TEMPLATES
#undef T
#endif

#else
class NearZClip
{
public:
	static int Test(DVector &pt) { return NEARTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = (g_ViewParams.m_NearZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_ViewParams.m_NearZ;
		return t;
	}
};

class LeftClip
{
public:
	static int Test(DVector &pt) { return LEFTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.x = -z;
		return t;
	}
};

class TopClip
{
public:
	static int Test(DVector &pt) { return TOPTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.y = z;
		return t;
	}
};

class RightClip
{
public:
	static int Test(DVector &pt) { return RIGHTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.x = z;
		return t;
	}
};

class BottomClip
{
public:
	static int Test(DVector &pt) { return BOTTOMTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float z;
		float t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		z = pt1.z + t * (pt2.z - pt1.z);
		out.z = z;
		out.y = -z;
		return t;
	}
};

class FarZClip
{
public:
	static int Test(DVector &pt) { return FARTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = (g_ViewParams.m_ClipFarZ - pt1.z) / (pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = g_ViewParams.m_ClipFarZ;
		return t;
	}
};

template<class C, class V>
int DoClip(C &clipper, V* &pVerts, int &nVerts, V* &pOut)
{
	int bInside[50], *pInside;
	int nInside = 0;
	V *pPrev, *pCur, *pEnd, *pOldOut;
	int iPrev, iCur;
	float t;

	++g_nClipTests;
	pCur = pVerts;
	pEnd = pCur + nVerts;
	pInside = bInside;
	while(pCur != pEnd)
	{
		*pInside = clipper.Test(pCur->m_Vec);
		nInside += *pInside;
		++pInside;
		++pCur;
	}
	if(nInside == 0)
		return 0;
	else if(nInside != nVerts)
	{
		pOldOut = pOut;
		iPrev = nVerts - 1;
		pPrev = pVerts + iPrev;
		for(iCur=0; iCur < nVerts; iCur++)
		{
			pCur = pVerts + iCur;
			if(bInside[iPrev])
				*pOut++ = *pPrev;
			if(bInside[iPrev] != bInside[iCur])
			{
				t = clipper.Clip(pPrev->m_Vec, pCur->m_Vec, pOut->m_Vec);
				V::ClipExtra(pPrev, pCur, pOut, t);
				++pOut;
			}
			iPrev = iCur;
			pPrev = pCur;
		}
		nVerts = pOut - pOldOut;
		pVerts = pOldOut;
		pOut += nVerts;
	}
	return 1;
}

#endif

#else

#ifdef D3D_SDK242
int ClipNear(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipLeft(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipTop(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipRight(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipBottom(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);
int ClipFar(TLVertex *pUnused, TLVertex *&pVerts, int &nVerts, TLVertex *&pOut);

#else
class NearZClip {};
class LeftClip {};
class TopClip {};
class RightClip {};
class BottomClip {};
class FarZClip {};
template<class C, class V>
int DoClip(C &clipper, V* &pVerts, int &nVerts, V* &pOut);

#endif

#endif

#ifndef D3D_CLIPPER_OUT_OF_LINE

#ifdef D3D_SDK242
// Clip a polygon against the view-frustum planes selected by a flag mask (d3d.ren 2.1 0x9290 out of line). The order of
// the planes and the flag bits (1 near, 4 left, 8 top, 0x10 right, 0x20 bottom, 2 far) and the shape (a scratch output
// cursor, the polygon copied into locals, one clipper call per plane with the address of a distinct unused local) are
// those of the Talon dispatcher (AVP2-Reconstructed FUN_100264ad, SIBLING_SOURCE_GUIDED: LT2.2 adds a D3D-clipping
// early-out that LT1 does not have). Names are ours.
// SDK template shape inferred from Johnson Engine Tools/shared/engine/3d_ops.h r_ClipPoly.
// Keep the SDK ClipNear..ClipFar symbols. ICL 2.4 instantiates them after the caller
// of the inline dispatcher. The vertex accessor also determines the first clip call's stack slots.
#ifdef D3D_CLIPPER_SDK_TEMPLATES
template<class T>
#else
#define T TLVertex
#endif
#ifdef D3D_CLIPPOLYGON_OUT_OF_LINE
int d3d_ClipPolygon(uint32 flags, T **ppVerts, int *pnVerts)
#else
inline int d3d_ClipPolygon(uint32 flags, T **ppVerts, int *pnVerts)
#endif
{
	T *pVerts, *pOut;
	int nVerts;
	T *pUnusedNear, *pUnusedLeft, *pUnusedTop, *pUnusedRight, *pUnusedBottom, *pUnusedFar;

#if defined(D3D_CLIPPER_SDK_TEMPLATES) || defined(D3D_CLIPPER_VERTEX_ACCESSOR)
	pOut = T::GetClipVerts();
#else
	pOut = g_pClipVerts;
#endif
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !ClipNear((T*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !ClipLeft((T*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !ClipTop((T*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !ClipRight((T*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !ClipBottom((T*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !ClipFar((T*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}
#ifndef D3D_CLIPPER_SDK_TEMPLATES
#undef T
#endif

#else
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
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;

	pOut = g_pClipVerts;
	pVerts = *ppVerts;
	nVerts = *pnVerts;

	if((flags & 1) && !DoClip(nearZ, pVerts, nVerts, pOut))
		return 0;
	if((flags & 4) && !DoClip(left, pVerts, nVerts, pOut))
		return 0;
	if((flags & 8) && !DoClip(top, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x10) && !DoClip(right, pVerts, nVerts, pOut))
		return 0;
	if((flags & 0x20) && !DoClip(bottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & 2) && !DoClip(farZ, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#endif

#endif

#endif
