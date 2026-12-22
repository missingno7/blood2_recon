// Client sound manager -- LT1 (Blood II 2.1 Client.exe) layout.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed include/soundmgr.h (Talon layout recovered from lithtech.exe; Jupiter
//   runtime/sound/src/soundmgr.h). Every AIL call is bracketed by AIL_lock/AIL_unlock, as in Talon.
// Names: Shogo Mac (PEF, 2000-11) CSoundMgr symbols (Init(InitSoundInfo_t&), Term(int), ReleaseProviderList,
//   Get3DProviderLists, Set3DProvider, Create/Remove3DSamples, Create/RemoveSWSamples, CreateBuffer(
//   FileIdentifier_t&, unsigned long), RemoveBuffer, RemoveInstance, FindSoundInstance(HSOUNDDE_t*, int), Update,
//   SetVolume(unsigned char), CompareSoundInstances, GetVolume(), PlaySound(PlaySoundInfo_t&, FileIdentifier_t&,
//   unsigned long), Link/GetLink(3D)SampleSoundInstance, GetFreeSWSample, GetFree3DSample(), ReleaseSWSample,
//   Release3DSample, UpdateStreamingSounds, UntagAllSoundBuffers, RemoveAllUntaggedSoundBuffers, SetListener,
//   ReacquireDigitalHandle, Pause, Resume, Set/GetReverbProperties, LockThread, UnlockThread,
//   GetThreadSleepTime); member names from the seed unless marked OURS.
// Blood II evidence: embedded in CClientMgr at +0x284, 0x644 bytes (clientmgr_lt1.h, GetSoundMgr 0xdfb0);
//   offsets from the ctor (Client.exe 0x60760), Init (0x60b30), Term (0x61350) and Update (0x621a0).
// LT1-vs-seed: no ILTClientSoundMgr base (no vtable, InitSoundInfo at +0); StructBank-backed ObjectBanks
//   incl. a streaming-buffer bank; 128 instance slots; a streaming thread (handle, stop flag, sleep time,
//   exit timeout, critical section, thread id) between the listener and the update packet; no per-type
//   volumes; reverb through the EAX provider preferences.
#ifndef __SOUNDMGR_H__
#define __SOUNDMGR_H__

#include "mss.h"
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
	HPROVIDER	m_hProvider;					// 0x000
	DDWORD		m_dwProviderID;					// 0x004
	char		m_szProviderName[_MAX_PATH+1];	// 0x008
	DDWORD		m_dwCaps;						// 0x110
	CProvider *	m_pNextProvider;				// 0x114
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

	// (S) Mac CSoundMgr::GetLastListenerPosition() const (inline accessor) [clientde_impl ci_SetListener]
	const DVector	&GetLastListenerPosition() const
	{ return m_vLastListenerPosition; }

	// OURS: GetListenerFront/GetListenerRight/GetDistanceFactor/GetListenerPosition are inline const CSoundMgr members that
	// the Shogo Mac traceback table lists (with GetListenerVelocity/Object, UseSWReverb, Use3DReverb); shapes follow
	// AVP2 soundmgr.h. The Client C3D/Ambient UpdateOutput bodies call them on a per-use GetSoundMgr().
	const DVector	&GetListenerFront() const
	{ return m_vListenerForward; }

	const DVector	&GetListenerRight() const
	{ return m_vListenerRight; }

	float		GetDistanceFactor() const
	{ return m_fDistanceFactor; }

	const DVector	&GetListenerPosition() const
	{ return m_vListenerPosition; }

	// OURS hypothesis: Jupiter ILTSoundMgrImpl::CommitChanges() accessor shape; the native Client
	// UpdateOutput readers sign-extend the DBOOL through this int return [Client.exe 0x5f8d0].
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

	InitSoundInfo	m_InitSoundInfo;		// 0x000
	BOOL		m_bValid;					// 0x120
	BOOL		m_bEnabled;					// 0x124
	CProvider *	m_p3DProviderList;			// 0x128
	HDIGDRIVER	m_hDigDriver;				// 0x12c
	BOOL		m_bDigitalHandleReleased;	// 0x130
	BOOL		m_bReacquireDigitalHandle;	// 0x134
	CProvider 	m_3DProvider;				// 0x138
	DBYTE		m_nNum3DSamples;			// 0x250
	DBYTE		m_nMax3DSamples;			// 0x251
	CSample *	m_p3DSampleList;			// 0x254
	DList		m_3DFreeSampleList;			// 0x258
	DBYTE		m_nNumSWSamples;			// 0x268
	DBYTE		m_nMaxSWSamples;			// 0x269
	CSample *	m_pSWSampleList;			// 0x26c
	DList		m_SWFreeSampleList;			// 0x270
	ObjectBank<CSoundBuffer>			m_SoundBufferBank;			// 0x280
	ObjectBank<CStreamingSoundBuffer>	m_StreamingSoundBufferBank;	// 0x2a0
	DList		m_SoundBufferList;			// 0x2c0
	ObjectBank<CLocalSoundInstance>		m_LocalSoundInstanceBank;	// 0x2d0
	ObjectBank<CAmbientSoundInstance>	m_AmbientSoundInstanceBank;	// 0x2f0
	ObjectBank<C3DSoundInstance>		m_3DSoundInstanceBank;		// 0x310
	CSoundInstance *	m_SoundInstanceList[SOUNDMGR_MAXSOUNDINSTANCES];	// 0x330
	DDWORD		m_dwNumSoundInstances;		// 0x530
	H3DPOBJECT	m_h3DListener;				// 0x534
	DVector		m_vListenerPosition;		// 0x538
	DVector		m_vLastListenerPosition;	// 0x544
	DVector		m_vListenerVelocity;		// 0x550
	DVector		m_vListenerForward;			// 0x55c
	DVector		m_vListenerRight;			// 0x568
	DVector		m_vListenerUp;				// 0x574
	BOOL		m_bListenerInClient;		// 0x580
	float		m_fDistanceFactor;			// 0x584
	DBYTE		m_nNumSoundsHeard;			// 0x588
	float		m_fMinStreamTime;			// 0x58c (InitSoundInfo name)
	HANDLE		m_hThread;					// 0x590 OURS: names of the thread members
	BOOL		m_bStopThread;				// 0x594
	DDWORD		m_dwThreadSleepTime;		// 0x598 (Mac accessor GetThreadSleepTime)
	DDWORD		m_dwThreadExitTimeout;		// 0x59c
	CRITICAL_SECTION	m_CriticalSection;	// 0x5a0
	DWORD		m_dwThreadID;				// 0x5b8
	CPacket		m_SoundUpdatePacket;		// 0x5bc
	BOOL		m_bConvert16to8;			// 0x618
	BOOL		m_bSWReverb;				// 0x61c
	BOOL		m_b3DReverb;				// 0x620
	DDWORD		m_dwReverbAcoustics;		// 0x624
	float		m_fReverbReflectTime;		// 0x628
	float		m_fReverbVolume;			// 0x62c
	float		m_fReverbDecayTime;			// 0x630
	float		m_fReverbDamping;			// 0x634
	DDWORD		m_dwCurTime;				// 0x638
	DDWORD		m_dwCommitTime;				// 0x63c
	DBOOL		m_bCommitChanges;			// 0x640
};

#endif  // __SOUNDMGR_H__
