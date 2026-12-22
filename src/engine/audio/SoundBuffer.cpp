// SoundBuffer.cpp -- reconstructed LT1 Client sound-buffer loading and lifecycle.
// Seed: AVP2 src/sound/soundbuffer.cpp and the LT1 SoundData wave parser.
// Original class/TU ancestry: Shogo Mac CSoundBuffer and CStreamingSoundBuffer methods,
// soundmgr.h traced layouts, contiguous native family preceding SoundData/SoundInstance.
// OURS: stream/parser helper spellings, comments and unproved field/local names.
#define __SOUND_IMPL__
#define __SOUNDBUFFER_IMPL__
#include "bdefs.h"
#include "sound_buffer_stats.h"
#include "dstream.h"
#include "dlink.h"
#include "object_bank.h"
#include "client_filemgr.h"
#include "client_filemgr_lt1.h"
#include "file_codes.h"
#include "servermgr_lt1.h"
#include "clientmgr_lt1.h"
#include "soundmgr.h"
// OURS ownership hypothesis: native sound-allocation counter at Client490e5c.
DDWORD g_dwSoundMemory=0;
static BOOL soundbuffer_GetWaveInfo(DStream*,void*,DDWORD*,DDWORD*);

CSoundBuffer::CSoundBuffer()
{
    m_pFileIdent = 0;
    m_dwFlags = 0;
    m_pFileData = 0;
    m_dwFileSize = 0;
    m_nSampleType = 0;
    dl_InitList(&m_InstanceList);
    m_dwDataSize = 0;
}

CSoundBuffer::~CSoundBuffer()
{
    CSoundBuffer::Term();
}

DRESULT CSoundBuffer::Init(FileIdentifier_t &fileIdent, DDWORD dwFlags)
{
    DStream *pFileStream;
    DDWORD dwDataOffset;

    Term();
    m_pFileIdent = &fileIdent;
    m_dwFlags = dwFlags | SOUNDBUFFERFLAG_TOUCHED;

    pFileStream = cf_OpenFileIdentifier(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!pFileStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    pFileStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(pFileStream, &m_WaveFormat,
                                 &dwDataOffset, &m_dwFileSize))
    {
        pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    pFileStream->SeekTo(dwDataOffset);
    m_dwDataSize = m_dwFileSize;
    m_pFileData = new BYTE[m_dwDataSize];
    pFileStream->Read(m_pFileData, m_dwDataSize);
    pFileStream->Release();

    // Convert 16-bit PCM to 8-bit, on request of the caller or of the sound manager.
    if ((m_dwFlags & SOUNDBUFFERFLAG_CONVERT16TO8) || GetSoundMgr()->GetConvert16to8())
    {
        if (m_WaveFormat.wBitsPerSample == 16 && m_WaveFormat.wFormatTag == WAVE_FORMAT_PCM)
        {
            m_dwFileSize >>= 1;
            m_dwDataSize = m_dwFileSize;
            m_WaveFormat.wBitsPerSample = 8;
            m_WaveFormat.nAvgBytesPerSec >>= 1;
            m_WaveFormat.nBlockAlign >>= 1;

            BYTE *pConvertedData = new BYTE[m_dwDataSize];
            CopySoundData16to8(pConvertedData, m_pFileData, m_dwDataSize);
            delete [] m_pFileData;
            m_pFileData = pConvertedData;
        }
    }

    g_dwSoundMemory += m_dwDataSize;

    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
        case 2: m_nSampleType = DIG_F_MONO_8; break;
        case 4: m_nSampleType = DIG_F_MONO_16; break;
        case 3: m_nSampleType = DIG_F_STEREO_8; break;
        case 6: m_nSampleType = DIG_F_STEREO_16; break;
        default:
            Term();
            return LT_ERROR;
    }

    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f) / m_WaveFormat.nAvgBytesPerSec + 0.5f);

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);

    dl_InitList(&m_InstanceList);
    m_pFileIdent->m_pData = this;
    return LT_OK;
}

void CSoundBuffer::Term()
{
    if (m_pFileIdent)
        m_pFileIdent->m_pData = 0;
    m_pFileIdent = 0;

    DLink *pCur = m_InstanceList.m_Head.m_pNext;
    while (pCur != &m_InstanceList.m_Head)
    {
        DLink *pNext = pCur->m_pNext;
        ((CSoundInstance *)pCur->m_pData)->Term();
        dl_RemoveAt(&m_InstanceList, pCur);
        dl_TieOff(pCur);
        pCur = pNext;
    }
    dl_InitList(&m_InstanceList);
    m_dwFlags = 0;

    if (m_pFileData)
    {
        g_dwSoundMemory -= m_dwDataSize;
        delete [] m_pFileData;
        m_pFileData = 0;
        m_dwFileSize = 0;
    }
}

DRESULT CSoundBuffer::Unload()
{
    DLink *pCur = m_InstanceList.m_Head.m_pNext;
    while (pCur != &m_InstanceList.m_Head)
    {
        DLink *pNext = pCur->m_pNext;
        dl_RemoveAt(&m_InstanceList, pCur);
        dl_TieOff(pCur);
        pCur = pNext;
    }
    dl_InitList(&m_InstanceList);

    if (m_pFileData)
    {
        g_dwSoundMemory -= m_dwDataSize;
        delete [] m_pFileData;
        m_pFileData = 0;
        m_dwFileSize = 0;
    }
    return LT_OK;
}

