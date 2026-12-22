// SoundInstance.cpp -- reconstructed LT1 Client sound instances and stream ring.
// Original TU/name support: Shogo Mac methods/traceback and SoundMgr.cpp ancestry.
// AVP2 src/sound/soundinstance.cpp is the algorithm seed, back-evolved against Client.
#define __SOUND_IMPL__
#include "bdefs.h"
#include "dlink.h"
#include "object_bank.h"
class DStream;


#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "quat_lt1.h"
#include "soundmgr.h"
#include <math.h>
extern DDWORD g_dwSoundMemory;

// The two half-buffers of a streaming sound and the read position in its file. Name and methods: Shogo Mac
// CStreamingData (Init, Term, ReadFile, ReadData; 24 bytes here, from a bank of 8). OURS: member names.
class CStreamingData
{
public:
    CStreamingData();
    ~CStreamingData() { Term(); }

    DRESULT Init(CSoundBuffer*, CSoundInstance*);
    void Term();
    DDWORD ReadFile(void*, DDWORD);
    DDWORD ReadData(BYTE);

    BYTE *m_Buffers[2];
    DDWORD m_BufferSize, m_Position;
    CSoundBuffer *m_pSoundBuffer;
    CSoundInstance *m_pSoundInstance;
};
static ObjectBank<CStreamingData> g_StreamingDataBank(8,8);

// The object map record of a server-named sound. OURS: name (as shellnet.cpp).
#define RECORDTYPE_SOUND	2

static void AILCALL SoundInstanceEndOfSample(HSAMPLE hSample)
{
    CSoundInstance *pInstance = GetSoundMgr()->GetLinkSampleSoundInstance(hSample);
    if (pInstance)
        pInstance->m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_ENDLOOP;
}

CStreamingData::CStreamingData()
{
    m_Buffers[0] = m_Buffers[1] = 0;
    m_Position = 0;
    m_pSoundBuffer = 0;
}

// Sizes and allocates the two buffers. Shogo Mac gets the size from CSoundMgr::GetStreamingBufferSize,
// which is written out here [Client.exe 0x5ea70].
DRESULT CStreamingData::Init(CSoundBuffer *pBuffer, CSoundInstance *pInstance)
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
		dwBufferSize = DMAX(dwBufferSize, SOUNDMGR_MINSTREAMBUFFERSIZE);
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

void CStreamingData::Term()
{
    if (m_Buffers[0])
    {
        g_dwSoundMemory -= m_BufferSize * 2;
        delete [] m_Buffers[0];
        m_Buffers[0] = 0;
    }
    m_Buffers[1] = 0;
    m_Position = 0;
    m_pSoundBuffer = 0;
}

