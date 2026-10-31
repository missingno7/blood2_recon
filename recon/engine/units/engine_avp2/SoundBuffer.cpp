// SoundBuffer.cpp -- reconstructed LT1 Client sound-buffer loading and lifecycle.
// Seed: AVP2 src/sound/soundbuffer.cpp and existing strict LT1 SoundData wave parser.
// Original class/TU ancestry: Shogo Mac CSoundBuffer and CStreamingSoundBuffer methods,
// soundmgr.h traced layouts, contiguous native family preceding SoundData/SoundInstance.
// OURS: stream/parser helper spellings, comments and unproved field/local names.
// Complete private view preserves the existing shared SoundMgr header compilation.
#include "bdefs.h"
#include "dstream.h"
#include "dlink.h"
#include "object_bank.h"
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


// FileIdentifier_t and the client file manager structures come from the client file manager header (AVP2
// soundbuffer.h includes client_filemgr.h for FileIdentifier and cf_OpenFileIdent). OURS: reached through the
// dormant reconstructed header in recon/engine/include/client_filemgr (relative include).
#include "../../include/client_filemgr/client_filemgr_lt1.h"

#define TYPECODE_SOUND		4


// 0x74 bytes.
class CSoundBuffer
{
public:

	CSoundBuffer();
 DRESULT Convert16To8(DBYTE *pDest, DBYTE *pSource, DDWORD count); // OURS name, measured thiscall and return0								// Client.exe 0x5d8d0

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

	// Mac CSoundBuffer const accessors (GetSoundData, GetSoundDataLen, GetSampleType, GetSampleInfo, GetPlaybackRate;
	// CStreamingSoundBuffer: GetDataPos, GetDataEnd, GetFileStream); bodies after AVP2 soundbuffer.h with this class's
	// measured offsets. OURS: result types (GetSampleInfo: the Mac prototype of AIL_set_3D_sample_info takes a non-const
	// _AILSOUNDINFO*).
	BYTE *			GetSoundData() const
	{ return m_pFileData; }

	DDWORD			GetSoundDataLen() const
	{ return m_dwFileSize; }

	S32				GetSampleType() const
	{ return m_nSampleType; }

	AILSOUNDINFO *	GetSampleInfo() const
	{ return (AILSOUNDINFO *)&m_SoundInfo; }

	DDWORD			GetPlaybackRate() const
	{ return m_WaveFormat.nSamplesPerSec; }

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

	DDWORD			GetDataPos() const
	{ return m_dwDataStart; }

	DDWORD			GetDataEnd() const
	{ return m_dwDataEnd; }

	DStream *		GetFileStream() const
	{ return m_pStream; }

public:

	DStream *m_pStream; DDWORD m_dwDataStart; DDWORD m_dwDataEnd; // OURS names, measured offsets
};

#endif  // __SOUNDBUFFER_H__


#include "clientmgr_lt1.h"
#include "soundmgr.h"
extern DStream *cf_OpenFileIdent(ClientFileMgr_t*, FileIdentifier_t*);
// OURS ownership hypothesis: native sound-allocation counter at Client490e5c.
DDWORD g_dwSoundMemory=0;
static BOOL soundbuffer_GetWaveInfo(DStream*,void*,DDWORD*,DDWORD*);

CSoundBuffer::CSoundBuffer() {
 m_pFileIdent=0; m_dwFlags=0; m_pFileData=0; m_dwFileSize=0; m_nSampleType=0;
 dl_InitList(&m_InstanceList); m_dwDataSize=0;
}
CSoundBuffer::~CSoundBuffer() { CSoundBuffer::Term(); }
void CSoundBuffer::Term() {
 if(m_pFileIdent) m_pFileIdent->m_pData=0;
 m_pFileIdent=0;
 DLink *pCur=m_InstanceList.m_Head.m_pNext;
 while(pCur!=&m_InstanceList.m_Head) {
  DLink *pNext=pCur->m_pNext;
  ((CSoundInstance*)pCur->m_pData)->Term();
  dl_RemoveAt(&m_InstanceList,pCur); dl_TieOff(pCur); pCur=pNext;
 }
 dl_InitList(&m_InstanceList); m_dwFlags=0;
 if(m_pFileData) {
  g_dwSoundMemory-=m_dwDataSize; delete [] m_pFileData;
  m_pFileData=0; m_dwFileSize=0;
 }
}
DRESULT CSoundBuffer::Unload() {
 DLink *pCur=m_InstanceList.m_Head.m_pNext;
 while(pCur!=&m_InstanceList.m_Head) {
  DLink *pNext=pCur->m_pNext;
  dl_RemoveAt(&m_InstanceList,pCur); dl_TieOff(pCur); pCur=pNext;
 }
 dl_InitList(&m_InstanceList);
 if(m_pFileData) {
  g_dwSoundMemory-=m_dwDataSize; delete [] m_pFileData;
  m_pFileData=0; m_dwFileSize=0;
 }
 return LT_OK;
}
// OURS: ordinary-source recovery of the Client buffer load path.
// Native bodies: Init 0x5d930 (640 bytes), Reload 0x5dcb0 (612 bytes).
// AVP2 soundbuffer.cpp supplies ancestry, but its whole-file loading, decompression,
// cue-point policy, and Miles lock brackets are not copied into this Client path.

