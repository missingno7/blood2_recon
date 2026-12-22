// Model shadows, the unclipped route (d3d.ren 0x8520..0x8e90).
#include <stddef.h>
#include "ours_lt1_view_params.h"
#include "r_slots.h"
#include "r_model.h"
#include "matrix_ops.h"
#include "3d_ops.h"

#ifndef RENDERER_SOFT
struct Model;
typedef char OursAssert_ShadowTLVertex32[(sizeof(TLVertex) == 32) ? 1 : -1];

#ifdef D3D_SDK242
// OURS name: the SDK's per-model triangle count (+0x48340), reset at +0x1145d and added to the frame total.
int ours_ModelTriangleAccumulator;
#else
#endif

typedef char OursAssert_ShadowViewSize[(sizeof(ViewParams_t) == 0x3cc) ? 1 : -1];

// The projection below with double intermediates. Nothing calls it.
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

// B2 0x8520. x and y use the reciprocal w of the point; z gets the bias and is projected with its own w.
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

#include "r_triangle_clip.h"

#ifndef RENDERER_SOFT
// OURS: the same projection from a transformed vertex; the body below expands it three times.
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

// OURS: submits the batch.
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

// B2 0x8990. Draws the shadow of the current model without clipping: front faces of visible nodes, projected into a
// 1,500-vertex batch with alphaDiffuse as their colour.
void r_DrawModelTrisSolidUnclipped(uint32 alphaDiffuse)
{
    TLVertex batch[1500];
    // The order of these declarations follows Shogo and is needed for the match.
    TLVertex **vertexMap = (TLVertex **)g_PseudoIndices;
    TLVertex *pEnd = &batch[1500];
    TLVertex *pVert = batch;
    ModelTri *pFace = g_pModel->m_pTris + g_LodNum * 2;
    ModelTri *pFaceEnd = g_pModel->m_pTris + g_pModel->m_nTris;
    uint32 nFaces = pFaceEnd - pFace;
    float bias = -g_CV_ShadowZRange;
    float biasStep = g_CV_ShadowZRange / ((nFaces * 3) >> 2);
    TLVertex *pts[3];

    while (nFaces--)
    {
        if ((signed char)g_VisibleNodes[pFace->m_iNode])
        {
            pts[0] = vertexMap[pFace->m_Indices[0]];
            pts[1] = vertexMap[pFace->m_Indices[1]];
            pts[2] = vertexMap[pFace->m_Indices[2]];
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

// B2 0x8e90, called by r_TermModelDraw.
extern IUnknown *ours_ModelReleaseObject_522d4;
extern uint32 ours_ModelTermState_522d0;
// OURS: releases one object of the renderer and clears the state word next to it; what they are is not known.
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
