// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\voicemgr.cpp -- the voice manager: starts sounds (local / ambient / 3D), keeps
// them in a list, and every frame decides which sounds in range own one of the voice slots
// (static slots per voice type, then dynamic slots, then stealing by voice type priority and
// sound priority), updates the voiced sounds and retires the finished ones.
//
// PROVENANCE (docs/GOALS.md section 7)
//   original path : D:\proj\DE\Build\SoftSound\voicemgr.cpp (debug SoftSnd.dll __FILE__)
//   recovered     : every function, statement order, locals and asserts from the unoptimised
//                   debug SoftSnd.dll of 1998-10-16 (assert expressions original text, lines
//                   original, kept with #line); the release softsnd.dll proves the code strictly
//                   (scripts/build_drivers.py, recon/drivers/manifest.json).
//   ours          : names except those in assert expressions, comments, the source layout
//                   between the recovered line numbers.
//   class         : DEBUG_BUILD_GUIDED
//   note          : the listener position copy is a local CSndVector (voicemgr.h) initialised by
//                   Init(x, y, z) -- debug build: constructor + Init call; release build: the float
//                   argument copy (fld/fstp) that only such an inline produces.
//   release delta : the two slot stealing tests of Update are simpler in the release build: a sound
//                   takes a slot from a lower voice type priority (dynamic slots) or a lower sound
//                   priority (static slots); the debug build of 1998-10-16 also let a sound that
//                   had never played take a slot from an equal priority.
//   original bugs : kept on purpose (docs/GOALS.md section 15): in the static slot search of
//                   Update a better victim is stored into pLowSlot instead of pTypeSlot (both
//                   builds), so the first matching static slot is always the one considered.
// ---------------------------------------------------------------------------------------------
#include <assert.h>
#include "dsndmgr.h"
#include "dsmstrm.h"
#include "struct_bank.h"
#include "basetypes_de.h"
#include "softsound.h"
#include "sound.h"
#include "voicemgr.h"


BOOL CVoiceMgr::Init(unsigned short iStaticSlots, unsigned short iDynamicSlots, unsigned char *pStaticTypes,
	unsigned char nNumTypes, unsigned char *pTypePriorities)
{
	DWORD	i;

#line 28
	assert(iStaticSlots + iDynamicSlots <= MAX_VOICES);

	Term();

	m_nNumPlaying = 0;
	m_nStaticSlots = iStaticSlots;
	m_nDynamicSlots = iDynamicSlots;
	if(m_nStaticSlots + m_nDynamicSlots > MAX_VOICES)
	{
		if(m_nStaticSlots > MAX_VOICES)
			m_nStaticSlots = MAX_VOICES;

		m_nDynamicSlots = MAX_VOICES - m_nStaticSlots;
	}

	m_nTotalSlots = m_nDynamicSlots + m_nStaticSlots;
	m_pSlots = new CVoiceSlot[m_nTotalSlots];
	if(!m_pSlots)
		return FALSE;

	for(i=0; i < m_nStaticSlots; i++)
	{
		if(pStaticTypes)
			m_pSlots[i].Init(pStaticTypes[i]);
		else
			m_pSlots[i].Init(0);
	}

	for(i=m_nStaticSlots; i < m_nTotalSlots; i++)
		m_pSlots[i].Init(0);

	if(nNumTypes && pTypePriorities)
	{
		m_pTypePriorities = new unsigned char[nNumTypes];
		if(!m_pTypePriorities)
		{
			delete [] m_pSlots;
			return FALSE;
		}

		m_nNumTypes = nNumTypes;
		for(i=0; i < m_nNumTypes; i++)
			m_pTypePriorities[i] = pTypePriorities[i];
	}
	else
	{
		m_pTypePriorities = new unsigned char[1];
		if(!m_pTypePriorities)
		{
			delete [] m_pSlots;
			return FALSE;
		}

		m_nNumTypes = 1;
		m_pTypePriorities[0] = 0;
	}

	m_fVolume = 1.0f;
	sb_Init(&m_SoundBank, sizeof(SoundInstance), 20);
	return TRUE;
}


void CVoiceMgr::Term()
{
	KillAll();

	if(m_pSlots)
	{
		delete [] m_pSlots;
		m_pSlots = NULL;
	}

	m_nTotalSlots = 0;
	m_nDynamicSlots = 0;
	m_nStaticSlots = 0;
	m_nNumPlaying = 0;

	if(m_pTypePriorities)
	{
		delete [] m_pTypePriorities;
		m_pTypePriorities = NULL;
	}

	m_nNumTypes = 0;
	sb_Term(&m_SoundBank);
}


