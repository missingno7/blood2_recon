// Links objects and polygrids into the leaves and nodes of the world BSP, and sets up world model transforms.
// The Linux build of Shogo has these functions in one file, right after the file of the two leaf markers (de_nodes.cpp).
// Jupiter and AVP2-Reconstructed name de_objects.cpp. AVP2-Reconstructed keeps part of the functions in de_nodes.cpp.
// Reconstructed source, not original Monolith source.

#include <string.h>
#include <windows.h>
#include "StdLith.h"

// dsys.h stands before bdefs.h: the matrix functions of the two programs show it. The original declarations before
// it are unknown. These four are OURS, and without them the compiled matrix functions of Server.dll differ.
class SharedTexture;
struct Leaf_t;
struct WorldPoly_t;
struct LeafList_t;

#include "dsys.h"
#include "bdefs.h"

// The object types. Jupiter includes the first four headers through de_objects.h.
#include "de_world_lt1.h"
#include "animtracker.h"
#include "sprite_lt1.h"
#include "model_lt1.h"
#include "shared_texture.h"
#include "polygrid.h"
#include "particle_system.h"
#include "object_nodes.h"

#include "geomroutines.h"
// Client.exe inlines the quaternion conversion at 0x1ce10. Server.dll keeps a copy at 0x8532.
#include "quat_lt1.h"

// One allocation is linked into both the leaf's PolyGrid list and the grid's leaf list (0x20 bytes).
struct LeafLink
{
	DLink       m_LeafLink;            // +0x00
	DLink       m_ObjLink;             // +0x0c
	DObject     *m_pObject;            // +0x18
	Leaf_t      *m_pLeaf;              // +0x1c
};

LT1_CHECKSIZE(Leaf_t, 0x30)
LT1_CHECKSIZE(LeafLink, 0x20)
LT1_CHECKSIZE(WorldModelInstance_t, 0x1ac)

static DECLARE_STRUCTBANK(g_LeafLinkBank)
static int          g_ObjInitCount = 0;

void obj_Init()
{
	if (g_ObjInitCount == 0)
		sb_Init(&g_LeafLinkBank, sizeof(LeafLink), 0x20);

	++g_ObjInitCount;
}


void obj_Term()
{
	--g_ObjInitCount;
	if (g_ObjInitCount == 0)
		sb_Term(&g_LeafLinkBank);
}


static FastNode_t *obj_FindMinimumNode(FastNode_t *pRoot, DVector *pPos, float radius)
{
	float dist;

	for (;;)
	{
		dist = DIST_TO_PLANE(*pPos, *pRoot->m_pNode->m_pPlane);

		if (dist > radius)
		{
			if (pRoot->m_Sides[1] == FASTNODE_IN)
				return pRoot;
			pRoot = pRoot->m_Sides[1];
		}
		else if (dist < -radius)
		{
			pRoot = pRoot->m_Sides[0];
			if (pRoot == FASTNODE_OUT)
				return 0;
		}
		else
		{
			return pRoot;
		}
	}
}

// Links the object into every leaf the points touch (Server 0x7fc3, Client 0x1c840).
void obj_RecurseAndAddObjectToLeaves(Node_t *pRoot, DVector *pPoints, int nPoints,
	DObject *pObject, DLink *pObjectLeafList)
{
	int side;
	static LeafLink *pLeafLink;
	static int i;
	static int testSide;

	while (!(pRoot->m_Flags & (NF_IN | NF_OUT)))
	{
		if (pRoot->m_pLeaf)
		{
			pLeafLink = (LeafLink *)sb_Allocate(&g_LeafLinkBank);
			pLeafLink->m_ObjLink.m_pData = pLeafLink;
			pLeafLink->m_LeafLink.m_pData = pLeafLink;
			pLeafLink->m_pObject = pObject;
			pLeafLink->m_pLeaf = pRoot->m_pLeaf;

			dl_Insert(&pRoot->m_pLeaf->m_LeafLinks, &pLeafLink->m_LeafLink);
			dl_Insert(pObjectLeafList, &pLeafLink->m_ObjLink);
			return;
		}

		if (DIST_TO_PLANE(pPoints[0], *pRoot->m_pPlane) > 0.0f)
			side = 1;
		else
			side = 0;

		for (i = 1; i < nPoints; i++)
		{
			if (DIST_TO_PLANE(pPoints[i], *pRoot->m_pPlane) > 0.0f)
				testSide = 1;
			else
				testSide = 0;

			if (testSide != side)
			{
				side = 2;
				break;
			}
		}

		if (side == 2)
		{
			obj_RecurseAndAddObjectToLeaves(pRoot->m_Sides[0], pPoints, nPoints, pObject,
				pObjectLeafList);
			pRoot = pRoot->m_Sides[1];
		}
		else
		{
			pRoot = pRoot->m_Sides[side];
		}
	}
}


