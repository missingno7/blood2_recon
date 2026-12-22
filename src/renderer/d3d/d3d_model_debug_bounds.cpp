// The debug bounding box of a model (d3d.ren 0x26080..0x28440): the box of its animation drawn as twelve lines, clipped
// with the shared line clipper (d3d_clipper.h). The vertical edges are expanded inline, the others call the helper.
#include "r_slots.h"
#include "d3d_device.h"
#include "r_model.h"
#include "d3d_texture.h"
#include "ours_lt1_view_params.h"
#include "matrix_ops.h"
#include "3d_ops.h"
// The SDK locator name of the same clipper.
#ifdef D3D_SDK242
#define ours_ClipLineSegment ours_ModelDebugClipSegment
#endif
#include "d3d_line_clipper.h"
#include <stddef.h>

class DObject;

typedef char OursViewParams_ViewOffset[(offsetof(ViewParams_t, m_mView) == 0x11c) ? 1 : -1];
typedef char OursViewParams_ProjectionOffset[(offsetof(ViewParams_t, m_fProjXScale) == 0x21c) ? 1 : -1];


#ifdef D3D_SDK242
// The SDK build shares this inline copy with r_DrawPolyGrid (0x248a0).
struct RTexture_t;
inline void r_DisableTexture()
{
    if (g_CurTex[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0, 0);
        g_CurTex[g_NormalTextureStage] = 0;
    }
}
#else
#endif
#include "r_projection.h"
// The unit keeps its own copy of the projector.
#include "lt1_project_vertex.h"


// OURS: B2 0x28370. Transforms two points to camera space, clips and projects them and draws one line. The
// compiler also keeps it out of line.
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


// OURS: the same with the projection written out.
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
            ViewParams_t *pParams = &g_ViewParams;
            float reciprocalZ = 1.0f / pVert->m_Vec.z;
            pVert->rhw = reciprocalZ;
            pVert->m_Vec.x = (pVert->m_Vec.x * pParams->m_fProjXScale + pVert->m_Vec.z * pParams->m_fProjXOffset) * reciprocalZ;
            pVert->m_Vec.y = (pVert->m_Vec.y * pParams->m_fProjYScale + pVert->m_Vec.z * pParams->m_fProjYOffset) * reciprocalZ;
            pVert->m_Vec.z = (pVert->m_Vec.z * pParams->m_fProjZScale + pParams->m_fProjZOffset) * reciprocalZ;
        }
        {
            TLVertex *pVert = &vertices[1];
            ViewParams_t *pParams = &g_ViewParams;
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

// B2 0x269b0: draws the box of the current model's animation dimensions, with the Z buffer off.
void r_DrawModelBox()
{
    ModelInstance_t *object;
    ModelAnim *pAnim;
    DVector corners[8];
    int i;

#ifdef D3D_SDK242
    r_DisableTexture();
#else
    d3d_DisableTexture();
#endif
    object = (ModelInstance_t *)g_pInstance;
    if(object->m_AnimTracker.m_pCurAnim)
    {
    pAnim = object->m_AnimTracker.m_pCurAnim;

    corners[0].x = object->m_Object.m_Pos.x - pAnim->m_vDims.x;
    corners[0].y = object->m_Object.m_Pos.y + pAnim->m_vDims.y;
    corners[0].z = object->m_Object.m_Pos.z - pAnim->m_vDims.z;
    corners[1].x = object->m_Object.m_Pos.x + pAnim->m_vDims.x;
    corners[1].y = object->m_Object.m_Pos.y + pAnim->m_vDims.y;
    corners[1].z = object->m_Object.m_Pos.z - pAnim->m_vDims.z;
    corners[2].x = object->m_Object.m_Pos.x + pAnim->m_vDims.x;
    corners[2].y = object->m_Object.m_Pos.y + pAnim->m_vDims.y;
    corners[2].z = object->m_Object.m_Pos.z + pAnim->m_vDims.z;
    corners[3].x = object->m_Object.m_Pos.x - pAnim->m_vDims.x;
    corners[3].y = object->m_Object.m_Pos.y + pAnim->m_vDims.y;
    corners[3].z = object->m_Object.m_Pos.z + pAnim->m_vDims.z;
    corners[4].x = object->m_Object.m_Pos.x - pAnim->m_vDims.x;
    corners[4].y = object->m_Object.m_Pos.y - pAnim->m_vDims.y;
    corners[4].z = object->m_Object.m_Pos.z - pAnim->m_vDims.z;
    corners[5].x = object->m_Object.m_Pos.x + pAnim->m_vDims.x;
    corners[5].y = object->m_Object.m_Pos.y - pAnim->m_vDims.y;
    corners[5].z = object->m_Object.m_Pos.z - pAnim->m_vDims.z;
    corners[6].x = object->m_Object.m_Pos.x + pAnim->m_vDims.x;
    corners[6].y = object->m_Object.m_Pos.y - pAnim->m_vDims.y;
    corners[6].z = object->m_Object.m_Pos.z + pAnim->m_vDims.z;
    corners[7].x = object->m_Object.m_Pos.x - pAnim->m_vDims.x;
    corners[7].y = object->m_Object.m_Pos.y - pAnim->m_vDims.y;
    corners[7].z = object->m_Object.m_Pos.z + pAnim->m_vDims.z;

    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);
    for(i = 0; i < 4; i++)
    {
        ours_DrawModelDebugPerimeterEdge(corners[i + 4], corners[(i + 1) % 4 + 4], 0xffffffff);
        ours_DrawModelDebugPerimeterEdge(corners[i], corners[(i + 1) % 4], 0xffffffff);
        ours_DrawVerticalModelDebugEdge(corners[i], corners[i + 4], 0xffffffff);
    }
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
    g_pD3DDevice->SetRenderState(D3DRENDERSTATE_ZENABLE, g_bZBufferEnable);
    }
}
