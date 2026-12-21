// SoundInstance.cpp -- reconstructed LT1 Client sound instances and stream ring.
// Original TU/name support: Shogo Mac methods/traceback and SoundMgr.cpp ancestry.
// OURS: comments and stream class/member names; names are hypotheses, offsets are measured.
// AVP2 src/sound/soundinstance.cpp is the algorithm seed, back-evolved against Client.
// Complete TU-private views extend the existing partial ABI without changing peer headers.
// LT1 AIL_set_3D_sample_distances consumes four U32s (native __ftol pushes),
// unlike the later Miles F32 declaration in the shared partial header.
// ObjectBank construction/destruction uses the released ordinary allocator API.
// Generated stream-bank initialization and all bodies remain subject to the unchanged gate.
#include "bdefs.h"
#include "dlink.h"
#include "object_bank.h"
class DStream;
// OURS: API-generation compatibility declaration. The shared reconstructed
// header has the later F32 distance signature. Retail LT1 pushes U32 values;
// retain the common Miles declarations and provide that measured import view.
#define AIL_set_3D_sample_distances AIL_set_3D_sample_distances_later_generation
#include "mss.h"
#undef AIL_set_3D_sample_distances
DXDEC void AILCALL AIL_set_3D_sample_distances(H3DSAMPLE, U32, U32, U32, U32);

// Client sound buffers -- LT1 (Blood II 2.1 Client.exe) layout.
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: AVP2-Reconstructed include/soundbuffer.h (Talon layout; Jupiter runtime/sound/src/soundbuffer.h).
// Names: Shogo Mac (PEF, 2000-11) symbols CSoundBuffer / CStreamingSoundBuffer (ctor, dtor, Init(FileIdentifier_t&,
//   unsigned long), Term, Unload, Reload, GetLink, GetInstanceList, Get/SetSoundBufferFlags, GetDuration,
//   GetFileIdent); member names from the seed.
// Blood II evidence (Client.exe): CSoundBuffer ctor 0x5d8d0 (vtable 0x4800b0, 5 slots), CStreamingSoundBuffer
//   ctor 0x5e110 (vtable 0x4800d0); sizes 0x74 / 0x80 (CSoundMgr's StructBanks); offsets below are the ones the
//   sound manager (SoundMgr.cpp) touches. Unverified members are padding (OURS).
// LT1-vs-seed: Init takes a flags argument (streaming); Term/Unload/Reload are virtual (slots 2..4); the
//   touched flag is bit 1 of m_dwFlags (+0x08), the streaming flag bit 0; the duration is the buffer's.
#ifndef __SOUNDBUFFER_H__
#define __SOUNDBUFFER_H__

#include "mss.h"

class CSoundInstance;

// Sound buffer flags (m_dwFlags)
#define SOUNDBUFFERFLAG_STREAM		(1<<0)
#define SOUNDBUFFERFLAG_TOUCHED		(1<<1)		// OURS: name (Talon keeps a separate m_bTouched)


// FileIdentifier (client file manager): tag name FileIdentifier_t from the Mac symbol
// CreateBuffer__9CSoundMgrFR16FileIdentifier_tUl; member names AVP2 client_filemgr.h.
struct FileIdentifier_t
{
	void		*m_pData;		// 0x00 [STRICT CSoundMgr::CreateBuffer]
	DLink		m_Link;			// 0x04
	void		*m_hFileTree;	// 0x10
	D_WORD		m_FileID;		// 0x14
	D_WORD		m_NameLen;		// 0x16
	DBYTE		m_TypeCode;		// 0x18 [STRICT CSoundMgr::CreateBuffer]
	DBYTE		m_Flags;		// 0x19
	char		*m_Filename;	// 0x1c [STRICT CSoundMgr::Term]
};

#define TYPECODE_SOUND		4


// 0x74 bytes.
class CSoundBuffer
{
public:

	CSoundBuffer();								// Client.exe 0x5d8d0

	virtual ~CSoundBuffer();					// slot 0

	virtual DRESULT		Init(FileIdentifier_t &fileIdent, DDWORD dwFlags);	// slot 1
	virtual void		Term();					// slot 2

	DDWORD			GetSoundBufferFlags() const
	{ return m_dwFlags; }

	void			SetSoundBufferFlags(DDWORD dwFlags)
	{ m_dwFlags = dwFlags; }

	DDWORD			GetDuration() const
	{ return m_dwDuration; } // In milliseconds

	// (A) seed accessor (AVP2/Jupiter soundbuffer.h); native StartRendering tests its result [Client.exe 0x5f3e0].
	WAVEFORMATEX *	GetWaveFormat()
	{ return &m_WaveFormat; }

	FileIdentifier_t *GetFileIdent() const
	{ return m_pFileIdent; }

	virtual DRESULT		Unload();				// slot 3
	virtual DRESULT		Reload();				// slot 4

	DLink *			GetLink()
	{ return &m_Link; }

	DList *			GetInstanceList()
	{ return &m_InstanceList; }

    // Shogo Mac getter names. OURS: LT1 return types inferred from Miles calls
    // and Client field widths. The Mac sound-buffer layout differs from Windows.
    DDWORD GetSoundDataLen() const { return m_dwFileSize; }
    BYTE *GetSoundData() const { return m_pFileData; }
    DDWORD GetPlaybackRate() const { return m_WaveFormat.nSamplesPerSec; }
    S32 GetSampleType() const { return m_nSampleType; }

	// Mac CSoundBuffer accessor (Set3DSample passes the sample info to AIL_set_3D_sample_info through it). OURS: the Mac
	// prototype takes a non-const _AILSOUNDINFO*, so the const method returns a non-const pointer.
	AILSOUNDINFO *	GetSampleInfo() const
	{ return (AILSOUNDINFO *)&m_SoundInfo; }

public:

	FileIdentifier_t *m_pFileIdent;			// 0x04 [STRICT CSoundMgr::Term]
	DDWORD			m_dwFlags;				// 0x08 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]
	BYTE *m_pFileData; DDWORD m_dwFileSize; DDWORD m_dwDataSize;
 WAVEFORMATEX m_WaveFormat; // OURS names; measured offsets C,10,14,18
	DDWORD			m_dwDuration;			// 0x2c [STRICT CSoundMgr::CompareSoundInstances]
	S32 m_nSampleType; AILSOUNDINFO m_SoundInfo; // measured 30,34
	DList			m_InstanceList;			// 0x58 [STRICT CSoundMgr::RemoveAllUntaggedSoundBuffers]
	DLink			m_Link;					// 0x68 [STRICT CSoundMgr::CreateBuffer, RemoveBuffer]
};

