// de_objects.cpp -- LT1 object BSP membership and PolyGrid leaf links.
//
// LT1 ownership is a hypothesis supported by the contiguous Shogo object symbol family and the
// later AVP2-Reconstructed src/world/de_nodes.cpp and src/world/de_objects.cpp descendants.
// The later split is not treated as an LT1 TU boundary. This verified increment recovers the
// source-safe leaf subset; complete leaf + transform candidate and failure receipt remain private. This is ordinary recovered
// source, back-evolved from the released seed to the Blood II layouts and algorithms. The unit-local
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


static void obj_RecurseAndAddObjectToLeaves(Node_t *pRoot, DVector *pPoints, int nPoints,
	DObject *pObject, DLink *pObjectLeafList)
{
	int side;
	DPlane *pPlane;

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

		pPlane = pRoot->m_pPlane;
		side = VEC_DOT(pPlane->m_Normal, pPoints[0]) - pPlane->m_Dist > 0.0f;
		for (g_FilterPoint = 1; g_FilterPoint < nPoints; ++g_FilterPoint)
		{
			g_FilterSide = VEC_DOT(pPlane->m_Normal, pPoints[g_FilterPoint]) - pPlane->m_Dist > 0.0f;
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


// Full AddPolyGrid body remains in the complete private candidate: unchanged gate rejects its
// homogeneous helper because of a protected cross-TU float-constant binding conflict. Cause (full-link
// 2026-10-08): its 1.0f ($T, Server 0x42334) is this unit's constant, shared natively with the inline
// quat_ConvertToMatrix copy at Server 0x8532 inside this unit's span, whose strict row is credited to
// geomroutines_includes.obj; moving that row to this object is a ledger identity migration.
void obj_AddPolyGridToLeaves(WorldBsp_t *pWorldBsp, PolyGrid *pGrid);


void obj_RemovePolyGridFromLeaves(PolyGrid *pGrid)
{
	DLink *pCur;
	DLink *pNext;
	DLink *pGridLeafList;
	LeafLink *pLink;

	pGridLeafList = (DLink *)((BYTE *)pGrid + 0x164);
	pCur = pGridLeafList->m_pNext;
	while (pCur != pGridLeafList)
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


void obj_AddNodeObjToBsp(WorldBsp_t *pWorldBsp, DObject *pObject, DVector *pPos, float radius)
{
	FastNode_t *pNode;
	DLink *pObjectLink;
	WorldBspNodesView *pBsp;

	obj_RemoveNodeObjFromBsp(pObject);
	pBsp = (WorldBspNodesView *)pWorldBsp;
	pNode = obj_FindMinimumNode(pBsp->m_FastRoot, pPos, radius);
	if (pNode)
	{
		pObjectLink = (DLink *)((BYTE *)pObject + 0x0c);
		if (pObject->sd)
		{
			dl_Insert(&pNode->m_Objects, pObjectLink);
		}
		else
		{
			dl_Insert(pNode->m_Objects.m_pPrev, pObjectLink);
			if (pObject->m_ObjectType == 7)
				obj_AddPolyGridToLeaves(pWorldBsp, (PolyGrid *)pObject);
		}
		pObject->m_pBspLinks = pNode;
	}
}


static FastNode_t *obj_FindMinimumNode(FastNode_t *pRoot, DVector *pPos, float radius)
{
	float dist;
	Node_t *pNode;
	DPlane *pPlane;

	for (;;)
	{
		pNode = pRoot->m_pNode;
		pPlane = pNode->m_pPlane;
		dist = VEC_DOT(pPlane->m_Normal, *pPos) - pPlane->m_Dist;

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


// Native Server838a calls retained geometry-owned helper8532. Declaration
// reuses its genuine float-array ABI; no extra quaternion definition/emission.
void quat_ConvertToMatrix(float *pQuat, float mat[4][4]);
// de_objects.cpp -- world-model forward and inverse transforms.
//
// Ownership evidence: AVP2-Reconstructed src/world/de_objects.cpp contains
// obj_SetupWorldModelTransform (LITHTECH 0x004306c0); AVP2 and the later Jupiter source keep this
// routine in de_objects.cpp, while MoveObject.cpp only declares/calls it. Blood II's Server.dll
// places the routine at 0x838a immediately after the de_nodes object-link group and emits its first
// used matrix helpers afterward. The body below is back-evolved to the LT1 object/world layouts.
// Local view field names/layout beyond existing DObject and DMatrix evidence are OURS.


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
	OriginalWorldBspTransformView *pOriginalBsp;
	DVector relativePosition;
	DMatrix backTranslation;
	DMatrix forwardTranslation;
	DMatrix rotation;
	DMatrix intermediate;

	pInstance = (WorldModelTransformView *)pWorldModel;
	pOriginalBsp = pInstance->m_pWorldData->m_pOriginalBsp;

	// Rotate about the original world's translation, then place the model at its object position.
	relativePosition = pInstance->m_Object.m_Pos - pOriginalBsp->m_WorldTranslation;

	Mat_Identity(&backTranslation);
	backTranslation.m[0][3] = -pOriginalBsp->m_WorldTranslation.x;
	backTranslation.m[1][3] = -pOriginalBsp->m_WorldTranslation.y;
	backTranslation.m[2][3] = -pOriginalBsp->m_WorldTranslation.z;

	Mat_Identity(&forwardTranslation);
	forwardTranslation.m[0][3] = pOriginalBsp->m_WorldTranslation.x + relativePosition.x;
	forwardTranslation.m[1][3] = pOriginalBsp->m_WorldTranslation.y + relativePosition.y;
	forwardTranslation.m[2][3] = pOriginalBsp->m_WorldTranslation.z + relativePosition.z;

	quat_ConvertToMatrix((float *)&pInstance->m_Object.m_Rotation, rotation.m);
	MatMul(&intermediate, &forwardTranslation, &rotation);
	MatMul(&pInstance->m_Transform, &intermediate, &backTranslation);

	// For the inverse rigid transform, transpose the rotation and invert both translations.
	backTranslation.m[0][3] = -backTranslation.m[0][3];
	backTranslation.m[1][3] = -backTranslation.m[1][3];
	backTranslation.m[2][3] = -backTranslation.m[2][3];
	forwardTranslation.m[0][3] = -forwardTranslation.m[0][3];
	forwardTranslation.m[1][3] = -forwardTranslation.m[1][3];
	forwardTranslation.m[2][3] = -forwardTranslation.m[2][3];
	MatTranspose3x3(&rotation);
	MatMul(&intermediate, &backTranslation, &rotation);
	MatMul(&pInstance->m_BackTransform, &intermediate, &forwardTranslation);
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
