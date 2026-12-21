// OURS: temporary version-specific visibility at the existing TU seam. The SDK needs the measured helper
// bodies inline; the retail path retains its proven out-of-line owners. The attempted native TU merge is
// rejected for non-bijective literal-pool bindings, not hidden by ignores or verifier changes.
// BINARY_DECOMPILED reconstruction of B2.1 d3d.ren 0x6d10..0x851f and SDK 0x8590..0x97af.
// Native 6,160-byte aligned extent; this proposal completes the clipping, projection and batching body.
// OURS: names and source packaging. Shared clippers retain their released/Jupiter ancestry via d3d_clipper.h.
// Starting source context: current canonical TU plus the HOT-pinned candidates/claude-1017/msg/g1_S0_F012.cpp.
// Corrections here follow the retail native walk: reversed triangle pointer array, signed visibility,
// mixed-path in-place bias/projection, shared winding scratch, and cursor-based full-record fan copies.
#include <stddef.h>
#include "ours_lt1_view_params.h"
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
// OURS. SDK collects the model total at 0x48340, as in d3d_model_shadow_no_clip.cpp.
extern int ours_ModelTriangleAccumulator;
#else
extern int g_nModelTrisDrawn;                  // measured B2 +0x10052a04
#endif
extern LPDIRECT3DDEVICE3 g_pD3DDevice;        // measured B2 +0x10053238
extern float ours_ShadowZRange4e108;          // OURS seam, CVar value B2 +0x1004e108

typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams) == 0x3cc) ? 1 : -1];

extern uint32 g_ClipMask;                           // B2 +0x10052554
extern TLVertex *g_pClipVerts;                      // B2 +0x10052558
extern int g_nClipTests;                            // B2 +0x100529f8
// Ordinary-source restatement of native 0x8520. Its measured
// argument order is source [esp+4], destination [esp+8], float bias [esp+0xc].
// Native computes x/y with the unadjusted reciprocal W, then adds source.z and
// bias and uses that value in both the adjusted W and row-2 Z numerator.
#ifdef D3D_SDK242
inline void ours_ModelShadowProject_08520(DVector *source, TLVertex *dest, float bias)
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

#else
extern void ours_ModelShadowProject_08520(DVector *, TLVertex *, float);
#endif

// BINARY_DECOMPILED ordinary source for B2.1
// d3d.ren RVA 0x08610 (896 bytes, cdecl). Plane tests run in native order:
// near(1), left(4), top(8), right(16), bottom(32), far(2). Each block counts
// inside vertices; 0 inside rejects, 3 inside continues, otherwise the result
// is mixed and *clipPlanes receives the planes still active from that block.
// Names are OURS; the 0x3f/0x3e/0x3a/0x32/0x22/2 masks are measured.

