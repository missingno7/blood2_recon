// SDK 0x22760 also expands the six-plane clipper, with five calls to the same TLVertex::ClipExtra at 0x224d0 as
// the debug bounds.
// B2.1 line-system drawing:
// r_DrawLineSystems (0x24830) and per-system body (0x24930, 5,955 bytes).
// The line system and its lines are the engine's LineSystem_t and LSLine.
#include "r_slots.h"
#include "r_console_vars.h"
#include "r_object_queues.h"
#include "d3d_texture.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "d3d_line_clipper.h"
#include "r_object_types.h"
#include "d3d_clip_state.h"
#include "quat_lt1.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"
#include "../../engine/objects/line_system_lt1.h"    // LineSystem_t, LSLine

typedef char OursLineViewMatrixOffset[(offsetof(ViewParams_t,m_mView)==0x11c)?1:-1];
typedef char OursLineViewProjectionOffset[(offsetof(ViewParams_t,m_fProjXScale)==0x21c)?1:-1];

DLink g_LineSystems;           // B2 RVA 0x536c0
// B2: the transform setup and the screen projection are visible inline (lt1_object_transform.h, lt1_project_vertex.h).
// The body calls d3d_SetupTransformation out of line (the kept copy 0xad10) and expands both projections; the unit's
// .data1 0x10058da0.. holds the discarded copies' packets in definition order: quat_ConvertToMatrix (quat_lt1.h,
// refused in the SetupTransformation copy), d3d_SetupTransformation, ProjectVertexToScreen, then the body's.
#include "lt1_object_transform.h"
#include "lt1_project_vertex.h"


// The segment clip is the shared inline line clipper ours_ClipLineSegment (d3d_clipper.h) with the full plane
// mask: native expands it here (ClipExtra 0x246a0 is this unit's copy, called where the inline budget is spent).

// B2 0x24930 (5,955 bytes): the object transform, then per line both end points transformed to camera space and
// coloured (alpha scaled by the object's alpha), clipped by the inline line clipper with the full plane mask, projected
// and drawn as a two-vertex line list. A rejected line takes its own copy of the advance (0x25dd1, shared by every
// plane's rejection); the vertex pair is addressed through a pointer local.
static void r_DrawLineSystem(LineSystem_t *pObject)
{
    TLVertex verts[2], *pVerts;
    DMatrix objectToWorld, objectToCamera;
    LSLine *pLine;
    float alpha;

    d3d_SetupTransformation(&pObject->m_Object.m_Pos, (float *)&pObject->m_Object.m_Rotation, &pObject->m_Object.m_Scale, &objectToWorld);
    MatMul(&objectToCamera, &g_ViewParams.m_mView, &objectToWorld);
    alpha = (float)pObject->m_Object.m_ColorA;
    pVerts = verts;
    pLine = pObject->m_LineHead.m_pNext;
    while(pLine != &pObject->m_LineHead)
    {
        pVerts[0].rhw = MatVMul_H(&pVerts[0].m_Vec, &objectToCamera, &pLine->m_Points[0].m_Pos);
        pVerts[0].rgb.r = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[0].r);
        pVerts[0].rgb.g = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[0].g);
        pVerts[0].rgb.b = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[0].b);
        pVerts[0].rgb.a = (uint8)RoundFloatToInt(alpha * pLine->m_Points[0].a);
        pVerts[1].rhw = MatVMul_H(&pVerts[1].m_Vec, &objectToCamera, &pLine->m_Points[1].m_Pos);
        pVerts[1].rgb.r = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[1].r);
        pVerts[1].rgb.g = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[1].g);
        pVerts[1].rgb.b = (uint8)RoundFloatToInt(255.0f * pLine->m_Points[1].b);
        pVerts[1].rgb.a = (uint8)RoundFloatToInt(alpha * pLine->m_Points[1].a);
        if(!ours_ClipLineSegment(pVerts, ALL_CLIP_FLAGS))
        {
            pLine = pLine->m_pNext;
            continue;
        }
        ProjectVertexToScreen(&pVerts[0], &g_ViewParams);
        ProjectVertexToScreen(&pVerts[1], &g_ViewParams);
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, D3DFVF_TLVERTEX, pVerts, 2, D3DDP_DONOTCLIP | D3DDP_DONOTUPDATEEXTENTS | D3DDP_DONOTLIGHT);
        pLine = pLine->m_pNext;
    }
}

// B2.1 0x24830: draws the queued line systems with no texture and no fog, frees their ObjectLinks and empties
// the queue.
void r_DrawLineSystems()
{
    DLink *pLink;
    if(g_LineSystems.m_pNext==&g_LineSystems) return;
    if(g_CurTex[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0,0);
        g_CurTex[g_NormalTextureStage]=0;
    }
    if(g_CV_FogEnable)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,0);

    pLink=g_LineSystems.m_pNext;
    while(pLink!=&g_LineSystems)
    {
        DLink *pNext=pLink->m_pNext;
        ObjectLink *pEntry=(ObjectLink *)pLink->m_pData;
        r_DrawLineSystem((LineSystem_t *)pEntry->m_pObject);
        sb_Free(&g_ObjectDrawBank,pEntry);
        pLink=pNext;
    }
    dl_TieOff(&g_LineSystems);
    if(g_CV_FogEnable)
        g_pD3DDevice->SetRenderState(D3DRENDERSTATE_FOGENABLE,1);
}
