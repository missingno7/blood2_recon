// Client sound instances and their playback state.
// Original file name unknown. Based on AVP2-Reconstructed include/soundinstance.h.
// Methods follow Shogo Mac symbols. Flag names follow AVP2-Reconstructed.
// Reconstructed source, not original Monolith source.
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

	virtual ~CSoundInstance();

	virtual DRESULT		Init(CSoundBuffer &soundBuffer, PlaySoundInfo &playSoundInfo, DDWORD dwOffsetTime);
	virtual void		Term();
	virtual DRESULT		Set3DSample(void *h3DSample);
	virtual DRESULT		UpdateOutput(DDWORD dwFrameTime) = 0;
	virtual DRESULT		UpdateStreamingOutput();
	virtual DRESULT		Preupdate(DVector &vListenerPos) = 0;
	virtual BOOL		CanPlay();
	virtual DRESULT		Stop();
	virtual DRESULT		Silence();
	virtual DRESULT		Pause();
	virtual DRESULT		Resume();
	virtual DRESULT		SetPosition(const DVector &vPos, BOOL bTeleport);
	virtual DRESULT		GetPosition(DVector &vPos);
	virtual DRESULT		StartRendering();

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
	// Mutator names from Shogo Mac.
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

	SoundType		m_eType;
	CSoundBuffer	*m_pSoundBuffer;
#ifdef __SOUND_IMPL__
	CStreamingData	*m_pStream;
#else
	void			*m_pStream;				// Opaque CStreamingData in this view.
#endif
	FileIdentifier_t *m_pFileIdent;			// Used to find the buffer again in Reload.
	DDWORD			m_dwPlaySoundFlags;
	HSOUNDDE		m_hSound;
	DBYTE			m_nPriority;
	float			m_fModifiedPriority;
	DBYTE			m_nVolume;
	DDWORD			m_dwTimer;
	DDWORD			m_dwOffsetTime;
	DDWORD			m_dwLastTime;
	DDWORD			m_dwPauseCount;
	DDWORD			m_dwResumeTime;			// Timer value saved by the first Pause.
	DDWORD			m_dwSoundInstanceFlags;
	HSAMPLE			m_hSample;
	H3DSAMPLE		m_h3DSample;
	D_WORD			m_nNumCollisions;		// Name from AVP2-Reconstructed.
	DDWORD			m_dwListIndex;
	DLink			m_BufferLink;
	DVector			m_vPosition;
	float			m_fInnerRadius;
	float			m_fOuterRadius;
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

	DVector			m_vLastPosition;
	DVector			m_vVelocity;
};

#endif  // __SOUNDINSTANCE_H__
