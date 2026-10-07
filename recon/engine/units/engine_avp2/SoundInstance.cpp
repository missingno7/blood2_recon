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

	FileIdentifier_t *GetFileIdent() const
	{ return m_pFileIdent; }

	virtual DRESULT		Unload();				// slot 3
	virtual DRESULT		Reload();				// slot 4

	DLink *			GetLink()
	{ return &m_Link; }

	DList *			GetInstanceList()
	{ return &m_InstanceList; }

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
ObjectBank<CSoundStream> g_SoundStreamBank(8,8);
static void AILCALL EOSSampleCallback(HSAMPLE hSample) {
 CSoundInstance *pInstance=GetSoundMgr()->GetLinkSampleSoundInstance(hSample);
 if(pInstance) pInstance->m_dwSoundInstanceFlags |= 0x40;
}
CSoundStream::CSoundStream() {
 m_Buffers[0]=m_Buffers[1]=0; m_Position=0; m_pSoundBuffer=0;
}
DRESULT CSoundStream::Init(CSoundBuffer *pBuffer, CSoundInstance *pInstance) {
 Term(); CSoundMgr *pMgr=GetSoundMgr(); WAVEFORMATEX *pFormat=&pBuffer->m_WaveFormat;
 DDWORD size=0;
 if(pFormat) {
  AIL_lock(); size=AIL_minimum_sample_buffer_size(pMgr->m_hDigDriver,pFormat->nSamplesPerSec,pBuffer->m_nSampleType); AIL_unlock();
  if(size<10240) size=10240;
  DDWORD timedSize=(DDWORD)(pFormat->nAvgBytesPerSec*pMgr->m_fMinStreamTime*0.5f);
  if(size<timedSize) size=timedSize;
  size-=size%pFormat->nBlockAlign;
 }
 m_BufferSize=size;
 if(!size) return LT_ERROR;
 m_pSoundBuffer=pBuffer; m_pSoundInstance=pInstance;
 m_Buffers[0]=new BYTE[size*2]; m_Buffers[1]=m_Buffers[0]+size;
 g_dwSoundMemory+=size*2;
 m_Position=((CStreamingSoundBuffer*)pBuffer)->m_dwDataStart;
 return LT_OK;
}
void CSoundStream::Term() {
 if(m_Buffers[0]) {g_dwSoundMemory-=m_BufferSize*2; delete [] m_Buffers[0]; m_Buffers[0]=0;}
 m_Buffers[1]=0; m_Position=0; m_pSoundBuffer=0;
}
DDWORD CSoundStream::Read(void *pData,DDWORD length) {
 CStreamingSoundBuffer *pBuffer=(CStreamingSoundBuffer*)m_pSoundBuffer;
 DDWORD endPos=m_Position+length;
 if(endPos>pBuffer->m_dwDataEnd) {
  if(m_Position>=pBuffer->m_dwDataEnd) return 0;
  length=pBuffer->m_dwDataEnd-m_Position;
 }
 DStream *pStream=pBuffer->m_pStream;
 pStream->SeekTo(m_Position); pStream->Read(pData,length);
 DDWORD newPos=pStream->GetPos(); DDWORD readSize=newPos-m_Position;
 m_Position=newPos; return readSize;
}
DDWORD CSoundStream::FillBuffer(BYTE index) {
 DDWORD size=Read(m_Buffers[index],m_BufferSize);
 while(size<m_BufferSize && (m_pSoundInstance->m_dwPlaySoundFlags&PLAYSOUND_LOOP)) {
  m_Position=((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataStart;
  DDWORD more=Read(m_Buffers[index]+size,m_BufferSize-size);
  if(!more) break;
  size+=more;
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
    vPos = m_vPosition;
    return LT_OK;
}

DRESULT CSoundInstance::SetPosition(const DVector &vPos, BOOL bTeleport)
{
    m_vPosition = vPos;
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
    WORD soundID;
    DRecord_t *pRecord;
    DDWORD duration;

    Term();

    m_dwSoundInstanceFlags = SOUNDINSTANCEFLAG_READY;
    m_pSoundBuffer = &soundBuffer;
    m_pFileIdent = soundBuffer.GetFileIdent();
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
    m_dwResumeTime = 0;
    m_fModifiedPriority = (float)m_nPriority + 1.0f;

    if (soundBuffer.GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM)
    {
        m_pStream = g_SoundStreamBank.Allocate();
        if (m_pStream && m_pStream->Init(&soundBuffer, this))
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
        soundID = (WORD)m_hSound;
        cm_AddToObjectMap(g_pClientMgr, soundID);
        pRecord = &g_pClientMgr->m_ObjectMap[soundID];
        pRecord->m_nRecordType = 2;
        pRecord->m_pRecordData = this;
    }

    m_dwListIndex = 0;
    dl_AddTail(&soundBuffer.m_InstanceList, &m_BufferLink, this);

    duration = soundBuffer.GetDuration();
    m_dwTimer = duration;
    if (m_dwOffsetTime > 0)
    {
        if (m_dwOffsetTime > duration)
        {
            if (m_dwPlaySoundFlags & 4)
            {
                m_dwTimer = duration - ((m_dwOffsetTime - duration) % duration);
            }
            else
            {
                m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_PLAYING;
                m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_DONE;
            }
        }
        else
        {
            m_dwTimer -= m_dwOffsetTime;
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
        dl_RemoveAt(&m_pSoundBuffer->m_InstanceList, &m_BufferLink);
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
        m_dwTimer = m_dwResumeTime;
        m_dwResumeTime = 0;
    }
    return LT_OK;
}

BOOL CSoundInstance::UpdateTimer(DDWORD dwFrameTime)
{
    DDWORD currentTime;
    DDWORD duration;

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
        m_dwTimer = 0;
        return FALSE;
    }

    duration = m_pSoundBuffer->GetDuration();
    if (m_dwTimer > duration && m_dwTimer - duration < dwFrameTime)
    {
        m_dwTimer = duration;
    }
    else if (m_dwTimer <= dwFrameTime)
    {
        if (m_dwPlaySoundFlags & 4)
        {
            if (duration + m_dwTimer > dwFrameTime)
                m_dwTimer = duration - dwFrameTime + m_dwTimer;
            else
                m_dwTimer = duration - ((dwFrameTime - m_dwTimer) % duration);
        }
        else
        {
            m_dwTimer = 0;
        }
    }
    else if (m_nNumCollisions != 1)
    {
        m_dwTimer -= dwFrameTime;
    }

    if (m_dwTimer == 0 && !(m_dwPlaySoundFlags & 4))
    {
        if (!(m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM) ||
            !(m_dwSoundInstanceFlags & 0x40))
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
    AIL_set_sample_type(m_hSample, m_pSoundBuffer->m_nSampleType, 0);
    AIL_set_sample_playback_rate(m_hSample, m_pSoundBuffer->m_WaveFormat.nSamplesPerSec);
    AIL_register_EOS_callback(m_hSample, reinterpret_cast<void *>(EOSSampleCallback));
    AIL_set_sample_pan(m_hSample, 0x40);

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (!pSoundMgr->m_bSWReverb || !(m_dwPlaySoundFlags & 0x80))
        AIL_set_sample_reverb(m_hSample, 0.0f, 0.0f, 0.0f);

    AIL_set_sample_volume(m_hSample, SoundVolumeToAIL(m_nVolume));
    if (!(m_pSoundBuffer->m_dwFlags & SOUNDBUFFERFLAG_STREAM))
    {
        AIL_set_sample_address(m_hSample, m_pSoundBuffer->m_pFileData,
                               m_pSoundBuffer->m_dwFileSize);
    }
    AIL_unlock();
    return LT_OK;
}

DRESULT CSoundInstance::Set3DSample(void *h3DSample)
{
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
        float fReverbMix = 0.0f;
        AIL_set_3D_sample_preference(m_h3DSample,
                                     "EAX sample reverb mix",
                                     &fReverbMix);
    }
    AIL_unlock();
    return LT_OK;
}

DRESULT CSoundInstance::StartRendering()
{
    if (!m_hSample && !m_h3DSample)
        return LT_ERROR;
    if (!m_pSoundBuffer)
        return LT_ERROR;

    const DWORD dwBufferFlags = m_pSoundBuffer->m_dwFlags;
    if ((m_dwPlaySoundFlags & 4) && !(dwBufferFlags & SOUNDBUFFERFLAG_STREAM))
    {
        AIL_lock();
        if (m_hSample)
            AIL_set_sample_loop_count(m_hSample, 0);
        else
            AIL_set_3D_sample_loop_count(m_h3DSample, 0);
        AIL_unlock();
    }

    m_nNumCollisions = 0;

    if (dwBufferFlags & SOUNDBUFFERFLAG_STREAM)
    {
        CSoundMgr *pSoundMgr = GetSoundMgr();
        pSoundMgr->LockThread();

        CSoundStream *pStream = m_pStream;
        CStreamingSoundBuffer *pStreamingBuffer =
            static_cast<CStreamingSoundBuffer *>(m_pSoundBuffer);
        const DWORD dwDataStart = pStreamingBuffer->m_dwDataStart;
        const DWORD dwDuration = m_pSoundBuffer->m_dwDuration;
        if (m_dwTimer == dwDuration)
        {
            AIL_lock();
            const S32 nReady = AIL_sample_buffer_ready(m_hSample);
            if (nReady != -1)
            {
                AIL_load_sample_buffer(m_hSample, nReady,
                    m_pSoundBuffer->m_pFileData, m_pSoundBuffer->m_dwDataSize);
                pStream->m_Position = dwDataStart + pStream->m_BufferSize;
            }
            else
            {
                pStream->m_Position = dwDataStart;
            }
            AIL_unlock();
        }
        else
        {
            const DWORD dwElapsed = dwDuration - m_dwTimer;
            const DWORD dwScaledBytes =
                dwElapsed * m_pSoundBuffer->m_WaveFormat.nAvgBytesPerSec;
            const DWORD dwByteOffset = static_cast<DWORD>(
                static_cast<double>(dwScaledBytes) * 0.001);
            const DWORD dwBlockAlign = m_pSoundBuffer->m_WaveFormat.nBlockAlign;
            const DWORD dwBase = dwDataStart;
            DWORD dwPosition = dwBase + (dwByteOffset - (dwByteOffset % dwBlockAlign));
            const DWORD dwEnd = dwBase + m_pSoundBuffer->m_dwFileSize;
            if (dwPosition >= dwEnd)
                dwPosition = dwEnd;
            pStream->m_Position = dwPosition;

            AIL_lock();
            const S32 nReady = AIL_sample_buffer_ready(m_hSample);
            if (nReady != -1)
            {
                const U32 nFilled = pStream->FillBuffer(static_cast<BYTE>(nReady));
                AIL_load_sample_buffer(m_hSample, nReady,
                    pStream->m_Buffers[nReady], nFilled);
            }
            AIL_unlock();
        }

        GetSoundMgr()->UnlockThread();
    }
    else if (m_h3DSample)
    {
        const DWORD dwDuration = m_pSoundBuffer->m_dwDuration;
        const DWORD dwDataLength = m_pSoundBuffer->m_dwFileSize;
        const WORD wBlockAlign = m_pSoundBuffer->m_WaveFormat.nBlockAlign;
        const float fRemaining = 1.0f -
            static_cast<float>(m_dwTimer) / static_cast<float>(dwDuration);
        DWORD dwOffset = static_cast<DWORD>(fRemaining * dwDataLength);
        dwOffset -= dwOffset % wBlockAlign;

        AIL_lock();
        AIL_set_3D_sample_offset(m_h3DSample, dwOffset);
        AIL_resume_3D_sample(m_h3DSample);
        AIL_unlock();
    }
    else
    {
        const DWORD dwDuration = m_pSoundBuffer->m_dwDuration;
        AIL_lock();
        AIL_set_sample_ms_position(m_hSample, dwDuration - m_dwTimer);
        AIL_resume_sample(m_hSample);
        AIL_unlock();
    }

    m_dwSoundInstanceFlags = (m_dwSoundInstanceFlags & ~0x40u) | 0x0au;
    AIL_lock();
    m_dwLastTime = AIL_ms_count();
    AIL_unlock();
    return LT_OK;
}

// OURS: recovered remaining local/base sound-instance functions,
// Client.exe 2.1; private ABI fields above are constrained by native accesses.

BOOL CSoundInstance::CanPlay()
{
    if (!m_pSoundBuffer)
        return TRUE;

    if (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PAUSED)
        return FALSE;

    if (m_dwTimer > m_pSoundBuffer->m_dwDuration)
        return FALSE;

    DList *pInstances = m_pSoundBuffer->GetInstanceList();
    if (pInstances->m_nElements <= 1)
        return TRUE;

    DLink *pLink = pInstances->m_Head.m_pNext;
    unsigned int nPlaying = 0;
    while (pLink != &pInstances->m_Head && nPlaying < 1)
    {
        CSoundInstance *pOther = (CSoundInstance *)pLink->m_pData;
        pLink = pLink->m_pNext;

        if (!pOther || pOther == this)
            continue;
        if (!pOther->m_hSample && !pOther->m_h3DSample)
            continue;

        // Match the target's signed 32-bit absolute timer difference while
        // keeping the magnitude arithmetic unsigned (including INT_MIN).
        unsigned int difference = pOther->m_dwTimer - m_dwTimer;
        if ((int)difference < 0)
            difference = 0u - difference;
        if (difference < 5)
            ++nPlaying;
    }

    if (nPlaying != 0)
    {
        ++m_nNumCollisions;
        return FALSE;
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

DRESULT CLocalSoundInstance::UpdateOutput(DDWORD)
{
    if (!m_hSample && !m_h3DSample)
        return LT_ERROR;

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (pSoundMgr->m_bCommitChanges ||
        !(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
    {
        if (m_hSample)
        {
            if (pSoundMgr->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
            {
                ReverbProperties reverbProperties;
                reverbProperties.m_dwParams = REVERBPARAM_VOLUME |
                                               REVERBPARAM_REFLECTTIME |
                                               REVERBPARAM_DECAYTIME;
                pSoundMgr->GetReverbProperties(&reverbProperties);

                AIL_lock();
                AIL_set_sample_reverb(m_hSample,
                                      reverbProperties.m_fVolume,
                                      reverbProperties.m_fReflectTime,
                                      reverbProperties.m_fDecayTime);
                AIL_unlock();
            }
        }
        else if (m_h3DSample)
        {
            DVector vPosition;
            DVector vUp;
            DVector vCurrentPosition;

            AIL_lock();
            AIL_3D_orientation(pSoundMgr->m_h3DListener,
                               &vPosition.x, &vPosition.y, &vPosition.z,
                               &vUp.x, &vUp.y, &vUp.z);
            vPosition *= 5.0f;

            AIL_3D_position(m_h3DSample, &vCurrentPosition.x,
                            &vCurrentPosition.y, &vCurrentPosition.z);
            if (VEC_DISTSQR(vCurrentPosition, vPosition) > 0.5f)
            {
                AIL_set_3D_position(m_h3DSample,
                                    vPosition.x, vPosition.y, vPosition.z);
            }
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

// OURS: recovered ambient instance; layout evidence in the immutable region handoff.

CAmbientSoundInstance::CAmbientSoundInstance()
{
    m_eType = SOUNDTYPE_AMBIENT;
    m_vPosition.Init();
    m_fInnerRadius = 0.0f;
    m_fOuterRadius = 0.0f;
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
        CClientShell *pShell = g_pClientMgr->m_pCurShell;
        if (pShell && pShell->m_pFrameClientObject)
            m_vPosition = pShell->m_pFrameClientObject->m_Pos;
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

DRESULT CAmbientSoundInstance::UpdateOutput(DDWORD)
{
    if (!m_hSample && !m_h3DSample)
        return LT_ERROR;

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (pSoundMgr->m_bCommitChanges ||
        !(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
    {
        if (m_hSample)
        {
            float fDistSqrd = VEC_DISTSQR(m_vPosition, pSoundMgr->m_vListenerPosition);
            float fMinDistSqrd = m_fInnerRadius * m_fInnerRadius;
            float fMaxDistSqrd = m_fOuterRadius * m_fOuterRadius;
            float fScale;

            if (fDistSqrd <= fMinDistSqrd)
            {
                fScale = 1.0f;
            }
            else if (fDistSqrd >= fMaxDistSqrd)
            {
                fScale = 0.0f;
            }
            else
            {
                float fDist = (float)sqrt(fDistSqrd);
                fScale = 1.0f - ((fDist - m_fInnerRadius) /
                                 (m_fOuterRadius - m_fInnerRadius));
            }

            DBYTE nScaledVolume = (DBYTE)((float)m_nVolume * fScale);
            if (nScaledVolume >= 100)
                nScaledVolume = 100;

            AIL_lock();
            if (nScaledVolume != (DBYTE)AIL_sample_volume(m_hSample))
                AIL_set_sample_volume(m_hSample, nScaledVolume);
            AIL_unlock();

            if (pSoundMgr->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
            {
                ReverbProperties reverbProperties;
                reverbProperties.m_dwParams = REVERBPARAM_VOLUME |
                                               REVERBPARAM_REFLECTTIME |
                                               REVERBPARAM_DECAYTIME;
                pSoundMgr->GetReverbProperties(&reverbProperties);

                AIL_lock();
                AIL_set_sample_reverb(m_hSample,
                                      reverbProperties.m_fVolume,
                                      reverbProperties.m_fReflectTime,
                                      reverbProperties.m_fDecayTime);
                AIL_unlock();
            }
        }
        else if (m_h3DSample)
        {
            float fDist = VEC_DIST(m_vPosition, pSoundMgr->m_vListenerPosition);
            DVector vPosition = pSoundMgr->m_vListenerForward * fDist;
            DVector vCurrentPosition;

            AIL_lock();
            AIL_3D_position(m_h3DSample, &vCurrentPosition.x,
                            &vCurrentPosition.y, &vCurrentPosition.z);
            if (VEC_DISTSQR(vCurrentPosition, vPosition) > 0.5f)
            {
                AIL_set_3D_position(m_h3DSample,
                                    vPosition.x, vPosition.y, vPosition.z);
            }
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
	m_eType = SOUNDTYPE_3D;
	m_vPosition.x = 0.0f;
	m_vPosition.y = 0.0f;
	m_vPosition.z = 0.0f;
	m_vLastPosition.x = 0.0f;
	m_vLastPosition.y = 0.0f;
	m_vLastPosition.z = 0.0f;
	m_vVelocity.x = 0.0f;
	m_vVelocity.y = 0.0f;
	m_vVelocity.z = 0.0f;
	m_fInnerRadius = 0.0f;
	m_fOuterRadius = 0.0f;
}

DRESULT C3DSoundInstance::SetPosition(const DVector &vPos, BOOL bTeleport)
{
	m_vPosition.x = vPos.x;
	m_vPosition.y = vPos.y;
	m_vPosition.z = vPos.z;

	if (bTeleport)
	{
		m_vLastPosition.x = vPos.x;
		m_vLastPosition.y = vPos.y;
		m_vLastPosition.z = vPos.z;
		m_vVelocity.x = 0.0f;
		m_vVelocity.y = 0.0f;
		m_vVelocity.z = 0.0f;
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
	float fDistX, fDistY, fDistZ;
	float fDist;

	// The 0x800 test corresponds to the sibling PLAYSOUND_CLIENTLOCAL name.
	if (m_dwPlaySoundFlags & PLAYSOUND_CLIENTLOCAL)
	{
		CClientShell *pCurShell = g_pClientMgr->m_pCurShell;
		if (pCurShell && pCurShell->m_pFrameClientObject)
			m_vPosition = pCurShell->m_pFrameClientObject->m_Pos;
	}

	fDistX = vListenerPos.x - m_vPosition.x;
	fDistY = vListenerPos.y - m_vPosition.y;
	fDistZ = vListenerPos.z - m_vPosition.z;
	fDist = (float)sqrt(fDistX * fDistX + fDistY * fDistY + fDistZ * fDistZ);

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

DRESULT C3DSoundInstance::UpdateOutput(DDWORD dwFrameTime)
{
	CSoundMgr *pSoundMgr;
	float fDeltaX, fDeltaY, fDeltaZ;
	float fDistSquared, fDist;
	float fReciprocalDistance;
	float fNormX, fNormY, fNormZ;
	float fFalloff, fFrontScale;
	DVector vRelativePosition;
	DVector vCurrent;
	DVector vTarget;
	DDWORD nVolume, nPan;

	if (!m_hSample && !m_h3DSample)
		return LT_ERROR;

	pSoundMgr = GetSoundMgr();
	if (pSoundMgr->m_bCommitChanges ||
		!(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PLAYING))
	{
		if (dwFrameTime > 0)
		{
			m_vVelocity.x = (m_vPosition.x - m_vLastPosition.x) / (float)dwFrameTime;
			m_vVelocity.y = (m_vPosition.y - m_vLastPosition.y) / (float)dwFrameTime;
			m_vVelocity.z = (m_vPosition.z - m_vLastPosition.z) / (float)dwFrameTime;
		}
		else
		{
			m_vVelocity.x = 0.0f;
			m_vVelocity.y = 0.0f;
			m_vVelocity.z = 0.0f;
		}
		m_vLastPosition = m_vPosition;

		// Listener-to-source vector is used by the 2D pan/facing calculations.
		vRelativePosition.x = pSoundMgr->m_vListenerPosition.x - m_vPosition.x;
		vRelativePosition.y = pSoundMgr->m_vListenerPosition.y - m_vPosition.y;
		vRelativePosition.z = pSoundMgr->m_vListenerPosition.z - m_vPosition.z;
		fDistSquared = vRelativePosition.x * vRelativePosition.x +
			vRelativePosition.y * vRelativePosition.y +
			vRelativePosition.z * vRelativePosition.z;
		fDist = (float)sqrt(fDistSquared);
		// No zero-distance guard is present in the disassembly's reciprocal path.
		fReciprocalDistance = 1.0f / fDist;
		fNormX = vRelativePosition.x * fReciprocalDistance;
		fNormY = vRelativePosition.y * fReciprocalDistance;
		fNormZ = vRelativePosition.z * fReciprocalDistance;

		if (m_hSample)
		{
			float fMinDistSquared = m_fInnerRadius * m_fInnerRadius;
			float fMaxDistSquared = m_fOuterRadius * m_fOuterRadius;
			if (fDistSquared <= fMinDistSquared)
				fFalloff = 1.0f;
			else if (fDistSquared >= fMaxDistSquared)
				fFalloff = 0.0f;
			else
				fFalloff = 1.0f - ((fDist - m_fInnerRadius) /
					(m_fOuterRadius - m_fInnerRadius));

			fFrontScale = pSoundMgr->m_vListenerForward.x * fNormX +
				pSoundMgr->m_vListenerForward.y * fNormY +
				pSoundMgr->m_vListenerForward.z * fNormZ;
			if (fFrontScale < 0.0f)
				fFrontScale = 1.0f;
			else
				fFrontScale = 1.0f - 0.25f * fFrontScale;

			// Blood II's code has no AVP2 volume-by-type or fade-volume factor.
			nVolume = (DDWORD)((float)m_nVolume * fFrontScale * fFalloff);
			if (nVolume > 100)
				nVolume = 100;

			AIL_lock();
			if (nVolume != (DDWORD)AIL_sample_volume(m_hSample))
				AIL_set_sample_volume(m_hSample, nVolume);
			AIL_unlock();

			// Client constants at 0x480118, 0x48011c, and 0x480120 are
			// respectively -0.75f, +0.75f, and 64.0f.
			fFrontScale = -(pSoundMgr->m_vListenerRight.x * fNormX +
				pSoundMgr->m_vListenerRight.y * fNormY +
				pSoundMgr->m_vListenerRight.z * fNormZ);
			if (fFrontScale < -0.75f)
				fFrontScale = -0.75f;
			else if (fFrontScale > 0.75f)
				fFrontScale = 0.75f;
			nPan = (DDWORD)((fFrontScale + 1.0f) * 64.0f);

			AIL_lock();
			if (nPan != (DDWORD)AIL_sample_pan(m_hSample))
				AIL_set_sample_pan(m_hSample, nPan);
			AIL_unlock();

			// The Client tests SW reverb and play flag bit 0x80. The property mask
			// is the literal 13 from the stack initializer at 0x46053c.
			if (pSoundMgr->m_bSWReverb && (m_dwPlaySoundFlags & PLAYSOUND_REVERB))
			{
				ReverbProperties reverbProperties;
				reverbProperties.m_dwParams = 13;
				pSoundMgr->GetReverbProperties(&reverbProperties);
				AIL_lock();
				AIL_set_sample_reverb(m_hSample,
					reverbProperties.m_fVolume,
					reverbProperties.m_fReflectTime,
					reverbProperties.m_fDecayTime);
				AIL_unlock();
			}
		}
		else if (m_h3DSample)
		{
			// Miles 3D position is sound-relative-to-listener, opposite the
			// listener-to-source vector above.
			vTarget.x = m_vPosition.x - pSoundMgr->m_vListenerPosition.x;
			vTarget.y = m_vPosition.y - pSoundMgr->m_vListenerPosition.y;
			vTarget.z = m_vPosition.z - pSoundMgr->m_vListenerPosition.z;

			AIL_lock();
			AIL_3D_position(m_h3DSample, &vCurrent.x, &vCurrent.y, &vCurrent.z);
			fDeltaX = vCurrent.x - vTarget.x;
			fDeltaY = vCurrent.y - vTarget.y;
			fDeltaZ = vCurrent.z - vTarget.z;
			// Client constant 0x4800e8 is 0.5f.
			if (fDeltaX * fDeltaX + fDeltaY * fDeltaY + fDeltaZ * fDeltaZ > 0.5f)
				AIL_set_3D_position(m_h3DSample, vTarget.x, vTarget.y, vTarget.z);

			vTarget.x = m_vVelocity.x - pSoundMgr->m_vListenerVelocity.x;
			vTarget.y = m_vVelocity.y - pSoundMgr->m_vListenerVelocity.y;
			vTarget.z = m_vVelocity.z - pSoundMgr->m_vListenerVelocity.z;
			AIL_3D_velocity(m_h3DSample, &vCurrent.x, &vCurrent.y, &vCurrent.z);
			fDeltaX = vCurrent.x - vTarget.x;
			fDeltaY = vCurrent.y - vTarget.y;
			fDeltaZ = vCurrent.z - vTarget.z;
			if (fDeltaX * fDeltaX + fDeltaY * fDeltaY + fDeltaZ * fDeltaZ > 0.5f)
				AIL_set_3D_velocity_vector(m_h3DSample,
					vTarget.x * pSoundMgr->m_fDistanceFactor,
					vTarget.y * pSoundMgr->m_fDistanceFactor,
					vTarget.z * pSoundMgr->m_fDistanceFactor);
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

