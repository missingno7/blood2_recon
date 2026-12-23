// Reconstructed source, not original Monolith source.
// Client movement and collision callbacks (Client.exe 0x121f0-0x122a7).
// The original cmoveabstract.cpp name follows later source; Shogo Mac names CMoveAbstract.
// Based on AVP2-Reconstructed src/client/cmoveabstract.cpp.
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
