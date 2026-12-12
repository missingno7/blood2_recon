// SDK 0x22760 also expands the six-plane clipper, with five calls
// to the same TLVertex::ClipExtra at 0x224d0 as the debug bounds.
// OURS, BINARY_DECOMPILED proposal for B2.1 line-system drawing:
// d3d_DrawLineSystems (0x24830) and per-system body (0x24930, 5,955 bytes).
// Queue/line record views below are partial and offset-measured; no original
// source filename or field names are claimed.
#include "r_slots.h"
#include "ours_lt1_view_params.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#include "d3d_line_clipper.h"
#include "quat_lt1.h"
#include <stddef.h>
#define ASSERT(exp)
#include "struct_bank.h"

struct OursLineSegment
{
    DVector m_Start;             // +0x00
    float m_StartColor[4];       // +0x0c, RGBA floats
    DVector m_End;               // +0x1c
    float m_EndColor[4];         // +0x28, RGBA floats
    uint32 m_Unknown38[2];       // +0x38
    OursLineSegment *m_pNext;    // +0x40
};
typedef char OursLineSegmentEndOffset[(offsetof(OursLineSegment,m_End)==0x1c)?1:-1];
typedef char OursLineSegmentNextOffset[(offsetof(OursLineSegment,m_pNext)==0x40)?1:-1];
typedef char OursLineSegmentSize[(sizeof(OursLineSegment)==0x44)?1:-1];

struct OursLineSystemObject
{
    uint8 m_Unknown00[0x30];
    uint8 m_ColorR, m_ColorG, m_ColorB, m_Alpha; // +0x30
    uint8 m_Unknown34[4];
    DVector m_Position;          // +0x38
    float m_Rotation[4];         // +0x44, quaternion
    DVector m_Scale;             // +0x54
    uint8 m_Unknown60[0x110];
    OursLineSegment *m_pLines;   // +0x170; empty value is object+0x130
};
typedef char OursLineObjectPosOffset[(offsetof(OursLineSystemObject,m_Position)==0x38)?1:-1];
typedef char OursLineObjectRotationOffset[(offsetof(OursLineSystemObject,m_Rotation)==0x44)?1:-1];
typedef char OursLineObjectScaleOffset[(offsetof(OursLineSystemObject,m_Scale)==0x54)?1:-1];
typedef char OursLineObjectListOffset[(offsetof(OursLineSystemObject,m_pLines)==0x170)?1:-1];

struct OursLineObjectLink { DLink m_Link; OursLineSystemObject *m_pObject; };
typedef char OursLineViewMatrixOffset[(offsetof(ViewParams,m_mView)==0x11c)?1:-1];
typedef char OursLineViewProjectionOffset[(offsetof(ViewParams,m_fProjXScale)==0x21c)?1:-1];

struct RTexture;
DLink g_LineSystemList;           // B2 RVA 0x536c0
extern StructBank g_ObjectBank;          // B2 RVA 0x52ad8
extern float g_NearZ, g_FarZ;            // B2 RVAs 0x525e4/0x525ec
extern int g_CV_FogEnable;               // B2 RVA 0x52bd8
extern int g_NormalTextureStage;         // B2 RVA 0x5307c
extern RTexture *g_pBoundTextures[2];    // B2 RVA 0x53560
extern IDirect3DDevice3 *g_pD3DDevice;   // B2 RVA 0x53238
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
static void ours_DrawLineSystem_24930(OursLineSystemObject *pObject)
{
    TLVertex verts[2], *pVerts;
    DMatrix objectToWorld, objectToCamera;
    OursLineSegment *pLine;
    float alpha;

    d3d_SetupTransformation(&pObject->m_Position, pObject->m_Rotation, &pObject->m_Scale, &objectToWorld);
    MatMul(&objectToCamera, &g_ViewParams.m_mView, &objectToWorld);
    alpha = (float)pObject->m_Alpha;
    pVerts = verts;
    pLine = pObject->m_pLines;
    while(pLine != (OursLineSegment *)((uint8 *)pObject + 0x130))
    {
        pVerts[0].rhw = MatVMul_H(&pVerts[0].m_Vec, &objectToCamera, &pLine->m_Start);
        pVerts[0].rgb.r = (uint8)RoundFloatToInt(255.0f * pLine->m_StartColor[0]);
        pVerts[0].rgb.g = (uint8)RoundFloatToInt(255.0f * pLine->m_StartColor[1]);
        pVerts[0].rgb.b = (uint8)RoundFloatToInt(255.0f * pLine->m_StartColor[2]);
        pVerts[0].rgb.a = (uint8)RoundFloatToInt(alpha * pLine->m_StartColor[3]);
        pVerts[1].rhw = MatVMul_H(&pVerts[1].m_Vec, &objectToCamera, &pLine->m_End);
        pVerts[1].rgb.r = (uint8)RoundFloatToInt(255.0f * pLine->m_EndColor[0]);
        pVerts[1].rgb.g = (uint8)RoundFloatToInt(255.0f * pLine->m_EndColor[1]);
        pVerts[1].rgb.b = (uint8)RoundFloatToInt(255.0f * pLine->m_EndColor[2]);
        pVerts[1].rgb.a = (uint8)RoundFloatToInt(alpha * pLine->m_EndColor[3]);
        if(!ours_ClipLineSegment(pVerts, 0x3f))
        {
            pLine = pLine->m_pNext;
            continue;
        }
        ProjectVertexToScreen(&pVerts[0], &g_ViewParams);
        ProjectVertexToScreen(&pVerts[1], &g_ViewParams);
        g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST, (DWORD)0x1c4, pVerts, 2, 0x1c);
        pLine = pLine->m_pNext;
    }
}

// OURS semantic recovery of B2.1 0x24830. The target drains the intrusive
// queue from its next link, unbinds the current normal stage, disables fog while line
// draws execute, releases every ObjectLink, then reties the sentinel.
void d3d_DrawLineSystems()
{
    DLink *pLink;
    if(g_LineSystemList.m_pNext==&g_LineSystemList) return;
    if(g_pBoundTextures[g_NormalTextureStage])
    {
        g_pD3DDevice->SetTexture(0,0);
        g_pBoundTextures[g_NormalTextureStage]=0;
    }
    if(g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c,0);

    pLink=g_LineSystemList.m_pNext;
    while(pLink!=&g_LineSystemList)
    {
        DLink *pNext=pLink->m_pNext;
        OursLineObjectLink *pEntry=(OursLineObjectLink *)pLink->m_pData;
        ours_DrawLineSystem_24930(pEntry->m_pObject);
        sb_Free(&g_ObjectBank,pEntry);
        pLink=pNext;
    }
    dl_TieOff(&g_LineSystemList);
    if(g_CV_FogEnable)
        g_pD3DDevice->SetRenderState((D3DRENDERSTATETYPE)0x1c,1);
}
