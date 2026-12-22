// Client sound instances -- LT1 (Blood II 2.1 Client.exe) layout.
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed include/soundinstance.h (Talon layout; Jupiter runtime/sound/src/soundinstance.h).
// Names: Shogo Mac (PEF, 2000-11) symbols (CSoundInstance ctor/dtor, Init, Term, Stop, Silence, Pause, Resume,
//   UpdateTimer, SetSample, Set3DSample, StartRendering, CanPlay, UpdateStreamingOutput, Unload, Reload,
//   Get/SetListIndex, GetType, GetHSoundDE, GetPlaySoundFlags, GetSoundInstanceFlags, GetSample, Get3DSample,
//   GetTimer, GetModifiedPriority, GetSoundBuffer; CLocal/CAmbient/C3DSoundInstance Init, Preupdate,
//   UpdateOutput, SetPosition); flag names from the seed.
// Blood II evidence (Client.exe): CSoundInstance ctor 0x5ec80 (vtable 0x480128: 15 slots, slots 4 and 6
//   _purecall), CLocalSoundInstance vtable 0x480210 (its inline ctor is emitted with SoundMgr.cpp, 0x63690),
//   CAmbientSoundInstance ctor 0x5fa90, C3DSoundInstance ctor 0x5ffe0; sizes 0x70 / 0x70 / 0x88. Slot order from
//   the vtables and the CSoundMgr call sites (argument sizes from the targets' ret n).
// LT1-vs-seed: virtual Set3DSample(void*) (slot 3) and a non-virtual SetSample(void*) replace Talon's
//   Acquire*Sample; CanPlay and UpdateStreamingOutput are instance virtuals; Stop/Silence take no argument;
//   no stream/filter/obstruction members.
#ifndef __SOUNDINSTANCE_H__
#define __SOUNDINSTANCE_H__

#include "soundbuffer.h"

#ifdef __SOUND_IMPL__
class CStreamingData;		// the stream ring of a streaming instance (SoundInstance.cpp)
#endif

enum SoundType
{
	SOUNDTYPE_LOCAL = 0,
	SOUNDTYPE_AMBIENT,
	SOUNDTYPE_3D,
	SOUNDTYPE_NUMTYPES
};

// Sound instance flags
#define	SOUNDINSTANCEFLAG_READY			0
#define	SOUNDINSTANCEFLAG_FIRSTUPDATE	(1<<0)
#define	SOUNDINSTANCEFLAG_PLAYING		(1<<1)
#define	SOUNDINSTANCEFLAG_DONE			(1<<2)
#define	SOUNDINSTANCEFLAG_WASPLAYING	(1<<3)
#define SOUNDINSTANCEFLAG_EARSHOT		(1<<4)
#define SOUNDINSTANCEFLAG_PAUSED		(1<<5)
#define SOUNDINSTANCEFLAG_ENDLOOP		(1<<6)	// set by the end-of-sample callback

// 0x70 bytes (CLocalSoundInstance / CAmbientSoundInstance).
class CSoundInstance
{
public:

	CSoundInstance();							// Client.exe 0x5ec80

	virtual ~CSoundInstance();					// slot 0

	virtual DRESULT		Init(CSoundBuffer &soundBuffer, PlaySoundInfo &playSoundInfo, DDWORD dwOffsetTime);	// slot 1
	virtual void		Term();					// slot 2
	virtual DRESULT		Set3DSample(void *h3DSample);		// slot 3
	virtual DRESULT		UpdateOutput(DDWORD dwFrameTime) = 0;	// slot 4
	virtual DRESULT		UpdateStreamingOutput();	// slot 5
	virtual DRESULT		Preupdate(DVector &vListenerPos) = 0;	// slot 6
	virtual BOOL		CanPlay();				// slot 7
	virtual DRESULT		Stop();					// slot 8
	virtual DRESULT		Silence();				// slot 9
	virtual DRESULT		Pause();				// slot 10
	virtual DRESULT		Resume();				// slot 11
	virtual DRESULT		SetPosition(const DVector &vPos, BOOL bTeleport);	// slot 12
	virtual DRESULT		GetPosition(DVector &vPos);		// slot 13
	virtual DRESULT		StartRendering();		// slot 14

	SoundType		GetType() const
	{ return m_eType; }

	HSOUNDDE		GetHSoundDE() const
	{ return m_hSound; }

	float			GetModifiedPriority() const
	{ return m_fModifiedPriority; }

	DDWORD			GetPlaySoundFlags() const
	{ return m_dwPlaySoundFlags; }

	DDWORD			GetSoundInstanceFlags() const
	{ return m_dwSoundInstanceFlags; }

	CSoundBuffer *	GetSoundBuffer() const
	{ return m_pSoundBuffer; }

