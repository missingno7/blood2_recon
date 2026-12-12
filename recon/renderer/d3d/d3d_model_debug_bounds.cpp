// SDK 0x24950 calls 0x26390 twice, with the vertical edges expanded.
// The separate 0x23fb0 copy calls TLVertex::ClipExtra twelve times.
// Private ordinary-source proposal for B2.1 d3d.ren model debug-bounds
// (RVA 0x269b0, 6,592 mapped bytes), line clipper (0x26120, 2,191 B: the out-of-line copy of the shared inline
// ours_ClipLineSegment, d3d_clipper.h), and line helper (0x28370, 206 B). One -O2 unit: the vector-transform copy
// 0x26080, the clipper copy, the bounds body and the helper copy, in that order. Names and field labels are OURS. The main
// function's vertical path expands the established projection arithmetic. The helper packaging and
// exact original spelling are OURS; code and bindings require strict verification.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "matrix_ops.h"
#include "3d_ops.h"
// OURS compatibility with the SDK's existing 0x23fb0 locator name.
// Both revisions use the shared six-plane line clipper.
#ifdef D3D_SDK242
#define ours_ClipLineSegment ours_ModelDebugClipSegment
#endif
#include "d3d_line_clipper.h"
#include <stddef.h>

struct LTObject;

typedef char OursViewParams_ViewOffset[(offsetof(ViewParams, m_mView) == 0x11c) ? 1 : -1];
typedef char OursViewParams_ProjectionOffset[(offsetof(ViewParams, m_fProjXScale) == 0x21c) ? 1 : -1];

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
extern float g_NearZ;                     // B2 global 0x525e4.
extern float g_FarZ;                      // B2 global 0x525ec.
extern int g_bZBufferEnable;              // B2 global 0x53234.
#ifdef D3D_SDK242
// SDK 0x2497c and r_DrawPolyGrid at 0x2849d call this same inline copy
// at 0x248a0. The r_EndDrawWorld call at 0x190dd goes to 0x18b10.
struct RTexture;
extern RTexture *g_pBoundTextures[2];
extern int g_NormalTextureStage;
inline void r_DisableTexture()
{
    if (g_pBoundTextures[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_pBoundTextures[g_NormalTextureStage] = 0;
    }
}
#else
extern void d3d_DisableTexture();
#endif
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
// OURS: the native unit sees the common projector body and emits its ordinary copy.
#include "lt1_project_vertex.h"


// OURS: source-level recovery of 0x28370. B2: a static inline helper whose out-of-line copy (compiled with the default
// heuristic only) calls the vector transform, the line clipper and the projection out of line; the native copy takes
// its arguments in registers. It transforms a TLVertex pair by ViewParams+0x11c, clips it with the full mask, projects
// it and submits one line.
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

    MatVMul_InPlace_H(&g_ViewParams.m_mView, &vertices[0].m_Vec);
    MatVMul_InPlace_H(&g_ViewParams.m_mView, &vertices[1].m_Vec);
    if(ours_ClipLineSegment(vertices, 0x3f))
    {
        ProjectVertexToScreen(&vertices[0], &g_ViewParams);
        ProjectVertexToScreen(&vertices[1], &g_ViewParams);
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, D3DFVF_TLVERTEX,
                                    vertices, 2, D3DDP_DONOTCLIP);
    }
}


// OURS: vertical edge source expansion of the established projection arithmetic.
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

    MatVMul_InPlace_H(&g_ViewParams.m_mView, &vertices[0].m_Vec);
    MatVMul_InPlace_H(&g_ViewParams.m_mView, &vertices[1].m_Vec);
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

// OURS: source-level proposal for 0x269b0. It recovers the eight AABB corners,
// the eight perimeter edges, the four vertical edges, and state transitions.
// Retail keeps the perimeter helper calls and expands the vertical edge.
// SDK retains its previously reconstructed source shape.
void ours_DrawDebugModelBounds_269b0()
{
    OursModelDebugObjectView *object;
    OursModelBoundsRecord *bounds;
    DVector corners[8];
    int i;

#ifdef D3D_SDK242
    r_DisableTexture();
#else
    d3d_DisableTexture();
#endif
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
