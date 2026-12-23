// Reads WAVE data for server sound duration and lifetime tracking.
// Original file C:\proj\DE\win\SoundData.cpp, named in Shogo debug assertions.
// Based on Jupiter runtime/sound/src/sounddata.cpp and wave.cpp.
// Reconstructed source, not original Monolith source.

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
    // Both Blood II and Shogo reuse the chunk header variables for the RIFF header.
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
