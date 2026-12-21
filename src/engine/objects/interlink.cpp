// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/server/interlink.cpp). See docs/licensing.md.
// interlink.cpp -- links between server objects (and from objects to sound tracks) that are broken
// when either side goes away.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/interlink.cpp with our back-evolution
//   edits. Original file name: interlink.cpp (seed; Blood II 2.1 Server.dll 0x110ed..0x1134c between
//   impl_common.cpp and lasm.cpp in link order). Names: DisconnectLinks, BreakInterLinks,
//   CreateInterLink, DoesLinkExist (Shogo Linux symbols, with LT1 parameter lists).
// Back-evolved to 2.1 (Server.dll code): no object-reference link type (no STL list); DisconnectLinks
//   has no bDisconnectAll and walks the whole list; CreateInterLink always checks for an existing link
//   and fills the link after both allocations; MID_LINKBROKEN goes through the C ClassDef engine
//   message function without an object check.
// Ours: the edits and comments.
#include "servermgr_lt1.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTRESULT        DRESULT
#define LTBOOL          BOOL
#define LTTRUE          TRUE
#define LTFALSE         FALSE
#define LTNULL          NULL
#define LTLink          DLink
#define LTObject        DObject
#define uint32          DDWORD

static LTBOOL DoesLinkExist(LTObject *pOwner, void *pOther, uint32 linkType);

void DisconnectLinks(CServerMgr *pServerMgr, LTObject *pOwner, void *pOther)
{
	LTLink *pListHead, *pCur, *pNext;
	InterLink *pLink;

	pListHead = &pOwner->sd->m_Links;
	pCur = pListHead->m_pNext;
	while (pCur != pListHead)
	{
		pNext = pCur->m_pNext;
		pLink = (InterLink*)pCur->m_pData;

		if ((pLink->m_Type == LINKTYPE_INTERLINK || pLink->m_Type == LINKTYPE_SOUND) &&
			pLink->m_pOwner == pOwner && pLink->m_pOther == pOther)
		{
			if (pLink->m_Type == LINKTYPE_SOUND)
			{
				((CSoundTrack*)pLink->m_pOther)->m_pInterLink = LTNULL;
			}
			else
			{
				dl_Remove(pLink->m_pOtherLink);
				g_DLinkBank.Free(pLink->m_pOtherLink);
			}

			dl_Remove(pLink->m_pOwnerLink);
			g_DLinkBank.Free(pLink->m_pOwnerLink);
			sb_Free(&pServerMgr->m_InterLinkBank, pLink);
		}

		pCur = pNext;
	}
}


void BreakInterLinks(CServerMgr *pServerMgr, LTObject *pObj, uint32 linkType, LTBOOL bNotify)
{
	LTLink *pListHead, *pCur, *pNext;
	InterLink *pLink;
	CSoundTrack *pSoundTrack;

	pListHead = &pObj->sd->m_Links;
	pCur = pListHead->m_pNext;
	while (pCur != pListHead)
	{
		pNext = pCur->m_pNext;

		pLink = (InterLink*)pCur->m_pData;
		if (pLink->m_Type == linkType)
		{
			// Kill the sound...
			if (pLink->m_Type == LINKTYPE_SOUND)
			{
				pSoundTrack = (CSoundTrack*)pLink->m_pOther;
				if (!(pSoundTrack->m_dwFlags & PLAYSOUND_GETHANDLE))
				{
					pSoundTrack->m_fTimeLeft = 0.0f;
					pSoundTrack->SetRemove(LTTRUE);
				}
				pSoundTrack->m_pInterLink = LTNULL;
			}
			else
			{
				// Notify the owner that the link is being broken.
				if (bNotify)
				{
					pLink->m_pOwner->sd->m_pClass->m_EngineMessageFn(pLink->m_pOwner->sd->m_pObject,
						MID_LINKBROKEN, pLink->m_pOther, 0.0f);
				}

				// Detach the links between the two.
				dl_Remove(pLink->m_pOtherLink);

				// Free stuff.
				g_DLinkBank.Free(pLink->m_pOtherLink);
			}

			// Detach the links between the two.
			dl_Remove(pLink->m_pOwnerLink);

			// Free stuff.
			g_DLinkBank.Free(pLink->m_pOwnerLink);
			sb_Free(&pServerMgr->m_InterLinkBank, pLink);
		}

		pCur = pNext;
	}
}


LTRESULT CreateInterLink(CServerMgr *pServerMgr, LTObject *pOwner, void *pOther, uint32 linkType)
{
	InterLink *pLink;
	LTLink *pOwnerLink, *pOtherLink;

	// Don't link them if they already are.
		if (DoesLinkExist(pOwner, pOther, linkType))
			return LT_OK;

	if (pOwner == pOther)
		return LT_ERROR;

	pLink = (InterLink*)sb_Allocate(&pServerMgr->m_InterLinkBank);
	pOwnerLink = g_DLinkBank.Allocate();
	pOwnerLink->m_pData = pLink;

	pLink->m_Type = linkType;
	pLink->m_pOwner = pOwner;
	pLink->m_pOther = pOther;
	pLink->m_pOwnerLink = pOwnerLink;
	dl_Insert(&pOwner->sd->m_Links, pOwnerLink);

	if (linkType == LINKTYPE_SOUND)
	{
		((CSoundTrack*)pOther)->m_pInterLink = pLink;
	}
	else
	{
		pOtherLink = g_DLinkBank.Allocate();
		pOtherLink->m_pData = pLink;
		pLink->m_pOtherLink = pOtherLink;
		dl_Insert(&((LTObject*)pOther)->sd->m_Links, pOtherLink);
	}

	return LT_OK;
}


static LTBOOL DoesLinkExist(LTObject *pOwner, void *pOther, uint32 linkType)
{
	LTLink *pListHead, *pCur;
	InterLink *pLink;

	pListHead = &pOwner->sd->m_Links;
	pCur = pListHead->m_pNext;
	while (pCur != pListHead)
	{
		pLink = (InterLink*)pCur->m_pData;

		if (pLink->m_Type == linkType && pLink->m_pOwner == pOwner && pLink->m_pOther == pOther)
			return LTTRUE;

		pCur = pCur->m_pNext;
	}

	return LTFALSE;
}
