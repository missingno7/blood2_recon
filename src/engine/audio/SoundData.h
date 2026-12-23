// Server sound file data and WAVE duration.
// Original file name unknown. Shogo debug names the related SoundData.cpp.
// Based on Jupiter runtime/sound/src/sounddata.h. Method names also follow Shogo Linux.
// Server.dll Init 0x28e5f, Term 0x28ed0. Bit 0 of m_dwFlags marks a touched file.
// Reconstructed source, not original Monolith source.

#ifndef __SOUNDDATA_H__
#define __SOUNDDATA_H__

#include <mmsystem.h>
#include "dlink.h"
#include "dstream.h"

struct UsedFile_t;

#ifndef SOUNDDATAFLAG_TOUCHED
#define SOUNDDATAFLAG_TOUCHED   1       // OURS (name)
#endif

class CSoundData
{
public:

    BOOL        Init(UsedFile_t *pFile, DStream *pStream, DDWORD dwFileSize);
    void        Term();

    BOOL        GetWaveInfo(DStream *pStream, void *pFmt, DDWORD *pSize);

    DLink       m_Link;
    UsedFile_t    *m_pFile;
    float       m_fDuration;
    DDWORD      m_dwFlags;
};

#endif  // __SOUNDDATA_H__