// 0x80 bytes.
class CStreamingSoundBuffer : public CSoundBuffer
{
public:

	CStreamingSoundBuffer();					// Client.exe 0x5e110

	virtual ~CStreamingSoundBuffer();

	virtual DRESULT		Init(FileIdentifier_t &fileIdent, DDWORD dwFlags);
	virtual void		Term();
	virtual DRESULT		Unload();
	virtual DRESULT		Reload();

    // Shogo Mac accessor. OURS: Windows data offset from StartRendering.
    DDWORD GetDataPos() const { return m_dwDataStart; }

public:

	DStream *m_pStream; DDWORD m_dwDataStart; DDWORD m_dwDataEnd; // OURS names, measured offsets
};

#endif  // __SOUNDBUFFER_H__

// Client sound instances -- LT1 (Blood II 2.1 Client.exe) layout.
//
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
//   the vtables and the CSoundMgr call sites (argument sizes from the targets' ret n). Unverified members are
//   padding (OURS).
// LT1-vs-seed: virtual Set3DSample(void*) (slot 3) and a non-virtual SetSample(void*) replace Talon's
//   Acquire*Sample; CanPlay and UpdateStreamingOutput are instance virtuals; Stop/Silence take no argument;
//   no stream/filter/obstruction members.
#ifndef __SOUNDINSTANCE_H__
#define __SOUNDINSTANCE_H__

#include "soundbuffer.h"
class CSoundStream;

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

// User data slot that remembers which buffer a 3d sample was set up with.
#define SAMPLE_BUFFER	3
#define SOUNDINSTANCEFLAG_PAUSED (1<<5)
#define SOUNDINSTANCEFLAG_ENDLOOP (1<<6)  // Jupiter soundinstance.h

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

	// Mac CSoundInstance mutators (SetTimer is called by Init/UpdateTimer/Resume, SetSoundInstanceFlags by the end-of-sample
	// callback in the Shogo Mac build); AVP2 soundinstance.cpp uses SetTimer the same way.
	void			SetTimer(DDWORD dwTimer)
	{ m_dwTimer = dwTimer; }

	void			SetSoundInstanceFlags(DDWORD dwFlags)
	{ m_dwSoundInstanceFlags = dwFlags; }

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

	SoundType		m_eType;				// 0x04 [STRICT CSoundMgr::RemoveInstance]
	CSoundBuffer	*m_pSoundBuffer;		// 0x08 [STRICT CSoundMgr::Term]
	CSoundStream *m_pStream; FileIdentifier_t *m_pFileIdent;
	DDWORD			m_dwPlaySoundFlags;		// 0x14 [STRICT CSoundMgr::FindSoundInstance]
	HSOUNDDE		m_hSound;				// 0x18 [STRICT CSoundMgr::FindSoundInstance]
	DBYTE			m_nPriority;			// 0x1c (ctor: byte store)
	float			m_fModifiedPriority;	// 0x20 [STRICT CSoundMgr::CompareSoundInstances]
	DBYTE			m_nVolume;				// 0x24 (ctor: byte store)
	DDWORD			m_dwTimer;				// 0x28 [STRICT CSoundMgr::CompareSoundInstances]
	DDWORD m_dwOffsetTime, m_dwLastTime, m_dwPauseCount, m_dwResumeTime;
	DDWORD			m_dwSoundInstanceFlags;	// 0x3c [STRICT CSoundMgr::Update]
	HSAMPLE			m_hSample;				// 0x40 [STRICT CSoundMgr::Update]
	H3DSAMPLE		m_h3DSample;			// 0x44 [STRICT CSoundMgr::Update]
	D_WORD			m_nNumCollisions;		// 0x48 (ctor: word store; seed name)
	DDWORD			m_dwListIndex;			// 0x4c [STRICT CSoundMgr::RemoveInstance]
	DLink			m_BufferLink;			// 0x50 (ctor: tied off)
	DVector m_vPosition; float m_fInnerRadius, m_fOuterRadius;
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

	DVector m_vLastPosition, m_vVelocity;
};

#endif  // __SOUNDINSTANCE_H__

#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "quat_lt1.h"
#include "soundmgr.h"
#include <math.h>
extern DDWORD g_dwSoundMemory;

