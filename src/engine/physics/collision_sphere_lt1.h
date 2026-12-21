#ifndef COLLISION_SPHERE_LT1_H
#define COLLISION_SPHERE_LT1_H

// OURS: shared LT1 interface inferred from the collision.cpp definition and
// clippoly.cpp consumer. The original header name and placement are unknown.
struct PhysicsSphere
{
	float m_Radius;
	DVector m_Center;
};

extern PhysicsSphere g_WholeSphere;

#endif
