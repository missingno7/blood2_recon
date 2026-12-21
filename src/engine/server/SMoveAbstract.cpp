// SMoveAbstract.cpp -- the server's MoveAbstract: how MoveObject talks to the server (change flags,
// touch/crush notifications, containers, attachments, push priority) and FullMoveObject.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/smoveabstract.cpp with our
//   back-evolution edits. Original file name: SMoveAbstract.cpp (class name; hypothesis); Blood II 2.1
//   Server.dll 0x28be6..0x28e5e (after the SLMessageHelper functions, before SoundData.cpp).
// Names: the 12 SMoveAbstract methods and FullMoveObject (Shogo Linux symbols, vtable order = Server.dll
//   vtable 0x42bc0).
// Back-evolved to 2.1 (Server.dll code): C-style ClassDef engine messages (sd->m_pClass->m_EngineMessageFn);
//   no polygon reset in DoTouchNotify; containers do not set IFLAG_APPLYPHYSICS; attachments are only
//   offset by the parent's position and always teleported (no rotation); no move counters in
//   FullMoveObject; LT1 MoveState::SetupBP.
// Ours: the edits and comments.
// OURS: infer the inline ServerMgr.h definitions shared with server_interface.cpp.
#define __SERVERMGR_INLINES__
#include "servermgr_lt1.h"
#undef __SERVERMGR_INLINES__
#include "moveobject.h"
#include "s_Object.h"
#include "physics_lt.h"  // OURS: LT1 movement header context as in MoveObject.cpp.
#include "impl_common.h"  // OURS: original include list uncertain.

extern float g_DebugMaxPos;		// console variable DebugMaxPos (Server.dll 0x4eecc; name from the message)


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
		m_pServerMgr->m_pCollisionInfo->m_hObject = (HOBJECT)pTouching;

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
	DVector newPos;
	MoveState moveState;

	for(pAttachment=pState->m_pObj->m_Attachments; pAttachment; pAttachment=pAttachment->m_pNext)
	{
		pAttachedObj = sm_FindObject(m_pServerMgr, pAttachment->m_nChildID);
		if(pAttachedObj)
		{
			newPos = pState->m_pObj->m_Pos + pAttachment->m_OffsetPos;
			moveState.Setup(pState->m_pWorldBsp, pState->m_pAbstract, pAttachedObj, pAttachedObj->m_BPriority);
			MoveObject(&moveState, newPos, MO_DETACHSTANDING|MO_MOVESTANDINGONS|MO_TELEPORT);
				}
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

	if(pServerMgr->m_pWorld)
	{
		moveState.SetupBP(pServerMgr->m_pWorld->m_pWorldBsp, pServerMgr->m_pMoveAbstract, pObj);
	MoveObject(&moveState, *pP1, flags);
}
	}
