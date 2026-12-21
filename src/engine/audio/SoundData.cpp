// SoundData.cpp -- CSoundData: duration of a wave file used by the server's sound tracking.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\DE\win\SoundData.cpp (ASSERT path in the Shogo 2.2 debug server.dll,
//   functions at 0x610a0 Init, 0x61136 Term, 0x6114b wave parser).
// Seeds: Jupiter runtime/sound/src/sounddata.cpp (CSoundData::Init/Term) and wave.cpp (GetWaveInfo:
//   RIFF/WAVE chunk walk) -- names and outline; the Shogo 2.2 debug build -- LT1 shape (member parser
//   with ASSERTs, DStream reads of 4-byte ids, word alignment of chunks, 0.5 s added to the duration).
// Back-evolution to 2.1: Init sets m_dwFlags (+0x14) to SOUNDDATAFLAG_TOUCHED and Term clears it (not in the Shogo debug build).
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: local variable names, the parser's member name (Jupiter), comments.

#include "bdefs.h"
#include "SoundData.h"


BOOL CSoundData::Init(UsedFile_t *pFile, DStream *pStream, DDWORD dwFileSize)
{
    WAVEFORMATEX waveFormat;
    DDWORD dwDataSize = 0;

    if(!pFile || !pStream || !dwFileSize)
        return FALSE;

    Term();

    m_pFile = pFile;

    if(!GetWaveInfo(pStream, &waveFormat, &dwDataSize))
        return FALSE;

    m_fDuration = (float)dwDataSize / waveFormat.nAvgBytesPerSec;

    // Inflate it a little so we don't tell the client to stop a sound prematurely due to lag.
    m_fDuration += 0.5f;

    // Mark this file as needed.
    m_dwFlags = SOUNDDATAFLAG_TOUCHED;
    return TRUE;
}


void CSoundData::Term()
{
    m_fDuration = 0.0f;
    m_dwFlags = 0;
}


BOOL CSoundData::GetWaveInfo(DStream *pStream, void *pFmt, DDWORD *pSize)
{
    // The RIFF header's size and form type are read into the same variables as the chunk
    // headers (shared stack slots in both the Shogo 2.2 debug build and Blood II 2.1).
    DDWORD riffID, chunkID, chunkSize, endPos;
    BOOL bGotFormat, bGotData;
    DDWORD fmtSize, fmtEnd;

    ASSERT(pStream);
    ASSERT(pFmt);
    ASSERT(pSize);

    bGotFormat = FALSE;
    bGotData = FALSE;

    pStream->SeekTo(0);
    pStream->Read(&riffID, 4);
    pStream->Read(&chunkSize, 4);
    pStream->Read(&chunkID, 4);

    if(riffID != mmioFOURCC('R','I','F','F'))
        return FALSE;

    if(chunkID != mmioFOURCC('W','A','V','E'))
        return FALSE;

    endPos = pStream->GetPos() + chunkSize - 4;
    if(endPos > pStream->GetLen())
        endPos = pStream->GetLen();

    while(pStream->GetPos() < endPos)
    {
        pStream->Read(&chunkID, 4);
        pStream->Read(&chunkSize, 4);

        if(chunkID == mmioFOURCC('f','m','t',' '))
        {
            fmtEnd = pStream->GetPos() + chunkSize;
            fmtSize = sizeof(WAVEFORMATEX);
            if(chunkSize < fmtSize)
                fmtSize = chunkSize;

            pStream->Read(pFmt, fmtSize);
            pStream->SeekTo(fmtEnd);
            bGotFormat = TRUE;
        }
        else if(chunkID == mmioFOURCC('d','a','t','a'))
        {
            *pSize = chunkSize;
            bGotData = TRUE;
        }

        if(bGotFormat && bGotData)
            return TRUE;

        // Chunks are word aligned.
        if((pStream->GetPos() & 1) == 1)
            pStream->SeekTo(pStream->GetPos() + 1);
    }

    return FALSE;
}
