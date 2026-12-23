// Client sound manager, Miles sample pools, and stream thread state.
// Original file name unknown. Based on AVP2-Reconstructed include/soundmgr.h.
// Method names follow Shogo Mac. Members follow AVP2-Reconstructed unless marked OURS.
// Reconstructed source, not original Monolith source.
#ifndef __SOUNDMGR_H__
#define __SOUNDMGR_H__

#include "mss.h"
#include "packet.h"
#include "object_bank.h"
#include "soundbuffer.h"
#include "soundinstance.h"

// SoundMgr defines
#define SOUNDMGR_MAXSOUNDINSTANCES		128
#define SOUNDMGR_MINSTREAMBUFFERSIZE	10240	// (J)

// Sample types
#define SAMPLETYPE_SW		0
#define SAMPLETYPE_3D		1

// Sample user data indices
#define SAMPLE_INSTANCE			0
#define SAMPLE_TYPE				1
#define SAMPLE_LISTITEM			2
#define SAMPLE_BUFFER			3		// which buffer a 3d sample was set up with

// Time between committing positions
#define COMMITTIME				100


// 0x118 bytes.
struct CProvider
{
	HPROVIDER	m_hProvider;
	DDWORD		m_dwProviderID;
	char		m_szProviderName[_MAX_PATH+1];
	DDWORD		m_dwCaps;
	CProvider *	m_pNextProvider;
};

// 0x10 bytes.
struct CSample
{
	union
	{
		HSAMPLE		m_hSample;
		H3DSAMPLE	m_h3DSample;
	};

	DLink			m_Link;
};


// 0x644 bytes, embedded in CClientMgr at 0x284.
class CSoundMgr
{
public:

	CSoundMgr();
	~CSoundMgr();

	DRESULT		Init(InitSoundInfo &soundInit);
	void		Term(BOOL bRemoveSounds = TRUE);

	BOOL		IsValid()
	{ return m_bValid; }

	BOOL		IsEnabled()
	{ return m_bEnabled; }

	CSoundBuffer *CreateBuffer(FileIdentifier_t &fileIdent, DDWORD dwFlags);
	DRESULT		UntagAllSoundBuffers();
	DRESULT		RemoveAllUntaggedSoundBuffers();

	DRESULT		PlaySound(PlaySoundInfo &playSoundInfo, FileIdentifier_t &fileIdent, DDWORD dwOffsetTime = 0);
	CSoundInstance *FindSoundInstance(HSOUNDDE hSound, BOOL bClientSound);
	DRESULT		RemoveInstance(CSoundInstance &soundInstance);
	DRESULT		StopAllSounds();
	DRESULT		Update();
	void		UpdateStreamingSounds();

	static int	CompareSoundInstances(const void *pElem1, const void *pElem2);

	void		SetVolume(DBYTE nVolume);
	DBYTE		GetVolume();

	DRESULT		ReleaseDigitalHandle();
	DRESULT		ReacquireDigitalHandle();

	DRESULT		SetListener(BOOL bListenerInClient, DVector *pvListenerPos, DVector *pvListenerForward, DVector *pvListenerRight, BOOL bTeleport);

	DRESULT		Pause();
	DRESULT		Resume();

	DRESULT		SetReverbProperties(ReverbProperties *pReverbProperties);
	DRESULT		GetReverbProperties(ReverbProperties *pReverbProperties);

	HSAMPLE		GetFreeSWSample();
	H3DSAMPLE	GetFree3DSample();
	void		ReleaseSWSample(HSAMPLE hSample);
	void		Release3DSample(H3DSAMPLE h3DSample);
	DRESULT		LinkSampleSoundInstance(HSAMPLE hSample, CSoundInstance *pSoundInstance);
	CSoundInstance *GetLinkSampleSoundInstance(HSAMPLE hSample);
	DRESULT		Link3DSampleSoundInstance(H3DSAMPLE h3DSample, CSoundInstance *pSoundInstance);
	CSoundInstance *GetLink3DSampleSoundInstance(H3DSAMPLE h3DSample);

	// Streaming thread (Mac names; LockThread/UnlockThread are inline).
	void		LockThread()
	{ if (m_hThread) EnterCriticalSection(&m_CriticalSection); }

	void		UnlockThread()
	{ if (m_hThread) LeaveCriticalSection(&m_CriticalSection); }

	DDWORD		GetThreadSleepTime() const
	{ return m_dwThreadSleepTime; }

