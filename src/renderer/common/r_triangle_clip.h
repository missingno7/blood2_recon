#ifndef R_TRIANGLE_CLIP_H
#define R_TRIANGLE_CLIP_H

#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "d3d_clip_planes.h"

// BINARY_DECOMPILED ordinary source for B2.1
// d3d.ren RVA 0x08610 (896 bytes, cdecl). Plane tests run in native order:
// near(1), left(4), top(8), right(16), bottom(32), far(2). Each block counts
// inside vertices; 0 inside rejects, 3 inside continues, otherwise the result
// is mixed and *clipPlanes receives the planes still active from that block.
// Shogo Mac names r_GetTriClipStatus. The 0x3f/0x3e/0x3a/0x32/0x22/2 masks are measured.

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
    if (active & 1)
    {
        inside = !(v0->m_Vec.z < g_ViewParams.m_NearZ) + !(v1->m_Vec.z < g_ViewParams.m_NearZ) + !(v2->m_Vec.z < g_ViewParams.m_NearZ);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 0x3f;
            return 2;
        }
    }
    if (active & 4)
    {
        inside = !(-v0->m_Vec.z >= v0->m_Vec.x) + !(-v1->m_Vec.z >= v1->m_Vec.x) + !(-v2->m_Vec.z >= v2->m_Vec.x);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 0x3e;
            return 2;
        }
    }
    if (active & 8)
    {
        inside = !(v0->m_Vec.y >= v0->m_Vec.z) + !(v1->m_Vec.y >= v1->m_Vec.z) + !(v2->m_Vec.y >= v2->m_Vec.z);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 0x3a;
            return 2;
        }
    }
    if (active & 0x10)
    {
        inside = !(v0->m_Vec.x >= v0->m_Vec.z) + !(v1->m_Vec.x >= v1->m_Vec.z) + !(v2->m_Vec.x >= v2->m_Vec.z);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 0x32;
            return 2;
        }
    }
    if (active & 0x20)
    {
        inside = !(-v0->m_Vec.z >= v0->m_Vec.y) + !(-v1->m_Vec.z >= v1->m_Vec.y) + !(-v2->m_Vec.z >= v2->m_Vec.y);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 0x22;
            return 2;
        }
    }
    if (active & 2)
    {
        inside = !(v0->m_Vec.z > g_ViewParams.m_ClipFarZ) + !(v1->m_Vec.z > g_ViewParams.m_ClipFarZ) + !(v2->m_Vec.z > g_ViewParams.m_ClipFarZ);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 2;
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

	if(clipMask & 1)
		TEST_TRICLIP(NEARTEST, 1|4|8|16|32|2)

	if(clipMask & 4)
		TEST_TRICLIP(LEFTTEST, 4|8|16|32|2)

	if(clipMask & 8)
		TEST_TRICLIP(TOPTEST, 8|16|32|2)

	if(clipMask & 16)
		TEST_TRICLIP(RIGHTTEST, 16|32|2)

	if(clipMask & 32)
		TEST_TRICLIP(BOTTOMTEST, 32|2)

	if(clipMask & 2)
		TEST_TRICLIP(FARTEST, 2)

	return 0;
}

#endif