	DDWORD			GetTimer() const
	{ return m_dwTimer; }

#ifdef __SOUND_IMPL__
	// Mutators of the Shogo Mac build (SetTimer: Init/UpdateTimer/Resume; SetSoundInstanceFlags: the
	// end-of-sample callback).
	void			SetTimer(DDWORD dwTimer)
	{ m_dwTimer = dwTimer; }

	void			SetSoundInstanceFlags(DDWORD dwFlags)
	{ m_dwSoundInstanceFlags = dwFlags; }
#endif

	BOOL			UpdateTimer(DDWORD dwFrameTime);	// Client.exe 0x5f0a0

	DRESULT			SetSample(void *hSample);			// Client.exe 0x5f180

	HSAMPLE			GetSample() const { return m_hSample; }
	H3DSAMPLE		Get3DSample() const { return m_h3DSample; }

	DDWORD			GetListIndex() const
	{ return m_dwListIndex; }

	void			SetListIndex(DDWORD dwIndex)
	{ m_dwListIndex = dwIndex; }

	DRESULT			Unload();				// Client.exe 0x5f750
	DRESULT			Reload();				// Client.exe 0x5f7c0

public:

	SoundType		m_eType;				// 0x04 (CSoundMgr::RemoveInstance)
	CSoundBuffer	*m_pSoundBuffer;		// 0x08 (CSoundMgr::Term)
#ifdef __SOUND_IMPL__
	CStreamingData	*m_pStream;				// 0x0c
#else
	void			*m_pStream;				// 0x0c CStreamingData
#endif
	FileIdentifier_t *m_pFileIdent;			// 0x10 to find the buffer again in Reload
	DDWORD			m_dwPlaySoundFlags;		// 0x14 (CSoundMgr::FindSoundInstance)
	HSOUNDDE		m_hSound;				// 0x18 (CSoundMgr::FindSoundInstance)
	DBYTE			m_nPriority;			// 0x1c (ctor: byte store)
	float			m_fModifiedPriority;	// 0x20 (CSoundMgr::CompareSoundInstances)
	DBYTE			m_nVolume;				// 0x24 (ctor: byte store)
	DDWORD			m_dwTimer;				// 0x28 (CSoundMgr::CompareSoundInstances)
	DDWORD			m_dwOffsetTime;			// 0x2c
	DDWORD			m_dwLastTime;			// 0x30
	DDWORD			m_dwPauseCount;			// 0x34
	DDWORD			m_dwResumeTime;			// 0x38 the timer at the first Pause
	DDWORD			m_dwSoundInstanceFlags;	// 0x3c (CSoundMgr::Update)
	HSAMPLE			m_hSample;				// 0x40 (CSoundMgr::Update)
	H3DSAMPLE		m_h3DSample;			// 0x44 (CSoundMgr::Update)
	D_WORD			m_nNumCollisions;		// 0x48 (ctor: word store; seed name)
	DDWORD			m_dwListIndex;			// 0x4c (CSoundMgr::RemoveInstance)
	DLink			m_BufferLink;			// 0x50 (ctor: tied off)
	DVector			m_vPosition;			// 0x5c
	float			m_fInnerRadius;			// 0x68
	float			m_fOuterRadius;			// 0x6c
};


class CLocalSoundInstance : public CSoundInstance
{
public:

	virtual DRESULT		Init(CSoundBuffer &soundBuffer, PlaySoundInfo &playSoundInfo, DDWORD dwOffsetTime);
	virtual DRESULT		UpdateOutput(DDWORD dwFrameTime);
	virtual DRESULT		Preupdate(DVector &vListenerPos);
};

class CAmbientSoundInstance : public CSoundInstance
{
public:

	CAmbientSoundInstance();					// Client.exe 0x5fa90

	virtual DRESULT		Init(CSoundBuffer &soundBuffer, PlaySoundInfo &playSoundInfo, DDWORD dwOffsetTime);
	virtual DRESULT		UpdateOutput(DDWORD dwFrameTime);
	virtual DRESULT		Preupdate(DVector &vListenerPos);
};

// 0x88 bytes.
class C3DSoundInstance : public CSoundInstance
{
public:

	C3DSoundInstance();							// Client.exe 0x5ffe0

	virtual DRESULT		Init(CSoundBuffer &soundBuffer, PlaySoundInfo &playSoundInfo, DDWORD dwOffsetTime);
	virtual DRESULT		UpdateOutput(DDWORD dwFrameTime);
	virtual DRESULT		Preupdate(DVector &vListenerPos);
	virtual DRESULT		SetPosition(const DVector &vPos, BOOL bTeleport);

public:

	DVector			m_vLastPosition;		// 0x70
	DVector			m_vVelocity;			// 0x7c
};

#endif  // __SOUNDINSTANCE_H__
