// FullIntersectLine.cpp -- segment intersection against the world BSP, the objects in the BSP's fast
// nodes and the world models (ServerDE/ClientDE::IntersectSegment).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\Common\World\FullIntersectLine.cpp (Shogo 2.2 debug server.dll paths). Link
//   position: Server.dll ftserv.cpp < FullIntersectLine.cpp (0xb77f..0xcc06) < game_serialize.cpp
//   (0xcc07); Client.exe 0x240c0..0x2570f.
// Seed: AVP2-Reconstructed src/world/fullintersectline.cpp (LT2.2 Talon; Jupiter descendant) --
//   the optimization pragmas, the globals, the box / sphere tests and USE_THIS_OBJECT. Back-evolved
//   to LT1: no world tree -- the BSP walk (IntersectLine / IntersectLineNode, intersect_line.cpp)
//   calls back for every node it crosses and the objects of the node's FastNode are tested there;
//   world models are collected into a DLink list and tested after the walk; C-style DObject /
//   WorldModelInstance_t; pointer arguments; one profiling counter.
// Code generation: frame-pointer code in both images (Client.exe too) = the seed's
//   '#pragma optimize("", off) / optimize("as", on)'. The Client.exe copy is compiled with /O1 like
//   the server (manifest per-TU cflags): /O2's intrinsic sqrt (/Oi is not switched off by the pragma)
//   would replace the image's call to _sqrt in i_IntersectSegment; the TU's functions are not 16-byte
//   aligned in Client.exe either.
// Definition order: VC5 emits a static / inline function after the first function that references it,
//   in definition order, depth first -- the order below gives both images' function order
//   (i_IntersectSegment, Server, HandlePossible, BoundingBox, QuickSphere, Client, HPoly, Find,
//   TestWorldModels, MatVMul_H, FreeLinks); the Shogo Linux build lists the statics before
//   i_IntersectSegment too.
// Names: Shogo Linux server.dll symbols (i_IntersectSegment(IntersectQuery*, IntersectInfo_t*,
//   WorldBsp_t*, int), i_CheckNodeObjectsServer/Client(Node_t*), i_FindIntersectionsHPoly,
//   i_FindIntersections, i_HandlePossibleIntersection, i_TestWorldModels(), i_FreeLinks(DLink*),
//   i_BoundingBoxTest, i_QuickSphereTest, IntersectLine, IntersectLineNode, HasWorldModel, ToWorldModel
//   and the data symbols g_ILineCallback, g_pPostWorldModelTests, g_WorldIntersectionPos/DistSqr,
//   g_ObjectIntersection*, g_pObjectIntersection, g_bProcessNonSolid, g_pCurQuery, g_V, g_VTimesInvVV,
//   g_VPTimesInvVV, g_LineLen, g_FindIntersectionsFn, g_hWorldPoly, g_IntersectTicks); the rest from
//   the seed. OURS: IsServerObject, ILineCallback, IntersectRequest::m_Callback, the DObject view and
//   comments. Local names: the seed's where it has them (InvVV, VP, testMag); 'counter', 'pBsp' and
//   'worldHPoly' are ours -- VC5 (/Od) orders a function's locals in the frame by a hash of their
//   names, and these give i_IntersectSegment's frame (pBsp -4, counter -0xc, InvVV, VP, worldHPoly,
//   testMag -0x1c).

// For some reason we can't use certain optimizations in this module or
// else the raycasting is all screwed up.  This module also can't use
// precompiled headers or else these pragmas don't take effect.
#pragma optimize("", off)
#pragma optimize("as", on)

#include "bdefs.h"
#include <math.h>
#include "counter.h"
#include "de_world_lt1.h"
#include "object_bank.h"