// OURS: name for the counter at Client VA 0x490e5c (incremented/decremented by
// this unit's Init/Unload paths; this fragment assumes the TU owns its definition).

// OURS: cdecl helper at Client 0x5df20. It parses WAVEFORMATEX and returns the
// data-chunk file offset and byte length separately.

DRESULT CSoundBuffer::Init(FileIdentifier_t &fileIdent, DDWORD dwFlags)
{
    DStream *pFileStream;
    DDWORD dwDataOffset;

    Term();
    m_pFileIdent = &fileIdent;
    m_dwFlags = dwFlags | SOUNDBUFFERFLAG_TOUCHED;

    pFileStream = cf_OpenFileIdent(g_pClientMgr->m_hFileMgr, m_pFileIdent);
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

    // Client's flag bit 2 forces conversion; otherwise use the manager option.
    // Only the observed PCM/16-bit predicate enters the conversion path.
    if ((m_dwFlags & 4) || GetSoundMgr()->m_bConvert16to8)
    {
        if (m_WaveFormat.wBitsPerSample == 16 && m_WaveFormat.wFormatTag == 1)
        {
            // OURS: statement order chosen by measured native match (permutation search);
            // the seed has no equivalent sequence.
            m_dwFileSize >>= 1;
            m_dwDataSize = m_dwFileSize;
            m_WaveFormat.wBitsPerSample = 8;
            m_WaveFormat.nAvgBytesPerSec >>= 1;
            m_WaveFormat.nBlockAlign >>= 1;

            BYTE *pConvertedData = new BYTE[m_dwDataSize];
            Convert16To8(pConvertedData, m_pFileData, m_dwDataSize);
            delete [] m_pFileData;
            m_pFileData = pConvertedData;
        }
    }

    g_dwSoundMemory += m_dwDataSize;

    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
        case 2: m_nSampleType = 0; break; // mono 8-bit
        case 4: m_nSampleType = 1; break; // mono 16-bit
        case 3: m_nSampleType = 2; break; // stereo 8-bit
        case 6: m_nSampleType = 3; break; // stereo 16-bit
        default:
            Term();
            return LT_ERROR;
    }

    // OURS: field order follows AVP2 seed soundbuffer.cpp (format, data_len, rate, bits,
    // channels, samples, block_size, data_ptr, initial_ptr); reproduces the native codegen.
    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    // OURS: parenthesized (1000 * size) / avg measured to match native fsub order.
    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f) / m_WaveFormat.nAvgBytesPerSec + 0.5f);

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);

    dl_InitList(&m_InstanceList);
    m_pFileIdent->m_pData = this;
    return LT_OK;
}

