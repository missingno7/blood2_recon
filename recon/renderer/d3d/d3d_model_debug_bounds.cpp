// Private ordinary-source proposal for B2.1 d3d.ren model debug-bounds
// (RVA 0x269b0, 6,592 mapped bytes), line clipper (0x26120, 2,191 B: the out-of-line copy of the shared inline
// ours_ClipLineSegment, d3d_clipper.h), and line helper (0x28370, 206 B). One -O2 unit: the vector-transform copy
// 0x26080, the clipper copy, the bounds body and the helper copy, in that order. Names and field labels are OURS. The main
// function's vertical path expands the established projection arithmetic. The helper packaging and
// exact original spelling are OURS; code and bindings require strict verification.
#include "r_slots.h"
#include "matrix_ops.h"
#include "3d_ops.h"
#ifdef D3D_SDK242
#include "d3d_clipper.h"
#else
#include "d3d_line_clipper.h"
#endif
#include <stddef.h>

struct LTObject;

struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_View;
    uint8 m_Unknown15c[0xc0];
#ifdef D3D_SDK242
    float m_Projection[6];
#else
    float m_fProjXScale, m_fProjXOffset, m_fProjYScale, m_fProjYOffset, m_fProjZScale, m_fProjZOffset;
#endif
};
typedef char OursViewParams_ViewOffset[(offsetof(ViewParams, m_View) == 0x11c) ? 1 : -1];
#ifdef D3D_SDK242
typedef char OursViewParams_ProjectionOffset[(offsetof(ViewParams, m_Projection) == 0x21c) ? 1 : -1];
#else
typedef char OursViewParams_ProjectionOffset[(offsetof(ViewParams, m_fProjXScale) == 0x21c) ? 1 : -1];
#endif

struct OursModelBoundsRecord
{
    uint8 m_Unknown00[8];
    float m_HalfX;
    float m_HalfY;
    float m_HalfZ;
};

struct OursModelDebugObjectView
{
    uint8 m_Unknown00[0x38];
    DVector m_Position;
    uint8 m_Unknown44[0x118];
    OursModelBoundsRecord *m_pBounds;
};
typedef char OursModelDebugObject_PositionOffset[
    (offsetof(OursModelDebugObjectView, m_Position) == 0x38) ? 1 : -1];
typedef char OursModelDebugObject_BoundsOffset[
    (offsetof(OursModelDebugObjectView, m_pBounds) == 0x15c) ? 1 : -1];

extern LTObject *ours_ModelCurrentObject; // B2 global 0x52418, shared with model-core/backend TUs.
extern ViewParams g_ViewParams;
extern float g_NearZ;                     // B2 global 0x525e4.
extern float g_FarZ;                      // B2 global 0x525ec.
extern int g_bZBufferEnable;              // B2 global 0x53234.
extern void d3d_DisableTexture();
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#ifndef D3D_SDK242
// OURS: the native unit sees the common projector body and emits its ordinary copy.
#include "lt1_project_vertex.h"
#endif

#ifdef D3D_SDK242
// SDK 24.2a: the earlier plane-loop proposal (the SDK clipper header only declares the clippers). B2 uses the shared
// inline line clipper ours_ClipLineSegment (d3d_clipper.h), whose out-of-line copy is 0x26120.
static int ours_ModelDebugPointInside(const DVector &point, unsigned plane)
{
    // Keep the target's comparison polarity; unordered values follow the
    // explicit negated-comparison behavior used by the neighboring clippers.
    switch(plane)
    {
    case 0: return !(point.z < g_NearZ);
    case 1: return !(-point.z >= point.x);
    case 2: return !(point.y >= point.z);
    case 3: return !(point.x >= point.z);
    case 4: return !(-point.z >= point.y);
    default: return !(point.z > g_FarZ);
    }
}

