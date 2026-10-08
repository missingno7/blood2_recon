// BINARY_DECOMPILED, written-unproven ordinary-source proposal for B2.1
// d3d.ren RVA 0x08990. Native body [0x8990,0x8e8f), 1,279 reachable bytes.
// B2.0 bytes are identical (see evidence_model_shadow_helpers.md).
#include <stddef.h>
#include "r_slots.h"
#include "matrix_ops.h"
#include "renderer_jupiter/3d_ops.h"

struct OursModelData;
struct OursShadowFace
{
    WORD vertex[3];
    uint8 unknown06[3];
    uint8 visibilityIndex09;
};
typedef char OursAssert_ShadowFace10[(sizeof(OursShadowFace) == 10) ? 1 : -1];
typedef char OursAssert_ShadowTLVertex32[(sizeof(TLVertex) == 32) ? 1 : -1];

extern OursModelData *ours_ModelCurrentData;  // measured B2 +0x1005241c
extern uint32 ours_ModelFrame;                // measured B2 +0x10052410
extern void *ours_ModelBuffer94B;             // measured B2 +0x10052374: pointer table
extern uint8 *ours_ModelNodeVisibility;       // measured B2 +0x100523a4
extern int g_nModelTrisDrawn;                  // measured B2 +0x10052a04
extern LPDIRECT3DDEVICE3 g_pD3DDevice;        // measured B2 +0x10053238
extern float ours_ShadowZRange4e108;          // OURS seam, CVar value B2 +0x1004e108

struct OursClipPlane { float normal[3]; float distance; };
struct ViewParams
{
    uint8 unknown000[0x9c];
    DMatrix m_mInvView;
    DMatrix m_mProjection;
    DMatrix m_mView;
    DMatrix m_DeviceTimesProjection;
    uint8 unknown19c[0x40];
    DMatrix m_FullTransform;
    uint8 unknown21c[0xb4];
    OursClipPlane m_ClipPlanes[6];
    OursClipPlane m_ReallyCloseClipPlanes[6];
    uint8 unknown390[0x24];
    DVector m_Pos;
};
extern ViewParams g_ViewParams; // canonical tag/layout; matrix base B2 +0x100526b8
typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams) == 0x3c0) ? 1 : -1];

// Written-unproven ordinary-source restatement of native 0x8520. Its measured
// argument order is source [esp+4], destination [esp+8], float bias [esp+0xc].
// Native computes x/y with the unadjusted reciprocal W, then adds source.z and
// bias and uses that value in both the adjusted W and row-2 Z numerator.
void ours_ModelShadowProjectWide_OURS(DVector *source, TLVertex *dest,
                                      double bias)
{
    DMatrix *m = &g_ViewParams.m_DeviceTimesProjection;
    float x = source->x, y = source->y, z = source->z;
    double w0 = x*m->m[3][0] + y*m->m[3][1] + z*m->m[3][2] + m->m[3][3];
    double invW0 = 1.0 / w0;
    dest->m_Vec.x = (x*m->m[0][0] + y*m->m[0][1] + z*m->m[0][2] + m->m[0][3]) * invW0;
    dest->m_Vec.y = (x*m->m[1][0] + y*m->m[1][1] + z*m->m[1][2] + m->m[1][3]) * invW0;
    {
        double zBias = (double)z + bias;
        double w1 = x*m->m[3][0] + y*m->m[3][1] + zBias*m->m[3][2] + m->m[3][3];
        double invW1 = 1.0 / w1;
        dest->rhw = (float)invW1;
        dest->m_Vec.z = (float)((x*m->m[2][0] + y*m->m[2][1] +
                                  zBias*m->m[2][2] + m->m[2][3]) * invW1);
    }
}