// The DObject as the world code sees it (OURS: view; offsets [STRICT] from this TU's code, names as
// in servermgr_lt1.h).
class DObject
{
public:
    DBYTE       m_Unk_00[0x28];
    DDWORD      m_Flags;            // +0x28 FLAG_
    DBYTE       m_Unk_2C[0x38 - 0x2c];
    DVector     m_Pos;              // +0x38
    DBYTE       m_Unk_44[0x60 - 0x44];
    float       m_Radius;           // +0x60
    float       m_RadiusSquared;    // +0x64 (ours: name)
    DBYTE       m_Unk_68[0x6e - 0x68];
    char        m_ObjectType;       // +0x6e OT_
    DBYTE       m_Unk_6F[0xa0 - 0x6f];
    DVector     m_MinBox;           // +0xa0
    DVector     m_MaxBox;           // +0xac
    DBYTE       m_Unk_B8[0x124 - 0xb8];
    void        *sd;                // +0x124 server data (NULL: a client object)
};

inline DBOOL HasWorldModel(DObject *pObj)
{
    return pObj->m_ObjectType == OT_WORLDMODEL || pObj->m_ObjectType == OT_CONTAINER;
}

inline BOOL IsServerObject(DObject *pObj)
{
    return pObj->sd != NULL;
}

inline WorldModelInstance* ToWorldModel(DObject *pObj)
{
    return (WorldModelInstance*)pObj;
}


// intersect_line.cpp
typedef void (*ILineCallback)(Node *pNode);

struct IntersectRequest
{
// Input to the routine.
    DVector         *m_pPoints[2];
    DVector         *m_pIPos;   // Intersection position.
    ILineCallback   m_Callback;

// Output (if it returns TRUE).
    Node			*m_pNodeHit;
};

Node* IntersectLine(Node *pRoot, DVector *pPoint1, DVector *pPoint2,
    DVector *pIPos, DPlane *pIPlane, ILineCallback callback);
BOOL IntersectLineNode(Node *pRoot, IntersectRequest *pRequest);

extern ObjectBank<DLink> g_DLinkBank;


DDWORD g_IntersectTicks, g_nIntersectCalls;
float g_IntersectLineLen;


static void (*g_FindIntersectionsFn)(WorldBsp *pWorldBsp, Node **pNodeIntersectionPtr,
    DVector *pIntersectionPosPtr, float *pDistSqrPtr, HPOLY *hWorldPoly,
    DVector *pPoint1, DVector *pPoint2, int bWorldModel);

// Called for each node the line goes through.
static ILineCallback g_ILineCallback;


// The current query.
static IntersectQuery *g_pCurQuery;
static int g_bProcessNonSolid;


// The world intersection.
static Node *g_pWorldIntersection; // The node we intersected if we hit a BSP.
static DVector g_WorldIntersectionPos;
static float g_WorldIntersectionDistSqr;

// The current best object intersection (NULL if none).
static DObject *g_pObjectIntersection;
static float g_ObjectIntersectionBestDistSqr; // Distance to intersection point squared.
static DPlane g_ObjectIntersectionPlane;
static DVector g_ObjectIntersectionPos;
static HPOLY g_hWorldPoly;  // The WorldModel poly we're touching.

// World models to test after the world.
static DLink *g_pPostWorldModelTests;

static DVector g_V, g_VTimesInvVV;
static float g_VPTimesInvVV, g_LineLen;


// Get the intersection point and see if it's inside the other dimensions.
// LT1: one macro for the three axes -- the plane is always built on the x axis (the later
// generations split it into DO_PLANE_TEST_X/_Y/_Z).
#define DO_PLANE_TEST(planeCoord, coord0, coord1, coord2, normalDirection) \
    t = (planeCoord - pPoint1->coord0) / (pPoint2->coord0 - pPoint1->coord0);\
    testCoords[0] = pPoint1->coord1 + ((pPoint2->coord1 - pPoint1->coord1) * t);\
    if (testCoords[0] > pServerObj->m_MinBox.coord1 && testCoords[0] < pServerObj->m_MaxBox.coord1)\
    {\
        testCoords[1] = pPoint1->coord2 + ((pPoint2->coord2 - pPoint1->coord2) * t);\
        if (testCoords[1] > pServerObj->m_MinBox.coord2 && testCoords[1] < pServerObj->m_MaxBox.coord2)\
        {\
            pIntersectPt->coord0 = planeCoord;\
            pIntersectPt->coord1 = testCoords[0];\
            pIntersectPt->coord2 = testCoords[1];\
            pIntersectPlane->m_Normal.x = normalDirection;\
            pIntersectPlane->m_Normal.y = 0.0f;\
            pIntersectPlane->m_Normal.z = 0.0f;\
            pIntersectPlane->m_Dist = pServerObj->m_MinBox.x * normalDirection;\
            return TRUE;\
        }\
    }