// Links the grid into leaves touched by its transformed bounds, using a half-height of 127. Server.dll 0x811b.
void obj_AddPolyGridToLeaves(WorldBsp_t *pWorldBsp, PolyGrid *pGrid)
{
	DVector pts[8];
	DVector ext;
	DMatrix mat;
	int i;

	ext.x = (float)pGrid->m_Width * 0.5f;
	ext.y = 127.0f;
	ext.z = (float)pGrid->m_Height * 0.5f;

	VEC_SET(pts[0], -ext.x, -ext.y, -ext.z);
	VEC_SET(pts[1], ext.x, -ext.y, -ext.z);
	VEC_SET(pts[2], ext.x, ext.y, -ext.z);
	VEC_SET(pts[3], -ext.x, ext.y, -ext.z);
	VEC_SET(pts[4], -ext.x, -ext.y, ext.z);
	VEC_SET(pts[5], ext.x, -ext.y, ext.z);
	VEC_SET(pts[6], ext.x, ext.y, ext.z);
	VEC_SET(pts[7], -ext.x, ext.y, ext.z);

	gr_SetupTransformation(&pGrid->m_Pos, (float *)&pGrid->m_Rotation,
		&pGrid->m_Scale, &mat);
	for (i = 0; i < 8; ++i)
		MatVMul_InPlace_H(&mat, &pts[i]);

	obj_RecurseAndAddObjectToLeaves(pWorldBsp->m_RootNode,
		pts, 8, (DObject *)pGrid, &pGrid->m_LeafLinks);
}


void obj_RemovePolyGridFromLeaves(PolyGrid *pGrid)
{
	DLink *pCur;
	DLink *pNext;
	LeafLink *pLink;

	pCur = pGrid->m_LeafLinks.m_pNext;
	while (pCur != &pGrid->m_LeafLinks)
	{
		pNext = pCur->m_pNext;
		pLink = (LeafLink *)pCur->m_pData;
		dl_Remove(&pLink->m_LeafLink);
		dl_Remove(&pLink->m_ObjLink);
		sb_Free(&g_LeafLinkBank, pLink);
		pCur = pNext;
	}
}


// Returns the containing FastNode_t or null. Server.dll 0x82f6, Client.exe 0x1cdc3.
void *obj_AddNodeObjToBsp(WorldBsp_t *pWorldBsp, DObject *pObject, DVector *pPos, float radius)
{
	FastNode_t *pNode;

	obj_RemoveNodeObjFromBsp(pObject);

	pNode = obj_FindMinimumNode((FastNode_t *)pWorldBsp->m_FastRoot, pPos, radius);
	if (pNode)
	{
		if (pObject->sd)
		{
			dl_Insert(&pNode->m_Objects, &pObject->m_NodeLink);
		}
		else
		{
			dl_Insert(pNode->m_Objects.m_pPrev, &pObject->m_NodeLink);
			if (pObject->m_ObjectType == OT_POLYGRID)
				obj_AddPolyGridToLeaves(pWorldBsp, (PolyGrid *)pObject);
		}

		pObject->m_pBspLinks = pNode;
	}

	return pNode;
}


void obj_RemoveNodeObjFromBsp(DObject *pObject)
{
	DLink *pObjectLink;

	if (pObject->m_pBspLinks)
	{
		pObjectLink = &pObject->m_NodeLink;
		dl_Remove(pObjectLink);
		pObject->m_pBspLinks = 0;
	}

	if (pObject->m_ObjectType == OT_POLYGRID)
		obj_RemovePolyGridFromLeaves((PolyGrid *)pObject);
}


// World-model transforms rotate around the original BSP translation (Server 0x838a, Client 0x1ce10).
// Compare Jupiter's gr_SetupWMTransform in runtime/shared/src/geomroutines.cpp.

void obj_SetupWorldModelTransform(WorldModelInstance_t *pWorldModel)
{
	WorldData *pWorldData;
	DVector *pWorldTranslation;
	DVector pos;
	DMatrix mBack, mForward, mRotation, mTemp;

	pWorldData = pWorldModel->m_pWorldData;
	pWorldTranslation = &pWorldData->m_pOriginalBsp->m_WorldTranslation;

	VEC_SUB(pos, pWorldModel->m_Object.m_Pos, *pWorldTranslation);

	// Setup the matrices we'll be using.
	MAT_SET(mBack,
		1.0f, 0.0f, 0.0f, -pWorldTranslation->x,
		0.0f, 1.0f, 0.0f, -pWorldTranslation->y,
		0.0f, 0.0f, 1.0f, -pWorldTranslation->z,
		0.0f, 0.0f, 0.0f, 1.0f);

	MAT_SET(mForward,
		1.0f, 0.0f, 0.0f, pWorldTranslation->x + pos.x,
		0.0f, 1.0f, 0.0f, pWorldTranslation->y + pos.y,
		0.0f, 0.0f, 1.0f, pWorldTranslation->z + pos.z,
		0.0f, 0.0f, 0.0f, 1.0f);

	quat_ConvertToMatrix((float *)&pWorldModel->m_Object.m_Rotation, mRotation.m);

	// Transform order = tBack, Rotate, tForward
	// So multiply matrices as tForward*Rotate*tBack
	MatMul(&mTemp, &mForward, &mRotation);
	MatMul(&pWorldModel->m_Transform, &mTemp, &mBack);

	// Inverse: negate the translations, transpose the rotation, multiply in reverse order.
	mForward.m[0][3] = -mForward.m[0][3];
	mForward.m[1][3] = -mForward.m[1][3];
	mForward.m[2][3] = -mForward.m[2][3];
	mBack.m[0][3] = -mBack.m[0][3];
	mBack.m[1][3] = -mBack.m[1][3];
	mBack.m[2][3] = -mBack.m[2][3];
	MatTranspose3x3(&mRotation);
	MatMul(&mTemp, &mBack, &mRotation);
	MatMul(&pWorldModel->m_BackTransform, &mTemp, &mForward);
}