void ours_ModelShadowProject_08520(DVector *source, TLVertex *dest, float bias)
{
    DMatrix *m = &g_ViewParams.m_DeviceTimesProjection;
    float w, z;
    w = 1.0f / (source->x*m->m[3][0] + source->y*m->m[3][1] + source->z*m->m[3][2] + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.x = (m->m[0][0]*source->x + source->y*m->m[0][1] + source->z*m->m[0][2] + m->m[0][3]) * w;
    dest->m_Vec.y = (source->x*m->m[1][0] + source->y*m->m[1][1] + source->z*m->m[1][2] + m->m[1][3]) * w;
    z = bias + source->z;
    w = 1.0f / (m->m[3][0]*source->x + m->m[3][1]*source->y + m->m[3][2]*z + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (source->x*m->m[2][0] + source->y*m->m[2][1] + z*m->m[2][2] + m->m[2][3]) * w;
}

// BINARY_DECOMPILED ordinary source for B2.1
// d3d.ren RVA 0x08610 (896 bytes, cdecl). Plane tests run in native order:
// near(1), left(4), top(8), right(16), bottom(32), far(2). Each block counts
// inside vertices; 0 inside rejects, 3 inside continues, otherwise the result
// is mixed and *clipPlanes receives the planes still active from that block.
// Names are OURS; the 0x3f/0x3e/0x3a/0x32/0x22/2 masks are measured.
extern float g_NearZ, g_FarZ;                       // B2 +0x100525e4 / +0x100525ec

int ours_ClassifyShadowTriangle_08610(uint32 active, uint32 *clipPlanes,
                                      TLVertex *v0, TLVertex *v1, TLVertex *v2)
{
    unsigned int inside;
    if (active & 1)
    {
        inside = !(v0->m_Vec.z < g_NearZ) + !(v1->m_Vec.z < g_NearZ) + !(v2->m_Vec.z < g_NearZ);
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
        inside = !(v0->m_Vec.z > g_FarZ) + !(v1->m_Vec.z > g_FarZ) + !(v2->m_Vec.z > g_FarZ);
        if (!inside) return 1;
        if (inside != 3)
        {
            *clipPlanes = active & 2;
            return 2;
        }
    }
    return 0;
}

static int ours_ShadowNoClipFrontFacing(const DVector *a, const DVector *b,
                                        const DVector *c)
{
    // Native 0x8a74..0x8aa8 compares dx1*dy2 - dy1*dx2 > 0x5706c (.7f).
    // 8a94/8a98 multiply dx1*dy2 and dy1*dx2; 8a9a FSUBP
    // computes dx1*dy2 - dy1*dx2 (opposite the 6d10 reversed-order test).
    float area = (b->x - a->x) * (c->y - a->y) -
                 (b->y - a->y) * (c->x - a->x);
    return area > 0.699999988079071f;
}

static void ours_SubmitNoClipShadowBatch(TLVertex *vertices, uint32 count)
{
    if (!count) return;
    g_nModelTrisDrawn += (int)(count / 3);
    g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4,
                                vertices, count, (DWORD)0x1c);
}

// Native 0x8990 accepts the packed fade alpha as a stack DWORD by value. It
// walks the current model's ten-byte face records without clip tests, projects
// accepted triples into a fixed 1,500-vertex stack batch, and flushes at 500
// triangles. Names remain OURS unless the address/offset is explicitly noted.
void ours_ModelShadowNoClip_08990(uint32 alphaDiffuse)
{
    uint8 *model = (uint8 *)ours_ModelCurrentData;
    uint32 frame = ours_ModelFrame;
    uint32 modelFaceCount = *(uint32 *)(model + 0xa0);
    uint8 *facesBegin = (uint8 *)(*(void **)(model + 0xa4)) + frame * 20;
    uint32 faceCount = modelFaceCount - frame * 2;
    OursShadowFace *face = (OursShadowFace *)facesBegin;
    // This body only reads the three floats at each pointed-to record +0..+8;
    // keep that independently measured source view as DVector, not a TLVertex
    // cast inherited from the clipped helper.
    DVector **vertexMap = (DVector **)ours_ModelBuffer94B;
    TLVertex batch[1500];
    uint32 used = 0;
    uint32 denominator = (faceCount * 3) >> 2;
    double range = (double)ours_ShadowZRange4e108;
    double bias = 0.0 - range; // native constant RVA 0x57068 is 0.0f
    double biasStep = range / (double)denominator;

    while (faceCount)
    {
        if ((signed char)ours_ModelNodeVisibility[face->visibilityIndex09])
        {
            DVector *v0 = vertexMap[face->vertex[0]];
            DVector *v1 = vertexMap[face->vertex[1]];
            DVector *v2 = vertexMap[face->vertex[2]];
            if (ours_ShadowNoClipFrontFacing(v0, v1, v2))
            {
                DVector *src[3];
                unsigned int i;
                src[0] = v0; src[1] = v1; src[2] = v2;
                for (i = 0; i != 3; ++i)
                {
                    TLVertex *dst = &batch[used++];
                    ours_ModelShadowProjectWide_OURS(src[i], dst, bias);
                    dst->color = alphaDiffuse;
                    // Native leaves specular/UV words untouched in this path.
                    if (used == 1500)
                    {
                        ours_SubmitNoClipShadowBatch(batch, used);
                        used = 0;
                    }
                }
                bias += biasStep; // native 0x8d4a..0x8d58 advances accepted faces only
            }
        }
        ++face;
        --faceCount;
    }
    ours_SubmitNoClipShadowBatch(batch, used);
}

// Native 0x8e90 follows ours_ModelShadowNoClip_08990 ([0x8990,0x8e8f)) in this unit; d3d_ModelTerm calls it.
extern IUnknown *ours_ModelReleaseObject_522d4;
extern uint32 ours_ModelTermState_522d0;
// OURS: a COM Release through vtable slot +8, then the adjacent renderer state word is cleared.
void ours_ReleaseModelModuleInterface()
{
    if (ours_ModelReleaseObject_522d4)
    {
        ours_ModelReleaseObject_522d4->Release();
        ours_ModelReleaseObject_522d4 = 0;
    }
    ours_ModelTermState_522d0 = 0;
}