BOOL CVoiceMgr::PlayLocal(SSoundLocalInfo *pSoundLocalInfo)
{
	SoundInstance	*pSound;

	if(pSoundLocalInfo->m_nVoiceType >= m_nNumTypes)
		return FALSE;

	pSound = (SoundInstance*)sb_Allocate(&m_SoundBank);
	if(!pSound)
		return FALSE;

	if(!si_Init(pSound, pSoundLocalInfo, SOUNDTYPE_LOCAL))
	{
		sb_Free(&m_SoundBank, pSound);
		return FALSE;
	}

	return AddSound(pSound);
}


BOOL CVoiceMgr::PlayAmbient(SSoundAmbientInfo *pSoundAmbientInfo)
{
	SoundInstance	*pSound;

	if(pSoundAmbientInfo->m_nVoiceType >= m_nNumTypes)
		return FALSE;

	pSound = (SoundInstance*)sb_Allocate(&m_SoundBank);
	if(!pSound)
		return FALSE;

	if(!si_Init(pSound, pSoundAmbientInfo, SOUNDTYPE_AMBIENT))
	{
		sb_Free(&m_SoundBank, pSound);
		return FALSE;
	}

	return AddSound(pSound);
}


BOOL CVoiceMgr::Play3D(SSound3DInfo *pSound3DInfo)
{
	SoundInstance	*pSound;

	if(pSound3DInfo->m_nVoiceType >= m_nNumTypes)
		return FALSE;

	pSound = (SoundInstance*)sb_Allocate(&m_SoundBank);
	if(!pSound)
		return FALSE;

	if(!si_Init(pSound, pSound3DInfo, SOUNDTYPE_3D))
	{
		sb_Free(&m_SoundBank, pSound);
		return FALSE;
	}

	return AddSound(pSound);
}


void CVoiceMgr::KillSound(SSoundInfo *pSoundInfo)
{
	SoundInstance	*pSound;

	pSound = FindSound(pSoundInfo);
	if(!pSound)
		return;

	RemoveSound(pSound);
}


void CVoiceMgr::RemoveSound(SoundInstance *pSound)
{
	CVoiceSlot	*pSlot;

#line 247
	assert(pSound);

	pSlot = si_GetSlot(pSound);
	dl_RemoveAt(&m_SoundList, &pSound->m_Link);
	if(pSlot)
		pSlot->SetSound(NULL);

	si_Term(pSound);
	sb_Free(&m_SoundBank, pSound);
}


void CVoiceMgr::KillAll()
{
	DLink			*pCur;
	SoundInstance	*pSound;

	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 275
		assert(pSound);
		pCur = pCur->m_pNext;
		RemoveSound(pSound);
	}

	dl_InitList(&m_SoundList);
}


void CVoiceMgr::PauseAll()
{
	DLink			*pCur;
	SoundInstance	*pSound;

	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 300
		assert(pSound);
		pCur = pCur->m_pNext;
		if(!pSound)
			continue;

		si_Pause(pSound);
	}
}


void CVoiceMgr::ResumeAll()
{
	DLink			*pCur;
	SoundInstance	*pSound;

	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 327
		assert(pSound);
		pCur = pCur->m_pNext;
		if(!pSound)
			continue;

		si_Resume(pSound);
	}
}


SoundInstance* CVoiceMgr::FindSound(SSoundInfo *pSoundInfo)
{
	DLink			*pCur;
	SoundInstance	*pSound;

	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 354
		assert(pSound);
		pCur = pCur->m_pNext;
		if(si_GetSoundInfo(pSound) == pSoundInfo)
			return pSound;
	}

	return NULL;
}


