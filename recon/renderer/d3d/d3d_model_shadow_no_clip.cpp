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
extern int ours_ModelFrame;                // measured B2 +0x10052410
extern void *ours_ModelBuffer94B;             // measured B2 +0x10052374: pointer table
extern uint8 *ours_ModelNodeVisibility;       // measured B2 +0x100523a4
#ifdef D3D_SDK242
// BINARY_GUIDED: SDK has a separate per-model triangle accumulator at +0x48340.
// Its draw body resets it at +0x1145d and adds it to the frame total (+0x489f4)
// at +0x126f3..+0x126fb. OURS name; original name and source-file owner unknown.
// This is independent storage, not another view of g_nModelTrisDrawn.
int ours_ModelTriangleAccumulator;
#else
extern int g_nModelTrisDrawn;                  // measured B2 +0x10052a04
#endif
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

// OURS: the native 0x8990 body expands this projection three times (0x8aae, 0x8b97, 0x8c87): the 0x8520
// statement order. Shogo Linux/Mac siblings support a float running bias and float helper formal.
static inline void ours_ShadowNoClipProject(TLVertex *source, TLVertex *dest, float bias)
{
    DMatrix *m = &g_ViewParams.m_DeviceTimesProjection;
    float w, z;
    w = 1.0f / (source->m_Vec.x*m->m[3][0] + source->m_Vec.y*m->m[3][1] + source->m_Vec.z*m->m[3][2] + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.x = (m->m[0][0]*source->m_Vec.x + source->m_Vec.y*m->m[0][1] + source->m_Vec.z*m->m[0][2] + m->m[0][3]) * w;
    dest->m_Vec.y = (source->m_Vec.x*m->m[1][0] + source->m_Vec.y*m->m[1][1] + source->m_Vec.z*m->m[1][2] + m->m[1][3]) * w;
    z = bias + source->m_Vec.z;
    w = 1.0f / (m->m[3][0]*source->m_Vec.x + m->m[3][1]*source->m_Vec.y + m->m[3][2]*z + m->m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (source->m_Vec.x*m->m[2][0] + source->m_Vec.y*m->m[2][1] + z*m->m[2][2] + m->m[2][3]) * w;
}

// OURS: the batch submission both flushes of the native body expand (0x8d9f, 0x8e2a): the vertex count is
// formed from the cursor difference inside the expansion, after the call's argument area is reserved.
static inline void ours_FlushShadowBatch(TLVertex *pStart, TLVertex *pCur)
{
    int count = pCur - pStart;
#ifdef D3D_SDK242
    ours_ModelTriangleAccumulator += count / 3;
#else
    g_nModelTrisDrawn += count / 3;
#endif
    g_pD3DDevice->DrawPrimitive((D3DPRIMITIVETYPE)4, (DWORD)0x1c4, pStart, count, (DWORD)0x1c);
}

// Native 0x8990 accepts the packed fade alpha as a stack DWORD by value. It walks the current model's ten-byte
// face records (count = record-pointer difference, idiv 10) without clip tests, projects accepted triples
// through a vertex cursor into a fixed 1,500-vertex stack batch and flushes when the cursor reaches the end
// (count = cursor difference >> 5, triangles = count / 3). Names remain OURS.
void ours_ModelShadowNoClip_08990(uint32 alphaDiffuse)
{
    TLVertex batch[1500];
    // SIBLING_SOURCE_GUIDED: Linux/Mac capture the vertex map before cursor/end setup,
    // then form the current face before its end/count. ICL readiness order reproduces B2.1.
    TLVertex **vertexMap = (TLVertex **)ours_ModelBuffer94B;
    TLVertex *pEnd = &batch[1500];
    TLVertex *pVert = batch;
    uint8 *model = (uint8 *)ours_ModelCurrentData;
    OursShadowFace *pFace = (OursShadowFace *)(*(void **)(model + 0xa4)) + ours_ModelFrame * 2;
    OursShadowFace *pFaceEnd = (OursShadowFace *)(*(void **)(model + 0xa4)) + *(uint32 *)(model + 0xa0);
    uint32 nFaces = pFaceEnd - pFace;
    float bias = -ours_ShadowZRange4e108;
    float biasStep = ours_ShadowZRange4e108 / ((nFaces * 3) >> 2);
    TLVertex *pts[3];

    // SIBLING_SOURCE_GUIDED: both ports use a postdecrement face-count condition.
    while (nFaces--)
    {
        if ((signed char)ours_ModelNodeVisibility[pFace->visibilityIndex09])
        {
            pts[0] = vertexMap[pFace->vertex[0]];
            pts[1] = vertexMap[pFace->vertex[1]];
            pts[2] = vertexMap[pFace->vertex[2]];
            if ((pts[1]->m_Vec.x - pts[0]->m_Vec.x) * (pts[2]->m_Vec.y - pts[0]->m_Vec.y) -
                (pts[1]->m_Vec.y - pts[0]->m_Vec.y) * (pts[2]->m_Vec.x - pts[0]->m_Vec.x) > 0.699999988079071f)
            {
                ours_ShadowNoClipProject(pts[0], &pVert[0], bias);
                pVert[0].color = alphaDiffuse;
                ours_ShadowNoClipProject(pts[1], &pVert[1], bias);
                pVert[1].color = alphaDiffuse;
                ours_ShadowNoClipProject(pts[2], &pVert[2], bias);
                pVert[2].color = alphaDiffuse;
                bias += biasStep;
                pVert += 3;
                if (pVert == pEnd)
                {
                    ours_FlushShadowBatch(batch, pVert);
                    pVert = batch;
                }
            }
        }
        ++pFace;
    }

    if (pVert != batch)
        ours_FlushShadowBatch(batch, pVert);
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
