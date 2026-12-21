// collision.cpp -- world collision of a moving axis-aligned box (CollideWithWorld): the swept box against
// the mini BSP trees of the world's physics blocks (PBlocks), the stair step, point collision, the
// box-against-BSP test (DoesBoxIntersectBSP) and the collision responses (also between two objects).
// Compiled into Server.dll and (the client's local server and client-side movement) Client.exe.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: collision.cpp (file name of the AVP2-Reconstructed / Jupiter descendants; the Shogo Linux
//   server.dll keys this file's static constructor to ReallyClassifyPointsGeneric). Link position:
//   Server.dll ClassMgr.cpp < ClipPolyIntoBox's file (0x1a43, not this TU: the Shogo Linux static
//   constructor is not keyed to it) < collision.cpp (0x1c7e..0x3e12) < concommand.cpp (0x3e13);
//   Client.exe 0x122b0..0x14f2f.
// Seed: AVP2-Reconstructed src/shared/collision.cpp (LT2.2 Talon; licence status: see the seeded unit's
//   seed.json), back-evolved to LithTech 1.0 from the Blood II 2.1 code: the moving box lives in file
//   globals (g_Pos, g_Offset, the three spheres, g_MovePoints / g_MovePlanes), one PBlock (the one the
//   start point is in) is collided per movement, no cylinder / sphere physics, no world-model space,
//   CollideRequest without the world object (the world BSP's m_WorldObjects[bServer]), the pushaway
//   planes are added together with the push (AddAndPushAway / AddAndMoveBack), the stair step is the
//   older StairStepCollide2 (a quarter of the box height), pointer parameters.
// Names: Shogo Linux server.dll symbols (functions, parameter types and the data symbols g_pRequest,
//   g_pCollideInfo, g_Pos, g_Offset, g_Radius, g_StartSphere, g_EndSphere, g_WholeSphere, g_MovePoints,
//   g_MovePlanes, g_PushawayPlanes, g_nPushawayPlanes, g_pPBlock, g_ClassifyFns and the profiling
//   counters); the Linux build expands no inline function, so its calls also show where the source used
//   the _CVector operators and where it used the VEC_ macros. Locals, macros and comments: the seed (A) or
//   OURS.
// Order: the Shogo Linux non-inline function order (FindMinimumSubtree is kept although nothing in 2.1 calls it: it
//   is in the Linux build between ClassifyLowZ and SetupAxisAlignedBox and is part of the TU context).
//   VC5 emits the static functions after their first user, as the image shows (SimpleBoxBSPIntersect
//   after DoesBoxIntersectBSP, SetupAxisAlignedBox / ClipBoxIntoTree2 / StairStepCollide2 after
//   CollideWithWorld, FitIntoPushawayPlanes after AddAndPushAway).
// Remaining Server differences include commutative x87 operand and term order of dot
//   products and adds (TU context: the order follows the declaration history, not the source text).
// PBlock-coordinate indices use one int[3] aggregate, reproducing the native contiguous stack
// region and its reuse by the saved stair-step vector. This source representation and its names
// are OURS; original Windows source spelling remains unknown.

#include <math.h>
#include "bdefs.h"
#include "counter.h"
#include "de_world_lt1.h"
// OURS: the shared sphere declaration belongs with the world types (inferred).
#include "collision_sphere_lt1.h"


// ------------------------------------------------------------------ //
// Views (OURS) of the engine structures this file uses; offsets [STRICT] from this file's code, names as
// in servermgr_lt1.h (A).
// ------------------------------------------------------------------ //

class DObject
{
public:
	DBYTE		m_Unk_00[0x28];
	DDWORD		m_Flags;			// +0x28 FLAG_
	DBYTE		m_Unk_2C[0x6f - 0x2c];
	DBYTE		m_BPriority;		// +0x6f
	DBYTE		m_Unk_70[4];
	DVector		m_Velocity;			// +0x74
	DBYTE		m_Unk_80[0x90 - 0x80];
	float		m_Mass;				// +0x90
	float		m_ForceIgnoreLimitSqr;	// +0x94
	DBYTE		m_Unk_98[0xdc - 0x98];
	DDWORD		m_InternalFlags;	// +0xdc IFLAG_
};

#define IFLAG_APPLYPHYSICS	(1<<6)	// (A)

// OURS: the movement and physics interfaces correspond to the descendant
// collision unit's moveobject.h and iltphysics.h. SetupBP needs DObject above.
#include "moveobject.h"
#include "physics_lt.h"

// The movement abstraction (SMoveAbstract.cpp; slot order of the Shogo Linux vtable).
class SMoveAbstract
{
public:
	virtual void			SetObjectChangeFlags(DObject *pObj, DDWORD flags);
	virtual CollisionInfo*&	GetCollisionInfo();
	virtual void			DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag);
	virtual void			PutObjectInContainer(DObject *pObj, DObject *pContainer);
	virtual void			BreakContainerLinks(DObject *pObj);
	virtual void			MoveAttachments(MoveState *pState);
	virtual BOOL			ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee);
	virtual void			DoCrush(DObject *pObject, DObject *pCrusher);
	virtual void			CheckMaxPos(MoveState *pState, DVector *pPos);
	virtual BOOL			IsServer();
	virtual BOOL			CanOptimizeObject(DObject *pObj);
	virtual char*			GetObjectClassName(DObject *pObj);
};

// Node flags (A; MoveObject.cpp).
#define NF_IN		1
#define NF_OUT		2
#define NF_SPLITS	8			// OURS: name (set on every node by the loader)

// One node of a PBlock's mini BSP (6 bytes; A).
struct PBlockNode
{
	D_WORD		m_iNode;		// 0x00 index in WorldBsp::m_Nodes
	D_WORD		m_Sides[2];		// 0x02 child index per side (0xfffe / 0xffff end a branch)
};

#define PBLOCK_IN	0xfffe		// OURS: names
#define PBLOCK_OUT	0xffff

// The hit polygon handle: node index | BSP index << 16 (A: WorldBsp::MakeHPoly).
#define MAKE_HPOLY(pNode) \
	((HPOLY)((pNode) - (pNode)->m_pWorldBsp->m_Nodes) | ((HPOLY)(pNode)->m_pWorldBsp->m_Index << 16))

// The world object of the BSP for the side doing the collision.
#define REQUEST_WORLDOBJ(pRequest)	((pRequest)->m_pWorld->m_WorldObjects[(pRequest)->m_bServer])


// ------------------------------------------------------------------ //
// Interface (collision.h in the seed; layouts [STRICT] here and in MoveObject.cpp).
// ------------------------------------------------------------------ //

// 0x40 bytes.
struct CollideRequest
{
	SMoveAbstract	*m_pAbstract;		// 0x00
	CollisionInfo	*m_pCollisionInfo;	// 0x04
	DDWORD			m_bServer;			// 0x08 (MoveState::m_bServer)

	// The world to collide against.
	WorldBsp		*m_pWorld;			// 0x0c

	// The movement.
	DVector			m_OriginalPos;		// 0x10
	DVector			m_NewPos;			// 0x1c

	// Dimensions of the object trying to move.
	DVector			m_Dims;				// 0x28

