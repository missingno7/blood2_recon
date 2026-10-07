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
// homogeneous helper because of a protected cross-TU float-constant binding conflict.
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

