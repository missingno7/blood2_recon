// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/server/soundtrack.cpp). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Microsoft 1998 All Rights Reserved
// SoundTrack.cpp -- server sound tracks (sounds the server keeps and sends to the clients).
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Seeded unit (recon/seeded/managers): AVP2-Reconstructed src/server/soundtrack.cpp with our
//   back-evolution edits. Original: C:\proj\DE\MiniServ\SoundTrack.cpp (Shogo 2.2 debug build path
//   of SoundTrack.h); Blood II 2.1 Server.dll 0x29038..0x292ee (between SoundData.cpp and
//   stringmgr.cpp in link order).
// Back-evolved to 2.1 (proven by Server.dll CSoundTrack::Init 0x29038 / Update 0x2922d):
//   - Init: no m_Unknown5C, pitch shift, user sound type or user data; when the sound is not attached,
//     pObj is not reset (its stack home is read uninitialised in 2.1, a parameter slot);
//   - Init: SetSoundTrackChangeFlags takes the server manager (LT1 signature, Linux symbols);
//   - Update: the position change is collected in a change-flag word and sent once (LT1 form).
// Ours: the edits and comments.
#include "servermgr_lt1.h"

// LT1 spellings of the seed's Talon types (ours).
#define LTBOOL      BOOL
#define LTTRUE      TRUE
#define LTFALSE     FALSE
#define LTNULL      NULL
#define LTObject    DObject
#define LTMIN(a, b) ((a) < (b) ? (a) : (b))
#define CF_POSITION (1<<1)      // (ours: name; value 2 from Update, Shogo 2.2 debug build ORs 2 the same way)


// OURS: TU-local spelling of the duration getter. Shogo debug 0x616fe
// calls the member at 0x61c00, which returns the float at +0x10.
static inline float GetDuration(CSoundData *pData)
{
	return pData->m_fDuration;
}

LTBOOL CSoundTrack::Init(PlaySoundInfo *pPlaySoundInfo, float fStartTime,
	UsedFile *pFile, CSoundData *pSoundData)
{
	LTObject *pObj;
	float fExtraTime;

	if (!pPlaySoundInfo)
		return LTFALSE;

	m_wChangeFlags = 0;
	m_nClientRefs = 0;
	m_pFile = pFile;

	// Copy the playinfo information...
	m_dwFlags = pPlaySoundInfo->m_dwFlags;

	// Create link to object...
	if (m_dwFlags & (PLAYSOUND_ATTACHED | PLAYSOUND_CLIENTLOCAL))
	{
		pObj = (LTObject*)pPlaySoundInfo->m_hObject;
		if (!pObj)
		{
			m_fTimeLeft = 0.0f;
			SetRemove(LTTRUE);
			return LTFALSE;
		}

		// If it's an attachment, then we have to create an interlink, cuz object may go
		// away later...
		if (m_dwFlags & PLAYSOUND_ATTACHED)
			CreateInterLink(g_pServerMgr, pObj, this, LINKTYPE_SOUND);
		// The clientlocal sounds only need the object pointer this frame...
		else
			m_pClientLocalObject = pObj;
	}
	else
	{
		m_pInterLink = LTNULL;
	}

	m_nPriority = pPlaySoundInfo->m_nPriority;
	m_fOuterRadius = pPlaySoundInfo->m_fOuterRadius;
	m_fInnerRadius = pPlaySoundInfo->m_fInnerRadius;
	m_nVolume = pPlaySoundInfo->m_nVolume;

	// Need position from playsoundinfo if not attached...
	if (!(m_dwFlags & PLAYSOUND_ATTACHED))
	{
		if (m_dwFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT))
		{
			VEC_COPY(m_vPosition, pPlaySoundInfo->m_vPosition);
		}
	}
	// Need position from object if attached...
	else
	{
		if (m_dwFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT))
		{
			VEC_COPY(m_vPosition, pObj->m_Pos);
		}
	}

	m_bRemove = LTFALSE;

	// Check if server needs to keep track of time...
	if (pSoundData)
	{
		m_pSoundData = pSoundData;
		m_fDuration = GetDuration(m_pSoundData);

		// Give the client some extra time to finish first.
		fExtraTime = LTMIN(0.5f, m_fDuration * 0.5f);

		m_fTimeLeft = m_fDuration + fExtraTime;
	}
	else
	{
		m_pSoundData = LTNULL;
		m_fTimeLeft = 0.0f;
		m_fDuration = 0.0f;
	}

	m_fStartTime = fStartTime;

	// Get an id...
	if (sm_AllocateID(g_pServerMgr, &m_pIDLink, INVALID_OBJECTID) != DE_OK)
	{
		return LTFALSE;
	}

	// Assign the id...
	g_pServerMgr->m_ObjectMap[GetLinkID(m_pIDLink)].m_nRecordType = RECORDTYPE_SOUNDTRACK;
	g_pServerMgr->m_ObjectMap[GetLinkID(m_pIDLink)].m_pRecordData = this;

	SetSoundTrackChangeFlags(g_pServerMgr, this, 3);

	return LTTRUE;
}


void CSoundTrack::Update(float fDeltaTime)
{
	LTObject *pObj;
	WORD changeFlags;

	// Update the timer...
	if (m_fTimeLeft > fDeltaTime)
	{
		m_fTimeLeft -= fDeltaTime;
	}
	else
	{
		m_fTimeLeft = 0.0f;
	}

	if (GetRemove())
		return;

	// Check to see if we need to remove the track for some reason.  Only do
	// this if no handle.  If handle, then user always deletes...
	if (!(m_dwFlags & PLAYSOUND_GETHANDLE))
	{
		// Remove the track if timed out...
		if (!(m_dwFlags & PLAYSOUND_LOOP) && GetTimeLeft() <= 0.0f)
		{
			// Can only really remove when all the clients that know about have told us they are done with it...
			if (m_nClientRefs == 0)
			{
				SetRemove(LTTRUE);
				return;
			}
		}
	}

	if ((m_dwFlags & PLAYSOUND_ATTACHED) && (m_dwFlags & (PLAYSOUND_3D | PLAYSOUND_AMBIENT)))
	{
		pObj = GetObject();
		if (!pObj)
		{
			// If no handle, dump the sound...
			if (!(m_dwFlags & PLAYSOUND_GETHANDLE))
			{
				m_fTimeLeft = 0.0f;
				SetRemove(LTTRUE);
			}

			// Someone left a sound handle without an object!
			return;
		}

		changeFlags = 0;
		if (pObj->m_Pos.x != m_vPosition.x ||
			pObj->m_Pos.y != m_vPosition.y ||
			pObj->m_Pos.z != m_vPosition.z)
		{
			changeFlags |= CF_POSITION;
			VEC_COPY(m_vPosition, pObj->m_Pos);
		}

		if (changeFlags)
			SetSoundTrackChangeFlags(g_pServerMgr, this, changeFlags);
		}
	}