static float ours_ModelDebugIntersection(const DVector &a, const DVector &b,
                                         unsigned plane)
{
    switch(plane)
    {
    case 0: return (g_NearZ - a.z) / (b.z - a.z);
    case 1: return -(a.x + a.z) / ((b.x + b.z) - (a.x + a.z));
    case 2: return (a.z - a.y) / ((b.y - b.z) - (a.y - a.z));
    case 3: return (a.z - a.x) / ((b.x - b.z) - (a.x - a.z));
    case 4: return -(a.y + a.z) / ((b.y + b.z) - (a.y + a.z));
    default: return (g_FarZ - a.z) / (b.z - a.z);
    }
}

// OURS: ordinary-source proposal for 0x26120. It tests active camera-frustum
// planes in this native bit order and interpolates only position and the extra
// fields written by TLVertex::ClipExtra (UV and diffuse color). The helper does
// not update rhw or specular.
static int ours_ModelDebugClipSegment(TLVertex vertices[2], uint32 clipMask)
{
    static const uint32 planeBits[6] = { 1, 4, 8, 0x10, 0x20, 2 };
    unsigned plane;
    for(plane = 0; plane < 6; ++plane)
    {
        int insideA, insideB;
        float t;
        TLVertex *outside;
        float x, y, z;
        if(!(clipMask & planeBits[plane]))
            continue;
        insideA = ours_ModelDebugPointInside(vertices[0].m_Vec, plane);
        insideB = ours_ModelDebugPointInside(vertices[1].m_Vec, plane);
        if(!insideA && !insideB)
            return 0;
        if(insideA == insideB)
            continue;
        t = ours_ModelDebugIntersection(vertices[0].m_Vec,
                                         vertices[1].m_Vec, plane);
        outside = insideA ? &vertices[1] : &vertices[0];
        x = vertices[0].m_Vec.x + t * (vertices[1].m_Vec.x - vertices[0].m_Vec.x);
        y = vertices[0].m_Vec.y + t * (vertices[1].m_Vec.y - vertices[0].m_Vec.y);
        z = vertices[0].m_Vec.z + t * (vertices[1].m_Vec.z - vertices[0].m_Vec.z);
        // The native stores the boundary coordinate directly after deriving
        // the other coordinates from t; preserve those exact plane values.
        switch(plane)
        {
        case 0: z = g_NearZ; break;
        case 1: x = -z; break;
        case 2: y = z; break;
        case 3: x = z; break;
        case 4: y = -z; break;
        default: z = g_FarZ; break;
        }
        outside->m_Vec.x = x;
        outside->m_Vec.y = y;
        outside->m_Vec.z = z;
        TLVertex::ClipExtra(&vertices[0], &vertices[1], outside, t);
    }
    return 1;
}
#endif

// OURS: source-level recovery of 0x28370. B2: a static inline helper whose out-of-line copy (compiled with the default
// heuristic only) calls the vector transform, the line clipper and the projection out of line; the native copy takes
// its arguments in registers. It transforms a TLVertex pair by ViewParams+0x11c, clips it with the full mask, projects
// it and submits one line.
#ifdef D3D_SDK242
static inline void ours_DrawModelDebugEdge_28370(const DVector &a, const DVector &b)
{
    TLVertex vertices[2];
    vertices[1].color = 0xffffffff;
    vertices[0].color = 0xffffffff;
    vertices[0].m_Vec.x = a.x;
    vertices[0].m_Vec.y = a.y;
    vertices[0].m_Vec.z = a.z;
    vertices[1].m_Vec.x = b.x;
    vertices[1].m_Vec.y = b.y;
    vertices[1].m_Vec.z = b.z;

    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[0].m_Vec);
    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[1].m_Vec);
#ifdef D3D_SDK242
    if(ours_ModelDebugClipSegment(vertices, 0x3f))
#else
    if(ours_ClipLineSegment(vertices, 0x3f))