// OURS: class spelling; native ring node is 24 bytes, bank cache/preallocation are 8.
class CSoundStream {
public:
 CSoundStream(); ~CSoundStream() { Term(); }
 DRESULT Init(CSoundBuffer*, CSoundInstance*); void Term();
 DDWORD Read(void*, DDWORD); DDWORD FillBuffer(BYTE);
 BYTE *m_Buffers[2]; DDWORD m_BufferSize, m_Position;
 CSoundBuffer *m_pSoundBuffer; CSoundInstance *m_pSoundInstance;
};
// OURS: TU-local like the two de_file stream banks. Only this TU uses it.
static ObjectBank<CSoundStream> g_SoundStreamBank(8,8);
static void AILCALL EOSSampleCallback(HSAMPLE hSample) {
 CSoundInstance *pInstance=GetSoundMgr()->GetLinkSampleSoundInstance(hSample);
 if(pInstance) pInstance->m_dwSoundInstanceFlags |= 0x40;
}
CSoundStream::CSoundStream() {
 m_Buffers[0]=m_Buffers[1]=0; m_Position=0; m_pSoundBuffer=0;
}
// Form: binary-guided (no seed for the LT1 stream ring); buffer size is the larger of the AIL
// minimum, 10240 bytes and half the minimum stream time, block aligned [Client.exe 0x5ea70].
DRESULT CSoundStream::Init(CSoundBuffer *pBuffer, CSoundInstance *pInstance)
{
	CSoundMgr *pSoundMgr;
	WAVEFORMATEX *pWaveFormat;
	DDWORD dwBufferSize;

	Term();

	pSoundMgr = GetSoundMgr();
	pWaveFormat = pBuffer->GetWaveFormat();
	if (!pWaveFormat)
		dwBufferSize = 0;
	else
	{
		AIL_lock();
		dwBufferSize = AIL_minimum_sample_buffer_size(pSoundMgr->m_hDigDriver, pWaveFormat->nSamplesPerSec, pBuffer->m_nSampleType);
		AIL_unlock();
		dwBufferSize = DMAX(dwBufferSize, 10240);
		dwBufferSize = DMAX(dwBufferSize, (DDWORD)(pWaveFormat->nAvgBytesPerSec * pSoundMgr->m_fMinStreamTime * 0.5f));
		dwBufferSize -= dwBufferSize % pWaveFormat->nBlockAlign;
	}

	m_BufferSize = dwBufferSize;
	if (!dwBufferSize)
		return LT_ERROR;

	m_pSoundBuffer = pBuffer;
	m_pSoundInstance = pInstance;
	m_Buffers[0] = new BYTE[dwBufferSize * 2];
	m_Buffers[1] = m_Buffers[0] + m_BufferSize;
	g_dwSoundMemory += m_BufferSize * 2;
	m_Position = ((CStreamingSoundBuffer*)pBuffer)->m_dwDataStart;
	return LT_OK;
}
void CSoundStream::Term() {
 if(m_Buffers[0]) {g_dwSoundMemory-=m_BufferSize*2; delete [] m_Buffers[0]; m_Buffers[0]=0;}
 m_Buffers[1]=0; m_Position=0; m_pSoundBuffer=0;
}
// Form: binary-guided; the stream is re-read through the buffer for every call and the past-end
// case returns from the else branch [STRICT Client.exe 0x5ebb0].
DDWORD CSoundStream::Read(void *pData, DDWORD length)
{
	DDWORD newPos, readSize;

	if(m_Position + length > ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd)
	{
		if(m_Position < ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd)
			length = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd - m_Position;
		else
			return 0;
	}

	((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pStream->SeekTo(m_Position);
	((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pStream->Read(pData, length);
	newPos = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pStream->GetPos();
	readSize = newPos - m_Position;
	m_Position = newPos;
	return readSize;
}
// Form: binary-guided; the buffer pointer is cached, locals declared size-first (SIB order)
// [STRICT Client.exe 0x5ec20].
DDWORD CSoundStream::FillBuffer(BYTE index)
{
	DDWORD size, more;
	BYTE *pBuffer;

	pBuffer = m_Buffers[index];
	size = Read(pBuffer, m_BufferSize);
	while(size < m_BufferSize && (m_pSoundInstance->m_dwPlaySoundFlags & PLAYSOUND_LOOP))
	{
		m_Position = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataStart;
		more = Read(&pBuffer[size], m_BufferSize - size);
		if(!more)
			break;

		size += more;
	}

	return size;
}
CSoundInstance::CSoundInstance()
{
    m_eType = SOUNDTYPE_LOCAL;
    m_pSoundBuffer = 0;
    m_pStream = 0;
    m_dwPlaySoundFlags = 0;
    m_dwSoundInstanceFlags = SOUNDINSTANCEFLAG_READY;
    m_nPriority = 0;
    m_nVolume = 0;
    m_dwOffsetTime = 0;
    m_dwTimer = 0;
    m_dwLastTime = 0;
    m_dwPauseCount = 0;
    m_dwResumeTime = 0;
    m_hSample = 0;
    m_h3DSample = 0;
    m_nNumCollisions = 0;
    m_fModifiedPriority = 0.0f;
    m_dwListIndex = 0;
    m_hSound = (HSOUNDDE)0xffff;
    dl_TieOff(&m_BufferLink);
    // Client ctor does not write m_pFileIdent at +0x10 or the base position at +0x5c.
}

DRESULT CSoundInstance::GetPosition(DVector &vPos)
{
    VEC_COPY(vPos, m_vPosition);    // member-wise copy [STRICT Client.exe 0x5ecd0]
    return LT_OK;
}

DRESULT CSoundInstance::SetPosition(const DVector &vPos, BOOL bTeleport)
{
    VEC_COPY(m_vPosition, vPos);
    return LT_OK;
}

CSoundInstance::~CSoundInstance()
{
    CSoundInstance::Term();
}

DRESULT CSoundInstance::Init(CSoundBuffer &soundBuffer,
                             PlaySoundInfo &playSoundInfo,
                             DDWORD dwOffsetTime)
{
    DDWORD duration;

    Term();

    m_dwSoundInstanceFlags = SOUNDINSTANCEFLAG_READY;
    m_pSoundBuffer = &soundBuffer;
    m_pFileIdent = m_pSoundBuffer->GetFileIdent();
    m_dwPlaySoundFlags = playSoundInfo.m_dwFlags;
    m_nPriority = playSoundInfo.m_nPriority;
    if (m_dwPlaySoundFlags & 0x40)
        m_nVolume = playSoundInfo.m_nVolume;
    else
        m_nVolume = 100;

    m_dwOffsetTime = dwOffsetTime;
    m_nNumCollisions = 0;
    m_hSample = 0;
    m_h3DSample = 0;
    m_fModifiedPriority = (float)m_nPriority + 1.0f;
    m_dwResumeTime = 0;

    if (m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM)
    {
        m_pStream = g_SoundStreamBank.Allocate();
        // Mac checks the allocation with an assertion. Client calls Init unconditionally.
        if (m_pStream->Init(m_pSoundBuffer, this) != LT_OK)
        {
            Term();
            return LT_ERROR;
        }
    }

    if (m_dwPlaySoundFlags & 0x100)
    {
        m_hSound = (HSOUNDDE)0xffff;
        playSoundInfo.m_hSound = (HSOUNDDE)this;
    }
    else
    {
        m_hSound = playSoundInfo.m_hSound;
        cm_AddToObjectMap(g_pClientMgr, (WORD)playSoundInfo.m_hSound);
        g_pClientMgr->m_ObjectMap[(WORD)playSoundInfo.m_hSound].m_nRecordType = 2;
        g_pClientMgr->m_ObjectMap[(WORD)playSoundInfo.m_hSound].m_pRecordData = this;
    }

    dl_AddTail(m_pSoundBuffer->GetInstanceList(), &m_BufferLink, this);
    m_dwListIndex = 0;

    duration = m_pSoundBuffer->GetDuration();
    SetTimer(duration);
    if (m_dwOffsetTime > 0)
    {
        if (m_dwOffsetTime > duration)
        {
            if (m_dwPlaySoundFlags & 4)
            {
                SetTimer(m_dwTimer - ((m_dwOffsetTime - duration) % duration));
            }
            else
            {
                m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_PLAYING;
                m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_DONE;
            }
        }
        else
        {
            SetTimer(m_dwTimer - m_dwOffsetTime);
        }
    }

    m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_FIRSTUPDATE;
    return LT_OK;
}

void CSoundInstance::Term()
{
    Stop();

    if ((WORD)m_hSound != 0xffff && !(m_dwPlaySoundFlags & 0x100))
        cm_ClearObjectMapEntry(g_pClientMgr, (WORD)m_hSound);

    m_hSound = (HSOUNDDE)0xffff;
    m_dwSoundInstanceFlags = SOUNDINSTANCEFLAG_READY;
    if (m_pSoundBuffer)
    {
        dl_RemoveAt(m_pSoundBuffer->GetInstanceList(), &m_BufferLink);
        m_pSoundBuffer = 0;
    }
    dl_TieOff(&m_BufferLink);

    m_pFileIdent = 0;
    if (m_pStream)
    {
        m_pStream->Term();
        g_SoundStreamBank.Free(m_pStream);
        m_pStream = 0;
    }

    m_dwPlaySoundFlags = 0;
    m_nPriority = 0;
    m_nVolume = 100;
    m_dwOffsetTime = 0;
    m_nNumCollisions = 0;
    m_dwResumeTime = 0;
    m_hSample = 0;
    m_h3DSample = 0;
    m_fModifiedPriority = 0.0f;
    m_dwListIndex = 0;
}

DRESULT CSoundInstance::Stop()
{
    m_dwTimer = 0;
    m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_DONE;
    Silence();
    return LT_OK;
}

DRESULT CSoundInstance::Silence()
{
    m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_PLAYING;

    if (m_hSample)
    {
        AIL_lock();
        AIL_end_sample(m_hSample);
        AIL_unlock();
        SetSample(0);
    }
    else if (m_h3DSample)
    {
        AIL_lock();
        AIL_end_3D_sample(m_h3DSample);
        AIL_unlock();
        Set3DSample(0);
    }

    return LT_OK;
}

DRESULT CSoundInstance::Pause()
{
    if (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING)
        Silence();

    if (m_dwPauseCount == 0)
    {
        m_dwSoundInstanceFlags |= 0x20;
        m_dwResumeTime = m_dwTimer;
    }
    ++m_dwPauseCount;
    return LT_OK;
}

DRESULT CSoundInstance::Resume()
{
    if (!(m_dwSoundInstanceFlags & 0x20) || m_dwPauseCount == 0)
        return LT_ERROR;

    --m_dwPauseCount;
    if (m_dwPauseCount == 0)
    {
        m_dwSoundInstanceFlags &= ~0x20;
        SetTimer(m_dwResumeTime);
        m_dwResumeTime = 0;
    }
    return LT_OK;
}

BOOL CSoundInstance::UpdateTimer(DDWORD dwFrameTime)
{
    DDWORD currentTime;
    DDWORD duration, nextTime; // OURS: nextTime holds the Mac r28 result before SetTimer.

    if (m_dwSoundInstanceFlags & 0x20)
        return TRUE;

    if (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_FIRSTUPDATE)
    {
        m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_FIRSTUPDATE;
        return TRUE;
    }

    if (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING)
    {
        AIL_lock();
        currentTime = AIL_ms_count();
        AIL_unlock();
        dwFrameTime = currentTime - m_dwLastTime;
        m_dwLastTime = currentTime;
    }

    if (!m_pSoundBuffer)
    {
        SetTimer(0);
        return FALSE;
    }

    duration = m_pSoundBuffer->GetDuration();
    if (m_dwTimer > duration && m_dwTimer - duration < dwFrameTime)
    {
        SetTimer(duration);
    }
    else if (m_dwTimer <= dwFrameTime)
    {
        if (GetPlaySoundFlags() & 4)
        {
            if (duration + m_dwTimer <= dwFrameTime)
                nextTime = duration - ((dwFrameTime - m_dwTimer) % duration);
            else
                nextTime = duration + m_dwTimer - dwFrameTime;
            SetTimer(nextTime);
        }
        else
        {
            SetTimer(0);
        }
    }
    else if (m_nNumCollisions != 1)
    {
        SetTimer(m_dwTimer - dwFrameTime);
    }

    if (m_dwTimer == 0 && !(m_dwPlaySoundFlags & 4))
    {
        if (!(m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM) ||
            (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_ENDLOOP))
            return FALSE;
    }

    return TRUE;
}

// OURS: ordinary-source back-evolution of Client sample assignment/rendering.
// Reconstructed from Client.exe 0x5f180, 0x5f280, and 0x5f3e0, with AVP2
// soundinstance.cpp as the ancestry reference; names/comments remain reconstructed.
//
// Client soundbuffer.h field names supplied by the owning lead: m_pFileData
// +0x0c, m_dwFileSize +0x10, m_dwDataSize +0x14, m_WaveFormat +0x18,
// m_nSampleType +0x30, m_SoundInfo +0x34; stream extension data starts at
// CStreamingSoundBuffer::m_dwDataStart +0x78.  CSoundStream::m_Position is a
// file offset (DWORD), not a host pointer.
namespace
{
    inline DWORD SoundVolumeToAIL(DBYTE nVolume)
    {
        return (static_cast<int>(nVolume) * 127) / 100;
    }
}

// Client callback symbol: manifest name EOSSampleCallback, RVA 0x5ea40.
extern void __stdcall EOSSampleCallback(void *pSample);

DRESULT CSoundInstance::SetSample(void *hSample)
{
    if (m_hSample)
        GetSoundMgr()->ReleaseSWSample(m_hSample);

    m_hSample = static_cast<HSAMPLE>(hSample);
    if (!m_hSample)
        return LT_OK;

    AIL_lock();
    GetSoundMgr()->LinkSampleSoundInstance(m_hSample, this);
    AIL_init_sample(m_hSample);
    AIL_set_sample_type(m_hSample, m_pSoundBuffer->GetSampleType(), 0);
    AIL_set_sample_playback_rate(m_hSample, m_pSoundBuffer->GetPlaybackRate());
    AIL_register_EOS_callback(m_hSample, reinterpret_cast<void *>(EOSSampleCallback));
    AIL_set_sample_pan(m_hSample, 0x40);

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (!pSoundMgr->m_bSWReverb || !(m_dwPlaySoundFlags & 0x80))
        AIL_set_sample_reverb(m_hSample, 0.0f, 0.0f, 0.0f);

    AIL_set_sample_volume(m_hSample, SoundVolumeToAIL(m_nVolume));
    if (!(m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM))
    {
        AIL_set_sample_address(m_hSample, m_pSoundBuffer->GetSoundData(),
                               m_pSoundBuffer->GetSoundDataLen());
    }
    AIL_unlock();
    return LT_OK;
}

DRESULT CSoundInstance::Set3DSample(void *h3DSample)
{
    float fReverbMix;   // function scope: native reserves its own frame slot

    if (m_h3DSample)
        GetSoundMgr()->Release3DSample(m_h3DSample);

    m_h3DSample = static_cast<H3DSAMPLE>(h3DSample);
    if (!m_h3DSample)
        return LT_OK;

    GetSoundMgr()->Link3DSampleSoundInstance(m_h3DSample, this);

    // The stream case is linked but intentionally does not initialize AIL's
    // 3D sample-info object here (Client 0x5f2b6..0x5f2bd).
    if (m_pSoundBuffer->m_dwFlags & SOUNDBUFFERFLAG_STREAM)
        return LT_OK;

    AIL_lock();
    if (AIL_3D_user_data(m_h3DSample, SAMPLE_BUFFER) !=
        static_cast<S32>(reinterpret_cast<DWORD>(m_pSoundBuffer)))
    {
        if (!AIL_set_3D_sample_info(m_h3DSample, &m_pSoundBuffer->m_SoundInfo))
        {
            AIL_unlock();
            GetSoundMgr()->Release3DSample(m_h3DSample);
            m_h3DSample = 0;
            return LT_ERROR;
        }
        AIL_set_3D_user_data(m_h3DSample, SAMPLE_BUFFER,
                             static_cast<S32>(reinterpret_cast<DWORD>(m_pSoundBuffer)));
    }

    // Client stores integer radii after adding 0.5f, then passes the same
    // outer/inner pair for front and back distances.  The Client AIL import
    // view used by the owning TU declares these four ABI arguments as U32.
    const U32 nOuter = static_cast<U32>(m_fOuterRadius + 0.5f);
    const U32 nInner = static_cast<U32>(m_fInnerRadius + 0.5f);
    AIL_set_3D_sample_distances(m_h3DSample, nOuter, nInner, nOuter, nInner);
    AIL_set_3D_sample_volume(m_h3DSample, SoundVolumeToAIL(m_nVolume));
    AIL_set_3D_position(m_h3DSample, 0.0f, 0.0f, 0.0f);
    AIL_set_3D_velocity_vector(m_h3DSample, 0.0f, 0.0f, 0.0f);

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (pSoundMgr->m_b3DReverb && !(m_dwPlaySoundFlags & 0x80))
    {
        fReverbMix = 0.0f;
        AIL_set_3D_sample_preference(m_h3DSample,
                                     "EAX sample reverb mix",
                                     &fReverbMix);
    }
    AIL_unlock();
    return LT_OK;
}

// Form: AVP2 src/sound/soundinstance.cpp CSoundInstance::StartRendering (wave-format check, loop
// setup, timer/duration branches), back-evolved to the LT1 CSoundStream ring for streaming buffers.
DRESULT CSoundInstance::StartRendering()
{
	WAVEFORMATEX *pWaveFormat;
	DDWORD dwCurPos;
	S32 nBuffer;
	CSoundBuffer *pSoundBuffer;

	if (!m_hSample && !m_h3DSample)
		return LT_ERROR;

	if (!m_pSoundBuffer)
		return LT_ERROR;

	// Check if we're to loop the sound.
	if ((m_dwPlaySoundFlags & PLAYSOUND_LOOP) && !(m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM))
	{
		AIL_lock();
		if (m_hSample)
			AIL_set_sample_loop_count(m_hSample, 0);
		else
			AIL_set_3D_sample_loop_count(m_h3DSample, 0);
		AIL_unlock();
	}

	m_nNumCollisions = 0;

	pWaveFormat = m_pSoundBuffer->GetWaveFormat();
	if (!pWaveFormat)
		return LT_ERROR;

	// Handle streaming sounds.
	if (m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM)
	{
		pSoundBuffer = m_pSoundBuffer;
		GetSoundMgr()->LockThread();

		// If the timer is at the beginning, the first buffer is the preloaded data.
		if (m_dwTimer == pSoundBuffer->GetDuration())
		{
			AIL_lock();
			nBuffer = AIL_sample_buffer_ready(m_hSample);
			if (nBuffer != -1)
			{
				AIL_load_sample_buffer(m_hSample, nBuffer, pSoundBuffer->m_pFileData, pSoundBuffer->m_dwDataSize);
				m_pStream->m_Position = ((CStreamingSoundBuffer*)pSoundBuffer)->GetDataPos() + m_pStream->m_BufferSize;
			}
			else
			{
				m_pStream->m_Position = ((CStreamingSoundBuffer*)pSoundBuffer)->GetDataPos();
			}
			AIL_unlock();
		}
		else
		{
			// Byte offset into the data, on a block boundary.
			dwCurPos = (DDWORD)((double)((pSoundBuffer->GetDuration() - m_dwTimer) * pWaveFormat->nAvgBytesPerSec) * 0.001);
			dwCurPos = ((CStreamingSoundBuffer*)pSoundBuffer)->GetDataPos() + dwCurPos - (dwCurPos % pWaveFormat->nBlockAlign);
			if (dwCurPos >= ((CStreamingSoundBuffer*)pSoundBuffer)->GetDataPos() + pSoundBuffer->GetSoundDataLen())
				dwCurPos = ((CStreamingSoundBuffer*)pSoundBuffer)->GetDataPos() + pSoundBuffer->GetSoundDataLen();
			m_pStream->m_Position = dwCurPos;

			AIL_lock();
			nBuffer = AIL_sample_buffer_ready(m_hSample);
			if (nBuffer != -1)
				AIL_load_sample_buffer(m_hSample, nBuffer, m_pStream->m_Buffers[nBuffer], m_pStream->FillBuffer((BYTE)nBuffer));
			AIL_unlock();
		}

		GetSoundMgr()->UnlockThread();
	}
	else if (m_h3DSample)
	{
		// Byte offset into the data, on a block boundary.
		dwCurPos = (DDWORD)((float)m_pSoundBuffer->GetSoundDataLen() * (1.0f - (float)m_dwTimer / (float)m_pSoundBuffer->GetDuration()));
		dwCurPos -= dwCurPos % pWaveFormat->nBlockAlign;

		AIL_lock();
		AIL_set_3D_sample_offset(m_h3DSample, dwCurPos);
		AIL_resume_3D_sample(m_h3DSample);
		AIL_unlock();
	}
	else
	{
		dwCurPos = m_pSoundBuffer->GetDuration() - m_dwTimer;
		AIL_lock();
		AIL_set_sample_ms_position(m_hSample, dwCurPos);
		AIL_resume_sample(m_hSample);
		AIL_unlock();
	}

	m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_ENDLOOP;
	m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_PLAYING | SOUNDINSTANCEFLAG_WASPLAYING;

	// Record time
	AIL_lock();
	m_dwLastTime = AIL_ms_count();
	AIL_unlock();

	return LT_OK;
}

// OURS: recovered remaining local/base sound-instance functions,
// Client.exe 2.1; private ABI fields above are constrained by native accesses.

// Form: Jupiter runtime/sound/src/soundbuffer.cpp CSoundBuffer::CanPlay (accessor calls, ABS-style
// timer difference), back-evolved to the LT1 member of CSoundInstance [STRICT Client.exe 0x5f660].
BOOL CSoundInstance::CanPlay()
{
    DLink *pCur;
    DDWORD dwPlaying;
    CSoundInstance *pSoundInstance;

    if (!m_pSoundBuffer)
        return TRUE;

    if (GetSoundInstanceFlags() & SOUNDINSTANCEFLAG_PAUSED)
        return FALSE;

    if (GetTimer() > m_pSoundBuffer->GetDuration())
        return FALSE;

    if (m_pSoundBuffer->GetInstanceList()->m_nElements > 1)
    {
        pCur = m_pSoundBuffer->GetInstanceList()->m_Head.m_pNext;
        dwPlaying = 0;
        while (pCur != &m_pSoundBuffer->GetInstanceList()->m_Head && dwPlaying < 1)
        {
            pSoundInstance = (CSoundInstance *)pCur->m_pData;
            pCur = pCur->m_pNext;
            if (!pSoundInstance)
                continue;

            if (pSoundInstance == this)
                continue;

            if (!pSoundInstance->GetSample() && !pSoundInstance->Get3DSample())
                continue;

            if (abs((long)pSoundInstance->GetTimer() - (long)GetTimer()) < 5)
                dwPlaying++;
        }

        if (dwPlaying > 0)
        {
            ++m_nNumCollisions;
            return FALSE;
        }
    }

    return TRUE;
}

DRESULT CSoundInstance::UpdateStreamingOutput()
{
    if (!m_hSample || !m_pStream)
        return LT_ERROR;

    AIL_lock();
    S32 bufferIndex = AIL_sample_buffer_ready(m_hSample);
    if (bufferIndex != -1)
    {
        DDWORD bytesRead = m_pStream->FillBuffer(bufferIndex);
        AIL_load_sample_buffer(m_hSample, bufferIndex,
                               m_pStream->m_Buffers[bufferIndex], bytesRead);
    }
    AIL_unlock();

    return LT_OK;
}

DRESULT CSoundInstance::Unload()
{
    Silence();

    if (m_pSoundBuffer)
    {
        dl_RemoveAt(m_pSoundBuffer->GetInstanceList(), &m_BufferLink);
        m_pSoundBuffer = 0;
    }
    dl_TieOff(&m_BufferLink);

    if (m_pStream)
    {
        m_pStream->Term();
        g_SoundStreamBank.Free(m_pStream);
        m_pStream = 0;
    }

    return LT_OK;
}

DRESULT CSoundInstance::Reload()
{
    Unload();

    if (!m_pFileIdent || !m_pFileIdent->m_pData)
        return LT_ERROR;

    m_pSoundBuffer = (CSoundBuffer *)m_pFileIdent->m_pData;
    if (!m_pSoundBuffer)
        return LT_ERROR;

    if (m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM)
    {
        m_pStream = g_SoundStreamBank.Allocate();
        if (m_pStream->Init(m_pSoundBuffer, this) != LT_OK)
        {
            Term();
            return LT_ERROR;
        }
    }

    dl_AddTail(m_pSoundBuffer->GetInstanceList(), &m_BufferLink, this);
    return LT_OK;
}

DRESULT CLocalSoundInstance::Init(CSoundBuffer &soundBuffer,
                                  PlaySoundInfo &playSoundInfo,
                                  DDWORD dwOffsetTime)
{
    DRESULT result = CSoundInstance::Init(soundBuffer, playSoundInfo, dwOffsetTime);
    if (result != LT_OK)
        return result;

    m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_EARSHOT;
    SetPosition(GetSoundMgr()->m_vListenerPosition, TRUE);
    m_fInnerRadius = 5.0f;
    m_fOuterRadius = 10.0f;
    return LT_OK;
}

DRESULT CLocalSoundInstance::Preupdate(DVector &)
{
    return LT_OK;
}

// Form: Jupiter runtime/sound/src/soundinstance.cpp CLocalSoundInstance::UpdateOutput (locals, manager
// fetched per use, listener read before the lock), back-evolved to LT1 AIL calls. The commit flag is read
// through the CommitChanges() accessor (Client sign-extends it; OURS: accessor shape).
DRESULT CLocalSoundInstance::UpdateOutput(DDWORD dwFrameTime)
{
	ReverbProperties reverbProperties;
	DVector vPosition, vUp;
	DVector vTemp;

	H3DPOBJECT h3DListener;

	if (!m_hSample && !m_h3DSample)
		return LT_ERROR;

	if (GetSoundMgr()->CommitChanges() || !(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		if (m_hSample)
		{
			// Set new reverb
			if (GetSoundMgr()->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
			{
				reverbProperties.m_dwParams = REVERBPARAM_VOLUME | REVERBPARAM_REFLECTTIME | REVERBPARAM_DECAYTIME;
				GetSoundMgr()->GetReverbProperties(&reverbProperties);
				AIL_lock();
				AIL_set_sample_reverb(m_hSample, reverbProperties.m_fVolume, reverbProperties.m_fReflectTime,
					reverbProperties.m_fDecayTime);
				AIL_unlock();
			}
		}
		else
		{
			// Put the sound right in front of the listener
			h3DListener = GetSoundMgr()->m_h3DListener;
			AIL_lock();
			AIL_3D_orientation(h3DListener, &vPosition.x, &vPosition.y, &vPosition.z, &vUp.x, &vUp.y, &vUp.z);
			vPosition *= 5.0f;

			// Update the position
			AIL_3D_position(m_h3DSample, &vTemp.x, &vTemp.y, &vTemp.z);
			if (VEC_DISTSQR(vTemp, vPosition) > 0.5f)
				AIL_set_3D_position(m_h3DSample, vPosition.x, vPosition.y, vPosition.z);
			AIL_unlock();
		}
	}

	// Check if not played yet
	if (!(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		if (StartRendering() != LT_OK)
			return LT_ERROR;
	}

	return LT_OK;
}

// OURS: recovered ambient instance; layout evidence in the immutable region handoff.

CAmbientSoundInstance::CAmbientSoundInstance()
{
    VEC_INIT(m_vPosition);
    m_fInnerRadius = 0.0f;
    m_fOuterRadius = 0.0f;
    m_eType = SOUNDTYPE_AMBIENT;
}

DRESULT CAmbientSoundInstance::Init(CSoundBuffer &soundBuffer,
                                    PlaySoundInfo &playSoundInfo,
                                    DDWORD dwOffsetTime)
{
    DRESULT result = CSoundInstance::Init(soundBuffer, playSoundInfo, dwOffsetTime);
    if (result != LT_OK)
        return result;

    SetPosition(playSoundInfo.m_vPosition, FALSE);
    m_fInnerRadius = playSoundInfo.m_fInnerRadius;
    m_fOuterRadius = playSoundInfo.m_fOuterRadius + 0.01f;
    return LT_OK;
}

DRESULT CAmbientSoundInstance::Preupdate(DVector &vListenerPos)
{
    if (m_dwPlaySoundFlags & PLAYSOUND_CLIENTLOCAL)
    {
        if (g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pFrameClientObject)
            VEC_COPY(m_vPosition, g_pClientMgr->m_pCurShell->m_pFrameClientObject->m_Pos);
    }

    float fDist = VEC_DIST(vListenerPos, m_vPosition);
    if (fDist > 1.0f)
        m_fModifiedPriority = ((float)m_nVolume * 0.01f) / fDist;
    else
        m_fModifiedPriority = (float)m_nVolume * 0.01f;

    m_fModifiedPriority += (float)m_nPriority;

    if (fDist <= 1.5f * m_fOuterRadius)
        m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_EARSHOT;
    else
        m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_EARSHOT;

    return LT_OK;
}

// Form: AVP2 src/sound/soundinstance.cpp CAmbientSoundInstance::UpdateOutput (statement structure) back-evolved to the LT1
// Client (0x5fc20) with the DVector.h macros and a GetSoundMgr() fetch at every use (Shogo Mac call list: GetSoundMgr +
// GetListenerPosition per use). VEC_DISTSQR/VEC_DIST evaluate the listener-position accessor six times (five hoisted
// address temps); VEC_CROSS(vUp, ...) keeps its six GetSoundMgr() calls although vUp is dead; the volume clamp is DMIN;
// the 3D branch is a plain else. OURS: local names and the declaration order (reverb first: native frame).
DRESULT CAmbientSoundInstance::UpdateOutput(DDWORD)
{
	ReverbProperties reverbProperties;
	DBYTE nScaledVolume;
	float fDist, fDistSqrd, fMinDistSqrd, fMaxDistSqrd, fScale;
	DVector vPosition, vUp;
	DVector vTemp;

	if (!m_hSample && !m_h3DSample)
		return LT_ERROR;

	if (GetSoundMgr()->CommitChanges() || !(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		if (m_hSample)
		{
			fDistSqrd = VEC_DISTSQR(GetSoundMgr()->GetListenerPosition(), m_vPosition);
			fMinDistSqrd = m_fInnerRadius * m_fInnerRadius;
			fMaxDistSqrd = m_fOuterRadius * m_fOuterRadius;

			if (fDistSqrd <= fMinDistSqrd)
				fScale = 1.0f;
			else if (fDistSqrd >= fMaxDistSqrd)
				fScale = 0.0f;
			else
			{
				fDist = (float)sqrt(fDistSqrd);
				fScale = 1.0f - ((fDist - m_fInnerRadius) / (m_fOuterRadius - m_fInnerRadius));
			}

			nScaledVolume = (DBYTE)((float)m_nVolume * fScale);
			nScaledVolume = DMIN(nScaledVolume, 100);

			AIL_lock();
			if (nScaledVolume != (DBYTE)AIL_sample_volume(m_hSample))
				AIL_set_sample_volume(m_hSample, nScaledVolume);
			AIL_unlock();

			if (GetSoundMgr()->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
			{
				reverbProperties.m_dwParams = REVERBPARAM_VOLUME | REVERBPARAM_REFLECTTIME | REVERBPARAM_DECAYTIME;
				GetSoundMgr()->GetReverbProperties(&reverbProperties);

				AIL_lock();
				AIL_set_sample_reverb(m_hSample,
				                      reverbProperties.m_fVolume,
				                      reverbProperties.m_fReflectTime,
				                      reverbProperties.m_fDecayTime);
				AIL_unlock();
			}
		}
		else
		{
			fDist = VEC_DIST(GetSoundMgr()->GetListenerPosition(), m_vPosition);

			VEC_COPY(vPosition, GetSoundMgr()->GetListenerFront());
			VEC_CROSS(vUp, vPosition, GetSoundMgr()->GetListenerRight());
			VEC_MULSCALAR(vPosition, vPosition, fDist);

			AIL_lock();
			AIL_3D_position(m_h3DSample, &vTemp.x, &vTemp.y, &vTemp.z);
			if (VEC_DISTSQR(vTemp, vPosition) > 0.5f)
				AIL_set_3D_position(m_h3DSample, vPosition.x, vPosition.y, vPosition.z);
			AIL_unlock();
		}
	}

	if (!(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING) &&
	    StartRendering() != LT_OK)
	{
		return LT_ERROR;
	}

	return LT_OK;
}

// OURS: recovered 3D instance; exact source spelling remains uncertain.
// Provenance: SIBLING_SOURCE_GUIDED from AVP2-Reconstructed soundinstance.cpp,
// back-evolved against candidates/region-lead-3/sound-instance-named.asm.
// The member names below follow Shogo Mac / AVP2 names where available. The
// flag spellings and local variable names are hypotheses; comments identify
// the places where the Client image gives an address but not a decoded value.


C3DSoundInstance::C3DSoundInstance()
{
	VEC_INIT(m_vPosition);
	VEC_INIT(m_vLastPosition);
	VEC_INIT(m_vVelocity);
	m_fInnerRadius = 0.0f;
	m_fOuterRadius = 0.0f;
	m_eType = SOUNDTYPE_3D;
}

DRESULT C3DSoundInstance::SetPosition(const DVector &vPos, BOOL bTeleport)
{
	VEC_COPY(m_vPosition, vPos);

	if (bTeleport)
	{
		VEC_COPY(m_vLastPosition, vPos);
		VEC_INIT(m_vVelocity);
	}

	return LT_OK;
}

DRESULT C3DSoundInstance::Init(CSoundBuffer &soundBuffer,
                               PlaySoundInfo &playSoundInfo,
                               DDWORD dwOffsetTime)
{
	DRESULT dResult = CSoundInstance::Init(soundBuffer, playSoundInfo, dwOffsetTime);
	if (dResult != LT_OK)
		return dResult;

	SetPosition(playSoundInfo.m_vPosition, DTRUE);
	m_fInnerRadius = playSoundInfo.m_fInnerRadius;
	// Client.exe 0x600a0 subtracts the value at 0x480108, which is -0.01f.
	m_fOuterRadius = playSoundInfo.m_fOuterRadius + 0.01f;

	return LT_OK;
}

DRESULT C3DSoundInstance::Preupdate(DVector &vListenerPos)
{
	float fDist;

	// The 0x800 test corresponds to the sibling PLAYSOUND_CLIENTLOCAL name.
	if (m_dwPlaySoundFlags & PLAYSOUND_CLIENTLOCAL)
	{
		if (g_pClientMgr->m_pCurShell && g_pClientMgr->m_pCurShell->m_pFrameClientObject)
			VEC_COPY(m_vPosition, g_pClientMgr->m_pCurShell->m_pFrameClientObject->m_Pos);
	}

	fDist = VEC_DIST(vListenerPos, m_vPosition);

	if (fDist > 1.0f)
		m_fModifiedPriority = ((float)m_nVolume * 0.01f) / fDist;
	else
		m_fModifiedPriority = (float)m_nVolume * 0.01f;

	m_fModifiedPriority += (float)m_nPriority;

	// Client constant 0x480110 is 1.5f.
	if (fDist <= 1.5f * m_fOuterRadius)
		m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_EARSHOT;
	else
		m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_EARSHOT;

	return LT_OK;
}

// Form: AVP2 src/sound/soundinstance.cpp C3DSoundInstance::UpdateOutput (statement structure), back-evolved to the
// LT1 Client with the DVector.h macros (the Shogo Mac call list shows per-use GetSoundMgr() + const-accessor calls and
// six _CVector locals) and checked against Client.exe 0x60200. OURS: local names and the declaration order (floats
// before the vectors; measured, VC5-CTX-10 key order). The volume clamp, the pan clamp, the single-vector normalise
// (VEC_NORM on the copy) and the per-component manager fetches are binary-guided; no AVP2 volume-by-type/fade terms.
DRESULT C3DSoundInstance::UpdateOutput(DDWORD dwFrameTime)
{
	ReverbProperties reverbProperties;
	DDWORD nVolume, nPan;
	float fDistSqrd, fMinDistSqrd, fMaxDistSqrd, fScale, fFrontScale, fDist;
	DVector vRelPos, vNormRelPos, vTemp;
	DVector vPosition, vVelocity;

	if (!m_hSample && !m_h3DSample)
		return LT_ERROR;

	if (GetSoundMgr()->CommitChanges() || !(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		// Update the velocity.
		VEC_SUB(m_vVelocity, m_vPosition, m_vLastPosition);
		if (dwFrameTime > 0)
		{
			VEC_DIVSCALAR(m_vVelocity, m_vVelocity, (float)dwFrameTime);
		}
		else
		{
			VEC_INIT(m_vVelocity);
		}
		VEC_COPY(m_vLastPosition, m_vPosition);

		// Listener-to-source vector (Client constants: 1.0f at 0x480100).
		VEC_SUB(vRelPos, GetSoundMgr()->m_vListenerPosition, m_vPosition);
		VEC_COPY(vNormRelPos, vRelPos);
		VEC_NORM(vNormRelPos);

		if (m_hSample)
		{
			fDistSqrd = VEC_MAGSQR(vRelPos);
			fMinDistSqrd = m_fInnerRadius * m_fInnerRadius;
			fMaxDistSqrd = m_fOuterRadius * m_fOuterRadius;

			if (fDistSqrd <= fMinDistSqrd)
				fScale = 1.0f;
			else if (fDistSqrd >= fMaxDistSqrd)
				fScale = 0.0f;
			else
			{
				fDist = (float)sqrt(fDistSqrd);
				fScale = 1.0f - ((fDist - m_fInnerRadius) / (m_fOuterRadius - m_fInnerRadius));
			}

			// Sounds behind the listener are quieter (Client constant 0.25f at 0x480114).
			fFrontScale = VEC_DOT(GetSoundMgr()->GetListenerFront(), vNormRelPos);
			if (fFrontScale < 0.0f)
				fFrontScale = 1.0f;
			else
				fFrontScale = 1.0f - 0.25f * fFrontScale;

			nVolume = (DDWORD)((float)m_nVolume * fFrontScale * fScale);
			nVolume = DMIN(nVolume, 100);

			AIL_lock();
			if (nVolume != (DDWORD)AIL_sample_volume(m_hSample))
				AIL_set_sample_volume(m_hSample, nVolume);
			AIL_unlock();

			// Client constants at 0x480118, 0x48011c and 0x480120 are -0.75f, +0.75f and 64.0f.
			fScale = -VEC_DOT(GetSoundMgr()->GetListenerRight(), vNormRelPos);
			fScale = DCLAMP(fScale, -0.75f, 0.75f);
			nPan = (DDWORD)((fScale + 1.0f) * 64.0f);

			AIL_lock();
			if (nPan != (DDWORD)AIL_sample_pan(m_hSample))
				AIL_set_sample_pan(m_hSample, nPan);
			AIL_unlock();

			// SW reverb and play flag 0x80; the property mask is the literal 13 (stack initializer at 0x46053c).
			if (GetSoundMgr()->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
			{
				reverbProperties.m_dwParams = 13;
				GetSoundMgr()->GetReverbProperties(&reverbProperties);

				AIL_lock();
				AIL_set_sample_reverb(m_hSample,
				                      reverbProperties.m_fVolume,
				                      reverbProperties.m_fReflectTime,
				                      reverbProperties.m_fDecayTime);
				AIL_unlock();
			}
		}
		else
		{
			// Miles 3D position is sound-relative-to-listener (the reverse of vRelPos).
			VEC_SUB(vPosition, m_vPosition, GetSoundMgr()->m_vListenerPosition);

			AIL_lock();
			AIL_3D_position(m_h3DSample, &vTemp.x, &vTemp.y, &vTemp.z);
			// Client constant 0x4800e8 is 0.5f.
			if (VEC_DISTSQR(vTemp, vPosition) > 0.5f)
				AIL_set_3D_position(m_h3DSample, vPosition.x, vPosition.y, vPosition.z);

			VEC_SUB(vVelocity, m_vVelocity, GetSoundMgr()->m_vListenerVelocity);
			AIL_3D_velocity(m_h3DSample, &vTemp.x, &vTemp.y, &vTemp.z);
			if (VEC_DISTSQR(vTemp, vVelocity) > 0.5f)
			{
				AIL_set_3D_velocity_vector(m_h3DSample,
				                           vVelocity.x * GetSoundMgr()->GetDistanceFactor(),
				                           vVelocity.y * GetSoundMgr()->GetDistanceFactor(),
				                           vVelocity.z * GetSoundMgr()->GetDistanceFactor());
			}
			AIL_unlock();
		}
	}

	if (!(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		if (StartRendering() != LT_OK)
			return LT_ERROR;
	}

	return LT_OK;
}