DRESULT CSoundBuffer::Reload()
{
    DStream *pFileStream;
    DDWORD dwDataOffset;

    Unload();
    if (!m_pFileIdent)
        return LT_ERROR;

    pFileStream = cf_OpenFileIdentifier(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!pFileStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    pFileStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(pFileStream, &m_WaveFormat,
                                 &dwDataOffset, &m_dwFileSize))
    {
        pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    pFileStream->SeekTo(dwDataOffset);
    m_dwDataSize = m_dwFileSize;
    m_pFileData = new BYTE[m_dwDataSize];
    pFileStream->Read(m_pFileData, m_dwFileSize);
    pFileStream->Release();

    if ((m_dwFlags & SOUNDBUFFERFLAG_CONVERT16TO8) || GetSoundMgr()->GetConvert16to8())
    {
        if (m_WaveFormat.wBitsPerSample == 16 && m_WaveFormat.wFormatTag == WAVE_FORMAT_PCM)
        {
            m_dwFileSize >>= 1;
            m_dwDataSize = m_dwFileSize;
            m_WaveFormat.wBitsPerSample = 8;
            m_WaveFormat.nAvgBytesPerSec >>= 1;
            m_WaveFormat.nBlockAlign >>= 1;

            BYTE *pConvertedData = new BYTE[m_dwDataSize];
            CopySoundData16to8(pConvertedData, m_pFileData, m_dwDataSize);
            delete [] m_pFileData;
            m_pFileData = pConvertedData;
        }
    }

    g_dwSoundMemory += m_dwDataSize;

    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
        case 2: m_nSampleType = DIG_F_MONO_8; break;
        case 4: m_nSampleType = DIG_F_MONO_16; break;
        case 3: m_nSampleType = DIG_F_STEREO_8; break;
        case 6: m_nSampleType = DIG_F_STEREO_16; break;
        default:
            Term();
            return LT_ERROR;
    }

    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f) / m_WaveFormat.nAvgBytesPerSec + 0.5f);

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);

    return LT_OK;
}

// Reads the format of a RIFF/WAVE file and finds its data chunk (client version of CSoundData::GetWaveInfo;
// Shogo Mac has it as CSoundBuffer::GetWaveInfo).
BOOL soundbuffer_GetWaveInfo(DStream *pStream, void *pFmt,
                             DDWORD *pDataPos, DDWORD *pDataSize)
{
    DDWORD riffID, chunkID, chunkSize, endPos;
    BOOL gotFormat, gotData;
    DDWORD fmtSize, fmtEnd;

    gotFormat = FALSE;
    gotData = FALSE;

    pStream->SeekTo(0);
    pStream->Read(&riffID, 4);
    pStream->Read(&chunkSize, 4);
    pStream->Read(&chunkID, 4);

    if (riffID != mmioFOURCC('R', 'I', 'F', 'F'))
        return FALSE;

    if (chunkID != mmioFOURCC('W', 'A', 'V', 'E'))
        return FALSE;

    endPos = pStream->GetPos() + chunkSize - 4;
    if (endPos > pStream->GetLen())
        endPos = pStream->GetLen();

    while (pStream->GetPos() < endPos)
    {
        pStream->Read(&chunkID, 4);
        pStream->Read(&chunkSize, 4);

        if (chunkID == mmioFOURCC('f', 'm', 't', ' '))
        {
            fmtEnd = pStream->GetPos() + chunkSize;
            fmtSize = sizeof(WAVEFORMATEX);
            if (chunkSize < fmtSize)
                fmtSize = chunkSize;

            pStream->Read(pFmt, fmtSize);
            pStream->SeekTo(fmtEnd);
            gotFormat = TRUE;
        }
        else if (chunkID == mmioFOURCC('d', 'a', 't', 'a'))
        {
            *pDataPos = pStream->GetPos();
            *pDataSize = chunkSize;
            gotData = TRUE;
        }

        if (gotFormat && gotData)
            return TRUE;

        // Chunks are word aligned.
        if ((pStream->GetPos() & 1) == 1)
            pStream->SeekTo(pStream->GetPos() + 1);
    }

    return FALSE;
}

DRESULT CSoundBuffer::CopySoundData16to8(DBYTE *pDest, DBYTE *pSource, DDWORD nSize)
{
    DBYTE *pTo = pDest;
    DBYTE *pToEnd = pTo + nSize;
    D_WORD *pFrom = (D_WORD *)pSource;

    while (pTo < pToEnd)
    {
        *pTo = (((DDWORD)(*pFrom)) + 32768) >> 8;
        pFrom++;
        pTo++;
    }

    return LT_OK;
}

