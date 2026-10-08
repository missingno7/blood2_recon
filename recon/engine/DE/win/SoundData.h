// SoundData.h -- server-side sound file data (duration of a wave file).
//
// RECONSTRUCTED HEADER -- Blood II reconstruction project; NOT original Monolith source.
// Seed: Jupiter runtime/sound/src/sounddata.h (class CSoundData; later generation, provenance unclear).
// Layout verified by Blood II 2.1 Server.dll CSoundData::Init 0x28e5f / Term 0x28ed0:
//   +0x00 m_Link (12 bytes; DLink, AppHeaders dlink.h -- type is a hypothesis, not referenced here)
//   +0x0C m_pFile        (name: Jupiter)
//   +0x10 m_fDuration    (name: Jupiter; float)
//   +0x14 m_dwFlags      (name: Jupiter, same offset; a flags DWORD, bit 0 = touched: the managers seed pass
//                         proves 'and [x+0x14], ~1' / 'test byte [x+0x14], 1' in ServerMgr.cpp; Init sets it
//                         to SOUNDDATAFLAG_TOUCHED in 2.1, Term clears it; Jupiter's m_bTouched +0x18 is later)
// Names: CSoundData::Init/Term/GetWaveInfo(DStream*, void*, unsigned long*) agree with the symbolised Shogo
//   Linux server.dll (SIBLING_SYMBOL); the Shogo 2.2 debug build has the ASSERTs 'pStream','pFmt','pSize'.
// Ours: UsedFile_t is only forward-declared; the name SOUNDDATAFLAG_TOUCHED.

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