#endif
    {
        ProjectVertexToScreen(&vertices[0], &g_ViewParams);
        ProjectVertexToScreen(&vertices[1], &g_ViewParams);
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, D3DFVF_TLVERTEX,
                                    vertices, 2, D3DDP_DONOTCLIP);
    }
}

#else
static inline void ours_DrawModelDebugPerimeterEdge(const DVector &a, const DVector &b, uint32 color)
{
    TLVertex vertices[2];
    vertices[1].color = color;
    vertices[0].color = color;
    vertices[0].m_Vec.x = a.x;
    vertices[0].m_Vec.y = a.y;
    vertices[0].m_Vec.z = a.z;
    vertices[1].m_Vec.x = b.x;
    vertices[1].m_Vec.y = b.y;
    vertices[1].m_Vec.z = b.z;

    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[0].m_Vec);
    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[1].m_Vec);
#ifdef D3D_SDK242
    if(ours_ModelDebugClipSegment(vertices, 0x3f))
#else
    if(ours_ClipLineSegment(vertices, 0x3f))
#endif
    {
        ProjectVertexToScreen(&vertices[0], &g_ViewParams);
        ProjectVertexToScreen(&vertices[1], &g_ViewParams);
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, D3DFVF_TLVERTEX,
                                    vertices, 2, D3DDP_DONOTCLIP);
    }
}

#endif

// OURS: vertical edge source expansion of the established projection arithmetic.
#ifndef D3D_SDK242
static inline void ours_DrawVerticalModelDebugEdge(const DVector &a, const DVector &b, uint32 color)
{
    TLVertex vertices[2];
    vertices[1].color = color;
    vertices[0].color = color;
    vertices[0].m_Vec.x = a.x;
    vertices[0].m_Vec.y = a.y;
    vertices[0].m_Vec.z = a.z;
    vertices[1].m_Vec.x = b.x;
    vertices[1].m_Vec.y = b.y;
    vertices[1].m_Vec.z = b.z;

    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[0].m_Vec);
    MatVMul_InPlace_H(&g_ViewParams.m_View, &vertices[1].m_Vec);
    if(ours_ClipLineSegment(vertices, 0x3f))
    {
        {
            TLVertex *pVert = &vertices[0];
            ViewParams *pParams = &g_ViewParams;
            float reciprocalZ = 1.0f / pVert->m_Vec.z;
            pVert->rhw = reciprocalZ;
            pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
            pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
            pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
        }
        {
            TLVertex *pVert = &vertices[1];
            ViewParams *pParams = &g_ViewParams;
            float reciprocalZ = 1.0f / pVert->m_Vec.z;
            pVert->rhw = reciprocalZ;
            pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
            pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
            pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
        }
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, D3DFVF_TLVERTEX,
                                    vertices, 2, D3DDP_DONOTCLIP);
    }
}
#endif

