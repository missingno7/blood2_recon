// RECONSTRUCTED SOURCE: motion.cpp, Blood II 2.1; not original Monolith source.
// Ancestry: AVP2-Reconstructed src/shared/motion.cpp, back-evolved to LT1.
// MotionInfo and DObject offsets reuse the proven LT1 manager view. Function/TU
// identity follows Shogo symbols and its placement before MoveObject.cpp.
// Local names/comments are seed-derived unless explicitly marked OURS.
// OURS: native-guided vector/scalar dataflow from Shogo Windows debug and ELF.
// Magnitudes: v/a, the clamp's v and vel use the MagSqr method (four out-of-line calls in Shogo debug
// and in both release images); the q and slopeVel tests are VEC_MAGSQR (inline arithmetic in Shogo
// debug; release reuses the q value for VEC_NORM's sqrt).
#include <math.h>
// OURS: use the LT1 world declaration shared with collision.cpp and a physics
// view of DObject. Names and offsets follow servermgr_lt1.h. Original include
// boundaries are uncertain. The released DVector operators are unchanged.
#include "bdefs.h"
#include "de_world_lt1.h"
// OURS: object header context hypothesis. AVP2 de_objects.h includes
// ltdynarray.h and the LT1 manager view includes the released Dynarray.h.
#include "Dynarray.h"

// OURS: partial layout as in collision.cpp, including the standing node.
class DObject
{
public:
    DBYTE       m_Unk_00[0x74];
    DVector     m_Velocity;
    DVector     m_Acceleration;
    float       m_FrictionCoefficient;
    DBYTE       m_Unk_90[0x98 - 0x90];
    DObject     *m_pStandingOn;
    Node        *m_pNodeStandingOn;
    DBYTE       m_Unk_A0[0xdc - 0xa0];
    DDWORD      m_InternalFlags;
};

#define IFLAG_APPLYPHYSICS (1<<6)

typedef struct MotionInfo_t
{
    DObject     *m_pObj;            // +0x00 [STRICT GetPhysicsVector] (A)
    float       m_dt;               // +0x04 (A)
    DDWORD      m_Flags;            // +0x08 (A)
    DVector     *m_pVelocity;       // +0x0c (A)
    DVector     *m_pAcceleration;   // +0x10 (A)
    DVector     m_Force;            // +0x14 [STRICT serverde_impl.cpp GetGlobalForce] (ours: names of the force fields)
    DVector     m_ForceDir;         // +0x20 [STRICT SetForce]
    float       m_ForceMag;         // +0x2c [STRICT SetForce]
    float       m_SlideRatio;       // +0x30 [ClientShell.cpp: inline CServerMgr ctor = -0.7071f] (A MotionState m_SlideRatio)
    DVector     m_Offset;           // +0x34 (A)

    // OURS: declaration from servermgr_lt1.h, original header boundary uncertain.
    void SetForce(DVector *pForce);
} MotionInfo;

// OURS: shared motion prototype as seen by the callers.
BOOL CalcMotion(MotionInfo *pInfo);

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
    // OURS: inferred alias for the two displacement terms. Other reads use m_dt directly.
    const float &dt = pInfo->m_dt;

    bFriction = FALSE;
    timeIntegral = pInfo->m_dt * pInfo->m_dt * 0.5f;
    accelDelta.Init();
    velocityMagSqr = v.MagSqr();
    accelMagSqr = a.MagSqr();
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
            {
                VEC_SET(pObj->m_Velocity, 0, 0, 0);
                VEC_SET(pObj->m_Acceleration, 0, 0, 0);
                pObj->m_InternalFlags &= ~IFLAG_APPLYPHYSICS;
                return FALSE;
            }
            if(pObj->m_pNodeStandingOn)
                n = &pObj->m_pNodeStandingOn->m_pPlane->m_Normal;
            else
            {
                n = &objectNormal;
                VEC_MULSCALAR(objectNormal, pInfo->m_ForceDir, -1.0f);
            }
            // OURS: LT1 constructs tangent directions with the released
            // reversed Cross convention; the AVP2 projection block is newer.
            if(accelMagSqr > 0.001f)
            {
                q = n->Cross(a);
                if(VEC_MAGSQR(q) > 0.1f)
                {
                    VEC_NORM(q);
                    slopeAccel = q.Cross(*n);
                    // OURS: scalar name; staging proven by Shogo debug 0x34769..0x3478e.
                    float fAccelMag = (float)sqrt(accelMagSqr);
                    a = slopeAccel * fAccelMag;
                }
            }
            if(velocityMagSqr > 0.001f)
            {
                q = n->Cross(v);
                if(VEC_MAGSQR(q) > 0.001f)
                {
                    VEC_NORM(q);
                    slopeVel = q.Cross(*n);
                }
                else
                {
                    VEC_INIT(slopeVel);
                }
                // OURS: scalar name; native normal dot has its own local.
                float fNormalDot = v.Dot(*n);
                if(fNormalDot < 0.001f)
                {
                    if(VEC_MAGSQR(slopeVel) < 0.001)
                    {
                        v.Init();
                        velocityMagSqr = 0;
                    }
                    else
                    {
                        if(fNormalDot <= -10.0f)
                        {
                            // OURS: scalar name; Shogo debug stages at 0x34959..0x34976.
                            float fClampScale = fNormalDot + 10.0f;
                            vTemp = *n * fClampScale;
                            v -= vTemp;
                            velocityMagSqr = v.MagSqr();
                        }
                        // OURS: scalar name; native reuses this slot for dot and magnitude.
                        float fTangent = slopeVel.Dot(v);
                        vel = slopeVel * fTangent;
                        fTangent = vel.MagSqr();
                        if(fTangent > 1.0f)
                            bFriction = TRUE;
                        else
                        {
                            v.Init();
                            velocityMagSqr = 0;
                        }
                    }
                }
                if(velocityMagSqr >= 0.1f && pInfo->m_ForceMag > 0.001f)
                {
                    // OURS: scalar name; Shogo debug stages force dot at 0x34aa5.
                    float fForceDot = pInfo->m_Force.Dot(*n);
                    if(fForceDot < pInfo->m_SlideRatio * pInfo->m_ForceMag)
                    {
                        vTemp = *n * fForceDot;
                        accelDelta += vTemp;
                    }
                    else
                        accelDelta += pInfo->m_Force;
                }
            }
        }
        else
            accelDelta += pInfo->m_Force;
    }
    else if(velocityMagSqr < 0.1f && accelMagSqr < 0.1f)
    {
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
		fExp = (float)exp(-pObj->m_FrictionCoefficient * pInfo->m_dt);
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
	}
	// If no friction
	// new velocity is given by:	v = v_0 + a * t
	// OURS: the LT1 oracle preserves a quarter-dt-squared displacement term.
	else
	{
		// Find the change in velocity...
		velocityDelta = a * pInfo->m_dt;

		// Position delta...
		dr = v * dt;

		vTemp = a * (timeIntegral * 0.5f);
		dr += vTemp;

		// Add the final velocity to the new velocity.
		pObj->m_Velocity += velocityDelta;
		v = pObj->m_Velocity;
	}

	// OURS: Shogo debug 0x34dd1 joins the no-friction path at 0x34ec9.
	return TRUE;

	#undef v
	#undef a
	#undef dr
}