// Just sets up the current 'closest object'.
#define USE_THIS_OBJECT(pServerObj, distSqr, plane, intersectionPt, hPoly) \
    g_ObjectIntersectionBestDistSqr = distSqr;\
    g_pObjectIntersection = pServerObj;\
    PLANE_COPY(g_ObjectIntersectionPlane, plane);\
    VEC_COPY(g_ObjectIntersectionPos, intersectionPt);\
    g_hWorldPoly = hPoly;


inline BOOL i_BoundingBoxTest(DVector *pPoint1, DVector *pPoint2, DObject *pServerObj,
    DVector *pIntersectPt, DPlane *pIntersectPlane)
{
    float t;
    float testCoords[2];

    // Left/Right.
    if (pPoint1->x < pServerObj->m_MinBox.x)
	{
        if (pPoint2->x < pServerObj->m_MinBox.x)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MinBox.x, x, y, z, -1.0f);
    }
    else if (pPoint1->x > pServerObj->m_MaxBox.x)
	{
        if (pPoint2->x > pServerObj->m_MaxBox.x)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MaxBox.x, x, y, z, 1.0f);
    }

    // Top/Bottom.
    if (pPoint1->y < pServerObj->m_MinBox.y)
	{
        if (pPoint2->y < pServerObj->m_MinBox.y)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MinBox.y, y, x, z, -1.0f);
    }
    else if (pPoint1->y > pServerObj->m_MaxBox.y)
	{
        if (pPoint2->y > pServerObj->m_MaxBox.y)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MaxBox.y, y, x, z, 1.0f);
    }

    // Front/Back.
    if (pPoint1->z < pServerObj->m_MinBox.z)
	{
        if (pPoint2->z < pServerObj->m_MinBox.z)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MinBox.z, z, x, y, -1.0f);
    }
    else if (pPoint1->z > pServerObj->m_MaxBox.z)
	{
        if (pPoint2->z > pServerObj->m_MaxBox.z)
		{
            return FALSE;
        }

        DO_PLANE_TEST(pServerObj->m_MaxBox.z, z, x, y, 1.0f);
    }

    return FALSE;
}


inline BOOL i_QuickSphereTest(DVector *pPoint1, DVector *pPoint2, DObject *pServerObj)
{
    float t;
    DVector vecTo, closest;

    // Find the closest point to the line.
    // Here's the equation for t:
    // P = point1
    // V = point2 - point1 (ie: direction vector)
    // S = point you're testing
    // t = parametric (P + Vt)
    // t = -(-VS + VP) / VV
    t = VEC_DOT(g_VTimesInvVV, pServerObj->m_Pos) - g_VPTimesInvVV;

    if (t < -pServerObj->m_Radius || t > (g_LineLen + pServerObj->m_Radius))
	{
        return FALSE;
    }

    // Now see if it's within range.
    VEC_ADDSCALED(closest, g_pCurQuery->m_From, g_V, t);
    VEC_SUB(vecTo, closest, pServerObj->m_Pos);
    return VEC_MAGSQR(vecTo) < pServerObj->m_RadiusSquared ? TRUE : FALSE;
}


