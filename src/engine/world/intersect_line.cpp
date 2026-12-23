// BSP segment walks and convex polygon intersection. Original file name unknown.
// Based on AVP2-Reconstructed src/world/intersect_line.cpp and the related Katana source.
// Shogo Linux names the walkers and InsideConvex. Shogo Mac names RayStack (0x556f4).
// OURS: member and local names. Reconstructed source, not original Monolith source.
// Keep the released VEC_CROSS argument order, which is reversed from the mathematical convention.

// The walker needs the BSP layer and its object links.
#include "bdefs.h"
// Both renderers compile this file too. They do not need these three headers.
#if !defined(RENDERER_D3D) && !defined(RENDERER_SOFT)
#include "dsys.h"
#include "StdLith.h"
#include "de_memory.h"
#endif
#include <math.h>
#include "de_bsp_lt1.h"
#include "dobject_lt1.h"

#include "intersect_line_lt1.h"

// RayStack precedes InsideConvex in Jupiter's intersect_line.cpp.
struct RayStack
{
    Node   *m_pOtherSide;
    Node   *m_pSplitNode;
    DVector m_Point1;
    DVector m_Point2;
};

static inline BOOL InsideConvex(WorldPoly *pPoly, DVector *pPoint)
{
    DPlane edgePlane;
    float edgeDot;
    DVector vTemp;
    DVector *pNormal;
    SPolyVertex_t *pPrev;
    SPolyVertex_t *pCur;
    SPolyVertex_t *pEnd;

    if (!(pPoly->m_pSurface->m_Flags & SURF_SOLID))
        return FALSE;

    pNormal = &pPoly->m_pSurface->m_pPlane->m_Normal;
    pEnd = pPoly->m_Vertices + pPoly->m_nVertices;
    pPrev = pEnd - 1;

    pCur = pPoly->m_Vertices;
    while (pCur != pEnd)
    {
        VEC_SUB(vTemp, *pPrev->m_pPoint, *pCur->m_pPoint);
        VEC_CROSS(edgePlane.m_Normal, *pNormal, vTemp);
        VEC_NORM(edgePlane.m_Normal);
        edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, *pCur->m_pPoint);
        edgeDot = DIST_TO_PLANE(*pPoint, edgePlane);
        if (edgeDot < 0.0f)
            return FALSE;

        pPrev = pCur;
        ++pCur;
    }

    return TRUE;
}

Node *IntersectLine(Node *pRoot, DVector *pPoint1, DVector *pPoint2,
    DVector *pIPos, DPlane *pIPlane, ILineCallback callback)
{
    Node *pNodeAtLastSplit;
    float dot1;
    float dot2;
    float intersectionT;
    int side;
    DVector point1;
    DVector point2;
    RayStack *pState;
    RayStack states[400];

    pNodeAtLastSplit = NULL;
    pState = states;
    VEC_COPY(point1, *pPoint1);
    VEC_COPY(point2, *pPoint2);

    while (1)
    {
        while (pRoot->m_Flags & NF_IN)
        {
            if (pState == states)
                return NULL;

            --pState;
            pNodeAtLastSplit = pState->m_pSplitNode;
            point1 = pState->m_Point1;
            point2 = pState->m_Point2;
            pRoot = pState->m_pOtherSide;
        }

        if (pRoot->m_Flags & NF_OUT)
        {
            if (pNodeAtLastSplit != NULL)
            {
                VEC_COPY(*pIPos, point1);
                if (DIST_TO_PLANE(*pPoint1, *pNodeAtLastSplit->m_pPlane) > 0.0f)
                {
                    pIPlane->m_Normal.x = pNodeAtLastSplit->m_pPlane->m_Normal.x;
                    pIPlane->m_Normal.y = pNodeAtLastSplit->m_pPlane->m_Normal.y;
                    pIPlane->m_Normal.z = pNodeAtLastSplit->m_pPlane->m_Normal.z;
                    pIPlane->m_Dist = pNodeAtLastSplit->m_pPlane->m_Dist;
                }
                else
                {
                    pIPlane->m_Normal.x = -pNodeAtLastSplit->m_pPlane->m_Normal.x;
                    pIPlane->m_Normal.y = -pNodeAtLastSplit->m_pPlane->m_Normal.y;
                    pIPlane->m_Normal.z = -pNodeAtLastSplit->m_pPlane->m_Normal.z;
                    pIPlane->m_Dist = -pNodeAtLastSplit->m_pPlane->m_Dist;
                }
            }
            return pNodeAtLastSplit;
        }

        if (callback)
            callback(pRoot);

        dot1 = DIST_TO_PLANE(point1, *pRoot->m_pPlane);
        dot2 = DIST_TO_PLANE(point2, *pRoot->m_pPlane);

        if (dot1 > -0.1f && dot2 > -0.1f)
        {
            pRoot = pRoot->m_Sides[1];
        }
        else if (dot1 < 0.1f && dot2 < 0.1f)
        {
            pRoot = pRoot->m_Sides[0];
        }
        else
        {
            side = (int)(dot1 > 0.0f);
            intersectionT = -dot1 / (dot2 - dot1);
            VEC_LERP(pState->m_Point1, point1, point2, intersectionT);
            pState->m_pOtherSide = pRoot->m_Sides[!side];
            VEC_COPY(pState->m_Point2, point2);
            pState->m_pSplitNode = pRoot;
            VEC_COPY(point2, pState->m_Point1);
            pRoot = pRoot->m_Sides[side];
            ++pState;
        }
    }
}

BOOL IntersectLineNode(Node *pRoot, IntersectRequest *pRequest)
{
    static DVector iPoint;
    float dot1;
    float dot2;
    static float t;
    int side;

    while (1)
    {
        if (pRoot->m_Flags & (NF_IN|NF_OUT))
            return FALSE;
        if (pRequest->m_Callback)
            pRequest->m_Callback(pRoot);

        dot1 = DIST_TO_PLANE(*pRequest->m_pPoints[0], *pRoot->m_pPlane);
        dot2 = DIST_TO_PLANE(*pRequest->m_pPoints[1], *pRoot->m_pPlane);

        if (dot1 > -0.1f && dot2 > -0.1f)
        {
            pRoot = pRoot->m_Sides[1];
        }
        else if (dot1 < 0.1f && dot2 < 0.1f)
        {
            pRoot = pRoot->m_Sides[0];
        }
        else
        {
            side = (int)(dot1 > 0.0f);
            if (IntersectLineNode(pRoot->m_Sides[side], pRequest))
                return TRUE;

            if (side == 1 && pRoot->m_pPoly)
            {
                t = -dot1 / (dot2 - dot1);
                VEC_LERP(iPoint, *pRequest->m_pPoints[0], *pRequest->m_pPoints[1], t);

                if (InsideConvex(pRoot->m_pPoly, &iPoint))
                {
                    pRequest->m_pNodeHit = pRoot;
                    VEC_COPY(*pRequest->m_pIPos, iPoint);
                    return TRUE;
                }
            }

            pRoot = pRoot->m_Sides[!side];
        }
    }
}