	// FLAG_STAIRSTEP is set on the object.
	BOOL			m_bStairStep;		// 0x34

	// The object doing the movement.  This MUST be set.  It will calculate
	// collision response, modify its velocity, and notify the object.
	DObject			*m_pObject;			// 0x38

	// Should the object slide along polygons
	BOOL			m_bSlide;			// 0x3c
};

// 0x2c bytes.
struct CollideInfo
{
	// The final (unclipped) position the object wound up at.
	DVector		m_FinalPos;			// 0x00

	// CollideWithWorld() will set this, telling you how many times it pushed the object off of something.
	DDWORD		m_nHits;			// 0x0c

	// If FLAG_STAIRSTEP is specified, this will set m_pStandingOn to
	// NULL or the object that it is standing on.
	Node		*m_pStandingOn;		// 0x10

	// Force of collisions
	DVector		m_vForce;			// 0x14

	// This is the velocity offset.  You should apply this after calling CollideWithWorld.
	// This is here so you can do a touch notify on the object before changing the velocity.
	DVector		m_VelOffset;		// 0x20
};

// intersect_line.cpp (names and layout as FullIntersectLine.cpp declares them).
typedef void (*ILineCallback)(Node *pNode);

struct IntersectRequest
{
// Input to the routine.
	DVector			*m_pPoints[2];
	DVector			*m_pIPos;	// Intersection position.
	ILineCallback	m_Callback;

// Output (if it returns TRUE).
	Node			*m_pNodeHit;
};

Node* IntersectLine(Node *pRoot, DVector *pPoint1, DVector *pPoint2,
	DVector *pIPos, DPlane *pIPlane, ILineCallback callback);
BOOL IntersectLineNode(Node *pRoot, IntersectRequest *pRequest);

// impl_common.cpp: 1 = inside, 0 = outside, else intersecting.
int ci_GetSphereBSPStatus(Node_t *pRoot, DVector *pCenter, float radius);
int ci_IsPointInsideBSP(Node_t *pRoot, DVector *pPoint);

// The other half of the box clipping (the file before this one): does the poly touch the box?
BOOL ClipPolyIntoBox(WorldPoly *pPoly);

#define IMPULSE_TIME_CONSTANT	0.01f
#define EXTRA_PENETRATION_ADD	0.05f

// OURS: helper before the response declarations follows Jupiter collision.h.
// An inline of the collision interface (a weak symbol of a header in the Shogo Linux build); Server.dll
// keeps the out-of-line copy after its first user, DoObjectCollisionResponse. LT1 adds the friction zone
// on every floor and wall (no 0.7071 normal test as in the seed).
inline BOOL CalculateCollisionResponse(DObject *pObj, DVector *pObjectVel, DVector *pStopPlane,
	DVector *pVelAdd, DVector *pForce)
{
	float vDotN;
	DVector accel;
	DVector frictionZone;

	// *pVelAdd = -N * (V * N)
	vDotN = VEC_DOT(*pObjectVel, *pStopPlane);

	if (vDotN < 0.0f)
	{
		VEC_MULSCALAR(*pVelAdd, *pStopPlane, -vDotN);

		// acceleration = *pVelAdd * IMPULSE_TIME_CONSTANT
		// force = acceleration * pObj->m_Mass
		VEC_MULSCALAR(accel, *pVelAdd, IMPULSE_TIME_CONSTANT);
		VEC_MULSCALAR(*pForce, accel, pObj->m_Mass);

		// This makes it so the velocity doesn't actually switch all the way
		// to zero in the direction of the normal, so friction will still
		// be applied and there is a tiny amount of force causing the guy
		// to stick to the floor.
		VEC_MULSCALAR(frictionZone, *pStopPlane, -EXTRA_PENETRATION_ADD);
		VEC_ADD(*pVelAdd, *pVelAdd, frictionZone);

		return TRUE;
	}
	else
	{
		// If they weren't moving in the direction of the normal, don't do anything.
		return FALSE;
	}
}



void DoObjectCollisionResponse(CollisionInfo *pCollisionInfo, CollideInfo *pInfo,
	DObject *pObj, DObject *pWorldObj, Node_t *pNode);

// OURS: paired declarations as in AVP2 collision.h, LT1 types from the matching definitions.
void DoInterObjectCollisionResponse(SMoveAbstract *pAbstract,
	DObject *pObj1, DObject *pObj2, DVector *pPlane, float fPlaneDist);

#define MAX_PHYSICS_ITERATIONS	40
#define NUM_BOX_POINTS	8
#define MAX_INTERSECT_PUSHBACK_ITERATIONS	50
#define MAX_PUSHAWAY_PLANES					20		// OURS: names
#define MAX_PUSHAWAY_ITERATIONS				10
#define PBLOCK_STACK_SIZE					1000	// OURS: name (both PBlock walks keep 1000 node indices on the stack)
#define MAX_CREAL							1e37	// (A)


// A plane the box got pushed out of (0x14 bytes).
struct PushPlane
{
	DPlane		m_Plane;	// 0x00
	DPlane		*m_pID;		// 0x10 what it came from (to skip duplicates)
};


// ------------------------------------------------------------------ //
// Globals.
// ------------------------------------------------------------------ //

// The box's bounding spheres at the start and end of the movement, and the one around the whole movement.
// (Static initializers in the image: these three, g_Pos/g_Offset, g_PushawayPlanes and g_MovePoints have
// empty ones, then g_MovePlanes -- so one declaration each, in this order.)
PhysicsSphere g_StartSphere, g_EndSphere, g_WholeSphere;

// The start and end of the box's movement and the box's offset from them (one declaration: Server.dll
// has one static initializer for both; g_Pos declared first [STRICT]: VC5 then loads g_Offset and adds
// g_Pos in SetupBox's offset positions).
static DVector g_Pos[2], g_Offset;

// The planes the box got pushed out of.
static PushPlane g_PushawayPlanes[MAX_PUSHAWAY_PLANES];
static int g_nPushawayPlanes;

// The box's corners at the start and end of the movement.
static DVector g_MovePoints[2][NUM_BOX_POINTS];

// The planes of the box (their distances are set by SetupBox).
DPlane g_MovePlanes[6] =
{
	DPlane(1.0f, 0.0f, 0.0f, 0.0f),
	DPlane(-1.0f, 0.0f, 0.0f, 0.0f),
	DPlane(0.0f, 1.0f, 0.0f, 0.0f),
	DPlane(0.0f, -1.0f, 0.0f, 0.0f),
	DPlane(0.0f, 0.0f, 1.0f, 0.0f),
	DPlane(0.0f, 0.0f, -1.0f, 0.0f)
};

// OURS: AVP2 collision.cpp groups request, output and radius after the box planes.
// The current collision request (CollideWithWorld) and its output.
static CollideRequest *g_pRequest;
static CollideInfo *g_pCollideInfo;

static float g_Radius;

// The physics block the movement is collided in.
static PBlock *g_pPBlock;

