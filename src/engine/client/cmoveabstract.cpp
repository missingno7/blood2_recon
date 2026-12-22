// cmoveabstract.cpp -- the client's MoveAbstract: how MoveObject talks to the client (touch notification
// to the client shell, collision info; no change flags, containers, crushing or attachments on the client).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file name: cmoveabstract.cpp (AVP2/Jupiter; Mac Shogo class CMoveAbstract). Blood II 2.1
//   Client.exe 0x121f0..0x122a7 (after ClientMgr.cpp, before collision.cpp), vtable 0x47f678.
// Seed: AVP2-Reconstructed src/client/cmoveabstract.cpp. Back-evolved to 2.1 (Client.exe code, slot by slot):
//   SetObjectChangeFlags / PutObjectInContainer / DoCrush / CheckMaxPos share one empty body (0x121f0,
//   `ret 8`); BreakContainerLinks and MoveAttachments are empty and IsServer / CanOptimizeObject return 0
//   (folded by the linker with other trivial bodies: 0x6ab40, 0x6c0b0, 0x6ab30); DoTouchNotify calls the C
//   ClientShellDE OnTouchNotify (no poly reset); ShouldPushObject only pushes for the moving object of a
//   custom-test move; GetObjectClassName returns "CLIENT-OBJECT".
// Ours: comments.
#include "bdefs.h"
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "clientshell_de.h"
#include "moveobject.h"
#include "cmoveabstract.h"


void CMoveAbstract::SetObjectChangeFlags(DObject *pObj, DDWORD flags)
{
}

CollisionInfo*& CMoveAbstract::GetCollisionInfo()
{
	return m_pClientMgr->m_pCollisionInfo;
}

void CMoveAbstract::DoTouchNotify(DObject *pMain, DObject *pTouching, DVector &stopVel, float forceMag)
{
	if(m_pClientMgr->m_pCollisionInfo)
	{
		m_pClientMgr->m_pCollisionInfo->m_vStopVel = stopVel;
		m_pClientMgr->m_pCollisionInfo->m_hObject = (HOBJECT)pTouching;

		if(m_pClientMgr->m_pClientShell)
		{
			m_pClientMgr->m_pClientShell->OnTouchNotify(m_pClientMgr->m_pClientShell, (HOBJECT)pMain,
				m_pClientMgr->m_pCollisionInfo, forceMag);
		}
	}
}

// Container membership is maintained by server movement.
void CMoveAbstract::PutObjectInContainer(DObject *pObj, DObject *pContainer)
{
}

void CMoveAbstract::BreakContainerLinks(DObject *pObj)
{
}

void CMoveAbstract::MoveAttachments(MoveState *pState)
{
}

BOOL CMoveAbstract::ShouldPushObject(MoveState *pState, DObject *pPusher, DObject *pPushee)
{
	return pState->m_CustomTestObjects && pState->m_pObj == pPusher;
}

void CMoveAbstract::DoCrush(DObject *pObject, DObject *pCrusher)
{
}

void CMoveAbstract::CheckMaxPos(MoveState *pState, DVector *pPos)
{
}

BOOL CMoveAbstract::IsServer()
{
	return FALSE;
}

BOOL CMoveAbstract::CanOptimizeObject(DObject *pObj)
{
	return FALSE;
}

char* CMoveAbstract::GetObjectClassName(DObject *pObj)
{
	return "CLIENT-OBJECT";
}
