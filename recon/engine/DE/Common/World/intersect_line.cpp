// Recovered ordinary source for the native LT1 world BSP line walkers.
// Original translation-unit attribution remains unresolved; proof is per image in the ledger.
// Ancestry: AVP2 / Katana intersect_line.cpp; names IntersectLine,
// IntersectLineNode and InsideConvex are corroborated by Shogo Linux symbols.
// OURS: IntersectLineState/member/local names and these evidence comments.
// Native B2 Client31440/31760 and Server1134d/1158e/11721 establish:
// overlap +/-0.1 classification, static recursive interpolation storage,
// original-start reread after hit stores, solid edges rejected below zero,
// and 400 x32 deferred entries with a nested OUT-leaf pop loop.
// Actual LT1 VEC_CROSS reverses mathematical argument order; preserve it.
// Private source evidence/falsifiers: converge-engine-line-1011 and continue-line-1011.

#include "bdefs.h"
#include <math.h>
#include "de_world_lt1.h"

typedef void (*ILineCallback)(Node *pNode);

struct IntersectRequest
{
    DVector       *m_pPoints[2];
    DVector       *m_pIPos;
    ILineCallback  m_Callback;
    Node          *m_pNodeHit;
};

struct IntersectLineState
{
    Node   *m_pOtherSide;
    Node   *m_pSplitNode;
    DVector m_Point1;
    DVector m_Point2;
};

inline BOOL InsideConvex(WorldPoly *pPoly, DVector *pPoint)
{
    DPlane edgePlane;
    DVector vTemp;
    DVector *pNormal;
    SPolyVertex *pCur;
    SPolyVertex *pPrev;
    SPolyVertex *pEnd;
    float edgeDot;

    if (!(pPoly->m_pSurface->m_Flags & 1))
        return FALSE;

    pNormal = &pPoly->m_pSurface->m_pPlane->m_Normal;
    pEnd = pPoly->m_Vertices + pPoly->m_nVertices;
    pPrev = pEnd - 1;

    for (pCur = pPoly->m_Vertices; pCur != pEnd; pPrev = pCur, ++pCur)
    {
        VEC_SUB(vTemp, *pPrev->m_pPoint, *pCur->m_pPoint);
        VEC_CROSS(edgePlane.m_Normal, *pNormal, vTemp);
        VEC_NORM(edgePlane.m_Normal);
        edgePlane.m_Dist = VEC_DOT(edgePlane.m_Normal, *pCur->m_pPoint);
        edgeDot = VEC_DOT(edgePlane.m_Normal, *pPoint) - edgePlane.m_Dist;
        if (edgeDot < 0.0f)
            return FALSE;
    }

    return TRUE;
}

Node *IntersectLine(Node *pRoot, DVector *pPoint1, DVector *pPoint2,
    DVector *pIPos, DPlane *pIPlane, ILineCallback callback)
{
    IntersectLineState states[400];
    IntersectLineState *pState;
    Node *pNodeAtLastSplit;
    DVector point1;
    DVector point2;
    float dot1;
    float dot2;
    float intersectionT;
    float planeDistance;
    int side;

    pNodeAtLastSplit = NULL;
    pState = states;
    VEC_COPY(point1, *pPoint1);
    VEC_COPY(point2, *pPoint2);

    while (1)
    {
        while (pRoot->m_Flags & 1)
        {
            if (pState == states)
                return NULL;

            --pState;
            pNodeAtLastSplit = pState->m_pSplitNode;
            point1 = pState->m_Point1;
            point2 = pState->m_Point2;
            pRoot = pState->m_pOtherSide;
        }

        if (pRoot->m_Flags & 2)
        {
            if (pNodeAtLastSplit != NULL)
            {
                VEC_COPY(*pIPos, point1);
                planeDistance = VEC_DOT(*pPoint1, pNodeAtLastSplit->m_pPlane->m_Normal) - pNodeAtLastSplit->m_pPlane->m_Dist;
                if (planeDistance > 0.0f)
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

        dot1 = VEC_DOT(pRoot->m_pPlane->m_Normal, point1) - pRoot->m_pPlane->m_Dist;
        dot2 = VEC_DOT(pRoot->m_pPlane->m_Normal, point2) - pRoot->m_pPlane->m_Dist;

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
            pState->m_pSplitNode = pRoot;
            pState->m_pOtherSide = pRoot->m_Sides[!side];
            pRoot = pRoot->m_Sides[side];
            VEC_COPY(pState->m_Point2, point2);
            VEC_LERP(pState->m_Point1, point1, point2, intersectionT);
            VEC_COPY(point2, pState->m_Point1);
            ++pState;
        }
    }
}

BOOL IntersectLineNode(Node *pRoot, IntersectRequest *pRequest)
{
    static DVector iPoint;
    float dot1;
    float dot2;
    static float intersectionT;
    int side;

    while (1)
    {
        if (pRoot->m_Flags & 3)
            return FALSE;
        if (pRequest->m_Callback)
            pRequest->m_Callback(pRoot);

        dot1 = pRoot->m_pPlane->m_Normal.x * pRequest->m_pPoints[0]->x +
            pRoot->m_pPlane->m_Normal.y * pRequest->m_pPoints[0]->y +
            pRoot->m_pPlane->m_Normal.z * pRequest->m_pPoints[0]->z - pRoot->m_pPlane->m_Dist;
        dot2 = pRoot->m_pPlane->m_Normal.x * pRequest->m_pPoints[1]->x +
            pRoot->m_pPlane->m_Normal.y * pRequest->m_pPoints[1]->y +
            pRoot->m_pPlane->m_Normal.z * pRequest->m_pPoints[1]->z - pRoot->m_pPlane->m_Dist;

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
                intersectionT = -dot1 / (dot2 - dot1);
                VEC_LERP(iPoint, *pRequest->m_pPoints[0], *pRequest->m_pPoints[1], intersectionT);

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
