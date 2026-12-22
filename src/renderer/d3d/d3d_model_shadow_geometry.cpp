// Model shadows, the clipped route (d3d.ren 0x6d10..0x851f, SDK 0x8590..0x97af): projection with a depth bias, the
// plane classifier and r_DrawModelTrisSolidClipped. The SDK build inlines the helpers that the retail build calls.
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "r_model.h"
#include "d3d_clip_state.h"
#include "matrix_ops.h"
#include "3d_ops.h"

struct Model;
typedef char OursAssert_ShadowTLVertex32[(sizeof(TLVertex) == 32) ? 1 : -1];

typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];

// B2 0x8520. x and y use the reciprocal w of the point; then the bias is added to z and both w and z are computed
// again from the biased point.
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

// B2 0x8610: tests a triangle against the planes of `active` in the order near, left, top, right, bottom, far.
// Returns 1 when it is outside one plane, 2 when it crosses one (*clipPlanes: the planes still to clip), else 0.

#ifdef D3D_SDK242
// The SDK returns a byte; the retail code calls the int function.
typedef uint8 OursShadowClassification;
static inline OursShadowClassification r_GetTriClipStatus(uint32 active, uint32 *clipPlanes,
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
#include "d3d_model_shadow_geometry.h"
#endif

// The shared clippers and their dispatcher (d3d_clipper.h), expanded inline in the clipped path below.
#include "d3d_clipper.h"

static inline void ours_ProjectShadowVertexInPlace(TLVertex *dest, float bias, uint32 alphaDiffuse)
{
    // The matrix is read directly from the global at each use; retail projects x first, SDK y first.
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

// OURS macro: winding test of a shadow triangle (vertices in the order 2, 1, 0). It is written out at both sites;
// an inline function is not expanded there.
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
void r_DrawModelTrisSolidClipped(uint32 alphaDiffuse)
{
    TLVertex batch[1500];
    TLVertex *pBatch, *pBatchEnd, *pVerts;
    ModelTri *pFace, *pFaceEnd;
    TLVertex **vertexMap;
    TLVertex *v[3];
    uint32 nFaces, clipPlanes;
    int nVerts, i, bFacing;
    // Float steps match; the original precision is not certain.
    float bias, biasStep;
    float rz[3];
    DVector pt0, pt1, pt2;

    vertexMap = (TLVertex **)g_PseudoIndices;
    pFace = g_pModel->m_pTris + g_LodNum * 2;
    pFaceEnd = g_pModel->m_pTris +
        g_pModel->m_nTris;
    nFaces = pFaceEnd - pFace;
    bias = 0.0f - g_CV_ShadowZRange;
    pBatchEnd = &batch[1500];
    pBatch = batch;
    biasStep = g_CV_ShadowZRange / ((nFaces * 3) >> 2);

    for (; nFaces--; ++pFace)
    {
        if((signed char)g_VisibleNodes[pFace->m_iNode])
        {
            v[0] = vertexMap[pFace->m_Indices[2]];
            v[1] = vertexMap[pFace->m_Indices[1]];
            v[2] = vertexMap[pFace->m_Indices[0]];
            OursShadowClassification classification = r_GetTriClipStatus(g_ClipMask, &clipPlanes, v[0], v[1], v[2]);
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
                        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, 1500, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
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
                    g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, pBatch - batch, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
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
        g_pD3DDevice->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_TLVERTEX, batch, pBatch - batch, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
    }
}

