// Private recovery candidate for the native LT1 world BSP line walkers.
// Original translation-unit attribution is unresolved; see intersect-line-evidence.md.

#include "bdefs.h"
#include <math.h>
#include "de_world_lt1.h"

#define INTERSECT_EPSILON 0.01f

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

static BOOL InsideConvex(WorldPoly *pPoly, DVector *pPoint)
{
    DPlane edgePlane;
    DVector vTemp;
    DVector *pNormal;
    SPolyVertex *pCur;
    SPolyVertex *pPrev;
    SPolyVertex *pEnd;
    DVector *pCurrVec;
    float inverseLength;
    float edgeDot;

    if (!(pPoly->m_pSurface->m_Flags & 1))
        return FALSE;

    pNormal = &pPoly->m_pSurface->m_pPlane->m_Normal;
    pCur = pPoly->m_Vertices;
    pEnd = pCur + pPoly->m_nVertices;
    pPrev = pEnd - 1;

    for (; pCur != pEnd; pPrev = pCur, ++pCur)
    {
        pCurrVec = pCur->m_pPoint;
        vTemp.x = pPrev->m_pPoint->x - pCurrVec->x;
        vTemp.y = pPrev->m_pPoint->y - pCurrVec->y;
        vTemp.z = pPrev->m_pPoint->z - pCurrVec->z;

        edgePlane.m_Normal.x = pNormal->y * vTemp.z - pNormal->z * vTemp.y;
        edgePlane.m_Normal.y = pNormal->z * vTemp.x - pNormal->x * vTemp.z;
        edgePlane.m_Normal.z = pNormal->x * vTemp.y - pNormal->y * vTemp.x;
        inverseLength = 1.0f / (float)sqrt(
            edgePlane.m_Normal.x * edgePlane.m_Normal.x +
            edgePlane.m_Normal.y * edgePlane.m_Normal.y +
            edgePlane.m_Normal.z * edgePlane.m_Normal.z);
        edgePlane.m_Normal.x *= inverseLength;
        edgePlane.m_Normal.y *= inverseLength;
        edgePlane.m_Normal.z *= inverseLength;
        edgePlane.m_Dist = edgePlane.m_Normal.x * pCurrVec->x +
            edgePlane.m_Normal.y * pCurrVec->y +
            edgePlane.m_Normal.z * pCurrVec->z;

        edgeDot = edgePlane.m_Normal.x * pPoint->x +
            edgePlane.m_Normal.y * pPoint->y +
            edgePlane.m_Normal.z * pPoint->z - edgePlane.m_Dist;
        if (edgeDot < -INTERSECT_EPSILON)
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
    DPlane *pPlane;
    DVector point1;
    DVector point2;
    DVector iPoint;
    float dot1;
    float dot2;
    float intersectionT;
    float planeDistance;
    int side;

    point1 = *pPoint1;
    point2 = *pPoint2;
    pState = states;
    pNodeAtLastSplit = NULL;

    for (;;)
    {
        if (pRoot->m_Flags & 1)
        {
            if (pState == states)
                return NULL;

            --pState;
            pRoot = pState->m_pOtherSide;
            pNodeAtLastSplit = pState->m_pSplitNode;
            point1 = pState->m_Point1;
            point2 = pState->m_Point2;
            continue;
        }

        if (pRoot->m_Flags & 2)
        {
            if (pNodeAtLastSplit == NULL)
                return NULL;

            *pIPos = point1;
            pPlane = pNodeAtLastSplit->m_pPlane;
            planeDistance = pPlane->m_Normal.x * pIPos->x +
                pPlane->m_Normal.y * pIPos->y +
                pPlane->m_Normal.z * pIPos->z - pPlane->m_Dist;
            *pIPlane = *pPlane;
            if (!(planeDistance > 0.0f))
            {
                pIPlane->m_Normal.x = -pIPlane->m_Normal.x;
                pIPlane->m_Normal.y = -pIPlane->m_Normal.y;
                pIPlane->m_Normal.z = -pIPlane->m_Normal.z;
                pIPlane->m_Dist = -pIPlane->m_Dist;
            }
            return pNodeAtLastSplit;
        }

        if (callback)
            callback(pRoot);

        pPlane = pRoot->m_pPlane;
        dot1 = pPlane->m_Normal.x * point1.x +
            pPlane->m_Normal.y * point1.y +
            pPlane->m_Normal.z * point1.z - pPlane->m_Dist;
        dot2 = pPlane->m_Normal.x * point2.x +
            pPlane->m_Normal.y * point2.y +
            pPlane->m_Normal.z * point2.z - pPlane->m_Dist;

        if (dot1 > INTERSECT_EPSILON && dot2 > INTERSECT_EPSILON)
        {
            pRoot = pRoot->m_Sides[1];
        }
        else if (dot1 < -INTERSECT_EPSILON && dot2 < -INTERSECT_EPSILON)
        {
            pRoot = pRoot->m_Sides[0];
        }
        else
        {
            side = (int)(dot1 > 0.0f);
            intersectionT = -dot1 / (dot2 - dot1);
            iPoint.x = point1.x + (point2.x - point1.x) * intersectionT;
            iPoint.y = point1.y + (point2.y - point1.y) * intersectionT;
            iPoint.z = point1.z + (point2.z - point1.z) * intersectionT;

            pState->m_pOtherSide = pRoot->m_Sides[!side];
            pState->m_pSplitNode = pRoot;
            pState->m_Point1 = iPoint;
            pState->m_Point2 = point2;
            ++pState;

            pRoot = pRoot->m_Sides[side];
            point2 = iPoint;
        }
    }
}

BOOL IntersectLineNode(Node *pRoot, IntersectRequest *pRequest)
{
    DVector *pPoint1;
    DVector *pPoint2;
    DVector iPoint;
    float dot1;
    float dot2;
    float intersectionT;
    int side;

    pPoint1 = pRequest->m_pPoints[0];
    pPoint2 = pRequest->m_pPoints[1];

    while ((pRoot->m_Flags & 3) == 0)
    {
        if (pRequest->m_Callback)
            pRequest->m_Callback(pRoot);

        dot1 = pRoot->m_pPlane->m_Normal.x * pPoint1->x +
            pRoot->m_pPlane->m_Normal.y * pPoint1->y +
            pRoot->m_pPlane->m_Normal.z * pPoint1->z - pRoot->m_pPlane->m_Dist;
        dot2 = pRoot->m_pPlane->m_Normal.x * pPoint2->x +
            pRoot->m_pPlane->m_Normal.y * pPoint2->y +
            pRoot->m_pPlane->m_Normal.z * pPoint2->z - pRoot->m_pPlane->m_Dist;

        if (dot1 > INTERSECT_EPSILON && dot2 > INTERSECT_EPSILON)
        {
            pRoot = pRoot->m_Sides[1];
        }
        else if (dot1 < -INTERSECT_EPSILON && dot2 < -INTERSECT_EPSILON)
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
                iPoint.x = pPoint1->x + (pPoint2->x - pPoint1->x) * intersectionT;
                iPoint.y = pPoint1->y + (pPoint2->y - pPoint1->y) * intersectionT;
                iPoint.z = pPoint1->z + (pPoint2->z - pPoint1->z) * intersectionT;

                if (InsideConvex(pRoot->m_pPoly, &iPoint))
                {
                    pRequest->m_pNodeHit = pRoot;
                    *pRequest->m_pIPos = iPoint;
                    return TRUE;
                }
            }

            pRoot = pRoot->m_Sides[!side];
        }
    }

    return FALSE;
}
