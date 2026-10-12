// de_objects.cpp -- LT1 object BSP membership and PolyGrid leaf links.
//
// LT1 ownership is a hypothesis supported by the contiguous Shogo object symbol family and the
// later AVP2-Reconstructed src/world/de_nodes.cpp and src/world/de_objects.cpp descendants.
// The later split is not treated as an LT1 TU boundary. This is ordinary recovered source,
// back-evolved from the released seed to the Blood II layouts and algorithms. The unit-local
// views below are OURS: their offsets are read from Client.exe / Server.dll code and do not promote
// any additional shared-header claims.

#include <string.h>
#include "bdefs.h"
#include "servermgr_lt1.h"
// Released client record definitions are required by the protected PolyGrid view.
#include "client_de.h"
class SharedTexture; // OURS forward declaration required by the protected object view.
#include "clientde_impl/de_objects_lt1.h"
#include "matrix_ops.h"
// The unit includes the inline quaternion helpers: Client.exe inlines quat_ConvertToMatrix into
// obj_SetupWorldModelTransform (0x1ce10), and Server.dll keeps this unit's out-of-line copy at
// 0x8532 inside its span (sharing the 1.0f constant 0x42334 with the MatVMul_InPlace_H copy 0x8884).
#include "quat_lt1.h"

struct WorldBsp_t;
struct Node_t;
struct FastNode_t;
struct Leaf_t;
struct WorldPoly_t;
struct LeafList_t;
extern FastNode_t *FASTNODE_IN;
extern FastNode_t *FASTNODE_OUT;

#define NF_IN   1
#define NF_OUT  2

// Full node view used by the object-leaf routines (0x34 bytes, Client cctors at 0x1c740/0x1c7a0).
struct Node_t
{
	DDWORD          m_Flags;           // +0x00
	WorldPoly_t     *m_pPoly;          // +0x04
	DPlane          *m_pPlane;         // +0x08
	D_WORD          m_PlaneType;       // +0x0c
	D_WORD          m_Unknown0e;       // +0x0e
	Leaf_t          *m_pLeaf;          // +0x10 (non-null selects a BSP leaf)
	WorldBsp_t      *m_pWorldBsp;      // +0x14
	DVector          m_Center;          // +0x18
	float            m_Radius;          // +0x24
	FastNode_t      *m_pFastNode;      // +0x28
	Node_t          *m_Sides[2];       // +0x2c

	Node_t(DDWORD flags)
	{
		m_Flags = flags;
		m_pPoly = 0;
		m_pPlane = 0;
		m_PlaneType = 0;
		m_pLeaf = 0;
		m_pWorldBsp = 0;
		VEC_INIT(m_Center)
		m_Radius = 0.0f;
		m_pFastNode = 0;
		m_Sides[0] = m_Sides[1] = 0; // OURS recovered chained initialization: native stores side1 before side0.
	}
};

// These views are complete only to the extent exercised here. FastNode offsets are independently
// confirmed by obj_FindMinimumNode; Leaf::m_LeafLinks begins at +0x14 in both image peers.
struct FastNode_t
{
	DLink       m_Objects;             // +0x00
	Node_t      *m_pNode;              // +0x0c
	FastNode_t  *m_Sides[2];           // +0x10
};

struct Leaf_t
{
	DVector     m_Center;              // +0x00
	float       m_Radius;              // +0x0c
	LeafList_t  *m_pLeafLists;         // +0x10
	DLink       m_LeafLinks;           // +0x14
	WorldPoly_t **m_Polies;            // +0x20
	D_WORD      m_nPolies;             // +0x24
	D_WORD      m_Unknown26;
	DDWORD      m_Unknown28;
	D_WORD      m_nLeafLists;          // +0x2c
	D_WORD      m_Unknown2e;
};

struct WorldBspNodesView
{
	BYTE        m_Unk_00[0x44];
	Node_t      *m_RootNode;           // +0x44
	FastNode_t  *m_FastRoot;           // +0x48
};

// One allocation is linked into both the leaf's PolyGrid list and the grid's leaf list (0x20 bytes).
struct LeafLink
{
	DLink       m_LeafLink;            // +0x00
	DLink       m_ObjLink;             // +0x0c
	DObject     *m_pObject;            // +0x18
	Leaf_t      *m_pLeaf;              // +0x1c
};

