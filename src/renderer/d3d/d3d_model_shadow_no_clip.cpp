// d3d.ren 2.1 0x08990
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "r_model.h"
#include "matrix_ops.h"
#include "3d_ops.h"

#ifndef RENDERER_SOFT
struct Model;
struct OursShadowFace
{
    WORD vertex[3];
    uint8 unknown06[3];
    uint8 visibilityIndex09;
};
typedef char OursAssert_ShadowFace10[(sizeof(OursShadowFace) == 10) ? 1 : -1];
typedef char OursAssert_ShadowTLVertex32[(sizeof(TLVertex) == 32) ? 1 : -1];

#ifdef D3D_SDK242
// BINARY_GUIDED: SDK has a separate per-model triangle accumulator at +0x48340.
// Its draw body resets it at +0x1145d and adds it to the frame total (+0x489f4)
// at +0x126f3..+0x126fb. OURS name; original name and source-file owner unknown.
// This is independent storage, not another view of g_nModelTrisDrawn.
int ours_ModelTriangleAccumulator;
#else
#endif

typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams) == 0x3cc) ? 1 : -1];

// d3d.ren 2.1 0x08520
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

#endif

// BINARY_DECOMPILED ordinary source for B2.1
// d3d.ren RVA 0x08610 (896 bytes, cdecl). Plane tests run in native order:
// near(1), left(4), top(8), right(16), bottom(32), far(2). Each block counts
// inside vertices; 0 inside rejects, 3 inside continues, otherwise the result
// is mixed and *clipPlanes receives the planes still active from that block.
// Names are OURS; the 0x3f/0x3e/0x3a/0x32/0x22/2 masks are measured.

// Soft 2.1 0x17db0. LT 3d_ops.h calls this test r_GetTriClipStatus.
#ifdef RENDERER_SOFT
int r_GetTriClipStatus(
#else
int ours_ClassifyShadowTriangle_08610(
#endif
                                     uint32 active, uint32 *clipPlanes,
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

#ifndef RENDERER_SOFT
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
    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, pStart, count, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
}

// Native 0x8990 accepts the packed fade alpha as a stack DWORD by value. It walks the current model's ten-byte
// face records (count = record-pointer difference, idiv 10) without clip tests, projects accepted triples
// through a vertex cursor into a fixed 1,500-vertex stack batch and flushes when the cursor reaches the end
// (count = cursor difference >> 5, triangles = count / 3). Names remain OURS.
void r_DrawModelTrisSolidUnclipped(uint32 alphaDiffuse)
{
    TLVertex batch[1500];
    // SIBLING_SOURCE_GUIDED: Linux/Mac capture the vertex map before cursor/end setup,
    // then form the current face before its end/count. ICL readiness order reproduces B2.1.
    TLVertex **vertexMap = (TLVertex **)g_PseudoIndices;
    TLVertex *pEnd = &batch[1500];
    TLVertex *pVert = batch;
    uint8 *model = (uint8 *)g_pModel;
    OursShadowFace *pFace = (OursShadowFace *)(*(void **)(model + 0xa4)) + g_LodNum * 2;
    OursShadowFace *pFaceEnd = (OursShadowFace *)(*(void **)(model + 0xa4)) + *(uint32 *)(model + 0xa0);
    uint32 nFaces = pFaceEnd - pFace;
    float bias = -g_CV_ShadowZRange;
    float biasStep = g_CV_ShadowZRange / ((nFaces * 3) >> 2);
    TLVertex *pts[3];

    // SIBLING_SOURCE_GUIDED: both ports use a postdecrement face-count condition.
    while (nFaces--)
    {
        if ((signed char)g_VisibleNodes[pFace->visibilityIndex09])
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

// Native 0x8e90 follows r_DrawModelTrisSolidUnclipped ([0x8990,0x8e8f)) in this unit; r_TermModelDraw calls it.
extern IUnknown *ours_ModelReleaseObject_522d4;
extern uint32 ours_ModelTermState_522d0;
// OURS: a COM Release through vtable slot +8, then the adjacent renderer state word is cleared.
void r_TermModelDrawExtra()
{
    if (ours_ModelReleaseObject_522d4)
    {
        ours_ModelReleaseObject_522d4->Release();
        ours_ModelReleaseObject_522d4 = 0;
    }
    ours_ModelTermState_522d0 = 0;
}

#endif