void CVoiceMgr::Update(SListener *pListener, DWORD nFrameTime)
{
	CSndVector		vListenerPos;
	DLink			*pCur;
	DWORD			i;
	BOOL			bFound;
	CVoiceSlot		*pLowSlot;
	BOOL			bDynamicFree;
	CVoiceSlot		*pSlot;
	SoundInstance	*pSound;
	CVoiceSlot		*pTypeSlot;
	CDirectSoundMgrInstance		*pInstance;
	SoundBuffer					*pSoundBuffer;
	CDirectSoundMgrInstBuffer	*pDirectSoundBuffer;

	m_nNumPlaying = 0;
	if(!m_SoundList.m_nElements)
		return;

#line 396
	assert(pListener);
	vListenerPos.Init(pListener->m_vPos.x, pListener->m_vPos.y, pListener->m_vPos.z);

	// sounds out of range lose their voice
	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 404
		assert(pSound);
		pCur = pCur->m_pNext;
		if(!si_Check(pSound, &vListenerPos))
		{
			pSlot = si_GetSlot(pSound);
			if(pSlot)
			{
				pSlot->SetSound(NULL);
				si_SetSlot(pSound, NULL);
				si_Stop(pSound);
			}
		}
	}

	// sounds in range without a voice look for a slot
	pLowSlot = NULL;
	bDynamicFree = TRUE;
	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 429
		assert(pSound);
		pCur = pCur->m_pNext;
		if(!si_IsInRange(pSound))
			continue;

		if(si_GetSlot(pSound))
			continue;

		// a free static slot of its voice type
		bFound = FALSE;
		for(i=0; i < m_nStaticSlots && !bFound; i++)
		{
			pSlot = &m_pSlots[i];
#line 446
			assert(pSlot);
			if(pSlot->GetSound())
				continue;

			if(pSlot->GetVoiceType() == si_GetVoiceType(pSound))
			{
				bFound = TRUE;
				pSlot->SetSound(pSound);
				si_SetSlot(pSound, pSlot);
			}
		}

		if(bFound)
			continue;

		// a free dynamic slot
		if(bDynamicFree)
		{
			for(i=m_nStaticSlots; i < m_nTotalSlots && !bFound; i++)
			{
				pSlot = &m_pSlots[i];
#line 473
				assert(pSlot);
				if(!pSlot->GetSound())
				{
					bFound = TRUE;
					pSlot->SetSound(pSound);
					si_SetSlot(pSound, pSlot);
				}
			}

			if(bFound)
				continue;
		}

		// the dynamic slot with the lowest voice type priority (farther first)
		if(!pLowSlot)
		{
			bDynamicFree = FALSE;
			for(i=m_nStaticSlots; i < m_nTotalSlots; i++)
			{
				pSlot = &m_pSlots[i];
#line 498
				assert(pSlot);
				if(pLowSlot)
				{
					if(GetTypePriority(pSlot->GetVoiceType()) < GetTypePriority(pLowSlot->GetVoiceType()) &&
						si_GetDistSqr(pSlot->GetSound()) > si_GetDistSqr(pLowSlot->GetSound()))
						pLowSlot = pSlot;
				}
				else
				{
					pLowSlot = pSlot;
				}
			}
		}

		if(pLowSlot)
		{
			if(GetTypePriority(si_GetVoiceType(pSound)) > GetTypePriority(pLowSlot->GetVoiceType()))
			{
				si_SetSlot(pLowSlot->GetSound(), NULL);
				si_Stop(pLowSlot->GetSound());
				pLowSlot->SetSound(pSound);
				si_SetSlot(pSound, pLowSlot);
				pLowSlot = NULL;
				continue;
			}
		}

		// the static slot of its voice type with the lowest sound priority (farther first)
		pTypeSlot = NULL;
		for(i=0; i < m_nStaticSlots; i++)
		{
			pSlot = &m_pSlots[i];
#line 549
			assert(pSlot);
			if(pSlot->GetVoiceType() == si_GetVoiceType(pSound))
			{
				if(pTypeSlot)
				{
					if(si_GetPriority(pSlot->GetSound()) < si_GetPriority(pTypeSlot->GetSound()) &&
						si_GetDistSqr(pSlot->GetSound()) > si_GetDistSqr(pTypeSlot->GetSound()))
						pLowSlot = pSlot;
				}
				else
				{
					pTypeSlot = pSlot;
				}
			}
		}

		if(pTypeSlot)
		{
			if(si_GetPriority(pSound) > si_GetPriority(pTypeSlot->GetSound()))
			{
				si_SetSlot(pTypeSlot->GetSound(), NULL);
				si_Stop(pTypeSlot->GetSound());
				pTypeSlot->SetSound(pSound);
				si_SetSlot(pSound, pTypeSlot);
				continue;
			}
		}
	}

	// update the voiced sounds
	for(i=0; i < m_nTotalSlots; i++)
	{
		pSlot = &m_pSlots[i];
#line 599
		assert(pSlot);
		pSound = pSlot->GetSound();
		if(pSound)
		{
			si_Update(pSound, pListener, nFrameTime);
			pInstance = si_GetInstance(pSound);
			if(pInstance && pInstance->IsPlaying())
				m_nNumPlaying++;
		}
	}

	// advance the play times, retire the finished sounds
	pCur = m_SoundList.m_Head.m_pNext;
	while(pCur != &m_SoundList.m_Head)
	{
		pSound = (SoundInstance*)pCur->m_pData;
#line 617
		assert(pSound);
		pCur = pCur->m_pNext;
		if(!pSound)
			continue;

		if(!si_UpdateTime(pSound, nFrameTime))
		{
			si_SetTimeLeft(pSound, 0);
			if(!(si_GetFlags(pSound) & SOUNDFLAG_STREAM))
			{
				pSoundBuffer = si_GetSoundBuffer(pSound);
				pDirectSoundBuffer = pSoundBuffer->m_pDirectSoundBuffer;
			}

			si_Release(pSound);
			pSlot = si_GetSlot(pSound);
			if(pSlot)
			{
				pSlot->SetSound(NULL);
				si_SetSlot(pSound, NULL);
			}

			RemoveSound(pSound);
		}
	}
}

