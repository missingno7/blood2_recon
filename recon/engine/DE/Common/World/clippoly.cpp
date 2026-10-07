// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Original file: clippoly.cpp (Shogo sibling symbols and retail link-order/collision callers).
// Seed: AVP2/Jupiter polygon clipping compared structurally; licence unclear; matching seed lines stored only as copy ranges.
// Names: ClipPolyIntoBox(WorldPoly*) from Shogo; local names and PhysicsSphere view are OURS.
// LT1 WorldPoly vertex array +0x44 and three stack-buffer sizes from read-only retail disassembly.
// Verified: Server.dll 0x1a43 exact; Client.exe 0x11990 remains unproven in the full dual-module build.
#include "bdefs.h"
#include "counter.h"
#include "de_world_lt1.h"

struct PhysicsSphere
{
    float m_Radius;
    DVector m_Center;
};

extern PhysicsSphere g_WholeSphere;
extern DPlane g_MovePlanes[6];
extern DDWORD g_nClipPolyIntoBoxCalls;
extern DDWORD g_ClipPolyTicks;
static float g_ClipSigns[6] = { 1.0f, -1.0f, 1.0f, -1.0f, 1.0f, -1.0f };

BOOL ClipPolyIntoBox(WorldPoly *pPoly)
{
    DVector newVerts[200];
    DVector *outVerts[200];
    DVector *inVerts[40];
    DVector *pNew, **pIn, **pOut, **pOutStart;
    float fRadius, sign, t, prevDist, curDist;
    int nIn, iPlane, nNewVerts, axis, i, iPrev;
    float *pDist;
    BOOL bPrevInside, bCurInside;

    g_nClipPolyIntoBoxCalls++;
    CountAdder count(&g_ClipPolyTicks);

    if (!(((Surface*)pPoly->m_pSurface)->m_Flags & 1))
        return FALSE;

    fRadius = g_WholeSphere.m_Radius + pPoly->m_Radius;
    if (VEC_DISTSQR(g_WholeSphere.m_Center, pPoly->m_Center) > fRadius * fRadius)
        return FALSE;

	nIn = pPoly->m_nVertices;
	nNewVerts = 0;
    pOut = outVerts;
    pOutStart = pOut;
    pIn = inVerts;
	for (i=0; i < pPoly->m_nVertices; i++)
        pIn[i] = pPoly->m_Vertices[i].m_pPoint;

	for (iPlane=0; iPlane < 6; iPlane++)
	{
        pDist = &g_MovePlanes[iPlane].m_Dist;
		sign = g_ClipSigns[iPlane];
		axis = iPlane >> 1;
		iPrev = nIn - 1;
		prevDist = sign * (&pIn[iPrev]->x)[axis] - *pDist;
        bPrevInside = prevDist > 0.001f;

		for (i=0; i < nIn; i++)
		{
			curDist = sign * (&pIn[i]->x)[axis] - *pDist;
            bCurInside = curDist > 0.001f;

			if (bPrevInside)
				*pOut++ = pIn[iPrev];

			if (bPrevInside != bCurInside)
			{
                DVector *pCur = pIn[i];
				t = prevDist / (prevDist - curDist);
                pNew = &newVerts[nNewVerts];
				VEC_LERP(*pNew, *pIn[iPrev], *pCur, t);
				*pOut++ = pNew;
				nNewVerts++;
			}
			prevDist = curDist;
			bPrevInside = bCurInside;
			iPrev = i;
		}

		pIn = pOutStart;
		nIn = pOut - pOutStart;
		pOutStart = pOut;
		if (!nIn)
            return FALSE;
	}
    return TRUE;
		}