// Tries everything it can think of to reject this object intersection.
// If it does intersect and is closer than the current best intersection
// then it replaces the current one.  World models are tested later.
inline void i_HandlePossibleIntersection(DVector *pPoint1, DVector *pPoint2, DObject *pServerObj)
{
    DVector testPt;
				float distToIntersectionSqr;
    DLink *pLink;
    DPlane testPlane;

    // Quick sphere test.
    if (i_QuickSphereTest(pPoint1, pPoint2, pServerObj))
	{
        // Ok, filter if necessary.
        if (g_pCurQuery->m_FilterFn &&
            !g_pCurQuery->m_FilterFn((HOBJECT)pServerObj, g_pCurQuery->m_pUserData))
        {
            // They said to ignore it..
        }
        else
		{
            // Bounding box test...
            if (i_BoundingBoxTest(pPoint1, pPoint2, pServerObj, &testPt, &testPlane))
			{
            // If it's a WorldModel, add it to the list to be tested later.
            // You can't treat it like a solid box here because a ray could go
            // right through all its geometry.
            if (HasWorldModel(pServerObj))
			{
                    pLink = g_DLinkBank.Allocate();
                    pLink->m_pData = pServerObj;
                    pLink->m_pNext = g_pPostWorldModelTests;
                    g_pPostWorldModelTests = pLink;
            }
            else
			{
                    // Is this intersection closer than the current best?
                    distToIntersectionSqr = VEC_DISTSQR(testPt, g_pCurQuery->m_From);

                    if (g_pObjectIntersection)
				{
                        if (distToIntersectionSqr < g_ObjectIntersectionBestDistSqr)
						{
                            USE_THIS_OBJECT(pServerObj, distToIntersectionSqr, testPlane, testPt, INVALID_HPOLY);
                        }
                    }
                    else
					{
                        USE_THIS_OBJECT(pServerObj, distToIntersectionSqr, testPlane, testPt, INVALID_HPOLY);
                    }
                    }
                }
            }
        }
    }


// Test the objects in the node's FastNode (server objects are at the head of the list).
static void i_CheckNodeObjectsServer(Node *pNode)
{
    DLink *pCur, *pListHead;
    DObject *pObject;

    if (pNode->m_pFastNode)
    {
        pListHead = &pNode->m_pFastNode->m_Objects;
        for (pCur=pListHead->m_pNext; pCur != pListHead; pCur=pCur->m_pNext)
        {
            pObject = (DObject*)pCur->m_pData;
            if (!IsServerObject(pObject))
                break;

    if (pObject->m_Flags & (FLAG_RAYHIT|FLAG_SOLID) || g_bProcessNonSolid)
	{
                i_HandlePossibleIntersection(&g_pCurQuery->m_From, &g_pCurQuery->m_To, pObject);
            }
        }
    }
}


// Test the objects in the node's FastNode (client objects are at the tail of the list).
static void i_CheckNodeObjectsClient(Node *pNode)
{
    DLink *pCur, *pListHead;
    DObject *pObject;

    if (pNode->m_pFastNode)
    {
        pListHead = &pNode->m_pFastNode->m_Objects;
        for (pCur=pListHead->m_pPrev; pCur != pListHead; pCur=pCur->m_pPrev)
        {
            pObject = (DObject*)pCur->m_pData;
            if (IsServerObject(pObject))
                break;

    if (pObject->m_Flags & (FLAG_RAYHIT|FLAG_SOLID) || g_bProcessNonSolid)
	{
                i_HandlePossibleIntersection(&g_pCurQuery->m_From, &g_pCurQuery->m_To, pObject);
            }
        }
    }
}