DRESULT CSoundBuffer::Reload()
{
    DStream *pFileStream;
    DDWORD dwDataOffset;

    Unload();
    if (!m_pFileIdent)
        return LT_ERROR;

    pFileStream = cf_OpenFileIdent(g_pClientMgr->m_hFileMgr, m_pFileIdent);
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

    if ((m_dwFlags & 4) || GetSoundMgr()->m_bConvert16to8)
    {
        if (m_WaveFormat.wBitsPerSample == 16 && m_WaveFormat.wFormatTag == 1)
        {
            // OURS: statement order chosen by measured native match (permutation search);
            // the seed has no equivalent sequence.
            m_dwFileSize >>= 1;
            m_dwDataSize = m_dwFileSize;
            m_WaveFormat.wBitsPerSample = 8;
            m_WaveFormat.nAvgBytesPerSec >>= 1;
            m_WaveFormat.nBlockAlign >>= 1;

            BYTE *pConvertedData = new BYTE[m_dwDataSize];
            Convert16To8(pConvertedData, m_pFileData, m_dwDataSize);
            delete [] m_pFileData;
            m_pFileData = pConvertedData;
        }
    }

    g_dwSoundMemory += m_dwDataSize;

    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
        case 2: m_nSampleType = 0; break;
        case 4: m_nSampleType = 1; break;
        case 3: m_nSampleType = 2; break;
        case 6: m_nSampleType = 3; break;
        default:
            Term();
            return LT_ERROR;
    }

    // OURS: field order follows AVP2 seed soundbuffer.cpp (format, data_len, rate, bits,
    // channels, samples, block_size, data_ptr, initial_ptr); reproduces the native codegen.
    m_SoundInfo.format = m_WaveFormat.wFormatTag;
    m_SoundInfo.data_len = m_dwFileSize;
    m_SoundInfo.rate = m_WaveFormat.nSamplesPerSec;
    m_SoundInfo.bits = m_WaveFormat.wBitsPerSample;
    m_SoundInfo.channels = m_WaveFormat.nChannels;
    m_SoundInfo.samples = m_dwFileSize / m_WaveFormat.nBlockAlign;
    m_SoundInfo.block_size = m_WaveFormat.nBlockAlign;
    m_SoundInfo.data_ptr = m_pFileData;
    m_SoundInfo.initial_ptr = m_pFileData;

    // OURS: parenthesized (1000 * size) / avg measured to match native fsub order.
    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f) / m_WaveFormat.nAvgBytesPerSec + 0.5f);

    if (g_DebugLevel >= 2)
        dsi_PrintToConsole("Loaded sound file %s", m_pFileIdent->m_Filename);

    return LT_OK;
}

// OURS: recovered native wave parser and converter; names are hypotheses.
// Function names below are worker hypotheses. The RIFF parser follows the client
// control flow; the sample converter is guided by AVP2's CopySoundData16to8.


// OURS: free cdecl name/signature from call sites and the four stack arguments.
// OURS: recovered native wave parser; the statement structure follows the strict
// sibling CSoundData::GetWaveInfo (recon/engine/DE/win/SoundData.cpp, Client 0x5e840,
// same 432-byte body): one shared chunkID slot for the RIFF form type, while-loop.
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

// OURS: member spelling is a worker hypothesis, not an original symbol. Signature and
// conversion are supported by AVP2 CSoundBuffer::CopySoundData16to8.
DRESULT CSoundBuffer::Convert16To8(DBYTE *pDest, DBYTE *pSource, DDWORD nSize)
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

// OURS: recovered LT1 streaming-buffer methods.
// Assumes the lead's complete ABI view of CSoundBuffer/CStreamingSoundBuffer and
// the TU's existing client/sound headers.  `soundbuffer_GetWaveInfo` is OURS:
// its truth value follows the target helper at 0x5df20 (1 means valid RIFF/WAVE
// fmt and data chunks were found; 0 means failure).

// OURS: stand-in for the header-inline CSoundMgr::GetStreamingBufferSize(CStreamingSoundBuffer &) (Shogo Mac name:
// a 256-byte member that calls CSoundBuffer::GetWaveFormat; CStreamingSoundBuffer::Init/Reload and CStreamingData::Init
// call GetSoundMgr()->GetStreamingBufferSize). Client.exe expands it in Init 0x5e170 and Reload 0x5e4c0 (the same block
// as CSoundStream::Init) with a separate return temporary (return 0 / return size), the manager fetched before the null
// test. It is a static function here because CSoundMgr declares no member for it (a header declaration costs front-end
// ids in every includer of soundmgr.h); the body is binary-guided.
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
    dwBufferSize = DMAX(dwBufferSize, 10240);
    dwBufferSize = DMAX(dwBufferSize, (DDWORD)(pWaveFormat->nAvgBytesPerSec * pSoundMgr->m_fMinStreamTime * 0.5f));
    dwBufferSize -= dwBufferSize % pWaveFormat->nBlockAlign;
    return dwBufferSize;
}

