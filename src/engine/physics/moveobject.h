// Evidence: Shogo Linux symbols and Blood II se_InitWorldModel layout.
// Original header: moveobject.h (descendant filename); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// moveobject.h -- object movement state (MoveObject.cpp).
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: MoveObject.cpp is a Blood II 2.1 translation unit (link order ... < model_ops < MoveObject <
//   NetMgr < ...); the header name is a hypothesis (AVP2-Reconstructed / Jupiter moveobject.h).
// MoveState: LT1 layout from se_InitWorldModel (Server.dll 0x2022a: a 0x64-byte local set up by the inline
//   SetupBP); names (A) AVP2 MoveState, SetupBP and ChangeObjectDimensions's parameter types: Shogo Linux
//   symbols (MoveState::SetupBP(WorldBsp_t*, MoveAbstract*, DObject*), ChangeObjectDimensions(MoveState*,
//   _CVector<float>&, int, int)). The movement members have Jupiter names; everything else here is OURS.

#ifndef __MOVEOBJECT_H__
#define __MOVEOBJECT_H__

struct WorldBsp_t;
class SMoveAbstract;
class DObject;

// VC5 names in the movement units use PAUMoveState, as in the SMoveAbstract declaration.
struct MoveState
{
	void	Setup(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj, DDWORD bPriority);
	void	SetupBP(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj);

	struct WorldBsp_t	*m_pWorldBsp;		// 0x00
	SMoveAbstract		*m_pAbstract;		// 0x04
	DObject				*m_pObj;			// 0x08
	DDWORD				m_BPriority;		// 0x0c
	DObject				**m_CustomTestObjects;	// 0x10
	DDWORD				m_nCustomTestObjects;	// 0x14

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

	// Used internally by MoveObject.cpp (A names; offsets (MoveObject.cpp)).
	DDWORD				m_bServer;			// 0x18
	DVector				*m_pStartPos;		// 0x1c
	DVector				m_vDestPos;			// 0x20
	DVector				m_vDeltaPos;			// 0x2c
	DVector				m_vMoveCenter;		// 0x38
	float				m_fMoveRadius;		// 0x44
	DVector				m_vMoveMin;			// 0x48
	DVector				m_vMoveMax;			// 0x54
	DMatrix				*m_pWMObjectTransform;	// 0x60 (RotateWorldModel)
#else
	// The same members for the other units. The vectors are spelled float[3]: DVector members
	// add constructors to MoveState there and change unrelated functions.
	DDWORD				m_bServer;			// 0x18
	DVector				*m_pStartPos;		// 0x1c
	float				m_vDestPos[3];		// 0x20
	float				m_vDeltaPos[3];		// 0x2c
	float				m_vMoveCenter[3];	// 0x38
	float				m_fMoveRadius;		// 0x44
	float				m_vMoveMin[3];		// 0x48
	float				m_vMoveMax[3];		// 0x54
	DMatrix				*m_pWMObjectTransform;
#endif
};

// Inline (no calls in the 2.1 code); SetupBP calls Setup with the object's push priority (Shogo Linux
// bodies of both). The caller must have DObject's definition.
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
DRESULT	ChangeObjectDimensions(MoveState *pState, DVector &newDims, BOOL bPushObjects, BOOL bTrivialReject);	// 0x17a10 (S)
void	MoveObject(MoveState *pState, DVector newPos, DDWORD flags);	// 0x15f5d (S: MoveObject(MoveState*, _CVector<float>, unsigned long); A: void)

// MoveObject flags (A names; values (SMoveAbstract::MoveAttachments: 0xd)).
#define MO_DETACHSTANDING	(1<<0)
#define MO_SETCHANGEFLAG	(1<<1)
#define MO_MOVESTANDINGONS	(1<<2)
#define MO_TELEPORT			(1<<3)
#define MO_GOTHRUWORLD		(1<<4)		// Don't do world collision.

#endif  // __MOVEOBJECT_H__