// Shogo Mac has this as CSoundMgr::GetStreamingBufferSize(CStreamingSoundBuffer &); a local function here
// because the member declaration would change the compiled code of other units.
// The size is at least what Miles wants and half the minimum stream time, rounded down to a whole block.
static inline DDWORD soundbuffer_GetStreamingBufferSize(CSoundMgr *pSoundMgr, CStreamingSoundBuffer &soundBuffer)
{
    WAVEFORMATEX *pWaveFormat;
    DDWORD dwBufferSize;

    pWaveFormat = soundBuffer.GetWaveFormat();
    if (!pWaveFormat)
        return 0;

    AIL_lock();
    dwBufferSize = AIL_minimum_sample_buffer_size(pSoundMgr->m_hDigDriver, pWaveFormat->nSamplesPerSec, soundBuffer.m_nSampleType);
    AIL_unlock();
    dwBufferSize = DMAX(dwBufferSize, SOUNDMGR_MINSTREAMBUFFERSIZE);
    dwBufferSize = DMAX(dwBufferSize, (DDWORD)(pWaveFormat->nAvgBytesPerSec * pSoundMgr->m_fMinStreamTime * 0.5f));
    dwBufferSize -= dwBufferSize % pWaveFormat->nBlockAlign;
    return dwBufferSize;
}

CStreamingSoundBuffer::CStreamingSoundBuffer()
    : CSoundBuffer()
{
    m_pFileStream = 0;
    m_dwDataStart = 0;
    m_dwDataEnd = 0;
}

CStreamingSoundBuffer::~CStreamingSoundBuffer()
{
    Term();
}

DRESULT CStreamingSoundBuffer::Init(FileIdentifier_t &fileIdent, DDWORD dwFlags)
{
    Term();

    m_pFileIdent = &fileIdent;
    m_dwFlags = dwFlags;                    // no SOUNDBUFFERFLAG_TOUCHED here (Client.exe 0x5e170)
    m_pFileStream = cf_OpenFileIdentifier(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!m_pFileStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pFileStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(m_pFileStream, &m_WaveFormat,
            &m_dwDataStart, &m_dwFileSize))
    {
        // The stream is released but stays set (as in the original).
        m_pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    // (channels + 1) * bits / 8 tells the four formats apart.
    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
    case 2: m_nSampleType = DIG_F_MONO_8; break;
    case 4: m_nSampleType = DIG_F_MONO_16; break;
    case 3: m_nSampleType = DIG_F_STEREO_8; break;
    case 6: m_nSampleType = DIG_F_STEREO_16; break;
    default:
        Term();
        return LT_ERROR;
    }

    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f / m_WaveFormat.nAvgBytesPerSec) + 0.5f);

    m_dwDataSize = soundbuffer_GetStreamingBufferSize(GetSoundMgr(), *this);
    if (m_dwDataSize == 0)
    {
        // As above, the released stream stays set.
        m_pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pFileStream->SeekTo(m_dwDataStart);
    m_pFileData = new DBYTE[m_dwDataSize];
    g_dwSoundMemory += m_dwDataSize;
    m_pFileStream->Read(m_pFileData, m_dwDataSize);

    m_dwDataEnd = m_dwDataStart + m_dwFileSize;
    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);
    m_pFileIdent->m_pData = this;
    return LT_OK;
}

void CStreamingSoundBuffer::Term()
{
    if (m_pFileIdent)
        m_pFileIdent->m_pData = 0;
    m_pFileIdent = 0;

    if (m_pFileStream)
    {
        m_pFileStream->Release();
        m_pFileStream = 0;
    }
    m_dwDataStart = 0;
    CSoundBuffer::Term();
}

DRESULT CStreamingSoundBuffer::Unload()
{
    if (m_pFileStream)
    {
        m_pFileStream->Release();
        m_pFileStream = 0;
    }
    m_dwDataStart = 0;
    return CSoundBuffer::Unload();
}

DRESULT CStreamingSoundBuffer::Reload()
{
    Unload();
    if (!m_pFileIdent)
        return LT_ERROR;

    m_pFileStream = cf_OpenFileIdentifier(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!m_pFileStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pFileStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(m_pFileStream, &m_WaveFormat,
            &m_dwDataStart, &m_dwFileSize))
    {
        m_pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    // (channels + 1) * bits / 8 tells the four formats apart.
    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
    case 2: m_nSampleType = DIG_F_MONO_8; break;
    case 4: m_nSampleType = DIG_F_MONO_16; break;
    case 3: m_nSampleType = DIG_F_STEREO_8; break;
    case 6: m_nSampleType = DIG_F_STEREO_16; break;
    default:
        Term();
        return LT_ERROR;
    }

    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f / m_WaveFormat.nAvgBytesPerSec) + 0.5f);

    m_dwDataSize = soundbuffer_GetStreamingBufferSize(GetSoundMgr(), *this);
    if (m_dwDataSize == 0)
    {
        m_pFileStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pFileStream->SeekTo(m_dwDataStart);
    m_pFileData = new DBYTE[m_dwDataSize];
    g_dwSoundMemory += m_dwDataSize;
    m_pFileStream->Read(m_pFileData, m_dwDataSize);

    m_dwDataEnd = m_dwDataStart + m_dwFileSize;
    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);
    return LT_OK;
}



