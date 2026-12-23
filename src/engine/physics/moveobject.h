// Movement state and object movement entry points.
// Original file MoveObject.h, named in Shogo debug assertions.
// Related layouts in AVP2-Reconstructed and Jupiter. Shogo Linux names SetupBP.
// OURS: names where no counterpart is known.
// Reconstructed source, not original Monolith source.

#ifndef __MOVEOBJECT_H__
#define __MOVEOBJECT_H__

#include "bdefs.h"
#include "dobject_lt1.h"
#include "smoveabstract_lt1.h"

struct WorldBsp_t;

// MoveState is a struct in the movement function signatures.
struct MoveState
{
	void	Setup(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj, DDWORD bPriority);
	void	SetupBP(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj);

	struct WorldBsp_t	*m_pWorldBsp;
	SMoveAbstract		*m_pAbstract;
	DObject				*m_pObj;
	DDWORD				m_BPriority;
	DObject				**m_CustomTestObjects;
	DDWORD				m_nCustomTestObjects;

// OURS: the two movement units use the complete inline interface.
#ifdef __LT1_MOVE_MEMBERS__
	void	SetupCall()
	{
		m_bServer = m_pAbstract->IsServer();
	}

	void	Inherit(MoveState *pOther, DObject *pObj)
	{
		Setup(pOther->m_pWorldBsp, pOther->m_pAbstract, pObj, pOther->m_BPriority);
	}

    // MoveObject.cpp uses these members. Names follow AVP2-Reconstructed.
	DDWORD				m_bServer;
	DVector				*m_pStartPos;
	DVector				m_vDestPos;
	DVector				m_vDeltaPos;
	DVector				m_vMoveCenter;
	float				m_fMoveRadius;
	DVector				m_vMoveMin;
	DVector				m_vMoveMax;
	DMatrix				*m_pWMObjectTransform;
#else
    // Other callers need float arrays here because DVector constructors change their compiled code.
	DDWORD				m_bServer;
	DVector				*m_pStartPos;
	float				m_vDestPos[3];
	float				m_vDeltaPos[3];
	float				m_vMoveCenter[3];
	float				m_fMoveRadius;
	float				m_vMoveMin[3];
	float				m_vMoveMax[3];
	DMatrix				*m_pWMObjectTransform;
#endif
};

// SetupBP uses the object's push priority, as in Shogo Linux. Callers need DObject's definition.
inline void MoveState::Setup(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj, DDWORD bPriority)
{
	m_pWorldBsp = pWorldBsp;
	m_pAbstract = pAbstract;
	m_pObj = pObj;
	m_BPriority = bPriority;
	m_CustomTestObjects = NULL;
	m_nCustomTestObjects = 0;
}

inline void MoveState::SetupBP(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj)
{
	Setup(pWorldBsp, pAbstract, pObj, pObj->m_BPriority);
}

// bPushObjects: grow by moving the object (GrowDim), returning the size it got in newDims.
// bTrivialReject: do nothing if the dims are already these.
DRESULT	ChangeObjectDimensions(MoveState *pState, DVector &newDims, BOOL bPushObjects, BOOL bTrivialReject);	// Server.dll 0x17a10.
void	MoveObject(MoveState *pState, DVector newPos, DDWORD flags);	// Server.dll 0x15f5d. Shogo Linux gives the parameter types.

// MoveObject flags, named in AVP2-Reconstructed.
#define MO_DETACHSTANDING	(1<<0)
#define MO_SETCHANGEFLAG	(1<<1)
#define MO_MOVESTANDINGONS	(1<<2)
#define MO_TELEPORT			(1<<3)
#define MO_GOTHRUWORLD		(1<<4)		// Don't do world collision.

#endif  // __MOVEOBJECT_H__
