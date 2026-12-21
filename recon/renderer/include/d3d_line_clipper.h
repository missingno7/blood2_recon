// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name and separation of the line-only consumers. LT1 frustum tests and
// intersections from d3d_clipper.h; the binary-guided line body below is unchanged.
#ifndef __D3D_LINE_CLIPPER_H__
#define __D3D_LINE_CLIPPER_H__
#include "basetypes_de.h"
#include "3d_ops.h"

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