	// Name from Shogo Mac.
	const DVector	&GetLastListenerPosition() const
	{ return m_vLastListenerPosition; }

	// OURS: inline implementations for accessors named in Shogo Mac tracebacks.
	const DVector	&GetListenerFront() const
	{ return m_vListenerForward; }

	const DVector	&GetListenerRight() const
	{ return m_vListenerRight; }

	float		GetDistanceFactor() const
	{ return m_fDistanceFactor; }

	const DVector	&GetListenerPosition() const
	{ return m_vListenerPosition; }

	// OURS: modeled on Jupiter's accessor. Blood II UpdateOutput uses a signed BOOL result.
	BOOL		CommitChanges() const
	{ return m_bCommitChanges; }

#ifdef __SOUNDBUFFER_IMPL__	// as in soundbuffer.h
	// Accessor of the Shogo Mac build (also Jupiter soundmgr.h).
	BOOL		GetConvert16to8() const
	{ return m_bConvert16to8; }
#endif

	DRESULT		Get3DProviderLists(CProvider *&p3DProviderList, BOOL bVerifyOpens);
	void		ReleaseProviderList(CProvider *pProviderList);

private:

	void		SetPreferences();
	DRESULT		Set3DProvider(char *psz3DProviderName);
	DRESULT		Create3DSamples();
	DRESULT		Remove3DSamples();
	DRESULT		CreateSWSamples();
	DRESULT		RemoveSWSamples();
	DRESULT		RemoveBuffer(CSoundBuffer &soundBuffer);

public:

	InitSoundInfo	m_InitSoundInfo;
	BOOL		m_bValid;
	BOOL		m_bEnabled;
	CProvider *	m_p3DProviderList;
	HDIGDRIVER	m_hDigDriver;
	BOOL		m_bDigitalHandleReleased;
	BOOL		m_bReacquireDigitalHandle;
	CProvider 	m_3DProvider;
	DBYTE		m_nNum3DSamples;
	DBYTE		m_nMax3DSamples;
	CSample *	m_p3DSampleList;
	DList		m_3DFreeSampleList;
	DBYTE		m_nNumSWSamples;
	DBYTE		m_nMaxSWSamples;
	CSample *	m_pSWSampleList;
	DList		m_SWFreeSampleList;
	ObjectBank<CSoundBuffer>			m_SoundBufferBank;
	ObjectBank<CStreamingSoundBuffer>	m_StreamingSoundBufferBank;
	DList		m_SoundBufferList;
	ObjectBank<CLocalSoundInstance>		m_LocalSoundInstanceBank;
	ObjectBank<CAmbientSoundInstance>	m_AmbientSoundInstanceBank;
	ObjectBank<C3DSoundInstance>		m_3DSoundInstanceBank;
	CSoundInstance *	m_SoundInstanceList[SOUNDMGR_MAXSOUNDINSTANCES];
	DDWORD		m_dwNumSoundInstances;
	H3DPOBJECT	m_h3DListener;
	DVector		m_vListenerPosition;
	DVector		m_vLastListenerPosition;
	DVector		m_vListenerVelocity;
	DVector		m_vListenerForward;
	DVector		m_vListenerRight;
	DVector		m_vListenerUp;
	BOOL		m_bListenerInClient;
	float		m_fDistanceFactor;
	DBYTE		m_nNumSoundsHeard;
	float		m_fMinStreamTime;			// Name from InitSoundInfo.
	HANDLE		m_hThread;					// OURS: streaming thread member names.
	BOOL		m_bStopThread;
	DDWORD		m_dwThreadSleepTime;		// Shogo Mac names the GetThreadSleepTime accessor.
	DDWORD		m_dwThreadExitTimeout;
	CRITICAL_SECTION	m_CriticalSection;
	DWORD		m_dwThreadID;
	CPacket		m_SoundUpdatePacket;
	BOOL		m_bConvert16to8;
	BOOL		m_bSWReverb;
	BOOL		m_b3DReverb;
	DDWORD		m_dwReverbAcoustics;
	float		m_fReverbReflectTime;
	float		m_fReverbVolume;
	float		m_fReverbDecayTime;
	float		m_fReverbDamping;
	DDWORD		m_dwCurTime;
	DDWORD		m_dwCommitTime;
	DBOOL		m_bCommitChanges;
};

#endif  // __SOUNDMGR_H__