// Profiling.
DDWORD g_SetupBoxTicks;
DDWORD g_ClipBoxIntoTreeTicks;
DDWORD g_nClipPolyIntoBoxCalls;
DDWORD g_ClipPolyTicks;
DDWORD g_AddAndPushAwayTicks;
DDWORD g_nNodesTested;
DDWORD g_nClassifyPointsCalls;


// ------------------------------------------------------------------ //
// Point classification.
// ------------------------------------------------------------------ //

struct ClassifyPoints
{
	DPlane			*m_pPlane;		// 0x00
	DVector			*m_pPoints;		// 0x04
	PhysicsSphere	*m_pSphere;		// 0x08
	float			min, max;		// 0x0c
	int				*m_bCalcMinMax;	// 0x14
	DVector			m_MinPos, m_MaxPos;	// 0x18
};

typedef int (*ClassifyFn)(ClassifyPoints *pClassify);


int ReallyClassifyPointsGeneric(ClassifyPoints *pClassify)
{
	DVector *pCur;
	int i;
	float dot;

	pCur = pClassify->m_pPoints;
	pClassify->min = (float)MAX_CREAL;
	pClassify->max = (float)-MAX_CREAL;

	for (i=0; i < NUM_BOX_POINTS; i++)
	{
		// [STRICT] term order x, z, y (VC5 keeps it here; DIST_TO_PLANE's x, y, z order gives other code)
		dot = (pCur->x*pClassify->m_pPlane->m_Normal.x + pCur->z*pClassify->m_pPlane->m_Normal.z + pCur->y*pClassify->m_pPlane->m_Normal.y) - pClassify->m_pPlane->m_Dist;

		if (dot < pClassify->min)
			pClassify->min = dot;

		if (dot > pClassify->max)
			pClassify->max = dot;

		++pCur;
	}

	// Changed this so that if the min is zero, the points are flush, and it is
	// considered to be on front side rather than backside...
	return (pClassify->min < -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyPointsGeneric(ClassifyPoints *pClassify)
{
	float dot;

	g_nClassifyPointsCalls++;

	dot = DIST_TO_PLANE(pClassify->m_pSphere->m_Center, *pClassify->m_pPlane);
	if (dot > pClassify->m_pSphere->m_Radius)
	{
		*pClassify->m_bCalcMinMax = FALSE;
		return FrontSide;
	}
	else if (dot < -pClassify->m_pSphere->m_Radius)
	{
		*pClassify->m_bCalcMinMax = FALSE;
		return BackSide;
	}
	else
	{
		return ReallyClassifyPointsGeneric(pClassify);
	}
}

int ClassifyHighX(ClassifyPoints *pClassify)
{
	pClassify->min = (pClassify->m_MinPos.x) - pClassify->m_pPlane->m_Dist;
	pClassify->max = (pClassify->m_MaxPos.x) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyLowX(ClassifyPoints *pClassify)
{
	pClassify->min = -(pClassify->m_MaxPos.x) - pClassify->m_pPlane->m_Dist;
	pClassify->max = -(pClassify->m_MinPos.x) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyHighY(ClassifyPoints *pClassify)
{
	pClassify->min = (pClassify->m_MinPos.y) - pClassify->m_pPlane->m_Dist;
	pClassify->max = (pClassify->m_MaxPos.y) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyLowY(ClassifyPoints *pClassify)
{
	pClassify->min = -(pClassify->m_MaxPos.y) - pClassify->m_pPlane->m_Dist;
	pClassify->max = -(pClassify->m_MinPos.y) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyHighZ(ClassifyPoints *pClassify)
{
	pClassify->min = (pClassify->m_MinPos.z) - pClassify->m_pPlane->m_Dist;
	pClassify->max = (pClassify->m_MaxPos.z) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

int ClassifyLowZ(ClassifyPoints *pClassify)
{
	pClassify->min = -(pClassify->m_MaxPos.z) - pClassify->m_pPlane->m_Dist;
	pClassify->max = -(pClassify->m_MinPos.z) - pClassify->m_pPlane->m_Dist;
	return (int)(pClassify->min <= -0.001f && pClassify->max > -0.001f) ? Intersect : (int)(pClassify->min > -0.001f);
}

ClassifyFn g_ClassifyFns[] =
{
	ClassifyHighX, ClassifyLowX,
	ClassifyHighY, ClassifyLowY,
	ClassifyHighZ, ClassifyLowZ,
	ClassifyPointsGeneric
};


// Finds the smallest subtree that contains the whole sphere (not used in Blood II 2.1: not linked).
Node* FindMinimumSubtree(Node *pRoot, DVector &center, float radius)
{
	Node *pLast;
	float dot;

	pLast = pRoot;
	while (1)
	{
		if (!(pRoot->m_Flags & NF_SPLITS))
			return pLast;

		dot = DIST_TO_PLANE(center, *pRoot->m_pPlane);
		if (dot > radius)
		{
			pLast = pRoot;
			pRoot = pRoot->m_Sides[FrontSide];
		}
		else if (dot < -radius)
		{
			pLast = pRoot;
			pRoot = pRoot->m_Sides[BackSide];
		}
		else
		{
			return pRoot;
		}
	}
}


// ------------------------------------------------------------------ //
// Setting up the box.
// ------------------------------------------------------------------ //

// OURS: forward declarations for inline helpers called before their definitions.
// Shogo Mac has SetupAxisAlignedBox before SetupBoxMinMax and MoveToFrontside
// before AddAndMoveBack. The original source order of the inlines is uncertain.
inline void SetupBoxMinMax(DVector *pMin, DVector *pMax);
inline BOOL MoveToFrontside(Node *pRoot, CollideInfo *pInfo, ClassifyPoints *pCP);
inline void AddAndMoveBack(DPlane *pPlane, DPlane *pID, float dist);

// Sets up the box around the whole movement: its min and max, the sphere around it, the points
// of the top and bottom faces and the box planes' distances.
static void SetupAxisAlignedBox(DVector &min, DVector &max)
{
	DVector vHalf;

	VEC_MIN(min, g_Pos[0], g_Pos[1]);
	VEC_MAX(max, g_Pos[0], g_Pos[1]);

	max += g_Offset + g_pRequest->m_Dims;
	min += g_Offset - g_pRequest->m_Dims;

	// The sphere around the box.
	vHalf = (max - min) * 0.5f;
	g_WholeSphere.m_Center = min + vHalf;
	g_WholeSphere.m_Radius = vHalf.Mag() + 1.0f;

	SetupBoxMinMax(&min, &max);
}

// Sets up the points of the top and bottom faces of the box and the box planes' distances.
inline void SetupBoxMinMax(DVector *pMin, DVector *pMax)
{
	VEC_SET(g_MovePoints[0][0], pMin->x, pMax->y, pMin->z);
	VEC_SET(g_MovePoints[0][1], pMin->x, pMax->y, pMax->z);
	VEC_SET(g_MovePoints[0][2], pMax->x, pMax->y, pMax->z);
	VEC_SET(g_MovePoints[0][3], pMax->x, pMax->y, pMin->z);
	VEC_COPY(g_MovePoints[0][4], g_MovePoints[0][0]);
	VEC_COPY(g_MovePoints[0][5], g_MovePoints[0][1]);
	VEC_COPY(g_MovePoints[0][6], g_MovePoints[0][2]);
	VEC_COPY(g_MovePoints[0][7], g_MovePoints[0][3]);

	VEC_SET(g_MovePoints[1][0], pMin->x, pMin->y, pMin->z);
	VEC_SET(g_MovePoints[1][1], pMin->x, pMin->y, pMax->z);
	VEC_SET(g_MovePoints[1][2], pMax->x, pMin->y, pMax->z);
	VEC_SET(g_MovePoints[1][3], pMax->x, pMin->y, pMin->z);
	VEC_COPY(g_MovePoints[1][4], g_MovePoints[1][0]);
	VEC_COPY(g_MovePoints[1][5], g_MovePoints[1][1]);
	VEC_COPY(g_MovePoints[1][6], g_MovePoints[1][2]);
	VEC_COPY(g_MovePoints[1][7], g_MovePoints[1][3]);

	g_MovePlanes[0].m_Dist = pMin->x;
	g_MovePlanes[1].m_Dist = -pMax->x;
	g_MovePlanes[2].m_Dist = pMin->y;
	g_MovePlanes[3].m_Dist = -pMax->y;
	g_MovePlanes[4].m_Dist = pMin->z;
	g_MovePlanes[5].m_Dist = -pMax->z;
}

// Sets up the box points, spheres and planes for the movement from g_Pos[0] to g_Pos[1].
// Returns FALSE if there isn't enough movement to generate the box info.
BOOL SetupBox()
{
	CountAdder cntAdd(&g_SetupBoxTicks);
	DVector v, offsetPos[2], min, max;
	DVector *pBoxPts;
	DDWORD i;	// unsigned [STRICT: the strength-reduced loop compares with jb]

	VEC_SUB(v, g_Pos[1], g_Pos[0]);
	if (fabs(v.x) < 0.0001f && fabs(v.y) < 0.0001f && fabs(v.z) < 0.0001f)
		return FALSE;

	VEC_ADD(offsetPos[0], g_Pos[0], g_Offset);
	VEC_ADD(offsetPos[1], g_Pos[1], g_Offset);

	// Setup the box points.
	for (i=0; i < 2; i++)
	{
		pBoxPts = g_MovePoints[i];
		DVector &p = offsetPos[i];

		VEC_SET(pBoxPts[0], p.x - g_pRequest->m_Dims.x, p.y + g_pRequest->m_Dims.y, p.z - g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[1], p.x - g_pRequest->m_Dims.x, p.y + g_pRequest->m_Dims.y, p.z + g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[2], p.x + g_pRequest->m_Dims.x, p.y + g_pRequest->m_Dims.y, p.z + g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[3], p.x + g_pRequest->m_Dims.x, p.y + g_pRequest->m_Dims.y, p.z - g_pRequest->m_Dims.z);

		VEC_SET(pBoxPts[4], p.x - g_pRequest->m_Dims.x, p.y - g_pRequest->m_Dims.y, p.z - g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[5], p.x - g_pRequest->m_Dims.x, p.y - g_pRequest->m_Dims.y, p.z + g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[6], p.x + g_pRequest->m_Dims.x, p.y - g_pRequest->m_Dims.y, p.z + g_pRequest->m_Dims.z);
		VEC_SET(pBoxPts[7], p.x + g_pRequest->m_Dims.x, p.y - g_pRequest->m_Dims.y, p.z - g_pRequest->m_Dims.z);
	}

	// Setup the spheres.
	VEC_COPY(g_StartSphere.m_Center, offsetPos[0]);
	VEC_COPY(g_EndSphere.m_Center, offsetPos[1]);
	g_StartSphere.m_Radius = g_EndSphere.m_Radius = g_Radius;

	// The whole sphere encloses the other two (as small as possible tho!  the size of this sphere
	// directly relates to how fast the physics are).
	g_WholeSphere.m_Center = g_StartSphere.m_Center + v * 0.5f;
	g_WholeSphere.m_Radius = g_Radius + v.Mag();

	VEC_MIN(min, offsetPos[0], offsetPos[1]);
	VEC_MAX(max, offsetPos[0], offsetPos[1]);

	VEC_SUB(min, min, g_pRequest->m_Dims);
	VEC_ADD(max, max, g_pRequest->m_Dims);

	g_MovePlanes[0].m_Dist = min.x;
	g_MovePlanes[1].m_Dist = -max.x;
	g_MovePlanes[2].m_Dist = min.y;
	g_MovePlanes[3].m_Dist = -max.y;
	g_MovePlanes[4].m_Dist = min.z;
	g_MovePlanes[5].m_Dist = -max.z;

	return TRUE;
}


// ------------------------------------------------------------------ //
// Pushing the box out of planes.
// ------------------------------------------------------------------ //

// Pushes the box at the end of the movement out of all the planes it touches.
static void FitIntoPushawayPlanes()
{
	// OURS: Shogo debug 0x9678 constructs move before the points array.
	DVector move, pts[NUM_BOX_POINTS];
	int i, j, nIterations;
	DPlane *pPlane;

	DVector pos = g_Offset + g_Pos[1];

	pts[0].Init(pos.x + g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[1].Init(pos.x - g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[2].Init(pos.x - g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[3].Init(pos.x + g_pRequest->m_Dims.x, pos.y + g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[4].Init(pos.x + g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[5].Init(pos.x - g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z + g_pRequest->m_Dims.z);
	pts[6].Init(pos.x - g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);
	pts[7].Init(pos.x + g_pRequest->m_Dims.x, pos.y - g_pRequest->m_Dims.y, pos.z - g_pRequest->m_Dims.z);

	i = 0;
	nIterations = 0;
	for (; i < g_nPushawayPlanes && nIterations < MAX_PUSHAWAY_ITERATIONS; i++)
	{
		pPlane = &g_PushawayPlanes[i].m_Plane;

		// OURS: distances are local to the plane, point and push that use them.
		float minDist = (float)MAX_CREAL;
		for (j=0; j < NUM_BOX_POINTS; j++)
		{
			float dist = DIST_TO_PLANE(pts[j], *pPlane);
			if (dist < minDist)
				minDist = dist;
		}

		if (minDist < 0.09f)
		{
			// Push it out and start over.
			float pushDist = 0.1f - minDist;
			VEC_MULSCALAR(move, pPlane->m_Normal, pushDist);
			g_Pos[1] += move;
			for (j=0; j < NUM_BOX_POINTS; j++)
				pts[j] += move;

			i = -1;
			nIterations++;
		}
	}
}

// Pushes the end of the movement away from the plane and adds the plane to the pushaway planes.
inline void AddAndPushAway(DPlane *pPlane, DPlane *pID, float dist)
	{
	CountAdder cntAdd(&g_AddAndPushAwayTicks);
	DVector move;
	int i;

	VEC_MULSCALAR(move, pPlane->m_Normal, dist + 0.1f);
	VEC_ADD(g_Pos[1], g_Pos[1], move);

	if (g_nPushawayPlanes < MAX_PUSHAWAY_PLANES)
	{
		// Don't add the same plane twice.
		if (pID)
		{
			for (i=0; i < g_nPushawayPlanes; i++)
			{
				if (g_PushawayPlanes[i].m_pID == pID)
					return;
	}
}

		VEC_COPY(g_PushawayPlanes[g_nPushawayPlanes].m_Plane.m_Normal, pPlane->m_Normal);
		g_PushawayPlanes[g_nPushawayPlanes].m_Plane.m_Dist = pPlane->m_Dist;
		g_PushawayPlanes[g_nPushawayPlanes].m_pID = pID;
		g_nPushawayPlanes++;

		if (g_nPushawayPlanes > 1)
			FitIntoPushawayPlanes();
				}
			}

// ------------------------------------------------------------------ //
// Clipping the box into the PBlock's tree.
// ------------------------------------------------------------------ //

// Collides the box with the PBlock's tree.  bPushOffIntersecting pushes the box back out of polies
// it intersects (later iterations of CollideWithWorld).
static BOOL ClipBoxIntoTree2(D_WORD iRoot, CollideInfo *pInfo, BOOL bPushOffIntersecting)
{

	CountAdder cntAdd(&g_ClipBoxIntoTreeTicks);
	D_WORD stack[PBLOCK_STACK_SIZE], *pStackPos;
	int bCalcMinMax;
	int state1, state2;
	PBlockNode *pBN;
	Node *pRoot;
	ClassifyPoints cp[2];
	// OURS: used subtraction staging from Shogo Linux, +0x496..0x4e4.
	DVector vTemp, moveDir, vBasePt;
	DDWORD count;

	cp[0].m_pPoints = g_MovePoints[0];
	cp[1].m_pPoints = g_MovePoints[1];
	cp[0].m_bCalcMinMax = cp[1].m_bCalcMinMax = &bCalcMinMax;

	cp[0].m_pSphere = &g_StartSphere;

	cp[1].m_pSphere = &g_EndSphere;



	VEC_ADD(vBasePt, g_Offset, g_Pos[0]);
	VEC_SUB(cp[0].m_MinPos, vBasePt, g_pRequest->m_Dims);
	VEC_ADD(cp[0].m_MaxPos, vBasePt, g_pRequest->m_Dims);

	VEC_ADD(vBasePt, g_Offset, g_Pos[1]);
	VEC_SUB(cp[1].m_MinPos, vBasePt, g_pRequest->m_Dims);
	VEC_ADD(cp[1].m_MaxPos, vBasePt, g_pRequest->m_Dims);

	pStackPos = stack;
	for (;;)
{
		while (iRoot == PBLOCK_IN || iRoot == PBLOCK_OUT)
		{
			if (pStackPos == stack)
				return TRUE;

			--pStackPos;
			iRoot = *pStackPos;
	}

		g_nNodesTested++;
		pBN = &((PBlockNode*)g_pPBlock->m_pData)[iRoot];
		pRoot = &g_pRequest->m_pWorld->m_Nodes[pBN->m_iNode];

		// Do the fast test on the whole movement area.
		if (DIST_TO_PLANE(g_WholeSphere.m_Center, *pRoot->m_pPlane) > g_WholeSphere.m_Radius)
	{

			iRoot = pBN->m_Sides[FrontSide];

			continue;

		}

		else if (DIST_TO_PLANE(g_WholeSphere.m_Center, *pRoot->m_pPlane) < -g_WholeSphere.m_Radius)
		{

			iRoot = pBN->m_Sides[BackSide];

			continue;

		}



		// Classify where the starting and ending areas are.

		bCalcMinMax = TRUE;
		cp[0].m_pPlane = cp[1].m_pPlane = pRoot->m_pPlane;
		state1 = g_ClassifyFns[pRoot->m_PlaneType](&cp[0]);

		state2 = g_ClassifyFns[pRoot->m_PlaneType](&cp[1]);



		// Do something based on the values.
		if (state1 == state2)
		{
			if (state1 == Intersect)
			{
				// Have we run into it from the side?
				if (ClipPolyIntoBox(pRoot->m_pPoly))
				{
					if (bPushOffIntersecting)
					{
						// Just move them backwards (and off the plane).
						VEC_SUB(vTemp, g_Pos[1], g_Pos[0]);
						VEC_NEGATE(moveDir, vTemp);
						VEC_NORM(moveDir);
						VEC_ADD(moveDir, moveDir, pRoot->m_pPlane->m_Normal);

						DoObjectCollisionResponse(g_pRequest->m_pCollisionInfo, pInfo, g_pRequest->m_pObject,
							REQUEST_WORLDOBJ(g_pRequest), pRoot);
						pInfo->m_nHits++;

						for (count=0; count < MAX_INTERSECT_PUSHBACK_ITERATIONS; count++)
						{
							if (!ClipPolyIntoBox(pRoot->m_pPoly))
			break;



							VEC_ADD(g_Pos[1], g_Pos[1], moveDir);
							if (!SetupBox())
								return FALSE;
		}



						// If it never got out, just move back to the starting position.
						if (count == MAX_INTERSECT_PUSHBACK_ITERATIONS)
		{

							VEC_COPY(g_Pos[1], g_Pos[0]);
							return FALSE;
		}

		}

						else

		{

						// Need to do this here, cuz DoObjectCollisionResponse not always called...
						VEC_COPY(g_pRequest->m_pCollisionInfo->m_Plane.m_Normal, pRoot->m_pPlane->m_Normal);
						g_pRequest->m_pCollisionInfo->m_Plane.m_Dist = pRoot->m_pPlane->m_Dist;
						g_pRequest->m_pCollisionInfo->m_hObject = REQUEST_WORLDOBJ(g_pRequest);
						g_pRequest->m_pCollisionInfo->m_hPoly = MAKE_HPOLY(pRoot);


						// Make sure it loops around again.
						pInfo->m_nHits++;
		}

		}

				state1 = DIST_TO_PLANE(g_Pos[0], *pRoot->m_pPlane) > -0.001f;
					*pStackPos++ = pBN->m_Sides[!state1];

				iRoot = pBN->m_Sides[state1];

}

							else

{

				iRoot = pBN->m_Sides[state1];

						}

						}

		else
						{
			if (state1 == FrontSide && ClipPolyIntoBox(pRoot->m_pPoly))
			{
				if (!MoveToFrontside(pRoot, pInfo, cp))
					return FALSE;


			iRoot = pBN->m_Sides[FrontSide];

	}

			else
								{

				state1 = DIST_TO_PLANE(g_Pos[0], *pRoot->m_pPlane) > -0.001f;
					*pStackPos++ = pBN->m_Sides[!state1];

				iRoot = pBN->m_Sides[state1];

			}

		}

	}

}


// ------------------------------------------------------------------ //
// Stair stepping.
// ------------------------------------------------------------------ //

// Collides the lower part of the box with the floor polies of the PBlock's tree and moves the
// movement up onto them.
static void StairStepCollide2(D_WORD iRoot, CollideInfo *pInfo)
{
	// OURS: names and declaration order inferred. Shogo debug 0x9e35..0x9e56
	// constructs four vectors. The last holds the velocity sum at 0x9fbc..0x9fe6.
	D_WORD stack[PBLOCK_STACK_SIZE], *pStackPos;
	PBlockNode *pBN;
	DVector min, max, move, vel;
	float minDist, dot;
	Node *pRoot;
	int i;

	pStackPos = stack;
	for (;;)
	{
		while (iRoot == PBLOCK_IN || iRoot == PBLOCK_OUT)
		{
			if (pStackPos == stack)
				return;

			--pStackPos;
			iRoot = *pStackPos;
		}

		pBN = &((PBlockNode*)g_pPBlock->m_pData)[iRoot];
		pRoot = &g_pRequest->m_pWorld->m_Nodes[pBN->m_iNode];

		// Do the fast test on the whole movement area.
		dot = DIST_TO_PLANE(g_WholeSphere.m_Center, *pRoot->m_pPlane);
		if (dot > g_WholeSphere.m_Radius)
		{
			iRoot = pBN->m_Sides[FrontSide];
			continue;
		}
		else if (dot < -g_WholeSphere.m_Radius)
		{
			iRoot = pBN->m_Sides[BackSide];
			continue;
		}

		// A floor poly the object is moving into?
		if (pRoot->m_pPoly && pRoot->m_pPlane->m_Normal.y > 0.3f)
		{
			VEC_ADD(vel, g_pRequest->m_pObject->m_Velocity, g_pCollideInfo->m_VelOffset);
			if (VEC_DOT(vel, pRoot->m_pPlane->m_Normal) <= 0.0f &&
				ClipPolyIntoBox(pRoot->m_pPoly))
			{
				pInfo->m_nHits++;
				minDist = 500.0f;

				VEC_COPY(g_pRequest->m_pCollisionInfo->m_Plane.m_Normal, pRoot->m_pPlane->m_Normal);
				g_pRequest->m_pCollisionInfo->m_Plane.m_Dist = pRoot->m_pPlane->m_Dist;
				g_pRequest->m_pCollisionInfo->m_hObject = REQUEST_WORLDOBJ(g_pRequest);
				g_pRequest->m_pCollisionInfo->m_hPoly = MAKE_HPOLY(pRoot);

				// How far is the bottom of the box into it?
				for (i=0; i < 4; i++)
				{
					dot = DIST_TO_PLANE(g_MovePoints[1][i], *pRoot->m_pPlane);
					if (dot < minDist)
						minDist = dot;
				}

				if (minDist < 0.0f)
				{
					if (pRoot->m_pPlane->m_Normal.y > 0.9f)
					{
						DoObjectCollisionResponse(g_pRequest->m_pCollisionInfo, pInfo, g_pRequest->m_pObject,
							REQUEST_WORLDOBJ(g_pRequest), pRoot);
					}

					// Move up onto it.
					VEC_MULSCALAR(move, pRoot->m_pPlane->m_Normal, -minDist);
					VEC_ADD(g_Pos[0], g_Pos[0], move);
					VEC_ADD(g_Pos[1], g_Pos[1], move);
					SetupAxisAlignedBox(min, max);

					g_pCollideInfo->m_pStandingOn = pRoot;
				}

				iRoot = pBN->m_Sides[FrontSide];
				continue;
			}
		}

		*pStackPos++ = pBN->m_Sides[BackSide];
		iRoot = pBN->m_Sides[FrontSide];
	}
}

inline void DoStairStep(CollideInfo *pInfo)
{
	DVector min, max;

	SetupAxisAlignedBox(min, max);
	StairStepCollide2(g_pPBlock->m_Unknown06, pInfo);
}


// ------------------------------------------------------------------ //
// The box against a BSP.
// ------------------------------------------------------------------ //

// Goes thru the BSP and tests if the box intersects the BSP.
// It uses the sphere as a quick approximation to the box first.
static BOOL SimpleBoxBSPIntersect(Node *pRoot, PhysicsSphere *pSphere)
{
	Node *stack[1000], **stackPos;
	float dot;

	stackPos = stack;
	for (;;)
	{
		// Done?
		while (pRoot->m_Flags & (NF_IN | NF_OUT))
		{
			if (stackPos == stack)
				return FALSE;

			--stackPos;
			pRoot = *stackPos;
		}

		dot = DIST_TO_PLANE(pSphere->m_Center, *pRoot->m_pPlane);

		if (dot > pSphere->m_Radius)
		{
			pRoot = pRoot->m_Sides[FrontSide];
		}
		else if (dot < -pSphere->m_Radius)
		{
			pRoot = pRoot->m_Sides[BackSide];
		}
		else
		{
			// Does it really intersect?
			if (pRoot->m_pPoly && ClipPolyIntoBox(pRoot->m_pPoly))
				return TRUE;

			// Go into both sides.
				*stackPos++ = pRoot->m_Sides[BackSide];
			pRoot = pRoot->m_Sides[FrontSide];
		}
	}
}

// Does this box intersect this BSP tree?
BOOL DoesBoxIntersectBSP(Node *pRoot, DVector *pMin, DVector *pMax)
{
	int status;

	// Setup the sphere approximation.
	VEC_SUB(g_WholeSphere.m_Center, *pMax, *pMin);
	VEC_MULSCALAR(g_WholeSphere.m_Center, g_WholeSphere.m_Center, 0.5f);
	g_WholeSphere.m_Radius = VEC_MAG(g_WholeSphere.m_Center) + 0.1f;
	VEC_ADD(g_WholeSphere.m_Center, g_WholeSphere.m_Center, *pMin);

	// If any of the points are outside, it intersects.
	if (!ci_IsPointInsideBSP(pRoot, &g_WholeSphere.m_Center) ||
		!ci_IsPointInsideBSP(pRoot, pMin) ||
		!ci_IsPointInsideBSP(pRoot, pMax))
{
		return TRUE;
}

	status = ci_GetSphereBSPStatus(pRoot, &g_WholeSphere.m_Center, g_WholeSphere.m_Radius);
	if (status == 1)
		return FALSE;
	else if (status == 0)
		return TRUE;

	// Setup the box points.
	VEC_INIT(g_Offset);
	SetupBoxMinMax(pMin, pMax);

	return SimpleBoxBSPIntersect(pRoot, &g_WholeSphere);
	}


// ------------------------------------------------------------------ //
// CollideWithWorld.
// ------------------------------------------------------------------ //

// Does a point collision (FLAG_POINTCOLLIDE): moves the point back to what the movement hits.
void DoPointCollision(CollideRequest *pRequest, CollideInfo *pInfo)
{
	// OURS: local order inferred. Shogo debug 0x84cc constructs dir, then
	// intersectPt and intersectPlane. The non-slide path divides t at 0x8709.
	float t;
	DVector dir, intersectPt;
	DPlane intersectPlane;
	IntersectRequest iRequest;
	Node *pNode;
	float dist;
	int i;
	BOOL bHit;

	VEC_COPY(pInfo->m_FinalPos, pRequest->m_NewPos);

	for (i=0; i < MAX_PHYSICS_ITERATIONS; i++)
	{
		bHit = FALSE;

		pNode = IntersectLine(pRequest->m_pWorld->m_RootNode, &pRequest->m_OriginalPos, &pInfo->m_FinalPos,
			&intersectPt, &intersectPlane, NULL);
		if (pNode)
		{
			dist = DIST_TO_PLANE(pInfo->m_FinalPos, intersectPlane);
			if (dist < 0.01f)
			{
				iRequest.m_pPoints[0] = &pRequest->m_OriginalPos;
				iRequest.m_pPoints[1] = &pInfo->m_FinalPos;
				iRequest.m_pIPos = &intersectPt;
				iRequest.m_Callback = NULL;
				if (IntersectLineNode(pRequest->m_pWorld->m_RootNode, &iRequest))
				{
					pNode = iRequest.m_pNodeHit;

					DoObjectCollisionResponse(g_pRequest->m_pCollisionInfo, pInfo, pRequest->m_pObject,
						REQUEST_WORLDOBJ(g_pRequest), pNode);

					if (pRequest->m_bSlide)
					{
						VEC_ADDSCALED(pInfo->m_FinalPos, pInfo->m_FinalPos, pNode->m_pPlane->m_Normal, 0.1f - dist);
					}
					else
					{
						VEC_SUB(dir, pInfo->m_FinalPos, pRequest->m_OriginalPos);
						t = (pNode->m_pPlane->m_Dist + 0.1f) - VEC_DOT(pNode->m_pPlane->m_Normal, pRequest->m_OriginalPos);
						t /= VEC_DOT(pNode->m_pPlane->m_Normal, dir);
						VEC_ADDSCALED(pInfo->m_FinalPos, pRequest->m_OriginalPos, dir, t);
					}

					pInfo->m_nHits++;
					bHit = TRUE;
				}
			}
		}

		if (!bHit)
			return;
	}

	if (g_DebugLevel > 0)
	{
		dsi_PrintToConsole("Error: (point) physics recursed infinitely on a %s",
			pRequest->m_pAbstract->GetObjectClassName(pRequest->m_pObject));
	}
}

// Collides the axis-aligned box with the world.  If you specify pObj, it'll calculate collision
// responses and send them to the object.
void CollideWithWorld(CollideRequest *pRequest, CollideInfo *pInfo)
{
	Counter cnt;
	CollideRequest request;
	CollideRequest *pOldRequest;
	CollideInfo *pOldInfo;
	WorldBsp *pWorld;
	PBlockTable *pTable;
	int i;
	DDWORD nHits;

	g_nClipPolyIntoBoxCalls = 0;
	g_SetupBoxTicks = 0;
	g_ClipPolyTicks = 0;
	g_AddAndPushAwayTicks = 0;
	g_ClipBoxIntoTreeTicks = 0;
	g_nClassifyPointsCalls = 0;
	g_nNodesTested = 0;
	cnt_StartCounter(&cnt);

	request = *pRequest;
	pOldRequest = g_pRequest;
	g_pRequest = &request;
	pOldInfo = g_pCollideInfo;
	g_pCollideInfo = pInfo;

	pInfo->m_pStandingOn = NULL;
	VEC_INIT(pInfo->m_vForce);
	VEC_INIT(pInfo->m_VelOffset);
	pInfo->m_nHits = 0;

	// Do point collisions?
	if (pRequest->m_pObject->m_Flags & FLAG_POINTCOLLIDE)
	{
		DoPointCollision(pRequest, pInfo);
		g_pRequest = pOldRequest;
		g_pCollideInfo = pOldInfo;
		return;
	}

	g_nPushawayPlanes = 0;
	VEC_COPY(g_Pos[0], pRequest->m_OriginalPos);
	VEC_COPY(g_Pos[1], pRequest->m_NewPos);
	VEC_INIT(g_Offset);

	// Find the PBlock the start point is in.  (The block table stores the block size first, then
	// the table's origin: de_world_lt1.h's m_Min / m_BlockSize names are swapped -- OURS.)
	{
		// OURS: int[3] represents the observed contiguous 12-byte coordinate region.
		int indices[3];

		pWorld = g_pRequest->m_pWorld;
		pTable = &pWorld->m_PBlockTable;
		indices[0] = (int)((g_Pos[0].x - pTable->m_BlockSize.x) / pTable->m_Min.x);
		indices[1] = (int)((g_Pos[0].y - pTable->m_BlockSize.y) / pTable->m_Min.y);
		indices[2] = (int)((g_Pos[0].z - pTable->m_BlockSize.z) / pTable->m_Min.z);

		indices[0] = DCLAMP(indices[0], 0, pTable->m_Size[0]-1);
		indices[1] = DCLAMP(indices[1], 0, pTable->m_Size[1]-1);
		indices[2] = DCLAMP(indices[2], 0, pTable->m_Size[2]-1);

	if (indices[0] < 0 || indices[1] < 0 || indices[2] < 0)
		{
			dsi_PrintToConsole("World %s doesn't have PBlocks!", pWorld->m_WorldName);
			g_pRequest = pOldRequest;
			g_pCollideInfo = pOldInfo;
			return;
		}

		g_pPBlock = &pTable->m_Blocks[indices[0] + indices[1]*pTable->m_Size[0] + indices[2]*pTable->m_XSizeTimesYSize];
	}

	// Stairstep
	if (pRequest->m_bStairStep)
	{
		DVector vSavedPos;

		// The bottom quarter of the box.
		g_Offset.y = -(pRequest->m_Dims.y * 0.75f);
		VEC_COPY(g_pRequest->m_Dims, pRequest->m_Dims);
		g_pRequest->m_Dims.y *= 0.25f;

		VEC_COPY(vSavedPos, g_Pos[0]);
		DoStairStep(pInfo);
		VEC_COPY(g_Pos[0], vSavedPos);

		// The rest of the box above it.
		g_Offset.y = pRequest->m_Dims.y * 0.25f;
		VEC_COPY(g_pRequest->m_Dims, pRequest->m_Dims);
		g_pRequest->m_Dims.y *= 0.75f;
	}

	g_Radius = VEC_MAG(g_pRequest->m_Dims) + 0.01f;

		// Loop around, testing for collisions with anything.
	for (i=0; i < MAX_PHYSICS_ITERATIONS; i++)
		{
		nHits = pInfo->m_nHits;

				if (SetupBox())
			ClipBoxIntoTree2(g_pPBlock->m_Unknown06, pInfo, i > 0);

				if (nHits == pInfo->m_nHits)
					break;
			}

			if (i == MAX_PHYSICS_ITERATIONS)
			{
				// Got into a potentially recursive situation and kept hitting stuff.
				// Just put them back at their original position.
				if (g_DebugLevel > 0)
				{
			dsi_PrintToConsole("Error: physics recursed infinitely on a %s",
				g_pRequest->m_pAbstract->GetObjectClassName(pRequest->m_pObject));
				}

		VEC_COPY(g_Pos[1], g_Pos[0]);
			}

	VEC_COPY(pInfo->m_FinalPos, g_Pos[1]);

	g_pRequest = pOldRequest;
	g_pCollideInfo = pOldInfo;
}


// ------------------------------------------------------------------ //
// Collision response.
// ------------------------------------------------------------------ //

// OURS: group the front-side move and its non-slide helper with the responses.
// Server 0x3371 and 0x36bb follow CollideWithWorld and precede the object responses.
// Moves the end of the movement back to the front side of the plane the box went into.
inline BOOL MoveToFrontside(Node *pRoot, CollideInfo *pInfo, ClassifyPoints *pCP)
{
	if (pRoot->m_pPlane->m_Normal.y > 0.01f)
{
		if (!g_pCollideInfo->m_pStandingOn ||
			g_pCollideInfo->m_pStandingOn->m_pPlane->m_Normal.y < pRoot->m_pPlane->m_Normal.y)
{
			g_pCollideInfo->m_pStandingOn = pRoot;
		}
	}

	DoObjectCollisionResponse(g_pRequest->m_pCollisionInfo, pInfo, g_pRequest->m_pObject,
		REQUEST_WORLDOBJ(g_pRequest), pRoot);
	pInfo->m_nHits++;

	if (!*pCP[0].m_bCalcMinMax)
		ReallyClassifyPointsGeneric(&pCP[1]);

	if (g_pRequest->m_bSlide)
		AddAndPushAway(pRoot->m_pPlane, pRoot->m_pPlane, -pCP[1].min);
	else
		AddAndMoveBack(pRoot->m_pPlane, pRoot->m_pPlane, pCP[1].min);

	return SetupBox();
}

// Moves the end of the movement back along the movement to the plane and adds the plane to the
// pushaway planes.
inline void AddAndMoveBack(DPlane *pPlane, DPlane *pID, float dist)
			{
	DVector v;
	float dot1;
	int i;

	// Get the amount the start point is above the plane.
	VEC_SUB(v, g_Pos[1], g_Pos[0]);
	dot1 = dist - VEC_DOT(v, pPlane->m_Normal);
	VEC_ADDSCALED(g_Pos[1], g_Pos[0], v, -dot1 / (dist - dot1));

	if (g_nPushawayPlanes < MAX_PUSHAWAY_PLANES)
	{
		// Don't add the same plane twice.
		if (pID)
		{
			for (i=0; i < g_nPushawayPlanes; i++)
			{
				if (g_PushawayPlanes[i].m_pID == pID)
					return;
			}
		}

		VEC_COPY(g_PushawayPlanes[g_nPushawayPlanes].m_Plane.m_Normal, pPlane->m_Normal);
		g_PushawayPlanes[g_nPushawayPlanes].m_Plane.m_Dist = pPlane->m_Dist;
		g_PushawayPlanes[g_nPushawayPlanes].m_pID = pID;
		g_nPushawayPlanes++;

		if (g_nPushawayPlanes > 1)
			FitIntoPushawayPlanes();
	}
}

// Sets up the collision info and stops the object's velocity on the plane it hit.
void DoObjectCollisionResponse(CollisionInfo *pCollisionInfo, CollideInfo *pInfo,
	DObject *pObj, DObject *pWorldObj, Node_t *pNode)
{
	DVector objectVel, force, velAdd;

	// Setup the collision info...
	// Because we could hit more than one poly, the collision info will contain the last poly hit...
	VEC_COPY(pCollisionInfo->m_Plane.m_Normal, pNode->m_pPlane->m_Normal);
	pCollisionInfo->m_Plane.m_Dist = pNode->m_pPlane->m_Dist;
	pCollisionInfo->m_hObject = pWorldObj;
	pCollisionInfo->m_hPoly = MAKE_HPOLY(pNode);

	VEC_ADD(objectVel, pObj->m_Velocity, pInfo->m_VelOffset);

	// Do the collision response.
	if (CalculateCollisionResponse(pObj, &objectVel, &pNode->m_pPlane->m_Normal, &velAdd, &force))
	{
		// Notify them if they want to be notified.
		if (pObj->m_Flags & FLAG_TOUCH_NOTIFY)
		{
			VEC_ADD(pInfo->m_vForce, pInfo->m_vForce, force);
		}

			pObj->m_InternalFlags |= IFLAG_APPLYPHYSICS;

		// Stop their velocity on this plane!
		VEC_ADD(pInfo->m_VelOffset, pInfo->m_VelOffset, velAdd);
		}
	}

// Sets up the collision info and stopping velocities for two objects hitting each other.
void DoInterObjectCollisionResponse(SMoveAbstract *pAbstract,
	DObject *pObj1, DObject *pObj2, DVector *pPlane, float fPlaneDist)
{
	float vDotN[2], forceScale, forceMagSqr, forceMag;
	DVector oppositeStopPlane, velAdd[2], combinedVelAdd;
	DVector combinedForce;
	CollisionInfo *pCollisionInfo;

	pCollisionInfo = pAbstract->GetCollisionInfo();

	// Get stopping velocities (if any).
	vDotN[0] = VEC_DOT(*pPlane, pObj1->m_Velocity);
	VEC_MULSCALAR(velAdd[0], *pPlane, -vDotN[0]);

	VEC_NEGATE(oppositeStopPlane, *pPlane);
	vDotN[1] = VEC_DOT(oppositeStopPlane, pObj2->m_Velocity);
	VEC_MULSCALAR(velAdd[1], oppositeStopPlane, -vDotN[1]);

	VEC_COPY(pCollisionInfo->m_Plane.m_Normal, *pPlane);
	pCollisionInfo->m_Plane.m_Dist = fPlaneDist;
	pCollisionInfo->m_hPoly = 0;

	// Get combined force (velAdd[0] - velAdd[1] .. ie: if velAdd[1] is in opposite direction,
	// force is greater).
	VEC_SUB(combinedVelAdd, velAdd[0], velAdd[1]);
	forceScale = IMPULSE_TIME_CONSTANT * (pObj1->m_Mass + pObj2->m_Mass);
	VEC_MULSCALAR(combinedForce, combinedVelAdd, forceScale);

	forceMagSqr = VEC_MAGSQR(combinedForce);
	forceMag = (float)sqrt(forceMagSqr);

	// Notify the next of kin...
	if (pObj1->m_Flags & FLAG_TOUCH_NOTIFY)
	{
		if (forceMagSqr >= pObj1->m_ForceIgnoreLimitSqr)
		{
			pAbstract->DoTouchNotify(pObj1, pObj2, velAdd[0], forceMag);
		}
	}

	if (pObj2->m_Flags & FLAG_TOUCH_NOTIFY)
	{
		if (forceMagSqr >= pObj2->m_ForceIgnoreLimitSqr)
		{
			pAbstract->DoTouchNotify(pObj2, pObj1, velAdd[1], -forceMag);
		}
	}


	// Stop their velocities and apply the collision to their acceleration.
	if (vDotN[0] < 0.0f && (pObj1->m_BPriority <= pObj2->m_BPriority))
	{
		pObj1->m_InternalFlags |= IFLAG_APPLYPHYSICS;
		VEC_ADD(pObj1->m_Velocity, pObj1->m_Velocity, velAdd[0]);
	}

	if (vDotN[1] < 0.0f && (pObj2->m_BPriority <= pObj1->m_BPriority))
	{
		pObj2->m_InternalFlags |= IFLAG_APPLYPHYSICS;
		VEC_ADD(pObj2->m_Velocity, pObj2->m_Velocity, velAdd[1]);
	}
}