typedef char Node_t_size_is_34[(sizeof(Node_t) == 0x34) ? 1 : -1];
typedef char FastNode_t_size_is_18[(sizeof(FastNode_t) == 0x18) ? 1 : -1];
typedef char Leaf_t_size_is_30[(sizeof(Leaf_t) == 0x30) ? 1 : -1];
typedef char LeafLink_size_is_20[(sizeof(LeafLink) == 0x20) ? 1 : -1];

static Node_t _g_InNode(NF_IN);
static Node_t _g_OutNode(NF_OUT);
Node_t *NODE_IN = &_g_InNode;
Node_t *NODE_OUT = &_g_OutNode;

static int          g_FilterSide;
static int          g_FilterPoint;
static LeafLink     *g_pFilterLink;
static StructBank   g_LeafLinkBank;
static int          g_LeafLinkBankRef;

void gr_SetupTransformation(DVector *pPos, float *pRotation, DVector *pScale, DMatrix *pMat);

static void obj_RecurseAndAddObjectToLeaves(Node_t *pRoot, DVector *pPoints, int nPoints,
	DObject *pObject, DLink *pObjectLeafList);
static FastNode_t *obj_FindMinimumNode(FastNode_t *pRoot, DVector *pPos, float radius);
void obj_RemoveNodeObjFromBsp(DObject *pObject);


void obj_Init()
{
	if (g_LeafLinkBankRef == 0)
		sb_Init(&g_LeafLinkBank, sizeof(LeafLink), 0x20);

	++g_LeafLinkBankRef;
}


void obj_Term()
{
	--g_LeafLinkBankRef;
	if (g_LeafLinkBankRef == 0)
		sb_Term(&g_LeafLinkBank);
}


