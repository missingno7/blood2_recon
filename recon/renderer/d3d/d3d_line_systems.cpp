// OURS, BINARY_DECOMPILED proposal for B2.1 line-system drawing:
// d3d_DrawLineSystems (0x24830) and per-system body (0x24930, 5,955 bytes).
// Queue/line record views below are partial and offset-measured; no original
// source filename or field names are claimed.
#include "r_slots.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#ifdef D3D_SDK242
#include "d3d_clipper.h"
#else
#include "d3d_line_clipper.h"
#endif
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
struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_View;              // +0x11c
    uint8 m_Unknown15c[0xc0];
    float m_fProjXScale, m_fProjXOffset, m_fProjYScale, m_fProjYOffset, m_fProjZScale, m_fProjZOffset; // +0x21c
};
typedef char OursLineViewMatrixOffset[(offsetof(ViewParams,m_View)==0x11c)?1:-1];
typedef char OursLineViewProjectionOffset[(offsetof(ViewParams,m_fProjXScale)==0x21c)?1:-1];

struct RTexture;
DLink g_LineSystemList;           // B2 RVA 0x536c0
extern StructBank g_ObjectBank;          // B2 RVA 0x52ad8
extern ViewParams g_ViewParams;
extern float g_NearZ, g_FarZ;            // B2 RVAs 0x525e4/0x525ec
extern int g_CV_FogEnable;               // B2 RVA 0x52bd8
extern int g_NormalTextureStage;         // B2 RVA 0x5307c
extern RTexture *g_pBoundTextures[2];    // B2 RVA 0x53560
extern IDirect3DDevice3 *g_pD3DDevice;   // B2 RVA 0x53238
#ifdef D3D_SDK242
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
#else
// B2: the transform setup and the screen projection are visible inline (lt1_object_transform.h, lt1_project_vertex.h).
// The body calls d3d_SetupTransformation out of line (the kept copy 0xad10) and expands both projections; the unit's
// .data1 0x10058da0.. holds the discarded copies' packets in definition order: quat_ConvertToMatrix (quat_lt1.h,
// refused in the SetupTransformation copy), d3d_SetupTransformation, ProjectVertexToScreen, then the body's.
#include "lt1_object_transform.h"
#include "lt1_project_vertex.h"
#endif

#ifdef D3D_SDK242
static void ours_BuildLineObjectMatrix(OursLineSystemObject *pObject, DMatrix *pMatrix)
{
    float *q=pObject->m_Rotation;
    unsigned i;

    // The native matrix constructor clamps the stored quaternion in place.
    for(i=0;i<4;++i)
        if(!(q[i]>=-100000.0f && q[i]<=100000.0f))
            q[i]=(i==3)?1.0f:0.0f;
    quat_ConvertToMatrix(q,pMatrix->m);
    for(i=0;i<3;++i)
    {
        pMatrix->m[0][i]*=((float *)&pObject->m_Scale)[i];
        pMatrix->m[1][i]*=((float *)&pObject->m_Scale)[i];
        pMatrix->m[2][i]*=((float *)&pObject->m_Scale)[i];
    }
    pMatrix->m[0][3]=pObject->m_Position.x;
    pMatrix->m[1][3]=pObject->m_Position.y;
    pMatrix->m[2][3]=pObject->m_Position.z;
    pMatrix->m[3][0]=0.0f;
    pMatrix->m[3][1]=0.0f;
    pMatrix->m[3][3]=1.0f;
}
#endif

