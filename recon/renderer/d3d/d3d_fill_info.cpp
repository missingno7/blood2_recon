// OURS: binary-guided source proposal for d3d.ren 2.1 r_CalcFillInfo (RVA 0x16a40).
// The identity of the original private helper names is unknown. The target measures
// projected fan area, accumulates it for the fill-info overlay, then queues the poly.
// Merged 2026-10-08: r_QueueFlatPoly (formerly d3d_world_flat_queue.cpp, "OURS: binary-guided ordinary flat
// polygon queue, B2 [169e0,16a3f); native allocation is unchecked") belongs to this unit: r_CalcFillInfo calls
// its -Qip register entry (0x17d65 -> 0x169e4), and it compiles exact only here.
#include "r_common.h"
#include "3d_ops.h"
#include "matrix_ops.h"
#define ASSERT(exp)
#include "struct_bank.h"

struct SurfaceFillInfoView
{
    uint8 m_Unknown00[0x50];
    uint32 m_UnknownFlags50;
};

struct SPolyVertex
{
    DVector *m_pPosition;
    uint32 m_Unknown04[5];
};

struct WorldPoly
{
    uint32 m_Unknown00[4];
    SurfaceFillInfoView *m_pSurface;           // +0x10
    uint32 m_Unknown14[11];
    WORD m_nVertices;                          // +0x40
    WORD m_nExtraVertices;                     // +0x42
    SPolyVertex m_Vertices[1];                  // +0x44
};

struct ViewParams
{
    uint8 m_Unknown000[0x11c];
    DMatrix m_ViewMatrix;                      // +0x11c
    uint8 m_Unknown15c[0x80];
    DMatrix m_FullTransform;                   // +0x1dc
    float m_Projection[6];                     // +0x21c
};

extern ViewParams g_ViewParams;
extern uint32 g_ClipMask;                      // d3d.ren 2.1 0x52554
extern TLVertex *g_pClipVerts;                 // d3d.ren 2.1 0x52558
extern float g_TriAreaDrawn;                   // d3d.ren 2.1 0x529e4
extern float g_NearZ, g_FarZ;
extern int g_nClipTests;
extern void r_TransformFlatClipVertex(TLVertex *, ViewParams *);
extern void ProjectVertexToScreen(TLVertex *, ViewParams *);
// B2 r_QueueFlatPoly [169e0,16a3f) precedes r_CalcFillInfo in this unit: r_CalcFillInfo calls it
// through its -Qip register entry (0x17d65 -> 0x169e4).
struct PolyQ
{
 WorldPoly *m_pPoly;
 uint32 m_VertexOffset,m_VertexCount,m_Rebuild,m_ClipMask;
 PolyQ *m_pNext;
};
extern StructBank g_ObjectQueueBank;
extern PolyQ *g_FlatQHead;
extern uint32 g_ClipMask;
void r_QueueFlatPoly(WorldPoly *poly)
{
 PolyQ *entry=(PolyQ *)sb_Allocate(&g_ObjectQueueBank);
 entry->m_pPoly=poly;
 entry->m_pNext=g_FlatQHead;
 entry->m_ClipMask=g_ClipMask;
 g_FlatQHead=entry;
}


#ifndef D3D_SDK242
// The world-poly transform/clip/project helper of the dual-pass unit (d3d_world_lightmap_dualpass.cpp), inlined here.
inline int d3d_ClipPolygon(uint32 flags, TLVertex **ppVerts, int *pnVerts);
inline int TransformClipProject(TLVertex **ppVertices, int *pnVertices, ViewParams *pParams, int unused)
{
    TLVertex *pVert;
    int i;

    if(!g_ClipMask)
    {
        pVert = *ppVertices;
        for(i=*pnVertices; i; --i)
        {
            pVert->rhw = MatVMul_InPlace_H(&pParams->m_FullTransform, &pVert->m_Vec);
            ++pVert;
        }
        return 1;
    }

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        r_TransformFlatClipVertex(pVert, pParams);
        ++pVert;
    }

    if(!d3d_ClipPolygon(g_ClipMask, ppVertices, pnVertices))
        return 0;

    pVert = *ppVertices;
    for(i=*pnVertices; i; --i)
    {
        ProjectVertexToScreen(pVert, pParams);
        ++pVert;
    }
    return 1;
}

#include "d3d_clipper.h"

// OURS name: twice the signed screen area of a fan triangle (B2 0x17d8c, a global function: its in-unit caller uses
// the -Qip register entry, 0x17d80 is the stack-to-register stub).
float ours_FillInfoTriangleArea2(TLVertex *pA, TLVertex *pB, TLVertex *pC)
{
    return pA->m_Vec.x*pB->m_Vec.y - pB->m_Vec.x*pA->m_Vec.y +
           pA->m_Vec.y*pC->m_Vec.x - pA->m_Vec.x*pC->m_Vec.y +
           pC->m_Vec.y*pB->m_Vec.x - pC->m_Vec.x*pB->m_Vec.y;
}

