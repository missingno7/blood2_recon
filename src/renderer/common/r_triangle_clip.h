#ifndef R_TRIANGLE_CLIP_H
#define R_TRIANGLE_CLIP_H

#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "d3d_clip_planes.h"
#include "3d_ops.h"

// Rejects triangles outside a selected plane and returns the mask of planes still crossed.
// Shogo Mac names r_GetTriClipStatus. d3d.ren 2.1 RVA 0x08610.

// The planes from the named one on, in the order of the tests below. (ours)
#define CLIP_FROM_FAR		(1 << CPLANE_FAR_INDEX)
#define CLIP_FROM_BOTTOM	((1 << CPLANE_BOTTOM_INDEX) | CLIP_FROM_FAR)
#define CLIP_FROM_RIGHT		((1 << CPLANE_RIGHT_INDEX) | CLIP_FROM_BOTTOM)
#define CLIP_FROM_TOP		((1 << CPLANE_TOP_INDEX) | CLIP_FROM_RIGHT)
#define CLIP_FROM_LEFT		((1 << CPLANE_LEFT_INDEX) | CLIP_FROM_TOP)
#define CLIP_FROM_NEAR		((1 << CPLANE_NEAR_INDEX) | CLIP_FROM_LEFT)

// Software emits this inline at 0x17db0. The SDK model code compares a byte.
#if defined(RENDERER_D3D) && defined(D3D_SDK242)
inline uint8
#else
inline int
#endif
r_GetTriClipStatus(uint32 active, uint32 *clipPlanes,
                                      TLVertex *v0, TLVertex *v1, TLVertex *v2)
{
    unsigned int inside;
    if (active & (1 << CPLANE_NEAR_INDEX))
    {
        inside = !(v0->m_Vec.z < g_ViewParams.m_NearZ) + !(v1->m_Vec.z < g_ViewParams.m_NearZ) + !(v2->m_Vec.z < g_ViewParams.m_NearZ);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_NEAR;
            return 2;
        }
    }
    if (active & (1 << CPLANE_LEFT_INDEX))
    {
        inside = !(-v0->m_Vec.z >= v0->m_Vec.x) + !(-v1->m_Vec.z >= v1->m_Vec.x) + !(-v2->m_Vec.z >= v2->m_Vec.x);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_LEFT;
            return 2;
        }
    }
    if (active & (1 << CPLANE_TOP_INDEX))
    {
        inside = !(v0->m_Vec.y >= v0->m_Vec.z) + !(v1->m_Vec.y >= v1->m_Vec.z) + !(v2->m_Vec.y >= v2->m_Vec.z);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_TOP;
            return 2;
        }
    }
    if (active & (1 << CPLANE_RIGHT_INDEX))
    {
        inside = !(v0->m_Vec.x >= v0->m_Vec.z) + !(v1->m_Vec.x >= v1->m_Vec.z) + !(v2->m_Vec.x >= v2->m_Vec.z);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_RIGHT;
            return 2;
        }
    }
    if (active & (1 << CPLANE_BOTTOM_INDEX))
    {
        inside = !(-v0->m_Vec.z >= v0->m_Vec.y) + !(-v1->m_Vec.z >= v1->m_Vec.y) + !(-v2->m_Vec.z >= v2->m_Vec.y);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_BOTTOM;
            return 2;
        }
    }
    if (active & (1 << CPLANE_FAR_INDEX))
    {
        inside = !(v0->m_Vec.z > g_ViewParams.m_ClipFarZ) + !(v1->m_Vec.z > g_ViewParams.m_ClipFarZ) + !(v2->m_Vec.z > g_ViewParams.m_ClipFarZ);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & CLIP_FROM_FAR;
            return 2;
        }
    }
    return 0;
}

// Shogo Mac r_GetTriClipStatus takes three DVector pointers.
#ifdef D3D_SDK242
inline uint8
#else
inline int
#endif
r_GetTriClipStatus(uint32 clipMask, uint32 *outClipMask, DVector *pV1, DVector *pV2, DVector *pV3)
{
	int added;

	if(clipMask & (1 << CPLANE_NEAR_INDEX))
		TEST_TRICLIP(NEARTEST, CLIP_FROM_NEAR)

	if(clipMask & (1 << CPLANE_LEFT_INDEX))
		TEST_TRICLIP(LEFTTEST, CLIP_FROM_LEFT)

	if(clipMask & (1 << CPLANE_TOP_INDEX))
		TEST_TRICLIP(TOPTEST, CLIP_FROM_TOP)

	if(clipMask & (1 << CPLANE_RIGHT_INDEX))
		TEST_TRICLIP(RIGHTTEST, CLIP_FROM_RIGHT)

	if(clipMask & (1 << CPLANE_BOTTOM_INDEX))
		TEST_TRICLIP(BOTTOMTEST, CLIP_FROM_BOTTOM)

	if(clipMask & (1 << CPLANE_FAR_INDEX))
		TEST_TRICLIP(FARTEST, CLIP_FROM_FAR)

	return 0;
}

#endif