// Reads at the current position, stopping at the end of the wave data.
DDWORD CStreamingData::ReadFile(void *pData, DDWORD length)
{
	DDWORD newPos, readSize;

	if(m_Position + length > ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd)
	{
		if(m_Position < ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd)
			length = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataEnd - m_Position;
		else
			return 0;
	}

	((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pFileStream->SeekTo(m_Position);
	((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pFileStream->Read(pData, length);
	newPos = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_pFileStream->GetPos();
	readSize = newPos - m_Position;
	m_Position = newPos;
	return readSize;
}
// Fills one half-buffer; a looping sound starts over at the beginning of the data.
DDWORD CStreamingData::ReadData(BYTE index)
{
	DDWORD size, more;
	BYTE *pBuffer;

	pBuffer = m_Buffers[index];
	size = ReadFile(pBuffer, m_BufferSize);
	while(size < m_BufferSize && (m_pSoundInstance->m_dwPlaySoundFlags & PLAYSOUND_LOOP))
	{
		m_Position = ((CStreamingSoundBuffer*)m_pSoundBuffer)->m_dwDataStart;
		more = ReadFile(&pBuffer[size], m_BufferSize - size);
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
    // m_pFileIdent and m_vPosition are not set here.
}

DRESULT CSoundInstance::GetPosition(DVector &vPos)
{
    VEC_COPY(vPos, m_vPosition);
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
    if (m_dwPlaySoundFlags & PLAYSOUND_CTRL_VOL)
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
        m_pStream = g_StreamingDataBank.Allocate();
        if (m_pStream->Init(m_pSoundBuffer, this) != LT_OK)
        {
            Term();
            return LT_ERROR;
        }
    }

    if (m_dwPlaySoundFlags & PLAYSOUND_CLIENT)
    {
        m_hSound = (HSOUNDDE)0xffff;
        playSoundInfo.m_hSound = (HSOUNDDE)this;
    }
    else
    {
        m_hSound = playSoundInfo.m_hSound;
        cm_AddToObjectMap(g_pClientMgr, (WORD)playSoundInfo.m_hSound);
        g_pClientMgr->m_ObjectMap[(WORD)playSoundInfo.m_hSound].m_nRecordType = RECORDTYPE_SOUND;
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
            if (m_dwPlaySoundFlags & PLAYSOUND_LOOP)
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

    if ((WORD)m_hSound != 0xffff && !(m_dwPlaySoundFlags & PLAYSOUND_CLIENT))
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
        g_StreamingDataBank.Free(m_pStream);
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
        m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_PAUSED;
        m_dwResumeTime = m_dwTimer;
    }
    ++m_dwPauseCount;
    return LT_OK;
}

DRESULT CSoundInstance::Resume()
{
    if (!(m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PAUSED) || m_dwPauseCount == 0)
        return LT_ERROR;

    --m_dwPauseCount;
    if (m_dwPauseCount == 0)
    {
        m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_PAUSED;
        SetTimer(m_dwResumeTime);
        m_dwResumeTime = 0;
    }
    return LT_OK;
}

BOOL CSoundInstance::UpdateTimer(DDWORD dwFrameTime)
{
    DDWORD currentTime;
    DDWORD duration, nextTime; // OURS: nextTime holds the Mac r28 result before SetTimer.

    if (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_PAUSED)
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
        if (GetPlaySoundFlags() & PLAYSOUND_LOOP)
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

    if (m_dwTimer == 0 && !(m_dwPlaySoundFlags & PLAYSOUND_LOOP))
    {
        if (!(m_pSoundBuffer->GetSoundBufferFlags() & SOUNDBUFFERFLAG_STREAM) ||
            (m_dwSoundInstanceFlags & SOUNDINSTANCEFLAG_ENDLOOP))
            return FALSE;
    }

    return TRUE;
}

namespace
{
    inline DWORD SoundVolumeToAIL(DBYTE nVolume)
    {
        return (static_cast<int>(nVolume) * 127) / 100;
    }
}

// Declared above already; taking this out changes the code of CAmbientSoundInstance::UpdateOutput.
extern void __stdcall SoundInstanceEndOfSample(void *pSample);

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
    AIL_register_EOS_callback(m_hSample, reinterpret_cast<void *>(SoundInstanceEndOfSample));
    AIL_set_sample_pan(m_hSample, 64);	// centre

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (!pSoundMgr->m_bSWReverb || !(m_dwPlaySoundFlags & PLAYSOUND_REVERB))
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
    float fReverbMix;

    if (m_h3DSample)
        GetSoundMgr()->Release3DSample(m_h3DSample);

    m_h3DSample = static_cast<H3DSAMPLE>(h3DSample);
    if (!m_h3DSample)
        return LT_OK;

    GetSoundMgr()->Link3DSampleSoundInstance(m_h3DSample, this);

    // A streaming sound is not set up as a 3d sample.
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

    // Same distances in front and behind, rounded.
    const U32 nOuter = static_cast<U32>(m_fOuterRadius + 0.5f);
    const U32 nInner = static_cast<U32>(m_fInnerRadius + 0.5f);
    AIL_set_3D_sample_distances(m_h3DSample, nOuter, nInner, nOuter, nInner);
    AIL_set_3D_sample_volume(m_h3DSample, SoundVolumeToAIL(m_nVolume));
    AIL_set_3D_position(m_h3DSample, 0.0f, 0.0f, 0.0f);
    AIL_set_3D_velocity_vector(m_h3DSample, 0.0f, 0.0f, 0.0f);

    CSoundMgr *pSoundMgr = GetSoundMgr();
    if (pSoundMgr->m_b3DReverb && !(m_dwPlaySoundFlags & PLAYSOUND_REVERB))
    {
        fReverbMix = 0.0f;
        AIL_set_3D_sample_preference(m_h3DSample,
                                     "EAX sample reverb mix",
                                     &fReverbMix);
    }
    AIL_unlock();
    return LT_OK;
}

// Starts, or restarts after Silence, the sound on its sample at the position the timer says.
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
				AIL_load_sample_buffer(m_hSample, nBuffer, m_pStream->m_Buffers[nBuffer], m_pStream->ReadData((BYTE)nBuffer));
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

// FALSE while another instance of the same sound is playing within 5 ms of this one.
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
        DDWORD bytesRead = m_pStream->ReadData(bufferIndex);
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
        g_StreamingDataBank.Free(m_pStream);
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
        m_pStream = g_StreamingDataBank.Allocate();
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

// The order of the locals and the unused vUp cross product (its six GetSoundMgr() calls are in the
// original) are needed for the match.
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
	m_fOuterRadius = playSoundInfo.m_fOuterRadius + 0.01f;

	return LT_OK;
}

DRESULT C3DSoundInstance::Preupdate(DVector &vListenerPos)
{
	float fDist;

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

	if (fDist <= 1.5f * m_fOuterRadius)
		m_dwSoundInstanceFlags |= SOUNDINSTANCEFLAG_EARSHOT;
	else
		m_dwSoundInstanceFlags &= ~SOUNDINSTANCEFLAG_EARSHOT;

	return LT_OK;
}

// The declaration order of the locals is needed for the match.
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

		// Listener-to-source vector.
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

			// Sounds behind the listener are quieter.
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

			// Pan from the side the sound is on; 64 is the centre.
			fScale = -VEC_DOT(GetSoundMgr()->GetListenerRight(), vNormRelPos);
			fScale = DCLAMP(fScale, -0.75f, 0.75f);
			nPan = (DDWORD)((fScale + 1.0f) * 64.0f);

			AIL_lock();
			if (nPan != (DDWORD)AIL_sample_pan(m_hSample))
				AIL_set_sample_pan(m_hSample, nPan);
			AIL_unlock();

			// Software reverb, if the sound allows it.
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
			// Miles 3D position is sound-relative-to-listener (the reverse of vRelPos).
			VEC_SUB(vPosition, m_vPosition, GetSoundMgr()->m_vListenerPosition);

			AIL_lock();
			AIL_3D_position(m_h3DSample, &vTemp.x, &vTemp.y, &vTemp.z);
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

