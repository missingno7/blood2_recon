// Adapts object movement to the server's notifications, containers, and attachments.
// Original file name unknown. AVP2-Reconstructed uses smoveabstract.cpp.
// Based on AVP2-Reconstructed src/server/smoveabstract.cpp and Shogo Linux symbols.
// Reconstructed source, not original Monolith source.
// OURS: infer the inline ServerMgr.h definitions shared with server_interface.cpp.
#include "servermgr_lt1.h"
#include "servermgr_inl.h"
#undef __SERVERMGR_INLINES__
#include "moveobject.h"
#include "s_Object.h"
#include "physics_lt.h"  // OURS: LT1 movement header context as in MoveObject.cpp.
#include "impl_common.h"  // OURS: original include list uncertain.

extern float g_DebugMaxPos;		// Original console name DebugMaxPos comes from the error message.


void SMoveAbstract::SetObjectChangeFlags(DObject *pObj, DDWORD flags)
{
	::SetObjectChangeFlags(m_pServerMgr, pObj, flags);
}

CollisionInfo*& SMoveAbstract::GetCollisionInfo()
{
	return m_pServerMgr->m_pCollisionInfo;
}

void SMoveAbstract::DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag)
{
	if(m_pServerMgr->m_pCollisionInfo)
	{
		m_pServerMgr->m_pCollisionInfo->m_vStopVel = stopVel;
		m_pServerMgr->m_pCollisionInfo->m_hObject = pTouching;

		pMain->sd->m_pClass->m_EngineMessageFn(pMain->sd->m_pObject, MID_TOUCHNOTIFY, pTouching, forceMag);
	}
}

void SMoveAbstract::DoCrush(DObject *pObject, DObject *pCrusher)
{
	pObject->sd->m_pClass->m_EngineMessageFn(pObject->sd->m_pObject, MID_CRUSH, pCrusher, 0.0f);
}

void SMoveAbstract::PutObjectInContainer(DObject *pObj, DObject *pContainer)
{
	// Link them together.
	CreateInterLink(m_pServerMgr, pContainer, pObj, LINKTYPE_CONTAINER);
}

void SMoveAbstract::BreakContainerLinks(DObject *pObj)
{
	BreakInterLinks(m_pServerMgr, pObj, LINKTYPE_CONTAINER, FALSE);
}

void SMoveAbstract::MoveAttachments(MoveState *pState)
{
	Attachment *pAttachment;
	DObject *pAttachedObj;
	MoveState moveState;
	DVector newPos;

	pAttachment = pState->m_pObj->m_Attachments;
	while(pAttachment)
	{
		pAttachedObj = sm_FindObject(m_pServerMgr, pAttachment->m_nChildID);
		if(pAttachedObj)
		{
			newPos = pState->m_pObj->m_Pos + pAttachment->m_OffsetPos;
			moveState.SetupBP(pState->m_pWorldBsp, pState->m_pAbstract, pAttachedObj);
			MoveObject(&moveState, newPos, MO_DETACHSTANDING|MO_MOVESTANDINGONS|MO_TELEPORT);
		}

		pAttachment = pAttachment->m_pNext;
	}
}


BOOL SMoveAbstract::ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee)
{
	return pState->m_BPriority > pPushee->m_BPriority;
}

void SMoveAbstract::CheckMaxPos(MoveState *pState, DVector *pPos)
{
	if(g_DebugMaxPos > 0.0f && pPos->MagSqr() > g_DebugMaxPos * g_DebugMaxPos)
	{
		dsi_PrintToConsole("Server: position larger than 'DebugMaxPos'");
		dsi_PrintToConsole("Object class: %s, position (%.2f, %.2f, %.2f)", pState->m_pObj->sd->m_pClass->m_ClassName,
			pPos->x, pPos->y, pPos->z);
	}
}

BOOL SMoveAbstract::IsServer()
{
	return TRUE;
}

BOOL SMoveAbstract::CanOptimizeObject(DObject *pObj)
{
	return ::CanOptimizeObject(pObj);
}

char* SMoveAbstract::GetObjectClassName(DObject *pObject)
{
	return pObject->sd->m_pClass->m_ClassName;
}

void FullMoveObject(CServerMgr *pServerMgr, DObject *pObj, DVector *pP1, DDWORD flags)
{
	MoveState moveState;

	if(!pServerMgr->m_pWorld)
		return;

	moveState.SetupBP(pServerMgr->m_pWorld->m_pWorldBsp, pServerMgr->m_pMoveAbstract, pObj);
	MoveObject(&moveState, *pP1, flags);
}
