// Manages fixed slots for static voices and a shared pool for dynamic voices.
// Original file name unknown. Debug SoftSnd.dll assertions name MAX_VOICES and several arguments.
// OURS: class and member names outside the assertions.
// Reconstructed source, not original Monolith source.
#ifndef __VOICEMGR_H__
#define __VOICEMGR_H__

#ifndef __SOUND_H__
#include "sound.h"
#endif


#define MAX_VOICES		64


// Local listener position passed to the range checks.
class CSndVector : public DVector
{
public:
					CSndVector()			{}
	BOOL			Init(float fx, float fy, float fz)	{ x = fx; y = fy; z = fz; return TRUE; }
};


class CVoiceSlot							//                                  (size 0x08)
{
public:
					CVoiceSlot()					{ m_pSound = NULL; m_nVoiceType = 0; }
					~CVoiceSlot()					{ Term(); }

	BOOL			Init(DWORD nVoiceType)			{ m_nVoiceType = nVoiceType; m_pSound = NULL; return TRUE; }
	void			Term()							{ m_pSound = NULL; }

	SoundInstance*	GetSound()						{ return m_pSound; }
	void			SetSound(SoundInstance *pSound)	{ m_pSound = pSound; }
	DWORD			GetVoiceType()					{ return m_nVoiceType; }

public:
	DWORD			m_nVoiceType;			// +0x00 static slots: the voice type it is reserved for
	SoundInstance	*m_pSound;
};


class CVoiceMgr								//                                  (size 0x48)
{
public:
					CVoiceMgr()
					{
						m_nNumPlaying = 0;
						m_nTotalSlots = 0;
						m_nDynamicSlots = 0;
						m_nStaticSlots = 0;
						m_pTypePriorities = NULL;
						dl_InitList(&m_SoundList);
					}
					~CVoiceMgr()				{ Term(); }

	BOOL			Init(unsigned short iStaticSlots, unsigned short iDynamicSlots, unsigned char *pStaticTypes,
						unsigned char nNumTypes, unsigned char *pTypePriorities);
	void			Term();

	BOOL			PlayLocal(SSoundLocalInfo *pSoundLocalInfo);
	BOOL			PlayAmbient(SSoundAmbientInfo *pSoundAmbientInfo);
	BOOL			Play3D(SSound3DInfo *pSound3DInfo);
	void			KillSound(SSoundInfo *pSoundInfo);
	void			RemoveSound(SoundInstance *pSound);
	void			KillAll();
	void			PauseAll();
	void			ResumeAll();
	SoundInstance*	FindSound(SSoundInfo *pSoundInfo);
	void			Update(SListener *pListener, DWORD nFrameTime);

	BOOL			AddSound(SoundInstance *pSound);

	unsigned short	GetNumPlaying()			{ return m_nNumPlaying; }
	DWORD			GetNumSounds()			{ return m_SoundList.m_nElements; }
	unsigned short	GetVolume()				{ return (unsigned short)(m_fVolume * 100.0 + 0.5); }
	void			SetVolume(unsigned short nVolume)
	{
		if(nVolume >= 100)
			m_fVolume = 1.0f;
		else
			m_fVolume = (float)nVolume / 100.0f;
	}
	float			GetVolumeScale()		{ return m_fVolume; }
	unsigned char	GetTypePriority(unsigned char nVoiceType)	{ return m_pTypePriorities[nVoiceType]; }

public:
	DList			m_SoundList;			// +0x00 SoundInstance::m_Link
	CVoiceSlot		*m_pSlots;				// +0x10 static slots first, then the dynamic slots
	DWORD			m_nStaticSlots;
	DWORD			m_nDynamicSlots;
	DWORD			m_nTotalSlots;
	unsigned char	*m_pTypePriorities;
	unsigned char	m_nNumTypes;
	unsigned short	m_nNumPlaying;			// +0x26 voices playing after the last Update
	float			m_fVolume;				// +0x28 master volume 0..1
	StructBank		m_SoundBank;			// +0x2C SoundInstance
};


// Puts a started sound into the list; its play time left accounts for the time the engine says
// it has already played (looping sounds wrap).
inline BOOL CVoiceMgr::AddSound(SoundInstance *pSound)
{
	DWORD	nTimeLeft;
	long	nStartTime;

	dl_AddTail(&m_SoundList, &pSound->m_Link, pSound);
	si_GetSoundInfo(pSound)->m_bPlaying = 1;

	nTimeLeft = si_GetDuration(pSound);
	nStartTime = si_GetStartTime(pSound);
	if(nStartTime > 0 && (DWORD)nStartTime > nTimeLeft)
	{
		if(si_IsLooping(pSound))
			nTimeLeft = nTimeLeft - (nStartTime - nTimeLeft) % nTimeLeft;
		else
			nTimeLeft = 0;
	}
	else
	{
		nTimeLeft = nTimeLeft - nStartTime;
	}

	si_SetTimeLeft(pSound, nTimeLeft);
	return TRUE;
}


extern CVoiceMgr	g_VoiceMgr;


#endif  // __VOICEMGR_H__