// Finds intersections a slower way, but fills in hWorldPoly.
static void i_FindIntersectionsHPoly(WorldBsp *pWorldBsp, Node **pNodeIntersectionPtr,
    DVector *pIntersectionPosPtr, float *pDistSqrPtr, HPOLY *hWorldPoly,
    DVector *pPoint1, DVector *pPoint2, int bWorldModel)
{
    IntersectRequest req;

    req.m_pPoints[0] = pPoint1;
    req.m_pPoints[1] = pPoint2;
    req.m_pIPos      = pIntersectionPosPtr;
    req.m_Callback   = ((g_pCurQuery->m_Flags & INTERSECT_OBJECTS) && !bWorldModel) ? g_ILineCallback : NULL;

    if (IntersectLineNode(pWorldBsp->m_RootNode, &req))
	{
        *hWorldPoly = ((DDWORD)pWorldBsp->m_Index << 16) | (req.m_pNodeHit - pWorldBsp->m_Nodes);
        *pNodeIntersectionPtr = req.m_pNodeHit;
        *pDistSqrPtr = VEC_DISTSQR(g_pCurQuery->m_From, *req.m_pIPos);
    }
    else
	{
        *hWorldPoly = INVALID_HPOLY;
        *pNodeIntersectionPtr = NULL;
    }
}


static void i_FindIntersections(WorldBsp *pWorldBsp, Node **pNodeIntersectionPtr,
    DVector *pIntersectionPosPtr, float *pDistSqrPtr, HPOLY *hWorldPoly,
    DVector *pPoint1, DVector *pPoint2, int bWorldModel)
{
    DPlane iPlane;
    ILineCallback callback;


    callback = ((g_pCurQuery->m_Flags & INTERSECT_OBJECTS) && !bWorldModel) ? g_ILineCallback : NULL;
    *hWorldPoly = INVALID_HPOLY;
    *pNodeIntersectionPtr = IntersectLine(pWorldBsp->m_RootNode, pPoint1, pPoint2, pIntersectionPosPtr, &iPlane, callback);
    if (*pNodeIntersectionPtr)
	{
        *pDistSqrPtr = VEC_DISTSQR(*pPoint1, *pIntersectionPosPtr);
    }
}


// Test the world models the objects pass collected.
inline void i_TestWorldModels()
{
    DLink *pCur;
    DObject *pObj;
    WorldModelInstance *pInstance;
    Node *pNodeIntersection;
    DVector intersectionPt;
				float distToIntersectionSqr;
    HPOLY hWorldPoly;
    DVector points[2], planePt;
    DPlane tempPlane;


    pCur = g_pPostWorldModelTests;
    while (pCur)
	{
        pObj = (DObject*)pCur->m_pData;
        pInstance = ToWorldModel(pObj);

        // Pre-rotate the endpoints for the worldmodel.
        MatVMul_H(&points[0], &pInstance->m_BackTransform, &g_pCurQuery->m_From);
        MatVMul_H(&points[1], &pInstance->m_BackTransform, &g_pCurQuery->m_To);

        g_FindIntersectionsFn(ToWorldModel(pObj)->m_pWorldData->m_pOriginalBsp,
        &pNodeIntersection, &intersectionPt, &distToIntersectionSqr, &hWorldPoly,
            &points[0], &points[1], TRUE);

        if (pNodeIntersection)
		{
            MatVMul_InPlace_H(&pInstance->m_Transform, &intersectionPt);
            distToIntersectionSqr = VEC_DISTSQR(g_pCurQuery->m_From, intersectionPt);

            if (g_pObjectIntersection)
            {
                if (distToIntersectionSqr < g_ObjectIntersectionBestDistSqr)
                {
                    VEC_MULSCALAR(planePt, pNodeIntersection->m_pPlane->m_Normal, pNodeIntersection->m_pPlane->m_Dist);
                    MatVMul_3x3(&tempPlane.m_Normal, &pInstance->m_Transform, &pNodeIntersection->m_pPlane->m_Normal);
                    tempPlane.m_Dist = VEC_DOT(tempPlane.m_Normal, planePt);

        USE_THIS_OBJECT(pObj, distToIntersectionSqr, tempPlane, intersectionPt, hWorldPoly);
                }
            }
            else
            {
                VEC_MULSCALAR(planePt, pNodeIntersection->m_pPlane->m_Normal, pNodeIntersection->m_pPlane->m_Dist);
                MatVMul_3x3(&tempPlane.m_Normal, &pInstance->m_Transform, &pNodeIntersection->m_pPlane->m_Normal);
                tempPlane.m_Dist = VEC_DOT(tempPlane.m_Normal, planePt);

        USE_THIS_OBJECT(pObj, distToIntersectionSqr, tempPlane, intersectionPt, hWorldPoly);
            }
        }

        pCur = pCur->m_pNext;
    }
}


