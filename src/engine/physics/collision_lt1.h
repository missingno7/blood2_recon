#ifndef COLLISION_LT1_H
#define COLLISION_LT1_H

// RECONSTRUCTED HEADER -- LT1 world collision interface.
// Layout from collision.cpp and MoveObject.cpp, order as in AVP2 collision.h.
class SMoveAbstract;
class DObject;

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
	Node_t		*m_pStandingOn;		// 0x10

	// Force of collisions
	DVector		m_vForce;			// 0x14

	// This is the velocity offset.  You should apply this after calling CollideWithWorld.
	// This is here so you can do a touch notify on the object before changing the velocity.
	DVector		m_VelOffset;		// 0x20
};

BOOL DoesBoxIntersectBSP(Node_t *pRoot, DVector *pMin, DVector *pMax);
void CollideWithWorld(CollideRequest *pRequest, CollideInfo *pInfo);
void DoInterObjectCollisionResponse(SMoveAbstract *pAbstract,
	DObject *pObj1, DObject *pObj2, DVector *pPlane, float fPlaneDist);

#endif
