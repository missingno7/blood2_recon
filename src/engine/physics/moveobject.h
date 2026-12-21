// Evidence: Shogo Linux symbols and Blood II se_InitWorldModel layout.
// Original header: moveobject.h (descendant filename); attribution details remain below.
// Seed/licence: descendants are structural evidence of unclear licence; no new seed text here.
// OURS: header text, comments and uncertain names are reconstruction work, not original source.
// Verification: consuming whole TUs are compiled for both images; engverify supplies strict status.
// moveobject.h -- object movement state (MoveObject.cpp).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Original: MoveObject.cpp is a Blood II 2.1 translation unit (link order ... < model_ops < MoveObject <
//   NetMgr < ...); the header name is a hypothesis (AVP2-Reconstructed / Jupiter moveobject.h).
// MoveState: LT1 layout from se_InitWorldModel (Server.dll 0x2022a: a 0x64-byte local set up by the inline
//   SetupBP); names (A) AVP2 MoveState, SetupBP and ChangeObjectDimensions's parameter types: Shogo Linux
//   symbols (MoveState::SetupBP(WorldBsp_t*, MoveAbstract*, DObject*), ChangeObjectDimensions(MoveState*,
//   _CVector<float>&, int, int)). Everything else here is OURS.

#ifndef __MOVEOBJECT_H__
#define __MOVEOBJECT_H__

struct WorldBsp_t;
class SMoveAbstract;
class DObject;

class MoveState
{
public:
	void	Setup(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj, DDWORD bPriority);
	void	SetupBP(struct WorldBsp_t *pWorldBsp, SMoveAbstract *pAbstract, DObject *pObj);

	struct WorldBsp_t	*m_pWorldBsp;		// 0x00
	SMoveAbstract		*m_pAbstract;		// 0x04
	DObject				*m_pObj;			// 0x08
	DDWORD				m_BPriority;		// 0x0c
	DObject				**m_CustomTestObjects;	// 0x10
	DDWORD				m_nCustomTestObjects;	// 0x14

#ifdef __MOVEOBJECT_CPP__	// OURS: TU-context guard -- the members MoveObject.cpp uses; the other includers keep
							// the declaration count they were matched with (serverde_impl.cpp si_AnyPointsOn*: LOG.md)
	// Inline (A, Shogo Linux MoveState::SetupCall / Inherit); Server.dll keeps out-of-line copies after
	// MoveObject (0x1641c, 0x1642c).
	void	SetupCall()
	{
		m_bServer = m_pAbstract->IsServer();
	}

	void	Inherit(MoveState *pOther, DObject *pObj)
	{
		Setup(pOther->m_pWorldBsp, pOther->m_pAbstract, pObj, pOther->m_BPriority);
	}

	// Used internally by MoveObject.cpp (A names; offsets [STRICT MoveObject.cpp]).
	DDWORD				m_bServer;			// 0x18
	DVector				*m_pStartPos;		// 0x1c
	DVector				m_DestPos;			// 0x20
	DVector				m_Delta;			// 0x2c
	DVector				m_MoveCenter;		// 0x38
	float				m_MoveRadius;		// 0x44
	DVector				m_MoveMin;			// 0x48
	DVector				m_MoveMax;			// 0x54
	DMatrix				*m_pWMObjectTransform;	// 0x60 (RotateWorldModel)
#else
	BYTE				m_Unk_18[0x64 - 0x18];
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

DRESULT	ChangeObjectDimensions(MoveState *pState, DVector &newDims, BOOL bClient, BOOL bForce);	// 0x17a10 (S)
void	MoveObject(MoveState *pState, DVector newPos, DDWORD flags);	// 0x15f5d (S: MoveObject(MoveState*, _CVector<float>, unsigned long); A: void)

// MoveObject flags (A names; values [STRICT SMoveAbstract::MoveAttachments: 0xd]).
#define MO_DETACHSTANDING	(1<<0)
#define MO_MOVESTANDINGONS	(1<<2)
#define MO_TELEPORT			(1<<3)

#endif  // __MOVEOBJECT_H__
