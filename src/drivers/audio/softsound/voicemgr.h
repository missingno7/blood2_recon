// ---------------------------------------------------------------------------------------------
// DE\Build\SoftSound\voicemgr.h -- the voice manager: the list of started sounds and a fixed set
// of voice slots (static slots reserved for one voice type each, dynamic slots for any type)
// that decides which sounds get a DirectSound voice.
//
// PROVENANCE (docs/GOALS.md section 7)
//   recovered : MAX_VOICES (64, from the assert 'iStaticSlots + iDynamicSlots <= MAX_VOICES' and
//               its constant), the parameter names iStaticSlots / iDynamicSlots, pSound, pSlot,
//               pListener (voicemgr.cpp asserts); the class layouts (CVoiceMgr 0x48 bytes at
//               release 0x18eb0, slots of 8 bytes allocated with new[]), the inline members
//               (debug SoftSnd.dll 1998-10-16: constructor 0x28f0, destructor 0x2950, getters
//               0x2970/0x2990/0x29b0/0x5740, SetVolume 0x29e0, slot members 0x6e50..0x6f50).
//   ours      : class/member/method names other than the above, the header name.
//   class     : DEBUG_BUILD_GUIDED
// ---------------------------------------------------------------------------------------------
#ifndef __VOICEMGR_H__
#define __VOICEMGR_H__

#ifndef __SOUND_H__
#include "sound.h"
#endif


#define MAX_VOICES		64


// Local copy of the listener position given to the range checks (debug build: out-of-line empty
// constructor and an Init returning 1).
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
	SoundInstance	*m_pSound;				// +0x04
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
	DWORD			m_nStaticSlots;			// +0x14
	DWORD			m_nDynamicSlots;		// +0x18
	DWORD			m_nTotalSlots;			// +0x1C
	unsigned char	*m_pTypePriorities;		// +0x20
	unsigned char	m_nNumTypes;			// +0x24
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