CStreamingSoundBuffer::CStreamingSoundBuffer()
    : CSoundBuffer()
{
    m_pStream = 0;
    m_dwDataStart = 0;
    m_dwDataEnd = 0;
}

CStreamingSoundBuffer::~CStreamingSoundBuffer()
{
    Term();
}

DRESULT CStreamingSoundBuffer::Init(FileIdentifier_t &fileIdent, DDWORD dwFlags)
{
    // The target makes a virtual call through slot 2 here.
    Term();

    m_pFileIdent = &fileIdent;
    m_dwFlags = dwFlags;                    // no SOUNDBUFFERFLAG_TOUCHED here (Client.exe 0x5e170)
    m_pStream = cf_OpenFileIdent(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!m_pStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(m_pStream, &m_WaveFormat,
            &m_dwDataStart, &m_dwFileSize))
    {
        // The retail code releases the stream but leaves m_pStream non-null.
        m_pStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    // (channels + 1) * bits / 8 on the signed expression (native sar).
    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
    case 2: m_nSampleType = 0; break;
    case 4: m_nSampleType = 1; break;
    case 3: m_nSampleType = 2; break;
    case 6: m_nSampleType = 3; break;
    default:
        Term();
        return LT_ERROR;
    }

    // Binary-guided: the parenthesised quotient is the spelling that reproduces the native x87 schedule here.
    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f / m_WaveFormat.nAvgBytesPerSec) + 0.5f);

    m_dwDataSize = soundbuffer_GetStreamingBufferSize(GetSoundMgr(), *this);
    if (m_dwDataSize == 0)
    {
        // As above, retail releases but does not null the stored stream pointer.
        m_pStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pStream->SeekTo(m_dwDataStart);
    m_pFileData = new DBYTE[m_dwDataSize];
    g_dwSoundMemory += m_dwDataSize;
    m_pStream->Read(m_pFileData, m_dwDataSize);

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

    if (m_pStream)
    {
        m_pStream->Release();
        m_pStream = 0;
    }
    m_dwDataStart = 0;
    CSoundBuffer::Term();
}

DRESULT CStreamingSoundBuffer::Unload()
{
    if (m_pStream)
    {
        m_pStream->Release();
        m_pStream = 0;
    }
    m_dwDataStart = 0;
    return CSoundBuffer::Unload();
}

DRESULT CStreamingSoundBuffer::Reload()
{
    // The target dispatches virtually through Unload before reopening the file.
    Unload();
    if (!m_pFileIdent)
        return LT_ERROR;

    m_pStream = cf_OpenFileIdent(g_pClientMgr->m_hFileMgr, m_pFileIdent);
    if (!m_pStream)
    {
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Missing sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pStream->SeekTo(0);
    if (!soundbuffer_GetWaveInfo(m_pStream, &m_WaveFormat,
            &m_dwDataStart, &m_dwFileSize))
    {
        m_pStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    // (channels + 1) * bits / 8 on the signed expression (native sar).
    switch (((m_WaveFormat.nChannels + 1) * m_WaveFormat.wBitsPerSample) >> 3)
    {
    case 2: m_nSampleType = 0; break;
    case 4: m_nSampleType = 1; break;
    case 3: m_nSampleType = 2; break;
    case 6: m_nSampleType = 3; break;
    default:
        Term();
        return LT_ERROR;
    }

    // Binary-guided: the parenthesised quotient is the spelling that reproduces the native x87 schedule here.
    m_dwDuration = static_cast<DDWORD>(
        (m_dwFileSize * 1000.0f / m_WaveFormat.nAvgBytesPerSec) + 0.5f);

    m_dwDataSize = soundbuffer_GetStreamingBufferSize(GetSoundMgr(), *this);
    if (m_dwDataSize == 0)
    {
        m_pStream->Release();
        if (g_DebugLevel >= 2)
            dsi_PrintToConsole("Corrupt sound file %s", m_pFileIdent->m_Filename);
        return LT_ERROR;
    }

    m_pStream->SeekTo(m_dwDataStart);
    m_pFileData = new DBYTE[m_dwDataSize];
    g_dwSoundMemory += m_dwDataSize;
    m_pStream->Read(m_pFileData, m_dwDataSize);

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



