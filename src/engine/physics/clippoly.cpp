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
// The other half of SetupBox / ClipBoxIntoTree2 (collision.cpp): does a world poly touch the moving box?
#include "bdefs.h"
#include "counter.h"
#include "de_world_lt1.h"

#include "collision_sphere_lt1.h"
#define SURF_SOLID (1<<0)    // (J) Jupiter de_world.h
extern DPlane g_MovePlanes[6];
extern DDWORD g_nClipPolyIntoBoxCalls;
extern DDWORD g_ClipPolyTicks;
// +1 for the box planes facing +x/+y/+z, -1 for the ones facing -x/-y/-z (see g_MovePlanes).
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

    if (!(pPoly->m_pSurface->m_Flags & SURF_SOLID))
        return FALSE;

    // Quick reject: the poly's sphere against the sphere around the whole movement.
    fRadius = g_WholeSphere.m_Radius + pPoly->m_Radius;
    if (VEC_DISTSQR(g_WholeSphere.m_Center, pPoly->m_Center) > (float)(fRadius * fRadius))
        return FALSE;

    pOutStart = pOut = outVerts;
    pIn = inVerts;
    nIn = pPoly->m_nVertices;
    nNewVerts = 0;
    for (i=0; i < pPoly->m_nVertices; i++)
        inVerts[i] = pPoly->m_Vertices[i].m_pPoint;

    // Clip the poly against the six box planes in turn (Sutherland-Hodgman); the output of one
    // plane is the input of the next.  Nothing left means the poly is outside the box.
    for (iPlane=0; iPlane < 6; iPlane++)
    {
        pPlane = &g_MovePlanes[iPlane];
        sign = g_ClipSigns[iPlane];
        axis = iPlane >> 1;
        iPrev = nIn - 1;
        prevDist = sign * (*pIn[iPrev])[axis] - pPlane->m_Dist;
        bPrevInside = prevDist > 0.001f;

        for (j=0; j < nIn; j++)
        {
            curDist = sign * (*pIn[j])[axis] - pPlane->m_Dist;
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
