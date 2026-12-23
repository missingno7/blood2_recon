// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/server/interlink.cpp). See docs/licensing.md.
// Links server objects and sound tracks, and breaks links when their targets go away.
// Original file name unknown. AVP2-Reconstructed uses interlink.cpp.
// Function names and parameter types follow Shogo Linux.
// Reconstructed source, not original Monolith source.
#include "servermgr_lt1.h"
#include "quat_lt1.h"

#define uint32          DDWORD

static BOOL DoesLinkExist(DObject *pOwner, void *pOther, uint32 linkType);

void DisconnectLinks(CServerMgr *pServerMgr, DObject *pOwner, void *pOther)
{
	DLink *pListHead, *pCur, *pNext;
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
				((CSoundTrack*)pLink->m_pOther)->m_pInterLink = NULL;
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


void BreakInterLinks(CServerMgr *pServerMgr, DObject *pObj, uint32 linkType, BOOL bNotify)
{
	DLink *pListHead, *pCur, *pNext;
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
					pSoundTrack->SetRemove(TRUE);
				}
				pSoundTrack->m_pInterLink = NULL;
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


DRESULT CreateInterLink(CServerMgr *pServerMgr, DObject *pOwner, void *pOther, uint32 linkType)
{
	InterLink *pLink;
	DLink *pOwnerLink, *pOtherLink;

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
		dl_Insert(&((DObject*)pOther)->sd->m_Links, pOtherLink);
	}

	return LT_OK;
}


static BOOL DoesLinkExist(DObject *pOwner, void *pOther, uint32 linkType)
{
	DLink *pListHead, *pCur;
	InterLink *pLink;

	pListHead = &pOwner->sd->m_Links;
	pCur = pListHead->m_pNext;
	while (pCur != pListHead)
	{
		pLink = (InterLink*)pCur->m_pData;

		if (pLink->m_Type == linkType && pLink->m_pOwner == pOwner && pLink->m_pOther == pOther)
			return TRUE;

		pCur = pCur->m_pNext;
	}

	return FALSE;
}
