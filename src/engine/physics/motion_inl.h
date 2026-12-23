// OURS: inline motion state construction. Original file name unknown.
#ifndef ENGINE_MOTION_INL_H
#define ENGINE_MOTION_INL_H

// The MotionInfo constructor sets the default gravity (Shogo MotionState ancestry).
inline MotionInfo_t::MotionInfo_t()
{
	DVector vGravity;

	VEC_SET(vGravity, 0.0f, -2000.0f, 0.0f);
	SetForce(&vGravity);
	m_SlideRatio = -0.7071f;
}

#endif
