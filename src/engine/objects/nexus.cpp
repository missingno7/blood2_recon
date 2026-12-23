// Notifies an object's leeches of its events.
// Original file name unknown. Shogo symbols name Nexus::SendMessage and debug asserts name nexus.h.
// Based on AVP2-Reconstructed src/shared/nexus.cpp. OURS: the nexus_SendMessage spelling.
// Server.dll 0x1a318, Client.exe 0x41850.
// Reconstructed source, not original Monolith source.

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
