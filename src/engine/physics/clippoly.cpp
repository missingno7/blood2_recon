// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: clippoly.cpp (Shogo sibling symbols and retail link-order/collision callers).
// Seed: AVP2/Jupiter polygon clipping compared structurally; licence unclear; matching seed lines stored only as copy ranges.
// Names: ClipPolyIntoBox(WorldPoly*) from Shogo; local names and PhysicsSphere view are OURS.
// LT1 WorldPoly vertex array +0x44 and three stack-buffer sizes from read-only retail disassembly.
// OURS: Shogo 2.2 debug Server 0x6cff initializes both output pointers
// and the input pointer before loading the vertex count. At 0x7037 the
// previous index is updated before distance and the inside flag.
// The float conversion on the squared radius is inferred from the retail
// schedule, Mac 0x56ad8 and the LT1 container traversals.
#include "bdefs.h"
#include "counter.h"
#include "de_world_lt1.h"

#include "collision_sphere_lt1.h"
extern DPlane g_MovePlanes[6];
extern DDWORD g_nClipPolyIntoBoxCalls;
extern DDWORD g_ClipPolyTicks;
static float g_ClipSigns[6] = { 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f };

BOOL ClipPolyIntoBox(WorldPoly *pPoly)
{
    DVector newVerts[200];
    DVector *outVerts[200];
    DVector *inVerts[40];
    DVector **pIn, **pOut, **pOutStart;
    float fRadius, sign, t, prevDist, curDist;
    int nIn, iPlane, nNewVerts, axis, i, j, iPrev;
    DPlane *pPlane;
    BOOL bPrevInside, bCurInside;

    g_nClipPolyIntoBoxCalls++;
    CountAdder count(&g_ClipPolyTicks);

    if (!(((Surface*)pPoly->m_pSurface)->m_Flags & 1))
        return FALSE;

    fRadius = g_WholeSphere.m_Radius + pPoly->m_Radius;
    if (VEC_DISTSQR(g_WholeSphere.m_Center, pPoly->m_Center) > (float)(fRadius * fRadius))
        return FALSE;

    pOutStart = pOut = outVerts;
    pIn = inVerts;
    nIn = pPoly->m_nVertices;
    nNewVerts = 0;
    for (i=0; i < pPoly->m_nVertices; i++)
        inVerts[i] = pPoly->m_Vertices[i].m_pPoint;

    for (iPlane=0; iPlane < 6; iPlane++)
    {
        pPlane = &g_MovePlanes[iPlane];
        sign = g_ClipSigns[iPlane];
        axis = iPlane >> 1;
        iPrev = nIn - 1;
        prevDist = sign * (&pIn[iPrev]->x)[axis] - pPlane->m_Dist;
        bPrevInside = prevDist > 0.001f;

        for (j=0; j < nIn; j++)
        {
            curDist = sign * (&pIn[j]->x)[axis] - pPlane->m_Dist;
            bCurInside = curDist > 0.001f;

            if (bPrevInside)
                *pOut++ = pIn[iPrev];

            if (bPrevInside != bCurInside)
            {
                t = prevDist / (prevDist - curDist);
                VEC_LERP(newVerts[nNewVerts], *pIn[iPrev], *pIn[j], t);
                *pOut++ = &newVerts[nNewVerts];
                nNewVerts++;
            }
            iPrev = j;
            prevDist = curDist;
            bPrevInside = bCurInside;
        }

        pIn = pOutStart;
        nIn = pOut - pOutStart;
        pOutStart = pOut;
        if (!nIn)
            return FALSE;
    }
    return TRUE;
}
