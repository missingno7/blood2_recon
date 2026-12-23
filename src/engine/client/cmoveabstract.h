// Reconstructed source, not original Monolith source.
// Client movement callbacks. Original header name unknown.
// Shogo Mac names CMoveAbstract. AVP2 and Jupiter have cmoveabstract.h.
#ifndef __CMOVEABSTRACT_H__
#define __CMOVEABSTRACT_H__

// The client's move abstraction (cmoveabstract.cpp; vtable Client.exe 0x47f678, the 12 SMoveAbstract slots).
class CMoveAbstract
{
public:
					CMoveAbstract(CClientMgr *pClientMgr)	{m_pClientMgr = pClientMgr;}

	virtual void	SetObjectChangeFlags(DObject *pObj, DDWORD flags);
	virtual CollisionInfo*& GetCollisionInfo();
	virtual void	DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag);
	virtual void	PutObjectInContainer(DObject *pObj, DObject *pContainer);
	virtual void	BreakContainerLinks(DObject *pObj);
	virtual void			MoveAttachments(MoveState *pState);
	virtual BOOL	ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee);
	virtual void	DoCrush(DObject *pObject, DObject *pCrusher);
	virtual void	CheckMaxPos(MoveState *pState, DVector *pPos);
	virtual BOOL	IsServer();
	virtual BOOL	CanOptimizeObject(DObject *pObj);
	virtual char*	GetObjectClassName(DObject *pObj);

	CClientMgr		*m_pClientMgr;	// +0x04
};

#endif  // __CMOVEABSTRACT_H__
