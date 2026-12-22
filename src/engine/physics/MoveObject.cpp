// MoveObject.cpp -- object movement: MoveObject, collision response between objects (boxes, WorldModels,
// containers), dimension changes and WorldModel rotation. Compiled into Server.dll and (the client's local
// server and client-side movement) Client.exe.
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\Shared\MoveObject.cpp (ASSERT path in the Shogo 2.2 beta debug server.dll;
//   MoveObject.h is its header there). Blood II 2.1 Server.dll 0x15b03..0x18505 (link order: model_ops.cpp <
//   MoveObject.cpp < NetMgr.cpp, whose static initializer is 0x18506).
// Seed: AVP2-Reconstructed src/shared/moveobject.cpp (LT2.2 Talon; licence status: see the seeded unit's
//   seed.json), back-evolved to LithTech 1.0: no world tree (objects are found through the BSP's FastNode
//   tree), C-style DObject / WorldModelInstance_t, CollideRequest without the world object, no sphere physics,
//   no stair-step restart, CheckIntersectOnMovement decides solidity itself, RotateWorldModel has no
//   collision switch and does not mark the WorldModel as moving.
// Statement order and structure: the Shogo 2.2 beta debug server.dll (unoptimized; same file, slightly older:
//   no collision-info stacking, no bCollision out parameter), then Client.exe (/O2) where it differs.
// Names: Shogo Linux server.dll symbols (function names and parameter types: DetachObjectStanding,
//   DetachObjectsStandingOn, SetObjectStanding, RetransformWorldModel, SetObjectBoundingBox,
//   SetupWorldModelDims, InitialWorldModelRotate, MoveObject, CollideAgainstWorld, DoBoxesIntersect,
//   DoObjectsIntersect, CollideAgainstObjects, GetMovementBox, MaybeCollide, DoNonsolidCollision,
//   DoSolidWMCollision, DoSolidBBoxCollision, GetSmallestPushaway, CheckIntersectOnMovement, IsWorldModel,
//   FindObjectsInMovement, ChangeObjectDimensions, GrowDim, RotateWorldModel, MaybeCollideWorldModel,
//   RecurseAndCollideWorldModel, IsPhysical, IsServerObject, MoveState::SetupCall/Inherit/SetupBP,
//   CollideWithWorld, DoesBoxIntersectBSP, DoInterObjectCollisionResponse); locals and the remaining names:
//   AVP2 (A) or OURS.
// LT1 vs the seed: the MoveAbstract parameters are typed SMoveAbstract here (the engine strand has no
//   abstract base class; the calls are virtual either way).
//   Vector copies are VEC_COPY wherever the image copies member-wise and struct assignments where it uses
//   movsd (per function). The inline functions are the ones the Shogo Linux build defers as inline
//   (SetObjectBoundingBox, CollideAgainstWorld, DoObjectsIntersect, DoNonsolidCollision, GetMovementBox,
//   MaybeCollide, DoSolidWMCollision, DoSolidBBoxCollision, CheckIntersectOnMovement, IsWorldModel); Client.exe
//   (/O2) inlines them where VC5's budget allows, Server.dll (/O1) keeps out-of-line copies after the first user.

// OURS: inferred CRT order follows released basedefs_de.h and basetypes_de.h.
// The two sqrt calls in CollideAgainstObjects depend on this order in VC5 /O1.
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <assert.h>
#include "servermgr_lt1.h"
#define __LT1_MOVE_MEMBERS__		// OURS: selects the MoveState members this file uses (moveobject.h)
#include "moveobject.h"
#include "counter.h"
#include "quat_lt1.h"
#include "physics_lt.h"		// OURS: TU-context hypothesis (released AppHeaders PhysicsLT interface; the original include list
							// is unknown -- this header reproduces the declaration context several functions need)

// OURS: missing transitive memory-interface context hypothesis;
// Jupiter bdefs.h includes de_memory.h, unlike the reduced LT1 reconstruction.
#include "de_memory.h"

// OURS: float specialization body follows the released AppHeaders/DVector.h _CVector<T>::Norm implementation.
// The TU-local specialization is a code-generation-context hypothesis; whether the original TU had an explicit
// specialization is unknown. This body is called by MoveObject.cpp vector Norm uses.
template<> inline void _CVector<float>::Norm(float nVal)
{
    float inv;
    float mag = Mag();

    if(mag == 0.0f)
        return;

    inv = nVal / mag;
    x = x * inv;
    y = y * inv;
    z = z * inv;
}


// ---------------------------------------------------------------------------------------------
// Views (OURS) of the world structures this file reads; offsets  from this file's code.
// The movement code follows the BSP and fast-node links without reading polygons or leaves.
// ---------------------------------------------------------------------------------------------
struct FastNode_t;
struct Node_t
{
    DDWORD          m_Flags;            // +0x00 (8 after loading)
    void            *m_pPoly;           // +0x04 WorldPoly_t
    DPlane          *m_pPlane;          // +0x08
    D_WORD          m_PlaneType;        // +0x0c 0..5 = +x, -x, +y, -y, +z, -z; 6 = any
    D_WORD          m_Unknown0E;
    void            *m_pLeaf;           // +0x10 Leaf_t
    struct WorldBsp_t *m_pWorldBsp;     // +0x14
    DVector         m_Center;           // +0x18
    float           m_Radius;           // +0x24
    struct FastNode_t *m_pFastNode;     // +0x28
    struct Node_t   *m_Sides[2];        // +0x2c
};
#define NF_IN		1
#define NF_OUT		2
#define NF_SPLITS	8			// OURS: name (set on every node by the loader, not on the leaf dummies)

struct FastNode_t
{
    DLink           m_Objects;          // +0x00
    struct Node_t   *m_pNode;           // +0x0c
    struct FastNode_t *m_Sides[2];      // +0x10
};

struct MOWorldBsp					// WorldBsp_t
{
	BYTE		m_Unk_00[0x48];
	FastNode_t	*m_FastRoot;		// +0x48
	BYTE		m_Unk_4C[0xd8 - 0x4c];
	DObject		*m_WorldObjects[2];	// +0xd8 indexed by MoveState::m_bServer (+0xdc: the server's)
};
#define MOBSP(pBsp)	((MOWorldBsp*)(pBsp))

#include "collision_lt1.h"

void	obj_SetupWorldModelTransform(WorldModelInstance_t *pWorldModel);		// 0x838a (S)
void	w_TransformWorldModel(WorldModelInstance_t *pWorldModel, DMatrix *pTransform);	// 0x7b5d (S)

#define CF_POSITION			(1<<1)		// (A)
#define CF_TELEPORT			(1<<9)		// (A)

#define MAX_CREAL			1e37		// OURS: name
#define MAX_CARRIED_OBJECTS			32
#define MAX_FOUND_OBJECTS	100			// OURS: name
#define MAX_OBJECT_COLLISIONS	10		// OURS: name
#define MAX_WM_OBJECTS		32			// OURS: name

// Inline helpers (Shogo Linux names; defined with the object headers there).
// OURS: original identity conversion helper, Shogo Linux ToWorldModel at 0xa60c4.
inline WorldModelInstance_t *ToWorldModel(DObject *pObj)
{
    return (WorldModelInstance_t*)pObj;
}

inline DDWORD IsPhysical(DDWORD flags)			{return flags & (FLAG_SOLID|FLAG_TOUCH_NOTIFY);}
inline BOOL IsServerObject(DObject *pObj)		{return pObj->sd != NULL;}


inline BOOL CollideAgainstWorld(MoveState *pState, WorldBsp *pWorldBsp, DObject *pObj,
	DVector &P0, DVector &P1, BOOL bSlide, BOOL bNotify);
BOOL DoBoxesIntersect(DVector &min1, DVector &max1, DVector &min2, DVector &max2, float fTolerance);
inline BOOL DoObjectsIntersect(DObject *pObj1, DObject *pObj2,
	DVector *pObj1MinBox, DVector *pObj1MaxBox, DVector *pObj2MinBox, DVector *pObj2MaxBox,
	float boxTolerance, BOOL *bWorldModel);
void CollideAgainstObjects(MoveState *pState, DVector &startPos, DVector &destPos);
inline void GetMovementBox(DVector *pvMoveMin, DVector *pvMoveMax, DVector *pvDeltaPos, DVector *pMinBox, DVector *pMaxBox);
inline BOOL MaybeCollide(MoveState *pState, DObject *pTestObj);
inline void DoNonsolidCollision(SMoveAbstract *pAbstract, DObject *pObj1, DObject *pObj2);
inline BOOL DoSolidWMCollision(MoveState *pState, DObject *pTestObj, DVector &startPos, DVector &destPos, BOOL bNotify, BOOL &bCollision);
inline BOOL DoSolidBBoxCollision(MoveState *pState, DObject *pTestObj, DVector &startPos, DVector &destPos);
void GetSmallestPushaway(DVector &moverMin, DVector &moverMax, DVector &blockerMin, DVector &blockerMax,
	DVector &pushAmount, int &pushPlane);
inline BOOL CheckIntersectOnMovement(MoveState *pState, DObject *pTestObj);
inline BOOL IsWorldModel(DObject *pObj1, DObject *pObj2);
void FindObjectsInMovement(MoveState *pState, FastNode_t *pNode, DObject **pList, int &nObjects);
void GrowDim(MoveState *pState, int nDim, float &newDim);
void MaybeCollideWorldModel(MoveState *pState, DObject *pTestObj);
void RecurseAndCollideWorldModel(MoveState *pState, FastNode_t *pNode);


DDWORD g_MoveObjectTicks;		// Server.dll 0x4f050 (A)
DDWORD g_nMoveObjectCalls;		// Server.dll 0x4f054 (A)


struct StartPosInfo
{
	DObject		*m_pObj;
	DVector		m_vRelPos;
};


static DVector g_PushPlanes[6] =	// Server.dll 0x4f058 (A)
{
	DVector(1.0f, 0.0f, 0.0f),
	DVector(-1.0f, 0.0f, 0.0f),
	DVector(0.0f, 1.0f, 0.0f),
	DVector(0.0f, -1.0f, 0.0f),
	DVector(0.0f, 0.0f, 1.0f),
	DVector(0.0f, 0.0f, -1.0f)
};


// Detaches the object from whatever it was standing on.
void DetachObjectStanding(DObject *pObj)
{
	if(pObj->m_pStandingOn)
	{
		dl_Remove(&pObj->m_StandingOnLink);
		pObj->m_pStandingOn = NULL;
	}

	pObj->m_pNodeStandingOn = NULL;
}

void DetachObjectsStandingOn(DObject *pObj)
{
	DLink *pCur, *pNext;
	DObject *pStandingObj;

	pCur = pObj->m_ObjectsStandingOn.m_pNext;
	while(pCur != &pObj->m_ObjectsStandingOn)
	{
		pNext = pCur->m_pNext;

		pStandingObj = (DObject*)pCur->m_pData;
		DetachObjectStanding(pStandingObj);
		pStandingObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;

		pCur = pNext;
	}
}

// Attaches the object to another one (standing on it).
void SetObjectStanding(DObject *pObj, DObject *pStandingOn, Node_t *pNode)
{
	DetachObjectStanding(pObj);

	if(pStandingOn)
	{
		dl_Insert(&pStandingOn->m_ObjectsStandingOn, &pObj->m_StandingOnLink);
	}

	pObj->m_pStandingOn = pStandingOn;
	pObj->m_pNodeStandingOn = pNode;
}


void RetransformWorldModel(WorldModelInstance_t *pWorldModel)
{
	if(pWorldModel->m_pWorldData)
	{
		obj_SetupWorldModelTransform(pWorldModel);
		if(!(pWorldModel->m_Object.m_Flags & FLAG_BOXPHYSICS))
			w_TransformWorldModel(pWorldModel, &pWorldModel->m_Transform);
	}
}


inline void SetObjectBoundingBox(DObject *pObj, BOOL bTransformWorldModel)
{
	VEC_SUB(pObj->m_MinBox, pObj->m_Pos, pObj->m_Dims);
	VEC_ADD(pObj->m_MaxBox, pObj->m_Pos, pObj->m_Dims);

	if(bTransformWorldModel && pObj->HasWorldModel())
	{
		RetransformWorldModel((WorldModelInstance_t*)pObj);
	}
}


void SetupWorldModelDims(WorldModelInstance_t *pInstance, DMatrix *pTransform)
{
	DVector pts[8], minPt, maxPt;
	int i;
	DVector *pPos, *pDims;

	pPos = &pInstance->m_Object.m_Pos;
	pDims = &pInstance->m_Object.m_Dims;

	// Set its intial dims to the unrotated WorldModel dims.
	VEC_SUB(*pDims, pInstance->m_pWorldData->m_pWorldBsp->m_MaxBox, pInstance->m_pWorldData->m_pWorldBsp->m_MinBox);
	VEC_MULSCALAR(*pDims, *pDims, 0.5f);

	VEC_SET(pts[0], pPos->x+pDims->x, pPos->y+pDims->y, pPos->z+pDims->z);
	VEC_SET(pts[1], pPos->x+pDims->x, pPos->y-pDims->y, pPos->z+pDims->z);
	VEC_SET(pts[2], pPos->x+pDims->x, pPos->y+pDims->y, pPos->z-pDims->z);
	VEC_SET(pts[3], pPos->x+pDims->x, pPos->y-pDims->y, pPos->z-pDims->z);

	VEC_SET(pts[4], pPos->x-pDims->x, pPos->y+pDims->y, pPos->z+pDims->z);
	VEC_SET(pts[5], pPos->x-pDims->x, pPos->y-pDims->y, pPos->z+pDims->z);
	VEC_SET(pts[6], pPos->x-pDims->x, pPos->y+pDims->y, pPos->z-pDims->z);
	VEC_SET(pts[7], pPos->x-pDims->x, pPos->y-pDims->y, pPos->z-pDims->z);

	VEC_SET(minPt, (float)MAX_CREAL, (float)MAX_CREAL, (float)MAX_CREAL);
	VEC_SET(maxPt, (float)-MAX_CREAL, (float)-MAX_CREAL, (float)-MAX_CREAL);

	for(i=0; i < 8; i++)
	{
		MatVMul_InPlace_H(pTransform, &pts[i]);
		VEC_MIN(minPt, minPt, pts[i]);
		VEC_MAX(maxPt, maxPt, pts[i]);
	}

	VEC_SUB(*pDims, maxPt, minPt);
	VEC_MULSCALAR(*pDims, *pDims, 0.5f);

	pInstance->m_Object.m_Radius = VEC_MAG(*pDims) + 0.1f;
	pInstance->m_Object.m_TestRadiusSqr = pInstance->m_Object.m_Radius * pInstance->m_Object.m_Radius;
}


void InitialWorldModelRotate(WorldModelInstance_t *pInstance)
{
	obj_SetupWorldModelTransform(pInstance);
	SetupWorldModelDims(pInstance, &pInstance->m_Transform);
	SetObjectBoundingBox(&pInstance->m_Object, TRUE);
}


// pState->m_pObj moves to P1: it collides with objects (pushing or standing on them), then with the
// world, and carries along what stands on it.
// This will move MAX_CARRIED_OBJECTS objects standing on the moving object. If there are more than MAX_CARRIED_OBJECTS, 
// then they won't be moved
void MoveObject(MoveState *pState, DVector P1, DDWORD flags)
{
	DObject *pWasStandingOnObj;
	DObject *pObjOn;
	DVector startPos, newPos, vDelta;
	float fDistSqr;
	DLink *pCur, *pNext;
	StartPosInfo startPosInfo[MAX_CARRIED_OBJECTS];
	int nNumObjectsStanding;
	MoveState moveState;
	CollisionInfo collisionInfo, *pOldCollisionInfo;
	BOOL bWorldModel;

	pState->SetupCall();

	// Don't move again if we're already moving.
	if(pState->m_pObj->m_InternalFlags & IFLAG_MOVING)
	{
		return;
	}

	// Save some work if we can.
	if(pState->m_pAbstract->CanOptimizeObject(pState->m_pObj))
	{
		VEC_COPY(pState->m_pObj->m_Pos, P1);
		return;
	}

	// Don't bother if it isn't really moving.
	VEC_SUB(vDelta, P1, pState->m_pObj->m_Pos);
	if((fDistSqr = VEC_MAGSQR(vDelta)) < 0.0001f)
		return;

	++g_nMoveObjectCalls;
	pState->m_pAbstract->CheckMaxPos(pState, &P1);
	CountAdder cnt(&g_MoveObjectTicks);

	// Stack the collision info so this function is re-entrant
	pOldCollisionInfo = pState->m_pAbstract->GetCollisionInfo();
	pState->m_pAbstract->GetCollisionInfo() = &collisionInfo;
	memset(&collisionInfo, 0, sizeof(CollisionInfo));

	// Break its links to containers / contained objects.
	pState->m_pAbstract->BreakContainerLinks(pState->m_pObj);

	// Set the moving flag so we can't be moved by things we push. 
	// Also set the apply physics flag so we do physics calcs next time around.
	pState->m_pObj->m_InternalFlags |= IFLAG_MOVING | IFLAG_APPLYPHYSICS;

	// If object is teleporting, then it doesn't really need to travel from somewhere...
	if(flags & MO_TELEPORT)
	{
		VEC_COPY(startPos, P1);
	}
	else
	{
		VEC_COPY(startPos, pState->m_pObj->m_Pos);
	}

	// Remember who I'm standing on...
	if(pState->m_pObj->m_pStandingOn && !pState->m_pObj->m_pNodeStandingOn && !(flags & MO_TELEPORT))
	{
		pWasStandingOnObj = pState->m_pObj->m_pStandingOn;
	}
	else
	{
		pWasStandingOnObj = NULL;
	}

	if(flags & MO_MOVESTANDINGONS)
	{
		// Transfer the objects that are on object now, so we can move them later...
		pCur = pState->m_pObj->m_ObjectsStandingOn.m_pNext;
		nNumObjectsStanding = -1;

		while(pCur != &pState->m_pObj->m_ObjectsStandingOn)
		{
			pNext = pCur->m_pNext;
			pObjOn = (DObject*)pCur->m_pData;
			pCur = pNext;

			if(pObjOn->m_Flags & FLAG_DONTFOLLOWSTANDING)
			{
				DetachObjectStanding(pObjOn);
			}
			else
			{
				if(nNumObjectsStanding < MAX_CARRIED_OBJECTS)
				{
					nNumObjectsStanding++;
					startPosInfo[nNumObjectsStanding].m_pObj = pObjOn;
					VEC_SUB(startPosInfo[nNumObjectsStanding].m_vRelPos, pObjOn->m_Pos, pState->m_pObj->m_Pos);
				}
				else
				{
					// Too many...
					DetachObjectStanding(pObjOn);
				}
			}
		}
	}
	else
	{
		DetachObjectsStandingOn(pState->m_pObj);
	}

	// Check collisions with other objects.  We still do this even if teleporting, cuz we need
	// to be put into containers...
	if(IsPhysical(pState->m_pObj->m_Flags) || pState->m_pObj->m_ObjectType == OT_CONTAINER)
	{
		if(!(flags & MO_TELEPORT))
		{
			// Don't move along axes that barely changed.
			if(fabs(vDelta.x) < 0.001f)
				vDelta.x = 0.0f;
			if(fabs(vDelta.y) < 0.001f)
				vDelta.y = 0.0f;
			if(fabs(vDelta.z) < 0.001f)
				vDelta.z = 0.0f;

			VEC_ADD(P1, startPos, vDelta);
		}

		if(flags & MO_DETACHSTANDING)
			DetachObjectStanding(pState->m_pObj);

		// Set curPos to the destination .. it'll be modified below.
		VEC_COPY(pState->m_pObj->m_Pos, P1);

		// Reset its bounding box coordinates to reflect the test position.
		SetObjectBoundingBox(pState->m_pObj, TRUE);

		// Collide it with other objects.
		CollideAgainstObjects(pState, startPos, pState->m_pObj->m_Pos);
	}
	else
	{
		VEC_COPY(pState->m_pObj->m_Pos, P1);
	}

	// Collide it with the world.
	if(!(flags & MO_TELEPORT) && !(flags & MO_GOTHRUWORLD))
	{
		CollideAgainstWorld(pState, pState->m_pWorldBsp, pState->m_pObj, startPos, pState->m_pObj->m_Pos,
			!(pState->m_pObj->m_Flags & FLAG_NOSLIDING), TRUE);
	}

		// Set their final new bounding box coordinates..
	SetObjectBoundingBox(pState->m_pObj, TRUE);

	// Done moving it around...
	obj_AddNodeObjToBsp(pState->m_pWorldBsp, pState->m_pObj, &pState->m_pObj->m_Pos, pState->m_pObj->m_Radius);

	if(flags & MO_MOVESTANDINGONS)
	{
		// Offset everyone that was standing on us by the same amount.
		while(nNumObjectsStanding >= 0)
		{
			pObjOn = startPosInfo[nNumObjectsStanding].m_pObj;
			VEC_ADD(newPos, pState->m_pObj->m_Pos, startPosInfo[nNumObjectsStanding].m_vRelPos);
			
			moveState.Inherit(pState, pObjOn);
			MoveObject(&moveState, newPos, 
				MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS|(flags & MO_TELEPORT));

			// Only reset the object to be standing on us if it's still near...
			if(DoBoxesIntersect(pObjOn->m_MinBox, pObjOn->m_MaxBox, 
			pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox, -(1.0f/100.0f)))
		{
				SetObjectStanding(pObjOn, pState->m_pObj, NULL); // It's still standing on me...
			}
			
			nNumObjectsStanding--;
		}
	}

	if(pWasStandingOnObj && !pWasStandingOnObj->HasWorldModel())
	{
		if(DoObjectsIntersect(pWasStandingOnObj, pState->m_pObj, &pWasStandingOnObj->m_MinBox, 
		&pWasStandingOnObj->m_MaxBox, &pState->m_pObj->m_MinBox, &pState->m_pObj->m_MaxBox, 
		-(1.0f/100.0f), &bWorldModel))
	{
			SetObjectStanding(pState->m_pObj, pWasStandingOnObj, NULL);
		}
	}

	// We're done moving.
	pState->m_pObj->m_InternalFlags &= ~IFLAG_MOVING;

	// Set its change flag.
	if(flags & MO_SETCHANGEFLAG)
	{
		pState->m_pAbstract->SetObjectChangeFlags(pState->m_pObj, CF_POSITION);

		if(flags & MO_TELEPORT)
			pState->m_pAbstract->SetObjectChangeFlags(pState->m_pObj, CF_TELEPORT);
	}
	
	pState->m_pAbstract->MoveAttachments(pState);

	pState->m_pAbstract->GetCollisionInfo() = pOldCollisionInfo;
}


// Moves pObj from P0 to P1 through pWorldBsp (the main world or a WorldModel's BSP).  P1 returns where it
// ended up.  bNotify also updates the object (standing on, touch notification, velocity).
inline BOOL CollideAgainstWorld(MoveState *pState, WorldBsp *pWorldBsp, DObject *pObj,
	DVector &P0, DVector &P1, BOOL bSlide, BOOL bNotify)
{
	CollideRequest request;
	CollideInfo info;
	float velMagSqr;

	if(pObj->m_Flags & FLAG_GOTHRUWORLD)
		return FALSE;

	request.m_pAbstract		= pState->m_pAbstract;
	request.m_bServer		= pState->m_bServer;
	request.m_pCollisionInfo = pState->m_pAbstract->GetCollisionInfo();
	request.m_pWorld		= pWorldBsp;
	VEC_COPY(request.m_OriginalPos, P0);
	VEC_COPY(request.m_NewPos, P1);
	VEC_COPY(request.m_Dims, pObj->m_Dims);
	request.m_bStairStep	= !!(pObj->m_Flags & FLAG_STAIRSTEP);
	request.m_pObject		= pObj;
	request.m_bSlide		= bSlide;
	CollideWithWorld(&request, &info);

	VEC_COPY(P1, info.m_FinalPos);

	if(bNotify)
	{
		if(info.m_pStandingOn)
		{
			SetObjectStanding(pObj, MOBSP(info.m_pStandingOn->m_pWorldBsp)->m_WorldObjects[pState->m_bServer],
				info.m_pStandingOn);
		}

		if(info.m_nHits > 0)
		{
			SetObjectBoundingBox(pObj, TRUE);

			velMagSqr = info.m_vForce.MagSqr();
			if(velMagSqr >= pObj->m_ForceIgnoreLimitSqr)
			{
				pState->m_pAbstract->DoTouchNotify(pObj, (DObject*)pState->m_pAbstract->GetCollisionInfo()->m_hObject,
					info.m_VelOffset, (float)sqrt(velMagSqr));
			}

			VEC_ADD(pObj->m_Velocity, pObj->m_Velocity, info.m_VelOffset);
		}
	}

	return info.m_nHits > 0;
}


//---------------------------------------------------------------------------//
// Do these boxes intersect to within the provided tolerance?
BOOL DoBoxesIntersect(DVector &min1, DVector &max1, DVector &min2, DVector &max2, float fTolerance)
{
	if(	min1.x - max2.x >= -fTolerance || max1.x - min2.x <= fTolerance ||
	min1.y - max2.y >= -fTolerance || max1.y - min2.y <= fTolerance ||
	min1.z - max2.z >= -fTolerance || max1.z - min2.z <= fTolerance )
{
		return FALSE;
	}
	else
	{
		return TRUE;
	}
}


// Determines if the two objects intersect.  Sets bWorldModel to TRUE if one of them is a WorldModel.
inline BOOL DoObjectsIntersect(DObject *pObj1, DObject *pObj2,
	DVector *pObj1MinBox, DVector *pObj1MaxBox, DVector *pObj2MinBox, DVector *pObj2MaxBox,
	float boxTolerance, BOOL *bWorldModel)
{
	WorldModelInstance_t *pWorldModel;
	DVector *pOtherMinBox, *pOtherMaxBox;

	if(!DoBoxesIntersect(*pObj1MinBox, *pObj1MaxBox, *pObj2MinBox, *pObj2MaxBox, boxTolerance))
		return FALSE;

	// If either of them is a WorldModel, do a more extensive test.
	pWorldModel = NULL;
	if(pObj1->HasWorldModel() && !(pObj1->m_Flags & FLAG_BOXPHYSICS))
	{
		pWorldModel = ToWorldModel(pObj1);
		pOtherMinBox = pObj2MinBox;
		pOtherMaxBox = pObj2MaxBox;
	}
	else if(pObj2->HasWorldModel() && !(pObj2->m_Flags & FLAG_BOXPHYSICS))
	{
		pWorldModel = ToWorldModel(pObj2);
		pOtherMinBox = pObj1MinBox;
		pOtherMaxBox = pObj1MaxBox;
	}

	// Ok, one of them was a WorldModel, figure out if they really touch.
	if(pWorldModel)
	{
		*bWorldModel = TRUE;

		if(DoesBoxIntersectBSP(pWorldModel->m_pWorldData->m_pWorldBsp->m_RootNode, pOtherMinBox, pOtherMaxBox))
		{
			return TRUE;
		}
		else
		{
			return FALSE;
		}
	}
	else
	{
		*bWorldModel = FALSE;
		return TRUE;
	}
}


// Collides the moving object with the objects along its movement.
void CollideAgainstObjects(MoveState *pState, DVector &startPos, DVector &destPos)
{
	DObject *objectList[MAX_FOUND_OBJECTS];
	DObject **pObjects;
	int nObjects;
	DObject *pLastObjects[2];
	int i, nCollisions;
	DObject *pTestObj;

	pState->m_pStartPos = &startPos;
	pState->m_vDestPos = destPos;
	pState->m_vDeltaPos = destPos - startPos;
	pState->m_vMoveCenter = startPos + pState->m_vDeltaPos * 0.5f;
	pState->m_fMoveRadius = VEC_MAG(pState->m_pObj->m_Dims) + (0.5f * VEC_MAG(pState->m_vDeltaPos));

	GetMovementBox(&pState->m_vMoveMin, &pState->m_vMoveMax, &pState->m_vDeltaPos,
		&pState->m_pObj->m_MinBox, &pState->m_pObj->m_MaxBox);

	if(pState->m_CustomTestObjects)
	{
		pObjects = pState->m_CustomTestObjects;
		nObjects = pState->m_nCustomTestObjects;
	}
	else
	{
		pObjects = objectList;
		FindObjectsInMovement(pState, MOBSP(pState->m_pWorldBsp)->m_FastRoot, pObjects, nObjects);
	}

	pLastObjects[0] = pLastObjects[1] = NULL;
	for(i=nObjects-1, nCollisions=0; i >= 0 && nCollisions < MAX_OBJECT_COLLISIONS; i--)
	{
		pTestObj = pObjects[i];
		if(MaybeCollide(pState, pTestObj))
		{
			// Don't bounce between two objects forever.
			if(pTestObj == pLastObjects[0] || pTestObj == pLastObjects[1])
				break;

			pLastObjects[nCollisions & 1] = pTestObj;
			SetObjectBoundingBox(pState->m_pObj, TRUE);

			// Start over with the new movement.
			i = nObjects;
			nCollisions++;
			pState->m_vDestPos = pState->m_pObj->m_Pos;
			pState->m_vDeltaPos = pState->m_vDestPos - startPos;
		}
	}
}


inline void GetMovementBox(DVector *pvMoveMin, DVector *pvMoveMax, DVector *pvDeltaPos, DVector *pMinBox, DVector *pMaxBox)
{
	VEC_COPY(*pvMoveMin, *pMinBox);
	VEC_COPY(*pvMoveMax, *pMaxBox);

	if( pvDeltaPos->x > 0.0f )
	{
		pvMoveMin->x -= pvDeltaPos->x;
	}
	else if( pvDeltaPos->x < 0.0f )
	{
		pvMoveMax->x -= pvDeltaPos->x;
	}
	if( pvDeltaPos->y > 0.0f )
	{
		pvMoveMin->y -= pvDeltaPos->y;
	}
	else if( pvDeltaPos->y < 0.0f )
	{
		pvMoveMax->y -= pvDeltaPos->y;
	}
	if( pvDeltaPos->z > 0.0f )
	{
		pvMoveMin->z -= pvDeltaPos->z;
	}
	else if( pvDeltaPos->z < 0.0f )
	{
		pvMoveMax->z -= pvDeltaPos->z;
	}
}


// Collides the mover with one object.  Returns TRUE if the mover was stopped.
inline BOOL MaybeCollide(MoveState *pState, DObject *pTestObj)
{
	BOOL bWorldModel, bCollision, bRet, bPushAway;

	// Don't move objects that are already moving.
	if(pTestObj->m_InternalFlags & IFLAG_MOVING)
		return FALSE;

	// If it moves further than its size, check along the whole movement so it can't tunnel.
	if(pState->m_pObj->m_Dims.x < fabs(pState->m_vDeltaPos.x) ||
	pState->m_pObj->m_Dims.y < fabs(pState->m_vDeltaPos.y) ||
	pState->m_pObj->m_Dims.z < fabs(pState->m_vDeltaPos.z))
{
		return CheckIntersectOnMovement(pState, pTestObj);
	}

	// Make sure the objects actually intersect before we do any collision and movement...
	if(DoObjectsIntersect(pState->m_pObj, pTestObj, &pState->m_pObj->m_MinBox, &pState->m_pObj->m_MaxBox,
	&pTestObj->m_MinBox, &pTestObj->m_MaxBox, 0.0f, &bWorldModel))
{
		// Possibly push them away from eachother.
		bPushAway = (pTestObj->m_Flags & FLAG_SOLID) && (pState->m_pObj->m_Flags & FLAG_SOLID);
		if(bPushAway)
		{
			if(bWorldModel)
			{
				bRet = DoSolidWMCollision(pState, pTestObj, *pState->m_pStartPos, pState->m_vDestPos,
					TRUE, bCollision);
				if(bRet)
					pState->m_pObj->m_Pos = pState->m_vDestPos;
				return bRet;
			}
			else
			{
				bRet = DoSolidBBoxCollision(pState, pTestObj, *pState->m_pStartPos, pState->m_vDestPos);
				if(bRet)
					pState->m_pObj->m_Pos = pState->m_vDestPos;
				return bRet;
			}
		}
		else
		{
			// Notify the objects.
			DoNonsolidCollision(pState->m_pAbstract, pTestObj, pState->m_pObj);
			return FALSE; // Nothing moved.
		}
	}

	return FALSE;
}


// Process a non-solid collision.
inline void DoNonsolidCollision(SMoveAbstract *pAbstract, DObject *pObj1, DObject *pObj2)
{
	DVector zeroVec;
	CollisionInfo *pInfo;

	pInfo = pAbstract->GetCollisionInfo();
	VEC_INIT(pInfo->m_Plane.m_Normal);
	pInfo->m_Plane.m_Dist = 0.0f;
	pInfo->m_hPoly = 0;

	zeroVec.Init(0.0f, 0.0f, 0.0f);

	// Touch notification.
	if(pObj1->m_Flags & FLAG_TOUCH_NOTIFY)
		pAbstract->DoTouchNotify(pObj1, pObj2, zeroVec, 0.0f);

	if(pObj2->m_Flags & FLAG_TOUCH_NOTIFY)
		pAbstract->DoTouchNotify(pObj2, pObj1, zeroVec, 0.0f);

	// Containers.
	if(pObj1->m_ObjectType == OT_CONTAINER)
		pAbstract->PutObjectInContainer(pObj2, pObj1);

	if(pObj2->m_ObjectType == OT_CONTAINER)
		pAbstract->PutObjectInContainer(pObj1, pObj2);
}


inline BOOL DoSolidWMCollision(MoveState *pState, DObject *pTestObj, DVector &startPos, DVector &destPos, BOOL bNotify, BOOL &bCollision)
{
	DVector pos1, pos2, vecTo, vDir;
	BOOL bWorldModel;
	MoveState moveState;
	DVector minBox, maxBox;

	bCollision = FALSE;

	// Worldmodel moving into an object...
	// Collide the object, moving backwards by the model's movement (pos1 to pos2), against the model's BSP.
	if(pState->m_pObj->HasWorldModel())
	{
		// pInputObj is pushing pTestObj.
		pos2 = pTestObj->m_Pos;
		
		vecTo = destPos - startPos;
		pos1 = pos2 + vecTo;
		
		VEC_COPY(vDir, vecTo);
		vDir.Norm(1.0f);
		pos1 += vDir * 0.5f; // Move a little further back.

		// See if the blocker collides with the mover at any point during the move...
		if(CollideAgainstWorld(pState,
		(ToWorldModel(pState->m_pObj))->m_pWorldData->m_pWorldBsp,
		pTestObj,
		pos1,
		pos2, 
		!(pState->m_pObj->m_Flags & FLAG_NOSLIDING),
		bNotify))
	{
			bCollision = TRUE;

			if(pState->m_pAbstract->ShouldPushObject(pState, pState->m_pObj, pTestObj))
			{
				// There is a collision, so move the blocker to its new position...
				moveState.Inherit(pState, pTestObj);
				MoveObject(&moveState, pos2, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

				// If they're still intersecting, go to the below area where the pusher is stopped
				// by the blocker.  Only consider it crushing if there is significant penetration, otherwise
				// it's just date-crushing.
				minBox = pTestObj->m_MinBox;
				minBox.x += 0.1f;
				minBox.y += 0.1f;
				minBox.z += 0.1f;
				
				maxBox = pTestObj->m_MaxBox;
				maxBox.x -= 0.1f;
				maxBox.y -= 0.1f;
				maxBox.z -= 0.1f;

				if(!DoObjectsIntersect(pState->m_pObj, pTestObj,
				&pState->m_pObj->m_MinBox, &pState->m_pObj->m_MaxBox, 
				&minBox, &maxBox, 0.1f, &bWorldModel))
			{
					// Mover wasn't blocked...
					return FALSE;
				}

				// Still intersecting.. send a crush message to pTestObj.
				pState->m_pAbstract->DoCrush(pTestObj, pState->m_pObj);
			}

			// mover had a lower blocking priority or the blocker couldn't be pushed out of the way...

			// Get the amount the worldobject has to move back by...
			VEC_SUB(vecTo, pTestObj->m_Pos, pos2);

			// Move the worldobject back a little...
			VEC_ADD(destPos, destPos, vecTo);

			// Mover was blocked...
			return TRUE;
		}
	}
	// Object moving into a worldmodel...
	else
	{
		// ASSERT in the original (Shogo Mac 0x6b20c, line 423; Jupiter). StdLithDefs.h maps it to assert.
		assert(pTestObj->HasWorldModel());

		VEC_COPY(pos2, destPos);

		// Move the object into the worldobject to see how far it can get...
		if(CollideAgainstWorld(pState, 
		(ToWorldModel(pTestObj))->m_pWorldData->m_pWorldBsp,
		pState->m_pObj,
		startPos, pos2, 
		!(pState->m_pObj->m_Flags & FLAG_NOSLIDING),
		bNotify))
	{
			// There was a hit...
			bCollision = TRUE;

			if(pState->m_pAbstract->ShouldPushObject(pState, pState->m_pObj, pTestObj))
			{
				VEC_SUB(vecTo, destPos, pos2);
				VEC_ADD(pos1, pTestObj->m_Pos, vecTo);

				// There is a collision, so move the blocker to its new position...
				moveState.Inherit(pState, pTestObj);
				MoveObject(&moveState, pos1, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

				minBox = pTestObj->m_MinBox;
				minBox.x += 0.1f;
				minBox.y += 0.1f;
				minBox.z += 0.1f;
				
				maxBox = pTestObj->m_MaxBox;
				maxBox.x -= 0.1f;
				maxBox.y -= 0.1f;
				maxBox.z -= 0.1f;

				// If they're still intersecting, go to the below area where the pusher is stopped
				// by the blocker.  Only consider it crushing if there is significant penetration, otherwise
				// it's just date-crushing.
				if(DoObjectsIntersect(pState->m_pObj, pTestObj,
				&pState->m_pObj->m_MinBox, &pState->m_pObj->m_MaxBox, 
				&minBox, &maxBox, 0.1f, &bWorldModel))
			{
					// Still intersecting.. send a crush message to pTestObj.
					pState->m_pAbstract->DoCrush(pTestObj, pState->m_pObj);

					// Get the amount the mover has to move back by...
					vecTo = pTestObj->m_Pos - pos1;

					// Move the mover back a little...
					destPos += vecTo;

					// Mover blocked...
					return TRUE;
				}
			}
			else
			{
				// If the blocking priority is lower, then collideAgainstWorld finds our final position...
				destPos = pos2;

				// Mover blocked...
				return TRUE;
			}

			// Mover not blocked... (separate from the return at the end: Shogo Mac 0x6b464 and 0x6b46c, Jupiter)
			return FALSE;
		}
	}

	// Mover not blocked...
	return FALSE;
}


inline BOOL DoSolidBBoxCollision(MoveState *pState, DObject *pTestObj, DVector &startPos, DVector &destPos)
{
	DVector pushAmount, pushDest, delta, normal;
	MoveState moveState;
	int pushPlane;
	float planeDist, fDot2, fDot1;

	if((pTestObj->m_Flags & FLAG_NOSLIDING) || (pState->m_pObj->m_Flags & FLAG_NOSLIDING))
	{
		VEC_SUB(delta, destPos, startPos);
	}

	if(pState->m_pAbstract->ShouldPushObject(pState, pState->m_pObj, pTestObj))
	{
		// Push the test object out of the way.
		GetSmallestPushaway(pTestObj->m_MinBox, pTestObj->m_MaxBox, pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox,
			pushAmount, pushPlane);

		// The distance of the face that pushed (the blocker here is the mover).
		// Bug: the even case should read the mover's m_MaxBox, not pTestObj's (Jupiter has the same).
		if(pushPlane & 1)
			planeDist = -pState->m_pObj->m_MinBox[(pushPlane-1) >> 1];
		else
			planeDist = pTestObj->m_MaxBox[pushPlane >> 1];

		if(pushPlane == 2 || pushPlane == 3)
		{
			if(pState->m_pObj->m_Pos.y > pTestObj->m_Pos.y)
			{
				if(destPos.y < startPos.y)
					SetObjectStanding(pState->m_pObj, pTestObj, NULL);
			}
			else
			{
				if(destPos.y > startPos.y)
					SetObjectStanding(pTestObj, pState->m_pObj, NULL);
			}
		}

		if(!(pTestObj->m_Flags & FLAG_NOSLIDING))
		{
			VEC_ADD(pushDest, pTestObj->m_Pos, pushAmount);
		}
		else
		{
			// Not sliding: stop it where the movement line crosses the pushing face.
			fDot2 = -VEC_MAG(pushAmount);
			VEC_DIVSCALAR(normal, pushAmount, -fDot2);
			fDot1 = VEC_DOT(normal, delta) + fDot2;
			VEC_MULSCALAR(pushDest, delta, 1.0f - (-fDot1 / (fDot2 - fDot1)));
			VEC_ADD(pushDest, pushDest, pTestObj->m_Pos);
		}

		moveState.Inherit(pState, pTestObj);
		MoveObject(&moveState, pushDest, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

		DoInterObjectCollisionResponse(pState->m_pAbstract, pTestObj, pState->m_pObj, &g_PushPlanes[pushPlane], planeDist);

		// Still intersecting?  Then it's crushed.
		if(DoBoxesIntersect(pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox, pTestObj->m_MinBox, pTestObj->m_MaxBox, 0.1f))
		{
			pState->m_pAbstract->DoCrush(pTestObj, pState->m_pObj);
		}
		else
		{
			return FALSE;
		}
	}

	// Stop the mover.
	GetSmallestPushaway(pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox, pTestObj->m_MinBox, pTestObj->m_MaxBox,
		pushAmount, pushPlane);

	if(pushPlane & 1)
		planeDist = -pTestObj->m_MinBox[(pushPlane-1) >> 1];
	else
	planeDist = pTestObj->m_MaxBox[pushPlane >> 1];

	if(pushPlane == 2 || pushPlane == 3)
	{
		if(pState->m_pObj->m_Pos.y > pTestObj->m_Pos.y)
		{
			if(destPos.y < startPos.y)
				SetObjectStanding(pState->m_pObj, pTestObj, NULL);
		}
		else
		{
			if(destPos.y > startPos.y)
				SetObjectStanding(pTestObj, pState->m_pObj, NULL);
		}
	}

	if(!(pState->m_pObj->m_Flags & FLAG_NOSLIDING))
	{
		destPos += pushAmount;
	}
	else
	{
		fDot2 = -VEC_MAG(pushAmount);
		VEC_DIVSCALAR(normal, pushAmount, -fDot2);
		fDot1 = fDot2 - VEC_DOT(normal, delta);
		VEC_MULSCALAR(destPos, delta, -fDot1 / (fDot2 - fDot1));
		VEC_ADD(destPos, destPos, startPos);
	}

	DoInterObjectCollisionResponse(pState->m_pAbstract, pState->m_pObj, pTestObj, &g_PushPlanes[pushPlane], planeDist);
	return TRUE;
}


// The smallest single-axis move that takes the mover's box out of the blocker's box.  pushPlane is the
// index into g_PushPlanes of the blocker face it goes to: axis*2, +1 for the face on the minimum side.
void GetSmallestPushaway(DVector &moverMin, DVector &moverMax, DVector &blockerMin, DVector &blockerMax,
	DVector &pushAmount, int &pushPlane)
{
	float smallestDist, testDist;
	int i, smallestDim, curPlane, smallestPlane;

	smallestDim = 0;
	smallestDist = (float)MAX_CREAL;
	curPlane = 0;
	smallestPlane = 0;
	for(i=0; i < 3; i++)
	{
		testDist = blockerMax[i] - moverMin[i];
		if(fabs(testDist) < fabs(smallestDist))
		{
			smallestDist = testDist;
			smallestDim = i;
			smallestPlane = curPlane;
		}
		curPlane++;

		testDist = blockerMin[i] - moverMax[i];
		if(fabs(testDist) < fabs(smallestDist))
		{
			smallestDist = testDist;
			smallestDim = i;
			smallestPlane = curPlane;
		}
		curPlane++;
	}

	pushAmount.Init();
	pushAmount[smallestDim] = smallestDist;
	pushPlane = smallestPlane;
}


// Finds the first place along the movement where the mover hits the test object.
inline BOOL CheckIntersectOnMovement(MoveState *pState, DObject *pTestObj)
{
	float t1, t2, tClosest, tFarthest;
	int i, nIterations;
	BOOL bCollide, bMoved, bStopped;
	BOOL bWorldModel, bClosestIsT1, bPushAway;
	DVector vTempDestPos;

	bPushAway = (pTestObj->m_Flags & FLAG_SOLID) && (pState->m_pObj->m_Flags & FLAG_SOLID);

	nIterations = 0;
	bWorldModel = IsWorldModel(pState->m_pObj, pTestObj);

	do
	{
		// Loop over all the planes of the blocker.  Put the position of the mover on the plane and see if the
		// objects collide...
		bMoved = bCollide = bStopped = FALSE;
		for(i = 0; i < 3 && !bCollide; i++)
		{
			// t == 0.0f is the start position.  There should've been no collision at the start position, so
			// start this loop assuming no collisions...
			t1 = t2 = 0.0f;

			// Find parameterized value of movement...
			if(pState->m_vDeltaPos[i] < 0.0f || pState->m_vDeltaPos[i] > 0.0f)
			{
				t1 = (pTestObj->m_MinBox[i] - (*pState->m_pStartPos)[i]) / pState->m_vDeltaPos[i];
				t1 = DCLAMP(t1, 0.0f, 1.0f);
				t2 = (pTestObj->m_MaxBox[i] - (*pState->m_pStartPos)[i]) / pState->m_vDeltaPos[i];
				t2 = DCLAMP(t2, 0.0f, 1.0f);
			}

			if(t1 < t2)
			{
				bClosestIsT1 = TRUE;
				tClosest = t1;
				tFarthest = t2;
			}
			else
			{
				bClosestIsT1 = FALSE;
				tClosest = t2;
				tFarthest = t1;
			}

			// Check if the parameterized value is within range...
			if(0.0f < tClosest || bWorldModel)
			{
				// Check for collisions at this plane if non-solid or if we are moving toward the test object's
				// minimum plane...
				if(!bPushAway || (bClosestIsT1 && pState->m_vDeltaPos[i] > 0.0f) || (!bClosestIsT1 && pState->m_vDeltaPos[i] < 0.0f))
				{
					bMoved = TRUE;
					VEC_LERP(pState->m_pObj->m_Pos, *pState->m_pStartPos, pState->m_vDestPos, tClosest);
					SetObjectBoundingBox(pState->m_pObj, TRUE);

					if(DoBoxesIntersect(pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox,
					pTestObj->m_MinBox, pTestObj->m_MaxBox, (1.0f/100.0f)))
				{
						bCollide = TRUE;
					}
				}
			}

			// Check if the parameterized value is within range...
			// Check this position if it's closer to the starting position...
			if(!bCollide && (0.0f < tFarthest || bWorldModel))
			{
				// Check for collisions at this plane if non-solid or if we are moving toward the test object's
				// maximum plane...
				if(!bPushAway || (bClosestIsT1 && pState->m_vDeltaPos[i] < 0.0f) || (!bClosestIsT1 && pState->m_vDeltaPos[i] > 0.0f))
				{
					bMoved = TRUE;
					VEC_LERP(pState->m_pObj->m_Pos, *pState->m_pStartPos, pState->m_vDestPos, tFarthest);
					SetObjectBoundingBox(pState->m_pObj, TRUE);

					if(DoBoxesIntersect(pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox,
					pTestObj->m_MinBox, pTestObj->m_MaxBox, (1.0f/100.0f)))
				{
						bCollide = TRUE;
					}
				}
			}

			if(bMoved && !bCollide)
			{
				bMoved = FALSE;

				// Reset the position to the end of the movement...
				VEC_ADD(pState->m_pObj->m_Pos, *pState->m_pStartPos, pState->m_vDeltaPos);
				SetObjectBoundingBox(pState->m_pObj, TRUE);
			}
		}

		if(bCollide)
		{
			// Possibly push them away from each other.
			if(bPushAway)
			{
				// World model physics does complete movement volume collisions, so put the input object at the
				// destination.  No tunneling is possible...
				if(bWorldModel)
				{
					VEC_COPY(pState->m_pObj->m_Pos, pState->m_vDestPos);
					SetObjectBoundingBox(pState->m_pObj, TRUE);

					bStopped = DoSolidWMCollision(pState, pTestObj, *pState->m_pStartPos,
						pState->m_vDestPos, TRUE, bCollide);

					if(bStopped)
					{
						VEC_COPY(pState->m_pObj->m_Pos, pState->m_vDestPos);
						SetObjectBoundingBox(pState->m_pObj, TRUE);
					}
				}
				else
				{
					bStopped = DoSolidBBoxCollision(pState, pTestObj, *pState->m_pStartPos, pState->m_pObj->m_Pos);
				}
			}
			else
			{
				// If we've got a world model, make sure we really hit it.
				bStopped = TRUE;
				if(bWorldModel)
				{
					// We have to copy destpos into a temp variable, cuz CollideAgainstWorld will
					// change it...
					VEC_COPY(vTempDestPos, pState->m_vDestPos);

					if(pTestObj->HasWorldModel() && !(pTestObj->m_Flags & FLAG_BOXPHYSICS))
					{
						bStopped = CollideAgainstWorld(pState,
							(ToWorldModel(pTestObj))->m_pWorldData->m_pWorldBsp,
							pState->m_pObj, *pState->m_pStartPos, vTempDestPos,
							FALSE, FALSE);
					}
					else if(pState->m_pObj->HasWorldModel() && !(pState->m_pObj->m_Flags & FLAG_BOXPHYSICS))
					{
						bStopped = CollideAgainstWorld(pState,
							(ToWorldModel(pState->m_pObj))->m_pWorldData->m_pWorldBsp,
							pTestObj, *pState->m_pStartPos, vTempDestPos,
							FALSE, FALSE);
					}
				}

				// Notify the objects if they really touch.
				if(bStopped)
				{
					DoNonsolidCollision(pState->m_pAbstract, pTestObj, pState->m_pObj);
					bStopped = FALSE;
				}
			}
		}

		// If we messed with the position of the mover and we weren't stopped by anything, then move us to the end...
		if(bMoved && !bStopped)
		{
			// Reset the position to the end of the movement...
			VEC_ADD(pState->m_pObj->m_Pos, *pState->m_pStartPos, pState->m_vDeltaPos);
			SetObjectBoundingBox(pState->m_pObj, TRUE);
		}

	}
	// Recheck the path for object's that are pushing around other objects...
	while(bPushAway && bCollide && !bStopped && nIterations++ < 10);

	return bStopped;
}


// Is either of them a WorldModel that uses full (BSP) physics?
inline BOOL IsWorldModel(DObject *pObj1, DObject *pObj2)
{
	if(pObj1->HasWorldModel() && !(pObj1->m_Flags & FLAG_BOXPHYSICS))
		return TRUE;

	if(pObj2->HasWorldModel() && !(pObj2->m_Flags & FLAG_BOXPHYSICS))
		return TRUE;

	return FALSE;
}


// Finds the objects whose boxes touch the movement box.
void FindObjectsInMovement(MoveState *pState, FastNode_t *pNode, DObject **pList, int &nObjects)
{
	FastNode_t *nodeStack[1000];
	FastNode_t **pStackPos;
	DLink *pCur;
	DObject *pObj;
	float dist;

	nObjects = 0;
	pStackPos = nodeStack;
	while(1)
	{
		while(pNode->m_pNode->m_Flags & (NF_IN|NF_OUT))
		{
			if(pStackPos == nodeStack)
				return;

			pStackPos--;
			pNode = *pStackPos;
		}

		for(pCur=pNode->m_Objects[pState->m_bServer]; pCur != &pNode->m_Objects; pCur=(*pCur)[pState->m_bServer])
		{
			pObj = (DObject*)pCur->m_pData;
			if(IsServerObject(pObj) != pState->m_bServer)
				break;

			if(pObj == pState->m_pObj)
				continue;

			if(!IsPhysical(pObj->m_Flags) && pObj->m_ObjectType != OT_CONTAINER)
				continue;

			// The client only collides with solid objects.
			if(!pState->m_bServer)
			{
				if((pObj->m_Flags & FLAG_CLIENTNONSOLID) || !(pObj->m_Flags & FLAG_SOLID))
					continue;
			}

			if(!DoBoxesIntersect(pObj->m_MinBox, pObj->m_MaxBox, pState->m_vMoveMin, pState->m_vMoveMax, -1.0f))
				continue;

			pList[nObjects] = pObj;
			nObjects++;
			if(nObjects >= MAX_FOUND_OBJECTS)
				return;
		}

		dist = DIST_TO_PLANE(pState->m_vMoveCenter, *pNode->m_pNode->m_pPlane);
		if(dist < -pState->m_fMoveRadius)
		{
			pNode = pNode->m_Sides[BackSide];
		}
		else if(dist > pState->m_fMoveRadius)
		{
			pNode = pNode->m_Sides[FrontSide];
		}
		else
		{
			*pStackPos = pNode->m_Sides[FrontSide];
			pStackPos++;
			pNode = pNode->m_Sides[BackSide];
		}
	}
}


DRESULT ChangeObjectDimensions(MoveState *pState, DVector &newDims, BOOL bPushObjects, BOOL bTrivialReject)
	{
	DVector vDims, vDiff;
	BOOL bRet;
	DObject *pObj;

	pState->SetupCall();
	pObj = pState->m_pObj;

	// See if the dims didn't change...
	if(bTrivialReject && VEC_DISTSQR(pObj->m_Dims, newDims) < 0.0001f)
		return TRUE;

	if(bPushObjects && (pObj->m_Flags & FLAG_SOLID))
	{
		VEC_COPY(vDims, newDims);

		// Shrink it first, then grow it where it needs to.
		if(pObj->m_Dims.y >= newDims.y)
			pObj->m_Dims.y = newDims.y;
		else
		GrowDim(pState, 1, newDims.y);

		if(pObj->m_Dims.x >= newDims.x)
			pObj->m_Dims.x = newDims.x;
		else
		GrowDim(pState, 0, newDims.x);

		if(pObj->m_Dims.z >= newDims.z)
			pObj->m_Dims.z = newDims.z;
		else
		GrowDim(pState, 2, newDims.z);

		VEC_SUB(vDiff, vDims, pObj->m_Dims);
		if(VEC_MAGSQR(vDiff) < 0.001f)
			bRet = TRUE;
		else
		bRet = FALSE;

		VEC_COPY(newDims, pObj->m_Dims);
	}
	else
	{
		pObj->m_Dims = newDims;
		bRet = TRUE;
	}

	pObj->m_Radius = pObj->m_Dims.Mag() + 0.5f;
	pObj->m_TestRadiusSqr = pObj->m_Dims.Dot(pObj->m_Dims);

	DetachObjectStanding(pObj);
	SetObjectBoundingBox(pObj, TRUE);

	obj_AddNodeObjToBsp(pState->m_pWorldBsp, pObj, &pObj->m_Pos, pObj->m_Radius);
	return bRet;
}


// Grows one half-dimension (nDim 0..2) by moving the object to both sides to find the room there is,
// then centring it in that range.
void GrowDim(MoveState *pState, int nDim, float &newDim)
{
	MoveState moveState;
	DVector vNewPos, vTemp;
	float fDiff, fOldPos, fLow, fHigh, fHalfFreeRange; // OURS: the name fHalfFreeRange. A separate local, not fDiff (Shogo debug 0x38943).
	DObject *pObj;

	pObj = pState->m_pObj;

	// Find the amount to grow...
	fDiff = newDim - pObj->m_Dims[nDim];

	// Get original position...
	VEC_COPY(vNewPos, pObj->m_Pos);
	fOldPos = vNewPos[nDim];

	// Move the object in negative dir...
	vNewPos[nDim] -= fDiff;
	moveState.SetupBP(pState->m_pWorldBsp, pState->m_pAbstract, pObj);
	MoveObject(&moveState, vNewPos, MO_DETACHSTANDING);

	// Remember where we ended up
	VEC_COPY(vTemp, pObj->m_Pos);
	fLow = vTemp[nDim];

	// Move the object in positive dir...
	VEC_COPY(vNewPos, pObj->m_Pos);
	vNewPos[nDim] += fDiff * 2.0f;
	MoveObject(&moveState, vNewPos, MO_DETACHSTANDING);

	// Remember where we ended up
	VEC_COPY(vTemp, pObj->m_Pos);
	fHigh = vTemp[nDim];

	if(fOldPos + fDiff > fHigh)
	{
		if(fOldPos - fDiff < fLow)
		{
			VEC_COPY(vNewPos, pObj->m_Pos);
			fHalfFreeRange = (fHigh - fLow) * 0.5f;
			vNewPos[nDim] -= fHalfFreeRange;
		}
		else
		{
			// Move it back down and see where it stops.
			VEC_COPY(vNewPos, pObj->m_Pos);
			vNewPos[nDim] -= fDiff * 2.0f;
			MoveObject(&moveState, vNewPos, MO_DETACHSTANDING);

			VEC_COPY(vTemp, pObj->m_Pos);
			fLow = vTemp[nDim];
			VEC_COPY(vNewPos, pObj->m_Pos);
			fHalfFreeRange = (fHigh - fLow) * 0.5f;
			vNewPos[nDim] += fHalfFreeRange;
		}
	}
	else
	{
		VEC_COPY(vNewPos, pObj->m_Pos);
		fHalfFreeRange = (fHigh - fLow) * 0.5f;
		vNewPos[nDim] -= fHalfFreeRange;
	}

	// Center object...
	MoveObject(&moveState, vNewPos, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

	// Set the dim...
	pObj->m_Dims[nDim] += fHalfFreeRange;
}


// Rotates the world model and moves objects out of the way.
void RotateWorldModel(MoveState *pState, DRotation *pRotation)
{
	DMatrix temp, backTrans, backRot, forwardRot, forwardTrans;
	DVector newPos;
	MoveState moveState;
	WorldModelInstance_t *pObj;
	DLink *pCur, *pNext;
	DObject *pObjOn;
	int nNumObjectsStanding;
	StartPosInfo startPosInfo[MAX_CARRIED_OBJECTS];
	DDWORD i;
	DMatrix fullTransform;
	CollisionInfo collisionInfo, *pOldCollisionInfo;


	pState->SetupCall();

	pObj = (WorldModelInstance_t*)pState->m_pObj;

	// Build the rotation transformation for objects.

	// back to origin, rotate (original WM rotation) transposed, rotate (new WM rotation), back to WM pos
	MAT_SET(backTrans,
		1.0f, 0.0f, 0.0f, -pObj->m_Object.m_Pos.x,
		0.0f, 1.0f, 0.0f, -pObj->m_Object.m_Pos.y,
		0.0f, 0.0f, 1.0f, -pObj->m_Object.m_Pos.z,
		0.0f, 0.0f, 0.0f, 1.0f);

	MAT_SET(forwardTrans,
		1.0f, 0.0f, 0.0f, pObj->m_Object.m_Pos.x,
		0.0f, 1.0f, 0.0f, pObj->m_Object.m_Pos.y,
		0.0f, 0.0f, 1.0f, pObj->m_Object.m_Pos.z,
		0.0f, 0.0f, 0.0f, 1.0f);

	quat_ConvertToMatrix((float*)&pObj->m_Object.m_Rotation, backRot.m);
	MatTranspose3x3(&backRot);

	quat_ConvertToMatrix((float*)pRotation, forwardRot.m);

	MatMul(&fullTransform, &forwardTrans, &forwardRot);
	MatMul(&temp, &fullTransform, &backRot);
	MatMul(&fullTransform, &temp, &backTrans);

	// Transform it into its new rotation and setup its new dims.
	ROT_COPY(pObj->m_Object.m_Rotation, *pRotation);
	obj_SetupWorldModelTransform(pObj);
	SetupWorldModelDims(pObj, &pObj->m_Transform);
	SetObjectBoundingBox(&pObj->m_Object, TRUE);

	// Relocate it in the BSP.
	obj_AddNodeObjToBsp(pState->m_pWorldBsp, pState->m_pObj, &pState->m_pObj->m_Pos, pState->m_pObj->m_Radius);

	// If it's only using box physics, don't test for object intersections.
	if(pObj->m_Object.m_Flags & FLAG_BOXPHYSICS)
		return;

	// Stack the collision info so this function is re-entrant
	pOldCollisionInfo = pState->m_pAbstract->GetCollisionInfo();
	pState->m_pAbstract->GetCollisionInfo() = &collisionInfo;
	memset(&collisionInfo, 0, sizeof(CollisionInfo));

	// Transfer the objects that are on object now, so we can move them later...
	pCur = pObj->m_Object.m_ObjectsStandingOn.m_pNext;
	nNumObjectsStanding = -1;
	while(pCur != &pObj->m_Object.m_ObjectsStandingOn)
	{
		pNext = pCur->m_pNext;
		pObjOn = (DObject*)pCur->m_pData;
		pCur = pNext;

		if(pObjOn->m_Flags & FLAG_DONTFOLLOWSTANDING)
		{
			DetachObjectStanding(pObjOn);
		}
		else
		{
			if(nNumObjectsStanding < MAX_CARRIED_OBJECTS)
			{
				nNumObjectsStanding++;
				startPosInfo[nNumObjectsStanding].m_pObj = pObjOn;
				// The position before the rotation (absolute here, not relative).
				VEC_COPY(startPosInfo[nNumObjectsStanding].m_vRelPos, pObjOn->m_Pos);
			}
			// Too many...
			else
			DetachObjectStanding(pObjOn);
		}
	}
	
	// Find any intersecting objects and push them away.
	pState->m_pWMObjectTransform = &fullTransform;
	
	if(pState->m_CustomTestObjects)
	{
		for(i=0; i < pState->m_nCustomTestObjects; i++)
		{
			MaybeCollideWorldModel(pState, pState->m_CustomTestObjects[i]);
		}
	}
	else
	{
		// Find objects and test them out..
		RecurseAndCollideWorldModel(pState, MOBSP(pState->m_pWorldBsp)->m_FastRoot);
	}

	// Offset everyone that was standing on us by the same amount.
	while(nNumObjectsStanding >= 0)
	{
		pObjOn = startPosInfo[nNumObjectsStanding].m_pObj;

		// Rotate its position.
		MatVMul_H(&newPos, &fullTransform, &startPosInfo[nNumObjectsStanding].m_vRelPos);
		moveState.SetupBP(pState->m_pWorldBsp, pState->m_pAbstract, pObjOn);
		// Move down a little so it will hit the object again...
		newPos.y -= 0.5f;
		MoveObject(&moveState, newPos, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

		nNumObjectsStanding--;
	}

	pState->m_pAbstract->GetCollisionInfo() = pOldCollisionInfo;
}


void MaybeCollideWorldModel(MoveState *pState, DObject *pTestObj)
{
	WorldData *pWorldData;
	DVector pos1, pos2;
	DVector min, max;
	BOOL bRet;
	MoveState moveState;

	// Only server objects.
	if(!pTestObj->sd)
		return;

	pWorldData = ((WorldModelInstance_t*)pState->m_pObj)->m_pWorldData;

	// Don't worry about it if they don't even intersect.
	if(!DoBoxesIntersect(pState->m_pObj->m_MinBox, pState->m_pObj->m_MaxBox, 
	pTestObj->m_MinBox, pTestObj->m_MaxBox, (1.0f/100.0f)))
	return;

	if(!DoesBoxIntersectBSP(((WorldModelInstance_t*)pState->m_pObj)->m_pWorldData->m_pWorldBsp->m_RootNode,
	&pTestObj->m_MinBox, &pTestObj->m_MaxBox))
	return;

	// Do a solid collision?
	if((pState->m_pObj->m_Flags & FLAG_SOLID) && (pTestObj->m_Flags & FLAG_SOLID))
	{
		// pInputObj is pushing pTestObj.
		// pos1 is where the rotation takes the object's position.
		VEC_COPY(pos2, pTestObj->m_Pos);
		MatVMul_H(&pos1, pState->m_pWMObjectTransform, &pos2);

		DVector dir;
		VEC_SUB(dir, pos1, pos2);
		if(VEC_MAGSQR(dir) < 0.001f)
			return;
		
		// This helps avoid error from small rotations.. make sure the starting position does not intersect
		// the WorldModel.
		VEC_SUB(dir, pTestObj->m_Pos, pState->m_pObj->m_Pos);
		VEC_NORM(dir);

		while(1)
		{
			VEC_SUB(min, pos1, pTestObj->m_Dims);
			VEC_ADD(max, pos1, pTestObj->m_Dims);

			if(!DoesBoxIntersectBSP(pWorldData->m_pWorldBsp->m_RootNode, &min, &max))
				break;
			
			VEC_ADD(pos1, pos1, dir);
		}
			
		// Setup fake velocity for the collision response.
		DVector vTemp;
		VEC_COPY(vTemp, pTestObj->m_Velocity);
		VEC_SUB(pTestObj->m_Velocity, pos2, pos1);
		bRet = CollideAgainstWorld(pState, 
			pWorldData->m_pWorldBsp,
			pTestObj,
			pos1, pos2, 
			!(pTestObj->m_Flags & FLAG_NOSLIDING),
			TRUE);

		VEC_COPY(pTestObj->m_Velocity, vTemp);

		if(bRet)
		{
			moveState.SetupBP(pState->m_pWorldBsp, pState->m_pAbstract, pTestObj);
			MoveObject(&moveState, pos2, MO_DETACHSTANDING|MO_SETCHANGEFLAG|MO_MOVESTANDINGONS);

			// If they're still intersecting, this means the world model pushed the object into the world
			// so send the object a crush message.
			if(DoesBoxIntersectBSP(pWorldData->m_pWorldBsp->m_RootNode,
			&pTestObj->m_MinBox, &pTestObj->m_MaxBox))
		{
				pState->m_pAbstract->DoCrush(pTestObj, pState->m_pObj);
			}
		}
	}
	else
	{
		DoNonsolidCollision(pState->m_pAbstract, pState->m_pObj, pTestObj);
	}
}


// Walks the FastNode tree with the WorldModel's bounding sphere (m_Pos, m_Radius) and collides the objects it touches.
void RecurseAndCollideWorldModel(MoveState *pState, FastNode_t *pNode)
{
	DObject *objList[MAX_WM_OBJECTS];
	int nObjects, i;
	DLink *pCur;
	DObject *pObj;
	float dist;

	while(1)
	{
		if(!(pNode->m_pNode->m_Flags & NF_SPLITS))
			return;

		// Copy the list first: moving the objects relinks them.
		nObjects = 0;
		for(pCur=pNode->m_Objects[pState->m_bServer]; pCur != &pNode->m_Objects && nObjects < MAX_WM_OBJECTS;
		pCur=(*pCur)[pState->m_bServer])
	{
			pObj = (DObject*)pCur->m_pData;
			if(IsServerObject(pObj) != pState->m_bServer)
				break;

			if(pObj != pState->m_pObj)
			{
				objList[nObjects] = pObj;
				nObjects++;
			}
		}

		for(i=0; i < nObjects; i += 1)
		{
			MaybeCollideWorldModel(pState, objList[i]);
		}

		dist = DIST_TO_PLANE(pState->m_pObj->m_Pos, *pNode->m_pNode->m_pPlane);
		if(dist < -pState->m_pObj->m_Radius)
		{
			pNode = pNode->m_Sides[0];
		}
		else if(dist > pState->m_pObj->m_Radius)
		{
			pNode = pNode->m_Sides[1];
		}
		else
		{
			RecurseAndCollideWorldModel(pState, pNode->m_Sides[1]);
			pNode = pNode->m_Sides[0];
		}
	}
}