// OURS: source-level proposal for 0x269b0. It recovers the eight AABB corners,
// the eight perimeter edges, the four vertical edges, and state transitions.
// Retail keeps the perimeter helper calls and expands the vertical edge.
// SDK retains its previously reconstructed source shape.
#ifdef D3D_SDK242
void ours_DrawDebugModelBounds_269b0()
{
    OursModelDebugObjectView *object;
    OursModelBoundsRecord *bounds;
    DVector corners[8];
    unsigned i;

    d3d_DisableTexture();
    object = (OursModelDebugObjectView *)ours_ModelCurrentObject;
    bounds = object->m_pBounds;
    if(!bounds)
        return;

    corners[0].x = object->m_Position.x - bounds->m_HalfX;
    corners[0].y = object->m_Position.y + bounds->m_HalfY;
    corners[0].z = object->m_Position.z - bounds->m_HalfZ;
    corners[1].x = object->m_Position.x + bounds->m_HalfX;
    corners[1].y = corners[0].y;
    corners[1].z = corners[0].z;
    corners[2].x = corners[1].x;
    corners[2].y = corners[0].y;
    corners[2].z = object->m_Position.z + bounds->m_HalfZ;
    corners[3].x = corners[0].x;
    corners[3].y = corners[0].y;
    corners[3].z = corners[2].z;
    corners[4].x = corners[0].x;
    corners[4].y = object->m_Position.y - bounds->m_HalfY;
    corners[4].z = corners[0].z;
    corners[5].x = corners[1].x;
    corners[5].y = corners[4].y;
    corners[5].z = corners[0].z;
    corners[6].x = corners[1].x;
    corners[6].y = corners[4].y;
    corners[6].z = corners[2].z;
    corners[7].x = corners[0].x;
    corners[7].y = corners[4].y;
    corners[7].z = corners[2].z;

    // Native uses the fixed state transitions (not a saved-state restore).
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)14, 0);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)7, 0);
    for(i = 0; i < 4; ++i)
    {
        unsigned next = (i + 1) & 3;
        ours_DrawModelDebugEdge_28370(corners[i + 4], corners[next + 4]);
        ours_DrawModelDebugEdge_28370(corners[i], corners[next]);
        ours_DrawModelDebugEdge_28370(corners[i], corners[i + 4]);
    }
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)14, 1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)7, g_bZBufferEnable);
}
#else
void ours_DrawDebugModelBounds_269b0()
{
    OursModelDebugObjectView *object;
    OursModelBoundsRecord *bounds;
    DVector corners[8];
    int i;

    d3d_DisableTexture();
    object = (OursModelDebugObjectView *)ours_ModelCurrentObject;
    if(object->m_pBounds)
    {
    bounds = object->m_pBounds;

    corners[0].x = object->m_Position.x - bounds->m_HalfX;
    corners[0].y = object->m_Position.y + bounds->m_HalfY;
    corners[0].z = object->m_Position.z - bounds->m_HalfZ;
    corners[1].x = object->m_Position.x + bounds->m_HalfX;
    corners[1].y = object->m_Position.y + bounds->m_HalfY;
    corners[1].z = object->m_Position.z - bounds->m_HalfZ;
    corners[2].x = object->m_Position.x + bounds->m_HalfX;
    corners[2].y = object->m_Position.y + bounds->m_HalfY;
    corners[2].z = object->m_Position.z + bounds->m_HalfZ;
    corners[3].x = object->m_Position.x - bounds->m_HalfX;
    corners[3].y = object->m_Position.y + bounds->m_HalfY;
    corners[3].z = object->m_Position.z + bounds->m_HalfZ;
    corners[4].x = object->m_Position.x - bounds->m_HalfX;
    corners[4].y = object->m_Position.y - bounds->m_HalfY;
    corners[4].z = object->m_Position.z - bounds->m_HalfZ;
    corners[5].x = object->m_Position.x + bounds->m_HalfX;
    corners[5].y = object->m_Position.y - bounds->m_HalfY;
    corners[5].z = object->m_Position.z - bounds->m_HalfZ;
    corners[6].x = object->m_Position.x + bounds->m_HalfX;
    corners[6].y = object->m_Position.y - bounds->m_HalfY;
    corners[6].z = object->m_Position.z + bounds->m_HalfZ;
    corners[7].x = object->m_Position.x - bounds->m_HalfX;
    corners[7].y = object->m_Position.y - bounds->m_HalfY;
    corners[7].z = object->m_Position.z + bounds->m_HalfZ;

    // Native uses the fixed state transitions (not a saved-state restore).
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)14, 0);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)7, 0);
    for(i = 0; i < 4; i++)
    {
        ours_DrawModelDebugPerimeterEdge(corners[i + 4], corners[(i + 1) % 4 + 4], 0xffffffff);
        ours_DrawModelDebugPerimeterEdge(corners[i], corners[(i + 1) % 4], 0xffffffff);
        ours_DrawVerticalModelDebugEdge(corners[i], corners[i + 4], 0xffffffff);
    }
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)14, 1);
    g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)7, g_bZBufferEnable);
    }
}
#endif