// Statement form recovered from the native code (Server 0x7fc3, Client 0x1c840): the plane is re-read
// through the node for every point (no plane local) and both side tests are if/else assignments.
static void obj_RecurseAndAddObjectToLeaves(Node_t *pRoot, DVector *pPoints, int nPoints,
	DObject *pObject, DLink *pObjectLeafList)
{
	int side;

	while (!(pRoot->m_Flags & (NF_IN | NF_OUT)))
	{
		if (pRoot->m_pLeaf)
		{
			g_pFilterLink = (LeafLink *)sb_Allocate(&g_LeafLinkBank);
			g_pFilterLink->m_ObjLink.m_pData = g_pFilterLink;
			g_pFilterLink->m_LeafLink.m_pData = g_pFilterLink;
			g_pFilterLink->m_pObject = pObject;
			g_pFilterLink->m_pLeaf = pRoot->m_pLeaf;

			dl_Insert(&pRoot->m_pLeaf->m_LeafLinks, &g_pFilterLink->m_LeafLink);
			dl_Insert(pObjectLeafList, &g_pFilterLink->m_ObjLink);
			return;
		}

		if (DIST_TO_PLANE(pPoints[0], *pRoot->m_pPlane) > 0.0f)
			side = 1;
		else
			side = 0;

		for (g_FilterPoint = 1; g_FilterPoint < nPoints; g_FilterPoint++)
		{
			if (DIST_TO_PLANE(pPoints[g_FilterPoint], *pRoot->m_pPlane) > 0.0f)
				g_FilterSide = 1;
			else
				g_FilterSide = 0;

			if (g_FilterSide != side)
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


// Seed: AVP2-Reconstructed src/world/de_nodes.cpp w_AddPolyGridToLeaves (pGrid->SetupTransform there;
// gr_SetupTransformation with the grid's position/rotation/scale here, as the native call shows).
// Server 0x811b: EXACT with the extents form below. OURS, from the Shogo debug body (0x1482b): the
// half extents are one DVector local (ext [ebp-0x4c], between pts and mat) with ext.y = 127.0f,
// and the eight corners copy its components; the AVP2 seed's halfX/halfZ floats were not strict.
// Client 0x1c9d0: 49 of 620 bytes differ (inlined MatVMul_InPlace_H x87 operand grouping; open).
void obj_AddPolyGridToLeaves(WorldBsp_t *pWorldBsp, PolyGrid *pGrid)
{
	DVector pts[8];
	DVector ext;
	DMatrix mat;
	int i;

	ext.x = (float)pGrid->m_Width * 0.5f;
	ext.y = 127.0f;
	ext.z = (float)pGrid->m_Height * 0.5f;

	pts[0].x = -ext.x; pts[0].y = -ext.y; pts[0].z = -ext.z;
	pts[1].x =  ext.x; pts[1].y = -ext.y; pts[1].z = -ext.z;
	pts[2].x =  ext.x; pts[2].y =  ext.y; pts[2].z = -ext.z;
	pts[3].x = -ext.x; pts[3].y =  ext.y; pts[3].z = -ext.z;
	pts[4].x = -ext.x; pts[4].y = -ext.y; pts[4].z =  ext.z;
	pts[5].x =  ext.x; pts[5].y = -ext.y; pts[5].z =  ext.z;
	pts[6].x =  ext.x; pts[6].y =  ext.y; pts[6].z =  ext.z;
	pts[7].x = -ext.x; pts[7].y =  ext.y; pts[7].z =  ext.z;

	gr_SetupTransformation(&pGrid->m_Pos, (float *)&pGrid->m_Rotation,
		&pGrid->m_Scale, &mat);
	for (i = 0; i < 8; ++i)
		MatVMul_InPlace_H(&mat, &pts[i]);

	obj_RecurseAndAddObjectToLeaves(((WorldBspNodesView *)pWorldBsp)->m_RootNode,
		pts, 8, (DObject *)pGrid, (DLink *)((BYTE *)pGrid + 0x164));
}


void obj_RemovePolyGridFromLeaves(PolyGrid *pGrid)
{
	DLink *pCur;
	DLink *pNext;
	LeafLink *pLink;

	pCur = ((DLink *)((BYTE *)pGrid + 0x164))->m_pNext;
	while (pCur != (DLink *)((BYTE *)pGrid + 0x164))
	{
		pNext = pCur->m_pNext;
		pLink = (LeafLink *)pCur->m_pData;
		dl_Remove(&pLink->m_LeafLink);
		dl_Remove(&pLink->m_ObjLink);
		((StructLink *)pLink)->m_pSLNext = g_LeafLinkBank.m_FreeListHead;
		g_LeafLinkBank.m_FreeListHead = (StructLink *)pLink;
		pCur = pNext;
	}
}


// The native code returns the node in EAX on both exits (Server 0x82f6 / Client 0x1cdc3; the Shogo debug
// body ends mov eax,[ebp-4]; AVP2 w_AddObjectToLeaf returns pNode). OURS: the return type is void *; Shogo's GCC
// symbol does not encode it, and a FastNode_t return in the shared servermgr_lt1.h declares a new tag there, which
// shifts the VC5 count context of strict functions in S_Net.cpp/shellnet.cpp. Owner approved 2026-10-13.
void *obj_AddNodeObjToBsp(WorldBsp_t *pWorldBsp, DObject *pObject, DVector *pPos, float radius)
{
	FastNode_t *pNode;

	obj_RemoveNodeObjFromBsp(pObject);

	pNode = obj_FindMinimumNode(((WorldBspNodesView *)pWorldBsp)->m_FastRoot, pPos, radius);
	if (pNode)
	{
		if (pObject->sd)
		{
			dl_Insert(&pNode->m_Objects, (DLink *)((BYTE *)pObject + 0x0c));
		}
		else
		{
			dl_Insert(pNode->m_Objects.m_pPrev, (DLink *)((BYTE *)pObject + 0x0c));
			if (pObject->m_ObjectType == 7)
				obj_AddPolyGridToLeaves(pWorldBsp, (PolyGrid *)pObject);
		}

		pObject->m_pBspLinks = pNode;
	}

	return pNode;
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


void obj_RemoveNodeObjFromBsp(DObject *pObject)
{
	DLink *pObjectLink;

	if (pObject->m_pBspLinks)
	{
		pObjectLink = (DLink *)((BYTE *)pObject + 0x0c);
		dl_Remove(pObjectLink);
		pObject->m_pBspLinks = 0;
	}

	if (pObject->m_ObjectType == 7)
		obj_RemovePolyGridFromLeaves((PolyGrid *)pObject);
}


// de_objects.cpp -- world-model forward and inverse transforms.
//
// Ownership evidence: AVP2-Reconstructed src/world/de_objects.cpp contains
// obj_SetupWorldModelTransform (LITHTECH 0x004306c0); AVP2 and the later Jupiter source keep this
// routine in de_objects.cpp, while MoveObject.cpp only declares/calls it. Blood II's Server.dll
// places the routine at 0x838a immediately after the de_nodes object-link group and emits its first
// used matrix helpers afterward. The body is the Jupiter gr_SetupWMTransform algorithm
// (runtime/shared/src/geomroutines.cpp: MAT_SET translation matrices, rotation, forward*rotate*back),
// written inline here with LT1 matrix helpers, as the native code (Server 0x838a, Client 0x1ce10)
// shows. Local view field names/layout beyond existing DObject and DMatrix evidence are OURS.


struct WorldModelInstance_t;

struct OriginalWorldBspTransformView
{
	BYTE        m_Unk_00[0x11c];
	DVector     m_WorldTranslation;     // +0x11c (de_world_lt1.h, strict world layout)
};

struct WorldDataTransformView
{
	void        *m_pWorldBsp;           // +0x00
	OriginalWorldBspTransformView *m_pOriginalBsp; // +0x04 (target loads WorldData+4)
};

struct WorldModelTransformView
{
	DObject     m_Object;               // +0x000..+0x127
	WorldDataTransformView *m_pWorldData; // +0x128
	DMatrix     m_Transform;            // +0x12c
	DMatrix     m_BackTransform;        // +0x16c
};

typedef char WorldModelTransformView_size[(sizeof(WorldModelTransformView) == 0x1ac) ? 1 : -1];

void obj_SetupWorldModelTransform(WorldModelInstance_t *pWorldModel)
{
	WorldModelTransformView *pInstance;
	DVector *pWorldTranslation;
	DVector pos;
	DMatrix mBack, mForward, mRotation, mTemp;

	pInstance = (WorldModelTransformView *)pWorldModel;
	pWorldTranslation = &pInstance->m_pWorldData->m_pOriginalBsp->m_WorldTranslation;

	VEC_SUB(pos, pInstance->m_Object.m_Pos, *pWorldTranslation);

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

	quat_ConvertToMatrix((float *)&pInstance->m_Object.m_Rotation, mRotation.m);

	// Transform order = tBack, Rotate, tForward
	// So multiply matrices as tForward*Rotate*tBack
	MatMul(&mTemp, &mForward, &mRotation);
	MatMul(&pInstance->m_Transform, &mTemp, &mBack);

	// Inverse: negate the translations, transpose the rotation, multiply in reverse order.
	mForward.m[0][3] = -mForward.m[0][3];
	mForward.m[1][3] = -mForward.m[1][3];
	mForward.m[2][3] = -mForward.m[2][3];
	mBack.m[0][3] = -mBack.m[0][3];
	mBack.m[1][3] = -mBack.m[1][3];
	mBack.m[2][3] = -mBack.m[2][3];
	MatTranspose3x3(&mRotation);
	MatMul(&mTemp, &mBack, &mRotation);
	MatMul(&pInstance->m_BackTransform, &mTemp, &mForward);
}

// Shared native logging boundary; owner follows AVP2 de_objects ancestry; exact LT1 TU uncertain.
// OUR candidate for Blood II's DebugOut boundary, back-evolved from
// AVP2-Reconstructed src/world/de_objects.cpp and checked against Client.exe
// 0x1dba0 (57 bytes) and Server.dll 0x890b (50 bytes).
//
// The AVP2 seed uses _vsnprintf(msg, 9999, ...). Both Blood II images instead
// pass exactly (destination, format, va_list) to a three-argument formatter,
// consistent with vsprintf. Source ownership in Blood II remains uncertain;
// see evidence.md before placing this definition in a canonical TU.
#include <stdio.h>
#include <stdarg.h>
#include <windows.h>

void DebugOut(char *pMsg, ...)
{
    char msg[10000];
    va_list marker;

    va_start(marker, pMsg);
    vsprintf(msg, pMsg, marker);
    va_end(marker);

    OutputDebugString(msg);
}