inline void i_FreeLinks(DLink *pLink)
{
    DLink *pCur, *pNext;

    pCur = pLink;
    while (pCur)
    {
        pNext = pCur->m_pNext;
        sb_Free(&g_DLinkBank.m_Bank, pCur);
        pCur = pNext;
    }
}


BOOL i_IntersectSegment(IntersectQuery *pQuery, IntersectInfo *pInfo, WorldBsp *pWorldBsp, int bServer)
{
    float InvVV, VP, testMag;
    HPOLY worldHPoly;
    WorldBsp *pBsp;
    Counter counter;

    ++g_nIntersectCalls;
    cnt_StartCounter(&counter);

    // Init..
    g_ILineCallback = bServer ? i_CheckNodeObjectsServer : i_CheckNodeObjectsClient;
    pBsp = pWorldBsp;
    g_pPostWorldModelTests = NULL;
    g_pCurQuery = pQuery;
    g_pObjectIntersection = NULL;
    g_pWorldIntersection = NULL;
    g_hWorldPoly = INVALID_HPOLY;
    g_bProcessNonSolid = !(pQuery->m_Flags & IGNORE_NONSOLID);

    // Precalculate stuff to totally accelerate i_QuickSphereTest.
    VEC_SUB(g_V, pQuery->m_To, pQuery->m_From);
    g_LineLen = VEC_MAG(g_V);
    VEC_DIVSCALAR(g_V, g_V, g_LineLen);

    // Was it too short?
    testMag = VEC_MAGSQR(g_V);
    if (testMag < 0.5f || testMag > 2.0f)
	{
        return FALSE;
    }

    VP = VEC_DOT(g_V, pQuery->m_From);
    InvVV = 1.0f / VEC_MAGSQR(g_V);
    VEC_MULSCALAR(g_VTimesInvVV, g_V, InvVV);
    g_VPTimesInvVV = VP * InvVV;

    if (pQuery->m_Flags & INTERSECT_HPOLY)
	{
        g_FindIntersectionsFn = i_FindIntersectionsHPoly;
    }
    else
	{
        g_FindIntersectionsFn = i_FindIntersections;
    }

    // Hit the world (the objects are tested on the way).
    g_FindIntersectionsFn(pBsp, &g_pWorldIntersection, &g_WorldIntersectionPos, &g_WorldIntersectionDistSqr,
        &worldHPoly, &pQuery->m_From, &pQuery->m_To, FALSE);

    i_TestWorldModels();
    i_FreeLinks(g_pPostWorldModelTests);

    g_IntersectTicks += cnt_EndCounter(&counter);

    // Use the world if it's closer.
        if (g_pWorldIntersection)
		{
        if (!g_pObjectIntersection || g_WorldIntersectionDistSqr < g_ObjectIntersectionBestDistSqr)
        {
            VEC_COPY(pInfo->m_Point, g_WorldIntersectionPos);
            PLANE_COPY(pInfo->m_Plane, *g_pWorldIntersection->m_pPlane);
            pInfo->m_hObject = pWorldBsp->m_WorldObjects[bServer];
            pInfo->m_SurfaceFlags = g_pWorldIntersection->m_Flags;
            pInfo->m_hPoly = worldHPoly;
            return TRUE;
        }
    }

    // If an object was hit, use it!
    if (g_pObjectIntersection)
	{
        VEC_COPY(pInfo->m_Point, g_ObjectIntersectionPos);
        PLANE_COPY(pInfo->m_Plane, g_ObjectIntersectionPlane);
        pInfo->m_hObject = g_pObjectIntersection;
            pInfo->m_SurfaceFlags = 0;
        pInfo->m_hPoly = g_hWorldPoly;
        return TRUE;
        }
        else
		{
        return FALSE;
    }
        }


