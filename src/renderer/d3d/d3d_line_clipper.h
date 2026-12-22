// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: header name and separation of the line-only consumers. LT1 frustum tests and
// intersections from d3d_clipper.h; the binary-guided line body below is unchanged.
#ifndef __D3D_LINE_CLIPPER_H__
#define __D3D_LINE_CLIPPER_H__
#include "basetypes_de.h"
#include "3d_ops.h"

// Inside tests (point in camera space; the frustum planes are x = +-z, y = +-z).
#include "d3d_clip_planes.h"

// Intersections: t along pt1 -> pt2, written into the output vertex's position.






// Clip a two-vertex line in place against the planes in flags: an end outside a plane is moved onto it (ClipExtra for
// the other attributes); both outside rejects the line. The order of the branches matches the image (2.1 0x24930 inline,
// 0x26120 out of line). Name and macro are OURS.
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