#ifdef D3D_SDK242
// SDK 24.2a: the earlier plane-loop clipper (the SDK clipper header only declares the clippers).
enum OursLinePlane { LINE_NEAR, LINE_LEFT, LINE_TOP, LINE_RIGHT, LINE_BOTTOM, LINE_FAR };
static int ours_LinePointInside(const DVector &p, OursLinePlane plane)
{
    // Preserve native negated comparisons, including their unordered behavior.
    switch(plane)
    {
    case LINE_NEAR:   return !(p.z<g_NearZ);
    case LINE_LEFT:   return !(-p.z>=p.x);
    case LINE_TOP:    return !(p.y>=p.z);
    case LINE_RIGHT:  return !(p.x>=p.z);
    case LINE_BOTTOM: return !(-p.z>=p.y);
    default:          return !(p.z>g_FarZ);
    }
}
static float ours_LineIntersectionT(const DVector &a, const DVector &b, OursLinePlane plane)
{
    switch(plane)
    {
    case LINE_NEAR:   return (g_NearZ-a.z)/(b.z-a.z);
    case LINE_LEFT:   return -(a.x+a.z)/((b.x+b.z)-(a.x+a.z));
    case LINE_TOP:    return (a.z-a.y)/((b.y-b.z)-(a.y-a.z));
    case LINE_RIGHT:  return (a.z-a.x)/((b.x-b.z)-(a.x-a.z));
    case LINE_BOTTOM: return -(a.y+a.z)/((b.y+b.z)-(a.y+a.z));
    default:          return (g_FarZ-a.z)/(b.z-a.z);
    }
}
static int ours_ClipLineSegment(TLVertex vertices[2])
{
    static const OursLinePlane order[6] =
        { LINE_NEAR, LINE_LEFT, LINE_TOP, LINE_RIGHT, LINE_BOTTOM, LINE_FAR };
    unsigned plane;
    for(plane=0;plane<6;++plane)
    {
        int in0=ours_LinePointInside(vertices[0].m_Vec,order[plane]);
        int in1=ours_LinePointInside(vertices[1].m_Vec,order[plane]);
        float t;
        TLVertex *outside;
        DVector a,b;
        if(!in0 && !in1) return 0;
        if(in0==in1) continue;
        t=ours_LineIntersectionT(vertices[0].m_Vec,vertices[1].m_Vec,order[plane]);
        outside=in0?&vertices[1]:&vertices[0];
        a=vertices[0].m_Vec; b=vertices[1].m_Vec;
        outside->m_Vec.x=a.x+t*(b.x-a.x);
        outside->m_Vec.y=a.y+t*(b.y-a.y);
        outside->m_Vec.z=a.z+t*(b.z-a.z);
        // The native clip branches overwrite the active plane coordinate
        // after interpolating the other components (near/far: z; sides: x/y).
        switch(order[plane])
        {
        case LINE_NEAR:   outside->m_Vec.z=g_NearZ; break;
        case LINE_LEFT:   outside->m_Vec.x=-outside->m_Vec.z; break;
        case LINE_TOP:    outside->m_Vec.y=outside->m_Vec.z; break;
        case LINE_RIGHT:  outside->m_Vec.x=outside->m_Vec.z; break;
        case LINE_BOTTOM: outside->m_Vec.y=-outside->m_Vec.z; break;
        default:          outside->m_Vec.z=g_FarZ; break;
        }
        TLVertex::ClipExtra(&vertices[0],&vertices[1],outside,t);
    }
    return 1;
}

#else
// The segment clip is the shared inline line clipper ours_ClipLineSegment (d3d_clipper.h) with the full plane
// mask: native expands it here (ClipExtra 0x246a0 is this unit's copy, called where the inline budget is spent).
#endif

#ifdef D3D_SDK242
static void ours_DrawLineSystem_24930(OursLineSystemObject *pObject)
{
    DMatrix objectToWorld, objectToCamera;
    OursLineSegment *pLine=pObject->m_pLines;
    OursLineSegment *pSentinel=(OursLineSegment *)((uint8 *)pObject+0x130);
    if(pLine==pSentinel) return;

    ours_BuildLineObjectMatrix(pObject,&objectToWorld);
    MatMul(&objectToCamera,&g_ViewParams.m_View,&objectToWorld);
    while(pLine!=pSentinel)
    {
        TLVertex v[2]; // Native scratch leaves specular/UV fields untouched.
        v[0].rhw=MatVMul_H(&v[0].m_Vec,&objectToCamera,&pLine->m_Start);
        v[1].rhw=MatVMul_H(&v[1].m_Vec,&objectToCamera,&pLine->m_End);
        v[0].rgb.r=(uint8)RoundFloatToInt(pLine->m_StartColor[0]*255.0f);
        v[0].rgb.g=(uint8)RoundFloatToInt(pLine->m_StartColor[1]*255.0f);
        v[0].rgb.b=(uint8)RoundFloatToInt(pLine->m_StartColor[2]*255.0f);
        v[0].rgb.a=(uint8)RoundFloatToInt(pLine->m_StartColor[3]*pObject->m_Alpha);
        v[1].rgb.r=(uint8)RoundFloatToInt(pLine->m_EndColor[0]*255.0f);
        v[1].rgb.g=(uint8)RoundFloatToInt(pLine->m_EndColor[1]*255.0f);
        v[1].rgb.b=(uint8)RoundFloatToInt(pLine->m_EndColor[2]*255.0f);
        v[1].rgb.a=(uint8)RoundFloatToInt(pLine->m_EndColor[3]*pObject->m_Alpha);
        if(ours_ClipLineSegment(v))
        {
            ProjectVertexToScreen(&v[0],&g_ViewParams);
            ProjectVertexToScreen(&v[1],&g_ViewParams);
            g_pD3DDevice->DrawPrimitive(D3DPT_LINELIST,(DWORD)0x1c4,v,2,0x1c);
        }
        pLine=pLine->m_pNext;
    }
}
#else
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
    MatMul(&objectToCamera, &g_ViewParams.m_View, &objectToWorld);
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
#endif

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
