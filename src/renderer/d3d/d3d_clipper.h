// Six frustum clippers for TLVertex and the plane-mask dispatcher.
// Original file name unknown. Related source: Jupiter polyclip.h.
// OURS: header and macros to provide the inline and out-of-line forms.
// Reconstructed source, not original Monolith source.
#ifndef __D3D_CLIPPER_H__
#define __D3D_CLIPPER_H__

#include "d3d_clip_state.h"

class TLVertex;


// Retail DoClip follows the Johnson Engine (Sudden Attack) Tools/shared/engine/3d_ops.h with Blood II plane tests. SDK also uses plain clippers.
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

// Shogo Mac drawsky.cpp rereads stored depth for the side-plane intersections.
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
// Clip planes in order: near (1), left (4), top (8), right (0x10), bottom (0x20), far (2).
// OURS: names. The SDK template follows r_ClipPoly in the same Johnson Engine header. Keep the plane symbols and vertex accessor to match.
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

	if((flags & (1 << CPLANE_NEAR_INDEX)) && !ClipNear((T*)&pUnusedNear, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !ClipLeft((T*)&pUnusedLeft, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !ClipTop((T*)&pUnusedTop, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !ClipRight((T*)&pUnusedRight, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !ClipBottom((T*)&pUnusedBottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !ClipFar((T*)&pUnusedFar, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}
#ifndef D3D_CLIPPER_SDK_TEMPLATES
#undef T
#endif

#else
// Same plane mask and order as the SDK dispatcher. Retail d3d.ren out-of-line copy at 0x9290.
// OURS: names. Related dispatcher in AVP2-Reconstructed.
#ifdef R_CLIPPOLY_TEMPLATE
// Shogo Mac r_ClipPoly<TLVertex> (0x3d3c, 0x17534) gets its output buffer before copying the input.
#include "r_texcoord_policy.h"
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

	if((flags & (1 << CPLANE_NEAR_INDEX)) && !DoClip(nearZ, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_LEFT_INDEX)) && !DoClip(left, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_TOP_INDEX)) && !DoClip(top, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_RIGHT_INDEX)) && !DoClip(right, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_BOTTOM_INDEX)) && !DoClip(bottom, pVerts, nVerts, pOut))
		return 0;
	if((flags & (1 << CPLANE_FAR_INDEX)) && !DoClip(farZ, pVerts, nVerts, pOut))
		return 0;

	*ppVerts = pVerts;
	*pnVerts = nVerts;
	return 1;
}

#endif

#endif

#endif
