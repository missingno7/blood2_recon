#ifndef COLLISION_LT1_H
#define COLLISION_LT1_H

// World collision requests and results. Original file name unknown.
// Related layout: AVP2-Reconstructed collision.h. Reconstructed source, not original Monolith source.
class SMoveAbstract;
class DObject;

// 0x40 bytes.
struct CollideRequest
{
	SMoveAbstract	*m_pAbstract;
	CollisionInfo	*m_pCollisionInfo;
	DDWORD			m_bServer;

	// The world to collide against.
	WorldBsp		*m_pWorld;

	// The movement.
	DVector			m_OriginalPos;
	DVector			m_NewPos;

	// Dimensions of the object trying to move.
	DVector			m_Dims;

	// FLAG_STAIRSTEP is set on the object.
	BOOL			m_bStairStep;

	// The object doing the movement.  This MUST be set.  It will calculate
	// collision response, modify its velocity, and notify the object.
	DObject			*m_pObject;

	// Should the object slide along polygons
	BOOL			m_bSlide;
};

// 0x2c bytes.
struct CollideInfo
{
	// The final (unclipped) position the object wound up at.
	DVector		m_FinalPos;

	// CollideWithWorld() will set this, telling you how many times it pushed the object off of something.
	DDWORD		m_nHits;

	// If FLAG_STAIRSTEP is specified, this will set m_pStandingOn to
	// NULL or the object that it is standing on.
	Node_t		*m_pStandingOn;

	// Force of collisions
	DVector		m_vForce;

	// This is the velocity offset.  You should apply this after calling CollideWithWorld.
	// This is here so you can do a touch notify on the object before changing the velocity.
	DVector		m_VelOffset;
};

BOOL DoesBoxIntersectBSP(Node_t *pRoot, DVector *pMin, DVector *pMax);
void CollideWithWorld(CollideRequest *pRequest, CollideInfo *pInfo);
void DoInterObjectCollisionResponse(SMoveAbstract *pAbstract,
	DObject *pObj1, DObject *pObj2, DVector *pPlane, float fPlaneDist);

#endif
