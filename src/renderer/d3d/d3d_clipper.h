// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name, packaging macros and this commentary. The six TLVertex frustum clippers (Jupiter polyclip.h body,
// LT1 form; binary-measured plane tests/intersections, formerly in d3d_clip.cpp) and the flag dispatcher d3d_ClipPolygon
// (formerly in d3d_clippoly.cpp) shared by the LT1 D3D renderer units.
// Retail callers inline the frustum clippers. The SDK usually calls the plain copies and can instantiate the sky templates.
// Packaging (OURS): consumer units include this header as is; a unit with its own TLVertex view (d3d_draw.cpp) defines
// D3D_CLIPPER_UNIT_TLVERTEX first so 3d_ops.h is not pulled in. D3D_CLIPPER_OUT_OF_LINE (d3d_clip.cpp) emits the six
// clippers as ordinary functions for the SDK images; D3D_CLIPPOLYGON_OUT_OF_LINE (d3d_clippoly.cpp) emits d3d_ClipPolygon
// and declares the clippers.
#ifndef __D3D_CLIPPER_H__
#define __D3D_CLIPPER_H__

#include "d3d_clip_state.h"

class TLVertex;


// Retail DoClip follows Johnson Engine Tools/shared/engine/3d_ops.h with LT1 plane math. SDK builds also use plain ClipNear through ClipFar.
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
#include "d3d_clip_planes.h"

// Intersections: t along pt1 -> pt2, written into the output vertex's position.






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

// Shogo Mac drawsky.cpp reloads the stored depth for the side coordinate
// at 0x50b8 (left), 0x51b8 (top), 0x52a8 (right) and 0x53a0 (bottom).
class LeftClip
{
public:
	static int Test(DVector &pt) { return LEFTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = -(pt1.x + pt1.z) / ((pt2.x - pt1.x) + pt2.z - pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = pt1.z + t * (pt2.z - pt1.z);
		out.x = -out.z;
		return t;
	}
};

class TopClip
{
public:
	static int Test(DVector &pt) { return TOPTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = -(pt1.y - pt1.z) / ((pt2.y - pt1.y) - pt2.z + pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.z = pt1.z + t * (pt2.z - pt1.z);
		out.y = out.z;
		return t;
	}
};

class RightClip
{
public:
	static int Test(DVector &pt) { return RIGHTTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = -(pt1.x - pt1.z) / ((pt2.x - pt1.x) - pt2.z + pt1.z);
		out.y = pt1.y + t * (pt2.y - pt1.y);
		out.z = pt1.z + t * (pt2.z - pt1.z);
		out.x = out.z;
		return t;
	}
};

class BottomClip
{
public:
	static int Test(DVector &pt) { return BOTTOMTEST(pt); }
	static float Clip(DVector &pt1, DVector &pt2, DVector &out)
	{
		float t = -(pt1.y + pt1.z) / ((pt2.y - pt1.y) + pt2.z - pt1.z);
		out.x = pt1.x + t * (pt2.x - pt1.x);
		out.z = pt1.z + t * (pt2.z - pt1.z);
		out.y = -out.z;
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
#include "d3d_clip_api.h"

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
#ifdef R_CLIPPOLY_TEMPLATE
// r_ClipPoly<TLVertex>, Shogo Mac 0x3d3c and 0x17534. The software renderer's sky, polygon set-up and model units
// instantiate it. It takes its output buffer from the vertex class before it copies the inputs.
class TCoord_NoTranslate
{
public:
	template<class V> static void HandleTCoords(V *) {}
};
template<class T>
inline int r_ClipPoly(uint32 flags, T **ppVerts, int *pnVerts)
#elif defined(D3D_CLIPPOLYGON_OUT_OF_LINE)
int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
#else
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts)
#endif
{
#ifdef R_CLIPPOLY_TEMPLATE
	T *pOut = T::GetClipVerts();
	T *pVerts = *ppVerts;
#else
	TLVertex *pOut = g_pClipVerts;
	TLVertex *pVerts = *ppVerts;
#endif
	int nVerts = *pnVerts;
	NearZClip nearZ; LeftClip left; TopClip top; RightClip right; BottomClip bottom; FarZClip farZ;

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
