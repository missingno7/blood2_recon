// nexus.cpp -- the LT1 nexus: leeches attached to an engine object are told about its events.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Evidence: Blood II 2.1 Server.dll 0x1a318 / Client.exe 0x41850 is the only function between leech.cpp
//   (ld_TermLeechBank) and objectmgr.cpp (BaseTerm), the link-order slot of a nexus.cpp; the other nexus
//   operations are nexus.h inlines (assert path "\Proj\De\Shared\nexus.h"; nexus_CreateLeech/nexus_AddLeech).
//   Shogo Linux server.dll has the unit as class Nexus (SendMessage__5NexusiPv between the movement code and
//   objectmgr's BaseInit); LT1 is the C form: released basetypes_de.h struct Nexus ("set in nexus_Init").
// Seed: AVP2-Reconstructed src/shared/nexus.cpp Nexus::SendMessage (statement shape; singly linked there).
// Ours: the name nexus_SendMessage (nexus_ prefix of basetypes_de.h + Shogo Linux method name), comments.

#include "bdefs.h"
#include "dlink.h"
#include "leech_lt1.h"
#include "nexus.h"


// Every leech of the nexus gets the message, through its definition and the definition's parents.
DRESULT nexus_SendMessage(Nexus *pNexus, int msg, void *pUserData)
{
	DLink *pCur, *pNext;
	Leech *pLeech;
	LeechDef *pDef;

	pCur = pNexus->m_LeechHead.m_pNext;
	while(pCur != (DLink*)&pNexus->m_LeechHead)
	{
		pNext = pCur->m_pNext;

		pLeech = (Leech*)pCur->m_pData;
		pDef = pLeech->m_pDef;
		while(pDef)
		{
			pDef->m_Fn(pNexus, pLeech, msg, pUserData);
			pDef = pDef->m_pParent;
		}

		pCur = pNext;
	}

	return DE_OK;
}