#ifdef D3D_SDK242
// OURS. The SDK inlined exits carry 1 and 2 in AL. Retail uses the external int helper.
typedef uint8 OursShadowClassification;
static inline OursShadowClassification ours_ClassifyShadowTriangle_08610(uint32 active, uint32 *clipPlanes,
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

#else
typedef int OursShadowClassification;
extern int ours_ClassifyShadowTriangle_08610(uint32, uint32 *, TLVertex *, TLVertex *, TLVertex *);
#endif

// The shared clippers and their dispatcher (d3d_clipper.h), expanded inline in the clipped path below.
#include "d3d_clipper.h"

static inline void ours_ProjectShadowVertexInPlace(TLVertex *dest, float bias, uint32 alphaDiffuse)
{
    // OURS. Direct global matrix access lets ICL schedule the two projected rows
    // independently of the temporary stores. Retail emits X first and SDK emits Y first.
    DVector projected;
    float w;
    w = 1.0f / (
        g_ViewParams.m_DeviceTimesProjection.m[3][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[3][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[3][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    dest->rhw = w;
    projected.x = (
        g_ViewParams.m_DeviceTimesProjection.m[0][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[0][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[0][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[0][3]) * w;
    projected.y = (
        g_ViewParams.m_DeviceTimesProjection.m[1][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[1][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[1][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[1][3]) * w;
    dest->m_Vec.z += bias;
    w = 1.0f / (
        g_ViewParams.m_DeviceTimesProjection.m[3][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[3][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[3][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[3][3]);
    dest->rhw = w;
    dest->m_Vec.z = (
        g_ViewParams.m_DeviceTimesProjection.m[2][0] * dest->m_Vec.x +
        g_ViewParams.m_DeviceTimesProjection.m[2][1] * dest->m_Vec.y +
        g_ViewParams.m_DeviceTimesProjection.m[2][2] * dest->m_Vec.z +
        g_ViewParams.m_DeviceTimesProjection.m[2][3]) * w;
    dest->m_Vec.x = projected.x;
    dest->m_Vec.y = projected.y;
    dest->color = alphaDiffuse;
}

// OURS name: the screen-space winding test of a shadow triangle (vertices v2, v1, v0 in native order), written out at
// both of its sites (it is not an inlined call: the clip expansion leaves no inline budget for one). Native keeps the
// three reciprocal depths and the three projected points (the first, then the other two relative to it) in the
// caller's arrays rz and pt (one set for both sites).
#define SHADOW_FACING(a, b, c, bFacing) \
{ \
    rz[0] = 1.0f / (a)->m_Vec.z; \
    rz[1] = 1.0f / (b)->m_Vec.z; \
    rz[2] = 1.0f / (c)->m_Vec.z; \
    pt0.x = (a)->m_Vec.x * rz[0]; \
    pt0.y = (a)->m_Vec.y * rz[0]; \
    pt1.x = (b)->m_Vec.x * rz[1] - pt0.x; \
    pt1.y = (b)->m_Vec.y * rz[1] - pt0.y; \
    pt2.x = (c)->m_Vec.x * rz[2] - pt0.x; \
    pt2.y = (c)->m_Vec.y * rz[2] - pt0.y; \
    bFacing = pt1.y * pt2.x - pt1.x * pt2.y > 0.0f; \
}

// B2 0x6d10: the shadow of the current model, its faces clipped against the planes the classifier leaves active and
// drawn as a triangle list from a 1,500-vertex stack batch.
void ours_ModelShadowGeometry_06d10(uint32 alphaDiffuse)
{
    TLVertex batch[1500];
    TLVertex *pBatch, *pBatchEnd, *pVerts;
    OursShadowFace *pFace, *pFaceEnd;
    TLVertex **vertexMap;
    TLVertex *v[3];
    uint32 nFaces, clipPlanes;
    int nVerts, i, bFacing;
    // BINARY_GUIDED: F32 main/helper bias removes the non-native narrowing schedule node.
    // UNCERTAIN: step precision is not unique in retail; F32 also reduces the SDK residue.
    float bias, biasStep;
    float rz[3];
    DVector pt0, pt1, pt2;

    vertexMap = (TLVertex **)ours_ModelBuffer94B;
    pFace = (OursShadowFace *)(*(void **)((uint8 *)ours_ModelCurrentData + 0xa4)) + ours_ModelFrame * 2;
    pFaceEnd = (OursShadowFace *)(*(void **)((uint8 *)ours_ModelCurrentData + 0xa4)) +
        *(uint32 *)((uint8 *)ours_ModelCurrentData + 0xa0);
    nFaces = pFaceEnd - pFace;
    bias = 0.0f - ours_ShadowZRange4e108;
    pBatchEnd = &batch[1500];
    pBatch = batch;
    biasStep = ours_ShadowZRange4e108 / ((nFaces * 3) >> 2);

    for (; nFaces--; ++pFace)
    {
        if((signed char)ours_ModelNodeVisibility[pFace->visibilityIndex09])
        {
            v[0] = vertexMap[pFace->vertex[2]];
            v[1] = vertexMap[pFace->vertex[1]];
            v[2] = vertexMap[pFace->vertex[0]];
            OursShadowClassification classification = ours_ClassifyShadowTriangle_08610(g_ClipMask, &clipPlanes, v[0], v[1], v[2]);
            if (!classification)
            {
                SHADOW_FACING(v[0], v[1], v[2], bFacing);
                if(bFacing)
                {
                    ours_ModelShadowProject_08520(&v[0]->m_Vec, pBatch, (float)bias);
                    pBatch[0].color = alphaDiffuse;
                    ours_ModelShadowProject_08520(&v[1]->m_Vec, pBatch + 1, (float)bias);
                    pBatch[1].color = alphaDiffuse;
                    ours_ModelShadowProject_08520(&v[2]->m_Vec, pBatch + 2, (float)bias);
                    bias += biasStep;
                    pBatch[2].color = alphaDiffuse;
                    pBatch += 3;
                    if(pBatch == pBatchEnd)
                    {
#ifdef D3D_SDK242
                        ours_ModelTriangleAccumulator += (pBatch - batch) / 3;
#else
                        g_nModelTrisDrawn += (pBatch - batch) / 3;
#endif
                        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, (DWORD)0x1c4, batch, 1500, (DWORD)0x1c);
                        pBatch = batch;
                    }
                }
            }
            else if (classification == 2)
            {
                VEC_COPY(pBatch[0].m_Vec, v[0]->m_Vec);
                VEC_COPY(pBatch[1].m_Vec, v[1]->m_Vec);
                VEC_COPY(pBatch[2].m_Vec, v[2]->m_Vec);
                pVerts = pBatch;
                nVerts = 3;
                if(!d3d_ClipPolygon(clipPlanes, &pVerts, &nVerts))
                    continue;
                SHADOW_FACING(&pVerts[0], &pVerts[1], &pVerts[2], bFacing);
                if(!bFacing)
                    continue;
                {
                    TLVertex *pVert;
                    TLVertex *pPolyEnd = pVerts + nVerts;
                    for(pVert = pVerts; pVert < pPolyEnd; pVert++)
                    {
                        ours_ProjectShadowVertexInPlace(pVert, bias, alphaDiffuse);
                    }
                }
                bias += biasStep;
                if(pBatch + (nVerts - 2) * 3 >= pBatchEnd)
                {
#ifdef D3D_SDK242
                    ours_ModelTriangleAccumulator += (pBatch - batch) / 3;
#else
                    g_nModelTrisDrawn += (pBatch - batch) / 3;
#endif
                    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, (DWORD)0x1c4, batch, pBatch - batch, (DWORD)0x1c);
                    pBatch = batch;
                }
                for(--nVerts, i = 1; i < nVerts; i++)
                {
                    *pBatch++ = pVerts[0];
                    *pBatch++ = pVerts[i];
                    *pBatch++ = pVerts[i + 1];
                }
            }
        }
    }

    if(pBatch != batch)
    {
#ifdef D3D_SDK242
        ours_ModelTriangleAccumulator += (pBatch - batch) / 3;
#else
        g_nModelTrisDrawn += (pBatch - batch) / 3;
#endif
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, (DWORD)0x1c4, batch, pBatch - batch, (DWORD)0x1c);
    }
}

