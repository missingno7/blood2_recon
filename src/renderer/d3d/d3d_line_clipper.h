// Clips a line against the frustum, using the same plane tests as the polygon clippers.
// Original file name unknown. OURS: line-only header. Reconstructed source, not original Monolith source.
#ifndef __D3D_LINE_CLIPPER_H__
#define __D3D_LINE_CLIPPER_H__
#include "basetypes_de.h"
#include "3d_ops.h"

// Inside tests (point in camera space; the frustum planes are x = +-z, y = +-z).
#include "d3d_clip_planes.h"

// Intersections: t along pt1 -> pt2, written into the output vertex's position.






// ClipExtra interpolates the attributes of clipped endpoints. Two outside reject the line.
// d3d.ren 2.1 inline at 0x24930, out of line at 0x26120. The name and macro are OURS.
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

	CLIPLINESEGMENT(1 << CPLANE_NEAR_INDEX, NEARTEST, DONEARCLIP)
	CLIPLINESEGMENT(1 << CPLANE_LEFT_INDEX, LEFTTEST, DOLEFTCLIP)
	CLIPLINESEGMENT(1 << CPLANE_TOP_INDEX, TOPTEST, DOTOPCLIP)
	CLIPLINESEGMENT(1 << CPLANE_RIGHT_INDEX, RIGHTTEST, DORIGHTCLIP)
	CLIPLINESEGMENT(1 << CPLANE_BOTTOM_INDEX, BOTTOMTEST, DOBOTTOMCLIP)
	CLIPLINESEGMENT(1 << CPLANE_FAR_INDEX, FARTEST, DOFARCLIP)
	return 1;
}

#undef CLIPLINESEGMENT

#endif
