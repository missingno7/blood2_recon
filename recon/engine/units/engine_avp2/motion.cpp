// RECONSTRUCTED SOURCE: motion.cpp, Blood II 2.1; not original Monolith source.
// Ancestry: AVP2-Reconstructed src/shared/motion.cpp, back-evolved to LT1.
// MotionInfo and DObject offsets reuse the proven LT1 manager view. Function/TU
// identity follows Shogo symbols and its placement before MoveObject.cpp.
// Local names/comments are seed-derived unless explicitly marked OURS.
#include <math.h>
#include "servermgr_lt1.h"

// OURS: partial node view; only the plane pointer is used by this unit.
struct Node_t
{
    DDWORD m_Flags;
    DDWORD m_Unk_04;
    DPlane *m_pPlane;
};

BOOL CalcMotion(MotionInfo *pInfo)
{
    DVector velocityDelta, accelDelta;
    DVector q, slopeVel, slopeAccel, vel;
    const DVector *n;
    DVector objectNormal, vTemp, vTemp2;
    float fExp;
    float timeIntegral;
    float velocityMagSqr, accelMagSqr;
    BOOL bFriction;
    DObject *pObj = pInfo->m_pObj;
#define v (*pInfo->m_pVelocity)
#define a (*pInfo->m_pAcceleration)
#define dr (pInfo->m_Offset)
#define dt (pInfo->m_dt)

    timeIntegral = dt * dt * 0.5f;
    accelDelta.Init();
    velocityMagSqr = v.MagSqr();
    accelMagSqr = a.MagSqr();
    bFriction = FALSE;
    n = NULL;
    if(velocityMagSqr < 0.1f)
    {
        VEC_INIT(v);
        velocityMagSqr = 0;
    }
    if(accelMagSqr < 0.1f)
    {
        VEC_INIT(a);
        accelMagSqr = 0;
    }
    dr.Init();
    if(pInfo->m_Flags & FLAG_GRAVITY)
    {
        if(pObj->m_pStandingOn)
        {
            if(velocityMagSqr < 0.1f && accelMagSqr < 0.1f)
                goto DisablePhysics;
            if(pObj->m_pNodeStandingOn)
                n = &pObj->m_pNodeStandingOn->m_pPlane->m_Normal;
            else
            {
                n = &objectNormal;
                objectNormal = -pInfo->m_ForceDir;
            }
            // OURS: LT1 constructs tangent directions with the released
            // reversed Cross convention; the AVP2 projection block is newer.
            if(accelMagSqr > 0.001f)
            {
                q = n->Cross(a);
                if(q.MagSqr() > 0.1f)
                {
                    VEC_NORM(q);
                    slopeAccel = q.Cross(*n);
                    a = slopeAccel * (float)sqrt(accelMagSqr);
                }
            }
            if(velocityMagSqr > 0.001f)
            {
                q = n->Cross(v);
                if(q.MagSqr() > 0.001f)
                {
                    VEC_NORM(q);
                    slopeVel = q.Cross(*n);
                }
                else
                {
                    VEC_INIT(slopeVel);
                }
                fExp = v.Dot(*n);
                if(fExp < 0.001f)
                {
                    if(slopeVel.MagSqr() < 0.001)
                    {
                        VEC_INIT(v);
                        velocityMagSqr = 0;
                    }
                    else
                    {
                        if(fExp <= -10.0f)
                        {
                            v -= *n * (fExp + 10.0f);
                            velocityMagSqr = v.MagSqr();
                        }
                        vTemp = slopeVel * v.Dot(slopeVel);
                        if(vTemp.MagSqr() > 1.0f)
                            bFriction = TRUE;
                        else
                        {
                            VEC_INIT(v);
                            velocityMagSqr = 0;
                        }
                    }
                }
                if(velocityMagSqr >= 0.1f && pInfo->m_ForceMag > 0.001f)
                {
                    fExp = pInfo->m_Force.Dot(*n);
                    if(fExp < pInfo->m_SlideRatio * pInfo->m_ForceMag)
                        accelDelta = *n * fExp;
                    else
                        accelDelta = pInfo->m_Force;
                }
            }
        }
        else
            accelDelta = pInfo->m_Force;
    }
    else if(velocityMagSqr < 0.1f && accelMagSqr < 0.1f)
    {
DisablePhysics:
        pObj->m_Velocity.Init();
        pObj->m_Acceleration.Init();
        pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
        return FALSE;
    }
    a += accelDelta;
	// If friction
	// new velocity is given by:		v = ( a / k ) + ( v_0 - a / k ) * exp( -k * t )
	// new position is given by:		x = x_0 + ( a / k ) * t + ( k * v_0 - a ) * ( 1 - exp( -k * t )) / k^2
	if(bFriction && pObj->m_FrictionCoefficient > 0.0f)
	{
		// Velocity...
		fExp = (float)exp(-pObj->m_FrictionCoefficient * dt);
		vTemp = a / pObj->m_FrictionCoefficient;
		vTemp2 = v - vTemp;
		vTemp2 *= fExp;
		vel = vTemp2 + vTemp;

		// Position delta...
		dr = vTemp * dt;
		vTemp = v * pObj->m_FrictionCoefficient;
		vTemp -= a;
		vTemp *= ((1.0f - fExp) / pObj->m_FrictionCoefficient / pObj->m_FrictionCoefficient);
		dr += vTemp;
		pObj->m_Velocity = vel;
		return TRUE;
	}
	// If no friction
	// new velocity is given by:	v = v_0 + a * t
	// OURS: the LT1 oracle preserves a quarter-dt-squared displacement term.
	else
	{
		// Find the change in velocity...
		velocityDelta = a * dt;

		// Position delta...
		dr = v * dt;

		vTemp = a * (timeIntegral * 0.5f);
		dr += vTemp;

		// Add the final velocity to the new velocity.
		pObj->m_Velocity += velocityDelta;
		v = pObj->m_Velocity;
	}

	return TRUE;

	#undef v
	#undef a
	#undef dr
	#undef dt
}