void r_CalcFillInfo(WorldPoly *pPoly)
{
    TLVertex localVertices[30];               // target passes 30 to its local array helper.
    int nVertices = pPoly->m_nVertices;
    TLVertex *pVertices = localVertices, *pOut;
    SPolyVertex *pSource;
    WORD n, i;
    float doubledArea;

    pSource = pPoly->m_Vertices;
    pOut = localVertices;
    // WORD counters (B2 masks them to 16 bits); the doubled area accumulates in a float local (spilled as qword).
    for(n = (WORD)nVertices; n > 0; --n)
    {
        VEC_COPY(pOut->m_Vec, *pSource->m_pPosition);
        ++pSource;
        ++pOut;
    }

    if(TransformClipProject(&pVertices, &nVertices, &g_ViewParams, 0))
    {
        doubledArea = 0.0f;
        for(i = 0; i < nVertices-2; ++i)
            doubledArea += ours_FillInfoTriangleArea2(pVertices, &pVertices[i+1], &pVertices[i+2]);
        // The doubling stays in line in B2 (an early skip; a plain if-block is laid out of line).
        if(!(pPoly->m_pSurface->m_UnknownFlags50 & 0x80))
            goto Halve;
        doubledArea += doubledArea;
Halve:
        g_TriAreaDrawn += doubledArea * 0.5f;

        r_QueueFlatPoly(pPoly);
    }
}
#else
// The target's call at 0x17d16 passes (fan origin, next, next+1) in EAX/EDX/ECX.
// It returns the signed doubled 2D area; winding is preserved.
static double ours_FillInfoTriangleArea2(TLVertex *pA, TLVertex *pB, TLVertex *pC)
{
    return (double)pA->m_Vec.x * (double)pB->m_Vec.y - (double)pB->m_Vec.x * (double)pA->m_Vec.y +
           (double)pA->m_Vec.y * (double)pC->m_Vec.x - (double)pA->m_Vec.x * (double)pC->m_Vec.y +
           (double)pC->m_Vec.y * (double)pB->m_Vec.x - (double)pC->m_Vec.x * (double)pB->m_Vec.y;
}

extern int ClipNear(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipLeft(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipTop(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipRight(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipBottom(TLVertex *, TLVertex *&, int &, TLVertex *&);
extern int ClipFar(TLVertex *, TLVertex *&, int &, TLVertex *&);

void r_CalcFillInfo(WorldPoly *pPoly)
{
    TLVertex localVertices[30];               // target passes 30 to its local array helper.
    TLVertex *pVertices = localVertices;
    TLVertex *pClipOut = g_pClipVerts;
    TLVertex *unusedNear, *unusedLeft, *unusedTop, *unusedRight, *unusedBottom, *unusedFar;
    int nVertices = (int)pPoly->m_nVertices;
    int i;

    for(i=0; i<nVertices; ++i)
        localVertices[i].m_Vec = *pPoly->m_Vertices[i].m_pPosition;

    if(g_ClipMask)
    {
        for(i=0; i<nVertices; ++i)
        {
#ifdef D3D_SDK242
            MatVMul_InPlace(&g_ViewParams.m_ViewMatrix, &pVertices[i].m_Vec);
#else
            r_TransformFlatClipVertex(&pVertices[i], &g_ViewParams);
#endif
        }

        if((g_ClipMask & 1) && !ClipNear((TLVertex *)&unusedNear,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 4) && !ClipLeft((TLVertex *)&unusedLeft,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 8) && !ClipTop((TLVertex *)&unusedTop,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 0x10) && !ClipRight((TLVertex *)&unusedRight,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 0x20) && !ClipBottom((TLVertex *)&unusedBottom,pVertices,nVertices,pClipOut)) return;
        if((g_ClipMask & 2) && !ClipFar((TLVertex *)&unusedFar,pVertices,nVertices,pClipOut)) return;

        for(i=0; i<nVertices; ++i)
            ProjectVertexToScreen(pVertices+i, &g_ViewParams);
    }
    else
    {
        for(i=0; i<nVertices; ++i)
            pVertices[i].rhw = MatVMul_InPlace_H(&g_ViewParams.m_FullTransform, &pVertices[i].m_Vec);
    }

    {
        double doubledArea = 0.0;
        for(i=0; i<nVertices-2; ++i)
            doubledArea += ours_FillInfoTriangleArea2(pVertices,pVertices+i+1,pVertices+i+2);
        if(pPoly->m_pSurface->m_UnknownFlags50 & 0x80)
            doubledArea += doubledArea;
        g_TriAreaDrawn = (float)((double)g_TriAreaDrawn + doubledArea * (double)0.5f);
    }

    r_QueueFlatPoly(pPoly);
}
#endif
